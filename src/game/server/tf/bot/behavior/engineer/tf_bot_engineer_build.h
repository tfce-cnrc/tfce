//========= Copyright Valve Corporation, All rights reserved. ============//
// tf_bot_engineer_build.h
// Engineer building his buildings
// Michael Booth, February 2009

#ifndef TF_BOT_ENGINEER_BUILD_H
#define TF_BOT_ENGINEER_BUILD_H

class CTFBotHintTeleporterExit;


class CTFBotEngineerBuild : public Action< CTFBot >
{
public:
	Action< CTFBot > *InitialContainedAction( CTFBot *me ) override;

	ActionResult< CTFBot >	OnStart( CTFBot *me, Action< CTFBot > *priorAction ) override;
	ActionResult< CTFBot >	Update( CTFBot *me, float interval ) override;

	ActionResult< CTFBot >	OnResume( CTFBot *me, Action< CTFBot > *interruptingAction ) override;

	EventDesiredResult< CTFBot > OnTerritoryLost( CTFBot *me, int territoryID ) override;

	QueryResultType	ShouldHurry( const INextBot *me ) const override;							// are we in a hurry?
	QueryResultType ShouldAttack( const INextBot *me, const CKnownEntity *them ) const override;	// should we attack "them"?

	const char *GetName( void ) const override	{ return "EngineerBuild"; };
};


#endif // TF_BOT_ENGINEER_BUILD_H
