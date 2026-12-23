//
// Purpose: Checks GitHub for newer releases of the mod. See tf_update_check.h.
//
//=============================================================================

#include "cbase.h"
#include "tf_update_check.h"
#include "filesystem.h"
#include "tier1/fmtstr.h"
#include "tier1/keyvaluesjson.h"
#include <float.h>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define UPDATE_CHECK_TIMEOUT_MS		20000
#define UPDATE_CHECK_MAX_RESPONSE	( 4 * 1024 * 1024 )
#define UPDATE_CHECK_INTERVAL		( 24.0 * 60.0 * 60.0 )

#ifdef CLIENT_DLL
ConVar cl_update_check( "cl_update_check", "1", FCVAR_ARCHIVE, "Check for new releases of the game at launch." );
#else
ConVar sv_update_check( "sv_update_check", "1", FCVAR_NONE, "Check for new releases of the game daily on dedicated servers." );
#endif

static CTFUpdateChecker s_UpdateChecker;

CTFUpdateChecker *TFUpdateChecker()
{
	return &s_UpdateChecker;
}

static ISteamHTTP *GetUpdateCheckHTTP()
{
#ifdef CLIENT_DLL
	return steamapicontext ? steamapicontext->SteamHTTP() : nullptr;
#else
	return steamgameserverapicontext ? steamgameserverapicontext->SteamHTTP() : nullptr;
#endif
}

static bool IsAlphanumeric( char c )
{
	return ( c >= '0' && c <= '9' ) || ( c >= 'a' && c <= 'z' ) || ( c >= 'A' && c <= 'Z' );
}

//-----------------------------------------------------------------------------
// Purpose: Checks for an "owner/name" that is safe to put in a URL
//-----------------------------------------------------------------------------
static bool IsValidRepository( const char *pszRepository )
{
	int nSlashes = 0;
	bool bSegmentHasName = false;
	for ( const char *p = pszRepository; *p; ++p )
	{
		if ( *p == '/' )
		{
			if ( !bSegmentHasName )
				return false;
			++nSlashes;
			bSegmentHasName = false;
		}
		else if ( IsAlphanumeric( *p ) )
		{
			bSegmentHasName = true;
		}
		else if ( *p != '.' && *p != '_' && *p != '-' )
		{
			return false;
		}
	}
	return nSlashes == 1 && bSegmentHasName;
}

