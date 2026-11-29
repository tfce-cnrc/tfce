//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef TF_MAPINFOMENU_H
#define TF_MAPINFOMENU_H
#ifdef _WIN32
#pragma once
#endif

#include <vgui_controls/Frame.h>
#include "vgui_controls/KeyRepeat.h"

//-----------------------------------------------------------------------------
// Purpose: displays the MapInfo menu
//-----------------------------------------------------------------------------

class CTFMapInfoMenu : public vgui::Frame, public IViewPortPanel
{
private:
	DECLARE_CLASS_SIMPLE( CTFMapInfoMenu, vgui::Frame );

public:
	CTFMapInfoMenu( IViewPort *pViewPort );
	virtual ~CTFMapInfoMenu();

	const char *GetName( void ) override{ return PANEL_MAPINFO; }
	void SetData( KeyValues *data ) override{}
	void Reset() override{ Update(); }
	void Update() override;
	bool NeedsUpdate( void ) override{ return false; }
	bool HasInputElements( void ) override{ return true; }
	void ShowPanel( bool bShow ) override;

	// both vgui::Frame and IViewPortPanel define these, so explicitly define them here as passthroughs to vgui
	vgui::VPANEL GetVPanel( void ) override{ return BaseClass::GetVPanel(); }
	bool IsVisible() override{ return BaseClass::IsVisible(); }
	void SetParent( vgui::VPANEL parent ) override{ BaseClass::SetParent( parent ); }

	GameActionSet_t GetPreferredActionSet() override { return GAME_ACTION_SET_IN_GAME_HUD; }

protected:
	void OnKeyCodePressed(vgui::KeyCode code) override;
	void ApplySchemeSettings( vgui::IScheme *pScheme ) override;
	void OnCommand( const char *command ) override;
	void OnKeyCodeReleased( vgui::KeyCode code ) override;
	void OnThink() override;
	
private:
	// helper functions
	void LoadMapPage();
	void SetMapTitle();
	bool HasViewedMovieForMap();
	bool CheckForIntroMovie();
	void CheckIntroState();
	void CheckBackContinueButtons();

protected:
	IViewPort			*m_pViewPort;
	CExLabel			*m_pTitle;
	CExRichText			*m_pMapInfo;

	CExButton			*m_pContinue;
	CExButton			*m_pBack;
	CExButton			*m_pIntro;
	CSCHintIcon			*m_pContinueHintIcon;
	CSCHintIcon			*m_pBackHintIcon;
	CSCHintIcon			*m_pIntroHintIcon;

	vgui::ImagePanel	*m_pMapImage;

	char				m_szMapName[MAX_PATH];

	vgui::CKeyRepeatHandler	m_KeyRepeat;
};


#endif // TF_MAPINFOMENU_H
