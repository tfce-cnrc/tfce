//
// Purpose: Keeps track of what we downloaded from servers
//
//=============================================================================

#include "cbase.h"
#include "tf_server_content.h"
#include "tf_item_schema_network.h"
#include "filesystem.h"
#include <time.h>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define SERVER_CONTENT_FILE		"cache/server_content.txt"

static CTFServerContent s_ServerContent;

CTFServerContent &TFServerContent()
{
	return s_ServerContent;
}

static bool DigestLessFunc( const CUtlString &strA, const CUtlString &strB )
{
	return V_stricmp( strA.Get(), strB.Get() ) < 0;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CTFServerContent::CTFServerContent()
	: CAutoGameSystem( "CTFServerContent" )
	, m_mapSchemas( DigestLessFunc )
{
}

bool CTFServerContent::Init()
{
	Load();
	return true;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFServerContent::Load()
{
	m_mapSchemas.RemoveAll();

	KeyValues::AutoDelete pFileKV( "server_content" );
	if ( !pFileKV->LoadFromFile( g_pFullFileSystem, SERVER_CONTENT_FILE, "MOD" ) )
		return;

	KeyValues *pSchemasKV = pFileKV->FindKey( "schemas" );
	if ( pSchemasKV )
	{
		FOR_EACH_TRUE_SUBKEY( pSchemasKV, pSchemaKV )
		{
			SCachedItemSchema schema;
			schema.m_unVersion = (uint32)strtoul( pSchemaKV->GetString( "version" ), nullptr, 16 );
			schema.m_unCompressedSize = (uint32)pSchemaKV->GetInt( "size" );
			schema.m_nLayout = pSchemaKV->GetInt( "layout" );
			schema.m_unLastUsed = (uint32)pSchemaKV->GetInt( "last_used" );
			m_mapSchemas.InsertOrReplace( CUtlString( pSchemaKV->GetName() ), schema );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFServerContent::Save() const
{
	KeyValues::AutoDelete pFileKV( "server_content" );

	KeyValues *pSchemasKV = pFileKV->FindKey( "schemas", true );
	FOR_EACH_MAP( m_mapSchemas, i )
	{
		const SCachedItemSchema &schema = m_mapSchemas[i];
		KeyValues *pSchemaKV = pSchemasKV->CreateNewKey();
		pSchemaKV->SetName( m_mapSchemas.Key( i ).Get() );
		pSchemaKV->SetString( "version", CFmtStr( "%08X", schema.m_unVersion ) );
		pSchemaKV->SetInt( "size", (int)schema.m_unCompressedSize );
		pSchemaKV->SetInt( "layout", schema.m_nLayout );
		pSchemaKV->SetInt( "last_used", (int)schema.m_unLastUsed );
	}

	g_pFullFileSystem->CreateDirHierarchy( "cache", "MOD" );
	if ( !pFileKV->SaveToFile( g_pFullFileSystem, SERVER_CONTENT_FILE, "MOD" ) )
	{
		Warning( "Unable to save %s.\n", SERVER_CONTENT_FILE );
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFServerContent::OnItemSchemaUsed( const SItemSchemaNetHeader &header )
{
	char szDigest[ TF_ITEM_SCHEMA_DIGEST_STRING_SIZE ];
	V_binarytohex( header.m_rgubDigest, sizeof( header.m_rgubDigest ), szDigest, sizeof( szDigest ) );

	SCachedItemSchema schema;
	schema.m_unVersion = header.m_unVersion;
	schema.m_unCompressedSize = header.m_unCompressedSize;
	schema.m_nLayout = TF_ITEM_SCHEMA_LAYOUT;
	schema.m_unLastUsed = (uint32)time( nullptr );
	m_mapSchemas.InsertOrReplace( CUtlString( szDigest ), schema );
	Save();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
const SCachedItemSchema *CTFServerContent::FindItemSchema( const char *pszDigest ) const
{
	const int i = m_mapSchemas.Find( CUtlString( pszDigest ) );
	return m_mapSchemas.IsValidIndex( i ) ? &m_mapSchemas[i] : nullptr;
}
