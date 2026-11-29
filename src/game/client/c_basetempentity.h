//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef C_BASETEMPENTITY_H
#define C_BASETEMPENTITY_H
#ifdef _WIN32
#pragma once
#endif


#include "client_class.h"
#include "iclientnetworkable.h"
#include "c_recipientfilter.h"


//-----------------------------------------------------------------------------
// Purpose: Base class for TEs.  All TEs should derive from this and at
//  least implement OnDataChanged to be notified when the TE has been received
//  from the server
//-----------------------------------------------------------------------------
class C_BaseTempEntity : public IClientUnknown, public IClientNetworkable

{
public:
	DECLARE_CLASS_NOBASE( C_BaseTempEntity );
	DECLARE_CLIENTCLASS();
	
									C_BaseTempEntity( void );
	virtual							~C_BaseTempEntity( void );


// IClientUnknown implementation.
public:

	void SetRefEHandle( const CBaseHandle &handle ) override	{ Assert( false ); }
	const CBaseHandle& GetRefEHandle() const override		{ return *((CBaseHandle*)nullptr); }

	IClientUnknown*		GetIClientUnknown() override		{ return this; }
	ICollideable*		GetCollideable() override		{ return nullptr; }
	IClientNetworkable*	GetClientNetworkable() override	{ return this; }
	IClientRenderable*	GetClientRenderable() override	{ return nullptr; }
	IClientEntity*		GetIClientEntity() override		{ return nullptr; }
	C_BaseEntity*		GetBaseEntity() override			{ return nullptr; }
	IClientThinkable*	GetClientThinkable() override	{ return nullptr; }


// IClientNetworkable overrides.
public:

	void					Release() override;	
	void					NotifyShouldTransmit( ShouldTransmitState_t state ) override;
	void					PreDataUpdate( DataUpdateType_t updateType ) override;
	void					PostDataUpdate( DataUpdateType_t updateType ) override;
	void					OnDataUnchangedInPVS( void ) override { }
	void					OnPreDataChanged( DataUpdateType_t updateType ) override;
	void					OnDataChanged( DataUpdateType_t updateType ) override;
	virtual void					SetDormant( bool bDormant );
	bool					IsDormant( void ) override;
	int						entindex( void ) const override;
	void					ReceiveMessage( int classID, bf_read &msg ) override;
	void*					GetDataTableBasePtr() override;
	void					SetDestroyedOnRecreateEntities( void ) override;

public:

	// Dummy for CNetworkVars.
	void NetworkStateChanged() {}
	void NetworkStateChanged( void *pVar ) {}

	virtual bool					Init(int entnum, int iSerialNum);

	virtual void					Precache( void );

	// For dynamic entities, return true to allow destruction
	virtual bool					ShouldDestroy( void ) { return false; };

	C_BaseTempEntity				*GetNext( void );

	// Get list of tempentities
	static C_BaseTempEntity			*GetList( void );

	C_BaseTempEntity				*GetNextDynamic( void );

	// Determine the color modulation amount
	void	GetColorModulation( float* color )
	{
		assert(color);
		color[0] = color[1] = color[2] = 1.0f;
	}

	// Should this object be able to have shadows cast onto it?
	virtual bool	ShouldReceiveProjectedTextures( int flags ) { return false; }

// Static members
public:
	// List of dynamically allocated temp entis
	static C_BaseTempEntity			*GetDynamicList();

	// Called at startup to allow temp entities to precache any models/sounds that they need
	static void						PrecacheTempEnts( void );

	static void						ClearDynamicTempEnts( void );

	static void						CheckDynamicTempEnts( void );

private:

	// Next in chain
	C_BaseTempEntity		*m_pNext;
	C_BaseTempEntity		*m_pNextDynamic;

	// TEs add themselves to this list for the executable.
	static C_BaseTempEntity	*s_pTempEntities;
	static C_BaseTempEntity *s_pDynamicEntities;
};


#endif // C_BASETEMPENTITY_H
