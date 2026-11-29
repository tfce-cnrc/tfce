//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Expose things from GameInterface.cpp. Mostly the engine interfaces.
//
// $NoKeywords: $
//=============================================================================//

#ifndef GAMEINTERFACE_H
#define GAMEINTERFACE_H

#ifdef _WIN32
#pragma once
#endif

#include "mapentities.h"

class IReplayFactory;

extern INetworkStringTable *g_pStringTableInfoPanel;
extern INetworkStringTable *g_pStringTableServerMapCycle;

#ifdef TF_DLL
extern INetworkStringTable *g_pStringTableServerPopFiles;
#endif

// Player / Client related functions
// Most of this is implemented in gameinterface.cpp, but some of it is per-mod in files like cs_gameinterface.cpp, etc.
class CServerGameClients : public IServerGameClients
{
public:
	bool			ClientConnect( edict_t *pEntity, char const* pszName, char const* pszAddress, char *reject, int maxrejectlen ) OVERRIDE;
	void			ClientActive( edict_t *pEntity, bool bLoadGame ) OVERRIDE;
	void			ClientDisconnect( edict_t *pEntity ) OVERRIDE;
	void			ClientPutInServer( edict_t *pEntity, const char *playername ) OVERRIDE;
	void			ClientCommand( edict_t *pEntity, const CCommand &args ) OVERRIDE;
	void			ClientSettingsChanged( edict_t *pEntity ) OVERRIDE;
	void			ClientSetupVisibility( edict_t *pViewEntity, edict_t *pClient, unsigned char *pvs, int pvssize ) OVERRIDE;
	float			ProcessUsercmds( edict_t *player, bf_read *buf, int numcmds, int totalcmds,
								int dropped_packets, bool ignore, bool paused ) OVERRIDE;
	// Player is running a command
	void			PostClientMessagesSent_DEPRECIATED( void ) OVERRIDE;
	void			SetCommandClient( int index ) OVERRIDE;
	CPlayerState	*GetPlayerState( edict_t *player ) OVERRIDE;
	void			ClientEarPosition( edict_t *pEntity, Vector *pEarOrigin ) OVERRIDE;

	void			GetPlayerLimits( int& minplayers, int& maxplayers, int &defaultMaxPlayers ) const OVERRIDE;
	
	// returns number of delay ticks if player is in Replay mode (0 = no delay)
	int				GetReplayDelay( edict_t *player, int& entity ) OVERRIDE;
	// Anything this game .dll wants to add to the bug reporter text (e.g., the entity/model under the picker crosshair)
	//  can be added here
	void			GetBugReportInfo( char *buf, int buflen ) OVERRIDE;
	void			NetworkIDValidated( const char *pszUserName, const char *pszNetworkID ) OVERRIDE;

	// The client has submitted a keyvalues command
	void			ClientCommandKeyValues( edict_t *pEntity, KeyValues *pKeyValues ) OVERRIDE;

	// Notify that the player is spawned
	void			ClientSpawned( edict_t *pPlayer ) OVERRIDE;

	void			ClientVoice( edict_t* pEdict ) OVERRIDE;
};


class CServerGameDLL : public IServerGameDLL
{
public:
	bool			DLLInit(CreateInterfaceFn engineFactory, CreateInterfaceFn physicsFactory, 
										CreateInterfaceFn fileSystemFactory, CGlobalVars *pGlobals) OVERRIDE;
	void			DLLShutdown( void ) OVERRIDE;
	// Get the simulation interval (must be compiled with identical values into both client and game .dll for MOD!!!)
	bool			ReplayInit( CreateInterfaceFn fnReplayFactory ) OVERRIDE;
	float			GetTickInterval( void ) const OVERRIDE;
	bool			GameInit( void ) OVERRIDE;
	void			GameShutdown( void ) OVERRIDE;
	bool			LevelInit( const char *pMapName, char const *pMapEntities, char const *pOldLevel, char const *pLandmarkName, bool loadGame, bool background ) OVERRIDE;
	void			ServerActivate( edict_t *pEdictList, int edictCount, int clientMax ) OVERRIDE;
	void			LevelShutdown( void ) OVERRIDE;
	void			GameFrame( bool simulating ) OVERRIDE; // could be called multiple times before sending data to clients
	void			PreClientUpdate( bool simulating ) OVERRIDE; // called after all GameFrame() calls, before sending data to clients

	ServerClass*	GetAllServerClasses( void ) OVERRIDE;
	const char     *GetGameDescription( void ) OVERRIDE;
	void			CreateNetworkStringTables( void ) OVERRIDE;
	
	// Save/restore system hooks
	CSaveRestoreData  *SaveInit( int size ) OVERRIDE;
	void			SaveWriteFields( CSaveRestoreData *, char const* , void *, datamap_t *, typedescription_t *, int ) OVERRIDE;
	void			SaveReadFields( CSaveRestoreData *, char const* , void *, datamap_t *, typedescription_t *, int ) OVERRIDE;
	void			SaveGlobalState( CSaveRestoreData * ) OVERRIDE;
	void			RestoreGlobalState( CSaveRestoreData * ) OVERRIDE;
	int				CreateEntityTransitionList( CSaveRestoreData *, int ) OVERRIDE;
	void			BuildAdjacentMapList( void ) OVERRIDE;

