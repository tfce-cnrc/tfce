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
constexpr float SYRINGE_GRAVITY		= 0.3f;

// Syringes launch fast and slow down to a cruising speed
constexpr float SYRINGE_VELOCITY_START	= 1400.0f;
constexpr float SYRINGE_VELOCITY_END	= 900.0f;
constexpr float SYRINGE_SLOWDOWN_TIME	= 1.0f;

// Same for the server projectile and the one clients see
#define SYRINGE_SOLID_MASK		( MASK_SOLID | CONTENTS_HITBOX | CONTENTS_REDTEAM | CONTENTS_BLUETEAM )
#define SYRINGE_HULL_MINS		Vector( -1.0f, -1.0f, -1.0f )
#define SYRINGE_HULL_MAXS		Vector( 1.0f, 1.0f, 1.0f )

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
		flVelocity = pLauncher->GetTFWpnData().GetProjectileSpeed( flVelocity );
		CALL_ATTRIB_HOOK_FLOAT_ON_OTHER( pLauncher, flVelocity, mult_projectile_speed );
	}

	return CTFBaseProjectile::Create( "tf_projectile_syringe", vecOrigin, vecAngles, pOwner, flVelocity, g_sModelIndexSyringe, SYRINGE_DISPATCH_EFFECT, pScorer, bCritical );
}

#ifdef GAME_DLL
//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CTFProjectile_Syringe::CTFProjectile_Syringe()
{
	m_nMovementTicks = 0;
	m_flSpeedScale = 1.f;
}

//-----------------------------------------------------------------------------
// Purpose: Slow down to cruising speed. Counts simulated ticks, because the time a
//			player fires at isn't the server's simulation time. The client's
//			syringe matches this, see C_LocalTempEntity::SimulateMovementTick.
//-----------------------------------------------------------------------------
void CTFProjectile_Syringe::PhysicsSimulate( void )
{
	if ( m_nSimulationTick != gpGlobals->tickcount )
	{
		float flSpeedScale = RemapValClamped( TICKS_TO_TIME( m_nMovementTicks ), 0.f, SYRINGE_SLOWDOWN_TIME, 1.f, SYRINGE_VELOCITY_END / SYRINGE_VELOCITY_START );
		SetAbsVelocity( GetAbsVelocity() * ( flSpeedScale / m_flSpeedScale ) );
		m_flSpeedScale = flSpeedScale;
		m_nMovementTicks++;
	}

	BaseClass::PhysicsSimulate();
}
#endif

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
unsigned int CTFProjectile_Syringe::PhysicsSolidMaskForEntity( void ) const
{ 
	return SYRINGE_SOLID_MASK;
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
// Purpose: For Synrgine Projectiles, Add effects
//-----------------------------------------------------------------------------
void ClientsideProjectileSyringeCallback( const CEffectData &data )
{
	// Get the syringe and add it to the client entity list, so we can attach a particle system to it.
	auto *pPlayer = dynamic_cast<C_TFPlayer*>( ClientEntityList().GetBaseEntityFromHandle( data.m_hEntity ) );
	if ( pPlayer )
	{
		C_LocalTempEntity *pSyringe = ClientsideProjectileCallback( data, SYRINGE_GRAVITY, nullptr, false );
		if ( pSyringe )
		{
			CAttribute_String attrParticleName;
			
			pSyringe->m_nSkin = ( pPlayer->GetTeamNumber() == TF_TEAM_RED ) ? 0 : 1;
			bool bCritical = ( ( data.m_nDamageType & DMG_CRITICAL ) != 0 );
			GetSyringeTrailParticleName( pPlayer, &attrParticleName, bCritical );

			pSyringe->AddParticleEffect( attrParticleName.value().c_str() );
			pSyringe->AddEffects( EF_NOSHADOW );
			pSyringe->SetCollisionHull( SYRINGE_HULL_MINS, SYRINGE_HULL_MAXS, SYRINGE_SOLID_MASK, COLLISION_GROUP_PROJECTILE );
			pSyringe->StartTickMovement( SYRINGE_SLOWDOWN_TIME, SYRINGE_VELOCITY_END / SYRINGE_VELOCITY_START );
		}
	}
}

DECLARE_CLIENT_EFFECT( SYRINGE_DISPATCH_EFFECT, ClientsideProjectileSyringeCallback );

#endif
