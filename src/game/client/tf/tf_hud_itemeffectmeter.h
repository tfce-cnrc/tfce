//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================

#ifndef C_TF_ITEMEFFECTMETER_H
#define C_TF_ITEMEFFECTMETER_H

#include "cbase.h"

#include "c_tf_player.h"
#include "c_tf_playerclass.h"
#include "hudelement.h"
#include "iclientmode.h"
#include "tf_weapon_invis.h"
#include <vgui_controls/EditablePanel.h>
#include <vgui_controls/ProgressBar.h>
#include <vgui_controls/Label.h>
#include "tf_imagepanel.h"

using namespace vgui;

class CHudItemEffectMeter;
class CItemEffectMeterLogic;
class CItemEffectMeterManager;

extern CItemEffectMeterManager g_ItemEffectMeterManager;

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CItemEffectMeterManager : public CGameEventListener
{
public:
	CItemEffectMeterManager() : m_bRebuildPending( false ) {}
	~CItemEffectMeterManager();

	void			ClearExistingMeters();
	void			SetPlayer( C_TFPlayer* pPlayer );
	void			Update( C_TFPlayer* pPlayer );
	void	FireGameEvent( IGameEvent *event ) override;
	int				GetNumEnabled( void );

private:
	CUtlVector< vgui::DHANDLE< CHudItemEffectMeter > >	m_Meters;
	bool				m_bRebuildPending;
};

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
DECLARE_AUTO_LIST( IHudItemEffectMeterAutoList );
class CHudItemEffectMeter : public CHudElement, public EditablePanel, public IHudItemEffectMeterAutoList
{
	DECLARE_CLASS_SIMPLE( CHudItemEffectMeter, EditablePanel );

public:
	CHudItemEffectMeter( const char *pszElementName, C_TFPlayer* pPlayer );
	~CHudItemEffectMeter();

	static void		CreateHudElementsForClass( C_TFPlayer* pPlayer, CUtlVector< vgui::DHANDLE< CHudItemEffectMeter > >& outMeters );

	// Hud Element
	void	ApplySchemeSettings( IScheme *scheme ) override;
	void	PerformLayout() OVERRIDE;
	bool	ShouldDraw( void ) override;
	virtual void	Update( C_TFPlayer* pPlayer );

	// Effect Meter Logic
	bool		IsEnabled( void ) override		{ return m_bEnabled; }
	virtual const char*	GetLabelText( void );
	virtual const char*	GetIconName( void )		{ return "../hud/ico_stickybomb_red"; }
	virtual float		GetProgress( void );
	virtual bool		ShouldBeep( void )
	{ 
		if ( m_pPlayer && m_pPlayer->IsPlayerClass( TF_CLASS_SPY ) )
		{
			CTFWeaponInvis *pWpn = (CTFWeaponInvis *) m_pPlayer->Weapon_OwnsThisID( TF_WEAPON_INVIS );
			if ( pWpn && pWpn->HasFeignDeath() )
				return true;
		}
		
		return false;
	}
	virtual const char*	GetBeepSound( void )		{ return "TFPlayer.ReCharged"; }
	virtual const char *GetResFile( void )			{ return "resource/UI/HudItemEffectMeter.res"; }
	virtual int			GetCount( void )			{ return -1; }
	virtual bool		ShouldFlash( void )			{ return false; }
	virtual bool		ShowPercentSymbol( void )	{ return false; }

	virtual int			GetNumProgressBar( void ) const { return 1; }
	virtual Color		GetProgressBarColor( void )	{ return Color( 255, 255, 255, 255 ); }
	virtual Color		GetLabelTextColor( void )	{ return Color( 255, 255, 255, 255 ); }

	// Override this to update some field on the panel when state changes
	virtual int			GetState( void )			{ return -1; }

	virtual bool		IsKillstreakMeter( void ) { return false; }

	virtual void		SetLabelText( const char *pszText = nullptr );

	virtual bool		ShouldAutoAdjustPosition() const { return true; }

protected:
	vgui::Label *m_pLabel;
	CUtlVector< vgui::ContinuousProgressBar* > m_vecProgressBars;
	float				m_flOldProgress;

