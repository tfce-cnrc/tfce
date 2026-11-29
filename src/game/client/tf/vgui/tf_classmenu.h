//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef TF_CLASSMENU_H
#define TF_CLASSMENU_H
#ifdef _WIN32
#pragma once
#endif

#include <classmenu.h>
#include <vgui_controls/EditablePanel.h>
#include "vgui_controls/KeyRepeat.h"
#include <filesystem.h>
#include <tf_shareddefs.h>
#include "cbase.h"
#include "tf_controls.h"
#include "tf_gamerules.h"
#include "basemodelpanel.h"
#include "IconPanel.h"
#include <vgui_controls/CheckButton.h>
#include "GameEventListener.h"
#include "c_tf_playerresource.h"
#include "tf_playermodelpanel.h"
#include "tf_mann_vs_machine_stats.h"

using namespace vgui;

constexpr int CLASS_COUNT_IMAGES	= 11;

class CTFClassTipsPanel;

//-----------------------------------------------------------------------------
// 
//-----------------------------------------------------------------------------
class CTFClassTipsItemPanel : public vgui::EditablePanel
{
	DECLARE_CLASS_SIMPLE( CTFClassTipsItemPanel, vgui::EditablePanel );

public:
	CTFClassTipsItemPanel( Panel *parent, const char *pszName, int iListItemID );
	~CTFClassTipsItemPanel();

	void			SetClassTip( const wchar_t *pwszText, const char *pszIcon );
	void	ApplySchemeSettings( IScheme *pScheme ) override;

private:
	vgui::ImagePanel		*m_pTipIcon;
	CExLabel				*m_pTipLabel;
};

//-----------------------------------------------------------------------------
// 
//-----------------------------------------------------------------------------
class CTFClassMenu : public CClassMenu, public CGameEventListener
{
private:
	DECLARE_CLASS_SIMPLE( CTFClassMenu, CClassMenu );

public:
	CTFClassMenu( IViewPort *pViewPort );

	void Update( void ) override;
	Panel *CreateControlByName( const char *controlName ) override;
	void OnTick( void ) override;
	void PaintBackground( void ) override;
	void SetVisible( bool state ) override;
	void PerformLayout() override;

	MESSAGE_FUNC_PTR_CHARPTR( OnShowPage, "ShowPage", panel, page );
	CON_COMMAND_MEMBER_F( CTFClassMenu, "join_class", Join_Class, "Send a joinclass command", 0 );

	void OnCommand( const char *command ) override;
	void OnClose() override;
	void ShowPanel( bool bShow ) override;
	virtual void UpdateClassCounts( void ){}
	void		 SelectClass( int iClass );

	virtual int GetTeamNumber( void ) = 0;

	// IGameEventListener interface:
	void FireGameEvent( IGameEvent *event ) override;

	MESSAGE_FUNC( OnEconUIClosed, "EconUIClosed" );			// If the econ UI was opened (for editing loadout), we'll get notified when the user's done.

	GameActionSet_t GetPreferredActionSet() override { return GAME_ACTION_SET_IN_GAME_HUD; }

protected:
	void ApplySchemeSettings( IScheme *pScheme ) override;
	void OnKeyCodePressed( KeyCode code ) override;
	CExImageButton *GetCurrentClassButton();
	void OnKeyCodeReleased( vgui::KeyCode code ) override;
	void OnThink() override;
	virtual void UpdateNumClassLabels( int iTeam );

	void		 UpdateButtonSelectionStates( int iClass );
	void		 SetCancelButtonVisible( bool bVisible );
	int			 GetCurrentPlayerClass();
	void		 LoadItems();
	void		 Go();

protected:

	CExImageButton		*m_pClassButtons[TF_CLASS_MENU_BUTTONS];
	vgui::ImagePanel	*m_pMvmUpgradeImages[TF_CLASS_MENU_BUTTONS];
	CSCHintIcon			*m_pClassHintIcons[TF_CLASS_MENU_BUTTONS];

	CTFClassTipsPanel		*m_pClassTipsPanel;
	CTFPlayerModelPanel		*m_pTFPlayerModelPanel;
	CExButton				*m_pEditLoadoutButton;
	CExLabel				*m_pSelectAClassLabel;
	CExplanationPopup		*m_pClassHighlightPanel;
	CSCHintIcon				*m_pEditLoadoutHintIcon;
	CSCHintIcon				*m_pCancelHintIcon;

private:

	void CheckMvMUpgrades();

	ButtonCode_t	m_iClassMenuKey;
	int				m_iCurrentClassIndex;
	vgui::CKeyRepeatHandler	m_KeyRepeat;

	int				m_nBaseMusicGuid;

	CTFImagePanel *m_ClassCountImages[CLASS_COUNT_IMAGES];
	CExLabel *m_pCountLabel;
	CTFImagePanel *m_pLocalPlayerImage;
	CTFImagePanel *m_pLocalPlayerBG;
	int m_iLocalPlayerClass;
};

//-----------------------------------------------------------------------------
// Purpose: Draws the blue class menu
//-----------------------------------------------------------------------------

class CTFClassMenu_Blue : public CTFClassMenu
{
private:
	DECLARE_CLASS_SIMPLE( CTFClassMenu_Blue, CTFClassMenu );

public:
	CTFClassMenu_Blue( IViewPort *pViewPort ) : BaseClass( pViewPort ) {}

	const char *GetName( void ) override { return PANEL_CLASS_BLUE; }
	int GetTeamNumber( void ) override { return TF_TEAM_BLUE; }
	void UpdateClassCounts( void ) override{ UpdateNumClassLabels( TF_TEAM_BLUE ); }
};

//-----------------------------------------------------------------------------
// Purpose: Draws the red class menu
//-----------------------------------------------------------------------------

class CTFClassMenu_Red : public CTFClassMenu
{
private:
	DECLARE_CLASS_SIMPLE( CTFClassMenu_Red, CTFClassMenu );

public:
	CTFClassMenu_Red( IViewPort *pViewPort ) : BaseClass( pViewPort ) {}

	const char *GetName( void ) override { return PANEL_CLASS_RED; } 
	int GetTeamNumber( void ) override { return TF_TEAM_RED; }
	void UpdateClassCounts( void ) override{ UpdateNumClassLabels( TF_TEAM_RED ); }
};

#endif // TF_CLASSMENU_H

