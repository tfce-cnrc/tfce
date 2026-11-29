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

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CTFOptionsSubAdvanced::CTFOptionsSubAdvanced( Panel *pParent ) : BaseClass( pParent, "OptionsSubAdvanced", "resource/ui/menus/OptionsSubAdvanced.res" )
{
	m_pDescription = new CInfoDescription();
	m_pDescription->InitFromFile( DEFAULT_OPTIONS_FILE );
	m_pDescription->InitFromFile( OPTIONS_FILE, false );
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
