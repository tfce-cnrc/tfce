//
// Purpose: Evenly spaced (blue noise) random pellet patterns with a fixed
//			pellet count.
//
//=============================================================================
#ifndef TF_SPREAD_PATTERN_H
#define TF_SPREAD_PATTERN_H
#ifdef _WIN32
#pragma once
#endif

#include "mathlib/vector2d.h"

enum ESpreadDomain
{
	SPREAD_DOMAIN_SQUARE = 0,	// [-1,1] x [-1,1]
	SPREAD_DOMAIN_DISK,			// x^2 + y^2 <= 1

	SPREAD_DOMAIN_COUNT
};

// Largest pattern that can be generated at once.
constexpr int TF_SPREAD_PATTERN_MAX_POINTS	= 64;

//-----------------------------------------------------------------------------
// Fills pPoints with exactly nPoints random but evenly spaced points inside
// the given domain, similar to Poisson disk sampling. Each point on its own is
// uniformly distributed over the domain, so the points of many patterns added
// together approach a uniform distribution.
//
// If bPinCenter is set, point 0 is the origin and the rest form a pattern of
// nPoints - 1 points that ignores it, so they stay uniform. flJitter adds a random offset of up to that much (in domain units) to
// each point, wrapping around so the result stays uniform and in the domain.
//
// Draws from the shared uniform random stream, so seed it with RandomSeed()
// first to get the same pattern on the client and the server. nPoints must
// be in [1, TF_SPREAD_PATTERN_MAX_POINTS].
//-----------------------------------------------------------------------------
void GenerateUniformSpreadPattern( Vector2D *pPoints, int nPoints, ESpreadDomain eDomain, bool bPinCenter, float flJitter = 0.0f );

bool IsInSpreadDomain( const Vector2D &vecPoint, ESpreadDomain eDomain );

// Moves a point outside the domain to the nearest point on its edge.
void ClampToSpreadDomain( Vector2D &vecPoint, ESpreadDomain eDomain );

#endif // TF_SPREAD_PATTERN_H
