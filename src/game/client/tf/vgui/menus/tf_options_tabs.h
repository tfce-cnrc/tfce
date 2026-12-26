// Purpose: Mouse, Audio, Voice and Multiplayer tabs of the options page.
//          Most of their controls are cvar-bound and laid out in .res files;
//          these classes handle the settings that don't map onto one cvar.

#ifndef TF_OPTIONS_TABS_H
#define TF_OPTIONS_TABS_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_cvar_controls.h"
#include "tf_native_file_dialog.h"
#include "ivoicetweak.h"

class CTFCvarCheckButton;
class CTFCvarComboBox;
class CTFCrosshairPreview;

namespace vgui
{
	class Slider;
	class ImagePanel;
	class ComboBox;
	class ContinuousProgressBar;
	class FileOpenDialog;
}

//-----------------------------------------------------------------------------
// Purpose: Mouse and joystick
//-----------------------------------------------------------------------------
class CTFOptionsSubMouse : public CTFOptionsTab
{
	DECLARE_CLASS_SIMPLE( CTFOptionsSubMouse, CTFOptionsTab );

public:
	CTFOptionsSubMouse( vgui::Panel *pParent );

	void	ApplySchemeSettings( vgui::IScheme *pScheme ) OVERRIDE;
	void	OnResetData() OVERRIDE;
	void	OnApplyChanges() OVERRIDE;

private:
	// Invert is the sign of m_pitch, so it isn't a plain on/off cvar
	CTFCvarCheckButton	*m_pReverseMouse;
};

//-----------------------------------------------------------------------------
// Purpose: Volumes, speakers, sound quality and captions
//-----------------------------------------------------------------------------
class CTFOptionsSubAudio : public CTFOptionsTab
{
	DECLARE_CLASS_SIMPLE( CTFOptionsSubAudio, CTFOptionsTab );

public:
	CTFOptionsSubAudio( vgui::Panel *pParent );

	void	ApplySchemeSettings( vgui::IScheme *pScheme ) OVERRIDE;
	void	OnResetData() OVERRIDE;
	void	OnApplyChanges() OVERRIDE;

private:
	// Sound quality sets snd_pitchquality and dsp_slow_cpu together;
	// captions set closecaption and cc_subtitles together
	CTFCvarComboBox	*m_pSoundQuality;
	CTFCvarComboBox	*m_pCaptions;
};

//-----------------------------------------------------------------------------
// Purpose: Voice chat and microphone test
//-----------------------------------------------------------------------------
class CTFOptionsSubVoice : public CTFOptionsTab
{
	DECLARE_CLASS_SIMPLE( CTFOptionsSubVoice, CTFOptionsTab );

public:
	CTFOptionsSubVoice( vgui::Panel *pParent );
	~CTFOptionsSubVoice();

	void	ApplySchemeSettings( vgui::IScheme *pScheme ) OVERRIDE;
	void	OnResetData() OVERRIDE;
	void	OnApplyChanges() OVERRIDE;
	void	OnPageCancel() OVERRIDE;
	void	OnPageHide() OVERRIDE;
	void	OnCommand( const char *pszCommand ) OVERRIDE;
	void	OnTick() OVERRIDE;

protected:
	void	OnSliderMoved( vgui::Panel *pSlider ) OVERRIDE;

private:
	void			StartMicTest();
	void			EndMicTest();

	IVoiceTweak		*m_pVoiceTweak;
	bool			m_bTestingMic;

	// Microphone level and boost belong to the engine's voice tweak API,
	// not to cvars
	vgui::Slider	*m_pMicVolume;
	CTFCvarCheckButton	*m_pMicBoost;
	vgui::ContinuousProgressBar	*m_pMicMeter;
	vgui::Button	*m_pTestMicButton;
	float			m_flStartMicVolume;
	bool			m_bStartMicBoost;
};

//-----------------------------------------------------------------------------
// Purpose: Crosshair, spray and download settings
//-----------------------------------------------------------------------------
class CTFOptionsSubMultiplayer : public CTFOptionsTab
{
	DECLARE_CLASS_SIMPLE( CTFOptionsSubMultiplayer, CTFOptionsTab );

public:
	CTFOptionsSubMultiplayer( vgui::Panel *pParent );

	void	ApplySchemeSettings( vgui::IScheme *pScheme ) OVERRIDE;
	void	OnResetData() OVERRIDE;
	void	OnApplyChanges() OVERRIDE;
	void	OnCommand( const char *pszCommand ) OVERRIDE;
	void	OnTick() OVERRIDE;
	void	OnPageHide() OVERRIDE;
	void	OnPageCancel() OVERRIDE;

protected:
	void	OnSliderMoved( vgui::Panel *pSlider ) OVERRIDE;

private:
	MESSAGE_FUNC_PTR( OnTextChanged, "TextChanged", panel );
	MESSAGE_FUNC_CHARPTR( OnFileSelected, "FileSelected", fullpath );

	void			RefreshCrosshairList();
	void			UpdateCrosshairPreview();
	void			UpdateCrosshairPreviewStyle();
	float			GetSliderValue( const char *pszSlider, float flDefault );

	void			OpenImportDialog();
	void			OpenFallbackImportDialog();
	void			CloseImportDialog();
	void			RefreshSprayList( const char *pszSelect );
	void			UpdateSprayPreview();
	const char		*GetSelectedSpray();

	CTFCvarComboBox		*m_pCrosshairList;
	CTFCrosshairPreview	*m_pCrosshairPreview;

	vgui::ComboBox		*m_pSprayList;
	vgui::ImagePanel	*m_pSprayPreview;
	CUtlVector< CUtlString >	m_vecSprays;
	CUtlString			m_strStartSpray;
	bool				m_bRefreshing;
	CTFNativeFileDialog	m_NativeImportDialog;
	vgui::DHANDLE< vgui::FileOpenDialog >	m_hImportDialog;	// Used when the system has no dialog
};

#endif // TF_OPTIONS_TABS_H
