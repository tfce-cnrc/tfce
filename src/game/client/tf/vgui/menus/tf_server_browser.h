// Purpose: Full-screen server browser page, replacing the GameUI server
//          browser dialog

#ifndef TF_SERVER_BROWSER_H
#define TF_SERVER_BROWSER_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_menu_page.h"
#include <vgui_controls/PropertyPage.h>
#include <vgui_controls/ListPanel.h>
#include "steam/isteammatchmaking.h"
#include "steam/matchmakingtypes.h"

namespace vgui
{
	class TextEntry;
	class CheckButton;
	class ComboBox;
	class Label;
	class Menu;
}

//-----------------------------------------------------------------------------
// Purpose: Servers the user never wants to see, kept in cfg/server_blacklist.txt
//          (the same file and format the GameUI server browser used)
//-----------------------------------------------------------------------------
class CTFServerBlacklist
{
public:
	struct SEntry
	{
		CUtlString	m_strName;
		uint32		m_unIP;
		uint16		m_usPort;		// 0 blocks every port of the address
		uint32		m_unDateAdded;
	};

	void			Load();
	void			Save();

	bool			IsBlacklisted( uint32 unIP, uint16 usPort ) const;
	void			Add( const char *pszName, uint32 unIP, uint16 usPort );
	void			Remove( int nIndex );

	int				Count() const { return m_vecEntries.Count(); }
	const SEntry	&Get( int nIndex ) const { return m_vecEntries[nIndex]; }

private:
	CUtlVector< SEntry >	m_vecEntries;
};

CTFServerBlacklist &TFServerBlacklist();

//-----------------------------------------------------------------------------
// Purpose: A ListPanel that reports double clicks and Enter on a row
//-----------------------------------------------------------------------------
class CTFServerListPanel : public vgui::ListPanel
{
	DECLARE_CLASS_SIMPLE( CTFServerListPanel, vgui::ListPanel );

public:
	CTFServerListPanel( vgui::Panel *pParent, const char *pszName ) : BaseClass( pParent, pszName ) {}

	virtual void	OnMouseDoublePressed( vgui::MouseCode code ) OVERRIDE;
	virtual void	OnKeyCodeTyped( vgui::KeyCode code ) OVERRIDE;
};

//-----------------------------------------------------------------------------
// Purpose: One tab of servers from a Steam server list
//-----------------------------------------------------------------------------
class CTFServerListTab : public vgui::PropertyPage, public ISteamMatchmakingServerListResponse
{
	DECLARE_CLASS_SIMPLE( CTFServerListTab, vgui::PropertyPage );

public:
	enum EListType
	{
		LIST_INTERNET,
		LIST_FAVORITES,
		LIST_HISTORY,
		LIST_FRIENDS,
		LIST_LAN,
	};

	CTFServerListTab( vgui::Panel *pParent, const char *pszName, EListType eType );
	~CTFServerListTab();

	virtual void	ApplySchemeSettings( vgui::IScheme *pScheme ) OVERRIDE;
	virtual void	OnPageShow() OVERRIDE;
	virtual void	OnCommand( const char *pszCommand ) OVERRIDE;

	void			StartRefresh();
	void			StopRefresh();

	// Re-checks every listed server against the filters and the blacklist
	void			ApplyFilters();

	// ISteamMatchmakingServerListResponse
	virtual void	ServerResponded( HServerListRequest hRequest, int iServer ) OVERRIDE;
	virtual void	ServerFailedToRespond( HServerListRequest hRequest, int iServer ) OVERRIDE;
	virtual void	RefreshComplete( HServerListRequest hRequest, EMatchMakingServerResponse response ) OVERRIDE;

private:
	MESSAGE_FUNC( OnServerChosen, "ServerChosen" );
	MESSAGE_FUNC( OnItemSelected, "ItemSelected" );
	MESSAGE_FUNC_INT( OnOpenContextMenu, "OpenContextMenu", itemID );
	MESSAGE_FUNC_PTR( OnFilterChanged, "TextChanged", panel );
	MESSAGE_FUNC_PTR( OnFilterChecked, "CheckButtonChecked", panel );
	MESSAGE_FUNC( OnServerAdded, "ServerAdded" );

	bool			PassesFilters( const gameserveritem_t &server ) const;
	void			UpdateServerRow( int nServer );
	void			UpdateStatus();
	void			UpdateButtons();

	// Index into m_vecServers of the selected row, or -1
	int				GetSelectedServer() const;

	void			ConnectToSelected();
	void			ShowInfoForSelected();
	void			SetSelectedFavorite( bool bFavorite );
	void			BlacklistSelected();

	EListType		m_eType;
	HServerListRequest	m_hRequest;
	bool			m_bRefreshing;
	bool			m_bEverRefreshed;

	struct SServer
	{
		gameserveritem_t	m_Details;
		int					m_nItemID;	// row in the list, or -1 when filtered out
	};
	CUtlVector< SServer >	m_vecServers;

	CTFServerListPanel	*m_pList;
	vgui::TextEntry		*m_pMapFilter;
	vgui::CheckButton	*m_pNotFullFilter;
	vgui::CheckButton	*m_pNotEmptyFilter;
	vgui::CheckButton	*m_pNoPasswordFilter;
	vgui::ComboBox		*m_pPingFilter;
	vgui::Label			*m_pStatus;
	vgui::DHANDLE< vgui::Menu >	m_hContextMenu;
};

//-----------------------------------------------------------------------------
// Purpose: The blacklisted servers
//-----------------------------------------------------------------------------
class CTFBlacklistTab : public vgui::PropertyPage
{
	DECLARE_CLASS_SIMPLE( CTFBlacklistTab, vgui::PropertyPage );

public:
	CTFBlacklistTab( vgui::Panel *pParent );

	virtual void	ApplySchemeSettings( vgui::IScheme *pScheme ) OVERRIDE;
	virtual void	OnPageShow() OVERRIDE;
	virtual void	OnCommand( const char *pszCommand ) OVERRIDE;

	void			RebuildList();

private:
	MESSAGE_FUNC( OnItemSelected, "ItemSelected" );

	vgui::ListPanel		*m_pList;
	vgui::TextEntry		*m_pAddress;
};

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
class CTFServerBrowserPage : public CTFMenuPage
{
	DECLARE_CLASS_SIMPLE( CTFServerBrowserPage, CTFMenuPage );

public:
	CTFServerBrowserPage();

	void			Open();

	// The blacklist changed; every list re-filters
	void			OnBlacklistChanged();

protected:
	virtual const char *GetResFile() const OVERRIDE { return "resource/ui/menus/ServerBrowserPage.res"; }
	virtual void	OnPageClosed() OVERRIDE;

private:
	CUtlVector< CTFServerListTab * >	m_vecListTabs;
	CTFBlacklistTab		*m_pBlacklistTab;
};

// Opens the server browser page, creating it on first use
void TFServerBrowser_Open();

#endif // TF_SERVER_BROWSER_H
