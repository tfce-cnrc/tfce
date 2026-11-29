//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================

#ifndef TF_HUD_ARENA_VS_PANEL_H
#define TF_HUD_ARENA_VS_PANEL_H
#ifdef _WIN32
#pragma once
#endif

#include "hudelement.h"
#include <vgui_controls/EditablePanel.h>

using namespace vgui;

class CAvatarImagePanel;

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CHudArenaVsPanel : public CHudElement, public EditablePanel
{
	DECLARE_CLASS_SIMPLE( CHudArenaVsPanel, EditablePanel );

public:
	CHudArenaVsPanel( const char *pElementName );

	void	Init( void ) override;
	void	ApplySchemeSettings( IScheme *scheme ) override;
	bool	ShouldDraw( void ) override;
	void	OnTick( void ) override;
	void	FireGameEvent( IGameEvent * event ) override;

private:
	bool m_bVisible;
	float m_flHideTime;

	EditablePanel *m_pBluePanel;
	EditablePanel *m_pRedPanel;

	CAvatarImagePanel *m_pBlueAvatar;
	CAvatarImagePanel *m_pRedAvatar;
};

#endif // TF_HUD_ARENA_VS_PANEL_H
