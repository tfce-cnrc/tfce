//
// Purpose: Per-map metadata. See tf_map_metadata.h.
//
//	Loose files are maps/<map>_metadata.txt on the MOD path, which covers the
//	mod directory and custom/ but not download/. A map can also pack its own
//	maps/<map>_metadata.txt or map_metadata.txt, which applies only while it's
//	loaded, never overrides a loose file and can't mark the map as official.
//
//=============================================================================

#include "cbase.h"
#include "tf_map_metadata.h"
#include "filesystem.h"
#include "KeyValues.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define MAP_METADATA_DIR			"maps"
#define MAP_METADATA_SUFFIX			"_metadata.txt"
#define MAP_METADATA_PACKED_FILE	"map_metadata.txt"

static CTFMapMetadataSystem g_TFMapMetadataSystem;

CTFMapMetadataSystem *TFMapMetadata()
{
	return &g_TFMapMetadataSystem;
}

//-----------------------------------------------------------------------------
static bool ParseVector( const char *pszValue, float &x, float &y, float &z )
{
	return pszValue && sscanf( pszValue, "%f %f %f", &x, &y, &z ) == 3;
}

//-----------------------------------------------------------------------------
CTFMapMetadata::CTFMapMetadata( const char *pszMapName, EMapMetadataSource eSource, KeyValues *pKV )
	: m_strMapName( pszMapName )
	, m_eSource( eSource )
	, m_eOfficialStatus( EMapOfficialStatus::None )
	, m_bHasDefIndex( false )
	, m_nDefIndex( 0 )
	, m_bHasStatsIdentifier( false )
	, m_nStatsIdentifier( 0 )
	, m_bHasSoldierStatue( false )
	, m_vecSoldierStatueOrigin( vec3_origin )
	, m_angSoldierStatueAngles( vec3_angle )
{
	m_strDisplayName = pKV->GetString( "display_name" );
	m_strLocalizedName = pKV->GetString( "localized_name" );
	m_strGameType = pKV->GetString( "game_type" );
	m_strAuthors = pKV->GetString( "authors" );

	const char *pszOfficial = pKV->GetString( "official", nullptr );
	if ( pszOfficial )
	{
		if ( eSource != EMapMetadataSource::Loose )
		{
			Warning( "Map metadata for %s: \"official\" is ignored in files packed into the map\n", pszMapName );
		}
		else if ( !V_stricmp( pszOfficial, "valve" ) )
		{
			m_eOfficialStatus = EMapOfficialStatus::Valve;
		}
		else if ( !V_stricmp( pszOfficial, "community" ) )
		{
			m_eOfficialStatus = EMapOfficialStatus::Community;
		}
		else
		{
			Warning( "Map metadata for %s: unknown \"official\" value \"%s\"\n", pszMapName, pszOfficial );
		}
	}

	if ( pKV->FindKey( "defindex" ) )
	{
		m_bHasDefIndex = true;
		m_nDefIndex = (MapDefIndex_t)pKV->GetUint64( "defindex" );
	}

	if ( pKV->FindKey( "stats_identifier" ) )
	{
		m_bHasStatsIdentifier = true;
		m_nStatsIdentifier = (map_identifier_t)pKV->GetUint64( "stats_identifier" );
	}

	KeyValues *pKVTags = pKV->FindKey( "tags" );
	if ( pKVTags )
	{
		FOR_EACH_SUBKEY( pKVTags, pKVTag )
		{
			if ( pKVTag->GetBool() )
			{
				m_vecTags.AddToTail( pKVTag->GetName() );
			}
		}
	}

	KeyValues *pKVStatue = pKV->FindKey( "soldier_statue" );
	if ( pKVStatue )
	{
		Vector &vecOrigin = m_vecSoldierStatueOrigin;
		QAngle &angAngles = m_angSoldierStatueAngles;
		m_bHasSoldierStatue = ParseVector( pKVStatue->GetString( "origin", nullptr ), vecOrigin.x, vecOrigin.y, vecOrigin.z );
		if ( !m_bHasSoldierStatue )
		{
			Warning( "Map metadata for %s: \"soldier_statue\" needs an \"origin\"\n", pszMapName );
		}
		ParseVector( pKVStatue->GetString( "angles", nullptr ), angAngles.x, angAngles.y, angAngles.z );
	}
}

//-----------------------------------------------------------------------------
bool CTFMapMetadata::HasTag( const char *pszTag ) const
{
	FOR_EACH_VEC( m_vecTags, i )
	{
		if ( !V_stricmp( m_vecTags[i].Get(), pszTag ) )
			return true;
	}

	return false;
}

