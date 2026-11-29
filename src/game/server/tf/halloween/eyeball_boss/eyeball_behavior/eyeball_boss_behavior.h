//========= Copyright Valve Corporation, All rights reserved. ============//
// eyeball_boss_behavior.h
// The 2011 Halloween Boss
// Michael Booth, October 2011

#ifndef EYEBALL_BOSS_BEHAVIOR_H
#define EYEBALL_BOSS_BEHAVIOR_H


//---------------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------------
class CEyeballBossBehavior : public Action< CEyeballBoss >
{
public:
	Action< CEyeballBoss > *InitialContainedAction( CEyeballBoss *me ) override;

	ActionResult< CEyeballBoss > OnStart( CEyeballBoss *me, Action< CEyeballBoss > *priorAction ) override;
	ActionResult< CEyeballBoss > Update( CEyeballBoss *me, float interval ) override;

	EventDesiredResult< CEyeballBoss > OnInjured( CEyeballBoss *me, const CTakeDamageInfo &info ) override;
	EventDesiredResult< CEyeballBoss > OnKilled( CEyeballBoss *me, const CTakeDamageInfo &info ) override;

	const char *GetName( void ) const override	{ return "Behavior"; }		// return name of this action

private:
	CountdownTimer m_stunCooldownTimer;
};


//---------------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------------
class CEyeballBossDead : public Action< CEyeballBoss >
{
public:
	ActionResult< CEyeballBoss > OnStart( CEyeballBoss *me, Action< CEyeballBoss > *priorAction ) override;
	ActionResult< CEyeballBoss > Update( CEyeballBoss *me, float interval ) override;

	const char *GetName( void ) const override	{ return "Dead"; }		// return name of this action

private:
	CountdownTimer m_giveUpTimer;
};



#endif // EYEBALL_BOSS_BEHAVIOR_H
