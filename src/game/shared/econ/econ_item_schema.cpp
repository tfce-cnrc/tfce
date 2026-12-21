//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: EconItemSchema: Defines a schema for econ items
//
//=============================================================================

#include "cbase.h"
#include "econ_item_schema.h"
#include "tier1/fmtstr.h"
#include "tier1/UtlSortVector.h"
#include "tier2/tier2.h"
#include "filesystem.h"
#include "schemainitutils.h"
#include "rtime.h"
#include "item_selection_criteria.h"
#include "checksum_sha1.h"
#include "tf_shareddefs.h"

#include <google/protobuf/text_format.h>
#include <string.h>

#include "materialsystem/imaterialsystem.h"
#include "materialsystem/itexture.h"
#include "materialsystem/itexturecompositor.h"

#include "econ_paintkit.h"

#if ( defined( _MSC_VER ) && _MSC_VER >= 1900 )
#define timezone _timezone
#define daylight _daylight
#endif

// For holiday-limited loot lists.
#include "econ_holidays.h"

// Only used for startup testing.
#include "econ_item_tools.h"


#if defined(CLIENT_DLL) || defined(GAME_DLL)
	#include "econ_item_system.h"
	#include "econ_item.h"
	#include "activitylist.h"

	#if defined(TF_CLIENT_DLL) || defined(TF_DLL)
		#include "econ_item_data.h"
	#endif
#endif


// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"




CEconItemSchema & GEconItemSchema()
{
#if defined( EXTERNALTESTS_DLL )
	static CEconItemSchema g_econItemSchema;
	return g_econItemSchema;
#else
	return *ItemSystem()->GetItemSchema();
#endif
}

const char *g_szDropTypeStrings[] =
{
	"",		 // Blank and none mean the same thing: stay attached to the body.
	"none",
	"drop",	 // The item drops off the body.
	"break", // Not implemented, but an example of a type that could be added.
};

const char *g_TeamVisualSections[TEAM_VISUAL_SECTIONS] = 
{
	"visuals",		// TF_TEAM_UNASSIGNED. Visual changes applied to both teams.
	nullptr,			// TF_TEAM_SPECTATOR. Unused.
	"visuals_red",	// TF_TEAM_RED
	"visuals_blu",	// TF_TEAM_BLUE
	"visuals_mvm_boss",	// Hack to override things in MvM at a general level
};

int GetTeamVisualsFromString( const char *pszString )
{
	for ( int i = 0; i < TEAM_VISUAL_SECTIONS; i++ )
	{
		// There's a NULL hidden in g_TeamVisualSections
		if ( g_TeamVisualSections[i] && !Q_stricmp( pszString, g_TeamVisualSections[i] ) )
			return i;
	}
	return -1;
}

#if defined(CLIENT_DLL) || defined(GAME_DLL)
// Used to convert strings to ints for wearable animation types
const char *g_WearableAnimTypeStrings[ NUM_WAP_TYPES ] =
{
	"on_spawn",			// WAP_ON_SPAWN,
	"start_building",	// WAP_START_BUILDING,
	"stop_building",	// WAP_STOP_BUILDING,
	"start_taunting",		// WAP_START_TAUNTING,
	"stop_taunting",	// WAP_STOP_TAUNTING,
};
#endif

const char *g_EffectTypes[NUM_EFFECT_TYPES] =
{
	"unusual",		// ATTRIB_EFFECT_UNUSUAL,
	"neutral",		// ATTRIB_EFFECT_NEUTRAL = 0,
	"positive",		// ATTRIB_EFFECT_POSITIVE,
	"negative",		// ATTRIB_EFFECT_NEGATIVE,
};

//-----------------------------------------------------------------------------
// Purpose: Set the capabilities bitfield based on whether the entry is true/false.
//-----------------------------------------------------------------------------
const char *g_Capabilities[] =
{
	"paintable",				// ITEM_CAP_PAINTABLE
	"nameable",					// ITEM_CAP_NAMEABLE
	"decodable",				// ITEM_CAP_DECODABLE
	"can_craft_if_purchased",	// ITEM_CAP_CAN_BE_CRAFTED_IF_PURCHASED
	"can_customize_texture",	// ITEM_CAP_CAN_CUSTOMIZE_TEXTURE
	"usable",					// ITEM_CAP_USABLE
	"usable_gc",				// ITEM_CAP_USABLE_GC
	"can_gift_wrap",			// ITEM_CAP_CAN_GIFT_WRAP
	"usable_out_of_game",		// ITEM_CAP_USABLE_OUT_OF_GAME
	"can_collect",				// ITEM_CAP_CAN_COLLECT
	"can_craft_count",			// ITEM_CAP_CAN_CRAFT_COUNT
	"can_craft_mark",			// ITEM_CAP_CAN_CRAFT_MARK
	"paintable_team_colors",	// ITEM_CAP_PAINTABLE_TEAM_COLORS
	"can_be_restored",			// ITEM_CAP_CAN_BE_RESTORED
	"can_card_upgrade",			// ITEM_CAP_CAN_CARD_UPGRADE
	"can_killstreakify",		// ITEM_CAP_CAN_KILLSTREAKIFY
	"can_consume",				// ITEM_CAP_CAN_CONSUME_ITEMS
	"can_spell_page",			// ITEM_CAP_CAN_SPELLBOOK_PAGE
	"has_slots",				// ITEM_CAP_HAS_SLOTS
	"duck_upgradable",			// ITEM_CAP_DUCK_UPGRADABLE
	"can_unusualify",			// ITEM_CAP_CAN_UNUSUALIFY
};
static_assert( ARRAYSIZE(g_Capabilities) == NUM_ITEM_CAPS );

#define RETURN_ATTRIBUTE_STRING( attrib_name, default_string ) \
	static CSchemaAttributeDefHandle pAttribString( attrib_name ); \
	const char *pchResultAttribString = default_string; \
	FindAttribute_UnsafeBitwiseCast< CAttribute_String >( this, pAttribString, &pchResultAttribString ); \
	return pchResultAttribString;

#define RETURN_ATTRIBUTE_STRING_F( func_name, attrib_name, default_string ) \
	const char *func_name( void ) const { RETURN_ATTRIBUTE_STRING( attrib_name, default_string ) }

static void ParseCapability( item_capabilities_t &capsBitfield, KeyValues* pEntry )
{
	int idx = StringFieldToInt(  pEntry->GetName(), g_Capabilities, ARRAYSIZE(g_Capabilities) );
	if ( idx < 0 )
	{
		return;
	}
	int bit = 1 << idx;
	if ( pEntry->GetBool() )
	{
		(int&)capsBitfield |= bit;
	}
	else
	{
		(int&)capsBitfield &= ~bit;
	}
}


//-----------------------------------------------------------------------------
// 
//-----------------------------------------------------------------------------
CEconItemSetDefinition::CEconItemSetDefinition( void )
	: m_strName( nullptr )
	, m_pszLocalizedName( nullptr )
	, m_iBundleItemDef( INVALID_ITEM_DEF_INDEX )
	, m_bIsHiddenSet( false )
{
}

//-----------------------------------------------------------------------------
// Purpose:	Copy constructor
//-----------------------------------------------------------------------------
CEconItemSetDefinition::CEconItemSetDefinition( const CEconItemSetDefinition &that )
{
	(*this) = that;
}

//-----------------------------------------------------------------------------
// Purpose:	Operator=
//-----------------------------------------------------------------------------
CEconItemSetDefinition &CEconItemSetDefinition::operator=( const CEconItemSetDefinition &other )
{
	m_strName = other.m_strName;
	m_pszLocalizedName = other.m_pszLocalizedName;
	m_iItemDefs = other.m_iItemDefs;
	m_iAttributes = other.m_iAttributes;
	m_iBundleItemDef = other.m_iBundleItemDef;
	m_bIsHiddenSet = other.m_bIsHiddenSet;

	return *this;
}

//-----------------------------------------------------------------------------
// 
//-----------------------------------------------------------------------------
bool CEconItemSetDefinition::BInitFromKV( KeyValues *pKVItemSet, CUtlVector<CUtlString> *pVecErrors )
{
	m_strName = pKVItemSet->GetName();

	m_iBundleItemDef = INVALID_ITEM_DEF_INDEX;
	const char *pszBundleName = pKVItemSet->GetString( "store_bundle" );
	if ( pszBundleName && pszBundleName[0] )
	{
		const CEconItemDefinition *pDef = GetItemSchema()->GetItemDefinitionByName( pszBundleName );
		if ( pDef )
		{
			m_iBundleItemDef = pDef->GetDefinitionIndex();
		}

		SCHEMA_INIT_CHECK( 
			pDef != nullptr,
			"Item set %s: Bundle definition \"%s\" was not found", m_strName.Get(), pszBundleName );
	}

	m_pszLocalizedName = pKVItemSet->GetString( "name", nullptr );
	m_bIsHiddenSet = pKVItemSet->GetBool( "is_hidden_set", false );

	KeyValues *pKVItems = pKVItemSet->FindKey( "items" );
	if ( pKVItems )
	{
		FOR_EACH_SUBKEY( pKVItems, pKVItem )
		{
			const char *pszName = pKVItem->GetName();

			CEconItemDefinition *pDef = GetItemSchema()->GetItemDefinitionByName( pszName );

			SCHEMA_INIT_CHECK( 
				pDef != nullptr,
				"Item set %s: Item definition \"%s\" was not found", m_strName.Get(), pszName );

			const item_definition_index_t unDefIndex = pDef->GetDefinitionIndex();

			SCHEMA_INIT_CHECK(
				!m_iItemDefs.IsValidIndex( m_iItemDefs.Find( unDefIndex ) ),
				"Item set %s: item definition \"%s\" appears multiple times", m_strName.Get(), pszName );
			SCHEMA_INIT_CHECK(
				!pDef->GetItemSetDefinition(),
				"Item set %s: item definition \"%s\" specified in multiple item sets", m_strName.Get(), pszName );

			m_iItemDefs.AddToTail( unDefIndex );
			pDef->SetItemSetDefinition( this );

			// FIXME: hack to work around crafting item criteria
			pDef->GetRawDefinition()->SetString( "item_set", m_strName );
		}
	}

	KeyValues *pKVAttributes = pKVItemSet->FindKey( "attributes" );
	if ( pKVAttributes )
	{
		FOR_EACH_SUBKEY( pKVAttributes, pKVAttribute )
		{
			const char *pszName = pKVAttribute->GetName();

			const CEconItemAttributeDefinition *pAttrDef = GetItemSchema()->GetAttributeDefinitionByName( pszName, false );
			const CEconItemAttributeDefinition *pAliasedDef = GetItemSchema()->GetAttributeDefinitionByName( pszName );
			SCHEMA_INIT_CHECK(
				pAttrDef != nullptr || pAliasedDef == nullptr,
				"Item set %s: Attribute \"%s\" is an alias, use \"%s\"", m_strName.Get(), pszName, pAliasedDef ? pAliasedDef->GetDefinitionName() : "" );
			SCHEMA_INIT_CHECK( 
				pAttrDef != nullptr,
				"Item set %s: Attribute definition \"%s\" was not found", m_strName.Get(), pszName );
			SCHEMA_INIT_CHECK(
				pAttrDef->BIsSetBonusAttribute(),
				"Item set %s: Attribute definition \"%s\" is not a set bonus attribute", m_strName.Get(), pszName );

			// Set bonuses are applied as floats, which their numeric types guarantee
			const ISchemaAttributeType *pAttrType = pAttrDef->GetAttributeType();
			attribute_data_union_t value;
			pAttrType->InitializeNewEconAttributeValue( &value );

			// A bad value leaves the attribute off, rather than giving it some other value
			CUtlString sError;
			const bool bParsed = pAttrDef->BParseValue( pKVAttribute->GetString( "value", nullptr ), &value, &sError );
			const float flValue = pAttrDef->IsStoredAsInteger() ? (float)value.asUint32 : value.asFloat;
			pAttrType->UnloadEconAttributeValue( &value );
			if ( !bParsed )
			{
				Warning( "Item set %s: Attribute \"%s\" %s; not applied\n", m_strName.Get(), pszName, sError.Get() );
				continue;
			}

			int iIndex = m_iAttributes.AddToTail();
			m_iAttributes[iIndex].m_iAttribDefIndex = pAttrDef->GetDefinitionIndex();
			m_iAttributes[iIndex].m_flValue = flValue;
		}
	}

	// Sanity check.
	SCHEMA_INIT_CHECK( m_pszLocalizedName != nullptr,
	                   "Item set %s: Set contains no localized name", m_strName.Get() );
	SCHEMA_INIT_CHECK( m_iItemDefs.Count() > 0,
	                   "Item set %s: Set contains no items", m_strName.Get() );

	return SCHEMA_INIT_SUCCESS();
}

