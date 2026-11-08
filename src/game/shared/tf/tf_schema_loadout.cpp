//
// Purpose: Schema driven loadouts. See tf_schema_loadout.h.
//
//=============================================================================

#include "cbase.h"
#include "tf_schema_loadout.h"
#include "tf_item_schema.h"
#include "tf_item_inventory.h"
#include "econ_item_view.h"
#include "econ_item_tools.h"
#include "econ_item_system.h"
#include "checksum_crc.h"
#include "KeyValues.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
// Purpose: Lookup tables derived from the schema. Rebuilt whenever the schema reloads.
//-----------------------------------------------------------------------------
class CSchemaLoadoutCache
{
public:
	CSchemaLoadoutCache()
		: m_unSchemaGeneration( (uint32)-1 )
		, m_mapUpgradeableVariants( DefLessFunc( item_definition_index_t ) )
	{
	}

	void Update()
	{
		const uint32 unGeneration = GetItemSchema()->GetResetCount();
		if ( unGeneration == m_unSchemaGeneration )
			return;

		m_unSchemaGeneration = unGeneration;
		m_mapUpgradeableVariants.Purge();
		m_vecPaintDefs.Purge();

		const CEconItemSchema::SortedItemDefinitionMap_t &mapItems = GetItemSchema()->GetSortedItemDefinitionMap();
		FOR_EACH_MAP( mapItems, i )
		{
			const CTFItemDefinition *pDef = static_cast< const CTFItemDefinition * >( mapItems[i] );

			// Stock items are paired with their "Upgradeable <name>" counterpart, which is the
			// version of the weapon that supports war paint, Australium and festivizing.
			const char *pszName = pDef->GetDefinitionName();
			if ( pszName && !V_strnicmp( pszName, "Upgradeable ", 12 ) )
			{
				const CEconItemDefinition *pBaseDef = GetItemSchema()->GetItemDefinitionByName( pszName + 12 );
				if ( pBaseDef && pBaseDef->IsBaseItem() )
				{
					m_mapUpgradeableVariants.InsertOrReplace( pBaseDef->GetDefinitionIndex(), pDef->GetDefinitionIndex() );
				}
			}

			const IEconTool *pTool = pDef->GetEconTool();
			if ( pTool && pTool->GetTypeName() && !V_stricmp( pTool->GetTypeName(), "paint_can" ) )
			{
				static CSchemaAttributeDefHandle pAttrDef_PaintRGB( "set item tint RGB" );
				if ( pAttrDef_PaintRGB && ::FindAttribute( pDef, pAttrDef_PaintRGB ) )
				{
					m_vecPaintDefs.AddToTail( pDef );
				}
			}
		}
	}

	const CTFItemDefinition *GetUpgradeableVariant( const CTFItemDefinition *pDef )
	{
		Update();
		auto idx = m_mapUpgradeableVariants.Find( pDef->GetDefinitionIndex() );
		if ( idx == m_mapUpgradeableVariants.InvalidIndex() )
			return NULL;

		return GetItemSchema()->GetTFItemDefinition( m_mapUpgradeableVariants[idx] );
	}

	bool IsUpgradeableVariantOfBaseItem( const CTFItemDefinition *pDef )
	{
		Update();
		FOR_EACH_MAP_FAST( m_mapUpgradeableVariants, i )
		{
			if ( m_mapUpgradeableVariants[i] == pDef->GetDefinitionIndex() )
				return true;
		}
		return false;
	}

	const CUtlVector< const CTFItemDefinition * > &GetPaintDefs()
	{
		Update();
		return m_vecPaintDefs;
	}

private:
	uint32 m_unSchemaGeneration;
	CUtlMap< item_definition_index_t, item_definition_index_t > m_mapUpgradeableVariants;
	CUtlVector< const CTFItemDefinition * > m_vecPaintDefs;
};

static CSchemaLoadoutCache s_SchemaLoadoutCache;

//-----------------------------------------------------------------------------
bool SLoadoutCustomization::IsDefault() const
{
	return *this == SLoadoutCustomization();
}

