/* syshdrs.h
 *
 * Copyright (c) 1996-2004 Mike Gleason, NcFTP Software.
 * All rights reserved.
 *
 */
#include "aconfig_ghs.h"

#if (defined(WIN32) || defined(_WINDOWS)) && !defined(__CYGWIN__)
#	pragma once
#	pragma warning(disable : 4127)	// warning C4127: conditional expression is constant
#	pragma warning(disable : 4100)	// warning C4100: 'lpReserved' : unreferenced formal parameter
#	pragma warning(disable : 4514)	// warning C4514: unreferenced inline function has been removed
#	pragma warning(disable : 4115)	// warning C4115: '_RPC_ASYNC_STATE' : named type definition in parentheses
#	pragma warning(disable : 4201)	// warning C4201: nonstandard extension used : nameless struct/union
#	pragma warning(disable : 4214)	// warning C4214: nonstandard extension used : bit field types other than int
#	pragma warning(disable : 4115)	// warning C4115: 'IRpcStubBuffer' : named type definition in parentheses
#	define WINVER 0x0400
#	define _WIN32_WINNT 0x0400
#	include <windows.h>
#	include <sys/types.h>
#	include <errno.h>
#	include <stdio.h>
#	include <string.h>
#	include <stddef.h>
#	include <stdlib.h>
#	include <ctype.h>
#	include <stdarg.h>
#	define strcasecmp stricmp
#	define strncasecmp strnicmp
#	define HAVE_STRDUP 1
#else /* ---------------------------- UNIX ---------------------------- */
/*#	if defined(HAVE_CONFIG_H)
#		include <config.h>
#	endif
#	if defined(AIX) || defined(_AIX) || defined(__HOS_AIX__)
#		define _ALL_SOURCE 1
#	endif
#	ifdef HAVE_UNISTD_H
#		include <unistd.h>
#	endif
#	include <sys/types.h>
#	include <errno.h>
#	include <stdio.h>
#	include <string.h>
#	ifdef HAVE_STRINGS_H
#		include <strings.h>
#	endif
#	include <stddef.h>
#	include <stdlib.h>
#	include <ctype.h>
#	include <stdarg.h>*/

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

#endif /* ---------------------------- UNIX ---------------------------- */

#include "DStrInternal.h"
#include "Strn.h"

#ifndef HAVE_STRDUP
extern char *strdup(const char *const src);
#endif

/* eof */
