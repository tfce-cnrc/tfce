//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#include "cbase.h"
#include "game_item_schema.h"
#include "schemainitutils.h"
#include "tf_shareddefs.h"
#include "tf_item_tools.h"
#include "tf_map_metadata.h"
#include "in_buttons.h"
#include "econ_holidays.h"
#include "econ_paintkit.h"

	#include "econ_item_system.h"
	#include "engine/IEngineSound.h"

	extern ISoundEmitterSystemBase *soundemitterbase;

#ifdef CLIENT_DLL
	#include "materialsystem/itexturecompositor.h"
#endif


// For a particular set of KeyValues, ensure that all of the one-level-deep subkeys are a subset of the values in testKeys.
// This ensures that there are no typos in the keynames. 
static bool ValidateKeysAreSubset( KeyValues* kv, const CUtlVector<const char *>& testKeys, CUtlVector<CUtlString> *pVecErrors )
{
	int numTestEntries = testKeys.Count();
	Assert(numTestEntries >= 0);
	if (numTestEntries == 0) 
		return true;

	// This currently is inefficient, it's O(len(_keyvalues) * len(_testKeys)). It could easily be made faster for large N, but for small lengths
	// cache dominates. It also has the nice property that it will show up on the profiler if it's a problem.
	for ( KeyValues *pKey = kv->GetFirstSubKey(); pKey; pKey = pKey->GetNextKey() )
	{
		bool matchAny = false;
		const char* testVal = pKey->GetName();

		for (auto testKey : testKeys) {
			if (0 == V_stricmp(testKey, testVal)) {
				matchAny = true;
				break;
			}
		}

		if (!matchAny) 
		{
			if (pVecErrors) 
			{
				CUtlString choices(CFmtStr("Unexpected key '%s', expected one of: ", testVal));
				int numTestEntriesLessOne = numTestEntries - 1;
				for (int i = 0; i < numTestEntriesLessOne; ++i) 
				{
					choices.Append(CFmtStr("\"%s\", ", testKeys[i]));
				}

				choices.Append(CFmtStr("\"%s\".", testKeys[numTestEntriesLessOne]));
				pVecErrors->AddToTail(choices);
			}

			return false;
		}
	}

	return true;
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
static void InitPerClassStringArray( KeyValues *pPerClassData, const char *(&outputArray)[LOADOUT_COUNT] )
{
	if ( pPerClassData )
	{
		const char* pszBaseName = pPerClassData->GetString( "basename", nullptr );

		for ( int i = TF_FIRST_NORMAL_CLASS; i < TF_LAST_NORMAL_CLASS; i++ )
		{
			if ( outputArray[i] && *outputArray[i] )
			{
				delete outputArray[i];
				outputArray[i] = nullptr;
			}

			char* pszOut = nullptr;
	
			CUtlString strClassString( pPerClassData->GetString( GetItemSchema()->GetClassUsabilityStrings()[i], nullptr ) );

			// If there's a class specific string defined, use that
			if ( !strClassString.IsEmpty() )
			{
				size_t nLength = strClassString.Length() + 1;
				pszOut = new char[ nLength ];
				V_strncpy( pszOut, strClassString, nLength );
			}
			else if ( pszBaseName )
			{
				// If we have a basename specified, use that to construct our class-specific string
				// ( ex. models/badge_%s.mdl turns into models/badge_scout.mdl, etc. )

				// So this is fun.  ClassUsabilityStrings refers to the "Demoman", but the vast majority of his models are whatever_demo.mdl
				// The RIGHT fix would be to either: 
				//		1) change all the model and content files to whatever_demoman.mdl
				//		2) fixup the schema so every reference to "demoman" is changed to "demo" and update GetClassUsabilityStrings
				//				and fix everything that breaks
				// But we're not doing that right now.  If this class is the TF_CLASS_DEMOMAN, just force "demo"
				const char *pszClassName = ( i == TF_CLASS_DEMOMAN ) ? "demo" : GetItemSchema()->GetClassUsabilityStrings()[i];

				// The schema can come from a server, so never use its strings as a printf format
				char szModel[ MAX_PATH ];
				V_StrSubst( pszBaseName, "%s", pszClassName, szModel, sizeof( szModel ), true );

				int nLength = V_strlen( szModel ) + 1;
				pszOut = new char[ nLength ];
				V_strncpy( pszOut, szModel, nLength );
			}

			outputArray[i] = pszOut;

			if ( outputArray[0] == nullptr )
			{
				outputArray[0] = outputArray[i];
			}
		}
	}
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
static bool InitPerClassStringVectorArray( KeyValues *pPerClassData, CUtlVector< const char * > (&outputArray)[LOADOUT_COUNT], CUtlVector<CUtlString>* pVecErrors )
{
	if ( pPerClassData )
	{
		if ( !ValidateKeysAreSubset( pPerClassData, GetItemSchema()->GetClassUsabilityStrings(), pVecErrors ) )
		{
			return false;
		}

		for ( int i = 1; i < LOADOUT_COUNT; i++ )
		{
			KeyValues *pClassKey = pPerClassData->FindKey( GetItemSchema()->GetClassUsabilityStrings()[i] );
			if ( pClassKey )
			{
				// check single line case
				const char *pszValue = pClassKey->GetString();
				if ( pszValue && *pszValue )
				{
					outputArray[i].AddToTail( pszValue );
				}
				
				// check multi line case
				FOR_EACH_SUBKEY( pClassKey, pValueKey )
				{
					pszValue = pValueKey->GetString();
					if ( pszValue && *pszValue )
					{
						outputArray[i].AddToTail( pszValue );
					}
				}
			}
		}
	}

	return true;
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CRandomChanceString::CRandomChanceString()
{
	m_unTotalChance = 0;
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CRandomChanceString::AddString( const char *pszString, int nChance )
{
	Assert( nChance > 0 );
	std::pair< const char *, int > toAdd( pszString, nChance );
	m_vecChoices.AddToTail( toAdd );
	m_unTotalChance += nChance;
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
const char *CRandomChanceString::GetRandomString() const
{
	int nRandomRoll = RandomInt( 1, m_unTotalChance );
	int nStartWindow = 0;
	FOR_EACH_VEC( m_vecChoices, i )
	{
		int nEndWindow = nStartWindow + m_vecChoices[i].second;
		if ( nRandomRoll > nStartWindow && nRandomRoll <= nEndWindow )
		{
			return m_vecChoices[i].first;
		}
		nStartWindow = nEndWindow;
	}

	return nullptr;
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
static bool ParseRandomChanceStringFromKV( KeyValues *pClassKey, CRandomChanceString *pOut )
{
	Assert( pClassKey );
	Assert( pOut );

	// check single line case
	const char *pszName = pClassKey->GetString();
	if ( pszName && *pszName )
	{
		// there's only one choice
		pOut->AddString( pszName, 1 );
	}
	else
	{
		// check multi line case
		FOR_EACH_SUBKEY( pClassKey, pValueKey )
		{
			const char *pszChoice = pValueKey->GetName();
			int nChance = pValueKey->GetInt();
			if ( pszChoice && *pszChoice && nChance > 0 )
			{
				pOut->AddString( pszChoice, nChance );
			}
		}
	}

	return true;
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool InitPerClassRandomChanceStringArray( KeyValues *pPerClassData, CRandomChanceString (&outputArray)[LOADOUT_COUNT], CUtlVector<CUtlString>* pVecErrors )
{
	if ( pPerClassData )
	{
		if ( !ValidateKeysAreSubset( pPerClassData, GetItemSchema()->GetClassUsabilityStrings(), pVecErrors ) )
		{
			return false;
		}

		for ( int i = 0; i < LOADOUT_COUNT; i++ )
		{
			KeyValues *pClassKey = pPerClassData->FindKey( GetItemSchema()->GetClassUsabilityStrings()[i] );
			if ( pClassKey )
			{
				ParseRandomChanceStringFromKV( pClassKey, &outputArray[i] );
			}
		}
	}

	return true;
}


CTFTauntInfo::CTFTauntInfo()
{
	for ( int i=0; i<LOADOUT_COUNT; ++i )
	{
		m_pszProp[i] = nullptr;
		m_pszPropIntroScene[i] = nullptr;
		m_pszPropOutroScene[i] = nullptr;
	}

	m_pszParticleAttachment = nullptr;

	m_flTauntSeparationForwardDistance = 0;
	m_flTauntSeparationRightDistance = 0;
	m_flMinTauntTime = 2.f;
	m_bIsPartnerTaunt = false;
	m_bStopTauntIfMoved = false;

	m_nFOV = 0;
	m_flCameraDist = 0;
	m_flCameraDistUp = -15;
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CTFTauntInfo::InitTauntInputRemap( KeyValues *pKV, CUtlVector<TauntInputRemap_t>( &outputArray ), CUtlVector<CUtlString> *pVecErrors )
{
	static const char *s_pszAllowedTauntInputButtonNames[] =
	{
		"IN_ATTACK",
		"IN_ATTACK2",
		"IN_FORWARD",
		"IN_BACK"
	};
	static int s_iAllowedTauntInputButtons[] =
	{
		IN_ATTACK,
		IN_ATTACK2,
		IN_FORWARD,
		IN_BACK
	};
	static_assert( ARRAYSIZE( s_pszAllowedTauntInputButtonNames ) == ARRAYSIZE( s_iAllowedTauntInputButtons ) );

	FOR_EACH_SUBKEY( pKV, pButtonKey )
	{
		const char *pszButtonName = pButtonKey->GetName();
		int iButton = 0;
		for ( int i=0; i<ARRAYSIZE( s_pszAllowedTauntInputButtonNames ); i++ )
		{
			if ( !V_strcmp( pszButtonName, s_pszAllowedTauntInputButtonNames[i] ) )
			{
				iButton = s_iAllowedTauntInputButtons[i];
				break;
			}
		}

		if ( iButton == 0 )
		{
			AssertMsg( 0, "Taunt input button [%s] is not valid.\n", pszButtonName );
			return false;
		}

		KeyValues *pPressedKey = pButtonKey->FindKey( "pressed" );
		KeyValues *pReleasedKey = pButtonKey->FindKey( "released" );
		if ( pPressedKey || pReleasedKey )
		{
			int iNew = outputArray.AddToTail();
			outputArray[iNew].m_iButton = iButton;

			if ( !InitPerClassStringVectorArray( pPressedKey, outputArray[iNew].m_vecButtonPressedScenes, pVecErrors ) )
				return false;

			if ( !InitPerClassStringVectorArray( pReleasedKey, outputArray[iNew].m_vecButtonReleasedScenes, pVecErrors ) )
				return false;
		}
	}

	return true;
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CTFTauntInfo::BInitFromKV( KeyValues *pKV, CUtlVector<CUtlString> *pVecErrors )
{
	FOR_EACH_SUBKEY( pKV, pSubKey )
	{
		const char *pszKeyName = pSubKey->GetName();
		if ( !V_strcmp( pszKeyName, "custom_taunt_scene_per_class" ) )
		{
			if ( !InitPerClassStringVectorArray( pSubKey, m_vecIntroScenes, pVecErrors ) )
				return false;
		}
		else if ( !V_strcmp( pszKeyName, "custom_taunt_outro_scene_per_class" ) )
		{
			if ( !InitPerClassStringVectorArray( pSubKey, m_vecOutroScenes, pVecErrors ) ) 
				return false;
		}
		else if ( !V_strcmp( pszKeyName, "custom_partner_taunt_per_class" ) )
		{
			if ( !InitPerClassStringVectorArray( pSubKey, m_vecPartnerTauntInitiatorScenes, pVecErrors ) ) 
				return false;
			if ( !InitPerClassStringVectorArray( pSubKey, m_vecPartnerTauntReceiverScenes, pVecErrors ) )
				return false;
		}
		else if ( !V_strcmp( pszKeyName, "custom_partner_taunt_initiator_per_class" ) )
		{
			if ( !InitPerClassStringVectorArray( pSubKey, m_vecPartnerTauntInitiatorScenes, pVecErrors ) )
				return false;
		}
		else if ( !V_strcmp( pszKeyName, "custom_partner_taunt_receiver_per_class" ) )
		{
			if ( !InitPerClassStringVectorArray( pSubKey, m_vecPartnerTauntReceiverScenes, pVecErrors ) )
				return false;
		}
		else if ( !V_strcmp( pszKeyName, "custom_taunt_input_remap" ) )
		{
			if ( !InitTauntInputRemap( pSubKey, m_vecTauntInputRemap, pVecErrors ) )
			{
				return false;
			}
		}
		else if ( !V_strcmp( pszKeyName, "custom_taunt_prop_input_remap" ) )
		{
			if ( !InitTauntInputRemap( pSubKey, m_vecTauntPropInputRemap, pVecErrors ) )
			{
				return false;
			}
		}
		else if ( !V_strcmp( pszKeyName, "custom_taunt_prop_per_class" ) )
		{
			InitPerClassStringArray( pSubKey, m_pszProp );
		}
		else if ( !V_strcmp( pszKeyName, "custom_taunt_prop_scene_per_class" ) )
		{
			InitPerClassStringArray( pSubKey, m_pszPropIntroScene );
		}
		else if ( !V_strcmp( pszKeyName, "custom_taunt_prop_outro_scene_per_class" ) )
		{
			InitPerClassStringArray( pSubKey, m_pszPropOutroScene );
		}
		else if ( !V_strcmp( pszKeyName, "taunt_separation_forward_distance" ) )
		{
			m_flTauntSeparationForwardDistance = pSubKey->GetFloat();
		}
		else if ( !V_strcmp( pszKeyName, "taunt_separation_right_distance" ) )
		{
			m_flTauntSeparationRightDistance = pSubKey->GetFloat();
		}
		else if ( !V_strcmp( pszKeyName, "min_taunt_time" ) )
		{
			m_flMinTauntTime = pSubKey->GetFloat();
		}
		else if ( !V_strcmp( pszKeyName, "is_partner_taunt" ) )
		{
			m_bIsPartnerTaunt = pSubKey->GetBool();
		}
		else if ( !V_strcmp( pszKeyName, "stop_taunt_if_moved" ) )
		{
			m_bStopTauntIfMoved = pSubKey->GetBool();
		}
		else if ( !V_strcmp( pszKeyName, "fov" ) )
		{
			m_nFOV = pSubKey->GetInt();
		}
		else if ( !V_strcmp( pszKeyName, "camera_dist" ) )
		{
			m_flCameraDist = pSubKey->GetFloat();
		}
		else if ( !V_strcmp( pszKeyName, "camera_dist_up" ) )
		{
			m_flCameraDistUp = pSubKey->GetFloat();
		}
		else if ( !V_strcmp( pszKeyName, "particle_attachment" ) )
		{
			m_pszParticleAttachment = pSubKey->GetString();
		}
		else
		{
			AssertMsg( 0, "'%s' key is invalid", pszKeyName );
			return false;
		}
	}

	return true;
}




//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFItemDefinition::InternalInitialize()
{
	m_bValidPaintkitsGenerated = false;
	m_eItemType = EItemType::None;
	m_iDefaultLoadoutSlot = LOADOUT_POSITION_INVALID;
	m_iAnimationSlot = -1;

	m_vbClassUsability.ClearAll();
	for ( int i = 0; i < ARRAYSIZE( m_unLoadoutSlots ); i++ )
	{
		m_unLoadoutSlots[i] = 0;
		m_pszPlayerDisplayModel[i] = nullptr;
		m_pszPlayerDisplayModelAlt[i] = nullptr;
		m_unEquipRegionMaskPerClass[i] = 0;
		m_unEquipRegionConflictMaskPerClass[i] = 0;
	}

	m_pTauntData = nullptr;


#ifdef CLIENT_DLL
	m_bHasDetailedIcon = false;
#endif // CLIENT_DLL
}
#include "filesystem.h"

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CTFItemDefinition::BInitFromKV( KeyValues *pKVItem, CUtlVector<CUtlString> *pVecErrors )
{
	// The rest relies on what our superclass sets up, so stop if it failed
	SCHEMA_INIT_SUBSTEP( CEconItemDefinition::BInitFromKV( pKVItem, pVecErrors ) );

	// Our superclass should initialize our raw definition, including any prefab work.
	KeyValues *pKVInitValues = GetRawDefinition();
	Assert( pKVInitValues );
	KeyValues *pKVItemData = pKVInitValues->FindKey( "item_data", true );

	// Reset default properties.
	InternalInitialize();

	SCHEMA_INIT_SUBSTEP( InitUsage( pKVInitValues, pVecErrors ) );

	// "anim_slot"
	const char *pszAnimSlot = pKVItemData->GetString("anim_slot");
	if ( pszAnimSlot && pszAnimSlot[0] )
	{
		if ( Q_stricmp(pszAnimSlot, "FORCE_NOT_USED") == 0 )
		{
			m_iAnimationSlot = -2;
		}
		else
		{
			m_iAnimationSlot = StringFieldToInt( pszAnimSlot, GetItemSchema()->GetWeaponTypeSubstrings() );
		}
	}

	InitPerClassStringArray( pKVInitValues->FindKey( "model_player_per_class" ), m_pszPlayerDisplayModel );
	InitPerClassStringArray( pKVInitValues->FindKey( "model_player_per_class_alt" ), m_pszPlayerDisplayModelAlt );

#if defined DEBUG && defined CLIENT_DLL
	for ( int i = 0; i < m_vbClassUsability.GetNumBits(); i++ )
	{
		if ( m_vbClassUsability[i] && m_pszPlayerDisplayModel[ i ] )
		{
		//	SCHEMA_INIT_CHECK( g_pFullFileSystem->FileExists( m_pszPlayerDisplayModel[ i ] ), "Missing model %s specified in model_player_per_class in item %s", m_pszPlayerDisplayModel[ i ], GetItemBaseName() );
		}
	}
#endif

	KeyValues *pTauntKV = pKVItemData->FindKey( "taunt" );
	if ( pTauntKV )
	{
		Assert( !m_pTauntData );
		m_pTauntData = new CTFTauntInfo();
		SCHEMA_INIT_CHECK(
			m_pTauntData->BInitFromKV( pTauntKV, pVecErrors ),
			"Item definition %i \"%s\" failed to initialize taunt data!", GetDefinitionIndex(), GetItemBaseName() 
		);
	}

	if ( GetDefinitionIndex() == 7509 && !pTauntKV )
	{
		KeyValuesDumpAsDevMsg( pKVItem );
	}

	// Stomp duplicate properties.
	if ( !m_pszPlayerDisplayModel[0] )
	{
		m_pszPlayerDisplayModel[0] = GetBasePlayerDisplayModel();
	}

	// Auto-generated tags based on slot/class.
	if ( m_iDefaultLoadoutSlot != LOADOUT_POSITION_INVALID )
	{
		m_vecTags.AddToTail( GetItemSchema()->GetHandleForTag( CFmtStr( "auto__slot_%s", GetItemSchema()->GetLoadoutStrings()[m_iDefaultLoadoutSlot] ).Get() ) );
	}

	for ( int i = 0; i < m_vbClassUsability.GetNumBits(); i++ )
	{
		if ( m_vbClassUsability[i] )
		{
			m_vecTags.AddToTail( GetItemSchema()->GetHandleForTag( CFmtStr( "auto__class_%s", GetItemSchema()->GetClassUsabilityStrings()[i] ).Get() ) );
		}
	}


#ifdef CLIENT_DLL
	m_bHasDetailedIcon = pKVInitValues->GetBool( "has_detailed_icon" );
#endif // CLIENT_DLL

	SCHEMA_INIT_SUBSTEP( InitEquipRegionsPerClass( pKVItemData, pVecErrors ) );

	return SCHEMA_INIT_SUCCESS();
}

/// Values of "item_type", indexed by EItemType
static const char *s_pszItemTypes[] =
{
	"",
	"weapon",
	"cosmetic",
	"taunt",
	"action",
};
static_assert( ARRAYSIZE( s_pszItemTypes ) == (int)EItemType::Count );

static_assert( CLASS_LOADOUT_POSITION_COUNT <= 32, "Loadout slots are kept in 32-bit masks" );

/// Finds a playable class by its schema name. Class numbers aren't accepted.
static int FindClassByName( const char *pszName )
{
	const int iClass = StringFieldToInt( pszName, GetItemSchema()->GetClassUsabilityStrings(), true );
	return ( iClass >= TF_FIRST_NORMAL_CLASS && iClass < TF_LAST_NORMAL_CLASS ) ? iClass : TF_CLASS_UNDEFINED;
}

/// Finds a weapon slot by its schema name. Slot numbers aren't accepted.
static int FindWeaponSlotByName( const char *pszName )
{
	const int iSlot = StringFieldToInt( pszName, GetItemSchema()->GetLoadoutStrings(), true );
	return ( iSlot >= 0 && iSlot < LOADOUT_WEAPON_POSITION_COUNT ) ? iSlot : LOADOUT_POSITION_INVALID;
}

static int GetLowestSlot( uint32 unSlots )
{
	for ( int iSlot = 0; iSlot < CLASS_LOADOUT_POSITION_COUNT; iSlot++ )
	{
		if ( unSlots & ( 1u << iSlot ) )
			return iSlot;
	}
	return LOADOUT_POSITION_INVALID;
}

//-----------------------------------------------------------------------------
// Purpose: Reads the item's type, and the classes and slots it's used in from the
//			"usage" block of its "item_data". Weapons list slots for each class, as
//			"<class>" { "<slot>" "1" }. The slot of other items follows from their
//			type, so they only list classes, as "<class>" "1".
//-----------------------------------------------------------------------------
bool CTFItemDefinition::InitUsage( KeyValues *pKVItem, CUtlVector<CUtlString> *pVecErrors )
{
	const char *pszItemType = pKVItem->GetString( "item_type" );
	if ( *pszItemType )
	{
		const int iItemType = StringFieldToInt( pszItemType, s_pszItemTypes, ARRAYSIZE( s_pszItemTypes ), true );
		SCHEMA_INIT_CHECK( iItemType > 0, "Item definition %i \"%s\" has unknown \"item_type\" \"%s\"", GetDefinitionIndex(), GetItemBaseName(), pszItemType );
		if ( iItemType > 0 )
		{
			m_eItemType = (EItemType)iItemType;
		}
	}

	int iTypeSlot = LOADOUT_POSITION_INVALID;
	switch ( m_eItemType )
	{
	case EItemType::Cosmetic:	iTypeSlot = LOADOUT_POSITION_COSMETIC1;	break;
	case EItemType::Taunt:		iTypeSlot = LOADOUT_POSITION_TAUNT;		break;
	case EItemType::Action:		iTypeSlot = LOADOUT_POSITION_ACTION;	break;
	default:					break;
	}

	KeyValues *pKVUsage = GetItemDataKey( "usage" );
	if ( !pKVUsage )
		return SCHEMA_INIT_SUCCESS();

	if ( m_eItemType == EItemType::None )
	{
		Warning( "Item definition %s: \"usage\" is ignored without an \"item_type\"\n", GetDefinitionName() );
		return SCHEMA_INIT_SUCCESS();
	}

	FOR_EACH_SUBKEY( pKVUsage, pKVClass )
	{
		const int iClass = FindClassByName( pKVClass->GetName() );
		if ( iClass == TF_CLASS_UNDEFINED )
		{
			Warning( "Item definition %s: \"usage\" names unknown class \"%s\"\n", GetDefinitionName(), pKVClass->GetName() );
			continue;
		}

		const bool bIsBlock = pKVClass->GetDataType() == KeyValues::TYPE_NONE;
		if ( bIsBlock != ( m_eItemType == EItemType::Weapon ) )
		{
			Warning( bIsBlock ? "Item definition %s: \"usage\" lists slots for \"%s\", but only weapons have them\n"
				: "Item definition %s: \"usage\" lists no slots for \"%s\"\n", GetDefinitionName(), pKVClass->GetName() );
			continue;
		}

		uint32 unSlots = 0;
		if ( !bIsBlock )
		{
			unSlots = pKVClass->GetBool() ? ( 1u << iTypeSlot ) : 0;
		}
		else
		{
			FOR_EACH_VALUE( pKVClass, pKVSlot )
			{
				const int iSlot = FindWeaponSlotByName( pKVSlot->GetName() );
				if ( iSlot == LOADOUT_POSITION_INVALID )
				{
					Warning( "Item definition %s: \"usage\" names unknown weapon slot \"%s\"\n", GetDefinitionName(), pKVSlot->GetName() );
					continue;
				}

				// Later keys win, like in the rest of the schema
				if ( pKVSlot->GetBool() )
				{
					unSlots |= 1u << iSlot;
				}
				else
				{
					unSlots &= ~( 1u << iSlot );
				}
			}
		}

		m_unLoadoutSlots[iClass] = unSlots;
		m_vbClassUsability.Set( iClass, unSlots != 0 );
	}

	// The default slot is the one most classes use, the lowest of them if there are several
	m_iDefaultLoadoutSlot = iTypeSlot;
	if ( m_eItemType == EItemType::Weapon )
	{
		int nMostClasses = 0;
		for ( int iSlot = 0; iSlot < LOADOUT_WEAPON_POSITION_COUNT; iSlot++ )
		{
			int nClasses = 0;
			for ( uint32 unSlots : m_unLoadoutSlots )
			{
				nClasses += ( unSlots >> iSlot ) & 1;
			}

			if ( nClasses > nMostClasses )
			{
				nMostClasses = nClasses;
				m_iDefaultLoadoutSlot = iSlot;
			}
		}
	}

	return SCHEMA_INIT_SUCCESS();
}

//-----------------------------------------------------------------------------
// Purpose: Sets each class's equip regions: the item's own, plus the ones an
//			"equip_regions_per_class" block lists for that class, as
//			"<class>" { "<region>" "1" }
//-----------------------------------------------------------------------------
bool CTFItemDefinition::InitEquipRegionsPerClass( KeyValues *pKVItemData, CUtlVector<CUtlString> *pVecErrors )
{
	for ( int i = 0; i < LOADOUT_COUNT; i++ )
	{
		m_unEquipRegionMaskPerClass[i] = GetEquipRegionMask();
		m_unEquipRegionConflictMaskPerClass[i] = GetEquipRegionConflictMask();
	}

	KeyValues *pKVPerClass = pKVItemData->FindKey( "equip_regions_per_class" );
	if ( !pKVPerClass )
		return SCHEMA_INIT_SUCCESS();

	for ( KeyValues *pKVClass = pKVPerClass->GetFirstSubKey(); pKVClass; pKVClass = pKVClass->GetNextKey() )
	{
		const int iClass = StringFieldToInt( pKVClass->GetName(), GetItemSchema()->GetClassUsabilityStrings() );
		SCHEMA_INIT_CHECK(
			iClass >= 0 && iClass < LOADOUT_COUNT,
			"Item definition %s: \"equip_regions_per_class\" names unknown class \"%s\"", GetDefinitionName(), pKVClass->GetName() );
		if ( iClass < 0 || iClass >= LOADOUT_COUNT )
			continue;

		for ( KeyValues *pKVRegion = pKVClass->GetFirstSubKey(); pKVRegion; pKVRegion = pKVRegion->GetNextKey() )
		{
			const char *pszRegionName = pKVRegion->GetName();
			const equip_region_mask_t unConflictMask = GetItemSchema()->GetEquipRegionMaskByName( pszRegionName );
			SCHEMA_INIT_CHECK(
				unConflictMask != 0,
				"Item definition %s: Unable to find equip region mask for region named \"%s\"", GetDefinitionName(), pszRegionName );

			m_unEquipRegionMaskPerClass[iClass] |= GetItemSchema()->GetEquipRegionBitMaskByName( pszRegionName );
			m_unEquipRegionConflictMaskPerClass[iClass] |= unConflictMask;
		}
	}

	return SCHEMA_INIT_SUCCESS();
}

#if defined(CLIENT_DLL) || defined(GAME_DLL)
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CTFItemDefinition::BInitFromTestItemKVs( int iNewDefIndex, KeyValues *pKVItem, CUtlVector<CUtlString>* pVecErrors )
{
	if ( !CEconItemDefinition::BInitFromTestItemKVs( iNewDefIndex, pKVItem, pVecErrors ) )
		return false;

	// Use the tester's class usage choices, even when testing existing items
	m_vbClassUsability.ClearAll();
	int iClassUsage = pKVItem->GetInt( "class_usage", 0 );
	for ( int i = 0; i < LOADOUT_COUNT; i++ )
	{
		if ( iClassUsage & (1 << i) || (iClassUsage & 1) )
		{
			m_vbClassUsability.Set(i);
			if ( m_unLoadoutSlots[i] == 0 && m_iDefaultLoadoutSlot != LOADOUT_POSITION_INVALID )
			{
				m_unLoadoutSlots[i] = 1u << m_iDefaultLoadoutSlot;
			}
		}
		else
		{
			m_unLoadoutSlots[i] = 0;
		}
	}

	// Initialize player display model.
	for ( int i = 0; i < LOADOUT_COUNT; i++ )
	{
		m_pszPlayerDisplayModel[i] = nullptr;
		m_pszPlayerDisplayModelAlt[i] = nullptr;
	}

	InitPerClassStringArray( pKVItem->FindKey( "model_player_per_class" ), m_pszPlayerDisplayModel );
	InitPerClassStringArray( pKVItem->FindKey( "model_player_per_class_alt" ), m_pszPlayerDisplayModelAlt );

	KeyValues *pTauntKV = pKVItem->FindKey( "taunt" );
	if ( pTauntKV )
	{
		Assert( !m_pTauntData );
		m_pTauntData = new CTFTauntInfo();
		if ( !m_pTauntData->BInitFromKV( pTauntKV, pVecErrors ) )
			return false;
	}

	// Stomp duplicate properties.
	if ( !m_pszPlayerDisplayModel[0] )
	{
		m_pszPlayerDisplayModel[0] = GetBasePlayerDisplayModel();
	}

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFItemDefinition::CopyPolymorphic( const CEconItemDefinition *pSourceDef )
{
	Assert( dynamic_cast<const CTFItemDefinition *>( pSourceDef ) != NULL );

	*this = *(const CTFItemDefinition *)pSourceDef;
}
#endif // defined(CLIENT_DLL) || defined(GAME_DLL)

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFStyleInfo::BInitFromKV( KeyValues *pKVStyle, CUtlVector<CUtlString> *pVecErrors )
{
	Assert( pKVStyle );

	m_iSkins[ TF_TEAM_RED ] = pKVStyle->GetInt( "skin_red", 0 );
	m_iSkins[ TF_TEAM_BLUE ] = pKVStyle->GetInt( "skin_blu", 0 );

	m_iViewmodelSkins[ TF_TEAM_RED ] = pKVStyle->GetInt( "v_skin_red", -1 );
	m_iViewmodelSkins[ TF_TEAM_BLUE ] = pKVStyle->GetInt( "v_skin_blu", -1 );

	const char *pszPlayerModel = pKVStyle->GetString( "model_player", nullptr );
	if ( pszPlayerModel )
	{
		for ( int i = 0; i < LOADOUT_COUNT; i++ )
		{
			m_pszPlayerDisplayModel[0][i] = pszPlayerModel;
		}
	}
	else
	{	
		InitPerClassStringArray( pKVStyle->FindKey( "model_player_per_class" ), m_pszPlayerDisplayModel[0] );
		InitPerClassStringArray( pKVStyle->FindKey( "model_player_per_class_red" ), m_pszPlayerDisplayModel[0] );
		InitPerClassStringArray( pKVStyle->FindKey( "model_player_per_class_blue" ), m_pszPlayerDisplayModel[1] );
	}

	CEconStyleInfo::BInitFromKV( pKVStyle, pVecErrors );
}

#if defined(CLIENT_DLL) || defined(GAME_DLL)
//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFItemDefinition::GeneratePrecacheModelStrings( bool bDynamicLoad, CUtlVector<const char *> *out_pVecModelStrings ) const
{
	Assert( out_pVecModelStrings );

	// Is this definition supposed to use dynamic-loaded content or precache it?
	if ( !bDynamicLoad || !IsContentStreamable() )
	{
		// Parent class base meshes, if relevant.
		CEconItemDefinition::GeneratePrecacheModelStrings( bDynamicLoad, out_pVecModelStrings );

		for ( int i = 0; i < LOADOUT_COUNT; i++ )
		{
			// Per-class models.
			const char *pszModel = GetPlayerDisplayModel(i);
			if ( pszModel && pszModel[0] )
			{
				out_pVecModelStrings->AddToTail( pszModel );
			}
			
			// Per-class alt-models
			const char *pszModelAlt = GetPlayerDisplayModelAlt(i);
			if ( pszModelAlt && pszModelAlt[0] )
			{
				out_pVecModelStrings->AddToTail( pszModelAlt );
			}

			// Per-class custom taunt prop
			if ( GetTauntData() )
			{
				const char *pszCustomTauntProp = GetTauntData()->GetProp(i);
				if ( pszCustomTauntProp && pszCustomTauntProp[0] )
				{
					out_pVecModelStrings->AddToTail( pszCustomTauntProp );
				}
			}
		}

		const char *pszModel = GetWorldDisplayModel();
		if ( pszModel && pszModel[0] )
		{
			out_pVecModelStrings->AddToTail( pszModel );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFStyleInfo::GeneratePrecacheModelStringsForStyle( CUtlVector<const char *> *out_pVecModelStrings ) const
{
	Assert( out_pVecModelStrings );

	for ( const auto &pszPlayerDisplayModel : m_pszPlayerDisplayModel )
	{
		for ( int j = 0; j < ARRAYSIZE( pszPlayerDisplayModel ); j++ )
		{
			const char* pszModelName = pszPlayerDisplayModel[j];
			if ( pszModelName && *pszModelName )
			{
				out_pVecModelStrings->AddToTail( pszModelName );
			}
		}
	}

	CEconStyleInfo::GeneratePrecacheModelStringsForStyle( out_pVecModelStrings );
}
#endif // defined(CLIENT_DLL) || defined(GAME_DLL)

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
const char *CTFStyleInfo::GetPlayerDisplayModel( int iClass, int iTeam ) const
{
	Assert( iClass >= 0 );
	Assert( iClass < ARRAYSIZE( m_pszPlayerDisplayModel[0] ) );

	const char *pszBlueModel = m_pszPlayerDisplayModel[1][iClass];
	if ( iTeam == TF_TEAM_BLUE && pszBlueModel && *pszBlueModel )
	{
		return pszBlueModel;
	}

	// always return red team as default
	return m_pszPlayerDisplayModel[0][iClass];
}

//-----------------------------------------------------------------------------
// Purpose: Return the load-out slot that this item is placed into, the lowest one if
//			the class can place it in several
//-----------------------------------------------------------------------------
int CTFItemDefinition::GetLoadoutSlot( int iLoadoutClass ) const
{
	if ( iLoadoutClass <= 0 || iLoadoutClass >= LOADOUT_COUNT )
		return m_iDefaultLoadoutSlot;

	return GetLowestSlot( m_unLoadoutSlots[iLoadoutClass] );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool CTFItemDefinition::CanBeUsedInSlot( int iClass, int iSlot ) const
{
	if ( !IsValidItemSlot( iSlot ) )
		return false;

	if ( IsCosmeticSlot( iSlot ) )
	{
		iSlot = LOADOUT_POSITION_COSMETIC1;
	}
	else if ( IsTauntSlot( iSlot ) )
	{
		iSlot = LOADOUT_POSITION_TAUNT;
	}

	return ( GetLoadoutSlots( iClass ) & ( 1u << iSlot ) ) != 0;
}

//-----------------------------------------------------------------------------
// Purpose: Returns true if this item is in a wearable slot, or is acting as a wearable
//-----------------------------------------------------------------------------
bool CTFItemDefinition::IsAWearable() const
{
	if ( IsWearableSlot( GetDefaultLoadoutSlot() ) && !IsActingAsAWeapon() )
		return true;

	if ( IsActingAsAWearable() )
		return true;

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Returns true if the content for this item view should be streamed. If false,
//			it should be preloaded.
//-----------------------------------------------------------------------------
ConVar item_enable_content_streaming( "item_enable_content_streaming", "1", FCVAR_DEVELOPMENTONLY | FCVAR_REPLICATED );

bool CTFItemDefinition::IsContentStreamable() const
{
#if defined( WITH_STREAMABLE_WEAPONS )
    extern ConVar tf_loadondemand_default;

    // If we support streamable weapons and loadondemand_default is true, then we do not want to restrict demand loading
    // to wearables only, so skip that check.
    if (!tf_loadondemand_default.GetBool())
#endif
    {
        if (!IsAWearable())
            return false;
    }
	return item_enable_content_streaming.GetBool()
		&& CEconItemDefinition::IsContentStreamable();
}

//-----------------------------------------------------------------------------
// Purpose: Lazy-populate m_vecValidPaintkitDefs with all of the paintkits that
//			can be applied to this item def.
//-----------------------------------------------------------------------------
const CUtlVector< uint32 >& CTFItemDefinition::GetValidPaintkits() const
{
	if ( !m_bValidPaintkitsGenerated )
	{
		m_bValidPaintkitsGenerated = true;
		auto& mapDefs = GetProtoScriptObjDefManager()->GetDefinitionMapForType( DEF_TYPE_PAINTKIT_DEFINITION );
		FOR_EACH_MAP_FAST( mapDefs, i )
		{
			const auto* pDef = (const CPaintKitDefinition*)mapDefs[ i ];
			if ( pDef->CanApplyToItem( GetDefinitionIndex() ) )
			{
				m_vecValidPaintkitDefs.AddToTail( pDef->GetDefIndex() );
			}
		}
	}

	return m_vecValidPaintkitDefs;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CTFItemDefinition::CanBeUsedByAllClasses( void ) const
{
	// Right now, Civilian isn't a real class, so we only have 9 classes in this check
	for ( int iClass = 1; iClass < (LOADOUT_COUNT-1); iClass++ )
	{
		if ( !CanBeUsedByClass(iClass) )
			return false;
	}
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
bool CTFItemDefinition::CanBePlacedInSlot( int nSlot ) const
{
	if ( !IsValidItemSlot( nSlot ) )
		return false;

	for ( uint32 unSlots : m_unLoadoutSlots )
	{
		if ( unSlots & ( 1u << nSlot ) )
			return true;
	}
	return false;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
// Used to convert strings to ints for class usability
struct PlayerClassInfo_t
{
	const char	*m_pchName;
	const char	*m_pchLocalizationKey;
};

static PlayerClassInfo_t gs_PlayerClassData[] =
{
	{ "Undefined",	"#TF_Class_Name_Undefined" },
	{ "Scout",		"#TF_Class_Name_Scout" },
	{ "Sniper",		"#TF_Class_Name_Sniper" },
	{ "Soldier",	"#TF_Class_Name_Soldier" },
	{ "Demoman",	"#TF_Class_Name_Demoman" },
	{ "Medic",		"#TF_Class_Name_Medic" },
	{ "Heavy",		"#TF_Class_Name_HWGuy" },
	{ "Pyro",		"#TF_Class_Name_Pyro" },
	{ "Spy",		"#TF_Class_Name_Spy" },
	{ "Engineer",	"#TF_Class_Name_Engineer" },
	{ "Invalid",	"" }						// lots of code loops over these classes based on LOADOUT_COUNT, which is wrong, but this allows them to do it safely
};

bool BIsPlayerClassValid( int iClass )
{
	return iClass >= 0 && iClass < ARRAYSIZE( gs_PlayerClassData );
}

const char *GetPlayerClassName( int iClass )
{
	if ( !BIsPlayerClassValid( iClass ) )
		return nullptr;

	return gs_PlayerClassData[ iClass ].m_pchName;
}

const char *GetPlayerClassLocalizationKey( int iClass )
{
	if ( !BIsPlayerClassValid( iClass ) )
		return nullptr;

	return gs_PlayerClassData[ iClass ].m_pchLocalizationKey;
}

// Loadout positions
const char *g_szLoadoutStrings[] = 
{
	// Weapons & Equipment
	"primary",		// LOADOUT_POSITION_PRIMARY = 0,
	"secondary",	// LOADOUT_POSITION_SECONDARY,
	"melee",		// LOADOUT_POSITION_MELEE,
	"utility",		// LOADOUT_POSITION_UTILITY,
	"building",		// LOADOUT_POSITION_BUILDING,
	"pda",			// LOADOUT_POSITION_PDA,
	"pda2",			// LOADOUT_POSITION_PDA2,

	// Wearables
	"cosmetic",		// LOADOUT_POSITION_COSMETIC1,
	"",				// LOADOUT_POSITION_COSMETIC2
	"action",		// LOADOUT_POSITION_ACTION,
	"",				// LOADOUT_POSITION_COSMETIC3

	"taunt",		// LOADOUT_POSITION_TAUNT
	"",				// LOADOUT_POSITION_TAUNT2
	"",				// LOADOUT_POSITION_TAUNT3
	"",				// LOADOUT_POSITION_TAUNT4
	"",				// LOADOUT_POSITION_TAUNT5
	"",				// LOADOUT_POSITION_TAUNT6
	"",				// LOADOUT_POSITION_TAUNT7
	"",				// LOADOUT_POSITION_TAUNT8

};
static_assert( ARRAYSIZE( g_szLoadoutStrings ) <= CLASS_LOADOUT_POSITION_COUNT );	// we don't support mapping directly to slots like "cosmetic2-3", "taunt2-8", etc.

// Loadout positions used to display loadout slots to players (localized)
const char *g_szLoadoutStringsForDisplay[] =
{
	// Weapons & Equipment
	"#LoadoutSlot_Primary",		// LOADOUT_POSITION_PRIMARY = 0,
	"#LoadoutSlot_Secondary",	// LOADOUT_POSITION_SECONDARY,
	"#LoadoutSlot_Melee",		// LOADOUT_POSITION_MELEE,
	"#LoadoutSlot_Utility",		// LOADOUT_POSITION_UTILITY,
	"#LoadoutSlot_Building",	// LOADOUT_POSITION_BUILDING,
	"#LoadoutSlot_pda",			// LOADOUT_POSITION_PDA,
	"#LoadoutSlot_pda2",		// LOADOUT_POSITION_PDA2

	// Wearables
	"#LoadoutSlot_Misc",		// LOADOUT_POSITION_COSMETIC1
	"#LoadoutSlot_Misc",		// LOADOUT_POSITION_COSMETIC2
	"#LoadoutSlot_Action",		// LOADOUT_POSITION_ACTION
	"#LoadoutSlot_Misc",		// LOADOUT_POSITION_COSMETIC3
	
	"#LoadoutSlot_Taunt",		// LOADOUT_POSITION_TAUNT,
	"#LoadoutSlot_Taunt2",		// LOADOUT_POSITION_TAUNT2,
	"#LoadoutSlot_Taunt3",		// LOADOUT_POSITION_TAUNT3,
	"#LoadoutSlot_Taunt4",		// LOADOUT_POSITION_TAUNT4,
	"#LoadoutSlot_Taunt5",		// LOADOUT_POSITION_TAUNT5,
	"#LoadoutSlot_Taunt6",		// LOADOUT_POSITION_TAUNT6,
	"#LoadoutSlot_Taunt7",		// LOADOUT_POSITION_TAUNT7,
	"#LoadoutSlot_Taunt8",		// LOADOUT_POSITION_TAUNT8,

};
static_assert( ARRAYSIZE( g_szLoadoutStringsForDisplay ) == CLASS_LOADOUT_POSITION_COUNT );

// Weapon types
const char *g_szWeaponTypeSubstrings[] =
{
	// Weapons & Equipment
	"PRIMARY",
	"SECONDARY",
	"MELEE",
	"GRENADE",
	"BUILDING",
	"PDA",
	"ITEM1",
	"ITEM2",
	"HEAD",
	"MISC",
	"MELEE_ALLCLASS",
	"SECONDARY2",
	"PRIMARY2",
	"ITEM3",
	"ITEM4",
	"PASSTIME_BALL"
};
static_assert( ARRAYSIZE( g_szWeaponTypeSubstrings ) == TF_WPN_TYPE_COUNT );

CTFItemSchema::CTFItemSchema()
{
	// Runs at global constructor time, please don't put anything in here, especially asserts
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFItemSchema::Reset()
{
	m_vecMvMMaps.Purge();
	m_vecMvMMissions.Purge();

	for ( auto &unClassWeapons : m_unBaseWeapons )
	{
		for ( item_definition_index_t &unDefIndex : unClassWeapons )
		{
			unDefIndex = INVALID_ITEM_DEF_INDEX;
		}
	}

	CEconItemSchema::Reset();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFItemSchema::InitializeStringTable( const char **ppStringTable, unsigned int unStringCount, CUtlVector<const char *> *out_pvecStringTable )
{
	Assert( ppStringTable != NULL );
	Assert( out_pvecStringTable != NULL );
	Assert( out_pvecStringTable->Size() == 0 );

	for ( unsigned int i = 0; i < unStringCount; i++ )
	{
		Assert( ppStringTable[i] != NULL );
		out_pvecStringTable->AddToTail( ppStringTable[i] );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Parses game specific items_master data.
//-----------------------------------------------------------------------------
bool CTFItemSchema::BInitSchema( KeyValues *pKVRawDefinition, CUtlVector<CUtlString> *pVecErrors )
{
	// First time through, prepare string tables. Must happen before calling parent BInitSchema.
	if ( m_vecClassUsabilityStrings.Size() == 0 )
	{
		// Special case, since player class data is an array of structs, not an array of strings
		for ( unsigned int i = 0; i < ARRAYSIZE( gs_PlayerClassData ); i++ )
		{
			m_vecClassUsabilityStrings.AddToTail( gs_PlayerClassData[i].m_pchName );
		}
		Assert( m_vecClassUsabilityStrings.Size() == LOADOUT_COUNT );
	
		InitializeStringTable( &g_szLoadoutStrings[0],				ARRAYSIZE(g_szLoadoutStrings),				&m_vecClassLoadoutStrings );
		Assert( m_vecClassLoadoutStrings.Size() <= CLASS_LOADOUT_POSITION_COUNT );

		InitializeStringTable( &g_szLoadoutStringsForDisplay[0],	ARRAYSIZE(g_szLoadoutStringsForDisplay),	&m_vecClassLoadoutStringsForDisplay );
		Assert( m_vecClassLoadoutStringsForDisplay.Size() == CLASS_LOADOUT_POSITION_COUNT );

		InitializeStringTable( &g_szWeaponTypeSubstrings[0],		ARRAYSIZE(g_szWeaponTypeSubstrings),		&m_vecWeaponTypeSubstrings );
		Assert( m_vecWeaponTypeSubstrings.Size() == TF_WPN_TYPE_COUNT );
	}
	
	SCHEMA_INIT_SUBSTEP( CEconItemSchema::BInitSchema( pKVRawDefinition, pVecErrors ) );

	InitBaseItems( pKVRawDefinition->FindKey( "base_weapons" ) );

	KeyValues *pKVMvmMaps = pKVRawDefinition->FindKey( "mvm_maps" );
	SCHEMA_INIT_SUBSTEP( BInitMvmMissions( pKVMvmMaps, pVecErrors ) );

#ifdef GAME_DLL
	IGameEvent * event = gameeventmanager->CreateEvent( "schema_updated" );
	if ( event )
	{
		gameeventmanager->FireEvent( event, true );
	}
#elif defined( CLIENT_DLL )
	IGameEvent * event = gameeventmanager->CreateEvent( "schema_updated" );
	if ( event )
	{
		gameeventmanager->FireEventClientSide( event );
	}
#endif

	return SCHEMA_INIT_SUCCESS();
}

/// The weapon a class can use in a slot, or nullptr with the reason why the item isn't one
static const CTFItemDefinition *GetWeaponForSlot( const CEconItemDefinition *pItemDef, int iClass, int iSlot, const char **ppszProblem )
{
	const auto *pDef = static_cast< const CTFItemDefinition * >( pItemDef );
	if ( !pDef )
	{
		*ppszProblem = "doesn't exist";
		return nullptr;
	}

	if ( pDef->GetItemType() != EItemType::Weapon )
	{
		*ppszProblem = "isn't a weapon";
		return nullptr;
	}

	if ( !pDef->CanBeUsedInSlot( iClass, iSlot ) )
	{
		*ppszProblem = "isn't used by the class in that slot";
		return nullptr;
	}

	return pDef;
}

//-----------------------------------------------------------------------------
// Purpose: Finds each class's stock weapons from the "base_weapons" block, as
//			"<class>" { "<slot>" "<item definition index>" }. A slot whose entry is
//			missing or can't be used gets the first weapon that fits it. It's left
//			empty if there is none.
//-----------------------------------------------------------------------------
void CTFItemSchema::InitBaseItems( KeyValues *pKVBaseWeapons )
{
	// Keep the last value given for each slot, so that is the only one checked
	const char *pszEntries[LOADOUT_COUNT][LOADOUT_WEAPON_POSITION_COUNT] = {};
	if ( pKVBaseWeapons )
	{
		FOR_EACH_TRUE_SUBKEY( pKVBaseWeapons, pKVClass )
		{
			const int iClass = FindClassByName( pKVClass->GetName() );
			if ( iClass == TF_CLASS_UNDEFINED )
			{
				Warning( "\"base_weapons\" names unknown class \"%s\"\n", pKVClass->GetName() );
				continue;
			}

			FOR_EACH_VALUE( pKVClass, pKVSlot )
			{
				const int iSlot = FindWeaponSlotByName( pKVSlot->GetName() );
				if ( iSlot == LOADOUT_POSITION_INVALID )
				{
					Warning( "\"base_weapons\" names unknown weapon slot \"%s\" for %s\n", pKVSlot->GetName(), pKVClass->GetName() );
					continue;
				}

				pszEntries[iClass][iSlot] = pKVSlot->GetString();
			}
		}
	}

	const ItemDefinitionMap_t &mapItems = GetItemDefinitionMap();
	const SortedItemDefinitionMap_t &mapSortedItems = GetSortedItemDefinitionMap();
	for ( int iClass = TF_FIRST_NORMAL_CLASS; iClass < TF_LAST_NORMAL_CLASS; iClass++ )
	{
		for ( int iSlot = 0; iSlot < LOADOUT_WEAPON_POSITION_COUNT; iSlot++ )
		{
			const char *pszClass = GetClassUsabilityStrings()[iClass];
			const char *pszSlot = GetLoadoutStrings()[iSlot];
			const char *pszEntry = pszEntries[iClass][iSlot];
			const CTFItemDefinition *pBaseDef = nullptr;

			if ( pszEntry && *pszEntry )
			{
				// Looked up in the map, since GetItemDefinition gives the default definition for unknown indices
				char *pszEnd = nullptr;
				const long nDefIndex = strtol( pszEntry, &pszEnd, 10 );
				const bool bIsIndex = *pszEnd == '\0' && nDefIndex >= 0 && nDefIndex < INVALID_ITEM_DEF_INDEX;
				const int iMapIndex = bIsIndex ? mapItems.Find( (int)nDefIndex ) : mapItems.InvalidIndex();

				const char *pszProblem = nullptr;
				pBaseDef = GetWeaponForSlot( mapItems.IsValidIndex( iMapIndex ) ? mapItems[iMapIndex] : nullptr, iClass, iSlot, &pszProblem );
				if ( !pBaseDef )
				{
					Warning( "\"base_weapons\": %s's %s item %s %s\n", pszClass, pszSlot, pszEntry, pszProblem );
				}
			}

			if ( !pBaseDef )
			{
				FOR_EACH_MAP( mapSortedItems, i )
				{
					const char *pszProblem = nullptr;
					const CTFItemDefinition *pDef = GetWeaponForSlot( mapSortedItems[i], iClass, iSlot, &pszProblem );
					if ( pDef && !pDef->IsHidden() )
					{
						pBaseDef = pDef;
						Warning( "\"base_weapons\" has no usable %s item for %s, using %d (%s)\n", pszSlot, pszClass, pDef->GetDefinitionIndex(), pDef->GetDefinitionName() );
						break;
					}
				}
			}

			if ( pBaseDef )
			{
				m_unBaseWeapons[iClass][iSlot] = pBaseDef->GetDefinitionIndex();
				GetItemDefinition( pBaseDef->GetDefinitionIndex() )->SetBaseItem( true );
			}
		}
	}

	// Action items the game mode hands out, see CTFInventoryManager::GetBaseItemForClass
	static const char *s_pszBaseActionItems[] = { "TF_WEAPON_SPELLBOOK", "TF_WEAPON_GRAPPLINGHOOK", "Default Power Up Canteen (MvM)" };
	for ( const char *pszName : s_pszBaseActionItems )
	{
		CEconItemDefinition *pDef = GetItemDefinitionByName( pszName );
		if ( pDef )
		{
			pDef->SetBaseItem( true );
		}
	}
}

bool CTFItemSchema::BPostSchemaInit( CUtlVector<CUtlString> *pVecErrors )
{
	bool bAllSuccessful = true;
	bAllSuccessful &= CEconItemSchema::BPostSchemaInit( pVecErrors );

	return bAllSuccessful;
}


const char CTFItemSchema::k_rchOverrideItemLevelDescStringAttribName[] = "override item level desc string";

const char CTFItemSchema::k_rchMvMPowerupBottleItemDefName[] = "Power Up Canteen (MvM)";

//-----------------------------------------------------------------------------
// Purpose: Inits data for MVM maps / missions
//-----------------------------------------------------------------------------
bool CTFItemSchema::BInitMvmMissions( KeyValues *pKVMvmMaps, CUtlVector<CUtlString> *pVecErrors )
{
	m_vecMvMMaps.RemoveAll();
	m_vecMvMMissions.RemoveAll();

	if ( nullptr == pKVMvmMaps )
		return true;

	// initialize the rewards sections
	bool bResult = true;
	
	FOR_EACH_TRUE_SUBKEY( pKVMvmMaps, pKVMap )
	{
		int nMapIndex = m_vecMvMMaps.AddToTail();
		MvMMap_t &map = m_vecMvMMaps[nMapIndex];
		map.m_sMap = pKVMap->GetName();
		int nMapNameLen = strlen( map.m_sMap.Get() );
		map.m_sDisplayName = pKVMap->GetString( "display_name" );

		// Locate missions
		KeyValues *pKVMissions = pKVMap->FindKey( "missions" );
		if ( pKVMissions )
		{
			// Parse mission subkeys
			FOR_EACH_TRUE_SUBKEY( pKVMissions, pKVMission )
			{
				int nMissionIndex = m_vecMvMMissions.AddToTail();		// global mission index (not map-specific)
				MvMMission_t &mission = m_vecMvMMissions[nMissionIndex];
				map.m_vecMissions.AddToTail( nMissionIndex );			// index from map -> global mission list
				mission.m_sPop = pKVMission->GetName();
				mission.m_iDisplayMapIndex = nMapIndex;
				mission.m_sDisplayName = pKVMission->GetString( "display_name" );
				mission.m_sMode = pKVMission->GetString( "mode" );
				mission.m_sMapNameActual = pKVMission->GetString( "map_file_override", map.m_sMap.Get() );
				const char *pszDiff = pKVMission->GetString( "difficulty", "" );
				mission.m_eDifficulty = GetMvMChallengeDifficultyByInternalName( pszDiff );
				mission.m_unMannUpPoints = pKVMission->GetInt( "mannup_points" );
				if ( mission.m_eDifficulty == k_EMvMChallengeDifficulty_Invalid )
				{
					pVecErrors->AddToTail( CUtlString( CFmtStr(
						"MvM mission '%s' on map %s has missing or invalid 'difficulty' value", mission.m_sPop.Get(), map.m_sMap.Get() ) ) );
					bResult = false;
					continue;
				}

				// Pop filenames are required to obey a naming convention.
				if ( ( Q_stricmp( mission.m_sPop.Get(), map.m_sMap.Get() ) != 0 )
					&& ( Q_strnicmp( mission.m_sPop.Get(), map.m_sMap.Get(), nMapNameLen ) != 0
					|| mission.m_sPop.Get()[nMapNameLen] != '_' ) )
				{
					pVecErrors->AddToTail( CUtlString( CFmtStr(
						"MvM mission '%s' on map %s does not obey map prefix naming convention", mission.m_sPop.Get(), map.m_sMap.Get() ) ) );
					bResult = false;
					continue;
				}
			}
		}
		SCHEMA_INIT_CHECK( map.m_vecMissions.Count() > 0,
			"MvM map %s doesn't have any associated missions", map.m_sMap.Get() );
	}

	return bResult;
}

//-----------------------------------------------------------------------------
const char *CTFItemSchema::GetMvmMissionName( int iChallengeIndex ) const
{
	if ( iChallengeIndex == k_iMvmMissionIndex_Any )
		return "(any)";

	if ( m_vecMvMMissions.IsValidIndex( iChallengeIndex ) )
		return m_vecMvMMissions[iChallengeIndex].m_sPop.Get();

	Assert( iChallengeIndex == k_iMvmMissionIndex_NotInSchema );
	return "(invalid)";
	
}

//-----------------------------------------------------------------------------
int CTFItemSchema::FindMvmMissionByName( const char *pszMissionName ) const
{
	if ( pszMissionName == nullptr || *pszMissionName == '\0' )
		return k_iMvmMissionIndex_Any;

	FOR_EACH_VEC( m_vecMvMMissions, i )
	{
		if ( !V_stricmp( m_vecMvMMissions[i].m_sPop.Get(), pszMissionName ) )
			return i;
	}
	return k_iMvmMissionIndex_NotInSchema;
}

#ifdef TF_CLIENT_DLL
//-----------------------------------------------------------------------------
// Purpose: Returns the number of actual "real" items referenced by the item definition
// (i.e. items that would take up space in the backpack).  Overriding this here
// to account for map stamps and any other TF-specific item types.
//-----------------------------------------------------------------------------
int CTFItemSchema::CalculateNumberOfConcreteItems( const CEconItemDefinition *pItemDef )
{
	AssertMsg( pItemDef, "NULL item definition!  This should not happen!" );
	if ( !pItemDef )
		return 0;

	if ( pItemDef->GetItemClass() && !Q_strcmp( pItemDef->GetItemClass(), "map_token" ) )
		return 0;

	return CEconItemSchema::CalculateNumberOfConcreteItems( pItemDef );
}
#endif // TF_CLIENT_DLL

RTime32 CTFItemSchema::GetCustomExpirationDate( const char *pszExpirationDate ) const
{
	if ( !V_stricmp( pszExpirationDate, "end_of_halloween" ) )
		return EconHolidays_TerribleHack_GetHalloweenEndData();

	return CEconItemSchema::GetCustomExpirationDate( pszExpirationDate );
}

EMvMChallengeDifficulty GetMvMChallengeDifficultyByInternalName( const char *pszEnglishID )
{
	if ( !Q_stricmp( pszEnglishID, "normal" ) )
		return k_EMvMChallengeDifficulty_Normal;
	if ( !Q_stricmp( pszEnglishID, "intermediate" ) )
		return k_EMvMChallengeDifficulty_Intermediate;
	if ( !Q_stricmp( pszEnglishID, "advanced" ) )
		return k_EMvMChallengeDifficulty_Advanced;
	if ( !Q_stricmp( pszEnglishID, "expert" ) )
		return k_EMvMChallengeDifficulty_Expert;
	if ( !Q_stricmp( pszEnglishID, "haunted" ) )
		return k_EMvMChallengeDifficulty_Haunted;
	return k_EMvMChallengeDifficulty_Invalid;
}

const char *GetMvMChallengeDifficultyLocName( EMvMChallengeDifficulty eDifficulty )
{
	switch ( eDifficulty )
	{
		default:
			AssertMsg( false, "Bogus challenge difficulty" );
		case k_EMvMChallengeDifficulty_Normal:
			return "#TF_MvM_Normal";
		case k_EMvMChallengeDifficulty_Intermediate:
			return "#TF_MvM_Intermediate";
		case k_EMvMChallengeDifficulty_Advanced:
			return "#TF_MvM_Advanced";
		case k_EMvMChallengeDifficulty_Expert:
			return "#TF_MvM_Expert";
		case k_EMvMChallengeDifficulty_Haunted:
			return "#TF_MvM_Haunted";
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
IEconTool *CTFItemSchema::CreateEconToolImpl( const char *pszToolType, const char *pszUseString, const char *pszUsageRestriction, item_capabilities_t unCapabilities, KeyValues *pUsageKV )
{
	if ( pszToolType )
	{
		if ( !V_stricmp( pszToolType, "tf_spellbook_page" ) )
		{
			// Error checking -- make sure we aren't setting properties in the schema that we don't support.
			if ( pszUsageRestriction )					return nullptr;
				
			return new CEconTool_TFSpellbookPage( pszToolType, unCapabilities );
		}

		if ( !V_stricmp( pszToolType, "tf_event_enable" ) )
		{
			// Error checking -- make sure we aren't setting properties in the schema that we don't support.
			if ( pszUsageRestriction )					return nullptr;
			if ( unCapabilities != ITEM_CAP_NONE )		return nullptr;
			if ( pUsageKV )								return nullptr;

			return new CEconTool_TFEventEnableHalloween( pszToolType, pszUseString );
		}
	}

	return CEconItemSchema::CreateEconToolImpl( pszToolType, pszUseString, pszUsageRestriction, unCapabilities, pUsageKV );
}


