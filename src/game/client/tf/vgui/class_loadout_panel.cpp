//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose:
//
//=============================================================================//


#include "cbase.h"
#include "class_loadout_panel.h"
#include "c_tf_player.h"
#include "vgui_controls/CheckButton.h"
#include "vgui_controls/MenuItem.h"
#include "tf_item_system.h"
#include "loadout_preset_panel.h"
#include "econ_item_description.h"
#include "vgui/IInput.h"
#include "vgui_controls/PanelListPanel.h"
#include "vgui/ILocalize.h"
#include "econ_item_tools.h"
#include "econ_paintkit.h"
#include "tf_proto_script_obj_def.h"

// memdbgon must be the last include file in a .cpp file!!!
#include <tier0/memdbgon.h>

extern ConVar tf_respawn_on_loadoutchanges;

ConVar tf_show_preset_explanation_in_class_loadout( "tf_show_preset_explanation_in_class_loadout", "1", FCVAR_HIDDEN | FCVAR_CLIENTDLL | FCVAR_ARCHIVE );
ConVar tf_show_taunt_explanation_in_class_loadout( "tf_show_taunt_explanation_in_class_loadout", "1", FCVAR_HIDDEN | FCVAR_CLIENTDLL | FCVAR_ARCHIVE );

// Hacky solution to different classes wanting different slots visible in their loadouts, and in different positions
struct LoadoutPanelPositioningInstance
{
	int m_iPos[NUM_ITEM_PANELS_IN_LOADOUT];
};

bool IsTauntPanelPosition( int iButtonPos )
{
	return iButtonPos >= 9 && iButtonPos <= 16;
}

const LoadoutPanelPositioningInstance g_DefaultLoadoutPanelPositioning =
{
	{
		1,	// LOADOUT_POSITION_PRIMARY = 0,
		2,	// LOADOUT_POSITION_SECONDARY,
		3,	// LOADOUT_POSITION_MELEE,
		0,	// LOADOUT_POSITION_UTILITY,  // STAGING ONLY
		0,	// LOADOUT_POSITION_BUILDING,
		0,	// LOADOUT_POSITION_PDA,
		0,	// LOADOUT_POSITION_PDA2,
		5,	// LOADOUT_POSITION_HEAD,
		6,	// LOADOUT_POSITION_MISC,
		8,	// LOADOUT_POSITION_ACTION,
		7,	// LOADOUT_POSITION_MISC2,
		9,	// LOADOUT_POSITION_TAUNT,
		10,	// LOADOUT_POSITION_TAUNT2,
		11,	// LOADOUT_POSITION_TAUNT3,
		12,	// LOADOUT_POSITION_TAUNT4,
		13,	// LOADOUT_POSITION_TAUNT5,
		14,	// LOADOUT_POSITION_TAUNT6,
		15,	// LOADOUT_POSITION_TAUNT7,
		16,	// LOADOUT_POSITION_TAUNT8,

	}
};

const LoadoutPanelPositioningInstance g_LoadoutPanelPositioning_Spy =
{
	{
		0,	// LOADOUT_POSITION_PRIMARY = 0,
		1,	// LOADOUT_POSITION_SECONDARY,
		2,	// LOADOUT_POSITION_MELEE,
		0,	// LOADOUT_POSITION_UTILITY,  // STAGING ONLY
		4,	// LOADOUT_POSITION_BUILDING,		// sapper
		0,	// LOADOUT_POSITION_PDA,			// disguise kit (Hidden)
		3,	// LOADOUT_POSITION_PDA2,			// Watch
		5,	// LOADOUT_POSITION_HEAD,
		6,	// LOADOUT_POSITION_MISC,
		8,	// LOADOUT_POSITION_ACTION,
		7,	// LOADOUT_POSITION_MISC2,
		9,	// LOADOUT_POSITION_TAUNT,
		10,	// LOADOUT_POSITION_TAUNT2,
		11,	// LOADOUT_POSITION_TAUNT3,
		12,	// LOADOUT_POSITION_TAUNT4,
		13,	// LOADOUT_POSITION_TAUNT5,
		14,	// LOADOUT_POSITION_TAUNT6,
		15,	// LOADOUT_POSITION_TAUNT7,
		16,	// LOADOUT_POSITION_TAUNT8,
	}
};

const LoadoutPanelPositioningInstance g_LoadoutPanelPositioning_Engineer =
{
	{
		1,	// LOADOUT_POSITION_PRIMARY = 0,
		2,	// LOADOUT_POSITION_SECONDARY,
		3,	// LOADOUT_POSITION_MELEE,
		0,	// LOADOUT_POSITION_UTILITY,  // STAGING ONLY
		0,	// LOADOUT_POSITION_BUILDING,
		4,	// LOADOUT_POSITION_PDA,
		0,	// LOADOUT_POSITION_PDA2,
		5,	// LOADOUT_POSITION_HEAD,
		6,	// LOADOUT_POSITION_MISC,
		8,	// LOADOUT_POSITION_ACTION,
		7,	// LOADOUT_POSITION_MISC2,
		9,	// LOADOUT_POSITION_TAUNT,
		10,	// LOADOUT_POSITION_TAUNT2,
		11,	// LOADOUT_POSITION_TAUNT3,
		12,	// LOADOUT_POSITION_TAUNT4,
		13,	// LOADOUT_POSITION_TAUNT5,
		14,	// LOADOUT_POSITION_TAUNT6,
		15,	// LOADOUT_POSITION_TAUNT7,
		16,	// LOADOUT_POSITION_TAUNT8,
	}
};

const LoadoutPanelPositioningInstance *g_VisibleLoadoutSlotsPerClass[] =
{
	&g_DefaultLoadoutPanelPositioning,			// TF_CLASS_UNDEFINED
	&g_DefaultLoadoutPanelPositioning,			// TF_CLASS_SCOUT
	&g_DefaultLoadoutPanelPositioning,			// TF_CLASS_SNIPER
	&g_DefaultLoadoutPanelPositioning,			// TF_CLASS_SOLDIER
	&g_DefaultLoadoutPanelPositioning,			// TF_CLASS_DEMOMAN
	&g_DefaultLoadoutPanelPositioning,			// TF_CLASS_MEDIC
	&g_DefaultLoadoutPanelPositioning,			// TF_CLASS_HEAVYWEAPONS
	&g_DefaultLoadoutPanelPositioning,			// TF_CLASS_PYRO
	&g_LoadoutPanelPositioning_Spy,				// TF_CLASS_SPY
	&g_LoadoutPanelPositioning_Engineer,		// TF_CLASS_ENGINEER
};

static_assert( ARRAYSIZE( g_VisibleLoadoutSlotsPerClass ) == TF_LAST_NORMAL_CLASS );

//-----------------------------------------------------------------------------
// Item customization options: style, paint, war paint, Australium and festive
//-----------------------------------------------------------------------------
static const float s_flWearLevels[] = { 0.2f, 0.4f, 0.6f, 0.8f, 1.0f };

CLoadoutItemOptionsPanel::CLoadoutItemOptionsPanel( Panel *parent, const char *pName ) : vgui::EditablePanel( parent, pName )
{
	m_iCurrentClassIndex = -1;
	m_eItemSlot = LOADOUT_POSITION_INVALID;

	m_pListPanel = new vgui::PanelListPanel( this, "PanelListPanel" );
	m_pListPanel->SetFirstColumnWidth( 0 );

	m_pSetStyleButton = new CExButton( m_pListPanel, "SetStyleButton", "#TF_Item_SelectStyle", this, "style_menu" );
	m_pPaintButton = new CExButton( m_pListPanel, "PaintButton", "#TF_Loadout_Paint", this, "paint_menu" );
	m_pWarPaintButton = new CExButton( m_pListPanel, "WarPaintButton", "#TF_Loadout_WarPaint", this, "warpaint_menu" );
	m_pWearButton = new CExButton( m_pListPanel, "WearButton", "#TF_Loadout_Wear", this, "wear_menu" );
	m_pRandomPatternButton = new CExButton( m_pListPanel, "RandomPatternButton", "#TF_Loadout_RandomPattern", this, "random_pattern" );
	m_pFestiveCheckButton = new vgui::CheckButton( m_pListPanel, "FestiveCheckButton", "#TF_Loadout_Festive" );
	m_pFestiveCheckButton->SetCommand( "toggle_festive" );
	m_pFestiveCheckButton->AddActionSignalTarget( this );
	m_pResetButton = new CExButton( m_pListPanel, "ResetCustomizationButton", "#TF_Loadout_ResetCustomization", this, "reset_customization" );
}

