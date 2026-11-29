//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================

#ifndef TF_WEAPON_SHOVEL_H
#define TF_WEAPON_SHOVEL_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_weaponbase_melee.h"

#ifdef CLIENT_DLL
#define CTFShovel C_TFShovel
#endif

enum shovel_weapontypes_t
{
	SHOVEL_STANDARD = 0,
	SHOVEL_DAMAGE_BOOST,
	SHOVEL_SPEED_BOOST,
};

//=============================================================================
//
// Shovel class.
//
class CTFShovel : public CTFWeaponBaseMelee
{
public:

	DECLARE_CLASS( CTFShovel, CTFWeaponBaseMelee );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

	CTFShovel();
	int		GetWeaponID( void ) const override			{ return TF_WEAPON_SHOVEL; }
	void	PrimaryAttack() override;

	int				GetShovelType( void ) { int iMode = 0; CALL_ATTRIB_HOOK_INT( iMode, set_weapon_mode ); return iMode; };
	virtual bool	HasDamageBoost( void ) { return (GetShovelType() == SHOVEL_DAMAGE_BOOST); }
	virtual bool	HasSpeedBoost( void ) { return (GetShovelType() == SHOVEL_SPEED_BOOST); }
	void	ItemPreFrame( void ) OVERRIDE;
	float	GetMeleeDamage( CBaseEntity *pTarget, int* piDamageType, int* piCustomDamage ) override;
	float	GetSpeedMod( void ) override;

	void			MoveSpeedThink( void );

	bool	Deploy( void ) override;
	bool	Holster( CBaseCombatWeapon *pSwitchingTo ) override;

#ifndef CLIENT_DLL
	float	GetForceScale( void ) override;
	int		GetDamageCustom() override;

	// The current swing started, or its owner still is, airborne from a blast jump
	bool			IsBlastJumpSwing( void );
#endif

protected:
	void	Swing( CTFPlayer *pPlayer ) OVERRIDE;

private:

	CTFShovel( const CTFShovel & ) {}

	bool			m_bHolstering;
	float			m_flLastHealthRatio;

#ifdef GAME_DLL
	bool			m_bSwungWhileBlastJumping;
#endif
};

#endif // TF_WEAPON_SHOVEL_H
