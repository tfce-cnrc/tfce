//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================

#ifndef TF_HUD_TEAMSWITCH_H
#define TF_HUD_TEAMSWITCH_H
#ifdef _WIN32
#pragma once
#endif

#include "hudelement.h"
#include <vgui_controls/EditablePanel.h>

using namespace vgui;

using namespace vgui;

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CHudTeamSwitch : public CHudElement, public EditablePanel
{
	DECLARE_CLASS_SIMPLE( CHudTeamSwitch, EditablePanel );

public:
	CHudTeamSwitch( const char *pElementName );

	void	Init( void ) override;
	void	OnTick( void ) override;
	void	LevelInit( void ) override;
	void	ApplySchemeSettings( IScheme *scheme ) override;
	bool	ShouldDraw( void ) override;

	void	FireGameEvent( IGameEvent * event ) override;
	void			SetupSwitchPanel( int iNewTeam );

private:
	Label			*m_pBalanceLabel;
	float			m_flHideAt;
};

#endif // TF_HUD_TEAMSWITCH_H
