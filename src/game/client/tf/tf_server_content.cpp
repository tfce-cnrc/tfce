//
// Purpose: Keeps track of what we downloaded from servers, and deletes what
//			isn't used anymore
//
//=============================================================================

#include "cbase.h"
#include "tf_server_content.h"
#include "tf_item_schema_network.h"
#include "tf_loadout_storage.h"
#include "tf_server_loadouts.h"
#include "networkstringtable_clientdll.h"
#include "filesystem.h"
#include <time.h>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define SERVER_CONTENT_FILE		"cache/server_content.txt"
#define DOWNLOAD_PATH_ID		"download"		// Search path that the engine saves downloads to
#define MAP_DIR					"maps/"

static ConVar tf_server_content_evict_days( "tf_server_content_evict_days", "30", FCVAR_ARCHIVE, "Days until unused downloads from servers can be deleted.", true, 0, false, 0 );
static ConVar tf_server_content_evict_servers( "tf_server_content_evict_servers", "10", FCVAR_ARCHIVE, "Other servers to join until unused downloads from servers can be deleted.", true, 0, false, 0 );

static CTFServerContent s_ServerContent;

CTFServerContent &TFServerContent()
{
	return s_ServerContent;
}

static bool NameLessFunc( const CUtlString &strA, const CUtlString &strB )
{
	return V_strcmp( strA.Get(), strB.Get() ) < 0;
}

static bool DigestLessFunc( const CUtlString &strA, const CUtlString &strB )
{
	return V_stricmp( strA.Get(), strB.Get() ) < 0;
}

