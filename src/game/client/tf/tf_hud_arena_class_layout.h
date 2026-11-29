//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================

#ifndef TF_HUD_ARENA_CLASS_LAYOUT_H
#define TF_HUD_ARENA_CLASS_LAYOUT_H
#ifdef _WIN32
#pragma once
#endif

#include "hudelement.h"
#include "tf_imagepanel.h"
#include "tf_controls.h"
#include <vgui_controls/EditablePanel.h>

using namespace vgui;

constexpr int MAX_CLASS_IMAGES	= 12;

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CHudArenaClassLayout : public CHudElement, public EditablePanel
{
	DECLARE_CLASS_SIMPLE( CHudArenaClassLayout, EditablePanel );

public:
	CHudArenaClassLayout( const char *pElementName );

	void	Init( void ) override;
	void	ApplySchemeSettings( IScheme *scheme ) override;
	bool	ShouldDraw( void ) override;
	void	OnTick( void ) override;
	void	PerformLayout( void ) override;
	bool HandleKeyCodePressed( vgui::KeyCode code );

	int GetRenderGroupPriority() override { return 40; }

	void	SetVisible( bool state ) override;

private:
	CTFImagePanel *m_pBackground;
	CTFImagePanel *m_pLocalPlayerBG;
	CExLabel *m_pTitle;
	CExLabel *m_pChangeLabel;
	CExLabel *m_pChangeLabelShadow;
	CTFImagePanel *m_ClassImages[MAX_CLASS_IMAGES];
};

#endif // TF_HUD_ARENA_CLASS_LAYOUT_H
