
//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#include "cbase.h"
#include "tf_steamstats.h"
#include "tf_hud_statpanel.h"
#include "engine/imatchmaking.h"
#include "ipresence.h"
#include "../game/shared/tf/tf_shareddefs.h"
#include "../game/shared/tf/tf_gamestats_shared.h"
#include "tier1/utldict.h"


//
// Property ids (originally in `hl2orange.spa.h`)
//
// These values are passed as the dwPropertyId value to XUserSetProperty
// and as the dwPropertyId value in the XUSER_PROPERTY structure.
//

constexpr auto PROPERTY_CAPS_OWNED                         = 0x10000000;
constexpr auto PROPERTY_CAPS_TOTAL                         = 0x10000001;
constexpr auto PROPERTY_PLAYER_TEAM_SCORE                  = 0x10000002;
constexpr auto PROPERTY_OPPONENT_TEAM_SCORE                = 0x10000003;
constexpr auto PROPERTY_FLAG_CAPTURE_LIMIT                 = 0x1000000B;
constexpr auto PROPERTY_NUMBER_OF_ROUNDS                   = 0x1000000C;
constexpr auto PROPERTY_GAME_SIZE                          = 0x1000000D;
constexpr auto PROPERTY_AUTOBALANCE                        = 0x1000000E;
constexpr auto PROPERTY_PRIVATE_SLOTS                      = 0x1000000F;
constexpr auto PROPERTY_MAX_GAME_TIME                      = 0x10000010;
constexpr auto PROPERTY_NUMBER_OF_KILLS                    = 0x10000011;
constexpr auto PROPERTY_DAMAGE_DEALT                       = 0x10000012;
constexpr auto PROPERTY_PLAY_TIME                          = 0x10000013;
constexpr auto PROPERTY_POINT_CAPTURES                     = 0x10000014;
constexpr auto PROPERTY_POINT_DEFENSES                     = 0x10000015;
constexpr auto PROPERTY_DOMINATIONS                        = 0x10000016;
constexpr auto PROPERTY_REVENGE                            = 0x10000017;
constexpr auto PROPERTY_BUILDINGS_DESTROYED                = 0x10000019;
constexpr auto PROPERTY_HEADSHOTS                          = 0x1000001A;
constexpr auto PROPERTY_HEALTH_POINTS_HEALED               = 0x1000001B;
constexpr auto PROPERTY_INVULNS                            = 0x1000001C;
constexpr auto PROPERTY_KILL_ASSISTS                       = 0x1000001D;
constexpr auto PROPERTY_BACKSTABS                          = 0x1000001E;
constexpr auto PROPERTY_HEALTH_POINTS_LEACHED              = 0x1000001F;
constexpr auto PROPERTY_BUILDINGS_BUILT                    = 0x10000020;
constexpr auto PROPERTY_SENTRY_KILLS                       = 0x10000021;
constexpr auto PROPERTY_TELEPORTS                          = 0x10000022;
constexpr auto PROPERTY_KILLS                              = 0x10000023;
constexpr auto PROPERTY_NUMBER_OF_TEAMS                    = 0x10000025;
constexpr auto PROPERTY_TEAM_RED                           = 0x10000026;
constexpr auto PROPERTY_TEAM_BLUE                          = 0x10000027;
constexpr auto PROPERTY_TEAM_SPECTATOR                     = 0x10000028;
constexpr auto PROPERTY_TEAM                               = 0x10000029;
constexpr auto PROPERTY_WIN_LIMIT                          = 0x1000002A;
constexpr auto PROPERTY_RANKING_TEST                       = 0x2000000A;
constexpr auto PROPERTY_POINTS_SCORED                      = 0x20000018;

struct StatMap_t
{
	const char *pszName;
	int	iStat;
	int iLiveStat;
};

