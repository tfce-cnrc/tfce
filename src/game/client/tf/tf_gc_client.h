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

class CLoalPlayerSOCacheListener;

class CTFGCClientSystem : public CGCClientSystem
{
	friend class CLoalPlayerSOCacheListener;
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

	// World status
	const CMsgTFWorldStatus &WorldStatus() const { return m_WorldStatus; }

	bool BIsPhoneVerified( void );
	bool BIsPhoneIdentifying( void );

	void AddLocalPlayerSOListener( ISharedObjectListener* pListener, bool bImmedately = true );
	void RemoveLocalPlayerSOListener( ISharedObjectListener* pListener );

	// Have we received positive signal from the GC that our client version is out of date?
	bool BClientOutOfDate() const { return m_bClientOutOfDate; }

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
	bool m_bInittedGC               = false;
	GCSDK::CGCClientSharedObjectCache *m_pSOCache = nullptr;
	CUtlVector< ISharedObjectListener* > m_vecDelayedLocalPlayerSOListenersToAdd;

	//
	// World Status
	//
	void SetWorldStatus( CMsgTFWorldStatus &status );
	CMsgTFWorldStatus m_WorldStatus;

	// If we've seen that we are out of date according to the GC status
	bool m_bClientOutOfDate = false;

	// History of assigned matches so things like the server browser can reason about our connect history.
	CUtlVector< netadr_t > m_vecMatchServerHistory;

	// Are we connected, and to whom
	CSteamID m_steamIDCurrentServer;
};

CTFGCClientSystem* GTFGCClientSystem();

#endif // _INCLUDED_TF_GC_CLIENT_H
