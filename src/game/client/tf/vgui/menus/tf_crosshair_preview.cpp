// Purpose: Shows the crosshairs of a crosshair set, for the options page

#include "cbase.h"
#include "tf_crosshair_preview.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

using namespace vgui;

DECLARE_BUILD_FACTORY( CTFCrosshairPreview );

static constexpr int PREVIEW_TEXTURE_SIZE = 256;

// Sets can have any number of images, but each one shown needs a texture
static constexpr int PREVIEW_MAX_IMAGES = 8;

CTFCrosshairPreview::CTFCrosshairPreview( Panel *pParent, const char *pszName )
	: BaseClass( pParent, pszName )
{
	m_flScale = 32.f;
	m_clrCrosshair = Color( 255, 255, 255, 255 );
}

CTFCrosshairPreview::~CTFCrosshairPreview()
{
	m_vecTextures.PurgeAndDeleteElements();
}

void CTFCrosshairPreview::SetCrosshairSet( const char *pszName )
{
	FOR_EACH_VEC( m_vecTextures, i )
	{
		m_vecTextures[i]->Invalidate();
	}

	m_vecImages.Purge();
	m_Set.Load( pszName );

	const CUtlVector< SCrosshairEntry > &vecEntries = m_Set.GetEntries();
	FOR_EACH_VEC( vecEntries, i )
	{
		if ( vecEntries[i].m_flScale <= 0.f || m_vecImages.Count() == PREVIEW_MAX_IMAGES )
			continue;

		// Entries are grouped by image. Show each image once, at its first size.
		if ( m_vecImages.Count() && m_vecImages.Tail().m_nImage == vecEntries[i].m_nImage )
			continue;

		SPreviewImage &image = m_vecImages[ m_vecImages.AddToTail() ];
		image.m_nImage = vecEntries[i].m_nImage;
		image.m_flScale = vecEntries[i].m_flScale;
	}

	while ( m_vecTextures.Count() < m_vecImages.Count() )
	{
		m_vecTextures.AddToTail( new C_SvgTexture( PREVIEW_TEXTURE_SIZE ) );
	}
}

void CTFCrosshairPreview::Paint()
{
	BaseClass::Paint();

	float flTotalScale = 0.f;
	float flMaxScale = 0.f;
	FOR_EACH_VEC( m_vecImages, i )
	{
		flTotalScale += m_vecImages[i].m_flScale;
		flMaxScale = Max( flMaxScale, m_vecImages[i].m_flScale );
	}

	if ( flTotalScale <= 0.f || m_flScale <= 0.f )
		return;

	// Leave half the size of a normal crosshair between them
	flTotalScale += 0.5f * ( m_vecImages.Count() - 1 );

	float flScale = Min( m_flScale, Min( GetWide() / flTotalScale, GetTall() / flMaxScale ) );
	float flLeft = ( GetWide() - flTotalScale * flScale ) * 0.5f;

	FOR_EACH_VEC( m_vecImages, i )
	{
		float flSize = m_vecImages[i].m_flScale * flScale;
		m_vecTextures[i]->DrawCentered( m_Set.GetImage( m_vecImages[i].m_nImage ), RoundFloatToInt( flLeft + flSize * 0.5f ), GetTall() / 2, flSize, m_clrCrosshair );
		flLeft += flSize + 0.5f * flScale;
	}
}
