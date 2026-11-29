//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================
#ifndef MODELIMAGEPANEL_H
#define MODELIMAGEPANEL_H
#ifdef _WIN32
#pragma once
#endif

#include "basemodel_panel.h"

class CIconRenderReceiver;

class CModelImagePanel : public CBaseModelPanel
{
DECLARE_CLASS_SIMPLE( CModelImagePanel, CBaseModelPanel );

public:

	// Constructor, Destructor.
	CModelImagePanel( vgui::Panel *pParent, const char *pName );
	virtual ~CModelImagePanel();

	void PerformLayout() OVERRIDE;
	void Paint() OVERRIDE;
	void OnSizeChanged( int wide, int tall ) OVERRIDE;

	void SetMDL( MDLHandle_t handle, void *pProxyData = nullptr ) OVERRIDE;
	void SetMDL( const char *pMDLName, void *pProxyData = nullptr ) OVERRIDE;
	void SetMDLBody( unsigned int nBody );
	void SetMDLSkin( int nSkin );

	void InvalidateImage();

private:
	CIconRenderReceiver *m_pCachedIcon;
	IMaterial			*m_pCachedMaterial;
	int					m_iCachedTextureID;
};

#endif // MODELIMAGEPANEL_H
