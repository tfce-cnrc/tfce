// Purpose: Mouse, Audio, Voice and Multiplayer tabs of the options page

#include "cbase.h"
#include "tf_options_tabs.h"
#include "tf_crosshair_preview.h"
#include "GameUI/cvarslider.h"
#include "tf_spray_import.h"
#include "filesystem.h"
#include <vgui/ILocalize.h>
#include <vgui/IVGui.h>
#include <vgui_controls/Slider.h>
#include <vgui_controls/ImagePanel.h>
#include <vgui_controls/ComboBox.h>
#include <vgui_controls/ProgressBar.h>
#include <vgui_controls/FileOpenDialog.h>
#include <vgui_controls/MessageBox.h>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

//=============================================================================
// Mouse
//=============================================================================
CTFOptionsSubMouse::CTFOptionsSubMouse( Panel *pParent )
	: BaseClass( pParent, "OptionsSubMouse", "resource/ui/menus/OptionsSubMouse.res" )
{
	m_pReverseMouse = nullptr;
}

void CTFOptionsSubMouse::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );
	m_pReverseMouse = dynamic_cast< CTFCvarCheckButton * >( FindChildByName( "ReverseMouse" ) );
}

void CTFOptionsSubMouse::OnResetData()
{
	BaseClass::OnResetData();

	ConVarRef m_pitch( "m_pitch" );
	if ( m_pReverseMouse && m_pitch.IsValid() )
	{
		m_pReverseMouse->SetInitialState( m_pitch.GetFloat() < 0.0f );
	}
}

void CTFOptionsSubMouse::OnApplyChanges()
{
	BaseClass::OnApplyChanges();

	ConVarRef m_pitch( "m_pitch" );
	if ( m_pReverseMouse && m_pitch.IsValid() )
	{
		float flPitch = fabsf( m_pitch.GetFloat() );
		m_pitch.SetValue( m_pReverseMouse->IsSelected() ? -flPitch : flPitch );
		m_pReverseMouse->SetInitialState( m_pReverseMouse->IsSelected() );
	}
}

//=============================================================================
// Audio
//=============================================================================
enum
{
	SOUND_QUALITY_LOW,
	SOUND_QUALITY_MEDIUM,
	SOUND_QUALITY_HIGH,
};

enum
{
	CAPTIONS_NONE,
	CAPTIONS_SUBTITLES,
	CAPTIONS_SUBTITLES_AND_EFFECTS,
};

CTFOptionsSubAudio::CTFOptionsSubAudio( Panel *pParent )
	: BaseClass( pParent, "OptionsSubAudio", "resource/ui/menus/OptionsSubAudio.res" )
{
	m_pSoundQuality = nullptr;
	m_pCaptions = nullptr;
}

void CTFOptionsSubAudio::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	m_pSoundQuality = dynamic_cast< CTFCvarComboBox * >( FindChildByName( "SoundQuality" ) );
	if ( m_pSoundQuality )
	{
		m_pSoundQuality->ClearValues();
		m_pSoundQuality->AddValue( "#GameUI_Low", "" );
		m_pSoundQuality->AddValue( "#GameUI_Medium", "" );
		m_pSoundQuality->AddValue( "#GameUI_High", "" );
	}

	m_pCaptions = dynamic_cast< CTFCvarComboBox * >( FindChildByName( "Captions" ) );
	if ( m_pCaptions )
	{
		m_pCaptions->ClearValues();
		m_pCaptions->AddValue( "#GameUI_NoClosedCaptions", "" );
		m_pCaptions->AddValue( "#GameUI_Subtitles", "" );
		m_pCaptions->AddValue( "#GameUI_SubtitlesAndSoundEffects", "" );
	}
}

