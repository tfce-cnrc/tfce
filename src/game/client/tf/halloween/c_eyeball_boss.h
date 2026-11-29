//========= Copyright Valve Corporation, All rights reserved. ============//
#ifndef C_EYEBALL_BOSS_H
#define C_EYEBALL_BOSS_H

#include "c_ai_basenpc.h"

constexpr int EYEBALL_ANGRY	= 2;
constexpr int EYEBALL_GRUMPY	= 1;
constexpr int EYEBALL_CALM	= 0;

//--------------------------------------------------------------------------------------------------------
/**
 * The client-side implementation of the Halloween Eyeball Boss
 */
class C_EyeballBoss : public C_NextBotCombatCharacter
{
public:
	DECLARE_CLASS( C_EyeballBoss, C_NextBotCombatCharacter );
	DECLARE_CLIENTCLASS();

	C_EyeballBoss();
	virtual ~C_EyeballBoss();

	void Spawn( void ) override;
	void OnPreDataChanged( DataUpdateType_t updateType ) override;
	void OnDataChanged( DataUpdateType_t updateType ) override;
	bool IsNextBot() override { return true; }

	void FireEvent( const Vector& origin, const QAngle& angles, int event, const char *options ) override;
	void ClientThink() override;
	void SetDormant( bool bDormant ) override;

	QAngle const &GetRenderAngles( void ) override;
	int	InternalDrawModel( int flags ) override;

private:
	C_EyeballBoss( const C_EyeballBoss & );				// not defined, not accessible

	Vector m_lookAtSpot;
	int m_attitude;
	int m_priorAttitude;

	QAngle m_myAngles;

	int m_leftRightPoseParameter;
	int m_upDownPoseParameter;

	HPARTICLEFFECT		m_ghostEffect;

	HPARTICLEFFECT		m_auraEffect;

	CMaterialReference	m_InvulnerableMaterial;
};

#endif // C_EYEBALL_BOSS_H
