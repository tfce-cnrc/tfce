//========= Copyright Valve Corporation, All rights reserved. ============//
// tf_bot_mission_suicide_bomber.h
// Move to target and explode
// Michael Booth, October 2011

#ifndef TF_BOT_MISSION_SUICIDE_BOMBER_H
#define TF_BOT_MISSION_SUICIDE_BOMBER_H

#include "Path/NextBotPathFollow.h"

class CTFBotMissionSuicideBomber : public Action< CTFBot >
{
public:
	CTFBotMissionSuicideBomber( void );

	ActionResult< CTFBot >	OnStart( CTFBot *me, Action< CTFBot > *priorAction ) override;
	ActionResult< CTFBot >	Update( CTFBot *me, float interval ) override;
	void					OnEnd( CTFBot *me, Action< CTFBot > *nextAction ) override;

	EventDesiredResult< CTFBot > OnStuck( CTFBot *me ) override;
	EventDesiredResult< CTFBot > OnKilled( CTFBot *me, const CTakeDamageInfo &info ) override;

	QueryResultType ShouldAttack( const INextBot *me, const CKnownEntity *them ) const override;	// should we attack "them"?

	const char *GetName( void ) const override	{ return "MissionSuicideBomber"; };

private:
	CHandle< CBaseEntity > m_victim;	// the victim we are trying to destroy
	Vector m_lastKnownVictimPosition;

	PathFollower m_path;
	CountdownTimer m_repathTimer;

	CountdownTimer m_talkTimer;
	CountdownTimer m_detonateTimer;

	void StartDetonate( CTFBot *me, bool bWasSuccessful = false, bool bWasKilled = false );
	void Detonate( CTFBot *me );
	bool m_bHasDetonated;
	bool m_bWasSuccessful;
	bool m_bWasKilled;

	int m_consecutivePathFailures;

	Vector m_vecDetLocation;
};


#endif // TF_BOT_MISSION_SUICIDE_BOMBER_H
