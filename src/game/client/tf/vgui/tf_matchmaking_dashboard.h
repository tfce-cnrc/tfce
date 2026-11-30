//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef TF_MATCHMAKING_DASHBOARD_H
#define TF_MATCHMAKING_DASHBOARD_H
#ifdef _WIN32
#pragma once
#endif

#include <vgui_controls/Panel.h>

enum EMMDashboadSidePanel
{
	k_eExplanations = 0,
	k_ePanelCount,
};


//-----------------------------------------------------------------------------
// Purpose: Owns and holds all of the dashboard singleton panels
//-----------------------------------------------------------------------------
class CDashboardSingletonManager
{
public:
	CDashboardSingletonManager();

	typedef vgui::Panel* (*pFnPanelCreationFunc)();
	void RegisterFnForSingleton( EMMDashboadSidePanel ePanel, pFnPanelCreationFunc );

	vgui::Panel* GetPanel( EMMDashboadSidePanel ePanel );
	template< typename T >
	T* GetTypedPanel( EMMDashboadSidePanel ePanel ) 
	{
		return assert_cast< T* >( GetPanel( ePanel ) );
	}

	void RecreateAll();

private:

	pFnPanelCreationFunc m_pFnCreation[ k_ePanelCount ];
	vgui::Panel* m_pPanels[ k_ePanelCount ];
};

CDashboardSingletonManager& GetDashboardPanel();

// Used to register a functiom for the creation of a dashboard panel
class CDashboardSingletonPanelCreationFunc
{
public:
	CDashboardSingletonPanelCreationFunc( CDashboardSingletonManager::pFnPanelCreationFunc func, EMMDashboadSidePanel eType ) { GetDashboardPanel().RegisterFnForSingleton( eType, func ); }
};
#define REGISTER_FUNC_FOR_DASHBOARD_PANEL_TYPE( func, type ) CDashboardSingletonPanelCreationFunc g_##type##CreationFunc( func, type );

#endif // TF_MATCHMAKING_DASHBOARD_H
