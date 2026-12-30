/* M1: game sources include <xmmintrin.h> directly. On PowerPC the SSE
 * intrinsics are provided as scalar fallbacks by x86_intrinsics_compat.h. */
#pragma once
#include "x86_intrinsics_compat.h"
