//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================

#include "cbase.h"
#include "econ_item_inventory.h"
#include "vgui/ILocalize.h"
#include "tier3/tier3.h"
#include "econ_item_system.h"
#include "econ_item.h"
#include "econ_item_data.h"
#include "shareddefs.h"
#include "filesystem.h"
#include "econ_item_description.h"				// only for CSteamAccountIDAttributeCollector

#ifdef CLIENT_DLL
#include <igameevents.h>
#include "ienginevgui.h"
#include "localization_provider.h"
#include "econ_ui.h"
#include "econ/econ_item_preset.h"
#include "econ/confirm_dialog.h"
#include "clientsteamcontext.h"
#else
#include "props_shared.h"
#include "basemultiplayerplayer.h"
#endif

#if defined(TF_CLIENT_DLL) || defined(TF_DLL)
#endif


// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


#ifdef _DEBUG
ConVar item_inventory_debug( "item_inventory_debug", "0", FCVAR_REPLICATED | FCVAR_CHEAT );
#endif

#ifdef USE_DYNAMIC_ASSET_LOADING
//extern ConVar item_dynamicload;
#endif

#define ITEM_CLIENTACK_FILE			"item_clientacks.txt"

#ifdef _DEBUG
#ifdef CLIENT_DLL
ConVar item_debug_clientacks( "item_debug_clientacks", "0", FCVAR_CLIENTDLL | FCVAR_ARCHIVE );
#endif
#endif // _DEBUG

// Result codes strings for GC results.
const char* GCResultString[8] =
{
	"k_EGCMsgResponseOK",			// Request succeeded
	"k_EGCMsgResponseDenied",		// Request denied
	"k_EGCMsgResponseServerError",	// Request failed due to a temporary server error
	"k_EGCMsgResponseTimeout",		// Request timed out
	"k_EGCMsgResponseInvalid",		// Request was corrupt
	"k_EGCMsgResponseNoMatch",		// No item definition matched the request
	"k_EGCMsgResponseUnknownError",	// Request failed with an unknown error
	"k_EGCMsgResponseNotLoggedOn",	// Client not logged on to steam
};

CBasePlayer *GetPlayerBySteamID( const CSteamID &steamID )
{
	CSteamID steamIDPlayer;
	for ( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		CBasePlayer *pPlayer = UTIL_PlayerByIndex( i );
		if ( pPlayer == nullptr )
			continue;

		if ( pPlayer->GetSteamID( &steamIDPlayer ) == false )
			continue;

		if ( steamIDPlayer == steamID )
			return pPlayer;
	}
	return nullptr;
}

