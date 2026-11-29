//========= Copyright Valve Corporation, All rights reserved. ============//
// tf_bot_spy_sap.h
// Sap nearby enemy buildings
// Michael Booth, June 2010

#ifndef TF_BOT_SPY_SAP_H
#define TF_BOT_SPY_SAP_H

#include "Path/NextBotPathFollow.h"

class CTFBotSpySap : public Action< CTFBot >
{
public:
	CTFBotSpySap( CBaseObject *sapTarget );
	virtual ~CTFBotSpySap() { }

	ActionResult< CTFBot >	OnStart( CTFBot *me, Action< CTFBot > *priorAction ) override;
	ActionResult< CTFBot >	Update( CTFBot *me, float interval ) override;
	void					OnEnd( CTFBot *me, Action< CTFBot > *nextAction ) override;

	ActionResult< CTFBot >	OnSuspend( CTFBot *me, Action< CTFBot > *interruptingAction ) override;
	ActionResult< CTFBot >	OnResume( CTFBot *me, Action< CTFBot > *interruptingAction ) override;

	EventDesiredResult< CTFBot > OnStuck( CTFBot *me ) override;

	QueryResultType ShouldAttack( const INextBot *me, const CKnownEntity *them ) const override;	// should we attack "them"?
	QueryResultType	ShouldRetreat( const INextBot *me ) const override;							// is it time to retreat?
	QueryResultType IsHindrance( const INextBot *me, CBaseEntity *blocker ) const override;		// use this to signal the enemy we are focusing on, so we dont avoid them

	const char *GetName( void ) const override	{ return "SpySap"; };

private:
	CHandle< CBaseObject > m_sapTarget;

	CountdownTimer m_repathTimer;
	PathFollower m_path;

	CBaseObject *GetNearestKnownSappableTarget( CTFBot *me );
	bool AreAllDangerousSentriesSapped( CTFBot *me ) const;
};

#endif // TF_BOT_SPY_SAP_H
