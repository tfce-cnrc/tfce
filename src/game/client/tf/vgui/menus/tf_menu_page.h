// Purpose: Base class for full-screen, TF-styled menu pages that replace the
//          old GameUI dialogs (options, server browser, ...)

#ifndef TF_MENU_PAGE_H
#define TF_MENU_PAGE_H
#ifdef _WIN32
#pragma once
#endif

#include <vgui_controls/PropertyDialog.h>
#include <vgui_controls/PropertyPage.h>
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

	void	ApplySchemeSettings( vgui::IScheme *pScheme ) OVERRIDE;
	void	PerformLayout() OVERRIDE;
	void	OnCommand( const char *pszCommand ) OVERRIDE;
	void	OnKeyCodeTyped( vgui::KeyCode code ) OVERRIDE;
	void	OnKeyCodePressed( vgui::KeyCode code ) OVERRIDE;
	void	OnClose() OVERRIDE;
	void	OnThink() OVERRIDE;
	void	PostChildPaint() OVERRIDE;

	// Moves between the controls of the page and its active tab, and operates
	// the focused one. Returns whether the page used the button.
	bool			HandleControllerButton( vgui::KeyCode code );

	void	FireGameEvent( IGameEvent *pEvent ) OVERRIDE;

protected:
	// Tells every tab ("PageCancel") that its changes are being discarded
	void	OnCancel() OVERRIDE;

	virtual const char *GetResFile() const = 0;

	// Called after the page closes, whether changes were kept or not
	virtual void	OnPageClosed() {}

	MESSAGE_FUNC( OnApplyButtonEnable, "ApplyButtonEnable" );

	void			SetMenuApplyEnabled( bool bEnabled );
	void			ShowOnlyActiveTab();

private:
	enum EDirection
	{
		DIRECTION_NONE,
		DIRECTION_UP,
		DIRECTION_DOWN,
		DIRECTION_LEFT,
		DIRECTION_RIGHT,
	};
	static EDirection	GetDirection( ButtonCode_t nButtonCode );

	void			GetFocusableControls( CUtlVector< vgui::Panel * > &vecControls );
	vgui::Panel		*FindNearestControl( vgui::Panel *pFrom, const CUtlVector< vgui::Panel * > &vecControls, EDirection eDirection );
	void			FocusControl( vgui::Panel *pControl, vgui::Panel *pPrevious = nullptr );
	void			FocusFirstControl();
	void			ChangeTab( int nOffset );

	CExButton		*m_pMenuApplyButton;
	bool			m_bLayoutLoaded;

	// The control last reached with a controller, outlined until the mouse moves
	vgui::PHandle	m_hOutlinedControl;
	int				m_nCursorX;
	int				m_nCursorY;
};

//-----------------------------------------------------------------------------
// Purpose: Base class for the tabs of a CTFMenuPage. Gives controller buttons
//          that the focused control didn't use to the page.
//-----------------------------------------------------------------------------
class CTFMenuTab : public vgui::PropertyPage
{
	DECLARE_CLASS_SIMPLE( CTFMenuTab, vgui::PropertyPage );

public:
	CTFMenuTab( vgui::Panel *pParent, const char *pszName ) : BaseClass( pParent, pszName ) {}

	void	OnKeyCodePressed( vgui::KeyCode code ) OVERRIDE;
};

#endif // TF_MENU_PAGE_H
