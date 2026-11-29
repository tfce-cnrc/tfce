//========= Copyright Valve Corporation, All rights reserved. ============//
//
//
//
//=============================================================================
#ifndef ZOMBIE_SPAWN_H
#define ZOMBIE_SPAWN_H

//---------------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------------
class CZombieSpawn : public Action< CZombie >
{
public:
	ActionResult< CZombie >	OnStart( CZombie *me, Action< CZombie > *priorAction ) override;
	ActionResult< CZombie >	Update( CZombie *me, float interval ) override;

	const char *GetName( void ) const override	{ return "Spawn"; }		// return name of this action

private:
};

#endif // ZOMBIE_SPAWN_H