void CTFOptionsSubAudio::OnResetData()
{
	BaseClass::OnResetData();

	if ( m_pSoundQuality )
	{
		ConVarRef snd_pitchquality( "snd_pitchquality" );
		ConVarRef dsp_slow_cpu( "dsp_slow_cpu" );

		int nQuality = SOUND_QUALITY_MEDIUM;
		if ( snd_pitchquality.IsValid() && snd_pitchquality.GetBool() )
		{
			nQuality = SOUND_QUALITY_HIGH;
		}
		else if ( dsp_slow_cpu.IsValid() && dsp_slow_cpu.GetBool() )
		{
			nQuality = SOUND_QUALITY_LOW;
		}
		m_pSoundQuality->SetInitialRow( nQuality );
	}

	if ( m_pCaptions )
	{
		ConVarRef closecaption( "closecaption" );
		ConVarRef cc_subtitles( "cc_subtitles" );

		int nCaptions = CAPTIONS_SUBTITLES_AND_EFFECTS;
		if ( !closecaption.GetBool() )
		{
			nCaptions = CAPTIONS_NONE;
		}
		else if ( cc_subtitles.GetBool() )
		{
			nCaptions = CAPTIONS_SUBTITLES;
		}
		m_pCaptions->SetInitialRow( nCaptions );
	}
}

void CTFOptionsSubAudio::OnApplyChanges()
{
	BaseClass::OnApplyChanges();

	if ( m_pSoundQuality )
	{
		ConVarRef snd_pitchquality( "snd_pitchquality" );
		ConVarRef dsp_slow_cpu( "dsp_slow_cpu" );

		int nQuality = m_pSoundQuality->GetActiveItem();
		snd_pitchquality.SetValue( nQuality == SOUND_QUALITY_HIGH ? 1 : 0 );
		dsp_slow_cpu.SetValue( nQuality == SOUND_QUALITY_LOW ? 1 : 0 );
		m_pSoundQuality->SetInitialRow( nQuality );
	}

	if ( m_pCaptions )
	{
		ConVarRef closecaption( "closecaption" );
		ConVarRef cc_subtitles( "cc_subtitles" );

		int nCaptions = m_pCaptions->GetActiveItem();
		closecaption.SetValue( nCaptions != CAPTIONS_NONE ? 1 : 0 );
		cc_subtitles.SetValue( nCaptions == CAPTIONS_SUBTITLES ? 1 : 0 );
		m_pCaptions->SetInitialRow( nCaptions );
	}
}

//=============================================================================
// Voice
//=============================================================================
CTFOptionsSubVoice::CTFOptionsSubVoice( Panel *pParent )
	: BaseClass( pParent, "OptionsSubVoice", "resource/ui/menus/OptionsSubVoice.res" )
{
	m_pVoiceTweak = engine->GetVoiceTweakAPI();
	m_bTestingMic = false;
	m_pMicVolume = nullptr;
	m_pMicBoost = nullptr;
	m_pMicMeter = nullptr;
	m_pTestMicButton = nullptr;
	m_flStartMicVolume = 1.0f;
	m_bStartMicBoost = false;

	ivgui()->AddTickSignal( GetVPanel(), 50 );
}

CTFOptionsSubVoice::~CTFOptionsSubVoice()
{
	EndMicTest();
}

void CTFOptionsSubVoice::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	m_pMicVolume = dynamic_cast< Slider * >( FindChildByName( "MicVolume" ) );
	if ( m_pMicVolume )
	{
		m_pMicVolume->SetRange( 0, 100 );
		m_pMicVolume->AddActionSignalTarget( this );
		m_pMicVolume->SetEnabled( m_pVoiceTweak != nullptr );
	}

	m_pMicBoost = dynamic_cast< CTFCvarCheckButton * >( FindChildByName( "MicBoost" ) );
	if ( m_pMicBoost )
	{
		m_pMicBoost->SetEnabled( m_pVoiceTweak != nullptr );
	}

	m_pMicMeter = dynamic_cast< ContinuousProgressBar * >( FindChildByName( "MicMeter" ) );
	if ( m_pMicMeter )
	{
		m_pMicMeter->SetProgress( 0.0f );
	}

	m_pTestMicButton = dynamic_cast< Button * >( FindChildByName( "TestMicButton" ) );
	if ( m_pTestMicButton )
	{
		m_pTestMicButton->SetEnabled( m_pVoiceTweak != nullptr );
	}
}

