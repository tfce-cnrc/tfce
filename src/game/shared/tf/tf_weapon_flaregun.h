//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================
#ifndef TF_WEAPON_FLAREGUN_H
#define TF_WEAPON_FLAREGUN_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_weaponbase_gun.h"
#ifdef GAME_DLL
#include "tf_projectile_flare.h"
#endif

// Client specific.
#ifdef CLIENT_DLL
#define CTFFlareGun C_TFFlareGun
#define CTFFlareGun_Revenge C_TFFlareGun_Revenge
#endif

enum FlareGunTypes_t
{
	FLAREGUN_NORMAL = 0,
	FLAREGUN_DETONATE,
	FLAREGUN_GRORDBORT,
	FLAREGUN_SCORCHSHOT
};

//=============================================================================
//
// TF Weapon Flare gun.
//
class CTFFlareGun : public CTFWeaponBaseGun
{
public:

	DECLARE_CLASS( CTFFlareGun, CTFWeaponBaseGun );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

// Server specific.
#ifdef GAME_DLL
	DECLARE_DATADESC();
#endif

	CTFFlareGun();
	~CTFFlareGun();

	void	Precache() override;
	virtual void	DestroySounds( void );

	int		GetWeaponID( void ) const override			{ return TF_WEAPON_FLAREGUN; }
	void	PrimaryAttack() override;
	void	SecondaryAttack() override;

	bool Holster( CBaseCombatWeapon *pSwitchingTo ) override;
	bool Deploy( void ) override;
	void ItemPostFrame( void ) override;
	void WeaponReset( void ) override;

	int				GetFlareGunType( void ) const	{ int iMode = 0; CALL_ATTRIB_HOOK_INT( iMode, set_weapon_mode ); return iMode; }

#ifdef GAME_DLL
	void			AddFlare( CTFProjectile_Flare *pFlare );
	void			DeathNotice( CBaseEntity *pVictim ) override;

	float	GetAfterburnRateOnHit() const OVERRIDE;
#endif

	virtual void StartCharge( void );
	virtual void StopCharge( void );
	virtual void ChargePostFrame( void ) {}	// Derived weapons can figure out what to do with this
	virtual const char* GetChargeEffect( void ) const { return "drg_cowmangler_muzzleflash_chargeup"; }

	float GetChargeBeginTime( void ) const { return m_flChargeBeginTime; }

protected:

#ifdef GAME_DLL
	typedef CHandle<CTFProjectile_Flare>	FlareHandle;
	CUtlVector <FlareHandle>				m_Flares;
	int										m_iFlareCount;
#endif

protected:
	void StartChargeStartTime() { m_flChargeBeginTime = gpGlobals->curtime; }

#ifdef CLIENT_DLL
	void DispatchMuzzleFlash( const char* effectName, C_BaseEntity* pAttachEnt ) override;
	void ClientEffectsThink( void );
	void StartChargeEffects();
	void StopChargeEffects();
	bool ShouldPlayClientReloadSound() override { return true; }
#endif

private:

	CNetworkVar( float, m_flChargeBeginTime );

	bool m_bEffectsThinking;
	float m_flLastDenySoundTime;

#if defined( CLIENT_DLL )
	CSoundPatch	*m_pChargeLoop;
	bool m_bReadyToFire;
#endif

	CTFFlareGun( const CTFFlareGun & ) {}
};


//---------------------------------------------------------
class CTFFlareGun_Revenge : public CTFFlareGun
{
public:
	DECLARE_CLASS( CTFFlareGun_Revenge, CTFFlareGun );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

	CTFFlareGun_Revenge();

	void Precache() override;

	int GetWeaponID( void ) const override			{ return TF_WEAPON_FLAREGUN_REVENGE; }
	bool IsEnergyWeapon( void ) const override { return true; }
	bool HasUnlimitedClip( void ) const override { return true; }

	int GetCustomDamageType() const override;

	bool Holster( CBaseCombatWeapon *pSwitchingTo = nullptr ) override;
	bool Deploy( void ) override;

#ifdef GAME_DLL
	void Detach() override;
#endif

	int GetCount( void );
	float GetProgress( void ) { return 0.0f; }
	const char* GetEffectLabelText( void )			{ return "#TF_CRITS"; }

	const char* GetMuzzleFlashParticleEffect( void ) override { return "drg_manmelter_muzzleflash"; }

	void PrimaryAttack() override;
	void SecondaryAttack( void ) override;
	void ChargePostFrame( void ) override;
	const char* GetChargeEffect( void ) const override { return "drg_manmelter_vacuum"; }
	virtual const char* ReadyToFireSound( void ) const { return "Weapon_SniperRailgun.NonScoped"; }

#ifdef CLIENT_DLL
	void OnDataChanged( DataUpdateType_t type ) override;
	void DoAbsorbEffect( void );
#endif

private:
	bool ExtinguishPlayerInternal( CTFPlayer *pTarget, CTFPlayer *pOwner );

	CNetworkVar( float, m_fLastExtinguishTime );

#ifdef CLIENT_DLL
	int m_nOldRevengeCrits;
#endif

};

#endif // TF_WEAPON_FLAREGUN_H
