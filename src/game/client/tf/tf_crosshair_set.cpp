//=============================================================================//
//
// Purpose: Crosshair sets, which assign SVG crosshairs to weapons
//
//=============================================================================//

#include "cbase.h"
#include "tf_crosshair_set.h"
#include "filesystem.h"
#include "econ_entity.h"
#include "econ_item_view.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#define CROSSHAIR_SET_DIR	"scripts/crosshairs"

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
bool TFCrosshair_IsDefaultSet( const char *pszName )
{
	return !pszName || !pszName[0] || !V_stricmp( pszName, CROSSHAIR_SET_DEFAULT );
}

//-----------------------------------------------------------------------------
// Purpose: Reads the file of a set. The caller deletes the result.
//-----------------------------------------------------------------------------
static KeyValues *ReadSetFile( const char *pszName )
{
	// The name is a file in the sets' directory, not a path
	if ( strpbrk( pszName, "/\\:" ) || V_strstr( pszName, ".." ) )
		return nullptr;

	// Like the images, sets aren't loaded from maps or server downloads
	char szFileName[ MAX_PATH ];
	V_sprintf_safe( szFileName, CROSSHAIR_SET_DIR "/%s.txt", pszName );
	if ( !g_pFullFileSystem->FileExists( szFileName, "MOD" ) )
		return nullptr;

	auto *pKeyValues = new KeyValues( "crosshairs" );
	if ( !pKeyValues->LoadFromFile( g_pFullFileSystem, szFileName, "MOD" ) )
	{
		pKeyValues->deleteThis();
		return nullptr;
	}

	return pKeyValues;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void C_CrosshairSet::Unload()
{
	m_vecEntries.Purge();
	m_vecImages.PurgeAndDeleteElements();
}

//-----------------------------------------------------------------------------
// Purpose: Adds an image to the set
//-----------------------------------------------------------------------------
bool C_CrosshairSet::AddImage( const char *pszFileName )
{
	if ( V_strstr( pszFileName, ".." ) || V_stricmp( V_GetFileExtensionSafe( pszFileName ), "svg" ) )
	{
		Warning( "Crosshair image %s isn't the path of an SVG file\n", pszFileName );
		return false;
	}

	auto *pImage = new C_SvgImage;
	if ( !pImage->LoadFromFile( pszFileName ) )
	{
		Warning( "Could not load the crosshair image %s\n", pszFileName );
		delete pImage;
		return false;
	}

	m_vecImages.AddToTail( pImage );
	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Replaces this set with one from a file. Entries with broken images
//			are left out. Returns false if there's nothing usable in the file.
//-----------------------------------------------------------------------------
bool C_CrosshairSet::Load( const char *pszName )
{
	Unload();

	if ( TFCrosshair_IsDefaultSet( pszName ) )
	{
		pszName = CROSSHAIR_SET_DEFAULT;
	}

	KeyValues *pKeyValues = ReadSetFile( pszName );
	if ( !pKeyValues )
	{
		Warning( "Could not load the crosshair set '%s'\n", pszName );
		return false;
	}

	// Image paths can't be looked up with FindKey, which splits them at slashes
	FOR_EACH_TRUE_SUBKEY( pKeyValues, pImageKey )
	{
		if ( !pImageKey->GetFirstValue() || !AddImage( pImageKey->GetName() ) )
			continue;

		FOR_EACH_VALUE( pImageKey, pValue )
		{
			SCrosshairEntry &entry = m_vecEntries[ m_vecEntries.AddToTail() ];
			entry.m_nItemIndex = -1;
			entry.m_nImage = m_vecImages.Count() - 1;
			entry.m_flScale = pValue->GetFloat();
			if ( !IsFinite( entry.m_flScale ) )
			{
				entry.m_flScale = 0.f;
			}

			const char *pszMatch = pValue->GetName();
			if ( !V_strcmp( pszMatch, "*" ) )
			{
				entry.m_eMatch = SCrosshairEntry::EMatch::Any;
			}
			else if ( V_isdigit( pszMatch[0] ) )
			{
				entry.m_eMatch = SCrosshairEntry::EMatch::ItemIndex;
				entry.m_nItemIndex = V_atoi( pszMatch );
			}
			else
			{
				entry.m_eMatch = SCrosshairEntry::EMatch::ItemClass;
				entry.m_strItemClass = pszMatch;
			}
		}
	}

	pKeyValues->deleteThis();

	if ( m_vecEntries.IsEmpty() )
	{
		Warning( "The crosshair set '%s' has no usable crosshairs\n", pszName );
		return false;
	}

	return true;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
const SCrosshairEntry *C_CrosshairSet::FindEntry( C_BaseCombatWeapon *pWeapon ) const
{
	int nItemIndex = -1;
	const char *pszItemClass = nullptr;

	if ( pWeapon )
	{
		pszItemClass = pWeapon->GetClassname();

		const CEconItemView *pItem = pWeapon->GetAttributeContainer()->GetItem();
		if ( pItem && pItem->IsValid() )
		{
			nItemIndex = pItem->GetItemDefIndex();

			// This can be more general than the entity's class, which depends on
			// the player's class for some items
			const GameItemDefinition_t *pItemDef = pItem->GetStaticData();
			if ( pItemDef && pItemDef->GetItemClass() )
			{
				pszItemClass = pItemDef->GetItemClass();
			}
		}
	}

	const SCrosshairEntry *pBest = nullptr;
	FOR_EACH_VEC( m_vecEntries, i )
	{
		const SCrosshairEntry &entry = m_vecEntries[i];

		// Later entries replace earlier ones that are as specific
		if ( pBest && entry.m_eMatch < pBest->m_eMatch )
			continue;

		if ( entry.m_eMatch == SCrosshairEntry::EMatch::ItemIndex && entry.m_nItemIndex != nItemIndex )
			continue;

		if ( entry.m_eMatch == SCrosshairEntry::EMatch::ItemClass && ( !pszItemClass || V_stricmp( entry.m_strItemClass, pszItemClass ) ) )
			continue;

		pBest = &entry;
	}

	return pBest;
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
static int SortSets( const SCrosshairSetInfo *pLeft, const SCrosshairSetInfo *pRight )
{
	bool bLeftDefault = TFCrosshair_IsDefaultSet( pLeft->m_strName );
	bool bRightDefault = TFCrosshair_IsDefaultSet( pRight->m_strName );
	if ( bLeftDefault != bRightDefault )
		return bLeftDefault ? -1 : 1;

	return V_stricmp( pLeft->m_strName, pRight->m_strName );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void TFCrosshair_ListSets( CUtlVector< SCrosshairSetInfo > &vecSets )
{
	vecSets.Purge();

	FileFindHandle_t hFind;
	for ( const char *pszFile = g_pFullFileSystem->FindFirstEx( CROSSHAIR_SET_DIR "/*.txt", "MOD", &hFind );
		  pszFile;
		  pszFile = g_pFullFileSystem->FindNext( hFind ) )
	{
		if ( g_pFullFileSystem->FindIsDirectory( hFind ) )
			continue;

		char szName[ MAX_PATH ];
		V_FileBase( pszFile, szName, sizeof( szName ) );

		// The same set can be found on several search paths
		bool bDuplicate = false;
		FOR_EACH_VEC( vecSets, i )
		{
			if ( !V_stricmp( vecSets[i].m_strName, szName ) )
			{
				bDuplicate = true;
				break;
			}
		}

		if ( bDuplicate )
			continue;

		KeyValues *pKeyValues = ReadSetFile( szName );
		if ( !pKeyValues )
			continue;

		SCrosshairSetInfo &info = vecSets[ vecSets.AddToTail() ];
		info.m_strName = szName;
		info.m_strLabel = pKeyValues->GetString( "name", szName );
		pKeyValues->deleteThis();
	}
	g_pFullFileSystem->FindClose( hFind );

	vecSets.Sort( SortSets );
}
