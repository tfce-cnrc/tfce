//========= Copyright Valve Corporation, All rights reserved. ============//
// tf_bot_spy_infiltrate.h
// Move into position behind enemy lines and wait for victims
// Michael Booth, June 2010

#ifndef TF_BOT_SPY_INFILTRATE_H
#define TF_BOT_SPY_INFILTRATE_H

#include "Path/NextBotPathFollow.h"

class CTFBotSpyInfiltrate : public Action< CTFBot >
{
public:
	ActionResult< CTFBot >	OnStart( CTFBot *me, Action< CTFBot > *priorAction ) override;
	ActionResult< CTFBot >	Update( CTFBot *me, float interval ) override;
	void					OnEnd( CTFBot *me, Action< CTFBot > *nextAction ) override;
	ActionResult< CTFBot >	OnSuspend( CTFBot *me, Action< CTFBot > *interruptingAction ) override;
	ActionResult< CTFBot >	OnResume( CTFBot *me, Action< CTFBot > *interruptingAction ) override;

	EventDesiredResult< CTFBot > OnStuck( CTFBot *me ) override;
	EventDesiredResult< CTFBot > OnTerritoryCaptured( CTFBot *me, int territoryID ) override;
	EventDesiredResult< CTFBot > OnTerritoryLost( CTFBot *me, int territoryID ) override;

	QueryResultType ShouldAttack( const INextBot *me, const CKnownEntity *them ) const override;	// should we attack "them"?

	const char *GetName( void ) const override	{ return "SpyInfiltrate"; };

private:
	CountdownTimer m_repathTimer;
	PathFollower m_path;

	CTFNavArea *m_hideArea;
	bool FindHidingSpot( CTFBot *me );
	CountdownTimer m_findHidingSpotTimer;

	CountdownTimer m_waitTimer;

	bool m_hasEnteredCombatZone;
};


#endif // TF_BOT_SPY_INFILTRATE_H
