//
// Purpose: Describes how a weapon differs from another, for choosing between them.
//
//=============================================================================

#ifndef TF_WEAPON_COMPARISON_H
#define TF_WEAPON_COMPARISON_H
#ifdef _WIN32
#pragma once
#endif

#include "utlvector.h"

class CEconItemView;
struct econ_item_description_line_t;

// Makes the lines that say what changes when a player class swaps its equipped weapon for another
// one, to show instead of the other weapon's attributes. Returns false if there's nothing to
// compare: one of the items isn't a weapon, they go in different slots, or they work the same.
bool TF_GetWeaponComparison( const CEconItemView *pItem, const CEconItemView *pEquippedItem, int iClass, CUtlVector< econ_item_description_line_t > &vecLines );

#endif // TF_WEAPON_COMPARISON_H
