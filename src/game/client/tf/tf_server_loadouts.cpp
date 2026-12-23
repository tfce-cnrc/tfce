//
// Purpose: Chooses the loadout for the server we're on
//
//=============================================================================

#include "cbase.h"
#include "tf_server_loadouts.h"
#include "tf_loadout_storage.h"
#include "tf_server_content.h"
#include "tf_item_inventory.h"
#include "tf_item_schema_network.h"
#include "hud_chat.h"
#include "confirm_dialog.h"
#include "econ_ui.h"
#include "character_info_panel.h"
#include "filesystem.h"
#include "vgui/ILocalize.h"
#include "tier3/tier3.h"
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
	ListenForGameEvent( "player_spawn" );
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
// Purpose:
//-----------------------------------------------------------------------------
static void SetCountToken( KeyValues *pTokens, int nCount )
{
	wchar_t wszCount[ 16 ];
	V_snwprintf( wszCount, ARRAYSIZE( wszCount ), L"%d", nCount );
	pTokens->SetWString( "count", wszCount );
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
	if ( FStrEq( pEvent->GetName(), "player_spawn" ) )
	{
		// Joining players also spawn once without a class, while they're still in the menus
		if ( IsValidTFPlayerClass( pEvent->GetInt( "class" ) ) && engine->GetPlayerForUserID( pEvent->GetInt( "userid" ) ) == engine->GetLocalPlayer() )
		{
			ShowPendingNotice();
		}
		return;
	}

	if ( !FStrEq( pEvent->GetName(), "server_spawn" ) )
		return;

	EndEditing();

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
		m_strCurrentServerFile = "";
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

	m_strCurrentServerFile = m_strServerFile;
	SelectCurrentServer();
	TFServerContent().OnServerJoined( m_strCurrentServerFile.Get() );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFServerLoadouts::SelectCurrentServer()
{
	Select( m_strCurrentServerFile.Get() );

	CTFPlayerInventory *pInventory = TFInventoryManager()->GetLocalTFInventory();
	CTFSavedLoadout &loadout = pInventory->GetSavedLoadout();
	loadout.m_Server.m_strName = m_strServerName;
	loadout.m_Server.m_strAddress = m_strServerAddress;
	loadout.m_Server.m_unLastJoined = (uint32)time( nullptr );
	CheckSchema();
	pInventory->SaveLocalLoadout();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFServerLoadouts::SelectDefault()
{
	m_strCurrentServerFile = "";
	Select( TF_DEFAULT_LOADOUT_FILE );

	// The default loadout is always for the game's own schema
	if ( !TF_IsUsingServerItemSchema() )
	{
		CheckSchema();
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFServerLoadouts::GetLoadoutFiles( CUtlVector< CUtlString > &vecFiles ) const
{
	// The engine's search for "*.txt" misses names with other dots in them, on Linux
	FileFindHandle_t hFind;
	for ( const char *pszName = g_pFullFileSystem->FindFirstEx( TF_SERVER_LOADOUT_DIR "/*.*", "MOD", &hFind ); pszName; pszName = g_pFullFileSystem->FindNext( hFind ) )
	{
		if ( !g_pFullFileSystem->FindIsDirectory( hFind ) && FStrEq( V_GetFileExtensionSafe( pszName ), "txt" ) )
		{
			vecFiles.AddToTail( CUtlString( CFmtStr( TF_SERVER_LOADOUT_DIR "/%s", pszName ) ) );
		}
	}
	g_pFullFileSystem->FindClose( hFind );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFServerLoadouts::DeleteLoadout( const char *pszFile )
{
	if ( !V_strnicmp( pszFile, TF_SERVER_LOADOUT_DIR "/", V_strlen( TF_SERVER_LOADOUT_DIR "/" ) ) )
	{
		g_pFullFileSystem->RemoveFile( pszFile, "MOD" );
	}

	if ( !m_strCurrentServerFile.IsEmpty() && m_strCurrentServerFile == pszFile )
	{
		TFInventoryManager()->GetLocalTFInventory()->GetSavedLoadout().Reset();
		SelectCurrentServer();
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
const char *CTFServerLoadouts::GetEditProblem( const char *pszFile, const SLoadoutSchemaInfo &schema ) const
{
	if ( engine->IsConnected() )
	{
		// The item schema can't change while we're on a server
		char szDigest[ TF_ITEM_SCHEMA_DIGEST_STRING_SIZE ];
		TF_GetServerItemSchemaDigest( szDigest, sizeof( szDigest ) );

		const bool bSameSchema = schema.m_bCustom == TF_IsUsingServerItemSchema() && ( !schema.m_bCustom || !V_stricmp( schema.m_strDigest.Get(), szDigest ) );
		return bSameSchema && !TF_IsItemSchemaDownloadNeeded() ? nullptr : "#TF_LoadoutList_Problem_OtherItems";
	}

	if ( schema.m_bCustom )
	{
		switch ( TF_GetCachedItemSchemaState( schema.m_strDigest.Get() ) )
		{
		case ECachedItemSchemaState::Missing:
			return "#TF_LoadoutList_Problem_Missing";
		case ECachedItemSchemaState::OtherLayout:
			return "#TF_LoadoutList_Problem_OtherLayout";
		default:
			break;
		}
	}

	return nullptr;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CTFServerLoadouts::EditLoadout( const char *pszFile, const SLoadoutSchemaInfo &schema )
{
	EndEditing();

	const char *pszProblem = GetEditProblem( pszFile, schema );
	if ( pszProblem )
	{
		ShowMessageBox( "#TF_Loadout_Unmatched_Title", pszProblem );
		return false;
	}

	if ( !FStrEq( TFInventoryManager()->GetLocalTFInventory()->GetSavedLoadout().GetFile(), pszFile ) )
	{
		if ( !engine->IsConnected() && schema.m_bCustom && !TF_PreviewItemSchema( schema.m_strDigest.Get() ) )
		{
			ShowMessageBox( "#TF_Loadout_Unmatched_Title", "#TF_LoadoutList_Problem_Missing" );
			return false;
		}

		m_bEditing = true;
		m_bWasConnected = engine->IsConnected();
		Select( pszFile );
	}

	EconUI()->OpenEconUI();
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Goes back to the loadout and item schema that were in use
//-----------------------------------------------------------------------------
void CTFServerLoadouts::EndEditing()
{
	if ( !m_bEditing )
		return;

	TF_EndItemSchemaPreview();

	// Still editing, so the server isn't sent the loadout that it already has
	Select( m_strCurrentServerFile.IsEmpty() ? TF_DEFAULT_LOADOUT_FILE : m_strCurrentServerFile.Get() );
	m_bEditing = false;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFServerLoadouts::UpdateEditing()
{
	if ( !m_bEditing )
		return;

	auto *pPanel = dynamic_cast< CCharacterInfoPanel * >( EconUI() );
	if ( m_bWasConnected != engine->IsConnected() )
	{
		EconUI()->CloseEconUI();
	}
	else if ( pPanel && pPanel->IsVisible() )
	{
		return;
	}

	EndEditing();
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

		// Whatever the default loadout is missing isn't news
		loadout.m_Schema = defaultLoadout.m_Schema;
	}

	DevMsg( "Using the loadout %s\n", pszFile );
	pInventory->ApplySavedLoadout();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFServerLoadouts::CheckSchema()
{
	CTFPlayerInventory *pInventory = TFInventoryManager()->GetLocalTFInventory();
	CTFSavedLoadout &loadout = pInventory->GetSavedLoadout();

	const bool bCustom = TF_IsUsingServerItemSchema();
	const uint32 unVersion = GetItemSchema()->GetVersion();
	if ( loadout.IsTemporary() || ( loadout.m_Schema.m_unVersion == unVersion && loadout.m_Schema.m_bCustom == bCustom ) )
		return;

	char szDigest[ TF_ITEM_SCHEMA_DIGEST_STRING_SIZE ] = "";
	if ( bCustom )
	{
		TF_GetServerItemSchemaDigest( szDigest, sizeof( szDigest ) );
	}

	loadout.m_Schema.m_bCustom = bCustom;
	loadout.m_Schema.m_strDigest = szDigest;
	loadout.m_Schema.m_unVersion = unVersion;
	pInventory->SaveLocalLoadout();

	const int nUnmatched = loadout.CountUnmatchedItems();
	DevMsg( "Checked the loadout %s against item schema %08X: %d items aren't available\n", loadout.GetFile(), unVersion, nUnmatched );
	if ( nUnmatched == 0 )
		return;

	// Joining players go through a few menus first, and would miss it
	if ( !loadout.IsDefault() )
	{
		m_nNoticeItems = nUnmatched;
		m_strNoticeServer = loadout.m_Server.m_strName;
		return;
	}

	KeyValues::AutoDelete pTokens( "tokens" );
	SetCountToken( pTokens, nUnmatched );
	ShowMessageBox( "#TF_Loadout_Unmatched_Title", "#TF_Loadout_Unmatched_Default", pTokens );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFServerLoadouts::ShowPendingNotice()
{
	if ( m_nNoticeItems == 0 )
		return;

	KeyValues::AutoDelete pTokens( "tokens" );
	SetCountToken( pTokens, m_nNoticeItems );
	m_nNoticeItems = 0;

	wchar_t wszServer[ 256 ];
	g_pVGuiLocalize->ConvertANSIToUnicode( m_strNoticeServer.Get(), wszServer, sizeof( wszServer ) );
	pTokens->SetWString( "server", wszServer );

	wchar_t wszText[ 512 ];
	g_pVGuiLocalize->ConstructString_safe( wszText, "#TF_Loadout_Unmatched_Server", pTokens );
	char szText[ 1024 ];
	g_pVGuiLocalize->ConvertUnicodeToANSI( wszText, szText, sizeof( szText ) );

	auto *pHUDChat = GET_HUDELEMENT( CHudChat );
	if ( pHUDChat )
	{
		pHUDChat->ChatPrintf( 0, CHAT_FILTER_NONE, "%s", szText );
	}
}
