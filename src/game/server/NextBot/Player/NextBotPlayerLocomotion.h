// NextBotPlayerLocomotion.h
// Locomotor for CBasePlayer derived bots
// Author: Michael Booth, November 2005
//========= Copyright Valve Corporation, All rights reserved. ============//

#ifndef _NEXT_BOT_PLAYER_LOCOMOTION_H_
#define _NEXT_BOT_PLAYER_LOCOMOTION_H_

#include "NextBot.h"
#include "NextBotLocomotionInterface.h"
#include "Path/NextBotPathFollow.h"

class CBasePlayer;

//--------------------------------------------------------------------------------------------------
/**
 * Basic player locomotion implementation
 */
class PlayerLocomotion : public ILocomotion
{
public:
	DECLARE_CLASS( PlayerLocomotion, ILocomotion );

	PlayerLocomotion( INextBot *bot );
	virtual ~PlayerLocomotion() { }

	void Reset( void ) override;							// reset to initial state
	void Update( void ) override;						// update internal state

	void Approach( const Vector &pos, float goalWeight = 1.0f ) override;	// move directly towards the given position
	void DriveTo( const Vector &pos ) override;			// Move the bot to the precise given position immediately, 

	//
	// ILocomotion modifiers
	//
	bool ClimbUpToLedge( const Vector &landingGoal, const Vector &landingForward, const CBaseEntity *obstacle ) override;	// initiate a jump to an adjacent high ledge, return false if climb can't start
	void JumpAcrossGap( const Vector &landingGoal, const Vector &landingForward ) override;	// initiate a jump across an empty volume of space to far side
	void Jump( void ) override;								// initiate a simple undirected jump in the air
	bool IsClimbingOrJumping( void ) const override;					// is jumping in any form
	bool IsClimbingUpToLedge( void ) const override;			// is climbing up to a high ledge
	bool IsJumpingAcrossGap( void ) const override;			// is jumping across a gap to the far side

	void Run( void ) override;								// set desired movement speed to running
	void Walk( void ) override;								// set desired movement speed to walking
	void Stop( void ) override;								// set desired movement speed to stopped
	bool IsRunning( void ) const override;
	void SetDesiredSpeed( float speed ) override;			// set desired speed for locomotor movement
	float GetDesiredSpeed( void ) const override;			// returns the current desired speed
	virtual void SetMinimumSpeedLimit( float limit );		// speed cannot drop below this 
	virtual void SetMaximumSpeedLimit( float limit );		// speed cannot rise above this 

	bool IsOnGround( void ) const override;					// return true if standing on something
	CBaseEntity *GetGround( void ) const override;			// return the current ground entity or NULL if not on the ground
	const Vector &GetGroundNormal( void ) const override;	// surface normal of the ground we are in contact with

	void ClimbLadder( const CNavLadder *ladder, const CNavArea *dismountGoal ) override;		// climb the given ladder to the top and dismount
	void DescendLadder( const CNavLadder *ladder, const CNavArea *dismountGoal ) override;		// descend the given ladder to the bottom and dismount
	bool IsUsingLadder( void ) const override;
	bool IsAscendingOrDescendingLadder( void ) const override;	// we are actually on the ladder right now, either climbing up or down
	bool IsAbleToAutoCenterOnLadder( void ) const override;

	void FaceTowards( const Vector &target ) override;		// rotate body to face towards "target"

	void SetDesiredLean( const QAngle &lean ) override	{ }
	const QAngle &GetDesiredLean( void ) const override	{ static QAngle junk; return junk; }

	//
	// ILocomotion information
	//
	const Vector &GetFeet( void ) const override;			// return position of "feet" - point below centroid of bot at feet level

	float GetStepHeight( void ) const override;				// if delta Z is greater than this, we have to jump to get up
	float GetMaxJumpHeight( void ) const override;			// return maximum height of a jump
	float GetDeathDropHeight( void ) const override;			// distance at which we will die if we fall

	float GetRunSpeed( void ) const override;				// get maximum running speed
	float GetWalkSpeed( void ) const override;				// get maximum walking speed