//-----------------------------------------------------------------------------
void CLoadoutItemOptionsPanel::ApplySchemeSettings( vgui::IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );
	LoadControlSettings( "resource/UI/ItemOptionsPanel.res" );
}

//-----------------------------------------------------------------------------
CEconItemView* CLoadoutItemOptionsPanel::GetItem( void ) const
{ 
	return TFInventoryManager()->GetItemInLoadoutForClass( m_iCurrentClassIndex, m_eItemSlot );
}

//-----------------------------------------------------------------------------
const CTFItemDefinition *CLoadoutItemOptionsPanel::GetPickedItemDef( void ) const
{
	return GetItemSchema()->GetTFItemDefinition( TF_GetPickedDefIndex( GetItem() ) );
}

//-----------------------------------------------------------------------------
SLoadoutCustomization CLoadoutItemOptionsPanel::GetCustomization( void ) const
{
	const CTFItemDefinition *pDef = GetPickedItemDef();
	if ( !pDef )
		return SLoadoutCustomization();

	return TFInventoryManager()->GetLocalTFInventory()->GetItemCustomization( pDef->GetDefinitionIndex() );
}

//-----------------------------------------------------------------------------
// Purpose: Customizations are stored per picked item and shared by every loadout using it
//-----------------------------------------------------------------------------
void CLoadoutItemOptionsPanel::ApplyCustomization( const SLoadoutCustomization &custom )
{
	const CTFItemDefinition *pDef = GetPickedItemDef();
	if ( !pDef )
		return;

	CTFPlayerInventory *pInventory = TFInventoryManager()->GetLocalTFInventory();
	pInventory->SetItemCustomization( pDef->GetDefinitionIndex(), custom );

	// A customized stock item has to be equipped explicitly
	if ( pInventory->GetLoadoutEntry( m_iCurrentClassIndex, m_eItemSlot ).IsStock() && !custom.IsDefault() )
	{
		pInventory->EquipSchemaItem( m_iCurrentClassIndex, m_eItemSlot, pDef->GetDefinitionIndex() );
	}

	CClassLoadoutPanel *pLoadoutPanel = dynamic_cast< CClassLoadoutPanel* >( GetParent() );
	if ( pLoadoutPanel )
	{
		pLoadoutPanel->UpdateModelPanels();
	}

	UpdateItemOptionsUI();
}

//-----------------------------------------------------------------------------
vgui::Menu *CLoadoutItemOptionsPanel::CreateOptionsMenu( void )
{
	if ( m_hOptionsMenu )
	{
		m_hOptionsMenu->MarkForDeletion();
	}

	vgui::Menu *pMenu = new vgui::Menu( this, "CustomizationMenu" );
	pMenu->SetNumberOfVisibleItems( 20 );
	m_hOptionsMenu = pMenu;
	return pMenu;
}

//-----------------------------------------------------------------------------
// Purpose: Adds a definition's styles to the style menu, checking the current one
//-----------------------------------------------------------------------------
static void AddStyleMenuItems( vgui::Menu *pMenu, vgui::Panel *pTarget, const CTFItemDefinition *pDef, const char *pszCommandPrefix, const wchar_t *pwszPrefix, bool bCurrent, style_index_t unCurrentStyle )
{
	// A definition without styles to pick is a single entry, named by the prefix
	if ( !TF_CanSelectItemStyle( pDef ) )
	{
		const int iItem = pMenu->AddCheckableMenuItem( "Style", pwszPrefix, CFmtStr( "%s0", pszCommandPrefix ), pTarget );
		pMenu->GetMenuItem( iItem )->SetChecked( bCurrent );
		return;
	}

	for ( style_index_t i = 0; i < pDef->GetNumStyles(); i++ )
	{
		const CEconStyleInfo *pStyle = pDef->GetStyleInfo( i );
		if ( !pStyle || !pStyle->IsSelectable() )
			continue;

		const wchar_t *pwszStyle = g_pVGuiLocalize->Find( pStyle->GetName() );
		wchar_t wszLabel[ 256 ];
		if ( pwszPrefix )
		{
			V_snwprintf( wszLabel, ARRAYSIZE( wszLabel ), L"%ls (%ls)", pwszPrefix, pwszStyle ? pwszStyle : L"?" );
		}
		else
		{
			V_wcsncpy( wszLabel, pwszStyle ? pwszStyle : L"?", sizeof( wszLabel ) );
		}

		const int iItem = pMenu->AddCheckableMenuItem( "Style", wszLabel, CFmtStr( "%s%d", pszCommandPrefix, i ), pTarget );
		pMenu->GetMenuItem( iItem )->SetChecked( bCurrent && unCurrentStyle == i );
	}
}

// The name a reskin is listed under
static const wchar_t *GetVariantMenuName( const CTFItemDefinition *pVariantDef )
{
	const wchar_t *pwszName = g_pVGuiLocalize->Find( pVariantDef->GetItemBaseName() );
	return pwszName ? pwszName : L"?";
}

// The name a war paint is listed under
static const wchar_t *GetPaintKitMenuName( uint32 unPaintKit )
{
	const CPaintKitDefinition *pPaintKit = assert_cast< const CPaintKitDefinition* >( GetProtoScriptObjDefManager()->GetDefinition( ProtoDefID_t( DEF_TYPE_PAINTKIT_DEFINITION, unPaintKit ) ) );
	const wchar_t *pwszName = pPaintKit ? g_pVGuiLocalize->Find( pPaintKit->GetDescriptionToken() ) : nullptr;
	return pwszName ? pwszName : L"?";
}

static bool IsPrePaintedVariantPicked( const SLoadoutCustomization &custom )
{
	return custom.HasVariant() && TF_IsPrePaintedItem( GetItemSchema()->GetTFItemDefinition( custom.m_unVariantDef ) );
}

// Has a war paint been picked, either one applied to the item or a pre-painted weapon?
static bool HasWarPaint( const SLoadoutCustomization &custom )
{
	return custom.m_unPaintKit != 0 || IsPrePaintedVariantPicked( custom );
}

// Picking another war paint replaces a picked pre-painted weapon
static void ClearPrePaintedVariant( SLoadoutCustomization &custom )
{
	if ( IsPrePaintedVariantPicked( custom ) )
	{
		custom.m_unVariantDef = INVALID_ITEM_DEF_INDEX;
		custom.m_unStyle = 0;
	}
}

static int CompareMenuNames( const wchar_t *pwszA, const wchar_t *pwszB )
{
	for ( ; *pwszA && towlower( *pwszA ) == towlower( *pwszB ); pwszA++, pwszB++ )
	{
	}
	return (int)towlower( *pwszA ) - (int)towlower( *pwszB );
}

//-----------------------------------------------------------------------------
// Purpose: Styles of the picked item: its own styles, Australium, then its reskins
//-----------------------------------------------------------------------------
void CLoadoutItemOptionsPanel::OpenStyleMenu( void )
{
	const CTFItemDefinition *pDef = GetPickedItemDef();
	if ( !pDef )
		return;

	const SLoadoutCustomization custom = GetCustomization();
	vgui::Menu *pMenu = CreateOptionsMenu();

	// The definition's own styles, on the version given without a reskin or Australium
	SLoadoutCustomization ownCustom = custom;
	ownCustom.m_unVariantDef = INVALID_ITEM_DEF_INDEX;
	ownCustom.m_bAustralium = false;
	const wchar_t *pwszName = g_pVGuiLocalize->Find( pDef->GetItemBaseName() );
	AddStyleMenuItems( pMenu, this, TF_GetCustomizedItemDef( pDef, ownCustom ), "style_", TF_CanSelectItemStyle( TF_GetCustomizedItemDef( pDef, ownCustom ) ) ? nullptr : ( pwszName ? pwszName : L"?" ),
		!custom.HasVariant() && !custom.m_bAustralium, custom.m_unStyle );

	if ( TF_CanAustraliumItem( pDef ) )
	{
		const int iItem = pMenu->AddCheckableMenuItem( "Australium", "#TF_Loadout_Australium", "style_australium", this );
		pMenu->GetMenuItem( iItem )->SetChecked( custom.m_bAustralium );
	}

	CUtlVector< const CTFItemDefinition * > vecVariants;
	TF_GetItemVariants( pDef, m_iCurrentClassIndex, vecVariants );
	FOR_EACH_VEC( vecVariants, i )
	{
		// Pre-painted weapons are offered in the war paint menu
		const CTFItemDefinition *pVariantDef = vecVariants[i];
		if ( TF_IsPrePaintedItem( pVariantDef ) )
			continue;

		AddStyleMenuItems( pMenu, this, pVariantDef, CFmtStr( "variant_%d_", pVariantDef->GetDefinitionIndex() ), GetVariantMenuName( pVariantDef ),
			custom.m_unVariantDef == pVariantDef->GetDefinitionIndex(), custom.m_unStyle );
	}

	vgui::Menu::PlaceContextMenu( this, pMenu );
}

