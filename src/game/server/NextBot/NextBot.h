// NextBotCombatCharacter.h
// Next generation bot system
// Author: Michael Booth, April 2005
//========= Copyright Valve Corporation, All rights reserved. ============//

#ifndef _NEXT_BOT_H_
#define _NEXT_BOT_H_

#include "NextBotInterface.h"
#include "NextBotManager.h"

class NextBotCombatCharacter;
struct animevent_t;

extern ConVar NextBotStop;


//----------------------------------------------------------------------------------------------------------------
//----------------------------------------------------------------------------------------------------------------
/**
 * A Next Bot derived from CBaseCombatCharacter
 */
class NextBotCombatCharacter : public CBaseCombatCharacter, public INextBot
{
public:
	DECLARE_CLASS( NextBotCombatCharacter, CBaseCombatCharacter );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();
	DECLARE_ENT_SCRIPTDESC();
	
	NextBotCombatCharacter( void );
	virtual ~NextBotCombatCharacter() { }

	void Spawn( void ) override;

	Vector EyePosition( void ) override;

	INextBot *MyNextBotPointer( void ) override { return this; }
    bool IsNextBot(void) const override { return true; }

	// Event hooks into NextBot system ---------------------------------------
	int OnTakeDamage_Alive( const CTakeDamageInfo &info ) override;
	int OnTakeDamage_Dying( const CTakeDamageInfo &info ) override;
	void Event_Killed( const CTakeDamageInfo &info ) override;
	void HandleAnimEvent( animevent_t *event ) override;
	void OnNavAreaChanged( CNavArea *enteredArea, CNavArea *leftArea ) override;	// invoked (by UpdateLastKnownArea) when we enter a new nav area (or it is reset to NULL)
	void Touch( CBaseEntity *other ) override;
	void SetModel( const char *szModelName ) override;
	void Ignite( float flFlameLifetime, bool bNPCOnly = true, float flSize = 0.0f, bool bCalledByLevelDesigner = false ) override;
	virtual void Ignite( float flFlameLifetime, CBaseEntity *pAttacker );
	//------------------------------------------------------------------------

	virtual bool IsUseableEntity( CBaseEntity *entity, unsigned int requiredCaps = 0 );
	void UseEntity( CBaseEntity *entity, USE_TYPE useType = USE_TOGGLE );

	// Implement this if you use MOVETYPE_CUSTOM
	void PerformCustomPhysics( Vector *pNewPosition, Vector *pNewVelocity, QAngle *pNewAngles, QAngle *pNewAngVelocity ) override;

	bool BecomeRagdoll( const CTakeDamageInfo &info, const Vector &forceVector ) override;
	
	// hook to INextBot update
	void DoThink( void );

	// expose to public
	int	GetLastHitGroup( void ) const;								// where on our body were we injured last

	bool IsAreaTraversable( const CNavArea *area ) const override;							// return true if we can use the given area 

	virtual CBaseCombatCharacter *GetLastAttacker( void ) const;	// return the character who last attacked me

	// begin INextBot public interface ----------------------------------------------------------------
	NextBotCombatCharacter *GetEntity( void ) const override			{ return const_cast< NextBotCombatCharacter * >( this ); }
	NextBotCombatCharacter *GetNextBotCombatCharacter( void ) const override	{ return const_cast< NextBotCombatCharacter * >( this ); }

private:
	EHANDLE m_lastAttacker;
	
	bool m_didModelChange;
};


inline CBaseCombatCharacter *NextBotCombatCharacter::GetLastAttacker( void ) const
{
	return ( m_lastAttacker.Get() == nullptr ) ? nullptr : m_lastAttacker->MyCombatCharacterPointer();
}

inline int NextBotCombatCharacter::GetLastHitGroup( void ) const
{
	return LastHitGroup();
}

//-----------------------------------------------------------------------------------------------------
class NextBotDestroyer
{
public:
	NextBotDestroyer( int team );
	bool operator() ( INextBot *bot );
	int m_team;			// the team to delete bots from, or TEAM_ANY for any team
};

#endif // _NEXT_BOT_H_
