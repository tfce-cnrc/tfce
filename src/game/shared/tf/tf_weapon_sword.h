//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================

#ifndef TF_WEAPON_SWORD_H
#define TF_WEAPON_SWORD_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_weaponbase_melee.h"
#ifdef GAME_DLL
#include "GameEventListener.h"
#else
#include "tf_viewmodel.h"
#include "bone_setup.h"
#include "tf_wearable_weapons.h"
#endif

#ifdef CLIENT_DLL
#define CTFSword C_TFSword
#define CTFKatana C_TFKatana
#endif

//=============================================================================
//
// Decapitation melee weapon base class.
//

#ifdef GAME_DLL
class CTFDecapitationMeleeWeaponBase : public CTFWeaponBaseMelee, public CGameEventListener
#else
class CTFDecapitationMeleeWeaponBase : public CTFWeaponBaseMelee
#endif
{
public:

	DECLARE_CLASS( CTFDecapitationMeleeWeaponBase, CTFWeaponBaseMelee );
	
	CTFDecapitationMeleeWeaponBase();

	void		Precache( void ) override;
	int			GetWeaponID( void ) const override			{ return TF_WEAPON_SWORD; }
	int			GetCustomDamageType() const override			{ return TF_DMG_CUSTOM_DECAPITATION; }
	float		GetMeleeDamage( CBaseEntity *pTarget, int* piDamageType, int* piCustomDamage ) override;
	Activity	TranslateViewmodelHandActivityInternal( Activity actBase ) override;

	virtual bool		CanDecapitate( void );
	virtual void		SetupGameEventListeners( void );
	virtual void		OnDecapitation( CTFPlayer *pDeadPlayer ) {}

#ifdef GAME_DLL
	bool		Holster( CBaseCombatWeapon *pSwitchingTo = nullptr ) override;
	void		FireGameEvent( IGameEvent *event ) override;
#endif

#ifdef CLIENT_DLL
	void		UpdateAttachmentModels( void ) override;
	int			DrawOverriddenViewmodel( C_BaseViewModel *pViewmodel, int flags ) override;
#endif // CLIENT_DLL

protected:
	bool				m_bHolstering;

private:
#ifdef CLIENT_DLL
	EHANDLE				m_hShield;
#endif // CLIENT_DLL
};

//=============================================================================
//
// Sword class. (Consumes heads for speed/health bonus.)
//
class CTFSword : public CTFDecapitationMeleeWeaponBase
{
public:

	DECLARE_CLASS( CTFSword, CTFDecapitationMeleeWeaponBase );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

	CTFSword() {}
	virtual ~CTFSword() {}

	void		WeaponReset( void ) override;
	virtual float		GetSwordSpeedBonus( void );
	virtual int			GetSwordHealthMod();
	int			GetSwingRange( void ) override;
	void		OnDecapitation( CTFPlayer *pDeadPlayer ) override;
	
	bool		Deploy( void ) override;

	float				GetProgress( void ) { return 0.f; }
	int					GetCount( void );
	const char*			GetEffectLabelText( void ) { return "#TF_BERZERK"; }

#ifdef CLIENT_DLL
	void		WeaponIdle( void ) override;
#endif

private:

	CTFSword( const CTFSword& ) {}

#ifdef CLIENT_DLL
	float				m_flNextIdleWavRoll;
	int					m_iPrevWavDecap;
#endif
};

//=============================================================================
//
// Sword class. (On head-take causes short-term soldier buff effects.)
//
class CTFKatana : public CTFDecapitationMeleeWeaponBase
{
public:

	DECLARE_CLASS( CTFKatana, CTFDecapitationMeleeWeaponBase );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

	CTFKatana();
	virtual ~CTFKatana() {}

	bool	Deploy( void ) override;
	float	GetMeleeDamage( CBaseEntity *pTarget, int* piDamageType, int* piCustomDamage ) override;
	void	OnDecapitation( CTFPlayer *pDeadPlayer ) override;

	int		GetActivityWeaponRole() const OVERRIDE;

protected:
	int		GetSkinOverride() const override;
	
private:
	CNetworkVar( bool, m_bIsBloody );
};


#endif // TF_WEAPON_SWORD_H