void CTFOptionsSubVoice::OnResetData()
{
	BaseClass::OnResetData();

	if ( !m_pVoiceTweak )
		return;

	m_flStartMicVolume = m_pVoiceTweak->GetControlFloat( MicrophoneVolume );
	m_bStartMicBoost = m_pVoiceTweak->GetControlFloat( MicBoost ) != 0.0f;

	if ( m_pMicVolume )
	{
		m_pMicVolume->SetValue( RoundFloatToInt( m_flStartMicVolume * 100.0f ), false );
	}
	if ( m_pMicBoost )
	{
		m_pMicBoost->SetInitialState( m_bStartMicBoost );
	}
}

void CTFOptionsSubVoice::OnApplyChanges()
{
	BaseClass::OnApplyChanges();

	if ( !m_pVoiceTweak )
		return;

	if ( m_pMicVolume )
	{
		m_flStartMicVolume = m_pMicVolume->GetValue() / 100.0f;
		m_pVoiceTweak->SetControlFloat( MicrophoneVolume, m_flStartMicVolume );
	}
	if ( m_pMicBoost )
	{
		m_bStartMicBoost = m_pMicBoost->IsSelected();
		m_pVoiceTweak->SetControlFloat( MicBoost, m_bStartMicBoost ? 1.0f : 0.0f );
		m_pMicBoost->SetInitialState( m_bStartMicBoost );
	}
}

void CTFOptionsSubVoice::OnPageCancel()
{
	BaseClass::OnPageCancel();
	EndMicTest();

	if ( m_pVoiceTweak )
	{
		m_pVoiceTweak->SetControlFloat( MicrophoneVolume, m_flStartMicVolume );
		m_pVoiceTweak->SetControlFloat( MicBoost, m_bStartMicBoost ? 1.0f : 0.0f );
	}
}

void CTFOptionsSubVoice::OnPageHide()
{
	EndMicTest();
	BaseClass::OnPageHide();
}

void CTFOptionsSubVoice::OnSliderMoved( Panel *pSlider )
{
	BaseClass::OnSliderMoved( pSlider );

	if ( pSlider && pSlider == m_pMicVolume )
	{
		// Let the user hear the new level while testing
		if ( m_bTestingMic && m_pVoiceTweak )
		{
			m_pVoiceTweak->SetControlFloat( MicrophoneVolume, m_pMicVolume->GetValue() / 100.0f );
		}

		NotifyModified();
	}
}

void CTFOptionsSubVoice::OnCommand( const char *pszCommand )
{
	if ( !V_stricmp( pszCommand, "TestMic" ) )
	{
		if ( m_bTestingMic )
		{
			EndMicTest();
		}
		else
		{
			StartMicTest();
		}
		return;
	}

	BaseClass::OnCommand( pszCommand );
}

void CTFOptionsSubVoice::OnTick()
{
	BaseClass::OnTick();

	if ( !m_bTestingMic )
		return;

	if ( !m_pVoiceTweak->IsStillTweaking() )
	{
		EndMicTest();
		return;
	}

	if ( m_pMicMeter )
	{
		m_pMicMeter->SetProgress( m_pVoiceTweak->GetControlFloat( SpeakingVolume ) );
	}
}

void CTFOptionsSubVoice::StartMicTest()
{
	if ( m_bTestingMic || !m_pVoiceTweak )
		return;

	if ( !m_pVoiceTweak->StartVoiceTweakMode() )
		return;

	m_bTestingMic = true;

	// Test with the levels shown, applied or not
	if ( m_pMicVolume )
	{
		m_pVoiceTweak->SetControlFloat( MicrophoneVolume, m_pMicVolume->GetValue() / 100.0f );
	}
	if ( m_pMicBoost )
	{
		m_pVoiceTweak->SetControlFloat( MicBoost, m_pMicBoost->IsSelected() ? 1.0f : 0.0f );
	}

	if ( m_pTestMicButton )
	{
		m_pTestMicButton->SetText( "#GameUI_StopTestMicrophone" );
	}
}

