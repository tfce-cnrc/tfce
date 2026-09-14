//========= Copyright Valve Corporation, All rights reserved. ============//
#include "cbase.h"

#include "tf_gc_server.h"
#include "gcsdk/gcsdk_auto.h"
#include "tf_gcmessages.h"
#include "tf_player.h"
#include "rtime.h"
#include "tf_gamerules.h"
#include "eiface.h"
#include "cdll_int.h"
#include "econ_item_inventory.h"
#include "gameinterface.h"
#include "client.h"
#include "tier1/convar.h"
#include "tf_mann_vs_machine_stats.h"
#include "tf_objective_resource.h"
#include "tf_player.h"
#include "tf_voteissues.h"
#include "player_vs_environment/tf_population_manager.h"
#include "quest_objective_manager.h"
#include "player_resource.h"
#include "tf_player_resource.h"
#include "tf_gamestats.h"
#include "tf_player.h"
#include "util.h"
#include "tier1/utlqueue.h"
#include "tf_player_resource.h"
#include "tf_gc_shared.h"
#include "iserver.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace GCSDK;

static const char* GetWebBaseUrl()
{
	switch ( GetUniverse() )
	{
	case k_EUniverseDev:
		return "https://teamfortress.local.steam.dev/";
	case k_EUniverseBeta:
		return "https://beta.teamfortress.com/";
	case k_EUniversePublic:
	default:
		return "https://www.teamfortress.com/";
	}
}

ConVar tf_allow_server_hibernation( "tf_allow_server_hibernation", "1", FCVAR_NONE, "Allow the server to hibernate when empty." );

// How many minutes before we assume something is FUBAR and reboot if we're empty and waiting for the GC to acknowledge
// us.
//
// With valid match data: wait a while. GC could be having trouble, or connectivity issues, and we want to hold on to
// the results for it to come back up. After a few hours, assume it's us.
const int k_InvalidState_Timeout_With_Match    = 60 * 2;
const int k_InvalidState_Timeout_Without_Match = 5;

static bool g_bWarnedAboutMaxplayersInMVM = false;

static const char g_pszIdleKickString[] = "#TF_Idle_kicked";

extern CServerGameDLL g_ServerGameDLL;

static CTFGCServerSystem s_TFGCServerSystem;
CTFGCServerSystem *GTFGCClientSystem() { return &s_TFGCServerSystem; }

//-----------------------------------------------------------------------------
CTFGCServerSystem::CTFGCServerSystem()
    : m_iSavedVisibleMaxPlayers( -1 )
	, m_bOverridingVisibleMaxPlayers( false )
{
	// replace base GCClientSystem
	SetGCClientSystem( this );
}

CTFGCServerSystem::~CTFGCServerSystem( void )
{
	// Prevent other system from using this pointer after it's destroyed
	SetGCClientSystem( NULL );
}

void CTFGCServerSystem::SetHibernation( bool bHibernating )
{
	// !FIXME! Need to get rid of all the hibernation stuff.  We don't really need it
}

bool CTFGCServerSystem::ShouldHideServer()
{
	return false;
}

void CTFGCServerSystem::ClientActive( CSteamID steamIDClient )
{}

//-----------------------------------------------------------------------------
void CTFGCServerSystem::ClientConnected( CSteamID steamIDClient, edict_t *pEntity )
{}

//-----------------------------------------------------------------------------
void CTFGCServerSystem::ClientDisconnected( CSteamID steamIDClient )
{}

bool CTFGCServerSystem::Init()
{
	return true;
}

void CTFGCServerSystem::LevelShutdownPostEntity()
{
	BaseClass::LevelShutdownPostEntity();
}

void CTFGCServerSystem::Shutdown()
{
	BaseClass::Shutdown();

	m_mapEquipmentRequests.PurgeAndDeleteElements();
}

void CTFGCServerSystem::LevelInitPreEntity()
{
	BaseClass::LevelInitPreEntity();
}

