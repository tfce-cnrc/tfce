//
// Purpose: Keeps track of what we downloaded from servers
//
//=============================================================================

#ifndef TF_SERVER_CONTENT_H
#define TF_SERVER_CONTENT_H
#ifdef _WIN32
#pragma once
#endif

#include "igamesystem.h"
#include "utlmap.h"
#include "utlstring.h"

struct SItemSchemaNetHeader;

// A server's item schema in the cache
struct SCachedItemSchema
{
	uint32	m_unVersion = 0;
	uint32	m_unCompressedSize = 0;
	int		m_nLayout = 0;			// TF_ITEM_SCHEMA_LAYOUT of the game that last used it on a server
	uint32	m_unLastUsed = 0;		// Unix time
};

class CTFServerContent : public CAutoGameSystem
{
public:
	CTFServerContent();

	bool	Init() override;

	// We're using a schema that a server sent us, or one from the cache
	void	OnItemSchemaUsed( const SItemSchemaNetHeader &header );

	// Returns nullptr if we don't know the schema. Digests are in hex.
	const SCachedItemSchema	*FindItemSchema( const char *pszDigest ) const;

private:
	void	Load();
	void	Save() const;

	CUtlMap< CUtlString, SCachedItemSchema >	m_mapSchemas;	// By digest
};

CTFServerContent &TFServerContent();

#endif // TF_SERVER_CONTENT_H
