//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================

#include "cbase.h"
#include "tf_item_inventory.h"
#include "econ_entity_creation.h"
#include "tf_item_system.h"
#include "vgui/ILocalize.h"
#include "tier3/tier3.h"
#ifdef CLIENT_DLL
#include "c_tf_player.h"
#include "KeyValues.h"
#include "filesystem.h"
#include "character_info_panel.h"
#include "ienginevgui.h"
#include "c_tf_gamestats.h"
#include "econ_notifications.h"
#include "econ/econ_item_preset.h"
#include "tf_shared_content_manager.h"
#include "c_playerresource.h"
#include "materialsystem/itexture.h"
#include "tier3/mdlutils.h"
#include "tf_item_schema_network.h"

#include "tf_gc_client.h"

#else
#include "tf_player.h"
#endif
#include "gc_clientsystem.h"
#include "econ_game_account_client.h"
#include "gcsdk/gcclientsdk.h"
#include "econ_gcmessages.h"
#include "tf_gamerules.h"
#include "tf_gcmessages.h"
#include "econ_item.h"
#include "game_item_schema.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace GCSDK;

#define LOCAL_LOADOUT_FILE		"cfg/loadout.txt"

#ifdef CLIENT_DLL
//-----------------------------------------------------------------------------
CEconNotification_HasNewItems::CEconNotification_HasNewItems() : CEconNotification()
{
	m_bHasTriggered = false;
	m_flExpireTime = -1.0f;		// Does not initially expire

	m_bShowInGame = false;

	// Check to see if any items are not drops, if so show in game
	// do not show in game if the new items are only drops
	CPlayerInventory *pLocalInv = InventoryManager()->GetLocalInventory();
	if ( pLocalInv )
	{
		// Go through the root inventory and find any items that are in the "found" position
		int iCount = pLocalInv->GetItemCount();
		for ( int i = 0; i < iCount; i++ )
		{
			CEconItemView *pTmp = pLocalInv->GetItem(i);
			if ( !pTmp )
				continue;

			if ( pTmp->GetStaticData()->IsHidden() )
				continue;

			uint32 iPosition = pTmp->GetInventoryPosition();
			if ( IsUnacknowledged(iPosition) == false )
				continue;
			if ( InventoryManager()->GetBackpackPositionFromBackend(iPosition) != 0 )
				continue;

			// Now make sure we haven't got a clientside saved ack for this item.
			if ( InventoryManager()->HasBeenAckedByClient( pTmp ) )
				continue;

			// If item is not a drop we want to show the notification otherwise they'll get the notification on death
			int iFoundMethod = GetUnacknowledgedReason( iPosition );
			if ( iFoundMethod > UNACK_ITEM_DROPPED )
			{
				m_bShowInGame = true;
				break;
			}
		}
	}
}
	

CEconNotification_HasNewItems::~CEconNotification_HasNewItems()
{
	if ( !m_bHasTriggered )
	{
		m_bHasTriggered = true;
		TFInventoryManager()->ShowItemsPickedUp( true, true, true );
	}
}

//-----------------------------------------------------------------------------
CEconNotification_HasNewItemsOnKill::CEconNotification_HasNewItemsOnKill( int iVictimID )
{
	m_bHasTriggered = false;
	SetLifetime( 3.0f );
	SetText( "#TF_EnemyDroppedItem" );

	wchar_t wszPlayerName[MAX_PLAYER_NAME_LENGTH];
	g_pVGuiLocalize->ConvertANSIToUnicode( g_PR->GetPlayerName( iVictimID ), wszPlayerName, sizeof( wszPlayerName ) );
	AddStringToken( "victim", wszPlayerName );

	m_bShowInGame = true;
}

/*static*/ bool CEconNotification_HasNewItemsOnKill::HasUnacknowledgedItems () 
{
	// Check to see if any items are not drops, if so show in game
	// do not show in game if the new items are only drops
	CPlayerInventory *pLocalInv = InventoryManager()->GetLocalInventory();
	if ( pLocalInv )
	{
		// Go through the root inventory and find any items that are in the "found" position
		int iCount = pLocalInv->GetItemCount();
		for ( int i = 0; i < iCount; i++ )
		{
			CEconItemView *pTmp = pLocalInv->GetItem( i );
			if ( !pTmp )
				continue;

			if ( pTmp->GetStaticData()->IsHidden() )
				continue;

			uint32 iPosition = pTmp->GetInventoryPosition();
			if ( IsUnacknowledged( iPosition ) == false )
				continue;
			if ( InventoryManager()->GetBackpackPositionFromBackend( iPosition ) != 0 )
				continue;

			// Now make sure we haven't got a clientside saved ack for this item.
			if ( InventoryManager()->HasBeenAckedByClient( pTmp ) )
				continue;

			// If item is not a drop we want to show the notification otherwise they'll get the notification on death
			int iFoundMethod = GetUnacknowledgedReason( iPosition );
			if ( iFoundMethod > UNACK_ITEM_DROPPED )
			{
				return true;
			}
		}
	}
	return false;
}


#endif

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool AreSlotsConsideredIdentical( EEquipType_t eEquipType, int iBaseSlot, int iTestSlot )
{
	if ( eEquipType == EQUIP_TYPE_CLASS )
	{
		if ( iBaseSlot == LOADOUT_POSITION_MISC )
		{
			return IsMiscSlot( iTestSlot );
		}

		if ( iBaseSlot == LOADOUT_POSITION_BUILDING )
		{
			return IsBuildingSlot( iTestSlot );
		}

		if ( iBaseSlot == LOADOUT_POSITION_TAUNT )
		{
			return IsTauntSlot( iTestSlot );
		}
	}
	else if ( eEquipType == EQUIP_TYPE_ACCOUNT )
	{
		if ( iBaseSlot == ACCOUNT_LOADOUT_POSITION_ACCOUNT1 )
		{
			return IsQuestSlot( iTestSlot );
		}
	}

	return iBaseSlot == iTestSlot;
}