void CTFGCServerSystem::PreClientUpdate( )
{
	BaseClass::PreClientUpdate();

	CRTime::UpdateRealTime();

	WebapiEquipmentThink();

	//
	// Check for updating the caches that we're listening to
	//
	CSteamID const *pSteamID = engine->GetGameServerSteamID();
	if ( pSteamID && m_ourSteamID != *pSteamID )
	{
		Assert( pSteamID->BGameServerAccount() );

		// Remember our new Steam ID
		m_ourSteamID = *pSteamID;
	}

	// Check for slamming visiblemaxplayers
	static ConVarRef sv_visiblemaxplayers( "sv_visiblemaxplayers" );
	if ( TFGameRules() && TFGameRules()->IsMannVsMachineMode() )
	{
		// Abort the server if they don't have enough maxplayers
		if ( gpGlobals->maxClients < 32 )
		{
			if( !g_bWarnedAboutMaxplayersInMVM )
			{
				// Prevent this warning from endlessly spamming the console...
				g_bWarnedAboutMaxplayersInMVM = true;
				Warning( "You must set maxplayers to 32 to host Mann vs. Machine\n" );
			}

			if ( engine->IsDedicatedServer() )
			{
				engine->ServerCommand( "exit\n" );
			}
			return;
		}

		// This changes what the server browser displays
		// update sv_visiblemaxplayers for MvM, count only non-bot spectators
		CUtlVector<CTFPlayer *> spectatorVector;
		CollectPlayers( &spectatorVector, TEAM_SPECTATOR );
		int spectatorCount = 0;
		FOR_EACH_VEC ( spectatorVector, iIndex )
		{
			if ( !spectatorVector[iIndex]->IsBot() && !spectatorVector[iIndex]->IsReplay() && !spectatorVector[iIndex]->IsHLTV() )
			{
				spectatorCount++;
			}
		}

		int playerCount = tf_mvm_defenders_team_size.GetInt() + spectatorCount;
		if ( sv_visiblemaxplayers.GetInt() <= 0 || sv_visiblemaxplayers.GetInt() != playerCount )
		{
			MMLog( "Setting sv_visiblemaxplayers to %d for MvM\n", playerCount );

			// save off visible players
			if ( !m_bOverridingVisibleMaxPlayers )
			{
				m_bOverridingVisibleMaxPlayers = true;
				m_iSavedVisibleMaxPlayers = sv_visiblemaxplayers.GetInt();
			}

			sv_visiblemaxplayers.SetValue( playerCount );
		}
	}
	else
	{
		// Not in MvM.  Check for restoring sv_visiblemaxplayers
		if ( m_bOverridingVisibleMaxPlayers )
		{
			MMLog( "Restoring sv_visiblemaxplayers to %d\n", m_iSavedVisibleMaxPlayers );
			sv_visiblemaxplayers.SetValue( m_iSavedVisibleMaxPlayers );
			m_bOverridingVisibleMaxPlayers = false;
			m_iSavedVisibleMaxPlayers = -1;
		}
	}
}

// Backoff api
void CTFGCServerSystem::WebapiEquipmentState_t::Backoff()
{
	if ( m_nBackoffSec == 0 )
		m_nBackoffSec = 20;
	else
		m_nBackoffSec = ( m_nBackoffSec * 12 + 9 ) / 10; // exponential backoff @ 1.2x factor, round up

	m_rtNextRequest = CRTime::RTime32TimeCur() + m_nBackoffSec;
}

void CTFGCServerSystem::WebapiEquipmentState_t::RequestSucceeded()
{
	m_rtNextRequest = 0;
	m_nBackoffSec = 0;
}

bool CTFGCServerSystem::WebapiEquipmentState_t::IsBackingOff()
{
	return m_rtNextRequest != 0 && CRTime::RTime32TimeCur() <= m_rtNextRequest;
}

CTFGCServerSystem::WebapiEquipmentState_t& CTFGCServerSystem::FindOrCreateWebapiEquipmentState( CSteamID steamID )
{
	TMapEquipmentRequests::IndexType_t unEquipmentRequest = m_mapEquipmentRequests.Find( steamID );
	if ( unEquipmentRequest == m_mapEquipmentRequests.InvalidIndex() )
	{
		WebapiEquipmentState_t* pNewState = new WebapiEquipmentState_t;
		pNewState->m_ownerID = steamID;
		unEquipmentRequest = m_mapEquipmentRequests.Insert( steamID, pNewState );
	}

	return *m_mapEquipmentRequests.Element( unEquipmentRequest );
}

