// Purpose: Full-screen server browser page

#include "cbase.h"
#include "tf_server_browser.h"
#include "tf_server_dialogs.h"
#include "tf_cvar_controls.h"
#include "filesystem.h"
#include <time.h>
#include <vgui/IVGui.h>
#include <vgui/ISystem.h>
#include <vgui/ILocalize.h>
#include <vgui/IScheme.h>
#include <vgui_controls/ImageList.h>
#include <vgui_controls/TextEntry.h>
#include <vgui_controls/ComboBox.h>
#include <vgui_controls/Label.h>
#include <vgui_controls/Menu.h>
#include <vgui_controls/Button.h>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

#define BLACKLIST_FILE		"cfg/server_blacklist.txt"

// Rows of the latency filter, and the most latency each allows (0 = any)
static const int s_nPingLimits[] = { 0, 50, 100, 150, 250, 350, 600 };
static const char *s_pszPingLimitLabels[] =
{
	"#ServerBrowser_All",
	"#ServerBrowser_LessThan50",
	"#ServerBrowser_LessThan100",
	"#ServerBrowser_LessThan150",
	"#ServerBrowser_LessThan250",
	"#ServerBrowser_LessThan350",
	"#ServerBrowser_LessThan600",
};
static_assert( ARRAYSIZE( s_nPingLimits ) == ARRAYSIZE( s_pszPingLimitLabels ) );

enum
{
	COLUMN_PASSWORD,
	COLUMN_NAME,
	COLUMN_PLAYERS,
	COLUMN_MAP,
	COLUMN_PING,
};

static DHANDLE< CTFServerBrowserPage > g_hServerBrowser;

//-----------------------------------------------------------------------------
// Purpose: The game directory name servers of this mod report, e.g. "tfce"
//-----------------------------------------------------------------------------
static const char *GetModDirectory()
{
	static char s_szModDir[ MAX_PATH ];
	if ( !s_szModDir[0] )
	{
		char szGameDir[ MAX_PATH ];
		V_strcpy_safe( szGameDir, engine->GetGameDirectory() );
		V_StripTrailingSlash( szGameDir );
		V_strcpy_safe( s_szModDir, V_UnqualifiedFileName( szGameDir ) );
	}
	return s_szModDir;
}

static AppId_t GetAppID()
{
	return ( steamapicontext && steamapicontext->SteamUtils() ) ? steamapicontext->SteamUtils()->GetAppID() : 0;
}

static uint64 ServerKey( const gameserveritem_t &server )
{
	return ( (uint64)server.m_NetAdr.GetIP() << 16 ) | server.m_NetAdr.GetQueryPort();
}

//=============================================================================
// CTFServerBlacklist
//=============================================================================
CTFServerBlacklist &TFServerBlacklist()
{
	static CTFServerBlacklist s_Blacklist;
	return s_Blacklist;
}

void CTFServerBlacklist::Load()
{
	m_vecEntries.Purge();

	auto *pFile = new KeyValues( "serverblacklist" );
	if ( pFile->LoadFromFile( g_pFullFileSystem, BLACKLIST_FILE, "MOD" ) )
	{
		FOR_EACH_TRUE_SUBKEY( pFile, pServer )
		{
			SEntry entry;
			if ( !TFServerBrowser_ParseAddress( pServer->GetString( "addr" ), entry.m_unIP, entry.m_usPort, 0 ) )
				continue;

			entry.m_strName = pServer->GetString( "name" );
			entry.m_unDateAdded = (uint32)pServer->GetInt( "date" );
			m_vecEntries.AddToTail( entry );
		}
	}
	pFile->deleteThis();
}

void CTFServerBlacklist::Save()
{
	auto *pFile = new KeyValues( "serverblacklist" );
	FOR_EACH_VEC( m_vecEntries, i )
	{
		const SEntry &entry = m_vecEntries[i];
		KeyValues *pServer = pFile->CreateNewKey();
		pServer->SetName( "server" );
		pServer->SetString( "name", entry.m_strName.Get() );
		pServer->SetInt( "date", (int)entry.m_unDateAdded );

		const char *pszAddress = TFServerBrowser_AddressString( entry.m_unIP, entry.m_usPort );
		if ( !entry.m_usPort )
		{
			// No port: the bare address
			char szAddress[ 32 ];
			V_strcpy_safe( szAddress, pszAddress );
			*V_strrchr( szAddress, ':' ) = '\0';
			pServer->SetString( "addr", szAddress );
		}
		else
		{
			pServer->SetString( "addr", pszAddress );
		}
	}

	g_pFullFileSystem->CreateDirHierarchy( "cfg", "MOD" );
	pFile->SaveToFile( g_pFullFileSystem, BLACKLIST_FILE, "MOD" );
	pFile->deleteThis();
}

