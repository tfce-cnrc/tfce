// Purpose: Dialogs used by the server browser page

#include "cbase.h"
#include "tf_server_dialogs.h"
#include "tf_cvar_controls.h"
#include "ienginevgui.h"
#include <time.h>
#include <vgui/ISurface.h>
#include <vgui/IVGui.h>
#include <vgui/ILocalize.h>
#include <vgui_controls/ListPanel.h>
#include <vgui_controls/TextEntry.h>
#include <vgui_controls/CheckButton.h>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

// How often the info dialog re-queries its server
constexpr float SERVER_INFO_REFRESH_INTERVAL	= 5.0f;

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
const char *TFServerBrowser_AddressString( uint32 unIP, uint16 usPort )
{
	static char s_szAddress[ 32 ];
	V_snprintf( s_szAddress, sizeof( s_szAddress ), "%u.%u.%u.%u:%u",
		( unIP >> 24 ) & 0xFF, ( unIP >> 16 ) & 0xFF, ( unIP >> 8 ) & 0xFF, unIP & 0xFF, usPort );
	return s_szAddress;
}

bool TFServerBrowser_ParseAddress( const char *pszAddress, uint32 &unIP, uint16 &usPort, uint16 usDefaultPort )
{
	unsigned int a, b, c, d, port = usDefaultPort;
	char chExtra;

	int nFields = sscanf( pszAddress, " %u.%u.%u.%u:%u %c", &a, &b, &c, &d, &port, &chExtra );
	if ( nFields != 4 && nFields != 5 )
		return false;

	if ( a > 255 || b > 255 || c > 255 || d > 255 || port == 0 || port > 65535 )
		return false;

	unIP = ( a << 24 ) | ( b << 16 ) | ( c << 8 ) | d;
	usPort = (uint16)port;
	return true;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
static void ConnectToAddress( const gameserveritem_t &server )
{
	// Steam keeps the history list; record the join there
	ISteamMatchmaking *pMatchmaking = steamapicontext ? steamapicontext->SteamMatchmaking() : nullptr;
	if ( pMatchmaking )
	{
		pMatchmaking->AddFavoriteGame( server.m_nAppID, server.m_NetAdr.GetIP(), server.m_NetAdr.GetConnectionPort(),
			server.m_NetAdr.GetQueryPort(), k_unFavoriteFlagHistory, (uint32)time( nullptr ) );
	}

	engine->ClientCmd_Unrestricted( CFmtStr( "connect %s\n", server.m_NetAdr.GetConnectionAddressString() ) );
}

void TFServerBrowser_Connect( const gameserveritem_t &server )
{
	if ( server.m_bPassword )
	{
		auto *pDialog = new CTFServerPasswordDialog( server );
		pDialog->ShowDialog();
		pDialog->DoModal();
		return;
	}

	ConnectToAddress( server );
}

//=============================================================================
// CTFServerDialogBase
//=============================================================================
CTFServerDialogBase::CTFServerDialogBase( const char *pszName, const char *pszResFile )
	: BaseClass( nullptr, pszName )
{
	SetParent( enginevgui->GetPanel( PANEL_GAMEUIDLL ) );

	HScheme scheme = vgui::scheme()->LoadSchemeFromFileEx( enginevgui->GetPanel( PANEL_CLIENTDLL ), "resource/ClientScheme.res", "ClientScheme" );
	SetScheme( scheme );
	SetProportional( true );

	SetDeleteSelfOnClose( true );
	SetMoveable( false );
	SetSizeable( false );
	SetTitleBarVisible( false );
	SetMenuButtonVisible( false );
	SetCloseButtonVisible( false );
	SetMinimizeButtonVisible( false );
	SetMaximizeButtonVisible( false );

	m_strResFile = pszResFile;
}

void CTFServerDialogBase::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );
	LoadControlSettings( m_strResFile.Get() );
}

void CTFServerDialogBase::ShowDialog()
{
	InvalidateLayout( true, true );

	int x, y, ww, wt, wide, tall;
	surface()->GetWorkspaceBounds( x, y, ww, wt );
	GetSize( wide, tall );
	SetPos( x + ( ww - wide ) / 2, y + ( wt - tall ) / 2 );

	SetVisible( true );
	Activate();
	MoveToFront();
}

void CTFServerDialogBase::OnKeyCodeTyped( KeyCode code )
{
	if ( code == KEY_ESCAPE )
	{
		Close();
		return;
	}

	BaseClass::OnKeyCodeTyped( code );
}

void CTFServerDialogBase::OnKeyCodePressed( KeyCode code )
{
	const ButtonCode_t nButtonCode = GetBaseButtonCode( code );
	if ( nButtonCode == KEY_XBUTTON_B || nButtonCode == STEAMCONTROLLER_B )
	{
		Close();
		return;
	}

	BaseClass::OnKeyCodePressed( code );
}

