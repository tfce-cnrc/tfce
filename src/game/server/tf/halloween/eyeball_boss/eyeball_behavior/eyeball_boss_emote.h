//========= Copyright Valve Corporation, All rights reserved. ============//
// eyeball_boss_emote.h
// The 2011 Halloween Boss - play an animation
// Michael Booth, October 2011

#ifndef EYEBALL_BOSS_EMOTE_H
#define EYEBALL_BOSS_EMOTE_H

//---------------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------------
class CEyeballBossEmote : public Action< CEyeballBoss >
{
public:
	CEyeballBossEmote( int animationSequence, const char *soundName, Action< CEyeballBoss > *nextAction = nullptr );
	virtual ~CEyeballBossEmote() { }

	ActionResult< CEyeballBoss >	OnStart( CEyeballBoss *me, Action< CEyeballBoss > *priorAction ) override;
	ActionResult< CEyeballBoss >	Update( CEyeballBoss *me, float interval ) override;

	const char *GetName( void ) const override	{ return "Emote"; }		// return name of this action

private:
	int m_animationSequence;
	const char *m_soundName;
	Action< CEyeballBoss > *m_nextAction;
};

#endif // EYEBALL_BOSS_EMOTE_H