bool CTFServerBlacklist::IsBlacklisted( uint32 unIP, uint16 usPort ) const
{
	FOR_EACH_VEC( m_vecEntries, i )
	{
		if ( m_vecEntries[i].m_unIP == unIP && ( !m_vecEntries[i].m_usPort || m_vecEntries[i].m_usPort == usPort ) )
			return true;
	}
	return false;
}

void CTFServerBlacklist::Add( const char *pszName, uint32 unIP, uint16 usPort )
{
	if ( IsBlacklisted( unIP, usPort ) )
		return;

	SEntry entry;
	entry.m_strName = pszName;
	entry.m_unIP = unIP;
	entry.m_usPort = usPort;
	entry.m_unDateAdded = (uint32)time( nullptr );
	m_vecEntries.AddToTail( entry );
}

void CTFServerBlacklist::Remove( int nIndex )
{
	if ( m_vecEntries.IsValidIndex( nIndex ) )
	{
		m_vecEntries.Remove( nIndex );
	}
}

//=============================================================================
// CTFServerListPanel
//=============================================================================
void CTFServerListPanel::OnMouseDoublePressed( MouseCode code )
{
	if ( code == MOUSE_LEFT && GetSelectedItemsCount() > 0 )
	{
		PostActionSignal( new KeyValues( "ServerChosen" ) );
		return;
	}

	BaseClass::OnMouseDoublePressed( code );
}

void CTFServerListPanel::OnKeyCodeTyped( KeyCode code )
{
	if ( ( code == KEY_ENTER || code == KEY_PAD_ENTER ) && GetSelectedItemsCount() > 0 )
	{
		PostActionSignal( new KeyValues( "ServerChosen" ) );
		return;
	}

	BaseClass::OnKeyCodeTyped( code );
}

void CTFServerListPanel::OnKeyCodePressed( KeyCode code )
{
	const int nRow = GetSelectedItemsCount() > 0 ? GetItemCurrentRow( GetSelectedItem( 0 ) ) : -1;

	bool bLeave = false;
	switch ( GetBaseButtonCode( code ) )
	{
	case KEY_XBUTTON_A:
	case STEAMCONTROLLER_A:
		if ( nRow >= 0 )
		{
			PostActionSignal( new KeyValues( "ServerChosen" ) );
		}
		return;

	case KEY_XBUTTON_UP:
	case KEY_XSTICK1_UP:
	case KEY_XSTICK2_UP:
	case STEAMCONTROLLER_DPAD_UP:
		bLeave = nRow == 0;
		break;

	case KEY_XBUTTON_DOWN:
	case KEY_XSTICK1_DOWN:
	case KEY_XSTICK2_DOWN:
	case STEAMCONTROLLER_DPAD_DOWN:
		bLeave = nRow == GetItemCount() - 1;
		break;

	default:
		break;
	}

	if ( bLeave )
	{
		CallParentFunction( new KeyValues( "KeyCodePressed", "code", code ) );
		return;
	}

	BaseClass::OnKeyCodePressed( code );
}

//=============================================================================
// Sorting
//=============================================================================
static int SortByPlayers( ListPanel *pPanel, const ListPanelItem &a, const ListPanelItem &b )
{
	int nDiff = b.kv->GetInt( "playercount" ) - a.kv->GetInt( "playercount" );
	return nDiff ? nDiff : a.kv->GetInt( "ping" ) - b.kv->GetInt( "ping" );
}

static int SortByPing( ListPanel *pPanel, const ListPanelItem &a, const ListPanelItem &b )
{
	return a.kv->GetInt( "ping" ) - b.kv->GetInt( "ping" );
}

static int SortByPassword( ListPanel *pPanel, const ListPanelItem &a, const ListPanelItem &b )
{
	return a.kv->GetInt( "password" ) - b.kv->GetInt( "password" );
}

