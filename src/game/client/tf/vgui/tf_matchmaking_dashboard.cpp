//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose:
//
//=============================================================================//


#include "cbase.h"
#include "tf_matchmaking_dashboard.h"
#include "tf_matchmaking_dashboard_parent_manager.h"

using namespace vgui;

CDashboardSingletonManager& GetDashboardPanel()
{
	static CDashboardSingletonManager s_manager;
	return s_manager;
}

CDashboardSingletonManager::CDashboardSingletonManager()
{
	memset( m_pFnCreation, NULL, sizeof( m_pFnCreation ) );
	memset( m_pPanels, NULL, sizeof( m_pPanels ) );
}

Panel* CDashboardSingletonManager::GetPanel( EMMDashboadSidePanel ePanel )
{
	// Needs to be a function to make the panel
	Assert( m_pFnCreation[ ePanel ] );

	if ( !m_pPanels[ ePanel ] && m_pFnCreation[ ePanel ] )
	{
		m_pPanels[ ePanel ] = (*m_pFnCreation[ ePanel ])();
		GetMMDashboardParentManager()->AddPanel( m_pPanels[ ePanel ] );
	}

	// Need to have made the panel
	Assert( m_pPanels[ ePanel ] );
	return m_pPanels[ ePanel ];
}

void CDashboardSingletonManager::RegisterFnForSingleton( EMMDashboadSidePanel ePanel, pFnPanelCreationFunc pFn )
{
	// We shouldn't be overwriting a function ptr!
	Assert( m_pFnCreation[ ePanel ] == NULL );
	m_pFnCreation[ ePanel ] = pFn;
}

void CDashboardSingletonManager::RecreateAll()
{
	for( int i=0; i < k_ePanelCount; ++i )
	{
		if ( m_pPanels[ i ] )
		{
			GetMMDashboardParentManager()->RemovePanel( m_pPanels[ i ] );
			m_pPanels[ i ]->MarkForDeletion();
			m_pPanels[ i ] = nullptr;
			GetPanel( (EMMDashboadSidePanel)i );
		}
	}
}
