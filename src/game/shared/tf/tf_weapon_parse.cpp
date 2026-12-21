//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================
#include "cbase.h"
#include <KeyValues.h>
#include "tf_weapon_parse.h"
#include "tf_shareddefs.h"
#include "tf_playerclass_shared.h"

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
template < class T >
static FileWeaponInfo_t *CreateWeaponInfoOfClass()
{
	return new T;
}

struct SWeaponInfoClass
{
	const char			*m_pszWeaponName;
	FileWeaponInfo_t	*( *m_pfnCreate )();
};

// The weapon entities with their own info class. Others have a CTFWeaponInfo.
static const SWeaponInfoClass g_WeaponInfoClasses[] =
{
	{ "tf_weapon_sniperrifle",				&CreateWeaponInfoOfClass< CTFSniperRifleInfo > },
	{ "tf_weapon_sniperrifle_classic",		&CreateWeaponInfoOfClass< CTFSniperRifleInfo > },
	{ "tf_weapon_sniperrifle_decap",		&CreateWeaponInfoOfClass< CTFSniperRifleDecapInfo > },
	{ "tf_weapon_pipebomblauncher",			&CreateWeaponInfoOfClass< CTFPipebombLauncherInfo > },
	{ "tf_weapon_compound_bow",				&CreateWeaponInfoOfClass< CTFCompoundBowInfo > },
	{ "tf_weapon_flamethrower",				&CreateWeaponInfoOfClass< CTFFlameThrowerInfo > },
	{ "tf_weapon_rocketlauncher_fireball",	&CreateWeaponInfoOfClass< CTFFlameThrowerInfo > },
	{ "tf_weapon_minigun",					&CreateWeaponInfoOfClass< CTFMinigunInfo > },
	{ "tf_weapon_medigun",					&CreateWeaponInfoOfClass< CTFMedigunInfo > },
	{ "tf_weapon_knife",					&CreateWeaponInfoOfClass< CTFKnifeInfo > },
	{ "tf_weapon_stickbomb",				&CreateWeaponInfoOfClass< CTFStickBombInfo > },
};

FileWeaponInfo_t *CreateWeaponInfo( const char *pszWeaponName )
{
	for ( const SWeaponInfoClass &infoClass : g_WeaponInfoClasses )
	{
		if ( !V_stricmp( pszWeaponName, infoClass.m_pszWeaponName ) )
			return infoClass.m_pfnCreate();
	}

	return new CTFWeaponInfo;
}

//=============================================================================
//
// Weapon parameters
//

// The field of a parameter, from a member of an info class
#define WEAPON_PARAM_FIELD( infoClass, member ) \
	[]( CTFWeaponInfo &info ) -> SWeaponParamField { return &static_cast< infoClass & >( info ).member; }

// Adds an info class's own parameters to its base class's
#define IMPLEMENT_TF_WEAPON_PARAMS( infoClass, params ) \
	void infoClass::GetParams( CUtlVector< const SWeaponParam * > &vecParams ) const \
	{ \
		BaseClass::GetParams( vecParams ); \
		for ( const SWeaponParam &param : params ) \
		{ \
			vecParams.AddToTail( &param ); \
		} \
	}

