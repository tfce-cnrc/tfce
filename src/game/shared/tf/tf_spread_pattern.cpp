//
// Purpose: Evenly spaced (blue noise) random pellet patterns with a fixed
//			pellet count.
//
// Poisson disk sampling gives nicely spaced points but cannot fix how many it
// produces. Instead, each pattern is built on the unit torus (the unit square
// with opposite edges joined):
//
//	1. Place the points one by one with Mitchell's best-candidate algorithm:
//	   draw a few random candidates and keep the one furthest from the points
//	   placed so far.
//	2. Run a couple of sampled Lloyd relaxation steps: each point moves to the
//	   centroid of the area closest to it. Only a few steps are run, so the
//	   pattern evens out without settling into a regular grid.
//	3. Shift the whole pattern by a uniformly random offset, wrapping around.
//	4. Map the torus onto the spread domain with an area-preserving map.
//
// Because the torus has no edges, nothing pushes points away from the rim or
// towards preferred spots. The random shift in step 3 makes every point,
// taken on its own, exactly uniformly distributed, and step 4 preserves that.
// So while each shot is evenly spaced, the pellets of many shots added
// together converge to a uniform distribution over the domain.
//
//=============================================================================
#include "cbase.h"
#include "tf_spread_pattern.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Candidates drawn per point by the best-candidate pass.
static const int	k_nSpreadCandidates		= 8;

// Lloyd relaxation steps. More steps give more even (but more grid-like) spacing.
static const int	k_nSpreadLloydSteps		= 2;

