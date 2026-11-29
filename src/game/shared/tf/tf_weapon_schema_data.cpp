//
// Purpose: Weapon data read from the item schema. See tf_weapon_schema_data.h.
//
//=============================================================================

#include "cbase.h"
#include "tf_weapon_schema_data.h"
#include "tf_weapon_parse.h"
#include "tf_item_schema.h"
#include "tf_item_inventory.h"
#include "econ_item_system.h"
#include "KeyValues.h"
#include "utlstring.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// The weapon info of item definitions with no weapon data
#define TF_EMPTY_WEAPON_INFO_NAME	"weapon_data#none"

//-----------------------------------------------------------------------------
// Purpose: Every weapon info built from the schema, so it can be built again
//			when the schema reloads
//-----------------------------------------------------------------------------
struct SSchemaWeaponInfo
{
	item_definition_index_t	m_unItemDefIndex;
	int						m_iClass;			// TF_CLASS_UNDEFINED when it's the same for every class
};

static CUtlVector< SSchemaWeaponInfo > g_vecSchemaWeaponInfos;
static uint32 g_unWeaponInfoSchemaGeneration = (uint32)-1;

//-----------------------------------------------------------------------------
// Purpose: Is this key of weapon_data a player class block?
//-----------------------------------------------------------------------------
static int GetClassOfBlock( KeyValues *pKey )
{
	if ( !pKey->GetFirstSubKey() )
		return TF_CLASS_UNDEFINED;

	for ( int iClass = TF_FIRST_NORMAL_CLASS; iClass < TF_LAST_NORMAL_CLASS; ++iClass )
	{
		if ( !V_stricmp( pKey->GetName(), GetPlayerClassName( iClass ) ) )
			return iClass;
	}
	return TF_CLASS_UNDEFINED;
}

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
// Purpose: The weapon_data block of an item definition, through its prefabs
//-----------------------------------------------------------------------------
static KeyValues *FindItemWeaponData( item_definition_index_t unItemDefIndex )
{
	if ( unItemDefIndex == INVALID_ITEM_DEF_INDEX )
		return nullptr;

	const CEconItemDefinition *pItemDef = GetItemSchema()->GetItemDefinition( unItemDefIndex );
	if ( !pItemDef )
		return nullptr;

	KeyValues *pWeaponData = pItemDef->GetDefinitionKey( "weapon_data" );
	return ( pWeaponData && pWeaponData->GetFirstSubKey() ) ? pWeaponData : nullptr;
}

//-----------------------------------------------------------------------------
// Purpose: Does the weapon data have a block for any player class?
//-----------------------------------------------------------------------------
static bool HasClassBlocks( KeyValues *pWeaponData )
{
	FOR_EACH_TRUE_SUBKEY( pWeaponData, pSubKey )
	{
		if ( GetClassOfBlock( pSubKey ) != TF_CLASS_UNDEFINED )
			return true;
	}
	return false;
}

//-----------------------------------------------------------------------------
// Purpose: The player class whose block applies to an item definition spawned as
//			an entity: one the definition becomes that entity for, the owner's if
//			it's one of them
//-----------------------------------------------------------------------------
static int ChooseWeaponClass( const CEconItemDefinition *pItemDef, const char *pszEntityClassname, int iOwnerClass )
{
	if ( !pszEntityClassname )
		return iOwnerClass;

	const CTFItemDefinition *pTFItemDef = static_cast< const CTFItemDefinition * >( pItemDef );
	const char *pszItemClass = pItemDef->GetItemClass();
	int iFirstClass = TF_CLASS_UNDEFINED;
	for ( int iClass = TF_FIRST_NORMAL_CLASS; iClass < TF_LAST_NORMAL_CLASS; ++iClass )
	{
		if ( !pTFItemDef->CanBeUsedByClass( iClass ) )
			continue;

		const char *pszEntity = pszItemClass ? TranslateWeaponEntForClass( pszItemClass, iClass ) : nullptr;
		if ( !pszEntity || V_stricmp( pszEntity, pszEntityClassname ) )
			continue;

		if ( iClass == iOwnerClass )
			return iClass;

		if ( iFirstClass == TF_CLASS_UNDEFINED )
		{
			iFirstClass = iClass;
		}
	}
	return iFirstClass;
}

//-----------------------------------------------------------------------------
// Purpose: The entity an item definition becomes for a player class
//-----------------------------------------------------------------------------
static const char *GetWeaponEntity( const CEconItemDefinition *pItemDef, int iClass )
{
	const char *pszItemClass = pItemDef->GetItemClass() ? pItemDef->GetItemClass() : "";
	if ( iClass == TF_CLASS_UNDEFINED || !static_cast< const CTFItemDefinition * >( pItemDef )->CanBeUsedByClass( iClass ) )
		return pszItemClass;

	const char *pszEntity = TranslateWeaponEntForClass( pszItemClass, iClass );
	return pszEntity ? pszEntity : pszItemClass;
}

//-----------------------------------------------------------------------------
// Purpose: Name of a weapon info in the weapon info database
//-----------------------------------------------------------------------------
static CUtlString WeaponInfoName( item_definition_index_t unItemDefIndex, int iClass )
{
	if ( iClass == TF_CLASS_UNDEFINED )
		return CUtlString( CFmtStr( "item#%d", unItemDefIndex ) );

	return CUtlString( CFmtStr( "item#%d#%s", unItemDefIndex, GetPlayerClassName( iClass ) ) );
}

