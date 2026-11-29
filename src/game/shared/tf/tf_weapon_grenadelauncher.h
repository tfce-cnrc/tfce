//========= Copyright Valve Corporation, All rights reserved. ============//
//
//
//=============================================================================
#ifndef TF_WEAPON_GRENADELAUNCHER_H
#define TF_WEAPON_GRENADELAUNCHER_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_weaponbase_gun.h"
#include "tf_weaponbase_grenadeproj.h"

// Client specific.
#ifdef CLIENT_DLL
#define CTFGrenadeLauncher	C_TFGrenadeLauncher
#define CTFCannon			C_TFCannon
#endif

constexpr int TF_GRENADE_LAUNCHER_XBOX_CLIP = 4;

//=============================================================================
//
// TF Weapon Grenade Launcher.
//
class CTFGrenadeLauncher : public CTFWeaponBaseGun, public ITFChargeUpWeapon
{
public:

	DECLARE_CLASS( CTFGrenadeLauncher, CTFWeaponBaseGun );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

	// Server specific.
#ifdef GAME_DLL
	DECLARE_DATADESC();
#endif

	CTFGrenadeLauncher();
	~CTFGrenadeLauncher();

	void	Spawn( void ) override;
	int		GetWeaponID( void ) const override			{ return TF_WEAPON_GRENADELAUNCHER; }
	void	SecondaryAttack() override;

	void FireFullClipAtOnce( void ) override;
	//virtual CBaseEntity* FirePipeBomb( CTFPlayer *pPlayer, int iPipeBombType );

	bool	Holster( CBaseCombatWeapon *pSwitchingTo ) override;
	bool	Deploy( void ) override;
	void	PrimaryAttack( void ) override;
	void	ItemPostFrame( void ) override;
	void	Misfire( void ) override;
	void	WeaponIdle( void ) override;
	bool	SendWeaponAnim( int iActivity ) override;
	void	WeaponReset( void ) override;
	float	GetProjectileSpeed( void ) override;

	int			  GetDetonateMode( void ) const;

	bool	Reload( void ) override;

	int		GetMaxClip1( void ) const override;
	int		GetDefaultClip1( void ) const override;

	bool	IsBlastImpactWeapon( void ) const override { return true; }

	// ITFChargeUpWeapon
	bool CanCharge( void ) override;
	float GetChargeBeginTime( void ) override;
	float GetChargeMaxTime( void ) override;

	void LaunchGrenade( void );

	void AddDonkVictim( const CBaseEntity* pVictim );
	bool IsDoubleDonk( const CBaseEntity* pVictim ) const;

private:

	CTFGrenadeLauncher( const CTFGrenadeLauncher & ) {}
	int m_nLauncherSlot;

	void FireProjectileInternal( CTFPlayer* pTFPlayer );
	void PostFire();

	void ResetDetonateTime();
	float GetMortarDetonateTimeLength();

	CNetworkVar( float, m_flDetonateTime );

	// Barrel rotation needs to be in sync
	CNetworkVar( int, m_iCurrentTube );	// Which tube is the one we just fired out of
	CNetworkVar( int, m_iGoalTube );	// Which tube is the one we would like to fire out of next?

	int		m_iBarrelBone;
	float	m_flBarrelRotateBeginTime;	// What time did we begin the animation to rotate to the next barrel?
	float	m_flBarrelAngle;	// What is the current rotation of the barrel?
	bool	m_bCurrentAndGoalTubeEqual;


#ifdef CLIENT_DLL
	void StartChargeEffects();
	void StopChargeEffects();

	CNewParticleEffect			*m_pCannonFuseSparkEffect;
	CNewParticleEffect			*m_pCannonCharge;

	// Barrel spinning (cribbed from Minigun)
	CStudioHdr *OnNewModel( void ) override;
	void		StandardBlendingRules( CStudioHdr *hdr, Vector pos[], Quaternion q[], float currentTime, int boneMask ) override;

	void		OnDataChanged( DataUpdateType_t type ) override;

	void				UpdateBarrelMovement( void );

	void		ViewModelAttachmentBlending( CStudioHdr *hdr, Vector pos[], Quaternion q[], float currentTime, int boneMask ) override;
#endif // CLIENT_DLL

	void		ItemPreFrame( void ) override;

	struct Donks_t
	{
		CHandle <CBaseEntity> m_hVictim;
		float m_flExpireTime;
	};

	CUtlVector< Donks_t > m_vecDonkVictims;

};


class CTFCannon : public CTFGrenadeLauncher
{
public:
	DECLARE_CLASS( CTFCannon, CTFGrenadeLauncher );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

	int		GetWeaponID( void ) const override			{ return TF_WEAPON_CANNON; }
};

#endif // TF_WEAPON_GRENADELAUNCHER_H
