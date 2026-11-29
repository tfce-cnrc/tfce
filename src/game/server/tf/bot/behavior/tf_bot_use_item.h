//========= Copyright Valve Corporation, All rights reserved. ============//
// tf_bot_use_item.h
// Equip and consume an item
// Michael Booth, July 2011

#ifndef TF_BOT_USE_ITEM_H
#define TF_BOT_USE_ITEM_H

class CTFBotUseItem : public Action< CTFBot >
{
public:
	CTFBotUseItem( CTFWeaponBase *item );
	virtual ~CTFBotUseItem() { }

	ActionResult< CTFBot >	OnStart( CTFBot *me, Action< CTFBot > *priorAction ) override;
	ActionResult< CTFBot >	Update( CTFBot *me, float interval ) override;
	void					OnEnd( CTFBot *me, Action< CTFBot > *nextAction ) override;

	const char *GetName( void ) const override	{ return "UseItem"; };

private:
	CHandle< CTFWeaponBase > m_item;
	CountdownTimer m_cooldownTimer;
};


#endif // TF_BOT_USE_ITEM_H
