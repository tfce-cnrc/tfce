// Purpose: TF-styled controls bound to a console variable

#include "cbase.h"
#include "tf_cvar_controls.h"
#include "GameUI/cvarslider.h"
#include <vgui/IScheme.h>
#include <vgui_controls/Menu.h>
#include <vgui_controls/Label.h>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

DECLARE_BUILD_FACTORY( CTFCvarCheckButton );
DECLARE_BUILD_FACTORY( CTFCvarComboBox );
DECLARE_BUILD_FACTORY( CTFCvarTextEntry );

//-----------------------------------------------------------------------------
// Purpose: Tan text and check mark, as in the advanced options list
//-----------------------------------------------------------------------------
void TFOptions_StyleCheckButton( CheckButton *pBox, IScheme *pScheme )
{
	Color tanDark = pScheme->GetColor( "TanDark", Color( 117, 107, 94, 255 ) );
	Color tanLight = pScheme->GetColor( "TanLight", Color( 235, 226, 202, 255 ) );

	pBox->SetFont( pScheme->GetFont( "HudFontSmallestBold", true ) );
	pBox->SetFgColor( tanLight );
	pBox->SetDefaultColor( tanLight, pBox->GetBgColor() );
	pBox->SetArmedColor( tanLight, pBox->GetBgColor() );
	pBox->SetDepressedColor( tanLight, pBox->GetBgColor() );
	pBox->SetSelectedColor( tanLight, pBox->GetBgColor() );
	pBox->SetHighlightColor( tanLight );
	pBox->GetCheckImage()->SetColor( tanDark );
}

//=============================================================================
// CTFCvarCheckButton
//=============================================================================
CTFCvarCheckButton::CTFCvarCheckButton( Panel *pParent, const char *pszName, const char *pszText, const char *pszCvar, bool bInverted )
	: BaseClass( pParent, pszName, pszText ? pszText : "" )
{
	m_flValueOn = 1.0f;
	m_flValueOff = 0.0f;
	m_bStartValue = false;
	m_bResetting = false;
	SetCvar( pszCvar, bInverted );
}

void CTFCvarCheckButton::SetCvar( const char *pszCvar, bool bInverted )
{
	m_strCvar = pszCvar ? pszCvar : "";
	if ( bInverted )
	{
		m_flValueOn = 0.0f;
		m_flValueOff = 1.0f;
	}
}

void CTFCvarCheckButton::ApplySettings( KeyValues *pResourceData )
{
	BaseClass::ApplySettings( pResourceData );

	const char *pszCvar = pResourceData->GetString( "cvar_name", nullptr );
	if ( pszCvar )
	{
		SetCvar( pszCvar, pResourceData->GetBool( "inverted" ) );
	}

	if ( pResourceData->FindKey( "cvar_value_on" ) )
	{
		m_flValueOn = pResourceData->GetFloat( "cvar_value_on" );
	}
	if ( pResourceData->FindKey( "cvar_value_off" ) )
	{
		m_flValueOff = pResourceData->GetFloat( "cvar_value_off" );
	}
}

void CTFCvarCheckButton::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );
	TFOptions_StyleCheckButton( this, pScheme );
}

void CTFCvarCheckButton::Reset()
{
	if ( m_strCvar.IsEmpty() )
		return;

	ConVarRef var( m_strCvar.Get(), true );
	if ( !var.IsValid() )
		return;

	// Anything that isn't the "off" value counts as on
	m_bStartValue = var.GetFloat() != m_flValueOff;

	m_bResetting = true;
	SetSelected( m_bStartValue );
	m_bResetting = false;
}

void CTFCvarCheckButton::ApplyChanges()
{
	if ( m_strCvar.IsEmpty() )
		return;

	ConVarRef var( m_strCvar.Get(), true );
	if ( !var.IsValid() )
		return;

	var.SetValue( IsSelected() ? m_flValueOn : m_flValueOff );
	m_bStartValue = IsSelected();
}

void CTFCvarCheckButton::SetInitialState( bool bState )
{
	m_bStartValue = bState;

	m_bResetting = true;
	SetSelected( bState );
	m_bResetting = false;
}

