//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================

#ifndef TF_WEAPON_THROWABLE_H
#define TF_WEAPON_THROWABLE_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_weapon_jar.h"
#include "tf_shareddefs.h"
#include "tf_weaponbase_gun.h"

#ifdef CLIENT_DLL
#define CTFThrowable C_TFThrowable
#define CTFThrowablePrimary C_TFThrowablePrimary
#define CTFThrowableSecondary C_TFThrowableSecondary
#define CTFThrowableMelee C_TFThrowableMelee
#define CTFThrowableUtility C_TFThrowableUtility
#define CTFProjectile_Throwable C_TFProjectile_Throwable
#define CTFProjectile_ThrowableRepel C_TFProjectile_ThrowableRepel
#define CTFProjectile_ThrowableBrick C_TFProjectile_ThrowableBrick
#define CTFProjectile_ThrowableBreadMonster C_TFProjectile_ThrowableBreadMonster
#define CTFProjectile_BreadMonster_Jarate C_TFProjectile_BreadMonster_Jarate

#endif

class CTFProjectile_Throwable;

// *************************************************************************************************************************
class CTFThrowable : public CTFJar, public ITFChargeUpWeapon
{
public:
	DECLARE_CLASS( CTFThrowable, CTFJar );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

	CTFThrowable();

	void		Precache() override;
	void		PrimaryAttack( void ) override;
	void		ItemPostFrame( void ) override;
	CBaseEntity *FireJar( CTFPlayer *pPlayer ) OVERRIDE;

	int			GetWeaponID( void ) const override				{ return TF_WEAPON_THROWABLE; }
	virtual const char*	GetEffectLabelText( void )				{ return "#TF_Throwable"; }
	virtual bool		ShowHudElement( void )					{ return true; }
	virtual const char*	 ModifyEventParticles( const char* token ) { return nullptr; }

	float		InternalGetEffectBarRechargeTime( void ) override;
	virtual float		GetDetonationTime( void );
	
	
	// ITFChargeUpWeapon
	bool CanCharge( void ) override;
	float GetChargeBeginTime( void ) override;
	float GetChargeMaxTime( void ) override;			// Same as Det time

#ifdef GAME_DLL
	//virtual bool		ShouldSpeakWhenFiring( void )				{ return false; }

	//virtual const AngularImpulse GetAngularImpulse( void ){ return AngularImpulse( 300, 0, 0 ); }
	//virtual Vector				 GetVelocityVector( const Vector &vecForward, const Vector &vecRight, const Vector &vecUp );

	void		TossJarThink( void ) override;
	virtual CTFProjectile_Throwable *FireProjectileInternal( void );

#endif

	CNetworkVar( float, m_flChargeBeginTime );
};

// *************************************************************************************************************************
class CTFThrowablePrimary : public CTFThrowable
{
public:
	DECLARE_CLASS( CTFThrowablePrimary, CTFThrowable );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();
};

class CTFThrowableSecondary : public CTFThrowable
{
public:
	DECLARE_CLASS( CTFThrowableSecondary, CTFThrowable );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();
};

class CTFThrowableMelee : public CTFThrowable
{
public:
	DECLARE_CLASS( CTFThrowableMelee, CTFThrowable );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();
};

class CTFThrowableUtility : public CTFThrowable
{
public:
	DECLARE_CLASS( CTFThrowableUtility, CTFThrowable );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();
};

// *************************************************************************************************************************
class CTFProjectile_Throwable : public CTFProjectile_Jar
{
public:
	DECLARE_CLASS( CTFProjectile_Throwable, CTFProjectile_Jar );
	DECLARE_NETWORKCLASS();

	int			GetWeaponID( void ) const override			{ return TF_WEAPON_GRENADE_THROWABLE; }
	virtual float		GetModelScale() const				{ return 1.0f; }
	int			GetCustomDamageType() const OVERRIDE{ return TF_DMG_CUSTOM_THROWABLE; }
	bool		IsDeflectable() OVERRIDE			{ return true; }
	virtual bool		ExplodesOnHit()						{ return true; }
	void		SetCustomPipebombModel() override			{ return; }
	float		GetShakeAmplitude() override					{ return 0.0; }
	virtual float		GetProjectileSpeed()				{ return 1000.0f; }
	virtual float		GetProjectileMaxSpeed()				{ return 2500.0f; }
	virtual const char *GetThrowSoundEffect() const			{ return nullptr; }

#ifdef GAME_DLL
	CTFProjectile_Throwable();

	void Spawn( void ) override
	{
		SetModelScale( GetModelScale() );
		BaseClass::Spawn();
	}
	virtual void InitThrowable( float flChargePercent ) { m_flChargePercent = flChargePercent; }

	int	GetProjectileType( void ) const OVERRIDE { return TF_PROJECTILE_THROWABLE; }

	void OnHit( CBaseEntity *pOther ) override;
	//virtual void Detonate();		// Timer based Explode
	virtual void Misfire()			{ }
	virtual void Explode();			// Explode Helper
	void Explode( trace_t *pTrace, int bitsDamageType ) OVERRIDE;

	virtual void ApplyBlastDamage( CTFPlayer *pThrower, Vector vecOrigin )												{ }
	virtual bool InitialExplodeEffects( CTFPlayer *pThrower, const trace_t *pTrace )									{ return false; }
	virtual void ExplodeEffectOnTarget( CTFPlayer *pThrower, CTFPlayer *pTarget, CBaseCombatCharacter *pBaseTarget )	{ }

	float		GetDamage() override							{ return 0.0f; }
	virtual float		GetDamageRadius() const				{ return 250.0f; }