static const SWeaponParam g_WeaponParams[] =
{
	{ "Damage",				WEAPON_PARAM_FIELD( CTFWeaponInfo, m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_flDamage ),			WEAPON_PARAM_RATIO, "damage" },
	{ "BulletsPerShot",		WEAPON_PARAM_FIELD( CTFWeaponInfo, m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_nBulletsPerShot ),		WEAPON_PARAM_RATIO, "bullets per shot" },
	{ "Spread",				WEAPON_PARAM_FIELD( CTFWeaponInfo, m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_flSpread ),			WEAPON_PARAM_RATIO, "weapon spread" },
	{ "TimeFireDelay",		WEAPON_PARAM_FIELD( CTFWeaponInfo, m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_flTimeFireDelay ),		WEAPON_PARAM_RATIO, "fire rate" },
	{ "SmackDelay",			WEAPON_PARAM_FIELD( CTFWeaponInfo, m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_flSmackDelay ),		WEAPON_PARAM_RATIO, "melee attack delay" },
	{ "ProjectileSpeed",	WEAPON_PARAM_FIELD( CTFWeaponInfo, m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_flProjectileSpeed ),	WEAPON_PARAM_RATIO, "projectile speed" },
	{ "AmmoPerShot",		WEAPON_PARAM_FIELD( CTFWeaponInfo, m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_iAmmoPerShot ) },
	{ "Range",				WEAPON_PARAM_FIELD( CTFWeaponInfo, m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_flRange ) },
	{ "PunchAngle",			WEAPON_PARAM_FIELD( CTFWeaponInfo, m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_flPunchAngle ) },
	{ "TimeIdle",			WEAPON_PARAM_FIELD( CTFWeaponInfo, m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_flTimeIdle ) },
	{ "TimeIdleEmpty",		WEAPON_PARAM_FIELD( CTFWeaponInfo, m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_flTimeIdleEmpty ) },

	// Most reloads last as long as their animation, so these don't tell how fast a weapon reloads
	{ "TimeReloadStart",	WEAPON_PARAM_FIELD( CTFWeaponInfo, m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_flTimeReloadStart ) },
	{ "TimeReload",			WEAPON_PARAM_FIELD( CTFWeaponInfo, m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_flTimeReload ) },

	{ "clip_size",			WEAPON_PARAM_FIELD( CTFWeaponInfo, iMaxClip1 ),				WEAPON_PARAM_RATIO, "clip size" },
	{ "DamageRadius",		WEAPON_PARAM_FIELD( CTFWeaponInfo, m_flDamageRadius ),		WEAPON_PARAM_RATIO, "blast radius" },
	{ "ShownDamage",		WEAPON_PARAM_FIELD( CTFWeaponInfo, m_flShownDamage ) },
	{ "RocketJumpDamage",	WEAPON_PARAM_FIELD( CTFWeaponInfo, m_flRocketJumpDamage ) },
};

void CTFWeaponInfo::GetParams( CUtlVector< const SWeaponParam * > &vecParams ) const
{
	for ( const SWeaponParam &param : g_WeaponParams )
	{
		vecParams.AddToTail( &param );
	}
}

static const SWeaponParam g_SniperRifleParams[] =
{
	{ "DamageMin",			WEAPON_PARAM_FIELD( CTFSniperRifleInfo, m_flDamageMin ) },
	{ "DamageMax",			WEAPON_PARAM_FIELD( CTFSniperRifleInfo, m_flDamageMax ),		WEAPON_PARAM_RATIO, "damage" },
	{ "ChargeTimeMax",		WEAPON_PARAM_FIELD( CTFSniperRifleInfo, m_flChargeTimeMax ),	WEAPON_PARAM_RATIO, "stickybomb charge rate" },
	{ "ZoomTime",			WEAPON_PARAM_FIELD( CTFSniperRifleInfo, m_flZoomTime ) },
	{ "DamageChargeDelay",	WEAPON_PARAM_FIELD( CTFSniperRifleInfo, m_flDamageChargeDelay ) },
	{ "HeadshotDelay",		WEAPON_PARAM_FIELD( CTFSniperRifleInfo, m_flHeadshotDelay ) },
	{ "JarateTimeMin",		WEAPON_PARAM_FIELD( CTFSniperRifleInfo, m_flJarateTimeMin ) },
};
IMPLEMENT_TF_WEAPON_PARAMS( CTFSniperRifleInfo, g_SniperRifleParams )