void CTFOptionsSubVoice::EndMicTest()
{
	if ( !m_bTestingMic )
		return;

	m_bTestingMic = false;
	m_pVoiceTweak->EndVoiceTweakMode();

	if ( m_pMicMeter )
	{
		m_pMicMeter->SetProgress( 0.0f );
	}
	if ( m_pTestMicButton )
	{
		m_pTestMicButton->SetText( "#GameUI_TestMicrophone" );
	}
}

//=============================================================================
// Multiplayer
//=============================================================================
#define SPRAY_DIR		"materials/vgui/logos"

CTFOptionsSubMultiplayer::CTFOptionsSubMultiplayer( Panel *pParent )
	: BaseClass( pParent, "OptionsSubMultiplayer", "resource/ui/menus/OptionsSubMultiplayer.res" )
{
	m_pCrosshairList = nullptr;
	m_pCrosshairPreview = nullptr;
	m_pSprayList = nullptr;
	m_pSprayPreview = nullptr;
	m_bRefreshing = false;
}

void CTFOptionsSubMultiplayer::ApplySchemeSettings( IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	m_pCrosshairList = dynamic_cast< CTFCvarComboBox * >( FindChildByName( "CrosshairList" ) );
	m_pCrosshairPreview = dynamic_cast< CTFCrosshairPreview * >( FindChildByName( "CrosshairPreview" ) );
	RefreshCrosshairList();

	m_pSprayList = dynamic_cast< ComboBox * >( FindChildByName( "SprayList" ) );
	if ( m_pSprayList )
	{
		m_pSprayList->SetFont( pScheme->GetFont( "HudFontSmallestBold", true ) );
		m_pSprayList->AddActionSignalTarget( this );
	}

	m_pSprayPreview = dynamic_cast< ImagePanel * >( FindChildByName( "SprayPreview" ) );
}

void CTFOptionsSubMultiplayer::OnResetData()
{
	// Find sets that were added since the page was last open, before the list
	// selects the current one
	RefreshCrosshairList();

	BaseClass::OnResetData();

	UpdateCrosshairPreview();

	ConVarRef cl_logofile( "cl_logofile" );
	char szName[ MAX_PATH ];
	V_FileBase( cl_logofile.GetString(), szName, sizeof( szName ) );
	m_strStartSpray = szName;

	RefreshSprayList( szName );
	UpdateSprayPreview();
}

void CTFOptionsSubMultiplayer::OnApplyChanges()
{
	BaseClass::OnApplyChanges();

	const char *pszSpray = GetSelectedSpray();
	if ( pszSpray && pszSpray[0] )
	{
		ConVarRef cl_logofile( "cl_logofile" );
		cl_logofile.SetValue( CFmtStr( SPRAY_DIR "/%s.vtf", pszSpray ) );
		m_strStartSpray = pszSpray;
	}
}

void CTFOptionsSubMultiplayer::OnCommand( const char *pszCommand )
{
	if ( !V_stricmp( pszCommand, "ImportSpray" ) )
	{
		OpenImportDialog();
		return;
	}

	BaseClass::OnCommand( pszCommand );
}

void CTFOptionsSubMultiplayer::RefreshCrosshairList()
{
	if ( !m_pCrosshairList )
		return;

	CUtlVector< SCrosshairSetInfo > vecSets;
	TFCrosshair_ListSets( vecSets );

	m_pCrosshairList->ClearValues();
	FOR_EACH_VEC( vecSets, i )
	{
		m_pCrosshairList->AddValue( vecSets[i].m_strLabel, vecSets[i].m_strName );
	}
}

void CTFOptionsSubMultiplayer::UpdateCrosshairPreview()
{
	if ( !m_pCrosshairList || !m_pCrosshairPreview )
		return;

	m_pCrosshairPreview->SetCrosshairSet( m_pCrosshairList->GetSelectedValue() );
	UpdateCrosshairPreviewStyle();
}

