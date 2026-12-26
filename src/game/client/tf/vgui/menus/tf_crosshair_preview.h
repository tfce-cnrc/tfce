// Purpose: Shows the crosshairs of a crosshair set, for the options page

#ifndef TF_CROSSHAIR_PREVIEW_H
#define TF_CROSSHAIR_PREVIEW_H
#ifdef _WIN32
#pragma once
#endif

#include <vgui_controls/Panel.h>
#include "tf_crosshair_set.h"

//-----------------------------------------------------------------------------
// Purpose: Draws each crosshair in a set side by side, at the size they have in
//          game. They are only made smaller if they don't fit.
//-----------------------------------------------------------------------------
class CTFCrosshairPreview : public vgui::Panel
{
	DECLARE_CLASS_SIMPLE( CTFCrosshairPreview, vgui::Panel );

public:
	CTFCrosshairPreview( vgui::Panel *pParent, const char *pszName );
	~CTFCrosshairPreview();

	// Loads a set. Reloads it if it's the current one, as its files may have changed.
	void	SetCrosshairSet( const char *pszName );
	// flScale has the meaning of cl_crosshair_scale
	void	SetCrosshairScale( float flScale ) { m_flScale = flScale; }
	void	SetCrosshairColor( const Color &clr ) { m_clrCrosshair = clr; }

	void	Paint() OVERRIDE;

private:
	struct SPreviewImage
	{
		int		m_nImage;
		float	m_flScale;
	};

	C_CrosshairSet					m_Set;
	CUtlVector< SPreviewImage >		m_vecImages;	// the set's images that some weapon shows
	CUtlVector< C_SvgTexture * >	m_vecTextures;	// one per image, kept when the set changes
	float							m_flScale;
	Color							m_clrCrosshair;
};

#endif // TF_CROSSHAIR_PREVIEW_H
