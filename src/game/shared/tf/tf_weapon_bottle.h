//========= Copyright Valve Corporation, All rights reserved. ============//

#ifndef TF_WEAPON_BOTTLE_H
#define TF_WEAPON_BOTTLE_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_weaponbase_melee.h"

#ifdef CLIENT_DLL
#define CTFBreakableMelee C_TFBreakableMelee
#define CTFBottle C_TFBottle
#define CTFBreakableSign C_TFBreakableSign
#define CTFStickBomb C_TFStickBomb
#endif

class CTFBreakableMelee : public CTFWeaponBaseMelee
{
public:

	DECLARE_CLASS( CTFBreakableMelee, CTFWeaponBaseMelee );
	DECLARE_NETWORKCLASS_OVERRIDE();
	DECLARE_PREDICTABLE_OVERRIDE();

	CTFBreakableMelee();

	void		Smack( void ) OVERRIDE;
	void		WeaponReset( void ) OVERRIDE;
	bool		DefaultDeploy( char *szViewModel, char *szWeaponModel, int iActivity, char *szAnimExt ) OVERRIDE;

	virtual void		SwitchBodyGroups( void );

	bool		UpdateBodygroups( CBaseCombatCharacter* pOwner, int iState ) OVERRIDE;

	bool		IsBroken( void ) const OVERRIDE { return m_bBroken; }
	void		SetBroken( bool bBroken ) OVERRIDE;

#ifdef CLIENT_DLL
	static void RecvProxy_Broken( const CRecvProxyData *pData, void *pStruct, void *pOut );
#endif

protected:

	CNetworkVar( bool,	m_bBroken  );
};

//=============================================================================
//
// Bottle class.
//
class CTFBottle : public CTFBreakableMelee
{
public:

	DECLARE_CLASS( CTFBottle, CTFBreakableMelee );
	DECLARE_NETWORKCLASS_OVERRIDE();
	DECLARE_PREDICTABLE_OVERRIDE();

	int			GetWeaponID( void ) const OVERRIDE { return TF_WEAPON_BOTTLE; }
};

//=============================================================================
//
// Breakable Sign class.
//
class CTFBreakableSign : public CTFBreakableMelee
{
public:

	DECLARE_CLASS( CTFBreakableSign, CTFBreakableMelee );
	DECLARE_NETWORKCLASS_OVERRIDE();
	DECLARE_PREDICTABLE_OVERRIDE();

	int			GetWeaponID( void ) const OVERRIDE { return TF_WEAPON_BREAKABLE_SIGN; }
};

//=============================================================================
//
// StickBomb class.
//
class CTFStickBomb : public CTFBreakableMelee
{
public:

	DECLARE_CLASS( CTFStickBomb, CTFBreakableMelee );
	DECLARE_NETWORKCLASS_OVERRIDE();
	DECLARE_PREDICTABLE_OVERRIDE();

	CTFStickBomb();

	void		Precache( void ) OVERRIDE;
	int			GetWeaponID( void ) const OVERRIDE { return TF_WEAPON_STICKBOMB; }
	void		Smack( void ) OVERRIDE;
	void		WeaponReset( void ) OVERRIDE;
	void		WeaponRegenerate( void ) OVERRIDE;
	void		SwitchBodyGroups( void ) OVERRIDE;
	const char*	GetWorldModel( void ) const OVERRIDE;
#ifdef CLIENT_DLL
	int			GetWorldModelIndex( void ) OVERRIDE;
#endif
	float		GetMeleeDamage( CBaseEntity *pTarget, int* piDamageType, int* piCustomDamage ) OVERRIDE;
	void		ItemPostFrame( void ) OVERRIDE;
	void		ItemBusyFrame( void ) OVERRIDE;
	void		ItemHolsterFrame( void ) OVERRIDE;

	void				SetDetonated( int iVal ) { m_iDetonated = iVal; }
	int					GetDetonated( void ) { return m_iDetonated; }

	// Recharge meter
	float				GetProgress( void );
	const char*			GetEffectLabelText( void ) { return "#TF_Caber"; }

private:

	float				GetExplosiveRechargeTime( void );
	void				CheckExplosiveRecharge( void );

	CNetworkVar( int,	m_iDetonated ); // int, not bool so we can use a recv proxy
	CNetworkVar( float,	m_flExplosiveReadyTime );	// When a detonated explosive is ready again, or 0 if it never recharges
};

#endif // TF_WEAPON_BOTTLE_H