void CTFOptionsSubMultiplayer::UpdateCrosshairPreviewStyle()
{
	if ( !m_pCrosshairPreview )
		return;

	m_pCrosshairPreview->SetCrosshairScale( GetSliderValue( "CrosshairScale", 32.f ) );
	m_pCrosshairPreview->SetCrosshairColor( Color(
		(int)GetSliderValue( "CrosshairRed", 200.f ),
		(int)GetSliderValue( "CrosshairGreen", 200.f ),
		(int)GetSliderValue( "CrosshairBlue", 200.f ), 255 ) );
}

float CTFOptionsSubMultiplayer::GetSliderValue( const char *pszSlider, float flDefault )
{
	auto *pSlider = dynamic_cast< CCvarSlider * >( FindChildByName( pszSlider ) );
	return pSlider ? pSlider->GetSliderValue() : flDefault;
}

void CTFOptionsSubMultiplayer::OnSliderMoved( Panel *pSlider )
{
	BaseClass::OnSliderMoved( pSlider );
	UpdateCrosshairPreviewStyle();
}

void CTFOptionsSubMultiplayer::OpenImportDialog()
{
	static const SNativeFileType s_ImageTypes[] =
	{
		{ "png",	"image/png" },
		{ "jpg",	"image/jpeg" },
		{ "jpeg",	"image/jpeg" },
		{ "tga",	"image/x-tga" },
	};

	char szTitle[ 128 ] = "";
	char szFilter[ 128 ] = "";
	if ( const wchar_t *pwszTitle = g_pVGuiLocalize->Find( "#TF_Options_ImportSpray" ) )
	{
		g_pVGuiLocalize->ConvertUnicodeToANSI( pwszTitle, szTitle, sizeof( szTitle ) );
	}
	if ( const wchar_t *pwszFilter = g_pVGuiLocalize->Find( "#TF_Options_SprayFileFilter" ) )
	{
		g_pVGuiLocalize->ConvertUnicodeToANSI( pwszFilter, szFilter, sizeof( szFilter ) );
	}

	if ( m_NativeImportDialog.Open( szTitle, szFilter, s_ImageTypes, ARRAYSIZE( s_ImageTypes ) ) )
	{
		// Check for the user's choice until there is one
		ivgui()->AddTickSignal( GetVPanel(), 50 );
	}
	else
	{
		OpenFallbackImportDialog();
	}
}

void CTFOptionsSubMultiplayer::OpenFallbackImportDialog()
{
	if ( !m_hImportDialog.Get() )
	{
		m_hImportDialog = new FileOpenDialog( this, "#TF_Options_ImportSpray", true );
		m_hImportDialog->AddFilter( "*.png,*.jpg,*.jpeg,*.tga", "#TF_Options_SprayFileFilter", true );
		m_hImportDialog->AddActionSignalTarget( this );
	}

	m_hImportDialog->DoModal( false );
	m_hImportDialog->Activate();
}

void CTFOptionsSubMultiplayer::CloseImportDialog()
{
	m_NativeImportDialog.Close();
	ivgui()->RemoveTickSignal( GetVPanel() );
}

void CTFOptionsSubMultiplayer::OnTick()
{
	BaseClass::OnTick();

	CUtlString strPath;
	CTFNativeFileDialog::EStatus eStatus = m_NativeImportDialog.Poll( strPath );
	if ( eStatus == CTFNativeFileDialog::EStatus::Waiting )
		return;

	CloseImportDialog();

	if ( eStatus == CTFNativeFileDialog::EStatus::Selected )
	{
		OnFileSelected( strPath.Get() );
	}
	else if ( eStatus == CTFNativeFileDialog::EStatus::Unavailable )
	{
		OpenFallbackImportDialog();
	}
}

void CTFOptionsSubMultiplayer::OnPageHide()
{
	CloseImportDialog();
	BaseClass::OnPageHide();
}

