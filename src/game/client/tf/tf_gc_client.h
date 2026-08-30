//========= Copyright Valve Corporation, All rights reserved. ============//
#ifndef _INCLUDED_TF_GC_CLIENT_H
#define _INCLUDED_TF_GC_CLIENT_H
#ifdef _WIN32
#pragma once
#endif

#if !defined( NO_STEAM )
#include "steam/steam_api.h"
#endif

#include "gcsdk/gcclientsdk.h"
#include "tf_gcmessages.pb.h"
#include "../clientsteamcontext.h"
#include "gc_clientsystem.h"
#include "GameEventListener.h"
#include "confirm_dialog.h"
#include "econ_game_account_client.h"
#include "netadr.h"
#include "tf_gc_shared.h"

class CMvMMissionSet;
class CReliableMessageQueue;

#if !defined( TF_GC_PING_DEBUG ) && ( defined( STAGING_ONLY ) || defined( _DEBUG ) )
	#define TF_GC_PING_DEBUG
#endif

namespace GCSDK
{
	typedef uint64 PlayerGroupID_t;
}

class CLoalPlayerSOCacheListener;

class CSendCreateOrUpdatePartyMsgJob;

class CTFGCClientSystem : public CGCClientSystem, public GCSDK::ISharedObjectListener, public CGameEventListener
{
	friend class CTFMatchmakingPopup;
	friend class CLoalPlayerSOCacheListener;
	friend class CSendCreateOrUpdatePartyMsgJob;
	DECLARE_CLASS_GAMEROOT( CTFGCClientSystem, CGCClientSystem );
public:
	CTFGCClientSystem( void );
	~CTFGCClientSystem( void );

	// CAutoGameSystemPerFrame
	virtual bool Init() OVERRIDE;
	virtual void PostInit() OVERRIDE;
	virtual void LevelInitPreEntity() OVERRIDE;
	virtual void LevelShutdownPostEntity() OVERRIDE;
	virtual void Shutdown() OVERRIDE;
	virtual void Update( float frametime ) OVERRIDE;

	// Force discard all current ping data, forcing it to be refreshed, and causing BHavePingData to be false until it
	// completes.
	//
	// Normally, the client think will idly refresh this data, so this is only valuable for debug or cases where we know
	// the network changed and our previous data is worse than no data.
	void InvalidatePingData();

	bool BHavePingData() { return false; }
	// If !BHavePingData() this will have no datacenters in it.
	CMsgGCDataCenterPing_Update GetPingData() { return m_msgCachedPingUpdate; }

	// ISharedObjectListener
	virtual void	SOCreated( const CSteamID & steamIDOwner, const GCSDK::CSharedObject *pObject, GCSDK::ESOCacheEvent eEvent ) OVERRIDE;
	virtual void	PreSOUpdate( const CSteamID & steamIDOwner, GCSDK::ESOCacheEvent eEvent ) OVERRIDE { /* do nothing */ }
	virtual void	SOUpdated( const CSteamID & steamIDOwner, const GCSDK::CSharedObject *pObject, GCSDK::ESOCacheEvent eEvent ) OVERRIDE;
	virtual void	PostSOUpdate( const CSteamID & steamIDOwner, GCSDK::ESOCacheEvent eEvent ) OVERRIDE { /* do nothing */ }
	virtual void	SODestroyed( const CSteamID & steamIDOwner, const GCSDK::CSharedObject *pObject, GCSDK::ESOCacheEvent eEvent ) OVERRIDE;
	virtual void	SOCacheSubscribed( const CSteamID & steamIDOwner, GCSDK::ESOCacheEvent eEvent ) OVERRIDE;
	virtual void	SOCacheUnsubscribed( const CSteamID & steamIDOwner, GCSDK::ESOCacheEvent eEvent ) OVERRIDE { m_pSOCache = NULL; }

	// IGameEventListener2
	virtual void FireGameEvent( IGameEvent *event ) OVERRIDE;

