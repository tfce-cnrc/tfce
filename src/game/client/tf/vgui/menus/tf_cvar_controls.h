// Purpose: TF-styled controls bound to a console variable, for the options
//          page. Each control reads its cvar on Reset() and writes it on
//          ApplyChanges(), and posts "ControlModified" to its action signal
//          targets when the user changes it.

#ifndef TF_CVAR_CONTROLS_H
#define TF_CVAR_CONTROLS_H
#ifdef _WIN32
#pragma once
#endif

#include <vgui_controls/CheckButton.h>
#include <vgui_controls/ComboBox.h>
#include <vgui_controls/TextEntry.h>
#include "tf_menu_page.h"
#include "utlvector.h"
#include "utlstring.h"

//-----------------------------------------------------------------------------
// Purpose: Shared TF look for option controls
//-----------------------------------------------------------------------------
void TFOptions_StyleCheckButton( vgui::CheckButton *pBox, vgui::IScheme *pScheme );

//-----------------------------------------------------------------------------
// Purpose: A checkbox bound to a boolean cvar. With "inverted", a checked box
//          writes 0. With "cvar_value_on"/"cvar_value_off", any two values.
//-----------------------------------------------------------------------------
class CTFCvarCheckButton : public vgui::CheckButton
{
	DECLARE_CLASS_SIMPLE( CTFCvarCheckButton, vgui::CheckButton );

public:
	CTFCvarCheckButton( vgui::Panel *pParent, const char *pszName, const char *pszText = nullptr, const char *pszCvar = nullptr, bool bInverted = false );

	void			SetCvar( const char *pszCvar, bool bInverted = false );
	void			SetValues( float flOn, float flOff ) { m_flValueOn = flOn; m_flValueOff = flOff; }
	// Sets the state the control is compared against, without reporting a change
	void			SetInitialState( bool bState );

	void			Reset();
	void			ApplyChanges();
	bool			HasBeenModified() const;

	void	ApplySettings( KeyValues *pResourceData ) OVERRIDE;
	void	ApplySchemeSettings( vgui::IScheme *pScheme ) OVERRIDE;
	void	SetSelected( bool bState ) OVERRIDE;

private:
	CUtlString		m_strCvar;
	float			m_flValueOn;
	float			m_flValueOff;
	bool			m_bStartValue;
	bool			m_bResetting;
};

//-----------------------------------------------------------------------------
// Purpose: A drop-down whose rows each map to a cvar value. Rows can come
//          from code (AddValue) or from an "items" block in the layout:
//            "items" { "#Label" "value" ... }
//-----------------------------------------------------------------------------
class CTFCvarComboBox : public vgui::ComboBox
{
	DECLARE_CLASS_SIMPLE( CTFCvarComboBox, vgui::ComboBox );

public:
	CTFCvarComboBox( vgui::Panel *pParent, const char *pszName, const char *pszCvar = nullptr );

	void			SetCvar( const char *pszCvar ) { m_strCvar = pszCvar; }
	void			AddValue( const char *pszLabel, const char *pszValue );
	void			ClearValues();
	// The value of the selected row, or null if there is none
	const char		*GetSelectedValue();
	// Selects a row and treats it as unmodified, without reporting a change
	void			SetInitialRow( int nRow );

	void			Reset();
	void			ApplyChanges();
	bool			HasBeenModified() const;

	void	ApplySettings( KeyValues *pResourceData ) OVERRIDE;
	void	ApplySchemeSettings( vgui::IScheme *pScheme ) OVERRIDE;

protected:
	MESSAGE_FUNC( OnMenuItemSelected, "MenuItemSelected" );

private:
	int				FindRowForValue( const char *pszValue ) const;

	CUtlString				m_strCvar;
	CUtlVector< CUtlString >	m_vecValues;
	int						m_nStartRow;
};

//-----------------------------------------------------------------------------
// Purpose: A text entry bound to a string cvar
//-----------------------------------------------------------------------------
class CTFCvarTextEntry : public vgui::TextEntry
{
	DECLARE_CLASS_SIMPLE( CTFCvarTextEntry, vgui::TextEntry );

public:
	CTFCvarTextEntry( vgui::Panel *pParent, const char *pszName, const char *pszCvar = nullptr );

	void			SetCvar( const char *pszCvar ) { m_strCvar = pszCvar; }

	void			Reset();
	void			ApplyChanges();
	bool			HasBeenModified();

	void	ApplySettings( KeyValues *pResourceData ) OVERRIDE;
	void	ApplySchemeSettings( vgui::IScheme *pScheme ) OVERRIDE;

protected:
	void	FireActionSignal() OVERRIDE;

private:
	CUtlString		m_strCvar;
	CUtlString		m_strStartValue;
	bool			m_bResetting;
};

//-----------------------------------------------------------------------------
// Purpose: Calls Reset / ApplyChanges / HasBeenModified on every cvar-bound
//          control among a panel's descendants, so option tabs laid out from
//          .res files need no per-control code.
//-----------------------------------------------------------------------------
void TFOptions_ResetCvarControls( vgui::Panel *pRoot );
void TFOptions_ApplyCvarControls( vgui::Panel *pRoot );
// Makes every cvar-bound control under pRoot report changes to pTarget
void TFOptions_HookCvarControls( vgui::Panel *pRoot, vgui::Panel *pTarget );

//-----------------------------------------------------------------------------
// Purpose: An options tab laid out from a .res file. Its cvar-bound controls
//          are re-read when the page opens and written on OK/Apply, and any
//          change to them enables the page's Apply button.
//-----------------------------------------------------------------------------
class CTFOptionsTab : public CTFMenuTab
{
	DECLARE_CLASS_SIMPLE( CTFOptionsTab, CTFMenuTab );

public:
	CTFOptionsTab( vgui::Panel *pParent, const char *pszName, const char *pszResFile );

	void	ApplySchemeSettings( vgui::IScheme *pScheme ) OVERRIDE;
	void	OnResetData() OVERRIDE;
	void	OnApplyChanges() OVERRIDE;

	// The page was closed without keeping changes. Sliders write their cvar as
	// soon as a drag ends, so their values from when the page opened are put
	// back here.
	virtual void	OnPageCancel();

protected:
	// Tells the page a setting changed
	void			NotifyModified();

	// Shows each slider's value in a sibling label named "<slider>Value"
	void			UpdateSliderValueLabels();

	virtual void	OnSliderMoved( vgui::Panel *pSlider ) { UpdateSliderValueLabels(); }

	MESSAGE_FUNC( OnControlModified, "ControlModified" );
	MESSAGE_FUNC_PTR( OnSliderMovedMessage, "SliderMoved", panel ) { OnSliderMoved( panel ); }
	MESSAGE_FUNC( OnPageCancelMessage, "PageCancel" ) { OnPageCancel(); }
	MESSAGE_FUNC( OnRereadData, "RereadData" );

private:
	CUtlString		m_strResFile;

	// Set once the tab has read its values, so a later scheme re-apply knows
	// to read them back
	bool			m_bDataLoaded;
	bool			m_bRereading;

	struct SSavedCvar
	{
		CUtlString	m_strName;
		CUtlString	m_strValue;
	};
	CUtlVector< SSavedCvar >	m_vecSavedSliderCvars;
};

#endif // TF_CVAR_CONTROLS_H
