//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================

#ifndef TF_WEAPON_WRENCH_H
#define TF_WEAPON_WRENCH_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_weaponbase_melee.h"
#include "tf_item_wearable.h"

#ifdef CLIENT_DLL
#define CTFWrench C_TFWrench
#define CTFRobotArm C_TFRobotArm
#define CTFWearableRobotArm C_TFWearableRobotArm
#endif

//=============================================================================
//
// Wrench class.
//
class CTFWrench : public CTFWeaponBaseMelee
{
public:

	DECLARE_CLASS( CTFWrench, CTFWeaponBaseMelee );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

	CTFWrench();

	void		Spawn() override;
	int			GetWeaponID( void ) const override			{ return TF_WEAPON_WRENCH; }
	void		Smack( void ) override;

	bool		Holster( CBaseCombatWeapon *pSwitchingTo ) override;

	bool				IsPDQ( void ) { int iMode = 0; CALL_ATTRIB_HOOK_INT( iMode, wrench_builds_minisentry ); return iMode==1; };
	float				GetConstructionValue( void );
	float				GetRepairAmount( void );
#ifdef GAME_DLL
	void		Equip( CBaseCombatCharacter *pOwner ) override;
	void		Detach() override;
	bool				ChangesTeleporters( void );

	void				ApplyBuildingHealthUpgrade( void );

	void				OnFriendlyBuildingHit( CBaseObject *pObject, CTFPlayer *pPlayer, Vector hitLoc );
#else
	void		ItemPostFrame() override;
#endif


private:
	bool				m_bReloadDown;
	CTFWrench( const CTFWrench & ) {}
};

//=============================================================================
//
// Robot Arm class.
//
class CTFRobotArm : public CTFWrench
{
public:
	DECLARE_CLASS( CTFRobotArm, CTFWrench );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();

	CTFRobotArm();

	void		Precache() override;

#ifdef GAME_DLL
	void		Equip( CBaseCombatCharacter *pOwner ) override;
	void		Drop( const Vector &vecVelocity ) override;
	void		UpdateOnRemove( void ) override;
	void				RemoveRobotArm();
	void		OnActiveStateChanged( int iOldState ) override;
	int			GetDamageCustom() override;
	float		GetForceScale( void ) override;
	bool 		HideAttachmentsAndShowBodygroupsWhenPerformingWeaponIndependentTaunt() const OVERRIDE { return false; }
#endif

	void		PrimaryAttack() override;

	void		Smack( void ) override;
	void		WeaponIdle( void ) override;

	void		DoViewModelAnimation( void ) override;

private:
	CNetworkHandle( CTFWearable, m_hRobotArm );

	int					m_iComboCount;
	float				m_flLastComboHit;
	bool				m_bBigIdle;
	bool				m_bBigHit;
};

class CTFWearableRobotArm : public CTFWearable
{
public:
	DECLARE_CLASS( CTFWearableRobotArm, CTFWearable );
	DECLARE_NETWORKCLASS();
};

#endif // TF_WEAPON_WRENCH_H
