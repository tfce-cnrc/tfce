//========= Copyright Valve Corporation, All rights reserved. ============//
//=======================================================================================//

#if defined( REPLAY_ENABLED )

#ifndef TF_REPLAY_H
#define TF_REPLAY_H
#ifdef _WIN32
#pragma once
#endif

//----------------------------------------------------------------------------------------

#include "replay/genericclassbased_replay.h"

//----------------------------------------------------------------------------------------

class CTFReplay : public CGenericClassBasedReplay
{
	typedef CGenericClassBasedReplay BaseClass;
public:
	CTFReplay();
	~CTFReplay();

	void OnBeginRecording() override;
	void OnEndRecording() override;
	void OnComplete() override;
	void FireGameEvent( IGameEvent *pEvent ) override;

	bool Read( KeyValues *pIn ) override;
	void Write( KeyValues *pOut ) override;

	void DumpGameSpecificData() const override;

	const char *GetPlayerClass() const override { return g_aPlayerClassNames_NonLocalized[ m_nPlayerClass ]; }
	const char *GetPlayerTeam() const override { return m_nPlayerTeam == TF_TEAM_RED ? "red" : "blu"; }
	const char *GetMaterialFriendlyPlayerClass() const override;

private:
	void Update() override;
	void MedicUpdate();
	float GetSentryKillScreenshotDelay();

	bool IsValidClass( int nClass ) const override;
	bool IsValidTeam( int iTeam ) const override;
	bool GetCurrentStats( RoundStats_t &out ) override;
	const char *GetStatString( int iStat ) const override;
	const char *GetPlayerClass( int iClass ) const override;

	float			m_flNextMedicUpdateTime;
};

//----------------------------------------------------------------------------------------

inline CTFReplay *ToTFReplay( CReplay *pClientReplay )
{
	return static_cast< CTFReplay * >( pClientReplay );
}

inline const CTFReplay *ToTFReplay( const CReplay *pClientReplay )
{
	return static_cast< const CTFReplay * >( pClientReplay );
}

inline CTFReplay *GetTFReplay( ReplayHandle_t hReplay )
{
	return ToTFReplay( g_pClientReplayContext->GetReplay( hReplay ) );
}

//----------------------------------------------------------------------------------------

#endif	// TF_REPLAY_H

#endif
