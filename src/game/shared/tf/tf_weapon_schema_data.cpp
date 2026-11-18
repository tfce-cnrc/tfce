//
// Purpose: Weapon data read from the item schema. See tf_weapon_schema_data.h.
//
//=============================================================================

#include "cbase.h"
#include "tf_weapon_schema_data.h"
#include "tf_weapon_parse.h"
#include "econ_item_system.h"
#include "econ_item_schema.h"
#include "KeyValues.h"
#include "utlstring.h"

#ifdef CLIENT_DLL
#include "weapons_resource.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
// Purpose: Every weapon info built from the schema, so it can be built again
//			when the schema reloads
//-----------------------------------------------------------------------------
struct SSchemaWeaponInfo
{
	CUtlString				m_strClassname;
	item_definition_index_t	m_unItemDefIndex;	// INVALID_ITEM_DEF_INDEX for the entity's own data
};

static CUtlVector< SSchemaWeaponInfo > g_vecSchemaWeaponInfos;
static uint32 g_unWeaponInfoSchemaGeneration = (uint32)-1;

//-----------------------------------------------------------------------------
// Purpose: Copy src's keys into dest, merging blocks key by key like prefabs do
//-----------------------------------------------------------------------------
static void MergeWeaponData( KeyValues *pDest, KeyValues *pSrc )
{
	FOR_EACH_SUBKEY( pSrc, pSubKey )
	{
		if ( pSubKey->GetFirstSubKey() )
		{
			KeyValues *pDestSubKey = pDest->FindKey( pSubKey->GetName(), true );
			MergeWeaponData( pDestSubKey, pSubKey );
		}
		else
		{
			pDest->SetString( pSubKey->GetName(), pSubKey->GetString() );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: The weapon_data block of the entity's prefab
//-----------------------------------------------------------------------------
static KeyValues *FindEntityWeaponData( const char *pszClassname )
{
	CFmtStr strPrefab( TF_WEAPON_SCRIPT_PREFAB_PREFIX "%s", pszClassname );
	KeyValues *pPrefab = GetItemSchema()->FindDefinitionPrefabByName( strPrefab );
	return pPrefab ? pPrefab->FindKey( "weapon_data" ) : NULL;
}

//-----------------------------------------------------------------------------
// Purpose: The weapon_data block of an item definition, through its prefabs
//-----------------------------------------------------------------------------
static KeyValues *FindItemWeaponData( item_definition_index_t unItemDefIndex )
{
	if ( unItemDefIndex == INVALID_ITEM_DEF_INDEX )
		return NULL;

	const CEconItemDefinition *pItemDef = GetItemSchema()->GetItemDefinition( unItemDefIndex );
	if ( !pItemDef )
		return NULL;

	KeyValues *pWeaponData = pItemDef->GetDefinitionKey( "weapon_data" );
	return ( pWeaponData && pWeaponData->GetFirstSubKey() ) ? pWeaponData : NULL;
}

//-----------------------------------------------------------------------------
// Purpose: Name of a weapon info in the weapon info database
//-----------------------------------------------------------------------------
static CUtlString WeaponInfoName( const char *pszClassname, item_definition_index_t unItemDefIndex )
{
	if ( unItemDefIndex == INVALID_ITEM_DEF_INDEX )
		return CUtlString( pszClassname );

	return CUtlString( CFmtStr( "%s#%d", pszClassname, unItemDefIndex ) );
}

//-----------------------------------------------------------------------------
// Purpose: Parse a weapon info from the schema. With bReparse, data parsed
//			before is replaced, otherwise it's kept.
//-----------------------------------------------------------------------------
static bool ParseWeaponInfo( const char *pszClassname, item_definition_index_t unItemDefIndex, bool bReparse, WEAPON_FILE_INFO_HANDLE *phWeaponInfo )
{
	CUtlString strName = WeaponInfoName( pszClassname, unItemDefIndex );

	if ( !bReparse )
	{
		WEAPON_FILE_INFO_HANDLE hWeaponInfo = LookupWeaponInfoSlot( strName );
		if ( hWeaponInfo != GetInvalidWeaponInfoHandle() && GetFileWeaponInfoFromHandle( hWeaponInfo )->bParsedScript )
		{
			*phWeaponInfo = hWeaponInfo;
			return GetFileWeaponInfoFromHandle( hWeaponInfo )->m_pSourceData != NULL;
		}

		SSchemaWeaponInfo &info = g_vecSchemaWeaponInfos[ g_vecSchemaWeaponInfos.AddToTail() ];
		info.m_strClassname = pszClassname;
		info.m_unItemDefIndex = unItemDefIndex;
	}

	KeyValues *pEntityData = FindEntityWeaponData( pszClassname );
	KeyValues *pWeaponData = pEntityData ? pEntityData->MakeCopy() : new KeyValues( "weapon_data" );
	if ( !pEntityData )
	{
		Warning( "No weapon data for %s, the item schema lacks a \"" TF_WEAPON_SCRIPT_PREFAB_PREFIX "%s\" prefab\n", pszClassname, pszClassname );
	}

	KeyValues *pItemData = FindItemWeaponData( unItemDefIndex );
	if ( pItemData )
	{
		MergeWeaponData( pWeaponData, pItemData );
	}

	*phWeaponInfo = RegisterWeaponInfoFromKeyValues( strName, pszClassname, pWeaponData, bReparse );
	pWeaponData->deleteThis();

	if ( !pEntityData )
	{
		// Empty data, like a missing weapon script leaves
		FileWeaponInfo_t *pWeaponInfo = GetFileWeaponInfoFromHandle( *phWeaponInfo );
		pWeaponInfo->m_pSourceData->deleteThis();
		pWeaponInfo->m_pSourceData = NULL;
		return false;
	}

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Parse everything again if the schema was reloaded
//-----------------------------------------------------------------------------
static void UpdateWeaponInfos()
{
	const uint32 unGeneration = GetItemSchema()->GetResetCount();
	if ( unGeneration == g_unWeaponInfoSchemaGeneration )
		return;

	const bool bReparse = g_unWeaponInfoSchemaGeneration != (uint32)-1;
	g_unWeaponInfoSchemaGeneration = unGeneration;
	if ( !bReparse )
		return;

	FOR_EACH_VEC( g_vecSchemaWeaponInfos, i )
	{
		WEAPON_FILE_INFO_HANDLE hWeaponInfo;
		ParseWeaponInfo( g_vecSchemaWeaponInfos[i].m_strClassname, g_vecSchemaWeaponInfos[i].m_unItemDefIndex, true, &hWeaponInfo );
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool TF_LoadWeaponInfo( const char *pszClassname, const CEconItemDefinition *pItemDef, WEAPON_FILE_INFO_HANDLE *phWeaponInfo )
{
	UpdateWeaponInfos();

	// Items that don't change anything share the entity's data
	item_definition_index_t unItemDefIndex = INVALID_ITEM_DEF_INDEX;
	if ( pItemDef && FindItemWeaponData( pItemDef->GetDefinitionIndex() ) )
	{
		unItemDefIndex = pItemDef->GetDefinitionIndex();
	}

	return ParseWeaponInfo( pszClassname, unItemDefIndex, false, phWeaponInfo );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CTFWeaponInfo *TF_GetWeaponInfo( const char *pszClassname, const CEconItemDefinition *pItemDef )
{
	if ( !pszClassname || !pszClassname[0] )
		return NULL;

	WEAPON_FILE_INFO_HANDLE hWeaponInfo;
	if ( !TF_LoadWeaponInfo( pszClassname, pItemDef, &hWeaponInfo ) )
		return NULL;

	return static_cast< CTFWeaponInfo * >( GetFileWeaponInfoFromHandle( hWeaponInfo ) );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void TF_PrecacheWeaponInfo()
{
	UpdateWeaponInfos();

	const int nPrefixLength = V_strlen( TF_WEAPON_SCRIPT_PREFAB_PREFIX );
	const CEconItemSchema::PrefabMap_t &prefabs = GetItemSchema()->GetPrefabMap();
	FOR_EACH_DICT_FAST( prefabs, i )
	{
		const char *pszPrefab = prefabs.GetElementName( i );
		if ( V_strnicmp( pszPrefab, TF_WEAPON_SCRIPT_PREFAB_PREFIX, nPrefixLength ) )
			continue;

		WEAPON_FILE_INFO_HANDLE hWeaponInfo;
		if ( TF_LoadWeaponInfo( pszPrefab + nPrefixLength, NULL, &hWeaponInfo ) )
		{
#ifdef CLIENT_DLL
			gWR.LoadWeaponSprites( hWeaponInfo );
#endif
		}
	}
}
