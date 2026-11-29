//
// Purpose: Schema driven loadouts. Every selectable weapon and cosmetic in the
//			item schema is available to every player, so a loadout entry is just
//			an item definition plus the visual customizations applied to it.
//
//=============================================================================

#ifndef TF_SCHEMA_LOADOUT_H
#define TF_SCHEMA_LOADOUT_H
#ifdef _WIN32
#pragma once
#endif

#include "econ_item_constants.h"
#include "utlvector.h"

class CEconItemView;
class CTFItemDefinition;
class KeyValues;

constexpr float TF_LOADOUT_DEFAULT_WEAR		= 0.2f;	// Factory New

//-----------------------------------------------------------------------------
// Purpose: Visual customizations a player can apply to an item definition
//-----------------------------------------------------------------------------
struct SLoadoutCustomization
{
	SLoadoutCustomization() { Reset(); }

	void Reset()
	{
		m_unVariantDef = INVALID_ITEM_DEF_INDEX;
		m_unStyle = 0;
		m_unPaintDef = INVALID_ITEM_DEF_INDEX;
		m_unPaintKit = 0;
		m_flWear = TF_LOADOUT_DEFAULT_WEAR;
		m_unSeed = 0;
		m_bAustralium = false;
		m_bFestive = false;
	}

	bool IsDefault() const;
	bool operator==( const SLoadoutCustomization &other ) const;
	bool operator!=( const SLoadoutCustomization &other ) const { return !( *this == other ); }

	// Do any of the customizations require the "Upgradeable" variant of a stock item?
	bool RequiresUpgradeableVariant() const { return !HasVariant() && ( m_unPaintKit != 0 || m_bAustralium || m_bFestive ); }

	bool HasVariant() const { return m_unVariantDef != INVALID_ITEM_DEF_INDEX; }

	item_definition_index_t	m_unVariantDef;	// Reskin picked as a style of the definition, see TF_GetItemVariants()
	style_index_t			m_unStyle;		// Style of the definition that is given (the reskin's, if one is picked)
	item_definition_index_t	m_unPaintDef;	// Definition index of the paint can whose color is applied
	uint32					m_unPaintKit;	// War paint proto definition index, 0 for none
	float					m_flWear;		// War paint wear
	uint64					m_unSeed;		// War paint pattern seed
	bool					m_bAustralium;
	bool					m_bFestive;
};

//-----------------------------------------------------------------------------
// Purpose: A single loadout slot
//-----------------------------------------------------------------------------
struct SLoadoutEntry
{
	SLoadoutEntry() { Reset(); }

	void Reset()
	{
		m_unDefIndex = INVALID_ITEM_DEF_INDEX;
		m_Custom.Reset();
	}

	bool IsStock() const { return m_unDefIndex == INVALID_ITEM_DEF_INDEX; }
	bool operator==( const SLoadoutEntry &other ) const { return m_unDefIndex == other.m_unDefIndex && m_Custom == other.m_Custom; }
	bool operator!=( const SLoadoutEntry &other ) const { return !( *this == other ); }

	item_definition_index_t	m_unDefIndex;	// The definition the player picked (may be a stock item)
	SLoadoutCustomization	m_Custom;
};

// Should this definition be listed in the loadout item picker?
bool TF_IsSchemaItemSelectable( const CTFItemDefinition *pDef );

// The definition that is actually given to the player for a pick + customizations. A picked
// reskin is given instead of the definition, and stock items are swapped for their
// "Upgradeable" variant when a customization needs it.
const CTFItemDefinition *TF_GetCustomizedItemDef( const CTFItemDefinition *pDef, const SLoadoutCustomization &custom );

// Weapons that only reskin a definition, offered as its styles. Listed in the "mod_loadout"
// block of the item schema. Pass a class to only get the reskins that class can use.
void TF_GetItemVariants( const CTFItemDefinition *pDef, int iClass, CUtlVector< const CTFItemDefinition * > &vecVariants );
bool TF_IsItemVariantOf( const CTFItemDefinition *pDef, item_definition_index_t unVariantDef );

// Weapons with a war paint built in
bool TF_IsPrePaintedItem( const CTFItemDefinition *pDef );

// The pre-painted weapons among a definition's variants. They are offered as its war paints, not as styles.
void TF_GetPrePaintedVariants( const CTFItemDefinition *pDef, int iClass, CUtlVector< const CTFItemDefinition * > &vecVariants );

// Can a war paint be picked for the definition with these customizations? Its own war paints,
// or the pre-painted variants offered as war paints when no reskin is picked.
bool TF_HasWarPaintChoices( const CTFItemDefinition *pDef, const SLoadoutCustomization &custom, int iClass );

// The definition to check customization capabilities against: the picked reskin, if any
const CTFItemDefinition *TF_GetCustomizationTarget( const CTFItemDefinition *pDef, const SLoadoutCustomization &custom );

// Customization capabilities of a picked definition (or picked reskin)
bool TF_CanSelectItemStyle( const CTFItemDefinition *pDef );
bool TF_HasItemStyleChoices( const CTFItemDefinition *pDef, int iClass );	// Own styles, Australium or reskins
bool TF_CanPaintItem( const CTFItemDefinition *pDef );
bool TF_CanWarPaintItem( const CTFItemDefinition *pDef );
bool TF_CanAustraliumItem( const CTFItemDefinition *pDef );
bool TF_CanFestivizeItem( const CTFItemDefinition *pDef );
bool TF_IsValidPaintKitForItem( const CTFItemDefinition *pDef, uint32 unPaintKit );

// Paint can definitions (tools of type "paint_can") whose colors can be applied
const CUtlVector< const CTFItemDefinition * > &TF_GetPaintDefinitions();
bool TF_IsPaintDefinition( item_definition_index_t unDefIndex );

// Clears any customization the definition doesn't support. Returns true if anything changed.
bool TF_SanitizeCustomization( const CTFItemDefinition *pDef, SLoadoutCustomization &custom );

// Validates an entry for a class & slot. Unsupported customizations are cleared.
// Returns false if the item itself is not allowed there, in which case the entry is reset to stock.
[[nodiscard]] bool TF_ValidateLoadoutEntry( int iClass, int iSlot, SLoadoutEntry &entry );

// Builds the item view given to a player for an entry. Customizations are stored as
// attributes on the view so they are networked to every client.
void TF_BuildItemViewForEntry( const SLoadoutEntry &entry, CEconItemView *pView );

// Deterministic item ID for a picked definition + customizations. Changes whenever the look changes.
constexpr auto TF_SCHEMA_ITEM_ID_FLAG		= ( 1ull << 62 );
itemid_t TF_GetSchemaItemID( item_definition_index_t unDefIndex, const SLoadoutCustomization &custom );

// The picked definition encoded in a schema item ID, or INVALID_ITEM_DEF_INDEX
item_definition_index_t TF_GetDefIndexFromSchemaItemID( itemid_t unItemID );

// The definition the player picked for an item. Stock items have no schema item ID.
item_definition_index_t TF_GetPickedDefIndex( const CEconItemView *pItem );

// KeyValues serialization shared by the loadout file and the client -> server loadout message
void TF_WriteCustomizationToKV( const SLoadoutCustomization &custom, KeyValues *pKV );
void TF_ReadCustomizationFromKV( KeyValues *pKV, SLoadoutCustomization &custom );

#endif // TF_SCHEMA_LOADOUT_H
