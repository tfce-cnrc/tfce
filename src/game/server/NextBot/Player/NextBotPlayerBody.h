// NextBotPlayerBody.h
// Control and information about the bot's body state (posture, animation state, etc)
// Author: Michael Booth, October 2006
//========= Copyright Valve Corporation, All rights reserved. ============//

#ifndef _NEXT_BOT_PLAYER_BODY_H_
#define _NEXT_BOT_PLAYER_BODY_H_

#include "NextBotBodyInterface.h"


//----------------------------------------------------------------------------------------------------------------
/**
 * A useful reply for IBody::AimHeadTowards.  When the
 * head is aiming on target, press the fire button.
 */
class PressFireButtonReply : public INextBotReply
{
public:
	void OnSuccess( INextBot *bot ) override;	// invoked when process completed successfully
};


//----------------------------------------------------------------------------------------------------------------
/**
 * A useful reply for IBody::AimHeadTowards.  When the
 * head is aiming on target, press the alt-fire button.
 */
class PressAltFireButtonReply : public INextBotReply
{
public:
	void OnSuccess( INextBot *bot ) override;	// invoked when process completed successfully
};


//----------------------------------------------------------------------------------------------------------------
/**
 * A useful reply for IBody::AimHeadTowards.  When the
 * head is aiming on target, press the jump button.
 */
class PressJumpButtonReply : public INextBotReply
{
public:
	void OnSuccess( INextBot *bot ) override;	// invoked when process completed successfully
};


//----------------------------------------------------------------------------------------------------------------
/**
 * The interface for control and information about the bot's body state (posture, animation state, etc)
 */
class PlayerBody : public IBody
{
public:
	PlayerBody( INextBot *bot );
	virtual ~PlayerBody();

	void Reset( void ) override;										// reset to initial state
	void Upkeep( void ) override;									// lightweight update guaranteed to occur every server tick

	bool SetPosition( const Vector &pos ) override;

	const Vector &GetEyePosition( void ) const override;				// return the eye position of the bot in world coordinates
	const Vector &GetViewVector( void ) const override;				// return the view unit direction vector in world coordinates

	void AimHeadTowards( const Vector &lookAtPos, 
								 LookAtPriorityType priority = BORING, 
								 float duration = 0.0f,
								 INextBotReply *replyWhenAimed = nullptr,
								 const char *reason = nullptr ) override;		// aim the bot's head towards the given goal

	void AimHeadTowards( CBaseEntity *subject,
								 LookAtPriorityType priority = BORING, 
								 float duration = 0.0f,
								 INextBotReply *replyWhenAimed = nullptr,
								 const char *reason = nullptr ) override;		// continually aim the bot's head towards the given subject

	bool IsHeadAimingOnTarget( void ) const override;				// return true if the bot's head has achieved its most recent lookat target
	bool IsHeadSteady( void ) const override;						// return true if head is not rapidly turning to look somewhere else
	float GetHeadSteadyDuration( void ) const override;				// return the duration that the bot's head has been on-target
	void ClearPendingAimReply( void ) override;						// clear out currently pending replyWhenAimed callback

	float GetMaxHeadAngularVelocity( void ) const override;			// return max turn rate of head in degrees/second

	bool StartActivity( Activity act, unsigned int flags ) override;
	Activity GetActivity( void ) const override;						// return currently animating activity
	bool IsActivity( Activity act ) const override;					// return true if currently animating activity matches the given one
	bool HasActivityType( unsigned int flags ) const override;		// return true if currently animating activity has any of the given flags

	void SetDesiredPosture( PostureType posture ) override;			// request a posture change
	PostureType GetDesiredPosture( void ) const override;			// get posture body is trying to assume
	bool IsDesiredPosture( PostureType posture ) const override;		// return true if body is trying to assume this posture
	bool IsInDesiredPosture( void ) const override;					// return true if body's actual posture matches its desired posture

	PostureType GetActualPosture( void ) const override;				// return body's current actual posture
	bool IsActualPosture( PostureType posture ) const override;		// return true if body is actually in the given posture

	bool IsPostureMobile( void ) const override;						// return true if body's current posture allows it to move around the world
	bool IsPostureChanging( void ) const override;					// return true if body's posture is in the process of changing to new posture

	void SetArousal( ArousalType arousal ) override;					// arousal level change
	ArousalType GetArousal( void ) const override;					// get arousal level
	bool IsArousal( ArousalType arousal ) const override;			// return true if body is at this arousal level

	float GetHullWidth( void ) const override;						// width of bot's collision hull in XY plane
	float GetHullHeight( void ) const override;						// height of bot's current collision hull based on posture
	float GetStandHullHeight( void ) const override;					// height of bot's collision hull when standing
	float GetCrouchHullHeight( void ) const override;				// height of bot's collision hull when crouched
	const Vector &GetHullMins( void ) const override;				// return current collision hull minimums based on actual body posture
	const Vector &GetHullMaxs( void ) const override;				// return current collision hull maximums based on actual body posture

	unsigned int GetSolidMask( void ) const override;				// return the bot's collision mask (hack until we get a general hull trace abstraction here or in the locomotion interface)

	virtual CBaseEntity *GetEntity( void );					// get the entity

	CBaseEntity *GetLookAtSubject( void ) const;
private:
	CBasePlayer *m_player;
	
	PostureType m_posture;
	ArousalType m_arousal;

	mutable Vector m_eyePos;			// for use with GetEyePosition() ONLY
	mutable Vector m_viewVector;		// for use with GetViewVector() ONLY
	mutable Vector m_hullMins;			// for use with GetHullMins() ONLY
	mutable Vector m_hullMaxs;			// for use with GetHullMaxs() ONLY

	Vector m_lookAtPos;					// if m_lookAtSubject is non-NULL, it continually overwrites this position with its own
	EHANDLE m_lookAtSubject;
	Vector m_lookAtVelocity;			// world velocity of lookat point, for tracking moving subjects
	CountdownTimer m_lookAtTrackingTimer;	

	LookAtPriorityType m_lookAtPriority;
	CountdownTimer m_lookAtExpireTimer;		// how long until this lookat expired
	IntervalTimer m_lookAtDurationTimer;	// how long have we been looking at this target
	INextBotReply *m_lookAtReplyWhenAimed;
	bool m_isSightedIn;					// true if we are looking at our last lookat target
	bool m_hasBeenSightedIn;			// true if we have hit the current lookat target

	IntervalTimer m_headSteadyTimer;
	QAngle m_priorAngles;				// last update's head angles
	QAngle m_desiredAngles;

	CountdownTimer m_anchorRepositionTimer;	// the time is takes us to recenter our virtual mouse
	Vector m_anchorForward;
};

inline bool PlayerBody::IsHeadAimingOnTarget( void ) const
{
	// TODO: Calling this immediately after AimHeadTowards will always return false until next Upkeep() (MSB)
	return m_isSightedIn;
}


#endif // _NEXT_BOT_PLAYER_BODY_H_
