//========= Copyright Valve Corporation, All rights reserved. ============//
// tf_bot_mvm_deploy_bomb.h
// Set us up the bomb!

#ifndef TF_BOT_MVM_DEPLOY_BOMB_H
#define TF_BOT_MVM_DEPLOY_BOMB_H

//-----------------------------------------------------------------------------
class CTFBotMvMDeployBomb : public Action< CTFBot >
{
public:
	ActionResult< CTFBot >	OnStart( CTFBot *me, Action< CTFBot > *priorAction ) override;
	ActionResult< CTFBot >	Update( CTFBot *me, float interval ) override;
	void					OnEnd( CTFBot *me, Action< CTFBot > *nextAction ) override;

	EventDesiredResult< CTFBot >	OnContact( CTFBot *me, CBaseEntity *other, CGameTrace *result ) override;
	QueryResultType					ShouldAttack( const INextBot *me, const CKnownEntity *them ) const override;

	const char *GetName( void ) const override	{ return "MvMDeployBomb"; };

private:
	CountdownTimer m_timer;
	Vector m_anchorPos;
};


#endif // TF_BOT_MVM_DEPLOY_BOMB_H
