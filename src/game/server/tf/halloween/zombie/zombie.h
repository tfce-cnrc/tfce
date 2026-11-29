//========= Copyright Valve Corporation, All rights reserved. ============//
//
//
//
//=============================================================================
#ifndef ZOMBIE_H
#define ZOMBIE_H

#include "NextBot.h"
#include "NextBotBehavior.h"
#include "NextBotGroundLocomotion.h"
#include "../headless_hatman_body.h"
#include "Path/NextBotPathFollow.h"

class CZombie;


//----------------------------------------------------------------------------
class CZombieLocomotion : public NextBotGroundLocomotion
{
public:
	CZombieLocomotion( INextBot *bot ) : NextBotGroundLocomotion( bot ) { }
	virtual ~CZombieLocomotion() { }

	float GetRunSpeed( void ) const override;			// get maximum running speed
	float GetStepHeight( void ) const override;				// if delta Z is greater than this, we have to jump to get up
	float GetMaxJumpHeight( void ) const override;			// return maximum height of a jump

	bool ShouldCollideWith( const CBaseEntity *object ) const override;

private:
	float GetMaxYawRate( void ) const override;				// return max rate of yaw rotation
};


//----------------------------------------------------------------------------
class CZombieIntention : public IIntention
{
public:
	CZombieIntention( CZombie *me );
	virtual ~CZombieIntention();

	void Reset( void ) override;
	void Update( void ) override;

	QueryResultType			IsPositionAllowed( const INextBot *me, const Vector &pos ) const override;	// is the a place we can be?

	INextBotEventResponder *FirstContainedResponder( void ) const override  { return m_behavior; }
	INextBotEventResponder *NextContainedResponder( INextBotEventResponder *current ) const override { return nullptr; }

private:
	Behavior< CZombie > *m_behavior;
};


//----------------------------------------------------------------------------
DECLARE_AUTO_LIST( IZombieAutoList );

class CZombie : public NextBotCombatCharacter, public IZombieAutoList
{
public:
	DECLARE_CLASS( CZombie, NextBotCombatCharacter );
	DECLARE_SERVERCLASS();
	DECLARE_DATADESC();

	CZombie();
	virtual ~CZombie();

	static void PrecacheZombie();
	void Precache() override;
	void Spawn( void ) override;
	int OnTakeDamage_Alive( const CTakeDamageInfo &info ) override;
	void Event_Killed( const CTakeDamageInfo &info ) override;
	void UpdateOnRemove() override;

	// INextBot
	CZombieIntention	*GetIntentionInterface( void ) const override	{ return m_intention; }
	CZombieLocomotion	*GetLocomotionInterface( void ) const override	{ return m_locomotor; }
	CHeadlessHatmanBody	*GetBodyInterface( void ) const override			{ return m_body; }

	CBaseAnimating *m_zombieParts;

	void StartLifeTimer( float flLifeTime ) { m_lifeTimer.Start( flLifeTime ); }
	bool ShouldSuicide() const;
	void ForceSuicide() { m_bForceSuicide = true; }

	enum SkeletonType_t
	{
		SKELETON_NORMAL = 0,
		SKELETON_KING,
		SKELETON_MINI
	};
	SkeletonType_t GetSkeletonType() const { return m_nType; }
	void SetSkeletonType( SkeletonType_t nType );
	void AddHat( const char *pszModel );

	static CZombie* SpawnAtPos( const Vector& vSpawnPos, float flLifeTime = 0.f, int nTeam = TF_TEAM_HALLOWEEN, CBaseEntity *pOwner = nullptr, SkeletonType_t nSkeletonType = SKELETON_NORMAL );

	float GetAttackRange() const { return m_flAttackRange; }
	float GetAttackDamage() const { return m_flAttackDamage; }

	void FireDeathOutput( CBaseEntity *pCulprit );
private:
	CZombieIntention *m_intention;
	CZombieLocomotion *m_locomotor;
	CHeadlessHatmanBody *m_body;

	SkeletonType_t m_nType;
	CNetworkVar( float, m_flHeadScale );

	CHandle< CBaseAnimating > m_hHat;

	struct RecentDamager_t
	{
		EHANDLE m_hEnt;
		float m_flDamageTime;
	};

	CUtlVector< RecentDamager_t > m_vecRecentDamagers;

	float m_flAttackRange;
	float m_flAttackDamage;

	bool m_bSpy;
	bool m_bForceSuicide;
	CountdownTimer m_lifeTimer;

	bool m_bDeathOutputFired;
	COutputEvent m_OnDeath;
};



//--------------------------------------------------------------------------------------------------------------
class CZombiePathCost : public IPathCost
{
public:
	CZombiePathCost( CZombie *me )
	{
		m_me = me;
	}

	// return the cost (weighted distance between) of moving from "fromArea" to "area", or -1 if the move is not allowed
	float operator()( CNavArea *area, CNavArea *fromArea, const CNavLadder *ladder, const CFuncElevator *elevator, float length ) const override
	{
		if ( fromArea == nullptr )
		{
			// first area in path, no cost
			return 0.0f;
		}
		else
		{
			if ( !m_me->GetLocomotionInterface()->IsAreaTraversable( area ) )
			{
				// our locomotor says we can't move here
				return -1.0f;
			}

			// compute distance traveled along path so far
			float dist;

			if ( ladder )
			{
				dist = ladder->m_length;
			}
			else if ( length > 0.0 )
			{
				// optimization to avoid recomputing length
				dist = length;
			}
			else
			{
				dist = ( area->GetCenter() - fromArea->GetCenter() ).Length();
			}

			// check height change
			float deltaZ = fromArea->ComputeAdjacentConnectionHeightChange( area );
			if ( deltaZ >= m_me->GetLocomotionInterface()->GetStepHeight() )
			{
				if ( deltaZ >= m_me->GetLocomotionInterface()->GetMaxJumpHeight() )
				{
					// too high to reach
					return -1.0f;
				}

				// jumping is slower than flat ground
				const float jumpPenalty = 5.0f;
				dist += jumpPenalty * dist;
			}
			else if ( deltaZ < -m_me->GetLocomotionInterface()->GetDeathDropHeight() )
			{
				// too far to drop
				return -1.0f;
			}

			// this term causes the same bot to choose different routes over time,
			// but keep the same route for a period in case of repaths
			int timeMod = (int)( gpGlobals->curtime / 10.0f ) + 1;
			float preference = 1.0f + 50.0f * ( 1.0f + FastCos( (float)( m_me->GetEntity()->entindex() * area->GetID() * timeMod ) ) );
			float cost = dist * preference;

			return cost + fromArea->GetCostSoFar();
		}
	}

	CZombie *m_me;
};


#endif // ZOMBIE_H
