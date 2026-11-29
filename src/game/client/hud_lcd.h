//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: CLCD Manages the Logitech G-Series Gaming Keyboard LCD
//
// $NoKeywords: $
//=============================================================================//
#ifndef HUD_LCD_H
#define HUD_LCD_H
#ifdef _WIN32
#pragma once
#endif

#include "tier1/utlvector.h"
#include "tier1/utlstring.h"
#include "tier1/utldict.h"

#include "ihudlcd.h"


class CLCD : public IHudLCD
{
public:
	void	SetGlobalStat( char const *name, char const *value ) override {}
	void	AddChatLine( char const *txt ) override {}

	void			Init( void ) {}
	void			Shutdown() {}
	void			Update( void ) {}
	bool			IsConnected() const { return false; }
};

extern CLCD gLCD;

#endif // HUD_LCD_H
