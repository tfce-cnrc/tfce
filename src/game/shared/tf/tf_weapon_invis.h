//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: PDA Weapon
//
//=============================================================================

#ifndef TF_WEAPON_INVIS_H
#define TF_WEAPON_INVIS_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_shareddefs.h"
#include "tf_weaponbase.h"
#include "tf_gamerules.h"

// Client specific.
#if defined( CLIENT_DLL ) 
#define CTFWeaponInvis C_TFWeaponInvis
#endif

enum invis_weapontypes_t
{
	INVIS_BASE = 0,
	INVIS_FEIGN_DEATH,
	INVIS_MOTION_CLOAK,
};

class CTFWeaponInvis : public CTFWeaponBase
{
public:
	DECLARE_CLASS( CTFWeaponInvis, CTFWeaponBase );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

#if !defined( CLIENT_DLL ) 
	DECLARE_DATADESC();
#endif

	CTFWeaponInvis() {}

	void	Spawn() override;
	void	OnActiveStateChanged( int iOldState ) override;
	void	PrimaryAttack( void ) override;
	void	SecondaryAttack() override;
	bool	Deploy( void ) override;

	void	HideThink( void ) override;
			void	CheckHideTime();
	bool	Holster( CBaseCombatWeapon *pSwitchingTo ) override;

	int		GetWeaponID( void ) const override						{ return TF_WEAPON_INVIS; }
	virtual bool	ShouldDrawCrosshair( void )						{ return false; }
	bool	HasPrimaryAmmo() override								{ return true; }
	bool	CanBeSelected() override									{ return true; }

	bool	VisibleInWeaponSelection( void ) override				{ return false; }

	bool	ShouldShowControlPanels( void ) override					{ return true; }

	void	SetWeaponVisible( bool visible ) override;

	void	ItemPostFrame( void ) override;
	void	ItemBusyFrame( void ) override;
	void			CheckFeignArmedCloak( void );

	int				GetInvisType( void ) { int iMode = 0; CALL_ATTRIB_HOOK_INT( iMode, set_weapon_mode ); return iMode; };
	virtual bool	HasFeignDeath( void ) { return (GetInvisType() == INVIS_FEIGN_DEATH); }
	virtual bool	HasMotionCloak( void ) { return (GetInvisType() == INVIS_MOTION_CLOAK); } 

	virtual void	SetFeignDeathState( bool bEnabled );
	virtual void	SetCloakRates( void );

	virtual bool	ActivateInvisibilityWatch( void );
	virtual void	CleanupInvisibilityWatch( void );

	virtual	bool	AllowsAutoSwitchTo( void )						{ return false; }
	bool	CanDeploy( void ) override								{ return false; }

	const char *GetViewModel( int viewmodelindex  ) const override;

#ifndef CLIENT_DLL
	void	GetControlPanelInfo( int nPanelIndex, const char *&pPanelName ) override;
#endif

private:
	float			m_flHideTime;

	CTFWeaponInvis( const CTFWeaponInvis & ) {}
};

#endif // TF_WEAPON_INVIS_H