// subset of stats which we store in Steam
StatMap_t g_SteamStats[] = {
	{ "iNumberOfKills",			TFSTAT_KILLS,				PROPERTY_KILLS,					},
	{ "iDamageDealt",			TFSTAT_DAMAGE,				PROPERTY_DAMAGE_DEALT,			},
	{ "iPlayTime",				TFSTAT_PLAYTIME,			PROPERTY_PLAY_TIME,				},
	{ "iPointCaptures",			TFSTAT_CAPTURES,			PROPERTY_POINT_CAPTURES,		},
	{ "iPointDefenses",			TFSTAT_DEFENSES,			PROPERTY_POINT_DEFENSES,		},
	{ "iDominations",			TFSTAT_DOMINATIONS,			PROPERTY_DOMINATIONS,			},
	{ "iRevenge",				TFSTAT_REVENGE,				PROPERTY_REVENGE,				},
	{ "iPointsScored",			TFSTAT_POINTSSCORED,		PROPERTY_POINTS_SCORED,			},
	{ "iBuildingsDestroyed",	TFSTAT_BUILDINGSDESTROYED,	PROPERTY_BUILDINGS_DESTROYED,	},
	{ "iNumInvulnerable",		TFSTAT_INVULNS,				PROPERTY_INVULNS,				},
	{ "iKillAssists",			TFSTAT_KILLASSISTS,			PROPERTY_KILL_ASSISTS,			},
};		

// class specific stats
StatMap_t g_SteamStats_Pyro[] = {
	{ "iFireDamage",			TFSTAT_FIREDAMAGE,			-1,								}, // Added post-XBox, isn't saved in Live
	{ nullptr,						0,							0,								},
};

StatMap_t g_SteamStats_Demoman[] = {
	{ "iBlastDamage",			TFSTAT_BLASTDAMAGE,			-1,								}, // Added post-XBox, isn't saved in Live
	{ nullptr,						0,							0,								},
};

StatMap_t g_SteamStats_Engineer[] = {
	{ "iBuildingsBuilt",		TFSTAT_BUILDINGSBUILT,		PROPERTY_BUILDINGS_BUILT,		},
	{ "iSentryKills",			TFSTAT_MAXSENTRYKILLS,		PROPERTY_SENTRY_KILLS,			},
	{ "iNumTeleports",			TFSTAT_TELEPORTS,			PROPERTY_TELEPORTS,				},
	{ nullptr,						0,							0,								},
};

StatMap_t g_SteamStats_Medic[] = {
	{ "iHealthPointsHealed",	TFSTAT_HEALING,				PROPERTY_HEALTH_POINTS_HEALED,	},
	{ nullptr,						0,							0,								},
};

StatMap_t g_SteamStats_Sniper[] = {
	{ "iHeadshots",				TFSTAT_HEADSHOTS,			PROPERTY_HEADSHOTS,				},
	{ nullptr,						0,							0,								},
};

StatMap_t g_SteamStats_Spy[] = {
	{ "iHeadshots",				TFSTAT_HEADSHOTS,			PROPERTY_HEADSHOTS,				},
	{ "iBackstabs",				TFSTAT_BACKSTABS,			PROPERTY_BACKSTABS,				},
	{ "iHealthPointsLeached",	TFSTAT_HEALTHLEACHED,		PROPERTY_HEALTH_POINTS_LEACHED,	},
	{ nullptr,						0,							0,								},
};

StatMap_t* g_SteamStats_Class[] = {
	nullptr,					// Undefined
	nullptr,					// Scout
	g_SteamStats_Sniper,	// Sniper
	nullptr,					// Soldier
	g_SteamStats_Demoman,	// Demoman
	g_SteamStats_Medic,		// Medic
	nullptr,					// Heavy
	g_SteamStats_Pyro,		// Pyro
	g_SteamStats_Spy,		// Spy
	g_SteamStats_Engineer,	// Engineer
};

// subset of map stats which we store in Steam
StatMap_t g_SteamMapStats[] = {
	{ "iPlayTime",				TFMAPSTAT_PLAYTIME,			PROPERTY_PLAY_TIME,				},
};

//-----------------------------------------------------------------------------
// Purpose: Sets a stat in the local Steam context.  Steam rejects stats that
//			aren't defined for the app in Steamworks, which otherwise silently
//			drops them -- warn once per stat so missing definitions get noticed.
//-----------------------------------------------------------------------------
static void SetSteamStat( const char *pszStatName, int32 nData )
{
	if ( steamapicontext->SteamUserStats()->SetStat( pszStatName, nData ) )
		return;

	static CUtlDict< bool, int > s_dictRejectedStats;
	if ( s_dictRejectedStats.Find( pszStatName ) != s_dictRejectedStats.InvalidIndex() )
		return;

	s_dictRejectedStats.Insert( pszStatName, true );
	Warning( "Steam rejected stat \"%s\" (not defined in Steamworks?)\n", pszStatName );
}

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CTFSteamStats::CTFSteamStats() 
{
	m_flTimeNextForceUpload = 0;
}

