//
// Purpose: Sends the server's item schema to clients. See tf_item_schema_network.h.
//
//=============================================================================

#include "cbase.h"
#include "tf_item_schema_network.h"
#include "networkstringtabledefs.h"
#include "econ_item_system.h"
#include "tf_item_inventory.h"
#include "filesystem.h"
#include "utlbuffer.h"

#ifdef GAME_DLL
#include "networkstringtable_gamedll.h"
#include "tf_player.h"
#include "../../common/lzma/lzma.h"
#else
#include "tier1/lzmaDecoder.h"
#include "usermessages.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define TF_ITEM_SCHEMA_FILE		"scripts/items/items_game.txt"

#ifdef GAME_DLL
//=============================================================================
// SERVER
//=============================================================================

static INetworkStringTable *s_pItemSchemaTable = NULL;

// The compressed schema is cached since compressing it takes a moment
static CUtlBuffer s_bufCompressedSchema;
static uint32 s_unCompressedSchemaVersion = 0;
static bool s_bCompressedSchemaValid = false;

// Progress of each player's download
struct SItemSchemaTransfer
{
	uint32	m_unNextOffset;		// End of the last window we sent
	double	m_flLastStart;		// When the player last (re)started the download
};
static SItemSchemaTransfer s_Transfers[MAX_PLAYERS + 1];

