//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================

#ifndef ECON_ENTITY_H
#define ECON_ENTITY_H
#ifdef _WIN32
#pragma once
#endif

#include "ihasattributes.h"
#include "ihasowner.h"
#include "attribute_manager.h"
#include "econ_item_view.h"

#if defined( CLIENT_DLL )
#define CEconEntity				C_EconEntity
#define CBaseAttributableItem	C_BaseAttributableItem

// Additional attachments.
struct AttachedModelData_t
{
	const model_t *m_pModel;
	int m_iModelDisplayFlags;
};

#endif


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CEconEntity : public CBaseAnimating, public IHasAttributes
{
	DECLARE_CLASS( CEconEntity, CBaseAnimating );
public:
	DECLARE_NETWORKCLASS();
	DECLARE_DATADESC();
#ifdef GAME_DLL
	DECLARE_ENT_SCRIPTDESC();
#endif
	CEconEntity();
	~CEconEntity();

	void					InitializeAttributes( void );
	void					DebugDescribe( void );
	Activity				TranslateViewmodelHandActivity( Activity actBase );
	void			UpdateOnRemove( void ) override;

	CStudioHdr *	OnNewModel() override;

#if !defined( CLIENT_DLL )
	virtual void 			GiveTo( CBaseEntity *pOther ) {}
	void					OnOwnerClassChange( void );
	void					UpdateModelToClass( void );
	void					PlayAnimForPlaybackEvent( wearableanimplayback_t iPlayback );
	virtual int				CalculateVisibleClassFor( CBaseCombatCharacter *pPlayer );

#if defined(TF_DLL) || defined(TF_CLIENT_DLL)
	void					MarkAttachedEntityAsValidated() { m_bValidatedAttachedEntity = true; }
#endif // TF_DLL || TF_CLIENT_DLL

#else
	enum ParticleSystemState_t
	{
		PARTICLE_SYSTEM_STATE_NOT_VISIBLE, 
		PARTICLE_SYSTEM_STATE_VISIBLE,
		PARTICLE_SYSTEM_STATE_VISIBLE_VM
	};

	void			Release() override;
	void			SetDormant( bool bDormant ) override;
	void			OnPreDataChanged( DataUpdateType_t type ) override;
	void			OnDataChanged( DataUpdateType_t updateType ) override;
	virtual bool			ShouldShowToolTip( void	) { return true; }
	bool			InitializeAsClientEntity( const char *pszModelName, RenderGroup_t renderGroup ) override;
	bool			OnInternalDrawModel( ClientModelRenderInfo_t *pInfo ) override;
	IMaterial		*GetEconWeaponMaterialOverride( int iTeam ) OVERRIDE;
	void			FireEvent( const Vector& origin, const QAngle& angles, int event, const char *options ) override;
	virtual bool			OnFireEvent( C_BaseViewModel *pViewModel, const Vector& origin, const QAngle& angles, int event, const char *options );
	bool					InternalFireEvent( const Vector& origin, const QAngle& angles, int event, const char *options );

	// Custom flex controllers
	bool			UsesFlexDelayedWeights( void ) override;
	void			SetupWeights( const matrix3x4_t *pBoneToWorld, int nFlexWeightCount, float *pFlexWeights, float *pFlexDelayedWeights ) override;
	float					m_flFlexDelayTime;
	float *					m_flFlexDelayedWeight;
	int						m_cFlexDelayedWeight;

	// Custom particle attachments
	bool					HasCustomParticleSystems( void ) const;
	void					UpdateParticleSystems( void );
	virtual bool			ShouldDrawParticleSystems( void );
	void					SetParticleSystemsVisible( ParticleSystemState_t bVisible );
	void					UpdateSingleParticleSystem( bool bVisible, const attachedparticlesystem_t *pSystem, bool bIsUnusualEffect = false );
	virtual void			UpdateAttachmentModels( void );
	virtual bool			AttachmentModelsShouldBeVisible( void ) { return true; }
	void					GetEconParticleSystems( CUtlVector<const attachedparticlesystem_t *> *out_pvecParticleSystems, const attachedparticlesystem_t **out_ppUnusualSystem = NULL ) const;

	// Model swaping
	bool					ShouldDraw( void ) override;
	bool					ShouldHideForVisionFilterFlags( void );

	bool			IsTransparent( void ) OVERRIDE;

	// Viewmodel overriding
	virtual bool			ViewModel_IsTransparent( void );
	virtual bool			ViewModel_IsUsingFBTexture( void );
	virtual bool			IsOverridingViewmodel( void );
	virtual int				DrawOverriddenViewmodel( C_BaseViewModel *pViewmodel, int flags );

	// Attachments
	bool					WantsToOverrideViewmodelAttachments( void ) { return (m_hViewmodelAttachment != nullptr); }
	int				LookupAttachment( const char *pAttachmentName ) override;
	virtual bool			GetAttachment( const char *szName, Vector &absOrigin ) { return BaseClass::GetAttachment(szName,absOrigin); }
	virtual bool			GetAttachment( const char *szName, Vector &absOrigin, QAngle &absAngles ) { return BaseClass::GetAttachment(szName,absOrigin,absAngles); }
	bool			GetAttachment( int number, matrix3x4_t &matrix ) override;
	bool			GetAttachment( int number, Vector &origin ) override;
	bool			GetAttachment( int number, Vector &origin, QAngle &angles ) override;
	bool			GetAttachmentVelocity( int number, Vector &originVel, Quaternion &angleVel ) override;

	C_BaseAnimating			*GetViewmodelAttachment( void ) { return m_hViewmodelAttachment.Get(); }
	virtual void			ViewModelAttachmentBlending( CStudioHdr *hdr, Vector pos[], Quaternion q[], float currentTime, int boneMask ) {}

	void					SetWaitingToLoad( bool bWaiting );

	bool			ValidateEntityAttachedToPlayer( bool &bShouldRetry ) override;

	virtual void			SetMaterialOverride( int team, const char *pszMaterial );
	virtual void			SetMaterialOverride( int team, CMaterialReference &ref );

	// Deal with recording
	void GetToolRecordingState( KeyValues *msg ) override;

#endif

public:
	// IHasAttributes
	CAttributeManager			*GetAttributeManager( void ) override { return &m_AttributeManager; }
	CAttributeContainer			*GetAttributeContainer( void ) override { return &m_AttributeManager; }
	const CAttributeContainer	*GetAttributeContainer( void ) const { return &m_AttributeManager; }
	CBaseEntity					*GetAttributeOwner( void ) override { return GetOwnerEntity(); }
	CAttributeList				*GetAttributeList( void ) override { return m_AttributeManager.GetItem()->GetAttributeList(); }
	void				ReapplyProvision( void ) override;
	float						ScriptGetAttribute( const char *pName, float flFallbackValue );

	void AddAttribute( const char *pszAttributeName, float flVal, float flDuration )
	{
		const CEconItemAttributeDefinition *pDef = GetItemSchema()->GetAttributeDefinitionByNameOrWarn( pszAttributeName );
		if ( !pDef )
			return;

		GetAttributeList()->SetRuntimeAttributeValue( pDef, flVal );
		GetAttributeManager()->OnAttributeValuesChanged();
	}

	void RemoveAttribute( const char* pszAttribName )
	{
		const CEconItemAttributeDefinition *pDef = GetItemSchema()->GetAttributeDefinitionByNameOrWarn( pszAttribName );
		if ( !pDef )
			return;

		GetAttributeList()->RemoveAttribute( pDef );
		GetAttributeManager()->OnAttributeValuesChanged();
	}

	virtual bool			UpdateBodygroups( CBaseCombatCharacter* pOwner, int iState );

protected:
	virtual Activity		TranslateViewmodelHandActivityInternal( Activity actBase ) { return actBase; }
	
protected:
	CNetworkVarEmbedded(	CAttributeContainer, m_AttributeManager );

#if defined(TF_DLL) || defined(TF_CLIENT_DLL)
	CNetworkVar( bool, m_bValidatedAttachedEntity );
#endif // TF_DLL || TF_CLIENT_DLL

#ifdef CLIENT_DLL
	bool					m_bClientside;
	ParticleSystemState_t		m_nParticleSystemsCreated;
	CMaterialReference		m_MaterialOverrides[TEAM_VISUAL_SECTIONS];
	CHandle<C_BaseAnimating>	m_hViewmodelAttachment;
	int						m_iOldTeam;
	bool					m_bAttachmentDirty;
	int						m_nUnloadedModelIndex;
	int						m_iNumOwnerValidationRetries;
#endif

	bool					m_bHasParticleSystems;
	EHANDLE					m_hOldProvidee;

#ifdef GAME_DLL
	int						m_iOldOwnerClass; // Used to detect class changes on items that have per-class models
#endif

protected:
#ifdef CLIENT_DLL

public:

	CUtlVector<AttachedModelData_t> m_vecAttachedModels;

#endif // CLIENT_DLL
};

