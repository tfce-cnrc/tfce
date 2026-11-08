//========= Copyright Valve Corporation, All rights reserved. ============//
#ifndef TF_GC_SERVER_H
#define TF_GC_SERVER_H
#ifdef _WIN32
#pragma once
#endif

#if !defined( NO_STEAM )
#include "steam/steam_api.h"
#include "steam/steam_gameserver.h"
#endif

//#include "tf_gc_common.h"
#include "gcsdk/gcclientsdk.h"
//#include "dota_gamerules.h"
#include "gc_clientsystem.h"
#include "tf_gcmessages.h"
#include "GameEventListener.h"
#include "rtime.h"
#include "tf_shareddefs.h"
#include "tf_gc_shared.h"
#include "vote_controller.h"

class CTFGCServerSystem : public CGCClientSystem
{
	DECLARE_CLASS_GAMEROOT( CTFGCServerSystem, CGCClientSystem );

public:
	CTFGCServerSystem( void );
	~CTFGCServerSystem( void );

	// CAutoGameSystemPerFrame
	virtual bool Init() OVERRIDE;
	virtual void LevelInitPreEntity() OVERRIDE;
	virtual void LevelShutdownPostEntity() OVERRIDE;
	virtual void Shutdown() OVERRIDE;
	virtual void PreClientUpdate() OVERRIDE;

	void SetHibernation( bool bHibernating );
	bool ShouldHideServer();

	void ClientActive( CSteamID steamIDClient );
	void ClientConnected( CSteamID steamIDPlayer, edict_t *pEntity );
	void ClientDisconnected( CSteamID steamIDClient );

	CSteamID m_ourSteamID;

    int m_iSavedVisibleMaxPlayers;
	bool m_bOverridingVisibleMaxPlayers;

};

CTFGCServerSystem *GTFGCClientSystem();

#endif // TF_GC_SERVER_H
