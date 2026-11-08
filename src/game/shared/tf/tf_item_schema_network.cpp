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
#include "../../common/lzma/lzma.h"
#else
#include "tier1/lzmaDecoder.h"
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

	const int nChunks = ( s_bufCompressedSchema.TellPut() + TF_ITEM_SCHEMA_CHUNK_SIZE - 1 ) / TF_ITEM_SCHEMA_CHUNK_SIZE;
	if ( nChunks >= TF_ITEM_SCHEMA_TABLE_SIZE )
	{
		Warning( "Item schema is too large to send to clients (%d bytes compressed).\n", s_bufCompressedSchema.TellPut() );
		s_bufCompressedSchema.Purge();
		return false;
	}

	DevMsg( "Compressed item schema %08X: %d -> %d bytes\n", unVersion, bufText.TellPut(), s_bufCompressedSchema.TellPut() );

	s_unCompressedSchemaVersion = unVersion;
	s_bCompressedSchemaValid = true;
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Creates and fills the string table
//-----------------------------------------------------------------------------
void TF_CreateItemSchemaStringTable( void )
{
	s_pItemSchemaTable = networkstringtable->CreateStringTable( TF_ITEM_SCHEMA_TABLE_NAME, TF_ITEM_SCHEMA_TABLE_SIZE );
	Assert( s_pItemSchemaTable );
	if ( !s_pItemSchemaTable )
		return;

	const uint32 unVersion = GetItemSchema()->GetVersion();
	if ( !CompressItemSchema( unVersion ) )
		return;

	const uint8 *pData = (const uint8 *)s_bufCompressedSchema.Base();
	const int nSize = s_bufCompressedSchema.TellPut();

	SItemSchemaNetHeader header;
	header.m_unVersion = unVersion;
	header.m_unCompressedSize = nSize;
	header.m_unChunkCount = 0;

	for ( int nOffset = 0; nOffset < nSize; nOffset += TF_ITEM_SCHEMA_CHUNK_SIZE )
	{
		const int nChunkSize = MIN( TF_ITEM_SCHEMA_CHUNK_SIZE, nSize - nOffset );
		s_pItemSchemaTable->AddString( true, CNumStr( (int)header.m_unChunkCount ), nChunkSize, pData + nOffset );
		header.m_unChunkCount++;
	}

	// The header goes last, so clients have every chunk once they see it
	s_pItemSchemaTable->AddString( true, TF_ITEM_SCHEMA_HEADER_NAME, sizeof( header ), &header );
}

#endif // GAME_DLL


#ifdef CLIENT_DLL
//=============================================================================
// CLIENT
//=============================================================================

static INetworkStringTable *s_pItemSchemaTable = NULL;
static bool s_bServerSchemaPending = false;		// A received schema waits for the next level init
static bool s_bUsingServerSchema = false;		// We're running a schema a server sent us

static ConVar tf_item_schema_always_apply( "tf_item_schema_always_apply", "0", FCVAR_HIDDEN, "Apply the server's item schema even if it matches ours (for testing)." );

//-----------------------------------------------------------------------------
// Purpose: Item schema in text form, from a server or the local file
//-----------------------------------------------------------------------------
class CDelayedSchemaData_Text : public IDelayedSchemaData
{
public:
	CDelayedSchemaData_Text( CUtlBuffer &buf, uint32 unExpectedVersion )
		: m_unExpectedVersion( unExpectedVersion )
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
// Purpose: Reassembles and applies the server's schema once every chunk arrived
//-----------------------------------------------------------------------------
static void OnItemSchemaHeaderReceived( const SItemSchemaNetHeader &header )
{
	if ( header.m_unVersion == GetItemSchema()->GetVersion() && !tf_item_schema_always_apply.GetBool() )
	{
		DevMsg( "Server item schema %08X matches ours.\n", header.m_unVersion );
		return;
	}

	CUtlBuffer bufCompressed;
	bufCompressed.EnsureCapacity( header.m_unCompressedSize );
	for ( uint32 i = 0; i < header.m_unChunkCount; i++ )
	{
		const int nIndex = s_pItemSchemaTable->FindStringIndex( CNumStr( (int)i ) );
		int nLength = 0;
		const void *pChunk = nIndex != INVALID_STRING_INDEX ? s_pItemSchemaTable->GetStringUserData( nIndex, &nLength ) : NULL;
		if ( !pChunk || nLength <= 0 )
		{
			Warning( "Server item schema is missing chunk %u, keeping our own.\n", i );
			return;
		}

		bufCompressed.Put( pChunk, nLength );
	}

	unsigned char *pCompressed = (unsigned char *)bufCompressed.Base();
	if ( (uint32)bufCompressed.TellPut() != header.m_unCompressedSize || !CLZMA::IsCompressed( pCompressed ) )
	{
		Warning( "Server item schema is corrupt, keeping our own.\n" );
		return;
	}

	const unsigned int unActualSize = CLZMA::GetActualSize( pCompressed );
	CUtlBuffer bufText;
	bufText.EnsureCapacity( unActualSize );
	if ( CLZMA::Uncompress( pCompressed, (unsigned char *)bufText.Base() ) != unActualSize )
	{
		Warning( "Unable to decompress the server item schema, keeping our own.\n" );
		return;
	}
	bufText.SeekPut( CUtlBuffer::SEEK_HEAD, unActualSize );

	Msg( "Using the server's item schema (%08X).\n", header.m_unVersion );
	s_bUsingServerSchema = true;
	QueueItemSchema( bufText, header.m_unVersion );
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
	s_pItemSchemaTable = pTable;
	if ( s_pItemSchemaTable )
	{
		s_pItemSchemaTable->SetStringChangedCallback( NULL, OnItemSchemaTableChanged );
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
// Purpose: Goes back to the local schema after leaving a server that sent one
//-----------------------------------------------------------------------------
void TF_UpdateItemSchemaConnectionState( void )
{
	if ( !s_bUsingServerSchema || engine->IsConnected() )
		return;

	s_bUsingServerSchema = false;
	s_pItemSchemaTable = NULL;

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
