//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//
//=============================================================================//

#ifndef SMOKE_FOG_OVERLAY_H
#define SMOKE_FOG_OVERLAY_H


#include "basetypes.h"
#include "mathlib/vector.h"

constexpr int SMOKEGRENADE_PARTICLERADIUS	= 80;
constexpr int SMOKEPARTICLE_OVERLAP		= 20;
constexpr int SMOKEPARTICLE_SIZE			= 80;

constexpr double ROTATION_SPEED				= 0.1;
constexpr int TRADE_DURATION_MIN			= 10;
constexpr int TRADE_DURATION_MAX			= 20;
#define SMOKEGRENADE_PARTICLERADIUS	80

constexpr int SMOKESPHERE_EXPAND_TIME		= 1;		// Take N seconds to expand to SMOKESPHERE_MAX_RADIUS.

constexpr int NUM_PARTICLES_PER_DIMENSION = 4;
#define SMOKEPARTICLE_OVERLAP		20

#define SMOKEPARTICLE_SIZE			80
constexpr int NUM_MATERIAL_HANDLES		= 1;


void InitSmokeFogOverlay();
void TermSmokeFogOverlay();
void DrawSmokeFogOverlay();


// Set these before calling DrawSmokeFogOverlay.
extern float	g_SmokeFogOverlayAlpha;
extern Vector	g_SmokeFogOverlayColor;


#endif


