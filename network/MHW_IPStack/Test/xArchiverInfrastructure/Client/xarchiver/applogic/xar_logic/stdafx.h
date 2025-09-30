// stdafx.h : include file for standard system include files,
// or project specific include files that are used frequently, but
// are changed infrequently
//

#pragma once


#define WIN32_LEAN_AND_MEAN		// Exclude rarely-used stuff from Windows headers

// TODO: reference additional headers your program requires here

#ifdef _MSC_VER

#define _CRT_SECURE_NO_DEPRECATE 1
#include <winsock2.h>
#include <stdio.h>

#else /* _MSC_VER */

#ifdef __cplusplus
extern "C" {
#endif

#define bool obull
#define class oclass
#define private oprivate
#define new onew
#define u_int64 ou_int64

#undef IN
#undef OUT

#include <port\types.h>
#include <mhwsys\socket.h>
#include <mhwcore\netinet\in.h>

#undef u_int64
#undef new
#undef private
#undef class
#undef bool

#define Sleep(x)
#define printf o_printf
#define _strnicmp o_strncmp
//#define strstr o_strstr

#ifdef __cplusplus
}
#endif

#endif /* _MSC_VER */


#define bool obull
#define class oclass
#define private oprivate
#define new onew
#define u_int64 ou_int64

#undef IN
#undef OUT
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

#include <xarch_config.h>
#include <xar_porting.h>
#include <tftp_hpa.h>
#include <messaging.h>
#include "messageSM.h"
#include "uploadModel.h"
#include "uploadView.h"
#include "xarController.h"
#include "uploadController.h"
#include "downloadController.h"
#include "upRequestController.h"
#include "xarRunner.h"
#include "xarcApi.h"
#include "pscAdapter.h"
#include "XTVFSAdapter.h"
#include "TFTPAdapter.h"
#include "TransferMonitor.h"

#include "IFileTransfer.h"
#include "TcpFileTransfer.h"
#include "pscadapter.h"

#ifdef _MSC_VER

#define o_printf printf

#endif

#define OVERRIDE_STD_CALLS
#include "posix_xtvfs.h"