//=============================================================================
// CTFServerListTab
//=============================================================================
CTFServerListTab::CTFServerListTab( Panel *pParent, const char *pszName, EListType eType )
	: BaseClass( pParent, pszName )
{
	SetProportional( true );

	m_eType = eType;
	m_hRequest = nullptr;
	m_bRefreshing = false;
	m_bEverRefreshed = false;

	m_pList = new CTFServerListPanel( this, "ServerList" );
	m_pList->AddActionSignalTarget( this );
	m_pList->SetMultiselectEnabled( false );

	m_pMapFilter = new TextEntry( this, "MapFilter" );
	m_pMapFilter->AddActionSignalTarget( this );

	m_pNotFullFilter = new CTFCvarCheckButton( this, "NotFullFilter", "#ServerBrowser_ServerNotFull" );
	m_pNotFullFilter->AddActionSignalTarget( this );
	m_pNotEmptyFilter = new CTFCvarCheckButton( this, "NotEmptyFilter", "#ServerBrowser_HasUsersPlaying" );
	m_pNotEmptyFilter->AddActionSignalTarget( this );
	m_pNoPasswordFilter = new CTFCvarCheckButton( this, "NoPasswordFilter", "#ServerBrowser_IsNotPasswordProtected" );
	m_pNoPasswordFilter->AddActionSignalTarget( this );

	m_pPingFilter = new ComboBox( this, "PingFilter", ARRAYSIZE( s_nPingLimits ), false );
	for ( auto &pszPingLimitLabel : s_pszPingLimitLabels )
	{
		m_pPingFilter->AddItem( pszPingLimitLabel, nullptr );
	}
	m_pPingFilter->SilentActivateItemByRow( 0 );
	m_pPingFilter->AddActionSignalTarget( this );

	m_pStatus = new Label( this, "StatusLabel", "" );
}

CTFServerListTab::~CTFServerListTab()
{
	// Steam must not call back into a deleted tab
	if ( m_hRequest && steamapicontext && steamapicontext->SteamMatchmakingServers() )
	{
		steamapicontext->SteamMatchmakingServers()->ReleaseRequest( m_hRequest );
	}
	m_hRequest = nullptr;
}

void CTFServerListTab::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	LoadControlSettings( "resource/ui/menus/ServerListTab.res" );

	HFont hFont = pScheme->GetFont( "HudFontSmallestBold", true );

	auto *pImages = new ImageList( false );
	pImages->AddImage( scheme()->GetImage( "servers/icon_password", false ) );
	m_pList->SetImageList( pImages, true );

	int nWide = m_pList->GetWide() - scheme()->GetProportionalScaledValueEx( GetScheme(), 20 );
	int nIconWide = scheme()->GetProportionalScaledValueEx( GetScheme(), 16 );
	int nRest = nWide - nIconWide;

	// Scheme changes (e.g. a new resolution) rebuild the columns at the new scale
	m_pList->RemoveAll();
	while ( m_pList->GetNumColumnHeaders() > 0 )
	{
		m_pList->RemoveColumn( 0 );
	}
	m_pList->AddColumnHeader( COLUMN_PASSWORD, "password", "", nIconWide, ListPanel::COLUMN_IMAGE | ListPanel::COLUMN_FIXEDSIZE );
	m_pList->AddColumnHeader( COLUMN_NAME, "name", "#ServerBrowser_Servers", nRest * 50 / 100 );
	m_pList->AddColumnHeader( COLUMN_PLAYERS, "players", "#ServerBrowser_Players", nRest * 14 / 100 );
	m_pList->AddColumnHeader( COLUMN_MAP, "map", "#ServerBrowser_Map", nRest * 24 / 100 );
	m_pList->AddColumnHeader( COLUMN_PING, "ping", "#ServerBrowser_Latency", nRest * 12 / 100 );
	m_pList->SetSortFunc( COLUMN_PASSWORD, &SortByPassword );
	m_pList->SetSortFunc( COLUMN_PLAYERS, &SortByPlayers );
	m_pList->SetSortFunc( COLUMN_PING, &SortByPing );
	m_pList->SetSortColumn( m_eType == EListType::Internet ? COLUMN_PLAYERS : COLUMN_NAME );
	m_pList->SetFont( hFont );

	m_pMapFilter->SetFont( hFont );
	m_pPingFilter->SetFont( hFont );
	m_pStatus->SetFont( hFont );
	m_pStatus->SetFgColor( pScheme->GetColor( "TanLight", Color( 235, 226, 202, 255 ) ) );

	const char *pszEmpty = "#ServerBrowser_NoInternetGames";
	switch ( m_eType )
	{
	case EListType::Favorites:	pszEmpty = "#ServerBrowser_NoFavoriteServers"; break;
	case EListType::History:		pszEmpty = "#TF_ServerBrowser_NoHistoryServers"; break;
	case EListType::Friends:		pszEmpty = "#ServerBrowser_NoFriendsServers"; break;
	case EListType::LAN:			pszEmpty = "#ServerBrowser_NoLanServers"; break;
	default:				break;
	}
	m_pList->SetEmptyListText( pszEmpty );

	// The favorites tab removes favorites and adds them by address; the
	// others add the selected server to the favorites
	if ( auto *pFavorite = dynamic_cast< Button * >( FindChildByName( "FavoriteButton" ) ) )
	{
		pFavorite->SetText( m_eType == EListType::Favorites ? "#ServerBrowser_RemoveServerFromFavorites" : "#ServerBrowser_AddServerToFavorites" );
		pFavorite->SetCommand( m_eType == EListType::Favorites ? "RemoveFavorite" : "AddFavorite" );
	}
	if ( Panel *pAddServer = FindChildByName( "AddServerButton" ) )
	{
		pAddServer->SetVisible( m_eType == EListType::Favorites );
	}

	// Steam's LAN query takes no filters at all, and these lists are small
	// enough to not need the map filter sent to Steam
	m_pMapFilter->SetEnabled( true );

	// Rebuild the rows lost to RemoveAll
	FOR_EACH_VEC( m_vecServers, i )
	{
		m_vecServers[i].m_nItemID = -1;
	}
	ApplyFilters();
	UpdateButtons();
}

