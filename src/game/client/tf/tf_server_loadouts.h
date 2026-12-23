//
// Purpose: Chooses the loadout for the server we're on.
//
//			Every server has a loadout of its own, in TF_SERVER_LOADOUT_DIR.
//			The first time we join a server that uses the game's own item
//			schema, its loadout starts as a copy of the default one. On a
//			server with a schema of its own it starts empty, which equips the
//			base items of that schema. Changes made on a server never affect
//			the default loadout, or the other way around.
//
//=============================================================================

#ifndef TF_SERVER_LOADOUTS_H
#define TF_SERVER_LOADOUTS_H
#ifdef _WIN32
#pragma once
#endif

#include "igamesystem.h"
#include "GameEventListener.h"
#include "utlstring.h"

class CTFServerLoadouts : public CAutoGameSystem, public CGameEventListener
{
public:
	CTFServerLoadouts() : CAutoGameSystem( "CTFServerLoadouts" ) {}

	bool	Init() override;
	void	FireGameEvent( IGameEvent *pEvent ) override;

	// Uses the loadout of the server we're joining, creating it if there is none.
	// Called while loading a level, once the server and its item schema are known.
	void	SelectForServer();

	// Goes back to the default loadout. Does nothing if it's already in use.
	void	SelectDefault();

	// The files of every server's loadout
	void	GetLoadoutFiles( CUtlVector< CUtlString > &vecFiles ) const;

	// The loadout of the server we're on, or an empty string
	const char	*GetCurrentServerFile() const { return m_strCurrentServerFile.Get(); }

	// Deletes a server's loadout. If we're on that server, it gets a new one.
	void	DeleteLoadout( const char *pszFile );

private:
	void	Select( const char *pszFile );
	void	SelectCurrentServer();

	// Checks the loadout in use against the item schema in use, if that's a different
	// one than last time, and tells the player about items that aren't available
	void	CheckSchema();

	void	ShowPendingNotice();

	// Unavailable items to tell the player about once they're playing
	int			m_nNoticeItems = 0;
	CUtlString	m_strNoticeServer;

	// The server we last connected to
	CUtlString	m_strServerName;
	CUtlString	m_strServerAddress;		// "<ip>:<port>"
	CUtlString	m_strServerFile;		// Loadout file by address, or by Steam ID if it has a permanent one
	CUtlString	m_strServerAddressFile;	// Loadout file by address

	CUtlString	m_strCurrentServerFile;
};

CTFServerLoadouts &TFServerLoadouts();

#endif // TF_SERVER_LOADOUTS_H
