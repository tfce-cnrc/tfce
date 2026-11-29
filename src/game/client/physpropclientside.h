//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#ifndef PHYSPROPCLIENTSIDE_H
#define PHYSPROPCLIENTSIDE_H
#ifdef _WIN32
#pragma once
#endif

#include "c_breakableprop.h"
#include "props_shared.h"

class C_FuncPhysicsRespawnZone;

class C_PhysPropClientside : public C_BreakableProp, public IBreakableWithPropData, public IMultiplayerPhysics
{
	
public:
	DECLARE_CLASS( C_PhysPropClientside, C_BreakableProp );
	
	C_PhysPropClientside();
	virtual ~C_PhysPropClientside();

			bool			Initialize();
			void			Spawn() override;
			int				ParsePropData( void );
	bool			IsDormant( void ) override { return false; } // we could add a PVS check here
	void			ClientThink( void ) override;
	CollideType_t	GetCollideType( void ) override { return ENTITY_SHOULD_RESPOND; }
	void			StartTouch( C_BaseEntity *pOther ) override;
	virtual	void			HitSurface( C_BaseEntity *pOther );
	void			ImpactTrace( trace_t *pTrace, int iDamageType, const char *pCustomImpactName ) override;
	bool			IsClientCreated( void ) const override { return true; }
	int				GetMultiplayerPhysicsMode() override { return m_iPhysicsMode; }
	float			GetMass() override;
	bool			IsAsleep() override;
	
	bool			KeyValue( const char *szKeyName, const char *szValue ) override;

	virtual	void			OnTakeDamage( int iDamage ); // very simple version
	virtual void			Break();
	virtual	void			Clone( Vector &velocity );
	virtual void			StartFadeOut( float fTime );
	void			SetHealth(int iHealth) override { m_iHealth = iHealth; }
	int				GetHealth() const override { return m_iHealth; }
			int				GetNumBreakableChunks( void ) { return m_iNumBreakableChunks; }
	
			void			SetRespawnZone( C_FuncPhysicsRespawnZone *pZone );

// IBreakableWithPropData interface:
public:
// IBreakableWithPropData
	void			SetDmgModBullet( float flDmgMod ) override { m_flDmgModBullet = flDmgMod; }
	void			SetDmgModClub( float flDmgMod ) override { m_flDmgModClub = flDmgMod; }
	void			SetDmgModExplosive( float flDmgMod ) override { m_flDmgModExplosive = flDmgMod; }
	float			GetDmgModBullet( void ) override { return m_flDmgModBullet; }
	float			GetDmgModClub( void ) override { return m_flDmgModClub; }
	float			GetDmgModExplosive( void ) override { return m_flDmgModExplosive; }
	void			SetExplosiveRadius( float flRadius ) override { m_explodeRadius = flRadius; }
	void			SetExplosiveDamage( float flDamage ) override { m_explodeDamage = flDamage; }
	float			GetExplosiveRadius( void ) override { return m_explodeRadius; }
	float			GetExplosiveDamage( void ) override { return m_explodeDamage; }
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
	void			SetPropDataBlocksLOS( bool bBlocksLOS ) override { m_bBlockLOSSetByPropData = true; SetBlocksLOS( bBlocksLOS ); }
	void			SetPropDataIsAIWalkable( bool b ) override { m_bIsWalkableSetByPropData = true; SetAIWalkable( b ); }
	void			SetBasePropData( string_t iszBase ) override { m_iszBasePropData = iszBase; }
	string_t		GetBasePropData( void ) override { return m_iszBasePropData; }
	void			SetInteraction( propdata_interactions_t Interaction ) override { m_iInteractions |= (1 << Interaction); }
	bool			HasInteraction( propdata_interactions_t Interaction ) override { return ( m_iInteractions & (1 << Interaction) ) != 0; }
	void			SetPhysicsMode(int iMode) override;
	int				GetPhysicsMode() override { return m_iPhysicsMode; }
	void			SetMultiplayerBreakMode( mp_break_t mode ) override {}
	mp_break_t		GetMultiplayerBreakMode( void ) const override { return MULTIPLAYER_BREAK_DEFAULT; }


// static management fucntions:
	static void RecreateAll(); // recreate all clientside props in map
	static void DestroyAll();  // clear all clientside created phys props
	static C_PhysPropClientside *CreateNew(bool bForce = false);

protected:
	
	static void ParseAllEntities(const char *pMapData);
	static const char *ParseEntity( const char *pEntData );
	static void InitializePropRespawnZones(void);
		
public:
	
	int		m_iPhysicsMode;		// should always be PHYSICS_MULTIPLAYER_CLIENTSIDE
	float	m_flTouchDelta;		// Amount of time that must pass before another touch function can be called
	float 	m_fDeathTime;		// Point at which this object self destructs.  
								// The default of -1 indicates the object shouldn't destruct.

// properties from serverclass CPhysicsProp
	float		m_impactEnergyScale;
	int			m_spawnflags;
	float		m_inertiaScale;

protected:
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
	float			m_explodeDamage;
	float			m_explodeRadius;
	bool			m_bBlockLOSSetByPropData;
	bool			m_bIsWalkableSetByPropData;

	// Count of how many pieces we'll break into, custom or generic
	int				m_iNumBreakableChunks;

	C_FuncPhysicsRespawnZone	*m_pRespawnZone;
};

//-----------------------------------------------------------------------------
// Purpose: A clientside zone that respawns physics props in it when the player leaves the PVS
//-----------------------------------------------------------------------------
class C_FuncPhysicsRespawnZone : public C_BaseEntity
{
	DECLARE_CLASS( C_FuncPhysicsRespawnZone, C_BaseEntity );
public:

	C_FuncPhysicsRespawnZone( void );
	~C_FuncPhysicsRespawnZone( void );

	bool KeyValue( const char *szKeyName, const char *szValue ) override;
	bool Initialize( void );
	void InitializePropsWithin( void );
	void PropDestroyed( C_PhysPropClientside *pProp );
	bool CanMovePropAt( Vector vecOrigin, const Vector &vecMins, const Vector &vecMaxs );
	void RespawnProps( void );
	void ClientThink( void ) override;

private:
	struct clientsideproprespawn_t
	{
		string_t				iszModelName;
		Vector					vecOrigin;
		QAngle					vecAngles;
		int						iSkin;
		int						iHealth;
		int						iSpawnFlags;
		ClientEntityHandle_t	hClientEntity;
	};
	CUtlVector<clientsideproprespawn_t> m_PropList;
};

#endif // PHYSPROPCLIENTSIDE_H
