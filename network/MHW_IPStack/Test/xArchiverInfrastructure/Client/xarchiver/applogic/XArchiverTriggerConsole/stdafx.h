// stdafx.h : include file for standard system include files,
// or project specific include files that are used frequently, but
// are changed infrequently
//

#pragma once
#define WIN32
#define _CONSOLE
#define WIN32_LEAN_AND_MEAN		// Exclude rarely-used stuff from Windows headers
#define _CRT_SECURE_NO_DEPRECATE 
#define _SCL_SECURE_NO_DEPRECATE
#include <vld.h>
#include <winsock2.h>

#undef IN
#undef OUT
#define BMOCK_CONSOLE_MODE
#include <bmock/bmock.hpp>
#include <boost/program_options.hpp>

#include <stdio.h>
#include <iostream>
#include <messaging.h>
#include <xarch_config.h>

#define bool obull
#define class oclass
#define private oprivate
#define new onew
#define u_int64 ou_int64

#undef HIWORD
#undef LOWORD
#undef HIBYTE
#undef LOBYTE
#undef FILE_READ_DATA
#undef FILE_WRITE_DATA
#undef DI_MASK
#undef ERROR

#ifdef __cplusplus
extern "C" {
#endif

#include <xporting.h>
#include <opentvx.h>
#include <xtv1_037.h>
#include <xtvser_common.h>
#include <xinfo.h>
#include <ctlg.h>
#include <xtvhd.h>


#ifdef __cplusplus
}
#endif

#undef u_int64
#undef new
#undef private
#undef class
#undef bool

#include "pscadapter.h"
#include "XTVFSAdapter.h"
#include "xarcApi.h"
#include <xar_porting.h>

extern void set_options(int argc, char * argv[]);

// TODO: reference additional headers your program requires here
