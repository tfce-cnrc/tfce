//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================

#include "cbase.h"
#include "tf_item_system.h"
#include "econ_item_inventory.h"
#include "tf_item_inventory.h"

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CTFItemSystem *TFItemSystem( void )
{
	CEconItemSystem *pItemSystem = ItemSystem();
	Assert( dynamic_cast<CTFItemSystem *>( pItemSystem ) != NULL );
	return (CTFItemSystem *)pItemSystem;
}