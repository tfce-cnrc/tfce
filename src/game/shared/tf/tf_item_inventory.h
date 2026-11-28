//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Container that allows client & server access to data in player inventories & loadouts
//
//=============================================================================

#ifndef TF_ITEM_INVENTORY_H
#define TF_ITEM_INVENTORY_H
#ifdef _WIN32
#pragma once
#endif

#include "econ_item_inventory.h"
#include "tf_shareddefs.h"
#include "econ_item_constants.h"
#include "tf_item_constants.h"
#include "tf_schema_loadout.h"

#ifdef CLIENT_DLL
#include "econ_notifications.h"
#endif

#define LOADOUT_SLOT_USE_BASE_ITEM		0

bool AreSlotsConsideredIdentical( int iBaseSlot, int iTestSlot );

namespace vgui
{
	class Panel;
}

struct baseitemcriteria_t;

//===============================================================================================================
//-----------------------------------------------------------------------------
// Purpose: A single TF player's inventory. 
//		On the client, the inventory manager contains an instance of this for the local player.
//		On the server, each player contains an instance of this.
//
//		Every selectable item in the schema is available, so the inventory is a
//		loadout of (item definition, customizations) entries per class & slot.
//		On the client, the local inventory's item list also holds one item per
//		selectable schema definition for the loadout UI to pick from.
//-----------------------------------------------------------------------------
class CTFPlayerInventory : public CPlayerInventory
{
	DECLARE_CLASS( CTFPlayerInventory, CPlayerInventory );
public:
	CTFPlayerInventory();
	virtual ~CTFPlayerInventory();

	virtual CEconItemView	*GetItemInLoadout( int iClass, int iSlot );

	// Loadout entries
	const SLoadoutEntry	&GetLoadoutEntry( int iClass, int iSlot ) const;
	bool				SetLoadoutEntry( int iClass, int iSlot, const SLoadoutEntry &entry );
	void				ResetLoadout( void );

	// Re-validates every entry against the current schema, e.g. after the schema changed
	void				ValidateLoadout( void );

	bool				ClassLoadoutHasChanged( int iClass ) { return m_bLoadoutChanged[iClass]; }
	void				ClearClassLoadoutChangeTracking( void );

#ifdef GAME_DLL
	// Applies the loadout a client sent. Returns false if the message was malformed.
	// Applies the valid entries of a loadout. Returns false if there is no loadout at all.
	// pnRejected counts the class, slot and item entries it had to drop.
	bool				ApplyLoadoutFromKV( KeyValues *pKV, int *pnRejected = NULL );
#endif

#ifdef CLIENT_DLL
	// Returns the slot to the stock item
	bool				ClearLoadoutSlot( int iClass, int iSlot );

	// Equips a picked definition, with the player's customizations for it, in the active preset
	bool				EquipSchemaItem( int iClass, int iSlot, item_definition_index_t unDefIndex );

	// Builds one item per selectable schema definition for the loadout UI
	void				RebuildSchemaItems( void );

	// Customizations are stored per picked definition and shared by every class & preset
	const SLoadoutCustomization &GetItemCustomization( item_definition_index_t unDefIndex ) const;
	void				SetItemCustomization( item_definition_index_t unDefIndex, const SLoadoutCustomization &custom );

	// The item in the local item list for a picked definition
	CEconItemView		*GetSchemaItem( item_definition_index_t unDefIndex );

	void				LoadLocalLoadout( void );
	void				SaveLocalLoadout( void );
	void				ResetLocalLoadout( void );
	bool				EquipLocalPreset( equipped_class_t unClass, equipped_preset_t unPreset );
	int					GetActiveLocalPreset( equipped_class_t unClass ) { return m_ActivePreset[unClass]; }

	// Writes the active loadout as the "loadout" message sent to the server
	void				WriteLoadoutToKV( KeyValues *pKV );

	void				UpdateWeaponSkinRequest( void );
	virtual ITexture	*GetWeaponSkinBaseLowRes( itemid_t nItemId, int iTeam ) const;
#endif

