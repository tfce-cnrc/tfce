//========= Copyright Valve Corporation, All rights reserved. ============//
// tf_bot_lurk.h
// Wait for victims
// Michael Booth, September 2011

#ifndef TF_BOT_SPY_LURK_H
#define TF_BOT_SPY_LURK_H

#include "Path/NextBotPathFollow.h"

class CTFBotSpyLurk : public Action< CTFBot >
{
public:
	ActionResult< CTFBot >	OnStart( CTFBot *me, Action< CTFBot > *priorAction ) override;
	ActionResult< CTFBot >	Update( CTFBot *me, float interval ) override;

	QueryResultType ShouldAttack( const INextBot *me, const CKnownEntity *them ) const override;	// should we attack "them"?

	const char *GetName( void ) const override	{ return "SpyLurk"; };

private:
	CountdownTimer m_lurkTimer;
};


#endif // TF_BOT_SPY_LURK_H
