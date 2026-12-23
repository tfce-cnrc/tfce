//
// Purpose: Loadouts as they're saved to disk
//
//=============================================================================

#include "cbase.h"
#include "tf_loadout_storage.h"
#include "game_item_schema.h"
#include "KeyValues.h"
#include "filesystem.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void SSavedItemRef::Reset()
{
	m_unDefIndex = INVALID_ITEM_DEF_INDEX;
	m_strName.Clear();
}

void SSavedItemRef::Set( item_definition_index_t unDefIndex )
{
	Reset();
	m_unDefIndex = unDefIndex;
	(void)AddMissingName();
}

//-----------------------------------------------------------------------------
// Purpose: An index whose name differs belongs to a different item. The item
//			isn't looked for under other indices, since one that was moved was
//			changed on purpose.
//-----------------------------------------------------------------------------
const CTFItemDefinition *SSavedItemRef::Resolve() const
{
	if ( IsEmpty() )
		return nullptr;

	const CTFItemDefinition *pDef = GetItemSchema()->GetTFItemDefinition( m_unDefIndex );
	if ( !pDef )
		return nullptr;

	if ( !m_strName.IsEmpty() && V_strcmp( m_strName.Get(), pDef->GetDefinitionName() ) != 0 )
		return nullptr;

	return pDef;
}

item_definition_index_t SSavedItemRef::ResolveIndex() const
{
	return Resolve() ? m_unDefIndex : INVALID_ITEM_DEF_INDEX;
}

