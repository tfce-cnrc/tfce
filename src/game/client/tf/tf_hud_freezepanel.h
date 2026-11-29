//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================

#ifndef TF_HUD_FREEZEPANEL_H
#define TF_HUD_FREEZEPANEL_H
#ifdef _WIN32
#pragma once
#endif

#include <vgui_controls/EditablePanel.h>
#include <game/client/iviewport.h>
#include <vgui/IScheme.h>
#include "hud.h"
#include "hudelement.h"
#include "tf_imagepanel.h"
#include "tf_hud_playerstatus.h"
#include "vgui_avatarimage.h"
#include "item_model_panel.h"

using namespace vgui;

bool IsTakingAFreezecamScreenshot( void );

//-----------------------------------------------------------------------------
// Purpose: Custom health panel used in the freeze panel to show killer's health
//-----------------------------------------------------------------------------
class CTFFreezePanelHealth : public CTFHudPlayerHealth
{
public:
	CTFFreezePanelHealth( Panel *parent, const char *name ) : CTFHudPlayerHealth( parent, name )
	{
	}

	const char *GetResFilename( void ) OVERRIDE { return "resource/UI/FreezePanelKillerHealth.res"; }
	void OnThink() override
	{
		// Do nothing. We're just preventing the base health panel from updating.
	}
};

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CTFFreezePanelCallout : public EditablePanel
{
	DECLARE_CLASS_SIMPLE( CTFFreezePanelCallout, EditablePanel );
public:
	CTFFreezePanelCallout( Panel *parent, const char *name );

	void ApplySchemeSettings( vgui::IScheme *pScheme ) override;

	void	UpdateForGib( int iGib, int iCount );
	void	UpdateForRagdoll( void );

private:
	vgui::Label	*m_pGibLabel;
};

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CReplayReminderPanel;

class CTFFreezePanel : public EditablePanel, public CHudElement
{
private:
	DECLARE_CLASS_SIMPLE( CTFFreezePanel, EditablePanel );

public:
	CTFFreezePanel( const char *pElementName );

	static CTFFreezePanel *Instance();

	void Reset() override;
	void Init() override;
	void ApplySchemeSettings( vgui::IScheme *pScheme ) override;
	void FireGameEvent( IGameEvent * event ) override;

	const char *GetResFilename( C_TFPlayer *pTFPlayer = nullptr ) const;

	void ShowSnapshotPanel( bool bShow );
	void ShowSaveReplayPanel( bool bShow );
	void UpdateCallout( void );
	void ShowCalloutsIn( float flTime );
	void ShowSnapshotPanelIn( float flTime );
	void ShowSaveReplayPanelIn( float flTime );
	void Show();
	void Hide();
	bool ShouldDraw( void ) override;
	void OnThink( void ) override;

	int	HudElementKeyInput( int down, ButtonCode_t keynum, const char *pszCurrentBinding );

	bool IsHoldingAfterScreenShot( void ) { return m_bHoldingAfterScreenshot; }
	void SendTauntAcknowledgement( const char *pszCommand, int iGibs = 0 );

protected:
	CTFFreezePanelCallout *TestAndAddCallout( Vector &origin, Vector &vMins, Vector &vMaxs, CUtlVector<Vector> *vecCalloutsTL, 
		CUtlVector<Vector> *vecCalloutsBR, Vector &vecFreezeTL, Vector &vecFreezeBR, Vector &vecStatTL, Vector &vecStatBR, int *iX, int *iY );

private:
	static CTFFreezePanel *s_pFreezePanel;

	void DeleteCalloutPanels();
	void ShowNemesisPanel( bool bShow );
	const char *GetFilesafePlayerName( const char *pszOldName );

	CPanelAnimationVar( bool, m_bShouldScreenshotMovePanelToCorner, "screenshot_move_panel_to_corner", "1" );

	int						m_iYBase;
	int						m_iKillerIndex;
	CTFHudPlayerHealth		*m_pKillerHealth;
	int						m_iShowNemesisPanel;
	CUtlVector<CTFFreezePanelCallout*>	m_pCalloutPanels;
	float					m_flShowCalloutsAt;
	float					m_flShowSnapshotReminderAt;
	float					m_flShowReplayReminderAt;
	EditablePanel			*m_pNemesisSubPanel;
	vgui::Label				*m_pFreezeLabel;
	CTFImagePanel			*m_pFreezePanelBG;
	CTFImagePanel			*m_pFreezeTeamIcon;
	CAvatarImagePanel		*m_pAvatar;
	vgui::Label				*m_pKillerLabel;
	vgui::EditablePanel		*m_pScreenshotPanel;
#if defined( REPLAY_ENABLED )
	CReplayReminderPanel	*m_pSaveReplayPanel;
#endif
	vgui::EditablePanel		*m_pBasePanel;
	CItemModelPanel			*m_pItemPanel;

	int 					m_iBasePanelOriginalX;
	int 					m_iBasePanelOriginalY;
	int						m_iItemPanelOriginalX;
	int						m_iItemPanelOriginalY;
	int						m_iKillerOriginalX;
	int						m_iKillerOriginalY;

	bool					m_bHoldingAfterScreenshot;

	enum 
	{
		SHOW_NO_NEMESIS = 0,
		SHOW_NEW_NEMESIS,
		SHOW_REVENGE
	};

	CUtlString m_strCurrentFreezeCamResFile;
};

#endif // TF_HUD_FREEZEPANEL_H
