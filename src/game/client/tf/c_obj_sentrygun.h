//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef C_OBJ_SENTRYGUN_H
#define C_OBJ_SENTRYGUN_H
#ifdef _WIN32
#pragma once
#endif

#include "c_baseobject.h"
#include "ObjectControlPanel.h"
#include "c_tf_projectile_rocket.h"
#include "tempent.h"
#include "c_te_legacytempents.h"
#include "c_tf_player.h"

class C_MuzzleFlashModel;

enum
{
	SHIELD_NONE = 0,
	SHIELD_NORMAL,	// 33% damage taken
	SHIELD_MAX,		// 10% damage taken, no inactive period
};

//-----------------------------------------------------------------------------
// Purpose: Wrangler shield
//-----------------------------------------------------------------------------
class C_SentrygunShield : public C_BaseAnimating
{
	DECLARE_CLASS( C_SentrygunShield, C_BaseAnimating );

public:
	static C_SentrygunShield *Create( const char *pszModelName );

	void ClientThink() override;

	void StartFadeOut( float flDuration );

private:
	float m_flFadeOutStartTime;
	float m_flFadeOutEndTime;
};


//-----------------------------------------------------------------------------
// Purpose: Sentry object
//-----------------------------------------------------------------------------
class C_ObjectSentrygun : public C_BaseObject
{
	DECLARE_CLASS( C_ObjectSentrygun, C_BaseObject );
public:
	DECLARE_CLIENTCLASS();

	C_ObjectSentrygun();

	void UpdateOnRemove( void ) override;

	void GetAmmoCount( int &iShells, int &iMaxShells, int &iRockets, int & iMaxRockets );

	BuildingHudAlert_t GetBuildingAlertLevel( void ) override;

	const char *GetHudStatusIcon( void ) override;

	int GetKills( void ) { return m_iKills; }
	int GetAssists( void ) { return m_iAssists; }

	void GetShadowRenderBounds( Vector &mins, Vector &maxs, ShadowType_t shadowType ) override;

	CStudioHdr *OnNewModel( void ) override;
	void UpdateDamageEffects( BuildingDamageLevel_t damageLevel ) override;

	void OnPlacementStateChanged( bool bValidPlacement ) override;

	void DebugDamageParticles();

	const char* GetStatusName() const override;

	void	OnPreDataChanged( DataUpdateType_t updateType ) override;
	void	OnDataChanged( DataUpdateType_t updateType ) override;

	bool	IsUpgrading( void ) const override { return ( m_iState == SENTRY_STATE_UPGRADING ); }

	void			CreateLaserBeam( void );
	void			DestroyLaserBeam( void );

	void	SetDormant( bool bDormant ) override;
	void			CreateShield( void );
	void			DestroyShield( void );

	void			CreateSiren( void );
	void			DestroySiren( void );

	void	OnGoActive( void ) override;
	void	OnGoInactive( void ) override;
	void	OnStartDisabled( void ) override;
	void	OnEndDisabled( void ) override;

	void	ClientThink( void ) override;

	void			CheckNearMiss( Vector vecStart, Vector vecEnd );

	// ITargetIDProvidesHint
public:
	void	DisplayHintTo( C_BasePlayer *pPlayer ) override;

	void	BuildTransformations( CStudioHdr *hdr, Vector *pos, Quaternion q[], const matrix3x4_t& cameraTransform, int boneMask, CBoneBitList &boneComputed ) override;

private:

	void UpgradeLevelChanged() override;

private:
	int m_iState;

	int m_iAmmoShells;
	int m_iMaxAmmoShells;
	int m_iAmmoRockets;

	int m_iKills;
	int m_iAssists;

	int m_iPlacementBodygroup;
	int m_iPlacementBodygroup_Mini;

	int m_iOldBodygroups;

	bool m_bPlayerControlled;
	bool m_bOldPlayerControlled;
	uint32 m_nShieldLevel;
	uint32 m_nOldShieldLevel;
	bool m_bOldCarried;

	bool m_bPDQSentry;

	int m_iOldModelIndex;

	bool m_bNearMiss;
	bool m_bRecreateShield;
	bool m_bRecreateLaserBeam;
	float m_flNextNearMissCheck;

	CHandle<C_SentrygunShield> m_hShieldModel;

	HPARTICLEFFECT  m_hSirenEffect;
	HPARTICLEFFECT  m_hShieldEffect;
	HPARTICLEFFECT	m_hLaserBeamEffect;
	CNetworkHandle( CBaseEntity, m_hEnemy );
	CNetworkHandle( C_TFPlayer, m_hAutoAimTarget );

	Vector	m_vecLaserBeamPos;

private:
	C_ObjectSentrygun( const C_ObjectSentrygun & ); // not defined, not accessible
};

class C_TFProjectile_SentryRocket : public C_TFProjectile_Rocket
{
	DECLARE_CLASS( C_TFProjectile_SentryRocket, C_TFProjectile_Rocket );
public:
	DECLARE_CLIENTCLASS();

	virtual void CreateRocketTrails( void ) {}
};

#endif	//C_OBJ_SENTRYGUN_H