bool SLoadoutCustomization::operator==( const SLoadoutCustomization &other ) const
{
	return m_unStyle == other.m_unStyle
		&& m_unPaintDef == other.m_unPaintDef
		&& m_unPaintKit == other.m_unPaintKit
		&& m_flWear == other.m_flWear
		&& m_unSeed == other.m_unSeed
		&& m_bAustralium == other.m_bAustralium
		&& m_bFestive == other.m_bFestive;
}

//-----------------------------------------------------------------------------
// Purpose: Should this definition be listed in the loadout item picker?
//-----------------------------------------------------------------------------
bool TF_IsSchemaItemSelectable( const CTFItemDefinition *pDef )
{
	if ( !pDef || pDef->IsHidden() )
		return false;

	if ( pDef->GetEquipType() != EQUIP_TYPE_CLASS )
		return false;

	// Stock weapons are selectable so they can be customized. Stock items in other slots
	// (spellbook, grappling hook, canteen) are handed out by the game mode instead.
	if ( pDef->IsBaseItem() && pDef->GetDefaultLoadoutSlot() >= LOADOUT_POSITION_HEAD )
		return false;

	// Tools, gifts, noise makers, crates, canteens and other consumables
	if ( pDef->IsTool() || pDef->GetEconTool() )
		return false;

	const char *pszItemClass = pDef->GetItemClass();
	if ( pszItemClass && !V_stricmp( pszItemClass, "tf_wearable_campaign_item" ) )
		return false;

	// Weapons with a war paint baked in. War paints are applied as a customization instead.
	static CSchemaAttributeDefHandle pAttrDef_PaintKitProtoDefIndex( "paintkit_proto_def_index" );
	if ( pAttrDef_PaintKitProtoDefIndex && ::FindAttribute( pDef, pAttrDef_PaintKitProtoDefIndex ) )
		return false;

	// Tournament and community medals number in the thousands and are not meant to be picked
	const char *pszTypeName = pDef->GetItemTypeName();
	if ( pszTypeName && ( !V_stricmp( pszTypeName, "#TF_Wearable_TournamentMedal" ) || !V_stricmp( pszTypeName, "#TF_Wearable_CommunityMedal" ) ) )
		return false;

	const char *pszName = pDef->GetDefinitionName();
	if ( pszName )
	{
		// Promotional and auto granted duplicates of items that exist on their own
		if ( !V_strnicmp( pszName, "Promo ", 6 ) || !V_strnicmp( pszName, "Autogrant ", 10 ) )
			return false;

		// Robot parts
		if ( !V_strnicmp( pszName, "MvM ", 4 ) )
			return false;

		// Botkiller reskins
		if ( V_stristr( pszName, "Botkiller" ) )
			return false;

		// Legacy festive weapons. Festivizing is applied as a customization instead.
		if ( !V_strnicmp( pszName, "Festive ", 8 ) && pDef->GetDefaultLoadoutSlot() < LOADOUT_POSITION_HEAD )
			return false;
	}

	// "Upgradeable" duplicates of stock weapons. Customizing the stock weapon uses them.
	if ( s_SchemaLoadoutCache.IsUpgradeableVariantOfBaseItem( pDef ) )
		return false;

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: The definition actually given to the player
//-----------------------------------------------------------------------------
const CTFItemDefinition *TF_GetCustomizedItemDef( const CTFItemDefinition *pDef, const SLoadoutCustomization &custom )
{
	if ( !pDef )
		return NULL;

	if ( custom.RequiresUpgradeableVariant() )
	{
		const CTFItemDefinition *pVariant = s_SchemaLoadoutCache.GetUpgradeableVariant( pDef );
		if ( pVariant )
			return pVariant;
	}

	return pDef;
}

// Customizations that need the "Upgradeable" variant check against it
static const CTFItemDefinition *GetVariantForCapabilityCheck( const CTFItemDefinition *pDef )
{
	const CTFItemDefinition *pVariant = s_SchemaLoadoutCache.GetUpgradeableVariant( pDef );
	return pVariant ? pVariant : pDef;
}

// Australium items swap to a gold style. Returns INVALID_STYLE_INDEX if there is none.
static style_index_t GetAustraliumStyle( const CTFItemDefinition *pDef )
{
	if ( !pDef )
		return INVALID_STYLE_INDEX;

	for ( style_index_t i = 0; i < pDef->GetNumStyles(); i++ )
	{
		const CEconStyleInfo *pStyle = pDef->GetStyleInfo( i );
		const char *pszImage = pStyle ? pStyle->GetInventoryImage() : NULL;
		if ( pszImage && V_stristr( pszImage, "_gold" ) )
			return i;
	}

	return INVALID_STYLE_INDEX;
}

//-----------------------------------------------------------------------------
bool TF_CanSelectItemStyle( const CTFItemDefinition *pDef )
{
	return pDef && pDef->GetNumSelectableStyles() > 1;
}

bool TF_CanPaintItem( const CTFItemDefinition *pDef )
{
	if ( !pDef )
		return false;

	const CUtlVector< const CTFItemDefinition * > &vecPaints = TF_GetPaintDefinitions();
	FOR_EACH_VEC( vecPaints, i )
	{
		if ( CEconSharedToolSupport::ToolCanApplyToDefinition( vecPaints[i], pDef ) )
			return true;
	}

	return false;
}

bool TF_CanWarPaintItem( const CTFItemDefinition *pDef )
{
	if ( !pDef )
		return false;

	return GetVariantForCapabilityCheck( pDef )->GetValidPaintkits().Count() > 0;
}

bool TF_CanAustraliumItem( const CTFItemDefinition *pDef )
{
	if ( !pDef )
		return false;

	// Only the stock weapons and a few uniques have gold versions. Stock items get them from
	// their "Upgradeable" variant; base items carry the gold style but never use it.
	const CTFItemDefinition *pVariant = s_SchemaLoadoutCache.GetUpgradeableVariant( pDef );
	if ( !pVariant && pDef->IsBaseItem() )
		return false;

	return GetAustraliumStyle( pVariant ? pVariant : pDef ) != INVALID_STYLE_INDEX;
}

bool TF_CanFestivizeItem( const CTFItemDefinition *pDef )
{
	if ( !pDef )
		return false;

	// Not cached, since tag handles don't survive a schema reload
	const econ_tag_handle_t hFestivizeTag = GetItemSchema()->GetHandleForTag( "can_be_festivized" );
	return GetVariantForCapabilityCheck( pDef )->HasEconTag( hFestivizeTag );
}

bool TF_IsValidPaintKitForItem( const CTFItemDefinition *pDef, uint32 unPaintKit )
{
	if ( !pDef || unPaintKit == 0 )
		return false;

	return GetVariantForCapabilityCheck( pDef )->GetValidPaintkits().HasElement( unPaintKit );
}

//-----------------------------------------------------------------------------
const CUtlVector< const CTFItemDefinition * > &TF_GetPaintDefinitions()
{
	return s_SchemaLoadoutCache.GetPaintDefs();
}

bool TF_IsPaintDefinition( item_definition_index_t unDefIndex )
{
	const CUtlVector< const CTFItemDefinition * > &vecPaints = TF_GetPaintDefinitions();
	FOR_EACH_VEC( vecPaints, i )
	{
		if ( vecPaints[i]->GetDefinitionIndex() == unDefIndex )
			return true;
	}
	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Clears any customization the definition doesn't support
//-----------------------------------------------------------------------------
bool TF_SanitizeCustomization( const CTFItemDefinition *pDef, SLoadoutCustomization &custom )
{
	SLoadoutCustomization original = custom;

	if ( !pDef )
	{
		custom.Reset();
		return original != custom;
	}


	// Paint
	if ( custom.m_unPaintDef != INVALID_ITEM_DEF_INDEX )
	{
		const CTFItemDefinition *pPaintDef = GetItemSchema()->GetTFItemDefinition( custom.m_unPaintDef );
		if ( !pPaintDef || !TF_IsPaintDefinition( custom.m_unPaintDef ) || !CEconSharedToolSupport::ToolCanApplyToDefinition( pPaintDef, pDef ) )
		{
			custom.m_unPaintDef = INVALID_ITEM_DEF_INDEX;
		}
	}

	// War paint
	if ( custom.m_unPaintKit != 0 && !TF_IsValidPaintKitForItem( pDef, custom.m_unPaintKit ) )
	{
		custom.m_unPaintKit = 0;
	}

	if ( custom.m_unPaintKit == 0 )
	{
		custom.m_flWear = TF_LOADOUT_DEFAULT_WEAR;
		custom.m_unSeed = 0;
	}
	else
	{
		if ( !IsFinite( custom.m_flWear ) )
		{
			custom.m_flWear = TF_LOADOUT_DEFAULT_WEAR;
		}
		custom.m_flWear = clamp( custom.m_flWear, 0.0f, 1.0f );
	}

	// Australium and festive
	if ( custom.m_bAustralium && !TF_CanAustraliumItem( pDef ) )
	{
		custom.m_bAustralium = false;
	}

	if ( custom.m_bFestive && !TF_CanFestivizeItem( pDef ) )
	{
		custom.m_bFestive = false;
	}

	// Styles belong to the definition that is actually given
	const CTFItemDefinition *pGivenDef = TF_GetCustomizedItemDef( pDef, custom );
	const CEconStyleInfo *pStyle = pGivenDef->GetStyleInfo( custom.m_unStyle );
	if ( custom.m_unStyle != 0 && ( !TF_CanSelectItemStyle( pGivenDef ) || !pStyle || !pStyle->IsSelectable() ) )
	{
		custom.m_unStyle = 0;
	}

	return original != custom;
}

//-----------------------------------------------------------------------------
// Purpose: Validates an entry for a class & slot
//-----------------------------------------------------------------------------
bool TF_ValidateLoadoutEntry( int iClass, int iSlot, SLoadoutEntry &entry )
{
	if ( entry.IsStock() )
	{
		entry.m_Custom.Reset();
		return true;
	}

	const CTFItemDefinition *pDef = GetItemSchema()->GetTFItemDefinition( entry.m_unDefIndex );

	bool bValid = pDef != NULL
		&& iClass >= TF_FIRST_NORMAL_CLASS && iClass < TF_LAST_NORMAL_CLASS
		&& iSlot >= 0 && iSlot < CLASS_LOADOUT_POSITION_COUNT
		&& TF_IsSchemaItemSelectable( pDef )
		&& pDef->CanBeUsedByClass( iClass )
		&& AreSlotsConsideredIdentical( pDef->GetEquipType(), pDef->GetLoadoutSlot( iClass ), iSlot );

	if ( !bValid )
	{
		entry.Reset();
		return false;
	}

	TF_SanitizeCustomization( pDef, entry.m_Custom );

	// An uncustomized stock item is just the stock item
	if ( pDef->IsBaseItem() && entry.m_Custom.IsDefault() )
	{
		CEconItemView *pBaseItem = TFInventoryManager()->GetBaseItemForClass( iClass, iSlot );
		if ( pBaseItem && pBaseItem->GetItemDefIndex() == entry.m_unDefIndex )
		{
			entry.Reset();
		}
	}

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Builds the item view given to a player for an entry
//-----------------------------------------------------------------------------
void TF_BuildItemViewForEntry( const SLoadoutEntry &entry, CEconItemView *pView )
{
	pView->Invalidate();
	pView->InvalidateColor();
	pView->InvalidateOverrideColor();
	pView->GetAttributeList()->DestroyAllAttributes();

	const CTFItemDefinition *pPickedDef = GetItemSchema()->GetTFItemDefinition( entry.m_unDefIndex );
	if ( !pPickedDef )
		return;

	const CTFItemDefinition *pDef = TF_GetCustomizedItemDef( pPickedDef, entry.m_Custom );
	// Items have no quality or level. Stock items keep the quality that marks them as stock.
	pView->Init( pDef->GetDefinitionIndex(), pDef->IsBaseItem() ? AE_NORMAL : AE_UNIQUE, 1, 0 );
	pView->SetItemID( TF_GetSchemaItemID( entry.m_unDefIndex, entry.m_Custom ) );

	const SLoadoutCustomization &custom = entry.m_Custom;

	// Style. Australium items are forced to their gold style.
	style_index_t unStyle = custom.m_unStyle;
	if ( custom.m_bAustralium )
	{
		style_index_t unGoldStyle = GetAustraliumStyle( pDef );
		if ( unGoldStyle != INVALID_STYLE_INDEX )
		{
			unStyle = unGoldStyle;
		}

		static CSchemaAttributeDefHandle pAttrDef_IsAustralium( "is australium item" );
		if ( pAttrDef_IsAustralium )
		{
			CEconItemAttribute attr( pAttrDef_IsAustralium->GetDefinitionIndex(), 1.0f );
			pView->GetAttributeList()->AddAttribute( &attr );
		}
	}

	if ( unStyle != 0 )
	{
		static CSchemaAttributeDefHandle pAttrDef_ItemStyleOverride( "item style override" );
		if ( pAttrDef_ItemStyleOverride )
		{
			CEconItemAttribute attr( pAttrDef_ItemStyleOverride->GetDefinitionIndex(), (float)unStyle );
			pView->GetAttributeList()->AddAttribute( &attr );
		}
	}

	// Paint. Copy the colors from the paint can.
	if ( custom.m_unPaintDef != INVALID_ITEM_DEF_INDEX )
	{
		const CEconItemDefinition *pPaintDef = GetItemSchema()->GetItemDefinition( custom.m_unPaintDef );
		static CSchemaAttributeDefHandle pAttrDef_PaintRGB( "set item tint RGB" );
		static CSchemaAttributeDefHandle pAttrDef_PaintRGB2( "set item tint RGB 2" );
		const CEconItemAttributeDefinition *pPaintAttribs[] = { pAttrDef_PaintRGB, pAttrDef_PaintRGB2 };
		for ( const CEconItemAttributeDefinition *pAttrDef : pPaintAttribs )
		{
			float flValue;
			if ( pPaintDef && pAttrDef && FindAttribute_UnsafeBitwiseCast< attrib_value_t >( pPaintDef, pAttrDef, &flValue ) )
			{
				CEconItemAttribute attr( pAttrDef->GetDefinitionIndex(), flValue );
				pView->GetAttributeList()->AddAttribute( &attr );
			}
		}
	}

	// War paint
	if ( custom.m_unPaintKit != 0 )
	{
		static CSchemaAttributeDefHandle pAttrDef_PaintKitProtoDefIndex( "paintkit_proto_def_index" );
		static CSchemaAttributeDefHandle pAttrDef_PaintKitWear( "set_item_texture_wear" );
		static CSchemaAttributeDefHandle pAttrDef_CustomPaintKitSeedLo( "custom_paintkit_seed_lo" );
		static CSchemaAttributeDefHandle pAttrDef_CustomPaintKitSeedHi( "custom_paintkit_seed_hi" );
		static CSchemaAttributeDefHandle pAttrDef_WeaponAllowInspect( "weapon_allow_inspect" );

		if ( pAttrDef_PaintKitProtoDefIndex )
		{
			CEconItemAttribute attr( pAttrDef_PaintKitProtoDefIndex->GetDefinitionIndex(), custom.m_unPaintKit );
			pView->GetAttributeList()->AddAttribute( &attr );
		}

		if ( pAttrDef_PaintKitWear )
		{
			CEconItemAttribute attr( pAttrDef_PaintKitWear->GetDefinitionIndex(), custom.m_flWear );
			pView->GetAttributeList()->AddAttribute( &attr );
		}

		// Always set the seed so the pattern doesn't depend on the (synthetic) item ID
		if ( pAttrDef_CustomPaintKitSeedLo && pAttrDef_CustomPaintKitSeedHi )
		{
			CEconItemAttribute attrLo( pAttrDef_CustomPaintKitSeedLo->GetDefinitionIndex(), (uint32)( custom.m_unSeed & 0xFFFFFFFF ) );
			pView->GetAttributeList()->AddAttribute( &attrLo );
			CEconItemAttribute attrHi( pAttrDef_CustomPaintKitSeedHi->GetDefinitionIndex(), (uint32)( custom.m_unSeed >> 32 ) );
			pView->GetAttributeList()->AddAttribute( &attrHi );
		}

		if ( pAttrDef_WeaponAllowInspect )
		{
			CEconItemAttribute attr( pAttrDef_WeaponAllowInspect->GetDefinitionIndex(), 1.0f );
			pView->GetAttributeList()->AddAttribute( &attr );
		}
	}

	// Festive
	if ( custom.m_bFestive )
	{
		static CSchemaAttributeDefHandle pAttrDef_IsFestivized( "is_festivized" );
		if ( pAttrDef_IsFestivized )
		{
			CEconItemAttribute attr( pAttrDef_IsFestivized->GetDefinitionIndex(), 1.0f );
			pView->GetAttributeList()->AddAttribute( &attr );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Deterministic item ID for a definition + customizations
//-----------------------------------------------------------------------------
itemid_t TF_GetSchemaItemID( item_definition_index_t unDefIndex, const SLoadoutCustomization &custom )
{
	CRC32_t crc;
	CRC32_Init( &crc );
	CRC32_ProcessBuffer( &crc, &custom.m_unStyle, sizeof( custom.m_unStyle ) );
	CRC32_ProcessBuffer( &crc, &custom.m_unPaintDef, sizeof( custom.m_unPaintDef ) );
	CRC32_ProcessBuffer( &crc, &custom.m_unPaintKit, sizeof( custom.m_unPaintKit ) );
	CRC32_ProcessBuffer( &crc, &custom.m_flWear, sizeof( custom.m_flWear ) );
	CRC32_ProcessBuffer( &crc, &custom.m_unSeed, sizeof( custom.m_unSeed ) );
	uint8 unFlags = ( custom.m_bAustralium ? 1 : 0 ) | ( custom.m_bFestive ? 2 : 0 );
	CRC32_ProcessBuffer( &crc, &unFlags, sizeof( unFlags ) );
	CRC32_Final( &crc );

	// Bit 62 marks schema items so IDs never collide with 0 or INVALID_ITEM_ID
	return TF_SCHEMA_ITEM_ID_FLAG | ( (uint64)unDefIndex << 32 ) | (uint64)crc;
}

item_definition_index_t TF_GetPickedDefIndex( const CEconItemView *pItem )
{
	if ( !pItem || !pItem->IsValid() )
		return INVALID_ITEM_DEF_INDEX;

	const item_definition_index_t unDefIndex = TF_GetDefIndexFromSchemaItemID( pItem->GetItemID() );
	return unDefIndex != INVALID_ITEM_DEF_INDEX ? unDefIndex : pItem->GetItemDefIndex();
}

item_definition_index_t TF_GetDefIndexFromSchemaItemID( itemid_t unItemID )
{
	if ( unItemID == INVALID_ITEM_ID || ( unItemID & TF_SCHEMA_ITEM_ID_FLAG ) == 0 )
		return INVALID_ITEM_DEF_INDEX;

	return (item_definition_index_t)( ( unItemID >> 32 ) & 0xFFFF );
}

//-----------------------------------------------------------------------------
// Purpose: KeyValues serialization
//-----------------------------------------------------------------------------
void TF_WriteCustomizationToKV( const SLoadoutCustomization &custom, KeyValues *pKV )
{
	if ( custom.m_unStyle != 0 )
		pKV->SetInt( "style", custom.m_unStyle );
	if ( custom.m_unPaintDef != INVALID_ITEM_DEF_INDEX )
		pKV->SetInt( "paint", custom.m_unPaintDef );
	if ( custom.m_unPaintKit != 0 )
	{
		pKV->SetInt( "paintkit", custom.m_unPaintKit );
		pKV->SetFloat( "wear", custom.m_flWear );
		pKV->SetUint64( "seed", custom.m_unSeed );
	}
	if ( custom.m_bAustralium )
		pKV->SetBool( "australium", true );
	if ( custom.m_bFestive )
		pKV->SetBool( "festive", true );
}

void TF_ReadCustomizationFromKV( KeyValues *pKV, SLoadoutCustomization &custom )
{
	custom.Reset();
	if ( !pKV )
		return;

	custom.m_unStyle = (style_index_t)clamp( pKV->GetInt( "style", 0 ), 0, 255 );
	custom.m_unPaintDef = (item_definition_index_t)pKV->GetInt( "paint", INVALID_ITEM_DEF_INDEX );
	custom.m_unPaintKit = (uint32)pKV->GetInt( "paintkit", 0 );
	custom.m_flWear = pKV->GetFloat( "wear", TF_LOADOUT_DEFAULT_WEAR );
	custom.m_unSeed = pKV->GetUint64( "seed", 0 );
	custom.m_bAustralium = pKV->GetBool( "australium", false );
	custom.m_bFestive = pKV->GetBool( "festive", false );
}
