//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#include "cbase.h"

#include "tf_dropped_weapon.h"

#ifdef CLIENT_DLL
#include "c_tf_player.h"
#include "model_types.h"
#endif // CLIENT_DLL

#ifdef GAME_DLL
#include "tf_player.h"
#include "tf_weaponbase.h"
#include "tf_weapon_medigun.h"
#include "tf_gamerules.h"
#endif // GAME_DLL


#ifdef GAME_DLL
ConVar tf_dropped_weapon_lifetime( "tf_dropped_weapon_lifetime", "30", FCVAR_CHEAT ); 

EXTERN_SEND_TABLE( DT_ScriptCreatedItem );

LINK_ENTITY_TO_CLASS( tf_dropped_weapon, CTFDroppedWeapon );

PRECACHE_REGISTER( tf_dropped_weapon );
#else
EXTERN_RECV_TABLE( DT_ScriptCreatedItem );
#endif

IMPLEMENT_NETWORKCLASS_ALIASED( TFDroppedWeapon, DT_TFDroppedWeapon );

BEGIN_NETWORK_TABLE( CTFDroppedWeapon, DT_TFDroppedWeapon )
#if !defined( CLIENT_DLL )
	SendPropDataTable( SENDINFO_DT(m_Item), &REFERENCE_SEND_TABLE(DT_ScriptCreatedItem) ),
	SendPropFloat( SENDINFO( m_flChargeLevel ) ),
#else
	RecvPropDataTable( RECVINFO_DT(m_Item), 0, &REFERENCE_RECV_TABLE(DT_ScriptCreatedItem) ),
	RecvPropFloat( RECVINFO( m_flChargeLevel ) ),
#endif
END_NETWORK_TABLE()

IMPLEMENT_AUTO_LIST( IDroppedWeaponAutoList );

//-----------------------------------------------------------------------------
CTFDroppedWeapon::CTFDroppedWeapon()
{
#ifdef CLIENT_DLL
	m_flOldChargeLevel = 0.f;
#endif // CLIENT_DLL

	m_flChargeLevel.Set( 0.f );
}

//-----------------------------------------------------------------------------
CTFDroppedWeapon::~CTFDroppedWeapon()
{
}

//-----------------------------------------------------------------------------
void CTFDroppedWeapon::Spawn()
{
#ifdef GAME_DLL
	SetModel( STRING( GetModelName() ) );

	SetMoveType( MOVETYPE_FLYGRAVITY );
	SetSolid( SOLID_BBOX );
	SetBlocksLOS( false );
	AddEFlags( EFL_NO_ROTORWASH_PUSH );

	// This will make them not collide with the player, but will collide
	// against other items + weapons
	SetCollisionGroup( COLLISION_GROUP_DEBRIS );
	CollisionProp()->UseTriggerBounds( true, ITEM_PICKUP_BOX_BLOAT );

	// Create the object in the physics system
	int nSolidFlags = GetSolidFlags() | FSOLID_NOT_STANDABLE;

	if ( VPhysicsInitNormal( SOLID_VPHYSICS, nSolidFlags, false ) == nullptr )
	{
		SetSolid( SOLID_BBOX );
		AddSolidFlags( nSolidFlags );

		// If it's not physical, drop it to the floor
		if ( UTIL_DropToFloor( this, MASK_SOLID ) == 0 )
		{
			Warning( "Item %s fell out of level at %f,%f,%f\n", GetClassname(), GetAbsOrigin().x, GetAbsOrigin().y, GetAbsOrigin().z);
			UTIL_Remove( this );
			return;
		}
	}

#endif // GAME_DLL
	BaseClass::Spawn();

#ifdef GAME_DLL
	SetContextThink( &CTFDroppedWeapon::SUB_Remove, gpGlobals->curtime + tf_dropped_weapon_lifetime.GetFloat(), "RemoveThink" );
#endif // GAME_DLL
}


#ifdef CLIENT_DLL
//-----------------------------------------------------------------------------
void CTFDroppedWeapon::OnPreDataChanged( DataUpdateType_t updateType )
{
	BaseClass::OnPreDataChanged( updateType );

	m_flOldChargeLevel = m_flChargeLevel;
}

