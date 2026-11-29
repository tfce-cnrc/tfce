//========= Copyright Valve Corporation, All rights reserved. ============//
//
//
//
//=============================================================================
#ifndef MERASMUS_TRICK_OR_TREAT_PROP_H
#define MERASMUS_TRICK_OR_TREAT_PROP_H

DECLARE_AUTO_LIST( ITFMerasmusTrickOrTreatProp );

class CTFMerasmusTrickOrTreatProp : public CBaseAnimating, public ITFMerasmusTrickOrTreatProp
{
	DECLARE_CLASS( CTFMerasmusTrickOrTreatProp, CBaseAnimating );

public:
	CTFMerasmusTrickOrTreatProp();
	~CTFMerasmusTrickOrTreatProp() {}

	void	Spawn( void ) override;
	void	Event_Killed( const CTakeDamageInfo &info ) override;
	int		OnTakeDamage( const CTakeDamageInfo &info ) override;
	void	Touch( CBaseEntity *pOther ) override;
	bool	IsProjectileCollisionTarget( void ) const OVERRIDE { return true; }

	static CTFMerasmusTrickOrTreatProp* Create( const Vector& vPosition, const QAngle& qAngles );

private:
	void SpawnTrickOrTreatItem();
};

#endif // MERASMUS_TRICK_OR_TREAT_PROP_H
