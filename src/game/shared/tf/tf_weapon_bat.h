//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================

#ifndef TF_WEAPON_BAT_H
#define TF_WEAPON_BAT_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_weaponbase_melee.h"
#include "tf_weaponbase_grenadeproj.h"
#include "tf_weapon_grenade_pipebomb.h"
#include "tf_shareddefs.h"
#include "tf_viewmodel.h"

#ifdef CLIENT_DLL
#define CTFBat C_TFBat
#define CTFBat_Wood C_TFBat_Wood
#define CTFBat_Fish C_TFBat_Fish
#define CTFStunBall C_TFStunBall
#define CTFBat_Giftwrap C_TFBat_Giftwrap
#define CTFBall_Ornament C_TFBall_Ornament
#define CTFBat_Fireball C_TFBat_Fireball
#define CTFBat_Snack C_TFBat_Snack
#define CTFProjectile_BatFireball C_TFProjectile_BatFireball
#endif


//=============================================================================
//
// Bat class.
//
class CTFStunBall;

class CTFBat : public CTFWeaponBaseMelee
{
public:
	DECLARE_CLASS( CTFBat, CTFWeaponBaseMelee );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

	CTFBat();

	int			GetWeaponID( void ) const override			{ return TF_WEAPON_BAT; }
	virtual bool		BatDeflects() { return false; }
	void		Smack( void ) override;
	virtual void		PlayDeflectionSound( bool bPlayer );

private:

	CTFBat( const CTFBat & ) {}
};


//=============================================================================
//
// CTFBat_Fish class.
//
class CTFBat_Fish : public CTFBat
{
public:
	DECLARE_CLASS( CTFBat_Fish, CTFBat );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

	int			GetWeaponID( void ) const override			{ return TF_WEAPON_BAT_FISH; }
};

//=============================================================================
//
// CTFBat_Wood class.
//
class CTFBat_Wood : public CTFBat
{
public:
	DECLARE_CLASS( CTFBat_Wood, CTFBat );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

	CTFBat_Wood();

	int			GetWeaponID( void ) const override			{ return TF_WEAPON_BAT_WOOD; }
	bool		BatDeflects() override { return false; }

	void		SecondaryAttack( void ) override;
	virtual void		SecondaryAttackAnim( CTFPlayer *pPlayer );
	bool		SendWeaponAnim( int iActivity ) override;

	virtual bool		CanLaunchBalls( void );
	virtual bool		CanPickUpBalls( void )				{ return true; }
	virtual bool		CanCreateBall( CTFPlayer* pPlayer );
	virtual void		LaunchBall( void );
	void				LaunchBallThink( void );

	float		InternalGetEffectBarRechargeTime( void ) override { return 10.f; }
	int			GetEffectBarAmmo( void ) override { return TF_AMMO_GRENADES1; }

#ifdef GAME_DLL
	virtual void		GetBallDynamics( Vector& vecLoc, QAngle& vecAngles, Vector& vecVelocity, AngularImpulse& angImpulse, CTFPlayer* pPlayer );
#endif

#ifdef CLIENT_DLL
	void		SetWeaponVisible( bool visible ) override;

	// Child removal:
	void		Drop( const Vector &vecVelocity ) override;
	void		WeaponReset( void ) override;
	void		UpdateOnRemove( void ) override;
	void		OnDataChanged( DataUpdateType_t updateType ) override;
	virtual void		AddBallChild( void );
	void				RemoveBallChild( void );
#endif

	virtual void		PickedUpBall( void );

	float				GetProgress( void ) { return GetEffectBarProgress(); }
	const char*			GetEffectLabelText( void ) { return "#TF_BALL"; }

	virtual const char *GetBallViewModelName( void ) const		{ return "models/weapons/v_models/v_baseball.mdl"; }

#ifdef GAME_DLL
	virtual CBaseEntity* CreateBall( void );
	void				InitBall( CTFStunBall *pBall, const Vector &vecVelocity, const AngularImpulse &angImpulse, CTFPlayer *pPlayer );
#endif

	int					m_iEnemyBallID;

#ifdef CLIENT_DLL
	EHANDLE				m_hStunBallVM; // View model ball.
#endif
};


//=============================================================================
//
// StunBall class.
//
class CTFStunBall : public CTFGrenadePipebombProjectile
{
public:
	DECLARE_CLASS( CTFStunBall, CTFGrenadePipebombProjectile );
	DECLARE_NETWORKCLASS();

#ifdef GAME_DLL
	CTFStunBall();

	static CTFStunBall* Create( const Vector &vecOrigin, const QAngle &vecAngles, CBaseEntity *pOwner );
	void		Precache( void ) override;
	void		Spawn( void ) override;
	void				SetInitialSpeed( float flSpd )		{ m_flInitialSpeed = flSpd; }

	int			GetWeaponID( void ) const override			{ return TF_WEAPON_GRENADE_STUNBALL; }
	bool		HasFlightTimeEffects( void ) const OVERRIDE	{ return true; }
	virtual const char *GetBallModelName( void ) const;
	virtual const char *GetBallViewModelName( void ) const;

	bool		IsAllowedToExplode( void ) OVERRIDE { return false; }
	void		Explode( trace_t *pTrace, int bitsDamageType ) override;
	virtual void		ApplyBallImpactEffectOnVictim( CBaseEntity *pOther );
	void		PipebombTouch( CBaseEntity *pOther ) override;
	void		VPhysicsCollision( int index, gamevcollisionevent_t *pEvent ) override;
	
	float		GetDamage( void ) override;
	int			GetDamageType( void ) override				{ return DMG_CLUB; }
	virtual Vector		GetDamageForce( void );

