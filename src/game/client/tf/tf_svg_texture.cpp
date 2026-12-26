//=============================================================================//
//
// Purpose: A vector image that is rasterized at the exact size it's drawn at,
//			so it can be scaled every frame without filtering blur
//
//=============================================================================//

#include "cbase.h"
#include "tf_svg_texture.h"
#include "filesystem.h"
#include "vtf/vtf.h"
#include "pixelwriter.h"
#include <vgui_controls/Controls.h>
#include "VGuiMatSurface/IMatSystemSurface.h"
#include "nanosvg/nanosvg.h"
#include "nanosvg/nanosvgrast.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

ConVar cl_svg_report_timings( "cl_svg_report_timings", "0", FCVAR_CHEAT, "Print how long SVG textures take to rasterize and upload, once per second" );

// Empty pixels kept on each side of the image, for its antialiased edges
static constexpr int SVG_TEXTURE_MARGIN = 1;

static constexpr int SVG_MAX_FILE_SIZE = 256 * 1024;

//-----------------------------------------------------------------------------
// Purpose: Parses an SVG file, replacing the current image. Returns false and
//			leaves no image loaded if the file is missing or unusable.
//-----------------------------------------------------------------------------
bool C_SvgImage::LoadFromFile( const char *pszFileName )
{
	Unload();

	// Only read from the mod and the player's custom folder. "GAME" also covers
	// files embedded in maps and downloaded from servers, which aren't trusted
	// with the parser.
	if ( !g_pFullFileSystem->FileExists( pszFileName, "MOD" ) )
		return false;

	CUtlBuffer buf( 0, 0, CUtlBuffer::TEXT_BUFFER );
	if ( g_pFullFileSystem->Size( pszFileName, "MOD" ) > SVG_MAX_FILE_SIZE || !g_pFullFileSystem->ReadFile( pszFileName, "MOD", buf ) )
	{
		Warning( "Could not read %s, or it is larger than %d KB\n", pszFileName, SVG_MAX_FILE_SIZE / 1024 );
		return false;
	}

	// The parser modifies its input, which has to be null terminated
	CUtlVector< char > text;
	text.AddMultipleToTail( buf.TellPut(), (const char *)buf.Base() );
	text.AddToTail( '\0' );

	m_pImage = nsvgParse( text.Base(), "px", 96.f );
	if ( !m_pImage )
		return false;

	if ( !m_pImage->shapes || !IsFinite( m_pImage->width ) || !IsFinite( m_pImage->height ) || m_pImage->width <= 0.f || m_pImage->height <= 0.f )
	{
		Warning( "%s has no shapes or no size\n", pszFileName );
		Unload();
		return false;
	}

	return true;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void C_SvgImage::Unload()
{
	if ( m_pImage )
	{
		nsvgDelete( m_pImage );
		m_pImage = nullptr;
	}
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
C_SvgTexture::C_SvgTexture( int nTextureSize )
{
	m_nTextureSize = nTextureSize;
	m_pRasterizer = nullptr;
	m_iTextureID = -1;

	m_pRasterizedImage = nullptr;
	m_flRasterizedScale = 0.f;
	m_nRasterizedWidth = 0;
	m_nRasterizedHeight = 0;

	m_flLastReportTime = 0.0;
	m_flTotalRasterizeTime = 0.0;
	m_flMaxRasterizeTime = 0.0;
	m_flTotalUploadTime = 0.0;
	m_flMaxUploadTime = 0.0;
	m_nUploads = 0;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
C_SvgTexture::~C_SvgTexture()
{
	if ( m_pRasterizer )
	{
		nsvgDeleteRasterizer( m_pRasterizer );
	}

	if ( m_iTextureID != -1 && vgui::surface() )
	{
		vgui::surface()->DestroyTextureID( m_iTextureID );
	}

	// The texture can outlive this object
	if ( m_Texture.IsValid() )
	{
		m_Texture->SetTextureRegenerator( nullptr );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Creates the texture on first use. It's kept when the image changes.
//-----------------------------------------------------------------------------
bool C_SvgTexture::CreateTexture()
{
	if ( m_iTextureID != -1 )
		return true;

	if ( !m_pRasterizer )
	{
		m_pRasterizer = nsvgCreateRasterizer();
		if ( !m_pRasterizer )
			return false;
	}

	m_Pixels.SetCount( m_nTextureSize * m_nTextureSize * 4 );
	V_memset( m_Pixels.Base(), 0, m_Pixels.Count() );

	static int s_nTextures = 0;
	char szName[64];
	V_sprintf_safe( szName, "__svg_texture_%d", s_nTextures++ );

	// Updating only part of a texture needs TEXTUREFLAGS_SINGLECOPY. Texels are
	// drawn 1:1 to pixels, so there is nothing to filter.
	m_Texture.InitProceduralTexture( szName, TEXTURE_GROUP_VGUI, m_nTextureSize, m_nTextureSize, IMAGE_FORMAT_BGRA8888,
		TEXTUREFLAGS_CLAMPS | TEXTUREFLAGS_CLAMPT | TEXTUREFLAGS_NOMIP | TEXTUREFLAGS_NOLOD |
		TEXTUREFLAGS_PROCEDURAL | TEXTUREFLAGS_SINGLECOPY | TEXTUREFLAGS_POINTSAMPLE );
	if ( !m_Texture.IsValid() )
		return false;

	m_Texture->SetTextureRegenerator( this );

	KeyValues *pVMTKeyValues = new KeyValues( "UnlitGeneric" );
	pVMTKeyValues->SetString( "$basetexture", szName );
	pVMTKeyValues->SetInt( "$translucent", 1 );
	pVMTKeyValues->SetInt( "$vertexcolor", 1 );
	pVMTKeyValues->SetInt( "$vertexalpha", 1 );
	pVMTKeyValues->SetInt( "$no_fullbright", 1 );
	pVMTKeyValues->SetInt( "$ignorez", 1 );
	m_Material.Init( szName, pVMTKeyValues );
	m_Material->Refresh();

	m_iTextureID = vgui::surface()->CreateNewTextureID();
	g_pMatSystemSurface->DrawSetTextureMaterial( m_iTextureID, m_Material );
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Rasterizes the image into the middle of the top left nWidth by
//			nHeight pixels of the texture
//-----------------------------------------------------------------------------
void C_SvgTexture::Rasterize( NSVGimage *pImage, float flScale, int nWidth, int nHeight )
{
	if ( pImage == m_pRasterizedImage && flScale == m_flRasterizedScale && nWidth == m_nRasterizedWidth && nHeight == m_nRasterizedHeight )
		return;

	double flStartTime = Plat_FloatTime();

	float flOffsetX = ( nWidth - pImage->width * flScale ) * 0.5f;
	float flOffsetY = ( nHeight - pImage->height * flScale ) * 0.5f;
	nsvgRasterize( m_pRasterizer, pImage, flOffsetX, flOffsetY, flScale, m_Pixels.Base(), nWidth, nHeight, m_nTextureSize * 4 );

	double flRasterizedTime = Plat_FloatTime();

	Rect_t rect;
	rect.x = 0;
	rect.y = 0;
	rect.width = nWidth;
	rect.height = nHeight;
	m_Texture->Download( &rect );

	m_pRasterizedImage = pImage;
	m_flRasterizedScale = flScale;
	m_nRasterizedWidth = nWidth;
	m_nRasterizedHeight = nHeight;

	ReportTimings( flRasterizedTime - flStartTime, Plat_FloatTime() - flRasterizedTime );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void C_SvgTexture::DrawCentered( const C_SvgImage &image, int x, int y, float flSize, const Color &clr )
{
	NSVGimage *pImage = image.GetImage();
	if ( !pImage || !IsFinite( flSize ) || flSize <= 0.f || !CreateTexture() )
		return;

	float flScale = flSize / Max( pImage->width, pImage->height );

	// Only images too large for the texture are stretched
	const float flMaxSize = m_nTextureSize - 2 * SVG_TEXTURE_MARGIN;
	float flStretch = Max( flSize / flMaxSize, 1.f );
	flScale /= flStretch;

	// An even number of pixels keeps the image's center on the corner between
	// four pixels at every size, so it doesn't wobble while being resized
	int nHalfWidth = Min( Ceil2Int( pImage->width * flScale * 0.5f ) + SVG_TEXTURE_MARGIN, m_nTextureSize / 2 );
	int nHalfHeight = Min( Ceil2Int( pImage->height * flScale * 0.5f ) + SVG_TEXTURE_MARGIN, m_nTextureSize / 2 );

	Rasterize( pImage, flScale, nHalfWidth * 2, nHalfHeight * 2 );

	int nDrawHalfWidth = RoundFloatToInt( nHalfWidth * flStretch );
	int nDrawHalfHeight = RoundFloatToInt( nHalfHeight * flStretch );

	// The surface draws panels half a pixel off, which puts pixel centers on the
	// far edges of texels. Rounding then decides which texel is sampled, so some
	// rows and columns would be repeated. Move back by a quarter of a texel, which
	// is clear of the edges and would also be if pixel centers were on texel centers.
	const float flOffset = -0.25f / m_nTextureSize;

	vgui::ISurface *pSurf = vgui::surface();
	pSurf->DrawSetColor( clr );
	pSurf->DrawSetTexture( m_iTextureID );
	pSurf->DrawTexturedSubRect( x - nDrawHalfWidth, y - nDrawHalfHeight, x + nDrawHalfWidth, y + nDrawHalfHeight,
		flOffset, flOffset, flOffset + (float)( nHalfWidth * 2 ) / m_nTextureSize, flOffset + (float)( nHalfHeight * 2 ) / m_nTextureSize );
	pSurf->DrawSetTexture( 0 );
}

//-----------------------------------------------------------------------------
// Purpose: Called by the material system to fill in the texture, both when it's
//			updated and when the device has lost it
//-----------------------------------------------------------------------------
void C_SvgTexture::RegenerateTextureBits( ITexture *pTexture, IVTFTexture *pVTFTexture, Rect_t *pRect )
{
	if ( pVTFTexture->Width() != m_nTextureSize || pVTFTexture->Height() != m_nTextureSize || m_Pixels.IsEmpty() )
	{
		Assert( false );
		return;
	}

	int nLeft = pRect ? pRect->x : 0;
	int nTop = pRect ? pRect->y : 0;
	int nRight = pRect ? nLeft + pRect->width : m_nTextureSize;
	int nBottom = pRect ? nTop + pRect->height : m_nTextureSize;

	CPixelWriter pixelWriter;
	pixelWriter.SetPixelMemory( pVTFTexture->Format(), pVTFTexture->ImageData( 0, 0, 0 ), pVTFTexture->RowSizeInBytes( 0 ) );

	for ( int y = nTop; y < nBottom; ++y )
	{
		const byte *pSrc = &m_Pixels[ ( y * m_nTextureSize + nLeft ) * 4 ];
		pixelWriter.Seek( nLeft, y );

		for ( int x = nLeft; x < nRight; ++x, pSrc += 4 )
		{
			pixelWriter.WritePixel( pSrc[0], pSrc[1], pSrc[2], pSrc[3] );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: The upload includes waiting for the render thread, if there is one
//-----------------------------------------------------------------------------
void C_SvgTexture::ReportTimings( double flRasterizeTime, double flUploadTime )
{
	if ( !cl_svg_report_timings.GetBool() )
	{
		m_nUploads = 0;
		return;
	}

	double flTime = Plat_FloatTime();
	if ( m_nUploads == 0 )
	{
		m_flLastReportTime = flTime;
		m_flTotalRasterizeTime = m_flMaxRasterizeTime = 0.0;
		m_flTotalUploadTime = m_flMaxUploadTime = 0.0;
	}

	++m_nUploads;
	m_flTotalRasterizeTime += flRasterizeTime;
	m_flMaxRasterizeTime = Max( m_flMaxRasterizeTime, flRasterizeTime );
	m_flTotalUploadTime += flUploadTime;
	m_flMaxUploadTime = Max( m_flMaxUploadTime, flUploadTime );

	if ( flTime - m_flLastReportTime < 1.0 )
		return;

	Msg( "SVG: %d updates at %dx%d, rasterize avg %.3f ms max %.3f ms, upload avg %.3f ms max %.3f ms\n",
		m_nUploads, m_nRasterizedWidth, m_nRasterizedHeight,
		m_flTotalRasterizeTime / m_nUploads * 1000.0, m_flMaxRasterizeTime * 1000.0,
		m_flTotalUploadTime / m_nUploads * 1000.0, m_flMaxUploadTime * 1000.0 );
	m_nUploads = 0;
}
