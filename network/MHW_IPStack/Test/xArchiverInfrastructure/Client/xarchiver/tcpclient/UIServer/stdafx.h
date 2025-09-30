// stdafx.h : include file for standard system include files,
// or project specific include files that are used frequently, but
// are changed infrequently
//

#pragma once


#define WIN32_LEAN_AND_MEAN		// Exclude rarely-used stuff from Windows headers


#ifdef __cplusplus
extern "C" {
#endif

#define o_printf printf


#ifdef __cplusplus
}
#endif
/*
#ifdef _SURPRESS_OUTPUT
#define o_printf_debug(...)
#else
#define o_printf_debug o_printf
#endif
*/


#include "config.h"

#include "UIServer.h"

