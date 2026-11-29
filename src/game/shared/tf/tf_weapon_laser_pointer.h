//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Engineer's Laser Pointer
//
//=============================================================================//
#ifndef TF_WEAPON_LASER_POINTER_H
#define TF_WEAPON_LASER_POINTER_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_weaponbase_gun.h"
#include "tf_weapon_sniperrifle.h"
#include "Sprite.h"

#if defined( CLIENT_DLL )
#define CTFLaserPointer C_TFLaserPointer
#define CLaserDot C_LaserDot
#endif

//=============================================================================
//
// Laser Dot
//
class CLaserDot : public CSniperDot
{
public:
	DECLARE_CLASS( CLaserDot, CSniperDot );
	DECLARE_NETWORKCLASS();
	DECLARE_DATADESC();

	// Creation/Destruction.
	CLaserDot( void );
	~CLaserDot( void );

	static CLaserDot *Create( const Vector &origin, CBaseEntity *pOwner = nullptr, bool bVisibleDot = true );
#ifdef CLIENT_DLL
	int DrawModel( int flags ) override;
	bool ShouldDraw( void ) override { return false; }
#endif
};

//=============================================================================
//
// Laser Pointer
//
class CTFLaserPointer : public CTFWeaponBaseGun
{
public:

	DECLARE_CLASS( CTFLaserPointer, CTFWeaponBaseGun );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

	CTFLaserPointer();
	~CTFLaserPointer();

	int	GetWeaponID( void ) const override			{ return TF_WEAPON_LASER_POINTER; }

	void Precache() override;
	bool Deploy( void ) override;
	bool Holster( CBaseCombatWeapon *pSwitchingTo ) override;
	void ItemPostFrame( void ) override;
	void PrimaryAttack( void ) override;
	void SecondaryAttack( void ) override;

	void WeaponIdle( void ) override;

	bool UsesClipsForAmmo1( void ) const override { return false; }
	bool UsesClipsForAmmo2( void ) const override { return false; }

#ifdef GAME_DLL
	CLaserDot*	GetLaserDot() { return m_hLaserDot.Get(); }
	bool		HasLaserDot() { return GetLaserDot()?true:false; }
#endif

private:

	void CreateLaserDot( void );
	void DestroyLaserDot( void );
	void UpdateLaserDot( void );

private:

#ifdef GAME_DLL
	CHandle<CLaserDot>		m_hLaserDot;
#endif

	float					m_flNextAttack;
	float					m_flStartedFiring;
	bool					m_bDoHandIdle;

	bool					m_bDeployed;

	CTFLaserPointer( const CTFLaserPointer & );
};

#endif // TF_WEAPON_LASER_POINTER_H
