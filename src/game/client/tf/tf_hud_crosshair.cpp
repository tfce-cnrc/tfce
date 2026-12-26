//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================//

#include "cbase.h"
#include "hudelement.h"
#include <vgui_controls/Panel.h>
#include <vgui/ISurface.h>
#include "clientmode.h"
#include "c_tf_player.h"
#include "tf_hud_crosshair.h"
#include "hud_crosshair.h"
#include "tf_logic_halloween_2014.h"
#include "tf_gamerules.h"
#include "view.h"
#include "mathlib/mathlib.h"

ConVar cl_crosshair_red( "cl_crosshair_red", "200", FCVAR_ARCHIVE );
ConVar cl_crosshair_green( "cl_crosshair_green", "200", FCVAR_ARCHIVE );
ConVar cl_crosshair_blue( "cl_crosshair_blue", "200", FCVAR_ARCHIVE );

ConVar cl_crosshair_file( "cl_crosshair_file", "", FCVAR_ARCHIVE, "Crosshair set to use, by the name of its file in scripts/crosshairs. Empty for the default set." );

ConVar cl_crosshair_scale( "cl_crosshair_scale", "32.0", FCVAR_ARCHIVE );

ConVar cl_crosshair_pulse( "cl_crosshair_pulse", "0", FCVAR_CHEAT, "Continuously resize the crosshair, to test how it scales" );

using namespace vgui;

// Everything else is expecting to find "CHudCrosshair"
DECLARE_NAMED_HUDELEMENT( CHudTFCrosshair, CHudCrosshair );

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CHudTFCrosshair::CHudTFCrosshair( const char *pName ) :
	CHudCrosshair ( pName )
{
	m_bSetLoaded = false;
	m_flTimeToHideUntil = -1.f;

	ListenForGameEvent( "restart_timer_time" );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CHudTFCrosshair::~CHudTFCrosshair( void )
{
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CHudTFCrosshair::ShouldDraw( void )
{
	// turn off for the minigames
	if ( CTFMinigameLogic::GetMinigameLogic() && CTFMinigameLogic::GetMinigameLogic()->GetActiveMinigame() )
		return false;

	// turn off if the local player is a ghost
	C_TFPlayer *pPlayer = C_TFPlayer::GetLocalTFPlayer();
	if ( pPlayer )
	{
		if ( pPlayer->m_Shared.InCond( TF_COND_HALLOWEEN_GHOST_MODE ) )
			return false;

		if ( pPlayer->IsTaunting() )
			return false;
	}

	if ( m_flTimeToHideUntil > gpGlobals->curtime )
		return false;

	return BaseClass::ShouldDraw();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CHudTFCrosshair::LevelShutdown( void )
{
	// Load the set again on the next map, in case its files were edited
	m_bSetLoaded = false;

	m_flTimeToHideUntil = -1.f;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CHudTFCrosshair::Init()
{
	m_flTimeToHideUntil = -1.f;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CHudTFCrosshair::FireGameEvent( IGameEvent * event )
{
	m_flTimeToHideUntil = -1.f;
}

//-----------------------------------------------------------------------------
// Purpose: Loads the set chosen by the player if it isn't loaded yet
//-----------------------------------------------------------------------------
void CHudTFCrosshair::UpdateCrosshairSet()
{
	const char *pszSet = cl_crosshair_file.GetString();
	if ( m_bSetLoaded && !V_stricmp( m_strLoadedSet, pszSet ) )
		return;

	// Remember the name even if loading fails, so it isn't tried every frame
	m_bSetLoaded = true;
	m_strLoadedSet = pszSet;

	m_SvgTexture.Invalidate();
	if ( !m_CrosshairSet.Load( pszSet ) && !TFCrosshair_IsDefaultSet( pszSet ) )
	{
		m_CrosshairSet.Load( CROSSHAIR_SET_DEFAULT );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Finds the crosshair for the weapon in view, or null for none
//-----------------------------------------------------------------------------
const SCrosshairEntry *CHudTFCrosshair::GetCrosshairEntry()
{
	C_TFPlayer *pPlayer = C_TFPlayer::GetLocalTFPlayer();
	if ( !pPlayer )
		return nullptr;

	if ( pPlayer->GetObserverMode() == OBS_MODE_IN_EYE )
	{
		C_TFPlayer *pTarget = ToTFPlayer( pPlayer->GetObserverTarget() );
		if ( pTarget )
		{
			pPlayer = pTarget;
		}
	}

	UpdateCrosshairSet();

	const SCrosshairEntry *pEntry = m_CrosshairSet.FindEntry( pPlayer->GetActiveWeapon() );
	return ( pEntry && pEntry->m_flScale > 0.f ) ? pEntry : nullptr;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CHudTFCrosshair::Paint()
{
	C_TFPlayer *pPlayer = C_TFPlayer::GetLocalTFPlayer();
	if ( !pPlayer || !IsCurrentViewAccessAllowed() )
		return;

	const SCrosshairEntry *pEntry = GetCrosshairEntry();
	if ( !pEntry )
		return;

	float x, y;
	bool bBehindCamera;
	GetDrawPosition( &x, &y, &bBehindCamera );

	if ( bBehindCamera )
		return;

	float flWeaponScale = 1.f;
	C_BaseCombatWeapon *pWeapon = pPlayer->GetActiveWeapon();
	if ( pWeapon )
	{
		pWeapon->GetWeaponCrosshairScale( flWeaponScale );
	}

	if ( cl_crosshair_pulse.GetBool() )
	{
		// Cover the same range as a gun regaining its first shot accuracy
		flWeaponScale = RemapVal( sinf( gpGlobals->realtime * 2.f ), -1.f, 1.f, TF_WEAPON_CROSSHAIR_SCALE_RESTING, TF_WEAPON_CROSSHAIR_SCALE_SPREAD );
	}

	Color clr( cl_crosshair_red.GetInt(), cl_crosshair_green.GetInt(), cl_crosshair_blue.GetInt(), 255 );

	// The size isn't rounded, so the crosshair grows and shrinks smoothly
	float flSize = cl_crosshair_scale.GetFloat() * flWeaponScale * pEntry->m_flScale;
	m_SvgTexture.DrawCentered( m_CrosshairSet.GetImage( pEntry->m_nImage ), RoundFloatToInt( x ), RoundFloatToInt( y ), flSize, clr );
}
