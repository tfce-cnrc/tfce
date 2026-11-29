//========= Copyright Valve Corporation, All rights reserved. ============//
// tf_bot_engineer_move_to_build.h
// Engineer moving into position to build
// Michael Booth, February 2009

#ifndef TF_BOT_ENGINEER_MOVE_TO_BUILD_H
#define TF_BOT_ENGINEER_MOVE_TO_BUILD_H

#include "Path/NextBotPathFollow.h"

class CTFBotHintSentrygun;


class CTFBotEngineerMoveToBuild : public Action< CTFBot >
{
public:
	ActionResult< CTFBot >	OnStart( CTFBot *me, Action< CTFBot > *priorAction ) override;
	ActionResult< CTFBot >	Update( CTFBot *me, float interval ) override;

	EventDesiredResult< CTFBot > OnStuck( CTFBot *me ) override;
	EventDesiredResult< CTFBot > OnMoveToSuccess( CTFBot *me, const Path *path ) override;
	EventDesiredResult< CTFBot > OnMoveToFailure( CTFBot *me, const Path *path, MoveToFailureType reason ) override;

	EventDesiredResult< CTFBot > OnTerritoryLost( CTFBot *me, int territoryID ) override;
	EventDesiredResult< CTFBot > OnTerritoryCaptured( CTFBot *me, int territoryID ) override;

	const char *GetName( void ) const override	{ return "EngineerMoveToBuild"; };

private:
	CHandle< CTFBotHintSentrygun > m_sentryBuildHint;
	Vector m_sentryBuildLocation;

	PathFollower m_path;
	CountdownTimer m_repathTimer;

	CUtlVector< CTFNavArea * > m_sentryAreaVector;
	float m_totalSurfaceArea;
	void CollectBuildAreas( CTFBot *me );

	void SelectBuildLocation( CTFBot *me );
	CountdownTimer m_fallBackTimer;
};

#endif // TF_BOT_ENGINEER_MOVE_TO_BUILD_H
