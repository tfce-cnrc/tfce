// Purpose: "Advanced" tab of the options page

#include "cbase.h"
#include "tf_options_advanced.h"
#include "filesystem.h"
#include "clientsteamcontext.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

#define OPTIONS_DIR "cfg"
#define DEFAULT_OPTIONS_FILE OPTIONS_DIR "/user_default.scr"
#define OPTIONS_FILE OPTIONS_DIR "/user.scr"

// Options the mod adds to TF's list, as .scr entries
static const char s_szDevConsoleOption[] =
	"VERSION 1.0\n"
	"DESCRIPTION INFO_OPTIONS\n"
	"{\n"
	"	\"con_enable\"\n"
	"	{\n"
	"		\"#TF_Options_DevConsole\"\n"
	"		{ BOOL }\n"
	"		{ \"0\" }\n"
	"	}\n"
	"}\n";

//-----------------------------------------------------------------------------
// Purpose: Add an option from a script, placed before another entry. Does
//			nothing if the list already has it.
//-----------------------------------------------------------------------------
static void AddOptionBefore( CDescription *pDescription, const char *pszScript, const char *pszName, const char *pszBefore )
{
	if ( pDescription->FindObject( pszName ) )
		return;

	const char *pszBuffer = pszScript;
	if ( !pDescription->ReadFromBuffer( &pszBuffer, true ) )
		return;

	CScriptObject *pObj = pDescription->FindObject( pszName );
	CScriptObject *pBefore = pDescription->FindObject( pszBefore );
	if ( !pObj || !pBefore || pObj == pBefore )
		return;

	// It went on the end of the list; unlink it and put it before pBefore
	CScriptObject **ppLink = &pDescription->pObjList;
	while ( *ppLink && *ppLink != pObj )
	{
		ppLink = &( *ppLink )->pNext;
	}
	if ( !*ppLink )
		return;
	*ppLink = pObj->pNext;

	ppLink = &pDescription->pObjList;
	while ( *ppLink && *ppLink != pBefore )
	{
		ppLink = &( *ppLink )->pNext;
	}
	pObj->pNext = *ppLink;
	*ppLink = pObj;
}

//-----------------------------------------------------------------------------
// Purpose: Remove options whose cvar doesn't exist. TF's list has some for
//			features the mod removed.
//-----------------------------------------------------------------------------
static void RemoveMissingOptions( CDescription *pDescription )
{
	CScriptObject **ppLink = &pDescription->pObjList;
	while ( CScriptObject *pObj = *ppLink )
	{
		bool bHasCvar = pObj->type != O_CATEGORY && pObj->type != O_BUTTON && !pObj->bSetInfo;
		if ( bHasCvar && !g_pCVar->FindVar( pObj->cvarname ) )
		{
			*ppLink = pObj->pNext;
			pObj->pNext = nullptr;
			pObj->MarkForDeletion();
		}
		else
		{
			ppLink = &pObj->pNext;
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CTFOptionsSubAdvanced::CTFOptionsSubAdvanced( Panel *pParent ) : BaseClass( pParent, "OptionsSubAdvanced", "resource/ui/menus/OptionsSubAdvanced.res" )
{
	m_pDescription = new CInfoDescription();
	m_pDescription->InitFromFile( DEFAULT_OPTIONS_FILE );

	// The developer console goes at the end of Miscellaneous, before the
	// Demo Support category
	AddOptionBefore( m_pDescription, s_szDevConsoleOption, "con_enable", "category8" );

	m_pDescription->InitFromFile( OPTIONS_FILE, false );
	RemoveMissingOptions( m_pDescription );
	m_pDescription->TransferCurrentValues( nullptr );
	SetDescription( m_pDescription );
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CTFOptionsSubAdvanced::~CTFOptionsSubAdvanced()
{
	SetDescription( nullptr );
	delete m_pDescription;
}

//-----------------------------------------------------------------------------
// Purpose: Re-read every value from the current cvars
//-----------------------------------------------------------------------------
void CTFOptionsSubAdvanced::OnResetData()
{
	m_pDescription->TransferCurrentValues( nullptr );
	CreateControls();
}

//-----------------------------------------------------------------------------
// Purpose: Write the values to the cvars and to cfg/user.scr
//-----------------------------------------------------------------------------
void CTFOptionsSubAdvanced::OnApplyChanges()
{
	GatherCurrentValues();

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
// Purpose: Fill in the clan list from Steam
//-----------------------------------------------------------------------------
void CTFOptionsSubAdvanced::OnCreatingControls()
{
	// Build out the clan dropdown
	CScriptObject *pClanObj = m_pDescription->FindObject( "cl_clanid" );
	ISteamFriends *pFriends = steamapicontext ? steamapicontext->SteamFriends() : nullptr;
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
}
