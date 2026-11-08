//
// Purpose: Sends the server's item schema to clients.
//
//			The server publishes its LZMA compressed items_game.txt in the
//			"ItemSchema" string table: one entry per chunk ("0", "1", ...)
//			followed by a "header" entry. Clients whose schema version differs
//			from the server's apply the received schema before entities are
//			created, and go back to their local schema after disconnecting.
//
//=============================================================================

#ifndef TF_ITEM_SCHEMA_NETWORK_H
#define TF_ITEM_SCHEMA_NETWORK_H
#ifdef _WIN32
#pragma once
#endif

class INetworkStringTable;

#define TF_ITEM_SCHEMA_TABLE_NAME		"ItemSchema"
#define TF_ITEM_SCHEMA_TABLE_SIZE		512			// Max number of chunks, must be a power of two
#define TF_ITEM_SCHEMA_CHUNK_SIZE		8192		// Bytes of compressed schema per chunk
#define TF_ITEM_SCHEMA_HEADER_NAME		"header"

struct SItemSchemaNetHeader
{
	uint32 m_unVersion;				// CEconItemSchema::GetVersion() of the server's schema
	uint32 m_unCompressedSize;		// Total size of all chunks
	uint32 m_unChunkCount;
};

#ifdef GAME_DLL
// Creates and fills the string table. Must be called from CreateNetworkStringTables().
void TF_CreateItemSchemaStringTable( void );
#endif

#ifdef CLIENT_DLL
// Hooks up the string table on the client. Called from InstallStringTableCallback().
void TF_InstallItemSchemaStringTable( INetworkStringTable *pTable );

// Applies a received schema that couldn't be applied immediately. Called before the
// game systems' LevelInitPreEntity so items are precached from the right schema.
void TF_ApplyPendingItemSchema( void );

// Returns to the local schema once we're no longer connected to a server that sent one
void TF_UpdateItemSchemaConnectionState( void );
#endif

#endif // TF_ITEM_SCHEMA_NETWORK_H
