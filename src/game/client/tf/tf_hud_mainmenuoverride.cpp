//========= Copyright Valve Corporation, All rights reserved. ============//

#include "cbase.h"
#include "tf_hud_mainmenuoverride.h"
#include "ienginevgui.h"
#include "tf_viewport.h"
#include "clientmode_tf.h"
#include "confirm_dialog.h"
#include <vgui/ILocalize.h>
#include "tf_controls.h"
#include "tf_gamerules.h"
#include "tf_statsummary.h"
#include "rtime.h"
#include "econ_item_data.h"
#include "econ_notifications.h"
#include "econ_item_inventory.h"
#include "econ_item_system.h"
#include <vgui_controls/AnimationController.h>
#include <vgui_controls/ScrollBarSlider.h>
#include "filesystem.h"
#include "tf_hud_disconnect_prompt.h"
#include "sourcevr/isourcevirtualreality.h"
#include "materialsystem/imaterialsystem.h"
#include "materialsystem/materialsystem_config.h"
#include "tf_item_inventory.h"
#include "tf_matchmaking_dashboard_explanations.h"

#include "replay/ireplaysystem.h"
#include "replay/ienginereplay.h"
#include "replay/vgui/replayperformanceeditor.h"
#include "materialsystem/itexture.h"
#include "imageutils.h"
#include "icommandline.h"
#include "vgui/ISystem.h"
#include "mute_player_dialog.h"

#include "econ_paintkit.h"
#include "ienginevgui.h"


#include "c_tf_gamestats.h"
#include "tf_options_page.h"
#include "tf_server_browser.h"
#include "tf_create_server.h"
#include "tf_update_check.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"


void AddSubKeyNamed( KeyValues *pKeys, const char *pszName );

extern const char *g_sImagesBlue[];
extern int EconWear_ToIntCategory( float flWear );

void cc_tf_safemode_toggle( IConVar *pConVar, const char *pOldString, float flOldValue )
{
	auto *pMMOverride = (CHudMainMenuOverride*)( gViewPortInterface->FindPanelByName( PANEL_MAINMENUOVERRIDE ) );
	if ( pMMOverride )
	{
		pMMOverride->InvalidateLayout();
	}
}

ConVar tf_recent_achievements( "tf_recent_achievements", "0", FCVAR_ARCHIVE );
ConVar tf_training_has_prompted_for_training( "tf_training_has_prompted_for_training", "0", FCVAR_ARCHIVE, "Whether the user has been prompted for training" );
ConVar tf_training_has_prompted_for_offline_practice( "tf_training_has_prompted_for_offline_practice", "0", FCVAR_ARCHIVE, "Whether the user has been prompted to try offline practice." );
ConVar tf_training_has_prompted_for_forums( "tf_training_has_prompted_for_forums", "0", FCVAR_ARCHIVE, "Whether the user has been prompted to view the new user forums." );
ConVar tf_training_has_prompted_for_options( "tf_training_has_prompted_for_options", "0", FCVAR_ARCHIVE, "Whether the user has been prompted to view the TF2 advanced options." );
ConVar tf_training_has_prompted_for_loadout( "tf_training_has_prompted_for_loadout", "0", FCVAR_ARCHIVE, "Whether the user has been prompted to equip something in their loadout." );
ConVar cl_ask_bigpicture_controller_opt_out( "cl_ask_bigpicture_controller_opt_out", "0", FCVAR_ARCHIVE, "Whether the user has opted out of being prompted for controller support in Big Picture." );
ConVar cl_mainmenu_safemode( "cl_mainmenu_safemode", "0", FCVAR_NONE, "Enable safe mode", cc_tf_safemode_toggle );
ConVar cl_mainmenu_updateglow( "cl_mainmenu_updateglow", "1", FCVAR_ARCHIVE | FCVAR_HIDDEN );

void cc_promotional_codes_button_changed( IConVar *pConVar, const char *pOldString, float flOldValue )
{
	IViewPortPanel *pMMOverride = ( gViewPortInterface->FindPanelByName( PANEL_MAINMENUOVERRIDE ) );
	if ( pMMOverride )
	{
		( (CHudMainMenuOverride*)pMMOverride )->UpdatePromotionalCodes();
	}
}
ConVar cl_promotional_codes_button_show( "cl_promotional_codes_button_show", "1", FCVAR_ARCHIVE, "Toggles the 'View Promotional Codes' button in the main menu for players that have used the 'RIFT Well Spun Hat Claim Code'.", cc_promotional_codes_button_changed );

