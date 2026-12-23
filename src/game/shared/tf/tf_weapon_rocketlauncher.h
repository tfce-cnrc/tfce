//========= Copyright Valve Corporation, All rights reserved. ============//
//
// TF Rocket Launcher
//
//=============================================================================
#ifndef TF_WEAPON_ROCKETLAUNCHER_H
#define TF_WEAPON_ROCKETLAUNCHER_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_weaponbase_gun.h"
#include "tf_weaponbase_rocket.h"
#include "tf_weapon_sniperrifle.h"

#include "tf_flame.h"

#ifdef CLIENT_DLL
#include "particle_property.h"
#endif

// Client specific.
#ifdef CLIENT_DLL
#define CTFRocketLauncher C_TFRocketLauncher
#define CTFRocketLauncher_DirectHit C_TFRocketLauncher_DirectHit
#define CTFRocketLauncher_AirStrike C_TFRocketLauncher_AirStrike
#define CTFRocketLauncher_Mortar C_TFRocketLauncher_Mortar
#define CTFCrossbow C_TFCrossbow
#endif // CLIENT_DLL

constexpr int TF_ROCKETLAUNCHER_MAX_OVERLOADS		= 2;	// Misfires taken from the reserve before they start draining the clip

//=============================================================================
//
// TF Weapon Rocket Launcher.
//
class CTFRocketLauncher : public CTFWeaponBaseGun
{
public:

	DECLARE_CLASS( CTFRocketLauncher, CTFWeaponBaseGun );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

	// Server specific.
#ifdef GAME_DLL
	DECLARE_DATADESC();
#endif

	CTFRocketLauncher();
	~CTFRocketLauncher();

#ifndef CLIENT_DLL
	void	Precache() override;
#endif
	void	ModifyEmitSoundParams( EmitSound_t &params ) override;

	int		GetWeaponID( void ) const override			{ return TF_WEAPON_ROCKETLAUNCHER; }

	void	Misfire( void ) override;
	CBaseEntity *FireProjectile( CTFPlayer *pPlayer ) override;
	void	ItemPostFrame( void ) override;
	bool	DefaultReload( int iClipSize1, int iClipSize2, int iActivity ) override;

	int		GetWeaponProjectileType( void ) const OVERRIDE;

	bool	IsBlastImpactWeapon( void ) const override { return !IsEnergyWeapon(); }

	bool	CheckReloadMisfire( void ) OVERRIDE;

	bool	ShouldBlockPrimaryFire() OVERRIDE;

	bool	ReloadSingly( void ) OVERRIDE;
	bool	Holster( CBaseCombatWeapon *pSwitchingTo = nullptr ) override;
	void	WeaponReset( void ) override;

#ifdef CLIENT_DLL
	void CreateMuzzleFlashEffects( C_BaseEntity *pAttachEnt, int nIndex ) override;
#endif

	bool	CanInspect() const OVERRIDE;

private:
	bool	IsLoadingExhausted( void );
	void	ResetOverloads( void );

	float	m_flShowReloadHintAt;

	// Since the ammo in the clip can be predicted/networked out of order from when the reload sound happens
	// We need to keep track of this invividually on client and server to modify the pitch
	int		m_nReloadPitchStep;

	// Rockets loaded over the clip size since the clip was filled
	CNetworkVar( int, m_nOverloads );

	// Misfires come out of the clip. Stays set once the clip is empty, until attack is released.
	CNetworkVar( bool, m_bMisfiringClip );

	CTFRocketLauncher( const CTFRocketLauncher & ) {}
};

// ------------------------------------------------------------------------------------------------------------------------
class CTFRocketLauncher_DirectHit : public CTFRocketLauncher
{
public:
	DECLARE_CLASS( CTFRocketLauncher_DirectHit, CTFRocketLauncher );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

	// Server specific.
#ifdef GAME_DLL
	DECLARE_DATADESC();
#endif

	int		GetWeaponID( void ) const override			{ return TF_WEAPON_ROCKETLAUNCHER_DIRECTHIT; }
};

// ------------------------------------------------------------------------------------------------------------------------
class CTFRocketLauncher_AirStrike : public CTFRocketLauncher
{
public:
	DECLARE_CLASS( CTFRocketLauncher_AirStrike, CTFRocketLauncher );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();

	// Server specific.
#ifdef GAME_DLL
	DECLARE_DATADESC();
#endif

	CTFRocketLauncher_AirStrike();

	int		GetWeaponID( void ) const override		{ return TF_WEAPON_ROCKETLAUNCHER; }

	void	PrimaryAttack( void ) OVERRIDE;
	void	ItemPostFrame( void ) OVERRIDE;

private:
	float			m_flSlowNextAttack;			// Next attack time set by the last shot fired while not blast jumping
	float			m_flBlastJumpNextAttack;	// What it would have been while blast jumping
};

// ------------------------------------------------------------------------------------------------------------------------
class CTFRocketLauncher_Mortar : public CTFRocketLauncher
{
public:
	DECLARE_CLASS( CTFRocketLauncher_Mortar, CTFRocketLauncher );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();

	// Server specific.
#ifdef GAME_DLL
	DECLARE_DATADESC();
#endif

	//CTFRocketLauncher_Mortar();

	int		GetWeaponID( void ) const override			{ return TF_WEAPON_ROCKETLAUNCHER; }

	CBaseEntity *FireProjectile( CTFPlayer *pPlayer ) override;

	void	SecondaryAttack( void ) override;
	void	ItemPostFrame( void ) override;
	void	ItemBusyFrame( void ) override;

private:
	
	void			RedirectRockets();

#ifdef GAME_DLL
	CUtlVector< EHANDLE > m_vecRockets;
#endif // GAME_DLL

};

// ------------------------------------------------------------------------------------------------------------------------
class CTFCrossbow : public CTFRocketLauncher
{
public:
	DECLARE_CLASS( CTFCrossbow, CTFRocketLauncher );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

	// Server specific.
#ifdef GAME_DLL
	DECLARE_DATADESC();
#endif

	bool	Holster( CBaseCombatWeapon *pSwitchingTo ) OVERRIDE;
	int		GetWeaponID( void ) const override			{ return TF_WEAPON_CROSSBOW; }
	void	SecondaryAttack( void ) override;
	float	GetProjectileSpeed( void ) override;
	float	GetProjectileGravity( void ) override;
	bool	IsViewModelFlipped( void ) override;

	void	ItemPostFrame( void ) override;
	void	ModifyProjectile( CBaseEntity* pProj ) override;
	void	WeaponRegenerate( void ) override;

	float				GetProgress( void );
	const char*			GetEffectLabelText( void )					{ return "#TF_BOLT"; }

	CNetworkVar( float, m_flRegenerateDuration );
	CNetworkVar( float, m_flLastUsedTimestamp );

private:
	bool m_bMilkNextAttack;
};

#endif // TF_WEAPON_ROCKETLAUNCHER_H
