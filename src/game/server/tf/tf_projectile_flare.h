//========= Copyright Valve Corporation, All rights reserved. ============//
//
// TF Flare Projectile
//
//=============================================================================
#ifndef TF_PROJECTILE_FLARE_H
#define TF_PROJECTILE_FLARE_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_weaponbase_rocket.h"
#include "iscorer.h"

// Base force scaler
constexpr float TF_FLARE_PELLET_FORCE = 20.0f;

// The farther the pellet flies, the more force it does up to a max of 4X at 1 second
constexpr float TF_FLARE_PELLET_FORCE_DISTANCE_SCALE = 3.75f;

// We need this to get the player off the ground
constexpr int TF_FLARE_PELLET_FORCE_UPWARD = 275;

// We need this to get the heavy off the ground
constexpr int TF_FLARE_PELLET_FORCE_UPWARD_HEAVY = 525;


class CTFProjectile_Flare : public CTFBaseRocket, public IScorer
{
public:

	DECLARE_CLASS( CTFProjectile_Flare, CTFBaseRocket );
	DECLARE_NETWORKCLASS();
	DECLARE_DATADESC();

	CTFProjectile_Flare();
	~CTFProjectile_Flare();

	// Creation.
	static CTFProjectile_Flare *Create( CBaseEntity *pLauncher, const Vector &vecOrigin, const QAngle &vecAngles, CBaseEntity *pOwner = nullptr, CBaseEntity *pScorer = nullptr );	
	void	Spawn() override;
	void	Precache() override;
	int		GetWeaponID( void ) const override			{ return TF_WEAPON_FLAREGUN; }

	void	Explode( trace_t *pTrace, CBaseEntity *pOther ) override;
	void			Explode_Air( trace_t *pTrace, int bitsDamageType, bool bSelfOnly = false );
	void			Detonate( bool bSelfOnly = false );
	void			DestroyStickybombs( const Vector &vecOrigin, float flRadius, CBaseEntity *pAttacker );
	float	GetRadius( void ) override;
	void			SendDeathNotice( void );

	float			GetTimeAlive( void ) const { return gpGlobals->curtime - m_flCreationTime; }
	bool			IsFromTaunt( void ) const { return m_bIsFromTaunt; }
	bool			IsSpent( void ) const { return m_bSpent; }

	void			ImpactThink( void );

	// Implement this if you use MOVETYPE_CUSTOM
	void	PerformCustomPhysics( Vector *pNewPosition, Vector *pNewVelocity, QAngle *pNewAngles, QAngle *pNewAngVelocity ) override;

	// IScorer interface
	CBasePlayer *GetScorer( void ) override;
	CBasePlayer *GetAssistant( void ) override { return nullptr; }

	void	SetScorer( CBaseEntity *pScorer );

	void	SetCritical( bool bCritical ) { m_bCritical = bCritical; }
	int		GetDamageType() override;

	bool	IsDeflectable() override { return true; }
	void	Deflected( CBaseEntity *pDeflectedBy, Vector &vecDir ) override;
	bool	IsDestroyable( bool bOrbAttack = false ) OVERRIDE { return ( !bOrbAttack ? false : true ); }

	float GetProjectileSpeed( void ) const;
	float GetHeatSeekPower( void ) const;

private:

	CBaseHandle m_Scorer;

	bool		m_bIsFromTaunt;
	float		m_flCreationTime;
	float		m_flImpactTime;
	Vector		m_vecImpactNormal;

	CNetworkVar( bool, m_bCritical );

	bool		m_bImpact;
	bool		m_bSpent;		// Already hit a player and bounced off, so it's only decorative now

	float		m_flNextSeekUpdate;
};

#endif	//TF_PROJECTILE_FLARE_H