bool SSavedItemRef::AddMissingName()
{
	if ( !m_strName.IsEmpty() )
		return false;

	const CTFItemDefinition *pDef = Resolve();
	if ( !pDef )
		return false;

	m_strName = pDef->GetDefinitionName();
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: An optional reference stored next to other keys, as "<key>" and "<key>_name"
//-----------------------------------------------------------------------------
static void ReadItemRef( KeyValues *pKV, const char *pszKey, SSavedItemRef &ref )
{
	ref.m_unDefIndex = (item_definition_index_t)pKV->GetInt( pszKey, INVALID_ITEM_DEF_INDEX );
	ref.m_strName = pKV->GetString( CFmtStr( "%s_name", pszKey ) );
}

static void WriteItemRef( KeyValues *pKV, const char *pszKey, const SSavedItemRef &ref )
{
	if ( ref.IsEmpty() )
		return;

	pKV->SetInt( pszKey, ref.m_unDefIndex );
	pKV->SetString( CFmtStr( "%s_name", pszKey ), ref.m_strName.Get() );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CTFSavedLoadout::CTFSavedLoadout()
{
	m_mapCustomizations.SetLessFunc( DefLessFunc( item_definition_index_t ) );
	memset( m_ActivePreset, 0, sizeof( m_ActivePreset ) );
}

void CTFSavedLoadout::ResetPicks()
{
	memset( m_ActivePreset, 0, sizeof( m_ActivePreset ) );
	m_mapCustomizations.RemoveAll();

	for ( auto &preset : m_Picks )
	{
		for ( auto &classPicks : preset )
		{
			for ( SSavedItemRef &pick : classPicks )
			{
				pick.Reset();
			}
		}
	}
}

void CTFSavedLoadout::CopyPicksFrom( const CTFSavedLoadout &other )
{
	if ( &other == this )
		return;

	ResetPicks();
	V_memcpy( m_ActivePreset, other.m_ActivePreset, sizeof( m_ActivePreset ) );

	for ( int iPreset = 0; iPreset < ARRAYSIZE( m_Picks ); iPreset++ )
	{
		for ( int iClass = 0; iClass < TF_CLASS_COUNT; iClass++ )
		{
			for ( int iSlot = 0; iSlot < CLASS_LOADOUT_POSITION_COUNT; iSlot++ )
			{
				m_Picks[iPreset][iClass][iSlot] = other.m_Picks[iPreset][iClass][iSlot];
			}
		}
	}

	FOR_EACH_MAP_FAST( other.m_mapCustomizations, i )
	{
		m_mapCustomizations.Insert( other.m_mapCustomizations.Key( i ), other.m_mapCustomizations[i] );
	}
}

void CTFSavedLoadout::Reset( const char *pszFile )
{
	ResetPicks();
	m_Server = SLoadoutServerInfo();
	m_Schema = SLoadoutSchemaInfo();
	m_bEdited = false;
	m_strFile = pszFile;
}

//-----------------------------------------------------------------------------
// Purpose: Reads everything the file has, whether or not the current schema has
//			the items, so saving the loadout again never loses picks
//-----------------------------------------------------------------------------
bool CTFSavedLoadout::Load( const char *pszFile )
{
	Reset( pszFile );

	KeyValues::AutoDelete pLoadoutKV( "loadout" );
	pLoadoutKV->UsesEscapeSequences( true );
	if ( !g_pFullFileSystem || !pLoadoutKV->LoadFromFile( g_pFullFileSystem, pszFile, "MOD" ) )
		return false;

	KeyValues *pServerKV = pLoadoutKV->FindKey( "server" );
	if ( pServerKV )
	{
		m_Server.m_strName = pServerKV->GetString( "name" );
		m_Server.m_strAddress = pServerKV->GetString( "address" );
		m_Server.m_unLastJoined = (uint32)pServerKV->GetInt( "last_joined" );
	}

	KeyValues *pSchemaKV = pLoadoutKV->FindKey( "schema" );
	if ( pSchemaKV )
	{
		m_Schema.m_bCustom = FStrEq( pSchemaKV->GetString( "source" ), "custom" );
		m_Schema.m_strDigest = pSchemaKV->GetString( "digest" );
		m_Schema.m_unVersion = (uint32)strtoul( pSchemaKV->GetString( "version" ), nullptr, 16 );
	}

	m_bEdited = pLoadoutKV->GetBool( "edited" );

	KeyValues *pActivePresetKV = pLoadoutKV->FindKey( "active_preset" );
	for ( int iClass = TF_FIRST_NORMAL_CLASS; iClass < TF_LAST_NORMAL_CLASS; iClass++ )
	{
		const int iPreset = pActivePresetKV ? pActivePresetKV->GetInt( g_aPlayerClassNames_NonLocalized[iClass] ) : 0;
		m_ActivePreset[iClass] = ( iPreset >= 0 && iPreset < ARRAYSIZE( m_Picks ) ) ? iPreset : 0;
	}

	KeyValues *pPresetsKV = pLoadoutKV->FindKey( "presets" );
	for ( int iPreset = 0; pPresetsKV && iPreset < ARRAYSIZE( m_Picks ); iPreset++ )
	{
		KeyValues *pPresetKV = pPresetsKV->FindKey( CNumStr( iPreset ) );
		if ( !pPresetKV )
			continue;

		FOR_EACH_TRUE_SUBKEY( pPresetKV, pClassKV )
		{
			const int iClass = GetClassIndexFromString( pClassKV->GetName(), TF_LAST_NORMAL_CLASS );
			if ( iClass < TF_FIRST_NORMAL_CLASS || iClass >= TF_LAST_NORMAL_CLASS )
				continue;

			FOR_EACH_SUBKEY( pClassKV, pSlotKV )
			{
				const int iSlot = V_atoi( pSlotKV->GetName() );
				if ( iSlot < 0 || iSlot >= CLASS_LOADOUT_POSITION_COUNT )
					continue;

				SSavedItemRef &pick = m_Picks[iPreset][iClass][iSlot];
				if ( pSlotKV->GetFirstSubKey() )
				{
					pick.m_unDefIndex = (item_definition_index_t)pSlotKV->GetInt( "def", INVALID_ITEM_DEF_INDEX );
					pick.m_strName = pSlotKV->GetString( "name" );
				}
				else
				{
					pick.m_unDefIndex = (item_definition_index_t)pSlotKV->GetInt( nullptr, INVALID_ITEM_DEF_INDEX );
				}
			}
		}
	}

	KeyValues *pCustomizationsKV = pLoadoutKV->FindKey( "customizations" );
	if ( pCustomizationsKV )
	{
		FOR_EACH_TRUE_SUBKEY( pCustomizationsKV, pItemKV )
		{
			SSavedCustomization saved;
			saved.m_Item.m_unDefIndex = (item_definition_index_t)V_atoi( pItemKV->GetName() );
			saved.m_Item.m_strName = pItemKV->GetString( "name" );
			ReadItemRef( pItemKV, "variant", saved.m_Variant );
			ReadItemRef( pItemKV, "paint", saved.m_Paint );
			TF_ReadCustomizationFromKV( pItemKV, saved.m_Custom );
			m_mapCustomizations.InsertOrReplace( saved.m_Item.m_unDefIndex, saved );
		}
	}

	return true;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CTFSavedLoadout::Save() const
{
	if ( IsTemporary() )
		return true;

	if ( !g_pFullFileSystem )
		return false;

	KeyValues::AutoDelete pLoadoutKV( "loadout" );
	pLoadoutKV->UsesEscapeSequences( true );

	if ( !IsDefault() )
	{
		KeyValues *pServerKV = pLoadoutKV->FindKey( "server", true );
		pServerKV->SetString( "name", m_Server.m_strName.Get() );
		pServerKV->SetString( "address", m_Server.m_strAddress.Get() );
		pServerKV->SetInt( "last_joined", (int)m_Server.m_unLastJoined );
	}

	KeyValues *pSchemaKV = pLoadoutKV->FindKey( "schema", true );
	pSchemaKV->SetString( "source", m_Schema.m_bCustom ? "custom" : "default" );
	pSchemaKV->SetString( "digest", m_Schema.m_strDigest.Get() );
	pSchemaKV->SetString( "version", CFmtStr( "%08X", m_Schema.m_unVersion ) );

	pLoadoutKV->SetBool( "edited", m_bEdited );

	KeyValues *pActivePresetKV = pLoadoutKV->FindKey( "active_preset", true );
	for ( int iClass = TF_FIRST_NORMAL_CLASS; iClass < TF_LAST_NORMAL_CLASS; iClass++ )
	{
		pActivePresetKV->SetInt( g_aPlayerClassNames_NonLocalized[iClass], m_ActivePreset[iClass] );
	}

	KeyValues *pPresetsKV = pLoadoutKV->FindKey( "presets", true );
	for ( int iPreset = 0; iPreset < ARRAYSIZE( m_Picks ); iPreset++ )
	{
		KeyValues *pPresetKV = pPresetsKV->FindKey( CNumStr( iPreset ), true );
		for ( int iClass = TF_FIRST_NORMAL_CLASS; iClass < TF_LAST_NORMAL_CLASS; iClass++ )
		{
			KeyValues *pClassKV = pPresetKV->FindKey( g_aPlayerClassNames_NonLocalized[iClass], true );
			for ( int iSlot = 0; iSlot < CLASS_LOADOUT_POSITION_COUNT; iSlot++ )
			{
				const SSavedItemRef &pick = m_Picks[iPreset][iClass][iSlot];
				if ( pick.IsEmpty() )
					continue;

				KeyValues *pSlotKV = pClassKV->FindKey( CNumStr( iSlot ), true );
				pSlotKV->SetInt( "def", pick.m_unDefIndex );
				pSlotKV->SetString( "name", pick.m_strName.Get() );
			}
		}
	}

	KeyValues *pCustomizationsKV = pLoadoutKV->FindKey( "customizations", true );
	FOR_EACH_MAP( m_mapCustomizations, i )
	{
		const SSavedCustomization &saved = m_mapCustomizations[i];
		KeyValues *pItemKV = pCustomizationsKV->FindKey( CNumStr( saved.m_Item.m_unDefIndex ), true );
		pItemKV->SetString( "name", saved.m_Item.m_strName.Get() );
		TF_WriteCustomizationToKV( saved.m_Custom, pItemKV );
		WriteItemRef( pItemKV, "variant", saved.m_Variant );
		WriteItemRef( pItemKV, "paint", saved.m_Paint );
	}

	char szDir[ MAX_PATH ];
	V_ExtractFilePath( GetFile(), szDir, sizeof( szDir ) );
	V_StripTrailingSlash( szDir );
	g_pFullFileSystem->CreateDirHierarchy( szDir, "MOD" );
	return pLoadoutKV->SaveToFile( g_pFullFileSystem, GetFile(), "MOD" );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CTFSavedLoadout::AddMissingNames()
{
	bool bChanged = false;

	for ( auto &preset : m_Picks )
	{
		for ( auto &classPicks : preset )
		{
			for ( SSavedItemRef &pick : classPicks )
			{
				bChanged |= pick.AddMissingName();
			}
		}
	}

	FOR_EACH_MAP_FAST( m_mapCustomizations, i )
	{
		SSavedCustomization &saved = m_mapCustomizations[i];
		bChanged |= saved.m_Item.AddMissingName();
		bChanged |= saved.m_Variant.AddMissingName();
		bChanged |= saved.m_Paint.AddMissingName();
	}

	return bChanged;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CTFSavedLoadout::IsEmpty() const
{
	for ( const auto &preset : m_Picks )
	{
		for ( const auto &pickClass : preset )
		{
			for ( const SSavedItemRef &pick : pickClass )
			{
				if ( !pick.IsEmpty() )
					return false;
			}
		}
	}

	return m_mapCustomizations.Count() == 0;
}

//-----------------------------------------------------------------------------
// Purpose: Counts items that are missing or renamed, and ones that no longer
//			fit the class or slot they were picked for
//-----------------------------------------------------------------------------
int CTFSavedLoadout::CountUnmatchedItems() const
{
	CUtlVector< item_definition_index_t > vecUnmatched;
	for ( const auto &preset : m_Picks )
	{
		for ( int iClass = TF_FIRST_NORMAL_CLASS; iClass < TF_LAST_NORMAL_CLASS; iClass++ )
		{
			for ( int iSlot = 0; iSlot < CLASS_LOADOUT_POSITION_COUNT; iSlot++ )
			{
				const SSavedItemRef &pick = preset[iClass][iSlot];
				if ( pick.IsEmpty() || vecUnmatched.HasElement( pick.m_unDefIndex ) )
					continue;

				SLoadoutEntry entry;
				entry.m_unDefIndex = pick.m_unDefIndex;
				if ( !pick.Resolve() || !TF_ValidateLoadoutEntry( iClass, iSlot, entry ) )
				{
					vecUnmatched.AddToTail( pick.m_unDefIndex );
				}
			}
		}
	}

	return vecUnmatched.Count();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
SLoadoutCustomization CTFSavedLoadout::GetCustomization( item_definition_index_t unDefIndex ) const
{
	const auto idx = m_mapCustomizations.Find( unDefIndex );
	if ( idx == m_mapCustomizations.InvalidIndex() )
		return SLoadoutCustomization();

	const SSavedCustomization &saved = m_mapCustomizations[idx];
	const CTFItemDefinition *pDef = saved.m_Item.Resolve();
	if ( !pDef )
		return SLoadoutCustomization();

	SLoadoutCustomization custom = saved.m_Custom;
	custom.m_unVariantDef = saved.m_Variant.ResolveIndex();
	custom.m_unPaintDef = saved.m_Paint.ResolveIndex();
	TF_SanitizeCustomization( pDef, custom );
	return custom;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFSavedLoadout::SetCustomization( item_definition_index_t unDefIndex, const SLoadoutCustomization &custom )
{
	if ( custom.IsDefault() )
	{
		m_mapCustomizations.Remove( unDefIndex );
		return;
	}

	SSavedCustomization saved;
	saved.m_Item.Set( unDefIndex );
	saved.m_Variant.Set( custom.m_unVariantDef );
	saved.m_Paint.Set( custom.m_unPaintDef );
	saved.m_Custom = custom;
	m_mapCustomizations.InsertOrReplace( unDefIndex, saved );
}
