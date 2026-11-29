//========= Copyright Valve Corporation, All rights reserved. ============//
//
//
//
//=============================================================================
#ifndef MERASMUS_ATTACK_H
#define MERASMUS_ATTACK_H

//---------------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------------
class CMerasmusAttack : public Action< CMerasmus >
{
public:
	ActionResult< CMerasmus >	OnStart( CMerasmus *me, Action< CMerasmus > *priorAction ) override;
	ActionResult< CMerasmus >	Update( CMerasmus *me, float interval ) override;

	EventDesiredResult< CMerasmus > OnStuck( CMerasmus *me ) override;
	EventDesiredResult< CMerasmus > OnContact( CMerasmus *me, CBaseEntity *other, CGameTrace *result = nullptr ) override;

	const char *GetName( void ) const override	{ return "Attack"; }		// return name of this action

private:
	PathFollower m_path;

	Vector m_homePos;
	CountdownTimer m_homePosRecalcTimer;
	void RecomputeHomePosition( void );

	CountdownTimer m_attackTimer;

	CountdownTimer m_grenadeTimer;
	void RandomGrenadeTimer();

	CountdownTimer m_zapTimer;
	void RandomZapTimer();

	CountdownTimer m_bombHeadTimer;
	CountdownTimer m_tauntTimer;

	CHandle< CTFPlayer > m_attackTarget;	// the victim I'm momentarily attacking
	CountdownTimer m_attackTargetFocusTimer;
	bool IsPotentiallyChaseable( CMerasmus *me, CTFPlayer *victim );
	void SelectVictim( CMerasmus *me );
};



//---------------------------------------------------------------------------------------------
class CMerasmusTaunt : public Action< CMerasmus >
{
public:
	ActionResult< CMerasmus >	OnStart( CMerasmus *me, Action< CMerasmus > *priorAction ) override;
	ActionResult< CMerasmus >	Update( CMerasmus *me, float interval ) override;
	void						OnEnd( CMerasmus *me, Action< CMerasmus > *nextAction ) override;

	const char *GetName( void ) const override	{ return "Taunt"; }		// return name of this action

private:
	CountdownTimer m_timer;
};


#endif // MERASMUS_ATTACK_H
