//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Base implementation of the IPresence interface
//
//=============================================================================

#ifndef BASEPRESENCE_H
#define BASEPRESENCE_H
#ifdef _WIN32
#pragma once
#endif

#include "ipresence.h"
#include "igamesystem.h"

//-----------------------------------------------------------------------------
// Purpose: Common implementation for setting user contexts and properties.
// Each client should inherit from this to implement mod-specific presence info.
//-----------------------------------------------------------------------------
class CBasePresence : public IPresence, public CAutoGameSystemPerFrame
{
public:
	// CBaseGameSystemPerFrame overrides
	bool		Init( void ) override;
	void		Shutdown( void ) override;
	void		Update( float frametime ) override;
	char const	*Name( void ) override { return "presence"; }

	// IPresence Interface
	void 		UserSetContext( unsigned int nUserIndex, unsigned int nContextId, unsigned int nContextValue, bool bAsync = false ) override;
	void 		UserSetProperty( unsigned int nUserIndex, unsigned int nPropertyId, unsigned int nBytes, const void *pvValue, bool bAsync = false ) override;
	void		SetupGameProperties( CUtlVector< XUSER_CONTEXT > &contexts, CUtlVector< XUSER_PROPERTY > &properties ) override;
	uint		GetPresenceID( const char *pIdName ) override;
	void		GetPropertyDisplayString( uint id, uint value, char *pOutput, int nBytes ) override;
	const char	*GetPropertyIdString( const uint id ) override;

	// Stats reporting
	void		StartStatsReporting( HANDLE handle, bool bArbitrated ) override;
	void		SetStat( uint iPropertyId, int iPropertyValue, int dataType ) override;
	void		UploadStats() override;

protected:
	bool							m_bArbitrated;
	bool							m_bReportingStats;
	HANDLE							m_hSession;
	CUtlVector< XUSER_PROPERTY >	m_PlayerStats;	

	//---------------------------------------------------------
	// Debug support
	//---------------------------------------------------------
	CON_COMMAND_MEMBER_F( CBasePresence, "user_context", DebugUserSetContext, "Set a Rich Presence Context: user_context <context id> <context value>", 0 )
	CON_COMMAND_MEMBER_F( CBasePresence, "user_property", DebugUserSetProperty, "Set a Rich Presence Property: user_property <property id>", 0 )
};

#endif // BASEPRESENCE_H
