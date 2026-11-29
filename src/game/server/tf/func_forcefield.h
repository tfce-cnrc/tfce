//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================

#ifndef FUNC_FORCEFIELD_H
#define FUNC_FORCEFIELD_H
#ifdef _WIN32
#pragma once
#endif

#include "modelentities.h"

//-----------------------------------------------------------------------------
// Purpose: Visualizes a forcefield
//-----------------------------------------------------------------------------
DECLARE_AUTO_LIST( IFuncForceFieldAutoList );

class CFuncForceField : public CFuncBrush, public IFuncForceFieldAutoList
{
	DECLARE_CLASS( CFuncForceField, CFuncBrush );
public:
	DECLARE_DATADESC();
	DECLARE_SERVERCLASS();

	void	Spawn( void ) OVERRIDE;

	int		UpdateTransmitState( void ) OVERRIDE;
	int		ShouldTransmit( const CCheckTransmitInfo *pInfo ) OVERRIDE;
	bool	ShouldCollide( int collisionGroup, int contentsMask ) const OVERRIDE;

	void	TurnOff( void ) OVERRIDE;
	void	TurnOn( void ) OVERRIDE;

private:
	void			SetActive( bool bActive );
};

bool PointsCrossForceField( const Vector& vecStart, const Vector &vecEnd, int nTeamToIgnore = TEAM_UNASSIGNED );
#endif // FUNC_FORCEFIELD_H