static const SWeaponParam g_SniperRifleDecapParams[] =
{
	{ "ChargeHeadsMax",		WEAPON_PARAM_FIELD( CTFSniperRifleDecapInfo, m_nChargeHeadsMax ) },
	{ "ChargeTimeNoHeads",	WEAPON_PARAM_FIELD( CTFSniperRifleDecapInfo, m_flChargeTimeNoHeads ) },
	{ "ChargeTimePerHead",	WEAPON_PARAM_FIELD( CTFSniperRifleDecapInfo, m_flChargeTimePerHead ) },
};
IMPLEMENT_TF_WEAPON_PARAMS( CTFSniperRifleDecapInfo, g_SniperRifleDecapParams )

static const SWeaponParam g_PipebombLauncherParams[] =
{
	{ "ChargeTimeMax",		WEAPON_PARAM_FIELD( CTFPipebombLauncherInfo, m_flChargeTimeMax ),		WEAPON_PARAM_RATIO, "stickybomb charge rate" },
	{ "ProjectileSpeedMin",	WEAPON_PARAM_FIELD( CTFPipebombLauncherInfo, m_flProjectileSpeedMin ) },
	{ "ProjectileSpeedMax",	WEAPON_PARAM_FIELD( CTFPipebombLauncherInfo, m_flProjectileSpeedMax ),	WEAPON_PARAM_RATIO, "projectile speed" },
	{ "MaxPipebombs",		WEAPON_PARAM_FIELD( CTFPipebombLauncherInfo, m_nMaxPipebombs ),			WEAPON_PARAM_DIFFERENCE, "max pipebombs" },
	{ "StickyArmTime",		WEAPON_PARAM_FIELD( CTFPipebombLauncherInfo, m_flStickyArmTime ),		WEAPON_PARAM_DIFFERENCE, "sticky arm time" },
};
IMPLEMENT_TF_WEAPON_PARAMS( CTFPipebombLauncherInfo, g_PipebombLauncherParams )

static const SWeaponParam g_CompoundBowParams[] =
{
	{ "DamageMin",				WEAPON_PARAM_FIELD( CTFCompoundBowInfo, m_flDamageMin ) },
	{ "DamageMax",				WEAPON_PARAM_FIELD( CTFCompoundBowInfo, m_flDamageMax ),	WEAPON_PARAM_RATIO, "damage" },
	{ "ProjectileGravityMin",	WEAPON_PARAM_FIELD( CTFCompoundBowInfo, m_flProjectileGravityMin ) },
	{ "ProjectileGravityMax",	WEAPON_PARAM_FIELD( CTFCompoundBowInfo, m_flProjectileGravityMax ) },
	{ "ChargeFatigueTime",		WEAPON_PARAM_FIELD( CTFCompoundBowInfo, m_flChargeFatigueTime ) },
};
IMPLEMENT_TF_WEAPON_PARAMS( CTFCompoundBowInfo, g_CompoundBowParams )

CTFCompoundBowInfo::CTFCompoundBowInfo()
{
	m_flChargeTimeMax = 2.0f;
	m_flProjectileSpeedMin = 1800.0f;
	m_flProjectileSpeedMax = 2600.0f;
}