//-----------------------------------------------------------------------------
// Purpose: Ask before leaving a game to run the command, or run it right away
//-----------------------------------------------------------------------------
static void PromptOrFireCommand( const char* pszCommand )
{
	if ( engine->IsInGame()  )
	{
		CTFDisconnectConfirmDialog *pDialog = BuildDisconnectConfirmDialog();
		if ( pDialog )
		{
			pDialog->Show();
			pDialog->AddConfirmCommand( pszCommand );
		}
	}
	else
	{
		engine->ClientCmd_Unrestricted( pszCommand );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Quit once the player confirms it
//-----------------------------------------------------------------------------
static void ConfirmQuit( bool bConfirmed, void *pContext )
{
	if ( bConfirmed )
	{
		engine->ClientCmd_Unrestricted( "quit" );
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CHudMainMenuOverride::CHudMainMenuOverride( IViewPort *pViewPort ) : BaseClass( nullptr, PANEL_MAINMENUOVERRIDE )
{
	// We don't want the gameui to delete us, or things get messy
	SetAutoDelete( false );
	SetVisible( true );

	m_pVRModeButton = nullptr;
	m_pVRModeBackground = nullptr;

	m_pButtonKV = nullptr;
	m_pResumeButton = nullptr;
	m_pQuitButton = nullptr;
	m_pUpdateButton = nullptr;
	m_bUpdateButtonBlinking = false;
	m_bUpdateButtonPressed = false;
	m_pDisconnectButton = nullptr;
	m_pBackToReplaysButton = nullptr;
	m_pStoreHasNewItemsImage = nullptr;

	m_iNotiPanelWide = 0;

	m_bReapplyButtonKVs = false;

	m_iCharacterImageIdx = -1;


	m_flCheckTrainingAt = 0;
	m_bWasInTraining = false;

	ScheduleItemCheck();

 	m_pToolTip = new CMainMenuToolTip( this );
 	m_pToolTipEmbeddedPanel = new vgui::EditablePanel( this, "TooltipPanel" );
	m_pToolTipEmbeddedPanel->SetKeyBoardInputEnabled( false );
	m_pToolTipEmbeddedPanel->SetMouseInputEnabled( false );
	m_pToolTipEmbeddedPanel->MoveToFront();
 	m_pToolTip->SetEmbeddedPanel( m_pToolTipEmbeddedPanel );
	m_pToolTip->SetTooltipDelay( 0 );

	ListenForGameEvent( "gameui_activated" );
	ListenForGameEvent( "party_updated" );
	ListenForGameEvent( "server_spawn" );

	m_pNotificationsShowPanel = nullptr;
	m_pNotificationsPanel = new vgui::EditablePanel( this, "Notifications_Panel" );
	m_pNotificationsControl = NotificationQueue_CreateMainMenuUIElement( m_pNotificationsPanel, "Notifications_Control" );
	m_pNotificationsScroller = new vgui::ScrollableEditablePanel( m_pNotificationsPanel, m_pNotificationsControl, "Notifications_Scroller" );

	m_pNotificationsPanel->SetVisible(false);
	m_pNotificationsControl->SetVisible(false);
	m_pNotificationsScroller->SetVisible(false);

	m_iNumNotifications = 0;

	m_pBackground = new vgui::ImagePanel( this, "Background" );
	m_pEventPromoContainer = new EditablePanel( this, "EventPromo" );
	m_pSafeModeContainer = new EditablePanel( this, "SafeMode" );

	m_bStabilizedInitialLayout = false;

	m_bBackgroundUsesCharacterImages = true;

	m_pCharacterImagePanel = new ImagePanel( this, "TFCharacterImage" );

	vgui::ivgui()->AddTickSignal( GetVPanel(), 50 );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CHudMainMenuOverride::~CHudMainMenuOverride( void )
{
	C_CTFGameStats::ImmediateWriteInterfaceEvent( "interface_close", "main_menu_override" );

	if ( GetClientModeTFNormal()->GameUI() )
	{
		GetClientModeTFNormal()->GameUI()->SetMainMenuOverride( NULL );
	}

	if ( m_pButtonKV )
	{
		m_pButtonKV->deleteThis();
		m_pButtonKV = nullptr;
	}

	// Stop Animation Sequences
	if ( m_pNotificationsShowPanel )
	{
		g_pClientMode->GetViewportAnimationController()->CancelAnimationsForPanel( m_pNotificationsShowPanel );
	}

	vgui::ivgui()->RemoveTickSignal( GetVPanel() );
}

//-----------------------------------------------------------------------------
// Purpose: Override painting traversal to suppress main menu painting if we're not ready to show yet
//-----------------------------------------------------------------------------
void CHudMainMenuOverride::PaintTraverse( bool Repaint, bool allowForce )
{
	// Ugly hack: disable painting until we're done screwing around with updating the layout during initialization.
	// Use -menupaintduringinit command line parameter to reinstate old behavior
	if ( m_bStabilizedInitialLayout || CommandLine()->CheckParm("-menupaintduringinit") )
	{
		BaseClass::PaintTraverse( Repaint, allowForce );
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CHudMainMenuOverride::OnTick()
{
	if ( m_iNumNotifications != NotificationQueue_GetNumMainMenuNotifications() )
	{
		m_iNumNotifications = NotificationQueue_GetNumMainMenuNotifications();
		UpdateNotifications();
	}
	else if ( m_pNotificationsPanel->IsVisible() )
	{
		AdjustNotificationsPanelHeight();
	}

	static bool s_bRanOnce = false;
	if ( !s_bRanOnce )
	{
		s_bRanOnce = true;
		if ( char const *szConnectAdr = CommandLine()->ParmValue( "+connect" ) )
		{
			Msg( "Executing deferred connect command: %s\n", szConnectAdr );
			engine->ExecuteClientCmd( CFmtStr( "connect %s -%s\n", szConnectAdr, "ConnectStringOnCommandline" ) );
		}
	}


}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CHudMainMenuOverride::AttachToGameUI( void )
{
	C_CTFGameStats::ImmediateWriteInterfaceEvent( "interface_open",	"main_menu_override" );

	if ( GetClientModeTFNormal()->GameUI() )
	{
		GetClientModeTFNormal()->GameUI()->SetMainMenuOverride( GetVPanel() );
	}

	SetKeyBoardInputEnabled( true );
	SetMouseInputEnabled( true );
	SetCursor(dc_arrow);
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------

void CHudMainMenuOverride::FireGameEvent( IGameEvent *event )
{
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CHudMainMenuOverride::ApplySettings( KeyValues *inResourceData )
{
	BaseClass::ApplySettings( inResourceData );

	KeyValues *pItemKV = inResourceData->FindKey( "button_kv" );
	if ( pItemKV )
	{
		if ( m_pButtonKV )
		{
			m_pButtonKV->deleteThis();
		}
		m_pButtonKV = new KeyValues("button_kv");
		pItemKV->CopySubkeys( m_pButtonKV );

		m_bReapplyButtonKVs = true;
	}

}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CHudMainMenuOverride::ApplySchemeSettings( IScheme *scheme )
{
	// We need to re-hook ourselves up to the TF client scheme, because the GameUI will try to change us their its scheme
	vgui::HScheme pScheme = vgui::scheme()->LoadSchemeFromFileEx( enginevgui->GetPanel( PANEL_CLIENTDLL ), "resource/ClientScheme.res", "ClientScheme");
	SetScheme(pScheme);
	SetProportional( true );

	m_bBackgroundUsesCharacterImages = true;
	m_pszForcedCharacterImage = nullptr;

	bool bHolidayActive = false;
	KeyValues *pConditions = nullptr;
	const char *pszHoliday = UTIL_GetActiveHolidayString();


	if ( pszHoliday && pszHoliday[0] )
	{
		pConditions = new KeyValues( "conditions" );

		char szCondition[64];
		Q_snprintf( szCondition, sizeof( szCondition ), "if_%s", pszHoliday );
		AddSubKeyNamed( pConditions, szCondition );

		if ( FStrEq( pszHoliday, "halloween" ) )
		{

			// for Halloween we also want to pick a random background
			int nBackground = RandomInt( 0, 5 );

			AddSubKeyNamed( pConditions, CFmtStr( "if_halloween_%d", nBackground ) );
			if ( ( nBackground == 3 ) || ( nBackground == 4 ) )
			{
				m_bBackgroundUsesCharacterImages = false;
			}
		}
		else if ( FStrEq( pszHoliday, "christmas" ) )
		{
			// for Christmas we also want to pick a random background
			int nBackground = RandomInt( 0, 1 );
			AddSubKeyNamed( pConditions, CFmtStr( "if_christmas_%d", nBackground ) );
		}

		bHolidayActive = true;
	}

	if ( !pConditions )
	{
		pConditions = new KeyValues( "conditions" );
	}

	// Put in ratio condition
	float aspectRatio = engine->GetScreenAspectRatio();
	AddSubKeyNamed( pConditions, aspectRatio >= 1.6 ? "if_wider" : "if_taller" );

	RemoveAllMenuEntries();

	LoadControlSettings( "resource/UI/MainMenuOverride.res", nullptr, nullptr, pConditions );

	BaseClass::ApplySchemeSettings( vgui::scheme()->GetIScheme(pScheme) );

	if ( pConditions )
	{
		pConditions->deleteThis();
	}

	m_pResumeButton = dynamic_cast<CExButton*>( FindChildByName( "ResumeButton" ) );
	m_pQuitButton = dynamic_cast<CExButton*>( FindChildByName( "QuitButton" ) );
	m_pUpdateButton = dynamic_cast<CExButton*>( FindChildByName( "UpdateButton" ) );
	m_bUpdateButtonBlinking = false;
	m_pDisconnectButton = dynamic_cast<CExButton*>( FindChildByName( "DisconnectButton" ) );
	m_pBackToReplaysButton = dynamic_cast<CExButton*>( FindChildByName("BackToReplaysButton") );
	m_pStoreHasNewItemsImage = dynamic_cast<ImagePanel*>( FindChildByName( "StoreHasNewItemsImage", true ) );
	m_pStoreButton = dynamic_cast<CExButton*>(FindChildByName("GeneralStoreButton"));
	if (m_pStoreButton)
	{
		m_pStoreButton->SetVisible(false);
	}

	m_pQuestLogButton = dynamic_cast<EditablePanel*>(FindChildByName("QuestLogButton"));
	if (m_pQuestLogButton)
	{
		m_pQuestLogButton->SetVisible(false);
		m_pQuestLogButton->SetEnabled(false);
	}

	{
		Panel *pButton = FindChildByName( "VRModeButton" );
		if( pButton )
		{
			m_pVRModeButton = dynamic_cast< CExButton *>( pButton->GetChild( 0 ) );
		}
	}
	m_pVRModeBackground = FindChildByName( "VRBGPanel" );

	bool bShowVR = materials->GetCurrentConfigForVideoCard().m_nVRModeAdapter == materials->GetCurrentAdapter();
	if ( m_pVRModeBackground )
	{
		m_pVRModeBackground->SetVisible( bShowVR );
	}

	// m_pNotificationsShowPanel shows number of unread notifications. Pressing it pops up the first notification.
	m_pNotificationsShowPanel = dynamic_cast<vgui::EditablePanel*>( FindChildByName("Notifications_ShowButtonPanel") );

	m_pNotificationsShowPanel->SetVisible(false);

	m_iNotiPanelWide = m_pNotificationsPanel->GetWide();

	m_pNotificationsScroller->GetScrollbar()->SetAutohideButtons( true );
	m_pNotificationsScroller->GetScrollbar()->SetPaintBorderEnabled( false );
	m_pNotificationsScroller->GetScrollbar()->SetPaintBackgroundEnabled( false );
	m_pNotificationsScroller->GetScrollbar()->GetButton(0)->SetPaintBorderEnabled( false );
	m_pNotificationsScroller->GetScrollbar()->GetButton(0)->SetPaintBackgroundEnabled( false );
	m_pNotificationsScroller->GetScrollbar()->GetButton(1)->SetPaintBorderEnabled( false );
	m_pNotificationsScroller->GetScrollbar()->GetButton(1)->SetPaintBackgroundEnabled( false );

	// Add tooltips for various buttons
	auto lambdaAddTooltip = [&]( const char* pszPanelName, const char* pszTooltipText )
	{
		Panel* pPanelToAddTooltipTipTo = FindChildByName( pszPanelName );
		if ( pPanelToAddTooltipTipTo)
		{
			pPanelToAddTooltipTipTo->SetTooltip( m_pToolTip, pszTooltipText );

			pPanelToAddTooltipTipTo->SetVisible(false);
		}
	};

	lambdaAddTooltip( "CommentaryButton", "#MMenu_Tooltip_Commentary" );
	lambdaAddTooltip( "ReportBugButton", "#MMenu_Tooltip_ReportBug" );
	lambdaAddTooltip( "NewUserForumsButton", "#MMenu_Tooltip_NewUserForum" );
	lambdaAddTooltip( "ReplayButton", "#MMenu_Tooltip_Replay" );
	lambdaAddTooltip( "WorkshopButton", "#MMenu_Tooltip_Workshop" );
	lambdaAddTooltip( "SettingsButton", "#MMenu_Tooltip_Options" );
	lambdaAddTooltip( "TF2SettingsButton", "#MMenu_Tooltip_AdvOptions" );

	LoadCharacterImageFile();

	RemoveAllMenuEntries();
	LoadMenuEntries();

	UpdateNotifications();
	UpdatePromotionalCodes();

	ScheduleTrainingCheck( false );

	PerformKeyRebindings();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CHudMainMenuOverride::LoadCharacterImageFile( void )
{
	m_pCharacterImagePanel->SetVisible( m_bBackgroundUsesCharacterImages );

	if ( !m_bBackgroundUsesCharacterImages )
	{
		return;
	}

	// If we've got a forced image, use that
	if ( m_pszForcedCharacterImage && *m_pszForcedCharacterImage )
	{
		m_pCharacterImagePanel->SetImage( m_pszForcedCharacterImage );
		return;
	}

	auto *pCharacterFile = new KeyValues( "CharacterBackgrounds" );

	if ( pCharacterFile->LoadFromFile( g_pFullFileSystem, "scripts/CharacterBackgrounds.txt" ) )
	{
		CUtlVector<KeyValues *> vecUseableCharacters;

		// Operations are not run by the mod
		bool bActiveOperation = false;

		// Count the number of possible characters.
		FOR_EACH_SUBKEY( pCharacterFile, pCharacter )
		{
			bool bIsOperationCharacter = bActiveOperation && pCharacter->GetBool( "operation", false );

			auto eHoliday = (EHoliday)UTIL_GetHolidayForString( pCharacter->GetString( "holiday_restriction" ) );

			int iWeight = pCharacter->GetInt( "weight", 1 );

            if ( eHoliday != kHoliday_None )
			{
				iWeight = UTIL_IsHolidayActive( eHoliday ) ? MAX( iWeight, 6 ) : 0;
			}
			else if ( bActiveOperation && !bIsOperationCharacter )
			{
				iWeight = 0;
			}
			else
			{
				// special cases for summer, halloween, fullmoon, and christmas...turn off anything not covered above
				if ( UTIL_IsHolidayActive( kHoliday_Summer ) || UTIL_IsHolidayActive( kHoliday_HalloweenOrFullMoon ) || UTIL_IsHolidayActive( kHoliday_Christmas ) )
				{
					iWeight = 0;
				}
			}

			for ( int i = 0; i < iWeight; i++ )
			{
				vecUseableCharacters.AddToTail( pCharacter );
			}
		}

		// Pick a character at random.
		if ( vecUseableCharacters.Count() > 0 )
		{
			m_iCharacterImageIdx = rand() % vecUseableCharacters.Count();
		}

		// Make sure we found a character we can use.
		if ( vecUseableCharacters.IsValidIndex( m_iCharacterImageIdx ) )
		{
			KeyValues *pCharacter = vecUseableCharacters[m_iCharacterImageIdx];

			const char* image_name = pCharacter->GetString( "image" );
			m_pCharacterImagePanel->SetImage( image_name );
		}
	}

	pCharacterFile->deleteThis();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CHudMainMenuOverride::LoadMenuEntries( void )
{
	KeyValuesAD datafile("GameMenu");
	datafile->UsesEscapeSequences( true );	// VGUI uses escape sequences
	bool bLoaded = datafile->LoadFromFile( g_pFullFileSystem, "Resource/GameMenu.res", "custom_mod" );
	if ( !bLoaded )
	{
		bLoaded = datafile->LoadFromFile( g_pFullFileSystem, "Resource/GameMenu.res", "vgui" );
		if ( !bLoaded )
		{
			// only allow to load loose files when using insecure mode
			if ( CommandLine()->FindParm( "-insecure" ) )
			{
				bLoaded = datafile->LoadFromFile( g_pFullFileSystem, "Resource/GameMenu.res" );
			}
		}
	}

	for (KeyValues *dat = datafile->GetFirstSubKey(); dat != nullptr; dat = dat->GetNextKey())
	{
		const char *label = dat->GetString("label", "<unknown>");
		const char *cmd = dat->GetString("command", nullptr);
		const char *name = dat->GetName();
		int iStyle = dat->GetInt("style", 0 );

		if ( !cmd || !cmd[0] )
		{
			int iIdx = m_pMMButtonEntries.AddToTail();
			m_pMMButtonEntries[iIdx].pPanel = nullptr;
			m_pMMButtonEntries[iIdx].bOnlyInGame = dat->GetBool( "OnlyInGame" );
			m_pMMButtonEntries[iIdx].bOnlyInReplay = dat->GetBool( "OnlyInReplay" );
			m_pMMButtonEntries[iIdx].bOnlyAtMenu = dat->GetBool( "OnlyAtMenu" );
			m_pMMButtonEntries[iIdx].bOnlyVREnabled = dat->GetBool( "OnlyWhenVREnabled" );
			m_pMMButtonEntries[iIdx].iStyle = iStyle;
			continue;
		}

		// Each entry's panel comes from our .res file. An entry the layout leaves
		// out is skipped. A stand-in panel made here would be found again by
		// name after RemoveAllMenuEntries marks it for deletion, leaving the
		// entry pointing at a deleted panel.
		auto *pPanel = dynamic_cast<vgui::EditablePanel *>( FindChildByName( name, true ) );
		if ( !pPanel || pPanel->IsMarkedForDeletion() )
		{
			DevMsg( "Main menu entry \"%s\" has no panel in MainMenuOverride.res; skipping it\n", name );
			continue;
		}

		// It already exists in our .res file. Note that it's a custom button.
		iStyle = MMBS_CUSTOM;

		if ( pPanel )
		{
			if ( m_pButtonKV && iStyle != MMBS_CUSTOM )
			{
				pPanel->ApplySettings( m_pButtonKV );
			}

			int iIdx = m_pMMButtonEntries.AddToTail();
			m_pMMButtonEntries[iIdx].pPanel = pPanel;
			m_pMMButtonEntries[iIdx].bOnlyInGame = dat->GetBool( "OnlyInGame" );
			m_pMMButtonEntries[iIdx].bOnlyInReplay = dat->GetBool( "OnlyInReplay" );
			m_pMMButtonEntries[iIdx].bOnlyAtMenu = dat->GetBool( "OnlyAtMenu" );
			m_pMMButtonEntries[iIdx].bOnlyVREnabled = dat->GetBool( "OnlyWhenVREnabled" );
			m_pMMButtonEntries[iIdx].iStyle = iStyle;
			m_pMMButtonEntries[iIdx].pszImage = dat->GetString( "subimage" );
			m_pMMButtonEntries[iIdx].pszTooltip = dat->GetString( "tooltip", nullptr );

			// Tell the button that we'd like messages from it
			auto *pButton = dynamic_cast<CExImageButton*>( pPanel->FindChildByName("SubButton") );
			if ( pButton )
			{
				if ( m_pMMButtonEntries[iIdx].pszTooltip )
				{
					pButton->SetTooltip( m_pToolTip, m_pMMButtonEntries[iIdx].pszTooltip );
				}

				pButton->SetText( label );
				pButton->SetCommand( cmd );
				pButton->SetMouseInputEnabled( true );
				pButton->AddActionSignalTarget( GetVPanel() );

				if ( m_pMMButtonEntries[iIdx].pszImage && m_pMMButtonEntries[iIdx].pszImage[0] )
				{
					pButton->SetSubImage( m_pMMButtonEntries[iIdx].pszImage );
				}
			}
		}

		OnUpdateMenu();
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CHudMainMenuOverride::RemoveAllMenuEntries( void )
{
	FOR_EACH_VEC_BACK( m_pMMButtonEntries, i )
	{
		if ( m_pMMButtonEntries[i].pPanel )
		{
			// Manually remove anything that's not going to be removed automatically
			if ( m_pMMButtonEntries[i].pPanel->IsBuildModeDeletable() == false )
			{
				m_pMMButtonEntries[i].pPanel->MarkForDeletion();
			}
		}
	}
	m_pMMButtonEntries.Purge();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CHudMainMenuOverride::PerformLayout( void )
{
	BaseClass::PerformLayout();

	bool bFirstButton = true;

	int iYPos = m_iButtonY;
	FOR_EACH_VEC( m_pMMButtonEntries, i )
	{
		bool bIsVisible = (m_pMMButtonEntries[i].pPanel ? m_pMMButtonEntries[i].pPanel->IsVisible() : m_pMMButtonEntries[i].bIsVisible);
		if ( !bIsVisible )
			continue;

		if ( bFirstButton && m_pMMButtonEntries[i].pPanel != nullptr )
		{
			m_pMMButtonEntries[i].pPanel->NavigateTo();
			bFirstButton = false;
		}

		// Don't reposition it if it's a custom button
		if ( m_pMMButtonEntries[i].iStyle == MMBS_CUSTOM )
			continue;

		// If we're a spacer, just leave a blank and move on
		if ( m_pMMButtonEntries[i].pPanel == nullptr )
		{
			iYPos += YRES(20);
			continue;
		}

		m_pMMButtonEntries[i].pPanel->SetPos( (GetWide() * 0.5) + m_iButtonXOffset, iYPos );
		iYPos += m_pMMButtonEntries[i].pPanel->GetTall() + m_iButtonYDelta;
	}

	if ( m_pEventPromoContainer && m_pSafeModeContainer )
	{
		m_pEventPromoContainer->SetVisible( !cl_mainmenu_safemode.GetBool() );
		m_pSafeModeContainer->SetVisible( cl_mainmenu_safemode.GetBool() );
		if ( cl_mainmenu_safemode.GetBool() )
		{
			g_pClientMode->GetViewportAnimationController()->StartAnimationSequence( m_pSafeModeContainer, "MMenu_SafeMode_Blink" );
		}
		else
		{
			g_pClientMode->GetViewportAnimationController()->CancelAnimationsForPanel( m_pSafeModeContainer );
		}
	}

	// Make the glows behind the update buttons pulse
	if ( m_pEventPromoContainer && cl_mainmenu_updateglow.GetInt() )
	{
		auto* pUpdateBackground = m_pEventPromoContainer->FindControl< EditablePanel >( "Background", true );
		if ( pUpdateBackground )
		{
			g_pClientMode->GetViewportAnimationController()->StartAnimationSequence( pUpdateBackground, "MMenu_UpdateButton_StartGlow" );
		}
	}

	m_pEventPromoContainer->SetVisible(false);
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CHudMainMenuOverride::OnUpdateMenu( void )
{
	// The dumb gameui.dll basepanel calls this every frame it's visible.
	// So try and do the least amount of work if nothing has changed.

	bool bSomethingChanged = false;
	bool bInGame = engine->IsInGame();
#if defined( REPLAY_ENABLED )
	bool bInReplay = g_pEngineClientReplay->IsPlayingReplayDemo();
#else
	bool bInReplay = false;
#endif
	bool bIsVREnabled = materials->GetCurrentConfigForVideoCard().m_nVRModeAdapter == materials->GetCurrentAdapter();

	// First, reapply any KVs we have to reapply
	if ( m_bReapplyButtonKVs )
	{
		m_bReapplyButtonKVs = false;

		if ( m_pButtonKV )
		{
			FOR_EACH_VEC( m_pMMButtonEntries, i )
			{
				if ( m_pMMButtonEntries[i].iStyle != MMBS_CUSTOM && m_pMMButtonEntries[i].pPanel )
				{
					m_pMMButtonEntries[i].pPanel->ApplySettings( m_pButtonKV );
				}
			}
		}
	}

	// Hide the character if we're in game.
	if ( bInGame || bInReplay )
	{
		if ( m_pCharacterImagePanel->IsVisible() )
		{
			m_pCharacterImagePanel->SetVisible( false );
		}
	}
	else if ( !bInGame && !bInReplay )
	{
		if ( !m_pCharacterImagePanel->IsVisible() )
		{
			m_pCharacterImagePanel->SetVisible( m_bBackgroundUsesCharacterImages );
		}
	}

	// Position the entries
	FOR_EACH_VEC( m_pMMButtonEntries, i )
	{
		bool shouldBeVisible = true;
		if ( m_pMMButtonEntries[i].bOnlyInGame && !bInGame )
		{
			shouldBeVisible = false;
		}
		else if ( m_pMMButtonEntries[i].bOnlyInReplay && !bInReplay )
		{
			shouldBeVisible = false;
		}
		else if ( m_pMMButtonEntries[i].bOnlyAtMenu && (bInGame || bInReplay) )
		{
			shouldBeVisible = false;
		}
		else if ( m_pMMButtonEntries[i].bOnlyVREnabled && ( !bIsVREnabled || ShouldForceVRActive() ) )
		{
			shouldBeVisible = false;
		}

		// Set the right visibility
		bool bIsVisible = (m_pMMButtonEntries[i].pPanel ? m_pMMButtonEntries[i].pPanel->IsVisible() : m_pMMButtonEntries[i].bIsVisible);
		if ( bIsVisible != shouldBeVisible )
		{
			m_pMMButtonEntries[i].bIsVisible = shouldBeVisible;
			if ( m_pMMButtonEntries[i].pPanel )
			{
				m_pMMButtonEntries[i].pPanel->SetVisible( shouldBeVisible );
			}
			bSomethingChanged = true;
		}
	}

	// Swap the game buttons for whether we're in a game, a replay or neither
	auto lambdaShowButton = [&]( Panel *pButton, bool bShow )
	{
		if ( pButton && pButton->IsVisible() != bShow )
		{
			pButton->SetVisible( bShow );
			bSomethingChanged = true;
		}
	};
	lambdaShowButton( m_pResumeButton, bInGame && !bInReplay );
	lambdaShowButton( m_pQuitButton, !( bInGame || bInReplay ) );
	lambdaShowButton( m_pDisconnectButton, bInGame && !bInReplay );
	lambdaShowButton( m_pBackToReplaysButton, bInReplay );
	lambdaShowButton( m_pUpdateButton, TFUpdateChecker()->IsUpdateAvailable() && !( bInGame || bInReplay ) );

	// Blink for attention until the player has looked at the update
	const bool bBlinkUpdateButton = m_pUpdateButton && m_pUpdateButton->IsVisible() && !m_bUpdateButtonPressed;
	if ( m_bUpdateButtonBlinking != bBlinkUpdateButton )
	{
		m_bUpdateButtonBlinking = bBlinkUpdateButton;
		g_pClientMode->GetViewportAnimationController()->StartAnimationSequence( this, bBlinkUpdateButton ? "UpdateAvailableBlink" : "UpdateAvailableBlinkStop" );
	}

	if ( m_pBackground )
	{
		bool bShouldBeVisible = bInGame == false;
		if ( m_pBackground->IsVisible() != bShouldBeVisible )
		{
			m_pBackground->SetVisible( bShouldBeVisible );
		}
	}

	if ( bSomethingChanged )
	{
		InvalidateLayout();

		ScheduleItemCheck();
	}

	if ( !bInGame && m_flCheckTrainingAt && m_flCheckTrainingAt < engine->Time() )
	{
		m_flCheckTrainingAt = 0;
		CheckTrainingStatus();
	}

	if ( !bInGame && m_flCheckUnclaimedItems && m_flCheckUnclaimedItems < engine->Time() )
	{
		m_flCheckUnclaimedItems = 0;
		CheckUnclaimedItems();
	}


	if ( m_pVRModeButton && m_pVRModeButton->IsVisible() )
	{
		if( UseVR() )
			m_pVRModeButton->SetText( "#MMenu_VRMode_Deactivate" );
		else
			m_pVRModeButton->SetText( "#MMenu_VRMode_Activate" );
	}

	if ( !IsLayoutInvalid() )
	{
		if ( !m_bStabilizedInitialLayout )
		{
			PostMessage( this, new KeyValues( "MainMenuStabilized" ), 2.f );
		}

		m_bStabilizedInitialLayout = true;
	}
}

void CHudMainMenuOverride::OnMainMenuStabilized()
{
	IGameEvent *event = gameeventmanager->CreateEvent( "mainmenu_stabilized" );
	if ( event )
	{
		gameeventmanager->FireEventClientSide( event );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Check to see if we need to hound the player about unclaimed items.
//-----------------------------------------------------------------------------
void CHudMainMenuOverride::CheckUnclaimedItems()
{
	// Only do this if we don't have a notification about unclaimed items already.
	for ( int i=0; i<NotificationQueue_GetNumNotifications(); i++ )
	{
		CEconNotification* pNotification = NotificationQueue_Get( i );
		if ( pNotification )
		{
			if ( !Q_strcmp( pNotification->GetUnlocalizedText(), "TF_HasNewItems") )
			{
				return;
			}
		}
	}

	// Only provide a notification if there are items to pick up.
	if ( TFInventoryManager()->GetNumItemPickedUpItems() == 0 )
		return;

	TFInventoryManager()->GetLocalTFInventory()->NotifyHasNewItems();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CHudMainMenuOverride::OnConfirm( KeyValues *pParams )
{
	if ( pParams->GetBool( "confirmed" ) )
	{
		engine->ClientCmd_Unrestricted( "disconnect" );
		GetClientModeTFNormal()->GameUI()->SendMainMenuCommand( "engine training_showdlg" );
	}
}

bool CHudMainMenuOverride::CheckAndWarnForPREC( void )
{
	enum check_state
	{
		INVALID,
		FOUND,
		NOT_FOUND,
	};

	static check_state s_state = INVALID;
	if ( s_state == INVALID )
	{
		s_state = NOT_FOUND;

		ICvar::Iterator iter( g_pCVar );
		for ( iter.SetFirst() ; iter.IsValid() ; iter.Next() )
		{
			ConCommandBase *cmd = iter.Get();
			if ( cmd )
			{
				if ( !Q_strncmp( cmd->GetName(), "prec_", 5 ) )
				{
					s_state = FOUND;
					break;
				}
			}
		}
	}

	if ( s_state == FOUND )
	{
		ShowMessageBox( "#TF_Incompatible_AddOn", "#TF_PREC_Loaded" );
	}

	return ( s_state == FOUND );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CHudMainMenuOverride::UpdateNotifications()
{
	return;

	int iNumNotifications = NotificationQueue_GetNumMainMenuNotifications();

	wchar_t wszNumber[16]=L"";
	V_swprintf_safe( wszNumber, L"%i", iNumNotifications );
	wchar_t wszText[1024]=L"";
	g_pVGuiLocalize->ConstructString_safe( wszText, g_pVGuiLocalize->Find( "#MMenu_Notifications_Show" ), 1, wszNumber );

	m_pNotificationsPanel->SetDialogVariable( "notititle", wszText );

	bool bHasNotifications = iNumNotifications != 0;

	if ( m_pNotificationsShowPanel )
	{
		SetNotificationsButtonVisible( bHasNotifications );

		bool bBlinkNotifications = bHasNotifications && m_pNotificationsShowPanel->IsVisible();
		if ( bBlinkNotifications )
		{
			g_pClientMode->GetViewportAnimationController()->StartAnimationSequence( m_pNotificationsShowPanel, "HasNotificationsBlink" );
		}
		else
		{
			g_pClientMode->GetViewportAnimationController()->StartAnimationSequence( m_pNotificationsShowPanel, "HasNotificationsBlinkStop" );
		}
	}

	if ( !bHasNotifications )
	{
		SetNotificationsButtonVisible( false );
		SetNotificationsPanelVisible( false );
	}

	AdjustNotificationsPanelHeight();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CHudMainMenuOverride::SetNotificationsButtonVisible( bool bVisible )
{
	return;

	if ( bVisible && ( m_pNotificationsPanel && m_pNotificationsPanel->IsVisible() ) )
		return;

	if ( m_pNotificationsShowPanel )
	{
		// Show the notifications show panel button if we have new notifications.
		m_pNotificationsShowPanel->SetVisible( bVisible );

		// Set the notification count variable.
		if ( m_pNotificationsShowPanel )
		{
			m_pNotificationsShowPanel->SetDialogVariable( "noticount", NotificationQueue_GetNumMainMenuNotifications() );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CHudMainMenuOverride::SetNotificationsPanelVisible( bool bVisible )
{
	return;

	if ( m_pNotificationsPanel )
	{
		bool bHasNotifications = NotificationQueue_GetNumMainMenuNotifications() != 0;

		if ( bHasNotifications )
		{
			UpdateNotifications();
		}

		m_pNotificationsPanel->SetVisible( bVisible );

		if ( bVisible )
		{
			m_pNotificationsScroller->InvalidateLayout();
			m_pNotificationsScroller->GetScrollbar()->InvalidateLayout();
			m_pNotificationsScroller->GetScrollbar()->SetValue( 0 );

			m_pNotificationsShowPanel->SetVisible( false );

			m_pNotificationsControl->OnTick();
			m_pNotificationsControl->PerformLayout();
			AdjustNotificationsPanelHeight();

			// Faster updating while open.
			vgui::ivgui()->RemoveTickSignal( GetVPanel() );
			vgui::ivgui()->AddTickSignal( GetVPanel(), 5 );
		}
		else
		{
			// Clear all notifications.
			if ( bHasNotifications )
			{
				SetNotificationsButtonVisible( true );
			}

			// Slower updating while closed.
			vgui::ivgui()->RemoveTickSignal( GetVPanel() );
			vgui::ivgui()->AddTickSignal( GetVPanel(), 250 );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CHudMainMenuOverride::AdjustNotificationsPanelHeight()
{
	return;

	// Fit to our contents, which may change without notifying us.
	int iNotiTall = m_pNotificationsControl->GetTall();
	if ( iNotiTall > m_pNotificationsScroller->GetTall() )
		iNotiTall = m_pNotificationsScroller->GetTall();
	int iTargetTall = YRES(40) + iNotiTall;
	if ( m_pNotificationsPanel->GetTall() != iTargetTall )
		m_pNotificationsPanel->SetTall( iTargetTall );

	// Adjust visibility of the slider buttons and our width, as contents change.
	if ( m_pNotificationsScroller )
	{
		if ( m_pNotificationsScroller->GetScrollbar()->GetSlider() &&
			m_pNotificationsScroller->GetScrollbar()->GetSlider()->IsSliderVisible() )
		{
			m_pNotificationsPanel->SetWide( m_iNotiPanelWide +  m_pNotificationsScroller->GetScrollbar()->GetSlider()->GetWide() );
			m_pNotificationsScroller->GetScrollbar()->SetScrollbarButtonsVisible( true );
		}
		else
		{
			m_pNotificationsPanel->SetWide( m_iNotiPanelWide );
			m_pNotificationsScroller->GetScrollbar()->SetScrollbarButtonsVisible( false );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CHudMainMenuOverride::UpdatePromotionalCodes( void )
{
	// should we show the promo codes button?
	vgui::Panel *pPromoCodesButton = FindChildByName( "ShowPromoCodesButton" );
	if ( pPromoCodesButton )
	{
		bool bShouldBeVisible = false;

		// The promo code button collides with the VR mode button. Turn off the promo code button
		// in that case since the people who deliberately enabled VR are much more likely to want that
		// than to claim their Well Spun Hat in Rift.
		bool bShowVR = materials->GetCurrentConfigForVideoCard().m_nVRModeAdapter == materials->GetCurrentAdapter();
		if( bShowVR )
		{
			bShouldBeVisible = false;
		}

		// has the player turned off this button?
		if ( !cl_promotional_codes_button_show.GetBool() )
		{
			bShouldBeVisible = false;
		}

		if ( pPromoCodesButton->IsVisible() != bShouldBeVisible )
		{
			pPromoCodesButton->SetVisible( bShouldBeVisible );
		}

		if ( m_pVRModeBackground )
		{
			m_pVRModeBackground->SetVisible( bShouldBeVisible || bShowVR );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CHudMainMenuOverride::IsVisible( void )
{
	/*
	// Only draw whenever the main menu is visible
	if ( GetClientModeTFNormal()->GameUI() && steamapicontext && steamapicontext->SteamFriends() )
		return GetClientModeTFNormal()->GameUI()->IsMainMenuVisible();
	return BaseClass::IsVisible();
	*/
	return true;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CExplanationPopup* CHudMainMenuOverride::StartHighlightAnimation( mm_highlight_anims iAnim )
{
	switch( iAnim )
	{
		case MMHA_TUTORIAL:		return ShowDashboardExplanation( "TutorialHighlight" );
		case MMHA_PRACTICE:		return ShowDashboardExplanation( "PracticeHighlight" );
		case MMHA_NEWUSERFORUM:	return ShowDashboardExplanation( "NewUserForumHighlight" );
		case MMHA_OPTIONS:		return ShowDashboardExplanation( "OptionsHighlightPanel" );
		case MMHA_LOADOUT:		return ShowDashboardExplanation( "LoadoutHighlightPanel" );
		case MMHA_STORE:		return ShowDashboardExplanation( "StoreHighlightPanel" );
	}

	Assert( false );
	return nullptr;
}

//-----------------------------------------------------------------------------
// Purpose: Make the glows behind the update buttons stop pulsing
//-----------------------------------------------------------------------------
void CHudMainMenuOverride::StopUpdateGlow()
{
	// Dont ever glow again
	if ( cl_mainmenu_updateglow.GetInt() )
	{
		cl_mainmenu_updateglow.SetValue( 0 );
		engine->ClientCmd_Unrestricted( "host_writeconfig" );
	}

	if ( m_pEventPromoContainer )
	{
		auto* pUpdateBackground = m_pEventPromoContainer->FindControl< EditablePanel >( "Background", true );
		if ( pUpdateBackground )
		{
			g_pClientMode->GetViewportAnimationController()->StopAnimationSequence( pUpdateBackground, "MMenu_UpdateButton_StartGlow" );
			pUpdateBackground->SetControlVisible( "ViewDetailsGlow", false, true );
			pUpdateBackground->SetControlVisible( "ViewWarButtonGlow", false, true );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Opens the release page in the default browser if the player chose to
//-----------------------------------------------------------------------------
static void OnUpdateDialogClosed( bool bConfirmed, void *pContext )
{
	if ( bConfirmed )
	{
		vgui::system()->ShellExecute( "open", TFUpdateChecker()->GetAvailableURL() );
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CHudMainMenuOverride::OnCommand( const char *command )
{
	C_CTFGameStats::ImmediateWriteInterfaceEvent( "on_command(main_menu_override)", command );

	if ( Q_strnicmp( command, "soundentry", 10 ) == 0 )
	{
		PlaySoundEntry( command + 11 );
		return;
	}
	else if ( !Q_stricmp( command, "view_newuser_forums" ) )
	{
		if ( steamapicontext && steamapicontext->SteamFriends() )
		{
			steamapicontext->SteamFriends()->ActivateGameOverlayToWebPage( "https://steamcommunity.com/app/440/discussions/" );
		}
		return;
	}
	else if ( !Q_stricmp( command, "open_update" ) )
	{
		m_bUpdateButtonPressed = true;

		wchar_t wszURL[512];
		V_UTF8ToUnicode( TFUpdateChecker()->GetAvailableURL(), wszURL, sizeof( wszURL ) );
		auto *pDialog = vgui::SETUP_PANEL( new CTFGenericConfirmDialog( "#TF_UpdateAvailable_Title", "#TF_UpdateAvailable_URL",
			"#TF_UpdateAvailable_Browser", "#GameUI_OK", &OnUpdateDialogClosed, nullptr ) );
		pDialog->AddStringToken( "url", wszURL );
		pDialog->Show();
		return;
	}
	else if ( !Q_stricmp( command, "opentf2options" ) )
	{
		TFOptions_Open( "advanced" );
		return;
	}
	else if ( !Q_stricmp( command, "OpenOptionsDialog" ) )
	{
		TFOptions_Open();
		return;
	}
	else if ( !Q_stricmp( command, "OpenServerBrowser" ) )
	{
		TFServerBrowser_Open();
		return;
	}
	else if ( !Q_stricmp( command, "OpenCreateMultiplayerGameDialog" ) )
	{
		TFCreateServer_Open();
		return;
	}
	else if ( !Q_stricmp( command, "mm_quit" ) )
	{
		ShowConfirmDialog( "#MMenu_PromptQuit_Title", "#MMenu_PromptQuit_Body", "#TF_Coach_Yes", "#TF_Coach_No", ConfirmQuit, this );
		return;
	}
	else if ( !Q_stricmp( command, "mm_disconnect" ) )
	{
		PromptOrFireCommand( "disconnect" );
		return;
	}
	else if ( !Q_stricmp( command, "noti_show" ) )
	{
		SetNotificationsPanelVisible( true );
	}
	else if ( !Q_stricmp( command, "noti_hide" ) )
	{
		SetNotificationsPanelVisible( false );
	}
	else if ( !Q_stricmp( command, "notifications_update" ) )
	{
		// force visible if
		if ( NotificationQueue_GetNumMainMenuNotifications() != 0 )
		{
			SetNotificationsButtonVisible( true );
		}
		else
		{
			UpdateNotifications();
		}
	}
	else if ( !Q_stricmp( command, "test_anim" ) )
	{
		InvalidateLayout( true, true );

		StartHighlightAnimation( MMHA_TUTORIAL );
		StartHighlightAnimation( MMHA_PRACTICE );
		StartHighlightAnimation( MMHA_NEWUSERFORUM );
		StartHighlightAnimation( MMHA_OPTIONS );
		StartHighlightAnimation( MMHA_STORE );
		StartHighlightAnimation( MMHA_LOADOUT );
	}
	else if ( !Q_stricmp( command, "offlinepractice" ) )
	{
		GetClientModeTFNormal()->GameUI()->SendMainMenuCommand( "engine training_showdlg" );
	}
	else if ( !Q_stricmp( command, "armory_open" ) )
	{
		GetClientModeTFNormal()->GameUI()->SendMainMenuCommand( "engine open_charinfo_armory" );
	}
	else if ( !Q_stricmp( command, "engine disconnect" ) && engine->IsInGame() && TFGameRules() && TFGameRules()->IsMannVsMachineMode() )
	{
		// If we're playing MvM, "New Game" should take us back to MvM matchmaking
		CTFDisconnectConfirmDialog *pDialog = BuildDisconnectConfirmDialog();
		if ( pDialog )
		{
			pDialog->Show();
		}
		return;
	}
	else if ( !Q_stricmp( command, "callvote" ) )
	{
		GetClientModeTFNormal()->GameUI()->SendMainMenuCommand( "engine callvote" );
		if ( GetClientModeTFNormal()->GameUI() )
		{
			GetClientModeTFNormal()->GameUI()->SendMainMenuCommand(  "ResumeGame" );
		}
		return;
	}
	else if ( !Q_stricmp( command, "showpromocodes" ) )
	{
		if ( steamapicontext && steamapicontext->SteamFriends() && steamapicontext->SteamUtils() )
		{
			CSteamID steamID = steamapicontext->SteamUser()->GetSteamID();
			switch ( GetUniverse() )
			{
			case k_EUniversePublic: steamapicontext->SteamFriends()->ActivateGameOverlayToWebPage( CFmtStr1024( "http://steamcommunity.com/profiles/%llu/promocodes/tf2", steamID.ConvertToUint64() ) ); break;
			case k_EUniverseBeta:	steamapicontext->SteamFriends()->ActivateGameOverlayToWebPage( CFmtStr1024( "http://beta.steamcommunity.com/profiles/%llu/promocodes/tf2", steamID.ConvertToUint64() ) ); break;
			case k_EUniverseDev:	steamapicontext->SteamFriends()->ActivateGameOverlayToWebPage( CFmtStr1024( "http://localhost/community/profiles/%llu/promocodes/tf2", steamID.ConvertToUint64() ) ); break;
			}
		}
	}
	else if ( !Q_stricmp( command, "exitreplayeditor" ) )
	{
 #if defined( REPLAY_ENABLED )
		CReplayPerformanceEditorPanel *pEditor = ReplayUI_GetPerformanceEditor();
		if ( !pEditor )
			return;

		pEditor->Exit_ShowDialogs();
#endif // REPLAY_ENABLED
	}
	else if ( FStrEq( "view_update_page", command ) )
	{
		StopUpdateGlow();

		if ( steamapicontext && steamapicontext->SteamFriends() && steamapicontext->SteamUtils() && steamapicontext->SteamUtils()->IsOverlayEnabled() )
		{
			CSteamID steamID = steamapicontext->SteamUser()->GetSteamID();
			switch ( GetUniverse() )
			{
			case k_EUniversePublic: steamapicontext->SteamFriends()->ActivateGameOverlayToWebPage( "http://www.teamfortress.com/meetyourmatch" ); break;
			case k_EUniverseBeta:	// Fall through
			case k_EUniverseDev:	steamapicontext->SteamFriends()->ActivateGameOverlayToWebPage( "http://csham.valvesoftware.com/tf.com/meetyourmatch" ); break;
			}
		}
		else
		{
			ShowMessageBox( "", "#MMenu_OverlayRequired" );
		}
		return;
	}
	else if ( FStrEq( "view_update_comic", command ) )
	{
		if ( steamapicontext && steamapicontext->SteamFriends() && steamapicontext->SteamUtils() && steamapicontext->SteamUtils()->IsOverlayEnabled() )
		{
			CSteamID steamID = steamapicontext->SteamUser()->GetSteamID();
			switch ( GetUniverse() )
			{
			case k_EUniversePublic: steamapicontext->SteamFriends()->ActivateGameOverlayToWebPage( "http://www.teamfortress.com/gargoyles_and_gravel" ); break;
			case k_EUniverseBeta:	// Fall through
			case k_EUniverseDev:	steamapicontext->SteamFriends()->ActivateGameOverlayToWebPage( "http://www.teamfortress.com/gargoyles_and_gravel" ); break;
			}
		}
		else
		{
			ShowMessageBox( "", "#MMenu_OverlayRequired" );
		}
		return;
	}
	else if ( FStrEq( "OpenMutePlayerDialog", command ) )
	{
		if ( !m_hMutePlayerDialog.Get() )
		{
			VPANEL hPanel = enginevgui->GetPanel( PANEL_GAMEUIDLL );
			vgui::Panel* pPanel = vgui::ipanel()->GetPanel( hPanel, "BaseUI" );

			m_hMutePlayerDialog = vgui::SETUP_PANEL( new CMutePlayerDialog( pPanel ) );
			int x, y, ww, wt, wide, tall;
			vgui::surface()->GetWorkspaceBounds( x, y, ww, wt );
			m_hMutePlayerDialog->GetSize( wide, tall );

			// Center it, keeping requested size
			m_hMutePlayerDialog->SetPos( x + ( ( ww - wide ) / 2 ), y + ( ( wt - tall ) / 2 ) );
		}
		m_hMutePlayerDialog->Activate();
	}
	else
	{
		// Pass it on to GameUI main menu
		if ( GetClientModeTFNormal()->GameUI() )
		{
			GetClientModeTFNormal()->GameUI()->SendMainMenuCommand( command );
			return;
		}
	}

	BaseClass::OnCommand( command );
}

void CHudMainMenuOverride::OnKeyCodePressed( KeyCode code )
{
	if ( code == KEY_XBUTTON_B && engine->IsInGame() )
	{
		OnCommand( "ResumeGame" );
	}
	else
	{
		BaseClass::OnKeyCodePressed(code);
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CHudMainMenuOverride::CheckTrainingStatus( void )
{
	bool bShowForum = tf_training_has_prompted_for_forums.GetInt() <= 0;
	bool bShowOptions = tf_training_has_prompted_for_options.GetInt() <= 0;
	m_bWasInTraining = false;

	bool bShowLoadout = false;
	if ( tf_training_has_prompted_for_loadout.GetInt() <= 0 )
	{
		// See if we have any items in our inventory.
		int iNumItems = TFInventoryManager()->GetLocalTFInventory()->GetItemCount();
		if ( iNumItems > 0 )
		{
			bShowLoadout = true;
		}
	}

	if ( bShowLoadout )
	{
		tf_training_has_prompted_for_loadout.SetValue( 1 );
		StartHighlightAnimation( MMHA_LOADOUT );
	}
	else if ( bShowForum )
	{
		tf_training_has_prompted_for_forums.SetValue( 1 );
		StartHighlightAnimation( MMHA_NEWUSERFORUM );
	}
	else if ( bShowOptions )
	{
		tf_training_has_prompted_for_options.SetValue( 1 );
		StartHighlightAnimation( MMHA_OPTIONS );
	}
}

#define REMAP_COMMAND( oldCommand, newCommand ) \
	const char *pszKey##oldCommand = engine->Key_LookupBindingExact(#oldCommand); \
	const char *pszNewKey##oldCommand = engine->Key_LookupBindingExact(#newCommand); \
	if ( pszKey##oldCommand && !pszNewKey##oldCommand ) \
	{ \
		Msg( "Rebinding key %s to new command " #newCommand ".\n", pszKey##oldCommand ); \
		engine->ClientCmd_Unrestricted( VarArgs( "bind \"%s\" \"" #newCommand "\"\n", pszKey##oldCommand ) ); \
	}

//-----------------------------------------------------------------------------
// Purpose: Rebinds any binds for old commands to their new commands.
//-----------------------------------------------------------------------------
void CHudMainMenuOverride::PerformKeyRebindings( void )
{
	REMAP_COMMAND( inspect, +inspect );
	REMAP_COMMAND( taunt, +taunt );
	REMAP_COMMAND( use_action_slot_item, +use_action_slot_item );
	REMAP_COMMAND( use_action_slot_item_server, +use_action_slot_item_server );
}



//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CMainMenuToolTip::PerformLayout()
{
	if ( !ShouldLayout() )
		return;

	_isDirty = false;

	// Resize our text labels to fit.
	int iW = 0;
	int iH = 0;
	for (int i = 0; i < m_pEmbeddedPanel->GetChildCount(); i++)
	{
		auto *pLabel = dynamic_cast<vgui::Label*>( m_pEmbeddedPanel->GetChild(i) );
		if ( !pLabel )
			continue;

		// Only checking to see if we have any text
		char szTmp[2];
		pLabel->GetText( szTmp, sizeof(szTmp) );
		if ( !szTmp[0] )
			continue;

		pLabel->InvalidateLayout(true);

		int iX, iY;
		pLabel->GetPos( iX, iY );
		iW = MAX( iW, ( pLabel->GetWide() + (iX * 2) ) );

		if ( iH == 0 )
		{
			iH += MAX( iH, pLabel->GetTall() + (iY * 2) );
		}
		else
		{
			iH += MAX( iH, pLabel->GetTall() );
		}
	}
	m_pEmbeddedPanel->SetSize( iW, iH );

	m_pEmbeddedPanel->SetVisible(true);

	PositionWindow( m_pEmbeddedPanel );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CMainMenuToolTip::HideTooltip()
{
	if ( m_pEmbeddedPanel )
	{
		m_pEmbeddedPanel->SetVisible(false);
	}

	BaseTooltip::HideTooltip();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CMainMenuToolTip::SetText(const char *pszText)
{
	if ( m_pEmbeddedPanel )
	{
		_isDirty = true;

		if ( pszText && pszText[0] == '#' )
		{
			m_pEmbeddedPanel->SetDialogVariable( "tiptext", g_pVGuiLocalize->Find( pszText ) );
		}
		else
		{
			m_pEmbeddedPanel->SetDialogVariable( "tiptext", pszText );
		}
		m_pEmbeddedPanel->SetDialogVariable( "tipsubtext", "" );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Reload the .res file
//-----------------------------------------------------------------------------
