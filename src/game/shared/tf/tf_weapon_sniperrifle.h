//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: TF Sniper Rifle
//
//=============================================================================//
#ifndef TF_WEAPON_SNIPERRIFLE_H
#define TF_WEAPON_SNIPERRIFLE_H
#ifdef _WIN32
#pragma once
#endif

#include "tf_weaponbase_gun.h"
#include "Sprite.h"

#if defined( CLIENT_DLL )
#define CTFSniperRifle C_TFSniperRifle
#define CTFSniperRifleDecap C_TFSniperRifleDecap
#define CTFSniperRifleClassic C_TFSniperRifleClassic
#define CTFSniperRifleRevolver C_TFSniperRifleRevolver
#define CSniperDot C_SniperDot
#endif

enum RifleTypes_t
{
	RIFLE_NORMAL = 0,
	RIFLE_JARATE,
	RIFLE_MACHINA,
	RIFLE_CLASSIC,
};

//=============================================================================
//
// Sniper Rifle Laser Dot class.
//
class CSniperDot : public CBaseEntity
{
public:

	DECLARE_CLASS( CSniperDot, CBaseEntity );
	DECLARE_NETWORKCLASS();
	DECLARE_DATADESC();

	// Creation/Destruction.
	CSniperDot( void );
	~CSniperDot( void );

	static CSniperDot *Create( const Vector &origin, CBaseEntity *pOwner = nullptr, bool bVisibleDot = true );
	void		ResetChargeTime( void ) { m_flChargeStartTime = gpGlobals->curtime; }

	// Attributes.
	int			ObjectCaps() override							{ return (BaseClass::ObjectCaps() & ~FCAP_ACROSS_TRANSITION) | FCAP_DONT_SAVE; }

	// Targeting.
	void        Update( CBaseEntity *pTarget, const Vector &vecOrigin, const Vector &vecNormal );
	CBaseEntity	*GetTargetEntity( void )				{ return m_hTargetEnt; }
	Vector		GetChasePosition();

// Client specific.
#ifdef CLIENT_DLL

	bool GetRenderingPositions( C_TFPlayer *pPlayer, Vector &vecAttachment, Vector &vecEndPos, float &flSize );

	// Rendering.
	bool			IsTransparent( void ) override		{ return true; }
	RenderGroup_t	GetRenderGroup( void ) override		{ return RENDER_GROUP_TRANSLUCENT_ENTITY; }
	int				DrawModel( int flags ) override;
	bool			ShouldDraw( void ) override;

	void			ClientThink( void ) override;

	void			OnDataChanged( DataUpdateType_t updateType ) override;

	CMaterialReference		m_hSpriteMaterial;
	HPARTICLEFFECT			m_laserBeamEffect;
#endif

protected:

	Vector					m_vecSurfaceNormal;
	EHANDLE					m_hTargetEnt;

	CNetworkVar( float, m_flChargeStartTime );
};

// Focus, an MvM upgrade: kills and assists fill a meter, which keeps the rifle zoomed in after firing while it drains
constexpr int TF_SNIPERRIFLE_FOCUS_BUFF_TYPE			= 6;		// Value of set_buff_type, an index into g_RageBuffTypes
constexpr float TF_SNIPERRIFLE_FOCUS_GAIN_ON_KILL		= 35.f;		// Out of 100
constexpr float TF_SNIPERRIFLE_FOCUS_GAIN_ON_ASSIST	= 15.f;

//=============================================================================
//
// Sniper Rifle class.
//
class CTFSniperRifle : public CTFWeaponBaseGun
{
public:

	DECLARE_CLASS( CTFSniperRifle, CTFWeaponBaseGun );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();
	DECLARE_DATADESC();

	CTFSniperRifle();
	virtual ~CTFSniperRifle();

	int	GetWeaponID( void ) const override			{ return TF_WEAPON_SNIPERRIFLE; }

	void Spawn() override;
	void Precache() OVERRIDE;
	void		 ResetTimers( void );

	bool Reload( void ) override;
	bool CanHolster( void ) const override;
	bool Holster( CBaseCombatWeapon *pSwitchingTo ) override;

	virtual void HandleZooms( void );
	void ItemPostFrame( void ) override;
	bool Lower( void ) override;
	float GetProjectileDamage( void ) override;
	virtual int	GetDamageType() const;
	int		GetRifleType( void ) const { int iMode = 0; CALL_ATTRIB_HOOK_INT( iMode, set_weapon_mode ); return iMode; };

	void WeaponReset( void ) override;

	bool CanFireCriticalShot( bool bIsHeadshot = false, CBaseEntity *pTarget = nullptr ) OVERRIDE;

	void PlayWeaponShootSound( void ) override;
	virtual bool MustBeZoomedToFire( void );

	ETFDmgCustom GetPenetrateType() const override;

#ifdef CLIENT_DLL
	float GetHUDDamagePerc( void );

	bool ShouldEjectBrass() override;
#endif

	bool IsZoomed( void );
	bool IsFullyCharged( void ) const;			// have we been zoomed in long enough for our shot to do max damage

	void OnControlStunned( void ) override;

