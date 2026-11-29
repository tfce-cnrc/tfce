//========= Copyright Valve Corporation, All rights reserved. ============//
//
//
//
//=============================================================================
#ifndef TF_MERASMUS_ZAP_H
#define TF_MERASMUS_ZAP_H

#include "tf_gamerules.h"

class CMerasmusZap : public Action< CMerasmus >
{
public:
	ActionResult< CMerasmus > OnStart( CMerasmus *me, Action< CMerasmus > *priorAction ) override;
	ActionResult< CMerasmus > Update( CMerasmus *me, float interval ) override;

	const char *GetName( void ) const override	{ return "Zap!"; }		// return name of this action
private:
	enum SpellType_t
	{
		SPELL_FIRE,
		SPELL_LAUNCH,

		SPELL_COUNT
	};
	SpellType_t m_spellType;
	void PlayCastSound( CMerasmus* me ) const;

	CountdownTimer m_zapTimer;
};

#endif //TF_MERASMUS_ZAP_H