	// Debugging
	virtual void		DumpInventoryToConsole( bool bRoot );

	static CEconItemView *GetFirstItemOfItemDef( item_definition_index_t nDefIndex, CPlayerInventory* pInventory = NULL );

private:
	void				RebuildLoadoutView( int iClass, int iSlot );
	static bool			IsValidLoadoutPosition( int iClass, int iSlot );

#ifdef CLIENT_DLL
	void				ApplyActivePresetToClass( int iClass );
	void				QueueWeaponSkinRequest( const CEconItemView *pItem );
#endif

	SLoadoutEntry		m_LoadoutEntries[ TF_CLASS_COUNT ][ CLASS_LOADOUT_POSITION_COUNT ];
	CEconItemView		m_LoadoutViews[ TF_CLASS_COUNT ][ CLASS_LOADOUT_POSITION_COUNT ];
	bool				m_bLoadoutChanged[ TF_CLASS_COUNT ];

#ifdef CLIENT_DLL
	struct SkinRequest_t
	{
		int m_nTeam;
		itemid_t m_nID;
		MDLHandle_t m_hModel;
	};
	CUtlVector< SkinRequest_t > m_vecWeaponSkinRequestList;

	CUtlMap< itemid_t, ITexture* > m_CachedBaseTextureLowRes[ TF_TEAM_COUNT ];

	int						m_ActivePreset[ TF_CLASS_COUNT ];
	item_definition_index_t	m_PresetItems[ CEconItemSchema::kMaxItemPresetCount ][ TF_CLASS_COUNT ][ CLASS_LOADOUT_POSITION_COUNT ];

	CUtlMap< item_definition_index_t, SLoadoutCustomization > m_mapCustomizations;
#endif // CLIENT_DLL

	friend class CTFInventoryManager;
};

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CTFInventoryManager : public CInventoryManager
{
	DECLARE_CLASS( CTFInventoryManager, CInventoryManager );
public:
	CTFInventoryManager();
	~CTFInventoryManager();

	virtual void		PostInit( void );

	// Rebuilds everything derived from the item schema
	void				OnItemSchemaChanged( void );

#ifdef CLIENT_DLL
	virtual CPlayerInventory *GeneratePlayerInventoryObject() const { return new CTFPlayerInventory; }

	//-----------------------------------------------------------------------
	// CLIENT PICKUP UI HANDLING
	//-----------------------------------------------------------------------

	// Get the number of items picked up
	virtual int			GetNumItemPickedUpItems( void );				

	// Show the player a pickup screen with any items they've collected recently, if any
	virtual bool		ShowItemsPickedUp( bool bForce = false, bool bReturnToGame = true, bool bNoPanel = false );

	// Show the player a pickup screen with the items they've crafted
	virtual void		ShowItemsCrafted( CUtlVector<itemid_t> *vecCraftedIndices );

	// Force the player to discard an item to make room for a new item, if they have one
	virtual bool		CheckForRoomAndForceDiscard( void );

	// Tells the GC that the player has acknowledged an item and attempts to move it in to the first available BP slot
	virtual void		AcknowledgeItem( CEconItemView *pItem, bool bMoveToBackpack = true );

	// Gets called each frame
	virtual void		Update( float frametime ) OVERRIDE;

	virtual bool		LoadPreset(equipped_class_t unClass, equipped_preset_t unPreset);

	// Sends the local loadout to the server we're connected to, if any
	void				SendLoadoutToServer( void );

private:
	void				UpdateLoadoutForServer( void );

	bool				m_bLoadoutDirty;
	bool				m_bWasInGame;

public:
#endif

	// Returns the item data for the base item in the loadout slot for a given class
	CEconItemView		*GetBaseItemForClass( int iClass, int iSlot );
	void				GenerateBaseItems( void );

	// Gets the specified inventory for the steam ID
	CTFPlayerInventory	*GetInventoryForPlayer( const CSteamID &playerID );

	// Returns the item in the specified loadout slot for a given class
	CEconItemView		*GetItemInLoadoutForClass( int iClass, int iSlot, CSteamID *pID = NULL );

	// Fills out the vector with the sets that are currently active on the specified player & class
	void				GetActiveSets( CUtlVector<const CEconItemSetDefinition *> *pItemSets, CSteamID steamIDForPlayer, int iClass );

	// We're generating a base item. We need to add the game-specific keys to the criteria so that it'll find the right base item.
	virtual void		AddBaseItemCriteria( baseitemcriteria_t *pCriteria, CItemSelectionCriteria *pSelectionCriteria );
	
	bool				SlotContainsBaseItems( int iSlot );

	int					GetBaseItemCount( )			{ return m_pBaseLoadoutItems.Count(); }
	CEconItemView*		GetBaseItem( int iIndex )	{ return m_pBaseLoadoutItems[iIndex]; }

private:
	// Base items, returned for slots that the player doesn't have anything in
	CEconItemView				*m_pDefaultItem;
	CUtlVector<CEconItemView*>	m_pBaseLoadoutItems;

#ifdef CLIENT_DLL
	// On the client, we have a single inventory for the local player. Stored here, instead of in the
	// local player entity, because players need to access it while not being connected to a server.
public:
	CPlayerInventory	*GetLocalInventory( void ) { return &m_LocalInventory; }
	CTFPlayerInventory	*GetLocalTFInventory( void );

	// Try and equip the specified item in the specified class's loadout slot
	bool				EquipItemInLoadout( int iClass, int iSlot, itemid_t iItemID );

	// Fills out pList with all items that could fit into the specified loadout slot for a given class
	int					GetAllUsableItemsForSlot( int iClass, int iSlot, CUtlVector<CEconItemView*> *pList );

	virtual int			GetBackpackPositionFromBackend( uint32 iBackendPosition ) { return ExtractBackpackPositionFromBackend(iBackendPosition); }

private:
	CTFPlayerInventory	m_LocalInventory;
#endif // CLIENT_DLL
};

