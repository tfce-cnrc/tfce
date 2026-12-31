//
// Purpose: Cosmetics are drawn by each client from state networked on their
//			wearer, so their wearable entities on the server don't use edicts.
//
//=============================================================================//

#include "cbase.h"
#include "tf_networked_cosmetic.h"
#include "tf_item_schema.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

BEGIN_NETWORK_TABLE_NOBASE( STFNetworkedCosmetic, DT_TFNetworkedCosmetic )
#ifndef CLIENT_DLL
	SendPropInt( SENDINFO( m_iItemDefIndex ), 20, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO( m_iItemLevel ), 8 ),
	SendPropInt( SENDINFO( m_iItemIDHigh ), 32, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO( m_iItemIDLow ), 32, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO( m_iAccountID ), 32, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO( m_iItemTeam ), 6 ),
	SendPropInt( SENDINFO( m_nNumAttributes ), 6, SPROP_UNSIGNED ),
	SendPropArray( SendPropInt( SENDINFO_ARRAY( m_iAttributeDefs ), 16, SPROP_UNSIGNED ), m_iAttributeDefs ),
	SendPropArray( SendPropInt( SENDINFO_ARRAY( m_iAttributeValues ), 32, SPROP_UNSIGNED ), m_iAttributeValues ),
	SendPropInt( SENDINFO( m_iSerial ), 16, SPROP_UNSIGNED ),
	SendPropInt( SENDINFO( m_nModelIndex ), -1 ),
	SendPropInt( SENDINFO( m_nSkin ), 10 ),
	SendPropInt( SENDINFO( m_nBody ), 32 ),
	SendPropInt( SENDINFO( m_nSequence ), 12 ),
	SendPropInt( SENDINFO( m_iTeamNum ), 6 ),
	SendPropBool( SENDINFO( m_bHidden ) ),
	SendPropBool( SENDINFO( m_bDisguiseWearable ) ),
#else
	RecvPropInt( RECVINFO( m_iItemDefIndex ) ),
	RecvPropInt( RECVINFO( m_iItemLevel ) ),
	RecvPropInt( RECVINFO( m_iItemIDHigh ) ),
	RecvPropInt( RECVINFO( m_iItemIDLow ) ),
	RecvPropInt( RECVINFO( m_iAccountID ) ),
	RecvPropInt( RECVINFO( m_iItemTeam ) ),
	RecvPropInt( RECVINFO( m_nNumAttributes ) ),
	RecvPropArray( RecvPropInt( RECVINFO( m_iAttributeDefs[0] ) ), m_iAttributeDefs ),
	RecvPropArray( RecvPropInt( RECVINFO( m_iAttributeValues[0] ) ), m_iAttributeValues ),
	RecvPropInt( RECVINFO( m_iSerial ) ),
	RecvPropInt( RECVINFO( m_nModelIndex ) ),
	RecvPropInt( RECVINFO( m_nSkin ) ),
	RecvPropInt( RECVINFO( m_nBody ) ),
	RecvPropInt( RECVINFO( m_nSequence ) ),
	RecvPropInt( RECVINFO( m_iTeamNum ) ),
	RecvPropBool( RECVINFO( m_bHidden ) ),
	RecvPropBool( RECVINFO( m_bDisguiseWearable ) ),
#endif
END_NETWORK_TABLE()

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
STFNetworkedCosmetic::STFNetworkedCosmetic()
{
	m_iItemDefIndex = INVALID_ITEM_DEF_INDEX;
	m_iItemLevel = 0;
	m_iItemIDHigh = 0;
	m_iItemIDLow = 0;
	m_iAccountID = 0;
	m_iItemTeam = 0;
	m_nNumAttributes = 0;
	for ( int i = 0; i < MAX_ATTRIBUTES_PER_ITEM; ++i )
	{
#ifdef GAME_DLL
		m_iAttributeDefs.Set( i, 0 );
		m_iAttributeValues.Set( i, 0 );
#else
		m_iAttributeDefs[ i ] = 0;
		m_iAttributeValues[ i ] = 0;
#endif
	}
	m_iSerial = 0;
	m_nModelIndex = 0;
	m_nSkin = 0;
	m_nBody = 0;
	m_nSequence = 0;
	m_iTeamNum = 0;
	m_bHidden = false;
	m_bDisguiseWearable = false;
}