//=============================================================================
// CTFServerPasswordDialog
//=============================================================================
CTFServerPasswordDialog::CTFServerPasswordDialog( const gameserveritem_t &server )
	: BaseClass( "ServerPasswordDialog", "resource/ui/menus/ServerPasswordDialog.res" )
{
	m_Server = server;
	m_pPassword = new TextEntry( this, "PasswordEntry" );
	m_pPassword->SetTextHidden( true );
}

void CTFServerPasswordDialog::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	SetDialogVariable( "servername", m_Server.GetName() );
	m_pPassword->RequestFocus();
}

void CTFServerPasswordDialog::OnCommand( const char *pszCommand )
{
	if ( !V_stricmp( pszCommand, "Join" ) )
	{
		char szPassword[ 256 ];
		m_pPassword->GetText( szPassword, sizeof( szPassword ) );

		// The engine sends the password cvar when it connects. It is set
		// directly, so the password needs no quoting.
		ConVarRef password( "password" );
		password.SetValue( szPassword );

		ConnectToAddress( m_Server );
		Close();
		return;
	}
	else if ( !V_stricmp( pszCommand, "Cancel" ) )
	{
		Close();
		return;
	}

	BaseClass::OnCommand( pszCommand );
}

//=============================================================================
// CTFAddServerDialog
//=============================================================================
CTFAddServerDialog::CTFAddServerDialog( Panel *pTarget )
	: BaseClass( "AddServerDialog", "resource/ui/menus/AddServerDialog.res" )
{
	m_hTarget = pTarget;
	m_pAddress = new TextEntry( this, "AddressEntry" );
}

void CTFAddServerDialog::OnCommand( const char *pszCommand )
{
	if ( !V_stricmp( pszCommand, "Add" ) )
	{
		char szAddress[ 128 ];
		m_pAddress->GetText( szAddress, sizeof( szAddress ) );

		uint32 unIP;
		uint16 usPort;
		ISteamMatchmaking *pMatchmaking = steamapicontext ? steamapicontext->SteamMatchmaking() : nullptr;
		if ( !TFServerBrowser_ParseAddress( szAddress, unIP, usPort, 27015 ) || !pMatchmaking || !steamapicontext->SteamUtils() )
		{
			SetDialogVariable( "error", g_pVGuiLocalize->Find( "#ServerBrowser_AddServerError" ) );
			return;
		}

		// Source servers answer queries on their game port
		pMatchmaking->AddFavoriteGame( steamapicontext->SteamUtils()->GetAppID(), unIP, usPort, usPort, k_unFavoriteFlagFavorite, (uint32)time( nullptr ) );

		if ( m_hTarget.Get() )
		{
			PostMessage( m_hTarget.Get(), new KeyValues( "ServerAdded" ) );
		}

		Close();
		return;
	}
	else if ( !V_stricmp( pszCommand, "Cancel" ) )
	{
		Close();
		return;
	}

	BaseClass::OnCommand( pszCommand );
}

//=============================================================================
// CTFServerInfoDialog
//=============================================================================
CTFServerInfoDialog::CTFServerInfoDialog( const gameserveritem_t &server )
	: BaseClass( "ServerInfoDialog", "resource/ui/menus/ServerInfoDialog.res" )
{
	m_Server = server;
	m_bResponded = server.m_bHadSuccessfulResponse;
	m_hPingQuery = HSERVERQUERY_INVALID;
	m_hPlayersQuery = HSERVERQUERY_INVALID;
	m_flNextRefresh = 0.0f;

	m_pPlayerList = new ListPanel( this, "PlayerList" );
	m_pJoinWhenFree = new CTFCvarCheckButton( this, "JoinWhenFree", "#ServerBrowser_JoinWhenSlotOpens" );

	ivgui()->AddTickSignal( GetVPanel(), 250 );
}

CTFServerInfoDialog::~CTFServerInfoDialog()
{
	// Steam must not call back into a deleted dialog
	CancelQueries();
}

void CTFServerInfoDialog::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	HFont hFont = pScheme->GetFont( "HudFontSmallestBold", true );

	int nWide = m_pPlayerList->GetWide() - scheme()->GetProportionalScaledValueEx( GetScheme(), 20 );
	m_pPlayerList->RemoveAll();
	while ( m_pPlayerList->GetNumColumnHeaders() > 0 )
	{
		m_pPlayerList->RemoveColumn( 0 );
	}
	m_pPlayerList->AddColumnHeader( 0, "name", "#ServerBrowser_PlayerName", nWide * 6 / 10 );
	m_pPlayerList->AddColumnHeader( 1, "score", "#ServerBrowser_Score", nWide * 2 / 10 );
	m_pPlayerList->AddColumnHeader( 2, "time", "#ServerBrowser_Time", nWide * 2 / 10 );
	m_pPlayerList->SetFont( hFont );
	m_pPlayerList->SetEmptyListText( "" );

	UpdateDetails();
}

void CTFServerInfoDialog::OnCommand( const char *pszCommand )
{
	if ( !V_stricmp( pszCommand, "Join" ) )
	{
		TFServerBrowser_Connect( m_Server );
		Close();
		return;
	}
	else if ( !V_stricmp( pszCommand, "Close" ) )
	{
		Close();
		return;
	}

	BaseClass::OnCommand( pszCommand );
}