bool CTFCvarCheckButton::HasBeenModified() const
{
	return const_cast< CTFCvarCheckButton * >( this )->IsSelected() != m_bStartValue;
}

void CTFCvarCheckButton::SetSelected( bool bState )
{
	BaseClass::SetSelected( bState );

	if ( !m_bResetting )
	{
		PostActionSignal( new KeyValues( "ControlModified" ) );
	}
}

//=============================================================================
// CTFCvarComboBox
//=============================================================================
CTFCvarComboBox::CTFCvarComboBox( Panel *pParent, const char *pszName, const char *pszCvar )
	: BaseClass( pParent, pszName, 8, false )
{
	m_strCvar = pszCvar ? pszCvar : "";
	m_nStartRow = -1;
}

void CTFCvarComboBox::ApplySettings( KeyValues *pResourceData )
{
	BaseClass::ApplySettings( pResourceData );

	const char *pszCvar = pResourceData->GetString( "cvar_name", nullptr );
	if ( pszCvar )
	{
		SetCvar( pszCvar );
	}

	KeyValues *pItems = pResourceData->FindKey( "items" );
	if ( pItems )
	{
		ClearValues();
		FOR_EACH_VALUE( pItems, pItem )
		{
			AddValue( pItem->GetName(), pItem->GetString() );
		}
	}
}

void CTFCvarComboBox::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );
	SetFont( pScheme->GetFont( "HudFontSmallestBold", true ) );
}

void CTFCvarComboBox::AddValue( const char *pszLabel, const char *pszValue )
{
	AddItem( pszLabel, nullptr );
	m_vecValues.AddToTail( CUtlString( pszValue ) );
}

void CTFCvarComboBox::ClearValues()
{
	RemoveAll();
	m_vecValues.Purge();
	m_nStartRow = -1;
}

const char *CTFCvarComboBox::GetSelectedValue()
{
	int nRow = GetActiveItem();
	return m_vecValues.IsValidIndex( nRow ) ? m_vecValues[nRow].Get() : nullptr;
}

void CTFCvarComboBox::SetInitialRow( int nRow )
{
	m_nStartRow = nRow;
	SilentActivateItemByRow( Max( nRow, 0 ) );
}

int CTFCvarComboBox::FindRowForValue( const char *pszValue ) const
{
	// Exact text match first, then numeric so "1" matches "1.000000"
	FOR_EACH_VEC( m_vecValues, i )
	{
		if ( !V_stricmp( m_vecValues[i].Get(), pszValue ) )
			return i;
	}

	float flValue = V_atof( pszValue );
	FOR_EACH_VEC( m_vecValues, i )
	{
		const char *pszRowValue = m_vecValues[i].Get();
		if ( pszRowValue[0] && ( V_isdigit( pszRowValue[0] ) || pszRowValue[0] == '-' || pszRowValue[0] == '.' ) && V_atof( pszRowValue ) == flValue )
			return i;
	}

	return -1;
}

void CTFCvarComboBox::Reset()
{
	if ( m_strCvar.IsEmpty() )
		return;

	ConVarRef var( m_strCvar.Get(), true );
	if ( !var.IsValid() )
		return;

	m_nStartRow = FindRowForValue( var.GetString() );

	// Silent: a normal activation reports the change later, as if the user
	// picked the row
	SilentActivateItemByRow( Max( m_nStartRow, 0 ) );
}

void CTFCvarComboBox::ApplyChanges()
{
	if ( m_strCvar.IsEmpty() )
		return;

	int nRow = GetActiveItem();
	if ( !m_vecValues.IsValidIndex( nRow ) )
		return;

	ConVarRef var( m_strCvar.Get(), true );
	if ( !var.IsValid() )
		return;

	var.SetValue( m_vecValues[nRow].Get() );
	m_nStartRow = nRow;
}

bool CTFCvarComboBox::HasBeenModified() const
{
	return const_cast< CTFCvarComboBox * >( this )->GetActiveItem() != m_nStartRow;
}

void CTFCvarComboBox::OnMenuItemSelected()
{
	BaseClass::OnMenuItemSelected();

	// Only user picks get here; Reset and SetInitialRow activate silently
	PostActionSignal( new KeyValues( "ControlModified" ) );
}

