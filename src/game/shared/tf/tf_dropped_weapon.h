//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef TF_DROPPED_WEAPON_H
#define TF_DROPPED_WEAPON_H
#ifdef _WIN32
#pragma once
#endif

#ifdef CLIENT_DLL
#define CTFDroppedWeapon C_TFDroppedWeapon
#endif // CLIENT_DLL

#ifdef GAME_DLL
class CTFPlayer;
#endif // GAME_DLL

DECLARE_AUTO_LIST( IDroppedWeaponAutoList );

class CTFDroppedWeapon : public CBaseAnimating, public IDroppedWeaponAutoList
{
public:
	DECLARE_CLASS( CTFDroppedWeapon, CBaseAnimating );
	DECLARE_NETWORKCLASS();

	CTFDroppedWeapon();
	~CTFDroppedWeapon();

	virtual void Spawn() OVERRIDE;

#ifdef CLIENT_DLL
	virtual void OnPreDataChanged( DataUpdateType_t updateType ) OVERRIDE;
	virtual void OnDataChanged( DataUpdateType_t updateType ) OVERRIDE;

	// Draw Attachment models
	virtual bool			OnInternalDrawModel( ClientModelRenderInfo_t *pInfo );

	virtual IMaterial		*GetEconWeaponMaterialOverride( int iTeam ) OVERRIDE;
	virtual void			ModifyEmitSoundParams( EmitSound_t &params ) OVERRIDE;
#endif // CLIENT_DLL

#ifdef GAME_DLL
	static CTFDroppedWeapon *Create( CTFPlayer *pLastOwner, const Vector &vecOrigin, const QAngle &vecAngles, const char *pszModelName, const CEconItemView *pItem );
	void InitDroppedWeapon( CTFPlayer *pPlayer, CTFWeaponBase *pWeapon, bool bIsSuicide = false );

	void ChargeLevelDegradeThink();
#endif // GAME_DLL

	CEconItemView *GetItem() { return &m_Item; }
	const CEconItemView *GetItem() const { return &m_Item; }

	float GetChargeLevel( void ){ return m_flChargeLevel; }

private:

	CNetworkVarEmbedded( CEconItemView,	m_Item );
	CNetworkVar( float, m_flChargeLevel );

#ifdef GAME_DLL

	CHandle< CTFPlayer > m_hPlayer;

	void SetItem( const CEconItemView *pItem );
#endif // GAME_DLL

#ifdef CLIENT_DLL
	CHandle< C_BaseAnimating > m_worldmodelStatTrakAddon;

	CUtlVector<AttachedModelData_t> m_vecAttachedModels;

	float m_flOldChargeLevel;
#endif // CLIENT_DLL
};

#endif // TF_DROPPED_WEAPON_H
