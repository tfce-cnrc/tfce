//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================

#ifndef C_TF_PROJECTILE_ARROW_H
#define C_TF_PROJECTILE_ARROW_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_weaponbase_rocket.h"

#define CTFProjectile_Arrow C_TFProjectile_Arrow

//-----------------------------------------------------------------------------
// Purpose: Arrow projectile.
//-----------------------------------------------------------------------------
class C_TFProjectile_Arrow : public C_TFBaseRocket
{
	DECLARE_CLASS( C_TFProjectile_Arrow, C_TFBaseRocket );

public:

	DECLARE_NETWORKCLASS();

	C_TFProjectile_Arrow();
	~C_TFProjectile_Arrow();
	
	void	OnDataChanged( DataUpdateType_t updateType ) override;
	void	NotifyBoneAttached( C_BaseAnimating* attachTarget ) override;
	void	ClientThink( void ) override;

	void			CheckNearMiss( void );

	void			CreateCritTrail( void );

	void			SetLifeTime( float flLifetime ) { m_flLifeTime = flLifetime; }

private:

	float			m_fAttachTime;
	float			m_nextNearMissCheck;
	bool			m_bNearMiss;
	bool			m_bArrowAlight;
	bool			m_bCritical;
	CNewParticleEffect	*m_pCritEffect;
	int				m_iCachedDeflect;

	float			m_flLifeTime;

	CNetworkVar( int, m_iProjectileType );
};

//-----------------------------------------------------------------------------
// Purpose: Arrow projectile.
//-----------------------------------------------------------------------------
class C_TFProjectile_HealingBolt : public C_TFProjectile_Arrow
{
	DECLARE_CLASS( C_TFProjectile_HealingBolt, C_TFProjectile_Arrow );

	void	OnDataChanged( DataUpdateType_t updateType ) override;

public:

	DECLARE_NETWORKCLASS();
};

//-----------------------------------------------------------------------------
// Purpose: Grappling Hook projectile.
//-----------------------------------------------------------------------------
class C_TFProjectile_GrapplingHook : public C_TFProjectile_Arrow
{
	DECLARE_CLASS( C_TFProjectile_GrapplingHook, C_TFProjectile_Arrow );
public:
	DECLARE_NETWORKCLASS();

	void	OnDataChanged( DataUpdateType_t updateType ) override;
	void	UpdateOnRemove() override;
	void	ClientThink() override;
private:
	void UpdateRope();
	void RemoveRope();

	CHandle< C_RopeKeyframe > m_hRope;
};

#endif // C_TF_PROJECTILE_ARROW_H