	int GetCustomDamageType() const override;

#ifdef GAME_DLL
	// Hit tracking for achievements
	void	OnPlayerKill( CTFPlayer *pVictim, const CTakeDamageInfo &info ) OVERRIDE;

	void			ExplosiveHeadShot( CTFPlayer *pAttacker, CTFPlayer *pVictim );
#endif
	
	void			Detach( void ) OVERRIDE;

	virtual bool	IsJarateRifle( void ) const;
	virtual float	GetJarateTime( void ) const;

	virtual float	SniperRifleChargeRateMult() { return 1.f; }

	virtual int		GetBuffType() { int iBuffType = 0; CALL_ATTRIB_HOOK_INT( iBuffType, set_buff_type ); return iBuffType; }

	bool			HasFocus()		{ return GetBuffType() == TF_SNIPERRIFLE_FOCUS_BUFF_TYPE; }

	float			GetProgress( void );
	bool			IsRageFull( void ); // same as GetProgress() without the division by 100.0f
	const char*		GetEffectLabelText( void ) { return "#TF_SNIPERRAGE"; }
	bool			EffectMeterShouldFlash( void );

	void	ZoomIn( void ) override;
	void	ZoomOut( void ) override;

	void			ApplyScopeSpeedModifications( float &flBaseRef );
	void			ApplyChargeSpeedModifications( float &flBaseRef );

protected:

	float			GetJarateTimeInternal( void ) const;

	bool	m_bCurrentShotIsHeadshot;

	void CreateSniperDot( void );
	void DestroySniperDot( void );
	void UpdateSniperDot( void );

	void Fire( CTFPlayer *pPlayer );

	// Auto-rezooming handling
	void SetRezoom( bool bRezoom, float flDelay );
	virtual void Zoom( void );
	void ZoomOutIn( void );

	void HandleNoScopeFireDeny( void );

	void CheckActivateFocus( CTFPlayer *pPlayer );

	bool HasAmmoToFire( CTFPlayer *pPlayer ) const;
	bool CanScopeIn( CTFPlayer *pPlayer ) const;
	float GetZoomStartTime( CTFPlayer *pPlayer ) const;

	CNetworkVar( float,	m_flChargedDamage );
	CNetworkVar( float, m_flKeptZoomShotTime );	// Last shot that kept the rifle zoomed in

#ifdef GAME_DLL
	CHandle<CSniperDot>		m_hSniperDot;
#else
	bool m_bPlayedBell;
#endif

	bool m_bRezoomAfterShot;

	float m_flChargePerSec;
	bool m_bWasAimedAtEnemy;

	void SetInternalUnzoomTime( float flUnzoomTime );

private:
	// Handles rezooming after the post-fire unzoom
	float m_flUnzoomTime;
	float m_flRezoomTime;

	CTFSniperRifle( const CTFSniperRifle & );
};

class CTFSniperRifleDecap : public CTFSniperRifle
{
public:
	DECLARE_CLASS( CTFSniperRifleDecap, CTFSniperRifle );
	DECLARE_NETWORKCLASS(); 
	DECLARE_PREDICTABLE();

	int	GetWeaponID( void ) const override			{ return TF_WEAPON_SNIPERRIFLE_DECAP; }

#ifdef GAME_DLL
	void			OnSniperHit( bool bHeadshot );
#endif // GAME_DLL

	float	SniperRifleChargeRateMult() OVERRIDE;
	const char*		GetEffectLabelText( void ) { return "#TF_BERZERK"; }
	float		GetProgress( void ) { return 0.f; }
	int			GetCount( void );
};

//=============================================================================
//
// Classic Sniper Rifle class.
//
class CTFSniperRifleClassic : public CTFSniperRifle
{
public:

	DECLARE_CLASS( CTFSniperRifleClassic, CTFSniperRifle );
	DECLARE_NETWORKCLASS();
	DECLARE_PREDICTABLE();

	CTFSniperRifleClassic();
	~CTFSniperRifleClassic();
	void Precache() OVERRIDE;

	int	GetWeaponID( void ) const override			{ return TF_WEAPON_SNIPERRIFLE_CLASSIC; }

	void ZoomOut( void ) OVERRIDE;
	void ZoomIn( void ) OVERRIDE;
	void Zoom( void ) OVERRIDE;
 	void HandleZooms( void ) OVERRIDE;
 	void ItemPostFrame( void ) OVERRIDE;
	bool Lower( void ) OVERRIDE;
	bool Deploy( void ) OVERRIDE;
	bool MustBeZoomedToFire( void ) OVERRIDE { return false; }
	virtual int	GetDamageType() const OVERRIDE;
	bool Holster( CBaseCombatWeapon *pSwitchingTo ) OVERRIDE;
	void WeaponReset( void ) OVERRIDE;
#ifdef CLIENT_DLL
	void OnDataChanged( DataUpdateType_t updateType ) OVERRIDE;
#endif

	void		Detach( void ) OVERRIDE;

private:
	CNetworkVar( bool, m_bCharging );
#ifdef CLIENT_DLL
	void ManageChargeBeam( void );
	HPARTICLEFFECT	m_pChargedEffect;
#endif
};


#endif // TF_WEAPON_SNIPERRIFLE_H
