//========= Copyright Valve Corporation, All rights reserved. ============//
// tf_bot_behavior.h
// Team Fortress NextBot behaviors
// Michael Booth, February 2009

#ifndef TF_BOT_BEHAVIOR_H
#define TF_BOT_BEHAVIOR_H

#include "Path/NextBotPathFollow.h"

class CTFBotMainAction : public Action< CTFBot >
{
public:
	Action< CTFBot > *InitialContainedAction( CTFBot *me ) override;

	ActionResult< CTFBot >	OnStart( CTFBot *me, Action< CTFBot > *priorAction ) override;
	ActionResult< CTFBot >	Update( CTFBot *me, float interval ) override;

	EventDesiredResult< CTFBot > OnKilled( CTFBot *me, const CTakeDamageInfo &info ) override;
	EventDesiredResult< CTFBot > OnInjured( CTFBot *me, const CTakeDamageInfo &info ) override;
	EventDesiredResult< CTFBot > OnContact( CTFBot *me, CBaseEntity *other, CGameTrace *result = nullptr ) override;
	EventDesiredResult< CTFBot > OnStuck( CTFBot *me ) override;

	EventDesiredResult< CTFBot > OnOtherKilled( CTFBot *me, CBaseCombatCharacter *victim, const CTakeDamageInfo &info ) override;

	QueryResultType ShouldAttack( const INextBot *me, const CKnownEntity *them ) const override;
	QueryResultType	ShouldRetreat( const INextBot *me ) const override;							// is it time to retreat?
	QueryResultType	ShouldHurry( const INextBot *me ) const override;							// are we in a hurry?

	Vector SelectTargetPoint( const INextBot *me, const CBaseCombatCharacter *subject ) const override;		// given a subject, return the world space position we should aim at
	QueryResultType IsPositionAllowed( const INextBot *me, const Vector &pos ) const override;

	const CKnownEntity *	SelectMoreDangerousThreat( const INextBot *me, 
															   const CBaseCombatCharacter *subject,
															   const CKnownEntity *threat1, 
															   const CKnownEntity *threat2 ) const override;	// return the more dangerous of the two threats to 'subject', or NULL if we have no opinion

	const char *GetName( void ) const override	{ return "MainAction"; };

private:
	CountdownTimer m_reloadTimer;
	mutable CountdownTimer m_aimAdjustTimer;
	mutable float m_aimErrorRadius;
	mutable float m_aimErrorAngle;

	float m_yawRate;
	float m_priorYaw;
	IntervalTimer m_steadyTimer;

	int m_nextDisguise;

	bool m_isWaitingForFullReload;

	void FireWeaponAtEnemy( CTFBot *me );

	CHandle< CBaseEntity > m_lastTouch;
	float m_lastTouchTime;

	bool IsImmediateThreat( const CBaseCombatCharacter *subject, const CKnownEntity *threat ) const;
	const CKnownEntity *SelectCloserThreat( CTFBot *me, const CKnownEntity *threat1, const CKnownEntity *threat2 ) const;
	const CKnownEntity *GetHealerOfThreat( const CKnownEntity *threat ) const;

	const CKnownEntity *SelectMoreDangerousThreatInternal( const INextBot *me, 
														   const CBaseCombatCharacter *subject,
														   const CKnownEntity *threat1, 
														   const CKnownEntity *threat2 ) const;


	void Dodge( CTFBot *me );

	IntervalTimer m_undergroundTimer;

	CountdownTimer m_reevaluateClassTimer;
};



#endif // TF_BOT_BEHAVIOR_H
