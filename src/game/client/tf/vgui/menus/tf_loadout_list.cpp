// Purpose: Full-screen page listing the default loadout and every server's own

#include "cbase.h"
#include "tf_loadout_list.h"
#include "tf_server_dialogs.h"
#include "tf_server_loadouts.h"
#include "tf_item_inventory.h"
#include "confirm_dialog.h"
#include "econ_ui.h"
#include <time.h>
#include <vgui/IScheme.h>
#include <vgui_controls/Button.h>
#include <vgui_controls/Label.h>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

enum
{
	COLUMN_NAME,
	COLUMN_ADDRESS,
	COLUMN_ITEMS,
	COLUMN_JOINED,
	COLUMN_EDITED,
	COLUMN_FAVORITE,
};

// Rows of a lower group come first
enum
{
	SORT_GROUP_DEFAULT,
	SORT_GROUP_CURRENT_SERVER,
	SORT_GROUP_OTHERS,
};

static DHANDLE< CTFLoadoutListPage > g_hLoadoutList;

//-----------------------------------------------------------------------------
// Purpose: Favorite servers are kept by Steam
//-----------------------------------------------------------------------------
static bool FindFavorite( uint32 unIP, uint16 usPort, AppId_t &nAppID, uint16 &usQueryPort )
{
	ISteamMatchmaking *pMatchmaking = steamapicontext ? steamapicontext->SteamMatchmaking() : nullptr;
	if ( !pMatchmaking || !unIP )
		return false;

	for ( int i = 0; i < pMatchmaking->GetFavoriteGameCount(); i++ )
	{
		uint32 unFavoriteIP, unFlags, unLastPlayed;
		uint16 usFavoritePort;
		if ( pMatchmaking->GetFavoriteGame( i, &nAppID, &unFavoriteIP, &usFavoritePort, &usQueryPort, &unFlags, &unLastPlayed )
			&& ( unFlags & k_unFavoriteFlagFavorite ) && unFavoriteIP == unIP && usFavoritePort == usPort )
			return true;
	}

	return false;
}

//=============================================================================
// Sorting
//=============================================================================
static int SortByJoined( ListPanel *pPanel, const ListPanelItem &a, const ListPanelItem &b )
{
	const uint32 unA = (uint32)a.kv->GetInt( "joinedtime" );
	const uint32 unB = (uint32)b.kv->GetInt( "joinedtime" );
	return unA == unB ? 0 : ( unA > unB ? -1 : 1 );
}

static int SortByEdited( ListPanel *pPanel, const ListPanelItem &a, const ListPanelItem &b )
{
	return b.kv->GetInt( "isedited" ) - a.kv->GetInt( "isedited" );
}

static int SortByFavorite( ListPanel *pPanel, const ListPanelItem &a, const ListPanelItem &b )
{
	return b.kv->GetInt( "isfavorite" ) - a.kv->GetInt( "isfavorite" );
}

int CTFLoadoutListPanel::GetItemSortGroup( const ListPanelItem &item ) const
{
	return item.kv->GetInt( "sortgroup" );
}

