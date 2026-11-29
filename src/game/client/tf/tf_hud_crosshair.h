//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef HUD_TF_CROSSHAIR_H
#define HUD_TF_CROSSHAIR_H
#ifdef _WIN32
#pragma once
#endif

#include "hud_crosshair.h"

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CHudTFCrosshair : public CHudCrosshair
{
public:
	DECLARE_CLASS_SIMPLE( CHudTFCrosshair, CHudCrosshair );

	CHudTFCrosshair( const char *name );
	virtual ~CHudTFCrosshair( void );

	void Init() OVERRIDE;
	void LevelShutdown( void ) OVERRIDE;
	bool ShouldDraw() OVERRIDE;

protected:
	void Paint() OVERRIDE;
	void FireGameEvent( IGameEvent * event ) OVERRIDE;

private:
	int					m_iCrosshairTextureID;
	IVguiMatInfo		*m_pCrosshairMaterial;

	char				m_szPreviousCrosshair[256];	// name of the current crosshair
	float				m_flTimeToHideUntil;
};


#endif // HUD_TF_CROSSHAIR_H
