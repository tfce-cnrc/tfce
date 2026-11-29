//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: VGUI panel which can play back video, in-engine
//
//=============================================================================

#ifndef TF_VGUI_VIDEO_H
#define TF_VGUI_VIDEO_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_video.h"

class CTFVideoPanel : public VideoPanel
{
	DECLARE_CLASS_SIMPLE( CTFVideoPanel, VideoPanel );
public:

	CTFVideoPanel( vgui::Panel *parent, const char *panelName );
	~CTFVideoPanel();

	void OnClose() override;
	void OnKeyCodePressed( vgui::KeyCode code ) override{}
	void ApplySettings( KeyValues *inResourceData ) override;
	
	void GetPanelPos( int &xpos, int &ypos ) override;
	virtual void Shutdown();

	float GetStartDelay(){ return m_flStartAnimDelay; }
	float GetEndDelay(){ return m_flEndAnimDelay; }

	bool BeginPlayback( const char *pFilename ) OVERRIDE;

protected:
	virtual void ReleaseVideo();
	void OnVideoOver() override;

private:
	float m_flStartAnimDelay;
	float m_flEndAnimDelay;
	bool m_bLoop;
};

#endif // TF_VGUI_VIDEO_H
