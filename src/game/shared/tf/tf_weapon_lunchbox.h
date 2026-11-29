//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================
#ifndef TF_WEAPON_LUNCHBOX_H
#define TF_WEAPON_LUNCHBOX_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_weaponbase.h"

// Client specific.
#ifdef CLIENT_DLL
#define CTFLunchBox C_TFLunchBox
#define CTFLunchBox_Drink C_TFLunchBox_Drink
#endif

enum lunchbox_weapontypes_t
{
	LUNCHBOX_STANDARD = 0,		// Careful, can be the Scout BONK drink, or the Heavy sandvich.
	LUNCHBOX_CHOCOLATE_BAR,
	LUNCHBOX_ADDS_MINICRITS,
	LUNCHBOX_STANDARD_ROBO,
	LUNCHBOX_STANDARD_FESTIVE,
	LUNCHBOX_ADDS_AMMO,
	LUNCHBOX_BANANA,
	LUNCHBOX_FISHCAKE,
};

constexpr int TF_SANDWICH_REGENTIME	= 30;
constexpr int TF_CHOCOLATE_BAR_REGENTIME	= 10;

//=============================================================================
//
// TF Weapon Lunchbox.
//
class CTFLunchBox : public CTFWeaponBase
{
public:

	DECLARE_CLASS( CTFLunchBox, CTFWeaponBase );
	DECLARE_NETWORKCLASS_OVERRIDE();
	DECLARE_PREDICTABLE_OVERRIDE();

// Server specific.
#ifdef GAME_DLL
	DECLARE_DATADESC();
#endif

	CTFLunchBox();

	void	UpdateOnRemove( void ) OVERRIDE;
	void	Precache() OVERRIDE;
	int		GetWeaponID( void ) const OVERRIDE { return TF_WEAPON_LUNCHBOX; }
	void	PrimaryAttack() OVERRIDE;
	void	SecondaryAttack() OVERRIDE;
	void	WeaponReset( void ) OVERRIDE;
	bool	UsesPrimaryAmmo() OVERRIDE;

	virtual bool	DropAllowed( void );
	int				GetLunchboxType( void ) const { int iMode = 0; CALL_ATTRIB_HOOK_INT( iMode, set_weapon_mode ); return iMode; };

	void			DrainAmmo( bool bForceCooldown = false );

	void	Detach( void ) OVERRIDE;
	bool	Holster( CBaseCombatWeapon *pSwitchingTo = nullptr ) OVERRIDE;

#ifdef GAME_DLL
	void			ApplyBiteEffects( CTFPlayer *pPlayer );
	void	OnResourceMeterFilled() OVERRIDE;
#endif

	virtual void		SwitchBodyGroups( void );
	bool		UpdateBodygroups( CBaseCombatCharacter* pOwner, int iState ) OVERRIDE;
	bool		IsBroken( void ) const OVERRIDE { return m_bBroken; }
	void		SetBroken( bool bBroken ) OVERRIDE;

#ifdef CLIENT_DLL
	static void RecvProxy_Broken( const CRecvProxyData *pData, void *pStruct, void *pOut );
#endif

private:
	CTFLunchBox( const CTFLunchBox & ) {}

	// Prevent spamming with resupply cabinets: only 1 thrown at a time
	EHANDLE		m_hThrownPowerup;
	
	CNetworkVar( bool,	m_bBroken  );
};

//=============================================================================
//
// TF Weapon Energy drink.
//
class CTFLunchBox_Drink : public CTFLunchBox
{
public:

	DECLARE_CLASS( CTFLunchBox_Drink, CTFLunchBox );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

	CTFLunchBox_Drink();

	bool				AllowTaunts( void ) override { return false; }

	bool		DropAllowed( void ) override { return false; }

	const char*			GetEffectLabelText( void )	{ return "#TF_ENERGYDRINK"; }
	float				GetProgress( void ) { return GetEffectBarProgress(); }
	float		InternalGetEffectBarRechargeTime( void ) override { return TF_SANDWICH_REGENTIME; }

#ifdef CLIENT_DLL
	const char* ModifyEventParticles( const char* token ) override;
	bool		Holster( CBaseCombatWeapon *pSwitchingTo = nullptr ) override;
#endif
};

#endif // TF_WEAPON_LUNCHBOX_H
