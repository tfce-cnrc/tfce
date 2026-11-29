//========= Copyright Valve Corporation, All rights reserved. ============//
//
//
//
//=============================================================================
#ifndef MERASMUS_EMERGE_H
#define MERASMUS_EMERGE_H

//---------------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------------
class CMerasmusReveal : public Action< CMerasmus >
{
public:
	ActionResult< CMerasmus >	OnStart( CMerasmus *me, Action< CMerasmus > *priorAction ) override;
	ActionResult< CMerasmus >	Update( CMerasmus *me, float interval ) override;
	const char *GetName( void ) const override	{ return "Reveal"; }		// return name of this action
};


#endif // MERASMUS_EMERGE_H
