/* M1: minimal <unknwn.h> shim. COM interfaces are declared locally by the
 * Gamebryo headers; the Wii build does not implement COM. */
#pragma once
#include "windows.h"
#include "guiddef.h"
#ifndef interface
#define interface struct
#endif
