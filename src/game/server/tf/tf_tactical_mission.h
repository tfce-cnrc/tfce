//========= Copyright Valve Corporation, All rights reserved. ============//
// tf_tactical_mission.h
// Team Fortress specific missions
// Michael Booth, July 2009

#ifndef TF_TACTICAL_MISSION_H
#define TF_TACTICAL_MISSION_H

#include "tactical_mission.h"
#include "team_control_point_master.h"
#include "fmtstr.h"

class CTFDefendSetupGatesDeployZone : public CTacticalMissionZone
{
public:

};

class CTFDefendSetupGatesMission : public CTacticalMission
{
public:
	CTFDefendSetupGatesMission( void );

	const CTacticalMissionZone *GetDeployZone( CBasePlayer *who ) const override;	// where give player should be during this mission
	const CTacticalMissionZone *GetObjectiveZone( void ) const override;				// control points, setup gates, sections of cart path, etc.
	const CTacticalMissionZone *GetEnemyZone( void ) const override;					// where we expect enemies to be during this mission

	const char *GetName( void ) const override	{ return "DefendSetupGates"; }		// return name of this mission
};


//---------------------------------------------------------------------------------------------
class CTFDefendPointZone : public CTacticalMissionZone
{
public:
	CTFDefendPointZone( CTeamControlPoint *point );
};


class CTFDefendPointSniperZone : public CTacticalMissionZone
{
public:
	CTFDefendPointSniperZone( CTeamControlPoint *point );
	virtual ~CTFDefendPointSniperZone( void ){}
};


class CTFDefendPointMission : public CTacticalMission
{
public:
	CTFDefendPointMission( CTeamControlPoint *point );
	~CTFDefendPointMission( void );

	const CTacticalMissionZone *GetDeployZone( CBasePlayer *who ) const override;	// where give player should be during this mission
	const CTacticalMissionZone *GetObjectiveZone( void ) const override;				// control points, setup gates, sections of cart path, etc.
	const CTacticalMissionZone *GetEnemyZone( void ) const override;					// where we expect enemies to be during this mission

	const char *GetName( void ) const override	{ return m_name; }				// return name of this mission

private:
	CTeamControlPoint *m_point;

	CTFDefendPointZone *m_defenseZone;
	CTFDefendPointSniperZone *m_sniperZone;

	CFmtStrN< 32 > m_name;
};


//---------------------------------------------------------------------------------------------
/**
 * The mission manager provides access to all available missions
 */
class CTFTacticalMissionManager : public CTacticalMissionManager
{
public:
	void OnServerActivate( void ) override;								// Invoked when server loads a new map, after everything has been created/spawned
	void OnRoundRestart( void ) override; 								// invoked when a game round restarts
};

#endif // TF_TACTICAL_MISSION_H