void CTFServerListTab::OnPageShow()
{
	BaseClass::OnPageShow();

	if ( !m_bEverRefreshed )
	{
		StartRefresh();
	}
}

void CTFServerListTab::StartRefresh()
{
	ISteamMatchmakingServers *pServers = steamapicontext ? steamapicontext->SteamMatchmakingServers() : nullptr;
	if ( !pServers )
		return;

	StopRefresh();

	if ( m_hRequest )
	{
		pServers->ReleaseRequest( m_hRequest );
		m_hRequest = nullptr;
	}

	m_vecServers.Purge();
	m_pList->RemoveAll();

	CUtlVector< MatchMakingKeyValuePair_t > vecFilters;
	vecFilters.AddToTail( MatchMakingKeyValuePair_t( "gamedir", GetModDirectory() ) );

	// Narrow the internet list on Steam's side; the rest filter locally
	if ( m_eType == EListType::Internet )
	{
		char szMap[ 64 ];
		m_pMapFilter->GetText( szMap, sizeof( szMap ) );
		if ( szMap[0] )
		{
			vecFilters.AddToTail( MatchMakingKeyValuePair_t( "map", szMap ) );
		}
		if ( m_pNotFullFilter->IsSelected() )
		{
			vecFilters.AddToTail( MatchMakingKeyValuePair_t( "notfull", "1" ) );
		}
		if ( m_pNotEmptyFilter->IsSelected() )
		{
			vecFilters.AddToTail( MatchMakingKeyValuePair_t( "hasplayers", "1" ) );
		}
	}

	MatchMakingKeyValuePair_t *pFilters = vecFilters.Base();
	uint32 nFilters = vecFilters.Count();
	AppId_t nAppID = GetAppID();

	switch ( m_eType )
	{
	case EListType::Internet:		m_hRequest = pServers->RequestInternetServerList( nAppID, &pFilters, nFilters, this ); break;
	case EListType::Favorites:	m_hRequest = pServers->RequestFavoritesServerList( nAppID, &pFilters, nFilters, this ); break;
	case EListType::History:		m_hRequest = pServers->RequestHistoryServerList( nAppID, &pFilters, nFilters, this ); break;
	case EListType::Friends:		m_hRequest = pServers->RequestFriendsServerList( nAppID, &pFilters, nFilters, this ); break;
	case EListType::LAN:			m_hRequest = pServers->RequestLANServerList( nAppID, this ); break;
	}

	m_bRefreshing = m_hRequest != nullptr;
	m_bEverRefreshed = true;

	UpdateStatus();
	UpdateButtons();
}

void CTFServerListTab::StopRefresh()
{
	if ( !m_bRefreshing )
		return;

	if ( m_hRequest && steamapicontext && steamapicontext->SteamMatchmakingServers() )
	{
		steamapicontext->SteamMatchmakingServers()->CancelQuery( m_hRequest );
	}

	m_bRefreshing = false;
	m_pList->SortList();
	UpdateStatus();
	UpdateButtons();
}

void CTFServerListTab::ServerResponded( HServerListRequest hRequest, int iServer )
{
	if ( hRequest != m_hRequest )
		return;

	gameserveritem_t *pDetails = steamapicontext->SteamMatchmakingServers()->GetServerDetails( hRequest, iServer );
	if ( !pDetails )
		return;

	// LAN and friends lists can include other games
	if ( V_stricmp( pDetails->m_szGameDir, GetModDirectory() ) )
		return;

	// A refresh reports servers already listed again
	uint64 nKey = ServerKey( *pDetails );
	int nServer = -1;
	FOR_EACH_VEC( m_vecServers, i )
	{
		if ( ServerKey( m_vecServers[i].m_Details ) == nKey )
		{
			nServer = i;
			break;
		}
	}

	if ( nServer < 0 )
	{
		nServer = m_vecServers.AddToTail();
		m_vecServers[nServer].m_nItemID = -1;
	}

	m_vecServers[nServer].m_Details = *pDetails;
	UpdateServerRow( nServer );

	if ( ( m_vecServers.Count() % 50 ) == 0 )
	{
		UpdateStatus();
	}
}

