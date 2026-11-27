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
#include <vgui_controls/PropertyPage.h>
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
	CTFCvarCheckButton( vgui::Panel *pParent, const char *pszName, const char *pszText = NULL, const char *pszCvar = NULL, bool bInverted = false );

	void			SetCvar( const char *pszCvar, bool bInverted = false );
	void			SetValues( float flOn, float flOff ) { m_flValueOn = flOn; m_flValueOff = flOff; }

	void			Reset();
	void			ApplyChanges();
	bool			HasBeenModified() const;

	virtual void	ApplySettings( KeyValues *pResourceData ) OVERRIDE;
	virtual void	ApplySchemeSettings( vgui::IScheme *pScheme ) OVERRIDE;
	virtual void	SetSelected( bool bState ) OVERRIDE;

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
	CTFCvarComboBox( vgui::Panel *pParent, const char *pszName, const char *pszCvar = NULL );

	void			SetCvar( const char *pszCvar ) { m_strCvar = pszCvar; }
	void			AddValue( const char *pszLabel, const char *pszValue );
	void			ClearValues();

	void			Reset();
	void			ApplyChanges();
	bool			HasBeenModified() const;

	virtual void	ApplySettings( KeyValues *pResourceData ) OVERRIDE;
	virtual void	ApplySchemeSettings( vgui::IScheme *pScheme ) OVERRIDE;

protected:
	MESSAGE_FUNC( OnMenuItemSelected, "MenuItemSelected" );

private:
	int				FindRowForValue( const char *pszValue ) const;

	CUtlString				m_strCvar;
	CUtlVector< CUtlString >	m_vecValues;
	int						m_nStartRow;
	bool					m_bResetting;
};

//-----------------------------------------------------------------------------
// Purpose: A text entry bound to a string cvar
//-----------------------------------------------------------------------------
class CTFCvarTextEntry : public vgui::TextEntry
{
	DECLARE_CLASS_SIMPLE( CTFCvarTextEntry, vgui::TextEntry );

public:
	CTFCvarTextEntry( vgui::Panel *pParent, const char *pszName, const char *pszCvar = NULL );

	void			SetCvar( const char *pszCvar ) { m_strCvar = pszCvar; }

	void			Reset();
	void			ApplyChanges();
	bool			HasBeenModified();

	virtual void	ApplySettings( KeyValues *pResourceData ) OVERRIDE;
	virtual void	ApplySchemeSettings( vgui::IScheme *pScheme ) OVERRIDE;

protected:
	virtual void	FireActionSignal() OVERRIDE;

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
class CTFOptionsTab : public vgui::PropertyPage
{
	DECLARE_CLASS_SIMPLE( CTFOptionsTab, vgui::PropertyPage );

public:
	CTFOptionsTab( vgui::Panel *pParent, const char *pszName, const char *pszResFile );

	virtual void	ApplySchemeSettings( vgui::IScheme *pScheme ) OVERRIDE;
	virtual void	OnResetData() OVERRIDE;
	virtual void	OnApplyChanges() OVERRIDE;

protected:
	// Tells the page a setting changed
	void			NotifyModified();

	MESSAGE_FUNC( OnControlModified, "ControlModified" );

private:
	CUtlString		m_strResFile;
};

#endif // TF_CVAR_CONTROLS_H
