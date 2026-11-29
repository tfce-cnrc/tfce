//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#ifndef C_TF_AMMO_PACK_H
#define C_TF_AMMO_PACK_H
#ifdef _WIN32
#pragma once
#endif

#include "c_baseanimating.h"
#include "engine/ivdebugoverlay.h"
#include "c_tf_player.h"
#include "engine/IEngineSound.h"
#include "soundenvelope.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

class C_TFAmmoPack : public C_BaseAnimating, public ITargetIDProvidesHint
{
	DECLARE_CLASS( C_TFAmmoPack, C_BaseAnimating );

public:

	DECLARE_CLIENTCLASS();

	C_TFAmmoPack( void );
	~C_TFAmmoPack( void );

	int		DrawModel( int flags ) override;
	void	OnDataChanged( DataUpdateType_t updateType ) override;
	virtual int		GetWorldModelIndex( void );
	void	ValidateModelIndex( void ) override;
	bool	Interpolate( float currentTime ) override;

	// ITargetIDProvidesHint
public:
	void	DisplayHintTo( C_BasePlayer *pPlayer ) override;

private:

	Vector		m_vecInitialVelocity;
	short		m_nWorldModelIndex;
};

#endif // C_TF_AMMO_PACK_H
