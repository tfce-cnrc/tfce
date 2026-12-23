// Purpose: Converts an image into a spray the game can use

#include "cbase.h"
#include "tf_spray_import.h"
#include "filesystem.h"
#include "bitmap/bitmap.h"
#include "bitmap/tgaloader.h"
#include "bitmap/imageformat.h"
#include "vtf/vtf.h"
#include "utlbuffer.h"
#include "imageutils.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define SPRAY_DIR			"materials/vgui/logos"
constexpr int SPRAY_MAX_SIDE		= 256;

//-----------------------------------------------------------------------------
// Purpose: Reads an image as RGBA8888
//-----------------------------------------------------------------------------
static bool LoadSourceImage( const char *pszPath, Bitmap_t &image )
{
	const char *pszExtension = V_GetFileExtension( pszPath );
	if ( !pszExtension || V_stricmp( pszExtension, "tga" ) )
		return ImgUtl_LoadBitmap( pszPath, image ) == CE_SUCCESS && image.IsValid();

	// Unlike ImgUtl_LoadBitmap, this can read compressed .tga files
	CUtlBuffer fileBuf;
	CUtlMemory< unsigned char > pixels;
	int nWidth, nHeight;
	if ( !g_pFullFileSystem->ReadFile( pszPath, nullptr, fileBuf )
		|| !TGALoader::LoadRGBA8888( fileBuf, pixels, nWidth, nHeight )
		|| nWidth <= 0 || nHeight <= 0 )
		return false;

	image.Init( nWidth, nHeight, IMAGE_FORMAT_RGBA8888 );
	V_memcpy( image.GetBits(), pixels.Base(), nWidth * nHeight * 4 );
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Averages the source pixels covered by a rectangle. Colors are
//          weighted by alpha, so transparent pixels don't tint the edges.
//-----------------------------------------------------------------------------
static void AveragePixels( const Bitmap_t &src, float flLeft, float flTop, float flRight, float flBottom, unsigned char *pOut )
{
	float flColor[3] = {};
	float flAlpha = 0.0f;
	float flArea = 0.0f;

	int nRight = Min( Ceil2Int( flRight ), src.Width() );
	int nBottom = Min( Ceil2Int( flBottom ), src.Height() );
	for ( int y = Floor2Int( flTop ); y < nBottom; y++ )
	{
		float flTall = Min( flBottom, y + 1.0f ) - Max( flTop, (float)y );
		for ( int x = Floor2Int( flLeft ); x < nRight; x++ )
		{
			float flWeight = flTall * ( Min( flRight, x + 1.0f ) - Max( flLeft, (float)x ) );
			const unsigned char *pPixel = src.GetBits() + y * src.Stride() + x * 4;
			flArea += flWeight;
			flWeight *= pPixel[3];
			flAlpha += flWeight;
			for ( int c = 0; c < 3; c++ )
			{
				flColor[c] += flWeight * pPixel[c];
			}
		}
	}

	for ( int c = 0; c < 3; c++ )
	{
		pOut[c] = flAlpha > 0.0f ? (unsigned char)clamp( RoundFloatToInt( flColor[c] / flAlpha ), 0, 255 ) : 0;
	}
	pOut[3] = flArea > 0.0f ? (unsigned char)clamp( RoundFloatToInt( flAlpha / flArea ), 0, 255 ) : 0;
}

//-----------------------------------------------------------------------------
// Purpose: Fits the image onto a transparent square with power-of-two sides,
//          which textures must have. Returns the length of a side.
//-----------------------------------------------------------------------------
static int FitToSquare( const Bitmap_t &src, CUtlMemory< unsigned char > &dest )
{
	// Large images are scaled down. Small ones keep their size.
	float flScale = Max( 1.0f, Max( src.Width(), src.Height() ) / (float)SPRAY_MAX_SIDE );
	int nWidth = clamp( RoundFloatToInt( src.Width() / flScale ), 1, SPRAY_MAX_SIDE );
	int nHeight = clamp( RoundFloatToInt( src.Height() / flScale ), 1, SPRAY_MAX_SIDE );

	int nSide = 1;
	while ( nSide < nWidth || nSide < nHeight )
	{
		nSide *= 2;
	}

	dest.EnsureCapacity( nSide * nSide * 4 );

	float flStepX = src.Width() / (float)nWidth;
	float flStepY = src.Height() / (float)nHeight;
	int nLeft = ( nSide - nWidth ) / 2;
	int nTop = ( nSide - nHeight ) / 2;
	for ( int y = 0; y < nSide; y++ )
	{
		for ( int x = 0; x < nSide; x++ )
		{
			// Around the image, repeat the color of its edge but fully transparent,
			// so that texture filtering doesn't draw a dark outline
			int nImageX = clamp( x - nLeft, 0, nWidth - 1 );
			int nImageY = clamp( y - nTop, 0, nHeight - 1 );
			unsigned char *pOut = dest.Base() + ( y * nSide + x ) * 4;
			AveragePixels( src, nImageX * flStepX, nImageY * flStepY, ( nImageX + 1 ) * flStepX, ( nImageY + 1 ) * flStepY, pOut );
			if ( nImageX != x - nLeft || nImageY != y - nTop )
			{
				pOut[3] = 0;
			}
		}
	}

	return nSide;
}

//-----------------------------------------------------------------------------
// Purpose: The file's base name, lowercase, with anything but letters, digits
//          and underscores replaced, so it is safe as a material path
//-----------------------------------------------------------------------------
static void SprayNameFromPath( const char *pszPath, char *pszNameOut, int nNameOutLen )
{
	V_FileBase( pszPath, pszNameOut, nNameOutLen );
	for ( char *p = pszNameOut; *p; ++p )
	{
		*p = tolower( (unsigned char)*p );
		if ( !V_isalnum( *p ) && *p != '_' )
		{
			*p = '_';
		}
	}

	if ( !pszNameOut[0] )
	{
		V_strncpy( pszNameOut, "spray", nNameOutLen );
	}
}

static bool WriteTextFile( const char *pszPath, const char *pszText )
{
	CUtlBuffer buf( 0, 0, CUtlBuffer::TEXT_BUFFER );
	buf.PutString( pszText );
	return g_pFullFileSystem->WriteFile( pszPath, "MOD", buf );
}

//-----------------------------------------------------------------------------
// Purpose: Appends a number to the name if another spray already has it. Its
//          texture may be in use, and stock sprays shouldn't be replaced.
//-----------------------------------------------------------------------------
static bool MakeSprayNameUnique( char *pszName, int nNameLen, const CUtlBuffer &vtfBuf )
{
	CUtlString strBase( pszName );
	for ( int i = 2; i < 1000; i++ )
	{
		CUtlBuffer existingBuf;
		if ( !g_pFullFileSystem->ReadFile( CFmtStr( SPRAY_DIR "/%s.vtf", pszName ), "GAME", existingBuf ) )
			return true;

		// Importing the same image again
		if ( existingBuf.TellPut() == vtfBuf.TellPut() && !V_memcmp( existingBuf.Base(), vtfBuf.Base(), vtfBuf.TellPut() ) )
			return true;

		V_snprintf( pszName, nNameLen, "%s_%d", strBase.Get(), i );
	}
	return false;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool TFSpray_Import( const char *pszPath, char *pszNameOut, int nNameOutLen )
{
	Bitmap_t srcImage;
	if ( !LoadSourceImage( pszPath, srcImage ) )
	{
		Warning( "Spray import: '%s' is not an image the game can read\n", pszPath );
		return false;
	}

	CUtlMemory< unsigned char > destImage;
	int nSide = FitToSquare( srcImage, destImage );

	IVTFTexture *pTexture = CreateVTFTexture();
	if ( !pTexture->Init( nSide, nSide, 1, IMAGE_FORMAT_RGBA8888, TEXTUREFLAGS_NOMIP | TEXTUREFLAGS_NOLOD | TEXTUREFLAGS_CLAMPS | TEXTUREFLAGS_CLAMPT, 1, 1 ) )
	{
		DestroyVTFTexture( pTexture );
		return false;
	}

	V_memcpy( pTexture->ImageData(), destImage.Base(), nSide * nSide * 4 );
	pTexture->ComputeAlphaFlags();

	// Uncompressed: a 256x256 spray stays well under the 512 KB upload limit
	pTexture->ConvertImageFormat( IMAGE_FORMAT_BGRA8888, false );

	CUtlBuffer vtfBuf;
	bool bSerialized = pTexture->Serialize( vtfBuf );
	DestroyVTFTexture( pTexture );

	if ( !bSerialized )
		return false;

	SprayNameFromPath( pszPath, pszNameOut, nNameOutLen );
	if ( !MakeSprayNameUnique( pszNameOut, nNameOutLen, vtfBuf ) )
		return false;

	g_pFullFileSystem->CreateDirHierarchy( SPRAY_DIR "/ui", "MOD" );

	if ( !g_pFullFileSystem->WriteFile( CFmtStr( SPRAY_DIR "/%s.vtf", pszNameOut ), "MOD", vtfBuf ) )
	{
		Warning( "Spray import: can't write the spray texture\n" );
		return false;
	}

	// The decal material sprays are drawn with in the world
	WriteTextFile( CFmtStr( SPRAY_DIR "/%s.vmt", pszNameOut ), CFmtStr(
		"\"LightmappedGeneric\"\n"
		"{\n"
		"\t\"$basetexture\"\t\"vgui/logos/%s\"\n"
		"\t\"$translucent\"\t\"1\"\n"
		"\t\"$decal\"\t\"1\"\n"
		"\t\"$decalscale\"\t\"0.250\"\n"
		"}\n", pszNameOut ) );

	// An unlit copy for showing the spray in menus
	WriteTextFile( CFmtStr( SPRAY_DIR "/ui/%s.vmt", pszNameOut ), CFmtStr(
		"\"UnlitGeneric\"\n"
		"{\n"
		"\t\"$basetexture\"\t\"vgui/logos/%s\"\n"
		"\t\"$translucent\"\t\"1\"\n"
		"\t\"$vertexcolor\"\t\"1\"\n"
		"\t\"$vertexalpha\"\t\"1\"\n"
		"\t\"$no_fullbright\"\t\"1\"\n"
		"\t\"$ignorez\"\t\"1\"\n"
		"}\n", pszNameOut ) );

	return true;
}