//-----------------------------------------------------------------------------
void CTFDroppedWeapon::OnDataChanged( DataUpdateType_t updateType )
{
	BaseClass::OnDataChanged( updateType );

	if ( updateType == DATA_UPDATE_CREATED )
	{
		if ( m_Item.GetItemID() != INVALID_ITEM_ID )
		{
			// Normal Attached models (ie festive lights)
			const CEconItemDefinition *pItemDef = m_Item.GetItemDefinition();
			if ( pItemDef )
			{
				// Update the state of additional model attachments
				m_vecAttachedModels.Purge();
				int iTeamNumber = m_Item.GetTeamNumber();
				int iAttachedModels = pItemDef->GetNumAttachedModels( iTeamNumber );
				for ( int i = 0; i < iAttachedModels; i++ )
				{
					attachedmodel_t	*pModel = pItemDef->GetAttachedModelData( iTeamNumber, i );

					int iModelIndex = modelinfo->GetModelIndex( pModel->m_pszModelName );
					if ( iModelIndex >= 0 )
					{
						AttachedModelData_t attachedModelData;
						attachedModelData.m_pModel = modelinfo->GetModel( iModelIndex );
						attachedModelData.m_iModelDisplayFlags = pModel->m_iModelDisplayFlags;
						m_vecAttachedModels.AddToTail( attachedModelData );
					}
				}

				// Festive
				{
					static CSchemaAttributeDefHandle pAttr_is_festivized( "is_festivized" );
					if ( pAttr_is_festivized && m_Item.FindAttribute( pAttr_is_festivized ) )
					{
						int iAttachedFestiveModels = pItemDef->GetNumAttachedModelsFestivized( iTeamNumber );
						if ( iAttachedFestiveModels )
						{

							for ( int i = 0; i < iAttachedFestiveModels; i++ )
							{
								attachedmodel_t	*pModel = pItemDef->GetAttachedModelDataFestivized( iTeamNumber, i );

								int iModelIndex = modelinfo->GetModelIndex( pModel->m_pszModelName );
								if ( iModelIndex >= 0 )
								{
									AttachedModelData_t attachedModelData;
									attachedModelData.m_pModel = modelinfo->GetModel( iModelIndex );
									attachedModelData.m_iModelDisplayFlags = pModel->m_iModelDisplayFlags;
									m_vecAttachedModels.AddToTail( attachedModelData );
								}

							}
						}
					}
				}
			}
		}
	}

	if ( m_flOldChargeLevel != m_flChargeLevel )
	{
		float flRem = fmod( m_flChargeLevel, 0.1f );
		if ( flRem < 0.01f )
		{
			ParticleProp()->Create( "drain_effect", PATTACH_POINT_FOLLOW, LookupAttachment( "muzzle" ) );
			EmitSound( "Medigun.DrainCharge" );
		}
	}
}

//-----------------------------------------------------------------------------
void CTFDroppedWeapon::ModifyEmitSoundParams( EmitSound_t &params )
{
	params.m_nPitch = RemapVal( m_flChargeLevel, 0.f, 1.f, 90, 180 );
	params.m_nFlags |= SND_CHANGE_PITCH;
}

//-----------------------------------------------------------------------------
bool CTFDroppedWeapon::OnInternalDrawModel( ClientModelRenderInfo_t *pInfo )
{
	if ( !BaseClass::OnInternalDrawModel( pInfo ) )
		return false;

	// This flag says we should turn off the material overrides for attachments. 
	IMaterial* pMaterialOverride = nullptr;
	OverrideType_t nMaterialOverrideType = OVERRIDE_NORMAL;

	if ( ( pInfo->flags & STUDIO_NO_OVERRIDE_FOR_ATTACH ) != 0 )
	{
		modelrender->GetMaterialOverride( &pMaterialOverride, &nMaterialOverrideType );
		modelrender->ForcedMaterialOverride( nullptr, nMaterialOverrideType );
	}

	// Draw Attached Models
	// Draw our attached models as well
	for ( int i = 0; i < m_vecAttachedModels.Size(); i++ )
	{
		const AttachedModelData_t& attachedModel = m_vecAttachedModels[i];

		if ( attachedModel.m_pModel && ( attachedModel.m_iModelDisplayFlags & kAttachedModelDisplayFlag_WorldModel ) )
		{
			ClientModelRenderInfo_t infoAttached = *pInfo;

			infoAttached.pRenderable = this;
			infoAttached.instance = MODEL_INSTANCE_INVALID;
			infoAttached.entity_index = this->index;
			infoAttached.pModel = attachedModel.m_pModel;

			infoAttached.pModelToWorld = &infoAttached.modelToWorld;

			// Turns the origin + angles into a matrix
			AngleMatrix( infoAttached.angles, infoAttached.origin, infoAttached.modelToWorld );

			DrawModelState_t state;
			matrix3x4_t *pBoneToWorld;
			bool bMarkAsDrawn = modelrender->DrawModelSetup( infoAttached, &state, nullptr, &pBoneToWorld );
			DoInternalDrawModel( &infoAttached, ( bMarkAsDrawn && ( infoAttached.flags & STUDIO_RENDER ) ) ? &state : nullptr, pBoneToWorld );
		}
	}

	if ( pMaterialOverride != nullptr )
	{
		modelrender->ForcedMaterialOverride( pMaterialOverride, nMaterialOverrideType );
	}

	return true;
}
//-----------------------------------------------------------------------------
// Purpose: Get an econ material override for the given team.
// Returns: NULL if there is no override. 
//-----------------------------------------------------------------------------
IMaterial *CTFDroppedWeapon::GetEconWeaponMaterialOverride( int iTeam )
{
	CEconItemView *pItemView = GetItem();
	if ( !pItemView )
		return nullptr;

	return pItemView->GetMaterialOverride( iTeam );
}

#endif // CLIENT_DLL

