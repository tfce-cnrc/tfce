//
// Purpose: Keeps track of what we downloaded from servers, and deletes what
//			isn't used anymore.
//
//			Every time we join a server, its item schema and the files it has
//			us download are recorded as used by it. Something is deleted once
//			it wasn't used for a while, and we joined a number of other servers
//			since. A loadout that the player edited for a server with an item
//			schema of its own keeps that schema and the server's files, but
//			not its maps.
//
//			Only recorded files are ever deleted. Their paths come from
//			servers, so they're checked before use, every time.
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
#include "utlvector.h"

struct SItemSchemaNetHeader;

// A server's item schema in the cache
struct SCachedItemSchema
{
	uint32	m_unVersion = 0;
	uint32	m_unCompressedSize = 0;
	int		m_nLayout = 0;			// TF_ITEM_SCHEMA_LAYOUT of the game that last used it on a server, or 0 if unknown
	uint32	m_unLastUsed = 0;		// Unix time
};

// A file in the download folder
struct SDownloadedFile
{
	uint32	m_unLastUsed = 0;		// Unix time
	CUtlVector< CUtlString >	m_vecServers;	// Every server that had us download it
};

class CTFServerContent : public CAutoGameSystem
{
public:
	CTFServerContent();

	bool	Init() override;

	// We're using a schema that a server sent us, or one from the cache
	void	OnItemSchemaUsed( const SItemSchemaNetHeader &header );

	// We joined a server, and have everything it had us download. Servers go by the name
	// of their loadout file.
	void	OnServerJoined( const char *pszLoadoutFile );

	// Returns nullptr if we don't know the schema. Digests are in hex.
	const SCachedItemSchema	*FindItemSchema( const char *pszDigest ) const;

	// Deletes unused content if we joined a server since the last time, or just started.
	// Must only be called while we aren't on a server or using its schema.
	void	EvictAfterServer();

	// Deletes unused content, or only prints what would be deleted and why
	void	Evict( bool bDryRun );

private:
	void	Load();
	void	Save() const;

	void	RecordFile( const char *pszPath, const CUtlString &strServer, uint32 unNow );
	void	AdoptItemSchemas();
	void	ForgetMissingContent();
	void	ForgetOldServers();

	int		CountServersJoinedSince( uint32 unTime ) const;
	bool	IsUnused( const char *pszWhat, uint32 unLastUsed, const char *pszHolder, bool bDryRun ) const;

	CUtlMap< CUtlString, SCachedItemSchema >	m_mapSchemas;	// By digest
	CUtlMap< CUtlString, SDownloadedFile * >	m_mapFiles;		// By path in the download folder
	CUtlMap< CUtlString, uint32 >				m_mapServers;	// When we last joined each server

	bool	m_bCanHaveUnused = true;
};

CTFServerContent &TFServerContent();

#endif // TF_SERVER_CONTENT_H