//-----------------------------------------------------------------------------
void CLoadoutItemOptionsPanel::OpenPaintMenu( void )
{
	const CTFItemDefinition *pDef = GetPickedItemDef();
	if ( !pDef )
		return;

	// Paint applies to the picked reskin, if any
	const CTFItemDefinition *pTarget = TF_GetCustomizationTarget( pDef, GetCustomization() );

	vgui::Menu *pMenu = CreateOptionsMenu();
	pMenu->AddMenuItem( "NoPaint", "#TF_Loadout_NoPaint", "paint_none", this );

	const CUtlVector< const CTFItemDefinition * > &vecPaints = TF_GetPaintDefinitions();
	FOR_EACH_VEC( vecPaints, i )
	{
		if ( !CEconSharedToolSupport::ToolCanApplyToDefinition( vecPaints[i], pTarget ) )
			continue;

		const wchar_t *pwszName = g_pVGuiLocalize->Find( vecPaints[i]->GetItemBaseName() );
		pMenu->AddMenuItem( "Paint", pwszName ? pwszName : L"?", CFmtStr( "paint_%d", vecPaints[i]->GetDefinitionIndex() ), this );
	}

	vgui::Menu::PlaceContextMenu( this, pMenu );
}

//-----------------------------------------------------------------------------
void CLoadoutItemOptionsPanel::OpenWarPaintMenu( void )
{
	const CTFItemDefinition *pDef = GetPickedItemDef();
	if ( !pDef )
		return;

	vgui::Menu *pMenu = CreateOptionsMenu();
	pMenu->AddMenuItem( "NoWarPaint", "#TF_Loadout_NoWarPaint", "warpaint_none", this );

	struct SWarPaintMenuItem
	{
		const wchar_t	*m_pwszName;
		CUtlString		m_strCommand;
	};
	CUtlVector< SWarPaintMenuItem > vecItems;

	// War paints are applied to the "Upgradeable" variant of stock weapons, or the picked reskin.
	// A picked pre-painted weapon is replaced by the war paint, so it doesn't count as a reskin.
	SLoadoutCustomization paintedCustom = GetCustomization();
	const CTFItemDefinition *pPickedVariant = paintedCustom.HasVariant() ? GetItemSchema()->GetTFItemDefinition( paintedCustom.m_unVariantDef ) : nullptr;
	const bool bReskinPicked = pPickedVariant && !TF_IsPrePaintedItem( pPickedVariant );
	if ( !bReskinPicked )
	{
		paintedCustom.m_unVariantDef = INVALID_ITEM_DEF_INDEX;
	}
	paintedCustom.m_unPaintKit = 1;
	const CTFItemDefinition *pVariantDef = TF_GetCustomizedItemDef( pDef, paintedCustom );

	if ( TF_CanWarPaintItem( pVariantDef ) )
	{
		const CUtlVector< uint32 > &vecPaintKits = pVariantDef->GetValidPaintkits();
		FOR_EACH_VEC( vecPaintKits, i )
		{
			SWarPaintMenuItem *pItem = vecItems.AddToTailGetPtr();
			pItem->m_pwszName = GetPaintKitMenuName( vecPaintKits[i] );
			pItem->m_strCommand.Format( "warpaint_%u", vecPaintKits[i] );
		}
	}

	// War paints only sold on a particular weapon come with their own definition
	if ( !bReskinPicked )
	{
		CUtlVector< const CTFItemDefinition * > vecPrePainted;
		TF_GetPrePaintedVariants( pDef, m_iCurrentClassIndex, vecPrePainted );
		FOR_EACH_VEC( vecPrePainted, i )
		{
			uint32 unPaintKit = 0;
			if ( !GetPaintKitDefIndex( vecPrePainted[i], &unPaintKit ) )
				continue;

			SWarPaintMenuItem *pItem = vecItems.AddToTailGetPtr();
			pItem->m_pwszName = GetPaintKitMenuName( unPaintKit );
			pItem->m_strCommand.Format( "warpaint_variant_%d", vecPrePainted[i]->GetDefinitionIndex() );
		}
	}

	vecItems.Sort( []( const SWarPaintMenuItem *pA, const SWarPaintMenuItem *pB ) { return CompareMenuNames( pA->m_pwszName, pB->m_pwszName ); } );
	FOR_EACH_VEC( vecItems, i )
	{
		pMenu->AddMenuItem( "WarPaint", vecItems[i].m_pwszName, vecItems[i].m_strCommand.Get(), this );
	}

	vgui::Menu::PlaceContextMenu( this, pMenu );
}

//-----------------------------------------------------------------------------
void CLoadoutItemOptionsPanel::OpenWearMenu( void )
{
	vgui::Menu *pMenu = CreateOptionsMenu();
	for ( int i = 0; i < ARRAYSIZE( s_flWearLevels ); i++ )
	{
		extern const char *GetWearLocalizationString( float flWear );
		pMenu->AddMenuItem( "Wear", GetWearLocalizationString( s_flWearLevels[i] ), CFmtStr( "wear_%d", i ), this );
	}

	vgui::Menu::PlaceContextMenu( this, pMenu );
}

//-----------------------------------------------------------------------------
void CLoadoutItemOptionsPanel::OnCommand( const char *command )
{
	SLoadoutCustomization custom = GetCustomization();

	if ( FStrEq( command, "style_menu" ) )
	{
		OpenStyleMenu();
	}
	else if ( !V_strncmp( command, "style_", 6 ) )
	{
		// "style_<style>" picks a style of the definition itself, "style_australium" its gold style
		custom.m_unVariantDef = INVALID_ITEM_DEF_INDEX;
		custom.m_bAustralium = FStrEq( command + 6, "australium" );
		custom.m_unStyle = custom.m_bAustralium ? 0 : (style_index_t)V_atoi( command + 6 );
		ApplyCustomization( custom );
	}
	else if ( !V_strncmp( command, "variant_", 8 ) )
	{
		// "variant_<definition>_<style>" picks a reskin
		const char *pszStyle = V_strstr( command + 8, "_" );
		custom.m_unVariantDef = (item_definition_index_t)V_atoi( command + 8 );
		custom.m_unStyle = pszStyle ? (style_index_t)V_atoi( pszStyle + 1 ) : 0;
		custom.m_bAustralium = false;
		ApplyCustomization( custom );
	}
	else if ( FStrEq( command, "paint_menu" ) )
	{
		OpenPaintMenu();
	}
	else if ( FStrEq( command, "warpaint_menu" ) )
	{
		OpenWarPaintMenu();
	}
	else if ( FStrEq( command, "wear_menu" ) )
	{
		OpenWearMenu();
	}
	else if ( FStrEq( command, "paint_none" ) )
	{
		custom.m_unPaintDef = INVALID_ITEM_DEF_INDEX;
		ApplyCustomization( custom );
	}
	else if ( !V_strncmp( command, "paint_", 6 ) )
	{
		custom.m_unPaintDef = (item_definition_index_t)V_atoi( command + 6 );
		ApplyCustomization( custom );
	}
	else if ( FStrEq( command, "warpaint_none" ) )
	{
		custom.m_unPaintKit = 0;
		ClearPrePaintedVariant( custom );
		ApplyCustomization( custom );
	}
	else if ( !V_strncmp( command, "warpaint_variant_", 17 ) )
	{
		// A war paint that comes with its own definition, picked like a reskin
		if ( !HasWarPaint( custom ) )
		{
			custom.m_flWear = TF_LOADOUT_DEFAULT_WEAR;
			custom.m_unSeed = ( (uint64)RandomInt( 0, INT_MAX ) << 32 ) | (uint32)RandomInt( 0, INT_MAX );
		}
		custom.m_unVariantDef = (item_definition_index_t)V_atoi( command + 17 );
		custom.m_unStyle = 0;
		custom.m_unPaintKit = 0;
		custom.m_bAustralium = false;
		ApplyCustomization( custom );
	}
	else if ( !V_strncmp( command, "warpaint_", 9 ) )
	{
		if ( !HasWarPaint( custom ) )
		{
			custom.m_flWear = TF_LOADOUT_DEFAULT_WEAR;
			custom.m_unSeed = ( (uint64)RandomInt( 0, INT_MAX ) << 32 ) | (uint32)RandomInt( 0, INT_MAX );
		}
		custom.m_unPaintKit = (uint32)V_atoi( command + 9 );
		ClearPrePaintedVariant( custom );
		ApplyCustomization( custom );
	}
	else if ( !V_strncmp( command, "wear_", 5 ) )
	{
		const int iWear = V_atoi( command + 5 );
		if ( iWear >= 0 && iWear < ARRAYSIZE( s_flWearLevels ) )
		{
			custom.m_flWear = s_flWearLevels[iWear];
			ApplyCustomization( custom );
		}
	}
	else if ( FStrEq( command, "random_pattern" ) )
	{
		custom.m_unSeed = ( (uint64)RandomInt( 0, INT_MAX ) << 32 ) | (uint32)RandomInt( 0, INT_MAX );
		ApplyCustomization( custom );
	}
	else if ( FStrEq( command, "toggle_festive" ) )
	{
		custom.m_bFestive = m_pFestiveCheckButton->IsSelected();
		if ( custom.m_bFestive != GetCustomization().m_bFestive )
		{
			ApplyCustomization( custom );
		}
	}
	else if ( FStrEq( command, "reset_customization" ) )
	{
		ApplyCustomization( SLoadoutCustomization() );
	}
	else
	{
		BaseClass::OnCommand( command );
	}
}

