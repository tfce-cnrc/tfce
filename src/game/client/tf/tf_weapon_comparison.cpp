//
// Purpose: Describes how a weapon differs from another, for choosing between them.
//
//=============================================================================

#include "cbase.h"
#include "tf_weapon_comparison.h"
#include "tf_weapon_parse.h"
#include "tf_weapon_schema_data.h"
#include "econ_item_description.h"
#include "econ_item_system.h"
#include "tf_item_inventory.h"
#include "tf_item_schema.h"
#include "filesystem.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Ratios this close to 1 would show as a change of 0%
constexpr float WEAPON_COMPARISON_MIN_CHANGE = 0.005f;

// An attribute, or a value that is shown like one
struct SComparedAttribute
{
	const CEconItemAttributeDefinition	*m_pAttrDef;
	attrib_value_t						m_value;

	float GetFloat( void ) const
	{
		if ( m_pAttrDef->IsStoredAsInteger() )
			return static_cast< float >( static_cast< int32 >( m_value ) );

		float flValue;
		V_memcpy( &flValue, &m_value, sizeof( flValue ) );
		return flValue;
	}

	static SComparedAttribute FromFloat( const CEconItemAttributeDefinition *pAttrDef, float flValue )
	{
		SComparedAttribute attribute = { pAttrDef, 0 };
		if ( pAttrDef->IsStoredAsInteger() )
		{
			attribute.m_value = static_cast< attrib_value_t >( RoundFloatToInt( flValue ) );
		}
		else
		{
			V_memcpy( &attribute.m_value, &flValue, sizeof( flValue ) );
		}
		return attribute;
	}

	// In the order of item descriptions: neutral, positive, then negative ones
	static int Sort( const SComparedAttribute *pA, const SComparedAttribute *pB )
	{
		const int iEffectDelta = pA->m_pAttrDef->GetEffectType( pA->m_value ) - pB->m_pAttrDef->GetEffectType( pB->m_value );
		return iEffectDelta ? iEffectDelta : pA->m_pAttrDef->GetDefinitionIndex() - pB->m_pAttrDef->GetDefinitionIndex();
	}
};

//-----------------------------------------------------------------------------
// Purpose: Collects the attributes that an item's description shows
//-----------------------------------------------------------------------------
class CShownAttributeCollector : public CEconItemSpecificAttributeIterator
{
public:
	bool OnIterateAttributeValue( const CEconItemAttributeDefinition *pAttrDef, attrib_value_t value ) override
	{
		if ( !pAttrDef->IsHidden() )
		{
			m_vecAttributes.AddToTail( { pAttrDef, value } );
		}
		return true;
	}

	const SComparedAttribute *Find( const CEconItemAttributeDefinition *pAttrDef ) const
	{
		for ( const SComparedAttribute &attribute : m_vecAttributes )
		{
			if ( attribute.m_pAttrDef == pAttrDef )
				return &attribute;
		}
		return nullptr;
	}

	CUtlVector< SComparedAttribute >	m_vecAttributes;
};

