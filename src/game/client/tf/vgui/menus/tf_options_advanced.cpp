// Purpose: "Advanced" tab of the options page

#include "cbase.h"
#include "tf_options_advanced.h"
#include "tf_cvar_controls.h"
#include "tf_controls.h"
#include "filesystem.h"
#include <vgui/IScheme.h>
#include <vgui_controls/PanelListPanel.h>
#include <vgui_controls/CheckButton.h>
#include <vgui_controls/ComboBox.h>
#include <vgui_controls/TextEntry.h>
#include "GameUI/cvarslider.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

#define OPTIONS_DIR "cfg"
#define DEFAULT_OPTIONS_FILE OPTIONS_DIR "/user_default.scr"
#define OPTIONS_FILE OPTIONS_DIR "/user.scr"

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CTFOptionsSubAdvanced::CTFOptionsSubAdvanced( Panel *pParent ) : BaseClass( pParent, "OptionsSubAdvanced" )
{
	SetProportional( true );

	m_pListPanel = new PanelListPanel( this, "PanelListPanel" );
	m_pList = NULL;
	m_bCreatingControls = false;

	m_pToolTip = new CTFTextToolTip( this );
	m_pToolTipEmbeddedPanel = new EditablePanel( this, "TooltipPanel" );
	m_pToolTipEmbeddedPanel->SetKeyBoardInputEnabled( false );
	m_pToolTipEmbeddedPanel->SetMouseInputEnabled( false );
	m_pToolTip->SetEmbeddedPanel( m_pToolTipEmbeddedPanel );
	m_pToolTip->SetTooltipDelay( 0 );

	m_pDescription = new CInfoDescription();
	m_pDescription->InitFromFile( DEFAULT_OPTIONS_FILE );
	m_pDescription->InitFromFile( OPTIONS_FILE, false );
	m_pDescription->TransferCurrentValues( NULL );
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CTFOptionsSubAdvanced::~CTFOptionsSubAdvanced()
{
	DestroyControls();
	delete m_pDescription;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFOptionsSubAdvanced::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	LoadControlSettings( "resource/ui/menus/OptionsSubAdvanced.res" );
	m_pListPanel->SetFirstColumnWidth( 0 );

	CreateControls();
}

//-----------------------------------------------------------------------------
// Purpose: Re-read every value from the current cvars
//-----------------------------------------------------------------------------
void CTFOptionsSubAdvanced::OnResetData()
{
	if ( !m_pDescription )
		return;

	m_pDescription->TransferCurrentValues( NULL );
	CreateControls();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFOptionsSubAdvanced::OnApplyChanges()
{
	SaveValues();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFOptionsSubAdvanced::OnControlModified()
{
	if ( !m_bCreatingControls )
	{
		PostActionSignal( new KeyValues( "ApplyButtonEnable" ) );
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFOptionsSubAdvanced::OnCommand( const char *pszCommand )
{
	if ( !V_stricmp( pszCommand, "open_chat_filter_settings" ) )
	{
		if ( steamapicontext && steamapicontext->SteamFriends() )
		{
			switch ( GetUniverse() )
			{
			case k_EUniversePublic:
				steamapicontext->SteamFriends()->ActivateGameOverlayToWebPage( "https://store.steampowered.com/account/preferences#CommunityContentPreferences" );
				break;
			case k_EUniverseBeta:
				steamapicontext->SteamFriends()->ActivateGameOverlayToWebPage( "https://store.beta.steampowered.com/account/preferences#CommunityContentPreferences" );
				break;
			case k_EUniverseDev:
				steamapicontext->SteamFriends()->ActivateGameOverlayToWebPage( "https://localhost/store/account/preferences#CommunityContentPreferences" );
				break;
			default:
				break;
			}
		}
		return;
	}

	BaseClass::OnCommand( pszCommand );
}

//-----------------------------------------------------------------------------
// Purpose: Copy the values in the controls into the script objects
//-----------------------------------------------------------------------------
void CTFOptionsSubAdvanced::GatherCurrentValues()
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
void CTFOptionsSubAdvanced::CreateControls()
{
	DestroyControls();

	m_bCreatingControls = true;

	// Build out the clan dropdown
	CScriptObject *pClanObj = m_pDescription->FindObject( "cl_clanid" );
	ISteamFriends *pFriends = steamapicontext ? steamapicontext->SteamFriends() : NULL;
	if ( pFriends && pClanObj )
	{
		pClanObj->RemoveAndDeleteAllItems();
		int iGroupCount = pFriends->GetClanCount();
		pClanObj->AddItem( new CScriptListItem( "#Cstrike_ClanTag_None", "0" ) );
		for ( int k = 0; k < iGroupCount; ++k )
		{
			CSteamID clanID = pFriends->GetClanByIndex( k );
			const char *pName = pFriends->GetClanName( clanID );
			const char *pTag = pFriends->GetClanTag( clanID );

			char id[12];
			V_snprintf( id, sizeof( id ), "%d", clanID.GetAccountID() );
			pClanObj->AddItem( new CScriptListItem( CFmtStr( "%s (%s)", pTag, pName ), id ) );
		}
	}

	IScheme *pScheme = scheme()->GetIScheme( GetScheme() );
	HFont hTextFont = pScheme->GetFont( "HudFontSmallestBold", true );
	Color tanDark = pScheme->GetColor( "TanDark", Color( 255, 0, 0, 255 ) );

	mpcontrol_t *pTail = NULL;

	for ( CScriptObject *pObj = m_pDescription->pObjList; pObj; pObj = pObj->pNext )
	{
		if ( pObj->type == O_OBSOLETE )
			continue;

		mpcontrol_t *pCtrl = new mpcontrol_t( m_pListPanel, "mpcontrol_t" );
		pCtrl->type = pObj->type;

		// Force it to invalidate scheme now, so we can change color afterwards and have it persist
		pCtrl->InvalidateLayout( true, true );

		switch ( pCtrl->type )
		{
		case O_BOOL:
			{
				CheckButton *pBox = new CheckButton( pCtrl, "DescCheckButton", pObj->prompt );
				pBox->SetSelected( pObj->fdefValue != 0.0f );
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
				TextEntry *pEdit = new TextEntry( pCtrl, "DescTextEntry" );
				pEdit->InsertString( pObj->defValue );
				pEdit->SetFont( hTextFont );
				pEdit->InvalidateLayout( true, true );
				pEdit->SetBgColor( Color( 0, 0, 0, 255 ) );
				pCtrl->pControl = pEdit;
				break;
			}
		case O_LIST:
			{
				ComboBox *pCombo = new ComboBox( pCtrl, "DescComboBox", 5, false );

				// track which row matches the current value
				int iRow = -1;
				int iCount = 0;
				for ( CScriptListItem *pListItem = pObj->pListItems; pListItem; pListItem = pListItem->pNext, ++iCount )
				{
					if ( iRow == -1 && !V_stricmp( pListItem->szValue, pObj->curValue ) )
						iRow = iCount;

					pCombo->AddItem( pListItem->szItemText, NULL );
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

		m_pListPanel->AddItem( NULL, pCtrl );

		// Link it in
		pCtrl->next = NULL;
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
void CTFOptionsSubAdvanced::DestroyControls()
{
	// The list panel owns the mpcontrol_t panels themselves
	m_pListPanel->DeleteAllItems();
	m_pList = NULL;
}

//-----------------------------------------------------------------------------
// Purpose: Write the values to the cvars and to cfg/user.scr
//-----------------------------------------------------------------------------
void CTFOptionsSubAdvanced::SaveValues()
{
	GatherCurrentValues();

	if ( !m_pDescription )
		return;

	// Add settings to config.cfg
	m_pDescription->WriteToConfig();

	g_pFullFileSystem->CreateDirHierarchy( OPTIONS_DIR );
	FileHandle_t fp = g_pFullFileSystem->Open( OPTIONS_FILE, "wb" );
	if ( fp )
	{
		m_pDescription->WriteToScriptFile( fp );
		g_pFullFileSystem->Close( fp );
	}
}