constexpr int ITEM_PICKUP_BOX_BLOAT		= 24;

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CBaseAttributableItem : public CEconEntity
{
	DECLARE_CLASS( CBaseAttributableItem, CEconEntity );
public:
	DECLARE_NETWORKCLASS();
	DECLARE_DATADESC();

	CBaseAttributableItem();
};

#if defined( CLIENT_DLL )
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class C_ViewmodelAttachmentModel : public C_BaseAnimating, public IHasOwner
{
	DECLARE_CLASS( C_ViewmodelAttachmentModel, C_BaseAnimating );
public:
	void SetOuter( CEconEntity *pOuter );
	CHandle<CEconEntity> GetOuter( void ) { return m_hOuter; }
	bool InitializeAsClientEntity( const char *pszModelName, RenderGroup_t renderGroup ) override;
	int  InternalDrawModel( int flags ) override;
	bool OnPostInternalDrawModel( ClientModelRenderInfo_t *pInfo ) override;
	void StandardBlendingRules( CStudioHdr *hdr, Vector pos[], Quaternion q[], float currentTime, int boneMask ) override;
	
	CBaseEntity	*GetOwnerViaInterface( void ) override { return GetOuter()->GetAttributeOwner(); }

	void FormatViewModelAttachment( int nAttachment, matrix3x4_t &attachmentToWorld ) override;

	int GetSkin( void ) override;

private:
	CHandle<CEconEntity>  m_hOuter;
	bool							m_bAlwaysFlip;
};
#endif // defined( CLIENT_DLL )

#endif // ECON_ENTITY_H
