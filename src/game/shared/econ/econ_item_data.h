//=============================================================================
//
// Purpose: Protobuf messages used to store item data and attribute values
//
//=============================================================================

#ifndef ECON_ITEM_DATA_H
#define ECON_ITEM_DATA_H
#ifdef _WIN32
#pragma once
#endif

// Protobuf headers interfere with the valve min/max/malloc overrides, so wrap the include.
#include <tier0/valve_minmax_off.h>

#include "econ_item_data.pb.h"

#include <tier0/valve_minmax_on.h>

#endif // ECON_ITEM_DATA_H
