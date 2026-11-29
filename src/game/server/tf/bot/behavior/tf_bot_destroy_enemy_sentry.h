//========= Copyright Valve Corporation, All rights reserved. ============//
// tf_bot_destroy_enemy_sentry.h
// Destroy an enemy sentry gun
// Michael Booth, June 2010

#ifndef TF_BOT_DESTROY_ENEMY_SENTRY_H
#define TF_BOT_DESTROY_ENEMY_SENTRY_H

#include "Path/NextBotChasePath.h"

//---------------------------------------------------------------------------------
class CTFBotDestroyEnemySentry : public Action< CTFBot >
{
public:
	static bool IsPossible( CTFBot *me );			// return true if this Action has what it needs to perform right now

	ActionResult< CTFBot >	OnStart( CTFBot *me, Action< CTFBot > *priorAction ) override;
	ActionResult< CTFBot >	Update( CTFBot *me, float interval ) override;

	ActionResult< CTFBot >	OnResume( CTFBot *me, Action< CTFBot > *interruptingAction ) override;

	QueryResultType ShouldHurry( const INextBot *me ) const override;					// are we in a hurry?
	QueryResultType	ShouldRetreat( const INextBot *me ) const override;					// is it time to retreat?
	QueryResultType	ShouldAttack( const INextBot *me, const CKnownEntity *them ) const override;	// should we attack "them"?

	const char *GetName( void ) const override	{ return "DestroyEnemySentry"; };

private:
	PathFollower m_path;
	CountdownTimer m_repathTimer;
	CountdownTimer m_abandonTimer;

	bool m_canMove;

	Vector m_safeAttackSpot;
	bool m_hasSafeAttackSpot;
	void ComputeSafeAttackSpot( CTFBot *me );
	void ComputeCornerAttackSpot( CTFBot *me );

	bool m_isAttackingSentry;
	bool m_wasUber;

	ActionResult< CTFBot > EquipLongRangeWeapon( CTFBot *me );

	CHandle< CObjectSentrygun > m_targetSentry;
};


//---------------------------------------------------------------------------------
class CTFBotUberAttackEnemySentry : public Action< CTFBot >
{
public:
	CTFBotUberAttackEnemySentry( CObjectSentrygun *sentryTarget );
	virtual ~CTFBotUberAttackEnemySentry() { }

	ActionResult< CTFBot >	OnStart( CTFBot *me, Action< CTFBot > *priorAction ) override;
	ActionResult< CTFBot >	Update( CTFBot *me, float interval ) override;
	void					OnEnd( CTFBot *me, Action< CTFBot > *nextAction ) override;

	QueryResultType ShouldHurry( const INextBot *me ) const override;					// are we in a hurry?
	QueryResultType	ShouldRetreat( const INextBot *me ) const override;					// is it time to retreat?
	QueryResultType	ShouldAttack( const INextBot *me, const CKnownEntity *them ) const override;	// should we attack "them"?

	const char *GetName( void ) const override	{ return "UberAttackEnemySentry"; };

private:
	bool m_wasIgnoringEnemies;

	PathFollower m_path;
	CountdownTimer m_repathTimer;

	CHandle< CObjectSentrygun > m_targetSentry;
};


#endif // TF_BOT_DESTROY_ENEMY_SENTRY_H
