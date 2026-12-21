//
// Purpose: A command that writes the effective stats of every weapon to a file,
//			for checking changes to weapon data and to the code that uses it.
//
//=============================================================================

#include "cbase.h"
#include "tf_player.h"
#include "tf_item_schema.h"
#include "tf_weaponbase_gun.h"
#include "tf_weaponbase_melee.h"
#include "tf_weaponbase_rocket.h"
#include "tf_weaponbase_grenadeproj.h"
#include "tf_weapon_flamethrower.h"
#include "tf_weapon_medigun.h"
#include "tf_weapon_minigun.h"
#include "tf_weapon_sniperrifle.h"
#include "tf_weapon_pipebomblauncher.h"
#include "tf_weapon_grenade_pipebomb.h"
#include "filesystem.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
// Purpose: Fires a projectile and writes what it's like
//-----------------------------------------------------------------------------
static void DumpProjectile( CTFPlayer *pPlayer, CTFWeaponBaseGun *pGun, CUtlBuffer &bufOutput )
{
	// Launch speeds are slightly random
	RandomSeed( 0 );
	CBaseEntity *pProjectile = pGun->FireProjectile( pPlayer );
	if ( !pProjectile )
		return;

	bufOutput.Printf( " | %s speed %.1f gravity %.3f", pProjectile->GetClassname(), pProjectile->GetAbsVelocity().Length(), pProjectile->GetGravity() );

	if ( auto *pRocket = dynamic_cast< CTFBaseRocket * >( pProjectile ) )
	{
		bufOutput.Printf( " damage %.3f radius %.3f", pRocket->GetDamage(), pRocket->GetRadius() );
	}
	else if ( auto *pGrenade = dynamic_cast< CTFWeaponBaseGrenadeProj * >( pProjectile ) )
	{
		// Without the ramp up of stickybombs in the air
		auto *pPipebomb = dynamic_cast< CTFGrenadePipebombProjectile * >( pGrenade );
		if ( pPipebomb )
		{
			pPipebomb->m_bTouched = true;
			bufOutput.Printf( " arm time %.3f", pPipebomb->GetLiveTime() );
		}

		Vector vecVelocity( 0, 0, 0 );
		if ( pGrenade->VPhysicsGetObject() )
		{
			pGrenade->VPhysicsGetObject()->GetVelocity( &vecVelocity, nullptr );
		}
		bufOutput.Printf( " physics speed %.1f damage %.3f radius %.3f", vecVelocity.Length(), pGrenade->GetDamage(), pGrenade->GetDamageRadius() );
	}

	UTIL_Remove( pProjectile );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
static void DumpWeapon( CTFPlayer *pPlayer, CTFWeaponBase *pWeapon, CUtlBuffer &bufOutput )
{
	const WeaponData_t &data = pWeapon->GetTFWpnData().GetWeaponData( TF_WEAPON_PRIMARY_MODE );

	float flReloadTime = data.m_flTimeReload;
	CALL_ATTRIB_HOOK_FLOAT_ON_OTHER( pWeapon, flReloadTime, mult_reload_time );
	CALL_ATTRIB_HOOK_FLOAT_ON_OTHER( pWeapon, flReloadTime, mult_reload_time_hidden );
	CALL_ATTRIB_HOOK_FLOAT_ON_OTHER( pWeapon, flReloadTime, fast_reload );

	bufOutput.Printf( " | health %d speed %.1f ammo %d %d", pPlayer->GetMaxHealth(), pPlayer->MaxSpeed(), pPlayer->GetMaxAmmo( TF_AMMO_PRIMARY ), pPlayer->GetMaxAmmo( TF_AMMO_SECONDARY ) );
	bufOutput.Printf( " | clip %d fire delay %.4f reload %.4f", pWeapon->GetMaxClip1(), pWeapon->ApplyFireDelay( data.m_flTimeFireDelay ), flReloadTime );

	if ( auto *pMelee = dynamic_cast< CTFWeaponBaseMelee * >( pWeapon ) )
	{
		int iDamageType = pMelee->GetDamageType();
		int iCustomDamage = 0;
		bufOutput.Printf( " | melee damage %.3f smack %.3f %.3f", pMelee->GetMeleeDamage( pPlayer, &iDamageType, &iCustomDamage ), pMelee->GetSmackTime( TF_WEAPON_PRIMARY_MODE ) - gpGlobals->curtime, pMelee->GetSmackTime( TF_WEAPON_SECONDARY_MODE ) - gpGlobals->curtime );
	}

	if ( auto *pMedigun = dynamic_cast< CWeaponMedigun * >( pWeapon ) )
	{
		bufOutput.Printf( " | heal rate %.3f", pMedigun->GetHealRate() );
		return;
	}

	if ( auto *pMinigun = dynamic_cast< CTFMinigun * >( pWeapon ) )
	{
		bufOutput.Printf( " | spin up %.4f", pMinigun->GetSpinUpTime() );
	}

	auto *pGun = dynamic_cast< CTFWeaponBaseGun * >( pWeapon );
	if ( !pGun )
		return;

	float flBulletsPerShot = data.m_nBulletsPerShot;
	CALL_ATTRIB_HOOK_FLOAT_ON_OTHER( pWeapon, flBulletsPerShot, mult_bullets_per_shot );
	int iProjectile = 0;
	CALL_ATTRIB_HOOK_INT_ON_OTHER( pWeapon, iProjectile, override_projectile_type );
	if ( iProjectile == 0 )
	{
		iProjectile = pGun->GetWeaponProjectileType();
	}

	bufOutput.Printf( " | damage %.3f bullets %.2f spread %.5f ammo per shot %d projectile %d", pGun->GetProjectileDamage(), flBulletsPerShot, pGun->GetWeaponSpread(), pGun->GetAmmoPerShot(), iProjectile );

	auto *pLauncher = dynamic_cast< CTFPipebombLauncher * >( pWeapon );
	if ( pLauncher )
	{
		bufOutput.Printf( " | charge time %.3f", pLauncher->GetChargeMaxTime() );
	}

	// Hooks and spells need more than being fired
	if ( iProjectile != TF_PROJECTILE_BULLET && iProjectile != TF_PROJECTILE_NONE && iProjectile != TF_PROJECTILE_GRAPPLINGHOOK && pGun->GetWeaponID() != TF_WEAPON_SPELLBOOK )
	{
		DumpProjectile( pPlayer, pGun, bufOutput );
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CON_COMMAND_F( item_dump_weapon_stats, "Writes the effective stats of every weapon to a file, for diffs. Respawns you as every class. Can give every weapon an attribute first, like an upgrade does. Format: item_dump_weapon_stats <filename> [<attribute name> <value>]", FCVAR_CHEAT )
{
	CTFPlayer *pPlayer = ToTFPlayer( UTIL_GetCommandClient() );
	if ( !pPlayer || ( args.ArgC() != 2 && args.ArgC() != 4 ) )
	{
		Msg( "Usage: item_dump_weapon_stats <filename> [<attribute name> <value>]\n" );
		return;
	}

	const CEconItemAttributeDefinition *pAttrDef = args.ArgC() == 4 ? GetItemSchema()->GetAttributeDefinitionByName( args[2] ) : nullptr;
	if ( args.ArgC() == 4 && !pAttrDef )
	{
		Msg( "Unknown attribute \"%s\"\n", args[2] );
		return;
	}

	CUtlBuffer bufOutput( 0, 0, CUtlBuffer::TEXT_BUFFER );

	const auto &mapItems = GetItemSchema()->GetSortedItemDefinitionMap();
	for ( int iClass = TF_FIRST_NORMAL_CLASS; iClass < TF_LAST_NORMAL_CLASS; ++iClass )
	{
		pPlayer->SetDesiredPlayerClassIndex( iClass );
		pPlayer->ForceRespawn();

		FOR_EACH_MAP( mapItems, i )
		{
			const auto *pItemDef = static_cast< const CTFItemDefinition * >( mapItems[i] );
			const char *pszItemClass = pItemDef->GetItemClass();
			if ( !pszItemClass || !pItemDef->CanBeUsedByClass( iClass ) || !( StringHasPrefix( pszItemClass, "tf_weapon_" ) || !V_stricmp( pszItemClass, "saxxy" ) ) )
				continue;

			// These need more than their item
			if ( !V_stricmp( pszItemClass, "tf_weapon_builder" ) || !V_stricmp( pszItemClass, "tf_weapon_sapper" ) || !V_stricmp( pszItemClass, "tf_weapon_invis" ) )
				continue;

			CEconItemView item;
			item.Init( pItemDef->GetDefinitionIndex(), 1 );
			if ( !item.IsValid() )
				continue;

			pPlayer->RemoveAllWeapons();
			auto *pWeapon = dynamic_cast< CTFWeaponBase * >( pPlayer->GiveNamedItem( pszItemClass, 0, &item ) );
			if ( !pWeapon )
				continue;

			// Some weapons aren't picked up by touch
			if ( pWeapon->GetOwner() != pPlayer )
			{
				pPlayer->Weapon_Equip( pWeapon );
			}
			if ( pAttrDef )
			{
				pWeapon->GetAttributeContainer()->GetItem()->GetAttributeList()->SetRuntimeAttributeValue( pAttrDef, V_atof( args[3] ) );
				pWeapon->GetAttributeContainer()->OnAttributeValuesChanged();
			}
			pPlayer->Weapon_Switch( pWeapon );

			bufOutput.Printf( "%s %d %s %s", GetPlayerClassName( iClass ), pItemDef->GetDefinitionIndex(), pItemDef->GetDefinitionName(), pWeapon->GetClassname() );
			DumpWeapon( pPlayer, pWeapon, bufOutput );
			bufOutput.Printf( "\n" );
		}
	}

	pPlayer->ForceRespawn();

	if ( g_pFullFileSystem->WriteFile( args[1], "MOD", bufOutput ) )
	{
		Msg( "Wrote the weapon stats to %s\n", args[1] );
	}
	else
	{
		Warning( "Couldn't write %s\n", args[1] );
	}
}
