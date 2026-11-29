//========= Copyright Valve Corporation, All rights reserved. ============//
//
// TF Grappling Hook
//
//=============================================================================
#ifndef TF_WEAPON_GRAPPLINGHOOK_H
#define TF_WEAPON_GRAPPLINGHOOK_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_weapon_rocketlauncher.h"

#ifdef CLIENT_DLL
#include "econ_notifications.h"

#define CTFGrapplingHook C_TFGrapplingHook
#endif // CLIENT_DLL

// ------------------------------------------------------------------------------------------------------------------------
class CTFGrapplingHook : public CTFRocketLauncher
{
public:
	DECLARE_CLASS( CTFGrapplingHook, CTFRocketLauncher );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

	// Server specific.
#ifdef GAME_DLL
	DECLARE_DATADESC();
#endif // GAME_DLL

	CTFGrapplingHook();

	void	Precache() OVERRIDE;
	CBaseEntity *FireProjectile( CTFPlayer *pPlayer ) OVERRIDE;
	void	ItemPostFrame( void ) OVERRIDE;
	bool	CanAttack( void ) OVERRIDE;
	void	PrimaryAttack( void ) OVERRIDE;
	bool	Deploy( void ) OVERRIDE;
	bool	Holster( CBaseCombatWeapon *pSwitchingTo ) OVERRIDE;
	void	GetProjectileFireSetup( CTFPlayer *pPlayer, Vector vecOffset, Vector *vecSrc, QAngle *angForward, bool bHitTeammates = true, float flEndDist = 2000.f ) OVERRIDE;

	int		GetWeaponID( void ) const OVERRIDE { return TF_WEAPON_GRAPPLINGHOOK; }
	float	GetProjectileSpeed( void ) OVERRIDE;
	float	GetProjectileGravity( void ) OVERRIDE { return 0.f; }
	int		GetWeaponProjectileType( void ) const OVERRIDE { return TF_PROJECTILE_GRAPPLINGHOOK; }
	bool	ShouldRemoveDisguiseOnPrimaryAttack() const OVERRIDE { return false; }
	bool	ShouldRemoveInvisibilityOnPrimaryAttack() const OVERRIDE { return false; }
	int		GetCanAttackFlags() const OVERRIDE { return TF_CAN_ATTACK_FLAG_GRAPPLINGHOOK; }

	bool	SendWeaponAnim( int iActivity ) override;

	void	PlayWeaponShootSound( void ) OVERRIDE;

#ifdef CLIENT_DLL
	void	UpdateOnRemove() OVERRIDE;
	void	OnDataChanged( DataUpdateType_t type ) OVERRIDE;
#endif // CLIENT_DLL


	// acttable override
	acttable_t *ActivityList( int &iActivityCount ) OVERRIDE;

	// poseparam override
	poseparamtable_t *GetPlayerPoseParamList( int &iPoseParamCount ) OVERRIDE;

#ifdef GAME_DLL
	void			ActivateRune();
#endif // GAME_DLL

private:
#ifdef GAME_DLL
	void			RemoveHookProjectile( bool bForce = false );
	bool			IsLatchedToTargetPlayer() const;
	bool			m_bReleasedAfterLatched;
#endif // GAME_DLL

#ifdef CLIENT_DLL
	void			StartHookSound();
	void			StopHookSound();
	void			UpdateHookSound();
	CSoundPatch		*m_pHookSound;
	bool			m_bLatched;
	float			m_flNextSupernovaDenyWarning;
#endif // CLIENT_DLL

	void			OnHookReleased( bool bForce );

	CNetworkHandle( CBaseEntity, m_hProjectile );
	CountdownTimer m_startFiringTimer;
	CountdownTimer m_startPullingTimer;
};
#endif // TF_WEAPON_GRAPPLINGHOOK_H