//-----------------------------------------------------------------------------
// Purpose: Compresses the schema file the server is running
//-----------------------------------------------------------------------------
static bool CompressItemSchema( uint32 unVersion )
{
	if ( s_bCompressedSchemaValid && s_unCompressedSchemaVersion == unVersion )
		return true;

	s_bCompressedSchemaValid = false;
	s_bufCompressedSchema.Purge();

	CUtlBuffer bufText;
	if ( !g_pFullFileSystem->ReadFile( TF_ITEM_SCHEMA_FILE, "GAME", bufText ) )
	{
		Warning( "Unable to read %s to send to clients.\n", TF_ITEM_SCHEMA_FILE );
		return false;
	}

	unsigned int unCompressedSize = 0;
	unsigned char *pCompressed = LZMA_Compress( (unsigned char *)bufText.Base(), bufText.TellPut(), &unCompressedSize );
	if ( !pCompressed )
	{
		Warning( "Unable to compress %s to send to clients.\n", TF_ITEM_SCHEMA_FILE );
		return false;
	}

	s_bufCompressedSchema.Put( pCompressed, unCompressedSize );
	free( pCompressed );

	DevMsg( "Compressed item schema %08X: %d -> %d bytes\n", unVersion, bufText.TellPut(), s_bufCompressedSchema.TellPut() );

	s_unCompressedSchemaVersion = unVersion;
	s_bCompressedSchemaValid = true;
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Creates the string table and publishes the header
//-----------------------------------------------------------------------------
void TF_CreateItemSchemaStringTable( void )
{
	V_memset( s_Transfers, 0, sizeof( s_Transfers ) );

	s_pItemSchemaTable = networkstringtable->CreateStringTable( TF_ITEM_SCHEMA_TABLE_NAME, TF_ITEM_SCHEMA_TABLE_SIZE );
	Assert( s_pItemSchemaTable );
	if ( !s_pItemSchemaTable )
		return;

	const uint32 unVersion = GetItemSchema()->GetVersion();
	if ( !CompressItemSchema( unVersion ) )
		return;

	SItemSchemaNetHeader header;
	header.m_unVersion = unVersion;
	header.m_unCompressedSize = s_bufCompressedSchema.TellPut();
	s_pItemSchemaTable->AddString( true, TF_ITEM_SCHEMA_HEADER_NAME, sizeof( header ), &header );
}

//-----------------------------------------------------------------------------
// Purpose: Sends the window of the compressed schema starting at unOffset
//-----------------------------------------------------------------------------
static void SendItemSchemaWindow( CTFPlayer *pPlayer, uint32 unOffset )
{
	const uint8 *pData = (const uint8 *)s_bufCompressedSchema.Base();
	const uint32 unSize = s_bufCompressedSchema.TellPut();
	const uint32 unEnd = MIN( unOffset + TF_ITEM_SCHEMA_WINDOW_SIZE, unSize );

	CSingleUserRecipientFilter filter( pPlayer );
	filter.MakeReliable();

	for ( uint32 unChunk = unOffset; unChunk < unEnd; unChunk += TF_ITEM_SCHEMA_CHUNK_SIZE )
	{
		const int nLength = MIN( TF_ITEM_SCHEMA_CHUNK_SIZE, unEnd - unChunk );
		UserMessageBegin( filter, TF_ITEM_SCHEMA_MESSAGE );
			WRITE_LONG( (int)s_unCompressedSchemaVersion );
			WRITE_LONG( (int)unChunk );
			WRITE_SHORT( nLength );
			WRITE_BITS( pData + unChunk, nLength * 8 );
		MessageEnd();
	}

	s_Transfers[ pPlayer->entindex() ].m_unNextOffset = unEnd;
}

//-----------------------------------------------------------------------------
// Purpose: A client asks for the schema (offset 0) or acknowledges the window
//			ending at offset and wants the next one
//-----------------------------------------------------------------------------
void TF_HandleItemSchemaAck( CTFPlayer *pPlayer, KeyValues *pKeyValues )
{
	if ( !pPlayer || !s_bCompressedSchemaValid )
		return;

	const int iPlayer = pPlayer->entindex();
	if ( iPlayer < 1 || iPlayer > MAX_PLAYERS )
		return;

	// The client asked for a schema we're no longer running, it'll see the new header
	const uint32 unVersion = (uint32)pKeyValues->GetInt( "version" );
	if ( unVersion != s_unCompressedSchemaVersion )
	{
		DevMsg( 2, "Ignoring item schema ack for %08X from %s\n", unVersion, pPlayer->GetPlayerName() );
		return;
	}

	SItemSchemaTransfer &transfer = s_Transfers[ iPlayer ];
	const uint32 unOffset = (uint32)pKeyValues->GetInt( "offset" );
	if ( unOffset == 0 )
	{
		// Starting over, which nobody needs to do often
		const double flNow = Plat_FloatTime();
		if ( transfer.m_flLastStart != 0.0 && flNow - transfer.m_flLastStart < 2.0 )
		{
			DevMsg( 2, "Ignoring item schema restart from %s\n", pPlayer->GetPlayerName() );
			return;
		}

		transfer.m_flLastStart = flNow;
		DevMsg( "Sending the item schema to %s\n", pPlayer->GetPlayerName() );
	}
	else if ( unOffset != transfer.m_unNextOffset || unOffset >= (uint32)s_bufCompressedSchema.TellPut() )
	{
		// Only send each window once, when the previous one arrived
		DevMsg( 2, "Ignoring item schema ack at %u from %s (expected %u)\n", unOffset, pPlayer->GetPlayerName(), transfer.m_unNextOffset );
		return;
	}

	DevMsg( 2, "Sending item schema window at %u to %s\n", unOffset, pPlayer->GetPlayerName() );
	SendItemSchemaWindow( pPlayer, unOffset );
}

#endif // GAME_DLL


#ifdef CLIENT_DLL
//=============================================================================
// CLIENT
//=============================================================================

#define TF_ITEM_SCHEMA_CACHE_DIR		"cache/item_schemas"
#define TF_ITEM_SCHEMA_MAX_SIZE			( 64 * 1024 * 1024 )	// Largest schema we'll decompress
#define TF_ITEM_SCHEMA_DOWNLOAD_TIMEOUT	30.0					// Seconds without progress before giving up

static bool s_bServerSchemaPending = false;		// A received schema waits for the next level init
static bool s_bUsingServerSchema = false;		// We're running a schema a server sent us

// The server's schema we don't have yet
static bool s_bDownloadNeeded = false;
static bool s_bDownloadStarted = false;
static SItemSchemaNetHeader s_DownloadHeader;
static CUtlBuffer s_bufDownload;
static double s_flLastDownloadProgress = 0.0;
static uint32 s_unReconnectedForVersion = 0;	// Don't keep reconnecting if the cache doesn't work

static ConVar tf_item_schema_always_apply( "tf_item_schema_always_apply", "0", FCVAR_HIDDEN, "Apply the server's item schema even if it matches ours (for testing)." );

//-----------------------------------------------------------------------------
// Purpose: Item schema in text form, from a server or the local file
//-----------------------------------------------------------------------------
class CDelayedSchemaData_Text : public IDelayedSchemaData
{
public:
	CDelayedSchemaData_Text( CUtlBuffer &buf, uint32 unExpectedVersion )
		: m_bufText( 0, 0, CUtlBuffer::TEXT_BUFFER )
		, m_unExpectedVersion( unExpectedVersion )
	{
		m_bufText.Put( buf.Base(), buf.TellPut() );
	}

	virtual bool InitializeSchema( CEconItemSchema *pItemSchema ) OVERRIDE
	{
		return InitializeSchemaInternal( pItemSchema, m_bufText, false, m_unExpectedVersion );
	}

private:
	CUtlBuffer	m_bufText;
	uint32		m_unExpectedVersion;
};

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
static void GetItemSchemaCacheFile( uint32 unVersion, char *pszFile, int nSize )
{
	V_snprintf( pszFile, nSize, TF_ITEM_SCHEMA_CACHE_DIR "/%08X.lzma", unVersion );
}

//-----------------------------------------------------------------------------
// Purpose: Decompresses a schema, checking the data is sane first since it
//			came from a server
//-----------------------------------------------------------------------------
static bool DecompressItemSchema( CUtlBuffer &bufCompressed, CUtlBuffer &bufText )
{
	const unsigned int unCompressed = bufCompressed.TellPut();
	if ( unCompressed < sizeof( lzma_header_t ) )
		return false;

	unsigned char *pCompressed = (unsigned char *)bufCompressed.Base();
	if ( !CLZMA::IsCompressed( pCompressed ) )
		return false;

	const lzma_header_t *pHeader = (const lzma_header_t *)pCompressed;
	if ( LittleDWord( pHeader->lzmaSize ) > unCompressed - sizeof( lzma_header_t ) )
		return false;

	const unsigned int unActualSize = CLZMA::GetActualSize( pCompressed );
	if ( unActualSize == 0 || unActualSize > TF_ITEM_SCHEMA_MAX_SIZE )
		return false;

	bufText.Purge();
	bufText.EnsureCapacity( unActualSize );
	if ( CLZMA::Uncompress( pCompressed, (unsigned char *)bufText.Base() ) != unActualSize )
		return false;

	bufText.SeekPut( CUtlBuffer::SEEK_HEAD, unActualSize );
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Hands a schema to the item system, applying it now if that's safe
//-----------------------------------------------------------------------------
static void QueueItemSchema( CUtlBuffer &bufText, uint32 unExpectedVersion )
{
	if ( GetItemSchema()->MaybeInitFromBuffer( new CDelayedSchemaData_Text( bufText, unExpectedVersion ) ) )
	{
		s_bServerSchemaPending = false;
		TFInventoryManager()->OnItemSchemaChanged();
	}
	else
	{
		s_bServerSchemaPending = true;
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
static void ResetItemSchemaDownload( void )
{
	s_bDownloadNeeded = false;
	s_bDownloadStarted = false;
	s_bufDownload.Purge();
}

//-----------------------------------------------------------------------------
// Purpose: Uses our cached copy of the server's schema, or downloads it once
//			we're in game
//-----------------------------------------------------------------------------
static void OnItemSchemaHeaderReceived( const SItemSchemaNetHeader &header )
{
	ResetItemSchemaDownload();

	// The header can be seen twice while connecting, don't apply the same schema again
	const bool bForce = tf_item_schema_always_apply.GetBool() && !s_bUsingServerSchema;
	if ( header.m_unVersion == GetItemSchema()->GetVersion() && !bForce )
	{
		DevMsg( "Server item schema %08X matches ours.\n", header.m_unVersion );
		return;
	}

	char szCacheFile[ MAX_PATH ];
	GetItemSchemaCacheFile( header.m_unVersion, szCacheFile, sizeof( szCacheFile ) );

	CUtlBuffer bufCompressed;
	CUtlBuffer bufText;
	if ( g_pFullFileSystem->ReadFile( szCacheFile, "MOD", bufCompressed ) )
	{
		if ( DecompressItemSchema( bufCompressed, bufText ) )
		{
			Msg( "Using the server's item schema (%08X).\n", header.m_unVersion );
			s_bUsingServerSchema = true;
			QueueItemSchema( bufText, header.m_unVersion );
			return;
		}

		Warning( "Cached item schema %s is corrupt, downloading it again.\n", szCacheFile );
		g_pFullFileSystem->RemoveFile( szCacheFile, "MOD" );
	}

	if ( s_unReconnectedForVersion == header.m_unVersion )
	{
		Warning( "Unable to use the downloaded item schema %s, keeping our own.\n", szCacheFile );
		return;
	}

	if ( header.m_unCompressedSize == 0 || header.m_unCompressedSize > TF_ITEM_SCHEMA_MAX_SIZE )
	{
		Warning( "Server item schema has an invalid size, keeping our own.\n" );
		return;
	}

	// We're still connecting, so ask for it once we're in game
	s_DownloadHeader = header;
	s_bDownloadNeeded = true;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
static void SendItemSchemaAck( uint32 unOffset )
{
	KeyValues *pKV = new KeyValues( TF_ITEM_SCHEMA_ACK_COMMAND );
	pKV->SetInt( "version", (int)s_DownloadHeader.m_unVersion );
	pKV->SetInt( "offset", (int)unOffset );
	engine->ServerCmdKeyValues( pKV );
}

//-----------------------------------------------------------------------------
// Purpose: Caches a completed download and reconnects to use it
//-----------------------------------------------------------------------------
static void FinishItemSchemaDownload( void )
{
	CUtlBuffer bufText;
	if ( !DecompressItemSchema( s_bufDownload, bufText ) )
	{
		Warning( "Unable to decompress the server item schema, keeping our own.\n" );
		ResetItemSchemaDownload();
		return;
	}

	char szCacheFile[ MAX_PATH ];
	GetItemSchemaCacheFile( s_DownloadHeader.m_unVersion, szCacheFile, sizeof( szCacheFile ) );
	g_pFullFileSystem->CreateDirHierarchy( TF_ITEM_SCHEMA_CACHE_DIR, "MOD" );
	if ( !g_pFullFileSystem->WriteFile( szCacheFile, "MOD", s_bufDownload ) )
	{
		Warning( "Unable to save the server item schema to %s, keeping our own.\n", szCacheFile );
		ResetItemSchemaDownload();
		return;
	}

	ResetItemSchemaDownload();

	// The schema can only change before entities are created, so connect again to use it
	Msg( "Downloaded the server's item schema (%08X), reconnecting to use it.\n", s_DownloadHeader.m_unVersion );
	s_unReconnectedForVersion = s_DownloadHeader.m_unVersion;
	engine->ClientCmd_Unrestricted( "retry\n" );
}

//-----------------------------------------------------------------------------
// Purpose: A piece of the server's compressed schema
//-----------------------------------------------------------------------------
static void __MsgFunc_ItemSchemaData( bf_read &msg )
{
	const uint32 unVersion = (uint32)msg.ReadLong();
	const uint32 unOffset = (uint32)msg.ReadLong();
	const int nLength = msg.ReadShort();
	if ( !s_bDownloadStarted || unVersion != s_DownloadHeader.m_unVersion )
	{
		DevMsg( "Ignoring item schema data for %08X at %u (downloading: %d)\n", unVersion, unOffset, s_bDownloadStarted );
		return;
	}

	// Messages are reliable so they arrive in order
	const uint32 unReceived = s_bufDownload.TellPut();
	if ( unOffset != unReceived || nLength <= 0 || nLength > TF_ITEM_SCHEMA_CHUNK_SIZE
		|| unReceived + nLength > s_DownloadHeader.m_unCompressedSize )
	{
		Warning( "Received a bad piece of the server item schema, keeping our own.\n" );
		ResetItemSchemaDownload();
		return;
	}

	uint8 chunk[ TF_ITEM_SCHEMA_CHUNK_SIZE ];
	msg.ReadBytes( chunk, nLength );
	s_bufDownload.Put( chunk, nLength );
	s_flLastDownloadProgress = Plat_FloatTime();

	const uint32 unNewReceived = s_bufDownload.TellPut();
	if ( unNewReceived == s_DownloadHeader.m_unCompressedSize )
	{
		FinishItemSchemaDownload();
	}
	else if ( unNewReceived % TF_ITEM_SCHEMA_WINDOW_SIZE == 0 )
	{
		DevMsg( 2, "Received %u of %u item schema bytes\n", unNewReceived, s_DownloadHeader.m_unCompressedSize );
		SendItemSchemaAck( unNewReceived );
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
static void OnItemSchemaTableChanged( void *object, INetworkStringTable *pTable, int stringNumber, const char *newString, void const *newData )
{
	if ( !newString || V_strcmp( newString, TF_ITEM_SCHEMA_HEADER_NAME ) )
		return;

	int nLength = 0;
	const void *pData = pTable->GetStringUserData( stringNumber, &nLength );
	if ( !pData || nLength != sizeof( SItemSchemaNetHeader ) )
		return;

	SItemSchemaNetHeader header;
	V_memcpy( &header, pData, sizeof( header ) );
	OnItemSchemaHeaderReceived( header );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void TF_InstallItemSchemaStringTable( INetworkStringTable *pTable )
{
	static bool s_bHookedMessage = false;
	if ( !s_bHookedMessage )
	{
		usermessages->HookMessage( TF_ITEM_SCHEMA_MESSAGE, __MsgFunc_ItemSchemaData );
		s_bHookedMessage = true;
	}

	ResetItemSchemaDownload();
	if ( !pTable )
		return;

	pTable->SetStringChangedCallback( NULL, OnItemSchemaTableChanged );

	// The table can arrive already filled in, without calling the callback
	for ( int i = 0; i < pTable->GetNumStrings(); i++ )
	{
		OnItemSchemaTableChanged( NULL, pTable, i, pTable->GetString( i ), NULL );
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void TF_ApplyPendingItemSchema( void )
{
	DevMsg( "Item schema level init (server schema pending: %d)\n", s_bServerSchemaPending );
	if ( !s_bServerSchemaPending )
		return;

	s_bServerSchemaPending = false;
	GetItemSchema()->BInitFromDelayedBuffer();
	TFInventoryManager()->OnItemSchemaChanged();
}

//-----------------------------------------------------------------------------
// Purpose: Downloads the server's schema once we're in game, and goes back to
//			the local schema after leaving a server that sent one
//-----------------------------------------------------------------------------
void TF_UpdateItemSchemaConnectionState( void )
{
	if ( s_bDownloadNeeded && engine->IsInGame() )
	{
		if ( !s_bDownloadStarted )
		{
			Msg( "Downloading the server's item schema (%u KB).\n", s_DownloadHeader.m_unCompressedSize / 1024 );
			s_bDownloadStarted = true;
			s_bufDownload.Purge();
			s_bufDownload.EnsureCapacity( s_DownloadHeader.m_unCompressedSize );
			s_flLastDownloadProgress = Plat_FloatTime();
			SendItemSchemaAck( 0 );
		}
		else if ( Plat_FloatTime() - s_flLastDownloadProgress > TF_ITEM_SCHEMA_DOWNLOAD_TIMEOUT )
		{
			Warning( "Timed out downloading the server item schema, keeping our own.\n" );
			ResetItemSchemaDownload();
		}
	}

	if ( !engine->IsConnected() )
	{
		ResetItemSchemaDownload();
	}

	if ( !s_bUsingServerSchema || engine->IsConnected() )
		return;

	s_bUsingServerSchema = false;

	CUtlBuffer bufText;
	if ( !g_pFullFileSystem->ReadFile( TF_ITEM_SCHEMA_FILE, "GAME", bufText ) )
	{
		Warning( "Unable to read %s to restore the local item schema.\n", TF_ITEM_SCHEMA_FILE );
		return;
	}

	Msg( "Restoring the local item schema.\n" );
	QueueItemSchema( bufText, 0 );
}

#endif // CLIENT_DLL
