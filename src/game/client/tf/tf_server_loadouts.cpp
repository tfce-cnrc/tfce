//
// Purpose: Chooses the loadout for the server we're on
//
//=============================================================================

#include "cbase.h"
#include "tf_server_loadouts.h"
#include "tf_loadout_storage.h"
#include "tf_item_inventory.h"
#include "tf_item_schema_network.h"
#include "filesystem.h"
#include "inetchannelinfo.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

static CTFServerLoadouts s_ServerLoadouts;

CTFServerLoadouts &TFServerLoadouts()
{
	return s_ServerLoadouts;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CTFServerLoadouts::Init()
{
	ListenForGameEvent( "server_spawn" );
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Loadout file for a server address. Anything unusual in the address
//			is replaced, since it becomes a file name.
//-----------------------------------------------------------------------------
static CUtlString GetAddressLoadoutFile( const char *pszAddress )
{
	char szName[ 64 ];
	V_strcpy_safe( szName, pszAddress );
	for ( char *pch = szName; *pch; pch++ )
	{
		if ( !V_isalnum( *pch ) && *pch != '.' )
		{
			*pch = '_';
		}
	}

	return CUtlString( CFmtStr( TF_SERVER_LOADOUT_DIR "/addr_%s.txt", szName ) );
}

//-----------------------------------------------------------------------------
// Purpose: Our own server, demos and SourceTV aren't servers we have a loadout for
//-----------------------------------------------------------------------------
static bool IsOnOtherServer()
{
	INetChannelInfo *pNetChannel = engine->GetNetChannelInfo();
	return pNetChannel && !pNetChannel->IsLoopback() && !engine->IsPlayingDemo() && !engine->IsHLTV();
}

//-----------------------------------------------------------------------------
// Purpose: Remembers which server we're joining
//-----------------------------------------------------------------------------
void CTFServerLoadouts::FireGameEvent( IGameEvent *pEvent )
{
	if ( !FStrEq( pEvent->GetName(), "server_spawn" ) )
		return;

	if ( !IsOnOtherServer() )
	{
		m_strServerFile = "";
		return;
	}

	m_strServerName = pEvent->GetString( "hostname" );
	m_strServerAddress = CFmtStr( "%s:%d", pEvent->GetString( "address" ), pEvent->GetInt( "port" ) );
	m_strServerAddressFile = GetAddressLoadoutFile( m_strServerAddress.Get() );
	m_strServerFile = m_strServerAddressFile;

	// Only servers that log in with an account keep their Steam ID. Others get a new one every time.
	const char *pszSteamID = pEvent->GetString( "steamid" );
	CSteamID steamID;
	if ( *pszSteamID && steamID.SetFromStringStrict( pszSteamID, GetUniverse() ) && steamID.BPersistentGameServerAccount() )
	{
		m_strServerFile = CFmtStr( TF_SERVER_LOADOUT_DIR "/steam_%llu.txt", steamID.ConvertToUint64() );
	}

	DevMsg( "Server %s (Steam ID \"%s\") uses the loadout %s\n", m_strServerAddress.Get(), pszSteamID, m_strServerFile.Get() );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFServerLoadouts::SelectForServer()
{
	if ( !IsOnOtherServer() || m_strServerFile.IsEmpty() )
	{
		SelectDefault();
		return;
	}

	CTFPlayerInventory *pInventory = TFInventoryManager()->GetLocalTFInventory();
	CTFSavedLoadout &loadout = pInventory->GetSavedLoadout();

	// We'll connect again once we have the server's schema. Until then, any item
	// we'd pick could be a different one to the server.
	if ( TF_IsItemSchemaDownloadNeeded() )
	{
		loadout.Reset();
		pInventory->ApplySavedLoadout();
		return;
	}

	// The server started logging in with an account since we last joined it
	if ( m_strServerFile != m_strServerAddressFile
		&& !g_pFullFileSystem->FileExists( m_strServerFile.Get(), "MOD" )
		&& g_pFullFileSystem->FileExists( m_strServerAddressFile.Get(), "MOD" ) )
	{
		g_pFullFileSystem->RenameFile( m_strServerAddressFile.Get(), m_strServerFile.Get(), "MOD" );
	}

	Select( m_strServerFile.Get() );

	loadout.m_Server.m_strName = m_strServerName;
	loadout.m_Server.m_strAddress = m_strServerAddress;
	loadout.m_Server.m_unLastJoined = (uint32)time( nullptr );
	pInventory->SaveLocalLoadout();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFServerLoadouts::SelectDefault()
{
	Select( TF_DEFAULT_LOADOUT_FILE );
}

//-----------------------------------------------------------------------------
// Purpose: Replaces the loadout in use, unless it's the same one already
//-----------------------------------------------------------------------------
void CTFServerLoadouts::Select( const char *pszFile )
{
	CTFPlayerInventory *pInventory = TFInventoryManager()->GetLocalTFInventory();
	CTFSavedLoadout &loadout = pInventory->GetSavedLoadout();
	if ( V_strcmp( loadout.GetFile(), pszFile ) == 0 )
		return;

	if ( !loadout.Load( pszFile ) && !loadout.IsDefault() && !TF_IsUsingServerItemSchema() )
	{
		CTFSavedLoadout defaultLoadout;
		(void)defaultLoadout.Load( TF_DEFAULT_LOADOUT_FILE );
		loadout.CopyPicksFrom( defaultLoadout );
	}

	DevMsg( "Using the loadout %s\n", pszFile );
	pInventory->ApplySavedLoadout();
}