static const SWeaponParam g_FlameThrowerParams[] =
{
	{ "DamagePerTick",			WEAPON_PARAM_FIELD( CTFFlameThrowerInfo, m_flDamagePerTick ) },
	{ "AmmoPerSecond",			WEAPON_PARAM_FIELD( CTFFlameThrowerInfo, m_flAmmoPerSecond ) },
	{ "FlameCooldownTime",		WEAPON_PARAM_FIELD( CTFFlameThrowerInfo, m_flFlameCooldownTime ),	WEAPON_PARAM_RATIO, "flame cooldown time increased" },
	{ "AirblastCost",			WEAPON_PARAM_FIELD( CTFFlameThrowerInfo, m_nAirblastCost ),			WEAPON_PARAM_RATIO, "airblast cost" },
	{ "AirblastRefireTime",		WEAPON_PARAM_FIELD( CTFFlameThrowerInfo, m_flAirblastRefireTime ),	WEAPON_PARAM_RATIO, "airblast refire time decreased" },
	{ "AirblastToFireTime",		WEAPON_PARAM_FIELD( CTFFlameThrowerInfo, m_flAirblastToFireTime ) },
	{ "FlameSpeed",				WEAPON_PARAM_FIELD( CTFFlameThrowerInfo, m_flFlameSpeed ) },
	{ "FlameUpSpeed",			WEAPON_PARAM_FIELD( CTFFlameThrowerInfo, m_flFlameUpSpeed ) },
	{ "FlameSpreadAngle",		WEAPON_PARAM_FIELD( CTFFlameThrowerInfo, m_flFlameSpreadAngle ) },
	{ "FlameLifetime",			WEAPON_PARAM_FIELD( CTFFlameThrowerInfo, m_flFlameLifetime ) },
	{ "FlameLifetimeVariance",	WEAPON_PARAM_FIELD( CTFFlameThrowerInfo, m_flFlameLifetimeVariance ) },
	{ "FlameGravity",			WEAPON_PARAM_FIELD( CTFFlameThrowerInfo, m_flFlameGravity ) },
	{ "FlameDrag",				WEAPON_PARAM_FIELD( CTFFlameThrowerInfo, m_flFlameDrag ) },
};
IMPLEMENT_TF_WEAPON_PARAMS( CTFFlameThrowerInfo, g_FlameThrowerParams )

static const SWeaponParam g_MinigunParams[] =
{
	{ "SpinUpTime",	WEAPON_PARAM_FIELD( CTFMinigunInfo, m_flSpinUpTime ), WEAPON_PARAM_RATIO, "minigun spinup time" },
};
IMPLEMENT_TF_WEAPON_PARAMS( CTFMinigunInfo, g_MinigunParams )

static const SWeaponParam g_MedigunParams[] =
{
	{ "HealRate",		WEAPON_PARAM_FIELD( CTFMedigunInfo, m_flHealRate ),			WEAPON_PARAM_RATIO, "heal rate" },
	{ "UberchargeRate",	WEAPON_PARAM_FIELD( CTFMedigunInfo, m_flUberchargeRate ),	WEAPON_PARAM_RATIO, "ubercharge rate" },
};
IMPLEMENT_TF_WEAPON_PARAMS( CTFMedigunInfo, g_MedigunParams )

static const SWeaponParam g_KnifeParams[] =
{
	{ "MiniBossBackstabDamage",	WEAPON_PARAM_FIELD( CTFKnifeInfo, m_flMiniBossBackstabDamage ) },
};
IMPLEMENT_TF_WEAPON_PARAMS( CTFKnifeInfo, g_KnifeParams )

