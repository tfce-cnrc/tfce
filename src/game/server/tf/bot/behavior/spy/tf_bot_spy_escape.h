//========= Copyright Valve Corporation, All rights reserved. ============//
// tf_bot_spy_escape.h
// Flee!
// Michael Booth, June 2010

#ifndef TF_BOT_SPY_ESCAPE_H
#define TF_BOT_SPY_ESCAPE_H

#include "Path/NextBotPathFollow.h"

class CTFBotSpyEscape : public Action< CTFBot >
{
public:
	ActionResult< CTFBot >	OnStart( CTFBot *me, Action< CTFBot > *priorAction ) override;
	ActionResult< CTFBot >	Update( CTFBot *me, float interval ) override;

	QueryResultType ShouldAttack( const INextBot *me, const CKnownEntity *them ) const override;	// should we attack "them"?

	const char *GetName( void ) const override	{ return "SpyEscape"; };

private:
};

#endif // TF_BOT_SPY_ESCAPE_H
