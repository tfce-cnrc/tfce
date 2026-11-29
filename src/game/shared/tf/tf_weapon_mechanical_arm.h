//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================

#ifndef TF_WEAPON_MECHANICAL_ARM_H
#define TF_WEAPON_MECHANICAL_ARM_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_weaponbase_gun.h"
#include "tf_shareddefs.h"
#include "tf_viewmodel.h"
#ifdef GAME_DLL
#include "tf_projectile_rocket.h"
#else
#include "c_tf_projectile_rocket.h"
#endif

#ifdef CLIENT_DLL
#define CTFMechanicalArm C_TFMechanicalArm
#define CTFProjectile_MechanicalArmOrb	C_TFProjectile_MechanicalArmOrb
#endif


//=============================================================================
//
// Mechanical Arm class.
//
class CTFMechanicalArm : public CTFWeaponBaseGun
{
public:
	DECLARE_CLASS( CTFMechanicalArm, CTFWeaponBaseGun );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

	CTFMechanicalArm();
	~CTFMechanicalArm();

	void	Precache() override;

	void	PrimaryAttack() override;
	void	SecondaryAttack( void ) override;
	int		GetWeaponID( void ) const override			{ return TF_WEAPON_MECHANICAL_ARM; }
	int		GetCustomDamageType( ) const override		{ return TF_DMG_CUSTOM_PLASMA; }

	int		GetAmmoPerShot( void ) override;

	bool	UpdateBodygroups( CBaseCombatCharacter* pOwner, int iState ) override;

#ifdef CLIENT_DLL
	void	OnDataChanged( DataUpdateType_t updateType ) override;
#endif // CLIENT_DLL

private:

	bool ShockAttack( void );
	int GetOrbCost( void );
#ifdef GAME_DLL
	bool IsValidVictim( CTFPlayer *pOwner, CBaseEntity *pTarget );
	void ShockVictim( CTFPlayer *pOwner, CBaseEntity *pTarget );
#else
	void StopParticleBeam( void );
	void UpdateParticleBeam( void );
	HPARTICLEFFECT m_pParticleBeamEffect;
	HPARTICLEFFECT m_pParticleBeamSpark;
	C_BaseEntity  *m_pEffectOwner;
#endif // CLIENT_DLL
};


//=============================================================================
//
// Mechanical Arm alt-fire.
//
class CTFProjectile_MechanicalArmOrb : public CTFProjectile_Rocket
{
public:
	DECLARE_CLASS( CTFProjectile_MechanicalArmOrb, CTFProjectile_Rocket );
	DECLARE_NETWORKCLASS();

	CTFProjectile_MechanicalArmOrb();
	~CTFProjectile_MechanicalArmOrb();

	void Precache() OVERRIDE;
	void Spawn() OVERRIDE;
#ifdef GAME_DLL
	void RocketTouch( CBaseEntity *pOther ) OVERRIDE;
	bool ShouldProjectileIgnore( CBaseEntity *pOther );
	void ExplodeAndRemove( void );
	void ZapPlayer( const CTakeDamageInfo &info, trace_t *pTrace, CTFPlayer *pTFPlayer );
	void CheckForPlayers( int nNumToZap );
	void CheckForProjectiles( void );
	void OrbThink( void );
#else
	void OnDataChanged( DataUpdateType_t updateType ) OVERRIDE;
	void CreateTrails( void ) OVERRIDE;
	const char *GetTrailParticleName( void ) OVERRIDE { return nullptr; }
#endif

private:
	float m_flOrbNextAttackTime;
#ifdef CLIENT_DLL
	CNewParticleEffect *m_pTrailParticle;
	int m_iTeamNumPrev;
#endif // CLIENT_DLL

};

#endif // TF_WEAPON_MECHANICAL_ARM_H
