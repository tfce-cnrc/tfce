//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================

#ifndef TF_ARENATEAMMENU_H
#define TF_ARENATEAMMENU_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_controls.h"
#include <teammenu.h>
#include "tf_teammenu.h"


//-----------------------------------------------------------------------------
// Purpose: Displays the team menu
//-----------------------------------------------------------------------------
class CTFArenaTeamMenu : public CTeamMenu
{
private:
	DECLARE_CLASS_SIMPLE( CTFArenaTeamMenu, CTeamMenu );
		
public:
	CTFArenaTeamMenu( IViewPort *pViewPort );
	~CTFArenaTeamMenu();

	void Update() override;
	void ShowPanel( bool bShow ) override;

protected:
	void ApplySchemeSettings(vgui::IScheme *pScheme) override;
	void OnKeyCodePressed( vgui::KeyCode code ) override;

	// command callbacks
	void OnCommand( const char *command ) override;

	void LoadMapPage( const char *mapName ) override;

	void OnTick( void ) override;

	const char *GetName( void ) override { return PANEL_ARENA_TEAM; }

private:
	
	CTFTeamButton	*m_pAutoTeamButton;
	CTFTeamButton	*m_pSpecTeamButton;
	CExLabel		*m_pSpecLabel;

	CExButton		*m_pCancelButton;

	CSCHintIcon		*m_pCancelHintIcon;
	CSCHintIcon		*m_pJoinAutoHintIcon;
	CSCHintIcon		*m_pJoinSpectatorsHintIcon;

	bool m_bRedDisabled;
	bool m_bBlueDisabled;


private:
	enum { NUM_TEAMS = 3 };

	ButtonCode_t m_iTeamMenuKey;

	void ActivateSelectIconHint( int focus_group_number );
};

#endif // TF_ARENATEAMMENU_H
