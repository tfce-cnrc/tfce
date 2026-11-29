//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================

#ifndef TF_VIEWRENDER_H
#define TF_VIEWRENDER_H
#ifdef _WIN32
#pragma once
#endif

#include "iviewrender.h"
#include "viewrender.h"

//-----------------------------------------------------------------------------
// Purpose: Implements the interview to view rendering for the client .dll
//-----------------------------------------------------------------------------
class CTFViewRender : public CViewRender
{
	DECLARE_CLASS( CTFViewRender, CViewRender );
public:
	CTFViewRender();

	void Init( void ) override;
	void Render2DEffectsPostHUD( const CViewSetup &view ) override;
};

#endif //TF_VIEWRENDER_H
