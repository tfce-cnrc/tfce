//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================
#ifndef TF_WEAPON_COMPOUND_BOW_H
#define TF_WEAPON_COMPOUND_BOW_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_weaponbase_gun.h"
#include "tf_weapon_pipebomblauncher.h"

// Client specific.
#ifdef CLIENT_DLL
#define CTFCompoundBow C_TFCompoundBow
#else
class CTFProjectile_Arrow;
#endif

//=============================================================================
//
// TF Weapon Bow
//
class CTFCompoundBow : public CTFPipebombLauncher
{
public:

	DECLARE_CLASS( CTFCompoundBow, CTFPipebombLauncher );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

// Server specific.
#ifdef GAME_DLL
	DECLARE_DATADESC();
#endif

	CTFCompoundBow();
	~CTFCompoundBow() {}

	void	Precache( void ) override;

	void	WeaponReset( void ) override;

	int		GetWeaponID( void ) const override			{ return TF_WEAPON_COMPOUND_BOW; }

	void	PrimaryAttack() override;
	void	LaunchGrenade( void ) override;

	bool	CalcIsAttackCriticalHelper() override;

	float	GetChargeMaxTime( void ) override;
	float	GetCurrentCharge( void ) override;
	float	GetProjectileDamage( void ) override;
	float	GetBaseProjectileDamage( void ) const override;
	float	GetProjectileSpeed( void ) override;
	float	GetProjectileGravity( void ) override;

	void	AddPipeBomb( CTFGrenadePipebombProjectile *pBomb ) override;
	bool	DetonateRemotePipebombs( bool bFizzle ) override;
	void	SecondaryAttack( void ) override;
	virtual void	LowerBow( void );

	bool	Reload( void ) override;

	bool	Holster( CBaseCombatWeapon *pSwitchingTo ) override;

	bool	SendWeaponAnim( int iActivity ) override;
	void	ItemPostFrame( void ) override;

	float	GetChargeForceReleaseTime( void ) override { return GetWeaponInfo< CTFCompoundBowInfo >().m_flChargeFatigueTime; }
	void	ForceLaunchGrenade( void ) override;
	bool	ShouldDoMuzzleFlash( void ) override { return false; }

	void	GetProjectileFireSetup( CTFPlayer *pPlayer, Vector vecOffset, Vector *vecSrc, QAngle *angForward, bool bHitTeammates = true, float flEndDist = 2000.f ) override;
	void			ApplyRefireSpeedModifications( float &flBaseRef );

	// The bow doesn't actually reload, it instead uses the AE_WPN_INCREMENTAMMO anim event in the fire to reload the clip.
	bool	CanReload( void ) override{ return false; }

#ifdef CLIENT_DLL
	void	OnDataChanged( DataUpdateType_t type ) override;
	void	UpdateOnRemove( void ) override;
#else
	float	GetInitialAfterburnDuration() const OVERRIDE;
#endif

	void			SetArrowAlight( bool bAlight );

	bool			OwnerCanJump( void ) override;

private:
#ifdef CLIENT_DLL
	virtual void	StartBurningEffect( void );
	virtual void	StopBurningEffect( void );
#else


#endif

	float		m_flLastDenySoundTime;
	CNetworkVar( bool, m_bNoFire );
	CNetworkVar( bool, m_bArrowAlight );

#ifdef CLIENT_DLL
	EHANDLE		   m_hParticleEffectOwner;
	HPARTICLEFFECT m_pBurningArrowEffect;
#endif 

	CTFCompoundBow( const CTFCompoundBow & ) {}
};

#endif // TF_WEAPON_COMPOUND_BOW_H
