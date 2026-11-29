//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: PDA Weapon
//
//=============================================================================

#ifndef TF_WEAPON_PDA_H
#define TF_WEAPON_PDA_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_shareddefs.h"
#include "tf_weaponbase.h"
#ifdef CLIENT_DLL
	#include "tf_hud_base_build_menu.h"
#endif

// Client specific.
#if defined( CLIENT_DLL ) 
	#define CTFWeaponPDA C_TFWeaponPDA
	#define CTFWeaponPDA_Engineer_Build	C_TFWeaponPDA_Engineer_Build
	#define CTFWeaponPDA_Engineer_Destroy	C_TFWeaponPDA_Engineer_Destroy
	#define CTFWeaponPDA_Spy		C_TFWeaponPDA_Spy
	#define CTFWeaponPDA_Spy_Build	C_TFWeaponPDA_Spy_Build
	
	#define CTFWeaponPDAExpansion_Dispenser		C_TFWeaponPDAExpansion_Dispenser
	#define CTFWeaponPDAExpansion_Teleporter	C_TFWeaponPDAExpansion_Teleporter
#endif

class CTFWeaponPDA : public CTFWeaponBase
{
public:
	DECLARE_CLASS( CTFWeaponPDA, CTFWeaponBase );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

#if !defined( CLIENT_DLL ) 
	DECLARE_DATADESC();
#endif

	CTFWeaponPDA();

	void	Spawn() override;

#if !defined( CLIENT_DLL )
		void	Precache() override;
		void	GetControlPanelInfo( int nPanelIndex, const char *&pPanelName ) override;
#else
		float	CalcViewmodelBob( void ) override;
		virtual CHudBaseBuildMenu *GetBuildMenu() const { return nullptr; }
#endif

	bool	ShouldShowControlPanels( void ) override;

	void	PrimaryAttack() override;
	void	SecondaryAttack() override;
	int		GetWeaponID( void ) const override						{ return TF_WEAPON_PDA; }
	virtual bool	ShouldDrawCrosshair( void )						{ return false; }
	bool	HasPrimaryAmmo() override								{ return true; }
	bool	CanBeSelected() override									{ return true; }
#ifdef CLIENT_DLL
	void	OnDataChanged( DataUpdateType_t type ) OVERRIDE;
	void	UpdateOnRemove() OVERRIDE;
#endif

	virtual const char *GetPanelName() { return "pda_panel"; }

	bool	CanInspect() const OVERRIDE { return false; }


private:
#ifdef CLIENT_DLL
	void HideBuildMenu() const;
#endif

	CTFWeaponPDA( const CTFWeaponPDA & ) {}
};

class CTFWeaponPDA_Engineer_Build : public CTFWeaponPDA
{
public:
	DECLARE_CLASS( CTFWeaponPDA_Engineer_Build, CTFWeaponPDA );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

	const char *GetPanelName() override { return ""; }
	int		GetWeaponID( void ) const override { return TF_WEAPON_PDA_ENGINEER_BUILD; }
#ifdef CLIENT_DLL
	CHudBaseBuildMenu *GetBuildMenu() const OVERRIDE;
#endif
};

#ifdef CLIENT_DLL

extern ConVar tf_build_menu_controller_mode;

#endif
class CTFWeaponPDA_Engineer_Destroy : public CTFWeaponPDA
{
public:
	DECLARE_CLASS( CTFWeaponPDA_Engineer_Destroy, CTFWeaponPDA );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

	const char *GetPanelName() override { return ""; }
	int		GetWeaponID( void ) const override { return TF_WEAPON_PDA_ENGINEER_DESTROY; }
#ifdef CLIENT_DLL
	CHudBaseBuildMenu *GetBuildMenu() const OVERRIDE;
#endif

	bool	VisibleInWeaponSelection( void ) override;
};

class CTFWeaponPDA_Spy : public CTFWeaponPDA
{
public:
	DECLARE_CLASS( CTFWeaponPDA_Spy, CTFWeaponPDA );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

	const char *GetPanelName() override { return ""; }
	int		GetWeaponID( void ) const override { return TF_WEAPON_PDA_SPY; }
#ifdef CLIENT_DLL
	CHudBaseBuildMenu *GetBuildMenu() const OVERRIDE;
	bool Deploy( void ) override;
#endif

	bool			CanBeSelected( void ) OVERRIDE;
	bool			VisibleInWeaponSelection( void ) OVERRIDE;

	void			ItemPreFrame( void ) override;					// called each frame by the player PreThink
	void			ItemBusyFrame( void ) override;					// called each frame by the player PostThink
	void			ItemHolsterFrame( void ) override;			// called each frame by the player PreThink, if the weapon is holstered

	void	CheckDisguiseTimer( void );
	void	ProcessDisguiseImpulse( void );
};

// ********************************************************************************************
// PDA Expansion Slots
class CTFWeaponPDAExpansion_Dispenser : public CTFWearable
{
	DECLARE_CLASS( CTFWeaponPDAExpansion_Dispenser, CTFWearable );

public:
	DECLARE_NETWORKCLASS();
	DECLARE_DATADESC();

	void		Equip( CBasePlayer *pOwner ) override;
	void		UnEquip( CBasePlayer *pOwner ) override;
};

class CTFWeaponPDAExpansion_Teleporter : public CTFWearable
{
	DECLARE_CLASS( CTFWeaponPDAExpansion_Teleporter, CTFWearable );

public:
	DECLARE_NETWORKCLASS();
	DECLARE_DATADESC();

	void		Equip( CBasePlayer *pOwner ) override;
	void		UnEquip( CBasePlayer *pOwner ) override;
};


#endif // TF_WEAPON_PDA_H