	float		GetShakeAmplitude( void ) override			{ return 0.0; }
	float		GetShakeRadius( void ) override				{ return 0.0; }
	void				RemoveBallTrail( void );
	
	bool		IsDestroyable( bool bOrbAttack = false ) OVERRIDE { return ( !bOrbAttack ? false : true ); }
	virtual bool		ShouldBallTouch( CBaseEntity *pOther );
	virtual bool		HasBallTrail( void ) const			{ return true; }

	int					m_iOriginalOwnerID;

private:
	float				m_flInitialSpeed;

	float				m_flBallTrailLife;
	EHANDLE				m_pBallTrail;
#else
	const char *GetTrailParticleName( void ) override;
	void	CreateTrailParticles( void ) override;

#endif

};


//=============================================================================
//
// Winter Holiday 2011 wrapping paper tube and glass ornament ball
//
class CTFBat_Giftwrap : public CTFBat_Wood
{
public:
	DECLARE_CLASS( CTFBat_Giftwrap, CTFBat_Wood );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

	void		Spawn( void ) override;

	int			GetWeaponID( void ) const override				{ return TF_WEAPON_BAT_GIFTWRAP; }

	virtual const char *GetEffectLabelText( void )				{ return "#TF_BALL"; }
	const char *GetBallViewModelName( void ) const override		{ return "models/weapons/c_models/c_xms_festive_ornament.mdl"; }

#ifdef GAME_DLL
	CBaseEntity* CreateBall( void ) override;
#endif
};


//=============================================================================
//
// Winter Holiday 2011 wrapping paper tube and glass ornament ball
//
class CTFBall_Ornament : public CTFStunBall
{
public:
	DECLARE_CLASS( CTFBall_Ornament, CTFStunBall );
	DECLARE_NETWORKCLASS();

#ifdef GAME_DLL
	static CTFBall_Ornament* Create( const Vector &vecOrigin, const QAngle &vecAngles, CBaseEntity *pOwner );

	void		Precache( void ) override;

	int			GetWeaponID( void ) const override			{ return TF_WEAPON_GRENADE_ORNAMENT_BALL; }
	const char *GetBallModelName( void ) const override;
	const char *GetBallViewModelName( void ) const override;
	float		GetDamage( void ) OVERRIDE;

	bool		IsAllowedToExplode( void ) OVERRIDE { return true; }
	void		Explode( trace_t *pTrace, int bitsDamageType ) OVERRIDE;

	void		PipebombTouch( CBaseEntity *pOther ) OVERRIDE;
	void		VPhysicsCollision( int index, gamevcollisionevent_t *pEvent ) OVERRIDE;
	void				VPhysicsCollisionThink( void );

	void		ApplyBallImpactEffectOnVictim( CBaseEntity *pOther ) override;

protected:
		Vector		m_vCollisionVelocity;
#endif
};



//=============================================================================
//
// Sun-on-a-Stick. Its alternate fire launches a fireball.
//
class CTFBat_Fireball : public CTFBat_Wood
{
public:
	DECLARE_CLASS( CTFBat_Fireball, CTFBat_Wood );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();

	void		Precache( void ) override;
	bool		CanLaunchBalls( void ) override				{ return true; }
	bool		CanPickUpBalls( void ) override				{ return false; }
	void		SecondaryAttackAnim( CTFPlayer *pPlayer ) override;
	bool		SendWeaponAnim( int iActivity ) override;
	float		InternalGetEffectBarRechargeTime( void ) override { return 15.f; }
	virtual const char	*GetEffectLabelText( void )			{ return "#TF_Fireball"; }

#ifdef GAME_DLL
	CBaseEntity	*CreateBall( void ) override;
#else
	void		AddBallChild( void ) override {}
#endif
};


//=============================================================================
//
// Candy Cane. Its alternate fire launches a snack that heals whoever it hits.
//
class CTFBat_Snack : public CTFBat_Wood
{
public:
	DECLARE_CLASS( CTFBat_Snack, CTFBat_Wood );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();

	void		Precache( void ) override;
	bool		CanLaunchBalls( void ) override				{ return true; }
	bool		CanPickUpBalls( void ) override				{ return false; }
	void		SecondaryAttackAnim( CTFPlayer *pPlayer ) override;
	bool		SendWeaponAnim( int iActivity ) override;
	virtual const char	*GetEffectLabelText( void )			{ return "#TF_Snack"; }

#ifdef GAME_DLL
	CBaseEntity	*CreateBall( void ) override;

	EHANDLE				m_hThrownSnack;
#else
	void		AddBallChild( void ) override {}
#endif
};


//=============================================================================
//
// Fireball class.
//
class CTFProjectile_BatFireball : public CTFStunBall
{
public:
	DECLARE_CLASS( CTFProjectile_BatFireball, CTFStunBall );
	DECLARE_NETWORKCLASS();

#ifdef GAME_DLL
	void		Precache( void ) override;
	void		Spawn( void ) override;

	bool		HasFlightTimeEffects( void ) const OVERRIDE	{ return false; }
	bool		HasBallTrail( void ) const override			{ return false; }
	float		GetDamage( void ) override;
	int			GetDamageType( void ) override				{ return DMG_BURN; }
	void		PipebombTouch( CBaseEntity *pOther ) override;
	void		VPhysicsCollision( int index, gamevcollisionevent_t *pEvent ) override;
	void		ApplyBallImpactEffectOnVictim( CBaseEntity *pOther ) override;

private:
	void				CollisionThink( void );
	void				BurnOut( void );

	EHANDLE				m_hCollided;
#else
	const char	*GetTrailParticleName( void ) override;
	void		CreateTrailParticles( void ) override;
#endif
};


#endif // TF_WEAPON_BAT_H
