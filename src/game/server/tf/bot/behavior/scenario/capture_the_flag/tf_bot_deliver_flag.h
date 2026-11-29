//========= Copyright Valve Corporation, All rights reserved. ============//
// tf_bot_deliver_flag.h
// Take the flag we are holding to its destination
// Michael Booth, May 2011

#ifndef TF_BOT_DELIVER_FLAG_H
#define TF_BOT_DELIVER_FLAG_H

#include "Path/NextBotPathFollow.h"


//-----------------------------------------------------------------------------
class CTFBotDeliverFlag : public Action< CTFBot >
{
public:
	ActionResult< CTFBot >	OnStart( CTFBot *me, Action< CTFBot > *priorAction ) override;
	ActionResult< CTFBot >	Update( CTFBot *me, float interval ) override;
	void					OnEnd( CTFBot *me, Action< CTFBot > *nextAction ) override;

	QueryResultType ShouldAttack( const INextBot *me, const CKnownEntity *them ) const override;
	QueryResultType ShouldHurry( const INextBot *me ) const override;
	QueryResultType	ShouldRetreat( const INextBot *me ) const override;

	EventDesiredResult< CTFBot > OnContact( CTFBot *me, CBaseEntity *other, CGameTrace *result = nullptr ) override;

	const char *GetName( void ) const override	{ return "DeliverFlag"; };

private:
	PathFollower m_path;
	CountdownTimer m_repathTimer;
	float m_flTotalTravelDistance;

	bool UpgradeOverTime( CTFBot *me );
	CountdownTimer m_upgradeTimer;

#define DONT_UPGRADE -1
	int m_upgradeLevel;

	CountdownTimer m_buffPulseTimer;
};


//-----------------------------------------------------------------------------
class CTFBotPushToCapturePoint : public Action< CTFBot >
{
public:
	CTFBotPushToCapturePoint( Action< CTFBot > *nextAction = nullptr );
	virtual ~CTFBotPushToCapturePoint() { }

	ActionResult< CTFBot >	Update( CTFBot *me, float interval ) override;
	EventDesiredResult< CTFBot > OnNavAreaChanged( CTFBot *me, CNavArea *newArea, CNavArea *oldArea ) override;

	const char *GetName( void ) const override	{ return "PushToCapturePoint"; };

private:
	PathFollower m_path;
	CountdownTimer m_repathTimer;

	Action< CTFBot > *m_nextAction;
};


#endif // TF_BOT_DELIVER_FLAG_H
