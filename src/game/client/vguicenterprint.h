//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $Workfile:     $
// $Date:         $
// $NoKeywords: $
//=============================================================================//
#if !defined( VGUICENTERPRINT_H )
#define VGUICENTERPRINT_H
#ifdef _WIN32
#pragma once
#endif

#include "ivguicenterprint.h"
#include <vgui/VGUI.h>

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
namespace vgui
{
class Panel;
}

class CCenterStringLabel;
class CCenterPrint : public ICenterPrint
{
private:
	CCenterStringLabel	*vguiCenterString;

public:
						CCenterPrint( void );

	virtual void		Create( vgui::VPANEL parent );
	virtual void		Destroy( void );
	
	void		SetTextColor( int r, int g, int b, int a ) override;
	void		Print( char *text ) override;
	void		Print( wchar_t *text ) override;
	void		ColorPrint( int r, int g, int b, int a, char *text ) override;
	void		ColorPrint( int r, int g, int b, int a, wchar_t *text ) override;
	void		Clear( void ) override;
};

extern CCenterPrint *internalCenterPrint;

#endif // VGUICENTERPRINT_H
