//=============================================================================//
//
// Purpose: A vector image that is rasterized at the exact size it's drawn at,
//			so it can be scaled every frame without filtering blur
//
//=============================================================================//

#ifndef TF_SVG_TEXTURE_H
#define TF_SVG_TEXTURE_H
#ifdef _WIN32
#pragma once
#endif

#include "materialsystem/itexture.h"
#include "materialsystem/MaterialSystemUtil.h"

struct NSVGimage;
struct NSVGrasterizer;

//-----------------------------------------------------------------------------
// Purpose: A parsed SVG file
//-----------------------------------------------------------------------------
class C_SvgImage
{
public:
	C_SvgImage() : m_pImage( nullptr ) {}
	~C_SvgImage() { Unload(); }

	C_SvgImage( const C_SvgImage & ) = delete;
	C_SvgImage &operator=( const C_SvgImage & ) = delete;

	bool		LoadFromFile( const char *pszFileName );
	void		Unload();
	bool		IsLoaded() const { return m_pImage != nullptr; }

	NSVGimage	*GetImage() const { return m_pImage; }

private:
	NSVGimage	*m_pImage;
};

//-----------------------------------------------------------------------------
// Purpose: The texture an SVG image is rasterized into. It holds one image at a
//			time, so images drawn in the same frame each need their own.
//-----------------------------------------------------------------------------
class C_SvgTexture : public ITextureRegenerator
{
public:
	// nTextureSize is a power of two. Larger images are rasterized at that size and stretched.
	explicit C_SvgTexture( int nTextureSize = 512 );
	virtual ~C_SvgTexture();

	C_SvgTexture( const C_SvgTexture & ) = delete;
	C_SvgTexture &operator=( const C_SvgTexture & ) = delete;

	// Forgets the current image. Call this when an image that was drawn is unloaded,
	// since another one can take its address.
	void	Invalidate() { m_pRasterizedImage = nullptr; }

	// Draws an image centered on a point, with its longer side flSize pixels long
	void	DrawCentered( const C_SvgImage &image, int x, int y, float flSize, const Color &clr );

	// ITextureRegenerator
	void	RegenerateTextureBits( ITexture *pTexture, IVTFTexture *pVTFTexture, Rect_t *pRect ) override;
	void	Release() override {}

private:
	bool	CreateTexture();
	void	Rasterize( NSVGimage *pImage, float flScale, int nWidth, int nHeight );
	void	ReportTimings( double flRasterizeTime, double flUploadTime );

	int					m_nTextureSize;
	NSVGrasterizer		*m_pRasterizer;

	CTextureReference	m_Texture;
	CMaterialReference	m_Material;
	int					m_iTextureID;
	CUtlVector< byte >	m_Pixels;	// RGBA contents of the texture, also needed when the device is reset

	// What the texture currently holds
	const NSVGimage		*m_pRasterizedImage;
	float				m_flRasterizedScale;
	int					m_nRasterizedWidth;
	int					m_nRasterizedHeight;

	// Timings since the last report
	double				m_flLastReportTime;
	double				m_flTotalRasterizeTime;
	double				m_flMaxRasterizeTime;
	double				m_flTotalUploadTime;
	double				m_flMaxUploadTime;
	int					m_nUploads;
};

#endif // TF_SVG_TEXTURE_H
