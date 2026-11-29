//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Defines a class for objects that break after taking a certain amount
//			of damage.
//
// $NoKeywords: $
//=============================================================================//

#ifndef FUNC_BREAK_H
#define FUNC_BREAK_H
#pragma once

#include "entityoutput.h"
#include "props.h"

typedef enum { expRandom = 0, expDirected, expUsePrecise} Explosions;
typedef enum { matGlass = 0, matWood, matMetal, matFlesh, matCinderBlock, matCeilingTile, matComputer, matUnbreakableGlass, matRocks, matWeb, matNone, matLastMaterial } Materials;


constexpr int NUM_SHARDS = 6; // this many shards spawned when breakable objects break;

// Spawnflags for func breakable
constexpr auto SF_BREAK_TRIGGER_ONLY				= 0x0001;	// may only be broken by trigger
constexpr auto SF_BREAK_TOUCH						= 0x0002;	// can be 'crashed through' by running player (plate glass)
constexpr auto SF_BREAK_PRESSURE					= 0x0004;	// can be broken by a player standing on it
constexpr auto SF_BREAK_PHYSICS_BREAK_IMMEDIATELY	= 0x0200;	// the first physics collision this breakable has will immediately break it
constexpr auto SF_BREAK_DONT_TAKE_PHYSICS_DAMAGE	= 0x0400;	// this breakable doesn't take damage from physics collisions
constexpr auto SF_BREAK_NO_BULLET_PENETRATION		= 0x0800;  // don't allow bullets to penetrate

// Spawnflags for func_pushable (it's also func_breakable, so don't collide with those flags)
constexpr auto SF_PUSH_BREAKABLE					= 0x0080;
constexpr auto SF_PUSH_NO_USE						= 0x0100;	// player cannot +use pickup this ent

