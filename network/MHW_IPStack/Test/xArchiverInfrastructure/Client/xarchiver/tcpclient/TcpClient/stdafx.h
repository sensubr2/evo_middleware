// stdafx.h : include file for standard system include files,
// or project specific include files that are used frequently, but
// are changed infrequently
//
#pragma once

#define WIN32_LEAN_AND_MEAN		// Exclude rarely-used stuff from Windows headers

#ifdef __cplusplus
extern "C" {
#endif

//#undef USE_STD_IO //M.S
#ifdef USE_STD_IO
#include <io.h>

/*#define open	 PREFIX(open)
#define read	 PREFIX(read)
#define write    PREFIX(write)
#define lseek    PREFIX(lseek)*/

#else
#define _open	 xar_open
#define _read	 xar_read
#define _write   xar_write
#define _lseek   xar_lseek
#define _close   xar_close
#define _tell    xar_tell

#include <posix_xtvfs.h>
#include <XTVFSAdapter.h>
#endif

#ifdef _MSC_VER

#define o_printf printf

#define tFileHandle int

#else

#define o_printf printf

//#define bool obull
//#define class oclass
//#define private oprivate
//#define new onew
//#define u_int64 ou_int64
//
////#include <opentvx.h>
//
//#undef u_int64
//#undef new
//#undef private
//#undef class
//#undef bool

#define Sleep(ms)  X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec() * ms / 1000)
//#define GetMSeconds X_NDS_OS_Get_Time_In_Mseconds(void);

#endif

#ifdef __cplusplus
	}
#endif

#ifdef _SURPRESS_OUTPUT
#define o_printf_debug(...)
#else
#define o_printf_debug o_printf
#endif


#include "config.h"
//#include "xArchiverSocketPort.h"

#include "TcpFileTransfer.h"
#include "Utils.h"
#include "TcpUtils.h"

// TODO: reference additional headers your program requires here
