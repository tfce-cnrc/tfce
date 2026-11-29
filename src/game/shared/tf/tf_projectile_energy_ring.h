//========= Copyright Valve Corporation, All rights reserved. ============//
//
// TF Energy Ring Projectile
//
//=============================================================================
#ifndef TF_PROJECTILE_ENERGY_RING_H
#define TF_PROJECTILE_ENERGY_RING_H
#ifdef _WIN32
#pragma once
#endif

#ifdef CLIENT_DLL
#include "c_tf_player.h"
#else
#include "tf_player.h"
#endif

#include "tf_projectile_base.h"
#include "tf_weapon_flamethrower.h"

#ifdef CLIENT_DLL
#define CTFProjectile_EnergyRing C_TFProjectile_EnergyRing
#endif

constexpr float BISON_PROJECTILE_SPEED		= 1200.f;
constexpr float BISON_HIT_HALF_WIDTH		= 4.f;	// Bison projectiles hit players this far to either side...
constexpr float BISON_HIT_HALF_HEIGHT		= 4.f;	// ...and this far above and below
constexpr float POMSON_PROJECTILE_SPEED		= 1800.f;
constexpr float POMSON_PROJECTILE_LENGTH	= 200.f;	// Pomson projectiles hit anything crossing this far behind their head

class CTFProjectile_EnergyRing : public CTFBaseProjectile
{
public:

	DECLARE_CLASS( CTFProjectile_EnergyRing, CTFBaseProjectile );
	DECLARE_NETWORKCLASS();

	CTFProjectile_EnergyRing();

	const char* GetProjectileModelName( void ) override;
	float GetGravity( void ) override;

	// Creation.
	static CTFProjectile_EnergyRing *Create( CTFWeaponBaseGun *pLauncher, const Vector& vecOrigin, const QAngle& vecAngles, float fSpeed, float fGravity, CBaseEntity *pOwner = nullptr, CBaseEntity *pScorer = nullptr, Vector vColor1=vec3_origin, Vector vColor2=vec3_origin, bool bCritical=false );	
	void	Spawn() override;
	void	Precache() override;
	int		GetWeaponID( void ) const override			{ return ShouldPenetrate() ? TF_WEAPON_RAYGUN : TF_WEAPON_DRG_POMSON; }

#ifdef GAME_DLL
	void	ProjectileTouch( CBaseEntity *pOther ) OVERRIDE;
	void	ResolveFlyCollisionCustom( trace_t &trace, Vector &vecVelocity ) OVERRIDE;
#else
	void	OnDataChanged( DataUpdateType_t updateType ) OVERRIDE;
#endif

	virtual bool	CanHeadshot() { return false; }

	virtual void	ImpactTeamPlayer( CTFPlayer *pOther ) {}

	virtual float	GetDamage();
	virtual int		GetDamageCustom() { return TF_DMG_CUSTOM_PLASMA; }

	bool	IsDeflectable() override { return false; }

	void			SetColor( int idx, Vector vColor ) { if ( idx==1 ) m_vColor1=vColor; else m_vColor2=vColor; }

	float			GetInitialVelocity( void );

private:
#ifdef GAME_DLL
	void			HitCombatEntity( CBaseEntity *pOther, const Vector &vecHitPos );
	void			TailThink( void );
	void			WideHitThink( void );

	Vector			m_vecLaunchOrigin;
#endif

	bool			ShouldPenetrate() const;
	const char*		GetTrailParticleName() const;

	Vector			m_vColor1;
	Vector			m_vColor2;

	Vector			m_vecPrevPos;

#ifdef GAME_DLL
	float m_flLastHitTime;
	void PlayImpactEffects( const Vector& vecPos, bool bHitFlesh );
#endif

protected:
	float			m_flInitTime;
};

#endif	//TF_PROJECTILE_ENERGY_RING_H
