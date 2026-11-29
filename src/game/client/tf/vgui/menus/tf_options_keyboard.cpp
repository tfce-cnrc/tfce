// Purpose: Keyboard tab of the options page

#include "cbase.h"
#include "tf_options_keyboard.h"
#include "filesystem.h"
#include "inputsystem/iinputsystem.h"
#include <vgui/IVGui.h>
#include <vgui/IScheme.h>
#include <vgui_controls/SectionedListPanel.h>
#include <vgui_controls/Button.h>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

#define ACTIONS_FILE		"scripts/kb_act.lst"
#define DEFAULTS_FILE		"scripts/kb_def.lst"

//-----------------------------------------------------------------------------
// Purpose: Calls func( first, second ) for each pair of quoted tokens in a
//          kb_*.lst file
//-----------------------------------------------------------------------------
template < typename FUNC >
static void ForEachTokenPair( const char *pszFile, FUNC func )
{
	CUtlBuffer buf( 0, 0, CUtlBuffer::TEXT_BUFFER );
	if ( !g_pFullFileSystem->ReadFile( pszFile, "GAME", buf ) )
	{
		Warning( "Can't read %s\n", pszFile );
		return;
	}
	buf.PutChar( '\0' );

	char szFirst[ 256 ];
	char szSecond[ 256 ];
	const char *pData = static_cast< const char * >( buf.Base() );
	while ( pData )
	{
		pData = engine->ParseFile( pData, szFirst, sizeof( szFirst ) );
		if ( !pData || !szFirst[0] )
			break;

		pData = engine->ParseFile( pData, szSecond, sizeof( szSecond ) );
		if ( !pData )
			break;

		func( szFirst, szSecond );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CTFOptionsSubKeyboard::CTFOptionsSubKeyboard( Panel *pParent )
	: BaseClass( pParent, "OptionsSubKeyboard", "resource/ui/menus/OptionsSubKeyboard.res" )
{
	m_pKeyList = new SectionedListPanel( this, "KeyList" );
	m_pKeyList->AddActionSignalTarget( this );
	m_nCaptureAction = -1;
	m_bListBuilt = false;

	LoadActions();

	ivgui()->AddTickSignal( GetVPanel() );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFOptionsSubKeyboard::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	m_pKeyList->SetVerticalScrollbar( true );
	BuildList();
	UpdateButtons();
}

//-----------------------------------------------------------------------------
// Purpose: Reads the action list. A "blank" entry whose text isn't a line of
//          '=' starts a new section.
//-----------------------------------------------------------------------------
void CTFOptionsSubKeyboard::LoadActions()
{
	m_vecActions.Purge();
	m_vecSections.Purge();
	m_vecSections.AddToTail( CUtlString( "" ) );

	ForEachTokenPair( ACTIONS_FILE, [this]( const char *pszBinding, const char *pszDescription )
	{
		if ( !V_stricmp( pszBinding, "blank" ) )
		{
			if ( pszDescription[0] != '=' )
			{
				// A section with nothing in it yet is replaced, not left empty
				bool bLastEmpty = true;
				FOR_EACH_VEC( m_vecActions, i )
				{
					if ( m_vecActions[i].m_nSection == m_vecSections.Count() - 1 )
					{
						bLastEmpty = false;
						break;
					}
				}

				if ( bLastEmpty )
				{
					m_vecSections.Tail() = pszDescription;
				}
				else
				{
					m_vecSections.AddToTail( CUtlString( pszDescription ) );
				}
			}
			return;
		}

		SAction &action = m_vecActions[ m_vecActions.AddToTail() ];
		action.m_strBinding = pszBinding;
		action.m_strDescription = pszDescription;
		action.m_nSection = m_vecSections.Count() - 1;
		action.m_nItemID = -1;
	} );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFOptionsSubKeyboard::BuildList()
{
	IScheme *pScheme = scheme()->GetIScheme( GetScheme() );
	HFont hFont = pScheme->GetFont( "HudFontSmallestBold", true );
	HFont hHeaderFont = pScheme->GetFont( "HudFontSmallBold", true );

	m_pKeyList->RemoveAll();
	m_pKeyList->RemoveAllSections();

	int nListWide = m_pKeyList->GetWide() - scheme()->GetProportionalScaledValueEx( GetScheme(), 20 );
	int nActionWide = nListWide * 6 / 10;
	int nKeyWide = nListWide - nActionWide;

	FOR_EACH_VEC( m_vecSections, i )
	{
		m_pKeyList->AddSection( i, m_vecSections[i].Get() );
		m_pKeyList->SetSectionAlwaysVisible( i );
		m_pKeyList->SetFontSection( i, hHeaderFont );
		m_pKeyList->SetSectionFgColor( i, pScheme->GetColor( "TanLight", Color( 235, 226, 202, 255 ) ) );
		m_pKeyList->AddColumnToSection( i, "Action", i == 0 ? "#GameUI_Action" : "", 0, nActionWide );
		m_pKeyList->AddColumnToSection( i, "Key", i == 0 ? "#GameUI_KeyButton" : "", 0, nKeyWide );
	}

	FOR_EACH_VEC( m_vecActions, i )
	{
		KeyValues *pData = new KeyValues( "item" );
		pData->SetString( "Action", m_vecActions[i].m_strDescription.Get() );
		pData->SetString( "Key", "" );
		m_vecActions[i].m_nItemID = m_pKeyList->AddItem( m_vecActions[i].m_nSection, pData );
		m_pKeyList->SetItemFont( m_vecActions[i].m_nItemID, hFont );
		pData->deleteThis();

		UpdateRow( i );
	}

	m_bListBuilt = true;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFOptionsSubKeyboard::OnResetData()
{
	BaseClass::OnResetData();

	CancelCapture();
	ReadCurrentBindings();
	UpdateButtons();
}

//-----------------------------------------------------------------------------
// Purpose: Shows the first key bound to each action
//-----------------------------------------------------------------------------
void CTFOptionsSubKeyboard::ReadCurrentBindings()
{
	FOR_EACH_VEC( m_vecActions, i )
	{
		m_vecActions[i].m_strKey.Clear();
	}

	for ( int code = BUTTON_CODE_NONE + 1; code < BUTTON_CODE_LAST; code++ )
	{
		const char *pszBinding = engine->Key_BindingForKey( (ButtonCode_t)code );
		if ( !pszBinding || !pszBinding[0] )
			continue;

		int nAction = FindActionByBinding( pszBinding );
		if ( nAction < 0 || !m_vecActions[nAction].m_strKey.IsEmpty() )
			continue;

		const char *pszKey = inputsystem->ButtonCodeToString( (ButtonCode_t)code );
		if ( pszKey && pszKey[0] )
		{
			m_vecActions[nAction].m_strKey = pszKey;
		}
	}

	FOR_EACH_VEC( m_vecActions, i )
	{
		m_vecActions[i].m_strAppliedKey = m_vecActions[i].m_strKey;
		UpdateRow( i );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Shows the bindings from kb_def.lst. Nothing changes until Apply.
//-----------------------------------------------------------------------------
void CTFOptionsSubKeyboard::UseDefaultBindings()
{
	CancelCapture();

	FOR_EACH_VEC( m_vecActions, i )
	{
		m_vecActions[i].m_strKey.Clear();
	}

	ForEachTokenPair( DEFAULTS_FILE, [this]( const char *pszKey, const char *pszBinding )
	{
		int nAction = FindActionByBinding( pszBinding );
		if ( nAction < 0 || !m_vecActions[nAction].m_strKey.IsEmpty() )
			return;

		// Use the input system's spelling of the key name
		ButtonCode_t code = inputsystem->StringToButtonCode( pszKey );
		const char *pszName = code != BUTTON_CODE_INVALID ? inputsystem->ButtonCodeToString( code ) : nullptr;
		m_vecActions[nAction].m_strKey = ( pszName && pszName[0] ) ? pszName : pszKey;
	} );

	FOR_EACH_VEC( m_vecActions, i )
	{
		UpdateRow( i );
	}

	NotifyModified();
}

//-----------------------------------------------------------------------------
// Purpose: Rebinds every action whose key changed
//-----------------------------------------------------------------------------
void CTFOptionsSubKeyboard::OnApplyChanges()
{
	BaseClass::OnApplyChanges();

	CancelCapture();

	// Unbind every old key first, so a key moved between actions ends up
	// bound to its new action
	FOR_EACH_VEC( m_vecActions, i )
	{
		SAction &action = m_vecActions[i];
		if ( action.m_strKey != action.m_strAppliedKey && !action.m_strAppliedKey.IsEmpty() )
		{
			engine->ClientCmd_Unrestricted( CFmtStr( "unbind \"%s\"\n", action.m_strAppliedKey.Get() ) );
		}
	}

	FOR_EACH_VEC( m_vecActions, i )
	{
		SAction &action = m_vecActions[i];
		if ( action.m_strKey != action.m_strAppliedKey && !action.m_strKey.IsEmpty() )
		{
			engine->ClientCmd_Unrestricted( CFmtStr( "bind \"%s\" \"%s\"\n", action.m_strKey.Get(), action.m_strBinding.Get() ) );
		}

		action.m_strAppliedKey = action.m_strKey;
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFOptionsSubKeyboard::OnPageCancel()
{
	BaseClass::OnPageCancel();
	CancelCapture();
}

void CTFOptionsSubKeyboard::OnPageHide()
{
	CancelCapture();
	BaseClass::OnPageHide();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFOptionsSubKeyboard::OnCommand( const char *pszCommand )
{
	if ( !V_stricmp( pszCommand, "SetKey" ) )
	{
		StartCapture();
		return;
	}
	else if ( !V_stricmp( pszCommand, "ClearKey" ) )
	{
		int nAction = GetSelectedAction();
		if ( nAction >= 0 )
		{
			CancelCapture();
			SetActionKey( nAction, "" );
			NotifyModified();
		}
		return;
	}
	else if ( !V_stricmp( pszCommand, "Defaults" ) )
	{
		UseDefaultBindings();
		return;
	}

	BaseClass::OnCommand( pszCommand );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFOptionsSubKeyboard::OnRowDoubleLeftClick( int nItemID )
{
	StartCapture();
}

void CTFOptionsSubKeyboard::OnRowSelected( int nItemID )
{
	UpdateButtons();
}

//-----------------------------------------------------------------------------
// Purpose: Waits for the engine to report the key pressed while trapping
//-----------------------------------------------------------------------------
void CTFOptionsSubKeyboard::OnTick()
{
	BaseClass::OnTick();

	if ( m_nCaptureAction < 0 )
		return;

	ButtonCode_t code = BUTTON_CODE_INVALID;
	if ( engine->CheckDoneKeyTrapping( code ) )
	{
		FinishCapture( code );
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFOptionsSubKeyboard::StartCapture()
{
	int nAction = GetSelectedAction();
	if ( nAction < 0 || m_nCaptureAction >= 0 )
		return;

	m_nCaptureAction = nAction;
	UpdateRow( nAction );
	UpdateButtons();

	// The engine hands the next key or mouse button press to CheckDoneKeyTrapping
	engine->StartKeyTrapMode();
}

void CTFOptionsSubKeyboard::FinishCapture( ButtonCode_t code )
{
	int nAction = m_nCaptureAction;
	m_nCaptureAction = -1;

	// Escape always opens the menu, so it backs out instead of binding
	const char *pszKey = ( code != KEY_ESCAPE && code != BUTTON_CODE_INVALID ) ? inputsystem->ButtonCodeToString( code ) : nullptr;
	if ( pszKey && pszKey[0] && m_vecActions.IsValidIndex( nAction ) )
	{
		// A key can only do one thing; take it from any other action
		FOR_EACH_VEC( m_vecActions, i )
		{
			if ( i != nAction && !V_stricmp( m_vecActions[i].m_strKey.Get(), pszKey ) )
			{
				SetActionKey( i, "" );
			}
		}

		SetActionKey( nAction, pszKey );
		NotifyModified();
	}
	else if ( m_vecActions.IsValidIndex( nAction ) )
	{
		UpdateRow( nAction );
	}

	UpdateButtons();
}

void CTFOptionsSubKeyboard::CancelCapture()
{
	if ( m_nCaptureAction < 0 )
		return;

	// Swallow the trap if the engine already finished it
	ButtonCode_t code;
	engine->CheckDoneKeyTrapping( code );

	int nAction = m_nCaptureAction;
	m_nCaptureAction = -1;
	UpdateRow( nAction );
	UpdateButtons();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFOptionsSubKeyboard::SetActionKey( int nAction, const char *pszKey )
{
	m_vecActions[nAction].m_strKey = pszKey;
	UpdateRow( nAction );
}

void CTFOptionsSubKeyboard::UpdateRow( int nAction )
{
	if ( !m_bListBuilt && m_vecActions[nAction].m_nItemID < 0 )
		return;

	const SAction &action = m_vecActions[nAction];

	char szKey[ 64 ];
	if ( nAction == m_nCaptureAction )
	{
		V_strcpy_safe( szKey, "#GameUI_SetNewKey" );
	}
	else
	{
		V_strcpy_safe( szKey, action.m_strKey.Get() );
		V_strupr( szKey );
	}

	KeyValues *pData = new KeyValues( "item" );
	pData->SetString( "Action", action.m_strDescription.Get() );
	pData->SetString( "Key", szKey );
	m_pKeyList->ModifyItem( action.m_nItemID, action.m_nSection, pData );
	pData->deleteThis();
}

void CTFOptionsSubKeyboard::UpdateButtons()
{
	bool bHasSelection = GetSelectedAction() >= 0;
	bool bCapturing = m_nCaptureAction >= 0;

	if ( Panel *pSetKey = FindChildByName( "SetKeyButton" ) )
	{
		pSetKey->SetEnabled( bHasSelection && !bCapturing );
	}
	if ( Panel *pClearKey = FindChildByName( "ClearKeyButton" ) )
	{
		pClearKey->SetEnabled( bHasSelection && !bCapturing );
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
int CTFOptionsSubKeyboard::FindActionByBinding( const char *pszBinding ) const
{
	FOR_EACH_VEC( m_vecActions, i )
	{
		if ( !V_stricmp( m_vecActions[i].m_strBinding.Get(), pszBinding ) )
			return i;
	}
	return -1;
}

int CTFOptionsSubKeyboard::FindActionByItem( int nItemID ) const
{
	FOR_EACH_VEC( m_vecActions, i )
	{
		if ( m_vecActions[i].m_nItemID == nItemID )
			return i;
	}
	return -1;
}

int CTFOptionsSubKeyboard::GetSelectedAction() const
{
	int nItemID = m_pKeyList->GetSelectedItem();
	return nItemID >= 0 ? FindActionByItem( nItemID ) : -1;
}