void CTFServerListTab::ServerFailedToRespond( HServerListRequest hRequest, int iServer )
{
	// Unresponsive servers are left out
}

void CTFServerListTab::RefreshComplete( HServerListRequest hRequest, EMatchMakingServerResponse response )
{
	if ( hRequest != m_hRequest )
		return;

	m_bRefreshing = false;
	m_pList->SortList();

	if ( response == eNoServersListedOnMasterServer && m_eType == EListType::Internet )
	{
		m_pList->SetEmptyListText( "#ServerBrowser_MasterServerHasNoServersListed" );
	}
	else if ( response == eServerFailedToRespond && m_eType == EListType::Internet )
	{
		m_pList->SetEmptyListText( "#ServerBrowser_MasterServerNotResponsive" );
	}

	UpdateStatus();
	UpdateButtons();
}

bool CTFServerListTab::PassesFilters( const gameserveritem_t &server ) const
{
	if ( TFServerBlacklist().IsBlacklisted( server.m_NetAdr.GetIP(), server.m_NetAdr.GetConnectionPort() ) )
		return false;

	char szMap[ 64 ];
	m_pMapFilter->GetText( szMap, sizeof( szMap ) );
	if ( szMap[0] && !V_stristr( server.m_szMap, szMap ) )
		return false;

	int nHumans = server.m_nPlayers - server.m_nBotPlayers;
	if ( m_pNotFullFilter->IsSelected() && server.m_nPlayers >= server.m_nMaxPlayers )
		return false;
	if ( m_pNotEmptyFilter->IsSelected() && nHumans <= 0 )
		return false;
	if ( m_pNoPasswordFilter->IsSelected() && server.m_bPassword )
		return false;

	int nPingRow = m_pPingFilter->GetActiveItem();
	if ( nPingRow > 0 && nPingRow < ARRAYSIZE( s_nPingLimits ) && server.m_nPing > s_nPingLimits[nPingRow] )
		return false;

	return true;
}

void CTFServerListTab::UpdateServerRow( int nServer )
{
	SServer &entry = m_vecServers[nServer];
	const gameserveritem_t &server = entry.m_Details;

	if ( !PassesFilters( server ) )
	{
		if ( entry.m_nItemID >= 0 )
		{
			m_pList->RemoveItem( entry.m_nItemID );
			entry.m_nItemID = -1;
		}
		return;
	}

	int nHumans = server.m_nPlayers - server.m_nBotPlayers;
	CFmtStr strPlayers( "%d / %d", nHumans, server.m_nMaxPlayers );
	if ( server.m_nBotPlayers > 0 )
	{
		strPlayers.AppendFormat( " (+%d)", server.m_nBotPlayers );
	}

	KeyValues *pData = entry.m_nItemID >= 0 ? m_pList->GetItem( entry.m_nItemID ) : new KeyValues( "server" );
	pData->SetInt( "password", server.m_bPassword ? 1 : 0 );
	pData->SetString( "name", server.GetName() );
	pData->SetString( "players", strPlayers );
	pData->SetInt( "playercount", nHumans );
	pData->SetString( "map", server.m_szMap );
	pData->SetInt( "ping", server.m_nPing );

	if ( entry.m_nItemID >= 0 )
	{
		m_pList->ApplyItemChanges( entry.m_nItemID );
	}
	else
	{
		entry.m_nItemID = m_pList->AddItem( pData, nServer, false, !m_bRefreshing );
		pData->deleteThis();
	}
}

void CTFServerListTab::ApplyFilters()
{
	FOR_EACH_VEC( m_vecServers, i )
	{
		UpdateServerRow( i );
	}

	m_pList->SortList();
	UpdateStatus();
	UpdateButtons();
}

void CTFServerListTab::UpdateStatus()
{
	if ( m_bRefreshing )
	{
		m_pStatus->SetText( "#ServerBrowser_RefreshingServerList" );
		return;
	}

	wchar_t wszCount[ 16 ];
	V_snwprintf( wszCount, ARRAYSIZE( wszCount ), L"%d", m_pList->GetItemCount() );

	wchar_t wszStatus[ 128 ];
	g_pVGuiLocalize->ConstructString_safe( wszStatus, g_pVGuiLocalize->Find( "#TF_ServerBrowser_ServerCount" ), 1, wszCount );
	m_pStatus->SetText( wszStatus );
}

