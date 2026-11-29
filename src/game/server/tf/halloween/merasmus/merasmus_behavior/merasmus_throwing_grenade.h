//========= Copyright Valve Corporation, All rights reserved. ============//
//
//
//
//=============================================================================
#ifndef MERASMUS_ROCKET_H
#define MERASMUS_ROCKET_H

class CMerasmusThrowingGrenade : public Action< CMerasmus >
{
public:
	CMerasmusThrowingGrenade( CTFPlayer* pTarget );

	ActionResult< CMerasmus > OnStart( CMerasmus *me, Action< CMerasmus > *priorAction ) override;
	ActionResult< CMerasmus > Update( CMerasmus *me, float interval ) override;
	void					  OnEnd( CMerasmus *me, Action< CMerasmus > *nextAction ) override;

	const char *GetName( void ) const override	{ return "Rocket"; }		// return name of this action
private:
	CHandle< CTFPlayer > m_hTarget;
	CountdownTimer m_throwTimer;
	CountdownTimer m_releaseGrenadeTimer;

	PathFollower m_path;
};

#endif // MERASMUS_ROCKET_H