//-----------------------------------------------------------------------------
void CTFMapMetadata::Dump() const
{
	static const char *s_pszOfficial[] = { "no", "valve", "community" };

	Msg( "%s (%s)\n", GetMapName(), m_eSource == EMapMetadataSource::Loose ? "loose" : "packed" );
	Msg( "  display_name:     %s\n", m_strDisplayName.Get() );
	Msg( "  localized_name:   %s\n", m_strLocalizedName.Get() );
	Msg( "  game_type:        %s\n", m_strGameType.Get() );
	Msg( "  official:         %s\n", s_pszOfficial[static_cast< int >( m_eOfficialStatus )] );
	Msg( "  authors:          %s\n", m_strAuthors.Get() );
	if ( m_bHasStatsIdentifier )
	{
		Msg( "  stats_identifier: %u\n", m_nStatsIdentifier );
	}
	if ( m_bHasDefIndex )
	{
		Msg( "  defindex:         %u\n", m_nDefIndex );
	}
	FOR_EACH_VEC( m_vecTags, i )
	{
		Msg( "  tag:              %s\n", m_vecTags[i].Get() );
	}
	if ( m_bHasSoldierStatue )
	{
		Msg( "  soldier_statue:   %.0f %.0f %.0f / %.0f %.0f %.0f\n",
			m_vecSoldierStatueOrigin.x, m_vecSoldierStatueOrigin.y, m_vecSoldierStatueOrigin.z,
			m_angSoldierStatueAngles.x, m_angSoldierStatueAngles.y, m_angSoldierStatueAngles.z );
	}
}

//-----------------------------------------------------------------------------
CTFMapMetadataSystem::CTFMapMetadataSystem()
	: CAutoGameSystem( "CTFMapMetadataSystem" )
	, m_pCurrentMapPacked( nullptr )
{
}

CTFMapMetadataSystem::~CTFMapMetadataSystem()
{
	Shutdown();
}

bool CTFMapMetadataSystem::Init()
{
	LoadLooseFiles();
	return true;
}

void CTFMapMetadataSystem::Shutdown()
{
	m_dictLoose.PurgeAndDeleteElements();
	delete m_pCurrentMapPacked;
	m_pCurrentMapPacked = nullptr;
}

void CTFMapMetadataSystem::LevelInitPreEntity()
{
	LoadCurrentMapFile( MapName() );
}

void CTFMapMetadataSystem::LevelShutdownPostEntity()
{
	delete m_pCurrentMapPacked;
	m_pCurrentMapPacked = nullptr;
}

//-----------------------------------------------------------------------------
// Purpose: Reduces "workshop/cp_foo.ugc123", "maps/cp_foo.bsp" etc. to "cp_foo"
//-----------------------------------------------------------------------------
void CTFMapMetadataSystem::CleanMapName( const char *pszMapName, char *pszOut, int nOutSize )
{
	char szTemp[256];
	V_FileBase( GetCleanMapName( pszMapName, szTemp ), pszOut, nOutSize );
	V_strlower( pszOut );
}

//-----------------------------------------------------------------------------
void CTFMapMetadataSystem::LoadLooseFiles()
{
	m_dictLoose.PurgeAndDeleteElements();

	FileFindHandle_t hFind;
	const char *pszFileName = filesystem->FindFirstEx( MAP_METADATA_DIR "/*" MAP_METADATA_SUFFIX, "MOD", &hFind );
	for ( ; pszFileName && *pszFileName; pszFileName = filesystem->FindNext( hFind ) )
	{
		if ( filesystem->FindIsDirectory( hFind ) )
			continue;

		char szMapName[MAX_PATH];
		int nMapNameLen = V_strlen( pszFileName ) - V_strlen( MAP_METADATA_SUFFIX );
		// In VPKs, the search matches any .txt file, such as TF's maps/cp_well_commentary.txt
		if ( nMapNameLen <= 0 || V_stricmp( pszFileName + nMapNameLen, MAP_METADATA_SUFFIX ) )
			continue;

		V_strncpy( szMapName, pszFileName, MIN( nMapNameLen + 1, (int)sizeof( szMapName ) ) );
		V_strlower( szMapName );

		// The same file can turn up in more than one search path; the first one loaded is the one that wins
		if ( m_dictLoose.HasElement( szMapName ) )
			continue;

		char szPath[MAX_PATH];
		V_snprintf( szPath, sizeof( szPath ), MAP_METADATA_DIR "/%s" MAP_METADATA_SUFFIX, szMapName );

		KeyValuesAD pKV( "MapMetadata" );
		if ( !pKV->LoadFromFile( filesystem, szPath, "MOD" ) )
		{
			Warning( "Couldn't parse map metadata %s\n", szPath );
			continue;
		}

		m_dictLoose.Insert( szMapName, new CTFMapMetadata( szMapName, EMapMetadataSource::Loose, pKV ) );
	}
	filesystem->FindClose( hFind );

	DevMsg( "Loaded metadata for %d maps\n", m_dictLoose.Count() );
}