//=============================================================================
// CTFCvarTextEntry
//=============================================================================
CTFCvarTextEntry::CTFCvarTextEntry( Panel *pParent, const char *pszName, const char *pszCvar )
	: BaseClass( pParent, pszName )
{
	m_strCvar = pszCvar ? pszCvar : "";
	m_bResetting = false;
}

void CTFCvarTextEntry::ApplySettings( KeyValues *pResourceData )
{
	BaseClass::ApplySettings( pResourceData );

	const char *pszCvar = pResourceData->GetString( "cvar_name", nullptr );
	if ( pszCvar )
	{
		SetCvar( pszCvar );
	}
}

void CTFCvarTextEntry::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );
	SetFont( pScheme->GetFont( "HudFontSmallestBold", true ) );
}

void CTFCvarTextEntry::Reset()
{
	if ( m_strCvar.IsEmpty() )
		return;

	ConVarRef var( m_strCvar.Get(), true );
	if ( !var.IsValid() )
		return;

	m_strStartValue = var.GetString();

	m_bResetting = true;
	SetText( m_strStartValue.Get() );
	m_bResetting = false;
}

void CTFCvarTextEntry::ApplyChanges()
{
	if ( m_strCvar.IsEmpty() )
		return;

	ConVarRef var( m_strCvar.Get(), true );
	if ( !var.IsValid() )
		return;

	char szText[ 256 ];
	GetText( szText, sizeof( szText ) );
	var.SetValue( szText );
	m_strStartValue = szText;
}

bool CTFCvarTextEntry::HasBeenModified()
{
	char szText[ 256 ];
	GetText( szText, sizeof( szText ) );
	return V_strcmp( szText, m_strStartValue.Get() ) != 0;
}

void CTFCvarTextEntry::FireActionSignal()
{
	BaseClass::FireActionSignal();

	if ( !m_bResetting )
	{
		PostActionSignal( new KeyValues( "ControlModified" ) );
	}
}

//=============================================================================
// Bulk helpers
//=============================================================================
template < typename FUNC >
static void ForEachCvarControl( Panel *pRoot, FUNC func )
{
	for ( int i = 0; i < pRoot->GetChildCount(); i++ )
	{
		Panel *pChild = pRoot->GetChild( i );
		if ( !pChild )
			continue;

		func( pChild );
		ForEachCvarControl( pChild, func );
	}
}

void TFOptions_ResetCvarControls( Panel *pRoot )
{
	ForEachCvarControl( pRoot, []( Panel *pPanel )
	{
		if ( auto *pBox = dynamic_cast< CTFCvarCheckButton * >( pPanel ) )
			pBox->Reset();
		else if ( auto *pCombo = dynamic_cast< CTFCvarComboBox * >( pPanel ) )
			pCombo->Reset();
		else if ( auto *pEntry = dynamic_cast< CTFCvarTextEntry * >( pPanel ) )
			pEntry->Reset();
		else if ( auto *pSlider = dynamic_cast< CCvarSlider * >( pPanel ) )
			pSlider->Reset();
	} );
}

void TFOptions_ApplyCvarControls( Panel *pRoot )
{
	ForEachCvarControl( pRoot, []( Panel *pPanel )
	{
		if ( auto *pBox = dynamic_cast< CTFCvarCheckButton * >( pPanel ) )
			pBox->ApplyChanges();
		else if ( auto *pCombo = dynamic_cast< CTFCvarComboBox * >( pPanel ) )
			pCombo->ApplyChanges();
		else if ( auto *pEntry = dynamic_cast< CTFCvarTextEntry * >( pPanel ) )
			pEntry->ApplyChanges();
		else if ( auto *pSlider = dynamic_cast< CCvarSlider * >( pPanel ) )
			pSlider->ApplyChanges();
	} );
}

