
#include "econ_item_tools.h"

//---------------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------------
class CEconTool_TFSpellbookPage : public IEconTool
{
public:
	CEconTool_TFSpellbookPage( const char *pszTypeName, item_capabilities_t unCapabilities )
		: IEconTool( pszTypeName, nullptr, nullptr, unCapabilities ) 
	{
		//
	}

#ifdef CLIENT_DLL
	bool ShouldDisplayAsUseableOnItemsInArmory() const override { return false; }

#endif // CLIENT_DLL
};

//---------------------------------------------------------------------------------------
// Purpose:
//---------------------------------------------------------------------------------------
class CEconTool_TFEventEnableHalloween : public IEconTool
{
public:
	CEconTool_TFEventEnableHalloween( const char *pszTypeName, const char *pszUseString ) : IEconTool( pszTypeName, pszUseString, nullptr, ITEM_CAP_NONE ) { }

};