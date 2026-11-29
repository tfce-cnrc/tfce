//========= Copyright Valve Corporation, All rights reserved. ============//
// tf_bot_payload_guard.h
// Guard the payload and keep the attackers from getting near it
// Michael Booth, April 2010

#ifndef TF_BOT_PAYLOAD_GUARD_H
#define TF_BOT_PAYLOAD_GUARD_H

#include "Path/NextBotPathFollow.h"

class CTFBotPayloadGuard : public Action< CTFBot >
{
public:
	ActionResult< CTFBot >	OnStart( CTFBot *me, Action< CTFBot > *priorAction ) override;
	ActionResult< CTFBot >	Update( CTFBot *me, float interval ) override;
	ActionResult< CTFBot >	OnResume( CTFBot *me, Action< CTFBot > *interruptingAction ) override;

	EventDesiredResult< CTFBot > OnStuck( CTFBot *me ) override;
	EventDesiredResult< CTFBot > OnMoveToSuccess( CTFBot *me, const Path *path ) override;
	EventDesiredResult< CTFBot > OnMoveToFailure( CTFBot *me, const Path *path, MoveToFailureType reason ) override;

	EventDesiredResult< CTFBot > OnTerritoryContested( CTFBot *me, int territoryID ) override;
	EventDesiredResult< CTFBot > OnTerritoryCaptured( CTFBot *me, int territoryID ) override;
	EventDesiredResult< CTFBot > OnTerritoryLost( CTFBot *me, int territoryID ) override;

	QueryResultType	ShouldRetreat( const INextBot *me ) const override;					// is it time to retreat?
	QueryResultType ShouldHurry( const INextBot *me ) const override;					// are we in a hurry?

	const char *GetName( void ) const override	{ return "PayloadGuard"; };

private:
	PathFollower m_path;
	CountdownTimer m_repathTimer;
	
	Vector m_vantagePoint;
	CountdownTimer m_vantagePointTimer;
	Vector FindVantagePoint( CTFBot *me, CBaseEntity *cart );

	CountdownTimer m_moveToBlockTimer;

};

#endif // TF_BOT_PAYLOAD_GUARD_H
