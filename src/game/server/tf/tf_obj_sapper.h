//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Upgrade that damages the object over time
//
//=============================================================================//

#ifndef TF_OBJ_SAPPER_H
#define TF_OBJ_SAPPER_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_obj_baseupgrade_shared.h"

constexpr int SAPPER_MAX_HEALTH	= 100;


enum SapperModel_t
{
	SAPPER_MODEL_PLACED,
	SAPPER_MODEL_PLACEMENT,
	SAPPER_MODEL_TOTAL
};


// ------------------------------------------------------------------------ //
// Sapper upgrade
// ------------------------------------------------------------------------ //
class CObjectSapper : public CBaseObjectUpgrade
{
	DECLARE_CLASS( CObjectSapper, CBaseObjectUpgrade );

public:
	DECLARE_DATADESC();
	DECLARE_SERVERCLASS();

	CObjectSapper();

	void	Spawn() override;
	void	Precache() override;
	void			Precache( const char *pchBaseModel );
	bool	IsHostileUpgrade( void ) override { return true; }
	void	FinishedBuilding( void ) override;
	void	SetupAttachedVersion( void ) override;
	void	DetachObjectFromObject( void ) override;
	void	UpdateOnRemove( void ) override;
	void	OnGoActive( void ) override;
	bool			IsParentValid( void );

	const char*		GetSapperModelName( SapperModel_t nModel, const char *pchModelName = nullptr );
	const char*		GetSapperSoundName( void );

	virtual void	SapperThink( void );

	int		OnTakeDamage( const CTakeDamageInfo &info ) override;
	void	Killed( const CTakeDamageInfo &info ) override;

	// Enemy Spies (the sapper's own team) can shoot sappers
	void			TakeSpyWeaponDamage( const CTakeDamageInfo &info, float flDamage );
	bool	CanBeDamagedByTeammate( const CTakeDamageInfo &info ) OVERRIDE { return m_bTakingSpyWeaponDamage; }

	int		GetBaseHealth( void ) override;

	void			ApplyRoboSapper( CTFPlayer *pTarget, float flDuration, int nRadius = 200 );
	bool			ApplyRoboSapperEffects( CTFPlayer *pTarget, float flDuration );
	bool			IsValidRoboSapperTarget( CTFPlayer *pTarget );

	float			GetReversesBuildingConstructionSpeed( void );

private:
	bool m_bTakingSpyWeaponDamage;
	float m_flSapperDamageAccumulator;
	float m_flLastThinkTime;
	float m_flLastHealthLeachTime;
	
	float m_flSelfDestructTime;
	float m_flSapperStartTime;

	char m_szSapperModel[ _MAX_PATH ];
	char m_szPlacementModel[ _MAX_PATH ];
	char szSapperSound[ _MAX_PATH ];
};

#endif // TF_OBJ_SAPPER_H
