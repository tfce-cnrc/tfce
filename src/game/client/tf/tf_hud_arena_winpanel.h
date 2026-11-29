//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef TF_ARENA_WINPANEL_H
#define TF_ARENA_WINPANEL_H
#ifdef _WIN32
#pragma once
#endif

#include <vgui_controls/EditablePanel.h>
#include <game/client/iviewport.h>
#include <vgui/IScheme.h>
#include "hud.h"
#include "hudelement.h"
#include "tf_gamerules.h"

using namespace vgui;

constexpr int NUM_NOTABLE_PLAYERS	= 3;
constexpr int NUM_CATEGORIES	= 2;
constexpr int NUM_ITEMS_PER_CATEGORY	= 3;

class CTFArenaWinPanel : public EditablePanel, public CGameEventListener, public IViewPortPanel
{
private:
	DECLARE_CLASS_SIMPLE( CTFArenaWinPanel, EditablePanel );

public:
	CTFArenaWinPanel( IViewPort *pViewPort );

	void ApplySchemeSettings( vgui::IScheme *pScheme ) override;
	void ApplySettings( KeyValues *inResourceData ) override;
	void FireGameEvent( IGameEvent * event ) override;
	void OnTick() override;

	virtual int GetRenderGroupPriority() { return 70; }
	void	SetupPlayerStats( void );

	void SetParent( vgui::VPANEL parent ) override { BaseClass::SetParent( parent ); }
	const char *GetName( void ) override{ return PANEL_ARENA_WIN; }
	void SetData( KeyValues *data ) override{ return; }
	void Reset() override;
	void Update() override;
	bool NeedsUpdate( void ) override { return false; }
	bool HasInputElements( void ) override { return true; }
	void ShowPanel( bool bShow ) override{ };
	void SetVisible( bool state ) override; 
	vgui::VPANEL GetVPanel( void ) override { return BaseClass::GetVPanel(); }
	bool IsVisible() override { return BaseClass::IsVisible(); }
	bool	IsFlawlessVictory( void );

	GameActionSet_t GetPreferredActionSet() override { return GAME_ACTION_SET_NONE; }

private:
	EditablePanel *m_pTeamScorePanel;
	EditablePanel *m_pWinnerPanel;
	EditablePanel *m_pLoserPanel;

	Panel		*m_pArenaStreakPanel;
	Panel		*m_pArenaStreakLabel;

	float	m_flTimeUpdateTeamScore;
	float	m_flFlipScoresTimes;
	int		m_iBlueTeamScore;
	int		m_iRedTeamScore;
	
	bool	m_bShouldBeVisible;
	bool	m_bWasFlawlessVictory;

	int		m_iWinningPlayerTeam;

	CUtlVector<PlayerArenaRoundScore_t> m_vecPlayerScore;

	wchar_t m_wzTeamLose[256];
};

#endif //TF_ARENA_WINPANEL_H