//=============================================================================
// CTFLoadoutListTab
//=============================================================================
CTFLoadoutListTab::CTFLoadoutListTab( Panel *pParent )
	: BaseClass( pParent, "LoadoutListTab" )
	, m_FavoritesChanged( this, &CTFLoadoutListTab::OnFavoritesChanged )
{
	SetProportional( true );

	m_pList = new CTFLoadoutListPanel( this, "LoadoutList" );
	m_pList->AddActionSignalTarget( this );
	m_pList->SetMultiselectEnabled( true );

	m_pStatus = new Label( this, "StatusLabel", "" );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFLoadoutListTab::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	LoadControlSettings( "resource/ui/menus/LoadoutListTab.res" );

	const int nWide = m_pList->GetWide() - scheme()->GetProportionalScaledValueEx( GetScheme(), 20 );

	// Scheme changes (e.g. a new resolution) rebuild the columns at the new scale
	m_pList->RemoveAll();
	while ( m_pList->GetNumColumnHeaders() > 0 )
	{
		m_pList->RemoveColumn( 0 );
	}
	m_pList->AddColumnHeader( COLUMN_NAME, "name", "#TF_LoadoutList_Server", nWide * 34 / 100 );
	m_pList->AddColumnHeader( COLUMN_ADDRESS, "address", "#ServerBrowser_IPAddress", nWide * 21 / 100 );
	m_pList->AddColumnHeader( COLUMN_ITEMS, "items", "#TF_LoadoutList_Items", nWide * 12 / 100 );
	m_pList->AddColumnHeader( COLUMN_JOINED, "joined", "#TF_LoadoutList_LastJoined", nWide * 13 / 100 );
	m_pList->AddColumnHeader( COLUMN_EDITED, "edited", "#TF_LoadoutList_Edited", nWide * 9 / 100 );
	m_pList->AddColumnHeader( COLUMN_FAVORITE, "favorite", "#TF_LoadoutList_Favorite", nWide * 11 / 100 );
	m_pList->SetSortFunc( COLUMN_JOINED, &SortByJoined );
	m_pList->SetSortFunc( COLUMN_EDITED, &SortByEdited );
	m_pList->SetSortFunc( COLUMN_FAVORITE, &SortByFavorite );
	m_pList->SetSortColumnEx( COLUMN_FAVORITE, COLUMN_JOINED, true );
	m_pList->SetFont( pScheme->GetFont( "HudFontSmallestBold", true ) );
	m_pStatus->SetFont( pScheme->GetFont( "HudFontSmallestBold", true ) );
	m_pStatus->SetFgColor( pScheme->GetColor( "TanLight", Color( 235, 226, 202, 255 ) ) );

	RebuildList();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFLoadoutListTab::OnPageShow()
{
	BaseClass::OnPageShow();
	RebuildList();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFLoadoutListTab::RebuildList()
{
	CUtlVector< int > vecSelected;
	GetSelectedEntries( vecSelected );
	CUtlVector< CUtlString > vecSelectedFiles;
	for ( int nEntry : vecSelected )
	{
		vecSelectedFiles.AddToTail( m_vecEntries[nEntry].m_strFile );
	}

	m_vecEntries.Purge();
	m_pList->RemoveAll();

	AddLoadout( TF_DEFAULT_LOADOUT_FILE );

	CUtlVector< CUtlString > vecFiles;
	TFServerLoadouts().GetLoadoutFiles( vecFiles );
	for ( const CUtlString &strFile : vecFiles )
	{
		AddLoadout( strFile.Get() );
	}

	m_pList->SortList();

	FOR_EACH_VEC( m_vecEntries, i )
	{
		if ( vecSelectedFiles.HasElement( m_vecEntries[i].m_strFile ) )
		{
			m_pList->AddSelectedItem( m_pList->GetItemIDFromUserData( i ) );
		}
	}
	UpdateButtons();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFLoadoutListTab::AddLoadout( const char *pszFile )
{
	CTFSavedLoadout loadout;
	if ( !loadout.Load( pszFile ) && !loadout.IsDefault() )
		return;

	SEntry &entry = m_vecEntries[ m_vecEntries.AddToTail() ];
	entry.m_strFile = pszFile;
	entry.m_Schema = loadout.m_Schema;
	entry.m_bDefault = loadout.IsDefault();
	if ( entry.m_bDefault || !TFServerBrowser_ParseAddress( loadout.m_Server.m_strAddress.Get(), entry.m_unIP, entry.m_usPort, 0 ) )
	{
		entry.m_unIP = 0;
		entry.m_usPort = 0;
	}

	AppId_t nAppID;
	uint16 usQueryPort;
	entry.m_bFavorite = FindFavorite( entry.m_unIP, entry.m_usPort, nAppID, usQueryPort );

	char szJoined[ 32 ] = "";
	const time_t tJoined = loadout.m_Server.m_unLastJoined;
	struct tm *pTime = tJoined ? localtime( &tJoined ) : nullptr;
	if ( pTime )
	{
		strftime( szJoined, sizeof( szJoined ), "%Y-%m-%d", pTime );
	}

	int nSortGroup = SORT_GROUP_OTHERS;
	if ( entry.m_bDefault )
	{
		nSortGroup = SORT_GROUP_DEFAULT;
	}
	else if ( FStrEq( pszFile, TFServerLoadouts().GetCurrentServerFile() ) )
	{
		nSortGroup = SORT_GROUP_CURRENT_SERVER;
	}

	KeyValues::AutoDelete pData( "loadout" );
	pData->SetString( "name", entry.m_bDefault ? "#TF_LoadoutList_Default" : loadout.m_Server.m_strName.Get() );
	pData->SetString( "address", loadout.m_Server.m_strAddress.Get() );
	pData->SetString( "items", loadout.m_Schema.m_bCustom ? "#TF_LoadoutList_CustomItems" : "#TF_LoadoutList_StandardItems" );
	pData->SetString( "joined", szJoined );
	pData->SetString( "edited", loadout.m_bEdited && !entry.m_bDefault ? "#TF_LoadoutList_Yes" : "" );
	pData->SetString( "favorite", entry.m_bFavorite ? "#TF_LoadoutList_Yes" : "" );
	pData->SetInt( "joinedtime", (int)loadout.m_Server.m_unLastJoined );
	pData->SetInt( "isedited", loadout.m_bEdited );
	pData->SetInt( "isfavorite", entry.m_bFavorite );
	pData->SetInt( "sortgroup", nSortGroup );
	m_pList->AddItem( pData, m_vecEntries.Count() - 1, false, false );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFLoadoutListTab::GetSelectedEntries( CUtlVector< int > &vecEntries ) const
{
	for ( int i = 0; i < m_pList->GetSelectedItemsCount(); i++ )
	{
		const int nEntry = (int)m_pList->GetItemUserData( m_pList->GetSelectedItem( i ) );
		if ( m_vecEntries.IsValidIndex( nEntry ) )
		{
			vecEntries.AddToTail( nEntry );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFLoadoutListTab::UpdateButtons()
{
	CUtlVector< int > vecSelected;
	GetSelectedEntries( vecSelected );

	bool bCanDelete = false;
	bool bCanFavorite = false;
	bool bAllFavorites = true;
	for ( int nEntry : vecSelected )
	{
		const SEntry &entry = m_vecEntries[nEntry];
		bCanDelete |= !entry.m_bDefault;
		if ( entry.m_unIP )
		{
			bCanFavorite = true;
			bAllFavorites &= entry.m_bFavorite;
		}
	}

	const char *pszProblem = nullptr;
	if ( vecSelected.Count() == 1 )
	{
		const SEntry &entry = m_vecEntries[ vecSelected[0] ];
		pszProblem = TFServerLoadouts().GetEditProblem( entry.m_strFile.Get(), entry.m_Schema );
	}
	m_pStatus->SetText( pszProblem ? pszProblem : "" );

	if ( Panel *pEdit = FindChildByName( "EditButton" ) )
	{
		pEdit->SetEnabled( vecSelected.Count() == 1 && !pszProblem );
	}
	if ( Panel *pDelete = FindChildByName( "DeleteButton" ) )
	{
		pDelete->SetEnabled( bCanDelete );
	}
	if ( auto *pFavorite = dynamic_cast< Button * >( FindChildByName( "FavoriteButton" ) ) )
	{
		const bool bRemove = bCanFavorite && bAllFavorites;
		pFavorite->SetEnabled( bCanFavorite );
		pFavorite->SetText( bRemove ? "#ServerBrowser_RemoveServerFromFavorites" : "#ServerBrowser_AddServerToFavorites" );
		pFavorite->SetCommand( bRemove ? "RemoveFavorite" : "AddFavorite" );
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFLoadoutListTab::OnCommand( const char *pszCommand )
{
	if ( !V_stricmp( pszCommand, "Edit" ) )
	{
		EditSelected();
		return;
	}
	else if ( !V_stricmp( pszCommand, "Delete" ) )
	{
		ConfirmDeleteSelected();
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

	BaseClass::OnCommand( pszCommand );
}

void CTFLoadoutListTab::OnServerChosen()
{
	EditSelected();
}

void CTFLoadoutListTab::OnItemSelected()
{
	UpdateButtons();
}

void CTFLoadoutListTab::OnEconUIClosed()
{
	RebuildList();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFLoadoutListTab::EditSelected()
{
	CUtlVector< int > vecSelected;
	GetSelectedEntries( vecSelected );
	if ( vecSelected.Count() != 1 )
		return;

	const SEntry &entry = m_vecEntries[ vecSelected[0] ];
	if ( TFServerLoadouts().EditLoadout( entry.m_strFile.Get(), entry.m_Schema ) )
	{
		EconUI()->AddPanelCloseListener( this );
	}
	else
	{
		UpdateButtons();
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFLoadoutListTab::SetSelectedFavorite( bool bFavorite )
{
	ISteamMatchmaking *pMatchmaking = steamapicontext ? steamapicontext->SteamMatchmaking() : nullptr;
	if ( !pMatchmaking || !steamapicontext->SteamUtils() )
		return;

	CUtlVector< int > vecSelected;
	GetSelectedEntries( vecSelected );
	for ( int nEntry : vecSelected )
	{
		const SEntry &entry = m_vecEntries[nEntry];
		if ( !entry.m_unIP || entry.m_bFavorite == bFavorite )
			continue;

		if ( bFavorite )
		{
			// Source servers answer queries on the port they're joined through
			pMatchmaking->AddFavoriteGame( steamapicontext->SteamUtils()->GetAppID(), entry.m_unIP, entry.m_usPort, entry.m_usPort, k_unFavoriteFlagFavorite, (uint32)time( nullptr ) );
			continue;
		}

		AppId_t nAppID;
		uint16 usQueryPort;
		if ( FindFavorite( entry.m_unIP, entry.m_usPort, nAppID, usQueryPort ) )
		{
			pMatchmaking->RemoveFavoriteGame( nAppID, entry.m_unIP, entry.m_usPort, usQueryPort, k_unFavoriteFlagFavorite );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFLoadoutListTab::OnFavoritesChanged( FavoritesListChanged_t *pChange )
{
	if ( IsVisible() )
	{
		RebuildList();
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFLoadoutListTab::ConfirmDeleteSelected()
{
	CUtlVector< int > vecSelected;
	GetSelectedEntries( vecSelected );

	m_vecFilesToDelete.Purge();
	for ( int nEntry : vecSelected )
	{
		if ( !m_vecEntries[nEntry].m_bDefault )
		{
			m_vecFilesToDelete.AddToTail( m_vecEntries[nEntry].m_strFile );
		}
	}
	if ( m_vecFilesToDelete.IsEmpty() )
		return;

	CTFGenericConfirmDialog *pDialog = ShowConfirmDialog( "#TF_LoadoutList_Delete_Title", "#TF_LoadoutList_Delete_Body", "#TF_LoadoutList_Delete", "#Cancel", &OnDeleteConfirmed, nullptr, this );
	if ( pDialog )
	{
		wchar_t wszCount[ 16 ];
		V_snwprintf( wszCount, ARRAYSIZE( wszCount ), L"%d", m_vecFilesToDelete.Count() );
		pDialog->AddStringToken( "count", wszCount );
	}
}

void CTFLoadoutListTab::OnDeleteConfirmed( bool bConfirmed, void *pContext )
{
	auto *pTab = static_cast< CTFLoadoutListTab * >( pContext );
	if ( bConfirmed )
	{
		for ( const CUtlString &strFile : pTab->m_vecFilesToDelete )
		{
			TFServerLoadouts().DeleteLoadout( strFile.Get() );
		}
		pTab->RebuildList();
	}
	pTab->m_vecFilesToDelete.Purge();
}

//=============================================================================
// CTFLoadoutListPage
//=============================================================================
CTFLoadoutListPage::CTFLoadoutListPage() : BaseClass( "LoadoutListPage" )
{
	AddPage( new CTFLoadoutListTab( this ), "#TF_LoadoutList_Title" );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CON_COMMAND( open_loadout_list, "Opens the list of loadouts" )
{
	if ( !g_hLoadoutList.Get() )
	{
		g_hLoadoutList = SETUP_PANEL( new CTFLoadoutListPage() );
	}

	engine->ClientCmd_Unrestricted( "gameui_activate" );
	g_hLoadoutList->ShowPage();
}
