//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef BASEVIEWMODEL_SHARED_H
#define BASEVIEWMODEL_SHARED_H
#ifdef _WIN32
#pragma once
#endif

#include "predictable_entity.h"
#include "utlvector.h"
#include "baseplayer_shared.h"
#include "shared_classnames.h"
#include "econ/ihasowner.h"

class CBaseCombatWeapon;
class CBaseCombatCharacter;
class CVGuiScreen;

#if defined( CLIENT_DLL )
#define CBaseViewModel C_BaseViewModel
#define CBaseCombatWeapon C_BaseCombatWeapon
#endif

constexpr int VIEWMODEL_INDEX_BITS = 1;

class CBaseViewModel : public CBaseAnimating, public IHasOwner
{
	DECLARE_CLASS( CBaseViewModel, CBaseAnimating );
public:

	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();

#if !defined( CLIENT_DLL )
	DECLARE_DATADESC();
#endif

							CBaseViewModel( void );
							~CBaseViewModel( void );


	bool IsViewable(void) { return false; }

	void					UpdateOnRemove( void ) override;

	// Weapon client handling
	virtual void			SendViewModelMatchingSequence( int sequence );
	virtual void			SetWeaponModel( const char *pszModelname, CBaseCombatWeapon *weapon );

	virtual void			CalcViewModelLag( Vector& origin, QAngle& angles, QAngle& original_angles );
	virtual void			CalcViewModelView( CBasePlayer *owner, const Vector& eyePosition, 
								const QAngle& eyeAngles );
	virtual void			AddViewModelBob( CBasePlayer *owner, Vector& eyePosition, QAngle& eyeAngles ) {};

	// Initializes the viewmodel for use							
	void					SetOwner( CBaseEntity *pEntity );
	void					SetIndex( int nIndex );
	// Returns which viewmodel it is
	int						ViewModelIndex( ) const;

	void			Precache( void ) override;

	void			Spawn( void ) override;

	virtual CBaseEntity *GetOwner( void ) { return m_hOwner; };

	virtual void			AddEffects( int nEffects );
	virtual void			RemoveEffects( int nEffects );

	void					SpawnControlPanels();
	void					DestroyControlPanels();
	void					SetControlPanelsActive( bool bState );
	void					ShowControlPanells( bool show );

	virtual CBaseCombatWeapon *GetOwningWeapon( void );
	
	CBaseEntity	*GetOwnerViaInterface( void ) override { return GetOwner(); }

	virtual bool			IsSelfAnimating()
	{
		return true;
	}

	Vector					m_vecLastFacing;

#if !defined( CLIENT_DLL )
	int				UpdateTransmitState( void ) override;
	int				ShouldTransmit( const CCheckTransmitInfo *pInfo ) override;
	void			SetTransmit( CCheckTransmitInfo *pInfo, bool bAlways ) override;
#else

	RenderGroup_t	GetRenderGroup() override;

	void			FireEvent( const Vector& origin, const QAngle& angles, int event, const char *options ) override;

	void			OnDataChanged( DataUpdateType_t updateType ) override;
	void			PostDataUpdate( DataUpdateType_t updateType ) override;

	bool			Interpolate( float currentTime ) override;

	bool			ShouldFlipViewModel() OVERRIDE;
	void					UpdateAnimationParity( void );

	void			ApplyBoneMatrixTransform( matrix3x4_t& transform ) override;

	bool			ShouldDraw() override;
	int				DrawModel( int flags ) override;
	int				InternalDrawModel( int flags ) override;
	int						DrawOverriddenViewmodel( int flags );
	int				GetFxBlend( void ) override;
	bool			IsTransparent( void ) override;
	bool			UsesPowerOfTwoFrameBufferTexture( void ) override;
	
	// Should this object cast shadows?
	ShadowType_t	ShadowCastType() override { return SHADOWS_NONE; }

	// Should this object receive shadows?
	bool			ShouldReceiveProjectedTextures( int flags ) override
	{
		return false;
	}

	// Add entity to visible view models list?
	void			AddEntity( void ) override;

	void			GetBoneControllers(float controllers[MAXSTUDIOBONECTRLS]) override;

	// See C_StudioModel's definition of this.
	void			UncorrectViewModelAttachment( Vector &vOrigin ) override;

	// (inherited from C_BaseAnimating)
	void			FormatViewModelAttachment( int nAttachment, matrix3x4_t &attachmentToWorld ) override;
	bool			IsViewModel() const override;
	
	CBaseCombatWeapon		*GetWeapon() const { return m_hWeapon.Get(); }

#ifdef CLIENT_DLL
	bool			ShouldResetSequenceOnNewModel( void ) override { return false; }

	// Attachments
	int				LookupAttachment( const char *pAttachmentName ) override;
	bool			GetAttachment( int number, matrix3x4_t &matrix ) override;
	bool			GetAttachment( int number, Vector &origin ) override;
	bool			GetAttachment( int number, Vector &origin, QAngle &angles ) override;
	bool			GetAttachmentVelocity( int number, Vector &originVel, Quaternion &angleVel ) override;
#endif

private:
	CBaseViewModel( const CBaseViewModel & ); // not defined, not accessible

#endif

private:
	CNetworkVar( int, m_nViewModelIndex );		// Which viewmodel is it?
	CNetworkHandle( CBaseEntity, m_hOwner );				// Player or AI carrying this weapon

	// soonest time Update will call WeaponIdle
	float					m_flTimeWeaponIdle;							

	Activity				m_Activity;

	// Used to force restart on client, only needs a few bits
	CNetworkVar( int, m_nAnimationParity );

	// Weapon art
	string_t				m_sVMName;			// View model of this weapon
	string_t				m_sAnimationPrefix;		// Prefix of the animations that should be used by the player carrying this weapon

#if defined( CLIENT_DLL )
	int						m_nOldAnimationParity;
#endif


	typedef CHandle< CBaseCombatWeapon > CBaseCombatWeaponHandle;
	CNetworkVar( CBaseCombatWeaponHandle, m_hWeapon );

	// Control panel
	typedef CHandle<CVGuiScreen>	ScreenHandle_t;
	CUtlVector<ScreenHandle_t>	m_hScreens;
};

#endif // BASEVIEWMODEL_SHARED_H