	virtual const char *GetExplodeEffectParticle() const	{ return GetTeamNumber() == TF_TEAM_RED ? "" : ""; }
	virtual const char *GetExplodeEffectSound()	const		{ return ""; }

	virtual const AngularImpulse	 GetAngularImpulse( void )	{ return AngularImpulse( 300, 0, 0 ); }
	virtual Vector					 GetVelocityVector( const Vector &vecForward, const Vector &vecRight, const Vector &vecUp, float flCharge );

#endif	// GAME_DLL

#ifdef CLIENT_DLL
	const char*	GetTrailParticleName( void ) override		{ return GetTeamNumber() == TF_TEAM_RED ? "trail_basic_red" : "trail_basic_blue"; }
#endif

protected:

#ifdef GAME_DLL
	float m_flChargePercent;
	bool m_bHit;
#endif // GAME_DLL

private:

};

// *************************************************************************************************************************
class CTFProjectile_ThrowableRepel : public CTFProjectile_Throwable
{
public:
	DECLARE_CLASS( CTFProjectile_ThrowableRepel, CTFProjectile_Throwable );
	DECLARE_NETWORKCLASS();

	void		SetCustomPipebombModel() override			{ SetModel( "models/weapons/c_models/c_balloon_default.mdl" ); }
	virtual bool		ExplodesOnHit()						{ return true; }

#ifdef GAME_DLL
	void OnHit( CBaseEntity *pOther ) override;

	float		GetDamage() override							{ return RemapVal( m_flChargePercent, 0, 1, 20.0f, 50.0f ); }
	float		GetDamageRadius() const override				{ return 0.0f; }

	const char *GetExplodeEffectParticle() const override	{ return "Explosion_bubbles"; }
	const char *GetExplodeEffectSound()	const override		{ return ""; }

#endif	// GAME_DLL

};

// *************************************************************************************************************************
class CTFProjectile_ThrowableBrick : public CTFProjectile_Throwable
{
public:
	DECLARE_CLASS( CTFProjectile_ThrowableBrick, CTFProjectile_Throwable );
	DECLARE_NETWORKCLASS();

	void		SetCustomPipebombModel() override			{ SetModel( "models/weapons/c_models/c_bread/c_bread_plainloaf.mdl" ); }
	virtual bool		ExplodesOnHit()						{ return false; }

#ifdef GAME_DLL
	void OnHit( CBaseEntity *pOther ) override;

	float		GetDamage() override							{ return RemapVal( m_flChargePercent, 0, 1, 40.0f, 70.0f ); }
	float		GetDamageRadius() const override				{ return 0.0f; }

	const char *GetExplodeEffectParticle() const override	{ return ""; }
	const char *GetExplodeEffectSound()	const override		{ return ""; }

#endif	// GAME_DLL

};

// *************************************************************************************************************************
class CTFProjectile_ThrowableBreadMonster : public CTFProjectile_Throwable
{
public:
	DECLARE_CLASS( CTFProjectile_ThrowableBreadMonster, CTFProjectile_Throwable );
	DECLARE_NETWORKCLASS();

	void		SetCustomPipebombModel() override			{ SetModel( "models/weapons/c_models/c_breadmonster/c_breadmonster.mdl" ); }
	virtual bool		ExplodesOnHit()						{ return true; }

#ifdef GAME_DLL
	int			GetProjectileType( void ) const OVERRIDE { return TF_PROJECTILE_BREAD_MONSTER; }

	void OnHit( CBaseEntity *pOther ) override;
	void Detonate() override;		// Timer based 'Explode' Just Remove
	void Explode( trace_t *pTrace, int bitsDamageType ) override;

	float		GetDamage() override							{ return RemapVal( m_flChargePercent, 0, 1, 40.0f, 85.0f ); }
	float		GetDamageRadius() const override				{ return 0.0f; }

	const char *GetExplodeEffectParticle() const override	{ return "breadjar_impact"; }
	const char *GetThrowSoundEffect() const override			{ return "Weapon_bm_throwable.throw"; }
	const char *GetExplodeEffectSound()	const override		{ return "Weapon_bm_throwable.smash"; }
#endif	// GAME_DLL

};


// *************************************************************************************************************************
//class CTFProjectile_BreadMonster_Jarate : public CTFProjectile_Throwable
//{
//public:
//	DECLARE_CLASS( CTFProjectile_BreadMonster_Jarate, CTFProjectile_Throwable );
//	DECLARE_NETWORKCLASS();
//
//	virtual int			GetProjectileType( void )			{ return TF_PROJECTILE_BREAD_MONSTER; }
//	virtual void		SetCustomPipebombModel()			{ SetModel( "models/weapons/c_models/c_breadmonster/c_breadmonster.mdl" ); }
//	virtual bool		ExplodesOnHit()						{ return true; }
////
////#ifdef GAME_DLL
//	virtual void OnHit( CBaseEntity *pOther );
//	virtual void Detonate();		// Timer based 'Explode' Just Remove
//	virtual void Explode( trace_t *pTrace, int bitsDamageType );
////
//	virtual float		GetDamage()							{ return 0.0f; }
//	virtual float		GetDamageRadius() const				{ return 0.0f; }
//
//	virtual const char *GetExplodeEffectParticle() const	{ return "breadjar_impact"; }
//	virtual const char *GetThrowSoundEffect() const			{ return "Weapon_bm_throwable.throw"; }
//	virtual const char *GetExplodeEffectSound()	const		{ return "Weapon_bm_throwable.smash"; }
//#endif	// GAME_DLL

//};



#endif // TF_WEAPON_THROWABLE_H
