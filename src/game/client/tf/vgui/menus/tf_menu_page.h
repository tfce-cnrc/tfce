// Purpose: Base class for full-screen, TF-styled menu pages that replace the
//          old GameUI dialogs (options, server browser, ...)

#ifndef TF_MENU_PAGE_H
#define TF_MENU_PAGE_H
#ifdef _WIN32
#pragma once
#endif

#include <vgui_controls/PropertyDialog.h>
#include "GameEventListener.h"

class CExButton;

//-----------------------------------------------------------------------------
// Purpose: A PropertyDialog that fills the GameUI panel, uses the ClientScheme
//          and lays itself out from a .res file. Subclasses add their tabs in
//          their constructor and name their layout in GetResFile().
//
//          The layout may contain these optional controls:
//            "BackButton"       - command "back", discards changes and closes
//            "MenuOKButton"     - command "OK", applies changes and closes
//            "MenuApplyButton"  - command "Apply", applies changes; enabled
//                                 only while a tab reports a pending change
//-----------------------------------------------------------------------------
class CTFMenuPage : public vgui::PropertyDialog, public CGameEventListener
{
	DECLARE_CLASS_SIMPLE( CTFMenuPage, vgui::PropertyDialog );

public:
	CTFMenuPage( const char *pszName );

	// Shows the page with every tab re-read from current settings
	virtual void	ShowPage();
	// Shows the page with the named tab in front
	void			ShowPageAtTab( vgui::Panel *pTab );

	virtual void	ApplySchemeSettings( vgui::IScheme *pScheme ) OVERRIDE;
	virtual void	PerformLayout() OVERRIDE;
	virtual void	OnCommand( const char *pszCommand ) OVERRIDE;
	virtual void	OnKeyCodeTyped( vgui::KeyCode code ) OVERRIDE;
	virtual void	OnKeyCodePressed( vgui::KeyCode code ) OVERRIDE;
	virtual void	OnClose() OVERRIDE;

	virtual void	FireGameEvent( IGameEvent *pEvent ) OVERRIDE;

protected:
	// Tells every tab ("PageCancel") that its changes are being discarded
	virtual void	OnCancel() OVERRIDE;

	virtual const char *GetResFile() const = 0;

	// Called after the page closes, whether changes were kept or not
	virtual void	OnPageClosed() {}

	MESSAGE_FUNC( OnApplyButtonEnable, "ApplyButtonEnable" );

	void			SetMenuApplyEnabled( bool bEnabled );
	void			ShowOnlyActiveTab();

private:
	CExButton		*m_pMenuApplyButton;
	bool			m_bLayoutLoaded;
};

#endif // TF_MENU_PAGE_H
