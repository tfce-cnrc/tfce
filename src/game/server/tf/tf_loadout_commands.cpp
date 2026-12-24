//
// Purpose: Server operator commands for inspecting player loadouts and setting the items of bots
//
//=============================================================================

#include "cbase.h"
#include "tf_player.h"
#include "tf_item_inventory.h"
#include "bot/tf_bot.h"
#include "tier3/tier3.h"
#include "vgui/ILocalize.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Slot names accepted by the commands, indexed by loadout position
static const char *s_pszLoadoutSlotNames[] =
{
	"primary",
	"secondary",
	"melee",
	"utility",
	"building",
	"pda",
	"pda2",
	"cosmetic1",
	"cosmetic2",
	"action",
	"cosmetic3",
	"taunt",
	"taunt2",
	"taunt3",
	"taunt4",
	"taunt5",
	"taunt6",
	"taunt7",
	"taunt8",
};
static_assert( ARRAYSIZE( s_pszLoadoutSlotNames ) == CLASS_LOADOUT_POSITION_COUNT );

// Class of a slot specifier that applies to every class
constexpr int LOADOUT_SPEC_ALL_CLASSES = -1;

//-----------------------------------------------------------------------------
// Purpose: A "[class/]slot" argument. Either part may be left out.
//-----------------------------------------------------------------------------
struct SLoadoutSlotSpec
{
	int m_iClass = TF_CLASS_UNDEFINED;		// TF_CLASS_UNDEFINED for the player's current class
	int m_iSlot = LOADOUT_POSITION_INVALID;	// LOADOUT_POSITION_INVALID if no slot was given
};

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
static bool IsNumber( const char *psz )
{
	if ( !*psz )
		return false;

	for ( ; *psz; psz++ )
	{
		if ( !V_isdigit( *psz ) )
			return false;
	}

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Class from a name ("heavy", "heavyweapons") or number. TF_CLASS_UNDEFINED if there is none.
//-----------------------------------------------------------------------------
static int ParseLoadoutClass( const char *pszClass, bool bAllowNumber )
{
	if ( IsNumber( pszClass ) )
	{
		const int iClass = V_atoi( pszClass );
		return ( bAllowNumber && iClass >= TF_FIRST_NORMAL_CLASS && iClass < TF_LAST_NORMAL_CLASS ) ? iClass : TF_CLASS_UNDEFINED;
	}

	for ( int iClass = TF_FIRST_NORMAL_CLASS; iClass < TF_LAST_NORMAL_CLASS; iClass++ )
	{
		if ( !V_stricmp( pszClass, g_aRawPlayerClassNames[iClass] ) || !V_stricmp( pszClass, g_aPlayerClassNames_NonLocalized[iClass] ) )
			return iClass;
	}

	return TF_CLASS_UNDEFINED;
}

//-----------------------------------------------------------------------------
// Purpose: Slot from a name or number. LOADOUT_POSITION_INVALID if there is none.
//-----------------------------------------------------------------------------
static int ParseLoadoutSlot( const char *pszSlot )
{
	if ( IsNumber( pszSlot ) )
	{
		const int iSlot = V_atoi( pszSlot );
		return IsValidItemSlot( iSlot ) ? iSlot : LOADOUT_POSITION_INVALID;
	}

	for ( int iSlot = 0; iSlot < CLASS_LOADOUT_POSITION_COUNT; iSlot++ )
	{
		if ( !V_stricmp( pszSlot, s_pszLoadoutSlotNames[iSlot] ) )
			return iSlot;
	}

	return LOADOUT_POSITION_INVALID;
}

//-----------------------------------------------------------------------------
// Purpose: Parses "[class/]slot". The class may be a name, a number or "all". On its own,
//			a class name is taken as a class when bSlotRequired is false. Prints why
//			the argument is invalid and returns false if it is.
//-----------------------------------------------------------------------------
static bool ParseLoadoutSlotSpec( const char *pszSpec, bool bSlotRequired, SLoadoutSlotSpec &spec )
{
	spec = SLoadoutSlotSpec();

	const char *pszSeparator = V_strstr( pszSpec, "/" );
	if ( pszSeparator )
	{
		char szClass[64];
		V_strncpy( szClass, pszSpec, MIN( (int)sizeof( szClass ), (int)( pszSeparator - pszSpec ) + 1 ) );

		if ( !V_stricmp( szClass, "all" ) )
		{
			spec.m_iClass = LOADOUT_SPEC_ALL_CLASSES;
		}
		else
		{
			spec.m_iClass = ParseLoadoutClass( szClass, true );
			if ( spec.m_iClass == TF_CLASS_UNDEFINED )
			{
				Warning( "Unknown class '%s'\n", szClass );
				return false;
			}
		}

		const char *pszSlot = pszSeparator + 1;
		if ( *pszSlot || bSlotRequired )
		{
			spec.m_iSlot = ParseLoadoutSlot( pszSlot );
			if ( spec.m_iSlot == LOADOUT_POSITION_INVALID )
			{
				Warning( "Unknown slot '%s'\n", pszSlot );
				return false;
			}
		}

		return true;
	}

	if ( !bSlotRequired )
	{
		if ( !V_stricmp( pszSpec, "all" ) )
		{
			spec.m_iClass = LOADOUT_SPEC_ALL_CLASSES;
			return true;
		}

		spec.m_iClass = ParseLoadoutClass( pszSpec, false );
		if ( spec.m_iClass != TF_CLASS_UNDEFINED )
			return true;
	}

	spec.m_iSlot = ParseLoadoutSlot( pszSpec );
	if ( spec.m_iSlot == LOADOUT_POSITION_INVALID )
	{
		Warning( bSlotRequired ? "Unknown slot '%s'\n" : "Unknown class or slot '%s'\n", pszSpec );
		return false;
	}

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: The class a slot specifier refers to for a player, TF_CLASS_UNDEFINED if
//			it refers to their current class and they have none.
//-----------------------------------------------------------------------------
static int GetLoadoutSpecClass( const SLoadoutSlotSpec &spec, CTFPlayer *pPlayer )
{
	if ( spec.m_iClass != TF_CLASS_UNDEFINED )
		return spec.m_iClass;

	const int iClass = pPlayer->GetPlayerClass()->GetClassIndex();
	return ( iClass >= TF_FIRST_NORMAL_CLASS && iClass < TF_LAST_NORMAL_CLASS ) ? iClass : TF_CLASS_UNDEFINED;
}

//-----------------------------------------------------------------------------
// Purpose: The name of an item. Item names are only localized where the language files
//			are loaded, such as on a listen server, so the schema name is used otherwise.
//-----------------------------------------------------------------------------
static const char *GetItemName( const CEconItemDefinition *pDef, char *pszBuffer, int nBufferSize )
{
	const char *pszBaseName = pDef->GetItemBaseName();
	const wchar_t *pwszName = ( g_pVGuiLocalize && pszBaseName && *pszBaseName ) ? g_pVGuiLocalize->Find( pszBaseName ) : nullptr;
	if ( pwszName && *pwszName )
	{
		g_pVGuiLocalize->ConvertUnicodeToANSI( pwszName, pszBuffer, nBufferSize );
		return pszBuffer;
	}

	V_strncpy( pszBuffer, pDef->GetDefinitionName(), nBufferSize );
	return pszBuffer;
}

//-----------------------------------------------------------------------------
// Purpose: The definition with an index, or nullptr. The schema returns its default
//			definition for unknown indices.
//-----------------------------------------------------------------------------
static const CTFItemDefinition *FindItemDefinition( item_definition_index_t unDefIndex )
{
	const CEconItemSchema::ItemDefinitionMap_t &mapItemDefs = GetItemSchema()->GetItemDefinitionMap();
	if ( !mapItemDefs.IsValidIndex( mapItemDefs.Find( unDefIndex ) ) )
		return nullptr;

	return GetItemSchema()->GetTFItemDefinition( unDefIndex );
}

//-----------------------------------------------------------------------------
// Purpose: Describes the customizations of a loadout entry, e.g. " [paint 5052, australium]"
//-----------------------------------------------------------------------------
static void DescribeCustomization( const SLoadoutCustomization &custom, CUtlString &strOut )
{
	CUtlVector< CUtlString > vecParts;
	if ( custom.HasVariant() )
	{
		vecParts.AddToTail( CFmtStr( "reskin %d", custom.m_unVariantDef ).Get() );
	}
	if ( custom.m_unStyle != 0 )
	{
		vecParts.AddToTail( CFmtStr( "style %d", custom.m_unStyle ).Get() );
	}
	if ( custom.m_unPaintDef != INVALID_ITEM_DEF_INDEX )
	{
		vecParts.AddToTail( CFmtStr( "paint %d", custom.m_unPaintDef ).Get() );
	}
	if ( custom.m_unPaintKit != 0 )
	{
		vecParts.AddToTail( CFmtStr( "war paint %u, wear %.2f, seed %llu", custom.m_unPaintKit, custom.m_flWear, (unsigned long long)custom.m_unSeed ).Get() );
	}
	if ( custom.m_bAustralium )
	{
		vecParts.AddToTail( "australium" );
	}
	if ( custom.m_bFestive )
	{
		vecParts.AddToTail( "festive" );
	}

	strOut.Clear();
	FOR_EACH_VEC( vecParts, i )
	{
		strOut += ( i == 0 ) ? " [" : ", ";
		strOut += vecParts[i];
	}
	if ( vecParts.Count() > 0 )
	{
		strOut += "]";
	}
}

//-----------------------------------------------------------------------------
// Purpose: Prints one slot of a player's loadout. Slots the class has no item for are
//			skipped unless bAlways is set.
//-----------------------------------------------------------------------------
static void PrintLoadoutSlot( CTFPlayer *pPlayer, int iClass, int iSlot, bool bAlways )
{
	CTFPlayerInventory *pInventory = pPlayer->Inventory();
	const SLoadoutEntry &entry = pInventory->GetLoadoutEntry( iClass, iSlot );
	char szName[256];

	if ( !entry.IsStock() )
	{
		const CTFItemDefinition *pDef = FindItemDefinition( entry.m_unDefIndex );
		CUtlString strCustom;
		DescribeCustomization( entry.m_Custom, strCustom );
		Msg( "    %-10s %5d  %s%s\n", s_pszLoadoutSlotNames[iSlot], entry.m_unDefIndex, pDef ? GetItemName( pDef, szName, sizeof( szName ) ) : "(unknown item)", strCustom.Get() );
		return;
	}

	CEconItemView *pItem = pInventory->GetItemInLoadout( iClass, iSlot );
	if ( pItem && pItem->IsValid() && pItem->GetItemDefinition() )
	{
		Msg( "    %-10s %5d  %s (stock)\n", s_pszLoadoutSlotNames[iSlot], pItem->GetItemDefIndex(), GetItemName( pItem->GetItemDefinition(), szName, sizeof( szName ) ) );
	}
	else if ( bAlways || IsCosmeticSlot( iSlot ) )
	{
		Msg( "    %-10s %5s  (empty)\n", s_pszLoadoutSlotNames[iSlot], "-" );
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
static void PrintClassLoadout( CTFPlayer *pPlayer, int iClass, int iSlot )
{
	const bool bCurrentClass = pPlayer->GetPlayerClass()->GetClassIndex() == iClass;
	Msg( "  %s%s:\n", g_aPlayerClassNames_NonLocalized[iClass], bCurrentClass ? " (current class)" : "" );

	if ( iSlot != LOADOUT_POSITION_INVALID )
	{
		PrintLoadoutSlot( pPlayer, iClass, iSlot, true );
		return;
	}

	for ( int i = 0; i < CLASS_LOADOUT_POSITION_COUNT; i++ )
	{
		PrintLoadoutSlot( pPlayer, iClass, i, false );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Prints the loadout of a player
//-----------------------------------------------------------------------------
CON_COMMAND_F( cmd_sv_loadout_print, "Print the loadout of a player.\n"
	"Usage: cmd_sv_loadout_print <player> [class|all|[class/]slot]\n"
	"The player is a name, #userid or Steam ID. Without a class, the player's current class is printed.\n"
	"Classes are names (\"soldier\") or, before a slash, numbers. Slots are names (\"primary\", \"cosmetic1\") or numbers.",
	FCVAR_GAMEDLL )
{
	// Listenserver host or rcon access only!
	if ( !UTIL_IsCommandIssuedByServerAdmin() )
		return;

	if ( args.ArgC() < 2 )
	{
		Msg( "Usage: %s <player> [class|all|[class/]slot]\n", args.Arg( 0 ) );
		return;
	}

	CTFPlayer *pPlayer = ToTFPlayer( UTIL_PlayerByCommandArg( args.Arg( 1 ) ) );
	if ( !pPlayer )
	{
		Warning( "No single player matches '%s'\n", args.Arg( 1 ) );
		return;
	}

	SLoadoutSlotSpec spec;
	if ( args.ArgC() >= 3 && !ParseLoadoutSlotSpec( args.Arg( 2 ), false, spec ) )
		return;

	int iClass = GetLoadoutSpecClass( spec, pPlayer );
	if ( iClass == TF_CLASS_UNDEFINED )
	{
		if ( spec.m_iSlot != LOADOUT_POSITION_INVALID )
		{
			Warning( "%s has no class. Give one, e.g. soldier/%s\n", pPlayer->GetPlayerName(), s_pszLoadoutSlotNames[spec.m_iSlot] );
			return;
		}

		// Without a class, show the whole loadout
		iClass = LOADOUT_SPEC_ALL_CLASSES;
	}

	Msg( "Loadout of \"%s\" (#%d):\n", pPlayer->GetPlayerName(), pPlayer->GetUserID() );

	if ( iClass == LOADOUT_SPEC_ALL_CLASSES )
	{
		for ( int i = TF_FIRST_NORMAL_CLASS; i < TF_LAST_NORMAL_CLASS; i++ )
		{
			PrintClassLoadout( pPlayer, i, spec.m_iSlot );
		}
	}
	else
	{
		PrintClassLoadout( pPlayer, iClass, spec.m_iSlot );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Puts an item in a class's slot of a bot's loadout. Prints why if it can't.
//			Returns true if the loadout changed.
//-----------------------------------------------------------------------------
static bool SetBotLoadoutSlot( CTFBot *pBot, int iClass, int iSlot, const CTFItemDefinition *pDef )
{
	const char *pszClassName = g_aPlayerClassNames_NonLocalized[iClass];
	const char *pszSlotName = s_pszLoadoutSlotNames[iSlot];
	char szName[256];

	SLoadoutEntry entry;
	if ( pDef )
	{
		entry.m_unDefIndex = pDef->GetDefinitionIndex();
		GetItemName( pDef, szName, sizeof( szName ) );

		if ( !TF_ValidateLoadoutEntry( iClass, iSlot, entry ) )
		{
			const int iItemSlot = pDef->GetLoadoutSlot( iClass );
			if ( !TF_IsSchemaItemSelectable( pDef ) )
			{
				Warning( "Item %d (%s) can't be picked for loadouts\n", pDef->GetDefinitionIndex(), szName );
			}
			else if ( !pDef->CanBeUsedByClass( iClass ) )
			{
				Warning( "%s can't use item %d (%s)\n", pszClassName, pDef->GetDefinitionIndex(), szName );
			}
			else if ( IsValidItemSlot( iItemSlot ) )
			{
				Warning( "%s can't equip item %d (%s) in %s, it goes in %s\n", pszClassName, pDef->GetDefinitionIndex(), szName, pszSlotName, s_pszLoadoutSlotNames[iItemSlot] );
			}
			else
			{
				Warning( "%s can't equip item %d (%s) in %s\n", pszClassName, pDef->GetDefinitionIndex(), szName, pszSlotName );
			}
			return false;
		}

		// An item can only be equipped once, and equipped items can't share equip regions.
		// Validation turns an uncustomized stock weapon into a stock entry, which can't conflict.
		CTFPlayerInventory *pInventory = pBot->Inventory();
		const equip_region_mask_t unRegions = entry.IsStock() ? 0 : GetItemSchema()->GetTFItemDefinition( entry.m_unDefIndex )->GetEquipRegionMaskForClass( iClass );
		for ( int i = 0; i < CLASS_LOADOUT_POSITION_COUNT && !entry.IsStock(); i++ )
		{
			const SLoadoutEntry &other = pInventory->GetLoadoutEntry( iClass, i );
			if ( i == iSlot || other.IsStock() )
				continue;

			const CTFItemDefinition *pOtherDef = GetItemSchema()->GetTFItemDefinition( other.m_unDefIndex );
			if ( other.m_unDefIndex == entry.m_unDefIndex || ( pOtherDef->GetEquipRegionMaskForClass( iClass ) & unRegions ) )
			{
				char szOtherName[256];
				Warning( "Item %d (%s) conflicts with item %d (%s) in %s/%s of \"%s\". Clear that slot first.\n",
					pDef->GetDefinitionIndex(), szName, other.m_unDefIndex, GetItemName( pOtherDef, szOtherName, sizeof( szOtherName ) ),
					g_aRawPlayerClassNames[iClass], s_pszLoadoutSlotNames[i], pBot->GetPlayerName() );
				return false;
			}
		}
	}

	if ( !pBot->Inventory()->SetLoadoutEntry( iClass, iSlot, entry ) )
	{
		Msg( "%s/%s of \"%s\" is already %s\n", g_aRawPlayerClassNames[iClass], pszSlotName, pBot->GetPlayerName(), pDef ? szName : "stock" );
		return false;
	}

	if ( pDef )
	{
		Msg( "Set %s/%s of \"%s\" to item %d (%s)\n", g_aRawPlayerClassNames[iClass], pszSlotName, pBot->GetPlayerName(), pDef->GetDefinitionIndex(), szName );
	}
	else
	{
		Msg( "Set %s/%s of \"%s\" to stock\n", g_aRawPlayerClassNames[iClass], pszSlotName, pBot->GetPlayerName() );
	}

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Sets a bot's loadout for a slot
//-----------------------------------------------------------------------------
static void SetBotLoadout( CTFBot *pBot, const SLoadoutSlotSpec &spec, const CTFItemDefinition *pDef )
{
	const int iClass = GetLoadoutSpecClass( spec, pBot );
	if ( iClass == TF_CLASS_UNDEFINED )
	{
		Warning( "\"%s\" has no class. Give one, e.g. soldier/%s\n", pBot->GetPlayerName(), s_pszLoadoutSlotNames[spec.m_iSlot] );
		return;
	}

	bool bCurrentClassChanged = false;
	const int iCurrentClass = pBot->GetPlayerClass()->GetClassIndex();

	if ( iClass == LOADOUT_SPEC_ALL_CLASSES )
	{
		// Classes that can't equip the item there are skipped
		int nSet = 0;
		for ( int i = TF_FIRST_NORMAL_CLASS; i < TF_LAST_NORMAL_CLASS; i++ )
		{
			SLoadoutEntry entry;
			entry.m_unDefIndex = pDef ? pDef->GetDefinitionIndex() : INVALID_ITEM_DEF_INDEX;
			if ( !TF_ValidateLoadoutEntry( i, spec.m_iSlot, entry ) )
				continue;

			nSet++;
			if ( SetBotLoadoutSlot( pBot, i, spec.m_iSlot, pDef ) && i == iCurrentClass )
			{
				bCurrentClassChanged = true;
			}
		}

		if ( nSet == 0 && pDef )
		{
			char szName[256];
			Warning( "No class can equip item %d (%s) in %s\n", pDef->GetDefinitionIndex(), GetItemName( pDef, szName, sizeof( szName ) ), s_pszLoadoutSlotNames[spec.m_iSlot] );
		}
	}
	else
	{
		bCurrentClassChanged = SetBotLoadoutSlot( pBot, iClass, spec.m_iSlot, pDef ) && iClass == iCurrentClass;
	}

	// Give the bot its new items right away
	if ( bCurrentClassChanged && pBot->IsAlive() )
	{
		pBot->Regenerate();
	}
}

//-----------------------------------------------------------------------------
// Purpose: Sets an item in the loadout of a bot
//-----------------------------------------------------------------------------
CON_COMMAND_F( tf_bot_slot_set, "Set an item in the loadout of a bot.\n"
	"Usage: tf_bot_slot_set <bot|all> <[class/]slot> <itemdef|stock>\n"
	"Without a class, the bot's current class is set. A class of \"all\" sets every class that can equip the item there.\n"
	"Classes are names (\"soldier\") or numbers. Slots are names (\"primary\", \"cosmetic1\") or numbers.\n"
	"The item is a definition index, a definition name, or \"stock\" to clear the slot.",
	FCVAR_GAMEDLL )
{
	// Listenserver host or rcon access only!
	if ( !UTIL_IsCommandIssuedByServerAdmin() )
		return;

	if ( args.ArgC() < 4 )
	{
		Msg( "Usage: %s <bot|all> <[class/]slot> <itemdef|stock>\n", args.Arg( 0 ) );
		return;
	}

	SLoadoutSlotSpec spec;
	if ( !ParseLoadoutSlotSpec( args.Arg( 2 ), true, spec ) )
		return;

	const char *pszItem = args.Arg( 3 );
	const CTFItemDefinition *pDef = nullptr;
	if ( V_stricmp( pszItem, "stock" ) != 0 )
	{
		if ( IsNumber( pszItem ) )
		{
			const int iDefIndex = V_atoi( pszItem );
			pDef = ( iDefIndex < INVALID_ITEM_DEF_INDEX ) ? FindItemDefinition( (item_definition_index_t)iDefIndex ) : nullptr;
		}
		else
		{
			const CEconItemDefinition *pNamedDef = GetItemSchema()->GetItemDefinitionByName( pszItem );
			pDef = pNamedDef ? GetItemSchema()->GetTFItemDefinition( pNamedDef->GetDefinitionIndex() ) : nullptr;
		}

		if ( !pDef )
		{
			Warning( "Unknown item '%s'\n", pszItem );
			return;
		}
	}

	if ( !V_stricmp( args.Arg( 1 ), "all" ) )
	{
		int nBots = 0;
		for ( int i = 1; i <= gpGlobals->maxClients; i++ )
		{
			CTFBot *pBot = ToTFBot( UTIL_PlayerByIndex( i ) );
			if ( pBot )
			{
				nBots++;
				SetBotLoadout( pBot, spec, pDef );
			}
		}

		if ( nBots == 0 )
		{
			Warning( "There are no bots\n" );
		}
		return;
	}

	CBasePlayer *pPlayer = UTIL_PlayerByCommandArg( args.Arg( 1 ) );
	if ( !pPlayer )
	{
		Warning( "No single player matches '%s'\n", args.Arg( 1 ) );
		return;
	}

	CTFBot *pBot = ToTFBot( pPlayer );
	if ( !pBot )
	{
		Warning( "\"%s\" is not a bot\n", pPlayer->GetPlayerName() );
		return;
	}

	SetBotLoadout( pBot, spec, pDef );
}
