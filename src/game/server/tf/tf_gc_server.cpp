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
}

void CTFGCServerSystem::LevelInitPreEntity()
{
	BaseClass::LevelInitPreEntity();
}

void CTFGCServerSystem::PreClientUpdate( )
{
	BaseClass::PreClientUpdate();

	CRTime::UpdateRealTime();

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
