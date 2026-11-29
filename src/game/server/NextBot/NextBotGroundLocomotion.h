//========= Copyright Valve Corporation, All rights reserved. ============//
// NextBotGroundLocomotion.h
// Basic ground-based movement for NextBotCombatCharacters
// Author: Michael Booth, February 2009
// Note: This is a refactoring of ZombieBotLocomotion from L4D

#ifndef NEXT_BOT_GROUND_LOCOMOTION_H
#define NEXT_BOT_GROUND_LOCOMOTION_H

#include "NextBotLocomotionInterface.h"
#include "nav_mesh.h"


class NextBotCombatCharacter;

//----------------------------------------------------------------------------------------------------------------
/**
 * Basic ground-based movement for NextBotCombatCharacters.
 * This locomotor resolves collisions and assumes a ground-based bot under the influence of gravity.
 */
class NextBotGroundLocomotion : public ILocomotion
{
public:
	DECLARE_CLASS( NextBotGroundLocomotion, ILocomotion );

	NextBotGroundLocomotion( INextBot *bot );
	virtual ~NextBotGroundLocomotion();
	
	void Reset( void ) override;							// reset locomotor to initial state
	void Update( void ) override;						// update internal state

	void Approach( const Vector &pos, float goalWeight = 1.0f ) override;	// move directly towards the given position
	void DriveTo( const Vector &pos ) override;			// Move the bot to the precise given position immediately, 

	bool ClimbUpToLedge( const Vector &landingGoal, const Vector &landingForward, const CBaseEntity *obstacle ) override;	// initiate a jump to an adjacent high ledge, return false if climb can't start
	void JumpAcrossGap( const Vector &landingGoal, const Vector &landingForward ) override;	// initiate a jump across an empty volume of space to far side
	void Jump( void ) override;							// initiate a simple undirected jump in the air
	bool IsClimbingOrJumping( void ) const override;		// is jumping in any form
	bool IsClimbingUpToLedge( void ) const override;		// is climbing up to a high ledge
	bool IsJumpingAcrossGap( void ) const override;		// is jumping across a gap to the far side

	void Run( void ) override;							// set desired movement speed to running
	void Walk( void ) override;							// set desired movement speed to walking
	void Stop( void ) override;							// set desired movement speed to stopped
	bool IsRunning( void ) const override;
	void SetDesiredSpeed( float speed ) override;		// set desired speed for locomotor movement
	float GetDesiredSpeed( void ) const override;		// returns the current desired speed

	float GetSpeedLimit( void ) const override;			// get maximum speed bot can reach, regardless of desired speed

	bool IsOnGround( void ) const override;				// return true if standing on something
	void OnLeaveGround( CBaseEntity *ground ) override;	// invoked when bot leaves ground for any reason
	void OnLandOnGround( CBaseEntity *ground ) override;	// invoked when bot lands on the ground after being in the air
	CBaseEntity *GetGround( void ) const override;		// return the current ground entity or NULL if not on the ground
	const Vector &GetGroundNormal( void ) const override;// surface normal of the ground we are in contact with

	void ClimbLadder( const CNavLadder *ladder, const CNavArea *dismountGoal ) override;		// climb the given ladder to the top and dismount
	void DescendLadder( const CNavLadder *ladder, const CNavArea *dismountGoal ) override;		// descend the given ladder to the bottom and dismount
	bool IsUsingLadder( void ) const override;
	bool IsAscendingOrDescendingLadder( void ) const override;	// we are actually on the ladder right now, either climbing up or down

	void FaceTowards( const Vector &target ) override;	// rotate body to face towards "target"

	void SetDesiredLean( const QAngle &lean ) override;
	const QAngle &GetDesiredLean( void ) const override;

	const Vector &GetFeet( void ) const override;		// return position of "feet" - the driving point where the bot contacts the ground

	float GetStepHeight( void ) const override;			// if delta Z is greater than this, we have to jump to get up
	float GetMaxJumpHeight( void ) const override;		// return maximum height of a jump
	float GetDeathDropHeight( void ) const override;		// distance at which we will die if we fall

	float GetRunSpeed( void ) const override;			// get maximum running speed
	float GetWalkSpeed( void ) const override;			// get maximum walking speed

	float GetMaxAcceleration( void ) const override;		// return maximum acceleration of locomotor
	float GetMaxDeceleration( void ) const override;		// return maximum deceleration of locomotor

	virtual const Vector &GetAcceleration( void ) const;	// return current world space acceleration
	virtual void SetAcceleration( const Vector &accel );	// set world space acceleration

	const Vector &GetVelocity( void ) const override;	// return current world space velocity
	virtual void SetVelocity( const Vector &vel );		// set world space velocity

	void OnMoveToSuccess( const Path *path ) override;		// invoked when an bot reaches its MoveTo goal
	void OnMoveToFailure( const Path *path, MoveToFailureType reason ) override;	// invoked when an bot fails to reach a MoveTo goal

private:
	void UpdatePosition( const Vector &newPos );			// move to newPos, resolving any collisions along the way
	void UpdateGroundConstraint( void );					// keep ground solid
	Vector ResolveCollisionV0( Vector from, Vector to, int recursionLimit );

	Vector ResolveZombieCollisions( const Vector &pos );	// push away zombies that are interpenetrating
	Vector ResolveCollision( const Vector &from, const Vector &to, int recursionLimit );	// check for collisions along move
	bool DetectCollision( trace_t *pTrace, int &nDestructionAllowed, const Vector &from, const Vector &to, const Vector &vecMins, const Vector &vecMaxs );
	void ApplyAccumulatedApproach( void );
	bool DidJustJump( void ) const;							// return true if we just started a jump
	bool TraverseLadder( void );							// return true if we are climbing a ladder