// Inventory Less function.
// Used to sort the inventory items into their positions.
bool CInventoryListLess::Less( const CEconItemView &src1, const CEconItemView &src2, void *pCtx )
{
	int iPos1 = src1.GetInventoryPosition();
	int iPos2 = src2.GetInventoryPosition();

	// Context can be specified to point to a func that extracts the position from the backend position.
	// Necessary if your inventory packs a bunch of info into the position instead of using it just as a position.
	if ( pCtx )
	{
		auto *pInv = (CPlayerInventory*)pCtx;
		iPos1 = pInv->ExtractInventorySortPosition( iPos1 );
		iPos2 = pInv->ExtractInventorySortPosition( iPos2 );
	}

	if ( iPos1 < iPos2 )
		return true;

	return false;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CInventoryManager::CInventoryManager( void )
#ifdef CLIENT_DLL
	: m_mapPersonaNamesCache( DefLessFunc( uint32 ) )
	, m_sPersonaStateChangedCallback( this, &CInventoryManager::OnPersonaStateChanged )
	, m_personaNameRequests( DefLessFunc( uint64 ) )
#endif
{
#ifdef CLIENT_DLL
	m_pkvItemClientAckFile = nullptr;
	m_bClientAckDirty = false;
	m_flNextLoadPresetChange = 0.0f;
	m_bLoggedOnToSteam = false;
#endif
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInventoryManager::SteamRequestInventory( CPlayerInventory *pInventory, CSteamID pSteamID, IInventoryUpdateListener *pListener )
{
	// SteamID must be valid
	if ( !pSteamID.IsValid() || !pSteamID.BIndividualAccount() )
	{
		if ( !HushAsserts() )
		{
			Assert( pSteamID.IsValid() );
			Assert( pSteamID.BIndividualAccount() );
		}
		return;
	}

	// If we haven't seen this inventory before, register it
	bool bFound = false;
	for ( int i = 0; i < m_pInventories.Count(); i++ )
	{
		if ( m_pInventories[i].pInventory == pInventory )
		{
			bFound = true;
			break;
		}
	}
	if ( !bFound )
	{
		int iIdx = m_pInventories.AddToTail();
		m_pInventories[iIdx].pInventory = pInventory;
		m_pInventories[iIdx].pListener = pListener;
	}

	// Inventories are built from the item schema, so they are available immediately
	pInventory->RequestInventory( pSteamID );

	if( pListener )
	{
		pInventory->AddListener( pListener );
	}

	pInventory->NotifyListeners();
}


//-----------------------------------------------------------------------------
// Purpose: Called when a gameserver connects to steam.
//-----------------------------------------------------------------------------
void CInventoryManager::GameServerSteamAPIActivated()
{
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CPlayerInventory *CInventoryManager::GetInventoryForAccount( uint32 iAccountID )
{
	FOR_EACH_VEC( m_pInventories, i )
	{
		if ( m_pInventories[i].pInventory->GetOwner().GetAccountID() == iAccountID )
			return m_pInventories[i].pInventory;
	}
	return nullptr;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInventoryManager::DeregisterInventory( CPlayerInventory *pInventory )
{
	int iCount = m_pInventories.Count();
	for ( int i = iCount-1; i >= 0; i-- )
	{
		if ( m_pInventories[i].pInventory == pInventory )
		{
			m_pInventories.Remove(i);
		}
	}
}


#ifdef CLIENT_DLL
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CInventoryManager::IsPresetIndexValid( equipped_preset_t unPreset )
{
	const bool bResult = GetItemSchema()->IsValidPreset( unPreset );
	AssertMsg( bResult, "Invalid preset index!" );
	return bResult;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CInventoryManager::LoadPreset( equipped_class_t unClass, equipped_preset_t unPreset )
{
	if ( !IsValidPlayerClass( unClass ) )
		return false;

	if ( !IsPresetIndexValid( unPreset ) )
		return false;

	// Presets are stored by the game-specific inventory manager
	return false;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInventoryManager::UpdateLocalInventory( void )
{
	if ( steamapicontext->SteamUser() && GetLocalInventory() )
	{
		CSteamID steamID = steamapicontext->SteamUser()->GetSteamID();
		if ( steamID.IsValid() ) // make sure we're logged in and we know who we are
		{
			SteamRequestInventory( GetLocalInventory(), steamID );
		}
	}	
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInventoryManager::OnPersonaStateChanged( PersonaStateChange_t *info )
{
	if ( ( info->m_nChangeFlags & k_EPersonaChangeName ) != 0 )
		m_personaNameRequests.InsertOrReplace( info->m_ulSteamID, true );
}

#endif

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CInventoryManager::Init( void )
{
	// Initialize the item system.
	ItemSystem()->Init();
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInventoryManager::PostInit( void )
{
	ItemSystem()->PostInit();
}


//-----------------------------------------------------------------------------
void CInventoryManager::Shutdown()
{
	int nInventoryCount = m_pInventories.Count();
	for ( int iInventory = 0; iInventory < nInventoryCount; ++iInventory )
	{
		CPlayerInventory *pInventory = m_pInventories[iInventory].pInventory;
		if ( pInventory )
		{
			pInventory->Clear();
		}
	}
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInventoryManager::LevelInitPreEntity( void )
{
	// Throw out any testitem definitions
	for ( int i = 0; i < TI_TYPE_COUNT; i++ )
	{
		int iNewDef = TESTITEM_DEFINITIONS_BEGIN_AT + i;
		ItemSystem()->GetItemSchema()->ItemTesting_DiscardTestDefinition( iNewDef );
	}

	// Precache all item models we've got
#ifdef GAME_DLL
	CUtlVector<const char *> vecPrecacheModelStrings;
#endif // GAME_DLL
	const CEconItemSchema::ItemDefinitionMap_t& mapItemDefs = ItemSystem()->GetItemSchema()->GetItemDefinitionMap();
	FOR_EACH_MAP_FAST( mapItemDefs, i )
	{
		CEconItemDefinition *pData = mapItemDefs[i];

		pData->SetHasBeenLoaded( true );

#ifdef GAME_DLL
		bool bDynamicLoad = false;
#ifdef USE_DYNAMIC_ASSET_LOADING
		bDynamicLoad = true;//item_dynamicload.GetBool();
#endif // USE_DYNAMIC_ASSET_LOADING
		pData->GeneratePrecacheModelStrings( bDynamicLoad, &vecPrecacheModelStrings );

		// Precache the models and the gibs for everything the definition requested.
		FOR_EACH_VEC( vecPrecacheModelStrings, i )
		{
			// Ignore any objects which requested an empty precache string for whatever reason.
			if ( vecPrecacheModelStrings[i] && vecPrecacheModelStrings[i][0] )
			{
				int iModelIndex = CBaseEntity::PrecacheModel( vecPrecacheModelStrings[i] );
				PrecacheGibsForModel( iModelIndex );
			}
		}

		vecPrecacheModelStrings.RemoveAll();

		pData->GeneratePrecacheSoundStrings( bDynamicLoad, &vecPrecacheModelStrings );

		// Precache the sounds for everything
		FOR_EACH_VEC( vecPrecacheModelStrings, i )
		{
			// Ignore any objects which requested an empty precache string for whatever reason.
			if ( vecPrecacheModelStrings[i] && vecPrecacheModelStrings[i][0] )
			{
				CBaseEntity::PrecacheScriptSound( vecPrecacheModelStrings[i] );
			}
		}

		vecPrecacheModelStrings.RemoveAll();
#endif
	}

	// We reset the cached attribute class strings, since it's invalidated by level changes
	ItemSystem()->ResetAttribStringCache();

#ifdef GAME_DLL
	ItemSystem()->ReloadWhitelist();
#endif
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInventoryManager::LevelShutdownPostEntity( void )
{
	// We reset the cached attribute class strings, since it's invalidated by level changes
	ItemSystem()->ResetAttribStringCache();
}


//-----------------------------------------------------------------------------
// Purpose: Lets the client know that we're now ready to mess with inventory
//-----------------------------------------------------------------------------
#ifdef CLIENT_DLL
void CInventoryManager::SendItemSystemConnectedEvent( void )
{
	IGameEvent *event = gameeventmanager->CreateEvent( "econ_inventory_connected" );
	if ( event )
	{
		gameeventmanager->FireEventClientSide( event );
	}
}
#endif


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInventoryManager::RemovePendingRequest( CSteamID *pSteamID )
{
#ifdef CLIENT_DLL
	// Only the client, all requests are for the local player. Clear them all.
	m_hPendingInventoryRequests.Purge();
	return;
#endif

	// On the server, remove all requests for the specified steam id
	int iCount = m_hPendingInventoryRequests.Count();
	for ( int i = iCount-1; i >= 0; i-- )
	{
		if ( m_hPendingInventoryRequests[i].pID == *pSteamID )
		{
			m_hPendingInventoryRequests.Remove(i);
		}
	}
}

#ifdef CLIENT_DLL
//-----------------------------------------------------------------------------
// Purpose: Tries to move the specified item into the player's backpack.
//			FAILS if the backpack is full. Returns false in that case.
//-----------------------------------------------------------------------------
bool CInventoryManager::SetItemBackpackPosition( CEconItemView *pItem, uint32 iPosition, bool bForceUnequip, bool bAllowOverflow )
{
	CPlayerInventory *pInventory = GetLocalInventory();
	if ( !pInventory )
		return false;

	const int iMaxItems = pInventory->GetMaxItemCount();
	if ( !iPosition )
	{
		// Build a list of empty slots. We track extra slots beyond the backpack for overflow.
		CUtlVector< bool > bFilledSlots;
		bFilledSlots.SetSize( iMaxItems * 2 );
		for ( int i = 0; i < bFilledSlots.Count(); ++i )
		{
			bFilledSlots[i] = false;
		}
		for ( int i = 0; i < pInventory->GetItemCount(); i++ )
		{
			CEconItemView *pTmpItem = pInventory->GetItem(i);
			// Ignore the item we're moving.
			if ( pTmpItem == pItem )
				continue;

			int iBackpackPos = GetBackpackPositionFromBackend( pTmpItem->GetInventoryPosition() );
			if ( iBackpackPos >= 0 && iBackpackPos < bFilledSlots.Count() )
			{
				bFilledSlots[iBackpackPos] = true;
			}
		}

		// Add predicted filled slots
		for ( int i = 0; i < m_PredictedFilledSlots.Count(); i++ )
		{
			int iBackpackPos = m_PredictedFilledSlots[i];
			if ( iBackpackPos >= 0 && iBackpackPos < bFilledSlots.Count() )
			{
				bFilledSlots[iBackpackPos] = true;
			}
		}

		// Now find an empty slot
		for ( int i = 1; i < bFilledSlots.Count(); i++ )
		{
			if ( !bFilledSlots[i] )
			{
				iPosition = i;
				break;
			}
		}

		if ( !iPosition )
			return false;
	}

	if ( !bAllowOverflow && iPosition > (uint32)iMaxItems )
		return false;

	//Warning("Moved item %llu to backpack slot: %d\n", pItem->GetItemID(), iPosition );

	m_PredictedFilledSlots.AddToTail( iPosition );
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInventoryManager::MoveItemToBackpackPosition( CEconItemView *pItem, int iBackpackPosition )
{
	CEconItemView *pOldItem = GetItemByBackpackPosition( iBackpackPosition );
	if ( pOldItem )
	{
		// Move the item in the new spot to our current spot
		SetItemBackpackPosition( pOldItem, GetBackpackPositionFromBackend(pItem->GetInventoryPosition()) );

		//Warning("Moved OLD item %llu to backpack slot: %d\n", pOldItem->GetItemID(), GetBackpackPositionFromBackend(iBackendPosition) );
	}

	// Move the item to the new spot
	SetItemBackpackPosition( pItem, iBackpackPosition );

	//Warning("Moved item %llu to backpack slot: %d\n", pItem->GetItemID(), iBackpackPosition );
}



void CInventoryManager::Update( float frametime )
{
	// The local player's inventory belongs to whoever is logged on to Steam, so
	// (re)load it whenever we become logged on.
	bool bLoggedOn = ClientSteamContext().BLoggedOn();
	if ( bLoggedOn && !m_bLoggedOnToSteam )
	{
		UpdateLocalInventory();
	}
	m_bLoggedOnToSteam = bLoggedOn;
}

//-----------------------------------------------------------------------------
// Purpose: Client Acknowledges an item and moves it in to the backpack
//-----------------------------------------------------------------------------
void CInventoryManager::AcknowledgeItem ( CEconItemView *pItem, bool bMoveToBackpack /* = true */ )
{
	SetAckedByClient( pItem );

	int iMethod = GetUnacknowledgedReason( pItem->GetInventoryPosition() ) - 1;
	if ( iMethod >= ARRAYSIZE( g_pszItemPickupMethodStringsUnloc ) || iMethod < 0 )
		iMethod = 0;
	EconUI()->Gamestats_ItemTransaction( IE_ITEM_RECEIVED, pItem, g_pszItemPickupMethodStringsUnloc[iMethod] );

	// Then move it to the first empty backpack position
	if ( bMoveToBackpack )
	{
		SetItemBackpackPosition( pItem, 0, false, true );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CEconItemView *CInventoryManager::GetItemByBackpackPosition( int iBackpackPosition )
{
	CPlayerInventory *pInventory = GetLocalInventory();
	if ( !pInventory )
		return nullptr;

	// Backpack positions start from 1
	Assert( iBackpackPosition > 0 && iBackpackPosition <= pInventory->GetMaxItemCount() );
	for ( int i = 0; i < pInventory->GetItemCount(); i++ )
	{
		CEconItemView *pItem = pInventory->GetItem(i);
		if ( GetBackpackPositionFromBackend( pItem->GetInventoryPosition() ) == iBackpackPosition )
			return pItem;
	}

	return nullptr;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CInventoryManager::HasBeenAckedByClient( CEconItemView *pItem )
{
	return ( GetAckKeyForItem( pItem ) != nullptr );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInventoryManager::SetAckedByClient( CEconItemView *pItem )
{
	VerifyAckFileLoaded();

	static char szTmp[128];
	Q_snprintf( szTmp, sizeof(szTmp), "%llu", pItem->GetItemID() );
	m_pkvItemClientAckFile->SetInt( szTmp, 1 );

	m_bClientAckDirty = true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInventoryManager::SetAckedByGC( CEconItemView *pItem, bool bSave )
{
	KeyValues *pkvItem = GetAckKeyForItem( pItem );
	if ( pkvItem )
	{
		m_pkvItemClientAckFile->RemoveSubKey( pkvItem );
		pkvItem->deleteThis();

		m_bClientAckDirty = true;

		if ( bSave )
		{
			SaveAckFile();
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
KeyValues *CInventoryManager::GetAckKeyForItem( CEconItemView *pItem )
{
	VerifyAckFileLoaded();

	static char szTmp[128];
	Q_snprintf( szTmp, sizeof(szTmp), "%llu", pItem->GetItemID() );
	return m_pkvItemClientAckFile->FindKey( szTmp );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInventoryManager::VerifyAckFileLoaded( void )
{
	if ( m_pkvItemClientAckFile )
		return;

	m_pkvItemClientAckFile = new KeyValues( ITEM_CLIENTACK_FILE );

	ISteamRemoteStorage *pRemoteStorage = SteamClient()?(ISteamRemoteStorage *)SteamClient()->GetISteamGenericInterface(
		SteamAPI_GetHSteamUser(), SteamAPI_GetHSteamPipe(), STEAMREMOTESTORAGE_INTERFACE_VERSION ):nullptr;

	if ( pRemoteStorage )
	{
		if ( pRemoteStorage->FileExists(ITEM_CLIENTACK_FILE) )
		{
			int32 nFileSize = pRemoteStorage->GetFileSize( ITEM_CLIENTACK_FILE );

			if ( nFileSize > 0 )
			{
				CUtlBuffer buf( 0, nFileSize );
				if ( pRemoteStorage->FileRead( ITEM_CLIENTACK_FILE, buf.Base(), nFileSize ) == nFileSize )
				{
					buf.SeekPut( CUtlBuffer::SEEK_HEAD, nFileSize );
					m_pkvItemClientAckFile->ReadAsBinary( buf );

#ifdef _DEBUG
					if ( item_debug_clientacks.GetBool() )
					{
						m_pkvItemClientAckFile->SaveToFile( g_pFullFileSystem, "cfg/tmp_readack.txt", "MOD" );
					}
#endif
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Clean up any item references that we no longer have items for.
//			This ensures that if we delete an item on the backend, we remove it from the ack file.
//-----------------------------------------------------------------------------
void CInventoryManager::CleanAckFile( void )
{
	CPlayerInventory *pInventory = InventoryManager()->GetLocalInventory();
	if ( !pInventory )
		return;

	if ( !pInventory->RetrievedInventoryFromSteam() )
		return;

	if ( m_pkvItemClientAckFile )
	{
		KeyValues *pKVItem = m_pkvItemClientAckFile->GetFirstSubKey();
		while ( pKVItem != nullptr )
		{
			auto ulID = (itemid_t)Q_atoi64( pKVItem->GetName() );
			if ( pInventory->GetInventoryItemByItemID(ulID) == nullptr )
			{
				KeyValues *pTmp = pKVItem->GetNextKey();
				m_pkvItemClientAckFile->RemoveSubKey( pKVItem );
				pKVItem->deleteThis();

				m_bClientAckDirty = true;

				pKVItem = pTmp;
			}
			else
			{
				pKVItem = pKVItem->GetNextKey();
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CInventoryManager::SaveAckFile( void )
{
	if ( !m_bClientAckDirty )
		return;
	m_bClientAckDirty = false;

	ISteamRemoteStorage *pRemoteStorage = SteamClient()?(ISteamRemoteStorage *)SteamClient()->GetISteamGenericInterface(
		SteamAPI_GetHSteamUser(), SteamAPI_GetHSteamPipe(), STEAMREMOTESTORAGE_INTERFACE_VERSION ):nullptr;

	if ( pRemoteStorage )
	{
		CUtlBuffer buf;
		m_pkvItemClientAckFile->WriteAsBinary( buf );
		pRemoteStorage->FileWrite( ITEM_CLIENTACK_FILE, buf.Base(), buf.TellPut() );

#ifdef _DEBUG
		if ( item_debug_clientacks.GetBool() )
		{
			m_pkvItemClientAckFile->SaveToFile( g_pFullFileSystem, "cfg/tmp_saveack.txt", "MOD" );
		}
#endif
	}
}

void CInventoryManager::PersonaName_Precache( uint32 unAccountID )
{
	const char *pszName = PersonaName_Get( unAccountID );
	if ( pszName == nullptr )
	{
		// insert empty string so we don't ask again
		m_mapPersonaNamesCache.Insert( unAccountID, "" );
	}
}

const char *CInventoryManager::PersonaName_Get( uint32 unAccountID )
{
	tmZone( TELEMETRY_LEVEL0, TMZF_NONE, "%s", __FUNCTION__ );

	// First ask Steam if this is one of friends -- if so we can get an up-to-date persona name.
	{
		const char *pszName = nullptr;

		if ( steamapicontext && steamapicontext->SteamUser() && steamapicontext->SteamFriends() )
		{
			CSteamID steamID = steamapicontext->SteamUser()->GetSteamID();
			steamID.SetAccountID( unAccountID );
			uint64 u64AccountId = steamID.ConvertToUint64();

			// We're covering three states here:
			// 1. We've never asked before. We need to queue up a RequestUserInformation.
			// 2. We've asked before, and we haven't heard back yet
			// 3. We've asked before, we heard back. Don't re-request user information.
			auto index = m_personaNameRequests.Find( u64AccountId );
			if ( !m_personaNameRequests.IsValidIndex( index ) )
			{
				// This is case 1--we've never asked before.

				// If RequestUserInformation returns false, the information is already available.
				// Otherwise, it will arrive later and we need to rebuild the description at that time.
				if ( !steamapicontext->SteamFriends()->RequestUserInformation( steamID, true ) )
				{
					pszName = steamapicontext->SteamFriends()->GetFriendPersonaName( steamID );
					Assert( pszName ); // Guaranteed by the steam api

					if ( Q_strncmp( pszName, "[unknown]", ARRAYSIZE( "[unknown]" ) ) != 0 )
					{
						m_mapPersonaNamesCache.InsertOrReplace( unAccountID, pszName );
						return pszName;
					}
				}
				else
				{
					// This is case 2, we've asked above. 
					m_personaNameRequests.Insert( u64AccountId, false );
				}
			}
			else
			{
				if ( m_personaNameRequests[ index ] )
				{
					// This is case 3.
					pszName = steamapicontext->SteamFriends()->GetFriendPersonaName( steamID );
					Assert( pszName ); // Guaranteed by the steam api

					if ( Q_strncmp( pszName, "[unknown]", ARRAYSIZE( "[unknown]" ) ) != 0 )
					{
						m_mapPersonaNamesCache.InsertOrReplace( unAccountID, pszName );
						return pszName;
					}
				}
			}
		}
	}

	// If that didn't work, ask the server we're playing on if they know this account ID.
	CBasePlayer *pPlayer = GetPlayerByAccountID( unAccountID );
	if ( pPlayer )
	{
		const char *pszPlayerName = pPlayer->GetPlayerName();
		if ( pszPlayerName )
		{
			m_mapPersonaNamesCache.InsertOrReplace( unAccountID, pszPlayerName );
			return pszPlayerName;
		}
	}

	// If *that* didn't work, look in our cache populated by the GC (or the above paths). This
	// might be out of date but it's better than nothing.
	int idx = m_mapPersonaNamesCache.Find( unAccountID );
	if ( m_mapPersonaNamesCache.IsValidIndex( idx ) )
	{
		return m_mapPersonaNamesCache[idx].Get();
	}

	return "[unknown]";
}

void CInventoryManager::PersonaName_Store( uint32 unAccountID, const char *pPersonaName )
{
	m_mapPersonaNamesCache.InsertOrReplace( unAccountID, pPersonaName );
}

#endif // CLIENT_DLL


//=======================================================================================================================
// PLAYER INVENTORY
//=======================================================================================================================
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CPlayerInventory::CPlayerInventory( void )
	: m_mapItemDefsToItems( DefLessFunc( item_definition_index_t ) )
	, m_mapPaintkitsToItems( DefLessFunc( uint32 ) )
{
	m_bGotItemsFromSteam = false;
	m_iPendingRequests = 0;
	m_aInventoryItems.Purge();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CPlayerInventory::~CPlayerInventory()
{
	FOR_EACH_VEC( m_vecItemHandles, i )
	{
		m_vecItemHandles[ i ]->InventoryIsBeingDeleted();
	}
	m_vecItemHandles.Purge();

	if ( m_iPendingRequests )
	{
		InventoryManager()->RemovePendingRequest( &m_OwnerID );
		m_iPendingRequests = 0;
	}

	SOClear();

	InventoryManager()->DeregisterInventory( this );
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPlayerInventory::SOClear()
{
	m_vecListeners.Purge();
	m_bGotItemsFromSteam = false;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPlayerInventory::AddItemHandle( CEconItemViewHandle* pHandle )
{
	FOR_EACH_VEC( m_vecItemHandles, i )
	{
		if ( m_vecItemHandles[ i ] == pHandle )
		{
			Assert( !"Item handle already in list to track!" );
			return;
		}
	}

	m_vecItemHandles.AddToTail( pHandle );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPlayerInventory::RemoveItemHandle( CEconItemViewHandle* pHandle )
{
	FOR_EACH_VEC( m_vecItemHandles, i )
	{
		if ( m_vecItemHandles[ i ] == pHandle )
		{
			m_vecItemHandles.Remove( i );
			return;
		}
	}

	Assert( !"Could not find item handle to remove!" );
}

const CCopyableUtlVector< itemid_t >& CPlayerInventory::GetItemsWithDefindex( item_definition_index_t defindex )
{
	auto idx = m_mapItemDefsToItems.Find( defindex );
	if ( idx == m_mapItemDefsToItems.InvalidIndex() )
	{
		idx = m_mapItemDefsToItems.Insert( defindex );
	}

	return m_mapItemDefsToItems[ idx ];
}

const CCopyableUtlVector< itemid_t >& CPlayerInventory::GetItemsWithPaintkitDefindex( uint32 nDefindex )
{
	auto idx = m_mapPaintkitsToItems.Find( nDefindex );
	if ( idx == m_mapPaintkitsToItems.InvalidIndex() )
	{
		idx = m_mapPaintkitsToItems.Insert( nDefindex );
	}

	return m_mapPaintkitsToItems[ idx ];
}


void	CPlayerInventory::Clear()
{
	SOClear();
	m_OwnerID = CSteamID();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPlayerInventory::RequestInventory( CSteamID pSteamID )
{
	// Make sure we don't already have somebody else's stuff
	// on hand
	if ( m_OwnerID != pSteamID )
		SOClear();

	// Remember whose inventory we're looking at
	m_OwnerID = pSteamID; 

	// SteamID must be valid
	if ( !m_OwnerID.IsValid() || !m_OwnerID.BIndividualAccount() )
	{
		Assert( m_OwnerID.IsValid() );
		Assert( m_OwnerID.BIndividualAccount() );
		return;
	}

	// Items come from the item schema rather than a backend, so the inventory is
	// usable as soon as it knows who owns it.
	m_bGotItemsFromSteam = true;
}

void CPlayerInventory::AddListener( IInventoryUpdateListener *pListener )
{
	Assert( m_OwnerID.IsValid() );
	if ( m_vecListeners.Find( pListener ) < 0 )
	{
		m_vecListeners.AddToTail( pListener );
	}
}


void CPlayerInventory::RemoveListener( IInventoryUpdateListener *pListener )
{
	m_vecListeners.FindAndFastRemove( pListener );
}

//-----------------------------------------------------------------------------
// Purpose: Tells listeners and the client UI that the inventory contents changed
//-----------------------------------------------------------------------------
void CPlayerInventory::NotifyListeners()
{
	FOR_EACH_VEC( m_vecListeners, i )
	{
		m_vecListeners[i]->InventoryUpdated( nullptr );
	}

	SendInventoryUpdateEvent();
}

template< class MapType, class KeyType >
void AddToMapVec( MapType& mapVec, const CEconItemView* pItem, KeyType key )
{
	auto idx = mapVec.Find( key );
	if ( mapVec.InvalidIndex() == idx )
	{
		idx = mapVec.Insert( key );
	}
	mapVec[ idx ].AddToTail( pItem->GetItemID() );
}

bool CInventoryManager::IsValidPlayerClass( equipped_class_t unClass )
{
	const bool bResult = ItemSystem()->GetItemSchema()->IsValidClass( unClass );
	AssertMsg( bResult, "Invalid player class!" );
	return bResult;
}

//-----------------------------------------------------------------------------
// Purpose: Removes the script item associated with this econ item
//-----------------------------------------------------------------------------
void CPlayerInventory::ValidateInventoryPositions( void )
{
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPlayerInventory::ItemHasBeenUpdated( CEconItemView *pItem, bool bUpdateAckFile, bool bWriteAckFile )
{
#ifdef CLIENT_DLL
	// Handle the clientside ack file
	if ( bUpdateAckFile && !IsUnacknowledged(pItem->GetInventoryPosition()) )
	{
		if ( InventoryManager()->GetLocalInventory() == this )
		{
			InventoryManager()->SetAckedByGC( pItem, bWriteAckFile );
		}
	}
#endif
}

//-----------------------------------------------------------------------------
// Purpose: On the client this sends the "inventory_updated" event. On the server
//			it does nothing.
//-----------------------------------------------------------------------------
void CPlayerInventory::SendInventoryUpdateEvent()
{
#ifdef CLIENT_DLL
	if( InventoryManager()->GetLocalInventory() == this )
	{
		IGameEvent *event = gameeventmanager->CreateEvent( "inventory_updated" );
		if ( event )
		{
			gameeventmanager->FireEventClientSide( event );
		}
	}
#endif
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPlayerInventory::DumpInventoryToConsole( bool bRoot )
{
	if ( bRoot )
	{
#ifdef CLIENT_DLL
		Msg("(CLIENT) Inventory:\n");
#else
		Msg("(SERVER) Inventory for account (%d):\n", m_OwnerID.GetAccountID() );
#endif
	}

	int iCount = m_aInventoryItems.Count();
	Msg("   Num items: %d\n", iCount );
	for ( int i = 0; i < iCount; i++ )
	{
		Msg("      %s (ID %llu)\n", m_aInventoryItems[i].GetStaticData()->GetDefinitionName(), m_aInventoryItems[i].GetItemID() );
	}
}

template< class MapType, class KeyType >
void RemoveItemFromVecMap( MapType& mapVec, const CEconItemView* pItem, KeyType key )
{
	auto idx = mapVec.Find( key );
	if ( mapVec.InvalidIndex() != idx )
	{
		auto idxVec = mapVec[ idx ].Find( pItem->GetItemID() );
		Assert( idxVec != mapVec[ idx ].InvalidIndex() );
		if ( idxVec != mapVec[ idx ].InvalidIndex() )
		{
			mapVec[ idx ].Remove( idxVec );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CPlayerInventory::RemoveItem( itemid_t iItemID )
{
	int iIndex;
	CEconItemView *pItem = GetInventoryItemByItemID( iItemID, &iIndex );
	if ( pItem )
	{
		ItemIsBeingRemoved( pItem );

		FOR_EACH_VEC( m_vecItemHandles, i )
		{
			m_vecItemHandles[ i ]->MarkDirty();
			m_vecItemHandles[ i ]->ItemIsBeingDeleted( pItem );
		}

		// Update map of item defs to items
		RemoveItemFromVecMap( m_mapItemDefsToItems, pItem, pItem->GetItemDefIndex() );
		
		// Update map of paintkits to items
		uint32 nPaintkitDefindex = 0;
		if ( GetPaintKitDefIndex( pItem, &nPaintkitDefindex ) )
		{
			RemoveItemFromVecMap( m_mapPaintkitsToItems, pItem, nPaintkitDefindex );
		}


		m_aInventoryItems.Remove(iIndex);

#ifdef _DEBUG
		if ( item_inventory_debug.GetBool() )
		{
			DumpInventoryToConsole( true );
		}
#endif
	}

	// Don't need to resort because items will still be in order
}

//-----------------------------------------------------------------------------
// Purpose: Finds the item in our inventory that matches the specified global index
//-----------------------------------------------------------------------------
CEconItemView *CPlayerInventory::GetInventoryItemByItemID( itemid_t iIndex, int *pIndex )
{
	int iCount = m_aInventoryItems.Count();
	for ( int i = 0; i < iCount; i++ )
	{
		if ( m_aInventoryItems[i].GetItemID() == iIndex )
		{
			if ( pIndex )
			{
				*pIndex = i;
			}

			return &m_aInventoryItems[i];
		}
	}

	return nullptr;
}

//-----------------------------------------------------------------------------
// Finds the item in our inventory that matches the specified global original id
//-----------------------------------------------------------------------------
CEconItemView *CPlayerInventory::GetInventoryItemByOriginalID( itemid_t iOriginalID, int *pIndex /*= NULL*/ )
{
	int iCount = m_aInventoryItems.Count();
	for ( int i = 0; i < iCount; i++ )
	{
		CEconItem *pItem = m_aInventoryItems[i].GetSOCData();
		if ( pItem && pItem->GetOriginalID() == iOriginalID )
		{
			if ( pIndex )
			{
				*pIndex = i;
			}

			return &m_aInventoryItems[i];
		}
	}

	return nullptr;
}

//-----------------------------------------------------------------------------
// Purpose: Finds the item in our inventory in the specified position
//-----------------------------------------------------------------------------
CEconItemView *CPlayerInventory::GetItemByPosition( int iPosition, int *pIndex )
{
	int iCount = m_aInventoryItems.Count();
	for ( int i = 0; i < iCount; i++ )
	{
		if ( m_aInventoryItems[i].GetInventoryPosition() == (unsigned int)iPosition )
		{
			if ( pIndex )
			{
				*pIndex = i;
			}

			return &m_aInventoryItems[i];
		}
	}

	return nullptr;
}

// Finds the first item in our backpack with match itemdef
//-----------------------------------------------------------------------------
CEconItemView *CPlayerInventory::FindFirstItembyItemDef( item_definition_index_t iItemDef )
{
	int iCount = m_aInventoryItems.Count();
	for ( int i = 0; i < iCount; i++ )
	{
		//GetItemDefIndex()
		if ( m_aInventoryItems[i].GetItemDefIndex() == iItemDef )
		{
			return &m_aInventoryItems[i];
		}
	}

	return nullptr;

}

//-----------------------------------------------------------------------------
// Purpose: Get the index for the item in our inventory utlvector
//-----------------------------------------------------------------------------
int	CPlayerInventory::GetIndexForItem( CEconItemView *pItem )
{
	int iCount = m_aInventoryItems.Count();
	for ( int i = 0; i < iCount; i++ )
	{
		if ( m_aInventoryItems[i].GetItemID() == pItem->GetItemID() )
			return i;
	}

	return -1;
}

//-----------------------------------------------------------------------------
// Purpose: Dirty all the item handles that are registered with us
//-----------------------------------------------------------------------------
void CPlayerInventory::DirtyItemHandles()
{
	FOR_EACH_VEC( m_vecItemHandles, i )
	{
		m_vecItemHandles[ i ]->MarkDirty();
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CEconItemViewHandle::SetItem( CEconItemView* pItem )
{
	m_pItem = pItem;

	if ( pItem )
	{
		// Cache the item_id for lookup when our pointer gets dirtied
		m_nItemID = pItem->GetItemID();
		auto* pInv = InventoryManager()->GetInventoryForAccount( pItem->GetAccountID() );
		Assert( pInv );
		if ( m_pInv != pInv )
		{
			// If this is a different inventory, unsubscribe.  This can happen if the
			// handle gets reused
			if ( m_pInv )
			{
				m_pInv->RemoveItemHandle( this );
			}

			m_pInv = pInv;

			// Subscribe to the new inventory
			m_pInv->AddItemHandle( this );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Return a pointer to a CEconItemView
//-----------------------------------------------------------------------------
CEconItemView* CEconItemViewHandle::Get() const
{
	// If our pointer is dirty, we need to go get a new pointer
	if ( m_bPointerDirty )
	{
		if ( m_pInv )
		{
			m_pItem = m_pInv->GetInventoryItemByItemID( m_nItemID );
			m_bPointerDirty = false;
		}
	}

	return m_pItem;
}

#if defined( CLIENT_DLL )
//-----------------------------------------------------------------------------
// Purpose: Writes the attribute lines of every item definition's description
//			to a file, one line each, so that schema and description changes
//			can be diffed.
//-----------------------------------------------------------------------------
CON_COMMAND_F( item_dump_attribute_descriptions, "Writes the attribute lines of every item definition's description to a file, for diffs. Format: item_dump_attribute_descriptions <filename>", FCVAR_CHEAT )
{
	if ( args.ArgC() != 2 )
	{
		Msg( "Usage: item_dump_attribute_descriptions <filename>\n" );
		return;
	}

	CUtlBuffer bufOutput( 0, 0, CUtlBuffer::TEXT_BUFFER );

	const auto &mapItems = GetItemSchema()->GetSortedItemDefinitionMap();
	FOR_EACH_MAP( mapItems, i )
	{
		const CEconItemDefinition *pItemDef = mapItems[i];

		CEconItemView item;
		item.Init( pItemDef->GetDefinitionIndex(), 1 );
		if ( !item.IsValid() )
			continue;

		CEconItemDescription desc;
		IEconItemDescription::YieldingFillOutEconItemDescription( &desc, GLocalizationProvider(), &item );

		for ( uint32 iLine = 0; iLine < desc.GetLineCount(); iLine++ )
		{
			const econ_item_description_line_t &line = desc.GetLine( iLine );
			if ( !( line.unMetaType & kDescLineFlag_Attribute ) )
				continue;

			char szText[4096];
			V_UnicodeToUTF8( line.sText.Get(), szText, sizeof( szText ) );

			// Keep multi-line descriptions on one line of the dump
			CUtlString sText( szText );
			sText = sText.Replace( "\n", "\\n" );

			bufOutput.Printf( "%d %s | %s | %s\n", pItemDef->GetDefinitionIndex(), pItemDef->GetDefinitionName(), GetColorNameForAttribColor( line.eColor ), sText.Get() );
		}
	}

	if ( g_pFullFileSystem->WriteFile( args[1], "MOD", bufOutput ) )
	{
		Msg( "Wrote the attribute descriptions to %s\n", args[1] );
	}
	else
	{
		Warning( "Couldn't write %s\n", args[1] );
	}
}
#endif // CLIENT_DLL


#if defined( STAGING_ONLY ) || defined( _DEBUG )
#if defined(CLIENT_DLL)
CON_COMMAND_F( item_dumpinv, "Dumps the contents of a specified client inventory.", FCVAR_CHEAT )
#else
CON_COMMAND_F( item_dumpinv_sv, "Dumps the contents of a specified server inventory.", FCVAR_CHEAT )
#endif
{
#if defined(CLIENT_DLL)
	CPlayerInventory *pInventory = InventoryManager()->GetLocalInventory();
#else
	CSteamID steamID;
	CBaseMultiplayerPlayer *pPlayer = ToBaseMultiplayerPlayer( UTIL_GetCommandClient() ); 
	pPlayer->GetSteamID( &steamID );
	CPlayerInventory *pInventory = InventoryManager()->GetInventoryForAccount( steamID.GetAccountID() );
#endif
	if ( !pInventory )
	{
		Msg("No inventory found.\n");
		return;
	}

	pInventory->DumpInventoryToConsole( true );
}

#if defined (CLIENT_DLL)

CON_COMMAND_F( item_dumpschema, "Dump the expanded schema for items to a file in sorted order suitable for diffs. Format: item_dumpschema <filename>", FCVAR_CHEAT )
{
	if ( args.ArgC() != 2 )
	{
		Msg("Usage: item_dumpschema <filename>\n");
		return;
	}

	if ( GetItemSchema()->DumpItems(args[1]) )
		Msg("Dump complete, saved in game/tf/%s\n", args[1]);
	else
		Msg("Dump failed (?)\n");
}

#include "econ_item_description.h"
#include "localization_provider.h"

CON_COMMAND_F( item_generate_all_descriptions, "Generate full item descriptions for every item in your backpack. Meant as a code test.", FCVAR_CHEAT )
{
	CPlayerInventory *pInventory = InventoryManager()->GetLocalInventory();

	for ( int i = 0; i < pInventory->GetItemCount(); i++ )
	{
		CEconItemDescription desc;
		IEconItemDescription::YieldingFillOutEconItemDescription( &desc, GLocalizationProvider(), pInventory->GetItem( i ) );
	}

	Msg("Done.\n");
}
#endif // CLIENT_DLL

#endif // STAGING_ONLY || _DEBUG