void CTFGCServerSystem::WebapiEquipmentThink()
{
	FOR_EACH_MAP_FAST( m_mapEquipmentRequests, i )
	{
		WebapiEquipmentThinkRequest( m_mapEquipmentRequests.Key( i ), m_mapEquipmentRequests.Element( i ) );
	}
}
void CTFGCServerSystem::WebapiEquipmentThinkRequest( CSteamID steamID, WebapiEquipmentState_t* pState )
{
	Assert( pState );
	WebapiEquipmentState_t& state = *pState;

	// If we are waiting on timer/rate limit, don't do anything
	if ( state.IsBackingOff() )
		return;

	switch( state.m_eState )
	{
	case kWebapiEquipmentState_Init:
		// Safe to return to this state from anywhere, let's clean up any in-flight data

		// Remove any existing current request
		if ( state.m_pKVCurrentRequest != nullptr )
		{
			state.m_pKVCurrentRequest->deleteThis();
			state.m_pKVCurrentRequest = nullptr;
		}

		state.m_EquipmentRequestCompleted.Cancel();

		if ( state.m_hEquipmentRequest != INVALID_HTTPREQUEST_HANDLE )
		{
			SteamHTTP()->ReleaseHTTPRequest( state.m_hEquipmentRequest );
			state.m_hEquipmentRequest = INVALID_HTTPREQUEST_HANDLE;
		}

		state.m_eState = kWebapiEquipmentState_WaitingForClientRequest;
		// fallthrough;

	case kWebapiEquipmentState_WaitingForClientRequest:
	{
		Assert( state.m_pKVCurrentRequest == nullptr );
		if ( state.m_pKVNextRequest == nullptr )
			return;

		V_swap( state.m_pKVCurrentRequest, state.m_pKVNextRequest );

		state.m_eState = kWebapiEquipmentState_RequestInventory;
		// fallthrough
	}

	case kWebapiEquipmentState_RequestInventory:
	{
		Assert( state.m_pKVCurrentRequest != nullptr );
		KeyValues* pKV = state.m_pKVCurrentRequest;

		if ( !SteamHTTP() )
			return;

		// Request inventory from teamfortress.com webapi
		CFmtStr strUrl( "%swebapi/ISDK/GetEquipment/v0001", GetWebBaseUrl() );

		state.m_EquipmentRequestCompleted.Cancel();
		state.m_hEquipmentRequest = SteamHTTP()->CreateHTTPRequest( k_EHTTPMethodGET, strUrl.Get() );
		if ( state.m_hEquipmentRequest == INVALID_HTTPREQUEST_HANDLE )
		{
			// try again next frame
			return;
		}

		// This mod's appid (NOT tf2's appid)
		SteamHTTP()->SetHTTPRequestGetOrPostParameter( state.m_hEquipmentRequest, "appid", CNumStr( engine->GetAppID() ) );

		// Item list
		SteamHTTP()->SetHTTPRequestGetOrPostParameter( state.m_hEquipmentRequest, "msg", pKV->GetString( "msg", nullptr ) );

		// Authentication token
		SteamHTTP()->SetHTTPRequestGetOrPostParameter( state.m_hEquipmentRequest, "ticket", pKV->GetString( "ticket", nullptr ) );

		if ( GetUniverse() != k_EUniversePublic )
		{
			// use beta tf2 appid on non public universes
			SteamHTTP()->SetHTTPRequestGetOrPostParameter( state.m_hEquipmentRequest, "game_appid", "810" );
		}

		// Is there a way we can validate the existing so cache?  We could only request the new items.
		// Right now we only expect this message rarely so let's just ask for all the items each time.
		//
		// Since our cache is a subset of the full cache, we can't really use version# caching unless
		// the set of items we are requesting is identical.  Maybe it'd be worth it to add "new" and
		// "known" items to the API request and only version-cache the known ones?

		//CGCClientSharedObjectCache* pExistingSOCache = GetSOCache( steamID );
		//if ( pExistingSOCache && pExistingSOCache->BIsSubscribed() )
		//{
		//	SteamHTTP()->SetHTTPRequestGetOrPostParameter( state.m_hInventoryRequest, "version", CNumStr( pExistingSOCache->GetVersion() ) );
		//}

		SteamAPICall_t callResult;
		if ( !SteamHTTP()->SendHTTPRequest( state.m_hEquipmentRequest, &callResult ) )
		{
			state.Backoff();
			return;
		}

		state.m_EquipmentRequestCompleted.Set( callResult, pState, &WebapiEquipmentState_t::OnWebapiEquipmentReceived );
		state.m_eState = kWebapiEquipmentState_WaitingForInventory;
		break;
	}

	case kWebapiEquipmentState_WaitingForInventory:
		// nothing to do until steam callback completes
		break;

	case kWebapiEquipmentState_InventoryReceived:
		// No need to keep the current request around.
		if ( state.m_pKVCurrentRequest )
		{
			state.m_pKVCurrentRequest->deleteThis();
			state.m_pKVCurrentRequest = nullptr;
		}

		// Don't allow spamming this api -- wait 20 seconds before we ask gc for items again
		state.RequestSucceeded();
		state.Backoff();
		state.m_eState = kWebapiEquipmentState_WaitingForClientRequest;
		break;

	case kWebapiEquipmentState_NotifyClientOfFailure:
		if ( !TFGameRules() )
			return;

		TFGameRules()->RequestClientInventory( steamID );
		state.m_eState = kWebapiEquipmentState_Init; // reset everything
		break;
	}
}