//-----------------------------------------------------------------------------
// Purpose: called at init time after all systems are init'd.  We have to
//			do this in PostInit because the Steam app ID is not available earlier
//-----------------------------------------------------------------------------
void CTFSteamStats::PostInit()
{
	SetNextForceUploadTime();
	ListenForGameEvent( "player_stats_updated" );
	ListenForGameEvent( "user_data_downloaded" );
}

//-----------------------------------------------------------------------------
// Purpose: called at level shutdown
//-----------------------------------------------------------------------------
void CTFSteamStats::LevelShutdownPreEntity()
{
	// upload user stats to Steam on every map change
	UploadStats();
}

//-----------------------------------------------------------------------------
// Purpose: called when the stats have changed in-game
//-----------------------------------------------------------------------------
void CTFSteamStats::FireGameEvent( IGameEvent *event )
{
	const char *pEventName = event->GetName();
	if ( 0 == Q_strcmp( pEventName, "player_stats_updated" ) )
	{
		bool bForceUpload = event->GetBool( "forceupload" );

		// if we haven't uploaded stats in a long time, upload them 
		if ( ( gpGlobals->curtime >= m_flTimeNextForceUpload ) || bForceUpload )
		{
			UploadStats();
		}
	}
	else if ( 0 == Q_strcmp( pEventName, "user_data_downloaded" ) )
	{
		Assert( steamapicontext->SteamUserStats() );
		if ( !steamapicontext->SteamUserStats() )
			return; 
		auto *pStatPanel = GET_HUDELEMENT( CTFStatPanel );
		Assert( pStatPanel );

		for ( int iClass = TF_FIRST_NORMAL_CLASS; iClass < TF_LAST_NORMAL_CLASS; iClass++ )
		{
			// Grab generic stats:
			ClassStats_t &classStats = CTFStatPanel::GetClassStats( iClass );
			for ( auto &SteamStat : g_SteamStats )
			{
				char szStatName[256];
				int iData;

				Q_snprintf( szStatName, ARRAYSIZE( szStatName ), "%s.accum.%s", g_aPlayerClassNames_NonLocalized[iClass], SteamStat.pszName );
				if ( steamapicontext->SteamUserStats()->GetStat( szStatName, &iData ) )
				{					
					classStats.accumulated.m_iStat[SteamStat.iStat] = iData;					
				}
				Q_snprintf( szStatName, ARRAYSIZE( szStatName ), "%s.max.%s", g_aPlayerClassNames_NonLocalized[iClass], SteamStat.pszName );
				if ( steamapicontext->SteamUserStats()->GetStat( szStatName, &iData ) )
				{		
					classStats.max.m_iStat[SteamStat.iStat] = iData;
				}

				// MVM Stats
				Q_snprintf( szStatName, ARRAYSIZE( szStatName ), "%s.mvm.accum.%s", g_aPlayerClassNames_NonLocalized[iClass], SteamStat.pszName );
				if ( steamapicontext->SteamUserStats()->GetStat( szStatName, &iData ) )
				{					
					classStats.accumulatedMVM.m_iStat[SteamStat.iStat] = iData;					
				}
				Q_snprintf( szStatName, ARRAYSIZE( szStatName ), "%s.mvm.max.%s", g_aPlayerClassNames_NonLocalized[iClass], SteamStat.pszName );
				if ( steamapicontext->SteamUserStats()->GetStat( szStatName, &iData ) )
				{		
					classStats.maxMVM.m_iStat[SteamStat.iStat] = iData;
				}	
			}

			// Grab class specific stats:
			StatMap_t* pClassStatMap = g_SteamStats_Class[iClass];
			if ( pClassStatMap )
			{
				int iStat = 0;
				do
				{
					char szStatName[256];
					int iData;

					Q_snprintf( szStatName, ARRAYSIZE( szStatName ), "%s.accum.%s", g_aPlayerClassNames_NonLocalized[iClass], pClassStatMap[iStat].pszName );
					if ( steamapicontext->SteamUserStats()->GetStat( szStatName, &iData ) )
					{					
						classStats.accumulated.m_iStat[pClassStatMap[iStat].iStat] = iData;					
					}
					Q_snprintf( szStatName, ARRAYSIZE( szStatName ), "%s.max.%s", g_aPlayerClassNames_NonLocalized[iClass], pClassStatMap[iStat].pszName );
					if ( steamapicontext->SteamUserStats()->GetStat( szStatName, &iData ) )
					{		
						classStats.max.m_iStat[pClassStatMap[iStat].iStat] = iData;
					}

					// MVM Stats
					Q_snprintf( szStatName, ARRAYSIZE( szStatName ), "%s.mvm.accum.%s", g_aPlayerClassNames_NonLocalized[iClass], pClassStatMap[iStat].pszName );
					if ( steamapicontext->SteamUserStats()->GetStat( szStatName, &iData ) )
					{					
						classStats.accumulatedMVM.m_iStat[pClassStatMap[iStat].iStat] = iData;					
					}
					Q_snprintf( szStatName, ARRAYSIZE( szStatName ), "%s.mvm.max.%s", g_aPlayerClassNames_NonLocalized[iClass], pClassStatMap[iStat].pszName );
					if ( steamapicontext->SteamUserStats()->GetStat( szStatName, &iData ) )
					{		
						classStats.maxMVM.m_iStat[pClassStatMap[iStat].iStat] = iData;
					}
					iStat++;
				}
				while ( pClassStatMap[iStat].pszName );
			}
		}

		CUtlVector< const CTFMapMetadata * > vecMaps;
		TFMapMetadata()->GetAll( vecMaps );
		FOR_EACH_VEC( vecMaps, i )
		{
			const CTFMapMetadata *pMap = vecMaps[i];
			if ( !pMap->HasStatsIdentifier() )
				continue;

			// Grab generic stats:
			MapStats_t &mapStats = CTFStatPanel::GetMapStats( pMap->GetStatsIdentifier() );
			for ( auto &SteamMapStat : g_SteamMapStats )
			{
				char szStatName[256];
				int iData;

				Q_snprintf( szStatName, ARRAYSIZE( szStatName ), "%s.accum.%s",  pMap->GetMapName(), SteamMapStat.pszName );
				if ( steamapicontext->SteamUserStats()->GetStat( szStatName, &iData ) )
				{					
					mapStats.accumulated.m_iStat[SteamMapStat.iStat] = iData;					
				}
			}
		}

		IGameEvent * pEvent = gameeventmanager->CreateEvent( "player_stats_updated" );
		if ( pEvent )
		{
			pEvent->SetBool( "forceupload", false );
			gameeventmanager->FireEventClientSide( pEvent );
		}

		pStatPanel->SetStatsChanged( true );
		pStatPanel->UpdateStatSummaryPanel();
	}
}


