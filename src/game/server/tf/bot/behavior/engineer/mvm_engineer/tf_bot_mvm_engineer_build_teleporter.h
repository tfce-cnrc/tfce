//========= Copyright Valve Corporation, All rights reserved. ============//
// Michael Booth, September 2012

#ifndef TF_BOT_MVM_ENGINEER_BUILD_TELEPORTER_H
#define TF_BOT_MVM_ENGINEER_BUILD_TELEPORTER_H

class CTFBotHintTeleporterExit;

class CTFBotMvMEngineerBuildTeleportExit : public Action< CTFBot >
{
public:
	CTFBotMvMEngineerBuildTeleportExit( CTFBotHintTeleporterExit *hint );

	ActionResult< CTFBot >	OnStart( CTFBot *me, Action< CTFBot > *priorAction ) override;
	ActionResult< CTFBot >	Update( CTFBot *me, float interval ) override;

	const char *GetName( void ) const override	{ return "MvMEngineerBuildTeleportExit"; };

private:
	CHandle< CTFBotHintTeleporterExit > m_teleporterBuildHint;

	CountdownTimer m_delayBuildTime;
	CountdownTimer m_repathTimer;
	PathFollower m_path;
};

#endif // TF_BOT_MVM_ENGINEER_BUILD_TELEPORTER_H
