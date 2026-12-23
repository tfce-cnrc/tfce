// Purpose: Full-screen page listing the default loadout and every server's own

#ifndef TF_LOADOUT_LIST_H
#define TF_LOADOUT_LIST_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_menu_page.h"
#include "tf_server_browser.h"
#include "tf_loadout_storage.h"

//-----------------------------------------------------------------------------
// Purpose: The list itself. Whatever it's sorted by, the default loadout and the
//          one of the server we're on stay at the top.
//-----------------------------------------------------------------------------
class CTFLoadoutListPanel : public CTFServerListPanel
{
	DECLARE_CLASS_SIMPLE( CTFLoadoutListPanel, CTFServerListPanel );

public:
	CTFLoadoutListPanel( vgui::Panel *pParent, const char *pszName ) : BaseClass( pParent, pszName ) {}

	int		GetItemSortGroup( const vgui::ListPanelItem &item ) const OVERRIDE;
};

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
class CTFLoadoutListTab : public vgui::PropertyPage
{
	DECLARE_CLASS_SIMPLE( CTFLoadoutListTab, vgui::PropertyPage );

public:
	CTFLoadoutListTab( vgui::Panel *pParent );

	void	ApplySchemeSettings( vgui::IScheme *pScheme ) OVERRIDE;
	void	OnPageShow() OVERRIDE;
	void	OnCommand( const char *pszCommand ) OVERRIDE;

private:
	struct SEntry
	{
		CUtlString	m_strFile;
		SLoadoutSchemaInfo	m_Schema;
		uint32		m_unIP;			// 0 for the default loadout
		uint16		m_usPort;
		bool		m_bDefault;
		bool		m_bFavorite;
	};

	MESSAGE_FUNC( OnServerChosen, "ServerChosen" );
	MESSAGE_FUNC( OnItemSelected, "ItemSelected" );
	MESSAGE_FUNC( OnEconUIClosed, "EconUIClosed" );

	void			RebuildList();
	void			AddLoadout( const char *pszFile );
	void			UpdateButtons();

	void			GetSelectedEntries( CUtlVector< int > &vecEntries ) const;

	void			EditSelected();
	void			SetSelectedFavorite( bool bFavorite );
	void			ConfirmDeleteSelected();
	static void		OnDeleteConfirmed( bool bConfirmed, void *pContext );

	// Steam doesn't change the favorites right away
	STEAM_CALLBACK( CTFLoadoutListTab, OnFavoritesChanged, FavoritesListChanged_t, m_FavoritesChanged );

	CUtlVector< SEntry >	m_vecEntries;
	CUtlVector< CUtlString >	m_vecFilesToDelete;	// Waiting for the player to confirm
	CTFLoadoutListPanel		*m_pList;
	vgui::Label				*m_pStatus;		// Why the selected loadout can't be edited
};

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
class CTFLoadoutListPage : public CTFMenuPage
{
	DECLARE_CLASS_SIMPLE( CTFLoadoutListPage, CTFMenuPage );

public:
	CTFLoadoutListPage();

protected:
	const char *GetResFile() const OVERRIDE { return "resource/ui/menus/LoadoutListPage.res"; }
};

#endif // TF_LOADOUT_LIST_H
