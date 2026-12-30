/* M1: minimal MSVC <crtdefs.h> shim for PowerPC/newlib. */
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include <errno.h>
#include "msvc_crt_compat.h"
#ifndef _SIZE_T_DEFINED
#define _SIZE_T_DEFINED
#endif
