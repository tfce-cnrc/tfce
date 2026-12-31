//
// Purpose: Cosmetics are drawn by each client from state networked on their
//			wearer, so their wearable entities on the server don't use edicts.
//
//=============================================================================//

#ifndef TF_NETWORKED_COSMETIC_H
#define TF_NETWORKED_COSMETIC_H
#ifdef _WIN32
#pragma once
#endif

#include "econ_item_view.h"
#include "econ_item_constants.h"

// Each one adds to the player's network table, which the engine limits.
// Cosmetics beyond this are networked as entities.
constexpr int TF_MAX_NETWORKED_COSMETICS = 6;

//-----------------------------------------------------------------------------
// Purpose: What a client needs to draw one of a player's cosmetics
//-----------------------------------------------------------------------------
struct STFNetworkedCosmetic
{
	DECLARE_EMBEDDED_NETWORKVAR();
	DECLARE_CLASS_NOBASE( STFNetworkedCosmetic );

	STFNetworkedCosmetic();

#ifdef GAME_DLL
	void	SetItem( const CEconItemView &item );
	bool	IsItem( const CEconItemView &item ) const;		// Is this what SetItem() would store?
#else
	void	BuildItem( CEconItemView &item ) const;
#endif

	// The item, sent flat, since the engine limits how many nested tables a class can network
	CNetworkVar( int, m_iItemDefIndex );
	CNetworkVar( int, m_iItemLevel );
	CNetworkVar( int, m_iItemIDHigh );
	CNetworkVar( int, m_iItemIDLow );
	CNetworkVar( int, m_iAccountID );
	CNetworkVar( int, m_iItemTeam );
	CNetworkVar( int, m_nNumAttributes );
#ifdef GAME_DLL
	CNetworkArray( int, m_iAttributeDefs, MAX_ATTRIBUTES_PER_ITEM );
	CNetworkArray( int, m_iAttributeValues, MAX_ATTRIBUTES_PER_ITEM );	// Raw bits of each value
#else
	int		m_iAttributeDefs[ MAX_ATTRIBUTES_PER_ITEM ];
	int		m_iAttributeValues[ MAX_ATTRIBUTES_PER_ITEM ];
#endif

	CNetworkVar( int, m_iSerial );				// Identifies the wearable, which changes whenever another replaces it
	CNetworkVar( int, m_nModelIndex );
	CNetworkVar( int, m_nSkin );
	CNetworkVar( int, m_nBody );
	CNetworkVar( int, m_nSequence );
	CNetworkVar( int, m_iTeamNum );
	CNetworkVar( bool, m_bHidden );
	CNetworkVar( bool, m_bDisguiseWearable );
};

#ifdef CLIENT_DLL
EXTERN_RECV_TABLE( DT_TFNetworkedCosmetic );
#else
EXTERN_SEND_TABLE( DT_TFNetworkedCosmetic );
#endif

// Whether a wearable of the given entity class and item is a cosmetic that clients draw
bool TF_IsNetworkedCosmetic( const char *pszEntityClass, const CEconItemView *pItem );

#endif // TF_NETWORKED_COSMETIC_H