void CTFServerListTab::UpdateButtons()
{
	bool bSelected = GetSelectedServer() >= 0;

	if ( auto *pRefresh = dynamic_cast< Button * >( FindChildByName( "RefreshButton" ) ) )
	{
		pRefresh->SetText( m_bRefreshing ? "#ServerBrowser_StopRefreshingList" : "#ServerBrowser_Refresh" );
	}

	static const char *s_pszSelectionButtons[] = { "ConnectButton", "InfoButton", "FavoriteButton", "BlacklistButton" };
	for ( auto &pszSelectionButton : s_pszSelectionButtons )
	{
		if ( Panel *pButton = FindChildByName( pszSelectionButton ) )
		{
			pButton->SetEnabled( bSelected );
		}
	}
}

int CTFServerListTab::GetSelectedServer() const
{
	if ( m_pList->GetSelectedItemsCount() <= 0 )
		return -1;

	int nItemID = m_pList->GetSelectedItem( 0 );
	int nServer = (int)m_pList->GetItemUserData( nItemID );
	return m_vecServers.IsValidIndex( nServer ) ? nServer : -1;
}

void CTFServerListTab::OnCommand( const char *pszCommand )
{
	if ( !V_stricmp( pszCommand, "Refresh" ) )
	{
		if ( m_bRefreshing )
		{
			StopRefresh();
		}
		else
		{
			StartRefresh();
		}
		return;
	}
	else if ( !V_stricmp( pszCommand, "Connect" ) )
	{
		ConnectToSelected();
		return;
	}
	else if ( !V_stricmp( pszCommand, "Info" ) )
	{
		ShowInfoForSelected();
		return;
	}
	else if ( !V_stricmp( pszCommand, "AddFavorite" ) )
	{
		SetSelectedFavorite( true );
		return;
	}
	else if ( !V_stricmp( pszCommand, "RemoveFavorite" ) )
	{
		SetSelectedFavorite( false );
		return;
	}
	else if ( !V_stricmp( pszCommand, "AddServer" ) )
	{
		auto *pDialog = new CTFAddServerDialog( this );
		pDialog->ShowDialog();
		return;
	}
	else if ( !V_stricmp( pszCommand, "Blacklist" ) )
	{
		BlacklistSelected();
		return;
	}
	else if ( !V_stricmp( pszCommand, "CopyAddress" ) )
	{
		int nServer = GetSelectedServer();
		if ( nServer >= 0 )
		{
			const char *pszAddress = m_vecServers[nServer].m_Details.m_NetAdr.GetConnectionAddressString();
			system()->SetClipboardText( pszAddress, V_strlen( pszAddress ) );
		}
		return;
	}

	BaseClass::OnCommand( pszCommand );
}

void CTFServerListTab::OnServerChosen()
{
	ConnectToSelected();
}

void CTFServerListTab::OnItemSelected()
{
	UpdateButtons();
}

void CTFServerListTab::OnOpenContextMenu( int nItemID )
{
	if ( GetSelectedServer() < 0 )
		return;

	if ( m_hContextMenu.Get() )
	{
		m_hContextMenu->MarkForDeletion();
	}

	Menu *pMenu = new Menu( this, "ContextMenu" );
	m_hContextMenu = pMenu;
	pMenu->AddMenuItem( "Connect", "#ServerBrowser_ConnectToServer", "Connect", this );
	pMenu->AddMenuItem( "Info", "#ServerBrowser_ViewServerInfo", "Info", this );
	if ( m_eType == EListType::Favorites )
	{
		pMenu->AddMenuItem( "Favorite", "#ServerBrowser_RemoveServerFromFavorites", "RemoveFavorite", this );
	}
	else
	{
		pMenu->AddMenuItem( "Favorite", "#ServerBrowser_AddServerToFavorites", "AddFavorite", this );
	}
	pMenu->AddMenuItem( "Blacklist", "#ServerBrowser_AddServerToBlacklist", "Blacklist", this );
	pMenu->AddMenuItem( "CopyAddress", "#TF_ServerBrowser_CopyAddress", "CopyAddress", this );

	Menu::PlaceContextMenu( this, pMenu );
}

void CTFServerListTab::OnFilterChanged( Panel *pPanel )
{
	if ( pPanel == m_pMapFilter || pPanel == m_pPingFilter )
	{
		ApplyFilters();
	}
}

void CTFServerListTab::OnFilterChecked( Panel *pPanel )
{
	ApplyFilters();
}

void CTFServerListTab::OnServerAdded()
{
	StartRefresh();
}