//-----------------------------------------------------------------------------
// Purpose: The weapon info of item definitions with no weapon data
//-----------------------------------------------------------------------------
static WEAPON_FILE_INFO_HANDLE GetEmptyWeaponInfo()
{
	WEAPON_FILE_INFO_HANDLE hWeaponInfo = LookupWeaponInfoSlot( TF_EMPTY_WEAPON_INFO_NAME );
	if ( hWeaponInfo != GetInvalidWeaponInfoHandle() )
		return hWeaponInfo;

	KeyValues *pEmpty = new KeyValues( "weapon_data" );
	hWeaponInfo = RegisterWeaponInfoFromKeyValues( TF_EMPTY_WEAPON_INFO_NAME, "", pEmpty, false );
	pEmpty->deleteThis();

	// Empty data, like a missing weapon script leaves
	FileWeaponInfo_t *pWeaponInfo = GetFileWeaponInfoFromHandle( hWeaponInfo );
	pWeaponInfo->m_pSourceData->deleteThis();
	pWeaponInfo->m_pSourceData = nullptr;
	return hWeaponInfo;
}

//-----------------------------------------------------------------------------
// Purpose: Parse a weapon info from the schema. With bReparse, data parsed
//			before is replaced, otherwise it's kept.
//-----------------------------------------------------------------------------
static bool ParseWeaponInfo( item_definition_index_t unItemDefIndex, int iClass, bool bReparse, WEAPON_FILE_INFO_HANDLE *phWeaponInfo )
{
	KeyValues *pItemData = FindItemWeaponData( unItemDefIndex );
	if ( !pItemData )
	{
		*phWeaponInfo = GetEmptyWeaponInfo();
		return false;
	}

	CUtlString strName = WeaponInfoName( unItemDefIndex, iClass );

	if ( !bReparse )
	{
		WEAPON_FILE_INFO_HANDLE hWeaponInfo = LookupWeaponInfoSlot( strName );
		if ( hWeaponInfo != GetInvalidWeaponInfoHandle() && GetFileWeaponInfoFromHandle( hWeaponInfo )->bParsedScript )
		{
			*phWeaponInfo = hWeaponInfo;
			return true;
		}

		SSchemaWeaponInfo &info = g_vecSchemaWeaponInfos[ g_vecSchemaWeaponInfos.AddToTail() ];
		info.m_unItemDefIndex = unItemDefIndex;
		info.m_iClass = iClass;
	}

	// The keys for every class, then the class's own block over them
	KeyValues *pWeaponData = new KeyValues( "weapon_data" );
	FOR_EACH_SUBKEY( pItemData, pSubKey )
	{
		if ( GetClassOfBlock( pSubKey ) == TF_CLASS_UNDEFINED )
		{
			pWeaponData->AddSubKey( pSubKey->MakeCopy() );
		}
	}
	FOR_EACH_TRUE_SUBKEY( pItemData, pSubKey )
	{
		if ( iClass != TF_CLASS_UNDEFINED && GetClassOfBlock( pSubKey ) == iClass )
		{
			MergeWeaponData( pWeaponData, pSubKey );
		}
	}

	const CEconItemDefinition *pItemDef = GetItemSchema()->GetItemDefinition( unItemDefIndex );
	*phWeaponInfo = RegisterWeaponInfoFromKeyValues( strName, GetWeaponEntity( pItemDef, iClass ), pWeaponData, bReparse );
	pWeaponData->deleteThis();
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
		ParseWeaponInfo( g_vecSchemaWeaponInfos[i].m_unItemDefIndex, g_vecSchemaWeaponInfos[i].m_iClass, true, &hWeaponInfo );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Find the weapon info of an item definition for a player class
//-----------------------------------------------------------------------------
static bool LoadItemWeaponInfo( const CEconItemDefinition *pItemDef, int iClass, WEAPON_FILE_INFO_HANDLE *phWeaponInfo )
{
	UpdateWeaponInfos();

	KeyValues *pItemData = pItemDef ? FindItemWeaponData( pItemDef->GetDefinitionIndex() ) : nullptr;
	if ( !pItemData )
	{
		*phWeaponInfo = GetEmptyWeaponInfo();
		return false;
	}

	// Data with no class blocks is the same for every class that spawns the same entity
	if ( iClass != TF_CLASS_UNDEFINED && !HasClassBlocks( pItemData ) && !V_stricmp( GetWeaponEntity( pItemDef, iClass ), GetWeaponEntity( pItemDef, TF_CLASS_UNDEFINED ) ) )
	{
		iClass = TF_CLASS_UNDEFINED;
	}

	return ParseWeaponInfo( pItemDef->GetDefinitionIndex(), iClass, false, phWeaponInfo );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool TF_LoadWeaponInfo( const CEconItemDefinition *pItemDef, const char *pszEntityClassname, int iOwnerClass, WEAPON_FILE_INFO_HANDLE *phWeaponInfo )
{
	const int iClass = pItemDef ? ChooseWeaponClass( pItemDef, pszEntityClassname, iOwnerClass ) : TF_CLASS_UNDEFINED;
	return LoadItemWeaponInfo( pItemDef, iClass, phWeaponInfo );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CTFWeaponInfo *TF_GetWeaponInfo( const CEconItemDefinition *pItemDef, int iClass )
{
	WEAPON_FILE_INFO_HANDLE hWeaponInfo;
	if ( !LoadItemWeaponInfo( pItemDef, iClass, &hWeaponInfo ) )
		return nullptr;

	return static_cast< CTFWeaponInfo * >( GetFileWeaponInfoFromHandle( hWeaponInfo ) );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
int TF_GetStockWeaponDefIndex( int iClass, int iLoadoutSlot )
{
	CEconItemView *pItem = TFInventoryManager()->GetBaseItemForClass( iClass, iLoadoutSlot );
	return ( pItem && pItem->IsValid() ) ? pItem->GetItemDefIndex() : -1;
}
