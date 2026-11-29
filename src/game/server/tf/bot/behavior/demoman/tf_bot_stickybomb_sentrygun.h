//========= Copyright Valve Corporation, All rights reserved. ============//
// tf_bot_stickybomb_sentrygun.h
// Destroy the given sentrygun with stickybombs
// Michael Booth, August 2010

#ifndef TF_BOT_STICKYBOMB_SENTRY_H
#define TF_BOT_STICKYBOMB_SENTRY_H

class CObjectSentrygun;


class CTFBotStickybombSentrygun : public Action< CTFBot >
{
public:
	CTFBotStickybombSentrygun( CObjectSentrygun *sentrygun );
	CTFBotStickybombSentrygun( CObjectSentrygun *sentrygun, float aimYaw, float aimPitch, float aimCharge );

	ActionResult< CTFBot >	OnStart( CTFBot *me, Action< CTFBot > *priorAction ) override;
	ActionResult< CTFBot >	Update( CTFBot *me, float interval ) override;
	void					OnEnd( CTFBot *me, Action< CTFBot > *nextAction ) override;

	ActionResult< CTFBot >	OnSuspend( CTFBot *me, Action< CTFBot > *interruptingAction ) override;

	EventDesiredResult< CTFBot > OnInjured( CTFBot *me, const CTakeDamageInfo &info ) override;

	QueryResultType ShouldHurry( const INextBot *me ) const override;
	QueryResultType	ShouldAttack( const INextBot *me, const CKnownEntity *them ) const override;	// should we attack "them"?
	QueryResultType ShouldRetreat( const INextBot *me ) const override;					// is it time to retreat?

	const char *GetName( void ) const override	{ return "StickybombSentrygun"; };

private:
	float m_givenYaw, m_givenPitch, m_givenCharge;
	bool m_hasGivenAim;

	bool m_isFullReloadNeeded;

	CHandle< CObjectSentrygun > m_sentrygun;

	bool m_isChargingShot;

	CountdownTimer m_searchTimer;
	bool m_hasTarget;
	Vector m_eyeAimTarget;
	Vector m_launchSpot;
	float m_chargeToLaunch;
	float m_searchPitch;
	bool IsAimOnTarget( CTFBot *me, float pitch, float yaw, float charge );
};

#endif // TF_BOT_STICKYBOMB_SENTRY_H
