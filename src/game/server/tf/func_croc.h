//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: Place where crocs live.
//
// $NoKeywords: $
//=============================================================================//

#ifndef TF_FUNC_CROC_H
#define TF_FUNC_CROC_H

#ifdef _WIN32
#pragma once
#endif

#include "tf_player.h"
#include "ndebugoverlay.h"
#include "triggers.h"

class CEntityCroc : public CBaseAnimating
{
	DECLARE_CLASS( CEntityCroc, CBaseAnimating );
public:

	CEntityCroc();
	void InitCroc( CBaseEntity *pOther, const char *pszModel );
	void Think( void ) OVERRIDE;

private:
	void CrocAttack( void );
	CHandle< CTFPlayer > m_hTarget;
};

class CFuncCroc : public CBaseTrigger
{
	DECLARE_CLASS( CFuncCroc, CBaseTrigger );
public:
	CFuncCroc();

	DECLARE_DATADESC();

	void Spawn( void ) OVERRIDE;
	void Precache( void ) OVERRIDE;
	int UpdateTransmitState( void ) OVERRIDE;
	int ShouldTransmit( const CCheckTransmitInfo *pInfo ) OVERRIDE;
	bool ShouldCollide( int collisionGroup, int contentsMask ) const OVERRIDE;

	void StartTouch( CBaseEntity *pOther ) OVERRIDE;

	void FireOutputs( CTFPlayer *pTFPlayer );

	const char *GetCrocModel( void );

private:

	string_t m_iszModel;

	COutputEvent m_OnEat;
	COutputEvent m_OnEatRed;
	COutputEvent m_OnEatBlue;
};

#endif // TF_FUNC_CROC_H
