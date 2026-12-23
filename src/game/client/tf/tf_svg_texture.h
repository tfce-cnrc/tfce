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
// Purpose: Holds a parsed SVG and the texture it's rasterized into
//-----------------------------------------------------------------------------
class C_SvgTexture : public ITextureRegenerator
{
public:
	C_SvgTexture();
	virtual ~C_SvgTexture();

	C_SvgTexture( const C_SvgTexture & ) = delete;
	C_SvgTexture &operator=( const C_SvgTexture & ) = delete;

	bool	LoadFromFile( const char *pszFileName );
	void	Unload();
	bool	IsLoaded() const { return m_pImage != nullptr; }

	// Draws the image centered on a point, with its longer side flSize pixels long
	void	DrawCentered( int x, int y, float flSize, const Color &clr );

	// ITextureRegenerator
	void	RegenerateTextureBits( ITexture *pTexture, IVTFTexture *pVTFTexture, Rect_t *pRect ) override;
	void	Release() override {}

private:
	bool	CreateTexture();
	void	Rasterize( float flScale, int nWidth, int nHeight );
	void	ReportTimings( double flRasterizeTime, double flUploadTime );

	NSVGimage			*m_pImage;
	NSVGrasterizer		*m_pRasterizer;

	CTextureReference	m_Texture;
	CMaterialReference	m_Material;
	int					m_iTextureID;
	CUtlVector< byte >	m_Pixels;	// RGBA contents of the texture, also needed when the device is reset

	// What the texture currently holds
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
