//========= Copyright Valve Corporation, All rights reserved. ============//
#include "cbase.h"

#if defined( REPLAY_ENABLED )

#include "replay/cdll_replay.h"
#include "replay/replaycamera.h"
#include "replay/replay_ragdoll.h"
#include "replay/iclientreplay.h"
#include "replay/ireplayscreenshotsystem.h"
#include "replay/ireplaysystem.h"
#include "replay/ienginereplay.h"
#include "replay/ireplaymoviemanager.h"
#include "replay/vgui/replayconfirmquitdlg.h"
#include "replay/vgui/replaybrowsermainpanel.h"
#include "replay/vgui/replayinputpanel.h"
#include "replay/vgui/replayperformanceeditor.h"
#include "replayperformanceplaybackhandler.h"
#include "vgui/ILocalize.h"
#include "vgui/ISurface.h"
#include "clientmode.h"
#include "iviewrender.h"
#include "igameevents.h"
#include "replaycamera.h"
#if defined( TF_CLIENT_DLL )
#include "c_tf_gamestats.h"
#endif
#include "steamworks_gamestats.h"
#include "replay_gamestats_shared.h"

//----------------------------------------------------------------------------------------

class IReplayScreenshotSystem;

//----------------------------------------------------------------------------------------

extern void ReplayUI_OpenReplayRenderOverlay();
extern void ReplayUI_HideRenderOverlay();

//----------------------------------------------------------------------------------------

extern IReplayMovieManager *g_pReplayMovieManager;

//----------------------------------------------------------------------------------------

class CClientReplayImp : public IClientReplay
{
public:
	uint64 GetServerSessionId() override
	{
		return GetSteamWorksSGameStatsUploader().GetServerSessionID();
	}
	
	IReplayScreenshotSystem *GetReplayScreenshotSystem() override
	{
		if ( g_pEngineReplay->IsSupportedModAndPlatform() )
			return view->GetReplayScreenshotSystem();
		return nullptr;
	}

	IReplayPerformancePlaybackHandler *GetPerformancePlaybackHandler() override
	{
		return g_pReplayPerformancePlaybackHandler;
	}

	bool CacheReplayRagdolls( const char* pFilename, int nStartTick ) override
	{
		return Replay_CacheRagdolls( pFilename, nStartTick );
	}

	void OnSaveReplay( ReplayHandle_t hNewReplay, bool bShowInputDlg ) override
	{
		if ( bShowInputDlg )
		{
			// Get a name for the replay, saves to disk, add thumbnail to replay browser
			ShowReplayInputPanel( hNewReplay );
		}
		else
		{
			// Just add the thumbnail if the replay browser exists
			CReplayBrowserPanel* pReplayBrowser = ReplayUI_GetBrowserPanel();
			if ( pReplayBrowser )
			{
				pReplayBrowser->OnSaveReplay( hNewReplay );
			}
		}

		// Fire a message the game DLL can intercept (for achievements, etc).
		IGameEvent *event = gameeventmanager->CreateEvent( "replay_saved" );
		if ( event )
		{
			gameeventmanager->FireEventClientSide( event );
		}
	}

	void OnDeleteReplay( ReplayHandle_t hReplay ) override
	{
		CReplayBrowserPanel* pReplayBrowser = ReplayUI_GetBrowserPanel();
		if ( pReplayBrowser )
		{
			pReplayBrowser->OnDeleteReplay( hReplay );
		}
	}

	void DisplayReplayMessage( const char *pLocalizeStr, bool bUrgent, bool bDlg, const char *pSound ) override
	{
		// Display a message?
		if ( !pLocalizeStr || !pLocalizeStr[0] )
			return;

		g_pClientMode->DisplayReplayMessage( pLocalizeStr, -1.0f, bUrgent, pSound, bDlg );
	}

	void DisplayReplayMessage( const wchar_t *pText, bool bUrgent, bool bDlg, const char *pSound ) override
	{
		if ( !pText || !pText[0] )
			return;
	
		const int nLen = wcslen( pText ) + 1;
		char *pAnsi = new char[ nLen ];
		g_pVGuiLocalize->ConvertUnicodeToANSI( pText, pAnsi, nLen );

		g_pClientMode->DisplayReplayMessage( pAnsi, -1.0f, bUrgent, pSound, bDlg );
	}

	bool OnConfirmQuit() override
	{
		return ReplayUI_ShowConfirmQuitDlg();
	}

	void OnRenderStart() override
	{
		ReplayUI_OpenReplayRenderOverlay();
	}

	void OnRenderComplete( const RenderMovieParams_t &RenderParams, bool bCancelled, bool bSuccess, bool bShowBrowser ) override
	{
		ReplayUI_HideRenderOverlay();

		if ( bShowBrowser )
		{
			ReplayUI_ReloadBrowser();
		}

		// Upload a row to the OGS now that rendering has completed
		GetReplayGameStatsHelper().SW_ReplayStats_WriteRenderDataEnd( RenderParams, bCancelled ? "cancelled" : bSuccess ? "success" : "failed" );
	}

	void InitPerformanceEditor( ReplayHandle_t hReplay ) override
	{
		ReplayUI_InitPerformanceEditor( hReplay );
	}

	void HidePerformanceEditor() override
	{
		ReplayUI_ClosePerformanceEditor();
	}

	bool ShouldRender() override
	{
		extern ConVar replay_enablerenderpreview;
		return !g_pReplayMovieManager->IsRendering() || replay_enablerenderpreview.GetBool();
	}

	void PlaySound( const char *pSound ) override
	{
		if ( g_pVGuiSurface )
		{
			g_pVGuiSurface->PlaySound( pSound );
		}
	}

	void UploadOgsData( KeyValues *pData, bool bIncludeTimeField ) override
	{
		GetReplayGameStatsHelper().UploadError( pData, bIncludeTimeField );
	}

	bool ShouldCompletePendingReplay( IGameEvent *pEvent ) override
	{
#if defined( TF_CLIENT_DLL )
		return !( pEvent->GetInt( "death_flags" ) & TF_DEATH_FEIGN_DEATH );
#else
		return true;
#endif
	}

	void OnPlaybackComplete( ReplayHandle_t hReplay, int iPerformance ) override
	{
		ReplayUI_ReloadBrowser( hReplay, iPerformance );
	}

	IReplayCamera *GetReplayCamera() override
	{
		return ReplayCamera();
	}

	bool OnEndOfReplayReached() override
	{
		CReplayPerformanceEditorPanel *pEditor = ReplayUI_GetPerformanceEditor();
		if ( !pEditor )
			return false;

		return pEditor->OnEndOfReplayReached();
	}
};

static CClientReplayImp s_ClientReplayImp;
EXPOSE_SINGLE_INTERFACE_GLOBALVAR( CClientReplayImp, IClientReplay, CLIENT_REPLAY_INTERFACE_VERSION, s_ClientReplayImp );

#endif	// #if defined( REPLAY_ENABLED )
