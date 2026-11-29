//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
//=============================================================================

#ifndef C_PLAYERATTACHEDMODEL_H
#define C_PLAYERATTACHEDMODEL_H
#ifdef _WIN32
#pragma once
#endif

constexpr int PAM_PERMANENT			= -1;

// Flags
constexpr auto PAM_SPIN_Z				= (1<<0);
constexpr auto PAM_ROTATE_RANDOMLY		= (1<<1);
constexpr auto PAM_SCALEUP				= (1<<2);
constexpr auto PAM_ANIMATE_RANDOMLY	= (1<<3);

//-----------------------------------------------------------------------------
// Purpose: A clientside, visual only model that's attached to players
//-----------------------------------------------------------------------------
class C_PlayerAttachedModel : public C_BaseAnimating
{
	DECLARE_CLASS( C_PlayerAttachedModel, C_BaseAnimating );
public:
	static C_PlayerAttachedModel *Create( const char *pszModelName, C_BaseEntity *pParent, int iAttachment, Vector vecOffset, float flLifetime = 0.2, int iFlags = 0 );

	bool	Initialize( const char *pszModelName, C_BaseEntity *pParent, int iAttachment, Vector vecOffset, float flLifetime, int iFlags );
	void	SetLifetime( float flLifetime );
	void	ClientThink( void ) override;
	void	ApplyBoneMatrixTransform( matrix3x4_t& transform ) override;

private:
	float	m_flExpiresAt;
	int		m_iFlags;
	float	m_flRotateAt;
	float	m_flAnimateAt;
	float	m_flScale;
};

#endif // C_PLAYERATTACHEDMODEL_H