void CTFOptionsSubMultiplayer::OnPageCancel()
{
	BaseClass::OnPageCancel();
	CloseImportDialog();
}

void CTFOptionsSubMultiplayer::OnFileSelected( const char *pszFullPath )
{
	char szName[ MAX_PATH ];
	if ( !TFSpray_Import( pszFullPath, szName, sizeof( szName ) ) )
	{
		auto *pBox = new MessageBox( "#TF_Options_ImportSpray", "#TF_Options_SprayImportFailed", this );
		pBox->DoModal();
		return;
	}

	RefreshSprayList( szName );
	UpdateSprayPreview();
	NotifyModified();
}

void CTFOptionsSubMultiplayer::OnTextChanged( Panel *pPanel )
{
	if ( pPanel && pPanel == m_pCrosshairList )
	{
		UpdateCrosshairPreview();
		return;
	}

	if ( pPanel != m_pSprayList || m_bRefreshing )
		return;

	UpdateSprayPreview();

	const char *pszSpray = GetSelectedSpray();
	if ( pszSpray && V_stricmp( pszSpray, m_strStartSpray.Get() ) )
	{
		NotifyModified();
	}
}

void CTFOptionsSubMultiplayer::RefreshSprayList( const char *pszSelect )
{
	if ( !m_pSprayList )
		return;

	m_bRefreshing = true;

	m_pSprayList->RemoveAll();
	m_vecSprays.Purge();

	FileFindHandle_t hFind;
	for ( const char *pszFile = g_pFullFileSystem->FindFirstEx( SPRAY_DIR "/*.vtf", "GAME", &hFind );
		  pszFile;
		  pszFile = g_pFullFileSystem->FindNext( hFind ) )
	{
		if ( g_pFullFileSystem->FindIsDirectory( hFind ) )
			continue;

		char szName[ MAX_PATH ];
		V_FileBase( pszFile, szName, sizeof( szName ) );

		// The same spray can be found on several search paths
		bool bDuplicate = false;
		FOR_EACH_VEC( m_vecSprays, i )
		{
			if ( !V_stricmp( m_vecSprays[i].Get(), szName ) )
			{
				bDuplicate = true;
				break;
			}
		}

		if ( !bDuplicate )
		{
			m_vecSprays.AddToTail( CUtlString( szName ) );
		}
	}
	g_pFullFileSystem->FindClose( hFind );

	m_vecSprays.Sort( []( const CUtlString *a, const CUtlString *b ) { return V_stricmp( a->Get(), b->Get() ); } );

	int nSelect = 0;
	FOR_EACH_VEC( m_vecSprays, i )
	{
		m_pSprayList->AddItem( m_vecSprays[i].Get(), nullptr );
		if ( pszSelect && !V_stricmp( m_vecSprays[i].Get(), pszSelect ) )
		{
			nSelect = i;
		}
	}

	if ( m_vecSprays.Count() )
	{
		m_pSprayList->SilentActivateItemByRow( nSelect );
	}

	m_bRefreshing = false;
}

const char *CTFOptionsSubMultiplayer::GetSelectedSpray()
{
	if ( !m_pSprayList )
		return nullptr;

	int nRow = m_pSprayList->GetActiveItem();
	return m_vecSprays.IsValidIndex( nRow ) ? m_vecSprays[nRow].Get() : nullptr;
}

void CTFOptionsSubMultiplayer::UpdateSprayPreview()
{
	if ( !m_pSprayPreview )
		return;

	// Sprays get a second, unlit material for showing them in menus
	const char *pszSpray = GetSelectedSpray();
	if ( pszSpray && g_pFullFileSystem->FileExists( CFmtStr( SPRAY_DIR "/ui/%s.vmt", pszSpray ), "GAME" ) )
	{
		m_pSprayPreview->SetImage( CFmtStr( "logos/ui/%s", pszSpray ) );
		m_pSprayPreview->SetVisible( true );
	}
	else
	{
		m_pSprayPreview->SetVisible( false );
	}
}
