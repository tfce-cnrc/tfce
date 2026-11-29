//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef CS_HUD_CHAT_H
#define CS_HUD_CHAT_H
#ifdef _WIN32
#pragma once
#endif

#include <hud_basechat.h>

class CHudChatLine : public CBaseHudChatLine
{
	DECLARE_CLASS_SIMPLE( CHudChatLine, CBaseHudChatLine );

public:

	CHudChatLine( vgui::Panel *parent, const char *panelName );

	void	ApplySchemeSettings(vgui::IScheme *pScheme) override;
private:
	CHudChatLine( const CHudChatLine & ); // not defined, not accessible
};

//-----------------------------------------------------------------------------
// Purpose: The prompt and text entry area for chat messages
//-----------------------------------------------------------------------------
class CHudChatInputLine : public CBaseHudChatInputLine
{
	DECLARE_CLASS_SIMPLE( CHudChatInputLine, CBaseHudChatInputLine );
	
public:
	CHudChatInputLine( CBaseHudChat *parent, char const *panelName ) : CBaseHudChatInputLine( parent, panelName ) {}

	void	ApplySchemeSettings(vgui::IScheme *pScheme) override;
};

class CHudChat : public CBaseHudChat
{
	DECLARE_CLASS_SIMPLE( CHudChat, CBaseHudChat );

public:
	CHudChat( const char *pElementName );

	void	CreateChatInputLine( void ) override;

	void	Init( void ) override;
	void	Reset( void ) override;
	int				GetChatInputOffset( void ) override;
	void			CreateChatLines( void ) override;

	bool	ShouldDraw( void ) override;

	Color	GetTextColorForClient( TextColor colorNum, int clientIndex ) override;
	Color	GetClientColor( int clientIndex ) override;

	int		GetFilterForString( const char *pString ) override;

	const char *GetDisplayedSubtitlePlayerName( int clientIndex ) override;
	bool IsVisible() override;

	int				GetFilterFlags( void ) override;
};

#endif	//CS_HUD_CHAT_H
