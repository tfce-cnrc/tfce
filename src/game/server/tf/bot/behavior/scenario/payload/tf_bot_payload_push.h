//========= Copyright Valve Corporation, All rights reserved. ============//
// tf_bot_payload_push.h
// Push the cart to the goal
// Michael Booth, April 2010

#ifndef TF_BOT_PAYLOAD_PUSH_H
#define TF_BOT_PAYLOAD_PUSH_H

#include "Path/NextBotPathFollow.h"

class CTFBotPayloadPush : public Action< CTFBot >
{
public:
	ActionResult< CTFBot >	OnStart( CTFBot *me, Action< CTFBot > *priorAction ) override;
	ActionResult< CTFBot >	Update( CTFBot *me, float interval ) override;
	ActionResult< CTFBot >	OnResume( CTFBot *me, Action< CTFBot > *interruptingAction ) override;

	EventDesiredResult< CTFBot > OnStuck( CTFBot *me ) override;
	EventDesiredResult< CTFBot > OnMoveToSuccess( CTFBot *me, const Path *path ) override;
	EventDesiredResult< CTFBot > OnMoveToFailure( CTFBot *me, const Path *path, MoveToFailureType reason ) override;

	QueryResultType	ShouldRetreat( const INextBot *me ) const override;					// is it time to retreat?
	QueryResultType ShouldHurry( const INextBot *me ) const override;					// are we in a hurry?

	const char *GetName( void ) const override	{ return "PayloadPush"; };

private:
	PathFollower m_path;
	CountdownTimer m_repathTimer;
	float m_hideAngle;
};

#endif // TF_BOT_PAYLOAD_PUSH_H
