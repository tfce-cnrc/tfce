//========= Copyright Valve Corporation, All rights reserved. ============//
//
//=======================================================================================//

#include "cbase.h"

#if defined( REPLAY_ENABLED )

#include "replaybrowseritemmanager.h"
#include "replaybrowserbasepage.h"
#include "replay/ireplaymoviemanager.h"
#include "replay/ireplaymanager.h"
#include "replay/ireplaymovie.h"

//-----------------------------------------------------------------------------

using namespace vgui;

//-----------------------------------------------------------------------------

extern IClientReplayContext *g_pClientReplayContext;
extern IReplayMovieManager *g_pReplayMovieManager;

//-----------------------------------------------------------------------------

class CReplayItemManager : public IReplayItemManager
{
public:
	int GetItemCount() override
	{
		return g_pReplayManager->GetReplayCount();
	}

	void GetItems( CUtlLinkedList< IQueryableReplayItem *, int > &items ) override
	{
		g_pReplayManager->GetReplaysAsQueryableItems( items );
	}

	IQueryableReplayItem *GetItem( ReplayItemHandle_t hItem ) override
	{
		return static_cast< CReplay * >( g_pReplayManager->GetReplay( (ReplayHandle_t)hItem ) );
	}

	bool AreItemsMovies() override
	{
		return false;
	}

	void DeleteItem( Panel *pPage, ReplayItemHandle_t hItem, bool bNotifyUI ) override
	{
		g_pReplayManager->DeleteReplay( (ReplayHandle_t)hItem, bNotifyUI );
	}
};

//-----------------------------------------------------------------------------

class CMovieItemManager : public IReplayItemManager
{
public:
	int GetItemCount() override
	{
		return g_pReplayMovieManager->GetMovieCount();
	}

	void GetItems( CUtlLinkedList< IQueryableReplayItem *, int > &items ) override
	{
		g_pReplayMovieManager->GetMoviesAsQueryableItems( items );
	}

	IQueryableReplayItem *GetItem( ReplayItemHandle_t hItem ) override
	{
		return g_pReplayMovieManager->GetMovie( (ReplayHandle_t)hItem );
	}

	bool AreItemsMovies() override
	{
		return true;
	}

	void DeleteItem( Panel *pPage, ReplayItemHandle_t hItem, bool bNotifyUI ) override
	{
		CReplayBrowserBasePage *pBasePage = static_cast< CReplayBrowserBasePage * >( pPage );

		// Free the lock so the file is deletable
		pBasePage->FreeDetailsPanelMovieLock();

		// Delete the entry & the file
		g_pReplayMovieManager->DeleteMovie( hItem );
	}
};

//-----------------------------------------------------------------------------

static CReplayItemManager s_ReplayItemManager;
static CMovieItemManager s_MovieItemManager;

//-----------------------------------------------------------------------------

IReplayItemManager *GetReplayItemManager()
{
	return &s_ReplayItemManager;
}

IReplayItemManager *GetReplayMovieItemManager()
{
	return &s_MovieItemManager;
}

IQueryableReplayItem *FindReplayItem( ReplayItemHandle_t hItem, IReplayItemManager **ppItemManager )
{
	static IReplayItemManager *s_pItemManagers[] = { &s_ReplayItemManager, &s_MovieItemManager };

	if ( ppItemManager )
	{
		*ppItemManager = nullptr;
	}

	for ( int i = 0; i < 2; ++i )
	{
		IQueryableReplayItem *pItem = s_pItemManagers[ i ]->GetItem( hItem );
		if ( pItem )
		{
			if ( ppItemManager )
			{
				*ppItemManager = s_pItemManagers[ i ];
			}
			return pItem;
		}
	}
	return nullptr;
}

#endif