DECLARE_AUTO_LIST( IBreakablePropAutoList );

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CBreakable : public CBaseEntity, public IBreakableWithPropData, public CDefaultPlayerPickupVPhysics, public IBreakablePropAutoList
{
public:
	DECLARE_CLASS( CBreakable, CBaseEntity );

	// basic functions
	void Spawn( void ) override;
	void ParsePropData( void );
	bool CreateVPhysics( void ) override;
	void Precache( void ) override;
	bool KeyValue( const char *szKeyName, const char *szValue ) override;
	void VPhysicsCollision( int index, gamevcollisionevent_t *pEvent ) override;

	void BreakTouch( CBaseEntity *pOther );
	void DamageSound( void );
	void Break( CBaseEntity *pBreaker );

	// Input handlers
	void InputAddHealth( inputdata_t &inputdata );
	void InputBreak( inputdata_t &inputdata );
	void InputRemoveHealth( inputdata_t &inputdata );
	void InputSetHealth( inputdata_t &inputdata );
	void InputSetMass( inputdata_t &inputdata );


	// breakables use an overridden takedamage
	int OnTakeDamage( const CTakeDamageInfo &info ) override;

	// To spark when hit
	void TraceAttack( const CTakeDamageInfo &info, const Vector &vecDir, trace_t *ptr, CDmgAccumulator *pAccumulator ) override;

	bool IsBreakable( void );
	bool SparkWhenHit( void );

	char const		*DamageDecal( int bitsDamageType, int gameMaterial ) override;

	virtual void	Die( void );
	void			ResetOnGroundFlags(void);

	inline bool		Explodable( void ) { return GetExplosiveRadius() > 0; }

	Materials		GetMaterialType( void ) { return m_Material; }
	static void MaterialSoundRandom( int entindex, Materials soundMaterial, float volume );
	static const char *MaterialSound( Materials precacheMaterial );

	static const char *pSpawnObjects[];

	int DrawDebugTextOverlays(void) override;

	DECLARE_DATADESC();

public:
// IBreakableWithPropData
	void			SetDmgModBullet( float flDmgMod ) override { m_flDmgModBullet = flDmgMod; }
	void			SetDmgModClub( float flDmgMod ) override { m_flDmgModClub = flDmgMod; }
	void			SetDmgModExplosive( float flDmgMod ) override { m_flDmgModExplosive = flDmgMod; }
	float			GetDmgModBullet( void ) override { return m_flDmgModBullet; }
	float			GetDmgModClub( void ) override { return m_flDmgModClub; }
	float			GetDmgModExplosive( void ) override { return m_flDmgModExplosive; }
	void			SetExplosiveRadius( float flRadius ) override { m_explodeRadius = flRadius; }
	void			SetExplosiveDamage( float flDamage ) override { m_ExplosionMagnitude = flDamage; }
	float			GetExplosiveRadius( void ) override { return m_explodeRadius; }
	float			GetExplosiveDamage( void ) override { return m_ExplosionMagnitude; }
	void			SetPhysicsDamageTable( string_t iszTableName ) override { m_iszPhysicsDamageTableName = iszTableName; }
	string_t		GetPhysicsDamageTable( void ) override { return m_iszPhysicsDamageTableName; }
	void			SetBreakableModel( string_t iszModel ) override { m_iszBreakableModel = iszModel; }
	string_t 		GetBreakableModel( void ) override { return m_iszBreakableModel; }
	void			SetBreakableSkin( int iSkin ) override { m_iBreakableSkin = iSkin; }
	int				GetBreakableSkin( void ) override { return m_iBreakableSkin; }
	void			SetBreakableCount( int iCount ) override { m_iBreakableCount = iCount; }
	int				GetBreakableCount( void ) override { return m_iBreakableCount; }
	void			SetMaxBreakableSize( int iSize ) override { m_iMaxBreakableSize = iSize; }
	int				GetMaxBreakableSize( void ) override { return m_iMaxBreakableSize; }
	void			SetPropDataBlocksLOS( bool bBlocksLOS ) override { SetBlocksLOS( bBlocksLOS ); }
	void			SetPropDataIsAIWalkable( bool bBlocksLOS ) override { SetAIWalkable( bBlocksLOS ); }
	void			SetBasePropData( string_t iszBase ) override { m_iszBasePropData = iszBase; }
	string_t		GetBasePropData( void ) override { return m_iszBasePropData; }
	void			SetInteraction( propdata_interactions_t Interaction ) override { m_iInteractions |= (1 << Interaction); }
	bool			HasInteraction( propdata_interactions_t Interaction ) override { return ( m_iInteractions & (1 << Interaction) ) != 0; }
	void			SetPhysicsMode(int iMode) override{}
	int				GetPhysicsMode() override { return PHYSICS_MULTIPLAYER_SOLID; }
	void			SetMultiplayerBreakMode( mp_break_t mode ) override {}
	mp_break_t		GetMultiplayerBreakMode( void ) const override { return MULTIPLAYER_BREAK_DEFAULT; }

protected:
	float		m_angle;
	Materials	m_Material;
	EHANDLE m_hBreaker;			// The entity that broke us. Held as a data member because sometimes breaking is delayed.

private:

	Explosions	m_Explosion;
	QAngle		m_GibDir;
	string_t 	m_iszGibModel;
	string_t 	m_iszSpawnObject;
	int			m_ExplosionMagnitude;
	float		m_flPressureDelay;		// Delay before breaking when destoyed by pressure
	int			m_iMinHealthDmg;		// minimum damage attacker must have to cause damage
	bool		m_bTookPhysicsDamage;

	string_t	m_iszPropData;
	string_t	m_iszModelName;

protected:

	bool		UpdateHealth( int iNewHealth, CBaseEntity *pActivator );

	float		m_impactEnergyScale;

	COutputEvent m_OnBreak;
	COutputFloat m_OnHealthChanged;

	// Prop data storage
	float			m_flDmgModBullet;
	float			m_flDmgModClub;
	float			m_flDmgModExplosive;
	string_t		m_iszPhysicsDamageTableName;
	string_t		m_iszBreakableModel;
	int				m_iBreakableSkin;
	int				m_iBreakableCount;
	int				m_iMaxBreakableSize;
	string_t		m_iszBasePropData;	
	int				m_iInteractions;
	PerformanceMode_t m_PerformanceMode;
	int				m_nTeamNumber;

	float			m_explodeRadius;

public:
	// IPlayerPickupVPhysics
	void OnPhysGunPickup( CBasePlayer *pPhysGunUser, PhysGunPickup_t reason ) override;
	void OnPhysGunDrop( CBasePlayer *pPhysGunUser, PhysGunDrop_t Reason ) override;
	CBasePlayer *HasPhysicsAttacker( float dt ) override;
private:
	CHandle<CBasePlayer>	m_hPhysicsAttacker;
	float					m_flLastPhysicsInfluenceTime;
};

#endif	// FUNC_BREAK_H
