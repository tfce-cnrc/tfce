//========= Copyright Valve Corporation, All rights reserved. ============//
// tf_bot_attack.h
// Attack a threat
// Michael Booth, February 2009

#ifndef TF_BOT_ATTACK_H
#define TF_BOT_ATTACK_H

#include "Path/NextBotChasePath.h"


//-------------------------------------------------------------------------------
class CTFBotAttack : public Action< CTFBot >
{
public:
	CTFBotAttack( void );
	virtual ~CTFBotAttack() { }

	ActionResult< CTFBot >	OnStart( CTFBot *me, Action< CTFBot > *priorAction ) override;
	ActionResult< CTFBot >	Update( CTFBot *me, float interval ) override;

	EventDesiredResult< CTFBot > OnStuck( CTFBot *me ) override;
	EventDesiredResult< CTFBot > OnMoveToSuccess( CTFBot *me, const Path *path ) override;
	EventDesiredResult< CTFBot > OnMoveToFailure( CTFBot *me, const Path *path, MoveToFailureType reason ) override;

	QueryResultType	ShouldRetreat( const INextBot *me ) const override;							// is it time to retreat?
	QueryResultType ShouldHurry( const INextBot *me ) const override;					// are we in a hurry?

	const char *GetName( void ) const override	{ return "Attack"; };

private:
	PathFollower m_path;
	ChasePath m_chasePath;
	CountdownTimer m_repathTimer;
};


#endif // TF_BOT_ATTACK_H
