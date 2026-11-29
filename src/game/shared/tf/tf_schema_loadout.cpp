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
		, m_mapStyleVariants( DefLessFunc( item_definition_index_t ) )
		, m_mapStyleVariantBases( DefLessFunc( item_definition_index_t ) )
		, m_setStyleVariants( DefLessFunc( item_definition_index_t ) )
		, m_setUnselectable( DefLessFunc( item_definition_index_t ) )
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
		m_mapStyleVariants.Purge();
		m_mapStyleVariantBases.Purge();
		m_setStyleVariants.Purge();
		m_setUnselectable.Purge();

		ParseModLoadoutBlock();

		CUtlVector< const CTFItemDefinition * > vecUpgradeableDefs;
		const CEconItemSchema::SortedItemDefinitionMap_t &mapItems = GetItemSchema()->GetSortedItemDefinitionMap();
		FOR_EACH_MAP( mapItems, i )
		{
			const CTFItemDefinition *pDef = static_cast< const CTFItemDefinition * >( mapItems[i] );

			// Stock items are paired with their "Upgradeable <name>" counterpart, which is the
			// version of the weapon that supports war paint, Australium and festivizing.
			const char *pszName = pDef->GetDefinitionName();
			if ( pszName && !V_strnicmp( pszName, "Upgradeable ", 12 ) )
			{
				vecUpgradeableDefs.AddToTail( pDef );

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

		// Some classes' stock weapons share one "Upgradeable" counterpart named after another
		// class's, like the shotgun and the pistol. Pair them with the one for their item class.
		FOR_EACH_MAP( mapItems, i )
		{
			const CTFItemDefinition *pDef = static_cast< const CTFItemDefinition * >( mapItems[i] );
			if ( !pDef->IsBaseItem() || m_mapUpgradeableVariants.Find( pDef->GetDefinitionIndex() ) != m_mapUpgradeableVariants.InvalidIndex() )
				continue;

			const char *pszItemClass = pDef->GetItemClass();
			if ( !pszItemClass )
				continue;

			FOR_EACH_VEC( vecUpgradeableDefs, j )
			{
				const CTFItemDefinition *pUpgradeableDef = vecUpgradeableDefs[j];
				if ( !pUpgradeableDef->GetItemClass() || V_stricmp( pUpgradeableDef->GetItemClass(), pszItemClass ) )
					continue;

				bool bUsableByAll = true;
				for ( int iClass = TF_FIRST_NORMAL_CLASS; iClass < TF_LAST_NORMAL_CLASS && bUsableByAll; iClass++ )
				{
					bUsableByAll = !pDef->CanBeUsedByClass( iClass ) || pUpgradeableDef->CanBeUsedByClass( iClass );
				}

				if ( bUsableByAll )
				{
					m_mapUpgradeableVariants.InsertOrReplace( pDef->GetDefinitionIndex(), pUpgradeableDef->GetDefinitionIndex() );
					break;
				}
			}
		}
	}

	const CTFItemDefinition *GetUpgradeableVariant( const CTFItemDefinition *pDef )
	{
		Update();
		auto idx = m_mapUpgradeableVariants.Find( pDef->GetDefinitionIndex() );
		if ( idx == m_mapUpgradeableVariants.InvalidIndex() )
			return nullptr;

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

	// Reskins offered as styles of a definition, in menu order. NULL if there are none.
	const CUtlVector< item_definition_index_t > *GetStyleVariants( const CTFItemDefinition *pDef )
	{
		Update();
		auto idx = m_mapStyleVariants.Find( pDef->GetDefinitionIndex() );
		return idx == m_mapStyleVariants.InvalidIndex() ? nullptr : &m_mapStyleVariants[idx];
	}

	// Definitions that offer a reskin as a style, in definition index order. NULL if there are none.
	const CUtlVector< item_definition_index_t > *GetStyleVariantBases( const CTFItemDefinition *pVariantDef )
	{
		Update();
		auto idx = m_mapStyleVariantBases.Find( pVariantDef->GetDefinitionIndex() );
		return idx == m_mapStyleVariantBases.InvalidIndex() ? nullptr : &m_mapStyleVariantBases[idx];
	}

	bool IsStyleVariant( const CTFItemDefinition *pDef )
	{
		Update();
		return m_setStyleVariants.Find( pDef->GetDefinitionIndex() ) != m_setStyleVariants.InvalidIndex();
	}

	bool IsUnselectable( const CTFItemDefinition *pDef )
	{
		Update();
		return m_setUnselectable.Find( pDef->GetDefinitionIndex() ) != m_setUnselectable.InvalidIndex();
	}

private:
	//-----------------------------------------------------------------------------
	// Purpose: The mod's additions to the item schema, written by
	//			src/devtools/item_schema/build_items_game.py:
	//
	//			"mod_loadout"
	//			{
	//				"style_variants"	{ "<base def>" { "<reskin def>" "1" ... } ... }
	//				"unselectable"		{ "<def>" "1" ... }
	//			}
	//-----------------------------------------------------------------------------
	void ParseModLoadoutBlock()
	{
		KeyValues *pRawSchema = GetItemSchema()->GetRawDefinition();
		KeyValues *pModLoadout = pRawSchema ? pRawSchema->FindKey( "mod_loadout" ) : nullptr;
		if ( !pModLoadout )
			return;

		KeyValues *pStyleVariants = pModLoadout->FindKey( "style_variants" );
		if ( pStyleVariants )
		{
			FOR_EACH_TRUE_SUBKEY( pStyleVariants, pBaseKV )
			{
				const item_definition_index_t unBaseDef = (item_definition_index_t)V_atoi( pBaseKV->GetName() );
				if ( !GetItemSchema()->GetTFItemDefinition( unBaseDef ) )
					continue;

				CCopyableUtlVector< item_definition_index_t > vecVariants;
				FOR_EACH_VALUE( pBaseKV, pVariantKV )
				{
					const item_definition_index_t unVariantDef = (item_definition_index_t)V_atoi( pVariantKV->GetName() );
					if ( unVariantDef == unBaseDef || !GetItemSchema()->GetTFItemDefinition( unVariantDef ) || vecVariants.HasElement( unVariantDef ) )
						continue;

					vecVariants.AddToTail( unVariantDef );
					m_setStyleVariants.InsertIfNotFound( unVariantDef );
				}

				if ( vecVariants.Count() )
				{
					m_mapStyleVariants.InsertOrReplace( unBaseDef, vecVariants );
				}
			}

			// The reverse lookup, from a reskin to the definitions offering it
			FOR_EACH_MAP_FAST( m_mapStyleVariants, i )
			{
				const item_definition_index_t unBaseDef = m_mapStyleVariants.Key( i );
				const CCopyableUtlVector< item_definition_index_t > &vecVariants = m_mapStyleVariants[i];
				FOR_EACH_VEC( vecVariants, j )
				{
					auto idx = m_mapStyleVariantBases.Find( vecVariants[j] );
					if ( idx == m_mapStyleVariantBases.InvalidIndex() )
					{
						idx = m_mapStyleVariantBases.Insert( vecVariants[j] );
					}
					m_mapStyleVariantBases[idx].AddToTail( unBaseDef );
				}
			}

			// Keep definition index order, so the first match is the same as a scan of the schema finds
			FOR_EACH_MAP_FAST( m_mapStyleVariantBases, i )
			{
				m_mapStyleVariantBases[i].Sort( []( const item_definition_index_t *pA, const item_definition_index_t *pB ) { return (int)*pA - (int)*pB; } );
			}
		}

		KeyValues *pUnselectable = pModLoadout->FindKey( "unselectable" );
		if ( pUnselectable )
		{
			FOR_EACH_VALUE( pUnselectable, pItemKV )
			{
				m_setUnselectable.InsertIfNotFound( (item_definition_index_t)V_atoi( pItemKV->GetName() ) );
			}
		}
	}

	uint32 m_unSchemaGeneration;
	CUtlMap< item_definition_index_t, item_definition_index_t > m_mapUpgradeableVariants;
	CUtlVector< const CTFItemDefinition * > m_vecPaintDefs;
	CUtlMap< item_definition_index_t, CCopyableUtlVector< item_definition_index_t > > m_mapStyleVariants;
	CUtlMap< item_definition_index_t, CCopyableUtlVector< item_definition_index_t > > m_mapStyleVariantBases;
	CUtlRBTree< item_definition_index_t > m_setStyleVariants;
	CUtlRBTree< item_definition_index_t > m_setUnselectable;
};

static CSchemaLoadoutCache s_SchemaLoadoutCache;

//-----------------------------------------------------------------------------
bool SLoadoutCustomization::IsDefault() const
{
	return *this == SLoadoutCustomization();
}

bool SLoadoutCustomization::operator==( const SLoadoutCustomization &other ) const
{
	return m_unVariantDef == other.m_unVariantDef
		&& m_unStyle == other.m_unStyle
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

	// Reskins are picked as styles of the weapon they reskin
	if ( s_SchemaLoadoutCache.IsStyleVariant( pDef ) )
		return false;

	// MvM robot items and other items the schema marks as not for players
	if ( s_SchemaLoadoutCache.IsUnselectable( pDef ) )
		return false;

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Reskins offered as styles of a definition
//-----------------------------------------------------------------------------
void TF_GetItemVariants( const CTFItemDefinition *pDef, int iClass, CUtlVector< const CTFItemDefinition * > &vecVariants )
{
	vecVariants.Purge();
	if ( !pDef )
		return;

	const CUtlVector< item_definition_index_t > *pVariants = s_SchemaLoadoutCache.GetStyleVariants( pDef );
	if ( !pVariants )
		return;

	FOR_EACH_VEC( *pVariants, i )
	{
		const CTFItemDefinition *pVariantDef = GetItemSchema()->GetTFItemDefinition( (*pVariants)[i] );
		if ( !pVariantDef )
			continue;

		// The reskin has to go in the same slot as the definition for that class
		if ( iClass != TF_CLASS_UNDEFINED )
		{
			if ( !pDef->CanBeUsedByClass( iClass ) || !pVariantDef->CanBeUsedByClass( iClass ) )
				continue;

			if ( !AreSlotsConsideredIdentical( pVariantDef->GetLoadoutSlot( iClass ), pDef->GetLoadoutSlot( iClass ) ) )
				continue;
		}

		vecVariants.AddToTail( pVariantDef );
	}
}

bool TF_IsItemVariantOf( const CTFItemDefinition *pDef, item_definition_index_t unVariantDef )
{
	if ( !pDef )
		return false;

	const CUtlVector< item_definition_index_t > *pVariants = s_SchemaLoadoutCache.GetStyleVariants( pDef );
	return pVariants && pVariants->HasElement( unVariantDef );
}

bool TF_IsPrePaintedItem( const CTFItemDefinition *pDef )
{
	static CSchemaAttributeDefHandle pAttrDef_PaintKitProtoDefIndex( "paintkit_proto_def_index" );
	return pDef && pAttrDef_PaintKitProtoDefIndex && ::FindAttribute( pDef, pAttrDef_PaintKitProtoDefIndex );
}

const CTFItemDefinition *TF_GetCustomizationTarget( const CTFItemDefinition *pDef, const SLoadoutCustomization &custom )
{
	if ( pDef && custom.HasVariant() && TF_IsItemVariantOf( pDef, custom.m_unVariantDef ) )
	{
		const CTFItemDefinition *pVariantDef = GetItemSchema()->GetTFItemDefinition( custom.m_unVariantDef );
		if ( pVariantDef )
			return pVariantDef;
	}

	return pDef;
}

//-----------------------------------------------------------------------------
// Purpose: The definition actually given to the player
//-----------------------------------------------------------------------------
const CTFItemDefinition *TF_GetCustomizedItemDef( const CTFItemDefinition *pDef, const SLoadoutCustomization &custom )
{
	if ( !pDef )
		return nullptr;

	// A picked reskin is given as is
	const CTFItemDefinition *pTarget = TF_GetCustomizationTarget( pDef, custom );
	if ( pTarget != pDef )
		return pTarget;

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
		const char *pszImage = pStyle ? pStyle->GetInventoryImage() : nullptr;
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

bool TF_HasItemStyleChoices( const CTFItemDefinition *pDef, int iClass )
{
	if ( !pDef )
		return false;

	if ( TF_CanSelectItemStyle( pDef ) || TF_CanAustraliumItem( pDef ) )
		return true;

	// Pre-painted weapons are offered as war paints instead
	CUtlVector< const CTFItemDefinition * > vecVariants;
	TF_GetItemVariants( pDef, iClass, vecVariants );
	FOR_EACH_VEC( vecVariants, i )
	{
		if ( !TF_IsPrePaintedItem( vecVariants[i] ) )
			return true;
	}
	return false;
}

void TF_GetPrePaintedVariants( const CTFItemDefinition *pDef, int iClass, CUtlVector< const CTFItemDefinition * > &vecVariants )
{
	TF_GetItemVariants( pDef, iClass, vecVariants );
	FOR_EACH_VEC_BACK( vecVariants, i )
	{
		if ( !TF_IsPrePaintedItem( vecVariants[i] ) )
		{
			vecVariants.Remove( i );
		}
	}
}

bool TF_HasWarPaintChoices( const CTFItemDefinition *pDef, const SLoadoutCustomization &custom, int iClass )
{
	if ( !pDef )
		return false;

	const CTFItemDefinition *pTarget = TF_GetCustomizationTarget( pDef, custom );
	if ( TF_CanWarPaintItem( pTarget ) || TF_IsPrePaintedItem( pTarget ) )
		return true;

	// A picked reskin can only take its own war paints
	if ( pTarget != pDef )
		return false;

	if ( TF_CanWarPaintItem( pDef ) )
		return true;

	CUtlVector< const CTFItemDefinition * > vecVariants;
	TF_GetPrePaintedVariants( pDef, iClass, vecVariants );
	return vecVariants.Count() > 0;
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
	// Pre-painted weapons keep the war paint they come with
	if ( !pDef || TF_IsPrePaintedItem( pDef ) )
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

	// A picked reskin must be one listed for this definition. It replaces the definition,
	// so the remaining customizations are checked against it.
	if ( custom.HasVariant() && !TF_IsItemVariantOf( pDef, custom.m_unVariantDef ) )
	{
		custom.m_unVariantDef = INVALID_ITEM_DEF_INDEX;
	}

	const CTFItemDefinition *pTarget = TF_GetCustomizationTarget( pDef, custom );

	// Paint
	if ( custom.m_unPaintDef != INVALID_ITEM_DEF_INDEX )
	{
		const CTFItemDefinition *pPaintDef = GetItemSchema()->GetTFItemDefinition( custom.m_unPaintDef );
		if ( !pPaintDef || !TF_IsPaintDefinition( custom.m_unPaintDef ) || !CEconSharedToolSupport::ToolCanApplyToDefinition( pPaintDef, pTarget ) )
		{
			custom.m_unPaintDef = INVALID_ITEM_DEF_INDEX;
		}
	}

	// Australium is a style of the definition itself, never of a reskin
	if ( custom.m_bAustralium && ( custom.HasVariant() || !TF_CanAustraliumItem( pDef ) ) )
	{
		custom.m_bAustralium = false;
	}

	// War paint. Gold Australium weapons can't be war painted.
	if ( custom.m_unPaintKit != 0 && ( custom.m_bAustralium || !TF_CanWarPaintItem( pTarget ) || !TF_IsValidPaintKitForItem( pTarget, custom.m_unPaintKit ) ) )
	{
		custom.m_unPaintKit = 0;
	}

	// Wear and pattern apply to a picked war paint, or the one a pre-painted weapon comes with
	if ( custom.m_unPaintKit == 0 && !TF_IsPrePaintedItem( pTarget ) )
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

	// Festive
	if ( custom.m_bFestive && !TF_CanFestivizeItem( pTarget ) )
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
// Purpose: The selectable definition a reskin is offered as a style of, for a class & slot
//-----------------------------------------------------------------------------
static const CTFItemDefinition *FindItemReskinnedBy( const CTFItemDefinition *pVariantDef, int iClass, int iSlot )
{
	const CUtlVector< item_definition_index_t > *pBases = s_SchemaLoadoutCache.GetStyleVariantBases( pVariantDef );
	if ( !pBases )
		return nullptr;

	CUtlVector< const CTFItemDefinition * > vecVariants;
	FOR_EACH_VEC( *pBases, i )
	{
		const CTFItemDefinition *pDef = GetItemSchema()->GetTFItemDefinition( (*pBases)[i] );
		if ( !pDef )
			continue;

		if ( !pDef->CanBeUsedByClass( iClass ) || !AreSlotsConsideredIdentical( pDef->GetLoadoutSlot( iClass ), iSlot ) )
			continue;

		TF_GetItemVariants( pDef, iClass, vecVariants );
		if ( vecVariants.HasElement( pVariantDef ) )
			return pDef;
	}

	return nullptr;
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

	// Reskins used to be picked as items of their own. Pick the weapon they reskin
	// instead, with the reskin as its style.
	if ( pDef && s_SchemaLoadoutCache.IsStyleVariant( pDef ) && iClass >= TF_FIRST_NORMAL_CLASS && iClass < TF_LAST_NORMAL_CLASS )
	{
		const CTFItemDefinition *pBaseDef = FindItemReskinnedBy( pDef, iClass, iSlot );
		if ( pBaseDef )
		{
			entry.m_Custom.Reset();
			entry.m_Custom.m_unVariantDef = pDef->GetDefinitionIndex();
			entry.m_unDefIndex = pBaseDef->GetDefinitionIndex();
			pDef = pBaseDef;
		}
	}

	bool bValid = pDef != nullptr
		&& iClass >= TF_FIRST_NORMAL_CLASS && iClass < TF_LAST_NORMAL_CLASS
		&& iSlot >= 0 && iSlot < CLASS_LOADOUT_POSITION_COUNT
		&& TF_IsSchemaItemSelectable( pDef )
		&& pDef->CanBeUsedByClass( iClass )
		&& AreSlotsConsideredIdentical( pDef->GetLoadoutSlot( iClass ), iSlot );

	if ( !bValid )
	{
		entry.Reset();
		return false;
	}

	TF_SanitizeCustomization( pDef, entry.m_Custom );

	// Customizations are shared by every class using the definition, but not every
	// class can use every reskin
	if ( entry.m_Custom.HasVariant() )
	{
		CUtlVector< const CTFItemDefinition * > vecVariants;
		TF_GetItemVariants( pDef, iClass, vecVariants );
		if ( !vecVariants.HasElement( TF_GetCustomizationTarget( pDef, entry.m_Custom ) ) )
		{
			entry.m_Custom.m_unVariantDef = INVALID_ITEM_DEF_INDEX;
			TF_SanitizeCustomization( pDef, entry.m_Custom );
		}
	}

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
	// Items have no level
	pView->Init( pDef->GetDefinitionIndex(), 1, 0 );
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

	// War paint, picked or built into a pre-painted weapon
	if ( custom.m_unPaintKit != 0 || TF_IsPrePaintedItem( pDef ) )
	{
		static CSchemaAttributeDefHandle pAttrDef_PaintKitProtoDefIndex( "paintkit_proto_def_index" );
		static CSchemaAttributeDefHandle pAttrDef_PaintKitWear( "set_item_texture_wear" );
		static CSchemaAttributeDefHandle pAttrDef_CustomPaintKitSeedLo( "custom_paintkit_seed_lo" );
		static CSchemaAttributeDefHandle pAttrDef_CustomPaintKitSeedHi( "custom_paintkit_seed_hi" );
		static CSchemaAttributeDefHandle pAttrDef_WeaponAllowInspect( "weapon_allow_inspect" );

		if ( pAttrDef_PaintKitProtoDefIndex && custom.m_unPaintKit != 0 )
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
	CRC32_ProcessBuffer( &crc, &custom.m_unVariantDef, sizeof( custom.m_unVariantDef ) );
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
	if ( custom.HasVariant() )
		pKV->SetInt( "variant", custom.m_unVariantDef );
	if ( custom.m_unStyle != 0 )
		pKV->SetInt( "style", custom.m_unStyle );
	if ( custom.m_unPaintDef != INVALID_ITEM_DEF_INDEX )
		pKV->SetInt( "paint", custom.m_unPaintDef );
	if ( custom.m_unPaintKit != 0 )
		pKV->SetInt( "paintkit", custom.m_unPaintKit );
	if ( custom.m_unPaintKit != 0 || custom.m_flWear != TF_LOADOUT_DEFAULT_WEAR || custom.m_unSeed != 0 )
	{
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

	custom.m_unVariantDef = (item_definition_index_t)pKV->GetInt( "variant", INVALID_ITEM_DEF_INDEX );
	custom.m_unStyle = (style_index_t)clamp( pKV->GetInt( "style", 0 ), 0, 255 );
	custom.m_unPaintDef = (item_definition_index_t)pKV->GetInt( "paint", INVALID_ITEM_DEF_INDEX );
	custom.m_unPaintKit = (uint32)pKV->GetInt( "paintkit", 0 );
	custom.m_flWear = pKV->GetFloat( "wear", TF_LOADOUT_DEFAULT_WEAR );
	custom.m_unSeed = pKV->GetUint64( "seed", 0 );
	custom.m_bAustralium = pKV->GetBool( "australium", false );
	custom.m_bFestive = pKV->GetBool( "festive", false );
}
