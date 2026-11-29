//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef BUYMENU_H
#define BUYMENU_H
#ifdef _WIN32
#pragma once
#endif

#include <vgui_controls/WizardPanel.h>
#include <game/client/iviewport.h>
#include "vgui/KeyCode.h"

class CBuySubMenu;

namespace vgui
{
	class Panel;
}

//-----------------------------------------------------------------------------
// Purpose: Draws the class menu
//-----------------------------------------------------------------------------
class CBuyMenu : public vgui::WizardPanel, public IViewPortPanel
{
private:
	DECLARE_CLASS_SIMPLE( CBuyMenu, vgui::WizardPanel );

public:
	CBuyMenu(IViewPort *pViewPort);
	~CBuyMenu();

	const char *GetName( void ) override { return PANEL_BUY; }
	void SetData(KeyValues *data) override {};
	void Reset() override {};
	void Update() override;
	bool NeedsUpdate( void ) override { return false; }
	bool HasInputElements( void ) override { return true; }
	void ShowPanel( bool bShow ) override;

	// both vgui::Frame and IViewPortPanel define these, so explicitly define them here as passthroughs to vgui
	vgui::VPANEL GetVPanel( void ) override { return BaseClass::GetVPanel(); }
  	bool IsVisible() override { return BaseClass::IsVisible(); }
	void SetParent( vgui::VPANEL parent ) override { BaseClass::SetParent( parent ); }

	void OnKeyCodePressed( vgui::KeyCode code ) override;
	void OnKeyCodeTyped( vgui::KeyCode code ) override;

	GameActionSet_t GetPreferredActionSet() override { return GAME_ACTION_SET_MENUCONTROLS; }

public:
	void OnClose() override;

protected:

	CBuySubMenu *m_pMainMenu;
	IViewPort	*m_pViewPort;
	
	int			m_iTeam;
	int			m_iClass;
};


#endif // BUYMENU_H
