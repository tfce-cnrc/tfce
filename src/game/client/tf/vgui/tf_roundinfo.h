//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef TF_ROUNDINFO_H
#define TF_ROUNDINFO_H
#ifdef _WIN32
#pragma once
#endif

//-----------------------------------------------------------------------------
// Purpose: displays the RoundInfo menu
//-----------------------------------------------------------------------------
class RoundInfoOverlay;

class CTFRoundInfo : public vgui::Frame, public IViewPortPanel, public CGameEventListener
{
private:
	DECLARE_CLASS_SIMPLE( CTFRoundInfo, vgui::Frame );

public:
	CTFRoundInfo( IViewPort *pViewPort );

	const char *GetName( void ) override{ return PANEL_ROUNDINFO; }
	void SetData( KeyValues *data ) override;
	void Reset() override{ Update(); }
	void Update() override;
	bool NeedsUpdate( void ) override{ return false; }
	bool HasInputElements( void ) override{ return true; }
	void ShowPanel( bool bShow ) override;

	// both vgui::Frame and IViewPortPanel define these, so explicitly define them here as passthroughs to vgui
	vgui::VPANEL GetVPanel( void ) override{ return BaseClass::GetVPanel(); }
	bool IsVisible() override{ return BaseClass::IsVisible(); }
	void SetParent( vgui::VPANEL parent ) override{ BaseClass::SetParent( parent ); }

	void FireGameEvent( IGameEvent *event ) override;

	GameActionSet_t GetPreferredActionSet() override { return GAME_ACTION_SET_IN_GAME_HUD; }

protected:
	void OnKeyCodePressed( vgui::KeyCode code ) override;
	void PerformLayout() override;
	void ApplySchemeSettings( vgui::IScheme *pScheme ) override;
	void OnCommand( const char *command ) override;

	void UpdateImage( vgui::ImagePanel *pImagePanel, const char *pszImageName );

protected:
	IViewPort			*m_pViewPort;

	CExLabel			*m_pTitle;
	vgui::ImagePanel	*m_pMapImage;
	
	CExButton			*m_pContinue;

	char				m_szMapImage[MAX_ROUND_IMAGE_NAME];

	RoundInfoOverlay	*m_pOverlay;

	int m_iFoundPoints;
	int m_iNextRoundPoints[2];
};


#endif // TF_ROUNDINFO_H