//-----------------------------------------------------------------------------
// Purpose: Checks for a tag made by the release workflow, "v<number>[-label]"
//-----------------------------------------------------------------------------
static bool IsValidTag( const char *pszTag )
{
	if ( pszTag[0] != 'v' || V_strlen( pszTag ) > 64 )
		return false;

	const char *p = pszTag + 1;
	while ( *p >= '0' && *p <= '9' )
	{
		++p;
	}
	if ( p == pszTag + 1 )
		return false;
	if ( !*p )
		return true;
	if ( *p != '-' || !p[1] )
		return false;

	for ( ++p; *p; ++p )
	{
		if ( !IsAlphanumeric( *p ) && *p != '.' && *p != '-' )
			return false;
	}
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Reads PatchVersion from the text of a steam.inf
// Output : The version, or 0 if there is no valid one
//-----------------------------------------------------------------------------
static int ParsePatchVersion( CUtlBuffer &bufSteamInf )
{
	static const char s_szKey[] = "PatchVersion=";

	char szLine[256];
	while ( bufSteamInf.IsValid() && bufSteamInf.GetBytesRemaining() > 0 )
	{
		bufSteamInf.GetLine( szLine, sizeof( szLine ) );
		if ( !V_strnicmp( szLine, s_szKey, sizeof( s_szKey ) - 1 ) )
			return Max( V_atoi( szLine + sizeof( s_szKey ) - 1 ), 0 );
	}
	return 0;
}

CTFUpdateChecker::CTFUpdateChecker() : CAutoGameSystemPerFrame( "CTFUpdateChecker" )
{
	m_eState = STATE_IDLE;
	m_bRequestedByUser = false;
	m_flNextCheckTime = 0.0;
	m_bPrereleases = false;
	m_nLocalPatchVersion = 0;
	m_hRequest = INVALID_HTTPREQUEST_HANDLE;
#ifdef GAME_DLL
	m_RequestCompleted.SetGameserverFlag();
#endif
}

void CTFUpdateChecker::Shutdown()
{
	ReleaseRequest();
}

bool CTFUpdateChecker::ShouldCheckAutomatically() const
{
#ifdef CLIENT_DLL
	return cl_update_check.GetBool();
#else
	// The client of a listen server does its own check
	return engine->IsDedicatedServer() && sv_update_check.GetBool();
#endif
}

void CTFUpdateChecker::Think()
{
	// Steam may not be ready yet, or may have shut down during a request
	if ( !GetUpdateCheckHTTP() )
	{
		if ( m_eState != STATE_IDLE )
		{
			ReleaseRequest();
		}
		return;
	}

	if ( m_eState != STATE_IDLE || Plat_FloatTime() < m_flNextCheckTime )
		return;

#ifdef CLIENT_DLL
	// Clients only check at launch, so turning the check on later has no effect until the next one
	m_flNextCheckTime = DBL_MAX;
	if ( ShouldCheckAutomatically() )
	{
		Check( false );
	}
#else
	if ( ShouldCheckAutomatically() )
	{
		m_flNextCheckTime = Plat_FloatTime() + UPDATE_CHECK_INTERVAL;
		Check( false );
	}
#endif
}

void CTFUpdateChecker::Check( bool bRequestedByUser )
{
	if ( m_eState != STATE_IDLE )
	{
		// Report the result of the check that's already running
		m_bRequestedByUser |= bRequestedByUser;
		return;
	}

	m_bRequestedByUser = bRequestedByUser;
	if ( !LoadLocalVersion() )
		return;

	SendRequest( CFmtStr1024( "https://api.github.com/repos/%s/releases%s", m_strRepository.Get(),
		m_bPrereleases ? "?per_page=10" : "/latest" ), STATE_FINDING_RELEASE );
}

//-----------------------------------------------------------------------------
// Purpose: Reads what this build is and where its updates come from
// Output : False if there is nothing to check
//-----------------------------------------------------------------------------
bool CTFUpdateChecker::LoadLocalVersion()
{
	KeyValuesAD pGameInfo( "GameInfo" );
	if ( !pGameInfo->LoadFromFile( g_pFullFileSystem, "gameinfo.txt", "MOD" ) )
	{
		Fail( "gameinfo.txt can't be read" );
		return false;
	}

	m_strLocalVersion = pGameInfo->GetString( "version", "unknown" );
	m_strRepository = pGameInfo->GetString( "update_repository" );

	const char *pszChannel = pGameInfo->GetString( "channel", "stable" );
	m_bPrereleases = !V_stricmp( pszChannel, "prerelease" );

	if ( m_strRepository.IsEmpty() )
	{
		if ( m_bRequestedByUser )
		{
			Msg( "Update check: gameinfo.txt has no update_repository.\n" );
		}
		return false;
	}
	if ( !IsValidRepository( m_strRepository ) )
	{
		Fail( "update_repository in gameinfo.txt must be a GitHub \"owner/name\"" );
		return false;
	}
	if ( !m_bPrereleases && V_stricmp( pszChannel, "stable" ) )
	{
		Fail( "channel in gameinfo.txt must be \"stable\" or \"prerelease\"" );
		return false;
	}

	CUtlBuffer bufSteamInf( 0, 0, CUtlBuffer::TEXT_BUFFER );
	m_nLocalPatchVersion = g_pFullFileSystem->ReadFile( "steam.inf", "MOD", bufSteamInf ) ? ParsePatchVersion( bufSteamInf ) : 0;
	if ( !m_nLocalPatchVersion )
	{
		Fail( "steam.inf has no valid PatchVersion" );
		return false;
	}
	return true;
}

bool CTFUpdateChecker::SendRequest( const char *pszURL, EState eState )
{
	ISteamHTTP *pHTTP = GetUpdateCheckHTTP();
	if ( !pHTTP )
	{
		Fail( "Steam is unavailable" );
		return false;
	}

	m_hRequest = pHTTP->CreateHTTPRequest( k_EHTTPMethodGET, pszURL );
	if ( m_hRequest == INVALID_HTTPREQUEST_HANDLE )
	{
		Fail( "the request couldn't be created" );
		return false;
	}

	pHTTP->SetHTTPRequestUserAgentInfo( m_hRequest, "tfce" );
	pHTTP->SetHTTPRequestRequiresVerifiedCertificate( m_hRequest, true );
	pHTTP->SetHTTPRequestAbsoluteTimeoutMS( m_hRequest, UPDATE_CHECK_TIMEOUT_MS );

	SteamAPICall_t hCall;
	if ( !pHTTP->SendHTTPRequest( m_hRequest, &hCall ) )
	{
		Fail( "the request couldn't be sent" );
		return false;
	}

	m_eState = eState;
	m_RequestCompleted.Set( hCall, this, &CTFUpdateChecker::OnRequestCompleted );
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Ends the current request, if any, and returns to idle
//-----------------------------------------------------------------------------
void CTFUpdateChecker::ReleaseRequest()
{
	m_RequestCompleted.Cancel();
	if ( m_hRequest != INVALID_HTTPREQUEST_HANDLE )
	{
		if ( ISteamHTTP *pHTTP = GetUpdateCheckHTTP() )
		{
			pHTTP->ReleaseHTTPRequest( m_hRequest );
		}
		m_hRequest = INVALID_HTTPREQUEST_HANDLE;
	}
	m_eState = STATE_IDLE;
}

void CTFUpdateChecker::Fail( const char *pszReason )
{
	Msg( "Update check failed: %s.\n", pszReason );
	ReleaseRequest();
}

void CTFUpdateChecker::OnRequestCompleted( HTTPRequestCompleted_t *pResult, bool bIOFailure )
{
	ISteamHTTP *pHTTP = GetUpdateCheckHTTP();
	if ( !pHTTP || bIOFailure || !pResult->m_bRequestSuccessful )
	{
		Fail( "GitHub couldn't be reached" );
		return;
	}

	const EState eState = m_eState;
	if ( pResult->m_eStatusCode == k_EHTTPStatusCode404NotFound && eState == STATE_FINDING_RELEASE && !m_bPrereleases )
	{
		// GitHub also answers this way for a repository that doesn't exist
		if ( m_bRequestedByUser )
		{
			Msg( "Update check: %s has no stable release.\n", m_strRepository.Get() );
		}
		ReleaseRequest();
		return;
	}
	if ( pResult->m_eStatusCode != k_EHTTPStatusCode200OK )
	{
		Fail( CFmtStr( "GitHub answered with HTTP status %d", (int)pResult->m_eStatusCode ) );
		return;
	}

	const uint32 unSize = pResult->m_unBodySize;
	if ( unSize == 0 || unSize > UPDATE_CHECK_MAX_RESPONSE )
	{
		Fail( "the response has an unexpected size" );
		return;
	}

	CUtlBuffer bufBody( 0, unSize + 1, CUtlBuffer::TEXT_BUFFER );
	if ( !pHTTP->GetHTTPResponseBodyData( m_hRequest, (uint8 *)bufBody.Base(), unSize ) )
	{
		Fail( "the response couldn't be read" );
		return;
	}
	bufBody.SeekPut( CUtlBuffer::SEEK_HEAD, unSize );

	ReleaseRequest();
	if ( eState == STATE_FINDING_RELEASE )
	{
		OnReleaseFound( bufBody );
	}
	else
	{
		OnVersionRead( bufBody );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Picks the newest release and asks for its version
//-----------------------------------------------------------------------------
void CTFUpdateChecker::OnReleaseFound( CUtlBuffer &bufBody )
{
	// The parser only takes objects, while a list of releases is an array
	CUtlBuffer bufJSON( 0, bufBody.TellPut() + 32, CUtlBuffer::TEXT_BUFFER );
	bufJSON.PutString( m_bPrereleases ? "{\"releases\":" : "{\"releases\":[" );
	bufJSON.Put( bufBody.Base(), bufBody.TellPut() );
	bufJSON.PutString( m_bPrereleases ? "}" : "]}" );

	KeyValuesJSONParser parser( bufJSON );
	KeyValues *pResponse = parser.ParseFile();
	if ( !pResponse )
	{
		Fail( CFmtStrN< 2048 >( "the list of releases is malformed (%s)", parser.m_szErrMsg ) );
		return;
	}
	KeyValuesAD pResponseDeleter( pResponse );

	// Publishing dates are ISO 8601 in UTC, so they sort as text
	CUtlString strNewestDate;
	m_strTag.Clear();
	if ( KeyValues *pReleases = pResponse->FindKey( "releases" ) )
	{
		FOR_EACH_SUBKEY( pReleases, pRelease )
		{
			if ( pRelease->GetBool( "draft" ) || ( !m_bPrereleases && pRelease->GetBool( "prerelease" ) ) )
				continue;

			const char *pszTag = pRelease->GetString( "tag_name" );
			const char *pszDate = pRelease->GetString( "published_at" );
			if ( IsValidTag( pszTag ) && V_strcmp( pszDate, strNewestDate.Get() ) > 0 )
			{
				m_strTag = pszTag;
				strNewestDate = pszDate;
			}
		}
	}

	if ( m_strTag.IsEmpty() )
	{
		if ( m_bRequestedByUser )
		{
			Msg( "Update check: %s has no recognizable releases.\n", m_strRepository.Get() );
		}
		return;
	}

	SendRequest( CFmtStr1024( "https://raw.githubusercontent.com/%s/%s/game/tfce/steam.inf", m_strRepository.Get(), m_strTag.Get() ),
		STATE_READING_VERSION );
}

void CTFUpdateChecker::OnVersionRead( CUtlBuffer &bufBody )
{
	const int nPatchVersion = ParsePatchVersion( bufBody );
	if ( !nPatchVersion )
	{
		Fail( CFmtStr( "release %s has no valid PatchVersion", m_strTag.Get() ) );
		return;
	}

	// Release titles leave out the "v" of the tag, as does the version in gameinfo.txt
	const char *pszVersion = m_strTag.Get() + 1;
	if ( nPatchVersion <= m_nLocalPatchVersion )
	{
		m_strAvailableURL.Clear();
		if ( m_bRequestedByUser )
		{
			Msg( "Update check: this version (%s) is up to date. The latest release is %s.\n", m_strLocalVersion.Get(), pszVersion );
		}
		return;
	}

	m_strAvailableURL = CFmtStr1024( "https://github.com/%s/releases/tag/%s", m_strRepository.Get(), m_strTag.Get() );
	Msg( "Version %s is available (this is %s). Download it from %s\n", pszVersion, m_strLocalVersion.Get(), m_strAvailableURL.Get() );
}

#ifdef CLIENT_DLL
CON_COMMAND( cl_check_for_updates, "Check for new releases of the game now." )
{
	s_UpdateChecker.Check( true );
}
#else
CON_COMMAND( sv_check_for_updates, "Check for new releases of the game now." )
{
	if ( !UTIL_IsCommandIssuedByServerAdmin() )
		return;

	s_UpdateChecker.Check( true );
}
#endif