#ifdef GAME_DLL
#define MAX_DROPPED_WEAPON_COUNT	32
//-----------------------------------------------------------------------------
CTFDroppedWeapon *CTFDroppedWeapon::Create( CTFPlayer *pLastOwner, const Vector &vecOrigin, const QAngle &vecAngles, const char *pszModelName, const CEconItemView *pItem )
{
	// don't drop weapon in MVM
	if ( TFGameRules()->IsMannVsMachineMode() )
		return nullptr;

	int nNumRemoved = 0;

	// make sure we clean up the same item that was dropped before dropping a new one
	for ( int i=0; i<CTFDroppedWeapon::AutoList().Count(); ++i )
	{
		CTFDroppedWeapon *pDroppedWeapon = static_cast< CTFDroppedWeapon* >( CTFDroppedWeapon::AutoList()[i] );
		if ( pDroppedWeapon->m_Item.GetItemID() == pItem->GetItemID() && pDroppedWeapon->m_Item.GetItemDefIndex() == pItem->GetItemDefIndex() && pDroppedWeapon->m_hPlayer.Get() == pLastOwner )
		{
			UTIL_Remove( pDroppedWeapon );
			nNumRemoved++;
		}
	}

	// if we're still going over max dropped weapon count, remove more items
	int nNumToRemove = CTFDroppedWeapon::AutoList().Count() - nNumRemoved - MAX_DROPPED_WEAPON_COUNT;
	for ( int i=0; i<CTFDroppedWeapon::AutoList().Count() && nNumToRemove > 0; ++i )
	{
		CTFDroppedWeapon *pDroppedWeapon = static_cast< CTFDroppedWeapon* >( CTFDroppedWeapon::AutoList()[i] );

		// skip item that we already marked for deletion
		if ( pDroppedWeapon->IsMarkedForDeletion() )
			continue;

		UTIL_Remove( pDroppedWeapon );
		nNumToRemove--;
	}

	CTFDroppedWeapon *pDroppedWeapon = static_cast<CTFDroppedWeapon*>( CBaseAnimating::CreateNoSpawn( "tf_dropped_weapon", vecOrigin, vecAngles ) );
	if ( pDroppedWeapon )
	{
		pDroppedWeapon->SetModelName( AllocPooledString( pszModelName ) );
		pDroppedWeapon->SetItem( pItem );
		DispatchSpawn( pDroppedWeapon );
	}

	return pDroppedWeapon;
}

//-----------------------------------------------------------------------------
void CTFDroppedWeapon::InitDroppedWeapon( CTFPlayer *pPlayer, CTFWeaponBase *pWeapon, bool bIsSuicide /*= false*/ )
{
	m_hPlayer = pPlayer;

	// Calculate the initial impulse on the weapon.
	Vector vecRight, vecUp;
	AngleVectors( EyeAngles(), nullptr, &vecRight, &vecUp );
	Vector vecImpulse( 0.0f, 0.0f, 0.0f );
	vecImpulse += vecUp * random->RandomFloat( -0.25, 0.25 );
	vecImpulse += vecRight * random->RandomFloat( -0.25, 0.25 );
	VectorNormalize( vecImpulse );
	vecImpulse *= random->RandomFloat( 100.f, 150.f );
	vecImpulse += GetAbsVelocity();

	if ( VPhysicsGetObject() )
	{
		// We can probably remove this when the mass on the weapons is correct!
		VPhysicsGetObject()->SetMass( 25.0f );
		AngularImpulse angImpulse( 0, random->RandomFloat( 0, 100 ), 0 );
		VPhysicsGetObject()->SetVelocityInstantaneous( &vecImpulse, &angImpulse );
	}

	m_nSkin = pWeapon->GetSkin();
	m_nBody = pWeapon->m_nBody;

	// A dropped medigun shows its remaining charge draining away.
	if ( !bIsSuicide )
	{
		CWeaponMedigun *pMedigun = dynamic_cast< CWeaponMedigun* >( pWeapon );
		if ( pMedigun )
		{
			m_flChargeLevel.Set( pMedigun->GetChargeLevel() );
			if ( m_flChargeLevel > 0.f )
			{
				SetContextThink( &CTFDroppedWeapon::ChargeLevelDegradeThink, gpGlobals->curtime + 0.1f, "ChargeLevelDegradeThink" );
			}
		}
	}
}

//-----------------------------------------------------------------------------
void CTFDroppedWeapon::ChargeLevelDegradeThink()
{
	m_flChargeLevel.Set( m_flChargeLevel - 0.01f );

	if ( m_flChargeLevel < 0.f )
	{
		m_flChargeLevel.Set( 0.f );
		SetContextThink( nullptr, 0, "ChargeLevelDegradeThink" );
		return;
	}

	SetContextThink( &CTFDroppedWeapon::ChargeLevelDegradeThink, gpGlobals->curtime + 0.1f, "ChargeLevelDegradeThink" );
}

//-----------------------------------------------------------------------------
void CTFDroppedWeapon::SetItem( const CEconItemView *pItem )
{
	if ( pItem )
		m_Item.CopyFrom( *pItem );
}
#endif // GAME_DLL
