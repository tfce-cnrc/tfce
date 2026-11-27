// Purpose: Dialogs used by the server browser page: server info, password
//          entry and adding a server by address

#ifndef TF_SERVER_DIALOGS_H
#define TF_SERVER_DIALOGS_H
#ifdef _WIN32
#pragma once
#endif

#include <vgui_controls/Frame.h>
#include "steam/isteammatchmaking.h"
#include "steam/matchmakingtypes.h"

namespace vgui
{
	class ListPanel;
	class TextEntry;
	class CheckButton;
}

//-----------------------------------------------------------------------------
// Purpose: Connects to a server, asking for its password first if it has one.
//          Records the server in the Steam history list.
//-----------------------------------------------------------------------------
void TFServerBrowser_Connect( const gameserveritem_t &server );

// Formats an IPv4 address in host byte order as "a.b.c.d:port"
const char *TFServerBrowser_AddressString( uint32 unIP, uint16 usPort );

// Parses "a.b.c.d" or "a.b.c.d:port"; a missing port gives usDefaultPort
bool TFServerBrowser_ParseAddress( const char *pszAddress, uint32 &unIP, uint16 &usPort, uint16 usDefaultPort );

//-----------------------------------------------------------------------------
// Purpose: A small TF-styled popup laid out from a .res file
//-----------------------------------------------------------------------------
class CTFServerDialogBase : public vgui::Frame
{
	DECLARE_CLASS_SIMPLE( CTFServerDialogBase, vgui::Frame );

public:
	CTFServerDialogBase( const char *pszName, const char *pszResFile );

	void			ShowDialog();

	virtual void	ApplySchemeSettings( vgui::IScheme *pScheme ) OVERRIDE;
	virtual void	OnKeyCodeTyped( vgui::KeyCode code ) OVERRIDE;

private:
	CUtlString		m_strResFile;
};

//-----------------------------------------------------------------------------
// Purpose: Asks for a server's password, then connects
//-----------------------------------------------------------------------------
class CTFServerPasswordDialog : public CTFServerDialogBase
{
	DECLARE_CLASS_SIMPLE( CTFServerPasswordDialog, CTFServerDialogBase );

public:
	CTFServerPasswordDialog( const gameserveritem_t &server );

	virtual void	ApplySchemeSettings( vgui::IScheme *pScheme ) OVERRIDE;
	virtual void	OnCommand( const char *pszCommand ) OVERRIDE;

private:
	gameserveritem_t	m_Server;
	vgui::TextEntry		*m_pPassword;
};

//-----------------------------------------------------------------------------
// Purpose: Adds a server to the favorites by its address
//-----------------------------------------------------------------------------
class CTFAddServerDialog : public CTFServerDialogBase
{
	DECLARE_CLASS_SIMPLE( CTFAddServerDialog, CTFServerDialogBase );

public:
	// Posts "ServerAdded" to pTarget once a server was added
	CTFAddServerDialog( vgui::Panel *pTarget );

	virtual void	OnCommand( const char *pszCommand ) OVERRIDE;

private:
	vgui::TextEntry		*m_pAddress;
	vgui::PHandle		m_hTarget;
};

//-----------------------------------------------------------------------------
// Purpose: Live details and players of one server, with an option to join
//          as soon as a slot opens
//-----------------------------------------------------------------------------
class CTFServerInfoDialog : public CTFServerDialogBase,
							public ISteamMatchmakingPingResponse,
							public ISteamMatchmakingPlayersResponse
{
	DECLARE_CLASS_SIMPLE( CTFServerInfoDialog, CTFServerDialogBase );

public:
	CTFServerInfoDialog( const gameserveritem_t &server );
	~CTFServerInfoDialog();

	virtual void	ApplySchemeSettings( vgui::IScheme *pScheme ) OVERRIDE;
	virtual void	OnCommand( const char *pszCommand ) OVERRIDE;
	virtual void	OnTick() OVERRIDE;
	virtual void	OnClose() OVERRIDE;

	// ISteamMatchmakingPingResponse
	virtual void	ServerResponded( gameserveritem_t &server ) OVERRIDE;
	virtual void	ServerFailedToRespond() OVERRIDE;

	// ISteamMatchmakingPlayersResponse
	virtual void	AddPlayerToList( const char *pchName, int nScore, float flTimePlayed ) OVERRIDE;
	virtual void	PlayersFailedToRespond() OVERRIDE;
	virtual void	PlayersRefreshComplete() OVERRIDE;

private:
	void			Refresh();
	void			CancelQueries();
	void			UpdateDetails();

	gameserveritem_t	m_Server;
	bool				m_bResponded;
	HServerQuery		m_hPingQuery;
	HServerQuery		m_hPlayersQuery;
	float				m_flNextRefresh;

	struct SPlayer
	{
		CUtlString	m_strName;
		int			m_nScore;
		float		m_flTimePlayed;
	};
	CUtlVector< SPlayer >	m_vecPendingPlayers;

	vgui::ListPanel		*m_pPlayerList;
	vgui::CheckButton	*m_pJoinWhenFree;
};

#endif // TF_SERVER_DIALOGS_H
