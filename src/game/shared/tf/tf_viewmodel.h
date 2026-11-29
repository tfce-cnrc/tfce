//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef TF_VIEWMODEL_H
#define TF_VIEWMODEL_H
#ifdef _WIN32
#pragma once
#endif

#include "predictable_entity.h"
#include "utlvector.h"
#include "baseplayer_shared.h"
#include "shared_classnames.h"
#include "tf_weaponbase.h"

#if defined( CLIENT_DLL )
#include "c_baseanimating.h"
#define CTFViewModel C_TFViewModel
#endif

class CTFViewModel : public CBaseViewModel
{
	DECLARE_CLASS( CTFViewModel, CBaseViewModel );
public:

	DECLARE_NETWORKCLASS();

	CTFViewModel( void );
	virtual ~CTFViewModel( void );

	void CalcViewModelLag( Vector& origin, QAngle& angles, QAngle& original_angles ) override;
	void CalcViewModelView( CBasePlayer *owner, const Vector& eyePosition, const QAngle& eyeAngles ) override;
	void AddViewModelBob( CBasePlayer *owner, Vector& eyePosition, QAngle& eyeAngles ) override;

#if defined( CLIENT_DLL )
	bool ShouldPredict( void ) override
	{
		if ( GetOwner() && GetOwner() == C_BasePlayer::GetLocalPlayer() )
			return true;

		return BaseClass::ShouldPredict();
	}

	void StandardBlendingRules( CStudioHdr *hdr, Vector pos[], Quaternion q[], float currentTime, int boneMask ) override;
	void ProcessMuzzleFlashEvent( void ) override;

	int GetSkin() override;
	BobState_t	&GetBobState() { return m_BobState; }

	int DrawModel( int flags ) override;
	bool OnInternalDrawModel( ClientModelRenderInfo_t *pInfo ) OVERRIDE;
	bool OnPostInternalDrawModel( ClientModelRenderInfo_t *pInfo ) override;

	const char* ModifyEventParticles( const char* token ) override;
#endif

	bool m_bBodygroupsDirty;

private:
	void RecalculatePlayerBodygroups();

#if defined( CLIENT_DLL )

	// This is used to lag the angles.
	CInterpolatedVar<QAngle> m_LagAnglesHistory;
	QAngle m_vLagAngles;
	BobState_t		m_BobState;		// view model head bob state

	CTFViewModel( const CTFViewModel & ); // not defined, not accessible

	QAngle m_vLoweredWeaponOffset;

#endif
};

#endif // TF_VIEWMODEL_H
