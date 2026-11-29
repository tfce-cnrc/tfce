//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef NPCEVENT_H
#define NPCEVENT_H
#ifdef _WIN32
#pragma once
#endif

class CBaseAnimating;

struct animevent_t
{
	int				event;
	const char		*options;
	float			cycle;
	float			eventtime;
	int				type;
	CBaseAnimating	*pSource;
};
constexpr int EVENT_SPECIFIC			= 0;
constexpr int EVENT_SCRIPTED			= 1000;		// see scriptevent.h
constexpr int EVENT_SHARED			= 2000;
constexpr int EVENT_WEAPON			= 3000;
constexpr int EVENT_CLIENT			= 5000;

constexpr int NPC_EVENT_BODYDROP_LIGHT	= 2001;
constexpr int NPC_EVENT_BODYDROP_HEAVY	= 2002;

constexpr int NPC_EVENT_SWISHSOUND		= 2010;

constexpr int NPC_EVENT_180TURN			= 2020;

constexpr int NPC_EVENT_ITEM_PICKUP					= 2040;
constexpr int NPC_EVENT_WEAPON_DROP					= 2041;
constexpr int NPC_EVENT_WEAPON_SET_SEQUENCE_NAME		= 2042;
constexpr int NPC_EVENT_WEAPON_SET_SEQUENCE_NUMBER	= 2043;
constexpr int NPC_EVENT_WEAPON_SET_ACTIVITY			= 2044;

constexpr int NPC_EVENT_LEFTFOOT			= 2050;
constexpr int NPC_EVENT_RIGHTFOOT			= 2051;

constexpr int NPC_EVENT_OPEN_DOOR			= 2060;

// !! DON'T CHANGE TO ORDER OF THESE.  THEY ARE HARD CODED IN THE WEAPON QC FILES (YUCK!) !!
constexpr int EVENT_WEAPON_MELEE_HIT			= 3001;
constexpr int EVENT_WEAPON_SMG1				= 3002;
constexpr int EVENT_WEAPON_MELEE_SWISH		= 3003;
constexpr int EVENT_WEAPON_SHOTGUN_FIRE		= 3004;
constexpr int EVENT_WEAPON_THROW				= 3005;
constexpr int EVENT_WEAPON_AR1				= 3006;
constexpr int EVENT_WEAPON_AR2				= 3007;
constexpr int EVENT_WEAPON_HMG1				= 3008;
constexpr int EVENT_WEAPON_SMG2				= 3009;
constexpr int EVENT_WEAPON_MISSILE_FIRE		= 3010;
constexpr int EVENT_WEAPON_SNIPER_RIFLE_FIRE	= 3011;
constexpr int EVENT_WEAPON_AR2_GRENADE		= 3012;
constexpr int EVENT_WEAPON_THROW2				= 3013;
constexpr int EVENT_WEAPON_PISTOL_FIRE		= 3014;
constexpr int EVENT_WEAPON_RELOAD				= 3015;
constexpr int EVENT_WEAPON_THROW3				= 3016;
constexpr int EVENT_WEAPON_RELOAD_SOUND		= 3017;		// Use this + EVENT_WEAPON_RELOAD_FILL_CLIP to prevent shooting during the reload animation 
constexpr int EVENT_WEAPON_RELOAD_FILL_CLIP	= 3018;
constexpr int EVENT_WEAPON_SMG1_BURST1		= 3101;		// first round in a 3-round burst
constexpr int EVENT_WEAPON_SMG1_BURSTN		= 3102;		// 2, 3 rounds
constexpr int EVENT_WEAPON_AR2_ALTFIRE		= 3103;

constexpr int EVENT_WEAPON_SEQUENCE_FINISHED	= 3900;

// NOTE: MUST BE THE LAST WEAPON EVENT -- ONLY WEAPON EVENTS BETWEEN EVENT_WEAPON AND THIS
constexpr int EVENT_WEAPON_LAST				= 3999;

#endif // NPCEVENT_H
