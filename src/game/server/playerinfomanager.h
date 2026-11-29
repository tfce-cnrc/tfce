//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: implementation of player info manager
//
//=============================================================================//
#ifndef PLAYERINFOMANAGER_H
#define PLAYERINFOMANAGER_H
#ifdef _WIN32
#pragma once
#endif


#include "game/server/iplayerinfo.h"

//-----------------------------------------------------------------------------
// Purpose: interface for plugins to get player info
//-----------------------------------------------------------------------------
class CPlayerInfoManager: public IPlayerInfoManager
{
public:
	IPlayerInfo *GetPlayerInfo( edict_t *pEdict ) override;
	CGlobalVars *GetGlobalVars() override;
};

class CPluginBotManager: public IBotManager
{
public:
	IBotController *GetBotController( edict_t *pEdict ) override;
	edict_t *CreateBot( const char *botname ) override;
};

#endif