	void			PreSave( CSaveRestoreData * ) OVERRIDE;
	void			Save( CSaveRestoreData * ) OVERRIDE;
	void			GetSaveComment( char *comment, int maxlength, float flMinutes, float flSeconds, bool bNoTime = false ) OVERRIDE;
	void			WriteSaveHeaders( CSaveRestoreData * ) OVERRIDE;

	void			ReadRestoreHeaders( CSaveRestoreData * ) OVERRIDE;
	void			Restore( CSaveRestoreData *, bool ) OVERRIDE;
	bool			IsRestoring() OVERRIDE;

	// Retrieve info needed for parsing the specified user message
	bool			GetUserMessageInfo( int msg_type, char *name, int maxnamelength, int& size ) OVERRIDE;

	CStandardSendProxies*	GetStandardSendProxies() OVERRIDE;

	void			PostInit() OVERRIDE;
	void			Think( bool finalTick ) OVERRIDE;

	void			OnQueryCvarValueFinished( QueryCvarCookie_t iCookie, edict_t *pPlayerEntity, EQueryCvarValueStatus eStatus, const char *pCvarName, const char *pCvarValue ) OVERRIDE;

	void			PreSaveGameLoaded( char const *pSaveName, bool bInGame ) OVERRIDE;

	// Returns true if the game DLL wants the server not to be made public.
	// Used by commentary system to hide multiplayer commentary servers from the master.
	bool			ShouldHideServer( void ) OVERRIDE;

	void			InvalidateMdlCache() OVERRIDE;

	void			SetServerHibernation( bool bHibernating ) OVERRIDE;

	float	m_fAutoSaveDangerousTime;
	float	m_fAutoSaveDangerousMinHealthToCommit;
	bool	m_bIsHibernating;

	// Called after the steam API has been activated post-level startup
	void			GameServerSteamAPIActivated( void ) OVERRIDE;

	// Called after the steam API has been shutdown post-level startup
	void			GameServerSteamAPIShutdown( void ) OVERRIDE;

	// interface to the new GC based lobby system
	IServerGCLobby *GetServerGCLobby() OVERRIDE;

	const char *GetServerBrowserMapOverride() OVERRIDE;
	const char *GetServerBrowserGameData() OVERRIDE;

	// Called to add output to the status command
	void 			Status( void (*print) (const char *fmt, ...) ) OVERRIDE;

	void PrepareLevelResources( /* in/out */ char *pszMapName, size_t nMapNameSize,
	                                    /* in/out */ char *pszMapFile, size_t nMapFileSize ) OVERRIDE;

	ePrepareLevelResourcesResult AsyncPrepareLevelResources( /* in/out */ char *pszMapName, size_t nMapNameSize,
	                                                                 /* in/out */ char *pszMapFile, size_t nMapFileSize,
	                                                                 float *flProgress = nullptr ) OVERRIDE;

	eCanProvideLevelResult CanProvideLevel( /* in/out */ char *pMapName, int nMapNameMax ) OVERRIDE;

	// Called to see if the game server is okay with a manual changelevel or map command
	bool			IsManualMapChangeOkay( const char **pszReason ) OVERRIDE;

	bool			GetWorkshopMap( uint32 uIndex, WorkshopMapDesc_t *pDesc ) OVERRIDE;

private:

	// This can just be a wrapper on MapEntity_ParseAllEntities, but CS does some tricks in here
	// with the entity list.
	void LevelInit_ParseAllEntities( const char *pMapEntities );
	void LoadMessageOfTheDay();
	void LoadSpecificMOTDMsg( const ConVar &convar, const char *pszStringName );
};


// Normally, when the engine calls ClientPutInServer, it calls a global function in the game DLL
// by the same name. Use this to override the function that it calls. This is used for bots.
typedef CBasePlayer* (*ClientPutInServerOverrideFn)( edict_t *pEdict, const char *playername );

void ClientPutInServerOverride( ClientPutInServerOverrideFn fn );

// -------------------------------------------------------------------------------------------- //
// Entity list management stuff.
// -------------------------------------------------------------------------------------------- //
// These are created for map entities in order as the map entities are spawned.
class CMapEntityRef
{
public:
	int		m_iEdict;			// Which edict slot this entity got. -1 if CreateEntityByName failed.
	int		m_iSerialNumber;	// The edict serial number. TODO used anywhere ?
};

extern CUtlLinkedList<CMapEntityRef, unsigned short> g_MapEntityRefs;

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CMapLoadEntityFilter : public IMapEntityFilter
{
public:
	bool ShouldCreateEntity( const char *pClassname ) override
	{
		// During map load, create all the entities.
		return true;
	}

	CBaseEntity* CreateNextEntity( const char *pClassname ) override
	{
		CBaseEntity *pRet = CreateEntityByName( pClassname );

		CMapEntityRef ref;
		ref.m_iEdict = -1;
		ref.m_iSerialNumber = -1;

		if ( pRet )
		{
			ref.m_iEdict = pRet->entindex();
			if ( pRet->edict() )
				ref.m_iSerialNumber = pRet->edict()->m_NetworkSerialNumber;
		}

		g_MapEntityRefs.AddToTail( ref );
		return pRet;
	}
};

bool IsEngineThreaded();

class CServerGameTags : public IServerGameTags
{
public:
	void GetTaggedConVarList( KeyValues *pCvarTagList ) override;

};
EXPOSE_SINGLE_INTERFACE( CServerGameTags, IServerGameTags, INTERFACEVERSION_SERVERGAMETAGS );

#endif // GAMEINTERFACE_H

