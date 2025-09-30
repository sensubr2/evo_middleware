// stdafx.h : include file for standard system include files,
// or project specific include files that are used frequently, but
// are changed infrequently
//

#pragma once


#define WIN32_LEAN_AND_MEAN		// Exclude rarely-used stuff from Windows headers

#define _CRT_SECURE_NO_DEPRECATE
#define _SCL_SECURE_NO_DEPRECATE


#define TFTP_DEBUG_ON 1



// TODO: reference additional headers your program requires here
#include <xtvfsapi.h>
#include <xporting.h>
#include <xtvhd.h>

#ifdef _MSC_VER

#include <WinSock2.h>

#undef SHRT_MAX
#undef USHRT_MAX
#undef INT_MAX

#include <memory.h>
#include <string.h>
#include <stdlib.h>

#define net_strncmp strncmp
#define O_memset memset
#define net_strcmp strcmp
#define net_strcpy strcpy
#define net_strlen strlen
#define net_timespec timeval

#define mhw_sendto		sendto
#define mhw_close		closesocket
#define mhw_socket		socket
#define mhw_recvfrom	recvfrom
#define mhw_ioctl(s, p, v)		ioctlsocket((s), (p), (u_long*)(v))

#define NET_EWOULDBLOCK EWOULDBLOCK
#define MHW_FIONREAD	FIONREAD

#define TFTP_printf(...) do {} while(0)

#else

#include <port/types.h>
#include <port/MhwNetError.h>
#include <port/mhwnettime.h>
#include <port/netfile.h>


#include <mhwsys/socket.h>
#include <mhwsys/ioctl.h>
#include <mhwsys/filio.h>

#include <mhwcore/netinet/in.h>

#include <util/net/MhwInet.h>

#ifdef TFTP_DEBUG_ON
#define TFTP_printf o_printf
#else
#define TFTP_printf(...) do {} while(0)
#endif


#endif /* _MSC_VER*/

#include <signal.h>
#include <stdio.h>
#include <errno.h>
#include <setjmp.h>
#include <string.h>

#undef ERROR
#include "tftp.h"
#include "tftpsubs.h"
#include "tftp_notify.h"


