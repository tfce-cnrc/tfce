//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================

#ifndef TF_WEAPON_JAR_GAS_H
#define TF_WEAPON_JAR_GAS_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_weaponbase_gun.h"
#include "tf_weapon_grenade_pipebomb.h"
#include "tf_weapon_jar.h"
#include "tf_point_manager.h"

#ifdef GAME_DLL
#include "triggers.h"
#endif

#ifdef CLIENT_DLL
#define CTFJarGas C_TFJarGas
#define CTFProjectile_JarGas C_TFProjectile_JarGas
#define CTFGasManager C_TFGasManager
#endif

constexpr float TF_GAS_LIFETIME	= 6.f;
constexpr float TF_GAS_POINT_RADIUS	= 25.f;
constexpr float TF_GAS_AFTERBURN_RATE = 10.f;
constexpr float TF_GAS_PROJ_SPEED = 2000.f;
constexpr float TF_GAS_FALLRATE = 5.f;
constexpr float TF_GAS_MOVE_DISTANCE = 10.f;
constexpr float TF_GAS_EXPLOSION_DAMAGE = 50.f;	// Dealt to enemies in the cloud when fire sets it off
constexpr float TF_GAS_PLAYER_EXPLOSION_DAMAGE = 30.f;	// Dealt when a gassed player takes damage, to them and enemies nearby
constexpr float TF_GAS_PLAYER_EXPLOSION_RADIUS = 100.f;

#define TF_WEAPON_JAR_GAS_JAR_MODEL	"models/weapons/c_models/c_gascan/c_gascan.mdl"
#define TF_WEAPON_JAR_GAS_JAR_MODEL_FESTIVIZED	"models/weapons/c_models/c_gascan/c_gascan_festivizer_projectile.mdl"
#define TF_WEAPON_JARGAS_EXPLODE_SOUND	"Weapon_GasCan.Explode"

// *************************************************************************************************************************
class CTFJarGas : public CTFJar
{
public:
	DECLARE_CLASS( CTFJarGas, CTFJar );
	DECLARE_NETWORKCLASS();

	int GetWeaponID( void ) const OVERRIDE { return TF_WEAPON_JAR_GAS; }
	float GetProjectileSpeed( void ) OVERRIDE;
	void Equip( CBaseCombatCharacter* pOwner ) OVERRIDE;
	bool CanAttack() OVERRIDE;

#ifdef GAME_DLL
	CTFProjectile_Jar* CreateJarProjectile( const Vector &position, const QAngle &angles, const Vector &velocity, const AngularImpulse &angVelocity, CBaseCombatCharacter *pOwner, const CTFWeaponInfo &weaponInfo ) OVERRIDE;
	float GetAfterburnRateOnHit() const OVERRIDE;
	void OnResourceMeterFilled() OVERRIDE;
#else
	const char* ModifyEventParticles( const char* token ) OVERRIDE;
	bool Holster( CBaseCombatWeapon *pSwitchingTo = nullptr ) OVERRIDE;
#endif // GAME_DLL

	virtual const char* GetEffectLabelText( void ) OVERRIDE { return "#TF_Gas"; }
	bool ShouldUpdateMeter() const OVERRIDE;
	float InternalGetEffectBarRechargeTime( void ) OVERRIDE { return 0.f; }

private:
	void RemoveJarGas( CBaseCombatCharacter *pOwner );
};

// *************************************************************************************************************************
class CTFProjectile_JarGas : public CTFProjectile_Jar
{
public:
	DECLARE_CLASS( CTFProjectile_JarGas, CTFProjectile_Jar );
	DECLARE_NETWORKCLASS();

#ifdef GAME_DLL
	static CTFProjectile_JarGas *Create( const Vector &position, const QAngle &angles, const Vector &velocity,
		const AngularImpulse &angVelocity, CBaseCombatCharacter *pOwner, const CTFWeaponInfo &weaponInfo );

	void		SetCustomPipebombModel() OVERRIDE;

	const char* GetImpactEffect() OVERRIDE { return ( GetTeamNumber() == TF_TEAM_BLUE ) ? "gas_can_impact_blue" : "gas_can_impact_red"; }
	ETFCond		GetEffectCondition( void ) OVERRIDE { return TF_COND_GAS; }
	const char* GetExplodeSound() OVERRIDE { return TF_WEAPON_JARGAS_EXPLODE_SOUND; }

	void Explode( trace_t *pTrace, int bitsDamageType ) OVERRIDE;
#endif

	int GetWeaponID( void ) const OVERRIDE { return TF_WEAPON_GRENADE_JAR_GAS; }
	void Precache() OVERRIDE;
};

#ifdef CLIENT_DLL
struct gas_particle_t
{
	gas_particle_t();
	~gas_particle_t();

	int								m_nUniqueID;
	CSmartPtr<CNewParticleEffect>	m_hParticleEffect;
	EHANDLE							m_hParticleOwner;
};

typedef CUtlVector< gas_particle_t > GasParticle_t;
#endif // CLIENT_DLL

class CTFGasManager : public CTFPointManager
{
	DECLARE_CLASS( CTFGasManager, CTFPointManager );
public:
	DECLARE_NETWORKCLASS();
	DECLARE_DATADESC();

	CTFGasManager();
	void UpdateOnRemove( void ) OVERRIDE;

#ifdef GAME_DLL
	static CTFGasManager* Create( CBaseEntity *pOwner, const Vector& vPos );
	void AddGas();
	void OnCollide( CBaseEntity *pEnt, int iPointIndex ) OVERRIDE;

	bool IsTouchedByFire( void ) const;
	void Ignite( void );
#else
	void PostDataUpdate( DataUpdateType_t updateType ) OVERRIDE;
#endif // GAME_DLL

	void Update() OVERRIDE;

protected:
	Vector	GetInitialPosition() const OVERRIDE;

	float	GetLifeTime() const OVERRIDE { return TF_GAS_LIFETIME; }
	Vector	GetAdditionalVelocity( const tf_point_t *pPoint ) const OVERRIDE { return vec3_origin; }
	float	GetRadius( const tf_point_t *pPoint ) const OVERRIDE { return TF_GAS_POINT_RADIUS; }
	int		GetMaxPoints() const OVERRIDE { return 20; }
	bool	ShouldIgnoreStartSolid( void ) OVERRIDE{ return true; }
	bool	OnPointHitWall( tf_point_t *pPoint, Vector &vecNewPos, Vector &vecNewVelocity, const trace_t& tr, float flDT ) OVERRIDE;

#ifdef GAME_DLL
	bool	ShouldCollide( CBaseEntity *pEnt ) const OVERRIDE;
#endif // GAME_DLL

private:
#ifdef GAME_DLL
	CUtlVector< EHANDLE > m_Touched;
#else
	GasParticle_t m_hGasParticleEffects;
#endif // GAME_DLL

	float m_flLastMoveUpdate;
	bool m_bKeepMovingPoints;
};

#endif // TF_WEAPON_JAR_GAS_H
