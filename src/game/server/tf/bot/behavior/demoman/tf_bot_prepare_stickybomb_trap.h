//========= Copyright Valve Corporation, All rights reserved. ============//
// tf_bot_prepare_stickybomb_trap.h
// Place stickybombs to create a deadly trap
// Michael Booth, July 2010

#ifndef TF_BOT_PREPARE_STICKYBOMB_TRAP_H
#define TF_BOT_PREPARE_STICKYBOMB_TRAP_H

class CTFBotPrepareStickybombTrap : public Action< CTFBot >
{
public:
	CTFBotPrepareStickybombTrap( void );
	virtual ~CTFBotPrepareStickybombTrap( );

	static bool IsPossible( CTFBot *me );	// Return true if this Action has what it needs to perform right now

	ActionResult< CTFBot >	OnStart( CTFBot *me, Action< CTFBot > *priorAction ) override;
	ActionResult< CTFBot >	Update( CTFBot *me, float interval ) override;
	void					OnEnd( CTFBot *me, Action< CTFBot > *nextAction ) override;

	ActionResult< CTFBot >	OnSuspend( CTFBot *me, Action< CTFBot > *interruptingAction ) override;

	EventDesiredResult< CTFBot > OnInjured( CTFBot *me, const CTakeDamageInfo &info ) override;

	QueryResultType			ShouldAttack( const INextBot *me, const CKnownEntity *them ) const override;	// should we attack "them"?

	const char *GetName( void ) const override	{ return "PrepareStickybombTrap"; };

	struct BombTargetArea
	{
		CTFNavArea *m_area;
		int m_count;
	};

private:
	bool m_isFullReloadNeeded;

	CTFNavArea *m_myArea;

	CUtlVector< BombTargetArea > m_bombTargetAreaVector;
	void InitBombTargetAreas( CTFBot *me );
	CountdownTimer m_launchWaitTimer;
};

#endif // TF_BOT_PREPARE_STICKYBOMB_TRAP_H