CTFInventoryManager *TFInventoryManager( void );



#ifdef CLIENT_DLL
//-----------------------------------------------------------------------------
// Econ Notifications
//-----------------------------------------------------------------------------
class CEconNotification_HasNewItems : public CEconNotification
{
public:
	CEconNotification_HasNewItems();
	~CEconNotification_HasNewItems();

	virtual void SetLifetime( float flSeconds )
	{
		m_flExpireTime = engine->Time() + flSeconds;
	}

	virtual float GetExpireTime() const
	{
		if ( m_flExpireTime != 0 )
			return -1.0f;
		return 0;
	}

	virtual float GetInGameLifeTime() const
	{
		return m_flExpireTime;
	}

	virtual void MarkForDeletion()
	{
		m_bHasTriggered = true;
		CEconNotification::MarkForDeletion();
	}

	virtual EType NotificationType() { return eType_Trigger; }
	virtual void Trigger()
	{
		m_bHasTriggered = true;
		TFInventoryManager()->ShowItemsPickedUp( true );
		MarkForDeletion();
	}

	virtual bool BShowInGameElements() const
	{
		return m_bShowInGame;
	}

	static bool IsNotificationType( CEconNotification *pNotification ) { return dynamic_cast<CEconNotification_HasNewItems *>( pNotification ) != NULL; }

protected:

	bool m_bHasTriggered;
	bool m_bShowInGame;
};

//-----------------------------------------------------------------------------
class CEconNotification_HasNewItemsOnKill : public CEconNotification_HasNewItems
{
public:
	CEconNotification_HasNewItemsOnKill( int iVictimID );

	virtual EType NotificationType() { return eType_Basic; }
	virtual void Trigger() {}

	static bool HasUnacknowledgedItems();
	static bool IsNotificationType( CEconNotification *pNotification ) { return dynamic_cast<CEconNotification_HasNewItemsOnKill *>( pNotification ) != NULL; }
};
#endif


#endif // TF_ITEM_INVENTORY_H