//-----------------------------------------------------------------------------
// Purpose: The parameters to compare a weapon by
//-----------------------------------------------------------------------------
static void GetComparedParams( const CTFWeaponInfo *pInfo, CUtlVector< const SWeaponParam * > &vecParams )
{
	pInfo->GetParams( vecParams );
	FOR_EACH_VEC_BACK( vecParams, i )
	{
		bool bCompared = pInfo->IsParamCompared( *vecParams[i] );

		// Classes list their own parameters after their base class's. Theirs say more, like the
		// damage of charged shots does compared to that of any weapon.
		for ( int j = i + 1; j < vecParams.Count() && bCompared; ++j )
		{
			bCompared = V_stricmp( vecParams[i]->m_pszAttribute, vecParams[j]->m_pszAttribute ) != 0;
		}

		if ( !bCompared )
		{
			vecParams.Remove( i );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: How many times a shot of the weapon does its damage
//-----------------------------------------------------------------------------
static int GetComparedBullets( const CTFWeaponInfo *pInfo, const CUtlVector< const SWeaponParam * > &vecParams )
{
	for ( const SWeaponParam *pParam : vecParams )
	{
		if ( !V_stricmp( pParam->m_pszKey, "BulletsPerShot" ) )
			return MAX( static_cast< int >( pInfo->GetParamValue( *pParam ) ), 1 );
	}
	return 1;
}

//-----------------------------------------------------------------------------
// Purpose: Compares the numbers both weapons have
//-----------------------------------------------------------------------------
static void CompareParams( const CTFWeaponInfo *pInfo, const CTFWeaponInfo *pEquippedInfo, CUtlVector< SComparedAttribute > &vecChanges )
{
	CUtlVector< const SWeaponParam * > vecParams, vecEquippedParams;
	GetComparedParams( pInfo, vecParams );
	GetComparedParams( pEquippedInfo, vecEquippedParams );

	// Damage is for each bullet. If only one of the weapons fires several, its shots compare to the
	// other's as a whole.
	const int nBullets = GetComparedBullets( pInfo, vecParams );
	const int nEquippedBullets = GetComparedBullets( pEquippedInfo, vecEquippedParams );
	const bool bCompareShots = ( nBullets > 1 ) != ( nEquippedBullets > 1 );

	for ( const SWeaponParam *pParam : vecParams )
	{
		const SWeaponParam *pEquippedParam = nullptr;
		for ( const SWeaponParam *pOther : vecEquippedParams )
		{
			if ( !V_stricmp( pParam->m_pszKey, pOther->m_pszKey ) )
			{
				pEquippedParam = pOther;
				break;
			}
		}

		if ( !pEquippedParam )
			continue;

		float flValue = pInfo->GetParamValue( *pParam );
		float flEquippedValue = pEquippedInfo->GetParamValue( *pEquippedParam );

		const bool bDamage = !V_stricmp( pParam->m_pszKey, "Damage" );
		if ( bDamage )
		{
			flValue = pInfo->GetComparedDamage() * ( bCompareShots ? nBullets : 1 );
			flEquippedValue = pEquippedInfo->GetComparedDamage() * ( bCompareShots ? nEquippedBullets : 1 );
		}
		else if ( bCompareShots && !V_stricmp( pParam->m_pszKey, "BulletsPerShot" ) )
		{
			continue;
		}

		const CEconItemAttributeDefinition *pAttrDef = GetItemSchema()->GetAttributeDefinitionByName( pParam->m_pszAttribute );
		if ( !pAttrDef )
		{
			AssertMsg( false, "Weapon parameter %s has no attribute %s", pParam->m_pszKey, pParam->m_pszAttribute );
			continue;
		}

		if ( pParam->m_eCompare == WEAPON_PARAM_DIFFERENCE )
		{
			if ( !AlmostEqual( flValue, flEquippedValue ) )
			{
				vecChanges.AddToTail( SComparedAttribute::FromFloat( pAttrDef, flValue - flEquippedValue ) );
			}
			continue;
		}

		// Zero or less means that a weapon doesn't have it, like weapons without a clip. Weapons
		// without damage do have none.
		if ( flEquippedValue <= 0.0f || flValue < 0.0f || ( flValue == 0.0f && !bDamage ) )
			continue;

		const float flRatio = flValue / flEquippedValue;
		if ( fabsf( flRatio - 1.0f ) >= WEAPON_COMPARISON_MIN_CHANGE )
		{
			vecChanges.AddToTail( SComparedAttribute::FromFloat( pAttrDef, flRatio ) );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Describes how the value of an attribute both weapons have changes.
//			Returns false if it doesn't.
//-----------------------------------------------------------------------------
static bool CompareAttribute( const SComparedAttribute &attribute, const SComparedAttribute &equippedAttribute, SComparedAttribute *pChange )
{
	*pChange = attribute;

	const float flValue = attribute.GetFloat();
	const float flEquippedValue = equippedAttribute.GetFloat();
	if ( AlmostEqual( flValue, flEquippedValue ) )
		return false;

	// Others only describe their own value
	const CEconItemAttributeDefinition *pAttrDef = attribute.m_pAttrDef;
	if ( !pAttrDef->HasValueDisplay() )
		return true;

	switch ( pAttrDef->GetDescriptionFormat() )
	{
	case ATTDESCFORM_VALUE_IS_PERCENTAGE:
	case ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE:
		if ( flValue > 0.0f && flEquippedValue > 0.0f )
		{
			const float flRatio = flValue / flEquippedValue;
			*pChange = SComparedAttribute::FromFloat( pAttrDef, flRatio );
			return fabsf( flRatio - 1.0f ) >= WEAPON_COMPARISON_MIN_CHANGE;
		}
		break;

	case ATTDESCFORM_VALUE_IS_ADDITIVE:
	case ATTDESCFORM_VALUE_IS_ADDITIVE_PERCENTAGE:
		*pChange = SComparedAttribute::FromFloat( pAttrDef, flValue - flEquippedValue );
		break;
	}
	return true;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
static void AddLine( CUtlVector< econ_item_description_line_t > &vecLines, const locchar_t *pszText, attrib_colors_t eColor )
{
	econ_item_description_line_t &line = vecLines[ vecLines.AddToTail() ];
	line.eColor = eColor;
	line.unMetaType = kDescLineFlag_Attribute;
	line.sText = pszText;
	line.unDefIndex = INVALID_ITEM_DEF_INDEX;
	line.bIsItemForSale = false;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
static void AddAttributeLines( CUtlVector< econ_item_description_line_t > &vecLines, CUtlVector< SComparedAttribute > &vecAttributes, bool bLost )
{
	vecAttributes.Sort( &SComparedAttribute::Sort );
	for ( const SComparedAttribute &attribute : vecAttributes )
	{
		const CEconAttributeDescription desc( GLocalizationProvider(), attribute.m_pAttrDef, attribute.m_value );
		if ( desc.GetDescription().IsEmpty() )
			continue;

		// It's bad to lose something good, and the other way around
		attrib_colors_t eColor = desc.GetDefaultColor();
		if ( bLost && eColor == ATTRIB_COL_POSITIVE )
		{
			eColor = ATTRIB_COL_NEGATIVE;
		}
		else if ( bLost && eColor == ATTRIB_COL_NEGATIVE )
		{
			eColor = ATTRIB_COL_POSITIVE;
		}

		AddLine( vecLines, desc.GetDescription().Get(), eColor );
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool TF_GetWeaponComparison( const CEconItemView *pItem, const CEconItemView *pEquippedItem, int iClass, CUtlVector< econ_item_description_line_t > &vecLines )
{
	vecLines.RemoveAll();

	if ( !pItem || !pItem->IsValid() || !pEquippedItem || !pEquippedItem->IsValid() || pItem->GetItemDefIndex() == pEquippedItem->GetItemDefIndex() )
		return false;

	const CTFItemDefinition *pItemDef = pItem->GetStaticData();
	const CTFItemDefinition *pEquippedItemDef = pEquippedItem->GetStaticData();
	if ( !pItemDef->CanBeUsedByClass( iClass ) || pItemDef->GetLoadoutSlot( iClass ) != pEquippedItemDef->GetLoadoutSlot( iClass ) )
		return false;

	const CTFWeaponInfo *pInfo = TF_GetWeaponInfo( pItemDef, iClass );
	const CTFWeaponInfo *pEquippedInfo = TF_GetWeaponInfo( pEquippedItemDef, iClass );
	if ( !pInfo || !pEquippedInfo )
		return false;

	CUtlVector< SComparedAttribute > vecChanges, vecLost;
	CompareParams( pInfo, pEquippedInfo, vecChanges );

	CShownAttributeCollector attributes, equippedAttributes;
	pItem->IterateAttributes( &attributes );
	pEquippedItem->IterateAttributes( &equippedAttributes );

	const bool bSameItemClass = !V_stricmp( pItemDef->GetItemClass(), pEquippedItemDef->GetItemClass() );

	// Only behaviors from weapon data are the weapon's own. Others, like a war paint's, are shown
	// as they are.
	CUtlVector< SComparedAttribute > vecOther;
	for ( const SComparedAttribute &attribute : attributes.m_vecAttributes )
	{
		const CEconItemAttributeDefinition *pAttrDef = attribute.m_pAttrDef;
		if ( !pAttrDef->GetWeaponDataKey() )
		{
			vecOther.AddToTail( attribute );
			continue;
		}

		if ( pAttrDef->IsComparedWithinItemClass() && !bSameItemClass )
			continue;

		const SComparedAttribute *pEquippedAttribute = equippedAttributes.Find( pAttrDef );
		SComparedAttribute change = attribute;
		if ( !pEquippedAttribute || CompareAttribute( attribute, *pEquippedAttribute, &change ) )
		{
			vecChanges.AddToTail( change );
		}
	}

	for ( const SComparedAttribute &attribute : equippedAttributes.m_vecAttributes )
	{
		const CEconItemAttributeDefinition *pAttrDef = attribute.m_pAttrDef;
		if ( pAttrDef->GetWeaponDataKey() && ( bSameItemClass || !pAttrDef->IsComparedWithinItemClass() ) && !attributes.Find( pAttrDef ) )
		{
			vecLost.AddToTail( attribute );
		}
	}

	CUtlVector< econ_item_description_line_t > vecChangeLines, vecLostLines;
	AddAttributeLines( vecChangeLines, vecChanges, false );
	AddAttributeLines( vecLostLines, vecLost, true );
	if ( vecChangeLines.IsEmpty() && vecLostLines.IsEmpty() )
		return false;

	AddAttributeLines( vecLines, vecOther, false );

	const locchar_t *pszComparedTo = GLocalizationProvider()->Find( "#TF_WeaponComparison_ComparedTo" );
	if ( pszComparedTo )
	{
		AddLine( vecLines, CConstructLocalizedString( pszComparedTo, pEquippedItem->GetItemName() ), ATTRIB_COL_LEVEL );
	}
	vecLines.AddVectorToTail( vecChangeLines );

	const locchar_t *pszLoses = GLocalizationProvider()->Find( "#TF_WeaponComparison_Loses" );
	if ( !vecLostLines.IsEmpty() && pszLoses )
	{
		AddLine( vecLines, pszLoses, ATTRIB_COL_LEVEL );
		vecLines.AddVectorToTail( vecLostLines );
	}
	return true;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CON_COMMAND_F( item_dump_weapon_comparisons, "Writes how every weapon compares to every other weapon of its slot to a file. Format: item_dump_weapon_comparisons <filename>", FCVAR_CHEAT )
{
	if ( args.ArgC() != 2 )
	{
		Msg( "Usage: item_dump_weapon_comparisons <filename>\n" );
		return;
	}

	CUtlBuffer bufOutput( 0, 0, CUtlBuffer::TEXT_BUFFER );

	const auto &mapItems = GetItemSchema()->GetSortedItemDefinitionMap();
	for ( int iClass = TF_FIRST_NORMAL_CLASS; iClass < TF_LAST_NORMAL_CLASS; ++iClass )
	{
		FOR_EACH_MAP( mapItems, i )
		{
			// Weapons only differ from their war painted ones in name
			const auto *pEquippedItemDef = static_cast< const CTFItemDefinition * >( mapItems[i] );
			if ( !pEquippedItemDef->CanBeUsedByClass( iClass ) || pEquippedItemDef->GetDefinitionIndex() >= 15000 || !TF_GetWeaponInfo( pEquippedItemDef, iClass ) )
				continue;

			CEconItemView equippedItem;
			equippedItem.Init( pEquippedItemDef->GetDefinitionIndex(), 1 );

			FOR_EACH_MAP( mapItems, j )
			{
				const CEconItemDefinition *pItemDef = mapItems[j];
				if ( pItemDef->GetDefinitionIndex() >= 15000 )
					continue;

				CEconItemView item;
				item.Init( pItemDef->GetDefinitionIndex(), 1 );

				CUtlVector< econ_item_description_line_t > vecLines;
				if ( !TF_GetWeaponComparison( &item, &equippedItem, iClass, vecLines ) )
					continue;

				bufOutput.Printf( "\n%s: %d %s\n", GetPlayerClassName( iClass ), pItemDef->GetDefinitionIndex(), pItemDef->GetDefinitionName() );
				for ( const econ_item_description_line_t &line : vecLines )
				{
					char szText[4096];
					V_UnicodeToUTF8( line.sText.Get(), szText, sizeof( szText ) );
					bufOutput.Printf( "\t%s | %s\n", GetColorNameForAttribColor( line.eColor ), CUtlString( szText ).Replace( "\n", "\\n" ).Get() );
				}
			}
		}
	}

	if ( g_pFullFileSystem->WriteFile( args[1], "MOD", bufOutput ) )
	{
		Msg( "Wrote the weapon comparisons to %s\n", args[1] );
	}
	else
	{
		Warning( "Couldn't write %s\n", args[1] );
	}
}
