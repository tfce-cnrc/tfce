//========= Copyright Valve Corporation, All rights reserved. ============//
//
//
//
//=============================================================================
#ifndef ZOMBIE_ATTACK_H
#define ZOMBIE_ATTACK_H

//---------------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------------
class CZombieAttack : public Action< CZombie >
{
public:
	ActionResult< CZombie >	OnStart( CZombie *me, Action< CZombie > *priorAction ) override;
	ActionResult< CZombie >	Update( CZombie *me, float interval ) override;

	EventDesiredResult< CZombie > OnStuck( CZombie *me ) override;
	EventDesiredResult< CZombie > OnContact( CZombie *me, CBaseEntity *other, CGameTrace *result = nullptr ) override;
	EventDesiredResult< CZombie > OnOtherKilled( CZombie *me, CBaseCombatCharacter *victim, const CTakeDamageInfo &info ) override;

	const char *GetName( void ) const override	{ return "Attack"; }		// return name of this action

private:
	PathFollower m_path;

	CHandle< CBaseCombatCharacter > m_attackTarget;
	CountdownTimer m_attackTimer;
	CountdownTimer m_specialAttackTimer;
	CountdownTimer m_attackTargetFocusTimer;
	CountdownTimer m_tauntTimer;

	bool IsPotentiallyChaseable( CZombie *me, CBaseCombatCharacter *victim );
	void SelectVictim( CZombie *me );
};

#endif // ZOMBIE_ATTACK_H