//-----------------------------------------------------------------------------
CTFInventoryManager g_TFInventoryManager;
CInventoryManager *InventoryManager( void )
{
	return &g_TFInventoryManager;
}
CTFInventoryManager *TFInventoryManager( void )
{
	return &g_TFInventoryManager;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CTFInventoryManager::CTFInventoryManager( void )
	: m_pDefaultItem( NULL )
{
#ifdef CLIENT_DLL
	m_bLoadoutDirty = false;
	m_bWasInGame = false;
#endif
}

CTFInventoryManager::~CTFInventoryManager( void )
{
	m_pBaseLoadoutItems.PurgeAndDeleteElements();
	delete m_pDefaultItem;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFInventoryManager::PostInit( void )
{
	BaseClass::PostInit();
	OnItemSchemaChanged();

#ifdef CLIENT_DLL
	m_LocalInventory.LoadLocalLoadout();
#endif
}

//-----------------------------------------------------------------------------
// Purpose: Rebuilds everything derived from the item schema
//-----------------------------------------------------------------------------
void CTFInventoryManager::OnItemSchemaChanged( void )
{
	GenerateBaseItems();

#ifdef CLIENT_DLL
	m_LocalInventory.RebuildSchemaItems();
#endif

	FOR_EACH_VEC( m_pInventories, i )
	{
		CTFPlayerInventory *pInventory = assert_cast< CTFPlayerInventory * >( m_pInventories[i].pInventory );
		pInventory->ValidateLoadout();
	}

#ifdef CLIENT_DLL
	SendLoadoutToServer();
#endif
}

//-----------------------------------------------------------------------------
// Purpose: Generate & store the base item details for each class & loadout slot
//-----------------------------------------------------------------------------
void CTFInventoryManager::GenerateBaseItems( void )
{
	// Purge our lists and make new
	m_pBaseLoadoutItems.PurgeAndDeleteElements();
	
	// Load a base top level invalid item
	if ( !m_pDefaultItem )
	{
		m_pDefaultItem = new CEconItemView;
	}
	m_pDefaultItem->Invalidate();
	//
	const CEconItemSchema::BaseItemDefinitionMap_t& mapItems = GetItemSchema()->GetBaseItemDefinitionMap();
	int iStart = 0;
	for ( int it = iStart; it != mapItems.InvalidIndex(); it = mapItems.NextInorder( it ) )
	{
		CEconItemView *pItem = new CEconItemView;
		pItem->Init( mapItems[it]->GetDefinitionIndex(), AE_USE_SCRIPT_VALUE, AE_USE_SCRIPT_VALUE, false );
		m_pBaseLoadoutItems.AddToTail( pItem );
	}
}

#ifdef CLIENT_DLL
//-----------------------------------------------------------------------------
// Purpose: Equips an item from the local item list. Passing INVALID_ITEM_ID
//			returns the slot to the stock item.
//-----------------------------------------------------------------------------
bool CTFInventoryManager::EquipItemInLoadout( int iClass, int iSlot, itemid_t iItemID )
{
	// If they pass in a INVALID_ITEM_ID item id, we're just clearing the loadout slot
	if ( iItemID == INVALID_ITEM_ID )
		return m_LocalInventory.ClearLoadoutSlot( iClass, iSlot );

	const item_definition_index_t unDefIndex = TF_GetDefIndexFromSchemaItemID( iItemID );
	if ( unDefIndex == INVALID_ITEM_DEF_INDEX )
		return false;

	return m_LocalInventory.EquipSchemaItem( iClass, iSlot, unDefIndex );
}

//-----------------------------------------------------------------------------
// Purpose: Fills out pList with all items that could fit into the specified loadout slot for a given class
//-----------------------------------------------------------------------------
int	CTFInventoryManager::GetAllUsableItemsForSlot( int iClass, int iSlot, CUtlVector<CEconItemView*> *pList )
{
	if ( iClass < TF_FIRST_NORMAL_CLASS || iClass >= TF_LAST_NORMAL_CLASS )
		return pList->Count();

	Assert( iSlot >= -1 && iSlot < CLASS_LOADOUT_POSITION_COUNT );

	int iCount = m_LocalInventory.GetItemCount();
	for ( int i = 0; i < iCount; i++ )
	{
		CEconItemView *pItem = m_LocalInventory.GetItem(i);
		CTFItemDefinition *pItemData = pItem->GetStaticData();
		if ( !pItemData )
			continue;

		if ( pItemData->GetEquipType() != EEquipType_t::EQUIP_TYPE_CLASS )
			continue;

		if ( !pItemData->CanBeUsedByClass(iClass) )
			continue;

		// Passing in iSlot of -1 finds all items usable by the class
		if ( iSlot >= 0 && pItemData->GetLoadoutSlot( iClass ) != iSlot )
			continue;

		pList->AddToTail( pItem );
	}

	return pList->Count();
}

#endif // CLIENT_DLL

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CEconItemView *CTFInventoryManager::GetItemInLoadoutForClass( int iClass, int iSlot, CSteamID *pID )
{
#ifdef CLIENT_DLL
	CSteamID localSteamID;
	if ( !pID )
	{
		// If they didn't specify a steamID, use the local player
		if ( !steamapicontext || !steamapicontext->SteamUser() )
			return NULL;

		localSteamID = steamapicontext->SteamUser()->GetSteamID();
		pID = &localSteamID;
	}
#endif

	CTFPlayerInventory *pInv = GetInventoryForPlayer( *pID );
	if ( !pInv )
		return GetBaseItemForClass( iClass, iSlot );

	return pInv->GetItemInLoadout( iClass, iSlot );
}

CEconItemView *CTFInventoryManager::GetItemInLoadoutForAccount( int iSlot, CSteamID *pID )
{
#ifdef CLIENT_DLL
	if ( !pID )
	{
		// If they didn't specify a steamID, use the local player
		if ( !steamapicontext || !steamapicontext->SteamUser() )
			return NULL;

		CSteamID localSteamID = steamapicontext->SteamUser()->GetSteamID();
		pID = &localSteamID;
	}
#endif

	CTFPlayerInventory *pInv = GetInventoryForPlayer( *pID );
	if ( !pInv )
		return NULL;

	return pInv->GetItemInLoadout( GEconItemSchema().GetAccountIndex(), iSlot );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CTFPlayerInventory *CTFInventoryManager::GetInventoryForPlayer( const CSteamID &playerID )
{
	for ( int i = 0; i < m_pInventories.Count(); i++ )
	{
		if ( m_pInventories[i].pInventory->GetOwner() != playerID )
			continue;

		return assert_cast<CTFPlayerInventory*>( m_pInventories[i].pInventory );
	}

	return NULL;
}

#ifdef CLIENT_DLL
//-----------------------------------------------------------------------------
// Purpose: Items are never picked up, crafted or traded. Every item in the
//			schema is always available.
//-----------------------------------------------------------------------------
int CTFInventoryManager::GetNumItemPickedUpItems( void )
{
	return 0;
}

bool CTFInventoryManager::ShowItemsPickedUp( bool bForce, bool bReturnToGame, bool bNoPanel )
{
	return false;
}

void CTFInventoryManager::AcknowledgeItem( CEconItemView *pItem, bool bMoveToBackpack /* = true */ )
{
}

void CTFInventoryManager::ShowItemsCrafted( CUtlVector<itemid_t> *vecCraftedIndices )
{
}

bool CTFInventoryManager::CheckForRoomAndForceDiscard( void )
{
	return false;
}

void CTFInventoryManager::Update( float frametime )
{
	TM_ZONE_DEFAULT( TELEMETRY_LEVEL0 );
	m_LocalInventory.UpdateWeaponSkinRequest();
	TF_UpdateItemSchemaConnectionState();
	UpdateLoadoutForServer();

	BaseClass::Update( frametime );
}
#endif

bool CTFInventoryManager::SlotContainsBaseItems( EEquipType_t eType, int iSlot )
{
	Assert( eType != EEquipType_t::EQUIP_TYPE_INVALID );

	if ( eType == EEquipType_t::EQUIP_TYPE_ACCOUNT )
	{
		return !IsQuestSlot( iSlot );
	}

	// Passtime gun
	if ( (iSlot == LOADOUT_POSITION_UTILITY) && TFGameRules() && TFGameRules()->IsPasstimeMode() )
	{
		return true;
	}

	// Halloween spellbook
	if ( iSlot == LOADOUT_POSITION_ACTION )
	{
		if ( TFGameRules() && TFGameRules()->IsUsingSpells() )
			return true;

		if ( TFGameRules() && TFGameRules()->IsUsingGrapplingHook() )
			return true;
	}
	// Normal game
	return iSlot < LOADOUT_POSITION_HEAD;
}

//-----------------------------------------------------------------------------
// Purpose: Returns the item data for the base item in the loadout slot for a given class
//-----------------------------------------------------------------------------
CEconItemView *CTFInventoryManager::GetBaseItemForClass( int iClass, int iSlot )
{
	// There is no base account item
	if ( iClass == GEconItemSchema().GetAccountIndex() )
		return m_pDefaultItem;

	if ( !HushAsserts() )
	{
		AssertMsg( iClass >= TF_FIRST_NORMAL_CLASS && iClass < TF_CLASS_COUNT, "Invalid TF_CLASS_: %d", iClass );
	}
	Assert( iSlot >= 0 && iSlot < CLASS_LOADOUT_POSITION_COUNT );

	if ( iClass < TF_FIRST_NORMAL_CLASS || iClass >= TF_CLASS_COUNT || iSlot < 0 || iSlot >= CLASS_LOADOUT_POSITION_COUNT )
		return m_pDefaultItem;

	// Halloween spellbook
	if ( iSlot == LOADOUT_POSITION_ACTION )
	{
		CUtlVector< item_definition_index_t > stockActionItemDefIndices;

		static CSchemaItemDefHandle pItemDef_SpellBook( "TF_WEAPON_SPELLBOOK" );
		if ( TFGameRules() && TFGameRules()->IsUsingSpells() && pItemDef_SpellBook )
		{
			stockActionItemDefIndices.AddToTail( pItemDef_SpellBook->GetDefinitionIndex() );
		}

		static CSchemaItemDefHandle pItemDef_GrapplingHook( "TF_WEAPON_GRAPPLINGHOOK" );
		if ( TFGameRules() && TFGameRules()->IsUsingGrapplingHook() && pItemDef_GrapplingHook )
		{
			stockActionItemDefIndices.AddToTail( pItemDef_GrapplingHook->GetDefinitionIndex() );
		}

		static CSchemaItemDefHandle pItemDef_MvMCanteen( "Default Power Up Canteen (MvM)" );
		if ( TFGameRules() && TFGameRules()->IsMannVsMachineMode() && pItemDef_MvMCanteen )
		{
			stockActionItemDefIndices.AddToTail( pItemDef_MvMCanteen->GetDefinitionIndex() );
		}
		
		// Traverse List
		for ( CEconItemView *pActionItem : m_pBaseLoadoutItems )
		{
			for ( item_definition_index_t defIndex : stockActionItemDefIndices )
			{
				if ( pActionItem->GetItemDefIndex() == defIndex )
					return pActionItem;
			}
		}
	}

	if ( iSlot >= LOADOUT_POSITION_HEAD )
		return m_pDefaultItem;

	// Traverse List
	FOR_EACH_VEC( m_pBaseLoadoutItems, iItem )
	{
		if ( m_pBaseLoadoutItems[iItem]->GetItemDefinition()->GetLoadoutSlot( iClass ) == iSlot )
			return m_pBaseLoadoutItems[iItem];
	}

	return m_pDefaultItem;
}

//-----------------------------------------------------------------------------
// Purpose: Fills out the vector with the sets that are currently active on the specified player & class
//-----------------------------------------------------------------------------
void CTFInventoryManager::GetActiveSets( CUtlVector<const CEconItemSetDefinition *> *pItemSets, CSteamID steamIDForPlayer, int iClass )
{
	pItemSets->Purge();

	CEconItemSchema *pSchema = ItemSystem()->GetItemSchema();
	if ( !pSchema )
		return;

	// Loop through all the items we have equipped, and build a list of only set items
	// Accumulate a list of our equipped set items.
	CUtlVector<CEconItemView*> equippedSetItems;
	for ( int i = 0; i < CLASS_LOADOUT_POSITION_COUNT; i++ )
	{
		CEconItemView *pItem = NULL;

#ifdef GAME_DLL
		// On the server we need to look at what the player actually has equipped
		// because they might be on a tournament server that's using an item_whitelist
		CTFPlayer *pPlayer = ToTFPlayer( GetPlayerBySteamID( steamIDForPlayer ) );
		if ( pPlayer && pPlayer->Inventory() )
		{
			pItem = pPlayer->GetEquippedItemForLoadoutSlot( i );
		}
#else
		pItem = TFInventoryManager()->GetItemInLoadoutForClass( iClass, i, &steamIDForPlayer );
#endif		

		if ( !pItem )
			continue;

		CEconItemDefinition* pData = pItem->GetStaticData();
		if ( !pData )
			continue;

		// Ignore items that don't have set bonuses.
		if ( !pData->GetItemSetDefinition() )
			continue;

		// Make sure this item isn't failing a Holiday restriction before giving out the set bonus!
		if ( pData->GetHolidayRestriction() )
		{
			int iHolidayRestriction = UTIL_GetHolidayForString( pData->GetHolidayRestriction() );
			if ( iHolidayRestriction != kHoliday_None && (!TFGameRules() || !TFGameRules()->IsHolidayActive( iHolidayRestriction )) )
				continue;
		}

		equippedSetItems.AddToTail( pItem );
	}

	// Find out which sets to apply.
	CUtlVector<const char*> testedSets;
	for ( int inv = 0; inv < equippedSetItems.Count(); inv++ )
	{
		CEconItemView *pItem = equippedSetItems[inv];
		if ( !pItem )
			continue;

		const CEconItemSetDefinition *pItemSet = pItem->GetStaticData()->GetItemSetDefinition();
		if ( !pItemSet )
			continue;

		if ( testedSets.HasElement( pItemSet->m_strName ) )
			continue; // Don't try to apply set bonuses we have already tested.

		testedSets.AddToTail( pItemSet->m_strName );

		// Count how much of this set we have equipped.
		int iSetItemsEquipped = 0;
		for ( int i=0; i<pItemSet->m_iItemDefs.Count(); i++ )
		{
			unsigned int iIndex = pItemSet->m_iItemDefs[i];

			for ( int j=0; j<equippedSetItems.Count(); j++ )
			{
				const CEconItemView *pTestItem = equippedSetItems[j];
				const item_definition_index_t unEquippedItemSetDefIndex = pTestItem->GetItemDefinition()->GetSetItemRemap();

				if ( iIndex == unEquippedItemSetDefIndex )
				{
					iSetItemsEquipped++;
					break;
				}
			}
		}

		// Note: this logic will break if we ever have sets that have misc-slot items where we can have multiple items
		// of the same type with different remaps equipped.
		if ( iSetItemsEquipped == pItemSet->m_iItemDefs.Count() )
		{
			// The entire set is equipped. 
			pItemSets->AddToTail( pItemSet );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: We're generating a base item. We need to add the game-specific keys to the criteria so that it'll find the right base item.
//-----------------------------------------------------------------------------
void CTFInventoryManager::AddBaseItemCriteria( baseitemcriteria_t *pCriteria, CItemSelectionCriteria *pSelectionCriteria )
{
	pSelectionCriteria->BAddCondition( "used_by_classes", k_EOperator_Subkey_Contains, ItemSystem()->GetItemSchema()->GetClassUsabilityStrings()[pCriteria->iClass], true );
	pSelectionCriteria->BAddCondition( "item_slot", k_EOperator_String_EQ, ItemSystem()->GetItemSchema()->GetLoadoutStrings( EEquipType_t::EQUIP_TYPE_CLASS )[pCriteria->iSlot], true );
}


//=======================================================================================================================
// TF PLAYER INVENTORY
//=======================================================================================================================

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CTFPlayerInventory::CTFPlayerInventory()
{
#ifdef CLIENT_DLL
	for ( int i = 0; i < TF_TEAM_COUNT; ++i )
		m_CachedBaseTextureLowRes[ i ].SetLessFunc( DefLessFunc( itemid_t ) );

	m_mapCustomizations.SetLessFunc( DefLessFunc( item_definition_index_t ) );

	memset( m_ActivePreset, 0, sizeof( m_ActivePreset ) );

	// INVALID_ITEM_DEF_INDEX is all bits set
	memset( m_PresetItems, 0xFF, sizeof( m_PresetItems ) );
	COMPILE_TIME_ASSERT( INVALID_ITEM_DEF_INDEX == 0xFFFF );
#endif

	ClearClassLoadoutChangeTracking();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CTFPlayerInventory::~CTFPlayerInventory()
{
#ifdef CLIENT_DLL
	for ( int iTeam = 0; iTeam < TF_TEAM_COUNT; ++iTeam )
	{
		FOR_EACH_MAP_FAST( m_CachedBaseTextureLowRes[ iTeam ], i )
			m_CachedBaseTextureLowRes[ iTeam ][ i ]->Release();
		m_CachedBaseTextureLowRes[ iTeam ].RemoveAll();
	}
#endif
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CTFPlayerInventory::IsValidLoadoutPosition( int iClass, int iSlot )
{
	return iClass >= TF_FIRST_NORMAL_CLASS && iClass < TF_LAST_NORMAL_CLASS
		&& iSlot >= 0 && iSlot < CLASS_LOADOUT_POSITION_COUNT;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
const SLoadoutEntry &CTFPlayerInventory::GetLoadoutEntry( int iClass, int iSlot ) const
{
	static const SLoadoutEntry s_StockEntry;
	if ( !IsValidLoadoutPosition( iClass, iSlot ) )
		return s_StockEntry;

	return m_LoadoutEntries[iClass][iSlot];
}

//-----------------------------------------------------------------------------
// Purpose: Sets a loadout slot. Returns true if the loadout changed.
//-----------------------------------------------------------------------------
bool CTFPlayerInventory::SetLoadoutEntry( int iClass, int iSlot, const SLoadoutEntry &newEntry )
{
	if ( !IsValidLoadoutPosition( iClass, iSlot ) )
		return false;

	SLoadoutEntry entry = newEntry;
	TF_ValidateLoadoutEntry( iClass, iSlot, entry );

	if ( entry == m_LoadoutEntries[iClass][iSlot] )
		return false;

	m_LoadoutEntries[iClass][iSlot] = entry;
	RebuildLoadoutView( iClass, iSlot );
	m_bLoadoutChanged[iClass] = true;
	return true;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFPlayerInventory::RebuildLoadoutView( int iClass, int iSlot )
{
	CEconItemView &view = m_LoadoutViews[iClass][iSlot];
	const SLoadoutEntry &entry = m_LoadoutEntries[iClass][iSlot];

	if ( entry.IsStock() )
	{
		view.Invalidate();
		view.GetAttributeList()->DestroyAllAttributes();
		return;
	}

	TF_BuildItemViewForEntry( entry, &view );
	view.SetOverrideAccountID( m_OwnerID.GetAccountID() );

#ifdef CLIENT_DLL
	QueueWeaponSkinRequest( &view );
#endif
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFPlayerInventory::ResetLoadout( void )
{
	for ( int iClass = TF_FIRST_NORMAL_CLASS; iClass < TF_LAST_NORMAL_CLASS; iClass++ )
	{
		for ( int iSlot = 0; iSlot < CLASS_LOADOUT_POSITION_COUNT; iSlot++ )
		{
			SetLoadoutEntry( iClass, iSlot, SLoadoutEntry() );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Re-validates every entry against the current schema
//-----------------------------------------------------------------------------
void CTFPlayerInventory::ValidateLoadout( void )
{
	for ( int iClass = TF_FIRST_NORMAL_CLASS; iClass < TF_LAST_NORMAL_CLASS; iClass++ )
	{
#ifdef CLIENT_DLL
		if ( InventoryManager()->GetLocalInventory() == this )
		{
			ApplyActivePresetToClass( iClass );
			continue;
		}
#endif

		for ( int iSlot = 0; iSlot < CLASS_LOADOUT_POSITION_COUNT; iSlot++ )
		{
			// Rebuild every view, since definitions may have changed even if the indices didn't
			SLoadoutEntry entry = m_LoadoutEntries[iClass][iSlot];
			TF_ValidateLoadoutEntry( iClass, iSlot, entry );
			m_LoadoutEntries[iClass][iSlot] = entry;
			RebuildLoadoutView( iClass, iSlot );
			m_bLoadoutChanged[iClass] = true;
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFPlayerInventory::ClearClassLoadoutChangeTracking( void )
{
	memset( m_bLoadoutChanged, 0, sizeof( m_bLoadoutChanged ) );
}

//-----------------------------------------------------------------------------
// Purpose: Returns the item in the specified loadout slot for a given class
//-----------------------------------------------------------------------------
CEconItemView *CTFPlayerInventory::GetItemInLoadout( int iClass, int iSlot )
{
	if ( !IsValidLoadoutPosition( iClass, iSlot ) )
		return NULL;

	// If we don't have an item in the loadout at that slot, we return the base item
	if ( !m_LoadoutEntries[iClass][iSlot].IsStock() && m_LoadoutViews[iClass][iSlot].IsValid() )
		return &m_LoadoutViews[iClass][iSlot];

	return TFInventoryManager()->GetBaseItemForClass( iClass, iSlot );
}

#ifdef GAME_DLL
//-----------------------------------------------------------------------------
// Purpose: Applies the loadout a client sent.
//			Format: "loadout" { "<class>" { "<slot>" { "def" <defindex> <customizations> } } }
//			Any class & slot that isn't listed uses the stock item.
//-----------------------------------------------------------------------------
bool CTFPlayerInventory::ApplyLoadoutFromKV( KeyValues *pKV )
{
	if ( !pKV )
		return false;

	SLoadoutEntry newEntries[ TF_CLASS_COUNT ][ CLASS_LOADOUT_POSITION_COUNT ];

	FOR_EACH_TRUE_SUBKEY( pKV, pClassKV )
	{
		const int iClass = V_atoi( pClassKV->GetName() );
		if ( iClass < TF_FIRST_NORMAL_CLASS || iClass >= TF_LAST_NORMAL_CLASS )
		{
			DevMsg( "Loadout: ignoring unknown class \"%s\"\n", pClassKV->GetName() );
			continue;
		}

		FOR_EACH_TRUE_SUBKEY( pClassKV, pSlotKV )
		{
			const int iSlot = V_atoi( pSlotKV->GetName() );
			if ( iSlot < 0 || iSlot >= CLASS_LOADOUT_POSITION_COUNT )
			{
				DevMsg( "Loadout: ignoring unknown slot \"%s\" for class %d\n", pSlotKV->GetName(), iClass );
				continue;
			}

			SLoadoutEntry &entry = newEntries[iClass][iSlot];
			entry.m_unDefIndex = (item_definition_index_t)pSlotKV->GetInt( "def", INVALID_ITEM_DEF_INDEX );
			TF_ReadCustomizationFromKV( pSlotKV, entry.m_Custom );
		}
	}

	for ( int iClass = TF_FIRST_NORMAL_CLASS; iClass < TF_LAST_NORMAL_CLASS; iClass++ )
	{
		// Items are validated in slot order, so earlier slots win equip region conflicts
		equip_region_mask_t unUsedRegions = 0;
		for ( int iSlot = 0; iSlot < CLASS_LOADOUT_POSITION_COUNT; iSlot++ )
		{
			SLoadoutEntry &entry = newEntries[iClass][iSlot];
			TF_ValidateLoadoutEntry( iClass, iSlot, entry );

			if ( !entry.IsStock() )
			{
				const CTFItemDefinition *pDef = GetItemSchema()->GetTFItemDefinition( entry.m_unDefIndex );
				const equip_region_mask_t unRegions = pDef ? pDef->GetEquipRegionMask() : 0;
				if ( unRegions & unUsedRegions )
				{
					entry.Reset();
				}
				unUsedRegions |= unRegions;
			}

			SetLoadoutEntry( iClass, iSlot, entry );
		}
	}

	return true;
}
#endif // GAME_DLL

#ifdef CLIENT_DLL
//-----------------------------------------------------------------------------
// Purpose: Returns the slot to the stock item
//-----------------------------------------------------------------------------
bool CTFPlayerInventory::ClearLoadoutSlot( int iClass, int iSlot )
{
	if ( !IsValidLoadoutPosition( iClass, iSlot ) )
		return false;

	const int iPreset = m_ActivePreset[iClass];
	if ( m_PresetItems[iPreset][iClass][iSlot] == INVALID_ITEM_DEF_INDEX )
		return false;

	m_PresetItems[iPreset][iClass][iSlot] = INVALID_ITEM_DEF_INDEX;
	ApplyActivePresetToClass( iClass );
	SaveLocalLoadout();
	TFInventoryManager()->SendLoadoutToServer();
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Equips a picked definition in the active preset
//-----------------------------------------------------------------------------
bool CTFPlayerInventory::EquipSchemaItem( int iClass, int iSlot, item_definition_index_t unDefIndex )
{
	if ( !IsValidLoadoutPosition( iClass, iSlot ) )
		return false;

	if ( unDefIndex == INVALID_ITEM_DEF_INDEX )
		return ClearLoadoutSlot( iClass, iSlot );

	SLoadoutEntry entry;
	entry.m_unDefIndex = unDefIndex;
	entry.m_Custom = GetItemCustomization( unDefIndex );
	if ( !TF_ValidateLoadoutEntry( iClass, iSlot, entry ) )
		return false;

	const CTFItemDefinition *pDef = GetItemSchema()->GetTFItemDefinition( unDefIndex );
	const equip_region_mask_t unRegions = pDef->GetEquipRegionMask();

	const int iPreset = m_ActivePreset[iClass];
	item_definition_index_t *pPresetSlots = m_PresetItems[iPreset][iClass];
	for ( int i = 0; i < CLASS_LOADOUT_POSITION_COUNT; i++ )
	{
		if ( i == iSlot || pPresetSlots[i] == INVALID_ITEM_DEF_INDEX )
			continue;

		// An item can only be equipped once, and the newly equipped item
		// wins any equip region conflicts.
		const CTFItemDefinition *pOtherDef = GetItemSchema()->GetTFItemDefinition( pPresetSlots[i] );
		if ( pPresetSlots[i] == unDefIndex || ( pOtherDef && ( pOtherDef->GetEquipRegionMask() & unRegions ) ) )
		{
			pPresetSlots[i] = INVALID_ITEM_DEF_INDEX;
		}
	}

	pPresetSlots[iSlot] = unDefIndex;
	ApplyActivePresetToClass( iClass );
	SaveLocalLoadout();
	TFInventoryManager()->SendLoadoutToServer();
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Applies the active preset and the customizations to the loadout
//-----------------------------------------------------------------------------
void CTFPlayerInventory::ApplyActivePresetToClass( int iClass )
{
	const int iPreset = m_ActivePreset[iClass];
	for ( int iSlot = 0; iSlot < CLASS_LOADOUT_POSITION_COUNT; iSlot++ )
	{
		SLoadoutEntry entry;
		entry.m_unDefIndex = m_PresetItems[iPreset][iClass][iSlot];
		if ( !entry.IsStock() )
		{
			entry.m_Custom = GetItemCustomization( entry.m_unDefIndex );
		}

		SetLoadoutEntry( iClass, iSlot, entry );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Builds one item per selectable schema definition for the loadout UI
//-----------------------------------------------------------------------------
void CTFPlayerInventory::RebuildSchemaItems( void )
{
	m_aInventoryItems.Purge();
	DirtyItemHandles();

	uint32 unPosition = 0;
	const CEconItemSchema::SortedItemDefinitionMap_t &mapItems = GetItemSchema()->GetSortedItemDefinitionMap();
	FOR_EACH_MAP( mapItems, i )
	{
		const CTFItemDefinition *pDef = static_cast< const CTFItemDefinition * >( mapItems[i] );
		if ( !TF_IsSchemaItemSelectable( pDef ) )
			continue;

		SLoadoutEntry entry;
		entry.m_unDefIndex = pDef->GetDefinitionIndex();
		entry.m_Custom = GetItemCustomization( entry.m_unDefIndex );

		CEconItemView item;
		TF_BuildItemViewForEntry( entry, &item );
		if ( !item.IsValid() )
			continue;

		item.SetInventoryPosition( ++unPosition );
		m_aInventoryItems.InsertNoSort( item );
	}

	m_aInventoryItems.RedoSort( true );
	DirtyItemHandles();

	NotifyListeners();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CEconItemView *CTFPlayerInventory::GetSchemaItem( item_definition_index_t unDefIndex )
{
	FOR_EACH_VEC( m_aInventoryItems, i )
	{
		if ( TF_GetDefIndexFromSchemaItemID( m_aInventoryItems[i].GetItemID() ) == unDefIndex )
			return &m_aInventoryItems[i];
	}

	return NULL;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
const SLoadoutCustomization &CTFPlayerInventory::GetItemCustomization( item_definition_index_t unDefIndex ) const
{
	static const SLoadoutCustomization s_DefaultCustomization;

	auto idx = m_mapCustomizations.Find( unDefIndex );
	if ( idx == m_mapCustomizations.InvalidIndex() )
		return s_DefaultCustomization;

	return m_mapCustomizations[idx];
}

//-----------------------------------------------------------------------------
// Purpose: Customizations are stored per picked definition
//-----------------------------------------------------------------------------
void CTFPlayerInventory::SetItemCustomization( item_definition_index_t unDefIndex, const SLoadoutCustomization &newCustom )
{
	const CTFItemDefinition *pDef = GetItemSchema()->GetTFItemDefinition( unDefIndex );
	if ( !pDef )
		return;

	SLoadoutCustomization custom = newCustom;
	TF_SanitizeCustomization( pDef, custom );

	if ( custom == GetItemCustomization( unDefIndex ) )
		return;

	if ( custom.IsDefault() )
	{
		m_mapCustomizations.Remove( unDefIndex );
	}
	else
	{
		m_mapCustomizations.InsertOrReplace( unDefIndex, custom );
	}

	// Rebuild the item for the loadout UI. Its ID changes along with its look.
	CEconItemView *pItem = GetSchemaItem( unDefIndex );
	if ( pItem )
	{
		const uint32 unPosition = pItem->GetInventoryPosition();

		SLoadoutEntry entry;
		entry.m_unDefIndex = unDefIndex;
		entry.m_Custom = custom;
		TF_BuildItemViewForEntry( entry, pItem );
		pItem->SetInventoryPosition( unPosition );
		DirtyItemHandles();
	}

	// Update every class that uses this item
	for ( int iClass = TF_FIRST_NORMAL_CLASS; iClass < TF_LAST_NORMAL_CLASS; iClass++ )
	{
		ApplyActivePresetToClass( iClass );
	}

	SaveLocalLoadout();
	NotifyListeners();
	TFInventoryManager()->SendLoadoutToServer();
}

//-----------------------------------------------------------------------------
// Purpose: Loads the local loadout file.
//
//	"loadout"
//	{
//		"active_preset"		{ "<class name>" "<preset>" }
//		"presets"			{ "<preset>" { "<class name>" { "<slot>" "<defindex>" } } }
//		"customizations"	{ "<defindex>" { "style" .. "paint" .. "paintkit" .. "wear" .. "seed" .. "australium" .. "festive" .. } }
//	}
//-----------------------------------------------------------------------------
void CTFPlayerInventory::LoadLocalLoadout( void )
{
	m_mapCustomizations.Purge();
	memset( m_ActivePreset, 0, sizeof( m_ActivePreset ) );
	memset( m_PresetItems, 0xFF, sizeof( m_PresetItems ) );

	KeyValues *pLoadoutKV = new KeyValues( "loadout" );
	if ( g_pFullFileSystem && pLoadoutKV->LoadFromFile( g_pFullFileSystem, LOCAL_LOADOUT_FILE, "MOD" ) )
	{
		// Customizations
		KeyValues *pCustomizationsKV = pLoadoutKV->FindKey( "customizations" );
		if ( pCustomizationsKV )
		{
			FOR_EACH_TRUE_SUBKEY( pCustomizationsKV, pItemKV )
			{
				const item_definition_index_t unDefIndex = (item_definition_index_t)V_atoi( pItemKV->GetName() );
				const CTFItemDefinition *pDef = GetItemSchema()->GetTFItemDefinition( unDefIndex );
				if ( !pDef )
					continue;

				SLoadoutCustomization custom;
				TF_ReadCustomizationFromKV( pItemKV, custom );
				TF_SanitizeCustomization( pDef, custom );
				if ( !custom.IsDefault() )
				{
					m_mapCustomizations.InsertOrReplace( unDefIndex, custom );
				}
			}
		}

		// Presets
		const int nPresets = MIN( (int)GetItemSchema()->GetNumAllowedItemPresets(), (int)CEconItemSchema::kMaxItemPresetCount );

		KeyValues *pActivePresetKV = pLoadoutKV->FindKey( "active_preset" );
		for ( int iClass = TF_FIRST_NORMAL_CLASS; iClass < TF_LAST_NORMAL_CLASS; iClass++ )
		{
			const int iPreset = pActivePresetKV ? pActivePresetKV->GetInt( g_aPlayerClassNames_NonLocalized[iClass] ) : 0;
			m_ActivePreset[iClass] = ( iPreset >= 0 && iPreset < nPresets ) ? iPreset : 0;
		}

		KeyValues *pPresetsKV = pLoadoutKV->FindKey( "presets" );
		for ( int iPreset = 0; pPresetsKV && iPreset < nPresets; iPreset++ )
		{
			KeyValues *pPresetKV = pPresetsKV->FindKey( CNumStr( iPreset ) );
			if ( !pPresetKV )
				continue;

			FOR_EACH_TRUE_SUBKEY( pPresetKV, pClassKV )
			{
				const int iClass = GetClassIndexFromString( pClassKV->GetName(), TF_LAST_NORMAL_CLASS );
				if ( iClass < TF_FIRST_NORMAL_CLASS || iClass >= TF_LAST_NORMAL_CLASS )
					continue;

				FOR_EACH_VALUE( pClassKV, pSlotKV )
				{
					const int iSlot = V_atoi( pSlotKV->GetName() );
					if ( iSlot < 0 || iSlot >= CLASS_LOADOUT_POSITION_COUNT )
						continue;

					SLoadoutEntry entry;
					entry.m_unDefIndex = (item_definition_index_t)pSlotKV->GetInt();
					if ( TF_ValidateLoadoutEntry( iClass, iSlot, entry ) && GetItemSchema()->GetItemDefinition( pSlotKV->GetInt() ) )
					{
						// Keep the picked definition even if it currently resolves to the stock item
						m_PresetItems[iPreset][iClass][iSlot] = (item_definition_index_t)pSlotKV->GetInt();
					}
				}
			}
		}
	}

	pLoadoutKV->deleteThis();

	RebuildSchemaItems();

	for ( int iClass = TF_FIRST_NORMAL_CLASS; iClass < TF_LAST_NORMAL_CLASS; iClass++ )
	{
		ApplyActivePresetToClass( iClass );
	}

	TFInventoryManager()->SendLoadoutToServer();
}

//-----------------------------------------------------------------------------
// Purpose: Saves the local loadout file
//-----------------------------------------------------------------------------
void CTFPlayerInventory::SaveLocalLoadout( void )
{
	if ( !g_pFullFileSystem )
		return;

	KeyValues *pLoadoutKV = new KeyValues( "loadout" );

	KeyValues *pActivePresetKV = pLoadoutKV->FindKey( "active_preset", true );
	for ( int iClass = TF_FIRST_NORMAL_CLASS; iClass < TF_LAST_NORMAL_CLASS; iClass++ )
	{
		pActivePresetKV->SetInt( g_aPlayerClassNames_NonLocalized[iClass], m_ActivePreset[iClass] );
	}

	KeyValues *pPresetsKV = pLoadoutKV->FindKey( "presets", true );
	const int nPresets = MIN( (int)GetItemSchema()->GetNumAllowedItemPresets(), (int)CEconItemSchema::kMaxItemPresetCount );
	for ( int iPreset = 0; iPreset < nPresets; iPreset++ )
	{
		KeyValues *pPresetKV = pPresetsKV->FindKey( CNumStr( iPreset ), true );
		for ( int iClass = TF_FIRST_NORMAL_CLASS; iClass < TF_LAST_NORMAL_CLASS; iClass++ )
		{
			KeyValues *pClassKV = pPresetKV->FindKey( g_aPlayerClassNames_NonLocalized[iClass], true );
			for ( int iSlot = 0; iSlot < CLASS_LOADOUT_POSITION_COUNT; iSlot++ )
			{
				const item_definition_index_t unDefIndex = m_PresetItems[iPreset][iClass][iSlot];
				if ( unDefIndex != INVALID_ITEM_DEF_INDEX )
				{
					pClassKV->SetInt( CNumStr( iSlot ), unDefIndex );
				}
			}
		}
	}

	KeyValues *pCustomizationsKV = pLoadoutKV->FindKey( "customizations", true );
	FOR_EACH_MAP_FAST( m_mapCustomizations, i )
	{
		KeyValues *pItemKV = pCustomizationsKV->FindKey( CNumStr( m_mapCustomizations.Key( i ) ), true );
		TF_WriteCustomizationToKV( m_mapCustomizations[i], pItemKV );
	}

	pLoadoutKV->SaveToFile( g_pFullFileSystem, LOCAL_LOADOUT_FILE, "MOD" );
	pLoadoutKV->deleteThis();
}

//-----------------------------------------------------------------------------
// Purpose: Clears every preset and customization back to stock
//-----------------------------------------------------------------------------
void CTFPlayerInventory::ResetLocalLoadout( void )
{
	m_mapCustomizations.Purge();
	memset( m_ActivePreset, 0, sizeof( m_ActivePreset ) );
	memset( m_PresetItems, 0xFF, sizeof( m_PresetItems ) );

	RebuildSchemaItems();

	for ( int iClass = TF_FIRST_NORMAL_CLASS; iClass < TF_LAST_NORMAL_CLASS; iClass++ )
	{
		ApplyActivePresetToClass( iClass );
	}

	SaveLocalLoadout();
	TFInventoryManager()->SendLoadoutToServer();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CTFPlayerInventory::EquipLocalPreset( equipped_class_t unClass, equipped_preset_t unPreset )
{
	if ( !InventoryManager()->IsPresetIndexValid( unPreset ) || unPreset >= CEconItemSchema::kMaxItemPresetCount )
		return false;

	if ( !IsValidLoadoutPosition( unClass, 0 ) )
		return false;

	m_ActivePreset[unClass] = unPreset;
	ApplyActivePresetToClass( unClass );
	SaveLocalLoadout();

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Writes the active loadout as the "loadout" message sent to the server
//-----------------------------------------------------------------------------
void CTFPlayerInventory::WriteLoadoutToKV( KeyValues *pKV )
{
	for ( int iClass = TF_FIRST_NORMAL_CLASS; iClass < TF_LAST_NORMAL_CLASS; iClass++ )
	{
		KeyValues *pClassKV = NULL;
		for ( int iSlot = 0; iSlot < CLASS_LOADOUT_POSITION_COUNT; iSlot++ )
		{
			const SLoadoutEntry &entry = m_LoadoutEntries[iClass][iSlot];
			if ( entry.IsStock() )
				continue;

			if ( !pClassKV )
			{
				pClassKV = pKV->FindKey( CNumStr( iClass ), true );
			}

			KeyValues *pSlotKV = pClassKV->FindKey( CNumStr( iSlot ), true );
			pSlotKV->SetInt( "def", entry.m_unDefIndex );
			TF_WriteCustomizationToKV( entry.m_Custom, pSlotKV );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Queue up generating the low res war paint texture for an item
//-----------------------------------------------------------------------------
void CTFPlayerInventory::QueueWeaponSkinRequest( const CEconItemView *pItem )
{
	if ( InventoryManager()->GetLocalInventory() != this )
		return;

	if ( !GetPaintKitDefIndex( pItem ) )
		return;

	const itemid_t nItemID = pItem->GetItemID();
	if ( m_CachedBaseTextureLowRes[ TF_TEAM_RED ].Find( nItemID ) != m_CachedBaseTextureLowRes[ TF_TEAM_RED ].InvalidIndex() )
		return;

	FOR_EACH_VEC( m_vecWeaponSkinRequestList, i )
	{
		if ( m_vecWeaponSkinRequestList[i].m_nID == nItemID )
			return;
	}

	SkinRequest_t req = { TF_TEAM_RED, nItemID, MDLHANDLE_INVALID };
	m_vecWeaponSkinRequestList.AddToTail( req );
}

//-----------------------------------------------------------------------------
// Purpose: Find the low res
//-----------------------------------------------------------------------------
ITexture *CTFPlayerInventory::GetWeaponSkinBaseLowRes( itemid_t nItemId, int iTeam ) const
{
	Assert( iTeam >= 0 && iTeam < TF_TEAM_COUNT );
	int index = m_CachedBaseTextureLowRes[ iTeam ].Find( nItemId );
	if ( index == m_CachedBaseTextureLowRes[ iTeam ].InvalidIndex() )
		return NULL;

	return m_CachedBaseTextureLowRes[ iTeam ][ index ];
}

//-----------------------------------------------------------------------------
// Purpose: Update weapon skin request list
//-----------------------------------------------------------------------------
void CTFPlayerInventory::UpdateWeaponSkinRequest()
{
	TM_ZONE_DEFAULT( TELEMETRY_LEVEL0 );

	FOR_EACH_VEC_BACK( m_vecWeaponSkinRequestList, i )
	{
		SkinRequest_t &req = m_vecWeaponSkinRequestList[i];
		CEconItemView *pItem = GetInventoryItemByItemID( req.m_nID );
		if ( !pItem )
		{
			m_vecWeaponSkinRequestList.Remove( i );
			continue;
		}

		// Have we loaded this one yet? If not, do it here.
		if ( mdlcache->IsErrorModel( req.m_hModel ) )
		{
			const char *pszModelName = pItem->GetPlayerDisplayModel( 0, 0 );
			if ( pszModelName )
			{
				MDLHandle_t hItemMDL = mdlcache->FindMDL( pszModelName );
				if ( mdlcache->IsErrorModel( hItemMDL ) )
				{
					AssertMsg( 0, "failed to find %s from mdlcache", pszModelName );
					m_vecWeaponSkinRequestList.Remove( i );
					continue;
				}

				req.m_hModel = hItemMDL;
			}
			else
			{
				AssertMsg( 0, "failed to precache weapon skin because there's no model" );
				m_vecWeaponSkinRequestList.Remove( i );
				continue;
			}
		}

		// Draw!
		{
			CMDL mdl;
			mdl.SetMDL( req.m_hModel );
			mdl.m_pProxyData = static_cast<IClientRenderable*>( pItem );

			pItem->SetWeaponSkinUseLowRes( true );
			int nRestoreTeam = pItem->GetTeamNumber();
			pItem->SetTeamNumber( req.m_nTeam );

			matrix3x4_t matIdentity;
			SetIdentityMatrix( matIdentity );
			IMaterial *pOverrideMaterial = pItem->GetMaterialOverride( pItem->GetTeamNumber() );

			if ( pOverrideMaterial )
				modelrender->ForcedMaterialOverride( pOverrideMaterial );

			mdl.Draw( matIdentity );

			if ( pOverrideMaterial )
				modelrender->ForcedMaterialOverride( NULL );

			pItem->SetTeamNumber( nRestoreTeam );
			pItem->SetWeaponSkinUseLowRes( false );
		}

		// Don't remove until it's complete.
		if ( pItem->GetWeaponSkinBase() )
		{
			Assert( pItem->GetWeaponSkinBaseCompositor() == NULL );
			ITexture* pTex = pItem->GetWeaponSkinBase();
			if ( pTex )
			{
				pTex->AddRef(); // We need to hold a ref to the texture.
				m_CachedBaseTextureLowRes[ req.m_nTeam ].InsertOrReplace( req.m_nID, pTex );
				pItem->SetWeaponSkinBase( NULL ); // Clean up.
			}

			// We do RED, then BLUE. Then drop it out of the list.
			if ( req.m_nTeam == TF_TEAM_BLUE )
			{
				Assert( !mdlcache->IsErrorModel( req.m_hModel ) );
				mdlcache->Release( req.m_hModel );
				m_vecWeaponSkinRequestList.Remove( i );
			}
			else
			{
				Assert( req.m_nTeam == TF_TEAM_RED );
				req.m_nTeam = TF_TEAM_BLUE;
			}
		}

		// Only do one of these per frame to avoid hitching.
		break;
	}
}
#endif // CLIENT_DLL

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFPlayerInventory::DumpInventoryToConsole( bool bRoot )
{
	if ( bRoot )
	{
		Msg("========================================\n");
#ifdef CLIENT_DLL
		Msg("(CLIENT) Inventory:\n");
#else
		Msg("(SERVER) Inventory for account (%d):\n", m_OwnerID.GetAccountID() );
#endif
		Msg("   Num items: %d\n", GetItemCount() );
	}

	for ( int iClass = TF_FIRST_NORMAL_CLASS; iClass < TF_LAST_NORMAL_CLASS; iClass++ )
	{
		for ( int iSlot = 0; iSlot < CLASS_LOADOUT_POSITION_COUNT; iSlot++ )
		{
			const SLoadoutEntry &entry = m_LoadoutEntries[iClass][iSlot];
			if ( entry.IsStock() )
				continue;

			const CEconItemView &view = m_LoadoutViews[iClass][iSlot];
			Msg( "   %s slot %d: %s (def %d, given def %d, ID %llu)\n", g_aPlayerClassNames_NonLocalized[iClass], iSlot,
				 view.GetStaticData() ? view.GetStaticData()->GetDefinitionName() : "<invalid>",
				 entry.m_unDefIndex, view.GetItemDefIndex(), view.GetItemID() );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Find the first item in the local user's inventory with the given def index
//-----------------------------------------------------------------------------
CEconItemView *CTFPlayerInventory::GetFirstItemOfItemDef( item_definition_index_t nDefIndex, CPlayerInventory* pInventory )
{
#ifdef CLIENT_DLL
	if ( pInventory == NULL )
	{
		pInventory = InventoryManager()->GetLocalInventory();
	}
#endif

	if ( !pInventory )
		return NULL;

	for ( int i = 0; i < pInventory->GetItemCount(); i++ )
	{
		CEconItemView *pItem = pInventory->GetItem(i);
		if ( pItem->GetItemDefIndex() == nDefIndex )
		{
			return pItem;
		}
	}

	return NULL;
}


//=======================================================================================================================
// TF INVENTORY MANAGER
//=======================================================================================================================

#ifdef CLIENT_DLL
// WTF: Declaring this inline caused a compiler bug.
CTFPlayerInventory	*CTFInventoryManager::GetLocalTFInventory( void )
{
	return &m_LocalInventory;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CTFInventoryManager::LoadPreset( equipped_class_t unClass, equipped_preset_t unPreset )
{
	if ( !IsValidPlayerClass( unClass ) )
		return false;

	if ( !IsPresetIndexValid( unPreset ) )
		return false;

	if ( m_flNextLoadPresetChange > gpGlobals->realtime )
	{
		Msg( "Loadout change denied. Changing presets too quickly.\n" );
		return false;
	}

	m_flNextLoadPresetChange = gpGlobals->realtime + 0.5f;

	if ( !m_LocalInventory.EquipLocalPreset( unClass, unPreset ) )
		return false;

	SendLoadoutToServer();
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Sends the local loadout to the server once we're in game
//-----------------------------------------------------------------------------
void CTFInventoryManager::SendLoadoutToServer( void )
{
	m_bLoadoutDirty = true;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFInventoryManager::UpdateLoadoutForServer( void )
{
	const bool bInGame = engine->IsInGame();

	// Every server we join needs our loadout
	if ( bInGame && !m_bWasInGame )
	{
		m_bLoadoutDirty = true;
	}
	m_bWasInGame = bInGame;

	if ( !bInGame || !m_bLoadoutDirty )
		return;

	m_bLoadoutDirty = false;

	// The engine takes ownership of the KeyValues
	extern ConVar tf_respawn_on_loadoutchanges;
	KeyValues *pKV = new KeyValues( "loadout" );
	pKV->SetBool( "respawn", tf_respawn_on_loadoutchanges.GetBool() );
	m_LocalInventory.WriteLoadoutToKV( pKV->FindKey( "items", true ) );
	engine->ServerCmdKeyValues( pKV );
}
#endif // CLIENT_DLL

#ifdef _DEBUG
#if defined(CLIENT_DLL)
CON_COMMAND_F( item_dumpinv, "Dumps the contents of a specified client inventory. Format: item_dumpinv", FCVAR_CHEAT )
#else
CON_COMMAND_F( item_dumpinv_sv, "Dumps the contents of a specified server inventory. Format: item_dumpinv_sv", FCVAR_CHEAT )
#endif
{
#if defined(CLIENT_DLL)
	CSteamID steamID = steamapicontext->SteamUser()->GetSteamID();
#else
	CSteamID steamID;
	CTFPlayer *pPlayer = ToTFPlayer( UTIL_GetCommandClient() );
	if ( !pPlayer || !pPlayer->GetSteamID( &steamID ) )
		return;
#endif

	CPlayerInventory *pInventory = TFInventoryManager()->GetInventoryForPlayer( steamID );
	if ( !pInventory )
	{
		Msg("No inventory for that player.\n");
		return;
	}

	pInventory->DumpInventoryToConsole( true );
}
#endif

#if defined( TF_CLIENT_DLL )
CON_COMMAND( load_itempreset, "Equip all items for a given preset on the player." )
{
	C_TFPlayer *pPlayer = C_TFPlayer::GetLocalTFPlayer();
	if ( !pPlayer )
		return;

	if ( args.ArgC() != 2 )
	{
		Msg( "Usage: \"load_itempreset <preset index>\" - <preset index> can be 0 to 3." );
		return;
	}

	if ( pPlayer->m_Shared.InCond( TF_COND_TAUNTING ) )
		return;

	equipped_class_t unClass = pPlayer->GetPlayerClass()->GetClassIndex();
	equipped_preset_t unPreset = atoi( args[1] );

	// The server respawns us if we're in a respawn room once it gets the new loadout
	TFInventoryManager()->LoadPreset( unClass, unPreset );
}

CON_COMMAND( save_loadout, "Save local loadout." )
{
	TFInventoryManager()->GetLocalTFInventory()->SaveLocalLoadout();
}

CON_COMMAND( clear_loadout, "Clear local loadout back to stock defaults" )
{
	TFInventoryManager()->GetLocalTFInventory()->ResetLocalLoadout();
}

CON_COMMAND( clear_loadout_ui, "Clear local loadout back to stock defaults (show confirmation)" )
{
	ShowConfirmDialog( "#TF_SDK_ClearLoadout_Title",
		"#TF_SDK_ClearLoadout_Desc",
		"#MessageBox_OK",
		"#cancel", []( bool bConfirmed, void* pContext )
		{
			if ( bConfirmed )
				engine->ClientCmd_Unrestricted( "clear_loadout\n" );
		} );
}
#endif	// TF_CLIENT_DLL
