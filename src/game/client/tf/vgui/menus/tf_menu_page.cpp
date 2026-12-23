// Purpose: Base class for full-screen, TF-styled menu pages

#include "cbase.h"
#include "tf_menu_page.h"
#include "ienginevgui.h"
#include "econ_controls.h"
#include <vgui/IVGui.h>
#include <vgui/IInput.h>
#include <vgui/IPanel.h>
#include <vgui/ISurface.h>
#include <vgui_controls/Button.h>
#include <vgui_controls/ComboBox.h>
#include <vgui_controls/ListPanel.h>
#include <vgui_controls/Menu.h>
#include <vgui_controls/PanelListPanel.h>
#include <vgui_controls/PropertySheet.h>
#include <vgui_controls/ScrollBar.h>
#include <vgui_controls/SectionedListPanel.h>
#include <vgui_controls/Slider.h>
#include <vgui_controls/TextEntry.h>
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
	m_nCursorX = 0;
	m_nCursorY = 0;

	SetPostChildPaintEnabled( true );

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

	m_hOutlinedControl = nullptr;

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
	if ( HandleControllerButton( code ) )
		return;

	BaseClass::OnKeyCodePressed( code );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFMenuTab::OnKeyCodePressed( KeyCode code )
{
	// Our parent is the page's tab sheet
	for ( Panel *pParent = GetParent(); pParent; pParent = pParent->GetParent() )
	{
		if ( auto *pPage = dynamic_cast< CTFMenuPage * >( pParent ) )
		{
			if ( pPage->HandleControllerButton( code ) )
				return;
			break;
		}
	}

	BaseClass::OnKeyCodePressed( code );
}

//-----------------------------------------------------------------------------
// Purpose: Finds the closest ancestor of a type, or the panel itself
//-----------------------------------------------------------------------------
template < typename T >
static T *FindAncestor( Panel *pPanel )
{
	for ( ; pPanel; pPanel = pPanel->GetParent() )
	{
		if ( auto *pFound = dynamic_cast< T * >( pPanel ) )
			return pFound;
	}
	return nullptr;
}

static void GetScreenBounds( Panel *pPanel, int &x0, int &y0, int &x1, int &y1 )
{
	x0 = y0 = 0;
	pPanel->LocalToScreen( x0, y0 );
	x1 = x0 + pPanel->GetWide();
	y1 = y0 + pPanel->GetTall();
}

//-----------------------------------------------------------------------------
// Purpose: Collects the usable controls under a panel
//-----------------------------------------------------------------------------
static void AddFocusableControls( Panel *pRoot, CUtlVector< Panel * > &vecControls )
{
	for ( int i = 0; i < pRoot->GetChildCount(); i++ )
	{
		Panel *pChild = pRoot->GetChild( i );
		if ( !pChild || !pChild->IsVisible() || pChild->IsMarkedForDeletion() )
			continue;

		if ( dynamic_cast< ScrollBar * >( pChild ) || dynamic_cast< Menu * >( pChild ) )
			continue;

		bool bFocusable = dynamic_cast< Button * >( pChild ) || dynamic_cast< TextEntry * >( pChild ) || dynamic_cast< Slider * >( pChild );
		bool bList = false;
		if ( auto *pList = dynamic_cast< ListPanel * >( pChild ) )
		{
			bList = true;
			bFocusable = pList->GetItemCount() > 0;
		}
		else if ( auto *pSectionedList = dynamic_cast< SectionedListPanel * >( pChild ) )
		{
			bList = true;
			bFocusable = pSectionedList->GetItemCount() > 0;
		}

		if ( bFocusable )
		{
			if ( pChild->IsEnabled() )
			{
				vecControls.AddToTail( pChild );
			}
		}
		else if ( !bList )
		{
			AddFocusableControls( pChild, vecControls );
		}
	}
}

void CTFMenuPage::GetFocusableControls( CUtlVector< Panel * > &vecControls )
{
	if ( Panel *pActive = GetActivePage() )
	{
		AddFocusableControls( pActive, vecControls );
	}

	// The page's own buttons, but not the tabs. Those have the shoulder buttons.
	for ( int i = 0; i < GetChildCount(); i++ )
	{
		Panel *pChild = GetChild( i );
		if ( dynamic_cast< Button * >( pChild ) && pChild->IsVisible() && pChild->IsEnabled() )
		{
			vecControls.AddToTail( pChild );
		}
	}
}

