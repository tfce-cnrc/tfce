//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================//

#ifndef ITEM_SELECTION_PANEL_H
#define ITEM_SELECTION_PANEL_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/EditablePanel.h"
#include "econ_controls.h"
#include "vgui_controls/ScrollableEditablePanel.h"
#include "base_loadout_panel.h"

constexpr int BACKPACK_SLOTS_PER_PAGE		= 50;
constexpr int BACKPACK_ROWS				= 5;
#define BACKPACK_COLUMNS			(BACKPACK_SLOTS_PER_PAGE / BACKPACK_ROWS)
#define BACKPACK_MAX_PAGES			(MAX_NUM_BACKPACK_SLOTS / BACKPACK_SLOTS_PER_PAGE)

class CItemModelPanel;

constexpr int SELECTION_DISPLAY_SLOTS_PER_PAGE	= 18;
constexpr int SELECTION_DISPLAY_ROWS				= 3;
#define SELECTION_DISPLAY_COLUMNS			(SELECTION_DISPLAY_SLOTS_PER_PAGE / SELECTION_DISPLAY_ROWS)

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
struct item_stack_type_t
{
	item_stack_type_t() : m_nDefIndex( INVALID_ITEM_DEF_INDEX ) { }
	item_stack_type_t( item_definition_index_t nDefIndex ) : m_nDefIndex( nDefIndex ) { }

	bool operator<( const item_stack_type_t& other ) const { return m_nDefIndex < other.m_nDefIndex; }
	bool operator==( const item_stack_type_t& other ) const { return m_nDefIndex == other.m_nDefIndex; }

	item_definition_index_t m_nDefIndex;
};

class CItemSelectionPanel : public CBaseLoadoutPanel
{
	DECLARE_CLASS_SIMPLE( CItemSelectionPanel, CBaseLoadoutPanel );
public:
	CItemSelectionPanel(Panel *parent);
	virtual ~CItemSelectionPanel();

	void ApplySchemeSettings( vgui::IScheme *pScheme ) override;
	void ApplySettings( KeyValues *inResourceData ) override;
	void PerformLayout( void ) override;
	void OnThink( void ) override;
	void OnCommand( const char *command ) override;
	void OnClose( void ) override;
	void SetVisible( bool bState ) override;
	virtual bool ShouldDeleteOnClose( void ) { return true; }
	void OnKeyCodePressed( vgui::KeyCode code ) OVERRIDE;
	void OnKeyCodeReleased( vgui::KeyCode code ) OVERRIDE;
	void OnKeyCodeTyped( vgui::KeyCode code) OVERRIDE;

	int	 GetNumItemPanels( void ) override { return m_bShowingEntireBackpack ? BACKPACK_SLOTS_PER_PAGE : SELECTION_DISPLAY_SLOTS_PER_PAGE; };
	virtual void PositionItemPanel( CItemModelPanel *pPanel, int iIndex );
	virtual bool AllowSelection( void ) { return true; }
	virtual bool AllowDragging( CItemModelPanel *panel ) { return false; }

	int	 GetNumSlotsPerPage( void ) OVERRIDE { return m_bShowingEntireBackpack ? BACKPACK_SLOTS_PER_PAGE : SELECTION_DISPLAY_SLOTS_PER_PAGE; }
	int	 GetNumColumns( void ) OVERRIDE { return m_bShowingEntireBackpack ? BACKPACK_COLUMNS : SELECTION_DISPLAY_COLUMNS; }
	int	 GetNumRows( void ) OVERRIDE { return m_bShowingEntireBackpack ? BACKPACK_ROWS : SELECTION_DISPLAY_ROWS; }
	int	 GetNumPages( void ) OVERRIDE;
	void SetCurrentPage( int nNewPage ) OVERRIDE;

	void		 UpdateModelPanels( void ) override;
	void ApplyKVsToItemPanels( void ) override;
	void CreateItemPanels( void ) override;

	void		 ShowDuplicateCounts( bool bShow ) { m_bShowDuplicates = bShow; }
	void		 UpdateDuplicateCounts( void );

	MESSAGE_FUNC_PTR( OnItemPanelMousePressed, "ItemPanelMousePressed", panel );
	MESSAGE_FUNC_PTR( OnItemPanelMouseReleased, "ItemPanelMouseReleased", panel );
	MESSAGE_FUNC_PARAMS( OnTextChanged, "TextChanged", data );

	// Derived panels need to override these with the custom selection behavior
	virtual const char *GetSchemeFile( void ) = 0;
	virtual bool ShouldItemPanelBeVisible( CItemModelPanel *pPanel, int iPanelIndex ) = 0;
	virtual void UpdateModelPanelsForSelection( void ) = 0;
	virtual const char *GetItemNotSelectableReason( const CEconItemView *pItem ) const = 0;

