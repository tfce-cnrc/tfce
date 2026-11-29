//========= Copyright Valve Corporation, All rights reserved. ============//
//
// TF Nail Projectile
//
//=============================================================================
#ifndef TF_PROJECTILE_NAIL_H
#define TF_PROJECTILE_NAIL_H
#ifdef _WIN32
#pragma once
#endif

#include "cbase.h"
#include "tf_projectile_base.h"
#include "tf_weaponbase_gun.h"

//-----------------------------------------------------------------------------
// Purpose: Identical to a nail except for model used
//-----------------------------------------------------------------------------
class CTFProjectile_Syringe : public CTFBaseProjectile
{
	DECLARE_CLASS( CTFProjectile_Syringe, CTFBaseProjectile );

public:
	// Creation.
	static CTFBaseProjectile *Create( const Vector &vecOrigin, const QAngle &vecAngles, CTFWeaponBaseGun *pLauncher = nullptr, CBaseEntity *pOwner = nullptr, CBaseEntity *pScorer = nullptr, bool bCritical = false );	

	unsigned int PhysicsSolidMaskForEntity( void ) const override;
	const char *GetProjectileModelName( void ) override	{ return "models/weapons/w_models/w_syringe_proj.mdl"; }
	float GetGravity( void ) override;

#ifdef GAME_DLL
	CTFProjectile_Syringe();

	void PhysicsSimulate( void ) OVERRIDE;

private:
	int m_nMovementTicks;
	float m_flSpeedScale;
#endif
};


#endif	//TF_PROJECTILE_NAIL_H
