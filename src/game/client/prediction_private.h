//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $Workfile:     $
// $Date:         $
//
//-----------------------------------------------------------------------------
// $Log: $
//
// $NoKeywords: $
//=============================================================================//
#if !defined( PREDICTION_PRIVATE_H )
#define PREDICTION_PRIVATE_H
#ifdef _WIN32
#pragma once
#endif

// point on plane side epsilon
#define	ON_EPSILON		0.1			

constexpr int MAX_FORWARD	= 6;

// Use smoothing if error is > this
constexpr float MIN_CORRECTION_DISTANCE		= 0.25f;

// Complain if error is > this and we have cl_showerror set
constexpr float MIN_PREDICTION_EPSILON		= 0.5f;

// Above this is assumed to be a teleport, don't smooth, etc.
constexpr float MAX_PREDICTION_ERROR		= 64.0f;

#endif // PREDICTION_PRIVATE_H