	enum SOChangeType_t
	{
		SOChanged_Create,
		SOChanged_Update,
		SOChanged_Destroy
	};
	void SOChanged( const GCSDK::CSharedObject *pObject, SOChangeType_t changeType,  GCSDK::ESOCacheEvent eEvent );

//	void SetCurrentMatchID( uint32 unMatchID ) { m_unCurrentMatchID = unMatchID; }
//	uint32 GetCurrentMatchID() { return m_unCurrentMatchID; }

	void OnGCUserSessionCreated() {  }
	bool HasGCUserSessionBeenCreated();

//	CDOTAGameAccountClient* GetGameAccountClient();
//	void DumpGameAccountClient();
//	CDOTABetaParticipation* GetBetaParticipation();
//	void DumpBetaParticipation();

	void ConnectToServer( const char *connect );

//	GCSDK::CGCClientSharedObjectCache	*GetSOCache() { return m_pSOCache; }

	// World status
	const CMsgTFWorldStatus &WorldStatus() const { return m_WorldStatus; }

	bool BIsPhoneVerified( void );
	bool BIsPhoneIdentifying( void );

	bool BIsIPRecentMatchServer( netadr_t ip ) { return m_vecMatchServerHistory.Find( ip ) != m_vecMatchServerHistory.InvalidIndex(); }

	void AddLocalPlayerSOListener( ISharedObjectListener* pListener, bool bImmedately = true );
	void RemoveLocalPlayerSOListener( ISharedObjectListener* pListener );

	//
	// Reliable Messages
	//
	const CReliableMessageQueue &ReliableMsgQueue() const { return m_ReliableMsgQueue; }
	CReliableMessageQueue &ReliableMsgQueue() { return m_ReliableMsgQueue; }
	bool BPendingReliableMessages() const { return ReliableMsgQueue().NumPendingMessages() > 0; }
	bool BStalledReliableMessages() const { return ReliableMsgQueue().BStalled(); }

	// Helper that should be used for determining if our connection is lagged/resyncing/reconnecting/etc, over simply
	// BConnectedtoGC()
	bool BHealthyGCConnection() const { return BConnectedtoGC() && !BStalledReliableMessages(); }

	// Have we received positive signal from the GC that our client version is out of date?
	bool BClientOutOfDate() const { return m_bClientOutOfDate; }

	void ServerRequestEquipment();
	void LocalInventoryChanged();

protected:

	// CGCClientSystem
	virtual void PreInitGC() OVERRIDE;
	virtual void PostInitGC() OVERRIDE;


private:
	friend class CGCWorldStatusBroadcast;
//	void CreateSourceTVProxy( uint32 source_tv_public_addr, uint32 source_tv_private_addr, uint32 source_tv_port );

	//
	// GC data
	//
	bool m_bRegisteredSharedObjects = false;
	bool m_bInittedGC               = false;
	GCSDK::CGCClientSharedObjectCache *m_pSOCache = nullptr;
	CUtlVector< ISharedObjectListener* > m_vecDelayedLocalPlayerSOListenersToAdd;

	//
	// Ping
	//
	CMsgGCDataCenterPing_Update m_msgCachedPingUpdate;


	//
	// World Status
	//
	void SetWorldStatus( CMsgTFWorldStatus &status );
	CMsgTFWorldStatus m_WorldStatus;

	/// Steam callbacks
#define DECL_STEAM_CALLBACK( callback )             \
	void OnSteam##callback ( callback##_t *pInfo ); \
	CCallback<ThisClass, callback##_t, false>       \
		m_callbackSteam##callback { this, &ThisClass::OnSteam##callback };

	// Creates:
	//  void OnSteamThing( Thing_t *pInfo );
	//  CCallback<ThisClass, Thing_t, false > m_callbackSteamThing{ this, &ThisClass::OnSteamThing };

	// DECL_STEAM_CALLBACK( LobbyChatMsg );
	// DECL_STEAM_CALLBACK( SomeOtherFunThing... );
	DECL_STEAM_CALLBACK( GetTicketForWebApiResponse );

#undef DECL_STEAM_CALLBACK

	//
	// SDK inventory
	//
	void WebapiInventoryThink();
	void OnWebapiInventoryReceived( HTTPRequestCompleted_t* pInfo, bool bIOFailure );
	void OnWebapiAuthTicketReceived( GetTicketForWebApiResponse_t* pInfo );