//-----------------------------------------------------------------------------
// Purpose: Uploads stats for current Steam user to Steam
//-----------------------------------------------------------------------------
void CTFSteamStats::UploadStats()
{
	// Only upload if Steam is running & the achievement manager exists.
	if ( !steamapicontext->SteamUserStats() )
		return; 

	// Stomp local steam context stats with those in the stat panel.
	for ( int iClass = TF_FIRST_NORMAL_CLASS; iClass < TF_LAST_NORMAL_CLASS; iClass++ )
	{
		// Set generic stats:
		ClassStats_t &classStats = CTFStatPanel::GetClassStats( iClass );
		for ( auto &SteamStat : g_SteamStats )
		{
			char szStatName[256];

			Q_snprintf( szStatName, ARRAYSIZE( szStatName ), "%s.accum.%s", g_aPlayerClassNames_NonLocalized[iClass], SteamStat.pszName );
			SetSteamStat( szStatName, classStats.accumulated.m_iStat[SteamStat.iStat] );

			Q_snprintf( szStatName, ARRAYSIZE( szStatName ), "%s.max.%s", g_aPlayerClassNames_NonLocalized[iClass], SteamStat.pszName );
			SetSteamStat( szStatName, classStats.max.m_iStat[SteamStat.iStat] );

			// MVM Stats
			Q_snprintf( szStatName, ARRAYSIZE( szStatName ), "%s.mvm.accum.%s", g_aPlayerClassNames_NonLocalized[iClass], SteamStat.pszName );
			SetSteamStat( szStatName, classStats.accumulatedMVM.m_iStat[SteamStat.iStat] );

			Q_snprintf( szStatName, ARRAYSIZE( szStatName ), "%s.mvm.max.%s", g_aPlayerClassNames_NonLocalized[iClass], SteamStat.pszName );
			SetSteamStat( szStatName, classStats.maxMVM.m_iStat[SteamStat.iStat] );
		}

		// Set class specific stats:
		StatMap_t* pClassStatMap = g_SteamStats_Class[iClass];
		if ( pClassStatMap )
		{
			int iStat = 0;
			do
			{
				char szStatName[256];

				Q_snprintf( szStatName, ARRAYSIZE( szStatName ), "%s.accum.%s", g_aPlayerClassNames_NonLocalized[iClass], pClassStatMap[iStat].pszName );
				SetSteamStat( szStatName, classStats.accumulated.m_iStat[pClassStatMap[iStat].iStat] );

				Q_snprintf( szStatName, ARRAYSIZE( szStatName ), "%s.max.%s", g_aPlayerClassNames_NonLocalized[iClass], pClassStatMap[iStat].pszName );
				SetSteamStat( szStatName, classStats.max.m_iStat[pClassStatMap[iStat].iStat] );

				// MVM Stats
				Q_snprintf( szStatName, ARRAYSIZE( szStatName ), "%s.mvm.accum.%s", g_aPlayerClassNames_NonLocalized[iClass], pClassStatMap[iStat].pszName );
				SetSteamStat( szStatName, classStats.accumulatedMVM.m_iStat[pClassStatMap[iStat].iStat] );

				Q_snprintf( szStatName, ARRAYSIZE( szStatName ), "%s.mvm.max.%s", g_aPlayerClassNames_NonLocalized[iClass], pClassStatMap[iStat].pszName );
				SetSteamStat( szStatName, classStats.maxMVM.m_iStat[pClassStatMap[iStat].iStat] );

				iStat++;
			}
			while ( pClassStatMap[iStat].pszName );
		}
	}

	// Stomp local steam context stats with those in the stat panel.
	CUtlVector< const CTFMapMetadata * > vecMaps;
	TFMapMetadata()->GetAll( vecMaps );
	FOR_EACH_VEC( vecMaps, i )
	{
		const CTFMapMetadata *pMap = vecMaps[i];
		if ( !pMap->HasStatsIdentifier() )
			continue;

		// Set generic stats:
		MapStats_t &mapStats = CTFStatPanel::GetMapStats( pMap->GetStatsIdentifier() );
		for ( auto &SteamMapStat : g_SteamMapStats )
		{
			char szStatName[256];

			Q_snprintf( szStatName, ARRAYSIZE( szStatName ), "%s.accum.%s", pMap->GetMapName(), SteamMapStat.pszName );
			SetSteamStat( szStatName, mapStats.accumulated.m_iStat[SteamMapStat.iStat] );
		}
	}

	SetNextForceUploadTime();

	// Now everything should be sync'd up (stat panel, local steam context, remote steam depot).
}