void CTFGCServerSystem::ProcessPlayerInventoryRequest( CSteamID steamID, KeyValues* pKVRequest )
{
	WebapiEquipmentState_t& state = FindOrCreateWebapiEquipmentState( steamID );

	// If they have a pending request we haven't acted on, it's now stale.
	if( state.m_pKVNextRequest )
	{
		state.m_pKVNextRequest->deleteThis();
		state.m_pKVNextRequest = nullptr;
	}

	// Clone off their existing request for processing
	state.m_pKVNextRequest = pKVRequest->MakeCopy();
}

void CTFGCServerSystem::WebapiEquipmentState_t::OnWebapiEquipmentReceived( HTTPRequestCompleted_t* pInfo, bool bIOFailure )
{
	GTFGCClientSystem()->OnWebapiEquipmentReceived( m_ownerID, pInfo, bIOFailure );
}

void CTFGCServerSystem::OnWebapiEquipmentReceived( CSteamID steamID, HTTPRequestCompleted_t* pInfo, bool bIOFailure )
{
	WebapiEquipmentState_t& state = FindOrCreateWebapiEquipmentState( steamID );
	if ( state.m_eState != kWebapiEquipmentState_WaitingForInventory )
		return;

	// Assume failure, we'll correct this change if we succeeded
	state.Backoff();
	state.m_eState = kWebapiEquipmentState_RequestInventory;

	if ( !SteamHTTP() )
		return;

	if( bIOFailure || !pInfo || state.m_hEquipmentRequest != pInfo->m_hRequest )
	{
		Assert( false );
		if( state.m_hEquipmentRequest != INVALID_HTTPREQUEST_HANDLE )
		{
			SteamHTTP()->ReleaseHTTPRequest( state.m_hEquipmentRequest );
		}
		return;
	}

	// request failed -- backoff and retry
	if ( !pInfo->m_bRequestSuccessful || pInfo->m_eStatusCode != k_EHTTPStatusCode200OK )
	{
		SteamHTTP()->ReleaseHTTPRequest( state.m_hEquipmentRequest );
		return;
	}

	// Extract the result
	uint32 unBytes;
	Verify( SteamHTTP()->GetHTTPResponseBodySize( pInfo->m_hRequest, &unBytes ) );
	CUtlBuffer bufInventory;
	bufInventory.EnsureCapacity( unBytes );
	bufInventory.SeekPut( CUtlBuffer::SEEK_HEAD, unBytes );
	Verify( SteamHTTP()->GetHTTPResponseBodyData( pInfo->m_hRequest, ( uint8* )bufInventory.Base(), unBytes ) );

	// We're done with the request now
	SteamHTTP()->ReleaseHTTPRequest( pInfo->m_hRequest );

	// Parse it to json and extract the data
	GCSDK::CWebAPIValues* pValues = GCSDK::CWebAPIValues::ParseJSON( bufInventory );
	if ( !pValues )
	{
		Warning( "Received invalid response to inventory request\n" );
		return;
	}

	int nResult = pValues->GetChildInt32Value( "result", k_EResultNone );
	switch ( nResult )
	{
	case k_EResultOK:
		break;

	case k_EResultFail:
		return; // will retry after backoff timer expires

	case k_EResultValueOutOfRange:
		// client gave us garbage?  Let's give them the benefit of the doubt and try again.
		state.m_eState = kWebapiEquipmentState_NotifyClientOfFailure;
		return;

	case k_EResultNotLoggedOn:
		// Ticket didn't authenticate successfully, ask them to send us a new one
		state.m_eState = kWebapiEquipmentState_NotifyClientOfFailure;
		return;

	default:
	{
		CUtlString strError;
		pValues->GetChildStringValue( strError, "error", "" );
		Warning( "Received unexpected result code %d attempting to retrieve equipment for %s. (%s)\n", nResult, steamID.Render(), strError.Get() );
		return;
	}
	}

	// Parse the inventory message
	CSteamID resultSteamID( pValues->GetChildUInt64Value( "steamID" ) );
	if ( resultSteamID != steamID )
	{
		Warning( "Equipment response has bad owner steam id (%s, expected %s)\n", resultSteamID.Render(), steamID.Render() );
		return;
	}

	if ( pValues->FindChild( "msg" ) )
	{
		CUtlBuffer bufMsgSubscription;
		if ( !pValues->BGetChildBinaryValue( bufMsgSubscription, "msg" ) )
		{
			Warning( "Equipment response failed to extract inventory msg\n" );
			return;
		}

		CGCClientSharedObjectCache *pSOCache = GetGCClient()->AddLocalSOCache( steamID, bufMsgSubscription.Base(), bufMsgSubscription.TellPut() );
		if ( !pSOCache )
		{
			Warning( "Inventory response failed to create SO cache (probably protobuf didn't parse)\n" );
			return;
		}

		SDK_ApplyInventoryInfo( pSOCache, state.m_pKVCurrentRequest );

		// Version should match the one they said we have
		Assert( pSOCache->GetVersion() == pValues->GetChildUInt64Value( "version" ) );
	}
	else
	{
		// this is a weird response, the server doesn't currently send socache versions and yet we didn't get the result
		Warning( "Inventory response missing inventory msg\n" );
	}

	// We were successful, clear backoff timers
	state.RequestSucceeded();
	state.m_eState = kWebapiEquipmentState_InventoryReceived;
}

