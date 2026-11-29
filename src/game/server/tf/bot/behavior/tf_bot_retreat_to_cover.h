//========= Copyright Valve Corporation, All rights reserved. ============//
// tf_bot_retreat_to_cover.h
// Retreat to local cover from known threats
// Michael Booth, June 2009

#ifndef TF_BOT_RETREAT_TO_COVER_H
#define TF_BOT_RETREAT_TO_COVER_H

class CTFBotRetreatToCover : public Action< CTFBot >
{
public:
	CTFBotRetreatToCover( float hideDuration = -1.0f );
	CTFBotRetreatToCover( Action< CTFBot > *actionToChangeToOnceCoverReached );

	ActionResult< CTFBot >	OnStart( CTFBot *me, Action< CTFBot > *priorAction ) override;
	ActionResult< CTFBot >	Update( CTFBot *me, float interval ) override;

	EventDesiredResult< CTFBot > OnStuck( CTFBot *me ) override;
	EventDesiredResult< CTFBot > OnMoveToSuccess( CTFBot *me, const Path *path ) override;
	EventDesiredResult< CTFBot > OnMoveToFailure( CTFBot *me, const Path *path, MoveToFailureType reason ) override;

	QueryResultType ShouldHurry( const INextBot *me ) const override;					// are we in a hurry?

	const char *GetName( void ) const override	{ return "RetreatToCover"; };

private:
	float m_hideDuration;
	Action< CTFBot > *m_actionToChangeToOnceCoverReached;

	PathFollower m_path;
	CountdownTimer m_repathTimer;

	CTFNavArea *m_coverArea;
	CountdownTimer m_waitInCoverTimer;

	CTFNavArea *FindCoverArea( CTFBot *me );
};



#endif // TF_BOT_RETREAT_TO_COVER_H
