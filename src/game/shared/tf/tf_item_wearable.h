//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================

#ifndef TF_WEARABLE_H
#define TF_WEARABLE_H
#ifdef _WIN32
#pragma once
#endif

#include "econ_wearable.h"
#include "props_shared.h"
#include "GameEventListener.h"
#include "ihasgenericmeter.h"
#include "tf_networked_cosmetic.h"

#if defined( CLIENT_DLL )
#define CTFWearable C_TFWearable
#define CTFWearableVM C_TFWearableVM
class C_TFPlayer;
#define CTFPlayer C_TFPlayer
#else
class CTFPlayer;
#endif


#if defined( CLIENT_DLL )
class CTFWearable : public CEconWearable, public CGameEventListener, public IHasGenericMeter
#else
class CTFWearable : public CEconWearable, public IHasGenericMeter
#endif
{
	DECLARE_CLASS( CTFWearable, CEconWearable );
public:
	DECLARE_NETWORKCLASS();
	DECLARE_DATADESC();
	DECLARE_PREDICTABLE();

	CTFWearable();

	void		Equip( CBasePlayer* pOwner ) override;
	void		UnEquip( CBasePlayer* pOwner ) override;
	bool		CanEquip( CBaseEntity *pOther ) override;
	void				SetDisguiseWearable( bool bState ) { m_bDisguiseWearable = bState; }
	bool				IsDisguiseWearable( void ) const { return m_bDisguiseWearable; }
	void				SetWeaponAssociatedWith( CBaseEntity *pWeapon ) { m_hWeaponAssociatedWith = pWeapon; }
	CBaseEntity*		GetWeaponAssociatedWith( void ) const { return m_hWeaponAssociatedWith.Get(); }
	bool		UpdateBodygroups( CBaseCombatCharacter* pOwner, int iState ) override;
	void		ReapplyProvision( void ) override;

#if defined( GAME_DLL )
	// When set, the next wearable created has no edict. Clients draw it from its wearer's networked cosmetics.
	static bool			s_bCreateWithoutEdict;

	void				Break( void );
	int			CalculateVisibleClassFor( CBaseCombatCharacter *pPlayer ) override;
	int			UpdateTransmitState() override;
	int			ShouldTransmit( const CCheckTransmitInfo *pInfo ) override;

	int					GetKillStreak ( )			{ return m_iKillStreak; }
	void				SetKillStreak ( int value ) { m_iKillStreak = value; };
#endif

#if defined( CLIENT_DLL )
	// Cosmetics whose server wearables have no edict are drawn from state networked on their wearer
	static CTFWearable	*CreateNetworkedCosmetic( CTFPlayer *pOwner, const STFNetworkedCosmetic &cosmetic );
	void				UpdateNetworkedCosmetic( const STFNetworkedCosmetic &cosmetic );
	int					GetNetworkedCosmeticSerial( void ) const { return m_iNetworkedCosmeticSerial; }

	int			InternalDrawModel( int flags ) override;
	bool		ShouldDraw() override;
	bool		ShouldDrawWhenPlayerIsDead() override { return ( GetWeaponAssociatedWith() == nullptr ); }
	bool		ShouldDrawParticleSystems( void ) override;
	virtual int			GetWorldModelIndex( void );
	void		ValidateModelIndex( void ) override;

	void		OnDataChanged( DataUpdateType_t updateType ) override;
	void		FireGameEvent( IGameEvent *event ) override;
#endif

	virtual int			GetSkin( void );

	void				AddHiddenBodyGroup( const char* bodygroup );

protected:
	void		InternalSetPlayerDisplayModel( void ) override;

private:
	void				UpdateDisguiseBodygroups( CTFPlayer *pTFOwner, CTFPlayer *pDisguiseTarget, CEconItemView *pItem, int iTeam, int iState );
	void				UpdateDisguiseForcedBodygroups( CTFPlayer *pTFOwner, CTFPlayer *pDisguiseTarget );
	CNetworkVar( bool, m_bDisguiseWearable );
	CNetworkHandle( CBaseEntity, m_hWeaponAssociatedWith );

	CUtlVector< const char* >	m_HiddenBodyGroups;

#ifdef GAME_DLL
	int				m_iKillStreak;
#endif // GAME_DLL

#if defined( CLIENT_DLL )
	short		m_nWorldModelIndex;
	int			m_iNetworkedCosmeticSerial;		// Zero for wearables networked as entities
#endif
};


class CTFWearableVM : public CTFWearable
{
	DECLARE_CLASS( CTFWearableVM, CTFWearable );
public:
	DECLARE_NETWORKCLASS();

	bool IsViewModelWearable( void ) override { return true; }

#if defined( CLIENT_DLL )
	ShadowType_t ShadowCastType( void ) override;
#endif
};

#endif // TF_WEARABLE_H
