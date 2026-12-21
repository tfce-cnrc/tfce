//
// Purpose: Weapon data read from the item schema instead of weapon scripts.
//
//			A weapon's data is the "weapon_data" block of its item definition,
//			which the definition can have itself or inherit from any of its
//			prefabs, like any other key. An item definition that becomes a
//			different entity per player class can have a block per class in
//			its "weapon_data" ("engineer" { ... }), applied over the rest for
//			that class.
//
//			The block has two kinds of keys, besides those for models, sounds and
//			the like:
//
//			Parameters are the weapon's own numbers, like "Damage". Which ones a
//			weapon reads depends on its entity. See SWeaponParam.
//
//			Behaviors, like "CritVsBurningPlayers", give the weapon an attribute
//			each. Their keys are the WeaponData() of the attribute definitions.
//			They can't be in a class block, because attributes belong to the item.
//
//			Attributes that a weapon gets in game, like MvM upgrades, multiply its
//			parameters and replace its behaviors of the same definition.
//
//=============================================================================

#ifndef TF_WEAPON_SCHEMA_DATA_H
#define TF_WEAPON_SCHEMA_DATA_H
#ifdef _WIN32
#pragma once
#endif

#include "weapon_parse.h"

class CEconItemDefinition;
class CTFWeaponInfo;

// Finds the data of a weapon entity from its item definition. pszEntityClassname and iOwnerClass
// pick the player class block: the class the definition becomes this entity for, preferring the
// owner's. Returns false if there's no definition or it has no weapon data. The handle is still
// valid then, to empty data.
[[nodiscard]] bool TF_LoadWeaponInfo( const CEconItemDefinition *pItemDef, const char *pszEntityClassname, int iOwnerClass, WEAPON_FILE_INFO_HANDLE *phWeaponInfo );

// The data of an item definition for a player class, for code with no weapon entity. NULL if the
// definition has no weapon data.
CTFWeaponInfo *TF_GetWeaponInfo( const CEconItemDefinition *pItemDef, int iClass );

// The definition index of a class's stock weapon in a loadout slot, for effects that look like
// that weapon's without one, like a taunt's explosion. -1 if there's none.
int TF_GetStockWeaponDefIndex( int iClass, int iLoadoutSlot );

// Warns about what's wrong with the weapon data of an item definition, like unknown keys
void TF_CheckWeaponData( const CEconItemDefinition *pItemDef );

#endif // TF_WEAPON_SCHEMA_DATA_H
