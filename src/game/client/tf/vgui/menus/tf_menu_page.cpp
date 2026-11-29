// Purpose: Base class for full-screen, TF-styled menu pages

#include "cbase.h"
#include "tf_menu_page.h"
#include "ienginevgui.h"
#include "econ_controls.h"
#include <vgui/IVGui.h>
#include <vgui/IPanel.h>
#include <vgui_controls/PropertySheet.h>
#include "inputsystem/iinputsystem.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CTFMenuPage::CTFMenuPage( const char *pszName ) : BaseClass( nullptr, pszName )
{
	// Parented to the GameUI panel, so the page sits above the main menu and the
	// pause menu alike
	SetParent( enginevgui->GetPanel( PANEL_GAMEUIDLL ) );

	// The GameUI panel must not delete us out from under our static handles
	SetAutoDelete( false );
	SetDeleteSelfOnClose( false );

	SetMoveable( false );
	SetSizeable( false );
	// The title bar shows the page title. A layout can hide it with
	// "settitlebarvisible" "0", but nothing can show it again once hidden.
	SetMenuButtonVisible( false );
	SetCloseButtonVisible( false );
	SetMinimizeButtonVisible( false );
	SetMaximizeButtonVisible( false );

	HScheme scheme = vgui::scheme()->LoadSchemeFromFileEx( enginevgui->GetPanel( PANEL_CLIENTDLL ), "resource/ClientScheme.res", "ClientScheme" );
	SetScheme( scheme );
	SetProportional( true );

	m_pMenuApplyButton = nullptr;
	m_bLayoutLoaded = false;

	ListenForGameEvent( "gameui_hidden" );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFMenuPage::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	LoadControlSettings( GetResFile() );

	// The PropertyDialog's own buttons are plain VGUI buttons. The layout
	// provides TF-styled replacements under different names.
	SetOKButtonVisible( false );
	SetCancelButtonVisible( false );
	SetApplyButtonVisible( false );

	m_pMenuApplyButton = dynamic_cast< CExButton * >( FindChildByName( "MenuApplyButton" ) );
	SetMenuApplyEnabled( false );
}

//-----------------------------------------------------------------------------
// Purpose: Fill the whole GameUI panel
//-----------------------------------------------------------------------------
void CTFMenuPage::PerformLayout()
{
	if ( GetVParent() )
	{
		int w, h;
		ipanel()->GetSize( GetVParent(), w, h );
		SetBounds( 0, 0, w, h );
	}

	BaseClass::PerformLayout();

	// A scheme change (e.g. a new resolution) reloads every tab's layout,
	// which shows them all
	ShowOnlyActiveTab();
}

//-----------------------------------------------------------------------------
// Purpose: Hides every tab but the active one
//-----------------------------------------------------------------------------
void CTFMenuPage::ShowOnlyActiveTab()
{
	PropertySheet *pSheet = GetPropertySheet();
	Panel *pActive = pSheet->GetActivePage();
	for ( int i = 0; i < pSheet->GetNumPages(); i++ )
	{
		Panel *pPage = pSheet->GetPage( i );
		if ( pPage )
		{
			pPage->SetVisible( pPage == pActive );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFMenuPage::ShowPage()
{
	// Every tab must have loaded its layout before its values are re-read.
	// Only force that once: re-applying a tab's layout makes it visible again.
	if ( !m_bLayoutLoaded )
	{
		InvalidateLayout( true, true );
		m_bLayoutLoaded = true;
	}
	ShowOnlyActiveTab();

	ResetAllData();
	SetMenuApplyEnabled( false );

	SetVisible( true );
	Activate();
	MoveToFront();
	SetKeyBoardInputEnabled( true );
	SetMouseInputEnabled( true );

	// VGUI doesn't tell the starting active page that it's active
	Panel *pActive = GetActivePage();
	if ( pActive )
	{
		ivgui()->PostMessage( pActive->GetVPanel(), new KeyValues( "PageShow" ), GetPropertySheet()->GetVPanel() );
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFMenuPage::ShowPageAtTab( Panel *pTab )
{
	if ( pTab && GetActivePage() != pTab )
	{
		GetPropertySheet()->SetActivePage( pTab );
	}

	ShowPage();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFMenuPage::OnCommand( const char *pszCommand )
{
	if ( !V_stricmp( pszCommand, "back" ) )
	{
		BaseClass::OnCommand( "Cancel" );
		return;
	}

	if ( !V_stricmp( pszCommand, "Apply" ) )
	{
		BaseClass::OnCommand( pszCommand );
		SetMenuApplyEnabled( false );
		return;
	}

	BaseClass::OnCommand( pszCommand );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFMenuPage::OnKeyCodeTyped( KeyCode code )
{
	if ( code == KEY_ESCAPE )
	{
		OnCommand( "back" );
		return;
	}

	BaseClass::OnKeyCodeTyped( code );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFMenuPage::OnKeyCodePressed( KeyCode code )
{
	ButtonCode_t nButtonCode = GetBaseButtonCode( code );
	if ( nButtonCode == KEY_XBUTTON_B || nButtonCode == STEAMCONTROLLER_B )
	{
		OnCommand( "back" );
		return;
	}

	BaseClass::OnKeyCodePressed( code );
}

//-----------------------------------------------------------------------------
// Purpose: Pages persist; closing only hides them
//-----------------------------------------------------------------------------
void CTFMenuPage::OnClose()
{
	// Let the visible tab stop anything it runs while shown (e.g. a mic test)
	Panel *pActive = GetActivePage();
	if ( pActive )
	{
		ivgui()->PostMessage( pActive->GetVPanel(), new KeyValues( "PageHide" ), GetPropertySheet()->GetVPanel() );
	}

	BaseClass::OnClose();
	SetVisible( false );
	OnPageClosed();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFMenuPage::FireGameEvent( IGameEvent *pEvent )
{
	if ( !V_strcmp( pEvent->GetName(), "gameui_hidden" ) && IsVisible() )
	{
		// The game UI went away under us (e.g. Esc while in game). Treat it
		// as backing out.
		OnCancel();
		Close();
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFMenuPage::OnCancel()
{
	BaseClass::OnCancel();

	PropertySheet *pSheet = GetPropertySheet();
	for ( int i = 0; i < pSheet->GetNumPages(); i++ )
	{
		Panel *pPage = pSheet->GetPage( i );
		if ( pPage )
		{
			ivgui()->PostMessage( pPage->GetVPanel(), new KeyValues( "PageCancel" ), GetVPanel() );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: A tab reports a pending change
//-----------------------------------------------------------------------------
void CTFMenuPage::OnApplyButtonEnable()
{
	SetMenuApplyEnabled( true );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFMenuPage::SetMenuApplyEnabled( bool bEnabled )
{
	if ( m_pMenuApplyButton )
	{
		m_pMenuApplyButton->SetEnabled( bEnabled );
	}
}
