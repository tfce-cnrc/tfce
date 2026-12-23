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
#include "confirm_dialog.h"
#include "tf_server_loadouts.h"
#include "tf_server_content.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define TF_ITEM_SCHEMA_FILE		"scripts/items/items_game.txt"

//=============================================================================
// SHA-256 (FIPS 180-4) of the compressed schema
//=============================================================================

static const uint32 s_rgunSHA256RoundConstants[64] =
{
	0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
	0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
	0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
	0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
	0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
	0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
	0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
	0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2,
};

static inline uint32 SHA256_RotateRight( uint32 x, int n )
{
	return ( x >> n ) | ( x << ( 32 - n ) );
}

static void SHA256_Transform( uint32 *pState, const uint8 *pBlock )
{
	uint32 w[64];
	for ( int i = 0; i < 16; i++ )
	{
		w[i] = ( (uint32)pBlock[ i * 4 ] << 24 ) | ( (uint32)pBlock[ i * 4 + 1 ] << 16 ) | ( (uint32)pBlock[ i * 4 + 2 ] << 8 ) | (uint32)pBlock[ i * 4 + 3 ];
	}

	for ( int i = 16; i < 64; i++ )
	{
		const uint32 s0 = SHA256_RotateRight( w[ i - 15 ], 7 ) ^ SHA256_RotateRight( w[ i - 15 ], 18 ) ^ ( w[ i - 15 ] >> 3 );
		const uint32 s1 = SHA256_RotateRight( w[ i - 2 ], 17 ) ^ SHA256_RotateRight( w[ i - 2 ], 19 ) ^ ( w[ i - 2 ] >> 10 );
		w[i] = w[ i - 16 ] + s0 + w[ i - 7 ] + s1;
	}

	uint32 a = pState[0], b = pState[1], c = pState[2], d = pState[3];
	uint32 e = pState[4], f = pState[5], g = pState[6], h = pState[7];

	for ( int i = 0; i < 64; i++ )
	{
		const uint32 S1 = SHA256_RotateRight( e, 6 ) ^ SHA256_RotateRight( e, 11 ) ^ SHA256_RotateRight( e, 25 );
		const uint32 ch = ( e & f ) ^ ( ~e & g );
		const uint32 t1 = h + S1 + ch + s_rgunSHA256RoundConstants[i] + w[i];
		const uint32 S0 = SHA256_RotateRight( a, 2 ) ^ SHA256_RotateRight( a, 13 ) ^ SHA256_RotateRight( a, 22 );
		const uint32 maj = ( a & b ) ^ ( a & c ) ^ ( b & c );
		const uint32 t2 = S0 + maj;

		h = g;
		g = f;
		f = e;
		e = d + t1;
		d = c;
		c = b;
		b = a;
		a = t1 + t2;
	}

	pState[0] += a; pState[1] += b; pState[2] += c; pState[3] += d;
	pState[4] += e; pState[5] += f; pState[6] += g; pState[7] += h;
}

static void ComputeItemSchemaDigest( const void *pData, uint32 unSize, uint8 *pubDigest )
{
	uint32 rgunState[8] = { 0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 };

	const auto *pubData = (const uint8 *)pData;
	uint32 unRemaining = unSize;
	while ( unRemaining >= 64 )
	{
		SHA256_Transform( rgunState, pubData );
		pubData += 64;
		unRemaining -= 64;
	}

	// Pad with a 1 bit, zeros and the message length in bits
	uint8 rgubTail[128];
	V_memset( rgubTail, 0, sizeof( rgubTail ) );
	if ( unRemaining )
	{
		V_memcpy( rgubTail, pubData, unRemaining );
	}
	rgubTail[ unRemaining ] = 0x80;

	const int nTailSize = ( unRemaining + 1 + 8 <= 64 ) ? 64 : 128;
	const uint64 unBits = (uint64)unSize * 8;
	for ( int i = 0; i < 8; i++ )
	{
		rgubTail[ nTailSize - 1 - i ] = (uint8)( unBits >> ( i * 8 ) );
	}

	SHA256_Transform( rgunState, rgubTail );
	if ( nTailSize == 128 )
	{
		SHA256_Transform( rgunState, rgubTail + 64 );
	}

	for ( int i = 0; i < 8; i++ )
	{
		pubDigest[ i * 4 ]     = (uint8)( rgunState[i] >> 24 );
		pubDigest[ i * 4 + 1 ] = (uint8)( rgunState[i] >> 16 );
		pubDigest[ i * 4 + 2 ] = (uint8)( rgunState[i] >> 8 );
		pubDigest[ i * 4 + 3 ] = (uint8)( rgunState[i] );
	}
}

#ifdef GAME_DLL
//=============================================================================
// SERVER
//=============================================================================

static INetworkStringTable *s_pItemSchemaTable = nullptr;

