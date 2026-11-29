//========= Copyright Valve Corporation, All rights reserved. ============//
//
//
//=============================================================================
#ifndef TF_WEAPON_REVOLVER_H
#define TF_WEAPON_REVOLVER_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_weaponbase_gun.h"

// Client specific.
#ifdef CLIENT_DLL
#define CTFRevolver C_TFRevolver
#define CTFRevolver_Secondary C_TFRevolver_Secondary
#endif

//=============================================================================
//
// TF Weapon Revolver.
//
class CTFRevolver : public CTFWeaponBaseGun
{
public:

	DECLARE_CLASS( CTFRevolver, CTFWeaponBaseGun );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

// Server specific.
#ifdef GAME_DLL
	DECLARE_DATADESC();
#endif

	CTFRevolver();
	~CTFRevolver() {}

	int		GetWeaponID( void ) const override			{ return TF_WEAPON_REVOLVER; }
	virtual int		GetDamageType( void ) const;

	bool	CanFireCriticalShot( bool bIsHeadshot, CBaseEntity *pTarget = nullptr ) OVERRIDE;

	void	PrimaryAttack( void ) override;
	float	GetFirstShotAccuracyCooldown( int nBulletsPerShot ) const OVERRIDE;

	bool	DefaultReload( int iClipSize1, int iClipSize2, int iActivity ) override;
	bool	ShouldReloadSilently() OVERRIDE;

	bool			CanHeadshot( void ) const { int iMode = 0; CALL_ATTRIB_HOOK_INT( iMode, set_weapon_mode ); return (iMode == 1); };

	bool			SapperKillsCollectCrits( void ) const { int iMode = 0; CALL_ATTRIB_HOOK_INT( iMode, sapper_kills_collect_crits ); return (iMode == 1); };

	bool		Holster( CBaseCombatWeapon *pSwitchingTo = nullptr ) override;
	bool		Deploy( void ) override;
	
	int					GetCount( void );
	const char*			GetEffectLabelText( void );
	float				GetProgress( void ) { return 0.f; }

#ifdef CLIENT_DLL
	void	GetWeaponCrosshairScale( float &flScale ) override;
#else
	void	Detach() override;
	float	GetProjectileDamage( void ) override;
#endif

private:

	CTFRevolver( const CTFRevolver & ) {}

	float			m_flAccuracyCheckTime;
};


//=============================================================================
// Secondary Revolver (Engy)
class CTFRevolver_Secondary : public CTFRevolver
{
public:
	DECLARE_CLASS( CTFRevolver_Secondary, CTFRevolver );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();
};

#endif // TF_WEAPON_REVOLVER_H
