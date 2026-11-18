//
// Purpose: Weapon data read from the item schema instead of weapon scripts.
//
//			Each weapon entity's data is the "weapon_data" block of the prefab
//			named "weapon_script_<classname>". An item definition can change any
//			of it with a "weapon_data" block of its own, which it inherits through
//			its prefabs like any other key.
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

#define TF_WEAPON_SCRIPT_PREFAB_PREFIX	"weapon_script_"

// Finds the data for a weapon entity, with the item definition's changes when one is given.
// Returns false if the schema has no data for the classname. The handle is still valid then,
// to empty data, as with a missing weapon script.
bool TF_LoadWeaponInfo( const char *pszClassname, const CEconItemDefinition *pItemDef, WEAPON_FILE_INFO_HANDLE *phWeaponInfo );

// The same, for code that only has a classname or weapon alias. NULL if the schema has no data for it.
CTFWeaponInfo *TF_GetWeaponInfo( const char *pszClassname, const CEconItemDefinition *pItemDef = NULL );

// Parses the data of every weapon entity, and parses it all again after the schema reloads.
// Run at level start in place of PrecacheFileWeaponInfoDatabase.
void TF_PrecacheWeaponInfo();

#endif // TF_WEAPON_SCHEMA_DATA_H
