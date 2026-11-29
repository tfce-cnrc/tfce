// Purpose: Full-screen options page

#include "cbase.h"
#include "tf_options_page.h"
#include "tf_options_advanced.h"
#include "tf_options_tabs.h"
#include "tf_options_keyboard.h"
#include "tf_options_video.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

static DHANDLE< CTFOptionsPage > g_hOptionsPage;

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CTFOptionsPage::CTFOptionsPage() : BaseClass( "OptionsPage" )
{
	AddTab( "keyboard", new CTFOptionsSubKeyboard( this ), "#GameUI_Keyboard" );
	AddTab( "mouse", new CTFOptionsSubMouse( this ), "#GameUI_Mouse" );
	AddTab( "audio", new CTFOptionsSubAudio( this ), "#GameUI_Audio" );
	AddTab( "voice", new CTFOptionsSubVoice( this ), "#GameUI_Voice" );
	AddTab( "video", new CTFOptionsSubVideo( this ), "#GameUI_Video" );
	AddTab( "multiplayer", new CTFOptionsSubMultiplayer( this ), "#GameUI_Multiplayer" );
	AddTab( "advanced", new CTFOptionsSubAdvanced( this ), "#GameUI_AdvancedNoEllipsis" );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFOptionsPage::AddTab( const char *pszName, Panel *pPanel, const char *pszTitle )
{
	STab tab;
	tab.m_pszName = pszName;
	tab.m_pPanel = pPanel;
	m_vecTabs.AddToTail( tab );

	AddPage( pPanel, pszTitle );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFOptionsPage::Open( const char *pszTab )
{
	if ( pszTab && pszTab[0] )
	{
		FOR_EACH_VEC( m_vecTabs, i )
		{
			if ( !V_stricmp( m_vecTabs[i].m_pszName, pszTab ) )
			{
				ShowPageAtTab( m_vecTabs[i].m_pPanel );
				return;
			}
		}

		Warning( "Unknown options tab '%s'\n", pszTab );
	}

	ShowPage();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void TFOptions_Open( const char *pszTab )
{
	if ( !g_hOptionsPage.Get() )
	{
		g_hOptionsPage = SETUP_PANEL( new CTFOptionsPage() );
	}

	g_hOptionsPage->Open( pszTab );
}

CON_COMMAND( tf_options, "Opens the options page. Optionally names a tab: keyboard, mouse, audio, voice, video, multiplayer, advanced" )
{
	TFOptions_Open( args.ArgC() > 1 ? args[1] : nullptr );
}

// Kept for binds and scripts that opened the old Advanced Options dialog
CON_COMMAND( opentf2options, "Opens the options page at the Advanced tab" )
{
	TFOptions_Open( "advanced" );
}
