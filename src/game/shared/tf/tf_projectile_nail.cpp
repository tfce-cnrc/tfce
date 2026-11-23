//========= Copyright Valve Corporation, All rights reserved. ============//
//
// TF Nail
//
//=============================================================================
#include "cbase.h"
#include "tf_projectile_nail.h"
#include "tf_gamerules.h"

#ifdef CLIENT_DLL
#include "c_basetempentity.h"
#include "c_te_legacytempents.h"
#include "c_te_effect_dispatch.h"
#include "input.h"
#include "c_tf_player.h"
#include "cliententitylist.h"
#endif

#ifdef GAME_DLL
#include "tf_player.h"
#endif


//=============================================================================
//
// TF Syringe Projectile functions (Server specific).
//
#define SYRINGE_MODEL				"models/weapons/w_models/w_syringe_proj.mdl"
#define SYRINGE_DISPATCH_EFFECT		"ClientProjectile_Syringe"

LINK_ENTITY_TO_CLASS( tf_projectile_syringe, CTFProjectile_Syringe );
PRECACHE_REGISTER( tf_projectile_syringe );


short g_sModelIndexSyringe;
void PrecacheSyringe(void *pUser)
{
	g_sModelIndexSyringe = modelinfo->GetModelIndex( SYRINGE_MODEL );
}

PRECACHE_REGISTER_FN(PrecacheSyringe);

//-----------------------------------------------------------------------------
// CTFProjectile_Syringe
//-----------------------------------------------------------------------------
#define SYRINGE_GRAVITY		0.3f

// Syringes launch fast and slow down to a cruising speed
#define SYRINGE_VELOCITY_START	1400.0f
#define SYRINGE_VELOCITY_END	900.0f
#define SYRINGE_SLOWDOWN_TIME	1.0f