//-----------------------------------------------------------------------------
void CTFMapMetadataSystem::LoadCurrentMapFile( const char *pszMapName )
{
	delete m_pCurrentMapPacked;
	m_pCurrentMapPacked = nullptr;

	if ( !pszMapName || !*pszMapName )
		return;

	char szMapName[MAX_PATH];
	CleanMapName( pszMapName, szMapName, sizeof( szMapName ) );

	// A loose file takes priority
	if ( m_dictLoose.HasElement( szMapName ) )
		return;

	char szPath[MAX_PATH];
	V_snprintf( szPath, sizeof( szPath ), MAP_METADATA_DIR "/%s" MAP_METADATA_SUFFIX, szMapName );

	KeyValuesAD pKV( "MapMetadata" );
	if ( !pKV->LoadFromFile( filesystem, szPath, "BSP" ) && !pKV->LoadFromFile( filesystem, MAP_METADATA_PACKED_FILE, "BSP" ) )
		return;

	m_pCurrentMapPacked = new CTFMapMetadata( szMapName, EMapMetadataSource::BSP, pKV );
	DevMsg( "Loaded map metadata packed into %s\n", szMapName );
}

//-----------------------------------------------------------------------------
void CTFMapMetadataSystem::Reload()
{
	LoadLooseFiles();
	LoadCurrentMapFile( MapName() );
}

//-----------------------------------------------------------------------------
const CTFMapMetadata *CTFMapMetadataSystem::Find( const char *pszMapName ) const
{
	if ( !pszMapName || !*pszMapName )
		return nullptr;

	char szMapName[MAX_PATH];
	CleanMapName( pszMapName, szMapName, sizeof( szMapName ) );

	int iIndex = m_dictLoose.Find( szMapName );
	if ( m_dictLoose.IsValidIndex( iIndex ) )
		return m_dictLoose[iIndex];

	if ( m_pCurrentMapPacked && !V_stricmp( m_pCurrentMapPacked->GetMapName(), szMapName ) )
		return m_pCurrentMapPacked;

	return nullptr;
}

//-----------------------------------------------------------------------------
const CTFMapMetadata *CTFMapMetadataSystem::FindByDefIndex( MapDefIndex_t unDefIndex ) const
{
	FOR_EACH_DICT_FAST( m_dictLoose, i )
	{
		if ( m_dictLoose[i]->HasDefIndex() && m_dictLoose[i]->GetDefIndex() == unDefIndex )
			return m_dictLoose[i];
	}

	return nullptr;
}

//-----------------------------------------------------------------------------
void CTFMapMetadataSystem::GetAll( CUtlVector< const CTFMapMetadata * > &vecOut ) const
{
	vecOut.RemoveAll();
	vecOut.EnsureCapacity( m_dictLoose.Count() + 1 );

	FOR_EACH_DICT_FAST( m_dictLoose, i )
	{
		vecOut.AddToTail( m_dictLoose[i] );
	}

	if ( m_pCurrentMapPacked )
	{
		vecOut.AddToTail( m_pCurrentMapPacked );
	}
}

//-----------------------------------------------------------------------------
#ifdef CLIENT_DLL
#define MAP_METADATA_COMMAND( name ) "cl_" name
#else
#define MAP_METADATA_COMMAND( name ) name
#endif

static void MapMetadataDump( const CCommand &args )
{
	if ( args.ArgC() > 1 )
	{
		const CTFMapMetadata *pMetadata = TFMapMetadata()->Find( args[1] );
		if ( pMetadata )
		{
			pMetadata->Dump();
		}
		else
		{
			Msg( "No metadata for %s\n", args[1] );
		}
		return;
	}

	CUtlVector< const CTFMapMetadata * > vecAll;
	TFMapMetadata()->GetAll( vecAll );
	FOR_EACH_VEC( vecAll, i )
	{
		Msg( "%s%s\n", vecAll[i]->GetMapName(), vecAll[i]->GetSource() == EMapMetadataSource::BSP ? " (packed)" : "" );
	}
	Msg( "%d maps\n", vecAll.Count() );
}
static ConCommand tf_map_metadata_dump( MAP_METADATA_COMMAND( "tf_map_metadata_dump" ), MapMetadataDump,
	"Lists maps with metadata, or prints one map's metadata", FCVAR_NONE );

static void MapMetadataReload( const CCommand &args )
{
	TFMapMetadata()->Reload();
}
static ConCommand tf_map_metadata_reload( MAP_METADATA_COMMAND( "tf_map_metadata_reload" ), MapMetadataReload,
	"Rereads map metadata files", FCVAR_CHEAT );