//-----------------------------------------------------------------------------
// 
//-----------------------------------------------------------------------------
void CEconItemSetDefinition::IterateAttributes( class IEconItemAttributeIterator *pIterator ) const
{
	FOR_EACH_VEC( m_iAttributes, i )
	{
		const itemset_attrib_t& itemsetAttrib = m_iAttributes[i];

		const CEconItemAttributeDefinition *pAttrDef = GetItemSchema()->GetAttributeDefinition( itemsetAttrib.m_iAttribDefIndex );
		if ( !pAttrDef )
			continue;

		const ISchemaAttributeType *pAttrType = pAttrDef->GetAttributeType();
		Assert( pAttrType );

		// We know (and assert) that we only need 32 bits of data to store this attribute
		// data. We don't know anything about the type but we'll let the type handle it
		// below.
		attribute_data_union_t value;
		value.asFloat = itemsetAttrib.m_flValue;

		if ( !pAttrType->OnIterateAttributeValue( pIterator, pAttrDef, value ) )
			return;
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
	#define GC_SCH_REFERENCE( TAttribSchType )

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
unsigned int Internal_GetAttributeTypeUniqueIdentifierNextValue()
{
	static unsigned int s_unUniqueCounter = 0;

	unsigned int unCounter = s_unUniqueCounter;
	s_unUniqueCounter++;
	return unCounter;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
template < GC_SCH_REFERENCE( typename TAttribSchType ) typename TAttribInMemoryType >
class CSchemaAttributeTypeBase : public ISchemaAttributeTypeBase<TAttribInMemoryType>
{
public:
};

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
template < GC_SCH_REFERENCE( typename TAttribSchType ) typename TProtobufValueType >
class CSchemaAttributeTypeProtobufBase : public CSchemaAttributeTypeBase< GC_SCH_REFERENCE( TAttribSchType ) TProtobufValueType >
{
public:
	virtual void ConvertTypedValueToByteStream( const TProtobufValueType& typedValue, ::std::string *out_psBytes ) const OVERRIDE
	{
		DbgVerify( typedValue.SerializeToString( out_psBytes ) );
	}

	virtual void ConvertByteStreamToTypedValue( const ::std::string& sBytes, TProtobufValueType *out_pTypedValue ) const OVERRIDE
	{
		DbgVerify( out_pTypedValue->ParseFromString( sBytes ) );
	}

	virtual bool BConvertStringToEconAttributeValue( const CEconItemAttributeDefinition *pAttrDef, const char *pszValue, union attribute_data_union_t *out_pValue, bool bEnableTerribleBackwardsCompatibilitySchemaParsingCode ) const OVERRIDE
	{
		Assert( pAttrDef );
		Assert( out_pValue );
		
		std::string sValue( pszValue );
		TProtobufValueType typedValue;
		if ( !google::protobuf::TextFormat::ParseFromString( sValue, &typedValue ) )
			return false;

		this->ConvertTypedValueToEconAttributeValue( typedValue, out_pValue );
		return true;
	}

	virtual void ConvertEconAttributeValueToString( const CEconItemAttributeDefinition *pAttrDef, const attribute_data_union_t& value, std::string *out_ps ) const OVERRIDE
	{
		Assert( pAttrDef );
		Assert( out_ps );

		google::protobuf::TextFormat::PrintToString( this->GetTypedValueContentsFromEconAttributeValue( value ), out_ps );
	}
};

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
class CSchemaAttributeType_String : public CSchemaAttributeTypeProtobufBase< GC_SCH_REFERENCE( CSchItemAttributeString ) CAttribute_String >
{
public:

	// We intentionally override the convert-to-/convert-from-string functions for strings so that string literals can be
	// specified in the schema, etc. without worrying about the protobuf text format.
	bool BConvertStringToEconAttributeValue( const CEconItemAttributeDefinition *pAttrDef, const char *pszValue, union attribute_data_union_t *out_pValue, bool bEnableTerribleBackwardsCompatibilitySchemaParsingCode ) const OVERRIDE
	{
		Assert( pAttrDef );
		Assert( out_pValue );

		CAttribute_String typedValue;
		typedValue.set_value( pszValue );

		this->ConvertTypedValueToEconAttributeValue( typedValue, out_pValue );

		return true;
	}

	void ConvertEconAttributeValueToString( const CEconItemAttributeDefinition *pAttrDef, const attribute_data_union_t& value, std::string *out_ps ) const OVERRIDE
	{
		Assert( pAttrDef );
		Assert( out_ps );

		*out_ps = this->GetTypedValueContentsFromEconAttributeValue( value ).value().c_str();
	}
};

void CopyStringAttributeValueToCharPointerOutput( const CAttribute_String *pValue, const char **out_pValue )
{
	Assert( pValue );
	Assert( out_pValue );

	*out_pValue = pValue->value().c_str();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
class CSchemaAttributeType_DynamicRecipeComponentDefinedItem : public CSchemaAttributeTypeProtobufBase< GC_SCH_REFERENCE( CSchItemAttributeDynamicRecipeComponentDefinedItem ) CAttribute_DynamicRecipeComponent >
{
public:
};


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
class CSchemaAttributeType_ItemSlotCriteria : public CSchemaAttributeTypeProtobufBase< GC_SCH_REFERENCE( CSchItemAttributeItemSlotCriteria ) CAttribute_ItemSlotCriteria >
{
public:

	bool BConvertStringToEconAttributeValue( const CEconItemAttributeDefinition *pAttrDef, const char *pszValue, union attribute_data_union_t *out_pValue, bool bEnableTerribleBackwardsCompatibilitySchemaParsingCode ) const OVERRIDE
	{
		Assert( pAttrDef );
		Assert( out_pValue );

		std::string sValue( pszValue );
		CAttribute_ItemSlotCriteria typedValue;
		if ( !google::protobuf::TextFormat::ParseFromString( sValue, &typedValue ) )
			return false;

		this->ConvertTypedValueToEconAttributeValue( typedValue, out_pValue );

		return true;
	}

	void ConvertEconAttributeValueToString( const CEconItemAttributeDefinition *pAttrDef, const attribute_data_union_t& value, std::string *out_ps ) const OVERRIDE
	{
		Assert( pAttrDef );
		Assert( out_ps );

		this->ConvertEconAttributeValueToString( pAttrDef, value, out_ps );
	}
};


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
class CSchemaAttributeType_WorldItemPlacement : public CSchemaAttributeTypeProtobufBase < GC_SCH_REFERENCE( CSchItemAttributeWorldItemPlacement ) CAttribute_WorldItemPlacement >
{
public:

	bool BConvertStringToEconAttributeValue( const CEconItemAttributeDefinition *pAttrDef, const char *pszValue, union attribute_data_union_t *out_pValue, bool bEnableTerribleBackwardsCompatibilitySchemaParsingCode ) const OVERRIDE
	{
		Assert( pAttrDef );
		Assert( out_pValue );

		CAttribute_WorldItemPlacement typedValue;

		uint32 unValue = ( pszValue ) ? atoi( pszValue ) : 0;
		
		// Item forcing us to create the attribute (via force_gc_to_generate)
		if ( unValue == 0 )
		{
			typedValue.set_original_item_id( INVALID_ITEM_ID );
			typedValue.set_pos_x( 0.f );
			typedValue.set_pos_y( 0.f );
			typedValue.set_pos_z( 0.f );
			typedValue.set_ang_x( 0.f );
			typedValue.set_ang_y( 0.f );
			typedValue.set_ang_z( 0.f );
		}
		else
		{
			std::string sValue( pszValue );
			if ( !google::protobuf::TextFormat::ParseFromString( sValue, &typedValue ) )
				return false;
		}
		
		this->ConvertTypedValueToEconAttributeValue( typedValue, out_pValue );
		return true;
	}

	void ConvertEconAttributeValueToString( const CEconItemAttributeDefinition *pAttrDef, const attribute_data_union_t& value, std::string *out_ps ) const OVERRIDE
	{
		Assert( pAttrDef );
		Assert( out_ps );

		this->ConvertEconAttributeValueToString( pAttrDef, value, out_ps );
	}
};

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
class CSchemaAttributeType_Float : public CSchemaAttributeTypeBase< GC_SCH_REFERENCE( CSchItemAttributeFloat ) float >
{
public:

	bool BConvertStringToEconAttributeValue( const CEconItemAttributeDefinition *pAttrDef, const char *pszValue, union attribute_data_union_t *out_pValue, bool bEnableTerribleBackwardsCompatibilitySchemaParsingCode ) const OVERRIDE
	{
		Assert( pAttrDef );
		Assert( out_pValue );

		out_pValue->asFloat = Q_atof( pszValue );
		return true;
	}

	void ConvertEconAttributeValueToString( const CEconItemAttributeDefinition *pAttrDef, const attribute_data_union_t& value, std::string *out_ps ) const OVERRIDE
	{
		Assert( pAttrDef );
		Assert( out_ps );

		*out_ps = CFmtStr( "%f", value.asFloat ).Get();
	}
	
	void ConvertTypedValueToByteStream( const float& typedValue, ::std::string *out_psBytes ) const OVERRIDE
	{
		Assert( out_psBytes );
		Assert( out_psBytes->size() == 0 );

		out_psBytes->resize( sizeof( float ) );
		*reinterpret_cast<float *>( &((*out_psBytes)[0]) ) = typedValue;		// overwrite string contents (sizeof( float ) bytes)
	}

	void ConvertByteStreamToTypedValue( const ::std::string& sBytes, float *out_pTypedValue ) const OVERRIDE
	{
		Assert( out_pTypedValue );
		Assert( sBytes.size() == sizeof( float ) );

		*out_pTypedValue = *reinterpret_cast<const float *>( &sBytes[0] );
	}

	bool BSupportsGameplayModificationAndNetworking() const OVERRIDE
	{
		return true;
	}
};


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
class CSchemaAttributeType_UInt64 : public CSchemaAttributeTypeBase< GC_SCH_REFERENCE( CSchItemAttributeUInt64 ) uint64 >
{
public:

	bool BConvertStringToEconAttributeValue( const CEconItemAttributeDefinition *pAttrDef, const char *pszValue, union attribute_data_union_t *out_pValue, bool bEnableTerribleBackwardsCompatibilitySchemaParsingCode ) const OVERRIDE
	{
		Assert( pAttrDef );
		Assert( out_pValue );

		out_pValue->asUint32 = V_atoui64( pszValue );
		return true;
	}

	void ConvertEconAttributeValueToString( const CEconItemAttributeDefinition *pAttrDef, const attribute_data_union_t& value, std::string *out_ps ) const OVERRIDE
	{
		Assert( pAttrDef );
		Assert( out_ps );

		uint64 ulValue;
		ConvertEconAttributeValueToTypedValue( value, &ulValue );

		*out_ps = CFmtStr( "%llu", ulValue ).Get();
	}
	
	void ConvertTypedValueToByteStream( const uint64& typedValue, ::std::string *out_psBytes ) const OVERRIDE
	{
		Assert( out_psBytes );
		Assert( out_psBytes->size() == 0 );

		out_psBytes->resize( sizeof( uint64 ) );
		*reinterpret_cast<uint64 *>( &((*out_psBytes)[0]) ) = typedValue;		// overwrite string contents (sizeof( uint64 ) bytes)
	}

	void ConvertByteStreamToTypedValue( const ::std::string& sBytes, uint64 *out_pTypedValue ) const OVERRIDE
	{
		Assert( out_pTypedValue );
		Assert( sBytes.size() == sizeof( uint64 ) );

		*out_pTypedValue = *reinterpret_cast<const uint64 *>( &sBytes[0] );
	}
};


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
class CSchemaAttributeType_Default : public CSchemaAttributeTypeBase< GC_SCH_REFERENCE( CSchItemAttribute ) attrib_value_t >
{
public:

	bool BConvertStringToEconAttributeValue( const CEconItemAttributeDefinition *pAttrDef, const char *pszValue, union attribute_data_union_t *out_pValue, bool bEnableTerribleBackwardsCompatibilitySchemaParsingCode ) const OVERRIDE
	{
		Assert( pAttrDef );
		Assert( out_pValue );

		if ( bEnableTerribleBackwardsCompatibilitySchemaParsingCode )
		{
			// Not having any value specified is valid -- we interpret this as "default", or 0 as both an in int and a float.
			out_pValue->asFloat = pszValue
								? atof( pszValue )
								: 0.0f;
		}
		// This is terrible backwards-compatibility code to support the pulling of values from econ asset classes.
		else
		{
			if ( pAttrDef->IsStoredAsInteger() )
			{
				out_pValue->asUint32 = (uint32)Q_atoui64( pszValue );
			}
			else if ( pAttrDef->IsStoredAsFloat() )
			{
				out_pValue->asFloat = Q_atof( pszValue );
			}
			else
			{
				Assert( !"Unknown storage type for CSchemaAttributeType_Default::BConvertStringToEconAttributeValue()!" );
				return false;
			}
		}

		return true;
	}

	void ConvertEconAttributeValueToString( const CEconItemAttributeDefinition *pAttrDef, const attribute_data_union_t& value, std::string *out_ps ) const OVERRIDE
	{
		Assert( pAttrDef );
		Assert( out_ps );

		if( pAttrDef->IsStoredAsFloat() )
		{
			*out_ps = CFmtStr( "%f", value.asFloat ).Get();
		}
		else if( pAttrDef->IsStoredAsInteger() )
		{
			*out_ps = CFmtStr( "%u", value.asUint32 ).Get();
		}
		else
		{
			Assert( !"Unknown storage type for CSchemaAttributeType_Default::ConvertEconAttributeValueToString()!" );
		}
	}
	
	void ConvertTypedValueToByteStream( const attrib_value_t& typedValue, ::std::string *out_psBytes ) const OVERRIDE
	{
		Assert( out_psBytes );
		Assert( out_psBytes->size() == 0 );

		out_psBytes->resize( sizeof( attrib_value_t ) );
		*reinterpret_cast<attrib_value_t *>( &((*out_psBytes)[0]) ) = typedValue;		// overwrite string contents (sizeof( attrib_value_t ) bytes)
	}

	void ConvertByteStreamToTypedValue( const ::std::string& sBytes, attrib_value_t *out_pTypedValue ) const OVERRIDE
	{
		Assert( out_pTypedValue );
		// Game clients and servers may have partially out-of-date information, or may have downloaded a new schema
		// but not know how to parse an attribute of a certain type, etc. In these cases, because we know we
		// aren't on the GC, temporarily failing to load these values until the client shuts down and updates
		// is about the best we can hope for.
		if ( sBytes.size() < sizeof( attrib_value_t ) )
		{
			*out_pTypedValue = attrib_value_t();
			return;
		}

		*out_pTypedValue = *reinterpret_cast<const attrib_value_t *>( &sBytes[0] );
	}

	bool BSupportsGameplayModificationAndNetworking() const OVERRIDE
	{
		return true;
	}
	
private:
};

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CEconItemAttributeDefinition::CEconItemAttributeDefinition( void )
:	m_pAttrType( nullptr ),
	m_bHidden( false ),
	m_bWebSchemaOutputForced( false ),
	m_bStoredAsInteger( false ),
	m_bInstanceData( false ),
	m_bIsSetBonus( false ),
	m_iUserGenerationType( 0 ),
	m_iDescriptionFormat( 0 ),
	m_eValueFormat( ATTRVALUE_FLOAT ),
	m_bValueDisplay( false ),
	m_flDisplayThreshold( 0.0f ),
	m_bHasDisplayEquals( false ),
	m_flDisplayEqualsValue( 0.0f ),
	m_pszArmoryDesc( nullptr ),
	m_pszDefinitionName( nullptr ),
	m_pszAttributeClass( nullptr ),
	m_ItemDefinitionTag( INVALID_ECON_TAG_HANDLE ),
	m_bCanAffectMarketName( false ),
	m_bCanAffectRecipeComponentName( false ),
	m_pszWeaponDataKey( nullptr ),
	m_bComparedWithinItemClass( false )
  , m_iszAttributeClass( NULL_STRING )
{
}


//-----------------------------------------------------------------------------
// Purpose:	Copy constructor
//-----------------------------------------------------------------------------
CEconItemAttributeDefinition::CEconItemAttributeDefinition( const CEconItemAttributeDefinition &that )
{
	(*this) = that;
}


//-----------------------------------------------------------------------------
// Purpose:	Operator=
//-----------------------------------------------------------------------------
CEconItemAttributeDefinition &CEconItemAttributeDefinition::operator=( const CEconItemAttributeDefinition &rhs )
{
	m_nDefIndex = rhs.m_nDefIndex;
	m_pAttrType = rhs.m_pAttrType;
	m_bHidden = rhs.m_bHidden;
	m_bWebSchemaOutputForced = rhs.m_bWebSchemaOutputForced;
	m_bStoredAsInteger = rhs.m_bStoredAsInteger;
	m_iUserGenerationType = rhs.m_iUserGenerationType;
	m_bInstanceData = rhs.m_bInstanceData;
	m_bIsSetBonus = rhs.m_bIsSetBonus;
	m_iDescriptionFormat = rhs.m_iDescriptionFormat;
	m_eValueFormat = rhs.m_eValueFormat;
	m_DisplayFixed = rhs.m_DisplayFixed;
	m_bValueDisplay = rhs.m_bValueDisplay;
	m_flDisplayThreshold = rhs.m_flDisplayThreshold;
	m_DisplayAbove = rhs.m_DisplayAbove;
	m_DisplayBelow = rhs.m_DisplayBelow;
	m_bHasDisplayEquals = rhs.m_bHasDisplayEquals;
	m_flDisplayEqualsValue = rhs.m_flDisplayEqualsValue;
	m_DisplayEquals = rhs.m_DisplayEquals;
	m_pszArmoryDesc = rhs.m_pszArmoryDesc;
	m_pszDefinitionName = rhs.m_pszDefinitionName;
	m_pszAttributeClass = rhs.m_pszAttributeClass;
	m_ItemDefinitionTag = rhs.m_ItemDefinitionTag;
	m_bCanAffectMarketName = rhs.m_bCanAffectMarketName;
	m_bCanAffectRecipeComponentName = rhs.m_bCanAffectRecipeComponentName;
	m_pszWeaponDataKey = rhs.m_pszWeaponDataKey;
	m_bComparedWithinItemClass = rhs.m_bComparedWithinItemClass;
	m_iszAttributeClass = rhs.m_iszAttributeClass;

	return *this;
}


//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CEconItemAttributeDefinition::~CEconItemAttributeDefinition( void )
{
}


//-----------------------------------------------------------------------------
// Purpose:	Returns how to show the given value, or nullptr if the value has no
//			description line
//-----------------------------------------------------------------------------
const SAttributeValueDisplay *CEconItemAttributeDefinition::GetValueDisplay( attrib_value_t value ) const
{
	if ( !m_bValueDisplay )
		return &m_DisplayFixed;

	float flValue;
	if ( IsStoredAsInteger() )
	{
		flValue = (float)(int32)value;
	}
	else
	{
		V_memcpy( &flValue, &value, sizeof( flValue ) );
	}

	if ( m_bHasDisplayEquals && AlmostEqual( flValue, m_flDisplayEqualsValue ) )
		return &m_DisplayEquals;

	if ( AlmostEqual( flValue, m_flDisplayThreshold ) )
		return nullptr;

	return flValue > m_flDisplayThreshold ? &m_DisplayAbove : &m_DisplayBelow;
}


//-----------------------------------------------------------------------------
// Purpose:	Returns the effect type that colors the given value
//-----------------------------------------------------------------------------
attrib_effect_types_t CEconItemAttributeDefinition::GetEffectType( attrib_value_t value ) const
{
	const SAttributeValueDisplay *pDisplay = GetValueDisplay( value );
	return pDisplay ? pDisplay->m_eEffectType : ATTRIB_EFFECT_NEUTRAL;
}


//-----------------------------------------------------------------------------
// Purpose:	Checks that one part ("above", "below" or "exactly") of an attribute
//			definition's value display has a valid effect type
//-----------------------------------------------------------------------------
static bool BCheckValueDisplay( const char *pszAttribName, const char *pszPart, const SAttributeValueDisplay &display, CUtlVector<CUtlString> *pVecErrors )
{
	SCHEMA_INIT_CHECK(
		display.m_eEffectType >= 0 && display.m_eEffectType < NUM_EFFECT_TYPES,
		"Attribute definition %s: \"%s\" display has an invalid effect type %d", pszAttribName, pszPart, display.m_eEffectType );

	return SCHEMA_INIT_SUCCESS();
}


//-----------------------------------------------------------------------------
// Purpose:	Returns the value format of an attribute definition that doesn't give
//			one
//-----------------------------------------------------------------------------
static EAttributeValueFormat GetDerivedValueFormat( const SAttributeDefinitionInfo &info )
{
	if ( info.m_pszAttributeType )
	{
		if ( !V_strcmp( info.m_pszAttributeType, "float" ) )
			return ATTRVALUE_FLOAT;

		if ( !V_strcmp( info.m_pszAttributeType, "string" ) )
			return ATTRVALUE_STRING;

		return ATTRVALUE_TYPED;
	}

	if ( info.m_bStoredAsInteger )
		return ATTRVALUE_UINT;

	switch ( info.m_iDescriptionFormat )
	{
	case ATTDESCFORM_VALUE_IS_OR:
	case ATTDESCFORM_VALUE_IS_DATE:
	case ATTDESCFORM_VALUE_IS_ACCOUNT_ID:
	case ATTDESCFORM_VALUE_IS_PARTICLE_INDEX:
	case ATTDESCFORM_VALUE_IS_KILLSTREAKEFFECT_INDEX:
	case ATTDESCFORM_VALUE_IS_KILLSTREAK_IDLEEFFECT_INDEX:
	case ATTDESCFORM_VALUE_IS_ITEM_DEF:
	case ATTDESCFORM_VALUE_IS_FROM_LOOKUP_TABLE:
		return ATTRVALUE_UINT;

	default:
		return ATTRVALUE_FLOAT;
	}
}


//-----------------------------------------------------------------------------
// Purpose:	Initializes the attribute definition from its entry in
//			g_AttributeDefinitions. The definition points to the entry's strings,
//			which last as long as the game.
//-----------------------------------------------------------------------------
bool CEconItemAttributeDefinition::BInitFromInfo( const SAttributeDefinitionInfo &info, CUtlVector<CUtlString> *pVecErrors /* = NULL */ )
{
	m_nDefIndex = info.m_nDefIndex;

	SCHEMA_INIT_CHECK(
		info.m_pszName != nullptr,
		"Attribute definition %d: Missing a name", info.m_nDefIndex );

	m_pszDefinitionName = info.m_pszName ? info.m_pszName : "(unnamed)";
	m_pszAttributeClass = info.m_pszAttributeClass;
	m_pszArmoryDesc = info.m_pszArmoryDesc;
	m_pszWeaponDataKey = info.m_pszWeaponDataKey;
	m_bComparedWithinItemClass = info.m_bComparedWithinItemClass;
	m_bHidden = info.m_bHidden;
	m_bStoredAsInteger = info.m_bStoredAsInteger;
	m_bIsSetBonus = info.m_bIsSetBonus;
	m_bCanAffectMarketName = info.m_bCanAffectMarketName;
	m_bCanAffectRecipeComponentName = info.m_bCanAffectRecipeComponentName;
	m_iUserGenerationType = info.m_iUserGenerationType;
	m_iDescriptionFormat = info.m_iDescriptionFormat;
	m_DisplayFixed.m_eEffectType = info.m_eEffectType;
	m_DisplayFixed.m_pszDescriptionString = info.m_pszDescriptionString;

	// Only the GC and the Steam Community used these
	m_bWebSchemaOutputForced = false;
	m_bInstanceData = false;
	m_unAssetClassBucket = 0;
	m_eAssetClassAttrExportRule = k_EAssetClassAttrExportRule_Default;

	// Tags and types belong to the schema, so they're looked up again on each initialization
	m_ItemDefinitionTag = info.m_pszItemDefinitionTag ? GetItemSchema()->GetHandleForTag( info.m_pszItemDefinitionTag ) : INVALID_ECON_TAG_HANDLE;

#if defined(CLIENT_DLL) || defined(GAME_DLL)
	m_iszAttributeClass = NULL_STRING;
#endif
	m_pAttrType = GetItemSchema()->GetAttributeType( info.m_pszAttributeType );		// NULL implies "default type"

	SCHEMA_INIT_CHECK(
		nullptr != m_pAttrType,
		"Attribute definition %s: Unable to find attribute data type '%s'", m_pszDefinitionName, info.m_pszAttributeType ? info.m_pszAttributeType : "(default)" );

	// The value format has to suit the type and storage. Numbers are stored by the default type
	// and the float type, integers only by the default type.
	m_eValueFormat = info.m_eValueFormat != ATTRVALUE_UNSET ? info.m_eValueFormat : GetDerivedValueFormat( info );
	const bool bNumericType = !info.m_pszAttributeType || !V_strcmp( info.m_pszAttributeType, "float" );
	const bool bStringType = info.m_pszAttributeType && !V_strcmp( info.m_pszAttributeType, "string" );
	switch ( m_eValueFormat )
	{
	case ATTRVALUE_FLOAT:
	case ATTRVALUE_INT:
	case ATTRVALUE_UINT:
	case ATTRVALUE_BOOL:
		SCHEMA_INIT_CHECK(
			bNumericType,
			"Attribute definition %s: A number value format needs the default or float type", m_pszDefinitionName );
		break;

	case ATTRVALUE_STRING:
		SCHEMA_INIT_CHECK(
			bStringType,
			"Attribute definition %s: ATTRVALUE_STRING needs the string type", m_pszDefinitionName );
		break;

	case ATTRVALUE_TYPED:
		SCHEMA_INIT_CHECK(
			!bNumericType && !bStringType,
			"Attribute definition %s: ATTRVALUE_TYPED needs a type that parses its own text", m_pszDefinitionName );
		break;

	default:
		SCHEMA_INIT_CHECK(
			false,
			"Attribute definition %s: Invalid value format %d", m_pszDefinitionName, m_eValueFormat );
	}

	SCHEMA_INIT_CHECK(
		!bStringType || m_eValueFormat == ATTRVALUE_STRING,
		"Attribute definition %s: The string type needs ATTRVALUE_STRING", m_pszDefinitionName );

	SCHEMA_INIT_CHECK(
		!m_bStoredAsInteger || ( !info.m_pszAttributeType && m_eValueFormat == ATTRVALUE_UINT ),
		"Attribute definition %s: StoredAsInteger() needs the default type and ATTRVALUE_UINT", m_pszDefinitionName );

	if ( m_bIsSetBonus )
	{
		SCHEMA_INIT_CHECK(
			m_pAttrType && m_pAttrType->BSupportsGameplayModificationAndNetworking(),
			"Attribute definition %s: set as set bonus attribute but does not support gameplay modification/networking!", m_pszDefinitionName );
	}

	// A value display shows values above and below a threshold with different colors and strings
	m_bValueDisplay = info.m_bHasDisplay;
	m_bHasDisplayEquals = false;
	if ( info.m_bHasDisplay )
	{
		SCHEMA_INIT_CHECK(
			info.m_eEffectType == ATTRIB_EFFECT_UNSET && info.m_pszDescriptionString == nullptr,
			"Attribute definition %s: Display() can't be given with Effect() or Description()", m_pszDefinitionName );

		SCHEMA_INIT_CHECK(
			m_pAttrType && m_pAttrType->BSupportsGameplayModificationAndNetworking(),
			"Attribute definition %s: Display() needs a numeric attribute type", m_pszDefinitionName );

		const bool bMultiplicative = m_iDescriptionFormat == ATTDESCFORM_VALUE_IS_PERCENTAGE || m_iDescriptionFormat == ATTDESCFORM_VALUE_IS_INVERTED_PERCENTAGE;
		SCHEMA_INIT_CHECK(
			bMultiplicative || m_iDescriptionFormat == ATTDESCFORM_VALUE_IS_ADDITIVE || m_iDescriptionFormat == ATTDESCFORM_VALUE_IS_ADDITIVE_PERCENTAGE,
			"Attribute definition %s: Display() needs a percentage or additive description format", m_pszDefinitionName );

		m_flDisplayThreshold = info.m_bHasDisplayThreshold ? info.m_flDisplayThreshold : ( bMultiplicative ? 1.0f : 0.0f );
		m_DisplayAbove = info.m_DisplayAbove;
		m_DisplayBelow = info.m_DisplayBelow;
		SCHEMA_INIT_SUBSTEP( BCheckValueDisplay( m_pszDefinitionName, "above", m_DisplayAbove, pVecErrors ) );
		SCHEMA_INIT_SUBSTEP( BCheckValueDisplay( m_pszDefinitionName, "below", m_DisplayBelow, pVecErrors ) );

		m_bHasDisplayEquals = info.m_bHasDisplayExactly;
		if ( m_bHasDisplayEquals )
		{
			m_flDisplayEqualsValue = info.m_flDisplayExactlyValue;
			m_DisplayEquals = info.m_DisplayExactly;
			SCHEMA_INIT_SUBSTEP( BCheckValueDisplay( m_pszDefinitionName, "exactly", m_DisplayEquals, pVecErrors ) );
		}
	}
	else
	{
		SCHEMA_INIT_CHECK(
			!info.m_bHasDisplayThreshold && !info.m_bHasDisplayExactly,
			"Attribute definition %s: Threshold() and Exactly() need Display()", m_pszDefinitionName );
	}

	return SCHEMA_INIT_SUCCESS();
}


//-----------------------------------------------------------------------------
// Purpose:	Parses all of the given text, but for surrounding whitespace, as a
//			decimal number, such as "-2", "0.75" or "1e3"
//-----------------------------------------------------------------------------
static bool BParseDecimalNumber( const char *pszText, double *pflValue )
{
	const char *pszNumber = pszText;
	while ( V_isspace( *pszNumber ) )
	{
		pszNumber++;
	}

	const char *pch = pszNumber;
	const bool bNegative = *pch == '-';
	if ( *pch == '+' || *pch == '-' )
	{
		pch++;
	}

	const char *pszDigits = pch;
	int nDigits = 0;
	while ( V_isdigit( *pch ) )
	{
		pch++;
		nDigits++;
	}

	bool bWholeText = true;
	if ( *pch == '.' )
	{
		bWholeText = false;
		pch++;
		while ( V_isdigit( *pch ) )
		{
			pch++;
			nDigits++;
		}
	}

	if ( nDigits == 0 )
		return false;

	if ( *pch == 'e' || *pch == 'E' )
	{
		bWholeText = false;
		pch++;
		if ( *pch == '+' || *pch == '-' )
		{
			pch++;
		}

		if ( !V_isdigit( *pch ) )
			return false;

		while ( V_isdigit( *pch ) )
		{
			pch++;
		}
	}

	while ( V_isspace( *pch ) )
	{
		pch++;
	}

	if ( *pch != '\0' )
		return false;

	double flValue;
	if ( bWholeText )
	{
		// Read whole numbers exactly, since integer-stored values go beyond a float's precision
		uint64 ulMagnitude = 0;
		for ( pch = pszDigits; V_isdigit( *pch ); pch++ )
		{
			// Far more than any attribute value can hold
			if ( ulMagnitude > ( 1ull << 53 ) )
				return false;

			ulMagnitude = ulMagnitude * 10 + ( *pch - '0' );
		}

		flValue = bNegative ? -(double)ulMagnitude : (double)ulMagnitude;
	}
	else
	{
		// Schemas have always been read with V_atof, so values come out as they always have
		flValue = V_atof( pszNumber );
		if ( !IsFinite( (float)flValue ) )
			return false;
	}

	*pflValue = flValue;
	return true;
}


//-----------------------------------------------------------------------------
// Purpose:	Parses a value content gives as text, checking it against the value
//			format
//-----------------------------------------------------------------------------
bool CEconItemAttributeDefinition::BParseValue( const char *pszValue, attribute_data_union_t *pOutValue, CUtlString *pError ) const
{
	Assert( pOutValue );
	Assert( pError );
	Assert( m_pAttrType );

	if ( !pszValue || !pszValue[0] )
	{
		pError->Set( "has no value" );
		return false;
	}

	if ( m_eValueFormat == ATTRVALUE_STRING || m_eValueFormat == ATTRVALUE_TYPED )
	{
		if ( !m_pAttrType->BConvertStringToEconAttributeValue( this, pszValue, pOutValue ) )
		{
			pError->Format( "could not parse \"%s\"", pszValue );
			return false;
		}

		return true;
	}

	double flValue = 0.0;
	const bool bNumber = BParseDecimalNumber( pszValue, &flValue );
	const bool bWhole = bNumber && flValue == floor( flValue );
	switch ( m_eValueFormat )
	{
	case ATTRVALUE_FLOAT:
		if ( !bNumber )
		{
			pError->Format( "expects a number, got \"%s\"", pszValue );
			return false;
		}
		break;

	case ATTRVALUE_INT:
		if ( !bWhole )
		{
			pError->Format( "expects a whole number, got \"%s\"", pszValue );
			return false;
		}
		break;

	case ATTRVALUE_UINT:
		if ( !bWhole || flValue < 0.0 )
		{
			pError->Format( "expects a whole number of 0 or more, got \"%s\"", pszValue );
			return false;
		}
		break;

	case ATTRVALUE_BOOL:
		if ( !bNumber || ( flValue != 0.0 && flValue != 1.0 ) )
		{
			pError->Format( "expects 0 or 1, got \"%s\"", pszValue );
			return false;
		}
		break;

	default:
		AssertMsg( false, "Attribute definition %s has an unknown value format %d", m_pszDefinitionName, m_eValueFormat );
		pError->Set( "has an unknown value format" );
		return false;
	}

	if ( m_bStoredAsInteger )
	{
		// Only whole numbers of 0 or more are stored as integers
		if ( flValue > (double)UINT32_MAX )
		{
			pError->Format( "can't store a value as large as \"%s\"", pszValue );
			return false;
		}

		pOutValue->asUint32 = (uint32)flValue;
	}
	else
	{
		// Whole numbers must come out of float storage unchanged
		if ( m_eValueFormat != ATTRVALUE_FLOAT && (double)(float)flValue != flValue )
		{
			pError->Format( "can't store \"%s\" exactly", pszValue );
			return false;
		}

		pOutValue->asFloat = (float)flValue;
	}

	return true;
}


//-----------------------------------------------------------------------------
// Purpose:	Constructor
//-----------------------------------------------------------------------------
CEconItemDefinition::CEconItemDefinition( void )
:	m_pKVItem( nullptr ),
m_bEnabled( false ),
m_unMinItemLevel( 1 ),
m_unMaxItemLevel( 1 ),
m_iArmoryRemap( 0 ),
m_bLoadOnDemand( false ),
m_pTool( nullptr ),
m_rtExpiration( 0 ),
m_BundleInfo( nullptr ),
#ifdef TF_CLIENT_DLL
m_unNumConcreteItems( 0 ),
#endif // TF_CLIENT_DLL
m_pszDefinitionName( nullptr ),
m_pszItemClassname( nullptr ),
m_pszItemBaseName( nullptr ),
m_pszItemTypeName( nullptr ),
m_pszItemDesc( nullptr ),
m_pszArmoryDesc( nullptr ),
m_pszInventoryModel( nullptr ),
m_pszInventoryImage( nullptr ),
m_pszHolidayRestriction( nullptr ),
m_iSubType( 0 ),
m_pszBaseDisplayModel( nullptr ),
m_iDefaultSkin( -1 ),
m_pszWorldDisplayModel( nullptr ),
m_pszWorldExtraWearableModel( nullptr ),
m_pszWorldExtraWearableViewModel( nullptr ),
m_pszVisionFilteredDisplayModel( nullptr ),
m_pszBrassModelOverride( nullptr ),
m_bHideBodyGroupsDeployedOnly( false ),
m_bAttachToHands( false ),
m_bAttachToHandsVMOnly( false ),
m_bFlipViewModel( false ),
m_bActAsWearable( false ),
m_bActAsWeapon( false ),
m_iDropType( 1 ),
m_bHidden( false ),
m_bShouldShowInArmory( false ),
m_bIsPackBundle( false ),
m_pOwningPackBundle( nullptr ),
m_bIsPackItem( false ),
m_bBaseItem( false ),
m_pszItemLogClassname( nullptr ),
m_pszItemIconClassname( nullptr ),
m_pItemSetDef( nullptr ),
m_pszArmoryRemap( nullptr ),
m_unSetItemRemapDefIndex( INVALID_ITEM_DEF_INDEX ),
m_pszXifierRemapClass( nullptr ),
m_pszParticleSuffix( nullptr ),
m_nRemappedDefIndex( INVALID_ITEM_DEF_INDEX )
{
	for ( auto &PerTeamVisual : m_PerTeamVisuals )
	{
		PerTeamVisual = nullptr;
	}

	m_pDictIcons = new CUtlDict< CUtlString >;
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CEconItemDefinition::~CEconItemDefinition( void )
{
	for ( auto &PerTeamVisual : m_PerTeamVisuals )
		delete PerTeamVisual;


	if ( m_pKVItem )
		m_pKVItem->deleteThis();
	m_pKVItem = nullptr;
	delete m_pTool;
	delete m_BundleInfo;
	delete m_pDictIcons;
}

#if defined(CLIENT_DLL) || defined(GAME_DLL)
//-----------------------------------------------------------------------------
// Purpose: Stomp our base data with extra testing data specified by the player
//-----------------------------------------------------------------------------
bool CEconItemDefinition::BInitFromTestItemKVs( int iNewDefIndex, KeyValues *pKVItem, CUtlVector<CUtlString>* pVecErrors )
{
	// The KeyValues are stored in the player entity, so we can cache our name there

	m_nDefIndex = iNewDefIndex;
	m_unSetItemRemapDefIndex = m_nDefIndex;

	bool bTestingExistingItem = pKVItem->GetBool( "test_existing_item", false );
	if ( !bTestingExistingItem )
	{
		m_pszDefinitionName = pKVItem->GetString( "name", nullptr );
		m_pszItemBaseName = pKVItem->GetString( "name", nullptr );

#ifdef CLIENT_DLL
		pKVItem->SetString( "name", VarArgs("Test Item %d", iNewDefIndex) );
#else
		pKVItem->SetString( "name", UTIL_VarArgs("Test Item %d", iNewDefIndex) );
#endif

		m_pszBaseDisplayModel = pKVItem->GetString( "model_player", nullptr );
		m_pszVisionFilteredDisplayModel = pKVItem->GetString( "model_vision_filtered", nullptr );
		m_bAttachToHands = pKVItem->GetInt( "attach_to_hands", 0 ) != 0;

		BInitVisualBlockFromKV( pKVItem );
	}

	// Handle attributes
	m_vecStaticAttributes.Purge();
	int iPaintCanIndex = pKVItem->GetInt("paintcan_index", 0);
	if ( iPaintCanIndex )
	{
		static CSchemaAttributeDefHandle pAttrDef_PaintRGB( "set item tint RGB" );

		const CEconItemDefinition *pCanDef = GetItemSchema()->GetItemDefinition(iPaintCanIndex);
		
		float flRGBVal;
		if ( pCanDef && pAttrDef_PaintRGB && FindAttribute_UnsafeBitwiseCast<attrib_value_t>( pCanDef, pAttrDef_PaintRGB, &flRGBVal ) )
		{
			static_attrib_t& StaticAttrib = m_vecStaticAttributes[ m_vecStaticAttributes.AddToTail() ];

			StaticAttrib.iDefIndex = pAttrDef_PaintRGB->GetDefinitionIndex();
			StaticAttrib.m_value.asFloat = flRGBVal;							// this is bad! but we're in crazy hack code for UI customization of item definitions that don't exist so
		}
	}

	int iUnusualEffectIndex = pKVItem->GetInt( "unusual_index", 0 );
	if ( iUnusualEffectIndex )
	{
		static CSchemaAttributeDefHandle pAttrDef_AttachParticleStatic( "attach particle effect static" );

		const attachedparticlesystem_t *pSystem = GetItemSchema()->GetAttributeControlledParticleSystem( iUnusualEffectIndex );

		if ( pAttrDef_AttachParticleStatic && pSystem )
		{
			static_attrib_t& StaticAttrib = m_vecStaticAttributes[ m_vecStaticAttributes.AddToTail() ];

			StaticAttrib.iDefIndex = pAttrDef_AttachParticleStatic->GetDefinitionIndex();
			StaticAttrib.m_value.asFloat = iUnusualEffectIndex;					// this is bad! but we're in crazy hack code for UI customization of item definitions that don't exist so
		}
	}

	return true;
}

animation_on_wearable_t *GetOrCreateAnimationActivity( perteamvisuals_t *pVisData, const char *pszActivityName )
{
	FOR_EACH_VEC( pVisData->m_Animations, i )
	{
		if ( Q_stricmp(pVisData->m_Animations[i].pszActivity, pszActivityName) == 0 )
			return &pVisData->m_Animations[i];
	}

	animation_on_wearable_t *pEntry = &pVisData->m_Animations[pVisData->m_Animations.AddToTail()];

	pEntry->iActivity = kActivityLookup_Unknown;	// We can't look it up yet, the activity list hasn't been populated.
	pEntry->pszActivity = pszActivityName;
	pEntry->iReplacement = kActivityLookup_Unknown;
	pEntry->pszReplacement = nullptr;
	pEntry->pszSequence = nullptr;
	pEntry->pszScene = nullptr;
	pEntry->pszRequiredItem = nullptr;

	return pEntry;
}

activity_on_wearable_t *GetOrCreatePlaybackActivity( perteamvisuals_t *pVisData, wearableanimplayback_t iPlayback )
{
	FOR_EACH_VEC( pVisData->m_Animations, i )
	{
		if ( pVisData->m_Activities[i].iPlayback == iPlayback )
			return &pVisData->m_Activities[i];
	}

	activity_on_wearable_t *pEntry = &pVisData->m_Activities[pVisData->m_Activities.AddToTail()];

	pEntry->iPlayback = iPlayback;
	pEntry->iActivity = kActivityLookup_Unknown;	// We can't look it up yet, the activity list hasn't been populated.
	pEntry->pszActivity = nullptr;

	return pEntry;
}

#endif // defined(CLIENT_DLL) || defined(GAME_DLL)

//-----------------------------------------------------------------------------
// Purpose: Handle parsing the per-team visual block from the keyvalues
//-----------------------------------------------------------------------------
void CEconItemDefinition::BInitVisualBlockFromKV( KeyValues *pKVItem, CUtlVector<CUtlString> *pVecErrors )
{
	// Visuals
	for ( int team = 0; team < TEAM_VISUAL_SECTIONS; team++ )
	{
		m_PerTeamVisuals[team] = nullptr;

		if ( !g_TeamVisualSections[team] )
			continue;

		KeyValues *pVisualsKV = pKVItem->FindKey( g_TeamVisualSections[team] );
		if ( pVisualsKV )
		{
			auto *pVisData = new perteamvisuals_t();
#if defined(CLIENT_DLL) || defined(GAME_DLL)
			KeyValues *pKVEntry = pVisualsKV->GetFirstSubKey();
			while ( pKVEntry )
			{
				const char *pszEntry = pKVEntry->GetName();

				if ( !Q_stricmp( pszEntry, "use_visualsblock_as_base" ) )
				{
					// Start with a copy of an existing PerTeamVisuals
					const char *pszString = pKVEntry->GetString();
					int nOverrideTeam = GetTeamVisualsFromString( pszString );
					if ( nOverrideTeam != -1 )
					{
						*pVisData = *m_PerTeamVisuals[nOverrideTeam];
					}
					else
					{
						pVecErrors->AddToTail( CFmtStr( "Unknown visuals block: %s", pszString ).Access() );
					}
				}
				else if ( !Q_stricmp( pszEntry, "attached_models" ) )
				{
					FOR_EACH_SUBKEY( pKVEntry, pKVAttachedModelData )
					{
						int iAtt = pVisData->m_AttachedModels.AddToTail();
						pVisData->m_AttachedModels[iAtt].m_iModelDisplayFlags = pKVAttachedModelData->GetInt( "model_display_flags", kAttachedModelDisplayFlag_MaskAll );
						pVisData->m_AttachedModels[iAtt].m_pszModelName = pKVAttachedModelData->GetString( "model", nullptr );
					}
				}
				else if ( !Q_stricmp( pszEntry, "attached_models_festive" ) )
				{
					FOR_EACH_SUBKEY( pKVEntry, pKVAttachedModelData )
					{
						int iAtt = pVisData->m_AttachedModelsFestive.AddToTail();
						pVisData->m_AttachedModelsFestive[iAtt].m_iModelDisplayFlags = pKVAttachedModelData->GetInt( "model_display_flags", kAttachedModelDisplayFlag_MaskAll );
						pVisData->m_AttachedModelsFestive[iAtt].m_pszModelName = pKVAttachedModelData->GetString( "model", nullptr );
					}
				}
				else if ( !Q_stricmp( pszEntry, "attached_particlesystems" ) )
				{
					FOR_EACH_SUBKEY( pKVEntry, pKVAttachedParticleSystemData )
					{
						int iAtt = pVisData->m_AttachedParticles.AddToTail();
						pVisData->m_AttachedParticles[iAtt].pszSystemName = pKVAttachedParticleSystemData->GetString( "system", nullptr );
						pVisData->m_AttachedParticles[iAtt].pszControlPoints[0] = pKVAttachedParticleSystemData->GetString( "attachment", nullptr );
						pVisData->m_AttachedParticles[iAtt].bFollowRootBone = pKVAttachedParticleSystemData->GetBool( "attach_to_rootbone" );
						pVisData->m_AttachedParticles[iAtt].iCustomType = 0;
					}
				}
				else if ( !Q_stricmp( pszEntry, "custom_particlesystem2" ) )
				{
					int iAtt = pVisData->m_AttachedParticles.AddToTail();
					pVisData->m_AttachedParticles[iAtt].pszSystemName = pKVEntry->GetString( "system", nullptr );
					pVisData->m_AttachedParticles[iAtt].iCustomType = 2;
				}
				else if ( !Q_stricmp( pszEntry, "custom_particlesystem" ) )
				{
					int iAtt = pVisData->m_AttachedParticles.AddToTail();
					pVisData->m_AttachedParticles[iAtt].pszSystemName = pKVEntry->GetString( "system", nullptr );
					pVisData->m_AttachedParticles[iAtt].iCustomType = 1;
				}
				else if ( !Q_stricmp( pszEntry, "playback_activity" ) )
				{
					FOR_EACH_SUBKEY( pKVEntry, pKVSubKey )
					{
						int iPlaybackInt = StringFieldToInt( pKVSubKey->GetName(), g_WearableAnimTypeStrings, ARRAYSIZE(g_WearableAnimTypeStrings) );
						if ( iPlaybackInt >= 0 )
						{
							activity_on_wearable_t *pEntry = GetOrCreatePlaybackActivity( pVisData, (wearableanimplayback_t)iPlaybackInt );
							pEntry->pszActivity = pKVSubKey->GetString();
						}
					}
				}
				else if ( !Q_stricmp( pszEntry, "animation_replacement" ) )
				{
					FOR_EACH_SUBKEY( pKVEntry, pKVSubKey )
					{
						animation_on_wearable_t *pEntry = GetOrCreateAnimationActivity( pVisData, pKVSubKey->GetName() );
						pEntry->pszReplacement = pKVSubKey->GetString();
					}
				}
				else if ( !Q_stricmp( pszEntry, "animation_sequence" ) )
				{
					FOR_EACH_SUBKEY( pKVEntry, pKVSubKey )
					{
						animation_on_wearable_t *pEntry = GetOrCreateAnimationActivity( pVisData, pKVSubKey->GetName() );
						pEntry->pszSequence = pKVSubKey->GetString();
					}
				}
				else if ( !Q_stricmp( pszEntry, "animation_scene" ) )
				{
					FOR_EACH_SUBKEY( pKVEntry, pKVSubKey )
					{
						animation_on_wearable_t *pEntry = GetOrCreateAnimationActivity( pVisData, pKVSubKey->GetName() );
						pEntry->pszScene = pKVSubKey->GetString();
					}
				}
				else if ( !Q_stricmp( pszEntry, "animation_required_item" ) )
				{
					FOR_EACH_SUBKEY( pKVEntry, pKVSubKey )
					{
						animation_on_wearable_t *pEntry = GetOrCreateAnimationActivity( pVisData, pKVSubKey->GetName() );
						pEntry->pszRequiredItem = pKVSubKey->GetString();
					}
				}
				else if ( !Q_stricmp( pszEntry, "player_poseparam" ) )
				{
					FOR_EACH_SUBKEY( pKVEntry, pKVSubKey )
					{
						poseparamtable_t *pPoseParam = pVisData->m_PlayerPoseParams.AddToTailGetPtr();
						pPoseParam->strName = pKVSubKey->GetName();
						pPoseParam->flValue = pKVSubKey->GetFloat();
					}
				}
				else if ( !Q_stricmp( pszEntry, "item_poseparam" ) )
				{
					FOR_EACH_SUBKEY( pKVEntry, pKVSubKey )
					{
						poseparamtable_t *pPoseParam = pVisData->m_ItemPoseParams.AddToTailGetPtr();
						pPoseParam->strName = pKVSubKey->GetName();
						pPoseParam->flValue = pKVSubKey->GetFloat();
					}
				}
				else if ( !Q_stricmp( pszEntry, "player_bodygroups" ) )
				{
					FOR_EACH_SUBKEY( pKVEntry, pKVBodygroupKey )
					{
						const char *pszBodygroupName = pKVBodygroupKey->GetName();
						int iValue = pKVBodygroupKey->GetInt();

						// Track bodygroup information for this item in particular.
						pVisData->m_Maps.m_ModifiedBodyGroupNames.Insert( pszBodygroupName, iValue );

						// Track global schema state.
						GetItemSchema()->AssignDefaultBodygroupState( pszBodygroupName, iValue );
					}
				}
				else if ( !Q_stricmp( pszEntry, "skin" ) )
				{
					pVisData->iSkin = pKVEntry->GetInt();
				}
				else if ( !Q_stricmp( pszEntry, "use_per_class_bodygroups" ) )
				{
					pVisData->bUsePerClassBodygroups = pKVEntry->GetBool();
				}
				else if ( !Q_stricmp( pszEntry, "muzzle_flash" ) )
				{
					pVisData->pszMuzzleFlash = pKVEntry->GetString();
				}
				else if ( !Q_stricmp( pszEntry, "tracer_effect" ) )
				{
					pVisData->pszTracerEffect = pKVEntry->GetString();
				}
				else if ( !Q_stricmp( pszEntry, "particle_effect" ) )
				{
					pVisData->pszParticleEffect = pKVEntry->GetString();
				}
				else if ( !Q_strnicmp( pszEntry, "custom_sound", 12 ) )			// intentionally comparing prefixes
				{
					int iIndex = 0;
					if ( pszEntry[12] )
					{
						iIndex = clamp( atoi( &pszEntry[12] ), 0, MAX_VISUALS_CUSTOM_SOUNDS-1 );
					}
					pVisData->pszCustomSounds[iIndex] = pKVEntry->GetString();
				}
				else if ( !Q_stricmp( pszEntry, "material_override" ) )
				{
					pVisData->pszMaterialOverride = pKVEntry->GetString();
				}
				else if ( !Q_strnicmp( pszEntry, "sound_", 6 ) )				// intentionally comparing prefixes
				{
					int iIndex = GetWeaponSoundFromString( &pszEntry[6] );
					if ( iIndex != -1 )
					{
						pVisData->pszWeaponSoundReplacements[iIndex] = pKVEntry->GetString();
					}
				}
				else if ( !Q_stricmp( pszEntry, "code_controlled_bodygroup" ) )
				{
					const char *pBodyGroupName = pKVEntry->GetString( "bodygroup", nullptr );
					const char *pFuncName = pKVEntry->GetString( "function", nullptr );
					if ( pBodyGroupName && pFuncName )
					{
						codecontrolledbodygroupdata_t ccbgd = { pFuncName, nullptr };
						pVisData->m_Maps.m_CodeControlledBodyGroupNames.Insert( pBodyGroupName, ccbgd );
					}
				}
				else if ( !Q_stricmp( pszEntry, "vm_bodygroup_override" ) )
				{
					pVisData->m_iViewModelBodyGroupOverride = pKVEntry->GetInt();
				}
				else if ( !Q_stricmp( pszEntry, "vm_bodygroup_state_override" ) )
				{
					pVisData->m_iViewModelBodyGroupStateOverride = pKVEntry->GetInt();
				}
				else if ( !Q_stricmp( pszEntry, "wm_bodygroup_override" ) )
				{
					pVisData->m_iWorldModelBodyGroupOverride = pKVEntry->GetInt();
				}
				else if ( !Q_stricmp( pszEntry, "wm_bodygroup_state_override" ) )
				{
					pVisData->m_iWorldModelBodyGroupStateOverride = pKVEntry->GetInt();
				}

				pKVEntry = pKVEntry->GetNextKey();
			}
#endif // defined(CLIENT_DLL) || defined(GAME_DLL)
			KeyValues *pStylesDataKV = pVisualsKV->FindKey( "styles" );
			if ( pStylesDataKV )
			{
				// Styles are only valid in the base "visuals" section.
				if ( team == 0 )
				{
					BInitStylesBlockFromKV( pStylesDataKV, pVisData, pVecErrors );
				}
				// ...but they used to be valid everywhere, so spit out a warning if people are trying to use
				// the old style of per-team styles.
				else
				{
					pVecErrors->AddToTail( "Per-team styles blocks are no longer valid. Use \"skin_red\" and \"skin_blu\" in a style entry instead." );
				}
			}

			m_PerTeamVisuals[team] = pVisData;
		}
	}
}

#if defined(CLIENT_DLL) || defined(GAME_DLL)
//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CEconItemDefinition::GeneratePrecacheModelStrings( bool bDynamicLoad, CUtlVector<const char *> *out_pVecModelStrings ) const
{
	Assert( out_pVecModelStrings );

	// Add base model.
	out_pVecModelStrings->AddToTail( GetBasePlayerDisplayModel() );

	// Add styles.
	if ( GetNumStyles() )
	{
		for ( style_index_t i=0; i<GetNumStyles(); ++i )
		{
			const CEconStyleInfo *pStyle = GetStyleInfo( i );
			Assert( pStyle );

			pStyle->GeneratePrecacheModelStringsForStyle( out_pVecModelStrings );
		}
	}

	// Precache all the attached models
	for ( int team = 0; team < TEAM_VISUAL_SECTIONS; team++ )
	{
		perteamvisuals_t *pPerTeamVisuals = GetPerTeamVisual( team );
		if ( !pPerTeamVisuals )
			continue;

		for ( int model = 0; model < pPerTeamVisuals->m_AttachedModels.Count(); model++ )
		{
			out_pVecModelStrings->AddToTail( pPerTeamVisuals->m_AttachedModels[model].m_pszModelName );
		}

		// Festive
		for ( int model = 0; model < pPerTeamVisuals->m_AttachedModelsFestive.Count(); model++ )
		{
			out_pVecModelStrings->AddToTail( pPerTeamVisuals->m_AttachedModelsFestive[model].m_pszModelName );
		}
	}

	if ( GetExtraWearableModel() )
	{
		out_pVecModelStrings->AddToTail( GetExtraWearableModel() );
	}

	if ( GetExtraWearableViewModel() )
	{
		out_pVecModelStrings->AddToTail( GetExtraWearableViewModel() );
	}

	if ( GetVisionFilteredDisplayModel() )
	{
		out_pVecModelStrings->AddToTail( GetVisionFilteredDisplayModel() );
	}

	// We don't need to cache the inventory model, because it's never loaded by the game
}

void CEconItemDefinition::GeneratePrecacheSoundStrings( bool bDynamicLoad, CUtlVector<const char *> *out_pVecSoundStrings ) const
{
	Assert( out_pVecSoundStrings );

	for ( int iTeam = 0; iTeam < TEAM_VISUAL_SECTIONS; ++iTeam )
	{
		for ( int iSound = 0; iSound < MAX_VISUALS_CUSTOM_SOUNDS; ++iSound )
		{
			const char *pSoundName = GetCustomSound( iTeam, iSound );
			if ( pSoundName && pSoundName[ 0 ] != '\0' )
			{
				out_pVecSoundStrings->AddToTail( pSoundName );
			}
		}
	}
}
#endif // #if defined(CLIENT_DLL) || defined(GAME_DLL)

//-----------------------------------------------------------------------------
const char	*CEconItemDefinition::GetDefinitionString( const char *pszKeyName, const char *pszDefaultValue ) const
{
	// !FIXME! Here we could do a dynamic lookup to apply the prefab overlay logic.
	// This could save a lot of duplicated data
	if ( m_pKVItem )
		return m_pKVItem->GetString( pszKeyName, pszDefaultValue );
	return pszDefaultValue;
}

//-----------------------------------------------------------------------------
KeyValues	*CEconItemDefinition::GetDefinitionKey( const char *pszKeyName ) const
{
	// !FIXME! Here we could do a dynamic lookup to apply the prefab overlay logic.
	// This could save a lot of duplicated data
	if ( m_pKVItem )
		return m_pKVItem->FindKey( pszKeyName );
	return nullptr;
}

//-----------------------------------------------------------------------------
// Purpose: Parse the styles sub-section of the visuals block.
//-----------------------------------------------------------------------------
void CEconItemDefinition::BInitStylesBlockFromKV( KeyValues *pKVStyles, perteamvisuals_t *pVisData, CUtlVector<CUtlString> *pVecErrors )
{
	FOR_EACH_SUBKEY( pKVStyles, pKVStyle )
	{
		CEconStyleInfo *pStyleInfo = GetItemSchema()->CreateEconStyleInfo();
		Assert( pStyleInfo );

		pStyleInfo->BInitFromKV( pKVStyle, pVecErrors );

		pVisData->m_Styles.AddToTail( pStyleInfo );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Parse one style from the styles block.
//-----------------------------------------------------------------------------
void CEconStyleInfo::BInitFromKV( KeyValues *pKVStyle, CUtlVector<CUtlString> *pVecErrors )
{
	enum { kInvalidSkinKey = -1, };

	Assert( pKVStyle );

	// A "skin" entry means "use this index for all of our teams, no matter how many we have".
	int iCommonSkin = pKVStyle->GetInt( "skin", kInvalidSkinKey );
	if ( iCommonSkin != kInvalidSkinKey )
	{
		for ( int i = 0; i < TEAM_VISUAL_SECTIONS; i++ )
		{
			m_iSkins[i] = iCommonSkin;
		}
	}

	int iCommonViewmodelSkin = pKVStyle->GetInt( "v_skin", kInvalidSkinKey );
	if ( iCommonViewmodelSkin != kInvalidSkinKey )
	{
		for ( int &iViewmodelSkin : m_iViewmodelSkins )
		{
			iViewmodelSkin = iCommonViewmodelSkin;
		}
	}

	// If we don't have a base entry, we look for a unique entry for each team. This will be
	// handled in a subclass if necessary.

	// Are we hiding additional bodygroups when this style is active?
	KeyValues *pKVHideBodygroups = pKVStyle->FindKey( "additional_hidden_bodygroups" );
	if ( pKVHideBodygroups )
	{
		FOR_EACH_SUBKEY( pKVHideBodygroups, pKVBodygroup )
		{
			m_vecAdditionalHideBodygroups.AddToTail( pKVBodygroup->GetName() );
		}
	}

	KeyValues *pKVForceBodygroups = pKVStyle->FindKey( "additional_forced_bodygroups" );
	if ( pKVForceBodygroups )
	{
		FOR_EACH_SUBKEY( pKVForceBodygroups, pKVBodygroup )
		{
			ForcedBodygroup_t forcedBodygroup;
			forcedBodygroup.m_strName = pKVBodygroup->GetName();
			forcedBodygroup.m_iValue = pKVBodygroup->GetInt();
			m_vecAdditionalForcedBodygroups.AddToTail( forcedBodygroup );
		}
	}

	// Remaining common properties.
	m_pszName = pKVStyle->GetString( "name", "#TF_UnknownStyle" );
	m_pszBasePlayerModel = pKVStyle->GetString( "model_player", nullptr );
	m_bIsSelectable = pKVStyle->GetBool( "selectable", true );
	m_pszInventoryImage = pKVStyle->GetString( "image_inventory", nullptr );
	m_bUseSmokeParticleEffect = pKVStyle->GetBool( "use_smoke_particle_effect", true );
	m_bUseCoinParticleEffect = pKVStyle->GetBool( "use_coin_particle_effect", true );

	KeyValues *pKVBodygroup = pKVStyle->FindKey( "bodygroup" );
	if ( pKVBodygroup )
	{
		m_pszBodygroupName = pKVBodygroup->GetString( "name", nullptr );
		Assert( m_pszBodygroupName );
		m_iBodygroupSubmodelIndex = pKVBodygroup->GetInt( "submodel_index", -1 );
		Assert( m_iBodygroupSubmodelIndex != -1 );
	}
}

#if defined(CLIENT_DLL) || defined(GAME_DLL)
//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CEconStyleInfo::GeneratePrecacheModelStringsForStyle( CUtlVector<const char *> *out_pVecModelStrings ) const
{
	Assert( out_pVecModelStrings );

	if ( GetBasePlayerDisplayModel() != nullptr )
	{
		out_pVecModelStrings->AddToTail( GetBasePlayerDisplayModel() );
	}
}
#endif

//-----------------------------------------------------------------------------
// Purpose:	Item definition initialization helpers.
//-----------------------------------------------------------------------------
static void RecursiveInheritKeyValues( KeyValues *out_pValues, KeyValues *pInstance )
{
	KeyValues *pPrevSubKey = nullptr;
	for ( KeyValues * pSubKey = pInstance->GetFirstSubKey(); pSubKey != nullptr; pPrevSubKey = pSubKey, pSubKey = pSubKey->GetNextKey() )
	{
		// If this assert triggers, you have an item that uses a prefab but has multiple keys with the same name
		AssertMsg2 ( !pPrevSubKey || pPrevSubKey->GetNameSymbol() != pSubKey->GetNameSymbol(),
			"Item definition \"%s\" has multiple attributes of the same name (%s) can't use prefabs", pInstance->GetName(), pSubKey->GetName() );

		KeyValues::types_t eType = pSubKey->GetDataType();
		switch ( eType )
		{
		case KeyValues::TYPE_STRING:		out_pValues->SetString( pSubKey->GetName(), pSubKey->GetString() );			break;
		case KeyValues::TYPE_INT:			out_pValues->SetInt( pSubKey->GetName(), pSubKey->GetInt() );				break;
		case KeyValues::TYPE_FLOAT:			out_pValues->SetFloat( pSubKey->GetName(), pSubKey->GetFloat() );			break;
		case KeyValues::TYPE_WSTRING:		out_pValues->SetWString( pSubKey->GetName(), pSubKey->GetWString() );		break;
		case KeyValues::TYPE_COLOR:			out_pValues->SetColor( pSubKey->GetName(), pSubKey->GetColor() ) ;			break;
		case KeyValues::TYPE_UINT64:		out_pValues->SetUint64( pSubKey->GetName(), pSubKey->GetUint64() ) ;		break;

		// "NONE" means "KeyValues"
		case KeyValues::TYPE_NONE:
		{
			// We may already have this part of the tree to stuff data into/overwrite, or we
			// may have to make a new block.
			KeyValues *pNewChild = out_pValues->FindKey( pSubKey->GetName() );
			if ( !pNewChild )
			{
				pNewChild = out_pValues->CreateNewKey();
				pNewChild->SetName( pSubKey->GetName() );
			}

			RecursiveInheritKeyValues( pNewChild, pSubKey );
			break;
		}

		case KeyValues::TYPE_PTR:
		default:
			Assert( !"Unhandled data type for KeyValues inheritance!" );
			break;
		}
	}
}

void MergeDefinitionPrefab( KeyValues *pKVWriteItem, KeyValues *pKVSourceItem )
{
	Assert( pKVWriteItem );
	Assert( pKVSourceItem );

	const char *svPrefabName = pKVSourceItem->GetString( "prefab", nullptr );
	
	if ( svPrefabName )
	{
		CUtlStringList vecPrefabs;

		Q_SplitString( svPrefabName, " ", vecPrefabs );

		// Iterate backwards so adjectives get applied over the noun prefab
		// e.g. wet scared cat would apply cat first, then scared and wet.
		FOR_EACH_VEC_BACK( vecPrefabs, i )
		{
			KeyValues *pKVPrefab = GetItemSchema()->FindDefinitionPrefabByName( vecPrefabs[i] );
			AssertMsg1( pKVPrefab, "Unable to find prefab \"%s\".", vecPrefabs[i] );

			if ( pKVPrefab )
			{
				MergeDefinitionPrefab( pKVWriteItem, pKVPrefab );
			}
		}
	}

	RecursiveInheritKeyValues( pKVWriteItem, pKVSourceItem );
}

KeyValues *CEconItemSchema::FindDefinitionPrefabByName( const char *pszPrefabName ) const
{
	int iIndex = m_dictDefinitionPrefabs.Find( pszPrefabName );
	if ( m_dictDefinitionPrefabs.IsValidIndex( iIndex ) )
		return m_dictDefinitionPrefabs[iIndex];

	return nullptr;
}

//-----------------------------------------------------------------------------
// Purpose:	Initialize the item definition
// Input:	pKVItem - The KeyValues representation of the item
//			schema - The overall item schema for this item
//			pVecErrors - An optional vector that will contain error messages if 
//				the init fails.
// Output:	True if initialization succeeded, false otherwise
//-----------------------------------------------------------------------------


#if defined( WITH_STREAMABLE_WEAPONS )
#if defined( CLIENT_DLL )
    ConVar tf_loadondemand_default("cl_loadondemand_default", "1", FCVAR_ARCHIVE | FCVAR_CLIENTDLL, "The default value for whether items should be delay loaded (1) or loaded now (0).");
#elif defined( GAME_DLL )
    // The server doesn't load on demand by default because it can crash sometimes when this is set. We need to run that down, but in the meantime 
    // we just have it load on demand.
    ConVar tf_loadondemand_default("sv_loadondemand_default", "0", FCVAR_ARCHIVE | FCVAR_GAMEDLL, "The default value for whether items should be delay loaded (1) or loaded now (0).");
#else
#error "Need to add support for streamable weapons to this configuration, or disable streamable weapons here."
#endif
#endif // WITH_STREAMABLE_WEAPONS

bool CEconItemDefinition::BInitFromKV( KeyValues *pKVItem, CUtlVector<CUtlString> *pVecErrors /* = NULL */ )
{
	// Set standard members
	m_pKVItem = new KeyValues( pKVItem->GetName() );
	MergeDefinitionPrefab( m_pKVItem, pKVItem );
	m_bEnabled = m_pKVItem->GetBool( "enabled" );

    // initializing this one first so that it will be available for all the errors below
    m_pszDefinitionName = m_pKVItem->GetString( "name", nullptr );

#if defined( WITH_STREAMABLE_WEAPONS )
    bool bGotDefault = false;
    m_bLoadOnDemand = m_pKVItem->GetBool( "loadondemand", tf_loadondemand_default.GetBool(), &bGotDefault );

    // This logging is useful for tracking down bugs that crop up because we've (possibly) swapped the default value for loadondemand.
    // But it can be removed once we're satisfied there aren't any bugs as a result of the change (when we cleanup WITH_STREAMABLE_WEAPONS).
    if (bGotDefault)
    {
        DevMsg(10, "Item %s received default value for loadondemand\n", m_pszDefinitionName);
    }
#else
    // Keep the old behavior, which is that loadondemand is defaulted to false.
    m_bLoadOnDemand = m_pKVItem->GetBool("loadondemand");
#endif

	m_nDefIndex = Q_atoi( m_pKVItem->GetName() );
	m_unMinItemLevel = (uint32)m_pKVItem->GetInt( "min_ilevel", GetItemSchema()->GetMinLevel() );
	m_unMaxItemLevel = (uint32)m_pKVItem->GetInt( "max_ilevel", GetItemSchema()->GetMaxLevel() );


	// Check for required fields
	SCHEMA_INIT_CHECK( 
		nullptr != m_pKVItem->FindKey( "name" ), 
		"Item definition %s: Missing required field \"name\"", m_pKVItem->GetName() );

	SCHEMA_INIT_CHECK( 
		nullptr != m_pKVItem->FindKey( "item_class" ), 
		"Item definition %s: Missing required field \"item_class\"", m_pKVItem->GetName() );

	// Check value ranges
	SCHEMA_INIT_CHECK( 
		m_pKVItem->GetInt( "min_ilevel" ) >= 0, 
		"Item definition %s: \"min_ilevel\" must be greater than or equal to 0", GetDefinitionName() );

	SCHEMA_INIT_CHECK( 
		m_pKVItem->GetInt( "max_ilevel" ) >= 0, 
		"Item definition %s: \"max_ilevel\" must be greater than or equal to 0", GetDefinitionName() );

	// Check for consistency

	// Get the item class
	m_pszItemClassname = m_pKVItem->GetString( "item_class", nullptr );


	// expiration data
	const char *pchExpiration = m_pKVItem->GetString( "expiration_date", nullptr );
	if( pchExpiration && pchExpiration[0] )
	{
		if ( pchExpiration[0] == '!' )
		{
			m_rtExpiration = GetItemSchema()->GetCustomExpirationDate( &pchExpiration[1] );
			SCHEMA_INIT_CHECK(
				m_rtExpiration != k_RTime32Nil,
				"Unknown/malformed expiration_date string \"%s\" in item %s.", pchExpiration, m_pszDefinitionName );
		}
		else
		{
			m_rtExpiration = CRTime::RTime32FromFmtString( "YYYY-MM-DD hh:mm:ss" , pchExpiration );

			// Check that if we convert back to a string, we get the same value.  Emit an error, but don't fail in the game code
			char rtimeBuf[k_RTimeRenderBufferSize];
			if ( Q_strcmp( CRTime::RTime32ToString( m_rtExpiration, rtimeBuf ), pchExpiration ) != 0 )
			{
#if ( defined( _MSC_VER ) && _MSC_VER >= 1900 )
#define timezone _timezone
#define daylight _daylight
#endif
				Assert( false );
				Warning( "Malformed expiration_date \"%s\" for expiration_date in item %s.  Must be of the form \"YYYY-MM-DD hh:mm:ss\".  Input: %s Output: %s InputTime: %u LocalTime: %u Timezone: %lu\n", pchExpiration, m_pszDefinitionName, pchExpiration, rtimeBuf, m_rtExpiration, CRTime::RTime32TimeCur(), timezone );
			}				
		}
	}

	// Display data
	m_pszItemBaseName = m_pKVItem->GetString( "item_name", "" ); // non-NULL to ensure we can sort
	m_pszItemTypeName = m_pKVItem->GetString( "item_type_name", "" ); // non-NULL to ensure we can sort
	m_pszItemDesc = m_pKVItem->GetString( "item_description", nullptr );
	m_pszArmoryDesc = m_pKVItem->GetString( "armory_desc", nullptr );
	m_pszInventoryModel = m_pKVItem->GetString( "model_inventory", nullptr );
	m_pszInventoryImage = m_pKVItem->GetString( "image_inventory", nullptr );

	const char* pOverlay = m_pKVItem->GetString( "image_inventory_overlay", nullptr );
	if ( pOverlay )
	{
		m_pszInventoryOverlayImages.AddToTail( pOverlay );
	}
	pOverlay = m_pKVItem->GetString( "image_inventory_overlay2", nullptr );
	if ( pOverlay )
	{
		m_pszInventoryOverlayImages.AddToTail( pOverlay );
	}

	m_iInventoryImagePosition[0] = atoi( m_pKVItem->GetString( "image_inventory_pos_x", "0" ) );
	m_iInventoryImagePosition[1] = atoi( m_pKVItem->GetString( "image_inventory_pos_y", "0" ) );
	m_iInventoryImageSize[0] = atoi( m_pKVItem->GetString( "image_inventory_size_w", "128" ) );
	m_iInventoryImageSize[1] = atoi( m_pKVItem->GetString( "image_inventory_size_h", "82" ) );
	m_iInspectPanelDistance = m_pKVItem->GetInt( "inspect_panel_dist", 70 );
	m_pszHolidayRestriction = m_pKVItem->GetString( "holiday_restriction", nullptr );
	m_nVisionFilterFlags = m_pKVItem->GetInt( "vision_filter_flags", 0 );
	m_iSubType = atoi( m_pKVItem->GetString( "subtype", "0" ) );
	m_pszBaseDisplayModel = m_pKVItem->GetString( "model_player", nullptr );
	m_iDefaultSkin = m_pKVItem->GetInt( "default_skin", -1 );
	m_pszWorldDisplayModel = m_pKVItem->GetString( "model_world", nullptr ); // Not the ideal method. c_models are better, but this is to solve a retrofit problem with the sticky launcher.
	m_pszWorldExtraWearableModel = m_pKVItem->GetString( "extra_wearable", nullptr ); 
	m_pszWorldExtraWearableViewModel = m_pKVItem->GetString( "extra_wearable_vm", nullptr );
	m_pszVisionFilteredDisplayModel = pKVItem->GetString( "model_vision_filtered", nullptr );
	m_pszBrassModelOverride = m_pKVItem->GetString( "brass_eject_model", nullptr );
	m_bHideBodyGroupsDeployedOnly = m_pKVItem->GetBool( "hide_bodygroups_deployed_only" );
	m_bAttachToHands = m_pKVItem->GetInt( "attach_to_hands", 0 ) != 0;
	m_bAttachToHandsVMOnly = m_pKVItem->GetInt( "attach_to_hands_vm_only", 0 ) != 0;
	m_bFlipViewModel = m_pKVItem->GetInt( "flip_viewmodel", 0 ) != 0;
	m_bActAsWearable = m_pKVItem->GetInt( "act_as_wearable", 0 ) != 0;
	m_bActAsWeapon = m_pKVItem->GetInt( "act_as_weapon", 0 ) != 0;
	m_bIsTool = m_pKVItem->GetBool( "is_tool", 0 ) || ( GetItemClass() && !V_stricmp( GetItemClass(), "tool" ) );
	m_iDropType = StringFieldToInt( m_pKVItem->GetString("drop_type"), g_szDropTypeStrings, ARRAYSIZE(g_szDropTypeStrings) );

	// Creation data
	m_bHidden = m_pKVItem->GetInt( "hidden", 0 ) != 0;
	m_bShouldShowInArmory = m_pKVItem->GetInt( "show_in_armory", 0 ) != 0;
	m_bBaseItem = m_pKVItem->GetInt( "baseitem", 0 ) != 0;
	m_pszItemLogClassname = m_pKVItem->GetString( "item_logname", nullptr );
	m_pszItemIconClassname = m_pKVItem->GetString( "item_iconname", nullptr );

	// Tool data
	m_pTool = nullptr;
	KeyValues *pToolDataKV = m_pKVItem->FindKey( "tool" );
	if ( pToolDataKV )
	{
		const char *pszType = pToolDataKV->GetString( "type", nullptr );
		SCHEMA_INIT_CHECK( pszType != nullptr, "Tool '%s' missing required type.", m_pKVItem->GetName() );

		// Common-to-all-tools settings.
		const char *pszUseString = pToolDataKV->GetString( "use_string", nullptr );
		const char *pszUsageRestriction = pToolDataKV->GetString( "restriction", nullptr );
		KeyValues *pToolUsageKV = pToolDataKV->FindKey( "usage" );

		// Common-to-all-tools usage capability flags.
		auto usageCapabilities = (item_capabilities_t)ITEM_CAP_TOOL_DEFAULT;
		KeyValues *pToolUsageCapsKV = pToolDataKV->FindKey( "usage_capabilities" );
		if ( pToolUsageCapsKV )
		{
			KeyValues *pEntry = pToolUsageCapsKV->GetFirstSubKey();
			while ( pEntry )
			{
				ParseCapability( usageCapabilities, pEntry );
				pEntry = pEntry->GetNextKey();
			}
		}

		m_pTool = GetItemSchema()->CreateEconToolImpl( pszType, pszUseString, pszUsageRestriction, usageCapabilities, pToolUsageKV );
		SCHEMA_INIT_CHECK( m_pTool != nullptr, "Unable to create tool implementation for '%s', of type '%s'.", m_pKVItem->GetName(), pszType );
	}

	// Bundle
	KeyValues *pBundleDataKV = m_pKVItem->FindKey( "bundle" );
	if ( pBundleDataKV )
	{
		m_BundleInfo = new bundleinfo_t();
		FOR_EACH_SUBKEY( pBundleDataKV, pKVCurItem )
		{
			CEconItemDefinition *pItemDef = GetItemSchema()->GetItemDefinitionByName( pKVCurItem->GetName() );
			SCHEMA_INIT_CHECK( pItemDef != nullptr, "Unable to find item definition '%s' for bundle '%s'.", pKVCurItem->GetName(), m_pszDefinitionName );

			m_BundleInfo->vecItemDefs.AddToTail( pItemDef );
		}

		// Only check for pack bundle if the item is actually a bundle - note that we could do this programatically by checking that all items in the bundle are flagged as a "pack item" - but for now the bundle needs to be explicitly flagged as a pack bundle.
		m_bIsPackBundle = m_pKVItem->GetInt( "is_pack_bundle", 0 ) != 0;
	}

	// capabilities
	m_iCapabilities = (item_capabilities_t)ITEM_CAP_DEFAULT;
	KeyValues *pCapsKV = m_pKVItem->FindKey( "capabilities" );
	if ( pCapsKV )
	{
		KeyValues *pEntry = pCapsKV->GetFirstSubKey();
		while ( pEntry )
		{
			ParseCapability( m_iCapabilities, pEntry );
			pEntry = pEntry->GetNextKey();
		}
	}

	// item_set
	SCHEMA_INIT_CHECK( (!m_pKVItem->GetString( "item_set", nullptr )), "Item definition '%s' specifies deprecated \"item_set\" field. Items sets are now specified only in the set itself, not on the definition.", GetDefinitionName() );

	const char *pszSetItemRemapDefIndexName = m_pKVItem->GetString( "set_item_remap", nullptr );
	if ( pszSetItemRemapDefIndexName )
	{
		const CEconItemDefinition *pRemapItemDef = GetItemSchema()->GetItemDefinitionByName( pszSetItemRemapDefIndexName );
		m_unSetItemRemapDefIndex = pRemapItemDef ? pRemapItemDef->GetDefinitionIndex() : INVALID_ITEM_DEF_INDEX;

		SCHEMA_INIT_CHECK( m_unSetItemRemapDefIndex != INVALID_ITEM_DEF_INDEX, "Unable to find set item remap definition '%s' for '%s'.", pszSetItemRemapDefIndexName, GetDefinitionName() );
		SCHEMA_INIT_CHECK( m_unSetItemRemapDefIndex != GetDefinitionIndex(), "Unable to set set item remap for definition '%s' to itself.", GetDefinitionName() );
	}
	else
	{
		m_unSetItemRemapDefIndex = GetDefinitionIndex();
	}

	// cache item map names
	m_pszArmoryRemap = m_pKVItem->GetString( "armory_remap", nullptr );

	m_pszXifierRemapClass = m_pKVItem->GetString( "xifier_class_remap", nullptr );
	m_pszParticleSuffix = m_pKVItem->GetString( "particle_suffix", nullptr );


	m_pszRemappedDefItemName = m_pKVItem->GetString( "remapped_item_def_index", nullptr );

	// Init our visuals blocks.
	BInitVisualBlockFromKV( m_pKVItem, pVecErrors );

	// Calculate our equip region mask.
	{
		m_unEquipRegionMask = 0;
		m_unEquipRegionConflictMask = 0;

		// Our equip region will come from one of two places -- either we have an "equip_regions" (plural) section,
		// in which case we have any number of regions specified; or we have an "equip_region" (singular) section
		// which will have one and exactly one region. If we have "equip_regions" (plural), we ignore whatever is
		// in "equip_region" (singular).
		//
		// Yes, this is sort of dumb.
		CUtlVector<const char *> vecEquipRegionNames;

		KeyValues *pKVMultiEquipRegions = m_pKVItem->FindKey( "equip_regions" ),
				  *pKVSingleEquipRegion = m_pKVItem->FindKey( "equip_region" );

		// Maybe we have multiple entries?
		if ( pKVMultiEquipRegions )
		{
			for ( KeyValues *pKVRegion = pKVMultiEquipRegions->GetFirstSubKey(); pKVRegion; pKVRegion = pKVRegion->GetNextKey() )
			{
				vecEquipRegionNames.AddToTail( pKVRegion->GetName() );
			}
		}
		// This is our one-and-only-one equip region.
		else if ( pKVSingleEquipRegion )
		{
			const char *pEquipRegionName = pKVSingleEquipRegion->GetString( (const char *)nullptr, nullptr );
			if ( pEquipRegionName )
			{
				vecEquipRegionNames.AddToTail( pEquipRegionName );
			}
		}

		// For each of our regions, add to our conflict mask both ourself and all the regions
		// that we conflict with.
		FOR_EACH_VEC( vecEquipRegionNames, i )
		{
			const char *pszEquipRegionName = vecEquipRegionNames[i];
			equip_region_mask_t unThisRegionMask = GetItemSchema()->GetEquipRegionMaskByName( pszEquipRegionName );

			SCHEMA_INIT_CHECK(
				unThisRegionMask != 0,
				"Item definition %s: Unable to find equip region mask for region named \"%s\"", GetDefinitionName(), vecEquipRegionNames[i] );

			m_unEquipRegionMask |= GetItemSchema()->GetEquipRegionBitMaskByName( pszEquipRegionName );
			m_unEquipRegionConflictMask |= unThisRegionMask;
		}
	}

	// Static attributes, one line each
	{
		KeyValues *pKVStaticAttrsKey = m_pKVItem->FindKey( "static_attrs" );
		if ( pKVStaticAttrsKey )
		{
			FOR_EACH_SUBKEY( pKVStaticAttrsKey, pKVKey )
			{
				static_attrib_t staticAttrib;
				CUtlString sError;
				const EStaticAttribParseResult eResult = staticAttrib.ParseFromKV_SingleLine( GetDefinitionName(), pKVKey, &sError, false );

				// A bad value leaves the attribute off, rather than giving it some other value
				if ( eResult == STATICATTRIB_PARSE_BAD_VALUE )
				{
					Warning( "%s; not applied\n", sError.Get() );
					continue;
				}

				SCHEMA_INIT_CHECK( eResult == STATICATTRIB_PARSE_OK, "%s", sError.Get() );
				m_vecStaticAttributes.AddToTail( staticAttrib );

				// Does this attribute specify a tag to apply to this item definition?
				Assert( staticAttrib.GetAttributeDefinition() );
			}
		}
	}

	// A weapon's behaviors are keys of its "weapon_data", which give it an attribute each. The
	// game reads the block's other keys, and those in its blocks.
	KeyValues *pKVWeaponData = m_pKVItem->FindKey( "weapon_data" );
	if ( pKVWeaponData )
	{
		FOR_EACH_VALUE( pKVWeaponData, pKVKey )
		{
			const CEconItemAttributeDefinition *pAttrDef = GetItemSchema()->GetAttributeDefinitionByWeaponDataKey( pKVKey->GetName() );
			if ( !pAttrDef )
				continue;

			static_attrib_t staticAttrib;
			CUtlString sError;
			const EStaticAttribParseResult eResult = staticAttrib.ParseValue( GetDefinitionName(), pKVKey->GetName(), pAttrDef, pKVKey->GetString(), &sError );
			if ( eResult == STATICATTRIB_PARSE_BAD_VALUE )
			{
				Warning( "%s; not applied\n", sError.Get() );
				continue;
			}

			SCHEMA_INIT_CHECK( eResult == STATICATTRIB_PARSE_OK, "%s", sError.Get() );
			m_vecStaticAttributes.AddToTail( staticAttrib );
		}
	}

	// Attributes were once also given in "attributes" blocks, which are no longer read
	SCHEMA_INIT_CHECK(
		!m_pKVItem->FindKey( "attributes" ),
		"Item definition %s: \"attributes\" is no longer read, list them in \"static_attrs\"", GetDefinitionName() );

	// Initialize tags based on all static attributes for this item.
	for ( const static_attrib_t& attr : m_vecStaticAttributes )
	{
		const econ_tag_handle_t tag = attr.GetAttributeDefinition()->GetItemDefinitionTag();
		if ( tag != INVALID_ECON_TAG_HANDLE )
		{
			m_vecTags.AddToTail( tag );
		}
	}

	// Auto-generate tags based on capabilities.
	for ( int i = 0; i < NUM_ITEM_CAPS; i++ )
	{
		if ( m_iCapabilities & (1 << i) )
		{
			m_vecTags.AddToTail( GetItemSchema()->GetHandleForTag( CFmtStr( "auto__cap_%s", g_Capabilities[i] ).Get() ) );
		}
	}

	// Initialize used-specified tags for this item if present.
	KeyValues *pKVTags = m_pKVItem->FindKey( "tags" );
	if ( pKVTags )
	{
		FOR_EACH_SUBKEY( pKVTags, pKVTag )
		{
			m_vecTags.AddToTail( GetItemSchema()->GetHandleForTag( pKVTag->GetName() ) );
		}
	}

	return SCHEMA_INIT_SUCCESS();
}

bool CEconItemDefinition::BPostInit( CUtlVector<CUtlString> *pVecErrors /*= NULL*/ )
{
	const IEconTool *pTool = GetEconTool();
	if ( pTool && !const_cast<IEconTool *>( pTool )->BFinishInitialization() )
	{
	}

	if ( m_pszRemappedDefItemName )
	{
		const CEconItemDefinition *pDef = GetItemSchema()->GetItemDefinitionByName( m_pszRemappedDefItemName );
		SCHEMA_INIT_CHECK( pDef != nullptr, "Can't find remapped item %s", m_pszRemappedDefItemName );

		m_nRemappedDefIndex = pDef->GetDefinitionIndex();
	}

	return SCHEMA_INIT_SUCCESS();
}


//-----------------------------------------------------------------------------
// Purpose:	Parses one attribute assignment from content, such as a line of an
//			item's "static_attrs"
//-----------------------------------------------------------------------------
EStaticAttribParseResult static_attrib_t::ParseFromKV_SingleLine( const char *pszContext, KeyValues *pKVAttribute, CUtlString *pError, bool bAllowAlias /* = true */ )
{
	Assert( pError );

	const char *pszName = pKVAttribute->GetName();
	const CEconItemAttributeDefinition *pAttrDef = GetItemSchema()->GetAttributeDefinitionByName( pszName, bAllowAlias );
	if ( !pAttrDef )
	{
		// The schema names attributes by their definitions' names, leaving aliases to other content
		const CEconItemAttributeDefinition *pAliasedDef = bAllowAlias ? nullptr : GetItemSchema()->GetAttributeDefinitionByName( pszName );
		if ( pAliasedDef )
		{
			pError->Format( "Context '%s': Attribute \"%s\" is an alias, use \"%s\"", pszContext, pszName, pAliasedDef->GetDefinitionName() );
		}
		else
		{
			pError->Format( "Context '%s': Attribute \"%s\" did not match any attribute definitions", pszContext, pszName );
		}
		return STATICATTRIB_PARSE_BAD_NAME;
	}

	return ParseValue( pszContext, pszName, pAttrDef, pKVAttribute->GetString( nullptr, nullptr ), pError );
}


//-----------------------------------------------------------------------------
// Purpose:	Parses the value of an attribute assignment from content
//-----------------------------------------------------------------------------
EStaticAttribParseResult static_attrib_t::ParseValue( const char *pszContext, const char *pszName, const CEconItemAttributeDefinition *pAttrDef, const char *pszValue, CUtlString *pError )
{
	Assert( pAttrDef );
	Assert( pError );

	if ( pAttrDef->BIsSetBonusAttribute() )
	{
		pError->Format( "Context '%s': Attribute \"%s\" is a set bonus attribute and not supported here", pszContext, pszName );
		return STATICATTRIB_PARSE_SET_BONUS;
	}

	iDefIndex = pAttrDef->GetDefinitionIndex();

	const ISchemaAttributeType *pAttrType = pAttrDef->GetAttributeType();
	Assert( pAttrType );
	pAttrType->InitializeNewEconAttributeValue( &m_value );

	CUtlString sValueError;
	if ( !pAttrDef->BParseValue( pszValue, &m_value, &sValueError ) )
	{
		pAttrType->UnloadEconAttributeValue( &m_value );
		m_value.asBlobPointer = nullptr;

		pError->Format( "Context '%s': Attribute \"%s\" %s", pszContext, pszName, sValueError.Get() );
		return STATICATTRIB_PARSE_BAD_VALUE;
	}

	return STATICATTRIB_PARSE_OK;
}



bool CEconItemDefinition::BInitItemMappings( CUtlVector<CUtlString> *pVecErrors )
{
	// Armory remapping
	if ( m_pszArmoryRemap && m_pszArmoryRemap[0] )
	{
		const CEconItemDefinition *pDef = GetItemSchema()->GetItemDefinitionByName( m_pszArmoryRemap );
		if ( pDef )
		{
			m_iArmoryRemap = pDef->GetDefinitionIndex();
		}

		SCHEMA_INIT_CHECK( 
			pDef != nullptr,
			"Item %s: Armory remap definition \"%s\" was not found", m_pszItemBaseName, m_pszArmoryRemap );
	}

	return SCHEMA_INIT_SUCCESS();
}

const char* CEconItemDefinition::GetIconURL( const char* pszKey ) const
{
	auto idx = m_pDictIcons->Find( pszKey );
	if ( idx == m_pDictIcons->InvalidIndex() )
	{
		return nullptr;
	}

	return (*m_pDictIcons)[ idx ];
}

//-----------------------------------------------------------------------------
// Purpose: Generate and return a random level according to whatever leveling
//			curve this definition uses.
//-----------------------------------------------------------------------------
uint32 CEconItemDefinition::RollItemLevel( void ) const
{
	return RandomInt( GetMinLevel(), GetMaxLevel() );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CEconItemDefinition::IterateAttributes( IEconItemAttributeIterator *pIterator ) const
{
	FOR_EACH_VEC( GetStaticAttributes(), i )
	{
		const static_attrib_t& staticAttrib = GetStaticAttributes()[i];
		

		const CEconItemAttributeDefinition *pAttrDef = GetItemSchema()->GetAttributeDefinition( staticAttrib.iDefIndex );
		if ( !pAttrDef )
			continue;

		const ISchemaAttributeType *pAttrType = pAttrDef->GetAttributeType();
		Assert( pAttrType );

		if ( !pAttrType->OnIterateAttributeValue( pIterator, pAttrDef, staticAttrib.m_value ) )
			return;
	}
}

#if defined(CLIENT_DLL) || defined(GAME_DLL)
//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
Activity CEconItemDefinition::GetActivityOverride( int iTeam, Activity baseAct ) const
{
	int iAnims = GetNumAnimations( iTeam );
	for ( int i = 0; i < iAnims; i++ )
	{
		animation_on_wearable_t *pData = GetAnimationData( iTeam, i );
		if ( !pData )
			continue;
		if ( pData->iActivity == kActivityLookup_Unknown )
		{
			pData->iActivity = ActivityList_IndexForName( pData->pszActivity );
		}

		if ( pData->iActivity == baseAct )
		{
			if ( pData->iReplacement == kActivityLookup_Unknown )
			{
				pData->iReplacement = ActivityList_IndexForName( pData->pszReplacement );
			}

			if ( pData->iReplacement > 0 )
			{
				return (Activity) pData->iReplacement;
			}
		}
	}

	return baseAct;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
const char *CEconItemDefinition::GetActivityOverride( int iTeam, const char *pszActivity ) const
{
	int iAnims = GetNumAnimations( iTeam );
	for ( int i = 0; i < iAnims; i++ )
	{
		animation_on_wearable_t *pData = GetAnimationData( iTeam, i );
		if ( Q_stricmp( pszActivity, pData->pszActivity ) == 0 )
			return pData->pszReplacement;
	}

	return nullptr;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
const char *CEconItemDefinition::GetReplacementForActivityOverride( int iTeam, Activity baseAct ) const
{
	int iAnims = GetNumAnimations( iTeam );
	for ( int i = 0; i < iAnims; i++ )
	{
		animation_on_wearable_t *pData = GetAnimationData( iTeam, i );
		if ( pData->iActivity == kActivityLookup_Unknown )
		{
			pData->iActivity = ActivityList_IndexForName( pData->pszActivity );
		}
		if ( pData && pData->iActivity == baseAct )
			return pData->pszReplacement;
	}

	return nullptr;
}

//-----------------------------------------------------------------------------
// Purpose: Returns true if the content for this item view should be streamed. If false,
//			it should be preloaded.
//-----------------------------------------------------------------------------

// DO NOT MERGE THIS CONSOLE VARIABLE TO REL WE SHOULD NOT SHIP THIS OH GOD

bool CEconItemDefinition::IsContentStreamable() const
{
	if ( !BLoadOnDemand() )
		return false;
		
	return true;
}
#endif // defined(CLIENT_DLL) || defined(GAME_DLL)

RETURN_ATTRIBUTE_STRING_F( CEconItemDefinition::GetIconDisplayModel, "icon display model", m_pszWorldDisplayModel );


//-----------------------------------------------------------------------------
// Purpose: Adds a foreign item definition to local definition mapping for a 
//			foreign app
//-----------------------------------------------------------------------------
void CForeignAppImports::AddMapping( uint16 unForeignDefIndex, const CEconItemDefinition *pDefn )
{
	m_mapDefinitions.InsertOrReplace( unForeignDefIndex, pDefn );
}


//-----------------------------------------------------------------------------
// Purpose: Adds a foreign item definition to local definition mapping for a 
//			foreign app
//-----------------------------------------------------------------------------
const CEconItemDefinition *CForeignAppImports::FindMapping( uint16 unForeignDefIndex ) const
{
	int i = m_mapDefinitions.Find( unForeignDefIndex );
	if( m_mapDefinitions.IsValidIndex( i ) )
		return m_mapDefinitions[i];
	else
		return nullptr;
}

//-----------------------------------------------------------------------------
// Purpose:	Constructor
//-----------------------------------------------------------------------------
CEconItemSchema::CEconItemSchema( )
: 	m_unResetCount( 0 )
,	m_pKVRawDefinition( nullptr )
,	m_mapAttributes( DefLessFunc(int) )
,	m_dictAttributesByName( k_eDictCompareTypeCaseInsensitive )
,	m_dictAttributeAliases( k_eDictCompareTypeCaseInsensitive )
,	m_dictAttributesByWeaponDataKey( k_eDictCompareTypeCaseInsensitive )
,	m_dictWarnedAttributeNames( k_eDictCompareTypeCaseInsensitive )
,	m_mapItemsSorted( DefLessFunc(int) )
,	m_mapToolsItems( DefLessFunc(int) )
,	m_mapPaintKitTools( DefLessFunc(uint32) )
,	m_mapPaintCanTools( DefLessFunc(attrib_value_t) )
,	m_mapBaseItems( DefLessFunc(int) )
,	m_unVersion( 0 )
#if defined(CLIENT_DLL) || defined(GAME_DLL)
,	m_pDefaultItemDefinition( nullptr )
#endif
,	m_dictItemSets( k_eDictCompareTypeCaseInsensitive )
,	m_dictDefinitionPrefabs( k_eDictCompareTypeCaseInsensitive )
,	m_mapAttributeControlledParticleSystems( DefLessFunc(int) )
,	m_dictDefaultBodygroupState( k_eDictCompareTypeCaseInsensitive )
#if   defined(CLIENT_DLL) || defined(GAME_DLL)
,	m_pDelayedSchemaData( nullptr )
#endif
{
	Reset();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
IEconTool *CEconItemSchema::CreateEconToolImpl( const char *pszToolType, const char *pszUseString, const char *pszUsageRestriction, item_capabilities_t unCapabilities, KeyValues *pUsageKV )
{
	if ( pszToolType )
	{
		if ( !V_stricmp( pszToolType, "duel_minigame" ) )
		{
			// Error checking -- make sure we aren't setting properties in the schema that we don't support.
			if ( pszUsageRestriction )					return nullptr;
			if ( unCapabilities != ITEM_CAP_NONE )		return nullptr;
			if ( pUsageKV )								return nullptr;
				
			return new CEconTool_DuelingMinigame( pszToolType, pszUseString );
		}

		if ( !V_stricmp( pszToolType, "noise_maker" ) )
		{
			// Error checking -- make sure we aren't setting properties in the schema that we don't support.
			if ( pszUsageRestriction )					return nullptr;
			if ( unCapabilities != ITEM_CAP_NONE )		return nullptr;
			if ( pUsageKV )								return nullptr;

			return new CEconTool_Noisemaker( pszToolType, pszUseString );
		}

		if ( !V_stricmp( pszToolType, "wrapped_gift" ) )
		{
			// Error checking -- make sure we aren't setting properties in the schema that we don't support.
			if ( pszUsageRestriction )					return nullptr;

			return new CEconTool_WrappedGift( pszToolType, pszUseString, unCapabilities, pUsageKV );
		}

		if ( !V_stricmp( pszToolType, "backpack_expander" ) )
		{
			// Error checking -- make sure we aren't setting properties in the schema that we don't support.
			if ( pszUsageRestriction )					return nullptr;
			if ( unCapabilities != ITEM_CAP_NONE )		return nullptr;

			return new CEconTool_BackpackExpander( pszToolType, pszUseString, pUsageKV );
		}

		if ( !V_stricmp( pszToolType, "account_upgrade_to_premium" ) )
		{
			// Error checking -- make sure we aren't setting properties in the schema that we don't support.
			if ( pszUsageRestriction )					return nullptr;
			if ( unCapabilities != ITEM_CAP_NONE )		return nullptr;
			if ( pUsageKV )								return nullptr;

			return new CEconTool_AccountUpgradeToPremium( pszToolType, pszUseString );
		}

		if ( !V_stricmp( pszToolType, "claimcode" ) )
		{
			// Error checking -- make sure we aren't setting properties in the schema that we don't support.
			if ( pszUsageRestriction )					return nullptr;
			if ( unCapabilities != ITEM_CAP_NONE )		return nullptr;

			return new CEconTool_ClaimCode( pszToolType, pszUseString, pUsageKV );
		}

		if ( !V_stricmp( pszToolType, "gift" ) )
		{
			// Error checking -- make sure we aren't setting properties in the schema that we don't support.
			if ( pszUsageRestriction )					return nullptr;
			if ( unCapabilities != ITEM_CAP_NONE )		return nullptr;

			return new CEconTool_Gift( pszToolType, pszUseString, pUsageKV );
		}

		if ( !V_stricmp( pszToolType, "keyless_case" ) )
		{
			// Error checking -- make sure we aren't setting properties in the schema that we don't support.
			if ( pszUsageRestriction )					return nullptr;
			if ( unCapabilities != ITEM_CAP_NONE )		return nullptr;

			return new CEconTool_KeylessCase( pszToolType, pszUseString );
		}

		if ( !V_stricmp( pszToolType, "paint_can" ) )
		{
			// Error checking -- make sure we aren't setting properties in the schema that we don't support.
			if ( pszUsageRestriction )					return nullptr;
			if ( pUsageKV )								return nullptr;

			return new CEconTool_PaintCan( pszToolType, unCapabilities );
		}

		if ( !V_stricmp( pszToolType, "name" ) )
		{
			// Error checking -- make sure we aren't setting properties in the schema that we don't support.
			if ( pszUsageRestriction )					return nullptr;
			if ( pUsageKV )								return nullptr;

			return new CEconTool_NameTag( pszToolType, unCapabilities );
		}

		if ( !V_stricmp( pszToolType, "desc" ) )
		{
			// Error checking -- make sure we aren't setting properties in the schema that we don't support.
			if ( pszUsageRestriction )					return nullptr;
			if ( pUsageKV )								return nullptr;

			return new CEconTool_DescTag( pszToolType, unCapabilities );
		}

		if ( !V_stricmp( pszToolType, "decoder_ring" ) )
		{
			// Error checking -- make sure we aren't setting properties in the schema that we don't support.
			if ( pUsageKV )								return nullptr;

			return new CEconTool_CrateKey( pszToolType, pszUsageRestriction, unCapabilities );
		}

		if ( !V_stricmp( pszToolType, "customize_texture_item" ) )
		{
			// Error checking -- make sure we aren't setting properties in the schema that we don't support.
			if ( pszUsageRestriction )					return nullptr;
			if ( pUsageKV )								return nullptr;

			return new CEconTool_CustomizeTexture( pszToolType, unCapabilities );
		}

		if ( !V_stricmp( pszToolType, "gift_wrap" ) )
		{
			// Error checking -- make sure we aren't setting properties in the schema that we don't support.
			if ( pszUsageRestriction )					return nullptr;

			return new CEconTool_GiftWrap( pszToolType, pszUseString, unCapabilities, pUsageKV );
		}

		if ( !V_stricmp( pszToolType, "wedding_ring" ) )
		{
			// Error checking -- make sure we aren't setting properties in the schema that we don't support.
			if ( pszUsageRestriction )					return nullptr;
			if ( pUsageKV )								return nullptr;

			return new CEconTool_WeddingRing( pszToolType, pszUseString, unCapabilities );
		}

		if ( !V_stricmp( pszToolType, "apply_custom_attrib" ) )
		{
			// Error checking -- make sure we aren't setting properties in the schema that we don't support.
			if ( pszUsageRestriction )					return nullptr;
			
			return new CEconTool_UpgradeCard( pszToolType, pszUseString, unCapabilities, pUsageKV );
		}

		if ( !V_stricmp( pszToolType, "killstreakifier" ) )
		{
			// Error checking -- make sure we aren't setting properties in the schema that we don't support.
			if ( pszUsageRestriction )					return nullptr;

			return new CEconTool_KillStreakifier( pszToolType, pszUseString, unCapabilities, pUsageKV );
		}

		if( !V_stricmp( pszToolType, "dynamic_recipe" ) )
		{
			// Error checking -- make sure we aren't setting properties in the schema that we don't support.
			if ( pszUsageRestriction )					return nullptr;
			
			return new CEconTool_ItemDynamicRecipe( pszToolType, pszUseString, unCapabilities, pUsageKV );
		}

		if ( !V_stricmp( pszToolType, "item_eater_recharger" ) )
		{
			// Error checking -- make sure we aren't setting properties in the schema that we don't support.
			if ( pszUsageRestriction )					return nullptr;

			return new CEconTool_ItemEaterRecharger( pszToolType, pszUseString, unCapabilities, pUsageKV );
		}

		if ( !V_stricmp( pszToolType, "class_transmogrifier" ) )
		{
			// Error checking -- make sure we aren't setting properties in the schema that we don't support.
			if ( pszUsageRestriction )					return nullptr;

			return new CEconTool_ClassTransmogrifier( pszToolType, pszUseString, unCapabilities, pUsageKV );
		}

		if ( !V_stricmp( pszToolType, "duck_token" ) )
		{
			// Error checking -- make sure we aren't setting properties in the schema that we don't support.
			if ( pszUsageRestriction )					return nullptr;
			if ( pUsageKV )								return nullptr;

			return new CEconTool_DuckToken( pszToolType, unCapabilities );
		}

		if ( !V_stricmp( pszToolType, "grant_operation_pass" ) )
		{
			// Error checking -- make sure we aren't setting properties in the schema that we don't support.
			if ( pszUsageRestriction )					return nullptr;

			return new CEconTool_GrantOperationPass( pszToolType, pszUseString, unCapabilities, pUsageKV );
		}

		if ( !V_stricmp( pszToolType, "paintkit_weapon_festivizer" ) )
		{
			return new CEconTool_Festivizer( pszToolType, pszUseString, unCapabilities, pUsageKV );
		}

		if ( !V_stricmp( pszToolType, "unusualifier" ) )
		{
			return new CEconTool_Unusualifier( pszToolType, pszUseString, unCapabilities, pUsageKV );
		}

		if ( !V_stricmp( pszToolType, "paintkit" ) )
		{
			return new CEconTool_PaintKit( pszToolType, pszUseString, unCapabilities );
		}
	}

	// Default behavior.
	return new CEconTool_Default( pszToolType, pszUseString, pszUsageRestriction, unCapabilities );
}

CItemSelectionCriteria *CEconItemSchema::CreateItemCriteria( const char *pszContext, KeyValues *pItemCriteriaKV, CUtlVector<CUtlString> *pVecErrors /*= NULL*/ )
{
	auto *pCriteria = new CItemSelectionCriteria;
	if ( pCriteria->BInitFromKV( pItemCriteriaKV ) )
	{
		return pCriteria;
	}

	delete pCriteria;
	return nullptr;
}


//-----------------------------------------------------------------------------
// Purpose:	Resets the schema to before BInit was called
//-----------------------------------------------------------------------------
void CEconItemSchema::Reset( void )
{
	++m_unResetCount;

	m_unMinLevel = 0;
	m_unMaxLevel = 0;
	m_unVersion = 0;
	FOR_EACH_VEC( m_vecAttributeTypes, i )
	{
		delete m_vecAttributeTypes[i].m_pAttrType;
	}
	m_vecAttributeTypes.Purge();
	m_mapItems.PurgeAndDeleteElements();
	m_mapItems.Purge();
	m_mapItemsName.Purge();
	m_mapItemsSorted.Purge();
	m_mapToolsItems.Purge();
	m_mapPaintKitTools.Purge();
	m_mapPaintCanTools.Purge();
	m_mapBaseItems.Purge();
	m_dictItemSets.PurgeAndDeleteElements();
	m_mapAttributeControlledParticleSystems.Purge();

	m_mapAttributes.Purge();
	m_dictAttributesByName.Purge();
	m_dictAttributeAliases.Purge();
	m_dictAttributesByWeaponDataKey.Purge();
	m_vecAttributesByIndex.Purge();
	if ( m_pKVRawDefinition )
	{
		m_pKVRawDefinition->deleteThis();
		m_pKVRawDefinition = nullptr;
	}

#if defined(CLIENT_DLL) || defined(GAME_DLL)
	delete m_pDefaultItemDefinition;
	m_pDefaultItemDefinition = nullptr;
#endif

	for ( int idx = m_dictDefinitionPrefabs.First(); m_dictDefinitionPrefabs.IsValidIndex( idx ); idx = m_dictDefinitionPrefabs.Next( idx ) )
	{
		m_dictDefinitionPrefabs[idx]->deleteThis();
	}
	m_dictDefinitionPrefabs.Purge();

	m_vecEquipRegionsList.Purge();
}


//-----------------------------------------------------------------------------
// Purpose:	Operator=
//-----------------------------------------------------------------------------
CEconItemSchema &CEconItemSchema::operator=( CEconItemSchema &rhs )
{
	Reset();
	BInitSchema( rhs.m_pKVRawDefinition );
	return *this;
}

//-----------------------------------------------------------------------------
// Initializes the schema, given KV filename
//-----------------------------------------------------------------------------
bool CEconItemSchema::BInit( const char *fileName, const char *pathID, CUtlVector<CUtlString> *pVecErrors /* = NULL */)
{
	Reset();

	// Read the raw data
	CUtlBuffer bufRawData;
	bool bReadFileOK = g_pFullFileSystem->ReadFile( fileName, pathID, bufRawData );
	SCHEMA_INIT_CHECK( bReadFileOK, "Cannot load file '%s'", fileName );

	// Do we need to check the signature?
	#if defined(TF_DLL) || defined(TF_CLIENT_DLL)
	{
		bool bSignatureValid = TF_CheckSignature(fileName, pathID, bufRawData);
		SCHEMA_INIT_CHECK(bSignatureValid, "'%s' is corrupt.  Please verify your local game files.  (https://support.steampowered.com/kb_article.php?ref=2037-QEUH-3335)", fileName);
		
	}
	#endif

	// Compute version hash
	CSHA1 sha1;
	sha1.Update( (unsigned char *)bufRawData.Base(), bufRawData.Size() );
	sha1.Final();
	sha1.GetHash( m_schemaSHA.m_shaDigest );

	// Wrap it with a text buffer reader
	CUtlBuffer bufText( bufRawData.Base(), bufRawData.TellPut(), CUtlBuffer::READ_ONLY | CUtlBuffer::TEXT_BUFFER );

	// Use the standard init path
	return BInitTextBuffer( bufText, pVecErrors );
}

//-----------------------------------------------------------------------------
// Checks that binary KeyValues only hold the types the text format produces,
// since the data may come from a server
//-----------------------------------------------------------------------------
static bool BBinaryKeyValuesTypesValid( KeyValues *pKV )
{
	for ( ; pKV; pKV = pKV->GetNextKey() )
	{
		switch ( pKV->GetDataType() )
		{
		case KeyValues::TYPE_NONE:
			if ( !BBinaryKeyValuesTypesValid( pKV->GetFirstSubKey() ) )
				return false;
			break;
		case KeyValues::TYPE_STRING:
		case KeyValues::TYPE_INT:
		case KeyValues::TYPE_UINT64:
		case KeyValues::TYPE_FLOAT:
			break;
		default:
			return false;
		}
	}
	return true;
}

//-----------------------------------------------------------------------------
// Initializes the schema, given KV in binary form
//-----------------------------------------------------------------------------
bool CEconItemSchema::BInitBinaryBuffer( CUtlBuffer &buffer, CUtlVector<CUtlString> *pVecErrors /* = NULL */ )
{
	Reset();
	m_pKVRawDefinition = new KeyValues( "CEconItemSchema" );
	if ( m_pKVRawDefinition->ReadAsBinary( buffer ) )
	{
		if ( !BBinaryKeyValuesTypesValid( m_pKVRawDefinition ) )
		{
			if ( pVecErrors )
			{
				pVecErrors->AddToTail( "Unexpected value type in binary keyvalues" );
			}
			return false;
		}

		return BInitSchema( m_pKVRawDefinition, pVecErrors )
			&& BPostSchemaInit( pVecErrors );
	}
	if ( pVecErrors )
	{
		pVecErrors->AddToTail( "Error parsing keyvalues" );
	}
	return false;
}

unsigned char g_sha1ItemSchemaText[ k_cubHash ];

//-----------------------------------------------------------------------------
// Initializes the schema, given KV in text form
//-----------------------------------------------------------------------------
bool CEconItemSchema::BInitTextBuffer( CUtlBuffer &buffer, CUtlVector<CUtlString> *pVecErrors /* = NULL */ )
{
	// Save off the hash into a global variable, so VAC can check it
	// later
	GenerateHash( g_sha1ItemSchemaText, buffer.Base(), buffer.TellPut() );

	Reset();
	m_pKVRawDefinition = new KeyValues( "CEconItemSchema" );
	if ( m_pKVRawDefinition->LoadFromBuffer( nullptr, buffer ) )
	{
		return BInitSchema( m_pKVRawDefinition, pVecErrors )
			&& BPostSchemaInit( pVecErrors );
	}
	if ( pVecErrors )
	{
		pVecErrors->AddToTail( "Error parsing keyvalues" );
	}
	return false;
}

bool CEconItemSchema::DumpItems ( const char *fileName, const char *pathID )
{
	// create a write file
	FileHandle_t f = g_pFullFileSystem->Open(fileName, "wb", pathID);

	if ( f == FILESYSTEM_INVALID_HANDLE )
	{
		DevMsg(1, "CEconItemSchema::DumpItems: couldn't open file \"%s\" in path \"%s\".\n", 
			fileName?fileName:"NULL", pathID?pathID:"NULL" );
		return false;
	}

	CUtlSortVector< KeyValues*, CUtlSortVectorKeyValuesByName > vecSortedItems;

	FOR_EACH_MAP_FAST( m_mapItems, i )
	{
		vecSortedItems.InsertNoSort( m_mapItems[ i ]->GetRawDefinition() );
	}
	vecSortedItems.RedoSort();

	CUtlBuffer buf;
	FOR_EACH_VEC( vecSortedItems, i )
	{
		vecSortedItems[i]->RecursiveSaveToFile( buf, 0, true );
	}

	int iBufSize = buf.GetBytesRemaining();
	bool bSuccess = false;
	if ( g_pFullFileSystem->Write(buf.PeekGet(), iBufSize, f) == iBufSize )
		bSuccess = true;

	g_pFullFileSystem->Close(f);

	return bSuccess;
}

//-----------------------------------------------------------------------------
// Called once the price sheet's been loaded
//-----------------------------------------------------------------------------


#if defined(CLIENT_DLL) || defined(GAME_DLL)
//-----------------------------------------------------------------------------
// Set up the buffer to use to reinitialize our schema next time we can do so safely.
//-----------------------------------------------------------------------------
bool CEconItemSchema::MaybeInitFromBuffer( IDelayedSchemaData *pDelayedSchemaData )
{
	bool bDidInit = false;

	// Use whatever our most current data block is.
	if ( m_pDelayedSchemaData )
	{
		delete m_pDelayedSchemaData;
	}

	m_pDelayedSchemaData = pDelayedSchemaData;

#ifdef CLIENT_DLL
	// If we aren't in a game we can parse immediately now.
	if ( !engine->IsInGame() )
	{
		(void)BInitFromDelayedBuffer();
		bDidInit = true;
	}
#endif // CLIENT_DLL

	return bDidInit;
}

//-----------------------------------------------------------------------------
// We're in a safe place to change the contents of the schema, so do so and clean
// up whatever memory we were using.
//-----------------------------------------------------------------------------
bool CEconItemSchema::BInitFromDelayedBuffer()
{
	if ( !m_pDelayedSchemaData )
		return true;

	bool bSuccess = m_pDelayedSchemaData->InitializeSchema( this );
	delete m_pDelayedSchemaData;
	m_pDelayedSchemaData = nullptr;
	 
	// We just got a new schema.  We need another PostInit()
	ItemSystem()->PostInit();

	return bSuccess;
}
#endif // CLIENT_DLL || GAME_DLL

static void CalculateKeyValuesCRCRecursive( KeyValues *pKV, CRC32_t *crc, bool bIgnoreName = false )
{
	// Hash in the key name in LOWERCASE.  Keyvalues files are not deterministic due
	// to the case insensitivity of the keys and the dependence on the existing
	// state of the name table upon entry.
	if ( !bIgnoreName )
	{
		const char *s = pKV->GetName();  
		for (;;)
		{
			unsigned char x = tolower(*s);
			CRC32_ProcessBuffer( crc, &x, 1 ); // !SPEED! This is slow, but it works.
			if (*s == '\0') break;
			++s;
		}
	}

	// Now hash in value, depending on type
	// !FIXME! This is not byte-order independent!
	switch ( pKV->GetDataType() )
	{
	case KeyValues::TYPE_NONE:
		{
			FOR_EACH_SUBKEY( pKV, pChild )
			{
				CalculateKeyValuesCRCRecursive( pChild, crc );
			}
			break;
		}
	case KeyValues::TYPE_STRING:
		{
			const char *val = pKV->GetString();
			CRC32_ProcessBuffer( crc, val, strlen(val)+1 );
			break;
		}

	case KeyValues::TYPE_INT:
		{
			int val = pKV->GetInt();
			CRC32_ProcessBuffer( crc, &val, sizeof(val) );
			break;
		}

	case KeyValues::TYPE_UINT64:
		{
			uint64 val = pKV->GetUint64();
			CRC32_ProcessBuffer( crc, &val, sizeof(val) );
			break;
		}

	case KeyValues::TYPE_FLOAT:
		{
			float val = pKV->GetFloat();
			CRC32_ProcessBuffer( crc, &val, sizeof(val) );
			break;
		}
	case KeyValues::TYPE_COLOR:
		{
			int val = pKV->GetColor().GetRawColor();
			CRC32_ProcessBuffer( crc, &val, sizeof(val) );
			break;
		}

	default:
	case KeyValues::TYPE_PTR:
	case KeyValues::TYPE_WSTRING:
		{
			Assert( !"Unsupport data type!" );
			break;
		}
	}
}

uint32 CEconItemSchema::CalculateKeyValuesVersion( KeyValues *pKV )
{
	CRC32_t crc;
	CRC32_Init( &crc );

	// Calc CRC recursively.  Ignore the very top-most
	// key name, which isn't set consistently
	CalculateKeyValuesCRCRecursive( pKV, &crc, true );
	CRC32_Final( &crc );
	return crc;
}

bool CEconItemSchema::IsValidClass( equipped_class_t unClass ) const
{
	return IsValidTFPlayerClass( unClass );
}

bool CEconItemSchema::IsValidItemSlot( equipped_slot_t unSlot ) const
{
	return ::IsValidItemSlot( unSlot );
}

//-----------------------------------------------------------------------------
// Purpose:	Initializes the schema
// Input:	pKVRawDefinition - The raw KeyValues representation of the schema
//			pVecErrors - An optional vector that will contain error messages if 
//				the init fails.
// Output:	True if initialization succeeded, false otherwise
//-----------------------------------------------------------------------------
bool CEconItemSchema::BInitSchema( KeyValues *pKVRawDefinition, CUtlVector<CUtlString> *pVecErrors /* = NULL */ )
{
	double flInitSchemaTime = Plat_FloatTime();

	m_unMinLevel = pKVRawDefinition->GetInt( "item_level_min", 0 );
	m_unMaxLevel = pKVRawDefinition->GetInt( "item_level_max", 0 );

	m_unVersion = CalculateKeyValuesVersion( pKVRawDefinition );




	// Parse the prefabs block first so the prefabs will be populated in case anything else wants
	// to use them later.
	KeyValues *pKVPrefabs = pKVRawDefinition->FindKey( "prefabs" );
	if ( nullptr != pKVPrefabs )
	{
		SCHEMA_INIT_SUBSTEP( BInitDefinitionPrefabs( pKVPrefabs, pVecErrors ) );
	}

	// Initialize our attribute types. We don't actually pull this data from the schema right now but it
	// still makes sense to initialize it at this point.
	SCHEMA_INIT_SUBSTEP( BInitAttributeTypes( pVecErrors ) );

	// The attribute definitions are compiled into the game. An "attributes" block left in a schema
	// isn't read.
	SCHEMA_INIT_SUBSTEP( BInitAttributes( pVecErrors ) );

	// Initialize the "attribute_aliases" block -- this is an optional block
	SCHEMA_INIT_SUBSTEP( BInitAttributeAliases( pKVRawDefinition->FindKey( "attribute_aliases" ), pVecErrors ) );


	// Initialize the "equip_regions_list" block -- this is an optional block
	KeyValues *pKVEquipRegions = pKVRawDefinition->FindKey( "equip_regions_list" );
	if ( nullptr != pKVEquipRegions )
	{
		SCHEMA_INIT_SUBSTEP( BInitEquipRegions( pKVEquipRegions, pVecErrors ) );
	}

	// Initialize the "equip_conflicts" block -- this is an optional block, though it doesn't
	// make any sense and will probably fail internally if there is no corresponding "equip_regions"
	// block as well
	KeyValues *pKVEquipRegionConflicts = pKVRawDefinition->FindKey( "equip_conflicts" );
	if ( nullptr != pKVEquipRegionConflicts )
	{
		SCHEMA_INIT_SUBSTEP( BInitEquipRegionConflicts( pKVEquipRegionConflicts, pVecErrors ) );
	}

	// Initialize the items block
	KeyValues *pKVItems = pKVRawDefinition->FindKey( "items" );
	SCHEMA_INIT_CHECK( nullptr != pKVItems, "Required key \"items\" missing.\n" );

	if ( nullptr != pKVItems )
	{
		SCHEMA_INIT_SUBSTEP( BInitItems( pKVItems, pVecErrors ) );
	}


	// Parse the item_sets block.
	KeyValues *pKVItemSets = pKVRawDefinition->FindKey( "item_sets" );
	SCHEMA_INIT_SUBSTEP( BInitItemSets( pKVItemSets, pVecErrors ) );
	
	// Particles
	KeyValues *pKVParticleSystems = pKVRawDefinition->FindKey( "attribute_controlled_attached_particles" );
	SCHEMA_INIT_SUBSTEP( BInitAttributeControlledParticleSystems( pKVParticleSystems, pVecErrors ) );

#if defined( CLIENT_DLL ) || defined( GAME_DLL )
	KeyValues *pKVArmoryData = pKVRawDefinition->FindKey( "armory_data" );
	SCHEMA_INIT_SUBSTEP( BInitArmoryData( pKVArmoryData, pVecErrors ) );
#endif // CLIENT_DLL || GAME_DLL

#ifdef TF_CLIENT_DLL
	// Compute the number of concrete items, for each item, and cache for quick access
	SCHEMA_INIT_SUBSTEP( BInitConcreteItemCounts( pVecErrors ) );
#endif // TF_CLIENT_DLL

	double flTotalTime = Plat_FloatTime() - flInitSchemaTime;

#ifdef GAME_DLL
	DevMsg( "*********Server InitSchema time = %f\n", flTotalTime );
#else
	DevMsg( "*********Client InitSchema time = %f\n", flTotalTime );
#endif

	return SCHEMA_INIT_SUCCESS();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CEconItemSchema::BInitAttributeTypes( CUtlVector<CUtlString> *pVecErrors )
{
	FOR_EACH_VEC( m_vecAttributeTypes, i )
	{
		delete m_vecAttributeTypes[i].m_pAttrType;
	}
	m_vecAttributeTypes.Purge();

	m_vecAttributeTypes.AddToTail( attr_type_t( nullptr,										new CSchemaAttributeType_Default ) );
	m_vecAttributeTypes.AddToTail( attr_type_t( "float",									new CSchemaAttributeType_Float ) );
	m_vecAttributeTypes.AddToTail( attr_type_t( "uint64",									new CSchemaAttributeType_UInt64 ) );
	m_vecAttributeTypes.AddToTail( attr_type_t( "string",									new CSchemaAttributeType_String ) );
	m_vecAttributeTypes.AddToTail( attr_type_t( "dynamic_recipe_component_defined_item",	new CSchemaAttributeType_DynamicRecipeComponentDefinedItem ) );
	m_vecAttributeTypes.AddToTail( attr_type_t( "item_slot_criteria",						new CSchemaAttributeType_ItemSlotCriteria ) );
	m_vecAttributeTypes.AddToTail( attr_type_t( "item_placement",							new CSchemaAttributeType_WorldItemPlacement ) );

	// Make sure that all attribute types specified have the item ID in the 0th column. We use this
	// when loading items to map between item IDs and the attributes they own.
	FOR_EACH_VEC( m_vecAttributeTypes, i )
	{
	}

	return SCHEMA_INIT_SUCCESS();
}


//-----------------------------------------------------------------------------
// Purpose:	Initializes the "prefabs" section of the schema
//-----------------------------------------------------------------------------
bool CEconItemSchema::BInitDefinitionPrefabs( KeyValues *pKVPrefabs, CUtlVector<CUtlString> *pVecErrors )
{
	FOR_EACH_TRUE_SUBKEY( pKVPrefabs, pKVPrefab )
	{
		const char *pszPrefabName = pKVPrefab->GetName();

		int nMapIndex = m_dictDefinitionPrefabs.Find( pszPrefabName );

		// Make sure the item index is correct because we use this index as a reference
		SCHEMA_INIT_CHECK( 
			!m_dictDefinitionPrefabs.IsValidIndex( nMapIndex ),
			"Duplicate prefab name (%s)", pszPrefabName );

		m_dictDefinitionPrefabs.Insert( pszPrefabName, pKVPrefab->MakeCopy() );
	}

	return SCHEMA_INIT_SUCCESS();
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
int CEconItemSchema::GetEquipRegionIndexByName( const char *pRegionName ) const
{
	FOR_EACH_VEC( m_vecEquipRegionsList, i )
	{
		const char *szEntryRegionName = m_vecEquipRegionsList[i].m_sName.Get();
		if ( !V_stricmp( szEntryRegionName, pRegionName ) )
			return i;
	}

	return -1;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
equip_region_mask_t CEconItemSchema::GetEquipRegionBitMaskByName( const char *pRegionName ) const
{
	int iRegionIndex = GetEquipRegionIndexByName( pRegionName );
	if ( !m_vecEquipRegionsList.IsValidIndex( iRegionIndex ) )
		return 0;

	equip_region_mask_t unRegionMask = 1 << m_vecEquipRegionsList[iRegionIndex].m_unBitIndex;
	Assert( unRegionMask > 0 );

	return unRegionMask;
}

//-----------------------------------------------------------------------------
// Purpose:	
//-----------------------------------------------------------------------------
void CEconItemSchema::SetEquipRegionConflict( int iRegion, unsigned int unBit )
{
	Assert( m_vecEquipRegionsList.IsValidIndex( iRegion ) );

	equip_region_mask_t unRegionMask = 1 << unBit;
	Assert( unRegionMask > 0 );

	m_vecEquipRegionsList[iRegion].m_unMask |= unRegionMask;
}

//-----------------------------------------------------------------------------
// Purpose:	
//-----------------------------------------------------------------------------
equip_region_mask_t CEconItemSchema::GetEquipRegionMaskByName( const char *pRegionName ) const
{
	int iRegionIdx = GetEquipRegionIndexByName( pRegionName );
	if ( iRegionIdx < 0 )
		return 0;

	return m_vecEquipRegionsList[iRegionIdx].m_unMask;
}

//-----------------------------------------------------------------------------
// Purpose:	
//-----------------------------------------------------------------------------
void CEconItemSchema::AssignDefaultBodygroupState( const char *pszBodygroupName, int iValue )
{
	// Flip the value passed in -- if we specify in the schema that a region should be off, we assume that it's
	// on by default.
	// actually the schemas are all authored assuming that the default is 0, so let's use that
	int iDefaultValue = 0; //iValue == 0 ? 1 : 0;

	// Make sure that we're constantly reinitializing our default value to the same default value. This is sort
	// of dumb but it works for everything we've got now. In the event that conflicts start cropping up it would
	// be easy enough to make a new schema section.
	int iIndex = m_dictDefaultBodygroupState.Find( pszBodygroupName );
	if ( (m_dictDefaultBodygroupState.IsValidIndex( iIndex ) && m_dictDefaultBodygroupState[iIndex] != iDefaultValue) ||
		 (iValue < 0 || iValue > 1) )
	{
		Warning( "Unable to get accurate read on whether bodygroup '%s' is enabled or disabled by default. (The schema is fine, but the code is confused and could stand to be made smarter.)\n", pszBodygroupName );
	}

	if ( !m_dictDefaultBodygroupState.IsValidIndex( iIndex ) )
	{
		m_dictDefaultBodygroupState.Insert( pszBodygroupName, iDefaultValue );
	}
}

//-----------------------------------------------------------------------------
// Purpose:	
//-----------------------------------------------------------------------------
bool CEconItemSchema::BInitEquipRegions( KeyValues *pKVEquipRegions, CUtlVector<CUtlString> *pVecErrors )
{
	CUtlVector<const char *> vecNames;

	FOR_EACH_SUBKEY( pKVEquipRegions, pKVRegion )
	{
		const char *pRegionKeyName = pKVRegion->GetName();

		vecNames.Purge();

		// The "shared" name is special for equip regions -- it means that all of the sub-regions specified
		// will use the same bit to store equipped-or-not data, but that one bit can be accessed by a whole
		// bunch of different names. This is useful in TF where different classes have different regions, but
		// those regions cannot possibly conflict with each other. For example, "scout_backpack" cannot possibly
		// overlap with "pyro_shoulder" because they can't even be equipped on the same character.
		if ( pRegionKeyName && !Q_stricmp( pRegionKeyName, "shared" ) )
		{
			FOR_EACH_SUBKEY( pKVRegion, pKVSharedRegionName )
			{
				vecNames.AddToTail( pKVSharedRegionName->GetName() );
			}
		}
		// We have a standard name -- this one entry is its own equip region.
		else
		{
			vecNames.AddToTail( pRegionKeyName );
		}

		// What bit will this equip region use to mask against conflicts? If we don't have any equip regions
		// at all, we'll use the base bit, otherwise we just grab one higher than whatever we used last.
		unsigned int unNewBitIndex = m_vecEquipRegionsList.Count() <= 0 ? 0 : m_vecEquipRegionsList.Tail().m_unBitIndex + 1;
		
		FOR_EACH_VEC( vecNames, i )
		{
			const char *pRegionName = vecNames[i];

			// Make sure this name is unique.
			if ( GetEquipRegionIndexByName( pRegionName ) >= 0 )
			{
				pVecErrors->AddToTail( CFmtStr( "Duplicate equip region named \"%s\".", pRegionName ).Access() );
				continue;
			}

			// Make a new region.
			EquipRegion newEquipRegion;
			newEquipRegion.m_sName		= pRegionName;
			newEquipRegion.m_unMask		= 0;				// we'll update this mask later
			newEquipRegion.m_unBitIndex	= unNewBitIndex;

			int iIdx = m_vecEquipRegionsList.AddToTail( newEquipRegion );

			// Tag this region to conflict with itself so that if nothing else two items in the same
			// region can't equip over each other.
			SetEquipRegionConflict( iIdx, unNewBitIndex );
		}
	}

	return SCHEMA_INIT_SUCCESS();
}

//-----------------------------------------------------------------------------
// Purpose:	
//-----------------------------------------------------------------------------
bool CEconItemSchema::BInitEquipRegionConflicts( KeyValues *pKVEquipRegionConflicts, CUtlVector<CUtlString> *pVecErrors )
{
	FOR_EACH_TRUE_SUBKEY( pKVEquipRegionConflicts, pKVConflict )
	{
		// What region is the base of this conflict?
		const char *pRegionName = pKVConflict->GetName();
		int iRegionIdx = GetEquipRegionIndexByName( pRegionName );
		if ( iRegionIdx < 0 )
		{
			pVecErrors->AddToTail( CFmtStr( "Unable to find base equip region named \"%s\" for conflicts.", pRegionName ).Access() );
			continue;
		}

		FOR_EACH_SUBKEY( pKVConflict, pKVConflictOther )
		{
			const char *pOtherRegionName = pKVConflictOther->GetName();
			int iOtherRegionIdx = GetEquipRegionIndexByName( pOtherRegionName );
			if ( iOtherRegionIdx < 0 )
			{
				pVecErrors->AddToTail( CFmtStr( "Unable to find other equip region named \"%s\" for conflicts.", pOtherRegionName ).Access() );
				continue;
			}

			SetEquipRegionConflict( iRegionIdx,		 m_vecEquipRegionsList[iOtherRegionIdx].m_unBitIndex );
			SetEquipRegionConflict( iOtherRegionIdx, m_vecEquipRegionsList[iRegionIdx].m_unBitIndex );
		}
	}

	return SCHEMA_INIT_SUCCESS();
}

//-----------------------------------------------------------------------------
// Purpose:	Initializes the attribute definitions from g_AttributeDefinitions
//-----------------------------------------------------------------------------
bool CEconItemSchema::BInitAttributes( CUtlVector<CUtlString> *pVecErrors )
{
	// Initialize the attribute definitions
	for ( int i = 0; i < g_nAttributeDefinitionCount; i++ )
	{
		const SAttributeDefinitionInfo &info = g_AttributeDefinitions[i];
		int nAttrIndex = info.m_nDefIndex;
		int nMapIndex = m_mapAttributes.Find( nAttrIndex );

		// Make sure the index is positive
		SCHEMA_INIT_CHECK( 
			nAttrIndex >= 0,
			"Attribute definition index %d must be greater than or equal to zero", nAttrIndex );

		// Make sure the index fits in attrib_definition_index_t
		SCHEMA_INIT_CHECK( 
			nAttrIndex < INVALID_ATTRIB_DEF_INDEX,
			"Attribute definition index %d must be less than %d", nAttrIndex, INVALID_ATTRIB_DEF_INDEX );

		// Make sure the attribute index is not repeated
		SCHEMA_INIT_CHECK( 
			!m_mapAttributes.IsValidIndex( nMapIndex ),
			"Duplicate attribute definition index (%d)", nAttrIndex );

		nMapIndex = m_mapAttributes.Insert( nAttrIndex );

		SCHEMA_INIT_SUBSTEP( m_mapAttributes[nMapIndex].BInitFromInfo( info, pVecErrors ) );
	}

	// Check the integrity of the attribute definitions

	// Check for duplicate attribute definition names, and build the name lookup
	m_dictAttributesByName.RemoveAll();
	m_dictAttributesByName.EnsureCapacity( m_mapAttributes.Count() );
	FOR_EACH_MAP_FAST( m_mapAttributes, i )
	{
		int iIndex = m_dictAttributesByName.Find( m_mapAttributes[i].GetDefinitionName() );
		SCHEMA_INIT_CHECK( 
			!m_dictAttributesByName.IsValidIndex( iIndex ),
			"Attribute definition %d: Duplicate name \"%s\"", m_mapAttributes.Key( i ), m_mapAttributes[i].GetDefinitionName() );
		if( !m_dictAttributesByName.IsValidIndex( iIndex ) )
			m_dictAttributesByName.Insert( m_mapAttributes[i].GetDefinitionName(), i );
	}

	m_dictAttributesByWeaponDataKey.RemoveAll();
	FOR_EACH_MAP_FAST( m_mapAttributes, i )
	{
		const char *pszKey = m_mapAttributes[i].GetWeaponDataKey();
		if ( !pszKey )
			continue;

		SCHEMA_INIT_CHECK(
			!m_dictAttributesByWeaponDataKey.HasElement( pszKey ),
			"Attribute definition %s: Duplicate weapon data key \"%s\"", m_mapAttributes[i].GetDefinitionName(), pszKey );
		m_dictAttributesByWeaponDataKey.Insert( pszKey, i );
	}

	// Build the flat index lookup now that m_mapAttributes is done being modified
	int nMaxAttrIndex = -1;
	FOR_EACH_MAP_FAST( m_mapAttributes, i )
	{
		nMaxAttrIndex = Max( nMaxAttrIndex, m_mapAttributes.Key( i ) );
	}

	m_vecAttributesByIndex.SetCount( nMaxAttrIndex + 1 );
	m_vecAttributesByIndex.FillWithValue( NULL );
	FOR_EACH_MAP_FAST( m_mapAttributes, i )
	{
		m_vecAttributesByIndex[ m_mapAttributes.Key( i ) ] = &m_mapAttributes[i];
	}

	return SCHEMA_INIT_SUCCESS();
}


//-----------------------------------------------------------------------------
// Purpose:	Initializes the attribute aliases section of the schema, which maps
//			old attribute names to the names of the definitions that replaced
//			them. Content written for the old names, such as TF2's MvM files,
//			maps and scripts, keeps working.
//-----------------------------------------------------------------------------
bool CEconItemSchema::BInitAttributeAliases( KeyValues *pKVAliases, CUtlVector<CUtlString> *pVecErrors )
{
	m_dictAttributeAliases.RemoveAll();

	if ( !pKVAliases )
		return true;

	FOR_EACH_SUBKEY( pKVAliases, pKVAlias )
	{
		const char *pszAlias = pKVAlias->GetName();
		const char *pszTarget = pKVAlias->GetString();

		SCHEMA_INIT_CHECK(
			pKVAlias->GetFirstSubKey() == nullptr,
			"Attribute alias \"%s\": Must name an attribute definition, not contain a block", pszAlias );

		const int iTarget = m_dictAttributesByName.Find( pszTarget );
		SCHEMA_INIT_CHECK(
			m_dictAttributesByName.IsValidIndex( iTarget ),
			"Attribute alias \"%s\": No attribute definition is named \"%s\"", pszAlias, pszTarget );

		SCHEMA_INIT_CHECK(
			!m_dictAttributesByName.IsValidIndex( m_dictAttributesByName.Find( pszAlias ) ),
			"Attribute alias \"%s\": An attribute definition already has this name", pszAlias );

		SCHEMA_INIT_CHECK(
			!m_dictAttributeAliases.IsValidIndex( m_dictAttributeAliases.Find( pszAlias ) ),
			"Attribute alias \"%s\": Given more than once", pszAlias );

		m_dictAttributeAliases.Insert( pszAlias, m_dictAttributesByName[iTarget] );
	}

	return SCHEMA_INIT_SUCCESS();
}


//-----------------------------------------------------------------------------
// Purpose:	Initializes the items section of the schema
// Input:	pKVItems - The items section of the KeyValues 
//				representation of the schema
//			pVecErrors - An optional vector that will contain error messages if 
//				the init fails.
// Output:	True if initialization succeeded, false otherwise
//-----------------------------------------------------------------------------
bool CEconItemSchema::BInitItems( KeyValues *pKVItems, CUtlVector<CUtlString> *pVecErrors )
{
	m_mapItems.PurgeAndDeleteElements();
	m_mapItemsSorted.Purge();
	m_mapItemsName.Purge();
	m_mapToolsItems.Purge();
	m_mapPaintKitTools.Purge();
	m_mapPaintCanTools.Purge();
	m_mapBaseItems.Purge();

#if defined(CLIENT_DLL) || defined(GAME_DLL)
	if ( m_pDefaultItemDefinition )
	{
		delete m_pDefaultItemDefinition;
		m_pDefaultItemDefinition = nullptr;
	}
#endif

	// initialize the item definitions
	if ( nullptr != pKVItems )
	{
		FOR_EACH_TRUE_SUBKEY( pKVItems, pKVItem )
		{
			if ( Q_stricmp( pKVItem->GetName(), "default" ) == 0 )
			{
#if defined(CLIENT_DLL) || defined(GAME_DLL)
				SCHEMA_INIT_CHECK(
					m_pDefaultItemDefinition == nullptr,
					"Duplicate 'default' item definition." );

				m_pDefaultItemDefinition = CreateEconItemDefinition();
				SCHEMA_INIT_SUBSTEP( m_pDefaultItemDefinition->BInitFromKV( pKVItem, pVecErrors ) );
#endif
			}
			else
			{
				int nItemIndex = Q_atoi( pKVItem->GetName() );
				int nMapIndex = m_mapItems.Find( nItemIndex );

				// Make sure the item index is correct because we use this index as a reference
				SCHEMA_INIT_CHECK( 
					!m_mapItems.IsValidIndex( nMapIndex ),
					"Duplicate item definition (%d)", nItemIndex );

				// Check to make sure the index is positive
				SCHEMA_INIT_CHECK( 
					nItemIndex >= 0,
					"Item definition index %d must be greater than or equal to zero", nItemIndex );

				CEconItemDefinition *pItemDef = CreateEconItemDefinition();
				nMapIndex = m_mapItems.Insert( nItemIndex, pItemDef );
				m_mapItemsSorted.Insert( nItemIndex, pItemDef );
				SCHEMA_INIT_SUBSTEP( m_mapItems[nMapIndex]->BInitFromKV( pKVItem, pVecErrors ) );
				m_mapItemsName.Insert( pItemDef->GetDefinitionName(), pItemDef );

				// Cache off Tools references
				if ( pItemDef->IsTool() )
				{
					m_mapToolsItems.Insert( nItemIndex, pItemDef );

					// found paintkit tool, add to paintkit map
					if ( pItemDef->GetEconTool() && !V_strcmp( pItemDef->GetEconTool()->GetTypeName(), "paintkit" ) )
					{
						uint32 unPaintKitDefIndex;
						SCHEMA_INIT_CHECK( GetPaintKitDefIndex( pItemDef, &unPaintKitDefIndex ), "PaintKit Item [%d] is missing paintkit def index attr", pItemDef->GetDefinitionIndex() );
						int iMapIndex = m_mapPaintKitTools.Find( unPaintKitDefIndex );
						SCHEMA_INIT_CHECK( iMapIndex == m_mapPaintKitTools.InvalidIndex(), "Duplicate paintkit def index [%d]. Trying to add to item [%d], but item [%d] already has it.",
											unPaintKitDefIndex, pItemDef->GetDefinitionIndex(), m_mapPaintKitTools[ iMapIndex ]->GetDefinitionIndex() );

						m_mapPaintKitTools.Insert( unPaintKitDefIndex, pItemDef );
					}

					// found paint can tool, add to paint can map.  Several paint cans can share a color, first one wins.
					if ( pItemDef->GetEconTool() && !V_strcmp( pItemDef->GetEconTool()->GetTypeName(), "paint_can" ) )
					{
						static CSchemaAttributeDefHandle pAttribDef_Paint( "set item tint RGB" );

						attrib_value_t unPaintRGBAttrBits;
						if ( FindAttribute( pItemDef, pAttribDef_Paint, &unPaintRGBAttrBits ) && m_mapPaintCanTools.Find( unPaintRGBAttrBits ) == m_mapPaintCanTools.InvalidIndex() )
						{
							m_mapPaintCanTools.Insert( unPaintRGBAttrBits, pItemDef );
						}
					}
				}

				if ( pItemDef->IsBaseItem() )
				{
					m_mapBaseItems.Insert( nItemIndex, pItemDef );
				}

				// Cache off bundles for the link phase below.
				if ( pItemDef->IsBundle() )
				{
					// If the bundle is a pack bundle, mark all the contained items as pack items / link to the owning pack bundle
					if ( pItemDef->IsPackBundle() )
					{
						const bundleinfo_t *pBundleInfo = pItemDef->GetBundleInfo();
						FOR_EACH_VEC( pBundleInfo->vecItemDefs, iCurItem )
						{
							CEconItemDefinition *pCurItemDef = pBundleInfo->vecItemDefs[ iCurItem ];
							SCHEMA_INIT_CHECK( nullptr == pCurItemDef->m_pOwningPackBundle, "Pack item \"%s\" included in more than one pack bundle - not allowed!", pCurItemDef->GetDefinitionName() );
							pCurItemDef->m_pOwningPackBundle = pItemDef;
						}
					}
				}	
			}
		}
	}

	// Check the integrity of the item definitions
	CUtlRBTree<const char *> rbItemNames( CaselessStringLessThan );
	rbItemNames.EnsureCapacity( m_mapItems.Count() );
	FOR_EACH_MAP_FAST( m_mapItems, i )
	{
		CEconItemDefinition *pItemDef = m_mapItems[ i ];

		// Check for duplicate item definition names
		int iIndex = rbItemNames.Find( pItemDef->GetDefinitionName() );
		SCHEMA_INIT_CHECK( 
			!rbItemNames.IsValidIndex( iIndex ),
			"Item definition %s: Duplicate name on index %d", pItemDef->GetDefinitionName(), m_mapItems.Key( i ) );
		if( !rbItemNames.IsValidIndex( iIndex ) )
			rbItemNames.Insert( m_mapItems[i]->GetDefinitionName() );

		// Link up armory and store mappings for the item
		SCHEMA_INIT_SUBSTEP( pItemDef->BInitItemMappings( pVecErrors ) );
	}

	return SCHEMA_INIT_SUCCESS();
}

//-----------------------------------------------------------------------------
// Purpose:	Parses the Item Sets section.
//-----------------------------------------------------------------------------
bool CEconItemSchema::BInitItemSets( KeyValues *pKVItemSets, CUtlVector<CUtlString> *pVecErrors )
{
	m_dictItemSets.RemoveAll();

	if ( nullptr != pKVItemSets )
	{
		FOR_EACH_TRUE_SUBKEY( pKVItemSets, pKVItemSet )
		{
			const char* setName = pKVItemSet->GetName();

			SCHEMA_INIT_CHECK( setName != nullptr, "All itemsets must have names." );
			SCHEMA_INIT_CHECK( m_dictItemSets.Find( setName ) == m_dictItemSets.InvalidIndex(), "Duplicate itemset name (%s) found!", setName );

			int idx = m_dictItemSets.Insert( setName, new CEconItemSetDefinition );
			SCHEMA_INIT_SUBSTEP( m_dictItemSets[idx]->BInitFromKV( pKVItemSet, pVecErrors ) );
		}

		// Once we've initialized all of our item sets, loop through all of our item definitions looking
		// for pseudo set items. For example, the Festive Holy Mackerel is a different item definition from
		// the regular Holy Mackerel, but for set completion and set listing purposes, we want it to show
		// as part of the base set.
		FOR_EACH_MAP_FAST( m_mapItems, i )
		{
			CEconItemDefinition *pItemDef = m_mapItems[i];
			Assert( pItemDef );

			// Items that point to themselves are the base set items and got initialized as part of the
			// set initialization above.
			if ( pItemDef->GetSetItemRemap() == pItemDef->GetDefinitionIndex() )
				continue;

			// Which item are we stealing set information from?
			const CEconItemDefinition *pRemappedSetItemDef = GetItemDefinition( pItemDef->GetSetItemRemap() );
			AssertMsg( pRemappedSetItemDef, "Somehow got through item and set initialization but have a broken set remap item!" );

			pItemDef->SetItemSetDefinition( pRemappedSetItemDef->GetItemSetDefinition() );
		}
	}

	return SCHEMA_INIT_SUCCESS();
}


#ifdef TF_CLIENT_DLL
//-----------------------------------------------------------------------------
// Purpose: Go through all items and cache the number of concrete items in each.
//-----------------------------------------------------------------------------
bool CEconItemSchema::BInitConcreteItemCounts( CUtlVector<CUtlString> *pVecErrors )
{
	FOR_EACH_MAP_FAST( m_mapItems, i )
	{
		CEconItemDefinition *pItemDef = m_mapItems[ i ];
		pItemDef->m_unNumConcreteItems = CalculateNumberOfConcreteItems( pItemDef );
	}

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Returns the number of actual "real" items referenced by the item definition
// (i.e. items that would take up space in the inventory)
//-----------------------------------------------------------------------------
int CEconItemSchema::CalculateNumberOfConcreteItems( const CEconItemDefinition *pItemDef )
{
	AssertMsg( pItemDef, "NULL item definition!  This should not happen!" );
	if ( !pItemDef )
		return 0;

	if ( pItemDef->IsBundle() )
	{
		uint32 unNumConcreteItems = 0;
		
		const bundleinfo_t *pBundle = pItemDef->GetBundleInfo();
		Assert( pBundle );

		FOR_EACH_VEC( pBundle->vecItemDefs, i )
		{
			unNumConcreteItems += CalculateNumberOfConcreteItems( pBundle->vecItemDefs[i] );
		}

		return unNumConcreteItems;
	}

	return 1;
}

#endif // TF_CLIENT_DLL

static const char *s_particle_controlpoint_names[] =
{
	"attachment",
	"control_point_1",
	"control_point_2",
	"control_point_3",
	"control_point_4",
	"control_point_5",
	"control_point_6",
};

//-----------------------------------------------------------------------------
// Purpose:	Initializes the attribute-controlled-particle-systems section of the schema
//-----------------------------------------------------------------------------
bool CEconItemSchema::BInitAttributeControlledParticleSystems( KeyValues *pKVParticleSystems, CUtlVector<CUtlString> *pVecErrors )
{
	m_mapAttributeControlledParticleSystems.RemoveAll();

	if ( nullptr != pKVParticleSystems )
	{
		// Effects are grouped into categories, which the mod ignores
		FOR_EACH_TRUE_SUBKEY( pKVParticleSystems, pKVCategory )
		{
			FOR_EACH_TRUE_SUBKEY( pKVCategory, pKVEntry )
			{
				int32 nItemIndex = atoi( pKVEntry->GetName() );
				// Check to make sure the index is positive
				SCHEMA_INIT_CHECK( 
					nItemIndex > 0,
					"Particle system index %d greater than zero", nItemIndex );
				if ( nItemIndex <= 0 )
					continue;
				int iIndex = m_mapAttributeControlledParticleSystems.Insert( nItemIndex );
				attachedparticlesystem_t &system = m_mapAttributeControlledParticleSystems[iIndex];
				system.pszSystemName = pKVEntry->GetString( "system", nullptr );
				system.bFollowRootBone = pKVEntry->GetInt( "attach_to_rootbone", 0 ) != 0;
				system.iCustomType = 0;
				system.nSystemID = nItemIndex;
				system.fRefireTime = pKVEntry->GetFloat( "refire_time", 0.0f );
				system.bDrawInViewModel = pKVEntry->GetBool( "draw_in_viewmodel", false );
				system.bUseSuffixName = pKVEntry->GetBool( "use_suffix_name", false );

				static_assert( ARRAYSIZE( system.pszControlPoints ) == ARRAYSIZE( s_particle_controlpoint_names ) );
				for ( int i=0; i<ARRAYSIZE( system.pszControlPoints ); ++i )
				{
					system.pszControlPoints[i] = pKVEntry->GetString( s_particle_controlpoint_names[i], nullptr );
				}
			}
		}
	}
	return SCHEMA_INIT_SUCCESS();
}

#ifdef CLIENT_DLL
locchar_t *CEconItemSchema::GetParticleSystemLocalizedName( int index ) const
{
	const attachedparticlesystem_t *pSystem = GetItemSchema()->GetAttributeControlledParticleSystem( index );
	if ( !pSystem )
		return nullptr;

	char particleNameEntry[128];
	Q_snprintf( particleNameEntry, ARRAYSIZE( particleNameEntry ), "#Attrib_Particle%d", pSystem->nSystemID );

	return g_pVGuiLocalize->Find( particleNameEntry );
}

#endif

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
const ISchemaAttributeType *CEconItemSchema::GetAttributeType( const char *pszAttrTypeName ) const
{
	FOR_EACH_VEC( m_vecAttributeTypes, i )
	{
		if ( m_vecAttributeTypes[i].m_sName == pszAttrTypeName )
			return m_vecAttributeTypes[i].m_pAttrType;
	}

	return nullptr;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
econ_tag_handle_t CEconItemSchema::GetHandleForTag( const char *pszTagName )
{
	EconTagDict_t::IndexType_t i = m_dictTags.Find( pszTagName );
	if ( m_dictTags.IsValidIndex( i ) )
		return i;

	return m_dictTags.Insert( pszTagName );
}


#if defined(CLIENT_DLL) || defined(GAME_DLL)
//-----------------------------------------------------------------------------
// Purpose:	Clones the specified item definition, and returns the new item def.
//-----------------------------------------------------------------------------
void CEconItemSchema::ItemTesting_CreateTestDefinition( int iCloneFromItemDef, int iNewDef, KeyValues *pNewKV )
{
	int nMapIndex = m_mapItems.Find( iNewDef );
	if ( !m_mapItems.IsValidIndex( nMapIndex ) )
	{
		CEconItemDefinition* pItemDef = CreateEconItemDefinition() ;
		nMapIndex = m_mapItems.Insert( iNewDef, pItemDef );
		m_mapItemsSorted.Insert( iNewDef, m_mapItems[nMapIndex] );
		// Test definitions are intentionally kept out of m_mapItemsName. They are only referenced by
		// def index, and when testing an existing item, CopyPolymorphic below gives the test def the real
		// item's name, so removing it by name on discard would remove the real item's entry.
		//m_mapItemsName.Insert( pItemDef->GetDefinitionName(), pItemDef );
	}

	// Find & copy the clone item def's data in
	CEconItemDefinition *pCloneDef = GetItemDefinition( iCloneFromItemDef );
	if ( !pCloneDef )
		return;
	m_mapItems[nMapIndex]->CopyPolymorphic( pCloneDef );

	// Then stomp it with the KV test contents
	m_mapItems[nMapIndex]->BInitFromTestItemKVs( iNewDef, pNewKV );
}

//-----------------------------------------------------------------------------
// Purpose:	Discards the specified item definition
//-----------------------------------------------------------------------------
void CEconItemSchema::ItemTesting_DiscardTestDefinition( int iDef )
{
	int nIndex = m_mapItems.Find( iDef );
	if ( nIndex != m_mapItems.InvalidIndex() )
	{
		//m_mapItemsName.Remove( m_mapItems[nIndex]->GetDefinitionName() );
		m_mapItems.RemoveAt( nIndex );
	}
	m_mapItemsSorted.Remove( iDef );
}

//-----------------------------------------------------------------------------
// Purpose:	Initializes the armory data section of the schema
//-----------------------------------------------------------------------------
bool CEconItemSchema::BInitArmoryData( KeyValues *pKVArmoryData, CUtlVector<CUtlString> *pVecErrors )
{
	m_dictArmoryItemDataStrings.RemoveAll();
	m_dictArmoryAttributeDataStrings.RemoveAll();
	if ( nullptr != pKVArmoryData )
	{
		KeyValues *pKVItemTypes = pKVArmoryData->FindKey( "armory_item_types" );
		if ( pKVItemTypes )
		{
			FOR_EACH_SUBKEY( pKVItemTypes, pKVEntry )
			{
				const char *pszDataKey = pKVEntry->GetName();
				const CUtlConstString sLocString( pKVEntry->GetString() );
				m_dictArmoryItemTypesDataStrings.Insert( pszDataKey, sLocString );
			}
		}

		pKVItemTypes = pKVArmoryData->FindKey( "armory_item_classes" );
		if ( pKVItemTypes )
		{
			FOR_EACH_SUBKEY( pKVItemTypes, pKVEntry )
			{
				const char *pszDataKey = pKVEntry->GetName();
				const CUtlConstString sLocString( pKVEntry->GetString() );
				m_dictArmoryItemClassesDataStrings.Insert( pszDataKey, sLocString );
			}
		}

		KeyValues *pKVAttribs = pKVArmoryData->FindKey( "armory_attributes" );
		if ( pKVAttribs )
		{
			FOR_EACH_SUBKEY( pKVAttribs, pKVEntry )
			{
				const char *pszDataKey = pKVEntry->GetName();
				const CUtlConstString sLocString( pKVEntry->GetString() );
				m_dictArmoryAttributeDataStrings.Insert( pszDataKey, sLocString );
			}
		}

		KeyValues *pKVItems = pKVArmoryData->FindKey( "armory_items" );
		if ( pKVItems )
		{
			FOR_EACH_SUBKEY( pKVItems, pKVEntry )
			{
				const char *pszDataKey = pKVEntry->GetName();
				const CUtlConstString sLocString( pKVEntry->GetString() );
				m_dictArmoryItemDataStrings.Insert( pszDataKey, sLocString );
			}
		}
	}
	return SCHEMA_INIT_SUCCESS();
}
#endif




//-----------------------------------------------------------------------------
// Purpose:	Gets an item definition for the specified definition index
// Input:	iItemIndex - The index of the desired definition.
// Output:	A pointer to the desired definition, or NULL if it is not found.
//-----------------------------------------------------------------------------
CEconItemDefinition *CEconItemSchema::GetItemDefinition( int iItemIndex )
{
#if defined(CLIENT_DLL) || defined(GAME_DLL)
	AssertMsg( GetDefaultItemDefinition(), "No default item definition set up for item schema." );
#endif // defined(CLIENT_DLL) || defined(GAME_DLL)

	int iIndex = m_mapItems.Find( iItemIndex );
	if ( m_mapItems.IsValidIndex( iIndex ) )
		return m_mapItems[iIndex]; 

#if defined( EXTERNALTESTS_DLL )
	return NULL;
#else // !EXTERNALTESTS_DLL
	if ( GetDefaultItemDefinition() )
		return GetDefaultItemDefinition();

	// We shouldn't ever get down here, but all the same returning a valid pointer is very slightly
	// a better plan than returning an invalid pointer to code that won't check to see if it's valid.
	static CEconItemDefinition *s_pEmptyDefinition = CreateEconItemDefinition();
	return s_pEmptyDefinition;

#endif // EXTERNALTESTS_DLL
}
const CEconItemDefinition *CEconItemSchema::GetItemDefinition( int iItemIndex ) const
{
	return const_cast<CEconItemSchema *>(this)->GetItemDefinition( iItemIndex );
}

//-----------------------------------------------------------------------------
// Purpose:	Gets an item definition that has a name matching the specified name.
// Input:	pszDefName - The name of the desired definition.
// Output:	A pointer to the desired definition, or NULL if it is not found.
//-----------------------------------------------------------------------------
CEconItemDefinition *CEconItemSchema::GetItemDefinitionByName( const char *pszDefName )
{
	int nIndex = m_mapItemsName.Find( pszDefName );
	if ( nIndex != m_mapItemsName.InvalidIndex() )
		return m_mapItemsName[nIndex];
	return nullptr;
}

const CEconItemDefinition *CEconItemSchema::GetItemDefinitionByName( const char *pszDefName ) const
{
	return const_cast<CEconItemSchema *>(this)->GetItemDefinitionByName( pszDefName );
}


//-----------------------------------------------------------------------------
// Purpose:	Gets an attribute definition for an index
// Input:	iAttribIndex - The index of the desired definition.
// Output:	A pointer to the desired definition, or NULL if it is not found.
//-----------------------------------------------------------------------------
CEconItemAttributeDefinition *CEconItemSchema::GetAttributeDefinition( int iAttribIndex )
{ 
	if ( m_vecAttributesByIndex.IsValidIndex( iAttribIndex ) )
		return m_vecAttributesByIndex[iAttribIndex];
	return nullptr;
}
const CEconItemAttributeDefinition *CEconItemSchema::GetAttributeDefinition( int iAttribIndex ) const
{
	return const_cast<CEconItemSchema *>(this)->GetAttributeDefinition( iAttribIndex );
}

CEconItemAttributeDefinition *CEconItemSchema::GetAttributeDefinitionByName( const char *pszDefName, bool bAllowAlias /* = true */ )
{
	Assert( pszDefName );
	if ( !pszDefName )
		return nullptr;

	int iIndex = m_dictAttributesByName.Find( pszDefName );
	if ( m_dictAttributesByName.IsValidIndex( iIndex ) )
		return &m_mapAttributes[ m_dictAttributesByName[iIndex] ];

	if ( bAllowAlias )
	{
		iIndex = m_dictAttributeAliases.Find( pszDefName );
		if ( m_dictAttributeAliases.IsValidIndex( iIndex ) )
			return &m_mapAttributes[ m_dictAttributeAliases[iIndex] ];
	}

	return nullptr;
}
const CEconItemAttributeDefinition *CEconItemSchema::GetAttributeDefinitionByName( const char *pszDefName, bool bAllowAlias /* = true */ ) const
{
	return const_cast<CEconItemSchema *>(this)->GetAttributeDefinitionByName( pszDefName, bAllowAlias );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
const CEconItemAttributeDefinition *CEconItemSchema::GetAttributeDefinitionByWeaponDataKey( const char *pszKey ) const
{
	const int iIndex = m_dictAttributesByWeaponDataKey.Find( pszKey );
	return m_dictAttributesByWeaponDataKey.IsValidIndex( iIndex ) ? &m_mapAttributes[ m_dictAttributesByWeaponDataKey[iIndex] ] : nullptr;
}

//-----------------------------------------------------------------------------
// Purpose:	Finds a definition by a name from outside the schema, such as from a
//			map or a script, warning once per name that matches no definition or
//			alias
//-----------------------------------------------------------------------------
CEconItemAttributeDefinition *CEconItemSchema::GetAttributeDefinitionByNameOrWarn( const char *pszDefName )
{
	CEconItemAttributeDefinition *pDef = GetAttributeDefinitionByName( pszDefName );
	if ( !pDef && pszDefName && !m_dictWarnedAttributeNames.HasElement( pszDefName ) )
	{
		m_dictWarnedAttributeNames.Insert( pszDefName, true );
		Warning( "Unknown attribute '%s'\n", pszDefName );
	}

	return pDef;
}

//-----------------------------------------------------------------------------
// Purpose:	Return the attribute specified attachedparticlesystem_t* associated with the given id.
//-----------------------------------------------------------------------------
attachedparticlesystem_t* CEconItemSchema::GetAttributeControlledParticleSystem( int id )
{
	int iIndex = m_mapAttributeControlledParticleSystems.Find( id );
	if ( m_mapAttributeControlledParticleSystems.IsValidIndex( iIndex ) )
		return &m_mapAttributeControlledParticleSystems[iIndex];
	return nullptr;
}

attachedparticlesystem_t* CEconItemSchema::FindAttributeControlledParticleSystem( const char *pchSystemName )
{
	FOR_EACH_MAP_FAST( m_mapAttributeControlledParticleSystems, nSystem )
	{
		if( !Q_stricmp( m_mapAttributeControlledParticleSystems[nSystem].pszSystemName, pchSystemName ) )
			return &m_mapAttributeControlledParticleSystems[nSystem];
	}
	return nullptr;
}

#if defined(CLIENT_DLL) || defined(GAME_DLL)
bool CEconItemSchema::SetupPreviewItemDefinition( KeyValues *pKV )
{
	CEconItemDefinition* pItemDef;
	int nMapIndex = m_mapItems.Find( PREVIEW_ITEM_DEFINITION_INDEX );
	if ( !m_mapItems.IsValidIndex( nMapIndex ) )
	{
		pItemDef = CreateEconItemDefinition();
		nMapIndex = m_mapItems.Insert( PREVIEW_ITEM_DEFINITION_INDEX, pItemDef );
		m_mapItemsName.Insert( pItemDef->GetDefinitionName(), pItemDef );
	}
	else
	{
		pItemDef = m_mapItems[ nMapIndex ];
	}
	return pItemDef->BInitFromKV( pKV );
}
#endif // defined(CLIENT_DLL) || defined(GAME_DLL)


//-----------------------------------------------------------------------------
// Purpose: Ensure that all of our internal structures are consistent, and
//			account for all memory that we've allocated.
// Input:	validator -		Our global validator object
//			pchName -		Our name (typically a member var in our container)
//-----------------------------------------------------------------------------
#ifdef DBGFLAG_VALIDATE
void CEconItemSchema::Validate( CValidator &validator, const char *pchName )
{
	VALIDATE_SCOPE();
	ValidateObj( m_mapItems );

	FOR_EACH_MAP_FAST( m_mapItems, i )
	{
		ValidateObj( m_mapItems[i] );
	}

	ValidateObj( m_mapUpgradeableBaseItems );

	FOR_EACH_MAP_FAST( m_mapUpgradeableBaseItems, i )
	{
		ValidateObj( m_mapUpgradeableBaseItems[i] );
	}

	ValidateObj( m_mapAttributes );

	FOR_EACH_MAP_FAST( m_mapAttributes, i )
	{
		ValidateObj( m_mapAttributes[i] );
	}

}
#endif // DBGFLAG_VALIDATE


bool CEconItemSchema::BPostSchemaInit( CUtlVector<CUtlString> *pVecErrors )
{
	// We need the protodefs to be initialized
	if ( !GetProtoScriptObjDefManager()->BDefinitionsLoaded() )
	{
		// The definitions report their own errors
		(void)GetProtoScriptObjDefManager()->BInitDefinitions();
	}
	else
	{
		// If they were already initialized, do another PostInit as this might
		// be a new schema
		GetProtoScriptObjDefManager()->BPostDefinitionsLoaded();
	}

	bool bAllSuccess = true;

	// Make sure all of our tools are valid. We have to do this after the whole schema is initialized so
	// that we don't run into circular reference problems with items referencing loot lists that reference
	// items, etc.
	FOR_EACH_MAP_FAST( m_mapItems, i )
	{
		if ( !m_mapItems[i]->BPostInit( pVecErrors ) )
		{
			bAllSuccess = false;
		}
	}


	return bAllSuccess;
}


static CSchemaAttributeDefHandle s_pAttrDef_Unusual[] =
{
	CSchemaAttributeDefHandle( "attach particle effect" ),
	CSchemaAttributeDefHandle( "hat only unusual effect" ),
	CSchemaAttributeDefHandle( "taunt only unusual effect" ),
};

bool IsUnusualAttribute( const CEconItemAttributeDefinition *pAttrDef )
{
	for ( const auto &pAttrDef_Unusual : s_pAttrDef_Unusual )
	{
		if ( pAttrDef == pAttrDef_Unusual )
		{
			return true;
		}
	}

	return false;
}

bool ItemHasUnusualAttribute( const IEconItemInterface *pItem, const CEconItemAttributeDefinition **pUnusualAttribute /*= NULL*/, uint32 *pUnAttributeValue /*= NULL*/ )
{
	for ( const auto &pAttrDef_Unusual : s_pAttrDef_Unusual )
	{
		uint32 unVal = 0;
		if ( pItem->FindAttribute( pAttrDef_Unusual, &unVal ) )
		{
			if ( pUnusualAttribute )
			{
				*pUnusualAttribute = pAttrDef_Unusual;
			}

			if ( pUnAttributeValue )
			{
				*pUnAttributeValue = unVal;
			}

			return true;
		}
	}
	
	return false;
}

bool IsPaintKitTool( const CEconItemDefinition *pItemDef )
{
	static CSchemaItemDefHandle pPaintkitToolItemDef( "Paintkit" );
	return pItemDef->GetRemappedItemDefIndex() == pPaintkitToolItemDef->GetDefinitionIndex();
}


const CEconItemDefinition *CEconItemSchema::GetPaintKitItemDefinition( uint32 unPaintKitDefIndex ) const
{
	int iIndex = m_mapPaintKitTools.Find( unPaintKitDefIndex );
	if ( iIndex != m_mapPaintKitTools.InvalidIndex() )
	{
		return m_mapPaintKitTools[ iIndex ];
	}

	return nullptr;
}


const CEconItemDefinition *CEconItemSchema::GetPaintCanItemDefinition( attrib_value_t unPaintRGB ) const
{
	int iIndex = m_mapPaintCanTools.Find( unPaintRGB );
	if ( iIndex != m_mapPaintCanTools.InvalidIndex() )
	{
		return m_mapPaintCanTools[ iIndex ];
	}

	return NULL;
}


