//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Disconnect prompt to warn leavers of penalty they will incur
//
// $NoKeywords: $
//=============================================================================
#include "cbase.h"
#include "tf_hud_disconnect_prompt.h"
#include "econ_controls.h"
#include "tf_gc_client.h"
#include "tf_gamerules.h"
#include "tf_quest_map_utils.h"

using namespace vgui;

CTFDisconnectConfirmDialog::CTFDisconnectConfirmDialog(
	const char *pTitle,
	const char *pTextKey,
	const char *pConfirmBtnText,
	const char *pCancelBtnText,
	GenericConfirmDialogCallback callback,
	vgui::Panel *pParent
) : CTFGenericConfirmDialog( pTitle, pTextKey, pConfirmBtnText, pCancelBtnText, callback, pParent )
{
}

//-----------------------------------------------------------------------------
const char *CTFDisconnectConfirmDialog::GetResFile()
{
	return "Resource/UI/econ/ConfirmDialogOptOut.res";
}

void CTFDisconnectConfirmDialog::SetReason( eDisconnectReason reason )
{
	m_eReason = reason;
}

void CTFDisconnectConfirmDialog::OnCommand( const char *command )
{
	if( FStrEq( command, "confirm" ) )
	{
        engine->DisconnectInternal();

		int nCount = m_confirmCommands.Count();
		for( int i=0; i<nCount; ++i )
		{
			engine->ClientCmd_Unrestricted( m_confirmCommands[i] );
		}
	}
	else if( FStrEq( command, "cancel" ) )
	{
		int nCount = m_cancelCommands.Count();
		for( int i=0; i<nCount; ++i )
		{
			engine->ClientCmd_Unrestricted( m_cancelCommands[i] );
		}
	}

	// This will clean us up if we get a cancel or confirm command
	BaseClass::OnCommand( command );
}


void CTFDisconnectConfirmDialog::AddConfirmCommand( const char *command )
{
	m_confirmCommands.AddToTail( command );
}


void CTFDisconnectConfirmDialog::AddCancelCommand( const char *command )
{
	m_cancelCommands.AddToTail( command );
}

//
// Extern Helper to Build Dialog
CTFDisconnectConfirmDialog *BuildDisconnectConfirmDialog ()
{
	bool bWorkingOnQuests = GetQuestMapHelper().GetActiveQuest() != NULL;

    const char* pszTitle = "#TF_MM_Disconnect_Title";
    const char* pszBody = "#TF_MM_Disconnect";
    const char* pszConfirm = "#TF_MM_Rejoin_Leave";

	CTFDisconnectConfirmDialog *pDialog = vgui::SETUP_PANEL( new CTFDisconnectConfirmDialog(
		pszTitle,
		pszBody,
		pszConfirm,
		"#TF_MM_Rejoin_Stay",
		NULL,
		NULL ) );

	return pDialog;
}

CTFRejoinConfirmDialog *BuildRejoinConfirmDialog ()
{
    const char* pszTitle = "#TF_MM_Rejoin_Title";
    const char* pszBody = "#TF_MM_Abandon_NoPenalty";
    const char* pszConfirm = "#TF_MM_Rejoin_Leave";

	CTFRejoinConfirmDialog *pDialog = vgui::SETUP_PANEL( new CTFRejoinConfirmDialog(
		pszTitle,
		pszBody,
		pszConfirm,
		"#TF_PVE_UpgradeCancel",
		[]( bool bConfirmed, void *pContext )
		{
			if ( bConfirmed )
			{
				engine->DisconnectInternal();
			}
		},
		NULL ) );

	return pDialog;
}

// sent from quit and disconnect attempts
CON_COMMAND( cl_disconnect_prompt, "Prompt about disconnect" )
{
	CTFDisconnectConfirmDialog *pDialog = vgui::SETUP_PANEL( new CTFDisconnectConfirmDialog( "#TF_MM_Abandon_Title",
																							 "#TF_MM_Abandon",
																							 "#TF_Coach_Yes",
																							 "#TF_Coach_No",
																							 NULL,
																							 NULL ) );

	if ( pDialog )
	{
		pDialog->Show();
	}
}


bool HandleDisconnectAttempt()
{
	// !FIXME! We could show different messages depending on the abandon status

	if( engine->IsInGame() && GameRules() && GameRules()->ShouldConfirmOnDisconnect() )
	{
		CTFDisconnectConfirmDialog *pDialog = vgui::SETUP_PANEL( new CTFDisconnectConfirmDialog( "#TF_MM_Abandon_Title",
																							"#TF_MM_Abandon",
																							"#TF_Coach_Yes",
																							"#TF_Coach_No",
																							NULL,
																							NULL ) );

		if ( pDialog )
		{
			pDialog->Show();
		}

		// The disconnect was handled by us. Stop the engine from handling it.
		return true;
	}

	// We're not changing the disconnect behavior in any way. Let the engine take care of it.
	return false;
}

//-----------------------------------------------------------------------------
// CTFRejoinConfirmDialog
//-----------------------------------------------------------------------------
CTFRejoinConfirmDialog::CTFRejoinConfirmDialog(
	const char *pTitle,
	const char *pTextKey,
	const char *pConfirmBtnText,
	const char *pCancelBtnText,
	GenericConfirmDialogCallback callback,
	vgui::Panel *pParent
	) : CTFGenericConfirmDialog( pTitle, pTextKey, pConfirmBtnText, pCancelBtnText, callback, pParent )
{
}

//-----------------------------------------------------------------------------
const char *CTFRejoinConfirmDialog::GetResFile()
{
	return "Resource/UI/econ/ConfirmDialogOptOut.res";
}

//-----------------------------------------------------------------------------
void CTFRejoinConfirmDialog::CloseRejoinWindow()
{
	FinishUp();
}
