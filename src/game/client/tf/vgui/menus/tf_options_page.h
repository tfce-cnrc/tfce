// Purpose: Full-screen options page, replacing the GameUI options dialog

#ifndef TF_OPTIONS_PAGE_H
#define TF_OPTIONS_PAGE_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_menu_page.h"

class CTFOptionsPage : public CTFMenuPage
{
	DECLARE_CLASS_SIMPLE( CTFOptionsPage, CTFMenuPage );

public:
	CTFOptionsPage();

	// Shows the page; pszTab names a tab ("keyboard", "mouse", "audio",
	// "voice", "video", "multiplayer", "advanced"), or NULL for the last one
	void			Open( const char *pszTab );

protected:
	virtual const char *GetResFile() const OVERRIDE { return "resource/ui/menus/OptionsPage.res"; }

private:
	struct STab
	{
		const char		*m_pszName;
		vgui::Panel		*m_pPanel;
	};
	CUtlVector< STab >	m_vecTabs;

	void			AddTab( const char *pszName, vgui::Panel *pPanel, const char *pszTitle );
};

// Opens the options page, creating it on first use
void TFOptions_Open( const char *pszTab = NULL );

#endif // TF_OPTIONS_PAGE_H
