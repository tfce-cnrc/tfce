//========= Copyright Valve Corporation, All rights reserved. ============//
//
//  
//
//=============================================================================
#include "cbase.h"
#include "tf_fx_shared.h"
#include "tf_weaponbase.h"
#include "tf_weapon_schema_data.h"
#include "takedamageinfo.h"
#include "tf_gamerules.h"
#include "tf_spread_pattern.h"

// Client specific.
#ifdef CLIENT_DLL
#include "fx_impact.h"
// Server specific.
#else
#include "tf_fx.h"
#include "ilagcompensationmanager.h"
#include "tf_passtime_logic.h"
#endif

ConVar tf_weaponspreads_type( "tf_weaponspreads_type", "2", FCVAR_REPLICATED | FCVAR_NOTIFY,
	"0 - Weapons that fire multiple pellets per shot will use a random pattern distribution.\n"
	"1 - Weapons that fire multiple pellets per shot will use a fixed pattern pellet distribution.\n"
	"2 - Weapons that fire multiple pellets per shot will use a uniformly discrete random pellet distribution.",
	true, WEAPON_SPREAD_RANDOM, true, WEAPON_SPREAD_COUNT - 1 );
ConVar tf_weaponspreads_shape( "tf_weaponspreads_shape", "1", FCVAR_REPLICATED | FCVAR_NOTIFY, "Shape of the pellet distribution. 0 = square, 1 = disk.", true, 0.f, true, 1.f );
ConVar tf_weaponspreads_jitter( "tf_weaponspreads_jitter", "0", FCVAR_REPLICATED | FCVAR_NOTIFY, "Random per-pellet offset, in unit spread, added to fixed and uniformly discrete random pellet distribution.", true, 0.f, true, 1.f );

// Client specific.
#ifdef CLIENT_DLL

class CGroupedSound
{
public:
	string_t	m_SoundName;
	Vector		m_vecPos;
};

CUtlVector<CGroupedSound> g_aGroupedSounds;

//-----------------------------------------------------------------------------
// Purpose: Called by the ImpactSound function.
//-----------------------------------------------------------------------------
void ImpactSoundGroup( const char *pSoundName, const Vector &vecEndPos )
{
	int iSound = 0;

	// Don't play the sound if it's too close to another impact sound.
	for ( iSound = 0; iSound < g_aGroupedSounds.Count(); ++iSound )
	{
		CGroupedSound *pSound = &g_aGroupedSounds[iSound];
		if ( pSound )
		{
			if ( vecEndPos.DistToSqr( pSound->m_vecPos ) < ( 300.0f * 300.0f ) )
			{
				if ( Q_stricmp( pSound->m_SoundName, pSoundName ) == 0 )
					return;
			}
		}
	}

	// Ok, play the sound and add it to the list.
	CLocalPlayerFilter filter;
	C_BaseEntity::EmitSound( filter, NULL, pSoundName, &vecEndPos );

	iSound = g_aGroupedSounds.AddToTail();
	g_aGroupedSounds[iSound].m_SoundName = pSoundName;
	g_aGroupedSounds[iSound].m_vecPos = vecEndPos;
}

