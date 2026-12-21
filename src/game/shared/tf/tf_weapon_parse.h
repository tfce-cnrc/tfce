//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================
#ifndef TF_WEAPON_PARSE_H
#define TF_WEAPON_PARSE_H
#ifdef _WIN32
#pragma once
#endif

#include "weapon_parse.h"
#include "networkvar.h"
#include "tf_shareddefs.h"

//=============================================================================
//
// TF Weapon Info
//

struct WeaponData_t
{
	float	m_flDamage;
	int		m_nBulletsPerShot;
	float	m_flRange;
	float	m_flSpread;
	float	m_flPunchAngle;
	float	m_flTimeFireDelay;				// Time to delay between firing
	float	m_flTimeIdle;					// Time to idle after firing
	float	m_flTimeIdleEmpty;				// Time to idle after firing last bullet in clip
	float	m_flTimeReloadStart;			// Time to start into a reload (ie. shotgun)
	float	m_flTimeReload;					// Time to reload
	bool	m_bDrawCrosshair;				// Should the weapon draw a crosshair
	int		m_iProjectile;					// The type of projectile this mode fires
	int		m_iAmmoPerShot;					// How much ammo each shot consumes
	float	m_flProjectileSpeed;			// Start speed for projectiles (nail, etc.); NOTE: union with something non-projectile
	float	m_flSmackDelay;					// how long after swing should damage happen for melee weapons
	bool	m_bUseRapidFireCrits;

	void Init( void )
	{
		m_flDamage = 0.0f;
		m_nBulletsPerShot = 0;
		m_flRange = 0.0f;
		m_flSpread = 0.0f;
		m_flPunchAngle = 0.0f;
		m_flTimeFireDelay = 0.0f;
		m_flTimeIdle = 0.0f;
		m_flTimeIdleEmpty = 0.0f;
		m_flTimeReloadStart = 0.0f;
		m_flTimeReload = 0.0f;
		m_iProjectile = TF_PROJECTILE_NONE;
		m_iAmmoPerShot = 0;
		m_flProjectileSpeed = 0.0f;
		m_flSmackDelay = 0.0f;
		m_bUseRapidFireCrits = false;
	};
};

class CTFWeaponInfo;

// How a parameter compares between two weapons
enum EWeaponParamCompare
{
	WEAPON_PARAM_NOT_COMPARED,
	WEAPON_PARAM_RATIO,			// One value divided by the other
	WEAPON_PARAM_DIFFERENCE,	// One value minus the other
};

// The member of a weapon info that holds a parameter
struct SWeaponParamField
{
	SWeaponParamField( float *pflValue ) : m_pflValue( pflValue ) {}
	SWeaponParamField( int *pnValue ) : m_pnValue( pnValue ) {}

	float	*m_pflValue = nullptr;
	int		*m_pnValue = nullptr;
};

//-----------------------------------------------------------------------------
// A number in a weapon's "weapon_data". Each weapon info class lists the ones
// it reads, for parsing, for checking the data's keys and for comparing
// weapons. Parameters are a weapon's own values. Attributes that weapons are
// given in game, like MvM upgrades, apply on top of them.
//-----------------------------------------------------------------------------
struct SWeaponParam
{
	const char			*m_pszKey;
	SWeaponParamField	( *m_pfnField )( CTFWeaponInfo &info );
	EWeaponParamCompare	m_eCompare = WEAPON_PARAM_NOT_COMPARED;

	// The attribute definition whose description shows how the values of two weapons compare
	const char			*m_pszAttribute = nullptr;
};

class CTFWeaponInfo : public FileWeaponInfo_t
{
public:

	DECLARE_CLASS_GAMEROOT( CTFWeaponInfo, FileWeaponInfo_t );
	
	CTFWeaponInfo();
	virtual ~CTFWeaponInfo();
	
	void Parse( ::KeyValues *pKeyValuesData, const char *szWeaponName ) override;
	void Reset() override;

	WeaponData_t const &GetWeaponData( int iWeapon ) const	{ return m_WeaponData[iWeapon]; }

