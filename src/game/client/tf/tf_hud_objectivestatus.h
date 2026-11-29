//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef TF_HUD_OBJECTIVESTATUS_H
#define TF_HUD_OBJECTIVESTATUS_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_controls.h"
#include "tf_imagepanel.h"
#include "tf_hud_flagstatus.h"
#include "tf_hud_escort.h"
#include "tf_hud_training.h"
#include "hud_controlpointicons.h"
#include "GameEventListener.h"

constexpr int MAX_BOSS_STUN_SKILL_SHOTS = 3;

//-----------------------------------------------------------------------------
// Purpose:  Parent panel for the various objective displays
//-----------------------------------------------------------------------------
class CTFTeamStatus;
class CTFHudTimeStatus;
class CTFHudObjectiveStatus : public CHudElement, public vgui::EditablePanel
{
	DECLARE_CLASS_SIMPLE( CTFHudObjectiveStatus, vgui::EditablePanel );

public:
	CTFHudObjectiveStatus( const char *pElementName );
	void ApplySchemeSettings( vgui::IScheme *pScheme ) override;
	void Reset() override;
	void Think() override;
	bool ShouldDraw() OVERRIDE;

	int GetRenderGroupPriority( void ) override { return 60; }	// higher than build menus

	CControlPointProgressBar *GetControlPointProgressBar( void );

	//=============================================================================
	// HPE_BEGIN
	// [msmith] Functions for training stuff.
	//=============================================================================
	void SetTrainingText( char *msg);
	void SetTrainingObjective (char *obj);
	//=============================================================================
	// HPE_END
	//=============================================================================

private:

	void	SetVisiblePanels( void );
	void	UpdateTimePanel( void );

private:

	float					m_flNextThink;

	CTFHudFlagObjectives	*m_pFlagPanel;
	
	CHudControlPointIcons	*m_pControlPointIconsPanel;
	CControlPointProgressBar *m_pControlPointProgressBar;
	CTFHudEscort			*m_pEscortPanel;
	CTFHudMultipleEscort	*m_pMultipleEscortPanel;
	class CTFHUDRobotDestruction	*m_pRobotDestructionPanel;
	CTFTeamStatus			*m_pTeamStatus;
	CTFHudTimeStatus		*m_pTimePanel;
	
	//=============================================================================
	// HPE_BEGIN:
	// [msmith]	HUD for training stuff.
	//=============================================================================
	CTFHudTraining      *m_pTrainingPanel;
	//=============================================================================
	// HPE_END
	//=============================================================================
};

#endif	// TF_HUD_OBJECTIVESTATUS_H
