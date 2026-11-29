//========= Copyright Valve Corporation, All rights reserved. ============//
// tf_bot_escort.cpp
// Move near an entity and protect it
// Michael Booth, April 2011

#ifndef TF_BOT_ESCORT_H
#define TF_BOT_ESCORT_H

#include "Path/NextBotChasePath.h"

class CTFBotEscort : public Action< CTFBot >
{
public:
	CTFBotEscort( CBaseEntity *who );
	virtual ~CTFBotEscort() { }

	void SetWho( CBaseEntity *who );
	CBaseEntity *GetWho( void ) const;

	ActionResult< CTFBot >	OnStart( CTFBot *me, Action< CTFBot > *priorAction ) override;
	ActionResult< CTFBot >	Update( CTFBot *me, float interval ) override;

	EventDesiredResult< CTFBot > OnStuck( CTFBot *me ) override;
	EventDesiredResult< CTFBot > OnMoveToSuccess( CTFBot *me, const Path *path ) override;
	EventDesiredResult< CTFBot > OnMoveToFailure( CTFBot *me, const Path *path, MoveToFailureType reason ) override;

	QueryResultType	ShouldRetreat( const INextBot *me ) const override;							// is it time to retreat?

	EventDesiredResult< CTFBot > OnCommandApproach( CTFBot *me, const Vector &pos, float range ) override;

	const char *GetName( void ) const override	{ return "Escort"; }

private:
	CHandle< CBaseEntity > m_who;
	PathFollower m_pathToWho;
	CountdownTimer m_vocalizeTimer;
	CountdownTimer m_repathTimer;
};

#endif // TF_BOT_ESCORT_H