	virtual float GetGravity( void ) const;					// return gravity force acting on bot
	virtual float GetFrictionForward( void ) const;			// return magnitude of forward friction
	virtual float GetFrictionSideways( void ) const;		// return magnitude of lateral friction
	virtual float GetMaxYawRate( void ) const;				// return max rate of yaw rotation


private:
	NextBotCombatCharacter *m_nextBot;

	Vector m_priorPos;										// last update's position
	Vector m_lastValidPos;									// last valid position (not interpenetrating)
	
	Vector m_acceleration;
	Vector m_velocity;
	
	float m_desiredSpeed;									// speed bot wants to be moving
	float m_actualSpeed;									// actual speed bot is moving

	float m_maxRunSpeed;

	float m_forwardLean;
	float m_sideLean;
	QAngle m_desiredLean;
	
	bool m_isJumping;										// if true, we have jumped and have not yet hit the ground
	bool m_isJumpingAcrossGap;								// if true, we have jumped across a gap and have not yet hit the ground
	EHANDLE m_ground;										// have to manage this ourselves, since MOVETYPE_CUSTOM always NULLs out GetGroundEntity()
	Vector m_groundNormal;									// surface normal of the ground we are in contact with
	bool m_isClimbingUpToLedge;									// true if we are jumping up to an adjacent ledge
	Vector m_ledgeJumpGoalPos;
	bool m_isUsingFullFeetTrace;							// true if we're in the air and tracing the lowest StepHeight in ResolveCollision

	const CNavLadder *m_ladder;								// ladder we are currently climbing/descending
	const CNavArea *m_ladderDismountGoal;					// the area we enter when finished with our ladder move
	bool m_isGoingUpLadder;									// if false, we're going down

	CountdownTimer m_inhibitObstacleAvoidanceTimer;			// when active, turn off path following feelers

	CountdownTimer m_wiggleTimer;							// for wiggling
	NavRelativeDirType m_wiggleDirection;

	mutable Vector m_eyePos;								// for use with GetEyes(), etc.

	Vector m_moveVector;									// the direction of our motion in XY plane
	float m_moveYaw;										// global yaw of movement direction

	Vector m_accumApproachVectors;							// weighted sum of Approach() calls since last update
	float m_accumApproachWeights;
	bool m_bRecomputePostureOnCollision;

	CountdownTimer m_ignorePhysicsPropTimer;				// if active, don't collide with physics props (because we got stuck in one)
	EHANDLE m_ignorePhysicsProp;							// which prop to ignore
};


inline float NextBotGroundLocomotion::GetGravity( void ) const
{
	return 1000.0f;
}

inline float NextBotGroundLocomotion::GetFrictionForward( void ) const
{
	return 0.0f;
}

inline float NextBotGroundLocomotion::GetFrictionSideways( void ) const
{
	return 3.0f;
}

inline float NextBotGroundLocomotion::GetMaxYawRate( void ) const
{
	return 250.0f;
}

inline CBaseEntity *NextBotGroundLocomotion::GetGround( void ) const
{
	return m_ground;
}


inline const Vector &NextBotGroundLocomotion::GetGroundNormal( void ) const
{
	return m_groundNormal;
}


inline void NextBotGroundLocomotion::SetDesiredLean( const QAngle &lean )
{
	m_desiredLean = lean;
}


inline const QAngle &NextBotGroundLocomotion::GetDesiredLean( void ) const
{
	return m_desiredLean;
}


inline void NextBotGroundLocomotion::SetDesiredSpeed( float speed )
{
	m_desiredSpeed = speed;
}


inline float NextBotGroundLocomotion::GetDesiredSpeed( void ) const
{
	return m_desiredSpeed;
}


inline bool NextBotGroundLocomotion::IsClimbingOrJumping( void ) const
{
	return m_isJumping;
}

inline bool NextBotGroundLocomotion::IsClimbingUpToLedge( void ) const
{
	return m_isClimbingUpToLedge;
}

inline bool NextBotGroundLocomotion::IsJumpingAcrossGap( void ) const
{
	return m_isJumpingAcrossGap;
}

inline bool NextBotGroundLocomotion::IsRunning( void ) const
{
	/// @todo Rethink interface to distinguish actual state vs desired state (do we want to be running, or are we actually at running speed right now)
	return m_actualSpeed > 0.9f * GetRunSpeed();
}


inline float NextBotGroundLocomotion::GetStepHeight( void ) const
{
	return 18.0f;
}


inline float NextBotGroundLocomotion::GetMaxJumpHeight( void ) const
{
	return 180.0f; // 120.0f; // 84.0f; // 58.0f;
}


inline float NextBotGroundLocomotion::GetDeathDropHeight( void ) const
{
	return 200.0f;
}


inline float NextBotGroundLocomotion::GetRunSpeed( void ) const
{
	return 150.0f;
}


inline float NextBotGroundLocomotion::GetWalkSpeed( void ) const
{
	return 75.0f;
}

inline float NextBotGroundLocomotion::GetMaxAcceleration( void ) const
{
	return 500.0f;
}

inline float NextBotGroundLocomotion::GetMaxDeceleration( void ) const
{
	return 500.0f;
}


#endif // NEXT_BOT_GROUND_LOCOMOTION_H