	float GetMaxAcceleration( void ) const override;			// return maximum acceleration of locomotor
	float GetMaxDeceleration( void ) const override;			// return maximum deceleration of locomotor

	const Vector &GetVelocity( void ) const override;		// return current world space velocity

protected:
	void AdjustPosture( const Vector &moveGoal ) override;

private:
	CBasePlayer *m_player;									// the player we are locomoting	

	mutable bool m_isJumping;
	CountdownTimer m_jumpTimer;

	bool m_isClimbingUpToLedge;
	bool m_isJumpingAcrossGap;
	Vector m_landingGoal;
	bool m_hasLeftTheGround;

	float m_desiredSpeed;
	float m_minSpeedLimit;
	float m_maxSpeedLimit;

	bool TraverseLadder( void );			// when climbing/descending a ladder

	enum LadderState
	{
		NO_LADDER,							// not using a ladder
		APPROACHING_ASCENDING_LADDER,
		APPROACHING_DESCENDING_LADDER,
		ASCENDING_LADDER,
		DESCENDING_LADDER,
		DISMOUNTING_LADDER_TOP,
		DISMOUNTING_LADDER_BOTTOM,
	};

	LadderState m_ladderState;
	LadderState ApproachAscendingLadder( void );
	LadderState ApproachDescendingLadder( void );
	LadderState AscendLadder( void );
	LadderState DescendLadder( void );
	LadderState DismountLadderTop( void );
	LadderState DismountLadderBottom( void );
	
	const CNavLadder *m_ladderInfo;
	const CNavArea *m_ladderDismountGoal;
	CountdownTimer m_ladderTimer;			// a "give up" timer if things go awry

	bool IsClimbPossible( INextBot *me, const CBaseEntity *obstacle ) const;
};


inline float PlayerLocomotion::GetStepHeight( void ) const
{
	return 18.0f;
}


inline float PlayerLocomotion::GetMaxJumpHeight( void ) const
{
	return 57.0f;
}


inline float PlayerLocomotion::GetDeathDropHeight( void ) const
{
	return 200.0f;
}


inline float PlayerLocomotion::GetMaxAcceleration( void ) const
{
	return 100.0f;
}

inline float PlayerLocomotion::GetMaxDeceleration( void ) const
{
	return 200.0f;
}

inline void PlayerLocomotion::Run( void )
{
	m_desiredSpeed = GetRunSpeed();
}

inline void PlayerLocomotion::Walk( void )
{
	m_desiredSpeed = GetWalkSpeed();
}

inline void PlayerLocomotion::Stop( void )
{
	m_desiredSpeed = 0.0f;
}

inline bool PlayerLocomotion::IsRunning( void ) const
{
	return true;
}

inline void PlayerLocomotion::SetDesiredSpeed( float speed )
{
	m_desiredSpeed = speed;
}

inline float PlayerLocomotion::GetDesiredSpeed( void ) const
{
	return clamp( m_desiredSpeed, m_minSpeedLimit, m_maxSpeedLimit );
}

inline void PlayerLocomotion::SetMinimumSpeedLimit( float limit )
{
	m_minSpeedLimit = limit;
}

inline void PlayerLocomotion::SetMaximumSpeedLimit( float limit )
{
	m_maxSpeedLimit = limit;
}

inline bool PlayerLocomotion::IsAbleToAutoCenterOnLadder( void ) const
{
	return IsUsingLadder() && (m_ladderState == ASCENDING_LADDER || m_ladderState == DESCENDING_LADDER);
}

inline bool PlayerLocomotion::IsAscendingOrDescendingLadder( void ) const
{
	switch( m_ladderState )
	{
	case ASCENDING_LADDER:
	case DESCENDING_LADDER:
	case DISMOUNTING_LADDER_TOP:
	case DISMOUNTING_LADDER_BOTTOM:
		return true;
	default:
		// Explicitly handle the default so that clang knows not to warn us.
		// warning: enumeration values 'NO_LADDER', 'APPROACHING_ASCENDING_LADDER', and 'APPROACHING_DESCENDING_LADDER' not handled in switch [-Wswitch-enum]
		break;
	}

	return false;
}


#endif // _NEXT_BOT_PLAYER_LOCOMOTION_H_