	virtual bool DisableItemSelectionFromGrayedOutPanels( void ) const { return false; }
	void NotifySelectionReturned( CItemModelPanel *pItemPanel );
	void SetCaller( Panel* pCaller ) { m_pCaller = pCaller; }

protected:
	void	PostMessageSelectionReturned( itemid_t ulItemID );

	bool							m_bShowingEntireBackpack;

	KeyValues						*m_pSelectionItemModelPanelKVs;
	KeyValues						*m_pDuplicateLabelKVs;
	CExButton						*m_pShowBackpack;
	CExButton						*m_pShowSelection;
	bool							m_bForceBackpack;

	CExButton						*m_pNextPageButton;
	CExButton						*m_pPrevPageButton;
	vgui::Label						*m_pCurPageLabel;
	vgui::Label						*m_pNoItemsInSelectionLabel;

	int								m_iItemsInSelection;

	bool							m_bShowDuplicates;
	CUtlVector<CExLabel*>			m_pDuplicateCountLabels;

	typedef CUtlMap< item_stack_type_t, int >	DuplicateCountsMap_t;
	DuplicateCountsMap_t			m_DuplicateCounts;		// A map of item def indices to item counts. Derived classes should fill this out.

	bool							m_bGotMousePressed;

	Panel				*m_pCaller;
	vgui::TextEntry		*m_pNameFilterTextEntry;
	CUtlVector<wchar_t>	m_wNameFilter;
	float				m_flFilterItemTime;
};

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
class CEquipSlotItemSelectionPanel : public CItemSelectionPanel
{
public:
	DECLARE_CLASS_SIMPLE( CEquipSlotItemSelectionPanel, CItemSelectionPanel );
public:
	CEquipSlotItemSelectionPanel(Panel *parent, int iClass, int iSlot);

	void	ApplySchemeSettings( vgui::IScheme *pScheme ) override;
	void	PerformLayout( void ) override;
	
	const char *GetSchemeFile( void ) override { return "Resource/UI/ItemSelectionPanel.res"; }
	bool	ShouldItemPanelBeVisible( CItemModelPanel *pPanel, int iPanelIndex ) override;
	void	UpdateModelPanelsForSelection( void ) override;
	const char *GetItemNotSelectableReason( const CEconItemView *pItem ) const override;

	bool	DisableItemSelectionFromGrayedOutPanels( void ) const override { return true; }

	void			OnBackPressed();

protected:
	int								m_iClass;		// Class of the player we're selecting an item for
	int								m_iSlot;		// Slot on the player that we're selecting an item for

	itemid_t						m_iCurrentItemID;

	vgui::Label						*m_pWeaponLabel;
};

//-----------------------------------------------------------------------------
// Purpose: Selection panel that uses an Item Criteria block to do selection
//-----------------------------------------------------------------------------
class CItemCriteriaSelectionPanel : public CItemSelectionPanel
{
	DECLARE_CLASS_SIMPLE( CItemCriteriaSelectionPanel, CItemSelectionPanel );
public:
	CItemCriteriaSelectionPanel(Panel *parent, const CItemSelectionCriteria *pCriteria, itemid_t pExceptions[] = nullptr, int iNumExceptions = 0 );

	void	ApplySchemeSettings( vgui::IScheme *pScheme ) override;
	void			UpdateExceptions( itemid_t pExceptions[], int iNumExceptions );

	const char *GetSchemeFile( void ) override { return "Resource/UI/ItemSelectionPanel.res"; }
	bool	ShouldItemPanelBeVisible( CItemModelPanel *pPanel, int iPanelIndex ) override;
	void	UpdateModelPanelsForSelection( void ) override;
	const char *GetItemNotSelectableReason( const CEconItemView *pItem ) const override;

protected:
	const CItemSelectionCriteria	*m_pCriteria;
	CUtlVector<itemid_t>			m_Exceptions;
};

//-----------------------------------------------------------------------------
// Purpose: Selection panel for crafting
//-----------------------------------------------------------------------------
class CCraftingItemSelectionPanel : public CItemCriteriaSelectionPanel
{
	DECLARE_CLASS_SIMPLE( CCraftingItemSelectionPanel, CItemCriteriaSelectionPanel );
public:
	CCraftingItemSelectionPanel(Panel *parent );

	const char *GetItemNotSelectableReason( const CEconItemView *pItem ) const override;
	bool	ShouldDeleteOnClose( void ) override { return false; }

	void			UpdateOnShow( const CItemSelectionCriteria *pCriteria, bool bForceBackpack, itemid_t pExceptions[] = nullptr, int iNumExceptions = 0 );
};

#endif // ITEM_SELECTION_PANEL_H
