//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#ifndef TEMPENTITY_H
#define TEMPENTITY_H
#ifdef _WIN32
#pragma once
#endif

constexpr auto TE_EXPLFLAG_NONE		= 0x0;	// all flags clear makes default Half-Life explosion
constexpr auto TE_EXPLFLAG_NOADDITIVE	= 0x1;	// sprite will be drawn opaque (ensure that the sprite you send is a non-additive sprite)
constexpr auto TE_EXPLFLAG_NODLIGHTS	= 0x2;	// do not render dynamic lights
constexpr auto TE_EXPLFLAG_NOSOUND		= 0x4;	// do not play client explosion sound
constexpr auto TE_EXPLFLAG_NOPARTICLES	= 0x8;	// do not draw particles
constexpr auto TE_EXPLFLAG_DRAWALPHA	= 0x10;	// sprite will be drawn alpha
constexpr auto TE_EXPLFLAG_ROTATE		= 0x20;	// rotate the sprite randomly
constexpr auto TE_EXPLFLAG_NOFIREBALL	= 0x40;	// do not draw a fireball
constexpr auto TE_EXPLFLAG_NOFIREBALLSMOKE	= 0x80;	// do not draw smoke with the fireball

constexpr int TE_BEAMPOINTS		= 0;		// beam effect between two points
constexpr int TE_SPRITE			= 1;	// additive sprite, plays 1 cycle
constexpr int TE_BEAMDISK			= 2;	// disk that expands to max radius over lifetime
constexpr int TE_BEAMCYLINDER		= 3;		// cylinder that expands to max radius over lifetime
constexpr int TE_BEAMFOLLOW		= 4;		// create a line of decaying beam segments until entity stops moving
constexpr int TE_BEAMRING			= 5;		// connect a beam ring to two entities
constexpr int TE_BEAMSPLINE		= 6;
constexpr int TE_BEAMRINGPOINT	= 7;
constexpr int TE_BEAMLASER		= 8;		// Fades according to viewpoint
constexpr int TE_BEAMTESLA		= 9;


#endif // TEMPENTITY_H