	// Launch speed of the weapon's projectiles, or the given one if the item doesn't have its own
	float GetProjectileSpeed( float flDefault ) const
	{
		const float flSpeed = m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_flProjectileSpeed;
		return flSpeed > 0.0f ? flSpeed : flDefault;
	}

	// The parameters this info class reads, its base classes' first
	virtual void GetParams( CUtlVector< const SWeaponParam * > &vecParams ) const;

	// The value of a parameter
	float GetParamValue( const SWeaponParam &param ) const;

	// Does the item give a value for this key? Parameters it doesn't give have their default.
	bool HasKey( const char *pszKey ) const;

	// Can this weapon be compared with another by a parameter? It has to give the parameter, and
	// not list it in "NotCompared", which is for values that don't describe how it performs.
	bool IsParamCompared( const SWeaponParam &param ) const;

	// Damage to compare weapons by, for each of the BulletsPerShot
	float GetComparedDamage( void ) const { return m_flShownDamage; }

	// Is this a key of weapon data that isn't a parameter?
	static bool IsOtherKey( const char *pszKey );

public:

	WeaponData_t	m_WeaponData[2];

	int		m_iWeaponType;
	
	// Grenade.
	bool	m_bGrenade;
	float	m_flDamageRadius;				// 0 when the projectile has its own
	float	m_flShownDamage;				// Damage of a hit, where Damage is only used for random crits. Damage if not given.
	float	m_flRocketJumpDamage;			// Damage a rocket is launched with for its owner's jumps. Damage if not given.
	float	m_flPrimerTime;
	bool	m_bLowerWeapon;
	bool	m_bSuppressGrenTimer;

	// Skins
	bool	m_bHasTeamSkins_Viewmodel;
	bool	m_bHasTeamSkins_Worldmodel;

	// Muzzle flash
	char	m_szMuzzleFlashModel[128];
	float	m_flMuzzleFlashModelDuration;
	char	m_szMuzzleFlashParticleEffect[128];

	// Tracer
	char	m_szTracerEffect[128];

	// Eject Brass
	bool	m_bDoInstantEjectBrass;
	char	m_szBrassModel[128];

	// Explosion Effect
	char	m_szExplosionSound[128];
	char	m_szExplosionEffect[128];
	char	m_szExplosionPlayerEffect[128];
	char	m_szExplosionWaterEffect[128];

	bool	m_bDontDrop;
};

//=============================================================================
//
// Weapon infos of specific weapon entities, for parameters only they have. A
// weapon's info class must derive from the info class of the weapon class its
// own derives from. See CreateWeaponInfo().
//
// Members' initial values are used where the weapon data doesn't give one.
//

// The members every weapon info class declares
#define DECLARE_TF_WEAPON_INFO( className, baseClassName ) \
	DECLARE_CLASS( className, baseClassName ); \
	void Reset() override { *this = className(); } \
	void GetParams( CUtlVector< const SWeaponParam * > &vecParams ) const override

//-----------------------------------------------------------------------------
class CTFSniperRifleInfo : public CTFWeaponInfo
{
public:
	DECLARE_TF_WEAPON_INFO( CTFSniperRifleInfo, CTFWeaponInfo );

	// Damage scales from the minimum to the maximum with the charge
	float	m_flDamageMin = 40.0f;
	float	m_flDamageMax = 120.0f;
	float	m_flChargeTimeMax = 3.0f;				// Time from when charging starts until full charge
	float	m_flZoomTime = 0.4f;					// Charging starts this long after scoping in
	float	m_flDamageChargeDelay = 0.7f;			// Charge only adds damage this long after scoping in
	float	m_flHeadshotDelay = 0.2f;				// No headshots until this long after scoping in
	float	m_flJarateTimeMin = 4.0f;				// Jarate duration from an uncharged shot
};

//-----------------------------------------------------------------------------
class CTFSniperRifleDecapInfo : public CTFSniperRifleInfo
{
public:
	DECLARE_TF_WEAPON_INFO( CTFSniperRifleDecapInfo, CTFSniperRifleInfo );