//-----------------------------------------------------------------------------
// Purpose: Gets where a file that a server had us download is, relative to the
//			download folder. Returns false for anything that could be elsewhere.
//-----------------------------------------------------------------------------
static bool GetDownloadedFile( const char *pszPath, char *pszFile, int nSize )
{
	char szPath[ MAX_PATH ];
	const int nLength = V_strlen( pszPath );
	if ( nLength == 0 || nLength >= (int)sizeof( szPath ) || nLength >= nSize )
		return false;

	V_strcpy_safe( szPath, pszPath );
	for ( char *pch = szPath; *pch; pch++ )
	{
		// Drive letters, streams, wildcards and control characters
		if ( (unsigned char)*pch < ' ' || V_strchr( ":*?\"<>|", *pch ) )
			return false;
		if ( *pch == '\\' )
		{
			*pch = '/';
		}
	}

	// Every folder and the file itself need a real name, with more than the dots and spaces
	// that Windows would ignore. This also rules out absolute paths.
	const char *pszName = szPath;
	while ( true )
	{
		const char *pszEnd = V_strchr( pszName, '/' );
		const int nNameLength = pszEnd ? pszEnd - pszName : V_strlen( pszName );
		if ( (int)strspn( pszName, ". " ) >= nNameLength )
			return false;
		if ( !pszEnd )
			break;
		pszName = pszEnd + 1;
	}

	if ( !V_RemoveDotSlashes( szPath, '/' ) )
		return false;

	V_strncpy( pszFile, szPath, nSize );
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Gets the cache file of a schema, relative to the mod folder
//-----------------------------------------------------------------------------
static bool GetSchemaFile( const char *pszDigest, char *pszFile, int nSize )
{
	if ( V_strlen( pszDigest ) != TF_ITEM_SCHEMA_DIGEST_SIZE * 2 )
		return false;

	for ( const char *pch = pszDigest; *pch; pch++ )
	{
		if ( !V_isxdigit( *pch ) )
			return false;
	}

	V_snprintf( pszFile, nSize, TF_ITEM_SCHEMA_CACHE_DIR "/%s.lzma", pszDigest );
	return true;
}

static bool FileExists( const char *pszFile, const char *pszPathID )
{
	return g_pFullFileSystem->FileExists( pszFile, pszPathID ) && !g_pFullFileSystem->IsDirectory( pszFile, pszPathID );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
static void DeleteUnusedFile( const char *pszFile, const char *pszPathID )
{
	// Without such a search path, the file system would delete from the mod folder instead
	if ( !FileExists( pszFile, pszPathID ) )
		return;

	Msg( "Deleting %s, which no server used recently.\n", pszFile );
	g_pFullFileSystem->RemoveFile( pszFile, pszPathID );
}

//-----------------------------------------------------------------------------
// Purpose: The name a server goes by in our records, from its loadout file
//-----------------------------------------------------------------------------
static CUtlString GetServerName( const char *pszLoadoutFile )
{
	char szName[ MAX_PATH ];
	V_strcpy_safe( szName, V_UnqualifiedFileName( pszLoadoutFile ) );
	char *pszExtension = V_strrchr( szName, '.' );
	if ( pszExtension )
	{
		*pszExtension = '\0';
	}
	return CUtlString( szName );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CTFServerContent::CTFServerContent()
	: CAutoGameSystem( "CTFServerContent" )
	, m_mapSchemas( DigestLessFunc )
	, m_mapFiles( NameLessFunc )
	, m_mapServers( NameLessFunc )
{
}

bool CTFServerContent::Init()
{
	Load();
	return true;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFServerContent::Load()
{
	m_mapSchemas.RemoveAll();
	m_mapFiles.PurgeAndDeleteElements();
	m_mapServers.RemoveAll();

	KeyValues::AutoDelete pFileKV( "server_content" );
	pFileKV->UsesEscapeSequences( true );
	if ( !pFileKV->LoadFromFile( g_pFullFileSystem, SERVER_CONTENT_FILE, "MOD" ) )
		return;

	KeyValues *pSchemasKV = pFileKV->FindKey( "schemas" );
	if ( pSchemasKV )
	{
		FOR_EACH_TRUE_SUBKEY( pSchemasKV, pSchemaKV )
		{
			SCachedItemSchema schema;
			schema.m_unVersion = (uint32)strtoul( pSchemaKV->GetString( "version" ), nullptr, 16 );
			schema.m_unCompressedSize = (uint32)pSchemaKV->GetInt( "size" );
			schema.m_nLayout = pSchemaKV->GetInt( "layout" );
			schema.m_unLastUsed = (uint32)pSchemaKV->GetInt( "last_used" );
			m_mapSchemas.InsertOrReplace( CUtlString( pSchemaKV->GetName() ), schema );
		}
	}

	KeyValues *pServersKV = pFileKV->FindKey( "servers" );
	if ( pServersKV )
	{
		FOR_EACH_VALUE( pServersKV, pServerKV )
		{
			m_mapServers.InsertOrReplace( CUtlString( pServerKV->GetName() ), (uint32)pServerKV->GetInt() );
		}
	}

	KeyValues *pFilesKV = pFileKV->FindKey( "files" );
	if ( pFilesKV )
	{
		FOR_EACH_TRUE_SUBKEY( pFilesKV, pDownloadKV )
		{
			const CUtlString strPath( pDownloadKV->GetString( "path" ) );
			if ( m_mapFiles.IsValidIndex( m_mapFiles.Find( strPath ) ) )
				continue;

			auto *pFile = new SDownloadedFile();
			pFile->m_unLastUsed = (uint32)pDownloadKV->GetInt( "last_used" );
			FOR_EACH_VALUE( pDownloadKV, pValueKV )
			{
				if ( FStrEq( pValueKV->GetName(), "server" ) )
				{
					pFile->m_vecServers.AddToTail( CUtlString( pValueKV->GetString() ) );
				}
			}
			m_mapFiles.Insert( strPath, pFile );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFServerContent::Save() const
{
	KeyValues::AutoDelete pFileKV( "server_content" );
	pFileKV->UsesEscapeSequences( true );

	KeyValues *pSchemasKV = pFileKV->FindKey( "schemas", true );
	FOR_EACH_MAP( m_mapSchemas, i )
	{
		const SCachedItemSchema &schema = m_mapSchemas[i];
		KeyValues *pSchemaKV = pSchemasKV->CreateNewKey();
		pSchemaKV->SetName( m_mapSchemas.Key( i ).Get() );
		pSchemaKV->SetString( "version", CFmtStr( "%08X", schema.m_unVersion ) );
		pSchemaKV->SetInt( "size", (int)schema.m_unCompressedSize );
		pSchemaKV->SetInt( "layout", schema.m_nLayout );
		pSchemaKV->SetInt( "last_used", (int)schema.m_unLastUsed );
	}

	KeyValues *pServersKV = pFileKV->FindKey( "servers", true );
	FOR_EACH_MAP( m_mapServers, i )
	{
		pServersKV->SetInt( m_mapServers.Key( i ).Get(), (int)m_mapServers[i] );
	}

	KeyValues *pFilesKV = pFileKV->FindKey( "files", true );
	FOR_EACH_MAP( m_mapFiles, i )
	{
		KeyValues *pDownloadKV = pFilesKV->CreateNewKey();
		pDownloadKV->SetName( "file" );
		pDownloadKV->SetString( "path", m_mapFiles.Key( i ).Get() );
		pDownloadKV->SetInt( "last_used", (int)m_mapFiles[i]->m_unLastUsed );
		for ( const CUtlString &strServer : m_mapFiles[i]->m_vecServers )
		{
			KeyValues *pServerKV = pDownloadKV->CreateNewKey();
			pServerKV->SetName( "server" );
			pServerKV->SetStringValue( strServer.Get() );
		}
	}

	g_pFullFileSystem->CreateDirHierarchy( "cache", "MOD" );
	if ( !pFileKV->SaveToFile( g_pFullFileSystem, SERVER_CONTENT_FILE, "MOD" ) )
	{
		Warning( "Unable to save %s.\n", SERVER_CONTENT_FILE );
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFServerContent::OnItemSchemaUsed( const SItemSchemaNetHeader &header )
{
	char szDigest[ TF_ITEM_SCHEMA_DIGEST_STRING_SIZE ];
	V_binarytohex( header.m_rgubDigest, sizeof( header.m_rgubDigest ), szDigest, sizeof( szDigest ) );

	SCachedItemSchema schema;
	schema.m_unVersion = header.m_unVersion;
	schema.m_unCompressedSize = header.m_unCompressedSize;
	schema.m_nLayout = TF_ITEM_SCHEMA_LAYOUT;
	schema.m_unLastUsed = (uint32)time( nullptr );
	m_mapSchemas.InsertOrReplace( CUtlString( szDigest ), schema );
	Save();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFServerContent::OnServerJoined( const char *pszLoadoutFile )
{
	const CUtlString strServer = GetServerName( pszLoadoutFile );
	const auto unNow = (uint32)time( nullptr );
	m_mapServers.InsertOrReplace( strServer, unNow );

	// The engine's list of files for us to download. Its name depends on how the engine was built.
	INetworkStringTable *pTable = networkstringtable->FindTable( "downloadables" );
	if ( !pTable )
	{
		pTable = networkstringtable->FindTable( ":downloadables" );
	}
	if ( pTable )
	{
		for ( int i = 0; i < pTable->GetNumStrings(); i++ )
		{
			RecordFile( pTable->GetString( i ), strServer, unNow );
		}
	}
	RecordFile( engine->GetLevelName(), strServer, unNow );

	m_bCanHaveUnused = true;
	Save();
}

//-----------------------------------------------------------------------------
// Purpose: Records a file as used by a server, if it's one we downloaded
//-----------------------------------------------------------------------------
void CTFServerContent::RecordFile( const char *pszPath, const CUtlString &strServer, uint32 unNow )
{
	char szFile[ MAX_PATH ];
	if ( !pszPath || !GetDownloadedFile( pszPath, szFile, sizeof( szFile ) ) || !FileExists( szFile, DOWNLOAD_PATH_ID ) )
		return;

	const CUtlString strPath( szFile );
	int nFile = m_mapFiles.Find( strPath );
	if ( !m_mapFiles.IsValidIndex( nFile ) )
	{
		nFile = m_mapFiles.Insert( strPath, new SDownloadedFile() );
	}

	SDownloadedFile *pFile = m_mapFiles[nFile];
	pFile->m_unLastUsed = unNow;
	if ( !pFile->m_vecServers.HasElement( strServer ) )
	{
		pFile->m_vecServers.AddToTail( strServer );
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
const SCachedItemSchema *CTFServerContent::FindItemSchema( const char *pszDigest ) const
{
	const int i = m_mapSchemas.Find( CUtlString( pszDigest ) );
	return m_mapSchemas.IsValidIndex( i ) ? &m_mapSchemas[i] : nullptr;
}

//-----------------------------------------------------------------------------
// Purpose: Starts keeping track of cached schemas we have no record of
//-----------------------------------------------------------------------------
void CTFServerContent::AdoptItemSchemas()
{
	FileFindHandle_t hFind;
	for ( const char *pszName = g_pFullFileSystem->FindFirstEx( TF_ITEM_SCHEMA_CACHE_DIR "/*.*", "MOD", &hFind ); pszName; pszName = g_pFullFileSystem->FindNext( hFind ) )
	{
		char szFile[ MAX_PATH ];
		const CUtlString strDigest = GetServerName( pszName );
		if ( !FStrEq( V_GetFileExtensionSafe( pszName ), "lzma" ) || !GetSchemaFile( strDigest.Get(), szFile, sizeof( szFile ) ) || FindItemSchema( strDigest.Get() ) )
			continue;

		SCachedItemSchema schema;
		schema.m_unLastUsed = (uint32)time( nullptr );
		m_mapSchemas.Insert( strDigest, schema );
	}
	g_pFullFileSystem->FindClose( hFind );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFServerContent::ForgetMissingContent()
{
	char szFile[ MAX_PATH ];

	CUtlVector< CUtlString > vecMissing;
	FOR_EACH_MAP( m_mapSchemas, i )
	{
		if ( !GetSchemaFile( m_mapSchemas.Key( i ).Get(), szFile, sizeof( szFile ) ) || !FileExists( szFile, "MOD" ) )
		{
			vecMissing.AddToTail( m_mapSchemas.Key( i ) );
		}
	}
	for ( const CUtlString &strDigest : vecMissing )
	{
		m_mapSchemas.Remove( strDigest );
	}

	vecMissing.RemoveAll();
	FOR_EACH_MAP( m_mapFiles, i )
	{
		if ( !GetDownloadedFile( m_mapFiles.Key( i ).Get(), szFile, sizeof( szFile ) ) || !FileExists( szFile, DOWNLOAD_PATH_ID ) )
		{
			vecMissing.AddToTail( m_mapFiles.Key( i ) );
		}
	}
	for ( const CUtlString &strPath : vecMissing )
	{
		const int i = m_mapFiles.Find( strPath );
		delete m_mapFiles[i];
		m_mapFiles.RemoveAt( i );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Servers only count towards deleting something if we joined them after
//			it was last used
//-----------------------------------------------------------------------------
void CTFServerContent::ForgetOldServers()
{
	uint32 unOldestUse = (uint32)time( nullptr );
	FOR_EACH_MAP( m_mapSchemas, i )
	{
		unOldestUse = MIN( unOldestUse, m_mapSchemas[i].m_unLastUsed );
	}
	FOR_EACH_MAP( m_mapFiles, i )
	{
		unOldestUse = MIN( unOldestUse, m_mapFiles[i]->m_unLastUsed );
	}

	CUtlVector< CUtlString > vecOld;
	FOR_EACH_MAP( m_mapServers, i )
	{
		if ( m_mapServers[i] <= unOldestUse )
		{
			vecOld.AddToTail( m_mapServers.Key( i ) );
		}
	}
	for ( const CUtlString &strServer : vecOld )
	{
		m_mapServers.Remove( strServer );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Servers that use the content themselves don't count, since joining
//			them makes it used again
//-----------------------------------------------------------------------------
int CTFServerContent::CountServersJoinedSince( uint32 unTime ) const
{
	int nServers = 0;
	FOR_EACH_MAP( m_mapServers, i )
	{
		nServers += m_mapServers[i] > unTime;
	}
	return nServers;
}

//-----------------------------------------------------------------------------
// Purpose: Holders are loadouts that keep the content
//-----------------------------------------------------------------------------
bool CTFServerContent::IsUnused( const char *pszWhat, uint32 unLastUsed, const char *pszHolder, bool bDryRun ) const
{
	const auto unNow = (uint32)time( nullptr );
	const uint32 unDays = unNow > unLastUsed ? ( unNow - unLastUsed ) / ( 24 * 60 * 60 ) : 0;
	const int nServers = CountServersJoinedSince( unLastUsed );
	const bool bUnused = !pszHolder && (int)unDays >= tf_server_content_evict_days.GetInt() && nServers >= tf_server_content_evict_servers.GetInt();

	if ( bDryRun )
	{
		if ( pszHolder )
		{
			Msg( "Keep   %s (for the loadout %s)\n", pszWhat, pszHolder );
		}
		else
		{
			Msg( "%s %s (unused for %u days and %d other servers)\n", bUnused ? "Delete" : "Keep  ", pszWhat, unDays, nServers );
		}
	}
	return bUnused;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFServerContent::EvictAfterServer()
{
	if ( m_bCanHaveUnused )
	{
		m_bCanHaveUnused = false;
		Evict( false );
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFServerContent::Evict( bool bDryRun )
{
	AdoptItemSchemas();
	ForgetMissingContent();

	// Loadouts the player put work into, by the schema and server they're for
	CUtlVector< CUtlString > vecHeldSchemas, vecHeldServers;
	CUtlVector< CUtlString > vecLoadoutFiles;
	TFServerLoadouts().GetLoadoutFiles( vecLoadoutFiles );
	for ( const CUtlString &strFile : vecLoadoutFiles )
	{
		CTFSavedLoadout loadout;
		if ( loadout.Load( strFile.Get() ) && loadout.m_bEdited && loadout.m_Schema.m_bCustom && !loadout.IsEmpty() )
		{
			vecHeldSchemas.AddToTail( loadout.m_Schema.m_strDigest );
			vecHeldServers.AddToTail( GetServerName( strFile.Get() ) );
		}
	}

	CUtlVector< CUtlString > vecUnusedSchemas, vecUnusedDownloads;
	FOR_EACH_MAP( m_mapSchemas, i )
	{
		const char *pszHolder = nullptr;
		FOR_EACH_VEC( vecHeldSchemas, j )
		{
			if ( !V_stricmp( vecHeldSchemas[j].Get(), m_mapSchemas.Key( i ).Get() ) )
			{
				pszHolder = vecHeldServers[j].Get();
			}
		}

		char szFile[ MAX_PATH ];
		if ( GetSchemaFile( m_mapSchemas.Key( i ).Get(), szFile, sizeof( szFile ) ) && IsUnused( szFile, m_mapSchemas[i].m_unLastUsed, pszHolder, bDryRun ) )
		{
			vecUnusedSchemas.AddToTail( CUtlString( szFile ) );
		}
	}

	FOR_EACH_MAP( m_mapFiles, i )
	{
		const char *pszPath = m_mapFiles.Key( i ).Get();
		const char *pszHolder = nullptr;
		if ( V_strnicmp( pszPath, MAP_DIR, V_strlen( MAP_DIR ) ) )
		{
			for ( const CUtlString &strServer : vecHeldServers )
			{
				if ( m_mapFiles[i]->m_vecServers.HasElement( strServer ) )
				{
					pszHolder = strServer.Get();
				}
			}
		}

		char szFile[ MAX_PATH ];
		if ( GetDownloadedFile( pszPath, szFile, sizeof( szFile ) ) && IsUnused( szFile, m_mapFiles[i]->m_unLastUsed, pszHolder, bDryRun ) )
		{
			vecUnusedDownloads.AddToTail( CUtlString( szFile ) );
		}
	}

	if ( bDryRun )
	{
		Msg( "%d files would be deleted.\n", vecUnusedSchemas.Count() + vecUnusedDownloads.Count() );
		return;
	}

	for ( const CUtlString &strFile : vecUnusedSchemas )
	{
		DeleteUnusedFile( strFile.Get(), "MOD" );
	}
	for ( const CUtlString &strFile : vecUnusedDownloads )
	{
		DeleteUnusedFile( strFile.Get(), DOWNLOAD_PATH_ID );
	}

	// Files that couldn't be deleted are still there, and stay recorded
	ForgetMissingContent();
	ForgetOldServers();
	Save();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CON_COMMAND( tf_server_content_evict, "Deletes downloads from servers that weren't used recently. With \"dry\", only lists what would be deleted." )
{
	const bool bDryRun = args.ArgC() > 1 && !V_stricmp( args[1], "dry" );
	if ( args.ArgC() > 1 && !bDryRun )
	{
		Msg( "Usage: tf_server_content_evict [dry]\n" );
		return;
	}

	if ( !bDryRun && ( engine->IsConnected() || TFServerLoadouts().IsEditing() ) )
	{
		Msg( "Disconnect and close the loadout first.\n" );
		return;
	}

	TFServerContent().Evict( bDryRun );
}
