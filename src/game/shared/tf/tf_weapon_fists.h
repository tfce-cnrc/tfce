//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================

#ifndef TF_WEAPON_FISTS_H
#define TF_WEAPON_FISTS_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_weaponbase_melee.h"

#ifdef CLIENT_DLL
#define CTFFists C_TFFists
#endif

enum fisttypes_t
{
	FISTTYPE_BASE = 0,
	FISTTYPE_RADIAL_BUFF,
	FISTTYPE_GRU,
};

//=============================================================================
//
// Fists weapon class.
//
class CTFFists : public CTFWeaponBaseMelee
{
public:

	DECLARE_CLASS( CTFFists, CTFWeaponBaseMelee );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

	CTFFists() {}
	int			GetWeaponID( void ) const override			{ return TF_WEAPON_FISTS; }

	void ItemPreFrame() override;
	void PrimaryAttack() override;
	void SecondaryAttack() override;
	bool Holster( CBaseCombatWeapon *pSwitchingTo ) override;

	void SendPlayerAnimEvent( CTFPlayer *pPlayer ) override;

	void DoViewModelAnimation( void ) override;

	bool HideWhileStunned( void ) override { return false; }

	void Punch( void );

#ifdef GAME_DLL
	void OnEntityHit( CBaseEntity *pEntity, CTakeDamageInfo *info ) override;
#endif

	bool AllowTaunts( void ) override;

	int			 GetFistType( void ) { int iMode = 0; CALL_ATTRIB_HOOK_INT( iMode, set_weapon_mode ); return iMode; };

	void SetWeaponVisible( bool visible ) OVERRIDE;
	bool Deploy( void ) override;

private:

	CTFFists( const CTFFists & ) {}
};

#endif // TF_WEAPON_FISTS_H