//-----------------------------------------------------------------------------
// Purpose: This is a cheap ripoff from CBaseCombatWeapon::WeaponSound().
//-----------------------------------------------------------------------------
void FX_WeaponSound( int iPlayer, WeaponSound_t soundType, const Vector &vecOrigin, CTFWeaponInfo *pWeaponInfo )
{
	// If we have some sounds from the weapon classname.txt file, play a random one of them
	const char *pShootSound = pWeaponInfo->aShootSounds[soundType]; 
	if ( !pShootSound || !pShootSound[0] )
		return;

	CBroadcastRecipientFilter filter; 
	if ( !te->CanPredict() )
		return;

	CBaseEntity::EmitSound( filter, iPlayer, pShootSound, &vecOrigin ); 
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void StartGroupingSounds()
{
	Assert( g_aGroupedSounds.Count() == 0 );
	SetImpactSoundRoute( ImpactSoundGroup );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void EndGroupingSounds()
{
	g_aGroupedSounds.Purge();
	SetImpactSoundRoute( NULL );
}

// Server specific.
#else

// Server doesn't play sounds.
void FX_WeaponSound ( int iPlayer, WeaponSound_t soundType, const Vector &vecOrigin, CTFWeaponInfo *pWeaponInfo ) {}
void StartGroupingSounds() {}
void EndGroupingSounds() {}

#endif

// 10, Square
Vector g_vecFixedWpnSpreadPellets[] = 
{
	Vector( 0,0,0 ),	// First pellet goes down the middle
	Vector( 1,0,0 ),	
	Vector( -1,0,0 ),	
	Vector( 0,-1,0 ),	
	Vector( 0,1,0 ),	
	Vector( 0.85,-0.85,0 ),	
	Vector( 0.85,0.85,0 ),	
	Vector( -0.85,-0.85,0 ),	
	Vector( -0.85,0.85,0 ),	
	Vector( 0,0,0 ),	// last pellet goes down the middle as well to reward fine aim
};

// 15, Rectangle - slight noise applied below (+/- 0.07)
Vector g_vecFixedWpnSpreadPelletsWideLarge[] =
{
	Vector( 0.f, 0.f, 0.f ),
	Vector( -0.5f, 0.f, 0.f ),
	Vector( -1.f, 0.f, 0.f ),
	Vector( 0.5f, 0.f, 0.f ),
	Vector( 1.f, 0.f, 0.f ),

	Vector( 0.f, 0.5f, 0.f ),
	Vector( -0.5f, 0.5f, 0.f ),
	Vector( -1.f, 0.5f, 0.f ),
	Vector( 0.5f, 0.5f, 0.f ),
	Vector( 1.f, 0.5f, 0.f ),

	Vector( 0.f, -0.5f, 0.f ),
	Vector( -0.5f, -0.5f, 0.f ),
	Vector( -1.f, -0.5f, 0.f ),
	Vector( 0.5f, -0.5f, 0.f ),
	Vector( 1.f, -0.5f, 0.f ),

// 	Vector( 0.f, 0.f, 0.f ),
// 	Vector( 0.25f, 0.f, 0.f ),
// 	Vector( -0.25f, 0.f, 0.f ),
// 	Vector( 0.f, -0.25f, 0.f ),
// 	Vector( 0.f, 0.25f, 0.f ),
};

//-----------------------------------------------------------------------------
// Purpose: This runs on both the client and the server.  On the server, it 
// only does the damage calculations.  On the client, it does all the effects.
//-----------------------------------------------------------------------------
void FX_FireBullets( CTFWeaponBase *pWpn, int iPlayer, const Vector &vecOrigin, const QAngle &vecAngles,
					 int iWeapon, int iMode, int iSeed, float flSpread, float flDamage /* = -1.0f */, bool bCritical /* = false*/ )
{
	// Get the weapon information.
	const char *pszWeaponAlias = WeaponIdToAlias( iWeapon );
	if ( !pszWeaponAlias )
	{
		DevMsg( 1, "FX_FireBullets: weapon alias for ID %i not found\n", iWeapon );
		return;
	}

	bool bDoEffects = false;

#ifdef CLIENT_DLL
	C_TFPlayer *pPlayer = ToTFPlayer( ClientEntityList().GetBaseEntity( iPlayer ) );
#else
	CTFPlayer *pPlayer = ToTFPlayer( UTIL_PlayerByIndex( iPlayer ) );
#endif
	if ( !pPlayer )
		return;

	// The data of the weapon that fired, which has its item's changes. Other clients
	// only get the weapon ID, so they look for the player's weapon of that ID.
	CTFWeaponBase *pFiringWeapon = pWpn ? pWpn : pPlayer->Weapon_OwnsThisID( iWeapon );
	const CTFWeaponInfo *pWeaponInfo = pFiringWeapon ? &pFiringWeapon->GetTFWpnData() : TF_GetWeaponInfo( pszWeaponAlias );
	if ( !pWeaponInfo )
	{
		DevMsg( 1, "FX_FireBullets: no weapon data for weapon %s\n", pszWeaponAlias );
		return;
	}

// Client specific.
#ifdef CLIENT_DLL
	bDoEffects = true;

	// The minigun has custom sound & animation code to deal with its windup/down.
	if ( !pPlayer->IsLocalPlayer() 
		&& iWeapon != TF_WEAPON_MINIGUN )
	{
		// Fire the animation event.
		if ( pPlayer && !pPlayer->IsDormant() )
		{
			if ( iMode == TF_WEAPON_PRIMARY_MODE )
			{
				pPlayer->m_PlayerAnimState->DoAnimationEvent( PLAYERANIMEVENT_ATTACK_PRIMARY );
			}
			else
			{
				pPlayer->m_PlayerAnimState->DoAnimationEvent( PLAYERANIMEVENT_ATTACK_SECONDARY );
			}
		}

		//FX_WeaponSound( pPlayer->entindex(), SINGLE, vecOrigin, pWeaponInfo );
	}

// Server specific.
#else
	// If this is server code, send the effect over to client as temp entity and 
	// dispatch one message for all the bullet impacts and sounds.
	TE_FireBullets( pPlayer->entindex(), vecOrigin, vecAngles, iWeapon, iMode, iSeed, flSpread, bCritical );

	// Let the player remember the usercmd he fired a weapon on. Assists in making decisions about lag compensation.
	pPlayer->NoteWeaponFired();

#endif

	// Fire bullets, calculate impacts & effects.
	StartGroupingSounds();

#if !defined (CLIENT_DLL)
	// Move other players back to history positions based on local player's lag
	lagcompensation->StartLagCompensation( pPlayer, pPlayer->GetCurrentCommand() );
	
	// PASSTIME custom lag compensation for the ball; see also tf_weapon_flamethrower.cpp
	// it would be better if all entities could opt-in to this, or a way for lagcompensation to handle non-players automatically
	if ( g_pPasstimeLogic && g_pPasstimeLogic->GetBall() )
	{
		g_pPasstimeLogic->GetBall()->StartLagCompensation( pPlayer, pPlayer->GetCurrentCommand() );
	}
#endif

	// Get the shooting angles.
	Vector vecShootForward, vecShootRight, vecShootUp;
	AngleVectors( vecAngles, &vecShootForward, &vecShootRight, &vecShootUp );

	// Initialize the static firing information.
	FireBulletsInfo_t fireInfo;
	fireInfo.m_vecSrc = vecOrigin;
	if ( flDamage < 0.0f )
	{
		fireInfo.m_flDamage = pWeaponInfo->GetWeaponData( iMode ).m_nDamage;
	}
	else
	{
		fireInfo.m_flDamage = flDamage;
	}
	fireInfo.m_flDistance = pWeaponInfo->GetWeaponData( iMode ).m_flRange;
	fireInfo.m_iShots = 1;
	fireInfo.m_vecSpread.Init( flSpread, flSpread, 0.0f );
	fireInfo.m_iAmmoType = pWeaponInfo->iAmmoType;

	// Ammo override
	int iModUseMetalOverride = 0;
	CALL_ATTRIB_HOOK_INT_ON_OTHER( pWpn, iModUseMetalOverride, mod_use_metal_ammo_type );
	if ( iModUseMetalOverride )
	{
		fireInfo.m_iAmmoType = TF_AMMO_METAL;
	}

	// Setup the bullet damage type & roll for crit.
	int	nDamageType	= DMG_GENERIC;
	int nCustomDamageType = TF_DMG_CUSTOM_NONE;
	CTFWeaponBase *pWeapon = pPlayer->GetActiveTFWeapon(); // FIXME: Should this be pWpn?
	if ( pWeapon )
	{
		nDamageType	= pWeapon->GetDamageType();
		if ( pWeapon->IsCurrentAttackACrit() || bCritical )
		{
			nDamageType |= DMG_CRITICAL;
		}

		nCustomDamageType = pWeapon->GetCustomDamageType();
	}

	if ( iWeapon != TF_WEAPON_MINIGUN )
	{
		fireInfo.m_iTracerFreq = 2;
	}

	// Reset multi-damage structures.
	ClearMultiDamage();

#if !defined (CLIENT_DLL)
	// If this weapon fires multiple projectiles per shot, and can penetrate multiple
	// targets, aggregate CTakeDamageInfo events and send them off as one event
	CDmgAccumulator *pDmgAccumulator = pWpn ? pWpn->GetDmgAccumulator() : NULL;
	if ( pDmgAccumulator )
	{
		pDmgAccumulator->Start();
	}
#endif // !CLIENT

	int nBulletsPerShot = pWeaponInfo->GetWeaponData( iMode ).m_nBulletsPerShot;
	if ( pWeapon )
	{
		CALL_ATTRIB_HOOK_FLOAT_ON_OTHER( pWeapon, nBulletsPerShot, mult_bullets_per_shot );
	}

	// The spread type and shape only apply to weapons that fire multiple pellets per shot.
	bool bPellets = ( nDamageType & DMG_BUCKSHOT ) && ( nBulletsPerShot > 1 );
	EWeaponSpreadType eSpreadType = bPellets ? GetWeaponSpreadType( pWpn ) : WEAPON_SPREAD_RANDOM;
	ESpreadDomain eSpreadDomain = tf_weaponspreads_shape.GetInt() == 1 ? SPREAD_DOMAIN_DISK : SPREAD_DOMAIN_SQUARE;
	float flSpreadJitter = tf_weaponspreads_jitter.GetFloat();

	// Default spread variance, and the variance of the first bullet after the first shot accuracy bonus.
	const float flDefaultVariance = 0.5f;
	float flFirstBulletVariance = flDefaultVariance;
	if ( pWpn )
	{
		bool bAccuracyBonus = false;
		float flTimeSinceLastShot = ( gpGlobals->curtime - pWpn->m_flLastFireTime );

		if ( nBulletsPerShot > 1 && flTimeSinceLastShot > 0.25f )
		{
			bAccuracyBonus = true;
		}
		else if ( nBulletsPerShot == 1 && flTimeSinceLastShot > 1.25f )
		{
			bAccuracyBonus = true;
		}

		if ( bAccuracyBonus )
		{
			float flMult = 0.f;

			// By default, all guns have perfect accuracy on the first shot (unless this attribute is present).
			CALL_ATTRIB_HOOK_FLOAT_ON_OTHER( pWpn, flMult, mult_spread_scale_first_shot );

			flFirstBulletVariance = flMult;
		}
	}

	// Uniformly discrete random spread: generate the whole pattern up front.
	Vector2D vecUniformSpread[TF_SPREAD_PATTERN_MAX_POINTS];
	int nUniformSpreadPoints = 0;
	if ( eSpreadType == WEAPON_SPREAD_UNIFORM )
	{
		nUniformSpreadPoints = MIN( nBulletsPerShot, TF_SPREAD_PATTERN_MAX_POINTS );

		// Use a seed distinct from the per-bullet seeds below, so the jitter is not correlated with the pattern.
		RandomSeed( iSeed ^ 0x5EED5EED );

		// With a perfectly accurate first shot, the first pellet goes down the middle and the rest spread around it.
		GenerateUniformSpreadPattern( vecUniformSpread, nUniformSpreadPoints, eSpreadDomain, flFirstBulletVariance == 0.f, flSpreadJitter );
	}

	for ( int iBullet = 0; iBullet < nBulletsPerShot; ++iBullet )
	{
		// Initialize random system with this seed.
		RandomSeed( iSeed );

		float flVariance = iBullet == 0 ? flFirstBulletVariance : flDefaultVariance;
		Vector2D vecSpread( 0.f, 0.f );

		switch ( eSpreadType )
		{
		case WEAPON_SPREAD_FIXED:
			// Preset patterns are the same for every spread shape.
			if ( nBulletsPerShot >= 15 )
			{
				int iSpread = iBullet % ARRAYSIZE( g_vecFixedWpnSpreadPelletsWideLarge );
				vecSpread.x = g_vecFixedWpnSpreadPelletsWideLarge[iSpread].x + random->RandomFloat( -0.07f, 0.07f );
				vecSpread.y = g_vecFixedWpnSpreadPelletsWideLarge[iSpread].y + random->RandomFloat( -0.07f, 0.07f );
			}
			else
			{
				int iSpread = iBullet % ARRAYSIZE( g_vecFixedWpnSpreadPellets );
				const float flScalar = 0.5f;
				vecSpread.x = g_vecFixedWpnSpreadPellets[iSpread].x * flScalar;
				vecSpread.y = g_vecFixedWpnSpreadPellets[iSpread].y * flScalar;
			}

			if ( flSpreadJitter > 0.f )
			{
				vecSpread.x += RandomFloat( -flSpreadJitter, flSpreadJitter );
				vecSpread.y += RandomFloat( -flSpreadJitter, flSpreadJitter );
			}
			break;

		case WEAPON_SPREAD_UNIFORM:
			// A first shot accuracy attribute narrows the first pellet the same way it does for random spread.
			// Jitter is applied by the generator, which keeps the pellets uniform and inside the domain.
			vecSpread = vecUniformSpread[iBullet % nUniformSpreadPoints] * ( flVariance / flDefaultVariance );
			break;

		default:
			if ( flVariance != 0.f )
			{
				// Pellets landing outside the spread shape are redrawn, so the
				// distribution keeps its shape inside the domain instead of
				// piling up on its edge. Give up and clamp after a few tries.
				const int nMaxRedraws = 8;
				for ( int iDraw = 0; iDraw <= nMaxRedraws; ++iDraw )
				{
					vecSpread.x = RandomFloat( -flVariance, flVariance ) + RandomFloat( -flVariance, flVariance );
					vecSpread.y = RandomFloat( -flVariance, flVariance ) + RandomFloat( -flVariance, flVariance );

					if ( !bPellets || IsInSpreadDomain( vecSpread, eSpreadDomain ) )
						break;
				}

				if ( bPellets )
				{
					ClampToSpreadDomain( vecSpread, eSpreadDomain );
				}
			}
			break;
		}

		float x = vecSpread.x;
		float y = vecSpread.y;

		// Initialize the variable firing information.
		fireInfo.m_vecDirShooting = vecShootForward + ( x *  flSpread * vecShootRight ) + ( y * flSpread * vecShootUp );
		fireInfo.m_vecDirShooting.NormalizeInPlace();
		fireInfo.m_bUseServerRandomSeed = pWpn && pWpn->UseServerRandomSeed();

		// Fire a bullet.
		pPlayer->FireBullet( pWpn, fireInfo, bDoEffects, nDamageType, nCustomDamageType );

		// Use new seed for next bullet.
		++iSeed; 
	}

#if !defined (CLIENT_DLL)
	if ( pDmgAccumulator )
	{
		pDmgAccumulator->Process();
	}
#endif	// !CLIENT

	// Apply damage if any.
	ApplyMultiDamage();

#if !defined (CLIENT_DLL)
	lagcompensation->FinishLagCompensation( pPlayer );

	// PASSTIME custom lag compensation for the ball; see also tf_weapon_flamethrower.cpp
	// it would be better if all entities could opt-in to this, or a way for lagcompensation to handle non-players automatically
	if ( g_pPasstimeLogic && g_pPasstimeLogic->GetBall() )
	{
		g_pPasstimeLogic->GetBall()->FinishLagCompensation( pPlayer );
	}
#endif

	EndGroupingSounds();
}

//-----------------------------------------------------------------------------
// Purpose: Should we make this a per-weapon property?
//-----------------------------------------------------------------------------
EWeaponSpreadType GetWeaponSpreadType( CTFWeaponBase *pWeapon /*= NULL*/ )
{
	if ( pWeapon )
	{
		int iFixedSpread = 0;
		CALL_ATTRIB_HOOK_INT_ON_OTHER( pWeapon, iFixedSpread, fixed_shot_pattern );
		if ( iFixedSpread )
			return WEAPON_SPREAD_FIXED;
	}

	return (EWeaponSpreadType)clamp( tf_weaponspreads_type.GetInt(), (int)WEAPON_SPREAD_RANDOM, (int)WEAPON_SPREAD_COUNT - 1 );
}
