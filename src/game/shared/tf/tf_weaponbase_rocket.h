//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: TF Base Rockets.
//
//=============================================================================//
#ifndef TF_WEAPONBASE_ROCKET_H
#define TF_WEAPONBASE_ROCKET_H
#ifdef _WIN32
#pragma once
#endif

#include "cbase.h"
#include "tf_shareddefs.h"
#include "baseprojectile.h"

// Server specific.
#ifdef GAME_DLL
#include "smoke_trail.h"
#endif

#ifdef CLIENT_DLL
#define CTFBaseRocket C_TFBaseRocket
#endif

class CTFPlayer;

constexpr auto TF_ROCKET_RADIUS_FOR_RJS	= (110.0f * 1.1f);	// radius * TF scale up factor (121) - Used when applying damage to attacker.
constexpr auto TF_ROCKET_RADIUS			= (146);			// Radius used when applying damage to others
constexpr auto TF_ROCKETLAUNCHER_RADIUS	= (160);			// Same, for rockets fired by rocket launchers
constexpr auto TF_ROCKET_SPEED			= 1100.0f;
constexpr auto TF_ROCKETLAUNCHER_DIRECT_HIT_MULT	= ( 1.2f );	// 1.2 damage to the opponent a launcher's rocket hits directly, per 1 base damage
constexpr auto TF_ROCKETLAUNCHER_JUMP_FORCE_MULT	= TF_ROCKETLAUNCHER_DIRECT_HIT_MULT;	// Keeps rocket jumps as strong
constexpr auto TF_FLARE_DET_RADIUS			= (110);			// Special version of the flare that can be detonated by the player
constexpr auto TF_FLARE_RADIUS_FOR_FJS		= (100.0f);
constexpr auto TF_ROCKET_DESTROYABLE_TIMER	= (0.25);


//=============================================================================
//
// TF Base Rocket.
//
class CTFBaseRocket : public CBaseProjectile
{

//=============================================================================
//
// Shared (client/server).
//
public:

	DECLARE_CLASS( CTFBaseRocket, CBaseProjectile );
	DECLARE_NETWORKCLASS();

			CTFBaseRocket();
			~CTFBaseRocket();

	void	Precache( void ) override;
	void	Spawn( void ) override;

	virtual int		GetWeaponID( void ) const { return TF_WEAPON_ROCKETLAUNCHER; }
	virtual int		GetCustomDamageType() const { return TF_DMG_CUSTOM_NONE; }
	virtual void	IncrementDeflected( void ) { m_iDeflected++; }
	void			ResetDeflected( void ) { m_iDeflected = 0; }
	int				GetDeflected( void ) { return m_iDeflected; }

protected:

	// Networked.
	CNetworkVector( m_vInitialVelocity );
	CNetworkVar( int, m_iDeflected );

//=============================================================================
//
// Client specific.
//
#ifdef CLIENT_DLL

public:

	int		DrawModel( int flags ) override;
	void	PostDataUpdate( DataUpdateType_t type ) override;
	void	OnDataChanged(DataUpdateType_t updateType) override;
	virtual void	CreateTrails( void ) { }
	CBaseEntity		*GetLauncher( void ) { return m_hLauncher; }

protected:

	float	 m_flSpawnTime;
	int		m_iCachedDeflect;
	CNetworkHandle( CBaseEntity, m_hLauncher );

//=============================================================================
//
// Server specific.
//
#else

public:

	DECLARE_DATADESC();

	static CTFBaseRocket *Create( CBaseEntity *pLauncher, const char *szClassname, const Vector &vecOrigin, const QAngle &vecAngles, CBaseEntity *pOwner = nullptr );	

	virtual void	RocketTouch( CBaseEntity *pOther );
	virtual void	Explode( trace_t *pTrace, CBaseEntity *pOther );
	Vector			GetSplashLoSOrigin( const trace_t *pTrace ) const;
	void			CheckForStunOnImpact( CTFPlayer* pTarget );
	int				GetStunLevel( void );

	virtual bool	ShouldNotDetonate( void );
	void	Destroy( bool bBlinkOut = true, bool bBreakRocket = false ) OVERRIDE;

	float	GetDamage() override { return m_flDamage; }
	virtual int		GetDamageType() { return g_aWeaponDamageTypes[ GetWeaponID() ]; }
	virtual int		GetDamageCustom() { return TF_DMG_CUSTOM_NONE; }
	void	SetDamage(float flDamage) override { m_flDamage = flDamage; }
	virtual float	GetRadius();

	virtual void	SetDamageForceScale( float flScale ) {  m_flDamageForceScale = flScale; }
	virtual float	GetDamageForceScale() { return m_flDamageForceScale; }

	unsigned int	PhysicsSolidMaskForEntity( void ) const override;

	void			SetupInitialTransmittedGrenadeVelocity( const Vector &velocity )	{ m_vInitialVelocity = velocity; }

	CBaseEntity		*GetEnemy( void ) override			{ return m_hEnemy; }

	void			SetHomingTarget( CBaseEntity *pHomingTarget );

	void	SetLauncher( CBaseEntity *pLauncher ) OVERRIDE { m_hLauncher = pLauncher; BaseClass::SetLauncher( pLauncher ); }
	CBaseEntity		*GetLauncher( void ) { return m_hLauncher; }

	bool	IsDestroyable( bool bOrbAttack = false ) OVERRIDE { return ( !bOrbAttack ? ( gpGlobals->curtime > m_flDestroyableTime ) : true ); }

	CBaseEntity		*GetOwnerPlayer( void ) const;

	// Whether a player's rocket launcher fired this rocket, as opposed to a sentry gun, energy weapon, etc.
	bool			IsFromRocketLauncher( void );

	// Whether this rocket has a launcher rocket's blast radius, direct hit bonus and jump force
	virtual bool	HasRocketLauncherBlast( void )		{ return IsFromRocketLauncher(); }

	// Distance covered at launch speed in the time since launch (or the last deflection). Falloff time is thus
	// inversely proportional to speed, and rockets of any speed fall off over the same distance.
	float			GetFalloffDistance( void ) const;
	void			ResetLaunchTime( void )				{ m_flLaunchTime = gpGlobals->curtime; }

protected:

	// Not networked.
	float					m_flDamage;
	float					m_flLaunchTime;

	CNetworkHandle( CBaseEntity, m_hLauncher );

	float					m_flDestroyableTime;
	bool					m_bCritical;
	bool					m_bStunOnImpact;

	float					m_flDamageForceScale;

	CHandle<CBaseEntity>	m_hEnemy;

#endif
};


#endif // TF_WEAPONBASE_ROCKET_H
