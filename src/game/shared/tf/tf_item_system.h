//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================

#ifndef TF_ITEM_SYSTEM_H
#define TF_ITEM_SYSTEM_H
#ifdef _WIN32
#pragma once
#endif

#include "econ_item_system.h"
#include "tf_item_constants.h"

class CTFItemSystem : public CEconItemSystem
{
};

CTFItemSystem *TFItemSystem( void );

#endif // TF_ITEM_SYSTEM_H
