//
// Purpose: Checks GitHub for newer releases of the mod.
//
//			gameinfo.txt names the repository ("update_repository") and the
//			release channel ("channel"). The stable channel only considers
//			full releases, the prerelease channel considers every release.
//
//			A release is newer if the PatchVersion in the steam.inf of its tag
//			is greater than ours. Release tags aren't compared, since the
//			labels of pre-releases have no dependable order.
//
//			This only notifies. Nothing is downloaded or installed.
//
//=============================================================================

#ifndef TF_UPDATE_CHECK_H
#define TF_UPDATE_CHECK_H
#ifdef _WIN32
#pragma once
#endif

#include "igamesystem.h"
#include "steam/steam_api.h"
#include "steam/isteamhttp.h"
#include "utlbuffer.h"
#include "utlstring.h"

class CTFUpdateChecker : public CAutoGameSystemPerFrame
{
public:
	CTFUpdateChecker();

	void Shutdown() override;

#ifdef CLIENT_DLL
	void Update( float frametime ) override { Think(); }
#else
	void FrameUpdatePostEntityThink() override { Think(); }
#endif

	// Starts a check. One requested by the user also reports when there is no update.
	void Check( bool bRequestedByUser );

	// Whether the last completed check found a newer release, and its page
	bool IsUpdateAvailable() const { return !m_strAvailableURL.IsEmpty(); }
	const char *GetAvailableURL() const { return m_strAvailableURL.Get(); }

private:
	enum EState
	{
		STATE_IDLE,
		STATE_FINDING_RELEASE,
		STATE_READING_VERSION,
	};

	void Think();
	bool ShouldCheckAutomatically() const;

	bool LoadLocalVersion();
	bool SendRequest( const char *pszURL, EState eState );
	void ReleaseRequest();
	void OnRequestCompleted( HTTPRequestCompleted_t *pResult, bool bIOFailure );
	void OnReleaseFound( CUtlBuffer &bufBody );
	void OnVersionRead( CUtlBuffer &bufBody );
	void Fail( const char *pszReason );

	EState m_eState;
	bool m_bRequestedByUser;
	double m_flNextCheckTime;

	bool m_bPrereleases;
	int m_nLocalPatchVersion;
	CUtlString m_strLocalVersion;
	CUtlString m_strRepository;
	CUtlString m_strTag;
	CUtlString m_strAvailableURL;

	HTTPRequestHandle m_hRequest;
	CCallResult< CTFUpdateChecker, HTTPRequestCompleted_t > m_RequestCompleted;
};

CTFUpdateChecker *TFUpdateChecker();

#endif // TF_UPDATE_CHECK_H
