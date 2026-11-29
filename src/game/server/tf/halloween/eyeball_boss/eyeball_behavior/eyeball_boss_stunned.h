//========= Copyright Valve Corporation, All rights reserved. ============//
// eyeball_boss_stunned.h
// The 2011 Halloween Boss
// Michael Booth, October 2011

#ifndef EYEBALL_BOSS_STUNNED_H
#define EYEBALL_BOSS_STUNNED_H

//---------------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------------
class CEyeballBossStunned : public Action< CEyeballBoss >
{
public:
	ActionResult< CEyeballBoss >	OnStart( CEyeballBoss *me, Action< CEyeballBoss > *priorAction ) override;
	ActionResult< CEyeballBoss >	Update( CEyeballBoss *me, float interval ) override;
	void							OnEnd( CEyeballBoss *me, Action< CEyeballBoss > *nextAction ) override;

	EventDesiredResult< CEyeballBoss > OnInjured( CEyeballBoss *me, const CTakeDamageInfo &info ) override
	{ 
		// don't get stunned while stunned
		return TryToSustain( RESULT_CRITICAL );
	}

	const char *GetName( void ) const override	{ return "Stunned"; }		// return name of this action

private:
	CountdownTimer m_stunTimer;
	float m_spinRate;
};

#endif // EYEBALL_BOSS_STUNNED_H
