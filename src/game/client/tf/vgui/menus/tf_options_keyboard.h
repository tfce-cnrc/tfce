// Purpose: Keyboard tab of the options page: key bindings for the actions
//          listed in scripts/kb_act.lst

#ifndef TF_OPTIONS_KEYBOARD_H
#define TF_OPTIONS_KEYBOARD_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_cvar_controls.h"
#include "inputsystem/ButtonCode.h"

namespace vgui
{
	class SectionedListPanel;
}

class CTFOptionsSubKeyboard : public CTFOptionsTab
{
	DECLARE_CLASS_SIMPLE( CTFOptionsSubKeyboard, CTFOptionsTab );

public:
	CTFOptionsSubKeyboard( vgui::Panel *pParent );

	virtual void	ApplySchemeSettings( vgui::IScheme *pScheme ) OVERRIDE;
	virtual void	OnResetData() OVERRIDE;
	virtual void	OnApplyChanges() OVERRIDE;
	virtual void	OnPageCancel() OVERRIDE;
	virtual void	OnPageHide() OVERRIDE;
	virtual void	OnCommand( const char *pszCommand ) OVERRIDE;
	virtual void	OnTick() OVERRIDE;

private:
	MESSAGE_FUNC_INT( OnRowDoubleLeftClick, "RowDoubleLeftClick", itemID );
	MESSAGE_FUNC_INT( OnRowSelected, "RowSelected", itemID );

	struct SAction
	{
		CUtlString	m_strBinding;		// console command, e.g. "+forward"
		CUtlString	m_strDescription;	// localization token
		CUtlString	m_strKey;			// key shown, "" when unbound
		CUtlString	m_strAppliedKey;	// key bound in the engine
		int			m_nSection;
		int			m_nItemID;
	};

	void			LoadActions();
	void			BuildList();
	void			ReadCurrentBindings();
	void			UseDefaultBindings();

	int				FindActionByBinding( const char *pszBinding ) const;
	int				FindActionByItem( int nItemID ) const;
	int				GetSelectedAction() const;

	void			SetActionKey( int nAction, const char *pszKey );
	void			UpdateRow( int nAction );
	void			UpdateButtons();

	void			StartCapture();
	void			FinishCapture( ButtonCode_t code );
	void			CancelCapture();

	vgui::SectionedListPanel	*m_pKeyList;
	CUtlVector< SAction >		m_vecActions;
	CUtlVector< CUtlString >	m_vecSections;
	int							m_nCaptureAction;
	bool						m_bListBuilt;
};

#endif // TF_OPTIONS_KEYBOARD_H
