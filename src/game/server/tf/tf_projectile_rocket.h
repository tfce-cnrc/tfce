//========= Copyright Valve Corporation, All rights reserved. ============//
//
// TF Rocket Projectile
//
//=============================================================================
#ifndef TF_PROJECTILE_ROCKET_H
#define TF_PROJECTILE_ROCKET_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_weaponbase_rocket.h"
#include "iscorer.h"


//=============================================================================
//
// Generic rocket.
//
class CTFProjectile_Rocket : public CTFBaseRocket, public IScorer
{
public:

	DECLARE_CLASS( CTFProjectile_Rocket, CTFBaseRocket );
	DECLARE_NETWORKCLASS();

	// Creation.
	static CTFProjectile_Rocket *Create( CBaseEntity *pLauncher, const Vector &vecOrigin, const QAngle &vecAngles, CBaseEntity *pOwner = nullptr, CBaseEntity *pScorer = nullptr );	
	void Spawn() override;
	void Precache() override;
	void RocketTouch( CBaseEntity *pOther ) OVERRIDE;

	// IScorer interface
	CBasePlayer *GetScorer( void ) override;
	CBasePlayer *GetAssistant( void ) override { return nullptr; }

	void	SetScorer( CBaseEntity *pScorer );

	void	SetCritical( bool bCritical ) { m_bCritical = bCritical; }
	bool	IsCritical() { return m_bCritical; }
	int		GetDamageType() override;
	int		GetDamageCustom() override;
	bool	IsDeflectable() override { return true; }
	void	Deflected( CBaseEntity *pDeflectedBy, Vector &vecDir ) override;

	void SetDirectHit( bool bDirectHit ){ m_bDirectHit = bDirectHit; }
	int		GetWeaponID( void ) const override { return ( m_bDirectHit ? TF_WEAPON_ROCKETLAUNCHER_DIRECTHIT : TF_WEAPON_ROCKETLAUNCHER ); }

	void SetEyeBallRocket( bool state ){ m_bEyeBallRocket = state; }
	void SetSpell( bool bSpell ) { m_bSpell = bSpell; }

private:
	CBaseHandle m_Scorer;
	CNetworkVar( bool,	m_bCritical );
	bool m_bDirectHit;
	bool m_bEyeBallRocket;
	bool m_bSpell;
};

#endif	//TF_PROJECTILE_ROCKET_H
