//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================

#ifndef TF_WEAPON_PIPEBOMBLAUNCHER_H
#define TF_WEAPON_PIPEBOMBLAUNCHER_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_weaponbase_gun.h"
#include "tf_weapon_grenade_pipebomb.h"

// Client specific.
#ifdef CLIENT_DLL
#define CTFPipebombLauncher C_TFPipebombLauncher
#endif

constexpr float TF_PIPEBOMB_MAX_CHARGE_TIME	 = 3.0f;

constexpr int TF_DETONATE_MODE_STANDARD	= 0;
constexpr int TF_DETONATE_MODE_DOT		= 1;
constexpr int TF_DETONATE_MODE_AIR		= 2;

// hard code these eventually
constexpr int TF_PIPEBOMB_MIN_CHARGE_VEL = 900;
constexpr int TF_PIPEBOMB_MAX_CHARGE_VEL = 2400;


//=============================================================================
//
// TF Weapon Pipebomb Launcher.
//
#ifdef GAME_DLL
	class CTFPipebombLauncher : public CTFWeaponBaseGun, public ITFChargeUpWeapon, public IEntityListener
#else
	class CTFPipebombLauncher : public CTFWeaponBaseGun, public ITFChargeUpWeapon
#endif
{
public:

	DECLARE_CLASS( CTFPipebombLauncher, CTFWeaponBaseGun );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

	// Server specific.
#ifdef GAME_DLL
	DECLARE_DATADESC();
#endif

	CTFPipebombLauncher();
	~CTFPipebombLauncher();

	void	Spawn( void ) override;
	int		GetWeaponID( void ) const override			{ return TF_WEAPON_PIPEBOMBLAUNCHER; }
	CBaseEntity *FireProjectile( CTFPlayer *pPlayer ) override;
	void	ItemBusyFrame( void ) override;
	void	ItemPostFrame( void ) override;
	void	SecondaryAttack() override;

	bool	Holster( CBaseCombatWeapon *pSwitchingTo ) override;
	bool	Deploy( void ) override;
	void	PrimaryAttack( void ) override;
	void	WeaponIdle( void ) override;
	float	GetProjectileSpeed( void ) override;
	bool	Reload( void ) override;
	void	WeaponReset( void ) override;

public:
	// ITFChargeUpWeapon
	bool CanCharge() override { int iNoCharge = 0; CALL_ATTRIB_HOOK_INT( iNoCharge, stickybomb_no_charge ); return iNoCharge == 0; }
	float GetChargeBeginTime( void ) override { return m_flChargeBeginTime; }
	float GetChargeMaxTime( void ) override { float flChargeTime = TF_PIPEBOMB_MAX_CHARGE_TIME;	CALL_ATTRIB_HOOK_FLOAT( flChargeTime, stickybomb_charge_rate )	return flChargeTime; }
	virtual float GetChargeForceReleaseTime( void ) { return GetChargeMaxTime(); }
	int	GetPipeBombCount( void ) { return m_iPipebombCount; }
	const CUtlVector< CHandle< CTFGrenadePipebombProjectile > > &GetPipeBombVector( void ) const;
	int			  GetDetonateMode( void ) const { int iMode = 0; CALL_ATTRIB_HOOK_INT( iMode, set_detonate_mode ); return iMode; };
	bool		  CanDestroyStickies( void ) const { int iMode = 0; CALL_ATTRIB_HOOK_INT( iMode, stickies_detonate_stickies ); return (iMode == 1); };

	virtual void LaunchGrenade( void );
	virtual void ForceLaunchGrenade( void ) { LaunchGrenade(); }
	virtual bool DetonateRemotePipebombs( bool bFizzle );
	virtual bool ModifyPipebombsInView( int iEffect );
	virtual void AddPipeBomb( CTFGrenadePipebombProjectile *pBomb );
	void			DeathNotice( CBaseEntity *pVictim );


#ifdef CLIENT_DLL
	void		BombHighlightThink( void );
#endif

#ifdef GAME_DLL
	void			UpdateOnRemove( void ) override;
	void	ApplyPostHitEffects( const CTakeDamageInfo &inputInfo, CTFPlayer *pPlayer ) override;

protected:

	// This is here so we can network the pipebomb count for prediction purposes
	CNetworkVar( int,				m_iPipebombCount );	
#endif

#ifdef CLIENT_DLL
	int				m_iPipebombCount;
	float			m_flNextBombCheckTime;
	bool			m_bBombThinking;
#endif

	// List of active pipebombs
	typedef CHandle<CTFGrenadePipebombProjectile>	PipebombHandle;
	CUtlVector<PipebombHandle>		m_Pipebombs;

	virtual void SetInternalChargeBeginTime( float flChargeBeginTime ) { m_flChargeBeginTime = flChargeBeginTime; }
	float	GetInternalChargeBeginTime() const { return m_flChargeBeginTime; }
	float	m_flLastDenySoundTime;
	bool	m_bNoAutoRelease;
	bool	m_bWantsToShoot;

private:
	CNetworkVar( float, m_flChargeBeginTime );
	CTFPipebombLauncher( const CTFPipebombLauncher & ) {}
};


inline const CUtlVector< CHandle< CTFGrenadePipebombProjectile > > &CTFPipebombLauncher::GetPipeBombVector( void ) const
{
	return m_Pipebombs;
}


#endif // TF_WEAPON_PIPEBOMBLAUNCHER_H
