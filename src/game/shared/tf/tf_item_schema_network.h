//
// Purpose: Sends the server's item schema to clients.
//
//			The schema is too large to go out with the string table baselines
//			a client receives while connecting, so the server only publishes
//			a small header (schema version and compressed size) in the
//			"ItemSchema" string table.
//
//			A client whose schema version differs applies a cached copy of
//			that schema before entities are created. Without one, it asks
//			the server for the LZMA compressed schema once it's in game,
//			receives it as reliable user messages a window at a time, caches
//			it and reconnects to use it. Clients go back to their local
//			schema after disconnecting.
//
//			The schema is sent as binary KeyValues, the parsed schema file
//			without its comments and formatting. The schema version is a CRC
//			of the parsed tree, so it's the same as the text file's.
//
//			The header carries a SHA-256 digest of the compressed schema.
//			Cached schemas are named by that digest and checked against it,
//			and the schema's version is checked against the header once it
//			is parsed. A client that can't get a schema matching the header
//			disconnects rather than play with a different one.
//
//=============================================================================

#ifndef TF_ITEM_SCHEMA_NETWORK_H
#define TF_ITEM_SCHEMA_NETWORK_H
#ifdef _WIN32
#pragma once
#endif

class INetworkStringTable;
class KeyValues;
class CTFPlayer;

#define TF_ITEM_SCHEMA_TABLE_NAME		"ItemSchema"
constexpr int TF_ITEM_SCHEMA_TABLE_SIZE		= 4;			// Must be a power of two
#define TF_ITEM_SCHEMA_HEADER_NAME		"header"

#define TF_ITEM_SCHEMA_MESSAGE			"ItemSchemaData"
#define TF_ITEM_SCHEMA_ACK_COMMAND		"item_schema_ack"
constexpr int TF_ITEM_SCHEMA_CHUNK_SIZE		= 240;			// Bytes of compressed schema per user message (255 max with our fields)
#define TF_ITEM_SCHEMA_WINDOW_SIZE		( TF_ITEM_SCHEMA_CHUNK_SIZE * 64 )	// Bytes sent per acknowledgement

constexpr int TF_ITEM_SCHEMA_DIGEST_SIZE		= 32;			// SHA-256

constexpr uint32 TF_ITEM_SCHEMA_FORMAT_BINARY_KV	= 1;			// LZMA compressed binary KeyValues

struct SItemSchemaNetHeader
{
	uint32 m_unFormat;									// How the schema is encoded, TF_ITEM_SCHEMA_FORMAT_*
	uint32 m_unVersion;									// CEconItemSchema::GetVersion() of the server's schema
	uint32 m_unCompressedSize;							// Size of the LZMA compressed schema
	uint8 m_rgubDigest[ TF_ITEM_SCHEMA_DIGEST_SIZE ];	// SHA-256 of the LZMA compressed schema
};

#ifdef GAME_DLL
// Creates the string table and publishes the header. Must be called from CreateNetworkStringTables().
void TF_CreateItemSchemaStringTable( void );

// Handles a client asking for (the next window of) the compressed schema
void TF_HandleItemSchemaAck( CTFPlayer *pPlayer, KeyValues *pKeyValues );

// Sends windows that clients asked for before they were due. Called every frame.
void TF_UpdateItemSchemaTransfers( void );

// Forgets a disconnecting player's download
void TF_ResetItemSchemaTransfer( CTFPlayer *pPlayer );
#endif

#ifdef CLIENT_DLL
// Where schemas from servers are kept, named by their digest
#define TF_ITEM_SCHEMA_CACHE_DIR		"cache/item_schemas"

// Hooks up the string table on the client. Called from InstallStringTableCallback().
void TF_InstallItemSchemaStringTable( INetworkStringTable *pTable );

// Applies a received schema that couldn't be applied immediately. Called before the
// game systems' LevelInitPreEntity so items are precached from the right schema.
void TF_ApplyPendingItemSchema( void );

// Are we running a schema that a server sent us, now or earlier?
bool TF_IsUsingServerItemSchema( void );

// Applies a cached schema while not connected to a server, to edit a loadout made for it.
// If that fails, we're left with the local schema. The digest is in hex.
bool TF_PreviewItemSchema( const char *pszDigest );

// Goes back to the local schema. Does nothing if we aren't previewing another one.
void TF_EndItemSchemaPreview( void );

// Do we have a cached schema that this version of the game can use?
enum class ECachedItemSchemaState : uint8
{
	Usable,
	Missing,
	OtherLayout,	// Last used by a game with another TF_ITEM_SCHEMA_LAYOUT
};
ECachedItemSchemaState TF_GetCachedItemSchemaState( const char *pszDigest );

// Increase this whenever the structure of the item schema changes in a way that makes
// the game unable to read schemas from before the change, or the other way around.
// Connected clients and servers always agree on it, since they're the same version.
constexpr int TF_ITEM_SCHEMA_LAYOUT		= 1;

// Digest of the schema a server sent us, in hex. Only valid while using one.
void TF_GetServerItemSchemaDigest( char *pszDigest, int nSize );
constexpr int TF_ITEM_SCHEMA_DIGEST_STRING_SIZE	= TF_ITEM_SCHEMA_DIGEST_SIZE * 2 + 1;

// Are we on a server without its schema, waiting to download it?
bool TF_IsItemSchemaDownloadNeeded( void );

// Requests a schema we don't have once in game, and returns to the local schema
// once we're no longer connected to a server that sent one
void TF_UpdateItemSchemaConnectionState( void );
#endif

#endif // TF_ITEM_SCHEMA_NETWORK_H
