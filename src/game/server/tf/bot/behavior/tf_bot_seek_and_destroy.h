//========= Copyright Valve Corporation, All rights reserved. ============//
// tf_bot_seek_and_destroy.h
// Roam the environment, attacking victims
// Michael Booth, January 2010

#ifndef TF_BOT_SEEK_AND_DESTROY_H
#define TF_BOT_SEEK_AND_DESTROY_H

#include "Path/NextBotChasePath.h"


//
// Roam around the map attacking enemies
//
class CTFBotSeekAndDestroy : public Action< CTFBot >
{
public:
	CTFBotSeekAndDestroy( float duration = -1.0f );

	ActionResult< CTFBot >	OnStart( CTFBot *me, Action< CTFBot > *priorAction ) override;
	ActionResult< CTFBot >	Update( CTFBot *me, float interval ) override;

	ActionResult< CTFBot >	OnResume( CTFBot *me, Action< CTFBot > *interruptingAction ) override;

	EventDesiredResult< CTFBot > OnStuck( CTFBot *me ) override;
	EventDesiredResult< CTFBot > OnMoveToSuccess( CTFBot *me, const Path *path ) override;
	EventDesiredResult< CTFBot > OnMoveToFailure( CTFBot *me, const Path *path, MoveToFailureType reason ) override;

	QueryResultType	ShouldRetreat( const INextBot *me ) const override;					// is it time to retreat?
	QueryResultType ShouldHurry( const INextBot *me ) const override;					// are we in a hurry?

	EventDesiredResult< CTFBot > OnTerritoryCaptured( CTFBot *me, int territoryID ) override;
	EventDesiredResult< CTFBot > OnTerritoryLost( CTFBot *me, int territoryID ) override;
	EventDesiredResult< CTFBot > OnTerritoryContested( CTFBot *me, int territoryID ) override;

	const char *GetName( void ) const override	{ return "SeekAndDestroy"; };

private:
	CTFNavArea *m_goalArea;
	CTFNavArea *ChooseGoalArea( CTFBot *me );
	bool m_isPointLocked;

	PathFollower m_path;
	CountdownTimer m_repathTimer;
	void RecomputeSeekPath( CTFBot *me );

	CountdownTimer m_giveUpTimer;
};


#endif // TF_BOT_SEEK_AND_DESTROY_H
