//=============================================================================//
//
// Purpose: Crosshair sets, which assign SVG crosshairs to weapons. They are
//			loaded from scripts/crosshairs/<name>.txt
//
//=============================================================================//

#ifndef TF_CROSSHAIR_SET_H
#define TF_CROSSHAIR_SET_H
#ifdef _WIN32
#pragma once
#endif

#include "utlvector.h"
#include "utlstring.h"
#include "tf_svg_texture.h"

class C_BaseCombatWeapon;

#define CROSSHAIR_SET_DEFAULT	"default"

//-----------------------------------------------------------------------------
// Purpose: A crosshair for some of the weapons
//-----------------------------------------------------------------------------
struct SCrosshairEntry
{
	enum class EMatch : uint8
	{
		Any,			// every weapon
		ItemClass,
		ItemIndex,
	};

	EMatch		m_eMatch;
	int			m_nItemIndex;
	CUtlString	m_strItemClass;

	int			m_nImage;		// index in the set's images
	float		m_flScale;		// size relative to cl_crosshair_scale, hidden if it's 0
};

//-----------------------------------------------------------------------------
// Purpose: A loaded crosshair set and its images
//-----------------------------------------------------------------------------
class C_CrosshairSet
{
public:
	C_CrosshairSet() {}
	~C_CrosshairSet() { Unload(); }

	C_CrosshairSet( const C_CrosshairSet & ) = delete;
	C_CrosshairSet &operator=( const C_CrosshairSet & ) = delete;

	// Loads a set by name. An empty name is the default set.
	bool	Load( const char *pszName );
	void	Unload();

	// The most specific entry for a weapon, or for no weapon in particular if
	// it's null. Returns null if the set has none.
	const SCrosshairEntry	*FindEntry( C_BaseCombatWeapon *pWeapon ) const;

	const CUtlVector< SCrosshairEntry >	&GetEntries() const { return m_vecEntries; }
	int					GetImageCount() const { return m_vecImages.Count(); }
	const C_SvgImage	&GetImage( int i ) const { return *m_vecImages[i]; }

private:
	bool	AddImage( const char *pszFileName );

	CUtlVector< SCrosshairEntry >	m_vecEntries;
	CUtlVector< C_SvgImage * >		m_vecImages;
};

struct SCrosshairSetInfo
{
	CUtlString	m_strName;		// for cl_crosshair_file
	CUtlString	m_strLabel;		// for display, can be a localization token
};

// Lists the available sets, starting with the default one
void TFCrosshair_ListSets( CUtlVector< SCrosshairSetInfo > &vecSets );

// Whether a value of cl_crosshair_file selects the default set
bool TFCrosshair_IsDefaultSet( const char *pszName );

#endif // TF_CROSSHAIR_SET_H
