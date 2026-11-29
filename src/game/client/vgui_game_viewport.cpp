//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//
//=============================================================================//
#include "cbase.h"
#include "clientmode.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//================================================================
// Global startup and shutdown functions for game code in the DLL.
//================================================================

class CViewportClientSystem : public IGameSystem
{
public:
	CViewportClientSystem()
	{
	}

	char const *Name() override { return "CViewportClientSystem"; }
	bool IsPerFrame() override { return false; }

	// Init, shutdown
	bool Init() override
	{
		g_pClientMode->Layout();
		return true;
	}
	void PostInit() override {}
	void Shutdown() override {}
	void LevelInitPreEntity() override {}
	void LevelInitPostEntity() override {}
	void LevelShutdownPreEntity() override {}
	void LevelShutdownPostEntity() override {}
	void SafeRemoveIfDesired() override {}

	void OnSave() override {}
	void OnRestore() override {}

};

static CViewportClientSystem g_ViewportClientSystem;

IGameSystem *ViewportClientSystem()
{
	return &g_ViewportClientSystem;
}
