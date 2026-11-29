//========= Copyright Valve Corporation, All rights reserved. ============//
// tf_bot_defend_point_block_capture.h
// Move to and defend current point from capture
// Michael Booth, February 2009

#ifndef TF_BOT_DEFEND_POINT_BLOCK_CAPTURE_H
#define TF_BOT_DEFEND_POINT_BLOCK_CAPTURE_H


class CTFBotDefendPointBlockCapture : public Action< CTFBot >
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

	QueryResultType			ShouldHurry( const INextBot *me ) const override;							// are we in a hurry?
	QueryResultType			ShouldRetreat( const INextBot *me ) const override;

	const char *GetName( void ) const override	{ return "BlockCapture"; };

private:
	PathFollower m_path;
	CountdownTimer m_repathTimer;
	CTeamControlPoint *m_point;
	CTFNavArea *m_defenseArea;

	bool IsPointSafe( CTFBot *me );
};


#endif // TF_BOT_DEFEND_POINT_BLOCK_CAPTURE_H
