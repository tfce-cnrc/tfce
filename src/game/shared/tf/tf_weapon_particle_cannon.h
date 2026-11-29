//========= Copyright Valve Corporation, All rights reserved. ============//
//
// TF Particle Cannon
//
//=============================================================================
#ifndef TF_WEAPON_PARTICLE_CANNON_H
#define TF_WEAPON_PARTICLE_CANNON_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_weaponbase_gun.h"
#include "tf_weaponbase_rocket.h"
#include "tf_weapon_sniperrifle.h"
#include "tf_weapon_rocketlauncher.h"

#ifdef CLIENT_DLL
#include "particle_property.h"
#endif

// Client specific.
#ifdef CLIENT_DLL
#define CTFParticleCannon C_TFParticleCannon
#endif

constexpr float TF_PARTICLE_MAX_CHARGE_TIME = 2.f;

class CTFParticleCannon : public CTFRocketLauncher
{
public:
	DECLARE_CLASS( CTFParticleCannon, CTFRocketLauncher );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

	CTFParticleCannon();

	// Server specific.
#ifdef GAME_DLL
	DECLARE_DATADESC();

	void	Precache() override;
#endif

	int		GetWeaponID( void ) const override			{ return TF_WEAPON_PARTICLE_CANNON; }
	float	GetProjectileSpeed( void ) override;
	float	GetProjectileGravity( void ) override;
	bool	IsViewModelFlipped( void ) override;

	const char*		GetEffectLabelText( void )			{ return "#TF_MANGLER"; }
	float			GetProgress( void );

	bool	Holster( CBaseCombatWeapon *pSwitchingTo ) override;
	bool	Deploy( void ) override;
	void	WeaponReset( void ) override;
	void	ItemPostFrame( void ) override;

	void	PrimaryAttack( void ) override;
	void	SecondaryAttack( void ) override;
	virtual void	FireChargedShot();
	void	ModifyProjectile( CBaseEntity* pProj ) override;

	void	PlayWeaponShootSound( void ) override;

	const char *GetMuzzleFlashParticleEffect( void ) override;

	bool	IsEnergyWeapon( void ) const override { return true; }

	bool	ShouldPlayFireAnim( void ) override { return !m_bChargedShot; }

#ifdef CLIENT_DLL
	void	OnDataChanged( DataUpdateType_t updateType ) override;
	void			StartEffects( void );
	void			ClientEffectsThink( void );
	void			CreateChargeEffect( void );

	void	DispatchMuzzleFlash( const char* effectName, C_BaseEntity* pAttachEnt ) override;
	bool	ShouldPlayClientReloadSound() override { return true; }
	void	CreateMuzzleFlashEffects( C_BaseEntity *pAttachEnt, int nIndex ) override;

#endif

	char const*	GetShootSound( int iIndex ) const override;

	// Charged shot support.
	virtual float	GetChargeBeginTime( void ) { return m_flChargeBeginTime; }
	virtual float	GetChargeMaxTime( void ) { return TF_PARTICLE_MAX_CHARGE_TIME; }
	virtual float	GetChargeForceReleaseTime( void ) { return GetChargeMaxTime(); }
	float	Energy_GetShotCost( void ) const override { return 5.f; }
	float	Energy_GetRechargeCost( void ) const override { return 5.f; }

	bool			CanChargeFire( void ) { if (Energy_FullyCharged() && (m_flChargeBeginTime<=0)) return true; else return false; }

	bool	OwnerCanTaunt( void ) override;

#ifdef GAME_DLL
	float	GetAfterburnRateOnHit() const OVERRIDE;
	float	GetInitialAfterburnDuration() const OVERRIDE { return 0.f; }
#endif // GAME_DLL

private:
	CNetworkVar( float, m_flChargeBeginTime );
	CNetworkVar( int, m_iChargeEffect );
	bool m_bChargedShot;


#ifdef CLIENT_DLL
	bool		m_bEffectsThinking;
	int			m_iChargeEffectBase;
#endif
};

#endif // TF_WEAPON_PARTICLE_CANNON_H
