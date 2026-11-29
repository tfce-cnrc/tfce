//========= Copyright Valve Corporation, All rights reserved. ============//
//
//
//
//=============================================================================
#ifndef MERASMUS_DYING_H
#define MERASMUS_DYING_H


//---------------------------------------------------------------------------------------------
class CMerasmusDying : public Action< CMerasmus >
{
public:
	ActionResult< CMerasmus >	OnStart( CMerasmus *me, Action< CMerasmus > *priorAction ) override;
	ActionResult< CMerasmus >	Update( CMerasmus *me, float interval ) override;
	const char *GetName( void ) const override	{ return "Dying"; }		// return name of this action
};


#endif // MERASMUS_DYING_H
