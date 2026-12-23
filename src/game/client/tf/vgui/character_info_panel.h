//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef CHARACTER_INFO_PANEL_H
#define CHARACTER_INFO_PANEL_H
#ifdef _WIN32
#pragma once
#endif

#include "econ_ui.h"
#include "vgui_controls/PropertyDialog.h"
#include "tf_shareddefs.h"
#include "GameEventListener.h"
#include "vgui_controls/Panel.h"
#include "vgui_controls/PHandle.h"

class CCharInfoLoadoutSubPanel;
class CCharInfoArmorySubPanel;
class CArmoryPanel;

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CServerNotConnectedToSteamDialog : public vgui::EditablePanel
{
	DECLARE_CLASS_SIMPLE( CServerNotConnectedToSteamDialog, vgui::EditablePanel );

public:
	CServerNotConnectedToSteamDialog( vgui::Panel *pParent, const char *pElementName );

	void	ApplySchemeSettings( vgui::IScheme *scheme ) override;
	void	OnCommand( const char *command ) override;
};

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CCheatDetectionDialog : public vgui::EditablePanel
{
	DECLARE_CLASS_SIMPLE( CCheatDetectionDialog, vgui::EditablePanel );

public:
	CCheatDetectionDialog( vgui::Panel *pParent, const char *pElementName );

	void	ApplySchemeSettings( vgui::IScheme *scheme ) override;
	void	OnCommand( const char *command ) override;
};

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CCharacterInfoPanel : public vgui::PropertyDialog, public IEconRootUI, public CGameEventListener
{
	DECLARE_CLASS_SIMPLE( CCharacterInfoPanel, vgui::PropertyDialog );
public:
	CCharacterInfoPanel( Panel *parent );
	virtual ~CCharacterInfoPanel();

	void ApplySchemeSettings( vgui::IScheme *pScheme ) override;
	void PerformLayout( void ) override;
	void OnCommand( const char *command ) override;
	virtual void ShowPanel( bool bShow );
	void OnKeyCodeTyped(vgui::KeyCode code) OVERRIDE;
	void OnKeyCodePressed(vgui::KeyCode code) OVERRIDE;
	void OnThink() override;

	void		 OpenLoadoutToClass( int iClassIndex, bool bOpenClassLoadout );
	void		 OpenLoadoutToArmory( int iItemDef = 0 );
	void		 OpenToPaintkitPreview( CEconItemView* pItem, bool bFixedItem, bool bFixedPaintkit );
	void		 SetCheckForRoomOnExit( bool bCheck ) { m_bCheckForRoomOnExit = bCheck; }

	void		 FireGameEvent( IGameEvent *event ) override;
	
	CArmoryPanel   *GetArmoryPanel( void );

	MESSAGE_FUNC_PARAMS( OnOpenArmoryDirect, "OpenArmoryDirect", data );

	//---------------------------------------
	// IEconRootUI
	IEconRootUI	*OpenEconUI( int iDirectToPage = 0, bool bCheckForInventorySpaceOnExit = false ) override;
	void		CloseEconUI( void ) override;
	bool		IsUIPanelVisible( EconBaseUIPanels_t iPanel ) override;
	void		SetPreventClosure( bool bPrevent ) OVERRIDE;

	// Sub panel access.
	// These are panels that are parented to the root EconUI.

	// Gamestats access
	void		Gamestats_ItemTransaction( int eventID, CEconItemView *item, const char *pszReason = nullptr ) override;
	void		SetExperimentValue( uint64 experimentValue ) override;

	// Open separate economy panels (they're not parented to the root EconUI)
	// This is here so that games can customize the implementation of these panels.

	// When the root UI is closed, send an "EconUIClosed" message to pListener.
	void		AddPanelCloseListener( vgui::Panel *pListener ) override;

	// The panel at which we want back to actually close the UI - defaults to the root panel - a negative value can be passed in for class loadout panels
	void		SetClosePanel( int iPanel ) override;

	// Call this to set which team the class loadout should display
	void		SetDefaultTeam( int iTeam ) override;

private:
	void Close() override;
	void NotifyListenersOfCloseEvent();
	void UpdateLoadoutName();

	vgui::Panel					*m_pNotificationsPresentPanel;
	vgui::Label					*m_pLoadoutNameLabel;	// Which server's loadout is shown
	CCharInfoLoadoutSubPanel	*m_pLoadoutPanel;
	CCharInfoArmorySubPanel		*m_pArmoryPanel;
	bool						m_bCheckForRoomOnExit;
	bool						m_bPreventClosure;
	int							m_iClosePanel;
	int							m_iDefaultTeam;

	CUtlVector< vgui::VPanelHandle >	m_vecOnCloseListeners;
};

CCheatDetectionDialog *OpenCheatDetectionDialog( vgui::Panel *pParent, const char *pszCheatMessage );

#endif // CHARACTER_INFO_PANEL_H
