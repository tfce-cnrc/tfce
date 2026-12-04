// Purpose: A tab listing the options of a scripted description (.scr file),
//          one control per entry

#ifndef TF_SCRIPT_OPTIONS_H
#define TF_SCRIPT_OPTIONS_H
#ifdef _WIN32
#pragma once
#endif

#include <vgui_controls/PropertyPage.h>
#include "GameUI/scriptobject.h"

class CTFTextToolTip;

namespace vgui
{
	class PanelListPanel;
}

//-----------------------------------------------------------------------------
// Purpose: Builds a control for each entry of a CDescription. The controls
//          start from each entry's current value; GatherCurrentValues() copies
//          them back. The layout must contain a "PanelListPanel" and may
//          contain a "TooltipPanel" with a "TipLabel".
//-----------------------------------------------------------------------------
class CTFScriptOptionsTab : public vgui::PropertyPage
{
	DECLARE_CLASS_SIMPLE( CTFScriptOptionsTab, vgui::PropertyPage );

public:
	CTFScriptOptionsTab( vgui::Panel *pParent, const char *pszName, const char *pszResFile );
	~CTFScriptOptionsTab();

	void	ApplySchemeSettings( vgui::IScheme *pScheme ) OVERRIDE;
	void	PerformLayout() OVERRIDE;

protected:
	// The description isn't owned by the tab
	void			SetDescription( CDescription *pDescription ) { m_pDescription = pDescription; }
	CDescription	*GetDescription() const { return m_pDescription; }

	// Rebuilds every control from the description's current values
	void			CreateControls();
	// Copies the values in the controls into the description
	void			GatherCurrentValues();

	// Called before the controls are built, e.g. to fill in a dynamic list
	virtual void	OnCreatingControls() {}
	// Entries this returns false for get no control and keep their value
	virtual bool	ShouldShowObject( const CScriptObject *pObj ) const { return true; }

private:
	void			DestroyControls();

	MESSAGE_FUNC( OnControlModified, "ControlModified" );
	MESSAGE_FUNC_PTR( OnCheckButtonChecked, "CheckButtonChecked", panel ) { OnControlModified(); }
	MESSAGE_FUNC_PTR( OnTextChanged, "TextChanged", panel ) { OnControlModified(); }

	CUtlString				m_strResFile;
	CDescription			*m_pDescription;
	mpcontrol_t				*m_pList;
	vgui::PanelListPanel	*m_pListPanel;
	CTFTextToolTip			*m_pToolTip;
	vgui::EditablePanel		*m_pToolTipEmbeddedPanel;
	bool					m_bCreatingControls;

	CPanelAnimationVarAliasType( int, m_iControlW, "control_w", "0", "proportional_int" );
	CPanelAnimationVarAliasType( int, m_iControlH, "control_h", "0", "proportional_int" );
	CPanelAnimationVarAliasType( int, m_iSliderW, "slider_w", "0", "proportional_int" );
	CPanelAnimationVarAliasType( int, m_iSliderH, "slider_h", "0", "proportional_int" );
	// Room left between the bottom of the list and the page's footer
	CPanelAnimationVarAliasType( int, m_iFooterGap, "footer_gap", "5", "proportional_int" );
};

#endif // TF_SCRIPT_OPTIONS_H