void CTFServerListTab::ConnectToSelected()
{
	int nServer = GetSelectedServer();
	if ( nServer < 0 )
		return;

	TFServerBrowser_Connect( m_vecServers[nServer].m_Details );
}

void CTFServerListTab::ShowInfoForSelected()
{
	int nServer = GetSelectedServer();
	if ( nServer < 0 )
		return;

	auto *pDialog = new CTFServerInfoDialog( m_vecServers[nServer].m_Details );
	pDialog->ShowDialog();
}

void CTFServerListTab::SetSelectedFavorite( bool bFavorite )
{
	int nServer = GetSelectedServer();
	ISteamMatchmaking *pMatchmaking = steamapicontext ? steamapicontext->SteamMatchmaking() : nullptr;
	if ( nServer < 0 || !pMatchmaking )
		return;

	const gameserveritem_t &server = m_vecServers[nServer].m_Details;
	AppId_t nAppID = server.m_nAppID ? server.m_nAppID : GetAppID();

	if ( bFavorite )
	{
		pMatchmaking->AddFavoriteGame( nAppID, server.m_NetAdr.GetIP(), server.m_NetAdr.GetConnectionPort(),
			server.m_NetAdr.GetQueryPort(), k_unFavoriteFlagFavorite, (uint32)time( nullptr ) );
	}
	else
	{
		pMatchmaking->RemoveFavoriteGame( nAppID, server.m_NetAdr.GetIP(), server.m_NetAdr.GetConnectionPort(),
			server.m_NetAdr.GetQueryPort(), k_unFavoriteFlagFavorite );

		if ( m_vecServers[nServer].m_nItemID >= 0 )
		{
			m_pList->RemoveItem( m_vecServers[nServer].m_nItemID );
		}
		m_vecServers.Remove( nServer );

		// Row user data holds server indices, which just shifted
		FOR_EACH_VEC( m_vecServers, i )
		{
			if ( m_vecServers[i].m_nItemID >= 0 )
			{
				m_pList->SetUserData( m_vecServers[i].m_nItemID, i );
			}
		}

		UpdateStatus();
		UpdateButtons();
	}
}

void CTFServerListTab::BlacklistSelected()
{
	int nServer = GetSelectedServer();
	if ( nServer < 0 )
		return;

	const gameserveritem_t &server = m_vecServers[nServer].m_Details;
	TFServerBlacklist().Add( server.GetName(), server.m_NetAdr.GetIP(), server.m_NetAdr.GetConnectionPort() );
	TFServerBlacklist().Save();

	if ( g_hServerBrowser.Get() )
	{
		g_hServerBrowser->OnBlacklistChanged();
	}
}

//=============================================================================
// CTFBlacklistTab
//=============================================================================
CTFBlacklistTab::CTFBlacklistTab( Panel *pParent )
	: BaseClass( pParent, "BlacklistTab" )
{
	SetProportional( true );

	m_pList = new CTFServerListPanel( this, "BlacklistList" );
	m_pList->AddActionSignalTarget( this );
	m_pList->SetMultiselectEnabled( false );

	m_pAddress = new TextEntry( this, "AddressEntry" );
}

void CTFBlacklistTab::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	LoadControlSettings( "resource/ui/menus/BlacklistTab.res" );

	HFont hFont = pScheme->GetFont( "HudFontSmallestBold", true );
	int nWide = m_pList->GetWide() - scheme()->GetProportionalScaledValueEx( GetScheme(), 20 );

	m_pList->RemoveAll();
	while ( m_pList->GetNumColumnHeaders() > 0 )
	{
		m_pList->RemoveColumn( 0 );
	}
	m_pList->AddColumnHeader( 0, "name", "#ServerBrowser_Servers", nWide * 50 / 100 );
	m_pList->AddColumnHeader( 1, "address", "#ServerBrowser_IPAddress", nWide * 28 / 100 );
	m_pList->AddColumnHeader( 2, "date", "#TF_ServerBrowser_DateAdded", nWide * 22 / 100 );
	m_pList->SetSortColumn( 0 );
	m_pList->SetFont( hFont );
	m_pList->SetEmptyListText( "#ServerBrowser_NoBlacklistedServers" );
	m_pAddress->SetFont( hFont );

	RebuildList();
}

void CTFBlacklistTab::OnPageShow()
{
	BaseClass::OnPageShow();
	RebuildList();
}

