//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef C_TF_WEAPON_BUILDER_H
#define C_TF_WEAPON_BUILDER_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_weaponbase.h"
#include "c_baseobject.h"

#define CTFWeaponBuilder C_TFWeaponBuilder
#define CTFWeaponSapper C_TFWeaponSapper

//=============================================================================
// Purpose: Client version of CWeaponBuiler
//=============================================================================
class C_TFWeaponBuilder : public C_TFWeaponBase
{
	DECLARE_CLASS( C_TFWeaponBuilder, C_TFWeaponBase );
public:
	DECLARE_CLIENTCLASS();
	DECLARE_PREDICTABLE();

	C_TFWeaponBuilder();
	~C_TFWeaponBuilder();

	void Redraw() override;

	void SecondaryAttack() override;

	virtual bool	IsPlacingObject( void );

	virtual const char *GetCurrentSelectionObjectName( void );

	const char *GetViewModel( int iViewModel ) const override;
	const char *GetWorldModel( void ) const override;

	bool Deploy( void ) override;
	void	PostDataUpdate( DataUpdateType_t type ) override;

	C_BaseObject	*GetPlacementModel( void ) { return m_hObjectBeingBuilt.Get(); }

	void UpdateAttachmentModels( void ) override;

	int GetSlot( void ) const override;
	int GetPosition( void ) const override;

	void SetupObjectSelectionSprite( void );

	CHudTexture const *GetSpriteActive( void ) const override;
	CHudTexture const *GetSpriteInactive( void ) const override;

	const char *GetPrintName( void ) const override;

	int	GetSubType( void ) override;

	bool CanBeSelected( void ) override;
	bool VisibleInWeaponSelection( void ) override;

	bool HasAmmo( void ) override;

	int		GetWeaponID( void ) const override			{ return TF_WEAPON_BUILDER; }

	int GetType( void ) { return m_iObjectType; }
	bool CanBuildObjectType( int iObjectType );

	Activity GetDrawActivity( void ) override;

	CStudioHdr *OnNewModel( void ) override;

	float		InternalGetEffectBarRechargeTime( void ) override { return 15.0; }
	int			GetEffectBarAmmo( void ) override { return TF_AMMO_GRENADES2; }
	float				GetProgress( void ) override { return GetEffectBarProgress(); }
	const char*			GetEffectLabelText( void ) override { return "#TF_Sapper"; }
	virtual bool		EffectMeterShouldFlash( void );

public:
	// Builder Data
	int			m_iBuildState;
	unsigned int m_iObjectType;
	unsigned int m_iObjectMode;
	float		m_flStartTime;
	float		m_flTotalTime;

	CHudTexture *m_pSelectionTextureActive;
	CHudTexture *m_pSelectionTextureInactive;

	// Our placement model
	CHandle<C_BaseObject>	m_hObjectBeingBuilt;

	int m_iValidBuildPoseParam;

	// Wheatly Data
	float m_flWheatleyTalkingUntil;

private:
	C_TFWeaponBuilder( const C_TFWeaponBuilder & );
	bool m_aBuildableObjectTypes[OBJ_LAST];
};


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class C_TFWeaponSapper : public C_TFWeaponBuilder, public ITFChargeUpWeapon
{
	DECLARE_CLASS( C_TFWeaponSapper, C_TFWeaponBuilder );
public:
	DECLARE_NETWORKCLASS();
	//DECLARE_PREDICTABLE();

	// ITFChargeUpWeapon
	bool CanCharge( void ) override				{ return GetChargeMaxTime() > 0; }
	float GetChargeBeginTime( void ) override	{ return m_flChargeBeginTime; }
	float GetChargeMaxTime( void ) override		{ float flChargeTime = 0; CALL_ATTRIB_HOOK_FLOAT( flChargeTime, sapper_deploy_time ); return flChargeTime; };

	const char *GetViewModel( int iViewModel ) const override;
	const char *GetWorldModel( void ) const override;

	bool IsWheatleyTalking( void ) { return gpGlobals->curtime <= m_flWheatleyTalkingUntil; }

	CNetworkVar( float, m_flChargeBeginTime );
};


#endif // C_TF_WEAPON_BUILDER_H
