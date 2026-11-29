//========= Copyright Valve Corporation, All rights reserved. ============//
// tf_bot_spy_attack.h
// Backstab or pistol, as appropriate
// Michael Booth, June 2010

#ifndef TF_BOT_SPY_ATTACK_H
#define TF_BOT_SPY_ATTACK_H

#include "Path/NextBotChasePath.h"


//-------------------------------------------------------------------------------
class CTFBotSpyAttack : public Action< CTFBot >
{
public:
	CTFBotSpyAttack( CTFPlayer *victim );
	virtual ~CTFBotSpyAttack() { }

	ActionResult< CTFBot >	OnStart( CTFBot *me, Action< CTFBot > *priorAction ) override;
	ActionResult< CTFBot >	Update( CTFBot *me, float interval ) override;

	ActionResult< CTFBot >	OnResume( CTFBot *me, Action< CTFBot > *interruptingAction ) override;

	EventDesiredResult< CTFBot > OnStuck( CTFBot *me ) override;
	EventDesiredResult< CTFBot > OnInjured( CTFBot *me, const CTakeDamageInfo &info ) override;
	EventDesiredResult< CTFBot > OnContact( CTFBot *me, CBaseEntity *other, CGameTrace *result = nullptr ) override;

	QueryResultType	ShouldRetreat( const INextBot *me ) const override;							// is it time to retreat?
	QueryResultType ShouldHurry( const INextBot *me ) const override;							// are we in a hurry?
	QueryResultType ShouldAttack( const INextBot *meBot, const CKnownEntity *them ) const override;
	QueryResultType IsHindrance( const INextBot *me, CBaseEntity *blocker ) const override;		// use this to signal the enemy we are focusing on, so we dont avoid them

	const CKnownEntity *	SelectMoreDangerousThreat( const INextBot *me, 
															   const CBaseCombatCharacter *subject,
															   const CKnownEntity *threat1, 
															   const CKnownEntity *threat2 ) const override;	// return the more dangerous of the two threats to 'subject', or NULL if we have no opinion

	const char *GetName( void ) const override	{ return "SpyAttack"; };

private:
	CHandle< CTFPlayer > m_victim;
	ChasePath m_path;
	bool m_isCoverBlown;
	CountdownTimer m_chuckleTimer;
	CountdownTimer m_decloakTimer;
};


#endif // TF_BOT_SPY_ATTACK_H
