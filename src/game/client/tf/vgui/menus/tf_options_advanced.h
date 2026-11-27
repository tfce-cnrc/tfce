// Purpose: "Advanced" tab of the options page: the scripted list of TF options
//          described by cfg/user_default.scr (formerly the Advanced Options
//          popup)

#ifndef TF_OPTIONS_ADVANCED_H
#define TF_OPTIONS_ADVANCED_H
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

class CTFOptionsSubAdvanced : public vgui::PropertyPage
{
	DECLARE_CLASS_SIMPLE( CTFOptionsSubAdvanced, vgui::PropertyPage );

public:
	CTFOptionsSubAdvanced( vgui::Panel *pParent );
	~CTFOptionsSubAdvanced();

	virtual void	ApplySchemeSettings( vgui::IScheme *pScheme ) OVERRIDE;
	virtual void	OnResetData() OVERRIDE;
	virtual void	OnApplyChanges() OVERRIDE;
	virtual void	OnCommand( const char *pszCommand ) OVERRIDE;

private:
	void			CreateControls();
	void			DestroyControls();
	void			GatherCurrentValues();
	void			SaveValues();

	MESSAGE_FUNC( OnControlModified, "ControlModified" );
	MESSAGE_FUNC_PTR( OnCheckButtonChecked, "CheckButtonChecked", panel ) { OnControlModified(); }
	MESSAGE_FUNC_PTR( OnTextChanged, "TextChanged", panel ) { OnControlModified(); }

	CInfoDescription		*m_pDescription;
	mpcontrol_t				*m_pList;
	vgui::PanelListPanel	*m_pListPanel;
	CTFTextToolTip			*m_pToolTip;
	vgui::EditablePanel		*m_pToolTipEmbeddedPanel;
	bool					m_bCreatingControls;

	CPanelAnimationVarAliasType( int, m_iControlW, "control_w", "0", "proportional_int" );
	CPanelAnimationVarAliasType( int, m_iControlH, "control_h", "0", "proportional_int" );
	CPanelAnimationVarAliasType( int, m_iSliderW, "slider_w", "0", "proportional_int" );
	CPanelAnimationVarAliasType( int, m_iSliderH, "slider_h", "0", "proportional_int" );
};

#endif // TF_OPTIONS_ADVANCED_H
