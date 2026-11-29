//========= Copyright Valve Corporation, All rights reserved. ============//
#ifndef BOT_NPC_BODY_H
#define BOT_NPC_BODY_H

#include "animation.h"
#include "NextBotBodyInterface.h"

class INextBot;


//----------------------------------------------------------------------------------------------------------------
/**
 * The interface for control and information about the bot's body state (posture, animation state, etc)
 */
class CBotNPCBody : public IBody
{
public:
	CBotNPCBody( INextBot *bot );
	virtual ~CBotNPCBody() { }

	void Update( void ) override;

	bool StartActivity( Activity act, unsigned int flags = 0 ) override;
	Activity GetActivity( void ) const override;							// return currently animating activity
	bool IsActivity( Activity act ) const override;						// return true if currently animating activity matches the given one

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

	unsigned int GetSolidMask( void ) const override;					// return the bot's collision mask (hack until we get a general hull trace abstraction here or in the locomotion interface)
	unsigned int GetCollisionGroup( void ) const override;

private:
	int m_currentActivity;
	int m_moveXPoseParameter;	
	int m_moveYPoseParameter;
	QAngle m_desiredAimAngles;
};


inline Activity CBotNPCBody::GetActivity( void ) const
{
	return (Activity)m_currentActivity;
}

inline bool CBotNPCBody::IsActivity( Activity act ) const
{
	return act == m_currentActivity ? true : false;
}

inline unsigned int CBotNPCBody::GetCollisionGroup( void ) const
{
	return COLLISION_GROUP_PLAYER_MOVEMENT;
}

#endif // BOT_NPC_BODY_H