//-----------------------------------------------------------------------------
// Purpose: Accumulate player stats and send them to matchmaking for reporting to Live
//-----------------------------------------------------------------------------
void CTFSteamStats::ReportLiveStats()
{
	int statsTotals[ARRAYSIZE( g_SteamStats )];
	Q_memset( &statsTotals, 0, sizeof( statsTotals ) );

	for ( int iClass = TF_FIRST_NORMAL_CLASS; iClass <= TF_LAST_NORMAL_CLASS; iClass++ )
	{
		ClassStats_t &classStats = CTFStatPanel::GetClassStats( iClass );
		for ( int iStat = 0; iStat < ARRAYSIZE( g_SteamStats ); iStat++ )
		{
			statsTotals[iStat] = MAX( statsTotals[iStat], classStats.max.m_iStat[g_SteamStats[iStat].iStat] );
		}
	}

	// send the stats to matchmaking
	for ( int i = 0; i < ARRAYSIZE( g_SteamStats ); ++i )
	{
		// Points scored is looked up by the stats reporting function
		if ( g_SteamStats[i].iLiveStat == PROPERTY_POINTS_SCORED )
			continue;

		// If we hit this assert, we've added a new stat that Live won't know how to store
		Assert( g_SteamStats[i].iLiveStat != -1 );

		if ( g_SteamStats[i].iLiveStat != -1 )
		{
			presence->SetStat( g_SteamStats[i].iLiveStat, statsTotals[i], XUSER_DATA_TYPE_INT32 );
		}
	}

	presence->UploadStats();
}

//-----------------------------------------------------------------------------
// Purpose: sets the next time to force a stats upload at
//-----------------------------------------------------------------------------
void CTFSteamStats::SetNextForceUploadTime()
{
	// pick a time a while from now (an hour +/- 15 mins) to upload stats if we haven't gotten a map change by then
	m_flTimeNextForceUpload = gpGlobals->curtime + ( 60 * RandomInt( 45, 75 ) );
}

CTFSteamStats g_TFSteamStats;