//-----------------------------------------------------------------------------
void CLoadoutItemOptionsPanel::SetItemSlot( loadout_positions_t eItemSlot, int iClassIndex )
{
	m_eItemSlot = eItemSlot;
	m_iCurrentClassIndex = iClassIndex;

	if ( m_hOptionsMenu )
	{
		m_hOptionsMenu->MarkForDeletion();
		m_hOptionsMenu = nullptr;
	}

	UpdateItemOptionsUI();
}

//-----------------------------------------------------------------------------
void CLoadoutItemOptionsPanel::UpdateItemOptionsUI()
{
	if ( m_eItemSlot == LOADOUT_POSITION_INVALID )
		return;

	m_pListPanel->RemoveAll();

	vgui::Panel *pControls[] = { m_pSetStyleButton, m_pPaintButton, m_pWarPaintButton, m_pWearButton, m_pRandomPatternButton,
								 m_pFestiveCheckButton, m_pResetButton };
	for ( vgui::Panel *pControl : pControls )
	{
		pControl->SetVisible( false );
	}

	const CTFItemDefinition *pDef = GetPickedItemDef();
	if ( pDef )
	{
		const SLoadoutCustomization custom = GetCustomization();

		auto AddControl = [this]( vgui::Panel *pControl )
		{
			pControl->SetVisible( true );
			m_pListPanel->AddItem( nullptr, pControl );
		};

		// Paint, war paint and festive apply to the picked reskin, if any
		const CTFItemDefinition *pTarget = TF_GetCustomizationTarget( pDef, custom );

		if ( TF_HasItemStyleChoices( pDef, m_iCurrentClassIndex ) )
		{
			AddControl( m_pSetStyleButton );
		}

		if ( TF_CanPaintItem( pTarget ) )
		{
			AddControl( m_pPaintButton );
		}

		// War paint stays listed, but disabled, for styles that can't be war painted
		const bool bCanWarPaint = TF_CanWarPaintItem( pTarget ) && !custom.m_bAustralium;
		SLoadoutCustomization unreskinnedCustom = custom;
		unreskinnedCustom.m_unVariantDef = INVALID_ITEM_DEF_INDEX;
		const bool bHasWarPaintChoices = TF_HasWarPaintChoices( pDef, custom, m_iCurrentClassIndex ) && !custom.m_bAustralium;
		if ( bHasWarPaintChoices || TF_HasWarPaintChoices( pDef, unreskinnedCustom, m_iCurrentClassIndex ) )
		{
			m_pWarPaintButton->SetEnabled( bHasWarPaintChoices );
			AddControl( m_pWarPaintButton );
		}

		if ( ( bCanWarPaint && custom.m_unPaintKit != 0 ) || TF_IsPrePaintedItem( pTarget ) )
		{
			AddControl( m_pWearButton );
			AddControl( m_pRandomPatternButton );
		}

		if ( TF_CanFestivizeItem( pTarget ) )
		{
			m_pFestiveCheckButton->SetSelected( custom.m_bFestive );
			AddControl( m_pFestiveCheckButton );
		}

		if ( !custom.IsDefault() )
		{
			AddControl( m_pResetButton );
		}
	}

	// Bail if no controls added
	if ( m_pListPanel->GetItemCount() == 0 )
	{
		SetVisible( false );
		return;
	}

	// Resize the background and list panel to contain all the controls
	int nVertPixels = m_pListPanel->ComputeVPixelsNeeded();
	int nMinTall = YRES( 200 );
	int nNewTall = Min( nMinTall, nVertPixels );
	m_pListPanel->SetTall( nNewTall );
	SetTall( nNewTall );
	InvalidateLayout( true, false );
}

CClassLoadoutPanel *g_pClassLoadoutPanel = nullptr;
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CClassLoadoutPanel::CClassLoadoutPanel( vgui::Panel *parent ) 
	: CBaseLoadoutPanel( parent, "class_loadout_panel" )
	, m_pItemOptionPanelKVs( nullptr )
{
	m_iCurrentClassIndex = TF_CLASS_UNDEFINED;
	m_iCurrentTeamIndex = TF_TEAM_RED;
	m_iCurrentSlotIndex = -1;
	m_pPlayerModelPanel = nullptr;
	m_pSelectionPanel = nullptr;
	m_pTauntHintLabel = nullptr;
	m_pTauntLabel = nullptr;
	m_pTauntCaratLabel = nullptr;
	m_pPassiveAttribsLabel = nullptr;
	m_pLoadoutPresetPanel = nullptr;
	m_pPresetsExplanationPopup = nullptr;
	m_pTauntsExplanationPopup = nullptr;
	m_pBuildablesButton = nullptr;
	
	m_pCharacterLoadoutButton = nullptr;
	m_pTauntLoadoutButton = nullptr;

	m_bInTauntLoadoutMode = false;

	g_pClassLoadoutPanel = this;

	m_pItemOptionPanel = new CLoadoutItemOptionsPanel( this, "ItemOptionsPanel" );
}