// The compressed schema is cached since compressing it takes a moment
static CUtlBuffer s_bufCompressedSchema;
static uint32 s_unCompressedSchemaVersion = 0;
static uint8 s_rgubCompressedSchemaDigest[ TF_ITEM_SCHEMA_DIGEST_SIZE ];
static bool s_bCompressedSchemaValid = false;

// Acknowledgements cost a client next to nothing, so windows are paced to this rate
// rather than sent the moment they're asked for, and a client may only start the
// download a few times per connection. A client that needs the schema downloads it
// once and reconnects.
static ConVar tf_item_schema_send_rate( "tf_item_schema_send_rate", "131072", FCVAR_NONE, "Bytes per second of compressed item schema sent to each downloading client.", true, TF_ITEM_SCHEMA_WINDOW_SIZE, false, 0.0f );
constexpr int TF_ITEM_SCHEMA_MAX_STARTS		= 3;		// Downloads a client may start per connection
constexpr double TF_ITEM_SCHEMA_RESTART_DELAY	= 2.0;		// Seconds between starts

// Progress of each player's download
struct SItemSchemaTransfer
{
	uint32	m_unNextOffset;		// End of the last window we sent
	uint32	m_unPendingOffset;	// Window the client asked for before it was due
	bool	m_bWindowPending;	// m_unPendingOffset is waiting to be sent
	int		m_nStarts;			// Downloads started this connection
	double	m_flLastStart;		// When the player last (re)started the download
	double	m_flNextWindowTime;	// Earliest time the next window may be sent
};
static SItemSchemaTransfer s_Transfers[MAX_PLAYERS + 1];

