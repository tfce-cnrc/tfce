//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================

#ifndef TF_POWERUP_BOTTLE_H
#define TF_POWERUP_BOTTLE_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_shareddefs.h"
#include "tf_item_wearable.h"

#if defined( CLIENT_DLL )
#define CTFPowerupBottle C_TFPowerupBottle
#include "econ_notifications.h"
#endif


class CTFPowerupBottle : public CTFWearable
{
	DECLARE_CLASS( CTFPowerupBottle, CTFWearable );
public:
	DECLARE_NETWORKCLASS();
	DECLARE_DATADESC();

	CTFPowerupBottle();
	virtual ~CTFPowerupBottle() { }

	PowerupBottleType_t GetPowerupType( void ) const;

	void Precache( void ) override;

	// reset the bottle to its initial state
	void Reset( void );

	// Unequips the item as usual, but also removes any effect it may have been granting
	void UnEquip( CBasePlayer* pOwner ) override;

	// Overridden so that this item can apply the effect only when it is active
	void ReapplyProvision() override;

	// @return true if the effect was applied and a charge was consumed, false otherwise
	bool Use();

	// Remove the effect applied by the item
	void RemoveEffect();

	// set the number of charges availabe on this item
	// @param usNumCharges
	void SetNumCharges( uint8 usNumCharges );

	// @return the number of charges the item has
	uint8 GetNumCharges() const;

	// @return the maximum number of charges this item can hold
	uint8 GetMaxNumCharges() const;

	bool AllowedToUse();

	const char* GetEffectLabelText( void );
	const char* GetEffectIconName( void );
	float GetProgress( void ) { return 0.0f; }

	int		GetSkin() override;
	bool IsBasePowerUpBottle( void ) const { int iMode = 0; CALL_ATTRIB_HOOK_INT( iMode, set_weapon_mode ); return (iMode == 1); };

protected:

	// Used internally to remove the effect after a tunable amount of time
	void StatusThink();

	CNetworkVar( bool, m_bActive );
	CNetworkVar( uint8, m_usNumCharges );

private:

#ifdef TF_CLIENT_DLL
	void FireGameEvent( IGameEvent *event ) override;
	int GetWorldModelIndex( void ) override;
#endif 

	float m_flLastSpawnTime;
};

#endif // TF_POWERUP_BOTTLE_H
