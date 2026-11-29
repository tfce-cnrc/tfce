//========= Copyright Valve Corporation, All rights reserved. ============//
// tf_bot_vision.h
// Team Fortress NextBot vision interface
// Michael Booth, May 2009

#ifndef TF_BOT_VISION_H
#define TF_BOT_VISION_H

#include "NextBotVisionInterface.h"

//----------------------------------------------------------------------------
class CTFBotVision : public IVision
{
public:
	CTFBotVision( INextBot *bot ) : IVision( bot )
	{
	}

	virtual ~CTFBotVision() { }

	void Update( void ) override;								// update internal state

	/**
	 * Populate "potentiallyVisible" with the set of all entities we could potentially see. 
	 * Entities in this set will be tested for visibility/recognition in IVision::Update()
	 */
	void CollectPotentiallyVisibleEntities( CUtlVector< CBaseEntity * > *potentiallyVisible ) override;

	bool IsIgnored( CBaseEntity *subject ) const override;		// return true to completely ignore this entity (may not be in sight when this is called)
	bool IsVisibleEntityNoticed( CBaseEntity *subject ) const override;		// return true if we 'notice' the subject, even though we have LOS to it

	float GetMaxVisionRange( void ) const override;				// return maximum distance vision can reach
	float GetMinRecognizeTime( void ) const override;			// return VISUAL reaction time

private:
	CUtlVector< CHandle< CBaseCombatCharacter > > m_potentiallyVisibleNPCVector;
	CountdownTimer m_potentiallyVisibleUpdateTimer;
	void UpdatePotentiallyVisibleNPCVector( void );

	CountdownTimer m_scanTimer;
};


#endif // TF_BOT_VISION_H
