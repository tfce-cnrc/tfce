//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef BASEPLAYER_SHARED_H
#define BASEPLAYER_SHARED_H
#ifdef _WIN32
#pragma once
#endif

// PlayerUse defines
constexpr float PLAYER_USE_RADIUS	= 80.f;
constexpr float CONE_45_DEGREES		= 0.707f;
constexpr float CONE_15_DEGREES		= 0.9659258f;
constexpr int CONE_90_DEGREES		= 0;

constexpr auto TRAIN_ACTIVE	= 0x80;
constexpr auto TRAIN_NEW		= 0xc0;
constexpr auto TRAIN_OFF		= 0x00;
constexpr auto TRAIN_NEUTRAL	= 0x01;
constexpr auto TRAIN_SLOW		= 0x02;
constexpr auto TRAIN_MEDIUM	= 0x03;
constexpr auto TRAIN_FAST		= 0x04;
constexpr auto TRAIN_BACK		= 0x05;

// entity messages
constexpr int PLAY_PLAYER_JINGLE	= 1;
constexpr int UPDATE_PLAYER_RADAR	= 2;

constexpr float DEATH_ANIMATION_TIME	= 3.0f;

typedef struct 
{
	Vector		m_vecAutoAimDir;		// The direction autoaim wishes to point.
	Vector		m_vecAutoAimPoint;		// The point (world space) that autoaim is aiming at.
	EHANDLE		m_hAutoAimEntity;		// The entity that autoaim is aiming at.
	bool		m_bAutoAimAssisting;	// If this is true, autoaim is aiming at the target. If false, the player is naturally aiming.
	bool		m_bOnTargetNatural;		
	float		m_fScale;
	float		m_fMaxDist;
} autoaim_params_t;

enum stepsoundtimes_t
{
	STEPSOUNDTIME_NORMAL = 0,
	STEPSOUNDTIME_ON_LADDER,
	STEPSOUNDTIME_WATER_KNEE,
	STEPSOUNDTIME_WATER_FOOT,
};

void CopySoundNameWithModifierToken( char *pchDest, const char *pchSource, int nMaxLenInChars, const char *pchToken );

// Shared header file for players
#if defined( CLIENT_DLL )
#define CBasePlayer C_BasePlayer
#include "c_baseplayer.h"
#else
#include "player.h"
#endif

#endif // BASEPLAYER_SHARED_H