// Density samples per torus axis used for the relaxation centroids.
static const int	k_nSpreadGridRes		= 32;

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool IsInSpreadDomain( const Vector2D &vecPoint, ESpreadDomain eDomain )
{
	if ( eDomain == ESpreadDomain::Disk )
		return vecPoint.LengthSqr() <= 1.0f;

	return fabsf( vecPoint.x ) <= 1.0f && fabsf( vecPoint.y ) <= 1.0f;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void ClampToSpreadDomain( Vector2D &vecPoint, ESpreadDomain eDomain )
{
	if ( eDomain == ESpreadDomain::Disk )
	{
		float flLengthSqr = vecPoint.LengthSqr();
		if ( flLengthSqr > 1.0f )
		{
			vecPoint *= 1.0f / sqrtf( flLengthSqr );
		}
	}
	else
	{
		vecPoint.x = clamp( vecPoint.x, -1.0f, 1.0f );
		vecPoint.y = clamp( vecPoint.y, -1.0f, 1.0f );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Wrap a torus coordinate into [0,1).
//-----------------------------------------------------------------------------
static inline float WrapTorus( float flValue )
{
	flValue -= floorf( flValue );

	// floorf can leave exactly 1.0 for tiny negative inputs.
	return flValue < 1.0f ? flValue : 0.0f;
}

//-----------------------------------------------------------------------------
// Purpose: Shortest signed offset from flFrom to flTo on the torus, in [-0.5,0.5].
//-----------------------------------------------------------------------------
static inline float TorusDelta( float flFrom, float flTo )
{
	float flDelta = flTo - flFrom;
	return flDelta - floorf( flDelta + 0.5f );
}

// Both points must already be wrapped into [0,1).
static inline float TorusDistSqr( const Vector2D &vecA, const Vector2D &vecB )
{
	float flDX = fabsf( vecA.x - vecB.x );
	float flDY = fabsf( vecA.y - vecB.y );
	flDX = MIN( flDX, 1.0f - flDX );
	flDY = MIN( flDY, 1.0f - flDY );
	return flDX * flDX + flDY * flDY;
}

//-----------------------------------------------------------------------------
// Purpose: Mitchell's best-candidate placement on the torus.
//-----------------------------------------------------------------------------
static void PlaceBestCandidates( Vector2D *pPoints, int nPoints )
{
	for ( int i = 0; i < nPoints; ++i )
	{
		// The first point has nothing to be spaced from.
		int nCandidates = i ? k_nSpreadCandidates : 1;

		float flBestDistSqr = -1.0f;
		for ( int iCandidate = 0; iCandidate < nCandidates; ++iCandidate )
		{
			Vector2D vecCandidate( RandomFloat( 0.0f, 1.0f ), RandomFloat( 0.0f, 1.0f ) );

			float flDistSqr = FLT_MAX;
			for ( int j = 0; j < i; ++j )
			{
				flDistSqr = MIN( flDistSqr, TorusDistSqr( vecCandidate, pPoints[j] ) );
			}

			if ( flDistSqr > flBestDistSqr )
			{
				flBestDistSqr = flDistSqr;
				pPoints[i] = vecCandidate;
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Sampled Lloyd relaxation on the torus.
//-----------------------------------------------------------------------------
static void RelaxSpreadPoints( Vector2D *pPoints, int nPoints )
{
	// Offsets from each point to the samples it owns, so centroids work across the wrap.
	Vector2D vecOffsetSum[TF_SPREAD_PATTERN_MAX_POINTS];
	int nCount[TF_SPREAD_PATTERN_MAX_POINTS];

	const float flCell = 1.0f / k_nSpreadGridRes;

	for ( int iStep = 0; iStep < k_nSpreadLloydSteps; ++iStep )
	{
		for ( int i = 0; i < nPoints; ++i )
		{
			vecOffsetSum[i].Init( 0.0f, 0.0f );
			nCount[i] = 0;
		}

		// Assign each density sample to its nearest point.
		for ( int iY = 0; iY < k_nSpreadGridRes; ++iY )
		{
			for ( int iX = 0; iX < k_nSpreadGridRes; ++iX )
			{
				Vector2D vecSample( ( iX + 0.5f ) * flCell, ( iY + 0.5f ) * flCell );

				int iBest = 0;
				float flBestDistSqr = FLT_MAX;
				for ( int i = 0; i < nPoints; ++i )
				{
					float flDistSqr = TorusDistSqr( vecSample, pPoints[i] );
					if ( flDistSqr < flBestDistSqr )
					{
						flBestDistSqr = flDistSqr;
						iBest = i;
					}
				}

				vecOffsetSum[iBest].x += TorusDelta( pPoints[iBest].x, vecSample.x );
				vecOffsetSum[iBest].y += TorusDelta( pPoints[iBest].y, vecSample.y );
				++nCount[iBest];
			}
		}

		// Move each point to the centroid of its cell.
		for ( int i = 0; i < nPoints; ++i )
		{
			if ( nCount[i] )
			{
				pPoints[i].x = WrapTorus( pPoints[i].x + vecOffsetSum[i].x / nCount[i] );
				pPoints[i].y = WrapTorus( pPoints[i].y + vecOffsetSum[i].y / nCount[i] );
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Area-preserving map from the unit torus/square to the domain.
//			The torus centre (0.5, 0.5) maps to the domain origin.
//-----------------------------------------------------------------------------
static Vector2D MapTorusToSpreadDomain( const Vector2D &vecTorus, ESpreadDomain eDomain )
{
	float flA = vecTorus.x * 2.0f - 1.0f;
	float flB = vecTorus.y * 2.0f - 1.0f;

	if ( eDomain != ESpreadDomain::Disk )
		return Vector2D( flA, flB );

	// Shirley-Chiu concentric map: square rings map to circles of the same area fraction.
	if ( flA == 0.0f && flB == 0.0f )
		return Vector2D( 0.0f, 0.0f );

	float flRadius, flAngle;
	if ( fabsf( flA ) > fabsf( flB ) )
	{
		flRadius = flA;
		flAngle = ( M_PI_F / 4.0f ) * ( flB / flA );
	}
	else
	{
		flRadius = flB;
		flAngle = ( M_PI_F / 2.0f ) - ( M_PI_F / 4.0f ) * ( flA / flB );
	}

	return Vector2D( flRadius * cosf( flAngle ), flRadius * sinf( flAngle ) );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void GenerateUniformSpreadPattern( Vector2D *pPoints, int nPoints, ESpreadDomain eDomain, bool bPinCenter, float flJitter /*= 0.0f*/ )
{
	Assert( nPoints >= 1 && nPoints <= TF_SPREAD_PATTERN_MAX_POINTS );
	nPoints = clamp( nPoints, 1, TF_SPREAD_PATTERN_MAX_POINTS );

	// The pinned point is not part of the pattern: the others are generated
	// exactly as if it did not exist, so they stay uniformly distributed and
	// do not leave a gap around the centre.
	if ( bPinCenter )
	{
		pPoints[0].Init( 0.0f, 0.0f );
		++pPoints;
		--nPoints;
	}

	if ( nPoints <= 0 )
		return;

	PlaceBestCandidates( pPoints, nPoints );
	RelaxSpreadPoints( pPoints, nPoints );

	// Random shift so no position is favoured across shots.
	Vector2D vecShift( RandomFloat( 0.0f, 1.0f ), RandomFloat( 0.0f, 1.0f ) );

	// Jitter is given in domain units, which span 2 torus units.
	float flTorusJitter = flJitter * 0.5f;

	for ( int i = 0; i < nPoints; ++i )
	{
		Vector2D vecTorus( pPoints[i].x + vecShift.x, pPoints[i].y + vecShift.y );

		// Jittering on the torus wraps around instead of clamping, so it does not
		// pile pellets up on the domain edge.
		if ( flTorusJitter > 0.0f )
		{
			vecTorus.x += RandomFloat( -flTorusJitter, flTorusJitter );
			vecTorus.y += RandomFloat( -flTorusJitter, flTorusJitter );
		}

		vecTorus.x = WrapTorus( vecTorus.x );
		vecTorus.y = WrapTorus( vecTorus.y );

		pPoints[i] = MapTorusToSpreadDomain( vecTorus, eDomain );
	}
}

#ifdef GAME_DLL
//-----------------------------------------------------------------------------
// Purpose: Debug dump of a pattern and its minimum pairwise distance.
//-----------------------------------------------------------------------------
CON_COMMAND_F( tf_spread_pattern_dump, "Print a uniformly discrete random pellet pattern. Args: <points> [shape: 0 = square, 1 = disk] [seed] [pin center: 0/1]", FCVAR_CHEAT )
{
	if ( args.ArgC() < 2 )
	{
		Msg( "Usage: tf_spread_pattern_dump <points> [shape] [seed] [pin center]\n" );
		return;
	}

	int nPoints = clamp( atoi( args[1] ), 1, TF_SPREAD_PATTERN_MAX_POINTS );
	ESpreadDomain eDomain = ( args.ArgC() > 2 && atoi( args[2] ) ) ? ESpreadDomain::Disk : ESpreadDomain::Square;
	int iSeed = args.ArgC() > 3 ? atoi( args[3] ) : 0;
	bool bPinCenter = args.ArgC() > 4 && atoi( args[4] ) != 0;

	Vector2D vecPoints[TF_SPREAD_PATTERN_MAX_POINTS];
	RandomSeed( iSeed );
	GenerateUniformSpreadPattern( vecPoints, nPoints, eDomain, bPinCenter );

	float flMinDistSqr = FLT_MAX;
	for ( int i = 0; i < nPoints; ++i )
	{
		Msg( "%2d: % .4f % .4f\n", i, vecPoints[i].x, vecPoints[i].y );
		for ( int j = i + 1; j < nPoints; ++j )
		{
			flMinDistSqr = MIN( flMinDistSqr, ( vecPoints[i] - vecPoints[j] ).LengthSqr() );
		}
	}

	// Hexagonal packing distance for nPoints points over the domain area.
	float flArea = eDomain == ESpreadDomain::Disk ? M_PI_F : 4.0f;
	float flHexDist = sqrtf( 2.0f * flArea / ( sqrtf( 3.0f ) * nPoints ) );
	Msg( "Min distance: %.4f (hexagonal packing reference: %.4f)\n", nPoints > 1 ? sqrtf( flMinDistSqr ) : 0.0f, flHexDist );
}
#endif // GAME_DLL
