//========= Copyright Valve Corporation, All rights reserved. ============//
// tf_bot_retreat.cpp
// Retreat towards our spawn to find another patient
// Michael Booth, May 2009

#ifndef TF_BOT_MEDIC_RETREAT_H
#define TF_BOT_MEDIC_RETREAT_H

#include "Path/NextBotChasePath.h"

class CTFBotMedicRetreat : public Action< CTFBot >
{
public:
	ActionResult< CTFBot >	OnStart( CTFBot *me, Action< CTFBot > *priorAction ) override;
	ActionResult< CTFBot >	Update( CTFBot *me, float interval ) override;
	ActionResult< CTFBot >	OnResume( CTFBot *me, Action< CTFBot > *interruptingAction ) override;

	EventDesiredResult< CTFBot > OnStuck( CTFBot *me ) override;
	EventDesiredResult< CTFBot > OnMoveToFailure( CTFBot *me, const Path *path, MoveToFailureType reason ) override;
	QueryResultType ShouldAttack( const INextBot *me, const CKnownEntity *them ) const override;

	const char *GetName( void ) const override	{ return "Retreat"; };

private:
	PathFollower m_path;
	CountdownTimer m_lookAroundTimer;
};

#endif // TF_BOT_MEDIC_RETREAT_H