void CTFServerInfoDialog::OnClose()
{
	CancelQueries();
	BaseClass::OnClose();
}

void CTFServerInfoDialog::OnTick()
{
	BaseClass::OnTick();

	if ( !IsVisible() || Plat_FloatTime() < m_flNextRefresh )
		return;

	m_flNextRefresh = Plat_FloatTime() + SERVER_INFO_REFRESH_INTERVAL;
	Refresh();
}

void CTFServerInfoDialog::Refresh()
{
	ISteamMatchmakingServers *pServers = steamapicontext ? steamapicontext->SteamMatchmakingServers() : nullptr;
	if ( !pServers )
		return;

	CancelQueries();
	m_vecPendingPlayers.Purge();

	m_hPingQuery = pServers->PingServer( m_Server.m_NetAdr.GetIP(), m_Server.m_NetAdr.GetQueryPort(), this );
	m_hPlayersQuery = pServers->PlayerDetails( m_Server.m_NetAdr.GetIP(), m_Server.m_NetAdr.GetQueryPort(), this );
}

void CTFServerInfoDialog::CancelQueries()
{
	ISteamMatchmakingServers *pServers = steamapicontext ? steamapicontext->SteamMatchmakingServers() : nullptr;

	if ( m_hPingQuery != HSERVERQUERY_INVALID )
	{
		if ( pServers )
			pServers->CancelServerQuery( m_hPingQuery );
		m_hPingQuery = HSERVERQUERY_INVALID;
	}

	if ( m_hPlayersQuery != HSERVERQUERY_INVALID )
	{
		if ( pServers )
			pServers->CancelServerQuery( m_hPlayersQuery );
		m_hPlayersQuery = HSERVERQUERY_INVALID;
	}
}

void CTFServerInfoDialog::ServerResponded( gameserveritem_t &server )
{
	m_hPingQuery = HSERVERQUERY_INVALID;

	// The query reports the query address; keep the connection port we know
	uint16 usConnectionPort = m_Server.m_NetAdr.GetConnectionPort();
	m_Server = server;
	if ( !m_Server.m_NetAdr.GetConnectionPort() )
	{
		m_Server.m_NetAdr.SetConnectionPort( usConnectionPort );
	}
	m_bResponded = true;

	UpdateDetails();

	// Join as soon as a slot opens, if asked to
	if ( m_pJoinWhenFree->IsSelected() && m_Server.m_nPlayers < m_Server.m_nMaxPlayers )
	{
		TFServerBrowser_Connect( m_Server );
		Close();
	}
}

void CTFServerInfoDialog::ServerFailedToRespond()
{
	m_hPingQuery = HSERVERQUERY_INVALID;
	m_bResponded = false;
	UpdateDetails();
}

void CTFServerInfoDialog::AddPlayerToList( const char *pchName, int nScore, float flTimePlayed )
{
	SPlayer &player = m_vecPendingPlayers[ m_vecPendingPlayers.AddToTail() ];
	player.m_strName = pchName;
	player.m_nScore = nScore;
	player.m_flTimePlayed = flTimePlayed;
}

void CTFServerInfoDialog::PlayersFailedToRespond()
{
	m_hPlayersQuery = HSERVERQUERY_INVALID;
	m_vecPendingPlayers.Purge();
}

void CTFServerInfoDialog::PlayersRefreshComplete()
{
	m_hPlayersQuery = HSERVERQUERY_INVALID;

	// Swap in the whole answer at once, so the list doesn't flicker
	m_pPlayerList->RemoveAll();
	FOR_EACH_VEC( m_vecPendingPlayers, i )
	{
		int nMinutes = (int)( m_vecPendingPlayers[i].m_flTimePlayed / 60.0f );
		auto *pData = new KeyValues( "player" );
		pData->SetString( "name", m_vecPendingPlayers[i].m_strName.Get() );
		pData->SetInt( "score", m_vecPendingPlayers[i].m_nScore );
		pData->SetString( "time", CFmtStr( "%d:%02d", nMinutes / 60, nMinutes % 60 ) );
		m_pPlayerList->AddItem( pData, 0, false, false );
		pData->deleteThis();
	}
	m_vecPendingPlayers.Purge();
}

void CTFServerInfoDialog::UpdateDetails()
{
	SetDialogVariable( "servername", m_Server.GetName() );
	SetDialogVariable( "address", m_Server.m_NetAdr.GetConnectionAddressString() );
	SetDialogVariable( "map", m_Server.m_szMap );

	if ( m_bResponded )
	{
		SetDialogVariable( "players", CFmtStr( "%d / %d", m_Server.m_nPlayers - m_Server.m_nBotPlayers, m_Server.m_nMaxPlayers ) );
		SetDialogVariable( "ping", CFmtStr( "%d", m_Server.m_nPing ) );
	}
	else
	{
		SetDialogVariable( "players", "" );
		SetDialogVariable( "ping", g_pVGuiLocalize->Find( "#ServerBrowser_ServerNotResponding" ) );
	}
}
