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
#include "tf_crosshair_set.h"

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
	bool HasCrosshair() OVERRIDE { return GetCrosshairEntry() != nullptr; }

protected:
	void Paint() OVERRIDE;
	void FireGameEvent( IGameEvent * event ) OVERRIDE;

private:
	void					UpdateCrosshairSet();
	const SCrosshairEntry	*GetCrosshairEntry();

	C_CrosshairSet		m_CrosshairSet;
	C_SvgTexture		m_SvgTexture;
	CUtlString			m_strLoadedSet;		// value of cl_crosshair_file the set was loaded for
	bool				m_bSetLoaded;

	float				m_flTimeToHideUntil;
};


#endif // HUD_TF_CROSSHAIR_H