//-----------------------------------------------------------------------------
// Purpose: Converts the schema file to binary KeyValues, checking that it's
//			still the schema the server is running and that the binary form
//			parses back to the same schema
//-----------------------------------------------------------------------------
static bool SerializeItemSchema( uint32 unVersion, CUtlBuffer &bufBinary, int &nTextSize )
{
	CUtlBuffer bufFile;
	if ( !g_pFullFileSystem->ReadFile( TF_ITEM_SCHEMA_FILE, "GAME", bufFile ) )
	{
		Warning( "Unable to read %s to send to clients.\n", TF_ITEM_SCHEMA_FILE );
		return false;
	}
	nTextSize = bufFile.TellPut();

	// Parsed the same way as CEconItemSchema::BInit(). The schema's own copy of the
	// tree can't be used since initializing the schema modifies it.
	CUtlBuffer bufText( bufFile.Base(), bufFile.TellPut(), CUtlBuffer::READ_ONLY | CUtlBuffer::TEXT_BUFFER );
	KeyValues::AutoDelete pKVSchema( new KeyValues( "CEconItemSchema" ) );
	if ( !pKVSchema->LoadFromBuffer( nullptr, bufText ) )
	{
		Warning( "Unable to parse %s to send to clients.\n", TF_ITEM_SCHEMA_FILE );
		return false;
	}

	if ( CEconItemSchema::CalculateKeyValuesVersion( pKVSchema ) != unVersion )
	{
		Warning( "%s changed since the server loaded it, so it can't be sent to clients.\n", TF_ITEM_SCHEMA_FILE );
		return false;
	}

	if ( !pKVSchema->WriteAsBinary( bufBinary ) )
	{
		Warning( "Unable to convert %s to send to clients.\n", TF_ITEM_SCHEMA_FILE );
		return false;
	}

	// Clients check the version of the schema they parse, so make sure it survives the trip
	CUtlBuffer bufCheck( bufBinary.Base(), bufBinary.TellPut(), CUtlBuffer::READ_ONLY );
	KeyValues::AutoDelete pKVCheck( new KeyValues( "CEconItemSchema" ) );
	if ( !pKVCheck->ReadAsBinary( bufCheck ) || CEconItemSchema::CalculateKeyValuesVersion( pKVCheck ) != unVersion )
	{
		Warning( "The binary form of %s doesn't match it, so it can't be sent to clients.\n", TF_ITEM_SCHEMA_FILE );
		return false;
	}

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Compresses the schema the server is running
//-----------------------------------------------------------------------------
static bool CompressItemSchema( uint32 unVersion )
{
	if ( s_bCompressedSchemaValid && s_unCompressedSchemaVersion == unVersion )
		return true;

	s_bCompressedSchemaValid = false;
	s_bufCompressedSchema.Purge();

	CUtlBuffer bufBinary;
	int nTextSize = 0;
	if ( !SerializeItemSchema( unVersion, bufBinary, nTextSize ) )
		return false;

	unsigned int unCompressedSize = 0;
	unsigned char *pCompressed = LZMA_Compress( (unsigned char *)bufBinary.Base(), bufBinary.TellPut(), &unCompressedSize );
	if ( !pCompressed )
	{
		Warning( "Unable to compress %s to send to clients.\n", TF_ITEM_SCHEMA_FILE );
		return false;
	}

	s_bufCompressedSchema.Put( pCompressed, unCompressedSize );
	free( pCompressed );

	ComputeItemSchemaDigest( s_bufCompressedSchema.Base(), s_bufCompressedSchema.TellPut(), s_rgubCompressedSchemaDigest );

	DevMsg( "Compressed item schema %08X: %d bytes of text -> %d binary -> %d compressed\n", unVersion, nTextSize, bufBinary.TellPut(), s_bufCompressedSchema.TellPut() );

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
	header.m_unFormat = TF_ITEM_SCHEMA_FORMAT_BINARY_KV;
	header.m_unVersion = unVersion;
	header.m_unCompressedSize = s_bufCompressedSchema.TellPut();
	V_memcpy( header.m_rgubDigest, s_rgubCompressedSchemaDigest, sizeof( header.m_rgubDigest ) );
	s_pItemSchemaTable->AddString( true, TF_ITEM_SCHEMA_HEADER_NAME, sizeof( header ), &header );
}

//-----------------------------------------------------------------------------
// Purpose: Sends the window of the compressed schema starting at unOffset
//-----------------------------------------------------------------------------
static void SendItemSchemaWindow( CTFPlayer *pPlayer, uint32 unOffset )
{
	const auto *pData = (const uint8 *)s_bufCompressedSchema.Base();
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

	SItemSchemaTransfer &transfer = s_Transfers[ pPlayer->entindex() ];
	transfer.m_unNextOffset = unEnd;
	transfer.m_bWindowPending = false;
	transfer.m_flNextWindowTime = Plat_FloatTime() + (double)( unEnd - unOffset ) / tf_item_schema_send_rate.GetFloat();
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
	const auto unVersion = (uint32)pKeyValues->GetInt( "version" );
	if ( unVersion != s_unCompressedSchemaVersion )
	{
		DevMsg( 2, "Ignoring item schema ack for %08X from %s\n", unVersion, pPlayer->GetPlayerName() );
		return;
	}

	SItemSchemaTransfer &transfer = s_Transfers[ iPlayer ];
	const double flNow = Plat_FloatTime();
	const auto unOffset = (uint32)pKeyValues->GetInt( "offset" );
	if ( unOffset == 0 )
	{
		// Starting over, which nobody needs to do often
		if ( transfer.m_nStarts >= TF_ITEM_SCHEMA_MAX_STARTS
			|| ( transfer.m_nStarts > 0 && flNow - transfer.m_flLastStart < TF_ITEM_SCHEMA_RESTART_DELAY ) )
		{
			DevMsg( 2, "Ignoring item schema restart from %s\n", pPlayer->GetPlayerName() );
			return;
		}

		transfer.m_nStarts++;
		transfer.m_flLastStart = flNow;
		DevMsg( "Sending the item schema to %s\n", pPlayer->GetPlayerName() );
	}
	else if ( transfer.m_nStarts == 0 || transfer.m_bWindowPending
		|| unOffset != transfer.m_unNextOffset || unOffset >= (uint32)s_bufCompressedSchema.TellPut() )
	{
		// Only send each window once, when the previous one arrived
		DevMsg( 2, "Ignoring item schema ack at %u from %s (expected %u)\n", unOffset, pPlayer->GetPlayerName(), transfer.m_unNextOffset );
		return;
	}

	if ( flNow < transfer.m_flNextWindowTime )
	{
		// Too soon after the last window, TF_UpdateItemSchemaTransfers() sends it when it's due
		transfer.m_unPendingOffset = unOffset;
		transfer.m_bWindowPending = true;
		return;
	}

	DevMsg( 2, "Sending item schema window at %u to %s\n", unOffset, pPlayer->GetPlayerName() );
	SendItemSchemaWindow( pPlayer, unOffset );
}

//-----------------------------------------------------------------------------
// Purpose: Sends windows that were asked for before they were due
//-----------------------------------------------------------------------------
void TF_UpdateItemSchemaTransfers( void )
{
	if ( !s_bCompressedSchemaValid )
		return;

	const double flNow = Plat_FloatTime();
	for ( int iPlayer = 1; iPlayer <= gpGlobals->maxClients && iPlayer <= MAX_PLAYERS; iPlayer++ )
	{
		SItemSchemaTransfer &transfer = s_Transfers[ iPlayer ];
		if ( !transfer.m_bWindowPending || flNow < transfer.m_flNextWindowTime )
			continue;

		transfer.m_bWindowPending = false;

		CTFPlayer *pPlayer = ToTFPlayer( UTIL_PlayerByIndex( iPlayer ) );
		if ( !pPlayer || !pPlayer->IsConnected() )
			continue;

		DevMsg( 2, "Sending item schema window at %u to %s\n", transfer.m_unPendingOffset, pPlayer->GetPlayerName() );
		SendItemSchemaWindow( pPlayer, transfer.m_unPendingOffset );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Forgets a player's download so whoever takes their slot starts fresh
//-----------------------------------------------------------------------------
void TF_ResetItemSchemaTransfer( CTFPlayer *pPlayer )
{
	if ( !pPlayer )
		return;

	const int iPlayer = pPlayer->entindex();
	if ( iPlayer < 1 || iPlayer > MAX_PLAYERS )
		return;

	V_memset( &s_Transfers[ iPlayer ], 0, sizeof( s_Transfers[ iPlayer ] ) );
}

#endif // GAME_DLL


#ifdef CLIENT_DLL
//=============================================================================
// CLIENT
//=============================================================================

#define TF_ITEM_SCHEMA_CACHE_DIR		"cache/item_schemas"
constexpr auto TF_ITEM_SCHEMA_MAX_SIZE			= ( 64 * 1024 * 1024 );	// Largest schema we'll decompress
constexpr double TF_ITEM_SCHEMA_DOWNLOAD_TIMEOUT	= 30.0;					// Seconds without progress before giving up

static bool s_bServerSchemaPending = false;		// A received schema waits for the next level init
static bool s_bUsingServerSchema = false;		// We're running a schema a server sent us
static bool s_bServerSchemaFailed = false;		// The last server schema we tried to apply was invalid

// The server's schema we don't have yet
static bool s_bHeaderExpected = false;			// The server has a schema table but hasn't sent its header yet
static bool s_bDownloadNeeded = false;
static bool s_bDownloadStarted = false;
static SItemSchemaNetHeader s_DownloadHeader;
static CUtlBuffer s_bufDownload;
static double s_flLastDownloadProgress = 0.0;

// The schema we last downloaded, in case it couldn't be written to the cache, and so we
// don't keep reconnecting for a schema we can't use
static bool s_bReconnectedForDownload = false;
static uint8 s_rgubReconnectedDigest[ TF_ITEM_SCHEMA_DIGEST_SIZE ];
static CUtlBuffer s_bufLastDownload;

// The schema we're applying, so a cached copy that turns out to be invalid can be removed
static SItemSchemaNetHeader s_ApplyingHeader;

// We aren't on a server, but use a schema that one sent us earlier
static bool s_bPreviewingSchema = false;

// Why we're changing schemas
enum class EItemSchemaPurpose : uint8
{
	Server,			// The server we're joining uses it
	Preview,		// To edit a loadout made for it
	RestoreLocal,	// Back to the schema that comes with the game
};

// Version of the schema that comes with the game, known once a server's schema replaces it
static uint32 s_unLocalSchemaVersion = 0;

// Set when we disconnect because we couldn't get the server's schema, shown once we're out
static bool s_bAbortingConnection = false;
static const char *s_pszAbortReason = nullptr;

static ConVar tf_item_schema_always_apply( "tf_item_schema_always_apply", "0", FCVAR_HIDDEN, "Apply the server's item schema even if it matches ours (for testing)." );

//-----------------------------------------------------------------------------
// Purpose: Item schema from a server, in binary KeyValues form, or the local
//			file, in text form
//-----------------------------------------------------------------------------
class CDelayedSchemaData_Network : public IDelayedSchemaData
{
public:
	CDelayedSchemaData_Network( CUtlBuffer &buf, uint32 unExpectedVersion, bool bFromServer )
		: m_bufSchema( 0, 0, bFromServer ? 0 : CUtlBuffer::TEXT_BUFFER )
		, m_unExpectedVersion( unExpectedVersion )
		, m_bFromServer( bFromServer )
	{
		m_bufSchema.Put( buf.Base(), buf.TellPut() );
	}

	bool InitializeSchema( CEconItemSchema *pItemSchema ) OVERRIDE
	{
		if ( !m_bFromServer )
			return InitializeSchemaInternal( pItemSchema, m_bufSchema, false, m_unExpectedVersion );

		// A server's schema has to be exactly the one it advertised, so a version mismatch is
		// an error here rather than a warning
		CUtlVector< CUtlString > vecErrors;
		bool bSuccess = pItemSchema->BInitBinaryBuffer( m_bufSchema, &vecErrors );
		if ( bSuccess && pItemSchema->GetVersion() != m_unExpectedVersion )
		{
			Warning( "The server's item schema is version %08X, but it advertised %08X.\n", pItemSchema->GetVersion(), m_unExpectedVersion );
			bSuccess = false;
		}

		s_bServerSchemaFailed = !bSuccess;
		if ( bSuccess )
			return true;

		Warning( "Unable to apply the server's item schema.\n" );
		FOR_EACH_VEC( vecErrors, i )
		{
			Warning( "%s\n", vecErrors[i].Get() );
		}

		// Go back to the local schema, loaded the same way as at startup
		vecErrors.Purge();
		if ( !pItemSchema->BInit( TF_ITEM_SCHEMA_FILE, "GAME", &vecErrors ) )
		{
			FOR_EACH_VEC( vecErrors, i )
			{
				Warning( "%s\n", vecErrors[i].Get() );
			}
		}
		return false;
	}

private:
	CUtlBuffer	m_bufSchema;
	uint32		m_unExpectedVersion;
	bool		m_bFromServer;
};

//-----------------------------------------------------------------------------
// Purpose: Cached schemas are named by the digest of their compressed data
//-----------------------------------------------------------------------------
static void GetItemSchemaCacheFile( const uint8 *pubDigest, char *pszFile, int nSize )
{
	char szDigest[ TF_ITEM_SCHEMA_DIGEST_STRING_SIZE ];
	V_binarytohex( pubDigest, TF_ITEM_SCHEMA_DIGEST_SIZE, szDigest, sizeof( szDigest ) );
	V_snprintf( pszFile, nSize, TF_ITEM_SCHEMA_CACHE_DIR "/%s.lzma", szDigest );
}

static bool ItemSchemaDigestsMatch( const uint8 *pubDigestA, const uint8 *pubDigestB )
{
	return V_memcmp( pubDigestA, pubDigestB, TF_ITEM_SCHEMA_DIGEST_SIZE ) == 0;
}

//-----------------------------------------------------------------------------
// Purpose: Disconnects because we can't get a valid schema from the server.
//			The reason is shown once we're out.
//-----------------------------------------------------------------------------
static void AbortItemSchemaConnection( const char *pszReasonToken, const char *pszDetails )
{
	Warning( "Disconnecting: %s\n", pszDetails );

	s_bDownloadNeeded = false;
	s_bDownloadStarted = false;
	s_bufDownload.Purge();
	s_bHeaderExpected = false;

	if ( s_bAbortingConnection )
		return;

	s_bAbortingConnection = true;
	s_pszAbortReason = pszReasonToken;
	engine->ClientCmd_Unrestricted( "disconnect\n" );
}

//-----------------------------------------------------------------------------
// Purpose: Checks that compressed data is exactly the schema in the header,
//			then decompresses it, checking the data is sane first since it
//			came from a server
//-----------------------------------------------------------------------------
static bool DecompressItemSchema( CUtlBuffer &bufCompressed, const SItemSchemaNetHeader &header, CUtlBuffer &bufSchema )
{
	const unsigned int unCompressed = bufCompressed.TellPut();
	if ( unCompressed != header.m_unCompressedSize || unCompressed < sizeof( lzma_header_t ) )
		return false;

	uint8 rgubDigest[ TF_ITEM_SCHEMA_DIGEST_SIZE ];
	ComputeItemSchemaDigest( bufCompressed.Base(), unCompressed, rgubDigest );
	if ( !ItemSchemaDigestsMatch( rgubDigest, header.m_rgubDigest ) )
		return false;

	auto *pCompressed = (unsigned char *)bufCompressed.Base();
	if ( !CLZMA::IsCompressed( pCompressed ) )
		return false;

	const auto *pHeader = (const lzma_header_t *)pCompressed;
	if ( LittleDWord( pHeader->lzmaSize ) > unCompressed - sizeof( lzma_header_t ) )
		return false;

	const unsigned int unActualSize = CLZMA::GetActualSize( pCompressed );
	if ( unActualSize == 0 || unActualSize > TF_ITEM_SCHEMA_MAX_SIZE )
		return false;

	bufSchema.Purge();
	bufSchema.EnsureCapacity( unActualSize );
	if ( CLZMA::Uncompress( pCompressed, (unsigned char *)bufSchema.Base() ) != unActualSize )
		return false;

	bufSchema.SeekPut( CUtlBuffer::SEEK_HEAD, unActualSize );
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Removes every copy we have of a schema that turned out to be invalid
//-----------------------------------------------------------------------------
static void ForgetItemSchema( const uint8 *pubDigest )
{
	char szCacheFile[ MAX_PATH ];
	GetItemSchemaCacheFile( pubDigest, szCacheFile, sizeof( szCacheFile ) );
	g_pFullFileSystem->RemoveFile( szCacheFile, "MOD" );

	if ( s_bReconnectedForDownload && ItemSchemaDigestsMatch( pubDigest, s_rgubReconnectedDigest ) )
	{
		s_bufLastDownload.Purge();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Disconnects if the server schema we just applied was invalid. If it
//			was for a preview, we're just back to the local schema.
//-----------------------------------------------------------------------------
static void OnServerItemSchemaApplied( EItemSchemaPurpose ePurpose )
{
	if ( !s_bServerSchemaFailed )
	{
		s_bUsingServerSchema = true;
		s_bPreviewingSchema = ePurpose == EItemSchemaPurpose::Preview;
		TFServerContent().OnItemSchemaUsed( s_ApplyingHeader );
		return;
	}

	s_bServerSchemaFailed = false;
	s_bUsingServerSchema = false;
	s_bPreviewingSchema = false;
	ForgetItemSchema( s_ApplyingHeader.m_rgubDigest );
	if ( ePurpose == EItemSchemaPurpose::Preview )
		return;

	AbortItemSchemaConnection( "#TF_ItemSchema_Error_Invalid", "The server's item schema is invalid or doesn't match the version it advertised." );
}

//-----------------------------------------------------------------------------
// Purpose: Hands a schema to the item system, applying it now if that's safe.
//			Only the local schema has no header.
//-----------------------------------------------------------------------------
static void QueueItemSchema( CUtlBuffer &bufSchema, EItemSchemaPurpose ePurpose, const SItemSchemaNetHeader *pHeader )
{
	const bool bFromServer = ePurpose != EItemSchemaPurpose::RestoreLocal;
	Assert( bFromServer == ( pHeader != nullptr ) );
	if ( bFromServer )
	{
		s_ApplyingHeader = *pHeader;
		if ( !s_bUsingServerSchema )
		{
			s_unLocalSchemaVersion = GetItemSchema()->GetVersion();
		}
	}

	s_bServerSchemaFailed = false;
	if ( GetItemSchema()->MaybeInitFromBuffer( new CDelayedSchemaData_Network( bufSchema, bFromServer ? pHeader->m_unVersion : 0, bFromServer ) ) )
	{
		s_bServerSchemaPending = false;
		TFInventoryManager()->OnItemSchemaChanged();

		if ( bFromServer )
		{
			OnServerItemSchemaApplied( ePurpose );
		}
	}
	else
	{
		s_bServerSchemaPending = bFromServer;
	}
}

//-----------------------------------------------------------------------------
// Purpose: Goes back to the schema that comes with the game
//-----------------------------------------------------------------------------
static void RestoreLocalItemSchema( void )
{
	if ( !s_bUsingServerSchema )
		return;

	s_bUsingServerSchema = false;
	s_bPreviewingSchema = false;

	CUtlBuffer bufText;
	if ( !g_pFullFileSystem->ReadFile( TF_ITEM_SCHEMA_FILE, "GAME", bufText ) )
	{
		Warning( "Unable to read %s to restore the local item schema.\n", TF_ITEM_SCHEMA_FILE );
		return;
	}

	Msg( "Restoring the local item schema.\n" );
	QueueItemSchema( bufText, EItemSchemaPurpose::RestoreLocal, nullptr );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool TF_IsUsingServerItemSchema( void )
{
	return s_bUsingServerSchema;
}

void TF_GetServerItemSchemaDigest( char *pszDigest, int nSize )
{
	V_binarytohex( s_ApplyingHeader.m_rgubDigest, sizeof( s_ApplyingHeader.m_rgubDigest ), pszDigest, nSize );
}

bool TF_IsItemSchemaDownloadNeeded( void )
{
	return s_bDownloadNeeded;
}

//-----------------------------------------------------------------------------
// Purpose: Finds a schema we used before. Digests can come from files that
//			players may have changed, so anything but a digest is rejected.
//-----------------------------------------------------------------------------
static bool FindCachedItemSchema( const char *pszDigest, SItemSchemaNetHeader &header )
{
	const SCachedItemSchema *pSchema = TFServerContent().FindItemSchema( pszDigest );
	if ( !pSchema || V_strlen( pszDigest ) != TF_ITEM_SCHEMA_DIGEST_SIZE * 2 )
		return false;

	header.m_unFormat = TF_ITEM_SCHEMA_FORMAT_BINARY_KV;
	header.m_unVersion = pSchema->m_unVersion;
	header.m_unCompressedSize = pSchema->m_unCompressedSize;
	V_hextobinary( pszDigest, TF_ITEM_SCHEMA_DIGEST_SIZE * 2, header.m_rgubDigest, sizeof( header.m_rgubDigest ) );

	char szCacheFile[ MAX_PATH ];
	GetItemSchemaCacheFile( header.m_rgubDigest, szCacheFile, sizeof( szCacheFile ) );
	return g_pFullFileSystem->FileExists( szCacheFile, "MOD" );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
ECachedItemSchemaState TF_GetCachedItemSchemaState( const char *pszDigest )
{
	SItemSchemaNetHeader header;
	if ( !FindCachedItemSchema( pszDigest, header ) )
		return ECachedItemSchemaState::Missing;

	return TFServerContent().FindItemSchema( pszDigest )->m_nLayout == TF_ITEM_SCHEMA_LAYOUT ? ECachedItemSchemaState::Usable : ECachedItemSchemaState::OtherLayout;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool TF_PreviewItemSchema( const char *pszDigest )
{
	if ( engine->IsConnected() || TF_GetCachedItemSchemaState( pszDigest ) != ECachedItemSchemaState::Usable )
		return false;

	SItemSchemaNetHeader header;
	(void)FindCachedItemSchema( pszDigest, header );

	char szCacheFile[ MAX_PATH ];
	GetItemSchemaCacheFile( header.m_rgubDigest, szCacheFile, sizeof( szCacheFile ) );

	CUtlBuffer bufCompressed, bufSchema;
	if ( !g_pFullFileSystem->ReadFile( szCacheFile, "MOD", bufCompressed ) || !DecompressItemSchema( bufCompressed, header, bufSchema ) )
	{
		Warning( "Cached item schema %s is corrupt.\n", szCacheFile );
		ForgetItemSchema( header.m_rgubDigest );
		return false;
	}

	DevMsg( "Previewing item schema %08X.\n", header.m_unVersion );
	QueueItemSchema( bufSchema, EItemSchemaPurpose::Preview, &header );
	return s_bPreviewingSchema;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void TF_EndItemSchemaPreview( void )
{
	if ( s_bPreviewingSchema )
	{
		RestoreLocalItemSchema();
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
// Purpose: Uses our copy of the server's schema, or downloads it once we're in game
//-----------------------------------------------------------------------------
static void OnItemSchemaHeaderReceived( const SItemSchemaNetHeader &header )
{
	ResetItemSchemaDownload();
	s_bHeaderExpected = false;

	if ( s_bAbortingConnection )
		return;

	// We came straight from a server with a schema of its own to one using ours
	if ( s_bUsingServerSchema && header.m_unVersion == s_unLocalSchemaVersion && !tf_item_schema_always_apply.GetBool() )
	{
		RestoreLocalItemSchema();
	}

	// The header can be seen twice while connecting, don't apply the same schema again
	const bool bForce = tf_item_schema_always_apply.GetBool() && !s_bUsingServerSchema;
	if ( header.m_unVersion == GetItemSchema()->GetVersion() && !bForce )
	{
		DevMsg( "Server item schema %08X matches ours.\n", header.m_unVersion );
		return;
	}

	if ( header.m_unCompressedSize < sizeof( lzma_header_t ) || header.m_unCompressedSize > TF_ITEM_SCHEMA_MAX_SIZE )
	{
		AbortItemSchemaConnection( "#TF_ItemSchema_Error_Invalid", "The server advertised an item schema with an invalid size." );
		return;
	}

	if ( header.m_unFormat != TF_ITEM_SCHEMA_FORMAT_BINARY_KV )
	{
		AbortItemSchemaConnection( "#TF_ItemSchema_Error_Incompatible", "The server's item schema is in a format from an incompatible version of the game." );
		return;
	}

	CUtlBuffer bufSchema;

	// The schema we just downloaded, if it couldn't be cached
	if ( s_bReconnectedForDownload && ItemSchemaDigestsMatch( header.m_rgubDigest, s_rgubReconnectedDigest )
		&& s_bufLastDownload.TellPut() > 0 && DecompressItemSchema( s_bufLastDownload, header, bufSchema ) )
	{
		Msg( "Using the server's item schema (%08X).\n", header.m_unVersion );
		QueueItemSchema( bufSchema, EItemSchemaPurpose::Server, &header );
		return;
	}

	char szCacheFile[ MAX_PATH ];
	GetItemSchemaCacheFile( header.m_rgubDigest, szCacheFile, sizeof( szCacheFile ) );

	CUtlBuffer bufCompressed;
	if ( g_pFullFileSystem->ReadFile( szCacheFile, "MOD", bufCompressed ) )
	{
		if ( DecompressItemSchema( bufCompressed, header, bufSchema ) )
		{
			Msg( "Using the server's item schema (%08X).\n", header.m_unVersion );
			QueueItemSchema( bufSchema, EItemSchemaPurpose::Server, &header );
			return;
		}

		Warning( "Cached item schema %s is corrupt, downloading it again.\n", szCacheFile );
		g_pFullFileSystem->RemoveFile( szCacheFile, "MOD" );
	}

	// We already downloaded this schema and reconnected to use it, so downloading it again won't help
	if ( s_bReconnectedForDownload && ItemSchemaDigestsMatch( header.m_rgubDigest, s_rgubReconnectedDigest ) )
	{
		AbortItemSchemaConnection( "#TF_ItemSchema_Error_Download", "Unable to load the item schema downloaded from the server." );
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
	auto *pKV = new KeyValues( TF_ITEM_SCHEMA_ACK_COMMAND );
	pKV->SetInt( "version", (int)s_DownloadHeader.m_unVersion );
	pKV->SetInt( "offset", (int)unOffset );
	engine->ServerCmdKeyValues( pKV );
}

//-----------------------------------------------------------------------------
// Purpose: Caches a completed download and reconnects to use it
//-----------------------------------------------------------------------------
static void FinishItemSchemaDownload( void )
{
	CUtlBuffer bufSchema;
	if ( !DecompressItemSchema( s_bufDownload, s_DownloadHeader, bufSchema ) )
	{
		AbortItemSchemaConnection( "#TF_ItemSchema_Error_Download", "The item schema downloaded from the server doesn't match the one it advertised." );
		return;
	}

	// Keep it in memory as well, so we can still use it if it can't be cached
	s_bReconnectedForDownload = true;
	V_memcpy( s_rgubReconnectedDigest, s_DownloadHeader.m_rgubDigest, sizeof( s_rgubReconnectedDigest ) );
	s_bufLastDownload.Purge();
	s_bufLastDownload.Put( s_bufDownload.Base(), s_bufDownload.TellPut() );

	char szCacheFile[ MAX_PATH ];
	GetItemSchemaCacheFile( s_DownloadHeader.m_rgubDigest, szCacheFile, sizeof( szCacheFile ) );
	g_pFullFileSystem->CreateDirHierarchy( TF_ITEM_SCHEMA_CACHE_DIR, "MOD" );
	if ( !g_pFullFileSystem->WriteFile( szCacheFile, "MOD", s_bufDownload ) )
	{
		Warning( "Unable to save the server item schema to %s, using it from memory.\n", szCacheFile );
	}

	ResetItemSchemaDownload();

	// The schema can only change before entities are created, so connect again to use it
	Msg( "Downloaded the server's item schema (%08X), reconnecting to use it.\n", s_DownloadHeader.m_unVersion );
	engine->ClientCmd_Unrestricted( "retry\n" );
}

//-----------------------------------------------------------------------------
// Purpose: A piece of the server's compressed schema
//-----------------------------------------------------------------------------
static void __MsgFunc_ItemSchemaData( bf_read &msg )
{
	const auto unVersion = (uint32)msg.ReadLong();
	const auto unOffset = (uint32)msg.ReadLong();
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
		AbortItemSchemaConnection( "#TF_ItemSchema_Error_Download", "Received a bad piece of the server's item schema." );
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
	{
		AbortItemSchemaConnection( "#TF_ItemSchema_Error_Incompatible", "The server's item schema header is from an incompatible version of the game." );
		return;
	}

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

	// The server sends its schema with this table, so it must send the header
	s_bHeaderExpected = true;
	pTable->SetStringChangedCallback( nullptr, OnItemSchemaTableChanged );

	// The table can arrive already filled in, without calling the callback
	for ( int i = 0; i < pTable->GetNumStrings(); i++ )
	{
		OnItemSchemaTableChanged( nullptr, pTable, i, pTable->GetString( i ), nullptr );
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
	s_bServerSchemaFailed = false;
	// A server schema that fails sets s_bServerSchemaFailed, which disconnects below
	(void)GetItemSchema()->BInitFromDelayedBuffer();
	TFInventoryManager()->OnItemSchemaChanged();
	OnServerItemSchemaApplied( EItemSchemaPurpose::Server );
}

//-----------------------------------------------------------------------------
// Purpose: Downloads the server's schema once we're in game, and goes back to
//			the local schema after leaving a server that sent one
//-----------------------------------------------------------------------------
void TF_UpdateItemSchemaConnectionState( void )
{
	TFServerLoadouts().UpdateEditing();

	if ( engine->IsInGame() && s_bHeaderExpected )
	{
		AbortItemSchemaConnection( "#TF_ItemSchema_Error_Invalid", "The server didn't advertise its item schema." );
	}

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
			AbortItemSchemaConnection( "#TF_ItemSchema_Error_Download", "Timed out downloading the server's item schema." );
		}
	}

	if ( engine->IsConnected() )
		return;

	ResetItemSchemaDownload();
	s_bHeaderExpected = false;

	// Tell the player why we left once we're out
	if ( s_bAbortingConnection )
	{
		s_bAbortingConnection = false;
		if ( s_pszAbortReason )
		{
			ShowMessageBox( "#TF_ItemSchema_Error_Title", s_pszAbortReason );
			s_pszAbortReason = nullptr;
		}
	}

	// The loadout being edited can be for another schema
	if ( TFServerLoadouts().IsEditing() )
		return;

	RestoreLocalItemSchema();
	TFServerLoadouts().SelectDefault();
}

#endif // CLIENT_DLL