void CTFGCServerSystem::SDK_ApplyInventoryInfo(CGCClientSharedObjectCache* pCache, KeyValues* pKVRequest)
{
	// update any data from the client to match SDK_AddServerInventoryInfo

	SDK_ApplyLocalLoadout(pCache, pKVRequest);
}

void CTFGCServerSystem::SDK_ApplyLocalLoadout(CGCClientSharedObjectCache* pCache, KeyValues* pKVRequest)
{
	CGCClientSharedObjectTypeCache* pItemCache = pCache->FindTypeCache(CEconItem::k_nTypeID);
	if (!pItemCache)
		return;

	CSteamID playerSteamID = pCache->GetOwner();
	CTFPlayerInventory* pTFInventory = dynamic_cast<CTFPlayerInventory*>(InventoryManager()->GetInventoryForAccount(playerSteamID.GetAccountID()));
	if (!pTFInventory)
		return;
	
	// Mark everything as unequipped.
	for (uint32 i = 0; i < pItemCache->GetCount(); ++i)
	{
		CEconItem* pItem = (CEconItem*)pItemCache->GetObject(i);
		if (!pItem)
			continue;
		pTFInventory->UnequipLocal(pItem->GetID());
		pItem->Unequip();
	}

	// Extract loadout information from the keyvalues and apply it to each item.
	KeyValues* pLoadoutKV = pKVRequest->FindKey("local_loadout");
	if (!pLoadoutKV)
	{
		Warning("Failed to find a loadout in SDK inventory message.\n");
		return;
	}

	FOR_EACH_TRUE_SUBKEY(pLoadoutKV, pClassKey)
	{
		const char *pszClass = pClassKey->GetName();
		const int iClass = V_atoi(pszClass);

		FOR_EACH_SUBKEY(pClassKey, pLoadoutEntry)
		{
			const int iSlot = V_atoi(pLoadoutEntry->GetName());
			const itemid_t uItemId = pLoadoutEntry->GetUint64();

			if (uItemId == INVALID_ITEM_ID || uItemId == 0)
				continue;

			CEconItem soIndex;
			soIndex.SetItemID(uItemId);

			CEconItem* pItem = (CEconItem*) pItemCache->FindSharedObject(soIndex);
			if (pItem) {
				pTFInventory->EquipLocal(uItemId, iClass, iSlot);
			}
			else {
				Warning("Failed to find item %llu in shared object, but client says it should be equipped by [%i] in slot [%i].\n", uItemId, iClass, iSlot);
			}
		}
	}
}