static const SWeaponParam g_StickBombParams[] =
{
	{ "ExplosionDamage",	WEAPON_PARAM_FIELD( CTFStickBombInfo, m_flExplosionDamage ) },
	{ "ExplosionRadius",	WEAPON_PARAM_FIELD( CTFStickBombInfo, m_flExplosionRadius ) },
};
IMPLEMENT_TF_WEAPON_PARAMS( CTFStickBombInfo, g_StickBombParams )

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
float CTFWeaponInfo::GetParamValue( const SWeaponParam &param ) const
{
	const SWeaponParamField field = param.m_pfnField( const_cast< CTFWeaponInfo & >( *this ) );
	return field.m_pflValue ? *field.m_pflValue : *field.m_pnValue;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CTFWeaponInfo::HasKey( const char *pszKey ) const
{
	return m_pSourceData && m_pSourceData->FindKey( pszKey );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CTFWeaponInfo::IsParamCompared( const SWeaponParam &param ) const
{
	if ( param.m_eCompare == WEAPON_PARAM_NOT_COMPARED || !HasKey( param.m_pszKey ) )
		return false;

	CUtlStringList vecNotCompared;
	V_SplitString( m_pSourceData->GetString( "NotCompared" ), " ", vecNotCompared );
	for ( const char *pszKey : vecNotCompared )
	{
		if ( !V_stricmp( pszKey, param.m_pszKey ) )
			return false;
	}
	return true;
}

// The keys of weapon data that aren't parameters, but for the item flags
static const char *g_OtherWeaponDataKeys[] =
{
	"printname", "WeaponType", "weight", "bucket", "bucket_position", "anim_prefix", "viewmodel", "playermodel",
	"primary_ammo", "secondary_ammo", "clip2_size", "default_clip", "default_clip2",
	"item_flags", "BuiltRightHanded", "AllowFlipping", "MeleeWeapon", "autoswitchto", "autoswitchfrom", "rumble", "showusagehint",
	"ProjectileType", "DrawCrosshair", "UseRapidFireCrits", "Grenade", "PrimerTime", "PlayGrenTimer", "LowerMainWeapon",
	"DontDrop", "DoInstantEjectBrass", "BrassModel", "HasTeamSkins_Viewmodel", "HasTeamSkins_Worldmodel",
	"MuzzleFlashModel", "MuzzleFlashModelDuration", "MuzzleFlashParticleEffect", "TracerEffect",
	"ExplosionSound", "ExplosionEffect", "ExplosionPlayerEffect", "ExplosionWaterEffect",
	"SoundData", "TextureData", "NotCompared",
	"Secondary_Damage", "Secondary_Range", "Secondary_BulletsPerShot", "Secondary_Spread", "Secondary_PunchAngle",
	"Secondary_TimeFireDelay", "Secondary_TimeIdle", "Secondary_TimeIdleEmpty", "Secondary_TimeReloadStart", "Secondary_TimeReload",
	"Secondary_DrawCrosshair", "Secondary_AmmoPerShot", "Secondary_UseRapidFireCrits", "Secondary_ProjectileType", "Secondary_SmackDelay",
};

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CTFWeaponInfo::IsOtherKey( const char *pszKey )
{
	for ( const char *pszOtherKey : g_OtherWeaponDataKeys )
	{
		if ( !V_stricmp( pszKey, pszOtherKey ) )
			return true;
	}

	return StringHasPrefix( pszKey, "ITEM_FLAG_" );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CTFWeaponInfo::CTFWeaponInfo()
{
	m_WeaponData[0].Init();
	m_WeaponData[1].Init();

	m_bGrenade = false;
	m_flDamageRadius = 0.0f;
	m_flShownDamage = 0.0f;
	m_flRocketJumpDamage = 0.0f;
	m_flPrimerTime = 0.0f;
	m_bSuppressGrenTimer = false;
	m_bLowerWeapon = false;

	m_bHasTeamSkins_Viewmodel = false;
	m_bHasTeamSkins_Worldmodel = false;

	m_szMuzzleFlashModel[0] = '\0';
	m_flMuzzleFlashModelDuration = 0;
	m_szMuzzleFlashParticleEffect[0] = '\0';

	m_szTracerEffect[0] = '\0';

	m_szBrassModel[0] = '\0';
	m_bDoInstantEjectBrass = true;

	m_szExplosionSound[0] = '\0';
	m_szExplosionEffect[0] = '\0';
	m_szExplosionPlayerEffect[0] = '\0';
	m_szExplosionWaterEffect[0] = '\0';

	m_iWeaponType = TF_WPN_TYPE_PRIMARY;

	m_bDontDrop = false;
}

CTFWeaponInfo::~CTFWeaponInfo()
{
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFWeaponInfo::Reset()
{
	*this = CTFWeaponInfo();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFWeaponInfo::Parse( KeyValues *pKeyValuesData, const char *szWeaponName )
{
	int i;

	BaseClass::Parse( pKeyValuesData, szWeaponName );

	// Primary fire mode.
	m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_flDamage				= pKeyValuesData->GetFloat( "Damage", 0.0f );
	m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_flRange				= pKeyValuesData->GetFloat( "Range", 8192.0f );
	m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_nBulletsPerShot		= pKeyValuesData->GetInt( "BulletsPerShot", 0 );
	m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_flSpread				= pKeyValuesData->GetFloat( "Spread", 0.0f );
	m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_flPunchAngle			= pKeyValuesData->GetFloat( "PunchAngle", 0.0f );
	m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_flTimeFireDelay		= pKeyValuesData->GetFloat( "TimeFireDelay", 0.0f );
	m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_flTimeIdle			= pKeyValuesData->GetFloat( "TimeIdle", 0.0f );
	m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_flTimeIdleEmpty		= pKeyValuesData->GetFloat( "TimeIdleEmpty", pKeyValuesData->GetFloat( "TimeIdleEmpy", 0.0f ) );	// Stock scripts misspell it
	m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_flTimeReloadStart	= pKeyValuesData->GetFloat( "TimeReloadStart", 0.0f );
	m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_flTimeReload			= pKeyValuesData->GetFloat( "TimeReload", 0.0f );
	m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_bDrawCrosshair		= pKeyValuesData->GetInt( "DrawCrosshair", 1 ) > 0;
	m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_iAmmoPerShot			= pKeyValuesData->GetInt( "AmmoPerShot", 1 );
	m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_bUseRapidFireCrits	= ( pKeyValuesData->GetInt( "UseRapidFireCrits", 0 ) != 0 );

	m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_iProjectile = TF_PROJECTILE_NONE;
	const char *pszProjectileType = pKeyValuesData->GetString( "ProjectileType", "projectile_none" );

	for ( i=0;i<TF_NUM_PROJECTILES;i++ )
	{
		if ( FStrEq( pszProjectileType, g_szProjectileNames[i] ) )
		{
			m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_iProjectile = i;
			break;
		}
	}	 

	m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_flProjectileSpeed	= pKeyValuesData->GetFloat( "ProjectileSpeed", 0.0f );

	m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_flSmackDelay			= pKeyValuesData->GetFloat( "SmackDelay", 0.2f );
	m_WeaponData[TF_WEAPON_SECONDARY_MODE].m_flSmackDelay		= pKeyValuesData->GetFloat( "Secondary_SmackDelay", 0.2f );

	m_bDoInstantEjectBrass = ( pKeyValuesData->GetInt( "DoInstantEjectBrass", 1 ) != 0 );
	const char *pszBrassModel = pKeyValuesData->GetString( "BrassModel", nullptr );
	if ( pszBrassModel )
	{
		Q_strncpy( m_szBrassModel, pszBrassModel, sizeof( m_szBrassModel ) );
	}

	// Secondary fire mode.
	// Inherit from primary fire mode
	m_WeaponData[TF_WEAPON_SECONDARY_MODE].m_flDamage			= pKeyValuesData->GetFloat( "Secondary_Damage", m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_flDamage );
	m_WeaponData[TF_WEAPON_SECONDARY_MODE].m_flRange			= pKeyValuesData->GetFloat( "Secondary_Range", m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_flRange );
	m_WeaponData[TF_WEAPON_SECONDARY_MODE].m_nBulletsPerShot	= pKeyValuesData->GetInt( "Secondary_BulletsPerShot", m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_nBulletsPerShot );
	m_WeaponData[TF_WEAPON_SECONDARY_MODE].m_flSpread			= pKeyValuesData->GetFloat( "Secondary_Spread", m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_flSpread );
	m_WeaponData[TF_WEAPON_SECONDARY_MODE].m_flPunchAngle		= pKeyValuesData->GetFloat( "Secondary_PunchAngle", m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_flPunchAngle );
	m_WeaponData[TF_WEAPON_SECONDARY_MODE].m_flTimeFireDelay	= pKeyValuesData->GetFloat( "Secondary_TimeFireDelay", m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_flTimeFireDelay );
	m_WeaponData[TF_WEAPON_SECONDARY_MODE].m_flTimeIdle			= pKeyValuesData->GetFloat( "Secondary_TimeIdle", m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_flTimeIdle );
	m_WeaponData[TF_WEAPON_SECONDARY_MODE].m_flTimeIdleEmpty	= pKeyValuesData->GetFloat( "Secondary_TimeIdleEmpty", pKeyValuesData->GetFloat( "Secondary_TimeIdleEmpy", m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_flTimeIdleEmpty ) );
	m_WeaponData[TF_WEAPON_SECONDARY_MODE].m_flTimeReloadStart	= pKeyValuesData->GetFloat( "Secondary_TimeReloadStart", m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_flTimeReloadStart );
	m_WeaponData[TF_WEAPON_SECONDARY_MODE].m_flTimeReload		= pKeyValuesData->GetFloat( "Secondary_TimeReload", m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_flTimeReload );
	m_WeaponData[TF_WEAPON_SECONDARY_MODE].m_bDrawCrosshair		= pKeyValuesData->GetInt( "Secondary_DrawCrosshair", m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_bDrawCrosshair ) > 0;
	m_WeaponData[TF_WEAPON_SECONDARY_MODE].m_iAmmoPerShot		= pKeyValuesData->GetInt( "Secondary_AmmoPerShot", m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_iAmmoPerShot );
	m_WeaponData[TF_WEAPON_SECONDARY_MODE].m_bUseRapidFireCrits	= ( pKeyValuesData->GetInt( "Secondary_UseRapidFireCrits", 0 ) != 0 );

	m_WeaponData[TF_WEAPON_SECONDARY_MODE].m_iProjectile = m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_iProjectile;
	pszProjectileType = pKeyValuesData->GetString( "Secondary_ProjectileType", "projectile_none" );

	for ( i=0;i<TF_NUM_PROJECTILES;i++ )
	{
		if ( FStrEq( pszProjectileType, g_szProjectileNames[i] ) )
		{
			m_WeaponData[TF_WEAPON_SECONDARY_MODE].m_iProjectile = i;
			break;
		}
	}	

	const char *pszWeaponType = pKeyValuesData->GetString( "WeaponType" );

	if ( !Q_strcmp( pszWeaponType, "primary" ) )
	{
		m_iWeaponType = TF_WPN_TYPE_PRIMARY;
	}
	else if ( !Q_strcmp( pszWeaponType, "secondary" ) )
	{
		m_iWeaponType = TF_WPN_TYPE_SECONDARY;
	}
	else if ( !Q_strcmp( pszWeaponType, "melee" ) )
	{
		m_iWeaponType = TF_WPN_TYPE_MELEE;
	}
	else if ( !Q_strcmp( pszWeaponType, "grenade" ) )
	{
		m_iWeaponType = TF_WPN_TYPE_GRENADE;
	}
	else if ( !Q_strcmp( pszWeaponType, "building" ) )
	{
		m_iWeaponType = TF_WPN_TYPE_BUILDING;
	}
	else if ( !Q_strcmp( pszWeaponType, "pda" ) )
	{
		m_iWeaponType = TF_WPN_TYPE_PDA;
	}
	else if ( !Q_strcmp( pszWeaponType, "item1" ) )
	{
		m_iWeaponType = TF_WPN_TYPE_ITEM1;
	}
	else if ( !Q_strcmp( pszWeaponType, "item2" ) )
	{
		m_iWeaponType = TF_WPN_TYPE_ITEM2;
	}

	// Grenade data.
	m_bGrenade				= ( pKeyValuesData->GetInt( "Grenade", 0 ) != 0 );
	m_flDamageRadius		= pKeyValuesData->GetFloat( "DamageRadius", 0.0f );
	m_flShownDamage			= m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_flDamage;
	m_flRocketJumpDamage	= m_WeaponData[TF_WEAPON_PRIMARY_MODE].m_flDamage;
	m_flPrimerTime			= pKeyValuesData->GetFloat( "PrimerTime", 0.0f );
	m_bSuppressGrenTimer	= ( pKeyValuesData->GetInt( "PlayGrenTimer", 1 ) <= 0 );

	m_bLowerWeapon			= ( pKeyValuesData->GetInt( "LowerMainWeapon", 0 ) != 0 );
	m_bHasTeamSkins_Viewmodel	= ( pKeyValuesData->GetInt( "HasTeamSkins_Viewmodel", 0 ) != 0 );
	m_bHasTeamSkins_Worldmodel	= ( pKeyValuesData->GetInt( "HasTeamSkins_Worldmodel", 0 ) != 0 );

	// Model muzzleflash
	const char *pszMuzzleFlashModel = pKeyValuesData->GetString( "MuzzleFlashModel", nullptr );

	if ( pszMuzzleFlashModel )
	{
		Q_strncpy( m_szMuzzleFlashModel, pszMuzzleFlashModel, sizeof( m_szMuzzleFlashModel ) );
	}

	m_flMuzzleFlashModelDuration = pKeyValuesData->GetFloat( "MuzzleFlashModelDuration", 0.2 );

	const char *pszMuzzleFlashParticleEffect = pKeyValuesData->GetString( "MuzzleFlashParticleEffect", nullptr );

	if ( pszMuzzleFlashParticleEffect )
	{
		Q_strncpy( m_szMuzzleFlashParticleEffect, pszMuzzleFlashParticleEffect, sizeof( m_szMuzzleFlashParticleEffect ) );
	}

	// Tracer particle effect
	const char *pszTracerEffect = pKeyValuesData->GetString( "TracerEffect", nullptr );

	if ( pszTracerEffect )
	{
		Q_strncpy( m_szTracerEffect, pszTracerEffect, sizeof( m_szTracerEffect ) );
	}


	// Explosion effects (used for grenades)
	const char *pszSound = pKeyValuesData->GetString( "ExplosionSound", nullptr );
	if ( pszSound )
	{
		Q_strncpy( m_szExplosionSound, pszSound, sizeof( m_szExplosionSound ) );
	}

	const char *pszEffect = pKeyValuesData->GetString( "ExplosionEffect", nullptr );
	if ( pszEffect )
	{
		Q_strncpy( m_szExplosionEffect, pszEffect, sizeof( m_szExplosionEffect ) );
	}

	pszEffect = pKeyValuesData->GetString( "ExplosionPlayerEffect", nullptr );
	if ( pszEffect )
	{
		Q_strncpy( m_szExplosionPlayerEffect, pszEffect, sizeof( m_szExplosionPlayerEffect ) );
	}

	pszEffect = pKeyValuesData->GetString( "ExplosionWaterEffect", nullptr );
	if ( pszEffect )
	{
		Q_strncpy( m_szExplosionWaterEffect, pszEffect, sizeof( m_szExplosionWaterEffect ) );
	}

	m_bDontDrop = ( pKeyValuesData->GetInt( "DontDrop", 0 ) > 0 );

	// Parameters, including those of the weapon's own info class. The others have their defaults.
	CUtlVector< const SWeaponParam * > vecParams;
	GetParams( vecParams );
	for ( const SWeaponParam *pParam : vecParams )
	{
		KeyValues *pKey = pKeyValuesData->FindKey( pParam->m_pszKey );
		if ( !pKey )
			continue;

		const SWeaponParamField field = pParam->m_pfnField( *this );
		if ( field.m_pflValue )
		{
			*field.m_pflValue = pKey->GetFloat();
		}
		else
		{
			*field.m_pnValue = pKey->GetInt();
		}
	}
}
