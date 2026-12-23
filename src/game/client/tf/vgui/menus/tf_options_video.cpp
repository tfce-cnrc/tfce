// Purpose: Video tab of the options page

#include "cbase.h"
#include "tf_options_video.h"
#include "IGameUIFuncs.h"
#include "modes.h"
#include "materialsystem/imaterialsystem.h"
#include "materialsystem/materialsystem_config.h"
#include "confirm_dialog.h"
#include <vgui/IVGui.h>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

// Seconds before a display mode change nobody confirmed is reverted
constexpr float KEEP_MODE_TIMEOUT	= 15.0f;

enum
{
	ASPECT_4_3,
	ASPECT_16_9,
	ASPECT_16_10,
	ASPECT_COUNT
};

enum
{
	DISPLAY_FULLSCREEN,
	DISPLAY_WINDOWED,
	DISPLAY_WINDOWED_NO_BORDER,
};

enum
{
	WATER_SIMPLE,
	WATER_REFLECT_WORLD,
	WATER_REFLECT_ALL,
};

static const int s_nAntialiasingSamples[] = { 1, 2, 4, 8 };

enum
{
	FILTER_BILINEAR,
	FILTER_TRILINEAR,
	FILTER_ANISO_2X,
	FILTER_ANISO_4X,
	FILTER_ANISO_8X,
	FILTER_ANISO_16X,
};

//-----------------------------------------------------------------------------
// Purpose: The listed aspect ratio closest to a resolution's
//-----------------------------------------------------------------------------
static int GetAspectRatio( int nWidth, int nHeight )
{
	static const float s_flRatios[ ASPECT_COUNT ] = { 4.0f / 3.0f, 16.0f / 9.0f, 16.0f / 10.0f };

	float flRatio = (float)nWidth / (float)MAX( nHeight, 1 );
	int nBest = ASPECT_4_3;
	for ( int i = 1; i < ASPECT_COUNT; i++ )
	{
		if ( fabsf( flRatio - s_flRatios[i] ) < fabsf( flRatio - s_flRatios[nBest] ) )
		{
			nBest = i;
		}
	}
	return nBest;
}

