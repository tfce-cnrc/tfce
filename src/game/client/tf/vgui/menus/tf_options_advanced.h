// Purpose: "Advanced" tab of the options page: the scripted list of TF options
//          described by cfg/user_default.scr (formerly the Advanced Options
//          popup)

#ifndef TF_OPTIONS_ADVANCED_H
#define TF_OPTIONS_ADVANCED_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_script_options.h"

class CTFOptionsSubAdvanced : public CTFScriptOptionsTab
{
	DECLARE_CLASS_SIMPLE( CTFOptionsSubAdvanced, CTFScriptOptionsTab );

public:
	CTFOptionsSubAdvanced( vgui::Panel *pParent );
	~CTFOptionsSubAdvanced();

	virtual void	OnResetData() OVERRIDE;
	virtual void	OnApplyChanges() OVERRIDE;
	virtual void	OnCommand( const char *pszCommand ) OVERRIDE;

protected:
	virtual void	OnCreatingControls() OVERRIDE;

private:
	CInfoDescription	*m_pDescription;
};

#endif // TF_OPTIONS_ADVANCED_H
