//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef CLASSMENU_H
#define CLASSMENU_H
#ifdef _WIN32
#pragma once
#endif

#include <vgui_controls/Frame.h>
#include <vgui_controls/Button.h>
#include <vgui_controls/HTML.h>
#include <utlvector.h>
#include <vgui/ILocalize.h>
#include <vgui/KeyCode.h>
#include <game/client/iviewport.h>

#include "mouseoverpanelbutton.h"

namespace vgui
{
	class TextEntry;
}

//-----------------------------------------------------------------------------
// Purpose: Draws the class menu
//-----------------------------------------------------------------------------
class CClassMenu : public vgui::Frame, public IViewPortPanel
{
private:
	DECLARE_CLASS_SIMPLE( CClassMenu, vgui::Frame );

public:
	CClassMenu(IViewPort *pViewPort);
	CClassMenu(IViewPort *pViewPort, const char *panelName );
	virtual ~CClassMenu();

	const char *GetName( void ) override { return PANEL_CLASS; }
	void SetData(KeyValues *data) override;
	void Reset() override;
	void Update() override {};
	bool NeedsUpdate( void ) override { return false; }
	bool HasInputElements( void ) override { return true; }
	void ShowPanel( bool bShow ) override;

	// both vgui::Frame and IViewPortPanel define these, so explicitly define them here as passthroughs to vgui
	vgui::VPANEL GetVPanel( void ) override { return BaseClass::GetVPanel(); }
	bool IsVisible() override { return BaseClass::IsVisible(); }
	void SetParent( vgui::VPANEL parent ) override { BaseClass::SetParent( parent ); }

	GameActionSet_t GetPreferredActionSet() override { return GAME_ACTION_SET_NONE; }

protected:

	vgui::Panel *CreateControlByName(const char *controlName) override;
	virtual MouseOverPanelButton* CreateNewMouseOverPanelButton(vgui::EditablePanel *panel);

	//vgui2 overrides
	void OnKeyCodePressed(vgui::KeyCode code) override;

	// helper functions
	void SetLabelText(const char *textEntryName, const char *text);
	void SetVisibleButton(const char *textEntryName, bool state);

	// command callbacks
	void OnCommand( const char *command ) override;

	IViewPort	*m_pViewPort;
	ButtonCode_t m_iScoreBoardKey;
	int			m_iTeam;
	vgui::EditablePanel *m_pPanel;

	CUtlVector< MouseOverPanelButton * > m_mouseoverButtons;
};


#endif // CLASSMENU_H
