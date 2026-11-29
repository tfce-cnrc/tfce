//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================
#ifndef TF_PLAYERANIMSTATE_H
#define TF_PLAYERANIMSTATE_H
#ifdef _WIN32
#pragma once
#endif

#include "convar.h"
#include "multiplayer_animstate.h"

#if defined( CLIENT_DLL )
class C_TFPlayer;
#define CTFPlayer C_TFPlayer
#else
class CTFPlayer;
#endif

// ------------------------------------------------------------------------------------------------ //
// CPlayerAnimState declaration.
// ------------------------------------------------------------------------------------------------ //
class CTFPlayerAnimState : public CMultiPlayerAnimState
{
public:
	
	DECLARE_CLASS( CTFPlayerAnimState, CMultiPlayerAnimState );

	CTFPlayerAnimState();
	CTFPlayerAnimState( CBasePlayer *pPlayer, MultiPlayerMovementData_t &movementData );
	~CTFPlayerAnimState();

	void InitTF( CTFPlayer *pPlayer );
	CTFPlayer *GetTFPlayer( void )							{ return m_pTFPlayer; }

	void ClearAnimationState() override;
	Activity TranslateActivity( Activity actDesired ) override;
	Activity ActivityOverride( Activity baseAct, bool *pRequired );
	void Update( float eyeYaw, float eyePitch ) override;

	void	DoAnimationEvent( PlayerAnimEvent_t event, int nData = 0 ) override;
	virtual void CheckStunAnimation();
	Activity CalcMainActivity() override;
	void ComputePoseParam_AimYaw( CStudioHdr *pStudioHdr ) override;


	float GetCurrentMaxGroundSpeed() override;
	float GetGesturePlaybackRate( void ) override;

	bool	HandleMoving( Activity &idealActivity ) override;
	bool	HandleJumping( Activity &idealActivity ) override;
	bool	HandleDucking( Activity &idealActivity ) override;
	bool	HandleSwimming( Activity &idealActivity ) override;

	bool ShouldUpdateAnimState() override;

	void GetOuterAbsVelocity( Vector& vel ) override;

	bool	IsItemTestingBot( void );

	void RestartGesture( int iGestureSlot, Activity iGestureActivity, bool bAutoKill = true ) override;

	void	SetRenderangles( const QAngle& angles ) { m_angRender = angles; }

	void	Vehicle_LeanAccel( float flInAccel );
private:
	void Taunt_ComputePoseParam_MoveX( CStudioHdr *pStudioHdr );
	void Taunt_ComputePoseParam_MoveY( CStudioHdr *pStudioHdr );
	void Vehicle_ComputePoseParam_MoveYaw( CStudioHdr *pStudioHdr );
	void Vehicle_ComputePoseParam_AccelLean( CStudioHdr *pStudioHdr );
	
	CTFPlayer   *m_pTFPlayer;
	bool		m_bInAirWalk;
	float		m_flHoldDeployedPoseUntilTime;
	float		m_flTauntMoveX;
	float		m_flTauntMoveY;
	float		m_flVehicleLeanVel;
	float		m_flVehicleLeanPos;
	Vector		m_vecSmoothedUp;

	typedef std::pair< int, float > CachedPoseParam_t;
	CUtlVector< CachedPoseParam_t > m_PlayerPoseParams;
};

CTFPlayerAnimState *CreateTFPlayerAnimState( CTFPlayer *pPlayer );

#endif // TF_PLAYERANIMSTATE_H
