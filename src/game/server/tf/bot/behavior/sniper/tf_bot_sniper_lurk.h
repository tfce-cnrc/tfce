//========= Copyright Valve Corporation, All rights reserved. ============//
// tf_bot_sniper_lurk.h
// Move into position and wait for victims
// Michael Booth, October 2009

#ifndef TF_BOT_SNIPER_LURK_H
#define TF_BOT_SNIPER_LURK_H

#include "Path/NextBotPathFollow.h"

class CTFBotHint;

class CTFBotSniperLurk : public Action< CTFBot >
{
public:
	ActionResult< CTFBot >	OnStart( CTFBot *me, Action< CTFBot > *priorAction ) override;
	ActionResult< CTFBot >	Update( CTFBot *me, float interval ) override;
	void					OnEnd( CTFBot *me, Action< CTFBot > *nextAction ) override;
	ActionResult< CTFBot >	OnSuspend( CTFBot *me, Action< CTFBot > *interruptingAction ) override;
	ActionResult< CTFBot >	OnResume( CTFBot *me, Action< CTFBot > *interruptingAction ) override;

	// Snipers choose their targets a bit differently
	const CKnownEntity *	SelectMoreDangerousThreat( const INextBot *me, 
															   const CBaseCombatCharacter *subject,
															   const CKnownEntity *threat1, 
															   const CKnownEntity *threat2 ) const override;	// return the more dangerous of the two threats to 'subject', or NULL if we have no opinion

	QueryResultType ShouldAttack( const INextBot *me, const CKnownEntity *them ) const override;	// should we attack "them"?
	QueryResultType ShouldRetreat( const INextBot *me ) const override;							// is it time to retreat?

	const char *GetName( void ) const override	{ return "SniperLurk"; };

private:
	CountdownTimer m_boredTimer;
	CountdownTimer m_repathTimer;
	PathFollower m_path;
	int m_failCount;

	Vector m_homePosition;			// where we want to snipe from
	bool m_isHomePositionValid;
	bool m_isAtHome;
	bool FindNewHome( CTFBot *me );
	CountdownTimer m_findHomeTimer;
	bool m_isOpportunistic;

	CUtlVector< CHandle< CTFBotHint > > m_hintVector;
	CHandle< CTFBotHint > m_priorHint;
	bool FindHint( CTFBot *me );
};

#endif // TF_BOT_SNIPER_LURK_H
