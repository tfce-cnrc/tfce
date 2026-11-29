//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//
//=============================================================================//
#ifndef IN_BUTTONS_H
#define IN_BUTTONS_H
#ifdef _WIN32
#pragma once
#endif

constexpr auto IN_ATTACK		= (1 << 0);
constexpr auto IN_JUMP			= (1 << 1);
constexpr auto IN_DUCK			= (1 << 2);
constexpr auto IN_FORWARD		= (1 << 3);
constexpr auto IN_BACK			= (1 << 4);
constexpr auto IN_USE			= (1 << 5);
constexpr auto IN_CANCEL		= (1 << 6);
constexpr auto IN_LEFT			= (1 << 7);
constexpr auto IN_RIGHT		= (1 << 8);
constexpr auto IN_MOVELEFT		= (1 << 9);
constexpr auto IN_MOVERIGHT	= (1 << 10);
constexpr auto IN_ATTACK2		= (1 << 11);
constexpr auto IN_RUN			= (1 << 12);
constexpr auto IN_RELOAD		= (1 << 13);
constexpr auto IN_ALT1			= (1 << 14);
constexpr auto IN_ALT2			= (1 << 15);
constexpr auto IN_SCORE		= (1 << 16);   // Used by client.dll for when scoreboard is held down
constexpr auto IN_SPEED		= (1 << 17);	// Player is holding the speed key
constexpr auto IN_WALK			= (1 << 18);	// Player holding walk key
constexpr auto IN_ZOOM			= (1 << 19);	// Zoom key for HUD zoom
constexpr auto IN_WEAPON1		= (1 << 20);	// weapon defines these bits
constexpr auto IN_WEAPON2		= (1 << 21);	// weapon defines these bits
constexpr auto IN_BULLRUSH		= (1 << 22);
constexpr auto IN_GRENADE1		= (1 << 23);	// grenade 1
constexpr auto IN_GRENADE2		= (1 << 24);	// grenade 2
constexpr auto IN_ATTACK3		= (1 << 25);
constexpr auto IN_TYPING		= (1 << 26);

#endif // IN_BUTTONS_H
