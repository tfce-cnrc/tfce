//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================

#ifndef TF_WEAPON_SHOTGUN_H
#define TF_WEAPON_SHOTGUN_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_weaponbase_gun.h"

#if defined( CLIENT_DLL )
#define CTFShotgun C_TFShotgun
#define CTFShotgun_Soldier C_TFShotgun_Soldier
#define CTFShotgun_HWG C_TFShotgun_HWG
#define CTFShotgun_Pyro C_TFShotgun_Pyro
#define CTFScatterGun C_TFScatterGun
#define CTFShotgun_Revenge C_TFShotgun_Revenge
#define CTFSodaPopper C_TFSodaPopper
#define CTFPEPBrawlerBlaster C_TFPEPBrawlerBlaster
#define CTFShotgunBuildingRescue C_TFShotgunBuildingRescue
#define CTFLeech C_TFLeech
#endif

// Reload Modes
enum
{
	TF_WEAPON_SHOTGUN_RELOAD_START = 0,
	TF_WEAPON_SHOTGUN_RELOAD_SHELL,
	TF_WEAPON_SHOTGUN_RELOAD_CONTINUE,
	TF_WEAPON_SHOTGUN_RELOAD_FINISH
};

//=============================================================================
//
// Shotgun class.
//
class CTFShotgun : public CTFWeaponBaseGun
{
public:

	DECLARE_CLASS( CTFShotgun, CTFWeaponBaseGun );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

	CTFShotgun();

	int		GetWeaponID( void ) const override			{ return TF_WEAPON_SHOTGUN_PRIMARY; }
	void	PrimaryAttack() override;
	void	PlayWeaponShootSound( void ) override;

#ifdef GAME_DLL
	void	OnBulletHit( CBaseEntity *pTarget ) OVERRIDE;
	CDmgAccumulator	*GetDmgAccumulator( void ) override { return &m_Accumulator; }
#endif // GAME_DLL
	
protected:

	void		Fire( CTFPlayer *pPlayer );
	void		UpdatePunchAngles( CTFPlayer *pPlayer );

private:

	CTFShotgun( const CTFShotgun & ) {}

#ifdef GAME_DLL
	void			ApplyPelletHitSlow( float flMaxDuration );

	CDmgAccumulator m_Accumulator;

	struct SPelletHits
	{
		CHandle< CTFPlayer >	m_hVictim;
		int						m_nPellets;
	};
	CUtlVector< SPelletHits > m_vecPelletHits;	// Players hit by the current shot
#endif // GAME_DLL
};

// Engineer's revenge shotgun.
class CTFShotgun_Revenge : public CTFShotgun
{
public:
	DECLARE_CLASS( CTFShotgun_Revenge, CTFShotgun );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();

	CTFShotgun_Revenge();

	int			GetWeaponID( void ) const override		{ return TF_WEAPON_SENTRY_REVENGE; }

	void				Precache() override;
	void		PrimaryAttack() override;
	virtual void		SentryKilled( int iKills );
	bool		Holster( CBaseCombatWeapon *pSwitchingTo = nullptr ) override;
	bool		Deploy( void ) override;
	int         GetCustomDamageType() const override;
	int					GetCount( void );
	float				GetProgress( void ) { return 0.f; }
	const char*			GetEffectLabelText( void ) { return "#TF_REVENGE"; }

#ifdef CLIENT_DLL
	void		SetWeaponVisible( bool visible ) override;
	int			GetWorldModelIndex( void ) override;
#else
	void		Detach() override;
#endif
};

// Scout version. Different models, possibly different behaviour later on
class CTFScatterGun : public CTFShotgun
{
public:
	DECLARE_CLASS( CTFScatterGun, CTFShotgun );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

	int		GetWeaponID( void ) const override			{ return TF_WEAPON_SCATTERGUN; }
	bool	Reload( void ) override;
	void	FireBullet( CTFPlayer *pPlayer ) override;
	virtual void	ApplyPostHitEffects( const CTakeDamageInfo &inputInfo, CTFPlayer *pPlayer );
	virtual bool	HasKnockback( void );
	bool			HasSelfKnockback( void );

#ifdef GAME_DLL
	void	Equip( CBaseCombatCharacter *pOwner ) override;
#else
	bool	ShouldPlayClientReloadSound() override;
#endif // GAME_DLL
};

class CTFShotgun_Soldier : public CTFShotgun
{
public:
	DECLARE_CLASS( CTFShotgun_Soldier, CTFShotgun );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

	int		GetWeaponID( void ) const override			{ return TF_WEAPON_SHOTGUN_SOLDIER; }
};

// Secondary version. Different weapon slot, different ammo
class CTFShotgun_HWG : public CTFShotgun
{
public:
	DECLARE_CLASS( CTFShotgun_HWG, CTFShotgun );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

	int		GetWeaponID( void ) const override			{ return TF_WEAPON_SHOTGUN_HWG; }
};

class CTFShotgun_Pyro : public CTFShotgun
{
public:
	DECLARE_CLASS( CTFShotgun_Pyro, CTFShotgun );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

	int		GetWeaponID( void ) const override			{ return TF_WEAPON_SHOTGUN_PYRO; }
};

class CTFSodaPopper : public CTFScatterGun
{
public:
	DECLARE_CLASS( CTFSodaPopper, CTFScatterGun );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

	int		GetWeaponID( void ) const override			{ return TF_WEAPON_SODA_POPPER; }

	void	ItemBusyFrame( void ) override;
	void	SecondaryAttack( void ) override;

	const char*		GetEffectLabelText( void )			{ return "#TF_HYPE"; }
	float			GetProgress( void );
};

class CTFPEPBrawlerBlaster : public CTFScatterGun
{
public:
	DECLARE_CLASS( CTFPEPBrawlerBlaster, CTFScatterGun );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

	int		GetWeaponID( void ) const override			{ return TF_WEAPON_PEP_BRAWLER_BLASTER; }

	const char*		GetEffectLabelText( void )			{ return "#TF_Boost"; }
	float			GetProgress( void );
};

class CTFShotgunBuildingRescue : public CTFShotgun
{
public:
	DECLARE_CLASS( CTFShotgunBuildingRescue, CTFShotgun );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

	int		GetWeaponID( void ) const override			{ return TF_WEAPON_SHOTGUN_BUILDING_RESCUE; }
	float	GetProjectileSpeed( void ) override;
	float   GetProjectileGravity( void ) override;
	bool	IsViewModelFlipped( void ) override;
};

#endif // TF_WEAPON_SHOTGUN_H
