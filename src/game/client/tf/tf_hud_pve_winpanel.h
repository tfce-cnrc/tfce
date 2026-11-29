//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef TF_HUD_PVE_WINPANEL_H
#define TF_HUD_PVE_WINPANEL_H
#ifdef _WIN32
#pragma once
#endif

#include <vgui_controls/EditablePanel.h>
#include <game/client/iviewport.h>
#include <vgui/IScheme.h>
#include "hud.h"
#include "hudelement.h"
#include "tf_shareddefs.h"

using namespace vgui;

class CCreditDisplayPanel;


class CTFPVEWinPanel : public EditablePanel, public CGameEventListener, public IViewPortPanel
{
private:
	DECLARE_CLASS_SIMPLE( CTFPVEWinPanel, EditablePanel );

public:
	CTFPVEWinPanel( IViewPort *pViewPort );

	void ApplySchemeSettings( vgui::IScheme *pScheme ) override;
	void ApplySettings( KeyValues *inResourceData ) override;
	void FireGameEvent( IGameEvent * event ) override;
	void OnTick() override;

	virtual int GetRenderGroupPriority() { return 70; }

	void SetParent( vgui::VPANEL parent ) override { BaseClass::SetParent( parent ); }
	const char *GetName( void ) override{ return PANEL_PVE_WIN; }
	void SetData( KeyValues *data ) override{ return; }
	void Reset() override;
	void Update() override;
	bool NeedsUpdate( void ) override { return false; }
	bool HasInputElements( void ) override { return true; }
	void ShowPanel( bool bShow ) override{ };
	vgui::VPANEL GetVPanel( void ) override { return BaseClass::GetVPanel(); }
	bool IsVisible() override { return BaseClass::IsVisible(); }

	GameActionSet_t GetPreferredActionSet() override { return GAME_ACTION_SET_NONE; }

private:

	vgui::ScalableImagePanel *m_pRespecBackground;
	vgui::EditablePanel *m_pRespecContainerPanel;
	vgui::Label *m_pRespecTextLabel;
	vgui::Label *m_pRespecCountLabel;

	bool	m_bShouldBeVisible;
};

#endif //TF_HUD_PVE_WINPANEL_H
