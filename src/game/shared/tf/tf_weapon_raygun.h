//========= Copyright Valve Corporation, All rights reserved. ============//
//
//
//=============================================================================
#ifndef TF_WEAPON_RAYGUN_H
#define TF_WEAPON_RAYGUN_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_weaponbase_gun.h"
#include "tf_weapon_shotgun.h"
#include "tf_weapon_rocketlauncher.h"

// Client specific.
#ifdef CLIENT_DLL
#define CTFRaygun C_TFRaygun
#define CTFDRGPomson C_TFDRGPomson
#endif

class CTFRaygun : public CTFRocketLauncher
{
public:
	DECLARE_CLASS( CTFRaygun, CTFRocketLauncher );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

	CTFRaygun();

	void		Precache() override;

	int			GetWeaponID( void ) const override			{ return TF_WEAPON_RAYGUN; }
	float		GetProjectileSpeed( void ) override;
	float		GetProjectileGravity( void ) override;
	bool		IsViewModelFlipped( void ) override;

	const char*			GetEffectLabelText( void )			{ return "#TF_BISON"; }
	float				GetProgress( void );

	bool		Holster( CBaseCombatWeapon *pSwitchingTo ) override;
	bool		Deploy( void ) override;
	void		ItemPostFrame( void ) override;

	void		PrimaryAttack( void ) override;
	void		ModifyProjectile( CBaseEntity* pProj ) override;

	const char*	GetMuzzleFlashParticleEffect( void ) override;

	virtual float		GetDamage( void ) { return 20.f; }

	bool		IsEnergyWeapon( void ) const override { return true; }
	float		Energy_GetShotCost( void ) const override
	{
		int iNoDrain = 0;
		CALL_ATTRIB_HOOK_INT( iNoDrain, energy_weapon_no_drain );
		if ( iNoDrain > 0 )
		{
			return 0.0f;
		}

		return 5.f; 
	}
	float		Energy_GetRechargeCost( void ) const override { return 5.f; }

#ifdef CLIENT_DLL
	void		DispatchMuzzleFlash( const char* effectName, C_BaseEntity* pAttachEnt ) override;
	void				ClientEffectsThink( void );
	bool		ShouldPlayClientReloadSound() override { return true; }
	virtual const char *GetIdleParticleEffect( void ) { return "drg_bison_idle"; }
#endif

	bool				UseNewProjectileCode() const { return m_bUseNewProjectileCode; }

private:

	float				m_flIrradiateTime;
	bool				m_bEffectsThinking;

	CNetworkVar( bool, m_bUseNewProjectileCode );
};


//---------------------------------------------------------
class CTFDRGPomson : public CTFRaygun
{
public:
	DECLARE_CLASS( CTFDRGPomson, CTFRaygun );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

	void		Precache() override;

	int			GetWeaponID( void ) const override				{ return TF_WEAPON_DRG_POMSON; }
	float		GetProjectileSpeed( void ) OVERRIDE;
	const char*			GetEffectLabelText( void )				{ return "#TF_POMSON_HUD"; }

	const char *GetMuzzleFlashParticleEffect( void ) override	{ return "drg_pomson_muzzleflash"; }
	virtual const char *GetIdleParticleEffect( void )			{ return "drg_pomson_idle"; }

	void GetProjectileFireSetup( CTFPlayer *pPlayer, Vector vecOffset, Vector *vecSrc, QAngle *angForward, bool bHitTeammates = true, float flEndDist = 2000.f ) override;
};



#endif // TF_WEAPON_RAYGUN_H
