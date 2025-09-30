// stdafx.h : include file for standard system include files,
// or project specific include files that are used frequently, but
// are changed infrequently
//

#pragma once


#define WIN32_LEAN_AND_MEAN		// Exclude rarely-used stuff from Windows headers



// TODO: reference additional headers your program requires here


#ifdef __cplusplus
extern "C" {
#endif

#ifdef _MSC_VER

#define _CRT_SECURE_NO_DEPRECATE 1
#include <winsock2.h>
#include <stdio.h>


#else

#include <port\types.h>
#include <port\MhwEndian.h>
#include <port\MhwNetError.h> 
#include <port\netfile.h>
#include <port\os_dep.h>
#include <xporting.h>

#include <mhwsys\socket.h>
#include <mhwsys\select.h>
#include <mhwsys\filio.h>
#include <mhwcore\netinet\in.h>
#include <util\net\MhwInet.h>

#define bool obull
#define class oclass
#define private oprivate
#define new onew

#include <opentvx.h>

#undef new
#undef private
#undef class
#undef bool


#define fd_set mhwfd_set
#define socket mhw_socket
#define connect mhw_connect
#define bind mhw_bind
#define select mhw_select
#define recv NetRead
#define send NetWrite
#define closesocket(s) mhw_close(s)
#define FD_SET MHWFD_SET
#define FD_ISSET MHWFD_ISSET
#define FD_ZERO MHWFD_ZERO
#define timeval net_timeval
#define ioctlsocket(s, op, d) mhw_ioctl((s), (op), (char*)(d))
#define FIONBIO MHW_FIONBIO 

#define memset o_memset
#define strlen o_strlen
#define strcpy o_strcpy

#define sprintf o_sprintf
#define Sleep(ms)  X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec() * ms / 1000)

#endif /* #ifdef _MSC_VER */

#ifdef __cplusplus
}
#endif


#include "xar_porting.h"
#include "encoding.h"
#include "message.h"
#include "msgformat.h"
#include "messaging.h"
#include "propbag.h"
#include "messageprinter.h"

