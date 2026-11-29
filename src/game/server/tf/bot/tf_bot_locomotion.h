//========= Copyright Valve Corporation, All rights reserved. ============//
// tf_bot_locomotion.h
// Team Fortress NextBot locomotion interface
// Michael Booth, May 2010

#ifndef TF_BOT_LOCOMOTION_H
#define TF_BOT_LOCOMOTION_H

#include "NextBot/Player/NextBotPlayerLocomotion.h"

//----------------------------------------------------------------------------
class CTFBotLocomotion : public PlayerLocomotion
{
public:
	DECLARE_CLASS( CTFBotLocomotion, PlayerLocomotion );

	CTFBotLocomotion( INextBot *bot ) : PlayerLocomotion( bot )
	{
	}

	virtual ~CTFBotLocomotion() { }

	void Update( void ) override;								// (EXTEND) update internal state

	void Approach( const Vector &pos, float goalWeight = 1.0f ) override;	// move directly towards the given position

	float GetMaxJumpHeight( void ) const override;				// return maximum height of a jump
	float GetDeathDropHeight( void ) const override;			// distance at which we will die if we fall

	float GetRunSpeed( void ) const override;				// get maximum running speed

	bool IsAreaTraversable( const CNavArea *baseArea ) const override;	// return true if given area can be used for navigation
	bool IsEntityTraversable( CBaseEntity *obstacle, TraverseWhenType when = EVENTUALLY ) const override;

	//
	// ILocomotion modifiers
	//
	void Jump( void ) OVERRIDE;								// initiate a simple undirected jump in the air

protected:
	void AdjustPosture( const Vector &moveGoal ) override { }	// never crouch to navigate
};

inline float CTFBotLocomotion::GetMaxJumpHeight( void ) const
{
	// http://developer.valvesoftware.com/wiki/TF2/Team_Fortress_2_Mapper%27s_Reference
	return 72.0f;
}

#endif // TF_BOT_LOCOMOTION_H