#ifdef GAME_DLL
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void STFNetworkedCosmetic::SetItem( const CEconItemView &item )
{
	m_iItemDefIndex = item.GetItemDefIndex();
	m_iItemLevel = item.GetItemLevel();
	m_iItemIDHigh = (int)( item.GetItemID() >> 32 );
	m_iItemIDLow = (int)( item.GetItemID() & 0xFFFFFFFF );
	m_iAccountID = (int)item.GetAccountID();
	m_iItemTeam = item.GetTeamNumber();

	const CAttributeList *pAttributes = item.GetAttributeList();
	m_nNumAttributes = Min( pAttributes->GetNumAttributes(), MAX_ATTRIBUTES_PER_ITEM );
	for ( int i = 0; i < m_nNumAttributes; ++i )
	{
		const CEconItemAttribute *pAttribute = pAttributes->GetAttribute( i );
		m_iAttributeDefs.Set( i, pAttribute->GetAttribIndex() );
		m_iAttributeValues.Set( i, (int)pAttribute->GetRawValue() );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool STFNetworkedCosmetic::IsItem( const CEconItemView &item ) const
{
	const CAttributeList *pAttributes = item.GetAttributeList();
	if ( m_iItemDefIndex != item.GetItemDefIndex()
		|| m_iItemLevel != (int)item.GetItemLevel()
		|| m_iItemIDHigh != (int)( item.GetItemID() >> 32 )
		|| m_iItemIDLow != (int)( item.GetItemID() & 0xFFFFFFFF )
		|| m_iAccountID != (int)item.GetAccountID()
		|| m_iItemTeam != item.GetTeamNumber()
		|| m_nNumAttributes != Min( pAttributes->GetNumAttributes(), MAX_ATTRIBUTES_PER_ITEM ) )
	{
		return false;
	}

	for ( int i = 0; i < m_nNumAttributes; ++i )
	{
		const CEconItemAttribute *pAttribute = pAttributes->GetAttribute( i );
		if ( m_iAttributeDefs[ i ] != pAttribute->GetAttribIndex() || m_iAttributeValues[ i ] != (int)pAttribute->GetRawValue() )
			return false;
	}

	return true;
}
#else
//-----------------------------------------------------------------------------
// Purpose: Rebuilds the item as the server's wearable has it
//-----------------------------------------------------------------------------
void STFNetworkedCosmetic::BuildItem( CEconItemView &item ) const
{
	item.Init( m_iItemDefIndex, m_iItemLevel, (uint32)m_iAccountID );
	item.SetItemID( ( (itemid_t)(uint32)m_iItemIDHigh << 32 ) | (uint32)m_iItemIDLow );
	item.SetTeamNumber( m_iItemTeam );

	for ( int i = 0; i < m_nNumAttributes && i < MAX_ATTRIBUTES_PER_ITEM; ++i )
	{
		CEconItemAttribute attribute( (attrib_definition_index_t)m_iAttributeDefs[ i ], (uint32)m_iAttributeValues[ i ] );
		item.GetAttributeList()->AddAttribute( &attribute );
	}
}
#endif

//-----------------------------------------------------------------------------
// Purpose: Only plain cosmetics are drawn by clients. Wearables with their own
//			entity classes, such as shields and boots, and wearables standing
//			in for weapons have gameplay and stay networked.
//-----------------------------------------------------------------------------
bool TF_IsNetworkedCosmetic( const char *pszEntityClass, const CEconItemView *pItem )
{
	if ( !pszEntityClass || V_strcmp( pszEntityClass, "tf_wearable" ) )
		return false;

	if ( !pItem || !pItem->IsValid() )
		return false;

	const CTFItemDefinition *pItemDef = pItem->GetStaticData();
	if ( !pItemDef || pItemDef->IsActingAsAWeapon() )
		return false;

	return IsCosmeticSlot( pItemDef->GetDefaultLoadoutSlot() );
}
