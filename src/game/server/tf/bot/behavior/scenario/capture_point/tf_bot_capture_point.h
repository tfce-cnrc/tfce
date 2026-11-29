//========= Copyright Valve Corporation, All rights reserved. ============//
// tf_bot_capture_point.h
// Move to and try to capture the next point
// Michael Booth, February 2009

#ifndef TF_BOT_CAPTURE_POINT_H
#define TF_BOT_CAPTURE_POINT_H

#include "Path/NextBotPathFollow.h"

class CTFBotCapturePoint : public Action< CTFBot >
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

	const char *GetName( void ) const override	{ return "CapturePoint"; };

private:
	PathFollower m_path;
	CountdownTimer m_repathTimer;
};

#endif // TF_BOT_CAPTURE_POINT_H