	int		m_nChargeHeadsMax = 3;
	float	m_flChargeTimeNoHeads = 1.2f;			// Charge time without heads, relative to ChargeTimeMax
	float	m_flChargeTimePerHead = 0.3f;			// Charge time each head removes, relative to ChargeTimeMax
};

//-----------------------------------------------------------------------------
class CTFPipebombLauncherInfo : public CTFWeaponInfo
{
public:
	DECLARE_TF_WEAPON_INFO( CTFPipebombLauncherInfo, CTFWeaponInfo );

	float	m_flChargeTimeMax = 3.0f;
	float	m_flProjectileSpeedMin = 900.0f;		// Launch speed without charge
	float	m_flProjectileSpeedMax = 2400.0f;		// Launch speed at full charge
	int		m_nMaxPipebombs = 8;
	float	m_flStickyArmTime = 0.8f;
};

//-----------------------------------------------------------------------------
class CTFCompoundBowInfo : public CTFPipebombLauncherInfo
{
public:
	DECLARE_TF_WEAPON_INFO( CTFCompoundBowInfo, CTFPipebombLauncherInfo );

	CTFCompoundBowInfo();

	// Damage, launch speed and gravity scale from the minimum to the maximum with the charge
	float	m_flDamageMin = 50.0f;
	float	m_flDamageMax = 150.0f;
	float	m_flProjectileGravityMin = 0.5f;
	float	m_flProjectileGravityMax = 0.1f;
	float	m_flChargeFatigueTime = 5.0f;			// Arms get tired after holding a charge this long
};

//-----------------------------------------------------------------------------
class CTFFlameThrowerInfo : public CTFWeaponInfo
{
public:
	DECLARE_TF_WEAPON_INFO( CTFFlameThrowerInfo, CTFWeaponInfo );

	float	m_flDamagePerTick = 13.0f;
	float	m_flAmmoPerSecond = 14.0f;
	float	m_flFlameCooldownTime = 0.2f;			// Time from the end of one flame burst to the start of the next
	int		m_nAirblastCost = 40;
	float	m_flAirblastRefireTime = 1.1f;			// Time between airblasts
	float	m_flAirblastToFireTime = 0.7f;			// Time from an airblast to the next flame burst

	float	m_flFlameSpeed = 0.0f;
	float	m_flFlameUpSpeed = 0.0f;
	float	m_flFlameSpreadAngle = 0.0f;
	float	m_flFlameLifetime = 0.0f;
	float	m_flFlameLifetimeVariance = 0.0f;
	float	m_flFlameGravity = 0.0f;
	float	m_flFlameDrag = 0.0f;
};

//-----------------------------------------------------------------------------
class CTFMinigunInfo : public CTFWeaponInfo
{
public:
	DECLARE_TF_WEAPON_INFO( CTFMinigunInfo, CTFWeaponInfo );

	float	m_flSpinUpTime = 0.75f;
};

//-----------------------------------------------------------------------------
class CTFMedigunInfo : public CTFWeaponInfo
{
public:
	DECLARE_TF_WEAPON_INFO( CTFMedigunInfo, CTFWeaponInfo );

	float	m_flHealRate = 0.0f;					// Health per second
	float	m_flUberchargeRate = 1.0f;				// Relative to weapon_medigun_charge_rate
};

//-----------------------------------------------------------------------------
class CTFKnifeInfo : public CTFWeaponInfo
{
public:
	DECLARE_TF_WEAPON_INFO( CTFKnifeInfo, CTFWeaponInfo );

	float	m_flMiniBossBackstabDamage = 250.0f;	// Backstabs on MvM giants, before armor piercing
};

//-----------------------------------------------------------------------------
class CTFStickBombInfo : public CTFWeaponInfo
{
public:
	DECLARE_TF_WEAPON_INFO( CTFStickBombInfo, CTFWeaponInfo );

	float	m_flExplosionDamage = 65.0f;
	float	m_flExplosionRadius = 100.0f;
};

#endif // TF_WEAPON_PARSE_H
