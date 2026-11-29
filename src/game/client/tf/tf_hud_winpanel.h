//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef TFWINPANEL_H
#define TFWINPANEL_H
#ifdef _WIN32
#pragma once
#endif

#include <vgui_controls/EditablePanel.h>
#include <game/client/iviewport.h>
#include <vgui/IScheme.h>
#include "hud.h"
#include "hudelement.h"
#include "econ_controls.h"
#include "vgui_avatarimage.h"

using namespace vgui;

constexpr int NUM_NOTABLE_PLAYERS	= 3;
constexpr int NUM_CATEGORIES	= 2;
constexpr int NUM_ITEMS_PER_CATEGORY	= 3;

class CTFWinPanel : public EditablePanel, public CHudElement
{
private:
	DECLARE_CLASS_SIMPLE( CTFWinPanel, EditablePanel );

public:
	CTFWinPanel( const char *pElementName );

	void Reset() override;
	void Init() override;
	void ApplySchemeSettings( vgui::IScheme *pScheme ) override;
	void ApplySettings( KeyValues *inResourceData ) override;
	void FireGameEvent( IGameEvent * event ) override;
	void OnThink() override;
	bool ShouldDraw( void ) override;
	void SetVisible( bool state ) override;

	int GetRenderGroupPriority() override { return 70; }

private:
	void UpdateTeamInfo();

private:
	EditablePanel		*m_pTeamScorePanel;
	CExLabel			*m_pRedTeamName;
	CExLabel			*m_pBlueTeamName;
	CAvatarImagePanel	*m_pRedLeaderAvatarImage;
	CAvatarImagePanel	*m_pBlueLeaderAvatarImage;
	EditablePanel		*m_pRedLeaderAvatarBG;
	EditablePanel		*m_pBlueLeaderAvatarBG;

	float	m_flTimeUpdateTeamScore;
	int		m_iBlueTeamScore;
	int		m_iRedTeamScore;

	bool	m_bShouldBeVisible;
};

#endif //TFWINPANEL_H
