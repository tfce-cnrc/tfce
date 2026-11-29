//========= Copyright Valve Corporation, All rights reserved. ============//
//
//
//
//=============================================================================
#ifndef MERASMUS_DISGUISE_H
#define MERASMUS_DISGUISE_H

//---------------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------------
class CMerasmusDisguise : public Action< CMerasmus >
{
public:
	ActionResult< CMerasmus >	OnStart( CMerasmus *me, Action< CMerasmus > *priorAction ) override;
	ActionResult< CMerasmus >	Update( CMerasmus *me, float interval ) override;
	void OnEnd( CMerasmus *me, Action< CMerasmus > *nextAction ) override;
	const char *GetName( void ) const override	{ return "Disguise"; }		// return name of this action

private:
	void TryToDisguiseSpawn( CMerasmus *me );
	CountdownTimer m_findPropsFailTimer;
	CountdownTimer m_findSpawnPositionTime;
	bool m_bSpawnedProps;

	void RandomDisguiseTauntTimer();
	CountdownTimer m_disguiseTauntTimer;
	
	float m_flStartRegenTime;
	int m_nStartRegenHealth;
};


#endif // MERASMUS_DISGUISE_H
