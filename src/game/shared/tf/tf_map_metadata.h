//
// Purpose: Per-map metadata read from maps/<map>_metadata.txt, either loose in
//			the game directory or packed into the map.
//
//=============================================================================
#ifndef TF_MAP_METADATA_H
#define TF_MAP_METADATA_H
#ifdef _WIN32
#pragma once
#endif

#include "igamesystem.h"
#include "utldict.h"
#include "utlstring.h"

typedef uint32 MapDefIndex_t;
typedef uint32 map_identifier_t;

enum EMapMetadataSource
{
	k_EMapMetadataSource_Loose,		// Game directory; trusted
	k_EMapMetadataSource_BSP,		// Packed into the current map; can't grant official status
};

enum EMapOfficialStatus
{
	k_EMapOfficialStatus_None,
	k_EMapOfficialStatus_Valve,
	k_EMapOfficialStatus_Community,
};

class CTFMapMetadata
{
public:
	CTFMapMetadata( const char *pszMapName, EMapMetadataSource eSource, KeyValues *pKV );

	const char *GetMapName() const { return m_strMapName.Get(); }
	EMapMetadataSource GetSource() const { return m_eSource; }

	// Each returns NULL when the file doesn't set it
	const char *GetDisplayName() const { return StringOrNull( m_strDisplayName ); }
	const char *GetLocalizedNameToken() const { return StringOrNull( m_strLocalizedName ); }
	const char *GetGameType() const { return StringOrNull( m_strGameType ); }
	const char *GetAuthorsToken() const { return StringOrNull( m_strAuthors ); }

	// Valve and featured community maps
	bool IsValveMap() const { return m_eOfficialStatus == k_EMapOfficialStatus_Valve; }
	bool IsOfficialMap() const { return m_eOfficialStatus != k_EMapOfficialStatus_None; }

	// Credits authors in the UI, whether or not it's official
	bool IsCommunityMap() const { return !m_strAuthors.IsEmpty(); }

	bool HasDefIndex() const { return m_bHasDefIndex; }
	MapDefIndex_t GetDefIndex() const { return m_nDefIndex; }

	// Identifies the map in a player's Steam stats
	bool HasStatsIdentifier() const { return m_bHasStatsIdentifier; }
	map_identifier_t GetStatsIdentifier() const { return m_nStatsIdentifier; }

	bool HasTag( const char *pszTag ) const;

	bool HasSoldierStatue() const { return m_bHasSoldierStatue; }
	const Vector &GetSoldierStatueOrigin() const { return m_vecSoldierStatueOrigin; }
	const QAngle &GetSoldierStatueAngles() const { return m_angSoldierStatueAngles; }

	void Dump() const;

private:
	static const char *StringOrNull( const CUtlString &str ) { return str.IsEmpty() ? NULL : str.Get(); }

	CUtlString m_strMapName;
	EMapMetadataSource m_eSource;

	CUtlString m_strDisplayName;
	CUtlString m_strLocalizedName;
	CUtlString m_strGameType;
	CUtlString m_strAuthors;
	EMapOfficialStatus m_eOfficialStatus;

	bool m_bHasDefIndex;
	MapDefIndex_t m_nDefIndex;
	bool m_bHasStatsIdentifier;
	map_identifier_t m_nStatsIdentifier;

	CUtlVector< CUtlString > m_vecTags;

	bool m_bHasSoldierStatue;
	Vector m_vecSoldierStatueOrigin;
	QAngle m_angSoldierStatueAngles;
};

class CTFMapMetadataSystem : public CAutoGameSystem
{
public:
	CTFMapMetadataSystem();
	virtual ~CTFMapMetadataSystem();

	virtual bool Init() OVERRIDE;
	virtual void Shutdown() OVERRIDE;
	virtual void LevelInitPreEntity() OVERRIDE;
	virtual void LevelShutdownPostEntity() OVERRIDE;

	// Accepts bare, workshop and maps/ prefixed names. NULL if nothing describes the map
	const CTFMapMetadata *Find( const char *pszMapName ) const;
	const CTFMapMetadata *FindByDefIndex( MapDefIndex_t unDefIndex ) const;

	// Every map with a loose file, plus the current map if its metadata is packed
	void GetAll( CUtlVector< const CTFMapMetadata * > &vecOut ) const;

	// Rereads loose files and the current map's packed file
	void Reload();

private:
	static void CleanMapName( const char *pszMapName, char *pszOut, int nOutSize );

	void LoadLooseFiles();
	void LoadCurrentMapFile( const char *pszMapName );

	CUtlDict< CTFMapMetadata * > m_dictLoose;
	CTFMapMetadata *m_pCurrentMapPacked;
};

CTFMapMetadataSystem *TFMapMetadata();

#endif // TF_MAP_METADATA_H
