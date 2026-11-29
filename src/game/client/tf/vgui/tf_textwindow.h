//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef TFTEXTWINDOW_H
#define TFTEXTWINDOW_H
#ifdef _WIN32
#pragma once
#endif

#include <vgui_controls/Panel.h>
#include "vguitextwindow.h"
#include "tf_controls.h"
#include "IconPanel.h"

using namespace vgui;

//-----------------------------------------------------------------------------
// Purpose: displays the MOTD
//-----------------------------------------------------------------------------

class CTFTextWindow : public CTextWindow
{
private:
	DECLARE_CLASS_SIMPLE( CTFTextWindow, CTextWindow );

public:
	CTFTextWindow( IViewPort *pViewPort );
	virtual ~CTFTextWindow();

	void SetData(KeyValues *data) override;
	void Update() override;
	void Reset() override;
	void SetVisible(bool state) override;
	void ShowPanel( bool bShow ) override;
	void OnKeyCodePressed( vgui::KeyCode code ) override;
	void ApplySchemeSettings( vgui::IScheme *pScheme ) override;
	void ShowFile( const char *filename ) override;
	void ShowURL( const char *URL, bool bAllowUserToDisable = true ) override;
	void ShowText( const char *text ) override;
	void ShowTitleLabel( bool show );
	void OnThink() override;

	GameActionSet_t GetPreferredActionSet() override { return GAME_ACTION_SET_IN_GAME_HUD; }

public:
	void PaintBackground() override;

protected:
	// vgui overrides
	void OnCommand( const char *command ) override;

private:
	CExRichText		*m_pTFTextMessage;
	bool			m_bCustomSvrPage;
};


#endif // TFTEXTWINDOW_H
