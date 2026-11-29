// Purpose: Converts an image into a spray the game can use

#include "cbase.h"
#include "tf_spray_import.h"
#include "filesystem.h"
#include "bitmap/tgaloader.h"
#include "bitmap/imageformat.h"
#include "vtf/vtf.h"
#include "utlbuffer.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define SPRAY_DIR			"materials/vgui/logos"
constexpr int SPRAY_MAX_SIDE		= 256;

//-----------------------------------------------------------------------------
// Purpose: Largest power of two no greater than n, clamped to [1, SPRAY_MAX_SIDE]
//-----------------------------------------------------------------------------
static int SprayFitSide( int n )
{
	int nSide = 1;
	while ( nSide * 2 <= n && nSide * 2 <= SPRAY_MAX_SIDE )
	{
		nSide *= 2;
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
// Purpose:
//-----------------------------------------------------------------------------
bool TFSpray_ImportTGA( const char *pszPath, char *pszNameOut, int nNameOutLen )
{
	CUtlBuffer fileBuf;
	if ( !g_pFullFileSystem->ReadFile( pszPath, nullptr, fileBuf ) )
	{
		Warning( "Spray import: can't read '%s'\n", pszPath );
		return false;
	}

	CUtlMemory< unsigned char > srcImage;
	int nSrcWidth, nSrcHeight;
	if ( !TGALoader::LoadRGBA8888( fileBuf, srcImage, nSrcWidth, nSrcHeight ) )
	{
		Warning( "Spray import: '%s' is not a TGA image the game can read\n", pszPath );
		return false;
	}

	// Sprays must have power-of-two sides
	int nWidth = SprayFitSide( nSrcWidth );
	int nHeight = SprayFitSide( nSrcHeight );

	CUtlMemory< unsigned char > destImage;
	destImage.EnsureCapacity( nWidth * nHeight * 4 );

	if ( nWidth == nSrcWidth && nHeight == nSrcHeight )
	{
		V_memcpy( destImage.Base(), srcImage.Base(), nWidth * nHeight * 4 );
	}
	else
	{
		ImageLoader::ResampleInfo_t info;
		info.m_pSrc = srcImage.Base();
		info.m_pDest = destImage.Base();
		info.m_nSrcWidth = nSrcWidth;
		info.m_nSrcHeight = nSrcHeight;
		info.m_nDestWidth = nWidth;
		info.m_nDestHeight = nHeight;
		info.m_flSrcGamma = 2.2f;
		info.m_flDestGamma = 2.2f;
		if ( !ImageLoader::ResampleRGBA8888( info ) )
		{
			Warning( "Spray import: can't resize '%s'\n", pszPath );
			return false;
		}
	}

	IVTFTexture *pTexture = CreateVTFTexture();
	if ( !pTexture->Init( nWidth, nHeight, 1, IMAGE_FORMAT_RGBA8888, TEXTUREFLAGS_NOMIP | TEXTUREFLAGS_NOLOD | TEXTUREFLAGS_CLAMPS | TEXTUREFLAGS_CLAMPT, 1, 1 ) )
	{
		DestroyVTFTexture( pTexture );
		return false;
	}

	V_memcpy( pTexture->ImageData(), destImage.Base(), nWidth * nHeight * 4 );
	pTexture->ComputeAlphaFlags();

	// Uncompressed: a 256x256 spray stays well under the 512 KB upload limit
	pTexture->ConvertImageFormat( IMAGE_FORMAT_BGRA8888, false );

	CUtlBuffer vtfBuf;
	bool bSerialized = pTexture->Serialize( vtfBuf );
	DestroyVTFTexture( pTexture );

	if ( !bSerialized )
		return false;

	SprayNameFromPath( pszPath, pszNameOut, nNameOutLen );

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