CClassLoadoutPanel::~CClassLoadoutPanel()
{
	if ( m_pItemOptionPanelKVs )
	{
		m_pItemOptionPanelKVs->deleteThis();
		m_pItemOptionPanelKVs = nullptr;
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CClassLoadoutPanel::ApplySchemeSettings( vgui::IScheme *pScheme )
{
	LoadControlSettings( "Resource/UI/ClassLoadoutPanel.res" );

	BaseClass::ApplySchemeSettings( pScheme );

	m_pPlayerModelPanel = dynamic_cast<CTFPlayerModelPanel*>( FindChildByName("classmodelpanel") );
	m_pTauntHintLabel = dynamic_cast<vgui::Label*>( FindChildByName("TauntHintLabel") );
	m_pTauntLabel = dynamic_cast<CExLabel*>( FindChildByName("TauntLabel") );
	m_pTauntCaratLabel = dynamic_cast<CExLabel*>( FindChildByName("TauntCaratLabel") );
	m_pBuildablesButton = dynamic_cast<CExButton*>( FindChildByName("BuildablesButton") );
	m_pCharacterLoadoutButton = dynamic_cast<CExImageButton*>( FindChildByName("CharacterLoadoutButton") );
	m_pTauntLoadoutButton = dynamic_cast<CExImageButton*>( FindChildByName("TauntLoadoutButton") );
	m_pPassiveAttribsLabel = dynamic_cast<CExLabel*>( FindChildByName("PassiveAttribsLabel") );
	m_pLoadoutPresetPanel = dynamic_cast<CLoadoutPresetPanel*>( FindChildByName( "loadout_preset_panel" ) );
	if (m_pLoadoutPresetPanel)
	{
		m_pLoadoutPresetPanel->SetClassLoadoutPanel(this);
	}
	m_pPresetsExplanationPopup = dynamic_cast<CExplanationPopup*>( FindChildByName( "PresetsExplanation" ) );
	m_pTauntsExplanationPopup = dynamic_cast<CExplanationPopup*>( FindChildByName( "TauntsExplanation" ) );
	m_pTopLinePanel = FindChildByName( "TopLine" );
	if ( m_pPassiveAttribsLabel )
	{
		m_pPassiveAttribsLabel->SetMouseInputEnabled( false );
	}

	m_pMouseOverTooltip->SetPositioningStrategy( IPTTP_BOTTOM_SIDE );

	m_aDefaultColors[LOADED][FG][DEFAULT] = vgui::scheme()->GetIScheme( GetScheme() )->GetColor( "Econ.Button.PresetDefaultColorFg", Color( 255, 255, 255, 255 ) );
	m_aDefaultColors[LOADED][FG][ARMED] = vgui::scheme()->GetIScheme( GetScheme() )->GetColor( "Econ.Button.PresetArmedColorFg", Color( 255, 255, 255, 255 ) );
	m_aDefaultColors[LOADED][FG][DEPRESSED] = vgui::scheme()->GetIScheme( GetScheme() )->GetColor( "Econ.Button.PresetDepressedColorFg", Color( 255, 255, 255, 255 ) );

	m_aDefaultColors[LOADED][BG][DEFAULT] = vgui::scheme()->GetIScheme( GetScheme() )->GetColor( "Econ.Button.PresetDefaultColorBg", Color( 255, 255, 255, 255 ) );
	m_aDefaultColors[LOADED][BG][ARMED] = vgui::scheme()->GetIScheme( GetScheme() )->GetColor( "Econ.Button.PresetArmedColorBg", Color( 255, 255, 255, 255 ) );
	m_aDefaultColors[LOADED][BG][DEPRESSED] = vgui::scheme()->GetIScheme( GetScheme() )->GetColor( "Econ.Button.PresetDepressedColorBg", Color( 255, 255, 255, 255 ) );

	m_aDefaultColors[NOTLOADED][FG][DEFAULT] = vgui::scheme()->GetIScheme( GetScheme() )->GetColor( "Button.TextColor", Color( 255, 255, 255, 255 ) );
	m_aDefaultColors[NOTLOADED][FG][ARMED] = vgui::scheme()->GetIScheme( GetScheme() )->GetColor( "Button.ArmedTextColor", Color( 255, 255, 255, 255 ) );
	m_aDefaultColors[NOTLOADED][FG][DEPRESSED] = vgui::scheme()->GetIScheme( GetScheme() )->GetColor( "Button.DepressedTextColor", Color( 255, 255, 255, 255 ) );

	m_aDefaultColors[NOTLOADED][BG][DEFAULT] = vgui::scheme()->GetIScheme( GetScheme() )->GetColor( "Button.BgColor", Color( 255, 255, 255, 255 ) );
	m_aDefaultColors[NOTLOADED][BG][ARMED] = vgui::scheme()->GetIScheme( GetScheme() )->GetColor( "Button.ArmedBgColor", Color( 255, 255, 255, 255 ) );
	m_aDefaultColors[NOTLOADED][BG][DEPRESSED] = vgui::scheme()->GetIScheme( GetScheme() )->GetColor( "Button.DepressedBgColor", Color( 255, 255, 255, 255 ) );
}


void CClassLoadoutPanel::ApplySettings( KeyValues *inResourceData )
{
	BaseClass::ApplySettings( inResourceData );

	KeyValues *pItemKV = inResourceData->FindKey( "itemoptionpanels_kv" );
	if ( pItemKV )
	{
		if ( m_pItemOptionPanelKVs )
		{
			m_pItemOptionPanelKVs->deleteThis();
		}
		m_pItemOptionPanelKVs = new KeyValues("itemoptionpanels_kv");
		pItemKV->CopySubkeys( m_pItemOptionPanelKVs );
	}

}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CClassLoadoutPanel::PerformLayout( void ) 
{
	BaseClass::PerformLayout();

	// This is disabled by default in res file. IF we turn it on again, uncomment this.
	/*if ( m_pPassiveAttribsLabel )
	{
		m_pPassiveAttribsLabel->SetVisible( !m_bInTauntLoadoutMode );
	}*/

	if ( m_pTauntHintLabel )
	{
		m_pTauntHintLabel->SetVisible( m_bInTauntLoadoutMode );
		
		const char *key = engine->Key_LookupBinding( "taunt" );
		if ( !key )
		{
			key = "< not bound >";
		}
		SetDialogVariable( "taunt", key );
	}

	if ( m_pTauntLabel )
	{
		m_pTauntLabel->SetVisible( m_bInTauntLoadoutMode );
	}
	if ( m_pTauntCaratLabel )
	{
		m_pTauntCaratLabel->SetVisible( m_bInTauntLoadoutMode );
	}
	if ( m_pCharacterLoadoutButton )
	{
		UpdatePageButtonColor( m_pCharacterLoadoutButton, !m_bInTauntLoadoutMode );
	}
	if ( m_pTauntLoadoutButton )
	{
		UpdatePageButtonColor( m_pTauntLoadoutButton, m_bInTauntLoadoutMode );
	}

	FOR_EACH_VEC( m_vecItemOptionButtons, i )
	{
		m_vecItemOptionButtons[i]->SetVisible( false );
	}
	
	for ( int i = 0; i < m_pItemModelPanels.Count(); i++ )
	{
		// Viewing a class loadout. Layout the buttons & the class image.
		if ( i >= NUM_ITEM_PANELS_IN_LOADOUT )
		{
			m_pItemModelPanels[i]->SetVisible( false );
			continue;
		}

		int iButtonPos = 0;
		if ( m_iCurrentClassIndex != TF_CLASS_UNDEFINED )
		{
			iButtonPos = g_VisibleLoadoutSlotsPerClass[m_iCurrentClassIndex]->m_iPos[i];
		}

		bool bIsVisible = false;
		if ( iButtonPos > 0 )
		{
			bIsVisible = m_bInTauntLoadoutMode ? IsTauntPanelPosition( iButtonPos ) : !IsTauntPanelPosition( iButtonPos );
		}
		m_pItemModelPanels[i]->SetVisible( bIsVisible );

		if ( bIsVisible )
		{
			if ( m_bInTauntLoadoutMode )
			{
				iButtonPos -= g_VisibleLoadoutSlotsPerClass[m_iCurrentClassIndex]->m_iPos[LOADOUT_POSITION_TAUNT];
			}
			else
			{
				iButtonPos--;
			}
			

			m_pItemModelPanels[i]->SetNoItemText( ItemSystem()->GetItemSchema()->GetLoadoutStringsForDisplay()[i] );

			int iCenter = GetWide() * 0.5;
			int iColumnHeight = 4;
			int iColumn = iButtonPos / iColumnHeight;
			int iYButtonPos = iButtonPos % iColumnHeight;
			
			int iOffset = iColumn == 0 ? m_iItemXPosOffcenterA : m_iItemXPosOffcenterB + ((iColumn - 1) * 200);
			int	iXPos = iCenter + iOffset;
			int	iYPos = m_iItemYPos + (m_iItemYDelta * iYButtonPos);
			m_pItemModelPanels[i]->SetPos( iXPos, iYPos );

			// Update position and visibility of the item option buttons
			if ( i < m_vecItemOptionButtons.Count() )
			{
				// Place the button just inside the item model panel
				CExButton* pItemOptionsPanel = m_vecItemOptionButtons[iButtonPos];
				int iButtonWide = m_pItemModelPanels[i]->GetWide();
				int iMyWide = pItemOptionsPanel->GetWide();
				int iOptionsXPos = iColumn == 0 
								 ? iXPos + iButtonWide - iMyWide
								 : iXPos;
				pItemOptionsPanel->SetPos( iOptionsXPos, iYPos );

				CEconItemView *pItemData = TFInventoryManager()->GetItemInLoadoutForClass( m_iCurrentClassIndex, i );
				// Enable or disable the item options button for this item model panel
				pItemOptionsPanel->SetVisible( !m_bInTauntLoadoutMode && AnyOptionsAvailableForItem( pItemData, m_iCurrentClassIndex ) );
				pItemOptionsPanel->SetCommand( CFmtStr( "options%d", i ) );
			}
		}

		m_pItemModelPanels[ i ]->SetSelected( false );
	}

	if ( m_pLoadoutPresetPanel )
	{
		m_pLoadoutPresetPanel->SetPos( ( ScreenWidth() - m_pLoadoutPresetPanel->GetWide() ) / 2, m_iItemYPos );
	}

	LinkModelPanelControllerNavigation( true );
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CClassLoadoutPanel::OnKeyCodePressed( vgui::KeyCode code )
{
	// See if the preset control uses this key
	if( m_pLoadoutPresetPanel->HandlePresetKeyPressed( code ) )
	{
		return;
	}

	ButtonCode_t nButtonCode = GetBaseButtonCode( code );

	if (nButtonCode == KEY_XBUTTON_LEFT || 
		nButtonCode == KEY_XSTICK1_LEFT ||
		nButtonCode == KEY_XSTICK2_LEFT ||
		nButtonCode == STEAMCONTROLLER_DPAD_LEFT ||
		code == KEY_LEFT ||
		nButtonCode == KEY_XBUTTON_RIGHT || 
		nButtonCode == KEY_XSTICK1_RIGHT ||
		nButtonCode == KEY_XSTICK2_RIGHT ||
		nButtonCode == STEAMCONTROLLER_DPAD_RIGHT ||
		code == KEY_RIGHT ||
		nButtonCode == KEY_XBUTTON_UP || 
		nButtonCode == KEY_XSTICK1_UP ||
		nButtonCode == KEY_XSTICK2_UP ||
		nButtonCode == STEAMCONTROLLER_DPAD_UP ||
		code == KEY_UP ||
		nButtonCode == KEY_XBUTTON_DOWN || 
		nButtonCode == KEY_XSTICK1_DOWN ||
		nButtonCode == KEY_XSTICK2_DOWN ||
		nButtonCode == STEAMCONTROLLER_DPAD_DOWN ||
		code == KEY_DOWN )
	{
		// just eat all navigation keys so we don't 
		// end up with undesirable navigation behavior bubbling from 
		// one item model panel to another
	}
	else if( nButtonCode == KEY_XBUTTON_A || code == KEY_ENTER || nButtonCode == STEAMCONTROLLER_A )
	{
		// show the current loadout slot
		int nSelected = GetFirstSelectedItemIndex( true );
		if( nSelected != -1 )
		{
			OnCommand( VarArgs("change%d", nSelected ) );
		}
	}
	else
	{
		BaseClass::OnKeyCodePressed( code );
	}
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CClassLoadoutPanel::OnNavigateTo( const char* panelName )
{
	CItemModelPanel *pChild = dynamic_cast<CItemModelPanel *>( FindChildByName( panelName ) );
	if( !pChild )
		return;

	pChild->SetSelected( true );
	SetBorderForItem( pChild, false );
	pChild->RequestFocus();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CClassLoadoutPanel::OnNavigateFrom( const char* panelName )
{
	CItemModelPanel *pChild = dynamic_cast<CItemModelPanel *>( FindChildByName( panelName ) );
	if( !pChild )
		return;

	pChild->SetSelected( false );
	SetBorderForItem( pChild, false );
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CClassLoadoutPanel::OnShowPanel( bool bVisible, bool bReturningFromArmory )
{
	if ( bVisible )
	{
		// always start in character loadout page
		SetLoadoutPage( CHARACTER_LOADOUT_PAGE );

		if ( m_pSelectionPanel )
		{
			m_pSelectionPanel->SetVisible( false );
			m_pSelectionPanel->MarkForDeletion();
			m_pSelectionPanel = nullptr;
		}

		m_iCurrentSlotIndex = TF_WPN_TYPE_PRIMARY;
		if( m_pItemModelPanels.Count() && m_pItemModelPanels[0] )
		{
			m_pItemModelPanels[0]->SetSelected( true );
			SetBorderForItem( m_pItemModelPanels[0], false );
		}

		m_bLoadoutHasChanged = false;

		if ( tf_show_preset_explanation_in_class_loadout.GetBool() && m_pPresetsExplanationPopup )
		{
			m_pPresetsExplanationPopup->Popup();
			tf_show_preset_explanation_in_class_loadout.SetValue( 0 );
		}
		else if ( tf_show_taunt_explanation_in_class_loadout.GetBool() && m_pTauntsExplanationPopup )
		{
			m_pTauntsExplanationPopup->Popup();
			tf_show_taunt_explanation_in_class_loadout.SetValue( 0 );
		}

		ClearItemOptionsMenu();
	}
	else
	{
		if ( m_pPlayerModelPanel )
		{
			m_pPlayerModelPanel->ClearCarriedItems();
		}
	}
}
//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CClassLoadoutPanel::PostShowPanel( bool bVisible )
{
	if ( bVisible )
	{
		if ( m_pPlayerModelPanel )
		{
			m_pPlayerModelPanel->SetVisible( true );
		}

		if ( m_pBuildablesButton )
		{
			m_pBuildablesButton->SetVisible( m_iCurrentClassIndex == TF_CLASS_ENGINEER );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CClassLoadoutPanel::SetClass( int iClass )
{
	m_iCurrentClassIndex = iClass;

	if ( m_pLoadoutPresetPanel )
	{
		m_pLoadoutPresetPanel->SetClass( m_iCurrentClassIndex );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CClassLoadoutPanel::SetTeam( int iTeam )
{
	Assert( IsValidTFTeam( iTeam ) );
	m_iCurrentTeamIndex = iTeam;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
int CClassLoadoutPanel::GetNumRelevantSlots() const
{
	return m_pItemModelPanels.Count();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CEconItemView *CClassLoadoutPanel::GetItemInSlot( int iSlot )
{
	if( iSlot >= 0 && iSlot < m_pItemModelPanels.Count() )
	{
		return m_pItemModelPanels[iSlot]->GetItem();
	}

	return nullptr;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CClassLoadoutPanel::FireGameEvent( IGameEvent *event )
{
	// If we're not visible, ignore all events
	if ( !IsVisible() )
		return;

	BaseClass::FireGameEvent( event );

	// We need to update ourselves after the base has done it, so our item models have been updated
	const char *type = event->GetName();
	if ( Q_strcmp( "inventory_updated", type ) == 0 )
	{
		if ( m_pPlayerModelPanel )
		{
			m_pPlayerModelPanel->HoldItemInSlot( m_iCurrentSlotIndex );
		}
	}
}

void CClassLoadoutPanel::AddNewItemPanel( int iPanelIndex )
{
	BaseClass::AddNewItemPanel( iPanelIndex );

	m_vecItemOptionButtons[ m_vecItemOptionButtons.AddToTail() ] = new CExButton( this,
																				  CFmtStr( "item_options_button%d", iPanelIndex ),
																				  "+",
																				  this,
																				  CFmtStr( "options%d", iPanelIndex ) );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CClassLoadoutPanel::UpdateModelPanels( void )
{
	// We're showing the loadout for a specific class.
	TFPlayerClassData_t *pData = GetPlayerClassData( m_iCurrentClassIndex );
	if ( m_pPlayerModelPanel )
	{
		m_pPlayerModelPanel->ClearCarriedItems();
		m_pPlayerModelPanel->SetToPlayerClass( m_iCurrentClassIndex );
		m_pPlayerModelPanel->SetTeam( m_iCurrentTeamIndex );
	}

	// For now, fill them out with the local player's currently wielded items
	for ( int i = 0; i < m_pItemModelPanels.Count(); i++ )
	{
		CEconItemView *pItemData = TFInventoryManager()->GetItemInLoadoutForClass( m_iCurrentClassIndex, i );
		m_pItemModelPanels[i]->SetItem( pItemData );
		m_pItemModelPanels[i]->SetShowQuantity( true );
		m_pItemModelPanels[i]->SetSelected( false );
		SetBorderForItem( m_pItemModelPanels[i], false );

		if ( m_pPlayerModelPanel && pItemData && pItemData->IsValid() )
		{
			m_pPlayerModelPanel->AddCarriedItem( pItemData );
		}
	}

	if ( m_pPlayerModelPanel )
	{
		m_pPlayerModelPanel->HoldItemInSlot( m_iCurrentSlotIndex );
	}

	SetDialogVariable( "loadoutclass", g_pVGuiLocalize->Find( pData->m_szLocalizableName ) );

	UpdatePassiveAttributes();

	// Now layout again to position our item buttons 
	InvalidateLayout();

	if ( m_pItemOptionPanel->IsVisible() )
	{
		m_pItemOptionPanel->UpdateItemOptionsUI();
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CClassLoadoutPanel::OnItemPanelMouseReleased( vgui::Panel *panel )
{
	CItemModelPanel *pItemPanel = dynamic_cast < CItemModelPanel * > ( panel );

	if ( pItemPanel && IsVisible() )
	{
		for ( int i = 0; i < m_pItemModelPanels.Count(); i++ )
		{
			if ( m_pItemModelPanels[i] == pItemPanel  )
			{
				OnCommand( VarArgs("change%d", i) );
				return;
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CClassLoadoutPanel::OnSelectionReturned( KeyValues *data )
{
	if ( data )
	{
		uint64 ulIndex = data->GetUint64( "itemindex", INVALID_ITEM_ID );

		// ulIndex implies do nothing (escape key)
		if ( ulIndex != 0 )
		{
			TFInventoryManager()->EquipItemInLoadout( m_iCurrentClassIndex, m_iCurrentSlotIndex, ulIndex );

			m_bLoadoutHasChanged = true;

			UpdateModelPanels();

			// Send the preset panel a msg so it can save the change
			KeyValues *pLoadoutChangedMsg = new KeyValues( "LoadoutChanged" );
			pLoadoutChangedMsg->SetInt( "slot", m_iCurrentSlotIndex );
			pLoadoutChangedMsg->SetUint64( "itemid", ulIndex );
			PostMessage( m_pLoadoutPresetPanel, pLoadoutChangedMsg );
		}
	}

	PostMessage( GetParent(), new KeyValues("SelectionEnded") );

	// It'll have deleted itself, so we don't need to clean it up
	m_pSelectionPanel = nullptr;
	OnCancelSelection();

	// find the selected item and give it the focus
	CItemModelPanel *pSelection = GetFirstSelectedItemModelPanel( true );
	if( !pSelection )
	{
		m_pItemModelPanels[0]->SetSelected( true );
		pSelection = m_pItemModelPanels[0];
	}

	pSelection->RequestFocus();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CClassLoadoutPanel::OnCancelSelection( void )
{
	if ( m_pSelectionPanel )
	{
		m_pSelectionPanel->SetVisible( false );
		m_pSelectionPanel->MarkForDeletion();
		m_pSelectionPanel = nullptr;
	}

	if ( m_pPlayerModelPanel )
	{
		m_pPlayerModelPanel->SetVisible( true );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CClassLoadoutPanel::RespawnPlayer()
{
	// The server respawns us when it receives our new loadout, if tf_respawn_on_loadoutchanges is set
}

//-----------------------------------------------------------------------------
// Purpose: Apply KVs to the item option buttons
//-----------------------------------------------------------------------------
void CClassLoadoutPanel::ApplyKVsToItemPanels( void )
{
	BaseClass::ApplyKVsToItemPanels();

	if ( m_pItemOptionPanelKVs )
	{
		for ( int i = 0; i < m_vecItemOptionButtons.Count(); i++ )
		{
			m_vecItemOptionButtons[i]->ApplySettings( m_pItemOptionPanelKVs );
			m_vecItemOptionButtons[i]->InvalidateLayout();
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CClassLoadoutPanel::OnClosing( void )
{
	if ( m_pPlayerModelPanel )
	{
		m_pPlayerModelPanel->ClearCarriedItems();
	}

	if ( m_bLoadoutHasChanged )
	{
		RespawnPlayer();

		m_bLoadoutHasChanged = false;
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CClassLoadoutPanel::SetBorderForItem( CItemModelPanel *pItemPanel, bool bMouseOver )
{
	if ( !pItemPanel )
		return;

	const char *pszBorder = nullptr;

	if ( pItemPanel->IsGreyedOut() )
	{
		pszBorder = "EconItemBorder";
	}
	else
	{
		if ( bMouseOver || pItemPanel->IsSelected() )
		{
			pszBorder = "LoadoutItemMouseOverBorder";
		}
		else
		{
			pszBorder = "EconItemBorder";
		}
	}

	vgui::IScheme *pScheme = vgui::scheme()->GetIScheme( GetScheme() );
	pItemPanel->SetBorder( pScheme->GetBorder( pszBorder ) );
}

//-----------------------------------------------------------------------------
// Purpose: Clear the item options menu and reset the button that summoned it
//-----------------------------------------------------------------------------
void CClassLoadoutPanel::ClearItemOptionsMenu( void )
{
	SetOptionsButtonText( m_pItemOptionPanel->GetItemSlot(), "+" );
	m_pItemOptionPanel->SetItemSlot( LOADOUT_POSITION_INVALID, m_iCurrentClassIndex );
	m_pItemOptionPanel->SetVisible( false );
}

//-----------------------------------------------------------------------------
// Purpose: Safely set the text for a button
//-----------------------------------------------------------------------------
void CClassLoadoutPanel::SetOptionsButtonText( int nIndex, const char* pszText )
{
	if ( nIndex >= 0 && nIndex < m_vecItemOptionButtons.Count() )
	{
		m_vecItemOptionButtons[ m_pItemOptionPanel->GetItemSlot() ]->SetText( pszText );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Return if the passed in item has any options
//-----------------------------------------------------------------------------
bool CClassLoadoutPanel::AnyOptionsAvailableForItem( const CEconItemView *pItem, int iClass )
{
	if ( !pItem || !pItem->IsValid() )
		return false;

	const CTFItemDefinition *pDef = GetItemSchema()->GetTFItemDefinition( TF_GetPickedDefIndex( pItem ) );
	if ( !pDef )
		return false;

	// Stock items in non-weapon slots (spellbooks, canteens) aren't picked, so can't be customized
	if ( !TF_IsSchemaItemSelectable( pDef ) )
		return false;

	const SLoadoutCustomization &custom = TFInventoryManager()->GetLocalTFInventory()->GetItemCustomization( pDef->GetDefinitionIndex() );
	const CTFItemDefinition *pTarget = TF_GetCustomizationTarget( pDef, custom );
	return TF_HasItemStyleChoices( pDef, iClass )
		|| TF_CanPaintItem( pTarget )
		|| TF_HasWarPaintChoices( pDef, SLoadoutCustomization(), iClass )
		|| TF_CanFestivizeItem( pTarget )
		|| !custom.IsDefault();
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CClassLoadoutPanel::SetLoadoutPage( classloadoutpage_t loadoutPage )
{
	ClearItemOptionsMenu();
	switch ( loadoutPage )
	{
		case CHARACTER_LOADOUT_PAGE:
		{
			m_bInTauntLoadoutMode = false;
		}
		break;
		case TAUNT_LOADOUT_PAGE:
		{
			m_bInTauntLoadoutMode = true;
		}
		break;
		default:
		{
			// Unhandled loadout page
			Assert( 0 );
		}
	}
	InvalidateLayout();
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CClassLoadoutPanel::OnCommand( const char *command )
{
	if ( FStrEq( command, "characterloadout" ) )
	{
		SetLoadoutPage( CHARACTER_LOADOUT_PAGE );
		return;
	}
	else if ( FStrEq( command, "tauntloadout" ) )
	{
		SetLoadoutPage( TAUNT_LOADOUT_PAGE );
		return;
	}
	else if ( !V_strnicmp( command, "change", 6 ) )
	{
		const char *pszNum = command+6;
		if ( pszNum && pszNum[0] )
		{
			int iSlot = atoi(pszNum);
			if ( iSlot >= 0 && iSlot < CLASS_LOADOUT_POSITION_COUNT && m_iCurrentClassIndex != TF_CLASS_UNDEFINED )
			{
				if ( m_iCurrentSlotIndex != iSlot )
				{
					m_iCurrentSlotIndex = iSlot;
				}

				// Create the selection screen. It removes itself on close.
				m_pSelectionPanel = new CEquipSlotItemSelectionPanel( this, m_iCurrentClassIndex, iSlot );
				m_pSelectionPanel->ShowPanel( 0, true );

				if ( m_pPlayerModelPanel )
				{
					m_pPlayerModelPanel->SetVisible( false );
				}

				ClearItemOptionsMenu();

				PostMessage( GetParent(), new KeyValues("SelectionStarted") );
			}
		}

		return;
	}
	else if ( !V_strnicmp( command, "options", 7 ) )
	{
		const char *pszNum = command + 7;
		if( pszNum && pszNum[0] )
		{
			int iSlot = atoi( pszNum );
			//iSlot = g_VisibleLoadoutSlotsPerClass[m_iCurrentClassIndex]->m_iPos[iSlot - 1];
			if ( iSlot >= 0 && iSlot < m_vecItemOptionButtons.Count() && m_iCurrentClassIndex != TF_CLASS_UNDEFINED )
			{
				// Change the button we're coming from to be a "+"
				SetOptionsButtonText( m_pItemOptionPanel->GetItemSlot(), "+" );

				// Update the current slot index for callback from the setstyle button.
				// It will send us a message to change the item the player model is holding
				// and we need this to be updated for that.
				m_iCurrentSlotIndex = iSlot;
				

				// Did they just toggle?
				if ( m_pItemOptionPanel->GetItemSlot() == iSlot )
				{
					m_pItemOptionPanel->SetVisible( !m_pItemOptionPanel->IsVisible() );
				}
				else
				{
					// Set the options panel to have the data for this slot
					m_pItemOptionPanel->SetItemSlot( (loadout_positions_t)iSlot, m_iCurrentClassIndex );
					m_pItemOptionPanel->SetVisible( true );
					// Figure out if this is on the left or right
					int iColumnHeight = 4;
					int iColumn = iSlot / iColumnHeight;
					PinCorner_e myCornerToPin = iColumn == 0 ? PIN_TOPLEFT : PIN_TOPRIGHT;
					PinCorner_e siblingCornerPinTo = iColumn == 0 ? PIN_TOPRIGHT : PIN_TOPLEFT;
					// Pin to the appropriate side
					int iButtonPos = g_VisibleLoadoutSlotsPerClass[m_iCurrentClassIndex]->m_iPos[ iSlot ] - 1;
					m_pItemOptionPanel->PinToSibling( m_vecItemOptionButtons[ iButtonPos ]->GetName(), myCornerToPin, siblingCornerPinTo );
					m_pItemOptionPanel->UpdateItemOptionsUI();
				}

				// Change the button we're going to to be "-" if we're visible, "+" if we're not
				SetOptionsButtonText( m_pItemOptionPanel->GetItemSlot(), m_pItemOptionPanel->IsVisible() ? "-" : "+" );
			}
			return;
		}
	}
	BaseClass::OnCommand( command );
}

//-----------------------------------------------------------------------------
void CClassLoadoutPanel::OnMessage( const KeyValues* pParams, vgui::VPANEL hFromPanel )
{
	BaseClass::OnMessage( pParams, hFromPanel );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
struct passive_attrib_to_print_t
{
	const CEconItemAttributeDefinition *m_pAttrDef;
	attrib_value_t m_value;
};

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CAttributeIterator_AddPassiveAttribsToPassiveList : public CEconItemSpecificAttributeIterator
{
public:
	CAttributeIterator_AddPassiveAttribsToPassiveList( CUtlVector<passive_attrib_to_print_t> *pList, bool bForceAdd )
		: m_pList( pList )
		, m_bForceAdd( bForceAdd )
	{
		Assert( m_pList );
	}

	bool OnIterateAttributeValue( const CEconItemAttributeDefinition *pAttrDef, attrib_value_t value ) override
	{
		Assert( pAttrDef );

		if ( pAttrDef->IsHidden() )
			return true;

		if ( !m_bForceAdd )
		{
			const char *pDesc = pAttrDef->GetArmoryDescString();
			if ( !pDesc || !pDesc[0] )
				return true;

			// If we have the "on_wearer" key, we're a passive attribute
			if ( !Q_stristr(pDesc, "on_wearer") )
				return true;
		}

		// Now see if we're already in the list
		FOR_EACH_VEC( (*m_pList), i )
		{
			passive_attrib_to_print_t& passiveAttr = (*m_pList)[i];

			Assert( passiveAttr.m_pAttrDef );

			// We match if our class is the same -- this is a case-sensitive compare!
			if ( Q_strcmp( passiveAttr.m_pAttrDef->GetAttributeClass(), pAttrDef->GetAttributeClass() ) )
				continue;

			// We've found a matching attribute. Collate our values and stomp over the earlier value.
			passiveAttr.m_value = CollateAttributeValues( passiveAttr.m_pAttrDef, passiveAttr.m_value, pAttrDef, value );

			return true;
		}

		// We didn't find it. Add it to the list.
		passive_attrib_to_print_t newPassiveAttr = { pAttrDef, value };
		m_pList->AddToTail( newPassiveAttr );

		return true;
	}

	// Other types are ignored.

private:
	CUtlVector<passive_attrib_to_print_t> *m_pList;
	bool m_bForceAdd;
};

//-----------------------------------------------------------------------------
void CClassLoadoutPanel::UpdatePassiveAttributes( void )
{
	if ( !m_pPassiveAttribsLabel )
		return;

	// We build a list of attributes & associated values by looping through all equipped items.
	// This way we can identify & collate attributes based on the same definition index.
	CUtlVector<passive_attrib_to_print_t> vecAttribsToPrint;

	// Loop through all equipped items
	for ( int i = 0; i < m_pItemModelPanels.Count(); i++ )
	{
		CEconItemView *pItemData = TFInventoryManager()->GetItemInLoadoutForClass( m_iCurrentClassIndex, i );
		if ( pItemData && pItemData->IsValid() )
		{
			CAttributeIterator_AddPassiveAttribsToPassiveList attrItPassives( &vecAttribsToPrint, false );
			pItemData->IterateAttributes( &attrItPassives );
		}
	}

	// Then add any set bonuses
	if ( steamapicontext && steamapicontext->SteamUser() )
	{
		CSteamID localSteamID = steamapicontext->SteamUser()->GetSteamID();
		CUtlVector<const CEconItemSetDefinition *> pActiveSets;
		TFInventoryManager()->GetActiveSets( &pActiveSets, localSteamID, m_iCurrentClassIndex );

		FOR_EACH_VEC( pActiveSets, set )
		{
			CAttributeIterator_AddPassiveAttribsToPassiveList attrItSetPassives( &vecAttribsToPrint, true );
			pActiveSets[set]->IterateAttributes( &attrItSetPassives );
		}
	}

	// Now build the text
	wchar_t wszPassiveDesc[4096];
	wszPassiveDesc[0] = '\0';
	m_pPassiveAttribsLabel->GetTextImage()->ClearColorChangeStream();

	wchar_t *pHeader = g_pVGuiLocalize->Find( "#TF_PassiveAttribs" );
	if ( pHeader )
	{
		V_wcscpy_safe( wszPassiveDesc, pHeader );
		V_wcscat_safe( wszPassiveDesc, L"\n" );
	}

	if ( vecAttribsToPrint.Count() )
	{
		FOR_EACH_VEC( vecAttribsToPrint, i )
		{
			CEconAttributeDescription AttrDesc( GLocalizationProvider(), vecAttribsToPrint[i].m_pAttrDef, vecAttribsToPrint[i].m_value );
			AddAttribPassiveText( AttrDesc, wszPassiveDesc, ARRAYSIZE(wszPassiveDesc) );
		}
	}
	else
	{
		vgui::IScheme *pScheme = vgui::scheme()->GetIScheme( GetScheme() );
		Color col = pScheme->GetColor( GetColorNameForAttribColor( ATTRIB_COL_NEUTRAL ), Color(255,255,255,255) );
		m_pPassiveAttribsLabel->GetTextImage()->AddColorChange( col, Q_wcslen( wszPassiveDesc ) );

		wchar_t *pNone = g_pVGuiLocalize->Find( "#TF_PassiveAttribs_None" );
		if ( pNone )
		{
			V_wcscat_safe( wszPassiveDesc, pNone );
		}
	}

	m_pPassiveAttribsLabel->SetText( wszPassiveDesc );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CClassLoadoutPanel::AddAttribPassiveText( const CEconAttributeDescription& AttrDesc, INOUT_Z_CAP(iNumPassiveChars) wchar_t *out_wszPassiveDesc, int iNumPassiveChars )
{
	vgui::IScheme *pScheme = vgui::scheme()->GetIScheme( GetScheme() );
	Assert( pScheme );

	if ( !AttrDesc.GetDescription().IsEmpty() )
	{
		// Insert the color change at the current position
		Color col = pScheme->GetColor( GetColorNameForAttribColor( AttrDesc.GetDefaultColor() ), Color(255,255,255,255) );
		m_pPassiveAttribsLabel->GetTextImage()->AddColorChange( col, Q_wcslen( out_wszPassiveDesc ) );

		// Now append the text of the attribute
		V_wcsncat( out_wszPassiveDesc, AttrDesc.GetDescription().Get(), iNumPassiveChars );
		V_wcsncat( out_wszPassiveDesc, L"\n", iNumPassiveChars );
	}
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CClassLoadoutPanel::UpdatePageButtonColor( CExImageButton *pPageButton, bool bIsActive )
{
	if ( pPageButton )
	{
		int iLoaded = bIsActive ? LOADED : NOTLOADED;
		pPageButton->SetDefaultColor( m_aDefaultColors[iLoaded][FG][DEFAULT], m_aDefaultColors[iLoaded][BG][DEFAULT] );
		pPageButton->SetArmedColor( m_aDefaultColors[iLoaded][FG][ARMED], m_aDefaultColors[iLoaded][BG][ARMED] );
		pPageButton->SetDepressedColor( m_aDefaultColors[iLoaded][FG][DEPRESSED], m_aDefaultColors[iLoaded][BG][DEPRESSED] );
	}
}
