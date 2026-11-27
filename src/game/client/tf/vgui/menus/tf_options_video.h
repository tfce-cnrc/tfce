// Purpose: Video tab of the options page: display mode and graphics settings

#ifndef TF_OPTIONS_VIDEO_H
#define TF_OPTIONS_VIDEO_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_cvar_controls.h"

class CTFGenericConfirmDialog;

class CTFOptionsSubVideo : public CTFOptionsTab
{
	DECLARE_CLASS_SIMPLE( CTFOptionsSubVideo, CTFOptionsTab );

public:
	CTFOptionsSubVideo( vgui::Panel *pParent );
	~CTFOptionsSubVideo();

	virtual void	ApplySchemeSettings( vgui::IScheme *pScheme ) OVERRIDE;
	virtual void	OnResetData() OVERRIDE;
	virtual void	OnApplyChanges() OVERRIDE;
	virtual void	OnTick() OVERRIDE;

	// From the "keep these settings?" prompt after a display mode change
	void			OnKeepModeAnswered( bool bKeep );

private:
	MESSAGE_FUNC_PTR( OnTextChanged, "TextChanged", panel );

	struct SDisplayMode
	{
		int		m_nWidth;
		int		m_nHeight;
		bool	m_bWindowed;
		bool	m_bNoBorder;

		bool operator==( const SDisplayMode &other ) const
		{
			return m_nWidth == other.m_nWidth && m_nHeight == other.m_nHeight &&
				   m_bWindowed == other.m_bWindowed && m_bNoBorder == other.m_bNoBorder;
		}
	};

	struct SResolution
	{
		int		m_nWidth;
		int		m_nHeight;
	};

	SDisplayMode	GetCurrentMode() const;
	SDisplayMode	GetSelectedMode() const;
	void			SetMode( const SDisplayMode &mode );

	void			RebuildResolutions( int nWidth, int nHeight );

	// The prompt after a mode change reverts on its own after a while
	void			CloseKeepModePrompt();

	CTFCvarComboBox	*m_pAspectRatio;
	CTFCvarComboBox	*m_pResolution;
	CTFCvarComboBox	*m_pDisplayMode;
	CTFCvarComboBox	*m_pWaterDetail;
	CTFCvarComboBox	*m_pAntialiasing;
	CTFCvarComboBox	*m_pFiltering;

	CUtlVector< SResolution >	m_vecResolutions;	// rows of m_pResolution

	SDisplayMode	m_PreviousMode;
	float			m_flRevertTime;
	vgui::DHANDLE< CTFGenericConfirmDialog >	m_hKeepModePrompt;
};

#endif // TF_OPTIONS_VIDEO_H