static void KeepModePromptCallback( bool bConfirmed, void *pContext )
{
	// No context when the tab closed the prompt itself
	if ( pContext )
	{
		static_cast< CTFOptionsSubVideo * >( pContext )->OnKeepModeAnswered( bConfirmed );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CTFOptionsSubVideo::CTFOptionsSubVideo( Panel *pParent )
	: BaseClass( pParent, "OptionsSubVideo", "resource/ui/menus/OptionsSubVideo.res" )
{
	m_pAspectRatio = nullptr;
	m_pResolution = nullptr;
	m_pDisplayMode = nullptr;
	m_pWaterDetail = nullptr;
	m_pAntialiasing = nullptr;
	m_pFiltering = nullptr;
	m_flRevertTime = 0.0f;
	V_memset( &m_PreviousMode, 0, sizeof( m_PreviousMode ) );

	ivgui()->AddTickSignal( GetVPanel(), 250 );
}

CTFOptionsSubVideo::~CTFOptionsSubVideo()
{
	// The prompt calls back into this tab
	CloseKeepModePrompt();
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFOptionsSubVideo::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	m_pAspectRatio = dynamic_cast< CTFCvarComboBox * >( FindChildByName( "AspectRatio" ) );
	if ( m_pAspectRatio )
	{
		m_pAspectRatio->ClearValues();
		m_pAspectRatio->AddValue( "#GameUI_AspectNormal", "" );
		m_pAspectRatio->AddValue( "#GameUI_AspectWide16x9", "" );
		m_pAspectRatio->AddValue( "#GameUI_AspectWide16x10", "" );
	}

	m_pResolution = dynamic_cast< CTFCvarComboBox * >( FindChildByName( "Resolution" ) );

	m_pDisplayMode = dynamic_cast< CTFCvarComboBox * >( FindChildByName( "DisplayMode" ) );
	if ( m_pDisplayMode )
	{
		m_pDisplayMode->ClearValues();
		m_pDisplayMode->AddValue( "#GameUI_Fullscreen", "" );
		m_pDisplayMode->AddValue( "#GameUI_Windowed", "" );
		m_pDisplayMode->AddValue( "#GameUI_NoWindowBorder", "" );
	}

	m_pWaterDetail = dynamic_cast< CTFCvarComboBox * >( FindChildByName( "WaterDetail" ) );
	if ( m_pWaterDetail )
	{
		m_pWaterDetail->ClearValues();
		m_pWaterDetail->AddValue( "#TF_Options_WaterSimple", "" );
		m_pWaterDetail->AddValue( "#TF_Options_WaterReflectWorld", "" );
		m_pWaterDetail->AddValue( "#TF_Options_WaterReflectAll", "" );
	}

	m_pAntialiasing = dynamic_cast< CTFCvarComboBox * >( FindChildByName( "Antialiasing" ) );
	if ( m_pAntialiasing )
	{
		m_pAntialiasing->ClearValues();
		m_pAntialiasing->AddValue( "#GameUI_None", "" );
		m_pAntialiasing->AddValue( "#GameUI_2X", "" );
		m_pAntialiasing->AddValue( "#GameUI_4X", "" );
		m_pAntialiasing->AddValue( "#GameUI_8X", "" );
	}

	m_pFiltering = dynamic_cast< CTFCvarComboBox * >( FindChildByName( "Filtering" ) );
	if ( m_pFiltering )
	{
		m_pFiltering->ClearValues();
		m_pFiltering->AddValue( "#GameUI_Bilinear", "" );
		m_pFiltering->AddValue( "#GameUI_Trilinear", "" );
		m_pFiltering->AddValue( "#GameUI_Anisotropic2X", "" );
		m_pFiltering->AddValue( "#GameUI_Anisotropic4X", "" );
		m_pFiltering->AddValue( "#GameUI_Anisotropic8X", "" );
		m_pFiltering->AddValue( "#GameUI_Anisotropic16X", "" );
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CTFOptionsSubVideo::SDisplayMode CTFOptionsSubVideo::GetCurrentMode() const
{
	const MaterialSystem_Config_t &config = materials->GetCurrentConfigForVideoCard();

	SDisplayMode mode;
	mode.m_nWidth = config.m_VideoMode.m_Width;
	mode.m_nHeight = config.m_VideoMode.m_Height;
	mode.m_bWindowed = config.Windowed();
	mode.m_bNoBorder = config.Windowed() && config.NoWindowBorder();
	return mode;
}

CTFOptionsSubVideo::SDisplayMode CTFOptionsSubVideo::GetSelectedMode() const
{
	SDisplayMode mode = GetCurrentMode();

	if ( m_pResolution )
	{
		int nRow = m_pResolution->GetActiveItem();
		if ( m_vecResolutions.IsValidIndex( nRow ) )
		{
			mode.m_nWidth = m_vecResolutions[nRow].m_nWidth;
			mode.m_nHeight = m_vecResolutions[nRow].m_nHeight;
		}
	}

	if ( m_pDisplayMode )
	{
		int nDisplay = m_pDisplayMode->GetActiveItem();
		mode.m_bWindowed = nDisplay != DISPLAY_FULLSCREEN;
		mode.m_bNoBorder = nDisplay == DISPLAY_WINDOWED_NO_BORDER;
	}

	return mode;
}

void CTFOptionsSubVideo::SetMode( const SDisplayMode &mode )
{
	engine->ClientCmd_Unrestricted( CFmtStr( "mat_setvideomode %d %d %d %d\n", mode.m_nWidth, mode.m_nHeight, mode.m_bWindowed ? 1 : 0, mode.m_bNoBorder ? 1 : 0 ) );
}

static void SaveVideoConfig()
{
	engine->ClientCmd_Unrestricted( "mat_savechanges\n" );
}

//-----------------------------------------------------------------------------
// Purpose: Lists the resolutions of the selected aspect ratio, selecting the
//          given one or else the largest
//-----------------------------------------------------------------------------
void CTFOptionsSubVideo::RebuildResolutions( int nWidth, int nHeight )
{
	if ( !m_pResolution || !m_pAspectRatio )
		return;

	int nAspect = m_pAspectRatio->GetActiveItem();

	m_vecResolutions.Purge();

	vmode_t *pModes = nullptr;
	int nModes = 0;
	gameuifuncs->GetVideoModes( &pModes, &nModes );

	for ( int i = 0; i < nModes; i++ )
	{
		if ( GetAspectRatio( pModes[i].width, pModes[i].height ) != nAspect )
			continue;

		// The same resolution is listed once per refresh rate and depth
		bool bDuplicate = false;
		FOR_EACH_VEC( m_vecResolutions, j )
		{
			if ( m_vecResolutions[j].m_nWidth == pModes[i].width && m_vecResolutions[j].m_nHeight == pModes[i].height )
			{
				bDuplicate = true;
				break;
			}
		}

		if ( !bDuplicate )
		{
			SResolution &res = m_vecResolutions[ m_vecResolutions.AddToTail() ];
			res.m_nWidth = pModes[i].width;
			res.m_nHeight = pModes[i].height;
		}
	}

	// Keep the current resolution selectable even if the driver doesn't list it
	if ( GetAspectRatio( nWidth, nHeight ) == nAspect )
	{
		bool bListed = false;
		FOR_EACH_VEC( m_vecResolutions, j )
		{
			if ( m_vecResolutions[j].m_nWidth == nWidth && m_vecResolutions[j].m_nHeight == nHeight )
			{
				bListed = true;
				break;
			}
		}

		if ( !bListed )
		{
			SResolution &res = m_vecResolutions[ m_vecResolutions.AddToTail() ];
			res.m_nWidth = nWidth;
			res.m_nHeight = nHeight;
		}
	}

	m_vecResolutions.Sort( []( const SResolution *a, const SResolution *b )
	{
		return a->m_nWidth != b->m_nWidth ? a->m_nWidth - b->m_nWidth : a->m_nHeight - b->m_nHeight;
	} );

	m_pResolution->ClearValues();
	int nSelect = m_vecResolutions.Count() - 1;
	FOR_EACH_VEC( m_vecResolutions, j )
	{
		m_pResolution->AddValue( CFmtStr( "%d x %d", m_vecResolutions[j].m_nWidth, m_vecResolutions[j].m_nHeight ), "" );
		if ( m_vecResolutions[j].m_nWidth == nWidth && m_vecResolutions[j].m_nHeight == nHeight )
		{
			nSelect = j;
		}
	}

	if ( nSelect >= 0 )
	{
		m_pResolution->SetInitialRow( nSelect );
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFOptionsSubVideo::OnResetData()
{
	BaseClass::OnResetData();

	SDisplayMode mode = GetCurrentMode();

	if ( m_pAspectRatio )
	{
		m_pAspectRatio->SetInitialRow( GetAspectRatio( mode.m_nWidth, mode.m_nHeight ) );
	}

	RebuildResolutions( mode.m_nWidth, mode.m_nHeight );

	if ( m_pDisplayMode )
	{
		m_pDisplayMode->SetInitialRow( !mode.m_bWindowed ? DISPLAY_FULLSCREEN : mode.m_bNoBorder ? DISPLAY_WINDOWED_NO_BORDER : DISPLAY_WINDOWED );
	}

	if ( m_pWaterDetail )
	{
		ConVarRef r_waterforceexpensive( "r_waterforceexpensive" );
		ConVarRef r_waterforcereflectentities( "r_waterforcereflectentities" );

		int nWater = WATER_SIMPLE;
		if ( r_waterforceexpensive.GetBool() )
		{
			nWater = r_waterforcereflectentities.GetBool() ? WATER_REFLECT_ALL : WATER_REFLECT_WORLD;
		}
		m_pWaterDetail->SetInitialRow( nWater );
	}

	if ( m_pAntialiasing )
	{
		ConVarRef mat_antialias( "mat_antialias" );

		int nRow = 0;
		for ( int i = 0; i < ARRAYSIZE( s_nAntialiasingSamples ); i++ )
		{
			if ( mat_antialias.GetInt() >= s_nAntialiasingSamples[i] )
			{
				nRow = i;
			}
		}
		m_pAntialiasing->SetInitialRow( nRow );
	}

	if ( m_pFiltering )
	{
		ConVarRef mat_forceaniso( "mat_forceaniso" );
		ConVarRef mat_trilinear( "mat_trilinear" );

		int nFilter;
		switch ( mat_forceaniso.GetInt() )
		{
		case 0:
		case 1:		nFilter = mat_trilinear.GetBool() ? FILTER_TRILINEAR : FILTER_BILINEAR; break;
		case 2:		nFilter = FILTER_ANISO_2X; break;
		case 3:
		case 4:		nFilter = FILTER_ANISO_4X; break;
		case 8:		nFilter = FILTER_ANISO_8X; break;
		default:	nFilter = mat_forceaniso.GetInt() < 8 ? FILTER_ANISO_4X : FILTER_ANISO_16X; break;
		}
		m_pFiltering->SetInitialRow( nFilter );
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFOptionsSubVideo::OnApplyChanges()
{
	BaseClass::OnApplyChanges();

	if ( m_pWaterDetail )
	{
		int nWater = m_pWaterDetail->GetActiveItem();
		ConVarRef( "r_waterforceexpensive" ).SetValue( nWater != WATER_SIMPLE ? 1 : 0 );
		ConVarRef( "r_waterforcereflectentities" ).SetValue( nWater == WATER_REFLECT_ALL ? 1 : 0 );
		m_pWaterDetail->SetInitialRow( nWater );
	}

	if ( m_pAntialiasing )
	{
		int nRow = m_pAntialiasing->GetActiveItem();
		if ( nRow >= 0 && nRow < ARRAYSIZE( s_nAntialiasingSamples ) )
		{
			ConVarRef( "mat_antialias" ).SetValue( s_nAntialiasingSamples[nRow] );
			ConVarRef( "mat_aaquality" ).SetValue( 0 );
		}
		m_pAntialiasing->SetInitialRow( nRow );
	}

	if ( m_pFiltering )
	{
		int nFilter = m_pFiltering->GetActiveItem();
		int nAniso = 1;
		switch ( nFilter )
		{
		case FILTER_ANISO_2X:	nAniso = 2; break;
		case FILTER_ANISO_4X:	nAniso = 4; break;
		case FILTER_ANISO_8X:	nAniso = 8; break;
		case FILTER_ANISO_16X:	nAniso = 16; break;
		default:				break;
		}
		ConVarRef( "mat_forceaniso" ).SetValue( nAniso );
		ConVarRef( "mat_trilinear" ).SetValue( nFilter == FILTER_BILINEAR ? 0 : 1 );
		m_pFiltering->SetInitialRow( nFilter );
	}

	// Push the mat_ settings to the material system and save them. This saves the
	// current display mode too; a new one is saved once the user keeps it.
	SaveVideoConfig();

	SDisplayMode current = GetCurrentMode();
	SDisplayMode selected = GetSelectedMode();
	if ( !( selected == current ) )
	{
		m_PreviousMode = current;
		SetMode( selected );

		CloseKeepModePrompt();
		m_hKeepModePrompt = ShowConfirmDialog( "#GameUI_Video", "#TF_Options_KeepVideoMode", "#TF_Options_KeepVideoModeYes", "#TF_Options_KeepVideoModeNo", &KeepModePromptCallback, nullptr, this );
		m_flRevertTime = Plat_FloatTime() + KEEP_MODE_TIMEOUT;
	}

	if ( m_pAspectRatio )
	{
		m_pAspectRatio->SetInitialRow( m_pAspectRatio->GetActiveItem() );
	}
	if ( m_pResolution )
	{
		m_pResolution->SetInitialRow( m_pResolution->GetActiveItem() );
	}
	if ( m_pDisplayMode )
	{
		m_pDisplayMode->SetInitialRow( m_pDisplayMode->GetActiveItem() );
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CTFOptionsSubVideo::OnKeepModeAnswered( bool bKeep )
{
	m_hKeepModePrompt = nullptr;
	m_flRevertTime = 0.0f;

	if ( bKeep )
	{
		SaveVideoConfig();
	}
	else
	{
		SetMode( m_PreviousMode );

		// Show the mode we went back to
		if ( IsVisible() )
		{
			OnResetData();
		}
	}
}

void CTFOptionsSubVideo::CloseKeepModePrompt()
{
	m_flRevertTime = 0.0f;

	if ( m_hKeepModePrompt.Get() )
	{
		// Closing it without an answer must not call back
		CTFGenericConfirmDialog *pPrompt = m_hKeepModePrompt.Get();
		m_hKeepModePrompt = nullptr;
		pPrompt->SetContext( nullptr );
		static_cast< Panel * >( pPrompt )->OnCommand( "cancel" );
	}
}

void CTFOptionsSubVideo::OnTick()
{
	BaseClass::OnTick();

	if ( m_flRevertTime > 0.0f && Plat_FloatTime() >= m_flRevertTime )
	{
		// Nobody answered; the new mode may not be visible at all
		CloseKeepModePrompt();
		OnKeepModeAnswered( false );
	}
}

//-----------------------------------------------------------------------------
// Purpose: A new aspect ratio lists other resolutions
//-----------------------------------------------------------------------------
void CTFOptionsSubVideo::OnTextChanged( Panel *pPanel )
{
	if ( pPanel && pPanel == m_pAspectRatio )
	{
		SDisplayMode selected = GetSelectedMode();
		RebuildResolutions( selected.m_nWidth, selected.m_nHeight );
	}
}
