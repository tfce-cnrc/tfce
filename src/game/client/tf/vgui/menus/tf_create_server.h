// Purpose: Full-screen Host Game page, replacing the GameUI Create Server
//          dialog

#ifndef TF_CREATE_SERVER_H
#define TF_CREATE_SERVER_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_menu_page.h"
#include "tf_script_options.h"

class CTFServerListPanel;
class CTFCvarCheckButton;

namespace vgui
{
	class TextEntry;
	class ComboBox;
	class ImagePanel;
	class Label;
}

//-----------------------------------------------------------------------------
// Purpose: The server settings script: cfg/settings_default.scr, with the
//          last chosen values kept in cfg/settings.scr
//-----------------------------------------------------------------------------
class CTFServerDescription : public CDescription
{
public:
	CTFServerDescription();

	virtual void	WriteScriptHeader( FileHandle_t fp ) OVERRIDE;
	virtual void	WriteFileHeader( FileHandle_t fp ) OVERRIDE;

	void			Load();
	void			Save();

	// The value of an entry, or pszDefault if the script lacks it
	const char		*GetValue( const char *pszCvar, const char *pszDefault ) const;
	void			SetValue( const char *pszCvar, const char *pszValue );
};

//-----------------------------------------------------------------------------
// Purpose: "Server" tab: the map, the server's name and password, the player
//          limit and whether it's LAN only
//-----------------------------------------------------------------------------
class CTFCreateServerMapTab : public vgui::PropertyPage
{
	DECLARE_CLASS_SIMPLE( CTFCreateServerMapTab, vgui::PropertyPage );

public:
	CTFCreateServerMapTab( vgui::Panel *pParent, CTFServerDescription *pDescription, KeyValues *pSavedData );

	virtual void	ApplySchemeSettings( vgui::IScheme *pScheme ) OVERRIDE;
	virtual void	OnResetData() OVERRIDE;
	virtual void	OnApplyChanges() OVERRIDE;

	// The map to start: the selected one, or a random listed one. NULL if
	// no map is listed.
	const char		*ChooseMap() const;
	bool			IsLANOnly() const;

private:
	MESSAGE_FUNC( OnItemSelected, "ItemSelected" );
	MESSAGE_FUNC( OnMapChosen, "ServerChosen" );
	MESSAGE_FUNC_PTR( OnTextChanged, "TextChanged", panel );

	void			LoadMaps();
	void			RebuildModeFilter();
	void			RebuildList();
	void			SelectMap( const char *pszMap );
	void			UpdateMapDetails();

	// The file name of the selected row's map, or NULL
	const char		*GetSelectedMap() const;

	struct SMap
	{
		CUtlString	m_strFile;			// e.g. "cp_dustbowl"
		CUtlString	m_strDisplayName;	// e.g. "Dustbowl"
		CUtlString	m_strMode;			// localization token of the game mode
	};
	CUtlVector< SMap >		m_vecMaps;

	CTFServerDescription	*m_pDescription;
	KeyValues				*m_pSavedData;

	CTFServerListPanel		*m_pMapList;
	vgui::ComboBox			*m_pModeFilter;
	vgui::TextEntry			*m_pMapSearch;
	CTFCvarCheckButton		*m_pRandomMap;
	vgui::ImagePanel		*m_pMapImage;
	vgui::Label				*m_pMapName;
	vgui::Label				*m_pMapMode;
	vgui::TextEntry			*m_pServerName;
	vgui::TextEntry			*m_pPassword;
	vgui::ComboBox			*m_pMaxPlayers;
	CTFCvarCheckButton		*m_pLANOnly;
};

//-----------------------------------------------------------------------------
// Purpose: "Game" tab: the rest of the server settings script
//-----------------------------------------------------------------------------
class CTFCreateServerGameTab : public CTFScriptOptionsTab
{
	DECLARE_CLASS_SIMPLE( CTFCreateServerGameTab, CTFScriptOptionsTab );

public:
	CTFCreateServerGameTab( vgui::Panel *pParent, CTFServerDescription *pDescription );

	virtual void	OnResetData() OVERRIDE;
	virtual void	OnApplyChanges() OVERRIDE;

protected:
	virtual bool	ShouldShowObject( const CScriptObject *pObj ) const OVERRIDE;
};

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
class CTFCreateServerPage : public CTFMenuPage
{
	DECLARE_CLASS_SIMPLE( CTFCreateServerPage, CTFMenuPage );

public:
	CTFCreateServerPage();
	~CTFCreateServerPage();

	// Opens at the named tab ("server" or "game"), or the last one shown
	void			Open( const char *pszTab = NULL );

protected:
	virtual const char *GetResFile() const OVERRIDE { return "resource/ui/menus/CreateServerPage.res"; }
	virtual bool	OnOK( bool bApplyOnly ) OVERRIDE;

private:
	void			StartServer();

	CTFServerDescription	*m_pDescription;
	KeyValues				*m_pSavedData;
	CTFCreateServerMapTab	*m_pMapTab;
	CTFCreateServerGameTab	*m_pGameTab;
};

// Opens the Host Game page, creating it on first use
void TFCreateServer_Open( const char *pszTab = NULL );

#endif // TF_CREATE_SERVER_H
