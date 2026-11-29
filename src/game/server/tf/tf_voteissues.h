//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose:  TF-specific things to vote on
//
//=============================================================================

#ifndef TF_VOTEISSUES_H
#define TF_VOTEISSUES_H

#ifdef _WIN32
#pragma once
#endif

#include "econ_item_data.h"
#include "vote_controller.h"
#include "GameEventListener.h"

class CTFPlayer;

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CBaseTFIssue : public CBaseIssue
{
	// Overrides to BaseIssue standard to this mod.
public:
	CBaseTFIssue( const char *typeString, CVoteController *pVoteController ) : CBaseIssue(typeString, pVoteController)
	{
	}
};

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CRestartGameIssue : public CBaseTFIssue
{
public:
	CRestartGameIssue( CVoteController *pVoteController ) : CBaseTFIssue( "RestartGame", pVoteController ) { } // This string will have "Vote_" glued onto the front for localization (i.e. "#Vote_RestartGame")
	
	void		ExecuteCommand( void ) OVERRIDE;
	bool		IsEnabled( void ) OVERRIDE;
	bool		RequestCallVote( int iEntIndex, const char *pszDetails, vote_create_failed_t &nFailCode, int &nTime ) OVERRIDE;
	const char *GetDisplayString( void ) OVERRIDE;
	void		ListIssueDetails( CBasePlayer *forWhom ) OVERRIDE;
	const char *GetVotePassedString( void ) OVERRIDE;
};

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CKickIssue : public CBaseTFIssue
{
public:
	CKickIssue( CVoteController *pVoteController ) : CBaseTFIssue( "Kick", pVoteController ) { } // This string will have "Vote_" glued onto the front for localization (i.e. "#Vote_Kick")

	void		ExecuteCommand( void ) OVERRIDE;
	bool		IsEnabled( void ) OVERRIDE;
	bool		RequestCallVote( int iEntIndex, const char *pszDetails, vote_create_failed_t &nFailCode, int &nTime ) OVERRIDE;
	const char *GetDisplayString( void ) OVERRIDE;
	void		ListIssueDetails( CBasePlayer *pForWhom ) OVERRIDE;
	const char *GetVotePassedString( void ) OVERRIDE;
	bool		IsTeamRestrictedVote( void ) OVERRIDE				{ return true; }
	void		OnVoteFailed( int iEntityHoldingVote ) OVERRIDE;
	void		OnVoteStarted( void ) OVERRIDE;
	const char *GetDetailsString( void ) OVERRIDE;
	// Process results specially due to match-system overrides in votekicks
	EVoteAction ProcessResults( const CUtlVector <const char*> &vecOptions, const int arVoteCountByOption[],
	                                    const CUtlMap<CSteamID, int> &mapVotesBySteamID, int nHighestCountOption,
	                                    int nTotalVotes, int nPotentialVoters ) OVERRIDE;

	// Get a kick reason from string and vice versa.  String is the case-insensitive suffix, so "cheating" <->
	// TFVoteKickReason_Cheating
	static TFVoteKickReason ParseKickReason( const char *pszReason );
	static const char*      KickReasonString( TFVoteKickReason );

	void OnPlayerDisconnected( CBasePlayer *pPlayer ) OVERRIDE;

private:
	void				Init( void );
	bool				CreateVoteDataFromDetails( const char *pszDetails );
	void				PrintLogData( void );

	CSteamID			m_steamIDVoteCaller;
	CSteamID			m_steamIDVoteTarget;
	char				m_szTargetPlayerName[MAX_PLAYER_NAME_LENGTH] = { 0 };
	TFVoteKickReason	m_eKickReason                                = TFVoteKickReason_Other;
};

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CChangeLevelIssue : public CBaseTFIssue
{
public:
	CChangeLevelIssue( CVoteController *pVoteController ) : CBaseTFIssue( "ChangeLevel", pVoteController ) { } // This string will have "Vote_" glued onto the front for localization (i.e. "#Vote_ChangeLevel")
	
	void		ExecuteCommand( void ) OVERRIDE;
	bool		IsEnabled( void ) OVERRIDE;
	bool		CanTeamCallVote( int iTeam ) const OVERRIDE;
	bool		RequestCallVote( int iEntIndex, const char *pszDetails, vote_create_failed_t &nFailCode, int &nTime ) OVERRIDE;
	const char *GetDisplayString( void ) OVERRIDE;
	void		ListIssueDetails( CBasePlayer *pForWhom ) OVERRIDE;
	const char *GetVotePassedString( void ) OVERRIDE;
	const char *GetDetailsString( void ) OVERRIDE;
	bool		IsYesNoVote( void ) OVERRIDE;
};

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CNextLevelIssue : public CBaseTFIssue
{
public:
	CNextLevelIssue( CVoteController *pVoteController ) : CBaseTFIssue( "NextLevel", pVoteController ) { } // This string will have "Vote_" glued onto the front for localization (i.e. "#Vote_NextLevel")
	
	void		ExecuteCommand( void ) OVERRIDE;
	bool		IsEnabled( void ) OVERRIDE;
	bool		CanTeamCallVote( int iTeam ) const OVERRIDE;
	bool		RequestCallVote( int iEntIndex, const char *pszDetails, vote_create_failed_t &nFailCode, int &nTime ) OVERRIDE;
	const char *GetDisplayString( void ) OVERRIDE;
	void		ListIssueDetails( CBasePlayer *pForWhom ) OVERRIDE;
	const char *GetVotePassedString( void ) OVERRIDE;
	const char *GetDetailsString( void ) OVERRIDE;
	bool		IsYesNoVote( void ) OVERRIDE;
	int			GetNumberVoteOptions( void ) OVERRIDE;
	bool		GetVoteOptions( CUtlVector <const char*> &vecNames ) OVERRIDE;
	float		GetQuorumRatio( void ) OVERRIDE;

private:
	CUtlVector <const char *> m_IssueOptions;
};

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CExtendLevelIssue : public CBaseTFIssue
{
public:
	CExtendLevelIssue( CVoteController *pVoteController ) : CBaseTFIssue( "ExtendLevel", pVoteController ) { } // This string will have "Vote_" glued onto the front for localization (i.e. "#Vote_ExtendLevel")

	void		ExecuteCommand( void ) OVERRIDE;
	bool		IsEnabled( void ) OVERRIDE;
	bool		RequestCallVote( int iEntIndex, const char *pszDetails, vote_create_failed_t &nFailCode, int &nTime ) OVERRIDE;
	const char *GetDisplayString( void ) OVERRIDE;
	void		ListIssueDetails( CBasePlayer *pForWhom ) OVERRIDE;
	const char *GetVotePassedString( void ) OVERRIDE;
	float		GetQuorumRatio( void ) OVERRIDE;
};

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CScrambleTeams : public CBaseTFIssue
{
public:
	CScrambleTeams( CVoteController *pVoteController ) : CBaseTFIssue( "ScrambleTeams", pVoteController ) { } // This string will have "Vote_" glued onto the front for localization (i.e. "#Vote_ScrambleTeams")

	void		ExecuteCommand( void ) OVERRIDE;
	bool		IsEnabled( void ) OVERRIDE;
	bool		RequestCallVote( int iEntIndex, const char *pszDetails, vote_create_failed_t &nFailCode, int &nTime ) OVERRIDE;
	const char *GetDisplayString( void ) OVERRIDE;
	void		ListIssueDetails( CBasePlayer *pForWhom ) OVERRIDE;
	const char *GetVotePassedString( void ) OVERRIDE;
};

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CMannVsMachineChangeChallengeIssue : public CBaseTFIssue
{
public:
	CMannVsMachineChangeChallengeIssue( CVoteController *pVoteController ) : CBaseTFIssue( "ChangeMission", pVoteController ) { } // This string will have "Vote_" glued onto the front for localization (i.e. "#Vote_ChangeMission")
	
	void		ExecuteCommand( void ) OVERRIDE;
	bool		IsEnabled( void ) OVERRIDE;
	bool		CanTeamCallVote( int iTeam ) const OVERRIDE;
	bool		RequestCallVote( int iEntIndex, const char *pszDetails, vote_create_failed_t &nFailCode, int &nTime ) OVERRIDE;
	const char *GetDisplayString( void ) OVERRIDE;
	void		ListIssueDetails( CBasePlayer *pForWhom ) OVERRIDE;
	const char *GetVotePassedString( void ) OVERRIDE;
	const char *GetDetailsString( void ) OVERRIDE;
	bool		IsYesNoVote( void ) OVERRIDE;
	int			GetNumberVoteOptions( void ) OVERRIDE;

private:
	CUtlVector <const char *> m_IssueOptions;
};

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CTeamAutoBalanceIssue : public CBaseTFIssue
{
public:
	CTeamAutoBalanceIssue( CVoteController *pVoteController ) : CBaseTFIssue( "TeamAutoBalance", pVoteController ) { } // This string will have "Vote_" glued onto the front for localization (i.e. "#Vote_TeamAutoBalance")
	
	const char	*GetTypeStringLocalized( void ) OVERRIDE;
	void		ExecuteCommand( void ) OVERRIDE;
	bool		IsEnabled( void ) OVERRIDE;
	bool		RequestCallVote( int iEntIndex, const char *pszDetails, vote_create_failed_t &nFailCode, int &nTime ) OVERRIDE;
	const char *GetDisplayString( void ) OVERRIDE;
	void		ListIssueDetails( CBasePlayer *forWhom ) OVERRIDE;
	const char *GetVotePassedString( void ) OVERRIDE;
	float		GetQuorumRatio( void ) OVERRIDE;
};

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CClassLimitsIssue : public CBaseTFIssue
{
public:
	CClassLimitsIssue( CVoteController *pVoteController ) : CBaseTFIssue( "ClassLimits", pVoteController ) { } // This string will have "Vote_" glued onto the front for localization (i.e. "#Vote_ClassLimits")

	const char	*GetTypeStringLocalized( void ) OVERRIDE;
	void		ExecuteCommand( void ) OVERRIDE;
	bool		IsEnabled( void ) OVERRIDE;
	bool		RequestCallVote( int iEntIndex, const char *pszDetails, vote_create_failed_t &nFailCode, int &nTime ) OVERRIDE;
	const char *GetDisplayString( void ) OVERRIDE;
	void		ListIssueDetails( CBasePlayer *forWhom ) OVERRIDE;
	const char *GetVotePassedString( void ) OVERRIDE;
	const char *GetDetailsString( void ) OVERRIDE;
private:
	CUtlString m_sRetString;
};

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CPauseGameIssue : public CBaseTFIssue
{
public:
	CPauseGameIssue( CVoteController *pVoteController ) : CBaseTFIssue( "PauseGame", pVoteController ) {}	// This string will have "Vote_" glued onto the front for localization (i.e. "#Vote_PauseGame")

	void		ExecuteCommand( void ) OVERRIDE;
	bool		IsEnabled( void ) OVERRIDE;
	bool		RequestCallVote( int iEntIndex, const char *pszDetails, vote_create_failed_t &nFailCode, int &nTime ) OVERRIDE;
	const char *GetDisplayString( void ) OVERRIDE;
	void		ListIssueDetails( CBasePlayer *forWhom ) OVERRIDE;
	const char *GetVotePassedString( void ) OVERRIDE;
	const char *GetDetailsString( void ) OVERRIDE;
private:
	CUtlString m_sRetString;
};


static const char* g_pszVoteKickString = "#TF_Vote_kicked";

#endif // TF_VOTEISSUES_H