	CHandle<C_TFPlayer>	m_pPlayer;
	bool				m_bEnabled;

	CTFImagePanel		*m_pItemEffectIcon;

	int					m_nState;

	CPanelAnimationVarAliasType( float, m_iXOffset, "x_offset", "0", "proportional_float" );
};

//-----------------------------------------------------------------------------
// Purpose: Template variation for weapon based meters.
//-----------------------------------------------------------------------------
template <class T>
class CHudItemEffectMeter_Weapon : public CHudItemEffectMeter
{
public:
	CHudItemEffectMeter_Weapon( const char *pszElementName, C_TFPlayer *pPlayer, int iWeaponID, bool bBeeps=true, const char* pszResFile=nullptr );

	T*					GetWeapon( void );

	void		PerformLayout() OVERRIDE { CHudItemEffectMeter::PerformLayout(); }

	void		Update( C_TFPlayer *pPlayer ) OVERRIDE;

	// Effect Meter Logic
	bool		IsEnabled( void ) override;
	const char*	GetLabelText( void ) override { return m_hWeapon ? m_hWeapon->GetEffectLabelText() : ""; }
	const char*	GetIconName( void ) override { return "../hud/ico_stickybomb_red"; }
	float		GetProgress( void ) override;
	bool		ShouldBeep( void ) override { return m_bBeeps; }
	const char*	GetBeepSound( void ) OVERRIDE { return CHudItemEffectMeter::GetBeepSound(); }
	const char *GetResFile( void ) override;
	int			GetCount( void ) override { return -1; }
	bool		ShouldFlash( void ) override { return false; }

	int			GetNumProgressBar( void ) const OVERRIDE { return 1; }
	Color		GetProgressBarColor( void ) OVERRIDE { return Color( 255, 255, 255, 255 ); }
	Color		GetLabelTextColor( void ) OVERRIDE { return Color( 255, 255, 255, 255 ); }
	int			GetState( void ) OVERRIDE { return -1; }

	bool		ShouldDraw( void ) override;
	bool		ShowPercentSymbol( void ) override	{ return false; }
	bool		IsKillstreakMeter( void ) override	{ return false; }

	bool		ShouldAutoAdjustPosition() const OVERRIDE { return true; }

private:
	CHandle<T>			m_hWeapon;
	int					m_iWeaponID;
	bool				m_bBeeps;
	const char*			m_pszResFile;
};

class CHudItemEffectMeter_Rune : public CHudItemEffectMeter
{
public:

	CHudItemEffectMeter_Rune( const char *pszElementName, C_TFPlayer *pPlayer );

	// Effect Meter Logic
	bool		IsEnabled( void ) override;
	float		GetProgress( void ) override;
	bool		ShouldDraw( void ) override;

	const char*	GetLabelText( void ) override { return "Powerup"; }
	const char *GetResFile( void ) override		{ return "resource/UI/HudPowerupEffectMeter.res"; }

	bool		ShouldFlash( void ) override;
};


class CHudItemEffectMeter_ItemAttribute : public CHudItemEffectMeter
{
public:
	CHudItemEffectMeter_ItemAttribute( const char *pszElementName, C_TFPlayer *pPlayer, loadout_positions_t iLoadoutSlot, const char *pszItemClass, const char *pszLabelText = nullptr, bool bBeeps = true );

	const IHasGenericMeter	*GetItem();

	// Effect Meter Logic
	const char*	GetLabelText(void) OVERRIDE { return m_strLabelText.Get() ? m_strLabelText.Get() : ""; }
	float		GetProgress( void ) OVERRIDE;
	bool		ShouldBeep( void ) OVERRIDE { return m_bBeeps; }
	bool		ShouldDraw(void) OVERRIDE;
	void		OnTick( void ) OVERRIDE;

private:
	CHandle< CBaseEntity >	m_hEntity;
	const IHasGenericMeter* m_pMeterEntity;
	loadout_positions_t		m_iLoadoutSlot;
	CUtlString				m_strItemClass;
	CUtlString				m_strLabelText;
	bool					m_bBeeps;
};

#endif
