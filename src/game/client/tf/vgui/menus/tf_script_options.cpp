// Purpose: A tab listing the options of a scripted description (.scr file)

#include "cbase.h"
#include "tf_script_options.h"
#include "tf_cvar_controls.h"
#include "tf_controls.h"
#include "tf_menu_page.h"
#include <vgui/IScheme.h>
#include <vgui_controls/PanelListPanel.h>
#include <vgui_controls/CheckButton.h>
#include <vgui_controls/ComboBox.h>
#include <vgui_controls/TextEntry.h>
#include "GameUI/cvarslider.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CTFScriptOptionsTab::CTFScriptOptionsTab( Panel *pParent, const char *pszName, const char *pszResFile ) : BaseClass( pParent, pszName )
{
	SetProportional( true );

	m_strResFile = pszResFile;
	m_pDescription = nullptr;

	m_pListPanel = new PanelListPanel( this, "PanelListPanel" );
	m_pList = nullptr;
	m_bCreatingControls = false;

	m_pToolTip = new CTFTextToolTip( this );
	m_pToolTipEmbeddedPanel = new EditablePanel( this, "TooltipPanel" );
	m_pToolTipEmbeddedPanel->SetKeyBoardInputEnabled( false );
	m_pToolTipEmbeddedPanel->SetMouseInputEnabled( false );
	m_pToolTip->SetEmbeddedPanel( m_pToolTipEmbeddedPanel );
	m_pToolTip->SetTooltipDelay( 0 );
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CTFScriptOptionsTab::~CTFScriptOptionsTab()
{
	DestroyControls();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFScriptOptionsTab::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	LoadControlSettings( m_strResFile.Get() );
	m_pListPanel->SetFirstColumnWidth( 0 );

	CreateControls();
}

//-----------------------------------------------------------------------------
// Purpose: Keep the list, and its scrollbar, above the page's footer. Where
//			the tab sits in the page depends on the frame's insets, which
//			aren't proportional, so the .res can't size it exactly.
//-----------------------------------------------------------------------------
void CTFScriptOptionsTab::PerformLayout()
{
	BaseClass::PerformLayout();

	CTFMenuPage *pPage = nullptr;
	for ( Panel *pParent = GetParent(); pParent && !pPage; pParent = pParent->GetParent() )
	{
		pPage = dynamic_cast< CTFMenuPage * >( pParent );
	}

	Panel *pFooter = pPage ? pPage->FindChildByName( "FooterLine" ) : nullptr;
	if ( !pFooter )
		return;

	// The list's top edge in the page's coordinates
	int nListY = m_pListPanel->GetYPos();
	for ( Panel *pPanel = this; pPanel && pPanel != pPage; pPanel = pPanel->GetParent() )
	{
		nListY += pPanel->GetYPos();
	}

	int nMaxTall = Max( pFooter->GetYPos() - m_iFooterGap - nListY, 0 );
	if ( m_pListPanel->GetTall() > nMaxTall )
	{
		m_pListPanel->SetTall( nMaxTall );
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFScriptOptionsTab::OnControlModified()
{
	if ( !m_bCreatingControls )
	{
		PostActionSignal( new KeyValues( "ApplyButtonEnable" ) );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Copy the values in the controls into the script objects
//-----------------------------------------------------------------------------
void CTFScriptOptionsTab::GatherCurrentValues()
{
	if ( !m_pDescription )
		return;

	char szValue[256];

	for ( mpcontrol_t *pList = m_pList; pList; pList = pList->next )
	{
		CScriptObject *pObj = pList->pScrObj;

		if ( pObj->type == O_CATEGORY || pObj->type == O_BUTTON )
			continue;

		if ( !pList->pControl )
		{
			pObj->SetCurValue( pObj->defValue );
			continue;
		}

		szValue[0] = '\0';

		switch ( pObj->type )
		{
		case O_BOOL:
			V_strcpy_safe( szValue, static_cast< CheckButton * >( pList->pControl )->IsSelected() ? "1" : "0" );
			break;
		case O_NUMBER:
		case O_STRING:
			static_cast< TextEntry * >( pList->pControl )->GetText( szValue, sizeof( szValue ) );
			break;
		case O_LIST:
			{
				int nActiveItem = static_cast< ComboBox * >( pList->pControl )->GetActiveItem();

				CScriptListItem *pItem = pObj->pListItems;
				while ( pItem && nActiveItem-- )
				{
					pItem = pItem->pNext;
				}

				V_strcpy_safe( szValue, pItem ? pItem->szValue : pObj->defValue );
				break;
			}
		case O_SLIDER:
			V_snprintf( szValue, sizeof( szValue ), "%.2f", static_cast< CCvarSlider * >( pList->pControl )->GetSliderValue() );
			break;
		default:
			break;
		}

		// Remove double quotes and % characters
		UTIL_StripInvalidCharacters( szValue, sizeof( szValue ) );

		pObj->SetCurValue( szValue );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Build a control for each entry in the description
//-----------------------------------------------------------------------------
void CTFScriptOptionsTab::CreateControls()
{
	DestroyControls();

	if ( !m_pDescription )
		return;

	m_bCreatingControls = true;

	OnCreatingControls();

	IScheme *pScheme = scheme()->GetIScheme( GetScheme() );
	HFont hTextFont = pScheme->GetFont( "HudFontSmallestBold", true );
	Color tanDark = pScheme->GetColor( "TanDark", Color( 255, 0, 0, 255 ) );

	mpcontrol_t *pTail = nullptr;

	for ( CScriptObject *pObj = m_pDescription->pObjList; pObj; pObj = pObj->pNext )
	{
		if ( pObj->type == O_OBSOLETE || !ShouldShowObject( pObj ) )
			continue;

		auto *pCtrl = new mpcontrol_t( m_pListPanel, "mpcontrol_t" );
		pCtrl->type = pObj->type;

		// Force it to invalidate scheme now, so we can change color afterwards and have it persist
		pCtrl->InvalidateLayout( true, true );

		switch ( pCtrl->type )
		{
		case O_BOOL:
			{
				auto *pBox = new CheckButton( pCtrl, "DescCheckButton", pObj->prompt );
				pBox->SetSelected( pObj->fcurValue != 0.0f );
				pBox->InvalidateLayout( true, true );
				TFOptions_StyleCheckButton( pBox, pScheme );
				pBox->SetFgColor( tanDark );
				pBox->SetDefaultColor( tanDark, pBox->GetBgColor() );
				pBox->SetArmedColor( tanDark, pBox->GetBgColor() );
				pBox->SetDepressedColor( tanDark, pBox->GetBgColor() );
				pBox->SetSelectedColor( tanDark, pBox->GetBgColor() );
				pBox->SetHighlightColor( tanDark );
				pCtrl->pControl = pBox;
				break;
			}
		case O_STRING:
		case O_NUMBER:
			{
				auto *pEdit = new TextEntry( pCtrl, "DescTextEntry" );
				pEdit->InsertString( pObj->curValue );
				pEdit->SetFont( hTextFont );
				pEdit->InvalidateLayout( true, true );
				pEdit->SetBgColor( Color( 0, 0, 0, 255 ) );
				pCtrl->pControl = pEdit;
				break;
			}
		case O_LIST:
			{
				auto *pCombo = new ComboBox( pCtrl, "DescComboBox", 5, false );

				// track which row matches the current value
				int iRow = -1;
				int iCount = 0;
				for ( CScriptListItem *pListItem = pObj->pListItems; pListItem; pListItem = pListItem->pNext, ++iCount )
				{
					if ( iRow == -1 && !V_stricmp( pListItem->szValue, pObj->curValue ) )
						iRow = iCount;

					pCombo->AddItem( pListItem->szItemText, nullptr );
				}

				// Silent, so filling the list doesn't count as an edit
				pCombo->SilentActivateItemByRow( iRow );
				pCombo->SetFont( hTextFont );
				pCtrl->pControl = pCombo;
				break;
			}
		case O_SLIDER:
			pCtrl->pControl = new CCvarSlider( pCtrl, "DescSlider", "Test", pObj->fMin, pObj->fMax, pObj->cvarname, false );
			break;
		case O_BUTTON:
			{
				Button *pButton = new CExButton( pCtrl, "DescButton", pObj->prompt, this, pObj->defValue );
				pButton->SetFont( hTextFont );
				pCtrl->pControl = pButton;
				break;
			}
		case O_CATEGORY:
			pCtrl->SetBorder( pScheme->GetBorder( "OptionsCategoryBorder" ) );
			break;
		default:
			break;
		}

		// Report edits to this tab so the page can enable Apply
		if ( pCtrl->pControl && pCtrl->type != O_BUTTON )
		{
			pCtrl->pControl->AddActionSignalTarget( this );
		}

		if ( pCtrl->type != O_BOOL && pCtrl->type != O_BUTTON )
		{
			pCtrl->pPrompt = new Label( pCtrl, "DescLabel", "" );
			pCtrl->pPrompt->SetContentAlignment( Label::a_west );
			pCtrl->pPrompt->SetTextInset( 5, 0 );
			pCtrl->pPrompt->SetText( pObj->prompt );
			pCtrl->pPrompt->SetFont( hTextFont );
			pCtrl->pPrompt->InvalidateLayout( true, true );

			if ( pCtrl->type == O_CATEGORY )
			{
				pCtrl->pPrompt->SetFont( pScheme->GetFont( "HudFontSmallBold", true ) );
				pCtrl->pPrompt->SetFgColor( pScheme->GetColor( "TanLight", Color( 255, 0, 0, 255 ) ) );
			}
			else
			{
				pCtrl->pPrompt->SetFgColor( tanDark );
			}
		}

		pCtrl->pScrObj = pObj;

		if ( pCtrl->type == O_SLIDER )
		{
			pCtrl->SetSize( m_iSliderW, m_iSliderH );
		}
		else
		{
			pCtrl->SetSize( m_iControlW, m_iControlH );
		}

		// Hook up the tooltip, if the entry has one
		if ( pObj->tooltip && pObj->tooltip[0] )
		{
			if ( pCtrl->pPrompt )
			{
				pCtrl->pPrompt->SetTooltip( m_pToolTip, pObj->tooltip );
			}
			else
			{
				pCtrl->SetTooltip( m_pToolTip, pObj->tooltip );
				if ( pCtrl->pControl )
				{
					pCtrl->pControl->SetTooltip( m_pToolTip, pObj->tooltip );
				}
			}
		}

		m_pListPanel->AddItem( nullptr, pCtrl );

		// Link it in
		pCtrl->next = nullptr;
		if ( pTail )
		{
			pTail->next = pCtrl;
		}
		else
		{
			m_pList = pCtrl;
		}
		pTail = pCtrl;
	}

	m_bCreatingControls = false;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFScriptOptionsTab::DestroyControls()
{
	// The list panel owns the mpcontrol_t panels themselves
	m_pListPanel->DeleteAllItems();
	m_pList = nullptr;
}
