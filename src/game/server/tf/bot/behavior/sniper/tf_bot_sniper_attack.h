//========= Copyright Valve Corporation, All rights reserved. ============//
// tf_bot_sniper_attack.h
// Attack a threat as a Sniper
// Michael Booth, February 2009

#ifndef TF_BOT_SNIPER_ATTACK_H
#define TF_BOT_SNIPER_ATTACK_H

#include "Path/NextBotChasePath.h"

class CTFBotSniperAttack : public Action< CTFBot >
{
public:
	static bool IsPossible( CTFBot *me );			// return true if this Action has what it needs to perform right now

	ActionResult< CTFBot >	OnStart( CTFBot *me, Action< CTFBot > *priorAction ) override;
	ActionResult< CTFBot >	Update( CTFBot *me, float interval ) override;
	void OnEnd( CTFBot *me, Action< CTFBot > *nextAction ) override;
	ActionResult< CTFBot >	OnSuspend( CTFBot *me, Action< CTFBot > *interruptingAction ) override;
	ActionResult< CTFBot >	OnResume( CTFBot *me, Action< CTFBot > *interruptingAction ) override;

	Vector SelectTargetPoint( const INextBot *me, const CBaseCombatCharacter *subject ) const override;		// given a subject, return the world space position we should aim at

	const CKnownEntity *	SelectMoreDangerousThreat( const INextBot *me, 
															   const CBaseCombatCharacter *subject,
															   const CKnownEntity *threat1, 
															   const CKnownEntity *threat2 ) const override;	// return the more dangerous of the two threats to 'subject', or NULL if we have no opinion

	const char *GetName( void ) const override	{ return "SniperAttack"; };

private:
	CountdownTimer m_lingerTimer;

	bool IsImmediateThreat( const CBaseCombatCharacter *subject, const CKnownEntity *threat ) const;
};

#endif // TF_BOT_SNIPER_ATTACK_H
