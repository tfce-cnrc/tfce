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

//-----------------------------------------------------------------------------
// Purpose: Every weapon info built from the schema, so it can be built again
//			when the schema reloads
//-----------------------------------------------------------------------------
struct SSchemaWeaponInfo
{
	item_definition_index_t	m_unItemDefIndex;
	int						m_iClass;			// TF_CLASS_UNDEFINED when it's the same for every class
	CUtlString				m_strEntity;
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

	const auto *pTFItemDef = static_cast< const CTFItemDefinition * >( pItemDef );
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
// Purpose: Name of a weapon info in the weapon info database. It has the entity,
//			which picks the info class.
//-----------------------------------------------------------------------------
static CUtlString WeaponInfoName( item_definition_index_t unItemDefIndex, int iClass, const char *pszEntity )
{
	if ( iClass == TF_CLASS_UNDEFINED )
		return CUtlString( CFmtStr( "item#%d#%s", unItemDefIndex, pszEntity ) );

	return CUtlString( CFmtStr( "item#%d#%s#%s", unItemDefIndex, pszEntity, GetPlayerClassName( iClass ) ) );
}

//-----------------------------------------------------------------------------
// Purpose: The weapon info of an entity whose item definition has no weapon data
//-----------------------------------------------------------------------------
static WEAPON_FILE_INFO_HANDLE GetEmptyWeaponInfo( const char *pszEntity )
{
	const CFmtStr strName( "weapon_data#none#%s", pszEntity );
	WEAPON_FILE_INFO_HANDLE hWeaponInfo = LookupWeaponInfoSlot( strName );
	if ( hWeaponInfo != GetInvalidWeaponInfoHandle() )
		return hWeaponInfo;

	auto *pEmpty = new KeyValues( "weapon_data" );
	hWeaponInfo = RegisterWeaponInfoFromKeyValues( strName, pszEntity, pEmpty, false );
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
static bool ParseWeaponInfo( item_definition_index_t unItemDefIndex, int iClass, const char *pszEntity, bool bReparse, WEAPON_FILE_INFO_HANDLE *phWeaponInfo )
{
	KeyValues *pItemData = FindItemWeaponData( unItemDefIndex );
	if ( !pItemData )
	{
		*phWeaponInfo = GetEmptyWeaponInfo( pszEntity );
		return false;
	}

	CUtlString strName = WeaponInfoName( unItemDefIndex, iClass, pszEntity );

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
		info.m_strEntity = pszEntity;
	}

	// The keys for every class, then the class's own block over them
	auto *pWeaponData = new KeyValues( "weapon_data" );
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

	*phWeaponInfo = RegisterWeaponInfoFromKeyValues( strName, pszEntity, pWeaponData, bReparse );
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
		const SSchemaWeaponInfo &info = g_vecSchemaWeaponInfos[i];
		ParseWeaponInfo( info.m_unItemDefIndex, info.m_iClass, info.m_strEntity, true, &hWeaponInfo );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Find the weapon info of an item definition for a player class, as an
//			entity
//-----------------------------------------------------------------------------
static bool LoadItemWeaponInfo( const CEconItemDefinition *pItemDef, int iClass, const char *pszEntity, WEAPON_FILE_INFO_HANDLE *phWeaponInfo )
{
	UpdateWeaponInfos();

	KeyValues *pItemData = pItemDef ? FindItemWeaponData( pItemDef->GetDefinitionIndex() ) : nullptr;
	if ( !pItemData )
	{
		*phWeaponInfo = GetEmptyWeaponInfo( pszEntity );
		return false;
	}

	// Data with no class blocks is the same for every class
	if ( !HasClassBlocks( pItemData ) )
	{
		iClass = TF_CLASS_UNDEFINED;
	}

	return ParseWeaponInfo( pItemDef->GetDefinitionIndex(), iClass, pszEntity, false, phWeaponInfo );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool TF_LoadWeaponInfo( const CEconItemDefinition *pItemDef, const char *pszEntityClassname, int iOwnerClass, WEAPON_FILE_INFO_HANDLE *phWeaponInfo )
{
	const int iClass = pItemDef ? ChooseWeaponClass( pItemDef, pszEntityClassname, iOwnerClass ) : TF_CLASS_UNDEFINED;
	return LoadItemWeaponInfo( pItemDef, iClass, pszEntityClassname ? pszEntityClassname : "", phWeaponInfo );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CTFWeaponInfo *TF_GetWeaponInfo( const CEconItemDefinition *pItemDef, int iClass )
{
	if ( !pItemDef )
		return nullptr;

	WEAPON_FILE_INFO_HANDLE hWeaponInfo;
	if ( !LoadItemWeaponInfo( pItemDef, iClass, GetWeaponEntity( pItemDef, iClass ), &hWeaponInfo ) )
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

//-----------------------------------------------------------------------------
// Purpose: The parameters an entity reads
//-----------------------------------------------------------------------------
static void AddParamsOfEntity( const char *pszEntity, CUtlVector< const SWeaponParam * > &vecParams )
{
	auto *pWeaponInfo = static_cast< CTFWeaponInfo * >( CreateWeaponInfo( pszEntity ) );
	pWeaponInfo->GetParams( vecParams );
	delete pWeaponInfo;
}

//-----------------------------------------------------------------------------
// Purpose: Check the keys of weapon data, or of one of its class blocks
//-----------------------------------------------------------------------------
static void CheckWeaponDataKeys( const CEconItemDefinition *pItemDef, KeyValues *pData, int iClass )
{
	// Keys outside the class blocks can be for any entity the item becomes
	CUtlVector< const SWeaponParam * > vecParams;
	AddParamsOfEntity( GetWeaponEntity( pItemDef, iClass ), vecParams );
	if ( iClass == TF_CLASS_UNDEFINED )
	{
		for ( int i = TF_FIRST_NORMAL_CLASS; i < TF_LAST_NORMAL_CLASS; ++i )
		{
			const char *pszEntity = GetWeaponEntity( pItemDef, i );
			if ( V_stricmp( pszEntity, GetWeaponEntity( pItemDef, TF_CLASS_UNDEFINED ) ) )
			{
				AddParamsOfEntity( pszEntity, vecParams );
			}
		}
	}

	FOR_EACH_SUBKEY( pData, pKey )
	{
		const char *pszKey = pKey->GetName();
		const int iBlockClass = iClass == TF_CLASS_UNDEFINED ? GetClassOfBlock( pKey ) : TF_CLASS_UNDEFINED;
		if ( iBlockClass != TF_CLASS_UNDEFINED )
		{
			CheckWeaponDataKeys( pItemDef, pKey, iBlockClass );
			continue;
		}

		if ( GetItemSchema()->GetAttributeDefinitionByWeaponDataKey( pszKey ) )
		{
			if ( iClass != TF_CLASS_UNDEFINED )
			{
				Warning( "%s: \"%s\" in weapon_data can't be in the \"%s\" block; not applied\n", pItemDef->GetDefinitionName(), pszKey, pData->GetName() );
			}
			continue;
		}

		bool bParam = false;
		for ( const SWeaponParam *pParam : vecParams )
		{
			if ( V_stricmp( pszKey, pParam->m_pszKey ) )
				continue;

			bParam = true;
			char *pszEnd = nullptr;
			const char *pszValue = pKey->GetString();
			strtod( pszValue, &pszEnd );
			if ( pszEnd == pszValue || *pszEnd )
			{
				Warning( "%s: \"%s\" in weapon_data needs a number, not \"%s\"\n", pItemDef->GetDefinitionName(), pszKey, pszValue );
			}
			break;
		}

		if ( !bParam && !CTFWeaponInfo::IsOtherKey( pszKey ) )
		{
			Warning( "%s: Unknown key \"%s\" in weapon_data of a %s\n", pItemDef->GetDefinitionName(), pszKey, GetWeaponEntity( pItemDef, iClass ) );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void TF_CheckWeaponData( const CEconItemDefinition *pItemDef )
{
	KeyValues *pWeaponData = FindItemWeaponData( pItemDef->GetDefinitionIndex() );
	if ( !pWeaponData )
		return;

	CheckWeaponDataKeys( pItemDef, pWeaponData, TF_CLASS_UNDEFINED );

	// War paints and the paint kit tools share these, and the loadout gives them too
	static const char *s_StaticAttributes[] = { "paintkit_proto_def_index", "texture_wear_default", "has team color paintkit", "weapon_allow_inspect" };

	KeyValues *pStaticAttributes = pItemDef->GetDefinitionKey( "static_attrs" );
	if ( !pStaticAttributes )
		return;

	FOR_EACH_VALUE( pStaticAttributes, pAttribute )
	{
		bool bAllowed = false;
		for ( const char *pszAttribute : s_StaticAttributes )
		{
			bAllowed = bAllowed || !V_stricmp( pAttribute->GetName(), pszAttribute );
		}

		if ( !bAllowed )
		{
			Warning( "%s: Static attribute \"%s\" belongs in weapon_data\n", pItemDef->GetDefinitionName(), pAttribute->GetName() );
		}
	}
}