//-----------------------------------------------------------------------------
// Purpose: Fraction of the launch speed a syringe moves at after flying for flAge seconds
//-----------------------------------------------------------------------------
static float GetSyringeSpeedScale( float flAge )
{
	return RemapValClamped( flAge, 0.f, SYRINGE_SLOWDOWN_TIME, 1.f, SYRINGE_VELOCITY_END / SYRINGE_VELOCITY_START );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CTFBaseProjectile *CTFProjectile_Syringe::Create( 
	const Vector &vecOrigin, 
	const QAngle &vecAngles, 
	CTFWeaponBaseGun *pLauncher /*= NULL*/,
	CBaseEntity *pOwner /*= NULL*/, 
	CBaseEntity *pScorer /*= NULL*/, 
	bool bCritical /*= false */
) {
	float flVelocity = SYRINGE_VELOCITY_START;
	if ( pLauncher )
	{
		CALL_ATTRIB_HOOK_FLOAT_ON_OTHER( pLauncher, flVelocity, mult_projectile_speed );
	}

	CTFBaseProjectile *pProjectile = CTFBaseProjectile::Create( "tf_projectile_syringe", vecOrigin, vecAngles, pOwner, flVelocity, g_sModelIndexSyringe, SYRINGE_DISPATCH_EFFECT, pScorer, bCritical );

#ifdef GAME_DLL
	CTFProjectile_Syringe *pSyringe = dynamic_cast< CTFProjectile_Syringe* >( pProjectile );
	if ( pSyringe )
	{
		pSyringe->StartSlowdown();
	}
#endif

	return pProjectile;
}

#ifdef GAME_DLL
//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFProjectile_Syringe::StartSlowdown( void )
{
	m_flSlowdownStartTime = gpGlobals->curtime;
	m_flSpeedScale = 1.f;
	SetContextThink( &CTFProjectile_Syringe::SlowdownThink, gpGlobals->curtime, "SyringeSlowdownThink" );
}

//-----------------------------------------------------------------------------
// Purpose: Slow down to cruising speed, matching ClientsideProjectileSyringeCallback
//-----------------------------------------------------------------------------
void CTFProjectile_Syringe::SlowdownThink( void )
{
	float flAge = gpGlobals->curtime - m_flSlowdownStartTime;
	float flSpeedScale = GetSyringeSpeedScale( flAge );
	SetAbsVelocity( GetAbsVelocity() * ( flSpeedScale / m_flSpeedScale ) );
	m_flSpeedScale = flSpeedScale;

	if ( flAge < SYRINGE_SLOWDOWN_TIME )
	{
		SetContextThink( &CTFProjectile_Syringe::SlowdownThink, gpGlobals->curtime + TICK_INTERVAL, "SyringeSlowdownThink" );
	}
}
#endif

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
unsigned int CTFProjectile_Syringe::PhysicsSolidMaskForEntity( void ) const
{ 
	return BaseClass::PhysicsSolidMaskForEntity() | CONTENTS_REDTEAM | CONTENTS_BLUETEAM;
}

//-----------------------------------------------------------------------------
float CTFProjectile_Syringe::GetGravity( void )
{
	return SYRINGE_GRAVITY;
}


#ifdef CLIENT_DLL

//-----------------------------------------------------------------------------
void GetSyringeTrailParticleName( CTFPlayer *pPlayer, CAttribute_String *attrParticleName, bool bCritical )
{
	int iTeamNumber = TF_TEAM_RED;	
	if ( pPlayer )
	{
		iTeamNumber = pPlayer->GetTeamNumber();
		CTFWeaponBase *pWeapon = pPlayer->GetActiveTFWeapon();
		if ( pWeapon )
		{
			static CSchemaAttributeDefHandle pAttrDef_ParticleName( "projectile particle name" );
			CEconItemView *pItem = pWeapon->GetAttributeContainer()->GetItem();
			if ( pAttrDef_ParticleName && pItem )
			{
				if ( pItem->FindAttribute( pAttrDef_ParticleName, attrParticleName ) )
				{
					const char * pParticleName = attrParticleName->value().c_str();
					if ( iTeamNumber == TF_TEAM_BLUE && V_stristr( pParticleName, "_teamcolor_red" ))
					{
						static char pBlue[256];
						V_StrSubst( attrParticleName->value().c_str(), "_teamcolor_red", "_teamcolor_blue", pBlue, 256 );
						attrParticleName->set_value( pBlue );
					}
					return;
				}
			}
		}
	}
	
	if ( iTeamNumber == TF_TEAM_BLUE )
	{
		attrParticleName->set_value( bCritical ? "nailtrails_medic_blue_crit" : "nailtrails_medic_blue" );
	}
	else
	{
		attrParticleName->set_value( bCritical ? "nailtrails_medic_red_crit" : "nailtrails_medic_red" );
	}
	return;
}

//-----------------------------------------------------------------------------
// Purpose: Slows client side syringes down the same way the server does
//-----------------------------------------------------------------------------
class CSyringeSlowdownSystem : public CAutoGameSystemPerFrame
{
public:
	CSyringeSlowdownSystem() : CAutoGameSystemPerFrame( "CSyringeSlowdownSystem" ) {}

	void AddSyringe( C_LocalTempEntity *pSyringe )
	{
		int i = m_Syringes.AddToTail();
		m_Syringes[i].m_hSyringe = pSyringe->GetRefEHandle();
		m_Syringes[i].m_flStartTime = gpGlobals->curtime;
		m_Syringes[i].m_flSpeedScale = 1.f;
	}

	virtual void Update( float frametime ) OVERRIDE
	{
		FOR_EACH_VEC_BACK( m_Syringes, i )
		{
			SyringeSlowdown_t &syringe = m_Syringes[i];

			// The handle goes stale once the temp entity is freed
			C_LocalTempEntity *pSyringe = static_cast< C_LocalTempEntity* >( ClientEntityList().GetBaseEntityFromHandle( syringe.m_hSyringe ) );
			if ( !pSyringe )
			{
				m_Syringes.FastRemove( i );
				continue;
			}

			float flAge = gpGlobals->curtime - syringe.m_flStartTime;
			float flSpeedScale = GetSyringeSpeedScale( flAge );
			pSyringe->SetVelocity( pSyringe->GetVelocity() * ( flSpeedScale / syringe.m_flSpeedScale ) );
			syringe.m_flSpeedScale = flSpeedScale;

			if ( flAge >= SYRINGE_SLOWDOWN_TIME )
			{
				m_Syringes.FastRemove( i );
			}
		}
	}

	virtual void LevelShutdownPreEntity() OVERRIDE
	{
		m_Syringes.Purge();
	}

private:
	struct SyringeSlowdown_t
	{
		CBaseHandle m_hSyringe;
		float m_flStartTime;
		float m_flSpeedScale;
	};

	CUtlVector< SyringeSlowdown_t > m_Syringes;
};

static CSyringeSlowdownSystem s_SyringeSlowdownSystem;

//-----------------------------------------------------------------------------
// Purpose: For Synrgine Projectiles, Add effects
//-----------------------------------------------------------------------------
void ClientsideProjectileSyringeCallback( const CEffectData &data )
{
	// Get the syringe and add it to the client entity list, so we can attach a particle system to it.
	C_TFPlayer *pPlayer = dynamic_cast<C_TFPlayer*>( ClientEntityList().GetBaseEntityFromHandle( data.m_hEntity ) );
	if ( pPlayer )
	{
		C_LocalTempEntity *pSyringe = ClientsideProjectileCallback( data, SYRINGE_GRAVITY );
		if ( pSyringe )
		{
			CAttribute_String attrParticleName;
			
			pSyringe->m_nSkin = ( pPlayer->GetTeamNumber() == TF_TEAM_RED ) ? 0 : 1;
			bool bCritical = ( ( data.m_nDamageType & DMG_CRITICAL ) != 0 );
			GetSyringeTrailParticleName( pPlayer, &attrParticleName, bCritical );

			pSyringe->AddParticleEffect( attrParticleName.value().c_str() );
			pSyringe->AddEffects( EF_NOSHADOW );
			pSyringe->flags |= FTENT_USEFASTCOLLISIONS;

			// Only track syringes the client entity list knows about, which GetRefEHandle relies on
			if ( pSyringe->flags & FTENT_CLIENTSIDEPARTICLES )
			{
				s_SyringeSlowdownSystem.AddSyringe( pSyringe );
			}
		}
	}
}

DECLARE_CLIENT_EFFECT( SYRINGE_DISPATCH_EFFECT, ClientsideProjectileSyringeCallback );

#endif
