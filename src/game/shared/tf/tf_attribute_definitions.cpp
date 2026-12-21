//
// Purpose: The game's attribute definitions.
//
//			Gameplay code applies these by class through the CALL_ATTRIB_HOOK
//			macros. Items that aren't weapons name them in their "static_attrs",
//			and MvM upgrades, population files and other sources give them to
//			items in game. Old names of definitions are the "attribute_aliases" of
//			the item schema.
//
//			Weapons give their behaviors in their "weapon_data" instead, by the
//			WeaponData() key of a definition. Definitions for numbers that weapons
//			have their own value of, like damage, have no key: see SWeaponParam.
//
//			Definitions keep their indices, which are networked and saved in
//			demos. An index may be left unused, but never reused for a
//			different attribute.
//
//=============================================================================

#include "cbase.h"
#include "econ_item_schema.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

constexpr SAttributeDefinitionInfo g_AttributeDefinitions[] =
{
	SAttributeDefinitionInfo( 2, "damage", "mult_dmg" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_POSITIVE, "#Attrib_DamageDone_Positive" }, { ATTRIB_EFFECT_NEGATIVE, "#Attrib_DamageDone_Negative" } ),
	SAttributeDefinitionInfo( 4, "clip size", "mult_clipsize" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_POSITIVE, "#Attrib_ClipSize_Positive" }, { ATTRIB_EFFECT_NEGATIVE, "#Attrib_ClipSize_Negative" } ),
	SAttributeDefinitionInfo( 6, "fire rate", "mult_postfiredelay" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_NEGATIVE, "#Attrib_FireRate_Negative" }, { ATTRIB_EFFECT_POSITIVE, "#Attrib_FireRate_Positive" } ),
	SAttributeDefinitionInfo( 8, "heal rate", "mult_medigun_healrate" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_POSITIVE, "#Attrib_HealRate_Positive" }, { ATTRIB_EFFECT_NEGATIVE, "#Attrib_HealRate_Negative" } ),
	SAttributeDefinitionInfo( 10, "ubercharge rate", "mult_medigun_uberchargerate" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_POSITIVE, "#Attrib_UberchargeRate_Positive" }, { ATTRIB_EFFECT_NEGATIVE, "#Attrib_UberchargeRate_Negative" } ),
	SAttributeDefinitionInfo( 11, "overheal amount", "mult_medigun_overheal_amount" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_POSITIVE, "#Attrib_OverhealAmount_Positive" }, { ATTRIB_EFFECT_NEGATIVE, "#Attrib_OverhealAmount_Negative" } )
		.WeaponData( "OverhealScale" ),
	SAttributeDefinitionInfo( 13, "overheal decay", "mult_medigun_overheal_decay" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_NEGATIVE, "#Attrib_OverhealDecay_Negative" }, { ATTRIB_EFFECT_POSITIVE, "#Attrib_OverhealDecay_Positive" } )
		.Exactly( 0.0f, { ATTRIB_EFFECT_POSITIVE, "#Attrib_OverhealDecay_Disabled" } ),
	SAttributeDefinitionInfo( 15, "crit mod disabled", "mult_crit_chance" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_CritChance_Disabled" )
		.ArmoryDesc( "no_crits" )
		.WeaponData( "RandomCritChanceScale" ),
	SAttributeDefinitionInfo( 16, "heal on hit for rapidfire", "add_onhit_addhealth" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Display( { ATTRIB_EFFECT_POSITIVE, "#Attrib_HealOnHit_Positive" }, { ATTRIB_EFFECT_NEGATIVE, "#Attrib_HealOnHit_Negative" } )
		.ArmoryDesc( "on_hit" )
		.WeaponData( "HealOnHitForRapidfire" ),
	SAttributeDefinitionInfo( 17, "add uber charge on hit", "add_onhit_ubercharge" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_AddUber_OnHit_Positive" )
		.ArmoryDesc( "on_hit" )
		.WeaponData( "UberchargeOnHit" ),
	SAttributeDefinitionInfo( 18, "medigun charge is crit boost", "set_charge_type" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_NEUTRAL )
		.Description( "#Attrib_Medigun_CritBoost" )
		.WeaponData( "MedigunChargeIsCritBoost" ),
	SAttributeDefinitionInfo( 19, "tmp dmgbuff on hit", "addperc_ondmgdone_tmpbuff" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_DamageDoneBonus_Positive" )
		.ArmoryDesc( "on_hit" ),
	SAttributeDefinitionInfo( 20, "crit vs burning players", "or_crit_vs_playercond" )
		.Format( ATTDESCFORM_VALUE_IS_OR )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_CritVsBurning" )
		.WeaponData( "CritVsBurningPlayers" ),
	SAttributeDefinitionInfo( 21, "dmg penalty vs nonburning", "mult_dmg_vs_nonburning" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_DmgPenaltyVsNonBurning" ),
	SAttributeDefinitionInfo( 22, "no crit vs nonburning", "set_nocrit_vs_nonburning" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_NoCritVsNonBurning" ),
	SAttributeDefinitionInfo( 24, "mod flamethrower back crit", "set_flamethrower_back_crit" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_ModFlamethrower_BackCrits" )
		.WeaponData( "FlamethrowerBackCrit" ),
	SAttributeDefinitionInfo( 25, "hidden secondary max ammo penalty", "mult_maxammo_secondary" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEUTRAL )
		.Description( "unused" )
		.Hidden()
		.WeaponData( "SecondaryAmmoScaleHidden" ),
	SAttributeDefinitionInfo( 26, "max health additive", "add_maxhealth" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Display( { ATTRIB_EFFECT_POSITIVE, "#Attrib_MaxHealth_Positive" }, { ATTRIB_EFFECT_NEGATIVE, "#Attrib_MaxHealth_Negative" } )
		.ArmoryDesc( "on_wearer" )
		.WeaponData( "MaxHealthBonus" ),
	SAttributeDefinitionInfo( 28, "crit mod disabled hidden", "mult_crit_chance" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_CritChance_Disabled" )
		.Hidden(),
	SAttributeDefinitionInfo( 30, "fists have radial buff", "set_weapon_mode" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_NEUTRAL )
		.Description( "#Attrib_FistsHaveRadialBuff" ),
	SAttributeDefinitionInfo( 31, "critboost on kill", "add_onkill_critboost_time" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_CritBoost_OnKill" )
		.ArmoryDesc( "on_kill" )
		.WeaponData( "CritBoostOnKill" ),
	SAttributeDefinitionInfo( 32, "slow enemy on hit", "mult_onhit_enemyspeed" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_Slow_Enemy_OnHit" )
		.ArmoryDesc( "on_hit" ),
	SAttributeDefinitionInfo( 33, "set cloak is feign death", "set_weapon_mode" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_NEUTRAL )
		.Description( "#Attrib_CloakIsFeignDeath" )
		.ArmoryDesc( "cloak_type" )
		.WeaponData( "CloakIsFeignDeath" ),
	SAttributeDefinitionInfo( 34, "mult cloak meter consume rate", "mult_cloak_meter_consume_rate" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_CloakMeterConsumeRate" ),
	SAttributeDefinitionInfo( 35, "mult cloak meter regen rate", "mult_cloak_meter_regen_rate" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_CloakMeterRegenRate" )
		.WeaponData( "CloakMeterRegenRate" ),
	SAttributeDefinitionInfo( 37, "hidden primary max ammo bonus", "mult_maxammo_primary" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "unused" )
		.Hidden()
		.WeaponData( "PrimaryAmmoScaleHidden" ),
	SAttributeDefinitionInfo( 38, "mod bat launches balls", "set_weapon_mode" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_BatLaunchesBalls" )
		.WeaponData( "BatLaunchesBalls" ),
	SAttributeDefinitionInfo( 42, "sniper no headshots", "set_weapon_mode" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_SniperNoHeadshots" )
		.WeaponData( "SniperNoHeadshots" ),
	SAttributeDefinitionInfo( 43, "scattergun no reload single", "set_scattergun_no_reload_single" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEUTRAL )
		.Description( "#Attrib_Scattergun_NoReloadSingle" )
		.Hidden()
		.WeaponData( "ScattergunNoReloadSingle" ),
	SAttributeDefinitionInfo( 44, "scattergun has knockback", "set_scattergun_has_knockback" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_Scattergun_HasKnockback" ),
	SAttributeDefinitionInfo( 45, "bullets per shot", "mult_bullets_per_shot" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_POSITIVE, "#Attrib_BulletsPerShot_Bonus" }, { ATTRIB_EFFECT_NEGATIVE, "#Attrib_BulletsPerShot_Penalty" } ),
	SAttributeDefinitionInfo( 46, "sniper zoom penalty", "mult_zoom_fov" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_SniperZoom_Penalty" ),
	SAttributeDefinitionInfo( 48, "set cloak is movement based", "set_weapon_mode" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_NEUTRAL )
		.Description( "#Attrib_CloakIsMovementBased" )
		.ArmoryDesc( "cloak_type" ),
	SAttributeDefinitionInfo( 49, "no double jump", "set_scout_doublejump_disabled" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_NoDoubleJump" ),
	SAttributeDefinitionInfo( 51, "revolver use hit locations", "set_weapon_mode" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_RevolverUseHitLocations" )
		.WeaponData( "RevolverUseHitLocations" ),
	SAttributeDefinitionInfo( 52, "backstab shield", "set_blockbackstab_once" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_BackstabShield" )
		.WeaponData( "BackstabShield" ),
	SAttributeDefinitionInfo( 55, "obsolete ammo penalty", "obsolete" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEUTRAL )
		.Description( "unused" )
		.Hidden(),
	SAttributeDefinitionInfo( 56, "jarate description", "desc_jarate_description" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEUTRAL )
		.Description( "#Attrib_Jarate_Description" )
		.WeaponData( "JarateDescription" ),
	SAttributeDefinitionInfo( 57, "health regen", "add_health_regen" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Display( { ATTRIB_EFFECT_POSITIVE, "#Attrib_HealthRegen" }, { ATTRIB_EFFECT_NEGATIVE, "#Attrib_HealthDrain" } )
		.ArmoryDesc( "on_wearer" )
		.WeaponData( "HealthRegen" ),
	SAttributeDefinitionInfo( 58, "self dmg push force", "mult_dmgself_push_force" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_POSITIVE, "#Attrib_SelfDmgPush_Increased" }, { ATTRIB_EFFECT_NEGATIVE, "#Attrib_SelfDmgPush_Decreased" } )
		.ArmoryDesc( "on_wearer" ),
	SAttributeDefinitionInfo( 60, "dmg taken from fire", "mult_dmgtaken_from_fire" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_NEGATIVE, "#Attrib_DmgTaken_From_Fire_Increased" }, { ATTRIB_EFFECT_POSITIVE, "#Attrib_DmgTaken_From_Fire_Reduced" } )
		.ArmoryDesc( "on_wearer" )
		.WeaponData( "DamageTakenFromFire" ),
	SAttributeDefinitionInfo( 62, "dmg taken from crit", "mult_dmgtaken_from_crit" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_NEGATIVE, "#Attrib_DmgTaken_From_Crit_Increased" }, { ATTRIB_EFFECT_POSITIVE, "#Attrib_DmgTaken_From_Crit_Reduced" } )
		.ArmoryDesc( "on_wearer" ),
	SAttributeDefinitionInfo( 64, "dmg taken from blast", "mult_dmgtaken_from_explosions" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_NEGATIVE, "#Attrib_DmgTaken_From_Blast_Increased" }, { ATTRIB_EFFECT_POSITIVE, "#Attrib_DmgTaken_From_Blast_Reduced" } )
		.ArmoryDesc( "on_wearer" )
		.WeaponData( "DamageTakenFromBlast" ),
	SAttributeDefinitionInfo( 66, "dmg taken from bullets", "mult_dmgtaken_from_bullets" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_NEGATIVE, "#Attrib_DmgTaken_From_Bullets_Increased" }, { ATTRIB_EFFECT_POSITIVE, "#Attrib_DmgTaken_From_Bullets_Reduced" } )
		.ArmoryDesc( "on_wearer" )
		.WeaponData( "DamageTakenFromBullets" ),
	SAttributeDefinitionInfo( 68, "increase player capture value", "add_player_capturevalue" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_CaptureValue_Increased" )
		.ArmoryDesc( "on_wearer" )
		.WeaponData( "CaptureValueBonus" ),
	SAttributeDefinitionInfo( 70, "health from healers", "mult_health_fromhealers" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_POSITIVE, "#Attrib_HealthFromHealers_Increased" }, { ATTRIB_EFFECT_NEGATIVE, "#Attrib_HealthFromHealers_Reduced" } )
		.ArmoryDesc( "on_wearer" )
		.WeaponData( "HealthFromHealers" ),
	SAttributeDefinitionInfo( 71, "weapon burn dmg", "mult_wpn_burndmg" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_POSITIVE, "#Attrib_WpnBurnDmg_Increased" }, { ATTRIB_EFFECT_NEGATIVE, "#Attrib_WpnBurnDmg_Reduced" } ),
	SAttributeDefinitionInfo( 73, "weapon burn time", "mult_wpn_burntime" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_POSITIVE, "#Attrib_WpnBurnTime_Increased" }, { ATTRIB_EFFECT_NEGATIVE, "#Attrib_WpnBurnTime_Reduced" } )
		.WeaponData( "AfterburnTimeScale" ),
	SAttributeDefinitionInfo( 75, "aiming movespeed", "mult_player_aiming_movespeed" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_POSITIVE, "#Attrib_AimingMoveSpeed_Increased" }, { ATTRIB_EFFECT_NEGATIVE, "#Attrib_AimingMoveSpeed_Decreased" } )
		.ArmoryDesc( "on_wearer" )
		.WeaponData( "AimingMoveSpeedScale" ),
	SAttributeDefinitionInfo( 76, "maxammo primary", "mult_maxammo_primary" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_POSITIVE, "#Attrib_MaxammoPrimary_Increased" }, { ATTRIB_EFFECT_NEGATIVE, "#Attrib_MaxammoPrimary_Reduced" } )
		.ArmoryDesc( "on_wearer" )
		.WeaponData( "PrimaryAmmoScale" ),
	SAttributeDefinitionInfo( 78, "maxammo secondary", "mult_maxammo_secondary" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_POSITIVE, "#Attrib_MaxammoSecondary_Increased" }, { ATTRIB_EFFECT_NEGATIVE, "#Attrib_MaxammoSecondary_Reduced" } )
		.ArmoryDesc( "on_wearer" )
		.WeaponData( "SecondaryAmmoScale" ),
	SAttributeDefinitionInfo( 80, "maxammo metal", "mult_maxammo_metal" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_POSITIVE, "#Attrib_MaxammoMetal_Increased" }, { ATTRIB_EFFECT_NEGATIVE, "#Attrib_MaxammoMetal_Reduced" } )
		.ArmoryDesc( "on_wearer" ),
	SAttributeDefinitionInfo( 83, "cloak consume rate", "mult_cloak_meter_consume_rate" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_NEGATIVE, "#Attrib_CloakConsumeRate_Increased" }, { ATTRIB_EFFECT_POSITIVE, "#Attrib_CloakConsumeRate_Decreased" } ),
	SAttributeDefinitionInfo( 84, "cloak regen rate", "mult_cloak_meter_regen_rate" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_POSITIVE, "#Attrib_CloakRegenRate_Increased" }, { ATTRIB_EFFECT_NEGATIVE, "#Attrib_CloakRegenRate_Decreased" } ),
	SAttributeDefinitionInfo( 87, "minigun spinup time", "mult_minigun_spinup_time" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_NEGATIVE, "#Attrib_MinigunSpinup_Increased" }, { ATTRIB_EFFECT_POSITIVE, "#Attrib_MinigunSpinup_Decreased" } ),
	SAttributeDefinitionInfo( 88, "max pipebombs", "add_max_pipebombs" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Display( { ATTRIB_EFFECT_POSITIVE, "#Attrib_MaxPipebombs_Increased" }, { ATTRIB_EFFECT_NEGATIVE, "#Attrib_MaxPipebombs_Decreased" } ),
	SAttributeDefinitionInfo( 90, "sniper charge rate", "mult_sniper_charge_per_sec" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_POSITIVE, "#Attrib_SRifleChargeRate_Increased" }, { ATTRIB_EFFECT_NEGATIVE, "#Attrib_SRifleChargeRate_Decreased" } )
		.Exactly( 0.0f, { ATTRIB_EFFECT_NEGATIVE, "#Attrib_SniperCharge_Disabled" } )
		.WeaponData( "ChargeRateScale" ),
	SAttributeDefinitionInfo( 92, "construction rate", "mult_construction_value" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_POSITIVE, "#Attrib_ConstructionRate_Increased" }, { ATTRIB_EFFECT_NEGATIVE, "#Attrib_ConstructionRate_Decreased" } )
		.WeaponData( "ConstructionRate" ),
	SAttributeDefinitionInfo( 94, "repair rate", "mult_repair_value" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_POSITIVE, "#Attrib_RepairRate_Increased" }, { ATTRIB_EFFECT_NEGATIVE, "#Attrib_RepairRate_Decreased" } )
		.WeaponData( "RepairRate" ),
	SAttributeDefinitionInfo( 97, "reload time", "mult_reload_time" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_NEGATIVE, "#Attrib_ReloadTime_Increased" }, { ATTRIB_EFFECT_POSITIVE, "#Attrib_ReloadTime_Decreased" } )
		.WeaponData( "ReloadTimeScale" )
		.ComparedWithinItemClass(),
	SAttributeDefinitionInfo( 99, "blast radius", "mult_explosion_radius" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_POSITIVE, "#Attrib_BlastRadius_Increased" }, { ATTRIB_EFFECT_NEGATIVE, "#Attrib_BlastRadius_Decreased" } ),
	SAttributeDefinitionInfo( 101, "projectile range", "mult_projectile_range" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_POSITIVE, "#Attrib_ProjectileRange_Increased" }, { ATTRIB_EFFECT_NEGATIVE, "#Attrib_ProjectileRange_Decreased" } ),
	SAttributeDefinitionInfo( 103, "projectile speed", "mult_projectile_speed" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_POSITIVE, "#Attrib_ProjectileSpeed_Increased" }, { ATTRIB_EFFECT_NEGATIVE, "#Attrib_ProjectileSpeed_Decreased" } ),
	SAttributeDefinitionInfo( 106, "weapon spread", "mult_spread_scale" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_NEGATIVE, "#Attrib_Spread_Negative" }, { ATTRIB_EFFECT_POSITIVE, "#Attrib_Spread_Positive" } ),
	SAttributeDefinitionInfo( 107, "move speed", "mult_player_movespeed" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_POSITIVE, "#Attrib_MoveSpeed_Bonus" }, { ATTRIB_EFFECT_NEGATIVE, "#Attrib_MoveSpeed_Penalty" } )
		.ArmoryDesc( "on_wearer" )
		.WeaponData( "MoveSpeedScale" ),
	SAttributeDefinitionInfo( 108, "health from packs", "mult_health_frompacks" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_POSITIVE, "#Attrib_HealthFromPacks_Increased" }, { ATTRIB_EFFECT_NEGATIVE, "#Attrib_HealthFromPacks_Decreased" } )
		.ArmoryDesc( "on_wearer" )
		.WeaponData( "HealthFromPacks" ),
	SAttributeDefinitionInfo( 110, "heal on hit for slowfire", "add_onhit_addhealth" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Display( { ATTRIB_EFFECT_POSITIVE, "#Attrib_HealOnHit_Positive" }, { ATTRIB_EFFECT_NEGATIVE, "#Attrib_HealOnHit_Negative" } )
		.ArmoryDesc( "on_hit" )
		.WeaponData( "HealOnHitForSlowfire" ),
	SAttributeDefinitionInfo( 112, "ammo regen", "addperc_ammo_regen" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_AmmoRegen" )
		.ArmoryDesc( "on_wearer" ),
	SAttributeDefinitionInfo( 113, "metal regen", "add_metal_regen" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_MetalRegen" )
		.ArmoryDesc( "on_wearer" ),
	SAttributeDefinitionInfo( 114, "mod mini-crit airborne", "mini_crit_airborne" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_MiniCritAirborneEnemies" ),
	SAttributeDefinitionInfo( 115, "mod shovel damage boost", "set_weapon_mode" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_ShovelDamageBoost" ),
	SAttributeDefinitionInfo( 116, "mod soldier buff type", "set_buff_type" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_SoldierBuffType" )
		.Hidden()
		.WeaponData( "SoldierBuffType" ),
	SAttributeDefinitionInfo( 118, "dmg falloff", "mult_dmg_falloff" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_NEGATIVE, "#Attrib_Dmg_Falloff_Increase" }, { ATTRIB_EFFECT_POSITIVE, "#Attrib_Dmg_Falloff_Decreased" } ),
	SAttributeDefinitionInfo( 119, "sticky detonate mode", "set_detonate_mode" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_StickyDetonateMode" )
		.WeaponData( "StickyDetonateMode" ),
	SAttributeDefinitionInfo( 121, "stickies detonate stickies", "stickies_detonate_stickies" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_StickiesDetonateStickies" ),
	SAttributeDefinitionInfo( 122, "mod demo buff type", "set_buff_type" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_DemoBuffType" )
		.Hidden(),
	SAttributeDefinitionInfo( 124, "mod wrench builds minisentry", "wrench_builds_minisentry" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_WrenchBuildsMiniSentry" )
		.WeaponData( "WrenchBuildsMinisentry" ),
	SAttributeDefinitionInfo( 126, "sticky arm time", "sticky_arm_time" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Display( { ATTRIB_EFFECT_NEGATIVE, "#Attrib_StickyArmTimePenalty" }, { ATTRIB_EFFECT_POSITIVE, "#Attrib_StickyArmTimeBonus" } ),
	SAttributeDefinitionInfo( 127, "sticky air burst mode", "set_detonate_mode" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_StickyAirBurstMode" ),
	SAttributeDefinitionInfo( 128, "provide on active", "provide_on_active" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_NEUTRAL )
		.Description( "#Attrib_ProvideOnActive" )
		.ArmoryDesc( "on_active" )
		.WeaponData( "ProvideOnActive" ),
	SAttributeDefinitionInfo( 134, "attach particle effect", "set_attached_particle" )
		.Format( ATTDESCFORM_VALUE_IS_PARTICLE_INDEX )
		.Effect( ATTRIB_EFFECT_UNUSUAL )
		.Description( "#Attrib_AttachedParticle" )
		.AffectsMarketName(),
	SAttributeDefinitionInfo( 135, "rocket jump damage reduction", "rocket_jump_dmg_reduction" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_RocketJumpDmgReduction" )
		.WeaponData( "RocketJumpDamageReduction" ),
	SAttributeDefinitionInfo( 136, "mod sentry killed revenge", "sentry_killed_revenge" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_SentryKilledRevenge" )
		.WeaponData( "SentryKilledRevenge" ),
	SAttributeDefinitionInfo( 137, "dmg vs buildings", "mult_dmg_vs_buildings" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_POSITIVE, "#Attrib_DmgVsBuilding_Increased" }, { ATTRIB_EFFECT_NEGATIVE, "#Attrib_DmgVsBuilding_decreased" } )
		.WeaponData( "DamageVsBuildingsScale" ),
	SAttributeDefinitionInfo( 138, "dmg penalty vs players", "mult_dmg_vs_players" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_DmgVsPlayer_Decreased" ),
	SAttributeDefinitionInfo( 139, "lunchbox adds maxhealth bonus", "set_weapon_mode" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_LunchboxAddsMaxHealth" )
		.WeaponData( "LunchboxAddsMaxHealthBonus" ),
	SAttributeDefinitionInfo( 140, "hidden maxhealth non buffed", "add_maxhealth_nonbuffed" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_MaxHealth_Positive" )
		.Hidden(),
	SAttributeDefinitionInfo( 142, "set item tint RGB", "set_item_tint_rgb" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_NEUTRAL )
		.Description( "#Attrib_SetItemTintRGB" )
		.Hidden(),
	SAttributeDefinitionInfo( 143, "custom employee number", "set_employee_number" )
		.Format( ATTDESCFORM_VALUE_IS_DATE )
		.Effect( ATTRIB_EFFECT_NEUTRAL )
		.Description( "#Attrib_EmployeeNumber" )
		.StoredAsInteger(),
	SAttributeDefinitionInfo( 144, "lunchbox adds minicrits", "set_weapon_mode" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_NEUTRAL )
		.Description( "#Attrib_LunchboxAddsMinicrits" )
		.Hidden()
		.WeaponData( "WeaponMode" ),
	SAttributeDefinitionInfo( 146, "damage applies to sappers", "set_dmg_apply_to_sapper" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_DmgAppliesToSappers" )
		.WeaponData( "DamageAppliesToSappers" ),
	SAttributeDefinitionInfo( 148, "building cost reduction", "building_cost_reduction" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_BuildingCostReduction" ),
	SAttributeDefinitionInfo( 149, "bleeding duration", "bleeding_duration" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_BleedingDuration" )
		.ArmoryDesc( "on_hit bleed" )
		.WeaponData( "BleedingDuration" ),
	SAttributeDefinitionInfo( 150, "turn to gold", "set_turn_to_gold" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_TurnToGold" )
		.WeaponData( "TurnToGold" ),
	SAttributeDefinitionInfo( 152, "custom texture lo", "custom_texture_lo" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_CustomTexture" )
		.Hidden()
		.StoredAsInteger(),
	SAttributeDefinitionInfo( 153, "cannot trade", "cannot_trade" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_NEUTRAL )
		.Description( "#Attrib_CannotTrade" )
		.Hidden(),
	SAttributeDefinitionInfo( 154, "disguise on backstab", "set_disguise_on_backstab" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_DisguiseOnBackstab" )
		.WeaponData( "DisguiseOnBackstab" ),
	SAttributeDefinitionInfo( 155, "cannot disguise", "set_cannot_disguise" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_CannotDisguise" ),
	SAttributeDefinitionInfo( 156, "silent killer", "set_silent_killer" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_SilentKiller" )
		.WeaponData( "SilentKiller" ),
	SAttributeDefinitionInfo( 157, "disguise speed penalty", "disguise_speed_penalty" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_DisguiseSpeedPenalty" ),
	SAttributeDefinitionInfo( 158, "add cloak on kill", "add_cloak_on_kill" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_AddCloakOnKill" ),
	SAttributeDefinitionInfo( 159, "SET BONUS: cloak blink time penalty", "cloak_blink_time_penalty" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_CloakBlinkTimePenalty" )
		.SetBonus(),
	SAttributeDefinitionInfo( 160, "SET BONUS: quiet unstealth", "set_quiet_unstealth" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_QuietUnstealth" )
		.SetBonus(),
	SAttributeDefinitionInfo( 162, "flame size", "mult_flame_size" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_POSITIVE, "#Attrib_FlameSize_Positive" }, { ATTRIB_EFFECT_NEGATIVE, "#Attrib_FlameSize_Negative" } ),
	SAttributeDefinitionInfo( 164, "flame life", "mult_flame_life" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_POSITIVE, "#Attrib_FlameLife_Positive" }, { ATTRIB_EFFECT_NEGATIVE, "#Attrib_FlameLife_Negative" } ),
	SAttributeDefinitionInfo( 165, "charged airblast", "set_charged_airblast" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEUTRAL )
		.Description( "#Attrib_ChargedAirblast" ),
	SAttributeDefinitionInfo( 166, "add cloak on hit", "add_cloak_on_hit" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_AddCloakOnHit" ),
	SAttributeDefinitionInfo( 168, "disguise no burn", "disguise_no_burn" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_DisguiseNoBurn" ),
	SAttributeDefinitionInfo( 169, "SET BONUS: dmg from sentry reduced", "dmg_from_sentry_reduced" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_DmgFromSentryReduced" )
		.SetBonus(),
	SAttributeDefinitionInfo( 171, "airblast cost", "mult_airblast_cost" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_NEGATIVE, "#Attrib_AirblastCost_Increased" }, { ATTRIB_EFFECT_POSITIVE, "#Attrib_AirblastCost_Decreased" } ),
	SAttributeDefinitionInfo( 172, "purchased", "purchased" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_NEUTRAL )
		.Description( "#Attrib_Purchased" )
		.Hidden(),
	SAttributeDefinitionInfo( 174, "flame ammopersec", "mult_flame_ammopersec" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_NEGATIVE, "#Attrib_FlameAmmoPerSec_Increased" }, { ATTRIB_EFFECT_POSITIVE, "#Attrib_FlameAmmoPerSec_Decreased" } ),
	SAttributeDefinitionInfo( 175, "jarate duration", "jarate_duration" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_JarateDuration_Scoped" )
		.ArmoryDesc( "on_hit jarate" )
		.WeaponData( "JarateDuration" ),
	SAttributeDefinitionInfo( 176, "SET BONUS: no death from headshots", "no_death_from_headshots" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_NoDeathFromHeadshots" )
		.SetBonus(),
	SAttributeDefinitionInfo( 178, "deploy time", "mult_deploy_time" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_NEGATIVE, "#Attrib_DeployTime_Increased" }, { ATTRIB_EFFECT_POSITIVE, "#Attrib_DeployTime_Decreased" } ),
	SAttributeDefinitionInfo( 179, "minicrits become crits", "minicrits_become_crits" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_MinicritsBecomeCrits" )
		.WeaponData( "MiniCritsBecomeCrits" ),
	SAttributeDefinitionInfo( 180, "heal on kill", "heal_on_kill" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_HealOnKill" )
		.WeaponData( "HealOnKill" ),
	SAttributeDefinitionInfo( 181, "no self blast dmg", "no_self_blast_dmg" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_NoSelfBlastDmg" )
		.WeaponData( "NoSelfBlastDamage" ),
	SAttributeDefinitionInfo( 182, "slow enemy on hit major", "mult_onhit_enemyspeed_major" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_Slow_Enemy_OnHit_Major" )
		.ArmoryDesc( "on_hit" ),
	SAttributeDefinitionInfo( 185, "event date", "event_date" )
		.Format( ATTDESCFORM_VALUE_IS_DATE )
		.Effect( ATTRIB_EFFECT_NEUTRAL )
		.Description( "#Attrib_EventDate" )
		.Hidden()
		.StoredAsInteger(),
	SAttributeDefinitionInfo( 186, "gifter account id", "gifter_account_id" )
		.Format( ATTDESCFORM_VALUE_IS_ACCOUNT_ID )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_GifterAccountID" )
		.Hidden()
		.StoredAsInteger(),
	SAttributeDefinitionInfo( 187, "set supply crate series", "supply_crate_series" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_SupplyCrateSeries" )
		.AffectsMarketName(),
	SAttributeDefinitionInfo( 190, "active health regen", "active_item_health_regen" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Display( { ATTRIB_EFFECT_POSITIVE, "#Attrib_HealthRegen" }, { ATTRIB_EFFECT_NEGATIVE, "#Attrib_HealthDrain" } )
		.ArmoryDesc( "on_wearer" ),
	SAttributeDefinitionInfo( 195, "always tradable", "always_tradable" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_Always_Tradable" )
		.Hidden(),
	SAttributeDefinitionInfo( 196, "noise maker", "enable_misc2_noisemaker" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEUTRAL )
		.Description( "#Attrib_NoiseMaker" )
		.Hidden(),
	SAttributeDefinitionInfo( 197, "halloween item", "halloween_item" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_Halloween_Item" ),
	SAttributeDefinitionInfo( 199, "single wep holster time", "mult_switch_from_wep_deploy_time" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_NEGATIVE, "#Attrib_SingleWepHolsterPenalty" }, { ATTRIB_EFFECT_POSITIVE, "#Attrib_SingleWepHolsterBonus" } )
		.WeaponData( "HolsterTimeScale" ),
	SAttributeDefinitionInfo( 200, "enables aoe heal", "enables_aoe_heal" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_EnablesAOEHeal" )
		.WeaponData( "EnablesAOEHeal" ),
	SAttributeDefinitionInfo( 201, "gesture speed increase", "mult_gesture_time" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_GestureSpeed_Increase" )
		.ArmoryDesc( "on_wearer" ),
	SAttributeDefinitionInfo( 202, "charge time", "mod_charge_time" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Display( { ATTRIB_EFFECT_POSITIVE, "#Attrib_ChargeTime_Increase" }, { ATTRIB_EFFECT_NEGATIVE, "#Attrib_ChargeTime_Decrease" } )
		.ArmoryDesc( "on_wearer" )
		.WeaponData( "ShieldChargeTimeBonus" ),
	SAttributeDefinitionInfo( 203, "drop health pack on kill", "drop_health_pack_on_kill" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_DropHealthPackOnKill" )
		.WeaponData( "DropHealthPackOnKill" ),
	SAttributeDefinitionInfo( 204, "hit self on miss", "hit_self_on_miss" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_HitSelfOnMiss" )
		.WeaponData( "HitSelfOnMiss" ),
	SAttributeDefinitionInfo( 205, "dmg from ranged reduced", "dmg_from_ranged" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_DmgFromRanged_Reduced" )
		.ArmoryDesc( "on_active" )
		.WeaponData( "DamageFromRangedReduced" ),
	SAttributeDefinitionInfo( 206, "dmg from melee increased", "dmg_from_melee" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_DmgFromMelee_Increased" )
		.ArmoryDesc( "on_active" )
		.WeaponData( "DamageFromMeleeIncreased" ),
	SAttributeDefinitionInfo( 208, "Set DamageType Ignite", "set_dmgtype_ignite" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_SetDamageType_Ignite" ),
	SAttributeDefinitionInfo( 209, "minicrit vs burning player", "or_minicrit_vs_playercond_burning" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_Minicrit_Vs_Burning_Player" )
		.WeaponData( "MiniCritVsBurningPlayer" ),
	SAttributeDefinitionInfo( 211, "tradable after date", "tradable_after_date" )
		.Format( ATTDESCFORM_VALUE_IS_DATE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_TradableAfterDate" )
		.Hidden()
		.StoredAsInteger(),
	SAttributeDefinitionInfo( 215, "apply z velocity on damage", "apply_z_velocity_on_damage" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 216, "apply look velocity on damage", "apply_look_velocity_on_damage" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_Knockback" )
		.Hidden(),
	SAttributeDefinitionInfo( 217, "sanguisuge", "sanguisuge" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_Sanguisuge" ),
	SAttributeDefinitionInfo( 218, "mark for death", "mark_for_death" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_MarkForDeath" )
		.WeaponData( "MarkForDeath" ),
	SAttributeDefinitionInfo( 219, "decapitate type", "decapitate_type" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_DamageDone_Negative" )
		.Hidden()
		.WeaponData( "DecapitateType" ),
	SAttributeDefinitionInfo( 220, "restore health on kill", "restore_health_on_kill" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_RestoreHealthOnKill" )
		.WeaponData( "RestoreHealthOnKill" ),
	SAttributeDefinitionInfo( 221, "mult decloak rate", "mult_decloak_rate" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_DecloakRate" )
		.WeaponData( "DecloakRate" ),
	SAttributeDefinitionInfo( 224, "dmg bonus while half dead", "mult_dmg_bonus_while_half_dead" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_MultDmgBonusWhileHalfDead" ),
	SAttributeDefinitionInfo( 225, "dmg penalty while half alive", "mult_dmg_penalty_while_half_alive" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_MultDmgPenaltyWhileHalfAlive" ),
	SAttributeDefinitionInfo( 226, "honorbound", "honorbound" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_Honorbound" )
		.WeaponData( "Honorbound" ),
	SAttributeDefinitionInfo( 227, "custom texture hi", "custom_texture_hi" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_CustomTexture" )
		.Hidden()
		.StoredAsInteger(),
	SAttributeDefinitionInfo( 228, "makers mark id", "makers_mark_id" )
		.Format( ATTDESCFORM_VALUE_IS_ACCOUNT_ID )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_MakersMark" )
		.Hidden()
		.StoredAsInteger(),
	SAttributeDefinitionInfo( 229, "unique craft index", "unique_craft_index" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden()
		.StoredAsInteger(),
	SAttributeDefinitionInfo( 231, "medigun charge is megaheal", "set_charge_type" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_NEUTRAL )
		.Description( "#Attrib_Medigun_MegaHeal" )
		.WeaponData( "MedigunChargeIsMegaheal" ),
	SAttributeDefinitionInfo( 233, "mod medic healed damage bonus", "medic_healed_damage_bonus" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_MedicHealedDamageBonus" ),
	SAttributeDefinitionInfo( 234, "mod medic healed deploy time penalty", "mod_medic_healed_deploy_time" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_MedicHealedDeployTimePenalty" ),
	SAttributeDefinitionInfo( 235, "mod shovel speed boost", "set_weapon_mode" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_ShovelSpeedBoost" )
		.WeaponData( "ShovelSpeedBoost" ),
	SAttributeDefinitionInfo( 236, "mod weapon blocks healing", "weapon_blocks_healing" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_WeaponBlocksHealing" )
		.ItemDefinitionTag( "prevents_uber" ),
	SAttributeDefinitionInfo( 238, "minigun no spin sounds", "minigun_no_spin_sounds" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_MinigunNoSpinSounds" )
		.WeaponData( "MinigunNoSpinSounds" ),
	SAttributeDefinitionInfo( 239, "ubercharge rate bonus for healer", "mult_uberchargerate_for_healer" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_UberchargeRate_ForHealer" ),
	SAttributeDefinitionInfo( 240, "reload time decreased while healed", "mult_reload_time_while_healed" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_ReloadTime_Decreased_While_Healed" ),
	SAttributeDefinitionInfo( 241, "reload time increased hidden", "mult_reload_time_hidden" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_ReloadTime_Increased" )
		.Hidden()
		.WeaponData( "ReloadTimeScaleHidden" )
		.ComparedWithinItemClass(),
	SAttributeDefinitionInfo( 244, "rage on hit", "rage_on_hit" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Display( { ATTRIB_EFFECT_POSITIVE, "#Attrib_RageOnHitBonus" }, { ATTRIB_EFFECT_NEGATIVE, "#Attrib_RageOnHitPenalty" } ),
	SAttributeDefinitionInfo( 245, "mod rage damage boost", "rage_damage" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_RageDamageBoost" ),
	SAttributeDefinitionInfo( 246, "mult charge turn control", "charge_turn_control" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_ChargeTurnControl" )
		.WeaponData( "ChargeTurnControl" ),
	SAttributeDefinitionInfo( 248, "charge impact damage", "charge_impact_damage" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_POSITIVE, "#Attrib_ChargeImpactDamageIncreased" }, { ATTRIB_EFFECT_NEGATIVE, "#Attrib_ChargeImpactDamageDecreased" } )
		.WeaponData( "ChargeImpactDamage" ),
	SAttributeDefinitionInfo( 249, "charge recharge rate increased", "charge_recharge_rate" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_ChargeRechargeRateIncreased" )
		.WeaponData( "ChargeRechargeRateIncreased" ),
	SAttributeDefinitionInfo( 250, "air dash count", "air_dash_count" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_AirDashCountGrantsTripleJump" )
		.WeaponData( "AirDashCount" ),
	SAttributeDefinitionInfo( 251, "speed buff ally", "speed_buff_ally" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_SpeedBuffAlly" )
		.WeaponData( "SpeedBuffAlly" ),
	SAttributeDefinitionInfo( 252, "damage force", "damage_force_reduction" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_NEGATIVE, "#Attrib_DamageForceIncrease" }, { ATTRIB_EFFECT_POSITIVE, "#Attrib_DamageForceReduction" } )
		.WeaponData( "KnockbackTakenScale" ),
	SAttributeDefinitionInfo( 253, "mult cloak rate", "mult_cloak_rate" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_CloakRate" )
		.WeaponData( "CloakRate" ),
	SAttributeDefinitionInfo( 255, "airblast pushback scale", "airblast_pushback_scale" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_AirBlastPushScale" ),
	SAttributeDefinitionInfo( 256, "mult airblast refire time", "mult_airblast_refire_time" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 257, "airblast vertical pushback scale", "airblast_vertical_pushback_scale" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 258, "ammo becomes health", "ammo_becomes_health" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_AmmoBecomesHealth" )
		.StoredAsInteger(),
	SAttributeDefinitionInfo( 259, "boots falling stomp", "boots_falling_stomp" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_BootsFallingStomp" )
		.WeaponData( "BootsFallingStomp" ),
	SAttributeDefinitionInfo( 260, "deflection size multiplier", "deflection_size_multiplier" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_DeflectionSizeMultiplier" ),
	SAttributeDefinitionInfo( 261, "set item tint RGB 2", "set_item_tint_rgb_2" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_NEUTRAL )
		.Description( "#Attrib_SetItemTintRGB" )
		.Hidden(),
	SAttributeDefinitionInfo( 262, "saxxy award category", "saxxy_award_category" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_SaxxyAward" )
		.Hidden()
		.StoredAsInteger(),
	SAttributeDefinitionInfo( 263, "melee bounds multiplier", "melee_bounds_multiplier" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden()
		.WeaponData( "MeleeBoundsMultiplier" ),
	SAttributeDefinitionInfo( 264, "melee range multiplier", "melee_range_multiplier" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_MeleeRangeMultiplier" )
		.Hidden()
		.WeaponData( "MeleeRangeMultiplier" ),
	SAttributeDefinitionInfo( 265, "mod mini-crit airborne deploy", "mini_crit_airborne_deploy" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_MiniCritAirborneEnemiesDeploy" ),
	SAttributeDefinitionInfo( 266, "projectile penetration", "projectile_penetration" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_Penetration" )
		.WeaponData( "ProjectilePenetration" ),
	SAttributeDefinitionInfo( 267, "mod crit while airborne", "crit_while_airborne" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_CritWhileAirborne" )
		.WeaponData( "CritWhileAirborne" ),
	SAttributeDefinitionInfo( 268, "mult sniper charge penalty DISPLAY ONLY", "mult_sniper_charge_base_dummy" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_MultSniperChargePenalty" ),
	SAttributeDefinitionInfo( 269, "mod see enemy health", "see_enemy_health" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_SeeEnemyHealth" )
		.WeaponData( "SeeEnemyHealth" ),
	SAttributeDefinitionInfo( 270, "powerup max charges", "powerup_max_charges" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_PowerupMaxCharges" ),
	SAttributeDefinitionInfo( 271, "powerup charges", "powerup_charges" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_PowerupCharges" ),
	SAttributeDefinitionInfo( 272, "powerup duration", "powerup_duration" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_PowerupDuration" ),
	SAttributeDefinitionInfo( 273, "critboost", "critboost" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_CritBoost" ),
	SAttributeDefinitionInfo( 274, "ubercharge", "ubercharge" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_Ubercharge" ),
	SAttributeDefinitionInfo( 275, "cancel falling damage", "cancel_falling_damage" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_CancelFallingDamage" ),
	SAttributeDefinitionInfo( 276, "bidirectional teleport", "bidirectional_teleport" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_BiDirectionalTP" ),
	SAttributeDefinitionInfo( 277, "multiple sentries", "multiple_sentries" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_MultipleSentries" )
		.StoredAsInteger(),
	SAttributeDefinitionInfo( 278, "effect bar recharge rate increased", "effectbar_recharge_rate" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_EffectBarRechargeRateIncreased" )
		.WeaponData( "EffectBarRechargeRateIncreased" ),
	SAttributeDefinitionInfo( 279, "maxammo grenades1 increased", "mult_maxammo_grenades1" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_MaxammoGrenades1_Increased" )
		.ArmoryDesc( "on_wearer" ),
	SAttributeDefinitionInfo( 280, "override projectile type", "override_projectile_type" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.WeaponData( "OverrideProjectileType" ),
	SAttributeDefinitionInfo( 281, "energy weapon no ammo", "energy_weapon_no_ammo" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_EnergyWeaponNoAmmo" )
		.WeaponData( "EnergyWeaponNoAmmo" ),
	SAttributeDefinitionInfo( 282, "energy weapon charged shot", "energy_weapon_charged_shot" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_EnergyWeaponChargedShot" )
		.StoredAsInteger()
		.WeaponData( "EnergyWeaponChargedShot" ),
	SAttributeDefinitionInfo( 283, "energy weapon penetration", "energy_weapon_penetration" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_EnergyWeaponPenetration" )
		.WeaponData( "EnergyWeaponPenetration" ),
	SAttributeDefinitionInfo( 284, "energy weapon no hurt building", "energy_weapon_no_hurt_building" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_EnergyWeaponNoHurtBuilding" )
		.WeaponData( "EnergyWeaponNoHurtBuilding" ),
	SAttributeDefinitionInfo( 285, "energy weapon no deflect", "energy_weapon_no_deflect" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_EnergyWeaponNoDeflect" )
		.WeaponData( "EnergyWeaponNoDeflect" ),
	SAttributeDefinitionInfo( 286, "engy building health bonus", "mult_engy_building_health" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_EngyBuildingHealthBonus" )
		.WeaponData( "EngineerBuildingHealthBonus" ),
	SAttributeDefinitionInfo( 287, "engy sentry damage bonus", "mult_engy_sentry_damage" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_EngySentryDamageBonus" ),
	SAttributeDefinitionInfo( 288, "no crit boost", "no_crit_boost" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_NoCritBoost" ),
	SAttributeDefinitionInfo( 289, "centerfire projectile", "centerfire_projectile" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_CenterFireProjectile" )
		.Hidden()
		.WeaponData( "CenterfireProjectile" ),
	SAttributeDefinitionInfo( 295, "has pipboy build interface", "set_custom_buildmenu" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "" )
		.Hidden(),
	SAttributeDefinitionInfo( 296, "sapper kills collect crits", "sapper_kills_collect_crits" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_SapperKillsCollectCrits" )
		.WeaponData( "SapperKillsCollectCrits" ),
	SAttributeDefinitionInfo( 297, "sniper only fire zoomed", "sniper_only_fire_zoomed" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_SniperOnlyFireZoomed" )
		.WeaponData( "SniperOnlyFireZoomed" ),
	SAttributeDefinitionInfo( 298, "mod ammo per shot", "mod_ammo_per_shot" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_AmmoPerShot" ),
	SAttributeDefinitionInfo( 299, "add onhit addammo", "add_onhit_addammo" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_OnHit_AddAmmo" )
		.WeaponData( "AmmoOnHit" ),
	SAttributeDefinitionInfo( 300, "electrical airblast DISPLAY ONLY", "electrical_airblast_DISPLAY_ONLY" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_ElectricalAirblast" ),
	SAttributeDefinitionInfo( 301, "mod use metal ammo type", "mod_use_metal_ammo_type" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_UseMetalAmmoType" )
		.WeaponData( "UsesMetalAsAmmo" ),
	SAttributeDefinitionInfo( 302, "expiration date", "expiration_date" )
		.Format( ATTDESCFORM_VALUE_IS_DATE )
		.Effect( ATTRIB_EFFECT_NEUTRAL )
		.Description( "#Attrib_ExpirationDate" )
		.Hidden()
		.StoredAsInteger(),
	SAttributeDefinitionInfo( 303, "mod max primary clip override", "mod_max_primary_clip_override" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "" )
		.Hidden(),
	SAttributeDefinitionInfo( 304, "sniper full charge damage bonus", "sniper_full_charge_damage_bonus" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_Sniper_FullChargeBonus" ),
	SAttributeDefinitionInfo( 305, "sniper fires tracer", "sniper_fires_tracer" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_Sniper_FiresTracer" )
		.WeaponData( "SniperFiresTracer" ),
	SAttributeDefinitionInfo( 306, "sniper no headshot without full charge", "sniper_no_headshot_without_full_charge" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_Sniper_MiniCritHeadshotWithoutFullCharge" )
		.WeaponData( "SniperNoHeadshotWithoutFullCharge" ),
	SAttributeDefinitionInfo( 307, "mod no reload DISPLAY ONLY", "mod_no_reload_display_only" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_NoReload" )
		.WeaponData( "NoReloadDisplayOnly" ),
	SAttributeDefinitionInfo( 308, "sniper penetrate players when charged", "sniper_penetrate_players_when_charged" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_SniperFullChargePenetration" ),
	SAttributeDefinitionInfo( 309, "crit kill will gib", "crit_kill_will_gib" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_CritKillWillGib" )
		.WeaponData( "CritKillWillGib" ),
	SAttributeDefinitionInfo( 310, "recall", "recall" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_Recall" ),
	SAttributeDefinitionInfo( 311, "unlimited quantity", "unlimited_quantity" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_Unlimited" ),
	SAttributeDefinitionInfo( 312, "disable weapon hiding for animations", "disable_weapon_hiding_for_animations" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden()
		.WeaponData( "DisableWeaponHidingForAnimations" ),
	SAttributeDefinitionInfo( 313, "applies snare effect", "applies_snare_effect" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_AppliesSnareEffect" )
		.Hidden(),
	SAttributeDefinitionInfo( 314, "uber duration bonus", "add_uber_time" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_UberDurationBonus" ),
	SAttributeDefinitionInfo( 315, "refill_ammo", "refill_ammo" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_RefillAmmo" ),
	SAttributeDefinitionInfo( 318, "faster reload rate", "fast_reload" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_FastReload" ),
	SAttributeDefinitionInfo( 319, "increase buff duration", "mod_buff_duration" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_BuffTime_Increased" ),
	SAttributeDefinitionInfo( 320, "robo sapper", "robo_sapper" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_RoboSapper" ),
	SAttributeDefinitionInfo( 321, "build rate bonus", "mod_build_rate" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_BuildRateBonus" ),
	SAttributeDefinitionInfo( 322, "taunt is press and hold", "enable_misc2_holdtaunt" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_NEUTRAL )
		.Description( "#Attrib_DamageDone_Negative" )
		.Hidden(),
	SAttributeDefinitionInfo( 323, "attack projectiles", "attack_projectiles" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_AttackProjectiles" ),
	SAttributeDefinitionInfo( 324, "accuracy scales damage", "accuracy_scales_damage" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_AccurScalesDmg" ),
	SAttributeDefinitionInfo( 326, "increased jump height", "mod_jump_height" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_JumpHeightBonus" ),
	SAttributeDefinitionInfo( 327, "building instant upgrade", "building_instant_upgrade" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_BuildingInstaUpgrade" ),
	SAttributeDefinitionInfo( 328, "disable fancy class select anim", "disable_fancy_class_select_anim" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEUTRAL )
		.Hidden()
		.WeaponData( "DisableFancyClassSelectAnim" ),
	SAttributeDefinitionInfo( 329, "airblast vulnerability multiplier", "airblast_vulnerability_multiplier" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_AirBlastVulnerabilityMultipier" )
		.WeaponData( "AirblastVulnerabilityMultiplier" ),
	SAttributeDefinitionInfo( 330, "override footstep sound set", "override_footstep_sound_set" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 331, "spawn with physics toy", "spawn_with_physics_toy" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 332, "fish damage override", "fish_damage_override" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden()
		.WeaponData( "FishDamageOverride" ),
	SAttributeDefinitionInfo( 333, "SET BONUS: special dsp", "special_dsp" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden()
		.SetBonus(),
	SAttributeDefinitionInfo( 334, "bombinomicon effect on death", "bombinomicon_effect_on_death" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_BombinomiconEffectOnDeath" ),
	SAttributeDefinitionInfo( 335, "clip size bonus upgrade", "mult_clipsize_upgrade" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_ClipSize_Positive" ),
	SAttributeDefinitionInfo( 336, "hide enemy health", "hide_enemy_health" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_HideEnemyHealth" ),
	SAttributeDefinitionInfo( 337, "subtract victim medigun charge on hit", "subtract_victim_medigun_charge_onhit" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_SubtractVictimMedigunChargeOnHit" )
		.ArmoryDesc( "on_hit" ),
	SAttributeDefinitionInfo( 338, "subtract victim cloak on hit", "subtract_victim_cloak_on_hit" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_SubtractVictimCloakOnHit" ),
	SAttributeDefinitionInfo( 339, "reveal cloaked victim on hit", "reveal_cloaked_victim_on_hit" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_RevealCloakedVictimOnHit" ),
	SAttributeDefinitionInfo( 340, "reveal disguised victim on hit", "reveal_disguised_victim_on_hit" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_RevealDisguisedVictimOnHit" ),
	SAttributeDefinitionInfo( 341, "jarate backstabber", "jarate_backstabber" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_JarateBackstabber" ),
	SAttributeDefinitionInfo( 343, "engy sentry fire rate increased", "mult_sentry_firerate" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_SentryFireRate_Increased" ),
	SAttributeDefinitionInfo( 344, "engy sentry radius increased", "mult_sentry_range" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_SentryRadius_Increased" ),
	SAttributeDefinitionInfo( 345, "engy dispenser radius increased", "mult_dispenser_radius" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_DispenserRadius_Increased" ),
	SAttributeDefinitionInfo( 346, "mod bat launches ornaments", "set_weapon_mode" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_BatLaunchesOrnaments" )
		.WeaponData( "BatLaunchesOrnaments" ),
	SAttributeDefinitionInfo( 347, "freeze backstab victim", "freeze_backstab_victim" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_FreezeBackstabVictim" )
		.WeaponData( "FreezeBackstabVictim" ),
	SAttributeDefinitionInfo( 348, "fire rate penalty HIDDEN", "mult_postfiredelay" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "" )
		.Hidden(),
	SAttributeDefinitionInfo( 349, "energy weapon no drain", "energy_weapon_no_drain" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "" )
		.Hidden(),
	SAttributeDefinitionInfo( 350, "ragdolls become ash", "ragdolls_become_ash" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "" )
		.Hidden()
		.WeaponData( "RagdollsBecomeAsh" ),
	SAttributeDefinitionInfo( 351, "engy disposable sentries", "engy_disposable_sentries" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_EngyDisposableSentries" ),
	SAttributeDefinitionInfo( 352, "alt fire teleport to spawn", "alt_fire_teleport_to_spawn" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_AltFireTeleportToSpawn" )
		.WeaponData( "AltFireTeleportToSpawn" ),
	SAttributeDefinitionInfo( 353, "cannot pick up buildings", "cannot_pick_up_buildings" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_CannotPickUpBuildings" ),
	SAttributeDefinitionInfo( 354, "stun enemies wielding same weapon", "stun_enemies_wielding_same_weapon" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_StunEnemiesWieldingSameWeapon" ),
	SAttributeDefinitionInfo( 356, "airblast disabled", "airblast_disabled" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_AirblastDisabled" )
		.WeaponData( "AirblastDisabled" ),
	SAttributeDefinitionInfo( 357, "increase buff duration HIDDEN", "mod_buff_duration" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_BuffTime_Increased" )
		.Hidden(),
	SAttributeDefinitionInfo( 358, "crit forces victim to laugh", "crit_forces_victim_to_laugh" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_CritForcesLaugh" )
		.WeaponData( "CritForcesVictimToLaugh" ),
	SAttributeDefinitionInfo( 359, "melts in fire", "melts_in_fire" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_MeltsInFire" )
		.WeaponData( "MeltsInFire" ),
	SAttributeDefinitionInfo( 360, "damage all connected", "damage_all_connected" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_DamageAllConnected" )
		.WeaponData( "DamageAllConnected" ),
	SAttributeDefinitionInfo( 361, "become fireproof on hit by fire", "become_fireproof_on_hit_by_fire" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_BecomeFireproofOnHitByFire" )
		.WeaponData( "BecomeFireproofOnHitByFire" ),
	SAttributeDefinitionInfo( 362, "crit from behind", "crit_from_behind" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_CritFromBehind" ),
	SAttributeDefinitionInfo( 363, "crit does no damage", "crit_does_no_damage" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_CritDoesNoDamage" )
		.WeaponData( "CritDoesNoDamage" ),
	SAttributeDefinitionInfo( 364, "add jingle to footsteps", "add_jingle_to_footsteps" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_AddJingleToFootsteps" ),
	SAttributeDefinitionInfo( 365, "set icicle knife mode", "set_weapon_mode" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_SetIcicleKnifeMode" )
		.Hidden()
		.WeaponData( "IcicleKnifeMode" ),
	SAttributeDefinitionInfo( 366, "mod stun waist high airborne", "stun_waist_high_airborne" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_StunWaistHighAirborne" ),
	SAttributeDefinitionInfo( 367, "extinguish earns revenge crits", "extinguish_revenge" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_ExtinguishRevenge" ),
	SAttributeDefinitionInfo( 368, "burn damage earns rage", "burn_damage_earns_rage" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_BurnDamageEarnsRage" )
		.WeaponData( "BurnDamageEarnsRage" ),
	SAttributeDefinitionInfo( 369, "tickle enemies wielding same weapon", "tickle_enemies_wielding_same_weapon" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_TickleEnemiesWieldingSameWeapon" ),
	SAttributeDefinitionInfo( 370, "attach particle effect static", "set_attached_particle_static" )
		.Format( ATTDESCFORM_VALUE_IS_PARTICLE_INDEX )
		.Effect( ATTRIB_EFFECT_NEUTRAL ),
	SAttributeDefinitionInfo( 371, "cosmetic taunt sound", "cosmetic_taunt_sound" )
		.Type( "string" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_TauntSoundSuccess" ),
	SAttributeDefinitionInfo( 374, "tool escrow until date", "tool_escrow_until_date" )
		.Format( ATTDESCFORM_VALUE_IS_DATE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_ToolEscrowUntilDate" )
		.Hidden()
		.StoredAsInteger(),
	SAttributeDefinitionInfo( 375, "generate rage on damage", "generate_rage_on_dmg" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_RageOnDamage" ),
	SAttributeDefinitionInfo( 376, "aiming no flinch", "aiming_no_flinch" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_AimingNoFlinch" )
		.ArmoryDesc( "on_wearer" ),
	SAttributeDefinitionInfo( 377, "aiming knockback resistance", "mult_aiming_knockback_resistance" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_AimingKnockbackResistance" )
		.ArmoryDesc( "on_wearer" )
		.WeaponData( "AimingKnockbackResistance" ),
	SAttributeDefinitionInfo( 378, "sniper aiming movespeed decreased", "mult_player_aiming_movespeed" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_SniperAimingMoveSpeed_Decreased" )
		.ArmoryDesc( "on_wearer" ),
	SAttributeDefinitionInfo( 387, "rage on kill", "rage_on_kill" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_RageGainOnKill" )
		.ArmoryDesc( "on_wearer" ),
	SAttributeDefinitionInfo( 390, "headshot damage increase", "headshot_damage_modify" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_HeadshotDamageIncrease" ),
	SAttributeDefinitionInfo( 391, "SET BONUS: mystery solving time decrease", "mystery_solving_time_decrease" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_MysterySolvingTimeDecrease" )
		.SetBonus(),
	SAttributeDefinitionInfo( 392, "damage penalty on bodyshot", "bodyshot_damage_modify" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_DamageDone_Bodyshot_Negative" ),
	SAttributeDefinitionInfo( 393, "sniper rage DISPLAY ONLY", "sniper_rage_DISPLAY_ONLY" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_SniperRageDisplayOnly" ),
	SAttributeDefinitionInfo( 394, "fire rate bonus HIDDEN", "mult_postfiredelay" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_FireRate_Positive" )
		.Hidden(),
	SAttributeDefinitionInfo( 395, "explosive sniper shot", "explosive_sniper_shot" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_ExplosiveSniperShot" )
		.ArmoryDesc( "on_wearer" ),
	SAttributeDefinitionInfo( 396, "melee attack rate bonus", "mult_postfiredelay" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_MeleeRate_Positive" ),
	SAttributeDefinitionInfo( 397, "projectile penetration heavy", "projectile_penetration" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_Penetration_Heavy" ),
	SAttributeDefinitionInfo( 398, "rage on assists", "rage_on_assists" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_RageGainOnAssists" )
		.ArmoryDesc( "on_wearer" ),
	SAttributeDefinitionInfo( 399, "armor piercing", "armor_piercing" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_ArmorPiercing" )
		.ArmoryDesc( "on_wearer" ),
	SAttributeDefinitionInfo( 400, "cannot pick up intelligence", "cannot_pick_up_intelligence" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_CannotPickUpIntelligence" )
		.WeaponData( "CannotPickUpIntelligence" ),
	SAttributeDefinitionInfo( 401, "SET BONUS: chance of hunger decrease", "chance_of_hunger_decrease" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_ChanceOfHungerDecrease" )
		.SetBonus(),
	SAttributeDefinitionInfo( 402, "cannot be backstabbed", "cannot_be_backstabbed" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_CannotBeBackstabbed" ),
	SAttributeDefinitionInfo( 405, "airblast vertical vulnerability multiplier", "airblast_vertical_vulnerability_multiplier" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_AirBlastVerticalVulnerabilityMultipier" ),
	SAttributeDefinitionInfo( 406, "vision opt in flags", "vision_opt_in_flags" )
		.Format( ATTDESCFORM_VALUE_IS_OR )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.WeaponData( "VisionOptInFlags" ),
	SAttributeDefinitionInfo( 407, "crit vs disguised players", "or_crit_vs_playercond" )
		.Format( ATTDESCFORM_VALUE_IS_OR )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_CritVsDisguised" ),
	SAttributeDefinitionInfo( 408, "crit vs non burning players", "or_crit_vs_not_playercond" )
		.Format( ATTDESCFORM_VALUE_IS_OR )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_CritVsNonBurning" ),
	SAttributeDefinitionInfo( 409, "kill forces attacker to laugh", "kill_forces_attacker_to_laugh" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_KillForcesAttackerLaugh" ),
	SAttributeDefinitionInfo( 410, "damage bonus while disguised", "mult_dmg_disguised" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_DmgBonus_Disguised" ),
	SAttributeDefinitionInfo( 411, "projectile spread angle penalty", "projectile_spread_angle" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_Projectile_Spread_Angle_Negative" )
		.WeaponData( "ProjectileSpreadAnglePenalty" ),
	SAttributeDefinitionInfo( 412, "dmg taken increased", "mult_dmgtaken" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_DmgTaken_Increased" )
		.ArmoryDesc( "on_wearer" )
		.WeaponData( "DamageTakenIncreased" ),
	SAttributeDefinitionInfo( 413, "auto fires full clip", "auto_fires_full_clip" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_AutoFiresFullClip" )
		.WeaponData( "AutoFiresFullClip" ),
	SAttributeDefinitionInfo( 414, "self mark for death", "self_mark_for_death" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_SelfMarkForDeath" )
		.WeaponData( "SelfMarkForDeath" ),
	SAttributeDefinitionInfo( 415, "counts as assister is some kind of pet this update is going to be awesome", "counts_as_assister" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden()
		.ArmoryDesc( "on_wearer" ),
	SAttributeDefinitionInfo( 416, "mod flaregun fires pellets with knockback", "set_weapon_mode" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_FlaregunPelletsWithKnockback" )
		.WeaponData( "FlaregunFiresPelletsWithKnockback" ),
	SAttributeDefinitionInfo( 417, "can overload", "can_overload" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_CanOverload" )
		.WeaponData( "CanOverload" ),
	SAttributeDefinitionInfo( 418, "boost on damage", "boost_on_damage" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_BoostOnDamage" ),
	SAttributeDefinitionInfo( 419, "hype resets on jump", "hype_resets_on_jump" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_HypeResetsOnJump" ),
	SAttributeDefinitionInfo( 421, "no primary ammo from dispensers while active", "no_primary_ammo_from_dispensers" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_NoPrimaryAmmoFromDispensers" ),
	SAttributeDefinitionInfo( 422, "pyrovision only DISPLAY ONLY", "pyrovision_only_display" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_PyrovisionFilter" )
		.WeaponData( "PyrovisionOnlyDisplayOnly" ),
	SAttributeDefinitionInfo( 424, "clip size penalty HIDDEN", "mult_clipsize" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_ClipSize_Negative" )
		.Hidden(),
	SAttributeDefinitionInfo( 425, "sapper damage", "mult_sapper_damage" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_POSITIVE, "#Attrib_Sapper_Damage_Bonus" }, { ATTRIB_EFFECT_NEGATIVE, "#Attrib_Sapper_Damage_Penalty" } )
		.WeaponData( "SapperDamage" ),
	SAttributeDefinitionInfo( 427, "sapper damage leaches health", "sapper_damage_leaches_health" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_Sapper_Leaches_Health" ),
	SAttributeDefinitionInfo( 428, "sapper health", "mult_sapper_health" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_POSITIVE, "#Attrib_Sapper_Health_Bonus" }, { ATTRIB_EFFECT_NEGATIVE, "#Attrib_Sapper_Health_Penalty" } )
		.WeaponData( "SapperHealth" ),
	SAttributeDefinitionInfo( 430, "ring of fire while aiming", "ring_of_fire_while_aiming" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_Ring_Of_Fire_While_Aiming" )
		.WeaponData( "RingOfFireWhileAiming" ),
	SAttributeDefinitionInfo( 431, "uses ammo while aiming", "uses_ammo_while_aiming" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_Uses_Ammo_While_Aiming" )
		.WeaponData( "UsesAmmoWhileAiming" ),
	SAttributeDefinitionInfo( 433, "sapper degenerates buildings", "sapper_degenerates_buildings" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_Sapper_Degenerates_Buildings" )
		.WeaponData( "SapperDegeneratesBuildings" ),
	SAttributeDefinitionInfo( 434, "sapper damage penalty hidden", "mult_sapper_damage" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_Sapper_Damage_Penalty" )
		.Hidden(),
	SAttributeDefinitionInfo( 435, "cleaver description", "desc_cleaver_description" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_Cleaver_Description" )
		.WeaponData( "CleaverDescription" ),
	SAttributeDefinitionInfo( 436, "ragdolls plasma effect", "ragdolls_plasma_effect" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "" )
		.Hidden()
		.WeaponData( "RagdollsPlasmaEffect" ),
	SAttributeDefinitionInfo( 437, "crit vs stunned players", "or_crit_vs_playercond" )
		.Format( ATTDESCFORM_VALUE_IS_OR )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_CritVsStunned" ),
	SAttributeDefinitionInfo( 438, "crit vs wet players", "crit_vs_wet_players" )
		.Format( ATTDESCFORM_VALUE_IS_OR )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_CritVsWet" )
		.WeaponData( "CritVsWetPlayers" ),
	SAttributeDefinitionInfo( 439, "override item level desc string", "override_item_level_desc_string" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden()
		.StoredAsInteger(),
	SAttributeDefinitionInfo( 440, "clip size upgrade atomic", "mult_clipsize_upgrade_atomic" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_ClipSize_Atomic" ),
	SAttributeDefinitionInfo( 441, "auto fires full clip all at once", "auto_fires_full_clip_all_at_once" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_AutoFiresFullClipAllAtOnce" ),
	SAttributeDefinitionInfo( 442, "major move speed bonus", "mult_player_movespeed" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.ArmoryDesc( "on_wearer" ),
	SAttributeDefinitionInfo( 443, "major increased jump height", "mod_jump_height" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.ArmoryDesc( "on_wearer" ),
	SAttributeDefinitionInfo( 444, "head scale", "head_scale" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_NoDoubleJump" ),
	SAttributeDefinitionInfo( 445, "pyrovision opt in DISPLAY ONLY", "pyrovision_opt_in_display_only" )
		.Format( ATTDESCFORM_VALUE_IS_OR )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_PyroVisionOptIn" )
		.WeaponData( "PyrovisionOptInDisplayOnly" ),
	SAttributeDefinitionInfo( 448, "player skin override", "player_skin_override" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_PlayerSkinOverride" )
		.Hidden(),
	SAttributeDefinitionInfo( 449, "never craftable", "never_craftable" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_NEUTRAL )
		.Hidden(),
	SAttributeDefinitionInfo( 450, "zombiezombiezombiezombie", "zombiezombiezombiezombie" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEUTRAL )
		.Hidden(),
	SAttributeDefinitionInfo( 451, "sapper voice pak", "sapper_voice_pak" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_Sapper_Voice_Pak" )
		.WeaponData( "SapperVoicePak" ),
	SAttributeDefinitionInfo( 452, "sapper voice pak idle wait", "sapper_voice_pak_idle_wait" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_Sapper_Voice_Pak_Idle_Wait" )
		.WeaponData( "SapperVoicePakIdleWait" ),
	SAttributeDefinitionInfo( 464, "engineer sentry build rate multiplier", "sentry_build_rate_multiplier" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_Sentry_Build_Rate" )
		.WeaponData( "EngineerSentryBuildRateMultiplier" ),
	SAttributeDefinitionInfo( 465, "engineer teleporter build rate multiplier", "teleporter_build_rate_multiplier" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_Teleporter_Build_Rate" ),
	SAttributeDefinitionInfo( 466, "grenade launcher mortar mode", "grenade_launcher_mortar_mode" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_NEUTRAL )
		.Description( "#Attrib_Grenade_Launcher_Mortar_Mode" )
		.WeaponData( "GrenadeLauncherMortarMode" ),
	SAttributeDefinitionInfo( 467, "grenade not explode on impact", "grenade_not_explode_on_impact" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_Grenade_Not_Explode_On_Impact" )
		.WeaponData( "GrenadeNotExplodeOnImpact" ),
	SAttributeDefinitionInfo( 469, "engineer building teleporting pickup", "building_teleporting_pickup" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_Building_Telporting_PickUp" )
		.WeaponData( "EngineerBuildingTeleportingPickup" ),
	SAttributeDefinitionInfo( 470, "grenade damage reduction on world contact", "grenade_damage_reduction_on_world_contact" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_Grenade_Damage_Reduction_On_World_Contact" ),
	SAttributeDefinitionInfo( 471, "engineer rage on dmg", "generate_rage_on_dmg" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_EngineerBuildingRescueRage" )
		.ArmoryDesc( "on_wearer" ),
	SAttributeDefinitionInfo( 472, "mark for death on building pickup", "mark_for_death_on_building_pickup" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_MarkedForDeathOnBuildingPickup" )
		.ArmoryDesc( "on_wearer" )
		.WeaponData( "MarkForDeathOnBuildingPickup" ),
	SAttributeDefinitionInfo( 473, "medigun charge is resists", "set_charge_type" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_Medigun_Resists" )
		.WeaponData( "MedigunChargeIsResists" ),
	SAttributeDefinitionInfo( 474, "arrow heals buildings", "arrow_heals_buildings" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_ArrowHealsBuildings" )
		.ArmoryDesc( "on_wearer" )
		.WeaponData( "ArrowHealsBuildings" ),
	SAttributeDefinitionInfo( 475, "Projectile speed increased HIDDEN", "mult_projectile_speed" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_ProjectileSpeed_Increased" )
		.Hidden(),
	SAttributeDefinitionInfo( 476, "damage bonus HIDDEN", "mult_dmg" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_DamageDone_Positive" )
		.Hidden(),
	SAttributeDefinitionInfo( 477, "cannonball push back", "cannonball_push_back" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_Cannonball_Push_Back" )
		.WeaponData( "CannonballPushBack" ),
	SAttributeDefinitionInfo( 478, "rage giving scale", "rage_giving_scale" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 479, "overheal fill rate reduced", "overheal_fill_rate" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_Overheal_Fill_Rate_Reduced" ),
	SAttributeDefinitionInfo( 481, "canteen specialist", "canteen_specialist" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_Canteen_Specialist" ),
	SAttributeDefinitionInfo( 482, "overheal expert", "overheal_expert" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_Overheal_Expert" ),
	SAttributeDefinitionInfo( 484, "mad milk syringes", "mad_milk_syringes" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_Medic_MadMilkSyringes" ),
	SAttributeDefinitionInfo( 488, "rocket specialist", "rocket_specialist" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_Rocket_Specialist" ),
	SAttributeDefinitionInfo( 489, "SET BONUS: move speed set bonus", "mult_player_movespeed" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_MoveSpeed_Bonus" )
		.SetBonus()
		.ArmoryDesc( "on_wearer" ),
	SAttributeDefinitionInfo( 490, "SET BONUS: health regen set bonus", "add_health_regen" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_HealthRegen" )
		.SetBonus()
		.ArmoryDesc( "on_wearer" ),
	SAttributeDefinitionInfo( 491, "SET BONUS: dmg taken from crit reduced set bonus", "mult_dmgtaken_from_crit" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_DmgTaken_From_Crit_Reduced" )
		.SetBonus()
		.ArmoryDesc( "on_wearer" ),
	SAttributeDefinitionInfo( 492, "SET BONUS: dmg taken from fire reduced set bonus", "mult_dmgtaken_from_fire" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_DmgTaken_From_Fire_Reduced" )
		.SetBonus()
		.ArmoryDesc( "on_wearer" ),
	SAttributeDefinitionInfo( 493, "healing mastery", "healing_mastery" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_Healing_Mastery" ),
	SAttributeDefinitionInfo( 498, "bot custom jump particle", "bot_custom_jump_particle" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 499, "generate rage on heal", "generate_rage_on_heal" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_RageOnHeal" ),
	SAttributeDefinitionInfo( 500, "custom name attr", "custom_name_attr" )
		.Type( "string" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 501, "custom desc attr", "custom_desc_attr" )
		.Type( "string" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 503, "medigun bullet resist passive", "medigun_bullet_resist_passive" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden()
		.WeaponData( "MedigunBulletResistPassive" ),
	SAttributeDefinitionInfo( 504, "medigun blast resist passive", "medigun_blast_resist_passive" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden()
		.WeaponData( "MedigunBlastResistPassive" ),
	SAttributeDefinitionInfo( 505, "medigun fire resist passive", "medigun_fire_resist_passive" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden()
		.WeaponData( "MedigunFireResistPassive" ),
	SAttributeDefinitionInfo( 506, "medigun bullet resist deployed", "medigun_bullet_resist_deployed" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden()
		.WeaponData( "MedigunBulletResistDeployed" ),
	SAttributeDefinitionInfo( 507, "medigun blast resist deployed", "medigun_blast_resist_deployed" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden()
		.WeaponData( "MedigunBlastResistDeployed" ),
	SAttributeDefinitionInfo( 508, "medigun fire resist deployed", "medigun_fire_resist_deployed" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden()
		.WeaponData( "MedigunFireResistDeployed" ),
	SAttributeDefinitionInfo( 509, "medigun crit bullet percent bar deplete", "medigun_crit_bullet_percent_bar_deplete" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 510, "medigun crit blast percent bar deplete", "medigun_crit_blast_percent_bar_deplete" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 511, "medigun crit fire percent bar deplete", "medigun_crit_fire_percent_bar_deplete" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 515, "throwable particle trail only", "throwable_particle_trail_only" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEUTRAL )
		.Hidden(),
	SAttributeDefinitionInfo( 516, "SET BONUS: dmg taken from bullets increased", "mult_dmgtaken_from_bullets" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_DmgTaken_From_Bullets_Increased" )
		.SetBonus()
		.ArmoryDesc( "on_wearer" ),
	SAttributeDefinitionInfo( 517, "SET BONUS: max health additive bonus", "add_maxhealth" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_MaxHealth_Positive" )
		.SetBonus()
		.ArmoryDesc( "on_wearer" ),
	SAttributeDefinitionInfo( 518, "scattergun knockback mult", "scattergun_knockback_mult" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 519, "particle effect vertical offset", "particle_effect_vertical_offset" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 520, "particle effect use head origin", "particle_effect_use_head_origin" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 521, "use large smoke explosion", "use_large_smoke_explosion" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 522, "damage causes airblast", "damage_causes_airblast" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE ),
	SAttributeDefinitionInfo( 524, "increased jump height from weapon", "mod_jump_height_from_weapon" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_JumpHeightBonus" )
		.WeaponData( "IncreasedJumpHeightFromWeapon" ),
	SAttributeDefinitionInfo( 526, "healing received", "mult_healing_received" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_POSITIVE, "#Attrib_HealingReceivedBonus" }, { ATTRIB_EFFECT_NEGATIVE, "#Attrib_HealingReceivedPenalty" } ),
	SAttributeDefinitionInfo( 527, "afterburn immunity", "afterburn_immunity" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_AfterburnImmunity" )
		.WeaponData( "AfterburnImmunity" ),
	SAttributeDefinitionInfo( 532, "hype decays over time", "hype_decays_over_time" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_HypeDecays" ),
	SAttributeDefinitionInfo( 533, "SET BONUS: custom taunt particle attr", "custom_taunt_particle_attr" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_TauntParticles" )
		.SetBonus(),
	SAttributeDefinitionInfo( 534, "airblast vulnerability multiplier hidden", "airblast_vulnerability_multiplier" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_AirBlastVulnerabilityMultipier" )
		.Hidden(),
	SAttributeDefinitionInfo( 535, "damage force increase hidden", "damage_force_reduction" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_DamageForceIncrease" )
		.Hidden()
		.WeaponData( "KnockbackTakenScaleHidden" ),
	SAttributeDefinitionInfo( 536, "damage force increase text", "damage_force_reduction" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_DamageForceIncreaseString" ),
	SAttributeDefinitionInfo( 537, "SET BONUS: calling card on kill", "calling_card_on_kill" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_CallingCardOnKill" )
		.SetBonus()
		.ArmoryDesc( "on_wearer" ),
	SAttributeDefinitionInfo( 540, "add head on hit", "add_head_on_hit" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_AddHeadOnHit" )
		.ArmoryDesc( "on_hit" ),
	SAttributeDefinitionInfo( 542, "item style override", "item_style_override" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 544, "show paint description", "show_paint_description" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 545, "bot medic uber health threshold", "bot_medic_uber_health_threshold" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Hidden(),
	SAttributeDefinitionInfo( 546, "bot medic uber deploy delay duration", "bot_medic_uber_deploy_delay_duration" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Hidden(),
	SAttributeDefinitionInfo( 547, "single wep deploy time", "mult_single_wep_deploy_time" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_NEGATIVE, "#Attrib_SingleWepDeployPenalty" }, { ATTRIB_EFFECT_POSITIVE, "#Attrib_SingleWepDeployBonus" } )
		.WeaponData( "DeployTimeScale" ),
	SAttributeDefinitionInfo( 548, "halloween reload time decreased", "hwn_mult_reload_time" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 549, "halloween fire rate bonus", "hwn_mult_postfiredelay" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 550, "halloween increased jump height", "mod_jump_height" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 551, "special taunt", "special_taunt" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden()
		.WeaponData( "SpecialTaunt" ),
	SAttributeDefinitionInfo( 554, "revive", "revive" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_Revive" ),
	SAttributeDefinitionInfo( 556, "taunt attack name", "taunt_attack_name" )
		.Type( "string" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden()
		.WeaponData( "TauntAttackName" ),
	SAttributeDefinitionInfo( 557, "taunt attack time", "taunt_attack_time" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden()
		.WeaponData( "TauntAttackTime" ),
	SAttributeDefinitionInfo( 600, "taunt force move forward", "taunt_force_move_forward" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 602, "taunt mimic", "taunt_mimic" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 606, "taunt success sound", "taunt_success_sound" )
		.Type( "string" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_TauntSoundSuccess" )
		.Hidden(),
	SAttributeDefinitionInfo( 607, "taunt success sound offset", "taunt_success_sound_offset" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_PhaseCloak" )
		.Hidden(),
	SAttributeDefinitionInfo( 608, "taunt success sound loop", "taunt_success_sound_loop" )
		.Type( "string" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_TauntSoundSuccess" )
		.Hidden(),
	SAttributeDefinitionInfo( 609, "taunt success sound loop offset", "taunt_success_sound_loop_offset" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_PhaseCloak" )
		.Hidden(),
	SAttributeDefinitionInfo( 610, "increased air control", "mod_air_control" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_AirControl" )
		.WeaponData( "IncreasedAirControl" ),
	SAttributeDefinitionInfo( 613, "minicritboost on kill", "add_onkill_minicritboost_time" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_MiniCritBoost_OnKill" )
		.ArmoryDesc( "on_kill" ),
	SAttributeDefinitionInfo( 614, "no metal from dispensers while active", "no_metal_from_dispensers_while_active" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_NoMetalFromDispensersWhileActive" )
		.WeaponData( "NoMetalFromDispensersWhileActive" ),
	SAttributeDefinitionInfo( 615, "projectile entity name", "projectile_entity_name" )
		.Type( "string" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 616, "is throwable primable", "is_throwable_primable" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE ),
	SAttributeDefinitionInfo( 617, "throwable detonation time", "throwable_detonation_time" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE ),
	SAttributeDefinitionInfo( 618, "throwable recharge time", "throwable_recharge_time" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE ),
	SAttributeDefinitionInfo( 619, "closerange backattack minicrits", "closerange_backattack_minicrits" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_BackAttackMinicrits" ),
	SAttributeDefinitionInfo( 620, "torso scale", "torso_scale" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE ),
	SAttributeDefinitionInfo( 621, "rocketjump attackrate bonus", "rocketjump_attackrate_bonus" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_RocketJumpAttackRateBonus" )
		.WeaponData( "RocketJumpAttackRateBonus" ),
	SAttributeDefinitionInfo( 622, "is throwable chargeable", "is_throwable_chargeable" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE ),
	SAttributeDefinitionInfo( 630, "back headshot", "back_headshot" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_BackHeadshot" ),
	SAttributeDefinitionInfo( 633, "projectile particle name", "projectile_particle_name" )
		.Type( "string" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 634, "air jump on attack", "air_jump_on_attack" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_AirJumpOnAttack" )
		.Hidden(),
	SAttributeDefinitionInfo( 636, "sniper crit no scope", "sniper_crit_no_scope" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_SniperCritNoScope" )
		.WeaponData( "SniperCritNoScope" ),
	SAttributeDefinitionInfo( 638, "axtinguisher properties", "axtinguisher_properties" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_AxtinguisherProperties" ),
	SAttributeDefinitionInfo( 639, "full charge turn control", "charge_turn_control" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_ChargeTurnControlFull" )
		.WeaponData( "FullChargeTurnControl" ),
	SAttributeDefinitionInfo( 640, "parachute attribute", "parachute_attribute" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden()
		.WeaponData( "ParachuteAttribute" ),
	SAttributeDefinitionInfo( 641, "taunt force weapon slot", "taunt_force_weapon_slot" )
		.Type( "string" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 642, "mini rockets", "mini_rockets" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden()
		.WeaponData( "MiniRockets" ),
	SAttributeDefinitionInfo( 643, "rocket jump damage reduction HIDDEN", "rocket_jump_dmg_reduction" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_RocketJumpDmgReduction" )
		.Hidden(),
	SAttributeDefinitionInfo( 644, "clipsize increase on kill", "clipsize_increase_on_kill" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_ExtraRocketsOnKill" ),
	SAttributeDefinitionInfo( 645, "breadgloves properties", "breadgloves_properties" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden()
		.WeaponData( "BreadGlovesProperties" ),
	SAttributeDefinitionInfo( 646, "taunt turn speed", "taunt_turn_speed" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 647, "sniper fires tracer HIDDEN", "sniper_fires_tracer_HIDDEN" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_Sniper_FiresTracer" )
		.Hidden()
		.WeaponData( "SniperFiresTracerHidden" ),
	SAttributeDefinitionInfo( 651, "fire rate bonus with reduced health", "mult_postfiredelay_with_reduced_health" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_FireRateBonusWithReducedHealth" ),
	SAttributeDefinitionInfo( 669, "stickybomb fizzle time", "stickybomb_fizzle_time" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_stickybomb_fizzle_time" ),
	SAttributeDefinitionInfo( 670, "stickybomb charge rate", "stickybomb_charge_rate" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_NEGATIVE, "#Attrib_ChargeTimeMax_Increased" }, { ATTRIB_EFFECT_POSITIVE, "#Attrib_stickybomb_charge_rate" } ),
	SAttributeDefinitionInfo( 671, "grenade no bounce", "grenade_no_bounce" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_grenade_no_bounce" )
		.WeaponData( "GrenadeNoBounce" ),
	SAttributeDefinitionInfo( 674, "class select override vcd", "class_select_override_vcd" )
		.Type( "string" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_Class_Select_Override_VCD" )
		.Hidden(),
	SAttributeDefinitionInfo( 675, "custom projectile model", "custom_projectile_model" )
		.Type( "string" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden()
		.WeaponData( "CustomProjectileModel" ),
	SAttributeDefinitionInfo( 676, "lose demo charge on damage when charging", "lose_demo_charge_on_damage_when_charging" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_LoseDemoChargeOnDamageWhenCharging" )
		.WeaponData( "LoseDemoChargeOnDamageWhenCharging" ),
	SAttributeDefinitionInfo( 681, "grenade no spin", "grenade_no_spin" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden()
		.WeaponData( "GrenadeNoSpin" ),
	SAttributeDefinitionInfo( 684, "grenade detonation damage penalty", "grenade_detonation_damage_penalty" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_GrenadeDetonationDamagePenalty" ),
	SAttributeDefinitionInfo( 687, "taunt turn acceleration time", "taunt_turn_acceleration_time" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 688, "taunt move acceleration time", "taunt_move_acceleration" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 689, "taunt move speed", "taunt_move_speed" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 692, "limited quantity item", "limited_quantity_item" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Hidden()
		.StoredAsInteger(),
	SAttributeDefinitionInfo( 693, "SET BONUS: alien isolation xeno bonus pos", "alien_isolation_xeno_bonus_pos" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_AiXenoSetBonusPos" )
		.SetBonus(),
	SAttributeDefinitionInfo( 695, "SET BONUS: alien isolation merc bonus pos", "alien_isolation_merc_bonus_pos" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_AiMercSetBonusPos" )
		.SetBonus(),
	SAttributeDefinitionInfo( 696, "SET BONUS: alien isolation merc bonus neg", "alien_isolation_merc_bonus_neg" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_AiMercSetBonusNeg" )
		.StoredAsInteger()
		.SetBonus(),
	SAttributeDefinitionInfo( 698, "disable weapon switch", "disable_weapon_switch" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 699, "hand scale", "hand_scale" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE ),
	SAttributeDefinitionInfo( 702, "duck badge level", "duck_badge_level" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_duck_badge_level" )
		.StoredAsInteger(),
	SAttributeDefinitionInfo( 704, "unlimited quantity hidden", "unlimited_quantity" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 705, "duckstreaks active", "duckstreaks_active" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_duckstreaks" ),
	SAttributeDefinitionInfo( 708, "panic_attack", "panic_attack" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_PanicAttack" ),
	SAttributeDefinitionInfo( 709, "panic_attack_negative", "panic_attack_negative" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_PanicAttackNegative" ),
	SAttributeDefinitionInfo( 710, "auto fires full clip penalty", "auto_fires_full_clip" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_AutoFiresFullClipNegative" ),
	SAttributeDefinitionInfo( 711, "auto fires when full", "auto_fires_when_full" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_AutoFiresWhenFull" ),
	SAttributeDefinitionInfo( 712, "force weapon switch", "force_weapon_switch" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden()
		.WeaponData( "ForceWeaponSwitch" ),
	SAttributeDefinitionInfo( 725, "set_item_texture_wear", "set_item_texture_wear" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Hidden()
		.AffectsMarketName(),
	SAttributeDefinitionInfo( 726, "cloak_consume_on_feign_death_activate", "cloak_consume_on_feign_death_activate" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_ConsumeCloakFeignDeath" )
		.WeaponData( "CloakConsumeOnFeignDeathActivate" ),
	SAttributeDefinitionInfo( 727, "stickybomb_charge_damage_increase", "stickybomb_charge_damage_increase" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_stickybomb_charge_damage_increase" ),
	SAttributeDefinitionInfo( 728, "NoCloakWhenCloaked", "NoCloakWhenCloaked" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_NoCloakWhenCloaked" ),
	SAttributeDefinitionInfo( 729, "ReducedCloakFromAmmo", "ReducedCloakFromAmmo" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_ReducedCloakFromAmmo" ),
	SAttributeDefinitionInfo( 731, "weapon_allow_inspect", "weapon_allow_inspect" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 732, "metal_pickup_decreased", "mult_metal_pickup" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_metal_pickup_decreased" ),
	SAttributeDefinitionInfo( 733, "lose hype on take damage", "lose_hype_on_take_damage" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_losehypeontakedamage" ),
	SAttributeDefinitionInfo( 735, "crit_vs_burning_FLARES_DISPLAY_ONLY", "crit_vs_burning_FLARES_DISPLAY_ONLY" )
		.Format( ATTDESCFORM_VALUE_IS_OR )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_CritVsBurning" )
		.WeaponData( "CritVsBurningFlaresDisplayOnly" ),
	SAttributeDefinitionInfo( 736, "speed_boost_on_kill", "speed_boost_on_kill" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_SpeedBoostOnKill" ),
	SAttributeDefinitionInfo( 737, "speed_boost_on_hit", "speed_boost_on_hit" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_SpeedBoostOnHit" ),
	SAttributeDefinitionInfo( 738, "spunup_damage_resistance", "spunup_damage_resistance" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_spup_damage_resistance" ),
	SAttributeDefinitionInfo( 739, "ubercharge overheal rate penalty", "mult_medigun_overheal_uberchargerate" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_OverhealUberchargeRate_Negative" ),
	SAttributeDefinitionInfo( 740, "reduced_healing_from_medics", "mult_healing_from_medics" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_HealingFromMedics_Negative" ),
	SAttributeDefinitionInfo( 741, "health on radius damage", "add_health_on_radius_damage" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_HealthOnRadiusDamage" )
		.ArmoryDesc( "on_hit" ),
	SAttributeDefinitionInfo( 744, "hide crate series number", "hide_crate_series_number" )
		.Hidden()
		.StoredAsInteger(),
	SAttributeDefinitionInfo( 745, "has team color paintkit", "has_team_color_paintkit" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_NEUTRAL )
		.Description( "#Attrib_HasTeamColorPaintkit" )
		.StoredAsInteger(),
	SAttributeDefinitionInfo( 747, "hat only unusual effect", "hat_only_unusual_effect" )
		.Format( ATTDESCFORM_VALUE_IS_PARTICLE_INDEX )
		.Effect( ATTRIB_EFFECT_UNUSUAL )
		.Hidden()
		.AffectsMarketName(),
	SAttributeDefinitionInfo( 749, "texture_wear_default", "texture_wear_default" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 750, "taunt only unusual effect", "taunt_only_unusual_effect" )
		.Format( ATTDESCFORM_VALUE_IS_PARTICLE_INDEX )
		.Effect( ATTRIB_EFFECT_UNUSUAL )
		.Hidden()
		.StoredAsInteger()
		.AffectsMarketName(),
	SAttributeDefinitionInfo( 752, "is giger counter", "is_giger_counter" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Hidden()
		.WeaponData( "IsGigerCounter" ),
	SAttributeDefinitionInfo( 777, "non economy", "non_economy" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_NEUTRAL )
		.Description( "#Attrib_NonEconomyItem" )
		.Hidden(),
	SAttributeDefinitionInfo( 778, "charge meter on hit", "charge_meter_on_hit" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_HitsRefillMeter" )
		.WeaponData( "ChargeMeterOnHit" ),
	SAttributeDefinitionInfo( 779, "minicrit_boost_when_charged", "minicrit_boost_when_charged" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_MiniCritBoost_WhenCharged" )
		.WeaponData( "MiniCritBoostWhenCharged" ),
	SAttributeDefinitionInfo( 780, "minicrit_boost_charge_rate", "minicrit_boost_charge_rate" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_MiniCritBoost_ChargeRate" )
		.WeaponData( "MiniCritBoostChargeRate" ),
	SAttributeDefinitionInfo( 781, "is_a_sword", "is_a_sword" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_NEUTRAL )
		.Description( "#Attrib_IsASword" )
		.WeaponData( "IsASword" ),
	SAttributeDefinitionInfo( 782, "ammo gives charge", "ammo_gives_charge" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_AmmoGivesCharge" ),
	SAttributeDefinitionInfo( 783, "extinguish restores health", "extinguish_restores_health" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_ExtinguishRestoresHealth" )
		.WeaponData( "ExtinguishRestoresHealth" ),
	SAttributeDefinitionInfo( 784, "extinguish reduces cooldown", "extinguish_reduces_cooldown" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_ExtinguishReducesCooldown" )
		.WeaponData( "ExtinguishReducesCooldown" ),
	SAttributeDefinitionInfo( 785, "cannot giftwrap", "cannot_giftwrap" )
		.Hidden()
		.StoredAsInteger(),
	SAttributeDefinitionInfo( 786, "tool needs giftwrap", "tool_needs_giftwrap" )
		.Hidden()
		.StoredAsInteger(),
	SAttributeDefinitionInfo( 787, "fuse bonus", "fuse_mult" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_Fuse_Bonus" )
		.WeaponData( "FuseTimeScale" ),
	SAttributeDefinitionInfo( 788, "move speed bonus shield required", "mult_player_movespeed_shieldrequired" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_MoveSpeed_Bonus_ShieldRequired" )
		.ArmoryDesc( "on_wearer" ),
	SAttributeDefinitionInfo( 789, "damage bonus bullet vs sentry target", "mult_dmg_bullet_vs_sentry_target" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_DamageBonusAgainstSentryTarget" )
		.WeaponData( "DamageBonusBulletVsSentryTarget" ),
	SAttributeDefinitionInfo( 790, "mod teleporter cost", "mod_teleporter_cost" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_TeleporterBuildCost" )
		.WeaponData( "TeleporterCost" ),
	SAttributeDefinitionInfo( 791, "damage blast push", "damage_blast_push" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_DamageBlastPush" ),
	SAttributeDefinitionInfo( 792, "move speed bonus resource level", "mult_player_movespeed_resource_level" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 793, "hype on damage", "hype_on_damage" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_HypeOnDamage" ),
	SAttributeDefinitionInfo( 794, "dmg taken from fire reduced on active", "mult_dmgtaken_from_fire_active" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_DmgTaken_From_Fire_ReducedActive" )
		.ArmoryDesc( "on_wearer" )
		.WeaponData( "DamageTakenFromFireReducedOnActive" ),
	SAttributeDefinitionInfo( 795, "damage bonus vs burning", "mult_dmg_vs_burning" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_DmgBonusVsBurning" ),
	SAttributeDefinitionInfo( 796, "min_viewmodel_offset", "min_viewmodel_offset" )
		.Type( "string" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Hidden()
		.WeaponData( "MinViewmodelOffset" ),
	SAttributeDefinitionInfo( 797, "dmg pierces resists absorbs", "mod_pierce_resists_absorbs" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_PierceResists" )
		.WeaponData( "DamagePiercesResistsAbsorbs" ),
	SAttributeDefinitionInfo( 798, "energy buff dmg taken multiplier", "energy_buff_dmg_taken_multiplier" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_EnergyBuffDmdTakenMultipier" ),
	SAttributeDefinitionInfo( 799, "lose revenge crits on death DISPLAY ONLY", "lose_revenge_crits_on_death_DISPLAY_ONLY" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_LoseRevengeCritsOnDeath" )
		.WeaponData( "LoseRevengeCritsOnDeathDisplayOnly" ),
	SAttributeDefinitionInfo( 800, "patient overheal penalty", "mult_patient_overheal_penalty" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_PatientOverheal_Penalty" )
		.ArmoryDesc( "on_wearer" )
		.WeaponData( "PatientOverhealPenalty" ),
	SAttributeDefinitionInfo( 801, "item_meter_charge_rate", "item_meter_charge_rate" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Hidden()
		.WeaponData( "ItemMeterChargeRate" ),
	SAttributeDefinitionInfo( 804, "mult_spread_scale_first_shot", "mult_spread_scale_first_shot" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 806, "tool_target_item_icon_offset", "tool_target_item_icon_offset" )
		.Type( "string" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 807, "add_head_on_kill", "add_head_on_kill" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_AddHeadOnKill" )
		.ArmoryDesc( "on_hit" ),
	SAttributeDefinitionInfo( 808, "mult_spread_scales_consecutive", "mult_spread_scales_consecutive" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_SpreadPenaltyScalesCons" )
		.ArmoryDesc( "on_hit" ),
	SAttributeDefinitionInfo( 809, "fixed_shot_pattern", "fixed_shot_pattern" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_FixedShotPattern" ),
	SAttributeDefinitionInfo( 810, "mod_cloak_no_regen_from_items", "mod_cloak_no_regen_from_items" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_NoCloakFromAmmo" )
		.WeaponData( "CloakNoRegenFromItems" ),
	SAttributeDefinitionInfo( 811, "ubercharge_preserved_on_spawn_max", "ubercharge_preserved_on_spawn_max" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_UberchargeSavedOnHit" )
		.ArmoryDesc( "on_hit" )
		.WeaponData( "UberchargePreservedOnSpawnMax" ),
	SAttributeDefinitionInfo( 812, "mod_air_control_blast_jump", "mod_air_control_blast_jump" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_AirControlBlastJump" )
		.WeaponData( "AirControlBlastJump" ),
	SAttributeDefinitionInfo( 813, "spunup_push_force_immunity", "spunup_push_force_immunity" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_SpunUpPushForceResist" ),
	SAttributeDefinitionInfo( 814, "mod_mark_attacker_for_death", "mod_mark_attacker_for_death" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.WeaponData( "MarkAttackerForDeath" ),
	SAttributeDefinitionInfo( 815, "use_model_cache_icon", "use_model_cache_icon" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Hidden()
		.StoredAsInteger(),
	SAttributeDefinitionInfo( 816, "mod_disguise_consumes_cloak", "mod_disguise_consumes_cloak" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_DisguiseConsumesCloak" ),
	SAttributeDefinitionInfo( 817, "inspect_viewmodel_offset", "inspect_viewmodel_offset" )
		.Type( "string" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Hidden()
		.WeaponData( "InspectViewmodelOffset" ),
	SAttributeDefinitionInfo( 818, "is_passive_weapon", "is_passive_weapon" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Hidden(),
	SAttributeDefinitionInfo( 819, "no_jump", "no_jump" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Hidden(),
	SAttributeDefinitionInfo( 820, "no_duck", "no_duck" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Hidden(),
	SAttributeDefinitionInfo( 821, "no_attack", "no_attack" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Hidden(),
	SAttributeDefinitionInfo( 822, "airblast_destroy_projectile", "airblast_destroy_projectile" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEUTRAL )
		.Description( "#Attrib_AirblastDestroyProjectile" ),
	SAttributeDefinitionInfo( 823, "airblast_pushback_disabled", "airblast_pushback_disabled" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEGATIVE ),
	SAttributeDefinitionInfo( 824, "airblast_pushback_no_stun", "airblast_pushback_no_stun" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_NEGATIVE ),
	SAttributeDefinitionInfo( 825, "airblast_pushback_no_viewpunch", "airblast_pushback_no_viewpunch" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEGATIVE ),
	SAttributeDefinitionInfo( 826, "airblast_deflect_projectiles_disabled", "airblast_deflect_projectiles_disabled" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEGATIVE ),
	SAttributeDefinitionInfo( 827, "airblast_put_out_teammate_disabled", "airblast_put_out_teammate_disabled" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEGATIVE ),
	SAttributeDefinitionInfo( 829, "afterburn duration", "afterburn_duration_mult" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_POSITIVE, nullptr }, { ATTRIB_EFFECT_NEGATIVE, nullptr } ),
	SAttributeDefinitionInfo( 830, "aoe_deflection", "aoe_deflection" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEUTRAL ),
	SAttributeDefinitionInfo( 831, "mult_end_flame_size", "mult_end_flame_size" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 832, "airblast_give_teammate_speed_boost", "airblast_give_teammate_speed_boost" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE ),
	SAttributeDefinitionInfo( 833, "airblast_turn_projectile_to_ammo", "airblast_turn_projectile_to_ammo" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEUTRAL ),
	SAttributeDefinitionInfo( 834, "paintkit_proto_def_index", "paintkit_proto_def_index" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_NEUTRAL )
		.StoredAsInteger()
		.AffectsMarketName(),
	SAttributeDefinitionInfo( 835, "taunt_attr_player_invis_percent", "taunt_attr_player_invis_percent" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 837, "redirected_flame_size_mult", "redirected_flame_size_mult" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE ),
	SAttributeDefinitionInfo( 838, "flame_reflect_on_collision", "flame_reflect_on_collision" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE ),
	SAttributeDefinitionInfo( 839, "flame_spread_degree", "flame_spread_degree" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE ),
	SAttributeDefinitionInfo( 840, "holster_anim_time", "holster_anim_time" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_NEGATIVE ),
	SAttributeDefinitionInfo( 841, "flame_gravity", "flame_gravity" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 842, "flame_ignore_player_velocity", "flame_ignore_player_velocity" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 843, "flame_drag", "flame_drag" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 844, "flame_speed", "flame_speed" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 845, "grenades1_resupply_denied", "grenades1_resupply_denied" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Hidden()
		.WeaponData( "Grenades1ResupplyDenied" ),
	SAttributeDefinitionInfo( 846, "grenades2_resupply_denied", "grenades2_resupply_denied" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Hidden(),
	SAttributeDefinitionInfo( 847, "grenades3_resupply_denied", "grenades3_resupply_denied" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Hidden(),
	SAttributeDefinitionInfo( 848, "item_meter_resupply_denied", "item_meter_resupply_denied" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_MeterResupplyDenied" )
		.WeaponData( "ItemMeterResupplyDenied" ),
	SAttributeDefinitionInfo( 851, "mult_player_movespeed_active", "mult_player_movespeed_active" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_MoveSpeed_Bonus" )
		.ArmoryDesc( "on_active" )
		.WeaponData( "MoveSpeedScaleWhileActive" ),
	SAttributeDefinitionInfo( 852, "mult_dmgtaken_active", "mult_dmgtaken_active" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_DmgTaken_Increased" )
		.ArmoryDesc( "on_active" ),
	SAttributeDefinitionInfo( 853, "mult_patient_overheal_penalty_active", "mult_patient_overheal_penalty_active" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_PatientOverheal_Penalty" )
		.ArmoryDesc( "on_active" ),
	SAttributeDefinitionInfo( 854, "mult_health_fromhealers_penalty_active", "mult_health_fromhealers_penalty_active" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_HealthFromHealers_Reduced" )
		.ArmoryDesc( "on_wearer" ),
	SAttributeDefinitionInfo( 855, "mod_maxhealth_drain_rate", "mod_maxhealth_drain_rate" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_MaxHealthDrain" )
		.ArmoryDesc( "on_active" ),
	SAttributeDefinitionInfo( 856, "item_meter_charge_type", "item_meter_charge_type" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Hidden()
		.WeaponData( "ItemMeterChargeType" ),
	SAttributeDefinitionInfo( 859, "max_flame_reflection_count", "max_flame_reflection_count" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Hidden(),
	SAttributeDefinitionInfo( 860, "flame_reflection_add_life_time", "flame_reflection_add_life_time" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 861, "reflected_flame_dmg_reduction", "reflected_flame_dmg_reduction" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Hidden(),
	SAttributeDefinitionInfo( 862, "flame_lifetime", "flame_lifetime" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 863, "flame_random_life_time_offset", "flame_random_life_time_offset" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 865, "flame_up_speed", "flame_up_speed" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 866, "custom_paintkit_seed_lo", "custom_paintkit_seed_lo" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Hidden()
		.StoredAsInteger(),
	SAttributeDefinitionInfo( 867, "custom_paintkit_seed_hi", "custom_paintkit_seed_hi" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Hidden()
		.StoredAsInteger(),
	SAttributeDefinitionInfo( 868, "crit_dmg_falloff", "crit_dmg_falloff" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_Dmg_Crit_Falloff" )
		.WeaponData( "CritDamageFalloff" ),
	SAttributeDefinitionInfo( 869, "crits_become_minicrits", "crits_become_minicrits" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_CritsBecomeMinicrits" )
		.WeaponData( "CritsBecomeMiniCrits" ),
	SAttributeDefinitionInfo( 870, "falling_impact_radius_pushback", "falling_impact_radius_pushback" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_ImpactPushback" )
		.WeaponData( "FallingImpactRadiusPushback" ),
	SAttributeDefinitionInfo( 871, "falling_impact_radius_stun", "falling_impact_radius_stun" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_ImpactStun" ),
	SAttributeDefinitionInfo( 872, "thermal_thruster_air_launch", "thermal_thruster_air_launch" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_ThermalThrusterAirLaunch" )
		.Hidden(),
	SAttributeDefinitionInfo( 874, "mult_item_meter_charge_rate", "mult_item_meter_charge_rate" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Description( "#Attrib_ChargeMeterRateMult" ),
	SAttributeDefinitionInfo( 875, "explode_on_ignite", "explode_on_ignite" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Description( "#Attrib_ExplodeOnIgnite" ),
	SAttributeDefinitionInfo( 876, "lunchbox healing decreased", "lunchbox_healing_scale" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_LunchboxHealingDecreased" )
		.WeaponData( "LunchboxHealingDecreased" ),
	SAttributeDefinitionInfo( 877, "speed_boost_on_hit_enemy", "speed_boost_on_hit_enemy" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_SpeedBoostEnemy" ),
	SAttributeDefinitionInfo( 878, "item_meter_starts_empty_DISPLAY_ONLY", "item_meter_starts_empty_DISPLAY_ONLY" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_MeterStartsEmpty" ),
	SAttributeDefinitionInfo( 879, "item_meter_charge_type_3_DISPLAY_ONLY", "item_meter_charge_type_3_DISPLAY_ONLY" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_MeterChargeType3" )
		.WeaponData( "ItemMeterChargeType3DisplayOnly" ),
	SAttributeDefinitionInfo( 880, "repair health to metal ratio DISPLAY ONLY", "repair_health_to_metal_ratio_DISPLAY_ONLY" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_RepairHealthToMetalRatio" )
		.WeaponData( "RepairHealthToMetalRatioDisplayOnly" ),
	SAttributeDefinitionInfo( 881, "health drain medic", "add_health_regen" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_HealthDrainMedic" )
		.ArmoryDesc( "on_wearer" )
		.WeaponData( "HealthDrain" ),
	SAttributeDefinitionInfo( 1000, "CARD: damage bonus", "mult_dmg" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_DamageDone_Positive" )
		.UserGenerated( 1 ),
	SAttributeDefinitionInfo( 1001, "CARD: dmg taken from bullets reduced", "mult_dmgtaken_from_bullets" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_DmgTaken_From_Bullets_Reduced" )
		.UserGenerated( 1 )
		.ArmoryDesc( "on_wearer" ),
	SAttributeDefinitionInfo( 1002, "CARD: move speed bonus", "mult_player_movespeed" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_MoveSpeed_Bonus" )
		.UserGenerated( 1 )
		.ArmoryDesc( "on_wearer" ),
	SAttributeDefinitionInfo( 1003, "CARD: health regen", "add_health_regen" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_HealthRegen" )
		.UserGenerated( 1 )
		.ArmoryDesc( "on_wearer" ),
	SAttributeDefinitionInfo( 1004, "SPELL: set item tint RGB", "set_item_tint_rgb_override" )
		.Format( ATTDESCFORM_VALUE_IS_FROM_LOOKUP_TABLE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_HalloweenSpell_RGB" )
		.UserGenerated( 2 ),
	SAttributeDefinitionInfo( 1005, "SPELL: set Halloween footstep type", "halloween_footstep_type" )
		.Format( ATTDESCFORM_VALUE_IS_FROM_LOOKUP_TABLE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_HalloweenSpell_Footstep" )
		.UserGenerated( 2 ),
	SAttributeDefinitionInfo( 1006, "SPELL: Halloween voice modulation", "halloween_voice_modulation" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_HalloweenSpell_Voice" )
		.UserGenerated( 2 ),
	SAttributeDefinitionInfo( 1007, "SPELL: Halloween pumpkin explosions", "halloween_pumpkin_explosions" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_HalloweenSpell_PumpkinBombs" )
		.UserGenerated( 2 ),
	SAttributeDefinitionInfo( 1008, "SPELL: Halloween green flames", "halloween_green_flames" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_HalloweenSpell_GreenFlames" )
		.UserGenerated( 2 ),
	SAttributeDefinitionInfo( 1009, "SPELL: Halloween death ghosts", "halloween_death_ghosts" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_HalloweenSpell_DeathGhosts" )
		.UserGenerated( 2 ),
	SAttributeDefinitionInfo( 1030, "Attack not cancel charge", "attack_not_cancel_charge" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden()
		.UserGenerated( 1 ),
	SAttributeDefinitionInfo( 2011, "end drop date", "end_drop_date" )
		.Type( "string" )
		.Format( ATTDESCFORM_VALUE_IS_DATE ),
	SAttributeDefinitionInfo( 2012, "tool target item", "tool_target_item" )
		.Hidden()
		.AffectsMarketName(),
	SAttributeDefinitionInfo( 2013, "killstreak effect", "killstreak_effect" )
		.Format( ATTDESCFORM_VALUE_IS_KILLSTREAKEFFECT_INDEX )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_KillStreakEffect" )
		.AffectsRecipeComponentName(),
	SAttributeDefinitionInfo( 2014, "killstreak idleeffect", "killstreak_idleeffect" )
		.Format( ATTDESCFORM_VALUE_IS_KILLSTREAK_IDLEEFFECT_INDEX )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_KillStreakIdleEffect" )
		.AffectsRecipeComponentName(),
	SAttributeDefinitionInfo( 2021, "additional halloween response criteria name", "additional_halloween_response_criteria_name" )
		.Type( "string" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden(),
	SAttributeDefinitionInfo( 2024, "item name text override", "item_name_text_override" )
		.Type( "string" )
		.Hidden(),
	SAttributeDefinitionInfo( 2025, "killstreak tier", "killstreak_tier" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_KillStreakTier" )
		.AffectsMarketName(),
	SAttributeDefinitionInfo( 2026, "wide item level", "wide_item_level" )
		.Hidden()
		.StoredAsInteger(),
	SAttributeDefinitionInfo( 2027, "is australium item", "is_australium_item" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Hidden()
		.AffectsMarketName(),
	SAttributeDefinitionInfo( 2028, "is marketable", "is_marketable" )
		.Hidden(),
	SAttributeDefinitionInfo( 2029, "allowed in medieval mode", "allowed_in_medieval_mode" )
		.Hidden()
		.WeaponData( "AllowedInMedievalMode" ),
	SAttributeDefinitionInfo( 2030, "crit on hard hit", "crit_on_hard_hit" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Hidden()
		.WeaponData( "CritOnHardHit" ),
	SAttributeDefinitionInfo( 2031, "series number", "series_number" )
		.Hidden()
		.AffectsMarketName(),
	SAttributeDefinitionInfo( 2032, "recipe no partial complete", "recipe_no_partial_complete" )
		.Hidden(),
	SAttributeDefinitionInfo( 2034, "kill refills meter", "kill_refills_meter" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_KillsRefillMeter" )
		.WeaponData( "KillRefillsMeter" ),
	SAttributeDefinitionInfo( 2043, "upgrade rate decrease", "upgrade_rate_mod" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_UpgradeRate_Decreased" ),
	SAttributeDefinitionInfo( 2046, "is commodity", nullptr )
		.Hidden(),
	SAttributeDefinitionInfo( 2048, "voice pitch scale", "voice_pitch_scale" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_NoDoubleJump" )
		.Hidden(),
	SAttributeDefinitionInfo( 2049, "gunslinger punch combo", "gunslinger_punch_combo" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_GunslingerPunchCombo" )
		.WeaponData( "GunslingerPunchCombo" ),
	SAttributeDefinitionInfo( 2051, "quest loaner id low", nullptr )
		.Hidden()
		.StoredAsInteger(),
	SAttributeDefinitionInfo( 2052, "quest loaner id hi", nullptr )
		.Hidden()
		.StoredAsInteger(),
	SAttributeDefinitionInfo( 2053, "is_festivized", "is_festivized" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_UNUSUAL )
		.Description( "#Attrib_IsFestivized" )
		.AffectsMarketName(),
	SAttributeDefinitionInfo( 2054, "fire particle blue", nullptr )
		.Type( "string" )
		.Hidden(),
	SAttributeDefinitionInfo( 2055, "fire particle red", nullptr )
		.Type( "string" )
		.Hidden(),
	SAttributeDefinitionInfo( 2056, "fire particle blue crit", nullptr )
		.Type( "string" )
		.Hidden(),
	SAttributeDefinitionInfo( 2057, "fire particle red crit", nullptr )
		.Type( "string" )
		.Hidden(),
	SAttributeDefinitionInfo( 2058, "meter_label", nullptr )
		.Type( "string" )
		.Hidden()
		.WeaponData( "MeterLabel" ),
	SAttributeDefinitionInfo( 2059, "item_meter_damage_for_full_charge", "item_meter_damage_for_full_charge" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Hidden()
		.WeaponData( "ItemMeterDamageForFullCharge" ),
	SAttributeDefinitionInfo( 2062, "airblast cost scale hidden", "mult_airblast_cost" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Hidden(),
	SAttributeDefinitionInfo( 2063, "dragons fury positive properties", "dragons_fury_positive_properties" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#TF_Weapon_DragonsFury_PositiveDesc" )
		.WeaponData( "DragonsFuryPositiveProperties" ),
	SAttributeDefinitionInfo( 2064, "dragons fury negative properties", "dragons_fury_negative_properties" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#TF_Weapon_DragonsFury_NegativeDesc" )
		.WeaponData( "DragonsFuryNegativeProperties" ),
	SAttributeDefinitionInfo( 2065, "dragons fury neutral properties", "dragons_fury_neutral_properties" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_NEUTRAL )
		.Description( "#TF_Weapon_DragonsFury_NeutralDesc" )
		.WeaponData( "DragonsFuryNeutralProperties" ),
	SAttributeDefinitionInfo( 2066, "force center wrap", nullptr )
		.Hidden(),
	SAttributeDefinitionInfo( 2067, "attack_minicrits_and_consumes_burning", "attack_minicrits_and_consumes_burning" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_ConsumesBurning" ),
	SAttributeDefinitionInfo( 3000, "item slot criteria 1", "item_slot_criteria" )
		.Type( "item_slot_criteria" ),
	SAttributeDefinitionInfo( 3002, "item slot criteria 2", "item_slot_criteria" )
		.Type( "item_slot_criteria" ),
	SAttributeDefinitionInfo( 3004, "item slot criteria 3", "item_slot_criteria" )
		.Type( "item_slot_criteria" ),
	SAttributeDefinitionInfo( 3006, "item slot criteria 4", "item_slot_criteria" )
		.Type( "item_slot_criteria" ),
	SAttributeDefinitionInfo( 3008, "item slot criteria 5", "item_slot_criteria" )
		.Type( "item_slot_criteria" ),
	SAttributeDefinitionInfo( 3010, "item slot criteria 6", "item_slot_criteria" )
		.Type( "item_slot_criteria" ),
	SAttributeDefinitionInfo( 3012, "item slot criteria 7", "item_slot_criteria" )
		.Type( "item_slot_criteria" ),
	SAttributeDefinitionInfo( 3014, "item slot criteria 8", "item_slot_criteria" )
		.Type( "item_slot_criteria" ),
	SAttributeDefinitionInfo( 4000, "sniper headshot delay", "add_sniper_headshot_delay" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_SniperHeadshotDelay" )
		.WeaponData( "HeadshotDelayBonus" ),
	SAttributeDefinitionInfo( 4001, "crit damage penalty", "mult_crit_dmg" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_CritDamagePenalty" )
		.WeaponData( "CritDamagePenalty" ),
	SAttributeDefinitionInfo( 4002, "headshot slows target", "headshot_slow_duration" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_HeadshotSlowsTarget" )
		.WeaponData( "HeadshotSlowsTarget" ),
	SAttributeDefinitionInfo( 4003, "wet immunity", "wet_immunity" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_WetImmunity" )
		.WeaponData( "WetImmunity" ),
	SAttributeDefinitionInfo( 4004, "bleed immunity", "bleed_immunity" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_BleedImmunity" )
		.WeaponData( "BleedImmunity" ),
	SAttributeDefinitionInfo( 4005, "dmg taken from melee reduced", "mult_dmgtaken_from_melee" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_DmgTakenFromMeleeReduced" )
		.WeaponData( "DamageTakenFromMeleeReduced" ),
	SAttributeDefinitionInfo( 4006, "aiming flinch reduced", "mult_aiming_flinch" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_AimingFlinchReduced" )
		.WeaponData( "AimingFlinchReduced" ),
	SAttributeDefinitionInfo( 4007, "jar coating duration", "jar_coating_duration" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_JarCoatingDuration" )
		.WeaponData( "JarCoatingDuration" ),
	SAttributeDefinitionInfo( 4008, "dmg falloff reduced no rampup", "mult_dmg_distance_falloff" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_DmgFalloffReducedNoRampup" )
		.WeaponData( "DamageFalloffReducedNoRampup" ),
	SAttributeDefinitionInfo( 4009, "building max level penalty", "add_building_max_level" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_BuildingMaxLevelPenalty" )
		.WeaponData( "BuildingMaxLevelPenalty" ),
	SAttributeDefinitionInfo( 4010, "teleporter max level penalty", "add_teleporter_max_level" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_TeleporterMaxLevelPenalty" )
		.WeaponData( "TeleporterMaxLevelPenalty" ),
	SAttributeDefinitionInfo( 4011, "redeploy time decreased", "mult_redeploy_time" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_RedeployTimeDecreased" )
		.WeaponData( "RedeployTimeDecreased" ),
	SAttributeDefinitionInfo( 4012, "teleporter health penalty", "mult_teleporter_health" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_TeleporterHealthPenalty" )
		.WeaponData( "TeleporterHealthPenalty" ),
	SAttributeDefinitionInfo( 4013, "teleporter recharge time decreased", "mult_teleporter_recharge_rate" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_TeleporterRechargeTimeDecreased" )
		.WeaponData( "TeleporterRechargeTimeDecreased" ),
	SAttributeDefinitionInfo( 4014, "heal on backstab kill", "heal_on_backstab_kill" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_HealOnBackstabKill" )
		.WeaponData( "HealOnBackstabKill" ),
	SAttributeDefinitionInfo( 4015, "backstab angle widened", "add_backstab_cos" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_BackstabAngleWidened" )
		.WeaponData( "BackstabAngleWidened" ),
	SAttributeDefinitionInfo( 4016, "no cloak damage resistance", "cloak_no_damage_resistance" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_NoCloakDamageResistance" )
		.WeaponData( "NoCloakDamageResistance" ),
	SAttributeDefinitionInfo( 4017, "no disguise while cloaked", "disguise_blocked_while_cloaked" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_NoDisguiseWhileCloaked" )
		.WeaponData( "NoDisguiseWhileCloaked" ),
	SAttributeDefinitionInfo( 4018, "speed boost on backstab kill", "speed_boost_on_backstab_kill" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_SpeedBoostOnBackstabKill" )
		.WeaponData( "SpeedBoostOnBackstabKill" ),
	SAttributeDefinitionInfo( 4019, "cloak flicker on any damage", "cloak_flicker_on_damage" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_CloakFlickerOnDamage" )
		.WeaponData( "CloakFlickerOnAnyDamage" ),
	SAttributeDefinitionInfo( 4020, "reload while cloaked", "cloak_silent_reload" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_ReloadWhileCloaked" )
		.WeaponData( "ReloadWhileCloaked" ),
	SAttributeDefinitionInfo( 4021, "no cloak damage flicker", "cloak_no_damage_flicker" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_NoCloakDamageFlicker" )
		.WeaponData( "NoCloakDamageFlicker" ),
	SAttributeDefinitionInfo( 4022, "sapper spy damage vulnerability", "mult_sapper_spy_damage_taken" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_SapperSpyDamageVulnerability" )
		.WeaponData( "SapperSpyDamageVulnerability" ),
	SAttributeDefinitionInfo( 4023, "cloak blink time penalty", "cloak_blink_time_penalty" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_CloakBlinkTimePenalty" )
		.WeaponData( "CloakBlinkTimePenalty" ),
	SAttributeDefinitionInfo( 4024, "quiet unstealth", "set_quiet_unstealth" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_QuietUnstealth" )
		.WeaponData( "QuietUnstealth" ),
	SAttributeDefinitionInfo( 4026, "melee attack delay", "mult_melee_smack_delay" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_NEGATIVE, "#Attrib_MeleeAttackDelayIncreased" }, { ATTRIB_EFFECT_POSITIVE, "#Attrib_MeleeAttackDelayDecreased" } ),
	SAttributeDefinitionInfo( 4027, "move speed bonus while active", "add_player_movespeed_active" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_MoveSpeedBonusWhileActive" )
		.WeaponData( "MoveSpeedBonusWhileActive" ),
	SAttributeDefinitionInfo( 4028, "spun up move speed", "add_player_aiming_movespeed" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_POSITIVE, "#Attrib_SpunUpMoveSpeedBonus" }, { ATTRIB_EFFECT_NEGATIVE, "#Attrib_SpunUpMoveSpeedPenalty" } )
		.WeaponData( "SpunUpMoveSpeed" ),
	SAttributeDefinitionInfo( 4030, "minigun spindown time", "mult_minigun_spindown_time" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_NEGATIVE, "#Attrib_MinigunSpindownTimeIncreased" }, { ATTRIB_EFFECT_POSITIVE, "#Attrib_MinigunSpindownTimeDecreased" } )
		.WeaponData( "SpinDownTimeScale" )
		.ComparedWithinItemClass(),
	SAttributeDefinitionInfo( 4032, "crit on consecutive hit", "crit_on_consecutive_hit" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_CritOnConsecutiveHit" )
		.WeaponData( "CritOnConsecutiveHit" ),
	SAttributeDefinitionInfo( 4033, "health gain penalty", "mult_health_gain" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_HealthGainPenalty" )
		.WeaponData( "HealthGainPenalty" ),
	SAttributeDefinitionInfo( 4034, "slow self on holster", "slow_self_on_holster" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_SlowSelfOnHolster" )
		.WeaponData( "SlowSelfOnHolster" ),
	SAttributeDefinitionInfo( 4035, "minigun afterburn per bullet", "minigun_afterburn_per_bullet" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_MinigunAfterburnPerBullet" )
		.WeaponData( "MinigunAfterburnPerBullet" ),
	SAttributeDefinitionInfo( 4036, "blast dmg to self", "blast_dmg_to_self" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_NEGATIVE, "#Attrib_BlastDamageToSelf_Increased" }, { ATTRIB_EFFECT_POSITIVE, "#Attrib_BlastDamageToSelfDecreased" } )
		.WeaponData( "BlastDamageToSelf" ),
	SAttributeDefinitionInfo( 4037, "sticky arm on surface only", "sticky_arm_on_surface_only" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_StickyArmOnSurfaceOnly" )
		.WeaponData( "StickyArmOnSurfaceOnly" ),
	SAttributeDefinitionInfo( 4038, "stickybomb no charge", "stickybomb_no_charge" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_StickybombNoCharge" )
		.WeaponData( "StickybombNoCharge" ),
	SAttributeDefinitionInfo( 4039, "grenade explode on world contact", "grenade_explode_on_world_contact" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_GrenadeExplodeOnWorldContact" )
		.WeaponData( "GrenadeExplodeOnWorldContact" ),
	SAttributeDefinitionInfo( 4040, "initial reload time decreased", "mult_reload_time_start" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_InitialReloadTimeDecreased" ),
	SAttributeDefinitionInfo( 4041, "max health per head", "decapitation_health_bonus" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_MaxHealthPerHead" )
		.WeaponData( "MaxHealthPerHead" ),
	SAttributeDefinitionInfo( 4042, "move speed per head", "decapitation_move_speed_bonus" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_MoveSpeedPerHead" )
		.WeaponData( "MoveSpeedPerHead" ),
	SAttributeDefinitionInfo( 4043, "move speed additive", "add_player_movespeed" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_POSITIVE, "#Attrib_MoveSpeedBonusAdditive" }, { ATTRIB_EFFECT_NEGATIVE, "#Attrib_MoveSpeedPenaltyAdditive" } )
		.WeaponData( "MoveSpeedBonus" ),
	SAttributeDefinitionInfo( 4044, "explosive recharge time", "stickbomb_recharge_time" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_ExplosiveRechargeTime" )
		.WeaponData( "ExplosiveRechargeTime" ),
	SAttributeDefinitionInfo( 4045, "damage penalty while explosive unready", "mult_dmg_stickbomb_unready" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_DmgPenaltyExplosiveUnready" )
		.WeaponData( "DamagePenaltyWhileExplosiveUnready" ),
	SAttributeDefinitionInfo( 4046, "splash damage penalty", "mult_dmg_splash_indirect" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_SplashDamagePenalty" )
		.WeaponData( "SplashDamageScale" ),
	SAttributeDefinitionInfo( 4047, "flame cooldown time increased", "mult_flame_cooldown_time" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_NEGATIVE, "#Attrib_FlameCooldownTimeIncreased" }, { ATTRIB_EFFECT_POSITIVE, "#Attrib_FlameCooldownTime_Decreased" } ),
	SAttributeDefinitionInfo( 4048, "melee range increased", "melee_range_multiplier" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_MeleeRangeMultiplier" )
		.WeaponData( "MeleeRangeIncreased" ),
	SAttributeDefinitionInfo( 4049, "dmg penalty vs non wet players", "mult_dmg_vs_not_wet" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_DmgPenaltyVsNonWet" )
		.WeaponData( "DamagePenaltyVsNonWetPlayers" ),
	SAttributeDefinitionInfo( 4050, "dmg penalty vs sappers", "mult_dmg_vs_sappers" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_DmgPenaltyVsSappers" )
		.WeaponData( "DamagePenaltyVsSappers" ),
	SAttributeDefinitionInfo( 4051, "crit vs connected players", "crit_vs_healing_connected" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_CritVsHealConnected" )
		.WeaponData( "CritVsConnectedPlayers" ),
	SAttributeDefinitionInfo( 4052, "dmg penalty vs burning", "mult_melee_dmg_vs_burning" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_DmgPenaltyVsBurning" )
		.WeaponData( "DamagePenaltyVsBurning" ),
	SAttributeDefinitionInfo( 4053, "extinguish burning on hit", "extinguish_burning_on_hit" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_ExtinguishBurningOnHit" )
		.WeaponData( "ExtinguishBurningOnHit" ),
	SAttributeDefinitionInfo( 4054, "slow enemy on hit duration", "slow_enemy_on_hit_duration" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_SlowEnemyOnHitDuration" )
		.WeaponData( "SlowEnemyOnHitDuration" ),
	SAttributeDefinitionInfo( 4055, "explosion destroys stickybombs", "explosion_destroys_stickybombs" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_ExplosionDestroysStickybombs" )
		.WeaponData( "ExplosionDestroysStickybombs" ),
	SAttributeDefinitionInfo( 4056, "airblast refire time decreased", "mult_airblast_refire_time" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Display( { ATTRIB_EFFECT_NEGATIVE, "#Attrib_AirblastRefireTime_Increased" }, { ATTRIB_EFFECT_POSITIVE, "#Attrib_AirblastRefireTimeDecreased" } ),
	SAttributeDefinitionInfo( 4057, "airblast cannot reflect projectiles", "airblast_deflect_projectiles_disabled" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_AirblastCannotReflect" )
		.WeaponData( "AirblastCannotReflectProjectiles" ),
	SAttributeDefinitionInfo( 4058, "heal on hit flat", "add_onhit_addhealth_flat" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_HealOnHitFlat" )
		.WeaponData( "HealOnHitFlat" ),
	SAttributeDefinitionInfo( 4059, "mod mini-crit airborne any", "mini_crit_airborne_any" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_MiniCritAirborneAny" )
		.WeaponData( "MiniCritAirborneAny" ),
	SAttributeDefinitionInfo( 4060, "dmg falloff reduced", "mult_dmg_long_range_falloff" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_DmgFalloffReduced" )
		.WeaponData( "DamageFalloffReduced" ),
	SAttributeDefinitionInfo( 4061, "nonrocketjump attackrate penalty", "mul_nonrocketjump_attackrate" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_NonRocketJumpAttackRatePenalty" )
		.WeaponData( "NonRocketJumpAttackRatePenalty" ),
	SAttributeDefinitionInfo( 4062, "fall damage reduced", "mult_dmgtaken_from_fall" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_FallDamageReduced" )
		.WeaponData( "FallDamageReduced" ),
	SAttributeDefinitionInfo( 4063, "consecutive reload time decreased", "mult_reload_time_consecutive" )
		.Format( ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_ConsecutiveReloadTimeDecreased" )
		.WeaponData( "ConsecutiveReloadTimeScale" )
		.ComparedWithinItemClass(),
	SAttributeDefinitionInfo( 4064, "minicrit vs low health", "minicrit_vs_health_fraction" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_MiniCritVsLowHealth" )
		.WeaponData( "MiniCritVsLowHealth" ),
	SAttributeDefinitionInfo( 4065, "crit vs low health", "crit_vs_health_fraction" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_CritVsLowHealth" )
		.WeaponData( "CritVsLowHealth" ),
	SAttributeDefinitionInfo( 4066, "dmg bonus while blast jumping", "mult_dmg_blastjumping" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_DmgBonusBlastJumping" )
		.WeaponData( "DamageBonusWhileBlastJumping" ),
	SAttributeDefinitionInfo( 4067, "dmg penalty while not blast jumping", "mult_dmg_not_blastjumping" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_DmgPenaltyNotBlastJumping" )
		.WeaponData( "DamagePenaltyWhileNotBlastJumping" ),
	SAttributeDefinitionInfo( 4069, "scattergun has self knockback", "set_scattergun_self_knockback" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_NEUTRAL )
		.Description( "#Attrib_ScattergunSelfKnockback" )
		.WeaponData( "ScattergunHasSelfKnockback" ),
	SAttributeDefinitionInfo( 4070, "air jump slows wearer", "air_dash_slow_duration" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_NEGATIVE )
		.Description( "#Attrib_AirJumpSlow" )
		.WeaponData( "AirJumpSlowsWearer" ),
	SAttributeDefinitionInfo( 4071, "air jump height increased", "mult_air_dash_height" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_AirJumpHeight" ),
	SAttributeDefinitionInfo( 4072, "backattack minicrits", "backattack_minicrits" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_BackattackMinicrits" )
		.WeaponData( "BackAttackMiniCrits" ),
	SAttributeDefinitionInfo( 4073, "pellet hits slow target", "pellet_hit_slow_duration" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_PelletHitSlow" )
		.WeaponData( "PelletHitsSlowTarget" ),
	SAttributeDefinitionInfo( 4074, "move speed bonus flag carrier", "add_flag_carrier_movespeed" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_FlagCarrierMoveSpeed" )
		.WeaponData( "MoveSpeedBonusFlagCarrier" ),
	SAttributeDefinitionInfo( 4075, "pd deposit speed increased", "mult_pd_deposit_speed" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_PDDepositSpeed" )
		.WeaponData( "PlayerDestructionDepositSpeed" ),
	SAttributeDefinitionInfo( 4076, "bat launches fireballs DISPLAY ONLY", "desc_bat_launches_fireballs" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_BatLaunchesFireballs" )
		.WeaponData( "BatLaunchesFireballsDisplayOnly" ),
	SAttributeDefinitionInfo( 4077, "bat launches snacks DISPLAY ONLY", "desc_bat_launches_snacks" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_BatLaunchesSnacks" )
		.WeaponData( "BatLaunchesSnacksDisplayOnly" ),
	SAttributeDefinitionInfo( 4079, "dmg bonus with reduced health", "mult_dmg_with_reduced_health" )
		.Format( ATTDESCFORM_VALUE_IS_PERCENTAGE )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_DmgBonusWithReducedHealth" )
		.WeaponData( "DamageBonusWithReducedHealth" ),
	SAttributeDefinitionInfo( 4080, "clip size additive", "add_clipsize" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_INT )
		.Display( { ATTRIB_EFFECT_POSITIVE, "#Attrib_ClipSizeAdditive_Positive" }, { ATTRIB_EFFECT_NEGATIVE, "#Attrib_ClipSizeAdditive_Negative" } ),
	SAttributeDefinitionInfo( 4081, "sniper keeps zoom after shot", "sniper_keep_zoom_after_shot" )
		.Format( ATTDESCFORM_VALUE_IS_ADDITIVE )
		.Value( ATTRVALUE_BOOL )
		.Effect( ATTRIB_EFFECT_POSITIVE )
		.Description( "#Attrib_SniperKeepsZoomAfterShot" )
		.WeaponData( "SniperKeepsZoomAfterShot" ),
};

const int g_nAttributeDefinitionCount = ARRAYSIZE( g_AttributeDefinitions );