	enum EWebapiInventoryState {
		kWebapiInventoryState_Init,

		// Request inventory for the local client
		kWebapiInventoryState_RequestAuthToken,
		kWebapiInventoryState_WaitingForAuthToken,
		kWebapiInventoryState_AuthTokenReceived,
		kWebapiInventoryState_RequestInventory,
		kWebapiInventoryState_WaitingForInventory,
		kWebapiInventoryState_InventoryReceived,

		// Once we have the local client inventory, we will update it to match
		// our set of equipped items, and then we will build an auth ticket to
		// send to whatever server we are connected to.
		kWebapiInventoryState_BuildServerMessage,
		kWebapiInventoryState_RequestServerAuthToken,
		kWebapiInventoryState_WaitingForServerAuthToken,
		kWebapiInventoryState_ServerAuthTokenReceived,
		kWebapiInventoryState_SentToServer,
	};

	struct WebapiInventoryState_t
	{
		EWebapiInventoryState m_eState = kWebapiInventoryState_Init;

		// Authentication
		HAuthTicket m_hSteamAuthTicket = k_HAuthTicketInvalid;
		CUtlVector<uint8> m_bufAuthToken;

		// Inventory request
		HTTPRequestHandle m_hInventoryRequest = INVALID_HTTPREQUEST_HANDLE;
		CCallResult<CTFGCClientSystem, HTTPRequestCompleted_t> m_InventoryRequestCompleted;

		// Server inventory -- they get a subset of our items that we allow
		CMsgAuthorizeServerItemRetrieval m_msgItems;
		CUtlMemory<char> m_strMsgItems; // serialized and base64 encoded version of m_msgItems, so we can sign it
		HAuthTicket m_hServerAuthTicket = k_HAuthTicketInvalid;
		CUtlVector<uint8> m_bufServerAuthToken;
		CUtlString m_strServerIdentity; // hex-encoded SHA256 of m_bufMsgItems

		// Did we make any changes that we need to communicate to a server?
		bool m_bLocalChangesApplied = false;

		// Backoff
		RTime32 m_rtNextRequest = 0;
		int m_nBackoffSec = 0;
		void Backoff();
		void RequestSucceeded();	// resets backoff timers
		bool IsBackingOff();
	};
	WebapiInventoryState_t m_WebapiInventory;

	//
	// SDK Server inventory -- just get the auth ticket and send it to the server
	//
	enum EWebapiServerInventoryState {
		kWebapiServerInventoryState_Init,
		kWebapiServerInventoryState_RequestAuthToken,
		kWebapiServerInventoryState_WaitingForAuthToken,
		kWebapiServerInventoryState_AuthTokenReceived,
		kWebapiServerInventoryState_SendToServer
	};
	WebapiInventoryState_t m_WebapiServerInventory;
	void OnWebapiServerAuthTicketReceived( GetTicketForWebApiResponse_t* pInfo );

	// SDK expansion points
	void SDK_SelectItemsToSendToServer( CMsgAuthorizeServerItemRetrieval* /*out*/ pMsg, CGCClientSharedObjectCache* pSOCache );
	void SDK_AddServerInventoryInfo( KeyValues* /*out*/ pKV, CGCClientSharedObjectCache* pSOCache );

	//
	// Match logic
	//

	bool IsConnectStateDisconnected();

	enum EConnectState
	{
		eConnectState_Disconnected,
		eConnectState_ConnectingToMatchmade,
		eConnectState_ConnectedToMatchmade,
		eConnectState_NonmatchmadeServer,
	};
	EConnectState          m_eConnectState                    = eConnectState_Disconnected;

	// If we've seen that we are out of date according to the GC status
	bool m_bClientOutOfDate = false;

	// History of assigned matches so things like the server browser can reason about our connect history.
	CUtlVector< netadr_t > m_vecMatchServerHistory;

	// Are we connected, and to whom
	CSteamID m_steamIDCurrentServer;

	//
	// Reliable Messages
	//

	CReliableMessageQueue m_ReliableMsgQueue;
};

CTFGCClientSystem* GTFGCClientSystem();

#endif // _INCLUDED_TF_GC_CLIENT_H
