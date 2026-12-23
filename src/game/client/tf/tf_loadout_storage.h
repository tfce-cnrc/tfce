//
// Purpose: Loadouts as they're saved to disk.
//
//			A pick is saved as an item definition index along with the
//			definition's name, since a server can send a schema of its own in
//			which the index is missing or belongs to a different item. A pick
//			only applies while both match the current schema. One that doesn't
//			is played as the base item, but it stays saved until the player
//			changes it, so it works again if the item comes back.
//
//=============================================================================

#ifndef TF_LOADOUT_STORAGE_H
#define TF_LOADOUT_STORAGE_H
#ifdef _WIN32
#pragma once
#endif

#include "econ_item_constants.h"
#include "tf_shareddefs.h"
#include "tf_item_constants.h"
#include "tf_item_schema.h"
#include "tf_schema_loadout.h"
#include "utlmap.h"
#include "utlstring.h"

class KeyValues;

#define TF_DEFAULT_LOADOUT_FILE		"cfg/loadout.txt"

//-----------------------------------------------------------------------------
// Purpose: A saved reference to an item definition
//-----------------------------------------------------------------------------
struct SSavedItemRef
{
	bool	IsEmpty() const { return m_unDefIndex == INVALID_ITEM_DEF_INDEX; }
	void	Reset();

	// References a definition of the current schema
	void	Set( item_definition_index_t unDefIndex );

	// The referenced definition, or null if the current schema doesn't have it
	const CTFItemDefinition *Resolve() const;

	// Like Resolve(), but INVALID_ITEM_DEF_INDEX if the current schema doesn't have it
	item_definition_index_t ResolveIndex() const;

	// Names a reference from before names were saved, assuming it's to the current schema
	void	AddMissingName();

	item_definition_index_t	m_unDefIndex = INVALID_ITEM_DEF_INDEX;
	CUtlString				m_strName;		// Empty in files from before names were saved
};

//-----------------------------------------------------------------------------
// Purpose: The saved customizations of an item definition
//-----------------------------------------------------------------------------
struct SSavedCustomization
{
	SSavedItemRef			m_Item;			// The customized definition
	SSavedItemRef			m_Variant;		// Used in place of m_Custom's index
	SSavedItemRef			m_Paint;		// Used in place of m_Custom's index
	SLoadoutCustomization	m_Custom;
};

//-----------------------------------------------------------------------------
// Purpose: A loadout file: every preset of every class, and the customizations
//			they share
//
//	"loadout"
//	{
//		"active_preset"		{ "<class name>" "<preset>" }
//		"presets"			{ "<preset>" { "<class name>" { "<slot>" { "def" "<defindex>" "name" "<definition name>" } } } }
//		"customizations"	{ "<defindex>" { "name" .. "variant" .. "variant_name" .. "paint" .. "paint_name" .. "style" .. } }
//	}
//
//	A slot can also be just "<slot>" "<defindex>", from before names were saved.
//-----------------------------------------------------------------------------
class CTFSavedLoadout
{
public:
	CTFSavedLoadout();
	CTFSavedLoadout( const CTFSavedLoadout & ) = delete;
	CTFSavedLoadout &operator=( const CTFSavedLoadout & ) = delete;

	// Back to stock items in every preset
	void	ResetPicks();
	void	CopyPicksFrom( const CTFSavedLoadout &other );

	// Returns false if there's no such file, leaving the loadout reset
	bool	LoadFromFile( const char *pszFile );
	bool	SaveToFile( const char *pszFile ) const;

	// Names every pick from before names were saved, assuming they're for the current schema
	void	AddMissingNames();

	int		GetActivePreset( int iClass ) const { return m_ActivePreset[iClass]; }
	void	SetActivePreset( int iClass, int iPreset ) { m_ActivePreset[iClass] = iPreset; }

	const SSavedItemRef	&GetPick( int iPreset, int iClass, int iSlot ) const { return m_Picks[iPreset][iClass][iSlot]; }
	SSavedItemRef		&GetPick( int iPreset, int iClass, int iSlot ) { return m_Picks[iPreset][iClass][iSlot]; }

	// Customizations of a definition of the current schema, without the ones it doesn't support
	SLoadoutCustomization	GetCustomization( item_definition_index_t unDefIndex ) const;
	void					SetCustomization( item_definition_index_t unDefIndex, const SLoadoutCustomization &custom );

private:
	int				m_ActivePreset[ TF_CLASS_COUNT ];
	SSavedItemRef	m_Picks[ CEconItemSchema::kMaxItemPresetCount ][ TF_CLASS_COUNT ][ CLASS_LOADOUT_POSITION_COUNT ];
	CUtlMap< item_definition_index_t, SSavedCustomization > m_mapCustomizations;
};

#endif // TF_LOADOUT_STORAGE_H