void CTFBlacklistTab::RebuildList()
{
	m_pList->RemoveAll();

	CTFServerBlacklist &blacklist = TFServerBlacklist();
	for ( int i = 0; i < blacklist.Count(); i++ )
	{
		const CTFServerBlacklist::SEntry &entry = blacklist.Get( i );

		char szDate[ 32 ] = "";
		time_t tDate = entry.m_unDateAdded;
		struct tm *pTime = localtime( &tDate );
		if ( pTime )
		{
			strftime( szDate, sizeof( szDate ), "%Y-%m-%d", pTime );
		}

		auto *pData = new KeyValues( "server" );
		pData->SetString( "name", entry.m_strName.Get() );
		pData->SetString( "address", TFServerBrowser_AddressString( entry.m_unIP, entry.m_usPort ) );
		pData->SetString( "date", szDate );
		m_pList->AddItem( pData, i, false, true );
		pData->deleteThis();
	}

	if ( Panel *pRemove = FindChildByName( "RemoveButton" ) )
	{
		pRemove->SetEnabled( false );
	}
}

void CTFBlacklistTab::OnItemSelected()
{
	if ( Panel *pRemove = FindChildByName( "RemoveButton" ) )
	{
		pRemove->SetEnabled( m_pList->GetSelectedItemsCount() > 0 );
	}
}

void CTFBlacklistTab::OnCommand( const char *pszCommand )
{
	if ( !V_stricmp( pszCommand, "Remove" ) )
	{
		if ( m_pList->GetSelectedItemsCount() > 0 )
		{
			int nIndex = (int)m_pList->GetItemUserData( m_pList->GetSelectedItem( 0 ) );
			TFServerBlacklist().Remove( nIndex );
			TFServerBlacklist().Save();

			if ( g_hServerBrowser.Get() )
			{
				g_hServerBrowser->OnBlacklistChanged();
			}
		}
		return;
	}
	else if ( !V_stricmp( pszCommand, "Add" ) )
	{
		char szAddress[ 64 ];
		m_pAddress->GetText( szAddress, sizeof( szAddress ) );

		uint32 unIP;
		uint16 usPort;
		if ( TFServerBrowser_ParseAddress( szAddress, unIP, usPort, 0 ) )
		{
			TFServerBlacklist().Add( szAddress, unIP, usPort );
			TFServerBlacklist().Save();
			m_pAddress->SetText( "" );

			if ( g_hServerBrowser.Get() )
			{
				g_hServerBrowser->OnBlacklistChanged();
			}
		}
		return;
	}

	BaseClass::OnCommand( pszCommand );
}

//=============================================================================
// CTFServerBrowserPage
//=============================================================================
CTFServerBrowserPage::CTFServerBrowserPage() : BaseClass( "ServerBrowserPage" )
{
	TFServerBlacklist().Load();

	struct STabInfo
	{
		const char					*m_pszName;
		const char					*m_pszTitle;
		CTFServerListTab::EListType	m_eType;
	};
	static const STabInfo s_Tabs[] =
	{
		{ "InternetTab",	"#ServerBrowser_InternetTab",	CTFServerListTab::EListType::Internet },
		{ "FavoritesTab",	"#ServerBrowser_FavoritesTab",	CTFServerListTab::EListType::Favorites },
		{ "HistoryTab",		"#ServerBrowser_HistoryTab",	CTFServerListTab::EListType::History },
		{ "FriendsTab",		"#ServerBrowser_FriendsTab",	CTFServerListTab::EListType::Friends },
		{ "LanTab",			"#ServerBrowser_LanTab",		CTFServerListTab::EListType::LAN },
	};

	for ( const auto &Tab : s_Tabs )
	{
		auto *pTab = new CTFServerListTab( this, Tab.m_pszName, Tab.m_eType );
		m_vecListTabs.AddToTail( pTab );
		AddPage( pTab, Tab.m_pszTitle );
	}

	m_pBlacklistTab = new CTFBlacklistTab( this );
	AddPage( m_pBlacklistTab, "#ServerBrowser_BlacklistTab" );
}

void CTFServerBrowserPage::Open()
{
	ShowPage();
}

void CTFServerBrowserPage::OnBlacklistChanged()
{
	FOR_EACH_VEC( m_vecListTabs, i )
	{
		m_vecListTabs[i]->ApplyFilters();
	}
	m_pBlacklistTab->RebuildList();
}

void CTFServerBrowserPage::OnPageClosed()
{
	// Don't keep querying servers nobody is looking at
	FOR_EACH_VEC( m_vecListTabs, i )
	{
		m_vecListTabs[i]->StopRefresh();
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void TFServerBrowser_Open()
{
	if ( !g_hServerBrowser.Get() )
	{
		g_hServerBrowser = SETUP_PANEL( new CTFServerBrowserPage() );
	}

	g_hServerBrowser->Open();
}

CON_COMMAND( tf_serverbrowser, "Opens the server browser page" )
{
	TFServerBrowser_Open();
}
