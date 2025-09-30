// stdafx.h : include file for standard system include files,
// or project specific include files that are used frequently, but
// are changed infrequently
//

#pragma once


#define WIN32_LEAN_AND_MEAN		// Exclude rarely-used stuff from Windows headers

#include "XTVFSAdapter.h"

#define _CRT_SECURE_NO_DEPRECATE 1

#define bool obull
#define class oclass
#define private oprivate
#define new onew
#undef IN
#undef OUT
#define u_int64 ou_int64

#ifdef __cplusplus
extern "C" {
#endif

#include <xporting.h>
#include <opentvx.h>
#include <xtv1_037.h>
#include <xtvser_common.h>
#include <xinfo.h>
#include <ctlg.h>

#ifdef __cplusplus
}
#endif

#undef u_int64
#undef new
#undef private
#undef class
#undef bool

#define OVERRIDE_STD_CALLS
#include "posix_xtvfs.h"

// TODO: reference additional headers your program requires here
