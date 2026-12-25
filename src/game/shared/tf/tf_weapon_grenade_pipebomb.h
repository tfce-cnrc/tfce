//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: TF Pipebomb Grenade.
//
//=============================================================================//
#ifndef TF_WEAPON_GRENADE_PIPEBOMB_H
#define TF_WEAPON_GRENADE_PIPEBOMB_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_weaponbase_grenadeproj.h"

// Client specific.
#ifdef CLIENT_DLL
#define CTFGrenadePipebombProjectile C_TFGrenadePipebombProjectile
#endif

constexpr float TF_WEAPON_GRENADE_ROLLER_DMG_REDUCTION		= 0.4f;		// Grenades that aren't direct hits explode for 40% damage
constexpr float TF_WEAPON_GRENADE_ROLLER_DIRECT_HIT_MULT	= ( 0.6f / TF_WEAPON_GRENADE_ROLLER_DMG_REDUCTION );	// 60% damage to the opponent a roller explodes on

//-----------------------------------------------------------------------------
// Grenade Launcher mode (for pipebombs).
//-----------------------------------------------------------------------------
enum
{
	TF_GL_MODE_REGULAR = 0,
	TF_GL_MODE_REMOTE_DETONATE,
	TF_GL_MODE_REMOTE_DETONATE_PRACTICE,
	TF_GL_MODE_CANNONBALL,

	//
	// ADD NEW ITEMS HERE TO AVOID BREAKING DEMOS
	//
};

//=============================================================================
//
// TF Pipebomb Grenade
//
class CTFGrenadePipebombProjectile : public CTFWeaponBaseGrenadeProj
{
public:

	DECLARE_CLASS( CTFGrenadePipebombProjectile, CTFWeaponBaseGrenadeProj );
	DECLARE_NETWORKCLASS();

	CTFGrenadePipebombProjectile();
	~CTFGrenadePipebombProjectile();

	// Unique identifier.
	int			GetWeaponID( void ) const OVERRIDE;

	int GetType( void ) const { return m_iType; } 
	int			GetDamageType() override;
	bool				HasStickyEffects() const { return m_iType == TF_GL_MODE_REMOTE_DETONATE || m_iType == TF_GL_MODE_REMOTE_DETONATE_PRACTICE; }
	// Grenades that explode on their first contact with a surface never become rollers
	bool				IsRoller() const { return m_iType == TF_GL_MODE_REGULAR && m_bTouched && !m_bExplodingOnWorld; }

	void				SetChargeTime( float flChargeTime )				{ m_flChargeTime = flChargeTime; }

	CNetworkVar( bool, m_bTouched );
	CNetworkVar( int, m_iType ); // TF_GL_MODE_REGULAR or TF_GL_MODE_REMOTE_DETONATE
	float		m_flCreationTime;
	float		m_flChargeTime;
	bool		m_bPulsed;
	float		m_flFullDamage;
	bool		m_bExplodingOnWorld;	// Touched a surface, and explodes at full damage on the next think

	void SetFullDamage( float flFullDamage ) { m_flFullDamage = flFullDamage; }

	CNetworkVar( bool, m_bDefensiveBomb );

	void	UpdateOnRemove( void ) override;

	virtual void	SetCustomPipebombModel() {}

	virtual float	GetLiveTime( void );
	bool			RequiresSurfaceToArm( void );
	bool			IsArmed( void );
	float	GetDamageRadius() OVERRIDE;

	void			SetDetonateOnPulse( bool bDet ) { m_bDetonateOnPulse = bDet; }

#ifdef CLIENT_DLL

	void OnDataChanged( DataUpdateType_t updateType ) override;
	virtual const char *GetTrailParticleName( void );
	int DrawModel( int flags ) override;
	void	Simulate( void ) override;
	virtual void	CreateTrailParticles( void );

	void			SetHighlight( bool bHighlight ) { if ( m_bPulsed ) m_bHighlight = bHighlight; }
	bool			IsHighlighted( void ) { return m_bHighlight; }

	int		m_iCachedDeflect;
	CNewParticleEffect	*pEffectTrail;
	CNewParticleEffect	*pEffectCrit;
	bool		m_bHighlight;
	bool		m_bDetonateOnPulse;

	CGlowObject			*m_pGlowEffect;

#else

	DECLARE_DATADESC();

	// Creation.
	static CTFGrenadePipebombProjectile *Create( const Vector &position, const QAngle &angles, const Vector &velocity, 
		                                         const AngularImpulse &angVelocity, CBaseCombatCharacter *pOwner, const CTFWeaponInfo &weaponInfo, int iPipeBombType, float flMultDmg );

	static const char* GetPipebombClass( int iPipeBombType );

	// Overrides.
	void	Spawn() override;
	void	Precache() override;
	
	void	BounceSound( void ) override;
	void	Detonate() override;
	virtual void	Fizzle();
	virtual bool	DetonateStickies( void );
	bool			CanTakeDamage() const { return m_bCanTakeDamage; }
	void			SetCanTakeDamage( bool bCanTakeDamage ) { m_bCanTakeDamage = bCanTakeDamage; }

	virtual void	SetPipebombMode( int iPipebombMode = TF_GL_MODE_REGULAR );
	void			SetProjectileSize( void );	// Sets the bounds that touch players, which SetModel() resets
	bool			IsFizzle() { return m_bFizzle; }

	virtual void	PipebombTouch( CBaseEntity *pOther );
	virtual void	StickybombTouch( CBaseEntity *pOther );
	void	VPhysicsCollision( int index, gamevcollisionevent_t *pEvent ) override;

	int		OnTakeDamage( const CTakeDamageInfo &info ) OVERRIDE;
	void	IncrementDeflected( void ) override;
	void	DetonateThink( void ) override;
	virtual void	PreArmThink( void );
	virtual void	ArmThink( void );

	void			CreatePipebombGibs( void );

	bool	IsDeflectable( void ) OVERRIDE { return true; }
	void	Deflected( CBaseEntity *pDeflectedBy, Vector& vecDir ) override;

	// Does what this does on hit depend on how long it has been flying? Reflecting it starts that time over.
	virtual bool	HasFlightTimeEffects( void ) const { return false; }

	int		GetDamageCustom() override;
	float			GetTouchedTime()	{ return m_flTouchedTime; }
	bool			IsTouched()			{ return m_bTouched; }

	int		UpdateTransmitState() OVERRIDE;
	int		ShouldTransmit( const CCheckTransmitInfo *pInfo ) OVERRIDE;
public:

	bool		m_bFizzle;
	bool		m_bWallShatter;
private:
	
	float		m_flMinSleepTime;
	float		m_flDeflectedTime;
	bool		m_bSendPlayerDestroyedEvent;
	bool		m_bDetonateOnPulse;
	bool		m_bCanTakeDamage;
	float		m_flTouchedTime;
	float		GetDamageScaleOnWorldContact();

	CUtlVector < CHandle <CTFPlayer> > m_CritMedics;
	CUtlVector < CHandle <CBaseEntity> > m_penetratedEntities;
#endif
};

#endif // TF_WEAPON_GRENADE_PIPEBOMB_H