CTFMenuPage::EDirection CTFMenuPage::GetDirection( ButtonCode_t nButtonCode )
{
	switch ( nButtonCode )
	{
	case KEY_XBUTTON_UP:
	case KEY_XSTICK1_UP:
	case KEY_XSTICK2_UP:
	case STEAMCONTROLLER_DPAD_UP:
		return DIRECTION_UP;

	case KEY_XBUTTON_DOWN:
	case KEY_XSTICK1_DOWN:
	case KEY_XSTICK2_DOWN:
	case STEAMCONTROLLER_DPAD_DOWN:
		return DIRECTION_DOWN;

	case KEY_XBUTTON_LEFT:
	case KEY_XSTICK1_LEFT:
	case KEY_XSTICK2_LEFT:
	case STEAMCONTROLLER_DPAD_LEFT:
		return DIRECTION_LEFT;

	case KEY_XBUTTON_RIGHT:
	case KEY_XSTICK1_RIGHT:
	case KEY_XSTICK2_RIGHT:
	case STEAMCONTROLLER_DPAD_RIGHT:
		return DIRECTION_RIGHT;

	default:
		return DIRECTION_NONE;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Finds the control to move to from another one, or NULL
//-----------------------------------------------------------------------------
Panel *CTFMenuPage::FindNearestControl( Panel *pFrom, const CUtlVector< Panel * > &vecControls, EDirection eDirection )
{
	// How much more a sideways gap counts than distance in the direction
	constexpr int SIDEWAYS_WEIGHT = 3;

	int fx0, fy0, fx1, fy1;
	GetScreenBounds( pFrom, fx0, fy0, fx1, fy1 );

	const bool bVertical = eDirection == DIRECTION_UP || eDirection == DIRECTION_DOWN;
	auto *pFromRows = FindAncestor< PanelListPanel >( pFrom );

	Panel *pBest = nullptr;
	bool bBestSameRows = false;
	int nBestScore = 0;
	int nBestOffset = 0;

	FOR_EACH_VEC( vecControls, i )
	{
		Panel *pControl = vecControls[i];
		if ( pControl == pFrom )
			continue;

		int x0, y0, x1, y1;
		GetScreenBounds( pControl, x0, y0, x1, y1 );

		// Rows scrolled out of view can only be reached from their own list
		auto *pRows = FindAncestor< PanelListPanel >( pControl );
		const bool bSameRows = pRows && pRows == pFromRows;
		if ( pRows && !bSameRows )
		{
			int rx0, ry0, rx1, ry1;
			GetScreenBounds( pRows, rx0, ry0, rx1, ry1 );
			const int nMiddle = ( y0 + y1 ) / 2;
			if ( nMiddle < ry0 || nMiddle > ry1 )
				continue;
		}

		// Compare middles, since neighbours may overlap by a few pixels
		int nAhead, nDistance;
		switch ( eDirection )
		{
		case DIRECTION_UP:		nAhead = ( fy0 + fy1 ) - ( y0 + y1 );	nDistance = fy0 - y1;	break;
		case DIRECTION_DOWN:	nAhead = ( y0 + y1 ) - ( fy0 + fy1 );	nDistance = y0 - fy1;	break;
		case DIRECTION_LEFT:	nAhead = ( fx0 + fx1 ) - ( x0 + x1 );	nDistance = fx0 - x1;	break;
		default:				nAhead = ( x0 + x1 ) - ( fx0 + fx1 );	nDistance = x0 - fx1;	break;
		}

		// Controls beside this one, rather than ahead of it, don't count
		const int nOverlapLimit = ( bVertical ? MIN( fy1 - fy0, y1 - y0 ) : MIN( fx1 - fx0, x1 - x0 ) ) / 2;
		if ( nAhead <= 0 || nDistance < -nOverlapLimit )
			continue;

		const int nSideways = bVertical ? MAX( 0, MAX( x0 - fx1, fx0 - x1 ) ) : MAX( 0, MAX( y0 - fy1, fy0 - y1 ) );

		// Left and right stay on the same line. Up and down only move to
		// another column when nothing is ahead in this one.
		if ( !bVertical && nSideways > 0 )
			continue;

		int nScore = MAX( 0, nDistance );
		if ( nSideways > 0 )
		{
			nScore += nSideways * SIDEWAYS_WEIGHT + GetTall();
		}
		const int nOffset = bVertical ? abs( x0 - fx0 ) : abs( y0 - fy0 );

		// Go through all the rows of a list before leaving it
		const bool bPreferRows = bVertical && bSameRows;
		if ( pBest && bPreferRows != bBestSameRows )
		{
			if ( !bPreferRows )
				continue;
		}
		else if ( pBest && ( nScore > nBestScore || ( nScore == nBestScore && nOffset >= nBestOffset ) ) )
		{
			continue;
		}

		pBest = pControl;
		bBestSameRows = bPreferRows;
		nBestScore = nScore;
		nBestOffset = nOffset;
	}

	return pBest;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFMenuPage::FocusControl( Panel *pControl, Panel *pPrevious )
{
	if ( auto *pButton = dynamic_cast< Button * >( pPrevious ) )
	{
		pButton->NavigateFrom();
	}

	if ( auto *pButton = dynamic_cast< Button * >( pControl ) )
	{
		pButton->NavigateTo();
	}
	else
	{
		pControl->RequestFocus();
	}

	// Lists only move an existing selection
	if ( auto *pList = dynamic_cast< ListPanel * >( pControl ) )
	{
		if ( pList->GetSelectedItemsCount() == 0 )
		{
			pList->SetSingleSelectedItem( pList->GetItemIDFromRow( 0 ) );
		}
	}
	else if ( auto *pSectionedList = dynamic_cast< SectionedListPanel * >( pControl ) )
	{
		if ( pSectionedList->GetSelectedItem() < 0 )
		{
			pSectionedList->SetSelectedItem( pSectionedList->GetItemIDFromRow( 0 ) );
		}
	}

	if ( auto *pRows = FindAncestor< PanelListPanel >( pControl ) )
	{
		CUtlVector< int > *pSorted = pRows->GetSortedVector();
		FOR_EACH_VEC( *pSorted, i )
		{
			Panel *pRow = pRows->GetItemPanel( pSorted->Element( i ) );
			if ( pRow && ( pRow == pControl || pControl->HasParent( pRow->GetVPanel() ) ) )
			{
				pRows->ScrollToItem( i );
				break;
			}
		}
	}

	m_hOutlinedControl = pControl;
	input()->GetCursorPos( m_nCursorX, m_nCursorY );
	surface()->PlaySound( "UI/menu_focus.wav" );
	Repaint();
}

//-----------------------------------------------------------------------------
// Purpose: Focuses the top left control
//-----------------------------------------------------------------------------
void CTFMenuPage::FocusFirstControl()
{
	CUtlVector< Panel * > vecControls;
	GetFocusableControls( vecControls );

	Panel *pFirst = nullptr;
	int nFirstX = 0, nFirstY = 0;
	FOR_EACH_VEC( vecControls, i )
	{
		int x0, y0, x1, y1;
		GetScreenBounds( vecControls[i], x0, y0, x1, y1 );
		if ( !pFirst || y0 < nFirstY || ( y0 == nFirstY && x0 < nFirstX ) )
		{
			pFirst = vecControls[i];
			nFirstX = x0;
			nFirstY = y0;
		}
	}

	if ( pFirst )
	{
		FocusControl( pFirst );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Switches to a tab relative to the active one, wrapping around
//-----------------------------------------------------------------------------
void CTFMenuPage::ChangeTab( int nOffset )
{
	PropertySheet *pSheet = GetPropertySheet();
	const int nCount = pSheet->GetNumPages();
	if ( nCount < 2 )
		return;

	pSheet->SetActivePage( pSheet->GetPage( ( pSheet->GetActivePageNum() + nOffset + nCount ) % nCount ) );
	FocusFirstControl();
}

//-----------------------------------------------------------------------------
// Purpose: Controllers only send VGUI "pressed" events, while most controls
//          act on "typed" ones, so the page operates the controls itself
//-----------------------------------------------------------------------------
bool CTFMenuPage::HandleControllerButton( KeyCode code )
{
	const ButtonCode_t nButtonCode = GetBaseButtonCode( code );
	const EDirection eDirection = GetDirection( nButtonCode );
	const bool bAccept = nButtonCode == KEY_XBUTTON_A || nButtonCode == STEAMCONTROLLER_A;
	const bool bBack = nButtonCode == KEY_XBUTTON_B || nButtonCode == STEAMCONTROLLER_B;
	const bool bPreviousTab = nButtonCode == KEY_XBUTTON_LEFT_SHOULDER || nButtonCode == STEAMCONTROLLER_LEFT_BUMPER;
	const bool bNextTab = nButtonCode == KEY_XBUTTON_RIGHT_SHOULDER || nButtonCode == STEAMCONTROLLER_RIGHT_BUMPER;
	if ( eDirection == DIRECTION_NONE && !bAccept && !bBack && !bPreviousTab && !bNextTab )
		return false;

	Panel *pFocus = ipanel()->GetPanel( input()->GetFocus(), GetModuleName() );

	// An open drop-down or context menu takes every button
	if ( auto *pMenu = FindAncestor< Menu >( pFocus ) )
	{
		Panel *pOwner = pMenu->GetParent();
		static_cast< Panel * >( pMenu )->OnKeyCodeTyped( code );
		if ( !pMenu->IsVisible() && dynamic_cast< ComboBox * >( pOwner ) )
		{
			FocusControl( pOwner );
		}
		return true;
	}

	if ( bBack )
	{
		OnCommand( "back" );
		return true;
	}

	if ( bPreviousTab || bNextTab )
	{
		ChangeTab( bNextTab ? 1 : -1 );
		return true;
	}

	CUtlVector< Panel * > vecControls;
	GetFocusableControls( vecControls );

	Panel *pCurrent = nullptr;
	FOR_EACH_VEC( vecControls, i )
	{
		if ( pFocus && ( pFocus == vecControls[i] || pFocus->HasParent( vecControls[i]->GetVPanel() ) ) )
		{
			pCurrent = vecControls[i];
			break;
		}
	}

	if ( !pCurrent )
	{
		FocusFirstControl();
		return true;
	}

	if ( bAccept )
	{
		// Buttons and lists have handled this already
		if ( auto *pCombo = dynamic_cast< ComboBox * >( pCurrent ) )
		{
			pCombo->DoClick();
		}
		return true;
	}

	if ( eDirection == DIRECTION_LEFT || eDirection == DIRECTION_RIGHT )
	{
		if ( auto *pSlider = dynamic_cast< Slider * >( pCurrent ) )
		{
			constexpr int SLIDER_STEPS = 20;
			int nMin, nMax;
			pSlider->GetRange( nMin, nMax );
			const int nStep = MAX( 1, abs( nMax - nMin ) / SLIDER_STEPS );
			pSlider->SetValue( pSlider->GetValue() + ( eDirection == DIRECTION_RIGHT ? nStep : -nStep ) );
			// Cvar sliders take effect when a drag ends
			PostMessage( pSlider, new KeyValues( "SliderDragEnd" ) );
			return true;
		}
	}

	Panel *pNext = FindNearestControl( pCurrent, vecControls, eDirection );
	if ( !pNext && ( dynamic_cast< ListPanel * >( pCurrent ) || dynamic_cast< SectionedListPanel * >( pCurrent ) ) )
	{
		// Up and down go through a list's rows, so where nothing is beside it,
		// left and right leave it for what's above and below
		if ( eDirection == DIRECTION_LEFT )
		{
			pNext = FindNearestControl( pCurrent, vecControls, DIRECTION_UP );
		}
		else if ( eDirection == DIRECTION_RIGHT )
		{
			pNext = FindNearestControl( pCurrent, vecControls, DIRECTION_DOWN );
		}
	}

	if ( pNext )
	{
		FocusControl( pNext, pCurrent );
	}
	return true;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFMenuPage::OnThink()
{
	BaseClass::OnThink();

	if ( m_hOutlinedControl.Get() )
	{
		int x, y;
		input()->GetCursorPos( x, y );
		if ( x != m_nCursorX || y != m_nCursorY )
		{
			m_hOutlinedControl = nullptr;
			Repaint();
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Outlines the control a controller is on. Most controls look the
//          same with and without focus.
//-----------------------------------------------------------------------------
void CTFMenuPage::PostChildPaint()
{
	BaseClass::PostChildPaint();

	Panel *pControl = m_hOutlinedControl.Get();
	if ( !pControl || !pControl->IsVisible() || !pControl->HasFocus() )
		return;

	int x0, y0, x1, y1;
	GetScreenBounds( pControl, x0, y0, x1, y1 );
	ScreenToLocal( x0, y0 );
	ScreenToLocal( x1, y1 );

	surface()->DrawSetColor( GetSchemeColor( "TanLight", Color( 235, 226, 202, 255 ), scheme()->GetIScheme( GetScheme() ) ) );
	const int nThickness = MAX( 1, scheme()->GetProportionalScaledValueEx( GetScheme(), 1 ) );
	for ( int i = 1; i <= nThickness; i++ )
	{
		surface()->DrawOutlinedRect( x0 - i, y0 - i, x1 + i, y1 + i );
	}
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