void TFOptions_HookCvarControls( Panel *pRoot, Panel *pTarget )
{
	ForEachCvarControl( pRoot, [pTarget]( Panel *pPanel )
	{
		if ( dynamic_cast< CTFCvarCheckButton * >( pPanel ) ||
			 dynamic_cast< CTFCvarComboBox * >( pPanel ) ||
			 dynamic_cast< CTFCvarTextEntry * >( pPanel ) ||
			 dynamic_cast< CCvarSlider * >( pPanel ) )
		{
			pPanel->AddActionSignalTarget( pTarget );
		}
	} );
}

//=============================================================================
// CTFOptionsTab
//=============================================================================
CTFOptionsTab::CTFOptionsTab( Panel *pParent, const char *pszName, const char *pszResFile )
	: BaseClass( pParent, pszName )
{
	m_strResFile = pszResFile;
	m_bDataLoaded = false;
	m_bRereading = false;
	SetProportional( true );
}

void CTFOptionsTab::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	if ( !m_strResFile.IsEmpty() )
	{
		LoadControlSettings( m_strResFile.Get() );
	}

	TFOptions_HookCvarControls( this, this );

	// Reloading the layout empties the dropdowns (hud_reloadscheme, or a
	// resolution change on Apply). Read the values back next frame, once
	// subclasses have refilled their controls.
	if ( m_bDataLoaded )
	{
		PostMessage( this, new KeyValues( "RereadData" ) );
	}
}

void CTFOptionsTab::OnRereadData()
{
	m_bRereading = true;
	OnResetData();
	m_bRereading = false;
}

void CTFOptionsTab::OnResetData()
{
	m_bDataLoaded = true;

	TFOptions_ResetCvarControls( this );
	UpdateSliderValueLabels();

	// Remember slider cvars as they were when the page opened. A reread
	// keeps them, so Cancel still puts back what the page opened with.
	if ( m_bRereading )
		return;

	m_vecSavedSliderCvars.Purge();
	ForEachCvarControl( this, [this]( Panel *pPanel )
	{
		auto *pSlider = dynamic_cast< CCvarSlider * >( pPanel );
		if ( !pSlider )
			return;

		auto *pSettings = new KeyValues( "settings" );
		pSlider->GetSettings( pSettings );
		const char *pszCvar = pSettings->GetString( "cvar_name" );

		ConVarRef var( pszCvar, true );
		if ( pszCvar[0] && var.IsValid() )
		{
			SSavedCvar &saved = m_vecSavedSliderCvars[ m_vecSavedSliderCvars.AddToTail() ];
			saved.m_strName = pszCvar;
			saved.m_strValue = var.GetString();
		}

		pSettings->deleteThis();
	} );
}

void CTFOptionsTab::OnPageCancel()
{
	FOR_EACH_VEC( m_vecSavedSliderCvars, i )
	{
		ConVarRef var( m_vecSavedSliderCvars[i].m_strName.Get(), true );
		if ( var.IsValid() )
		{
			var.SetValue( m_vecSavedSliderCvars[i].m_strValue.Get() );
		}
	}
}

void CTFOptionsTab::UpdateSliderValueLabels()
{
	for ( int i = 0; i < GetChildCount(); i++ )
	{
		auto *pSlider = dynamic_cast< CCvarSlider * >( GetChild( i ) );
		if ( !pSlider )
			continue;

		Label *pLabel = dynamic_cast< Label * >( FindChildByName( CFmtStr( "%sValue", pSlider->GetName() ) ) );
		if ( pLabel )
		{
			pLabel->SetText( CFmtStr( "%.2f", pSlider->GetSliderValue() ) );
		}
	}
}

void CTFOptionsTab::OnApplyChanges()
{
	TFOptions_ApplyCvarControls( this );

	// What was applied is the new baseline for Cancel
	FOR_EACH_VEC( m_vecSavedSliderCvars, i )
	{
		ConVarRef var( m_vecSavedSliderCvars[i].m_strName.Get(), true );
		if ( var.IsValid() )
		{
			m_vecSavedSliderCvars[i].m_strValue = var.GetString();
		}
	}
}

void CTFOptionsTab::NotifyModified()
{
	PostActionSignal( new KeyValues( "ApplyButtonEnable" ) );
}

void CTFOptionsTab::OnControlModified()
{
	NotifyModified();
}
