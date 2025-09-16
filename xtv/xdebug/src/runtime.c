/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: This file implements the RUNTIME control of XDEBUG

  ===========================================================================

  \*****************************************************************************/

#define _XDEBUG_H_

/*****************************************************************************\
  \Include files
  \*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <stdlib.h>

/* project include files */
#include "xtvtypes.h"
#include "xdebug_ng.h"
#include "xsnprintf.h"

#if !defined(XDEBUG_STANDALONE)
#include "xtvser_common.h"
#endif											 /* !XDEBUG_STANDALONE */

#include "xporting.h"
#include "general.h"
#if !defined(XDEBUG_STANDALONE)
#include "xtv1_037.h"
#endif											 /* !XDEBUG_STANDALONE */

#ifdef PDM_CONFIG_DEBUG_ON
#include "pdmapi.h"
#endif
#ifdef XDEBUG_CONFIG_NETWORKING_CALLBACK
#include "xdebug-server.h"
#endif											 /* XDEBUG_CONFIG_NETWORKING_CALLBACK */

#ifdef XDEBUG_CONFIG_NETWORKING
#if defined(XDEBUG_CONFIG_NETWORKING_MHW)
/*lint -save -e* *//* External headers */
#include "port/types.h"
#include "mhwsys/socket.h"
#include "mhwsys/filio.h"
#include "mhwcore/netinet/in.h"
#include "port/MhwEndian.h"
#include "port/netfile.h"
#include "util/net/MhwInet.h"
/* Fix warning in the IP Stack */
#ifdef __STDC__
#undef __STDC__
#endif
/* End Ugly Fix */

#include "port/os_dep.h"
#include "port/MhwNetError.h"
#include "MhwDHCPApi.h"
extern void     NetStartUp(int something, int something_else);
extern int      attach_ethernet_interface(void *dunno);
extern int      startup_ethernet_interface(char *ip_address, char *host_mask, char *netmask, char *gateway);
/*lint -restore */
#elif defined(XDEBUG_CONFIG_NETWORKING_OPENTV)
/* Broken */
/*lint -save -e* *//* External headers */
#include "otxxsocket.h"
/*lint -restore */

#elif defined(XDEBUG_CONFIG_NETWORKING_VXWORKS)
/*lint -save -e* *//* External headers */
#include "sys/times.h"
#include "selectLib.h"
#include "net/inet.h"
#include "socket.h"
#include "filio.h"
#include "netinet/in.h"
#include "sockLib.h"
#include "errno.h"

/*lint -restore */
#elif defined(XDEBUG_CONFIG_NETWORKING_LINUX)
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <arpa/inet.h>
#include <signal.h>

#endif

#endif											 /* XDEBUG_CONFIG_NETWORKING */

/*****************************************************************************\
  \Definitions
  \*****************************************************************************/

XDEBUG_DEFINE_FILE("runtime.c", XDBG)
#if 0 /* Reset indentation from the macros above */
;
#endif
#if defined(XDEBUG_STANDALONE)
#undef XTV_VERSION_NUMBER
#endif
/*FIXME remove after OCP is ready */
XULONG          XDEBUG_API_group_mask = 0u;

#define	COMPILED_TYPE_IS_UNKNOWN	0x00u
#define	COMPILED_AS_PRODUCT		    0x01u
#define	COMPILED_WITH_NONDEBUG	0x02u
#define	COMPILED_WITH_DEBUG		    0x04u
#define	COMPILED_TYPE_IS_FLD	    0x08u

/* IP Porting */
#ifdef XDEBUG_CONFIG_NETWORKING
#ifdef XDEBUG_CONFIG_NETWORKING_OPENTV
#define SOCKET  o_sock_socket
#define OPEN o_sock_open
#define RECVFROM(s,d,l,u,t,tl) o_sock_recvfrom(s,d,l,t,tl)
#define SENDTO(s,d,l,u,t,tl) o_sock_sendto(s,d,l,t,tl)
#define CLOSE o_sock_close
#define SETSOCKOPT o_sock_setsockopt
#define BIND o_sock_bind
#define SOL_SOCKET O_SOCK_LEVEL_SOL_SOCKET
#define TIMEDOUT O_ETIMEDOUT
#define INADDR_ANY O_INADDR_ANY
#define FD_SET_TYPE o_ebn_fd_set
/*FD_ZERO already defined, not wrapped because I can't think of a logical wrapper name */
/*FD_SET already defined, not wrapped because I can't think of a logical wrapper name */
#define SEND_TCP_FLAGS 0
#define TIMEVAL IDontKnow

#elif defined(XDEBUG_CONFIG_NETWORKING_VXWORKS)
#define SOCKET  socket
#define OPEN open
#define RECVFROM recvfrom
#define SENDTO(s,d,l,u,t,tl) sendto(s,(caddr_t) d,(int) l,(int) u,t,(int) tl)
#define CLOSE close
#define SETSOCKOPT(s,l,on,ov,le) setsockopt(s,l,on,(char *) ov,le)
#define BIND(s,a,l) bind(s,(struct sockaddr *) a,l)
/*SOL_SOCKET already defined, not wrapped because I can't think of a logical wrapper name */
#define TIMEDOUT ETIMEDOUT
/*INADDR_ANY already defined, not wrapped because I can't think of a logical wrapper name */
#define FD_SET_TYPE fd_set
/*FD_ZERO already defined, not wrapped because I can't think of a logical wrapper name */
/*FD_SET already defined, not wrapped because I can't think of a logical wrapper name */
#define TIMEVAL timeval
#define SELECT select
#define CONNECT connect
#define SEND send
/* EPIPE already defined */
/* ENOTCONN  already defined */
#define SEND_TCP_FLAGS 0

#elif defined(XDEBUG_CONFIG_NETWORKING_MHW)
#define SOCKET mhw_socket
#define OPEN mhw_open
#define RECVFROM(s,d,l,u,t,tl) mhw_recvfrom(s,d,l,u,t,tl)
#define SENDTO(s,d,l,u,t,tl) mhw_sendto(s,d,(net_size_t) l,u,t,(unsigned int) tl)
#define CLOSE mhw_close
#define SETSOCKOPT mhw_setsockopt
#define BIND mhw_bind
/* SOL_SOCKET already defined */
#define TIMEDOUT NET_ETIMEDOUT
/*INADDR_ANY already defined, not wrapped because I can't think of a logical wrapper name */
#define FD_SET_TYPE mhwfd_set
#define FD_ZERO MHWFD_ZERO
#define FD_SET MHWFD_SET
#define TIMEVAL net_timeval
#define SELECT mhw_select
#define CONNECT mhw_connect
#define SEND(fd,d,l,f) NetWrite(fd,d,(unsigned int)l,f)
#define EPIPE -NET_EPIPE
#define ENOTCONN -NET_ENOTCONN
#define SEND_TCP_FLAGS 0

#elif defined(XDEBUG_CONFIG_NETWORKING_LINUX)
#define SOCKET  socket
#define OPEN open
#define RECVFROM recvfrom
#define SENDTO sendto
#define CLOSE close
#define SETSOCKOPT setsockopt
#define BIND bind
/*SOL_SOCKET already defined, not wrapped because I can't think of a logical wrapper name */
#define TIMEDOUT ETIMEDOUT
/*INADDR_ANY already defined, not wrapped because I can't think of a logical wrapper name */
#define FD_SET_TYPE fd_set
/*FD_ZERO already defined, not wrapped because I can't think of a logical wrapper name */
/*FD_SET already defined, not wrapped because I can't think of a logical wrapper name */
#define TIMEVAL timeval
#define SELECT select
#define CONNECT connect
#define SEND send
/* EPIPE already defined */
/* ENOTCONN  already defined */
#define SEND_TCP_FLAGS MSG_NOSIGNAL

#endif

/* Default Ports */
/* 1000 + D,B,G on the telephone */
#define DBG_SRC_PORT 1324u
/* TFTP on the telephone (8,7,8,3) */
#define TFTP_SRC_PORT 8783u
/* XDBG on the telephone */
#define MENU_DST_PORT 9324u
#endif

/*****************************************************************************\
  \Variables
  \*****************************************************************************/
#ifdef XDEBUG_CONFIG_SSP_SUPPORT
extern const char * _what_string;
#endif /* XDEBUG_CONFIG_SSP_SUPPORT */
#ifdef XTVSER_CONFIG_MS_ON
extern const char * MS_VersionString;
#endif /* XTVSER_CONFIG_MS_ON */
#ifdef XTVSER_CONFIG_PDM_ON
extern const char * PDM_VersionString;
#endif /* XTVSER_CONFIG_PDM_ON */

#if defined(XDEBUG_LEVEL_FATAL_ENABLED)					 /* debug code needs to be generated */

#ifdef XDEBUG_CONFIG_NETWORKING
XBOOL           UDP_Initialized;
/* IP Addresses */
#ifndef XDEBUG_CONFIG_DEFAULT_IP
#define XDEBUG_CONFIG_DEFAULT_IP ""
#endif											 /* XDEBUG_CONFIG_DEFAULT_IP */
#ifndef XDEBUG_CONFIG_DEFAULT_NETMASK
#define XDEBUG_CONFIG_DEFAULT_NETMASK ""
#endif											 /* XDEBUG_CONFIG_DEFAULT_NETMASK */
#ifndef XDEBUG_CONFIG_DEFAULT_GATEWAY
#define XDEBUG_CONFIG_DEFAULT_GATEWAY ""
#endif											 /* XDEBUG_CONFIG_DEFAULT_GATEWAY */
#ifndef XDEBUG_CONFIG_DEFAULT_TARGET
#define XDEBUG_CONFIG_DEFAULT_TARGET ""
#endif											 /* XDEBUG_CONFIG_DEFAULT_TARGET */
#ifndef XDEBUG_CONFIG_DEFAULT_UDP_PORT
#define XDEBUG_CONFIG_DEFAULT_UDP_PORT ""
#endif											 /* XDEBUG_CONFIG_DEFAULT_UDP_PORT */
#ifndef XDEBUG_CONFIG_DEFAULT_TCP_PORT
#define XDEBUG_CONFIG_DEFAULT_TCP_PORT ""
#endif											 /* XDEBUG_CONFIG_DEFAULT_TCP_PORT */

char            ip_address[17] = XDEBUG_CONFIG_DEFAULT_IP;
char            netmask[17] = XDEBUG_CONFIG_DEFAULT_NETMASK;
char            gateway[17] = XDEBUG_CONFIG_DEFAULT_GATEWAY;
char            target[17] = XDEBUG_CONFIG_DEFAULT_TARGET;
char            dbg_udp_port_str[17] = XDEBUG_CONFIG_DEFAULT_UDP_PORT;
char            dbg_tcp_port_str[17] = XDEBUG_CONFIG_DEFAULT_TCP_PORT;
#endif											 /* XDEBUG_CONFIG_NETWORKING */

#ifndef MASK_TYPE
#define MASK_TYPE 3u
#endif
/* The various levels. This is also used by the EPG for the menu system */
GROUP_TYPE      XDEBUG_levels[XDEBUG_MAX_LEVELS] = {
	{MASK_TYPE, 0u, "FTL"},
	{MASK_TYPE, 0u, "ERR"},
	{MASK_TYPE, 0u, "WRN"},
	{MASK_TYPE, 0u, "CTN"},
	{MASK_TYPE, 0u, "MIL"},
	{MASK_TYPE, 0u, "LOW"},
	{MASK_TYPE, 0u, "HI "},
	{MASK_TYPE, 0u, "OLD"},
	{MASK_TYPE, 0u, "MSG"},
	{MASK_TYPE, 0u, "API"},
	{MASK_TYPE, 0u, "EAPI"},
	{MASK_TYPE, 0u, "EVN"},
	{MASK_TYPE, 0u, "DEV"},
};

char            D2DFileName[FILE_MAX][23];	/* "8.3: 12345678" */

/* Variables that will cache data from the flags */
/* Which debug levels to be output */
XULONG          XDEBUG_API_level_flags_mask = XDEBUG_LEVEL_ERROR_GROUP | XDEBUG_BIT_ID(XDEBUG_LEVEL_MILESTONE);
/* Which components output debug */
LARGE_BITMASK   XDEBUG_API_group_mask_large;
LARGE_BITMASK   XDEBUG_API_level_mask_large[16];	/* 16 possible levels */
/* Do we output errors for components whose debug is disabled */
XUCHAR          XDEBUG_API_enable_errors = (XUCHAR) XDEBUG_LEVEL_ERROR_GROUP;

#if !defined(XTV_VERSION_NUMBER) || defined(XTVSER_CONFIG_MW_MI_SLAVE)
/* If we have no PSC, then this is a fairly useless option ... */
int             RB_time_before_split;
#endif

const char     *STB_SW_Version;

/*****************************************************************************\
  \Functions prototypes
  \*****************************************************************************/
#endif											 /* XDEBUG_FLD_COMPILE_LEVEL* */

/* These have to be outside of the ifdef */
extern char    *XTV_VER_VersionName(void);
extern char    *NDS_XTVSER_VersionName(void);

/* Store information (name, version, compile leve) for each component */
XDEBUG_COMPONENT XDEBUG_component[XDEBUG_MAX_COMPONENT];

#if defined(XDEBUG_LEVEL_FATAL_ENABLED)					 /* debug code needs to be generated */

/* Display a listing of all files -- defined in xtvfs_api/src/dir.c */
extern void     dir(char *root, char *PATTERN);
static void     Load_Version_Strings(void);
static void     Register_Stubs(void);
static void     Reserve_Stubs(void);

#if defined(XDEBUG_CONFIG_READ_D2D)
static void     Read_D2D_File(XULONG file, XULONG pos, const XI64 * offset, XULONG lines);
#endif

#if (!defined(XDEBUG_STANDALONE) || defined(XDEBUG_STANDALONE_WITH_FS)) && !defined(XTVSER_CONFIG_MW_MI_SLAVE)
static XSTATUS  GetFileName(XUCHAR idx, char *name);
#endif

#ifdef XDEBUG_CONFIG_SCRAMBLE
static void     ScrambleMemory(XBOOL full);
#endif

#ifdef XDEBUG_CONFIG_NETWORKING
PRVFUNC int     sendall(int sock, char *buf, int *len);
PRVFUNC XSTATUS Init_IP(void);
PRVFUNC void    Release_DHCP(void);
PRVFUNC void    Refresh_DHCP(void);
PRVFUNC void    Flush_TFTP(void);
#ifdef XDEBUG_CONFIG_NETWORKING_MENU
#include "xdebug_osd.h"
PRVFUNC void    translate_key_to_xdebug(char c, XUSHORT * key);
#endif											 /* XDEBUG_CONFIG_NETWORKING_MENU */
#endif											 /* XDEBUG_CONFIG_NETWORKING */

#ifndef XDEBUG_STANDALONE
static void     PrintCharacters(XUCHAR low, XUCHAR high);
#endif /* XDEBUG_STANDALONE */

/*****************************************************************************\
  \Functions bodies
  \*****************************************************************************/

/*===========================================================================*/
void XDEBUG_Print_Version(void)
{
	unsigned int    i;
	XDEBUG_DEFINE_FUNC(XDEBUG_Print_Version)
		;

	/* Don't put the full LQ-Q350 header, since it's too long */
	XDEBUG_MILESTONE_0(XDEBUG_LABU_MSG_FLAG | XDEBUG_NO_STACK_CK_FLAG | XDEBUG_RAW_MSG_FLAG, "VERS: Known Components\r\n");

	for (i = 0u; i < XDEBUG_MAX_COMPONENT; i++) {
#ifdef ENABLE_LP64_SUPPORT_HACK
		if(i>=31)
		{
			continue;
		}
#endif /* ENABLE_LP64_SUPPORT_HACK */
		if (XDEBUG_Memory_Flags[XDEBUG_COMP_VERSIONSTRING_POS + i] != 0u) {
			XDEBUG_MILESTONE_3(XDEBUG_LABU_MSG_FLAG | XDEBUG_NO_STACK_CK_FLAG | XDEBUG_RAW_MSG_FLAG, "C%02d: %s - %s\r\n", i, GET_COMP_NAME(i), (char *) XDEBUG_Memory_Flags[XDEBUG_COMP_VERSIONSTRING_POS + i]);
		} else if (XDEBUG_Memory_Flags[XDEBUG_COMP_STR_POS + i] != 0u) {
			XDEBUG_MILESTONE_2(XDEBUG_LABU_MSG_FLAG | XDEBUG_NO_STACK_CK_FLAG | XDEBUG_RAW_MSG_FLAG, "C%02d: %s - [Reserved] (not yet registered)\r\n", i, GET_COMP_NAME(i));
		} else {
			XDEBUG_MILESTONE_1(XDEBUG_LABU_MSG_FLAG | XDEBUG_NO_STACK_CK_FLAG | XDEBUG_RAW_MSG_FLAG, "C%02d: [Available]\r\n", i);
		}
		if (XDEBUG_Memory_Flags[XDEBUG_COMP_UNITTEST_POS + i] != 0u) {
			XDEBUG_MILESTONE_1(XDEBUG_LABU_MSG_FLAG | XDEBUG_NO_STACK_CK_FLAG | XDEBUG_RAW_MSG_FLAG, "\tUnit Test @ 0x%lX\r\n", XDEBUG_Memory_Flags[XDEBUG_COMP_UNITTEST_POS + i]);
		}
	}

	return;
}

/* ========================== UNIT TEST CODE  ================================*/

XULONG          Unit_Test_Code = (XULONG) LAST_UNIT_TEST;
XULONG          Unit_Test_Sub_Code = 0u;
char            Unit_Test_Sub_Code_str[16];

XBOOL           XDEBUG_Check_Unit_Test = XFALSE;

#if 0
#define KILL_STB_STACK	50000
static void Kill_Stb_stack(void)
{
	char            kill_stack[KILL_STB_STACK];

	kill_stack[KILL_STB_STACK - 1] = 'A';

	if (kill_stack[KILL_STB_STACK - 1] == 'A')
		kill_stack[KILL_STB_STACK - 1] = 'B';

	XDEBUG_STACK_CHECK;
}
#endif

#ifndef XDEBUG_STANDALONE
static void PrintCharacters(XUCHAR low, XUCHAR high)
{
	XUSHORT         i;
	XDEBUG_DEFINE_FUNC(PrintCharacters)
		;
	for (i = (XUSHORT) low; i <= (XUSHORT) high; i++) {
		XDEBUG_MILESTONE_3(0u, "Character %03d (0x%X) is |%c|", (int) i, (int) i, (char) i);
	}
}
#endif /* XDEBUG_STANDALONE */

#ifdef XDEBUG_CONFIG_SCRAMBLE
static void ScrambleMemory(XBOOL full)
{
	int             i;
	XUCHAR         *start;
	XUCHAR         *size;
	XUCHAR         *addr;
	XUCHAR          rand_byte;
	XDEBUG_DEFINE_FUNC(ScrambleMemory)
		;
	if (full == XTRUE) {
		start = (XUCHAR *) XDEBUG_CONFIG_POST_MORTEM_ADDRESS;
		size = (XUCHAR *) XDEBUG_CONFIG_POST_MORTEM_AREA_SIZE;
	} else {
		start = (XUCHAR *) XDEBUG_BUFFER_0_ADDR;
		size = (XUCHAR *) XDEBUG_SERIAL_BUFFER_SIZE;
	}
	for (i = 0; i < ((int) size / 1000); i++) {
		addr = (XUCHAR *) (int) start + (int) ((double) rand() / ((double) RAND_MAX + 1) * (int) size);
		rand_byte = (XUCHAR) ((double) rand() / ((double) RAND_MAX + 1) * 255);
		*addr = rand_byte;
	}
	return;
}
#endif											 /* XDEBUG_CONFIG_SCRAMBLE */

#ifndef XDEBUG_STANDALONE
static void Kill_Stb(void)
{
	XDEBUG_DEFINE_FUNC(Kill_Stb)
		;
	XDEBUG_ERROR_0(XDEBUG_LABU_MSG_FLAG | XDEBUG_NO_STACK_CK_FLAG, "XDEBUG_DoHalt: Plan to halt the STB (The last msg!)");
	XDEBUG_DoHalt();
}
#endif /* XDEBUG_STANDALONE */

void            Test_Macros_1(void);
void            Test_Macros_2(void);
void            Test_Macros_3(void);

void            Test_Stack(void);
void Test_Stack(void)
{
#ifdef XDEBUG_CONFIG_STACK_CHECK
	XUCHAR          tmp_id;
	static int i = 0;
	RUNTIME_GetCompId("XDBG", &tmp_id);
	(void) XDEBUG_StackChecking(tmp_id, "runtime.c", __LINE__);
	X_NDS_OS_Time_Delay(1u);
	if (i++ < 2048) {
		Test_Stack();
	}
#endif
	return;
}

void Test_Macros_1(void)
{
	int             i = 2;
	int             j = 3;
	XSTATUS         status = XSTATUS_OK;
	XDEBUG_DEFINE_FUNC(Test_Macros_1)
		;

	XDEBUG_MILESTONE_0(0u, "Testing XDEBUG_CHECK1(i==j)");
	(void) XDEBUG_CHECK1(i == j);

	XDEBUG_MILESTONE_0(0u, "Testing XDEBUG_CHECK1(i==2)");
	(void) XDEBUG_CHECK1(i == 2);

	XDEBUG_MILESTONE_0(0u, "Testing if(XDEBUG_CHECK1(i==j))");
	if (XDEBUG_CHECK1(i == j)) {
		XDEBUG_MILESTONE_0(0u, "i == j");
	} else {
		XDEBUG_MILESTONE_0(0u, "i != j");
	}

	XDEBUG_MILESTONE_0(0u, "Testing if(XDEBUG_CHECK1(i==2))");
	if (XDEBUG_CHECK1(i == 2)) {
		XDEBUG_MILESTONE_0(0u, "i == 2");
	} else {
		XDEBUG_MILESTONE_0(0u, "i != 2");
	}

	XDEBUG_MILESTONE_0(0u, "Raising status to OK");
	XERR_RAISE(status, XSTATUS_OK);
XDEBUG_EXIT_POINT_N:
	XDEBUG_MILESTONE_0(0u, "At the exit point...");
	XDEBUG_MILESTONE_1(0u, "status is now %d", status);
	XDEBUG_MILESTONE_0(0u, "Recovering status");
	XERR_RECOVER(status);
	XDEBUG_MILESTONE_1(0u, "status is now %d", status);
	Test_Macros_2();
	return;
}

void Test_Macros_2(void)
{
	int             i = 2;
	int             j = 3;
	XDEBUG_DEFINE_FUNC(Test_Macros_2)
		;

	XDEBUG_MILESTONE_0(0u, "Testing XERR_GO(i == 2)");
	XERR_GO(i == 2);
	XDEBUG_MILESTONE_0(0u, "Done");

	XDEBUG_MILESTONE_0(0u, "Testing XERR_GO(i == j)");
	XERR_GO(i == j);
XDEBUG_EXIT_POINT_N:
	XDEBUG_MILESTONE_0(0u, "At the exit point...");
	Test_Macros_3();
	return;
}

void Test_Macros_3(void)
{
	int             i = 2;
	int             j = 3;
	XDEBUG_DEFINE_FUNC(Test_Macros_3)
		;
	XDEBUG_MILESTONE_0(0u, "Testing XDEBUG_CHECK_P(i,2)");
	(void) XDEBUG_CHECK_P(i, 2);
	XDEBUG_MILESTONE_0(0u, "Testing XDEBUG_CHECK_P(i,j)");
	(void) XDEBUG_CHECK_P(i, j);
	XDEBUG_MILESTONE_0(0u, "Testing XERR_GO_P(i,2)");
	XERR_GO_P(i, 2);
	XDEBUG_MILESTONE_0(0u, "Testing XERR_GO_P(i,j)");
	XERR_GO_P(i, j);
XDEBUG_EXIT_POINT_N:
	XDEBUG_MILESTONE_0(0u, "At the exit point...");
	return;
}

/*========================================================================*/

#if !defined(XDEBUG_STANDALONE) || defined(OTV_XDEBUG_SUPPORT)
static char    *Test_Long_Msg = "harm This is very long msg 123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890\r\n";
#endif /* XDEBUG_STANDALONE */

extern void     NDSCOM_Init(void);
extern void     NDSCOM_SendMsg(char *s);
#define HARM_MSG_SIZE	(256 + 20)
#ifndef XDEBUG_STANDALONE
static void Test_Xcom_Msgs(void)
{
	XDEBUG_DEFINE_FUNC(Test_Xcom_Msgs)
#if 0
		char            harm_msg[HARM_MSG_SIZE];
	static XUCHAR   NDSCOM_Init_call = 0;
	int             i;
	if (!NDSCOM_Init_call) {
		NDSCOM_Init();
		NDSCOM_Init_call++;
	}
	for (i = 0; i < HARM_MSG_SIZE; i++)
		harm_msg[i] = ' ';

	strcpy(harm_msg, "This is a test\r\n");

	NDSCOM_SendMsg(harm_msg);

	strcpy(harm_msg, "This is a test with Second\r\n");

	NDSCOM_SendMsg(harm_msg);

	strcpy(harm_msg, "This is a test with HARM first one more time\r\n");

	NDSCOM_SendMsg(harm_msg);

	strncpy(harm_msg, Test_Long_Msg, HARM_MSG_SIZE);

	NDSCOM_SendMsg(harm_msg);
#endif

}
#endif /* XDEBUG_STANDALONE */
#ifdef XDEBUG_CONFIG_NETWORKING
/* UDP */
PRVFUNC void Refresh_DHCP(void)
{
	int             status = 0;
	XDEBUG_DEFINE_FUNC(Refresh_DHCP)
		;

	XDEBUG_LOW_REPORT_0(XDEBUG_UART_MSG_FLAG, "About to renew the DHCP address...");
#ifdef XDEBUG_CONFIG_NETWORKING_MHW
	status = dhcp_renew(53u);
#else
	XDEBUG_LOW_REPORT_0(XDEBUG_UART_MSG_FLAG, "Skipping; not MHW");
#endif
	XDEBUG_LOW_REPORT_1(XDEBUG_UART_MSG_FLAG, "Renew returned %d", status);
}

PRVFUNC void Release_DHCP(void)
{
	int             status = 0;
	XDEBUG_DEFINE_FUNC(Release_DHCP)
		;

	XDEBUG_LOW_REPORT_0(XDEBUG_UART_MSG_FLAG, "About to release the DHCP address...");
#ifdef XDEBUG_CONFIG_NETWORKING_MHW
	status = dhcp_release();
#else
	XDEBUG_LOW_REPORT_0(XDEBUG_UART_MSG_FLAG, "Skipping; not MHW");
#endif
	XDEBUG_LOW_REPORT_1(XDEBUG_UART_MSG_FLAG, "Release returned %d", status);
}

XSTATUS RUNTIME_SetIPTarget(char *target_ip, int udp_port, int tcp_port)
{
	XBOOL           something_changed = XFALSE;
	XDEBUG_DEFINE_FUNC(RUNTIME_SetIPTarget)
		;

	if (target_ip && *target_ip) {
		strncpy(target, target_ip, (size_t) 17);
		XDEBUG_LOW_REPORT_1(0u, "Target IP set to %s", target_ip);
		something_changed = XTRUE;
	}
	if (udp_port) {
		/* TODO: Why is this still stored as an array? Fix later */
		(void) xsnprintf(dbg_udp_port_str, (size_t) 16, "%d", udp_port);
		XDEBUG_LOW_REPORT_1(0u, "Target UDP Port set to %s", dbg_udp_port_str);
		something_changed = XTRUE;
	}
	if (tcp_port) {
		(void) xsnprintf(dbg_tcp_port_str, (size_t) 16, "%d", tcp_port);
		XDEBUG_LOW_REPORT_1(0u, "Target UDP Port set to %s", dbg_tcp_port_str);
		something_changed = XTRUE;
	}

	if (!something_changed) {
		XDEBUG_WARNING_0(0u, "Nothing was changed!");
		return XSTATUS_ERROR;
	}

	return XSTATUS_OK;
}

void            GetIPFromPM(void);
void            StoreIPInPM(void);

void GetIPFromPM()
{
	if (XDEBUG_Memory_Flags == NULL) {
		return;
	}

	(void) XDEBUG_ConvertIpToString(XDEBUG_Memory_Flags[IP_ADDR_POS], ip_address);
	(void) XDEBUG_ConvertIpToString(XDEBUG_Memory_Flags[NETMASK_POS], netmask);
	(void) XDEBUG_ConvertIpToString(XDEBUG_Memory_Flags[GATEWAY_POS], gateway);
	(void) XDEBUG_ConvertIpToString(XDEBUG_Memory_Flags[TARGET_POS], target);
	sprintf(dbg_udp_port_str, "%lu", (XDEBUG_Memory_Flags[PORT_POS] & 0xFFFF0000u) >> 16u);
	sprintf(dbg_tcp_port_str, "%lu", (XDEBUG_Memory_Flags[PORT_POS] & 0x0000FFFFu));
}

void StoreIPInPM()
{
	XULONG          tmp;
	if (XDEBUG_Memory_Flags == NULL) {
		return;
	}

	(void) XDEBUG_ConvertStringToIp(ip_address, &XDEBUG_Memory_Flags[IP_ADDR_POS]);
	(void) XDEBUG_ConvertStringToIp(netmask, &XDEBUG_Memory_Flags[NETMASK_POS]);
	(void) XDEBUG_ConvertStringToIp(gateway, &XDEBUG_Memory_Flags[GATEWAY_POS]);
	(void) XDEBUG_ConvertStringToIp(target, &XDEBUG_Memory_Flags[TARGET_POS]);
	sscanf(dbg_udp_port_str, "%lu", &tmp);
	XDEBUG_Memory_Flags[PORT_POS] = tmp << 16u;
	sscanf(dbg_tcp_port_str, "%lu", &tmp);
	XDEBUG_Memory_Flags[PORT_POS] += tmp;
}

#ifdef XDEBUG_CONFIG_NETWORKING_VXWORKS
#include "ifLib.h"
#define NETWORK_DEVICE "bcmEnet0"

void GetIP(char *ip_address, char *netmask, char *gateway)
{
	int             mask;
	XDEBUG_DEFINE_FUNC(GetIP)
		;
	if (OK != ifAddrGet(NETWORK_DEVICE, ip_address)) {
		XDEBUG_WARNING_0(XDEBUG_UART_MSG_FLAG, "Couldn't retreive IP address!\n");
	} else {
		XDEBUG_MILESTONE_1(XDEBUG_UART_MSG_FLAG, "IP Address is %s", ip_address);
	}

	if (OK != ifMaskGet(NETWORK_DEVICE, &mask)) {
		XDEBUG_WARNING_0(XDEBUG_UART_MSG_FLAG, "Couldn't retreive IP address!\n");
	} else {
		xsnprintf(netmask, 16, "%3d.%3d.%3d.%3d", ((mask & 0xFF000000) >> 24), ((mask & 0x0000FF00) >> 16), ((mask & 0x00FF0000) >> 8), ((mask & 0x0000FF) >> 0));
		XDEBUG_MILESTONE_1(XDEBUG_UART_MSG_FLAG, "Netmask is %s", netmask);
	}

	/* TODO: How do I get the default gateway? */
	xsnprintf(gateway, 16, "0.0.0.0");

	return;
}
#endif											 /* !XDEBUG_CONFIG_NETWORKING_VXWORKS */

PRVFUNC XSTATUS Init_IP(void)
{
	/* Because of problems in the IP stack and porting layer, opening and closing sockets is not a good idea (due to the inability to reuse semaphores. Thus, we'll open them at the beginning, and save them for the entire run TODO: Fix this! */
	int             i;
	struct sockaddr_in src;
#ifdef XDEBUG_CONFIG_NETWORKING_MHW
	char           *mhw_ip_host_mask = "10.43.48.255";	/*MHM: Is this a broadcast address? */
#endif											 /* XDEBUG_CONFIG_NETWORKING_MHW */
	int             status = 0;
	struct TIMEVAL  to;
	XDEBUG_DEFINE_FUNC(Init_IP)
		;

	if (UDP_Initialized == XTRUE) {
		XDEBUG_WARNING_0(XDEBUG_UART_MSG_FLAG, "UDP Already Initialized!");
		return XSTATUS_ERROR;
	}
#ifdef XDEBUG_CONFIG_NETWORKING_VXWORKS
	GetIP(ip_address, netmask, gateway);
#elif XDEBUG_CONFIG_NETWORKING_LINUX
	/* We should probably put correct info here one day... */
	sprintf(ip_address, "0.0.0.0");
	sprintf(netmask, "0.0.0.0");
	sprintf(gateway, "0.0.0.0");
	/* We want to get an error -EPIPE, not a signal */
	/* Note that this doesn't seem to work! Instead, we pass a flag to send for TCP */
	signal(SIGPIPE, SIG_IGN);
#endif
	if ((ip_address[0] == '\0') || (gateway[0] == '\0') || (netmask[0] == '\0')) {
		XDEBUG_WARNING_0(XDEBUG_UART_MSG_FLAG, "IP Parameters not configured!");
		return XSTATUS_ERROR;
	}
#ifdef XDEBUG_CONFIG_NETWORKING_MHW
	XDEBUG_MILESTONE_0(XDEBUG_UART_MSG_FLAG, "Initializing IP...");
	NetStartUp(32, 8);

	XDEBUG_MILESTONE_0(XDEBUG_UART_MSG_FLAG, "Attaching Ethernet Interface...");
	status = attach_ethernet_interface(NULL);
	if (status < 0) {
		XDEBUG_ERROR_1(XDEBUG_UART_MSG_FLAG, "Failed (%d)!", status);
		return XSTATUS_ERROR;
	}

	XDEBUG_MILESTONE_3(XDEBUG_UART_MSG_FLAG, "Configuring IP (%s/%s via %s)...", ip_address, netmask, gateway);
	status = startup_ethernet_interface(ip_address, mhw_ip_host_mask, netmask, gateway);
	if (status < 0) {
		XDEBUG_ERROR_1(XDEBUG_UART_MSG_FLAG, "Failed (%d)!", status);
		return XSTATUS_ERROR;
	}
#else												 /* !XDEBUG_CONFIG_NETWORKING_MHW */
	XDEBUG_LOW_REPORT_0(XDEBUG_UART_MSG_FLAG, "No IP configuration required for non-MHW systems...");
#endif											 /* !XDEBUG_CONFIG_NETWORKING_MHW */

	XDEBUG_MILESTONE_0(XDEBUG_UART_MSG_FLAG, "Port Configured. Opening Sockets...");

	DebugSocketUDP = SOCKET(AF_INET, SOCK_DGRAM, 0);
	if (DebugSocketUDP < 0) {
		XDEBUG_ERROR_1(XDEBUG_UART_MSG_FLAG, "Couldn't open DBG socket UDP (%d)!", DebugSocketUDP);
		return XSTATUS_ERROR;
	}

	DebugSocketTCP = SOCKET(AF_INET, SOCK_STREAM, 0);
	if (DebugSocketTCP < 0) {
		XDEBUG_ERROR_1(XDEBUG_UART_MSG_FLAG, "Couldn't open DBG socket TCP (%d)!", DebugSocketTCP);
		return XSTATUS_ERROR;
	}

	TftpSocket = SOCKET(AF_INET, SOCK_DGRAM, 0);
	if (TftpSocket < 0) {
		XDEBUG_ERROR_1(XDEBUG_UART_MSG_FLAG, "Couldn't open TFTP socket (%d)!", TftpSocket);
		return XSTATUS_ERROR;
	}

	to.tv_sec = 2;
	to.tv_usec = 0;

	status = SETSOCKOPT(TftpSocket, SOL_SOCKET, SO_RCVTIMEO, (const void *) &to, sizeof (to));
	if (status < 0) {
		XDEBUG_ERROR_1(XDEBUG_UART_MSG_FLAG, "Couldn't set the TFTP socket as non_blocking! (%d)!", status);
		return XSTATUS_ERROR;
	}

	memset((void *) &src, 0, sizeof (src));
	src.sin_family = (XUCHAR) AF_INET;
	src.sin_port = htons(DBG_SRC_PORT);
	src.sin_addr.s_addr = INADDR_ANY;

	i = BIND(DebugSocketUDP, (const struct sockaddr *) (void *) &src, sizeof (src));
	if (i < 0) {
		XDEBUG_ERROR_2(XDEBUG_UART_MSG_FLAG, "Couldn't bind DBG socket to port %d (%d)!", DBG_SRC_PORT, i);
		return XSTATUS_ERROR;
	}

	memset((void *) &src, 0, sizeof (src));
	src.sin_family = (XUCHAR) AF_INET;
	src.sin_port = htons(TFTP_SRC_PORT);
	src.sin_addr.s_addr = INADDR_ANY;

	i = BIND(TftpSocket, (const struct sockaddr *) (void *) &src, sizeof (src));
	if (i < 0) {
		XDEBUG_ERROR_2(XDEBUG_UART_MSG_FLAG, "Couldn't bind TFTP socket to port %d (%d)!", TFTP_SRC_PORT, i);
		return XSTATUS_ERROR;
	}
#ifdef XDEBUG_CONFIG_NETWORKING_MENU
	MenuSocket = SOCKET(AF_INET, SOCK_DGRAM, 0);
	if (MenuSocket < 0) {
		XDEBUG_ERROR_1(XDEBUG_UART_MSG_FLAG, "Couldn't open Menu socket (%d)!", MenuSocket);
		return XSTATUS_ERROR;
	}

	/* Set non-blocking */
#ifdef XDEBUG_CONFIG_NETWORKING_LINUX
	fcntl(MenuSocket, F_SETFL, O_NONBLOCK);
#else												 /* XDEBUG_CONFIG_NETWORKING_LINUX */
#error XDebug does not know how to do non blocking sockets on this platform!
#endif											 /* !XDEBUG_CONFIG_NETWORKING_LINUX */

	memset((void *) &src, 0, sizeof (src));
	src.sin_family = AF_INET;
	src.sin_port = htons(MENU_DST_PORT);
	src.sin_addr.s_addr = INADDR_ANY;

	i = BIND(MenuSocket, (struct sockaddr *) &src, sizeof (src));
	if (i < 0) {
		XDEBUG_ERROR_2(XDEBUG_UART_MSG_FLAG, "Couldn't bind DBG socket to port %d (%d)!", DBG_SRC_PORT, i);
		return XSTATUS_ERROR;
	}
#endif											 /* XDEBUG_CONFIG_NETWORKING_MENU */

	XDEBUG_MILESTONE_7(XDEBUG_UART_MSG_FLAG, "All sockets ready. Outgoing ports are: DBG UDP: %d (s:%d), DBG TCP: (s:%d), TFTP %d (s:%d). DBG to be sent to UDP:%ld, TCP:%ld", DBG_SRC_PORT, DebugSocketUDP, DebugSocketTCP, TFTP_SRC_PORT, TftpSocket, strtol(dbg_udp_port_str, NULL, 10), strtol(dbg_tcp_port_str, NULL, 10));

#ifdef XDEBUG_CONFIG_NETWORKING_MENU
	XDEBUG_MILESTONE_2(XDEBUG_UART_MSG_FLAG, "Menu available on UDP port %d (s:%d)", MENU_DST_PORT, MenuSocket);
#endif											 /* XDEBUG_CONFIG_NETWORKING_MENU */

	UDP_Initialized = XTRUE;

	return XSTATUS_OK;

}

#ifdef XDEBUG_CONFIG_NETWORKING_MENU
PRVFUNC void translate_key_to_xdebug(char c, XUSHORT * key)
{
	*key = 0;
	switch (c) {
		case '0':
		case '1':
		case '2':
		case '3':
		case '4':
		case '5':
		case '6':
		case '7':
		case '8':
		case '9':
			*key = (c - '0') + XDEBUG_KEY_ZERO;
			break;
		case 'w':																		 /* up */
			*key = XDEBUG_KEY_STEP_UP;
			break;
		case 's':																		 /* down */
			*key = XDEBUG_KEY_STEP_DOWN;
			break;
		case 'a':																		 /* left */
			*key = XDEBUG_KEY_STEP_LEFT;
			break;
		case 'd':																		 /* right */
			*key = XDEBUG_KEY_STEP_RIGHT;
			break;
		case 'f':
			*key = XDEBUG_KEY_CHANNEL_UP;
			break;
		case 'v':
			*key = XDEBUG_KEY_CHANNEL_DOWN;
			break;
		case 'e':
			*key = XDEBUG_KEY_SELECT;
			break;
		case 'z':
			*key = XDEBUG_KEY_REWIND;
			break;
		case 'x':
			*key = XDEBUG_KEY_PAUSE;
			break;
		case 'c':
			*key = XDEBUG_KEY_FAST_FORWARD;
			break;
		case 'b':
			*key = XDEBUG_KEY_BLUE;
			break;
		case 'g':
			*key = XDEBUG_KEY_GREEN;
			break;
		case 'y':
			*key = XDEBUG_KEY_YELLOW;
			break;
		case 'r':
			*key = XDEBUG_KEY_RED;
			break;
		default:
			break;
	}
}

#define OSD_MENU_LEN 512
PUBFUNC void RUNTIME_CheckIPMenu(void)
{
	char            osd_menu[OSD_MENU_LEN];
	char            buf[2];
	struct sockaddr_storage remote_addr;
	int             remote_addr_len = sizeof (remote_addr);
	int             osd_menu_len = 0;
	int             bytes;
	XBOOL           send_response = XFALSE;
	XUSHORT         key;

	XDEBUG_DEFINE_FUNC(RUNTIME_CheckIPMenu)
		;

	sprintf(osd_menu, "\r\n/====================================================================\\\r\n");
	osd_menu_len = xstrnlen(osd_menu, sizeof (osd_menu));
	if (-1 != MenuSocket) {
		if ((bytes = RECVFROM(MenuSocket, buf, 1, 0, (struct sockaddr *) &remote_addr, &remote_addr_len)) != -1) {
			XDEBUG_HIGH_REPORT_2(0u, "Character \"%c\" (%d) received", buf[0], buf[0]);
			translate_key_to_xdebug(buf[0], &key);
			if (0 != key) {
				(void) XDEBUG_GetOSD(key, 11, OSD_MENU_LEN - osd_menu_len, osd_menu + osd_menu_len);
				send_response = XTRUE;
				osd_menu_len = xstrnlen(osd_menu, sizeof (osd_menu));
				snprintf(&osd_menu[osd_menu_len], OSD_MENU_LEN - osd_menu_len, "\r\n\\====================================================================/\r\n");
				osd_menu_len = xstrnlen(osd_menu, sizeof (osd_menu));
				snprintf(&osd_menu[osd_menu_len], OSD_MENU_LEN - osd_menu_len, "Enter a key (? for help), followed by enter: ");
				osd_menu_len = xstrnlen(osd_menu, sizeof (osd_menu));
			} else if ('?' == buf[0]) {
				send_response = XTRUE;
				sprintf(osd_menu, "\r\nArrows are w/a/s/d\r\nChannel Up/Down is f/v\r\nSelect is e\r\nRewind, Pause, FF are z/x/c\e\nColors are b/g/y/r\r\n\r\nEnter a key, followed by enter: ");
				osd_menu_len = xstrnlen(osd_menu, sizeof (osd_menu));
			} else {
				XDEBUG_HIGH_REPORT_0(0u, "Invalid key!\n");
			}

			if (XTRUE == send_response) {
				if (SENDTO(MenuSocket, osd_menu, osd_menu_len, 0, (struct sockaddr *) &remote_addr, remote_addr_len) != osd_menu_len) {
					XDEBUG_WARNING_0(0u, "Error sending response");
				}
			}
		}
	}
}
#endif											 /* XDEBUG_CONFIG_NETWORKING_MENU */

/* UDP */
PRVFUNC int sendall(int sock, char *buf, int *len)
{
	int             total = 0;
	int             bytesleft = *len;
	int             n = 0;
	XDEBUG_DEFINE_FUNC(sendall)
		;
	/* We want to get an error -EPIPE, not a signal */
#ifdef XDEBUG_CONFIG_NETWORKING_LINUX
	signal(SIGPIPE, SIG_IGN);
#endif											 /* XDEBUG_CONFIG_NETWORKING_LINUX */
	while (total < *len) {
		n = SEND(sock, buf + total, bytesleft, SEND_TCP_FLAGS);
		if (n <= 0) {
			/* For MHW, they set the return value to errno already */
#if defined(XDEBUG_CONFIG_NETWORKING_VXWORKS) || defined(XDEBUG_CONFIG_NETWORKING_LINUX)
			n = -errno;																 /* We'll return errno as negative so we can use positives for lengths */
#endif											 /* XDEBUG_CONFIG_NETWORKING_VXWORKS || XDEBUG_CONFIG_NETWORKING_LINUX */
			break;
		}
		total += n;
		bytesleft -= n;
	}

	*len = total;

	return ((n <= 0) ? n : 0);
}
void Send_to_TCP(char *string)
{
	int             i;
	int             len;
	int             retry = 0;
	struct sockaddr_in dst;
	XDEBUG_DEFINE_FUNC(Send_to_TCP)
		;

	if (DebugSocketTCP < 0) {
		if ((DebugSocketTCP = SOCKET(AF_INET, SOCK_STREAM, 0)) < 0) {
			XDEBUG_SERIAL_OUT("Switching back to RS-232...\r\n");
			XDEBUG_Memory_Flags[D2S_DEST_POS] = E_TARGET_SERIAL;
			XDEBUG_SERIAL_OUT1("Failed to create socket: %d\r\n", DebugSocketTCP);
			return;
		}
	}

	len = (int) strlen(string);
	i = sendall(DebugSocketTCP, string, &len);

	if ((i == -EPIPE) || (i == -ENOTCONN)) {
		retry = 0;
		do {
			XDEBUG_SERIAL_OUT1("Re-atttempting connection: try %d\r\n", ++retry);
			memset((void *) &dst, 0, sizeof (dst));
			dst.sin_family = (XUCHAR) AF_INET;
			XDEBUG_ASSERT(0 != strtol(dbg_tcp_port_str, NULL, 10));
			dst.sin_port = htons((XUSHORT) strtol(dbg_tcp_port_str, NULL, 10));
			dst.sin_addr.s_addr = inet_addr(target);
			(void) CLOSE(DebugSocketTCP);
			if ((DebugSocketTCP = SOCKET(AF_INET, SOCK_STREAM, 0)) < 0) {
				XDEBUG_SERIAL_OUT1("Failed to (re)create socket: %d\r\n", DebugSocketTCP);
				XDEBUG_SERIAL_OUT("Switching back to RS-232...\r\n");
				XDEBUG_Memory_Flags[D2S_DEST_POS] = E_TARGET_SERIAL;
				return;
			}

			i = CONNECT(DebugSocketTCP, (struct sockaddr *) (void *) &dst, sizeof (dst));
			X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec());
		} while (i < 0);
		XDEBUG_SERIAL_OUT("Reconnected!\r\n");

		i = sendall(DebugSocketTCP, string, &len);
	}

	if (i < 0) {
		XDEBUG_SERIAL_OUT2("9999 ^00000000 !WRN -XDBG >#### Send_to_TCP: Error sending string (%d L:%d)!\r\n", i, len);
	}
	return;
}

void Send_to_UDP(const char *string)
{
	struct sockaddr_in dst;
	int             i;
	XDEBUG_DEFINE_FUNC(Send_to_UDP)
		;

	dst.sin_family = (XUCHAR) AF_INET;
	XDEBUG_ASSERT(0 != strtol(dbg_udp_port_str, NULL, 10));
	dst.sin_port = htons((XUSHORT) strtol(dbg_udp_port_str, NULL, 10));
	dst.sin_addr.s_addr = inet_addr(target);

	i = SENDTO(DebugSocketUDP, string, strlen(string), 0, (struct sockaddr *) (void *) &dst, sizeof (dst));

	if (i < 0) {
		XDEBUG_SERIAL_OUT1("9999 ^00000000 !WRN -XDBG >#### Send_to_UDP: Error sending string (%d)!\r\n", i);
	}
	return;
}

#define TFTP_WRQ 2
#define TFTP_DATA 3
#define TFTP_ACK 4
#define TFTP_ERROR 5
#define TFTP_OACK 6
#define TFTP_BLOCK_SIZE 512
#define TFTP_DESIRED_BLOCK_SIZE 1024
/* Ofer's recommendations */
#define XTVFS_ALIGNMENT 32
#define XTVFS_BUFFER_SIZE 4096

/* Statuses */
#define NOT_FINISHED 0													 /* An unknown quantity of data remains */
#define ALMOST_FINISHED 1												 /* No reads remain; we'll finish somewhere in the current buffer */
#define FINISHED 2															 /* Last packet sent */

PRVFUNC void Flush_TFTP(void)
{
	XUCHAR          buf[512];
	struct sockaddr_in remote; /* Will be used to get the proper ports */
	int             remoteLen;
	int             len = 0;
	FD_SET_TYPE     fd;
	struct TIMEVAL  tv;
	XDEBUG_DEFINE_FUNC(Flush_TFTP)
		;

	FD_ZERO(&fd);
	FD_SET(TftpSocket, &fd);
	tv.tv_sec = 2;
	tv.tv_usec = 0;

	XDEBUG_LOW_REPORT_0(XDEBUG_UART_MSG_FLAG, "Flushing the TFTP Socket...");

	while (SELECT(TftpSocket + 1, &fd, NULL, NULL, &tv) > 0) {
		len = RECVFROM(TftpSocket, (char *) buf, sizeof (buf), 0, (struct sockaddr *) (void *) &remote, (unsigned int *) &remoteLen);
		memset(buf + 10, 0, sizeof (buf) - (size_t) 10);
		XDEBUG_LOW_REPORT_3(XDEBUG_UART_MSG_FLAG, "Got something (%s...) L:%d RL:%d", buf, len, remoteLen);
	}

	XDEBUG_LOW_REPORT_0(XDEBUG_UART_MSG_FLAG, "Done! (timed out)");
	return;
}

#ifdef XDEBUG_CONFIG_NETWORKING_CALLBACK
#define mhw_recv NetRead
#define mhw_send NetWrite

XBOOL recv_ck(int fd, char *buf, int bytes_wanted, int flags)
{
	int             bytes_read;
	XDEBUG_DEFINE_FUNC(recv_ck)
		;

	bytes_read = mhw_recv(fd, buf, bytes_wanted, flags);

	if (bytes_read < 0) {
		return XFALSE;
	}

	if (bytes_read != bytes_wanted) {
		XDEBUG_ERROR_2(XDEBUG_UART_MSG_FLAG, "Wrong number of bytes received (R: %d E: %d)!", bytes_read, bytes_wanted);
		return XFALSE;
	}
	return XTRUE;
}

int get_length(fd)
{
	char            msg[4];
	int             bytes_wanted = 4;
	int             length;
	XDEBUG_DEFINE_FUNC(get_length)
		;

	if (!recv_ck(fd, msg, bytes_wanted, 0)) {
		return -1;
	}

	memcpy(&length, msg, 4);
	return ntohl(length);
}

XUCHAR get_msg_type(int fd)
{
	char            msg[1];
	int             bytes_wanted = 1;
	XDEBUG_DEFINE_FUNC(get_msg_type)
		;

	if (!recv_ck(fd, msg, bytes_wanted, 0)) {
		return END_OF_SESSION;
	}

	return (XUCHAR) msg[0];
}

XSTATUS get_ack(int fd)
{
	XUCHAR          msg_type;
	int             msg_len;
	XDEBUG_DEFINE_FUNC(get_ack)
		;

	msg_type = get_msg_type(fd);
	if (msg_type != ACK_MSG) {
		XDEBUG_ERROR_1(XDEBUG_UART_MSG_FLAG, "Didn't get an ACK (%d) !", msg_type);
		return XSTATUS_ERROR;
	}

	msg_len = get_length(fd);
	if (msg_len != ACK_LEN) {
		XDEBUG_ERROR_2(XDEBUG_UART_MSG_FLAG, "Length wasn't right for an ACK (0x%X, not %d)!", msg_len, ACK_LEN);
		return XSTATUS_ERROR;
	}
	return XSTATUS_OK;
}

XSTATUS Send_Auth(int sock)
{
	char            buf[5 + AUTH_LEN];
	int             len;
	XDEBUG_DEFINE_FUNC(Send_Auth)
		;

	memset(buf, 0, sizeof (buf));
	buf[0] = AUTH_MSG;
	len = htonl(AUTH_LEN);
	memcpy(&buf[1], &len, 4);

	if (mhw_send(sock, buf, sizeof (buf), 0) < 0) {
		XDEBUG_ERROR_0(XDEBUG_UART_MSG_FLAG, "Error sending!");
		return XSTATUS_ERROR;
	}

	return XSTATUS_OK;
}

XSTATUS Send_Operation(int sock, int operation, int param, char *str)
{
	char            buf[5 + OPERATION_LEN];
	int             len;
	int             tmp;
	XDEBUG_DEFINE_FUNC(Send_Operation)
		;

	memset(buf, 0, sizeof (buf));
	buf[0] = OPERATION_MSG;
	len = htonl(OPERATION_LEN);
	memcpy(&buf[1], &len, 4);

	tmp = htonl(operation);
	memcpy(&buf[5], &tmp, 4);

	tmp = htonl(param);
	memcpy(&buf[9], &tmp, 4);

	memcpy(&buf[13], str, OPERATION_STR_LEN);

	if (mhw_send(sock, buf, sizeof (buf), 0) < 0) {
		XDEBUG_ERROR_0(XDEBUG_UART_MSG_FLAG, "Error sending!");
		return XSTATUS_ERROR;
	}

	return XSTATUS_OK;
}

XSTATUS Send_End_Operation(int sock)
{
	char            buf[5 + END_OPERATION_LEN];
	int             len;
	XDEBUG_DEFINE_FUNC(Send_End_Operation)
		;

	memset(buf, 0, sizeof (buf));
	buf[0] = END_OPERATION_MSG;
	len = htonl(END_OPERATION_LEN);
	memcpy(&buf[1], &len, 4);

	if (mhw_send(sock, buf, sizeof (buf), 0) < 0) {
		XDEBUG_ERROR_0(XDEBUG_UART_MSG_FLAG, "Error sending!");
		return XSTATUS_ERROR;
	}

	return XSTATUS_OK;
}

XSTATUS Send_End_Session(int sock)
{
	char            buf[5 + END_SESSION_LEN];
	int             len;
	XDEBUG_DEFINE_FUNC(Send_End_Session)
		;

	memset(buf, 0, sizeof (buf));
	buf[0] = END_OF_SESSION;
	len = htonl(END_SESSION_LEN);
	memcpy(&buf[1], &len, 4);

	if (mhw_send(sock, buf, sizeof (buf), 0) < 0) {
		XDEBUG_ERROR_0(XDEBUG_UART_MSG_FLAG, "Error sending!");
		return XSTATUS_ERROR;
	}

	return XSTATUS_OK;
}

XSTATUS Check_NFR(int sock, int msg_len)
{
	XDEBUG_DEFINE_FUNC(Check_NFR)
		;
	if (msg_len != NO_FURTHER_REQUESTS_LEN) {
		XDEBUG_ERROR_1(XDEBUG_UART_MSG_FLAG, "Wrong length received for an NFR message (%d)", msg_len);
		return XSTATUS_ERROR;
	}
	return XSTATUS_OK;
}

XSTATUS Do_Request(int sock, XUCHAR msg_type, int msg_len)
{
	XDEBUG_DEFINE_FUNC(Do_Request)
		;
	switch (msg_type) {
		case GET_FILE_INFO_MSG:
			{
				FILE_INFO       file_info;
				int             bytes_wanted = GET_FILE_INFO_LEN;
				char            buf[5 + FILE_INFO_LEN];	/* We'll use this buffer for both sending and receiving */
				char            fileName[DRIVE_STR_LEN + DIR_STR_LEN + FILE_STR_LEN];
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
				XTVFSFileStatus fileInfo;
#else
                                SAMXTVFSFileStatus fileInfo;
#endif
				int             tmp;

				if (!recv_ck(sock, buf, bytes_wanted, 0)) {
					return XSTATUS_ERROR;
				}

				memcpy(file_info.drive, &buf, DRIVE_STR_LEN);
				memcpy(file_info.dir, &buf[DRIVE_STR_LEN], DIR_STR_LEN);
				memcpy(file_info.filename, &buf[DRIVE_STR_LEN + DIR_STR_LEN], FILE_STR_LEN);
				xsnprintf(fileName, sizeof (fileName), "%s%s%s", file_info.drive, file_info.dir, file_info.filename);
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
                                if (SAM_Stat(XDEBUG_SAM_CLIENT_ID,fileName,&fileInfo) == SAM_OK)
#else
				if (XTVFS_stat(fileName, &fileInfo) == XTVFS_SUCCEED)
#endif

                                {
					XI64GetLong(&fileInfo.st_size, (XLONG *) & file_info.hi_size, &file_info.low_size);
					file_info.exists = XTRUE;
				} else {
					file_info.exists = XFALSE;
				}

				/* Prepare the output buffer */
				buf[0] = FILE_INFO_MSG;

				tmp = htonl(FILE_INFO_LEN);
				memcpy(&buf[1], &tmp, 4);

				memcpy(&buf[5], file_info.drive, DRIVE_STR_LEN);
				memcpy(&buf[5] + DRIVE_STR_LEN, file_info.dir, DIR_STR_LEN);
				memcpy(&buf[5] + DRIVE_STR_LEN + DIR_STR_LEN, file_info.filename, FILE_STR_LEN);

				tmp = htonl(file_info.hi_size);
				memcpy(&buf[5] + DRIVE_STR_LEN + DIR_STR_LEN + FILE_STR_LEN, &tmp, 4);

				tmp = htonl(file_info.low_size);
				memcpy(&buf[5] + DRIVE_STR_LEN + DIR_STR_LEN + FILE_STR_LEN + 4, &tmp, 4);

				tmp = htonl(file_info.exists);
				memcpy(&buf[5] + DRIVE_STR_LEN + DIR_STR_LEN + FILE_STR_LEN + 8, &tmp, 4);

				if (mhw_send(sock, buf, sizeof (buf), 0) < 0) {
					XDEBUG_ERROR_0(XDEBUG_UART_MSG_FLAG, "Error sending!");
					return XSTATUS_ERROR;
				}
			}
			break;
		case GET_FILE_MSG:
			{
				FILE_INFO       file_info;
				int             bytes_wanted = GET_FILE_INFO_LEN;
				char            buf[5 + FILE_INFO_LEN];	/* We'll use this buffer for both sending and receiving */
				char            fileName[DRIVE_STR_LEN + DIR_STR_LEN + FILE_STR_LEN];
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
                                SAMXTVFSFileStatus fileInfo;
#else
				XTVFSFileStatus fileInfo;
#endif
				int             tmp;

				if (!recv_ck(sock, buf, bytes_wanted, 0)) {
					return XSTATUS_ERROR;
				}

				memcpy(file_info.drive, &buf, DRIVE_STR_LEN);
				memcpy(file_info.dir, &buf[DRIVE_STR_LEN], DIR_STR_LEN);
				memcpy(file_info.filename, &buf[DRIVE_STR_LEN + DIR_STR_LEN], FILE_STR_LEN);
				xsnprintf(fileName, sizeof (fileName), "%s%s%s", file_info.drive, file_info.dir, file_info.filename);
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
                                if (SAM_Stat(XDEBUG_SAM_CLIENT_ID,fileName,&fileInfo) == SAM_OK) {
					char            buf[5 + 4096];
					SAM_STATUS     fsStat;
					int             len;
					XLONG           hi;
					XULONG          low;
#ifdef ENABLE_LP64_SUPPORT
					XLONG       fd;
#else
					samFileHandle       fd;
#endif
					SAMXTVFSFileStatus fileInfo;

					if ((fsStat = SAM_Open(XDEBUG_SAM_CLIENT_ID,fileName,SAM_MODE_READ,NULL,&fd)) != SAM_OK) {
						XDEBUG_ERROR_2(XDEBUG_UART_MSG_FLAG, "Couldn't open %s (%d)", fileName, fsStat);
						return XSTATUS_ERROR;
					}

					if ((fsStat = SAM_Stat(XDEBUG_SAM_CLIENT_ID,fileName,&fileInfo)) != SAM_OK) {
						XDEBUG_ERROR_2(XDEBUG_UART_MSG_FLAG, "Can't get status for %s (%d)", fileName, fsStat);
						return XSTATUS_ERROR;
					}

					XI64GetLong(&fileInfo.st_size, &hi, &low);

					memset(buf, 0, sizeof (buf));
					buf[0] = FILE_MSG;
					tmp = htonl(low);
					memcpy(&buf[1], &tmp, 4);

					if (mhw_send(sock, buf, 5, 0) < 0) {
						XDEBUG_ERROR_0(XDEBUG_UART_MSG_FLAG, "Error sending!");
						return XSTATUS_ERROR;
					}

					while (1) {
						int             bytes_sent;
                        fsStat = SAM_Read(XDEBUG_SAM_CLIENT_ID,fd,(XCHAR *)buf,4096,&len);

						if (!len || fsStat)
							break;
						if ((bytes_sent = mhw_send(sock, buf, len, 0)) < 0) {
							XDEBUG_ERROR_0(XDEBUG_UART_MSG_FLAG, "Error sending!");
							return XSTATUS_ERROR;
						}
						if (bytes_sent != len) {
							XDEBUG_ERROR_2(XDEBUG_UART_MSG_FLAG, "Wrong number of bytes sent (S: %d E: %d)!", bytes_sent, len);
                            SAM_Close(XDEBUG_SAM_CLIENT_ID,fd);
							return XSTATUS_ERROR;
						}
					}

					fsStat = SAM_Close(XDEBUG_SAM_CLIENT_ID,fd);
				} else {
					/* FIXME: send a failure message here */
					return XSTATUS_ERROR;
				}
			}
			break;
#else
				if (XTVFS_stat(fileName, &fileInfo) == XTVFS_SUCCEED) {
					char            buf[5 + 4096];
					XTVFSSTATUS     fsStat;
					int             len;
					XLONG           hi;
					XULONG          low;
					xtvfsFile       fd;
					XTVFSFileStatus fileInfo;
					if ((fsStat = XTVFS_Open(fileName, XFS_MODE_READ, NULL, &fd)) != XTVFS_SUCCEED) {
						XDEBUG_ERROR_2(XDEBUG_UART_MSG_FLAG, "Couldn't open %s (%d)", fileName, fsStat);
						return XSTATUS_ERROR;
					}

					if ((fsStat = XTVFS_stat(fileName, &fileInfo)) != XTVFS_SUCCEED) {
						XDEBUG_ERROR_2(XDEBUG_UART_MSG_FLAG, "Can't get status for %s (%d)", fileName, fsStat);
						return XSTATUS_ERROR;
					}

					XI64GetLong(&fileInfo.st_size, &hi, &low);

					memset(buf, 0, sizeof (buf));
					buf[0] = FILE_MSG;
					tmp = htonl(low);
					memcpy(&buf[1], &tmp, 4);

					if (mhw_send(sock, buf, 5, 0) < 0) {
						XDEBUG_ERROR_0(XDEBUG_UART_MSG_FLAG, "Error sending!");
						return XSTATUS_ERROR;
					}

					while (1) {
						int             bytes_sent;
						len = XTVFS_Read(fd, (char *) buf, 4096);
						if (!len)
							break;
						if ((bytes_sent = mhw_send(sock, buf, len, 0)) < 0) {
							XDEBUG_ERROR_0(XDEBUG_UART_MSG_FLAG, "Error sending!");
							return XSTATUS_ERROR;
						}
						if (bytes_sent != len) {
							XDEBUG_ERROR_2(XDEBUG_UART_MSG_FLAG, "Wrong number of bytes sent (S: %d E: %d)!", bytes_sent, len);
							XTVFS_Close(fd);
							return XSTATUS_ERROR;
						}
					}

					fsStat = XTVFS_Close(fd);
				} else {
					/* FIXME: send a failure message here */
					return XSTATUS_ERROR;
				}
			}
			break;
#endif
		default:
			XDEBUG_ERROR_1(XDEBUG_UART_MSG_FLAG, "Unknown Request Received (%d)! Help!", msg_type);
			return XSTATUS_ERROR;
	}
	return XSTATUS_OK;
}

XSTATUS Wait_for_Instructions(int sock)
{
	char            buf[5 + AT_YOUR_SERVICE_LEN];
	int             len;
	XUCHAR          msg_type;
	int             msg_len;
	XDEBUG_DEFINE_FUNC(Wait_for_Instructions)
		;

	do {
		memset(buf, 0, sizeof (buf));
		buf[0] = AT_YOUR_SERVICE_MSG;
		len = htonl(AT_YOUR_SERVICE_LEN);
		memcpy(&buf[1], &len, 4);

		if (mhw_send(sock, buf, sizeof (buf), 0) < 0) {
			XDEBUG_ERROR_0(XDEBUG_UART_MSG_FLAG, "Error sending!");
			return XSTATUS_ERROR;
		}

		/* Get the request */
		msg_type = get_msg_type(sock);
		if (msg_type != NO_FURTHER_REQUESTS_MSG) {
			msg_len = get_length(sock);
			if (Do_Request(sock, msg_type, msg_len) != XSTATUS_OK) {
				return XSTATUS_ERROR;
			}
		} else {
			msg_len = get_length(sock);
			if (Check_NFR(sock, msg_len) != XSTATUS_OK) {
				return XSTATUS_ERROR;
			}
		}
	} while (msg_type != NO_FURTHER_REQUESTS_MSG);

	return XSTATUS_OK;
}

XSTATUS Send_Identification(int sock)
{
	char            buf[5 + IDENTIFICATION_LEN];
	int             len;
	int             tmp;
	XDEBUG_DEFINE_FUNC(Send_Identification)
		;

	memset(buf, 0, sizeof (buf));
	buf[0] = IDENTIFICATION_MSG;
	len = htonl(IDENTIFICATION_LEN);
	memcpy(&buf[1], &len, 4);

	tmp = htonl(0x1234ABCD);
	memcpy(&buf[5], &tmp, 4);

	memcpy(&buf[9], ip_address, sizeof (ip_address));

	if (mhw_send(sock, buf, sizeof (buf), 0) < 0) {
		XDEBUG_ERROR_0(XDEBUG_UART_MSG_FLAG, "Error sending!");
		return XSTATUS_ERROR;
	}

	return XSTATUS_OK;
}

void Incident_Report()
{
	int             tcp_socket;
	struct sockaddr_in dst;
	XSTATUS         status;
	XDEBUG_DEFINE_FUNC(Incident_Report)
		;

	/* Establish a connection */
	if ((tcp_socket = mhw_socket(AF_INET, SOCK_STREAM, 0)) == -1) {
		XDEBUG_ERROR_0(XDEBUG_UART_MSG_FLAG, "Couldn't open TCP socket");
		return;
	}

	dst.sin_family = (XUCHAR) AF_INET;
	dst.sin_port = htons(4083u);
	dst.sin_addr.s_addr = inet_addr(target);

	if (mhw_connect(tcp_socket, (struct sockaddr *) &dst, sizeof (dst)) == -1) {
		XDEBUG_ERROR_0(XDEBUG_UART_MSG_FLAG, "Couldn't connect to socket");
		mhw_close(tcp_socket);
		return;
	}

	if ((status = Send_Auth(tcp_socket)) != XSTATUS_OK) {
		XDEBUG_ERROR_1(XDEBUG_UART_MSG_FLAG, "Error in Authentication (%d)!", status);
		mhw_close(tcp_socket);
		return;
	}

	status = get_ack(tcp_socket);
	if (status != XSTATUS_OK) {
		XDEBUG_ERROR_0(XDEBUG_UART_MSG_FLAG, "Error getting an ACK!");
		mhw_close(tcp_socket);
		return;
	}

	if ((status = Send_Identification(tcp_socket)) != XSTATUS_OK) {
		XDEBUG_ERROR_1(XDEBUG_UART_MSG_FLAG, "Error in Identification (%d)!", status);
		mhw_close(tcp_socket);
		return;
	}

	status = get_ack(tcp_socket);
	if (status != XSTATUS_OK) {
		XDEBUG_ERROR_0(XDEBUG_UART_MSG_FLAG, "Error getting an ACK!");
		mhw_close(tcp_socket);
		return;
	}

	if ((status = Send_Operation(tcp_socket, EPG_OPERATION, 0, "Test String")) != XSTATUS_OK) {
		XDEBUG_ERROR_1(XDEBUG_UART_MSG_FLAG, "Error in Sending the operation (%d)!", status);
		mhw_close(tcp_socket);
		return;
	}

	status = get_ack(tcp_socket);
	if (status != XSTATUS_OK) {
		XDEBUG_ERROR_0(XDEBUG_UART_MSG_FLAG, "Error getting an ACK!");
		mhw_close(tcp_socket);
		return;
	}

	if ((status = Wait_for_Instructions(tcp_socket)) != XSTATUS_OK) {
		XDEBUG_ERROR_1(XDEBUG_UART_MSG_FLAG, "Error in waiting for commands (%d)!", status);
		mhw_close(tcp_socket);
		return;
	}

	/* No ACK here */

	if ((status = Send_End_Operation(tcp_socket)) != XSTATUS_OK) {
		XDEBUG_ERROR_1(XDEBUG_UART_MSG_FLAG, "Error in Ending the operation (%d)!", status);
		mhw_close(tcp_socket);
		return;
	}

	status = get_ack(tcp_socket);
	if (status != XSTATUS_OK) {
		XDEBUG_ERROR_0(XDEBUG_UART_MSG_FLAG, "Error getting an ACK!");
		mhw_close(tcp_socket);
		return;
	}

	if ((status = Send_End_Session(tcp_socket)) != XSTATUS_OK) {
		XDEBUG_ERROR_1(XDEBUG_UART_MSG_FLAG, "Error in Ending the session (%d)!", status);
		mhw_close(tcp_socket);
		return;
	}

	/* We don't, of course, ACK the end session... */
	mhw_close(tcp_socket);

}

#endif											 /* XDEBUG_CONFIG_NETWORKING_CALLBACK */
void            TFTP_Put(char *fileName, char *remoteFileName);
void TFTP_Put(char *fileName, char *remoteFileName)
{
	struct sockaddr_in dst;
	struct sockaddr_in remote; /* Will be used to get the proper ports */
	int             remoteLen;
	int             i;
	char            tmpFileName[16 + 1 + 15 + 1 + 12 + 1];	/* 16 bytes IP + _ + YYYYMMDD_HHMMSS + _ + 8.3 + Null */
	XUCHAR          readBuf[XTVFS_BUFFER_SIZE + XTVFS_ALIGNMENT];	/*Entire Read Buffer */
	XUCHAR          sendBuf[TFTP_DESIRED_BLOCK_SIZE + 4];	/* Block size + header */
	XUCHAR         *pReadBuf;	 /* Current position in the Read Buffer */
	XUCHAR         *pSendBuf;	 /* Current position in the Send Buffer */
	int             readBufOffset;	/* offset in readBuf to an aligned byte */
	int             readBufIdx = 0;	/* current TFTP_BLOCK being read from the readBuf */
	FD_SET_TYPE     fd_in;
	int             len;
	int             lastBlock = 0;	/* which readBufIdx contains the last block of data */
	int             lastBlockLen = 0;	/* how much data is stored in the last block */
	int             opcode = 0;
	int             finished = NOT_FINISHED;
	int             retries = 5;
	unsigned short  ack_block; /* block being ACK'ed */
	unsigned short  block_num = 1u;	/* block being sent (updated immediately after the send) */
	XDBG_FS_HANDLE  fd = XDBG_FS_INVALID_HANDLE;
	struct TIMEVAL  tvp;
	int             tftp_block_size = TFTP_BLOCK_SIZE;
	XBOOL           just_wait = XFALSE;
	XDEBUG_DEFINE_FUNC(TFTP_Put)
		;

	/* If the remote filename is NULL, set it to be the filename only (without the full path) */
	if (remoteFileName == NULL) {
		/*Start from strlen - 1 since the last character cannot be a slash! */
		for (i = (int) strlen(fileName) - 1; (i >= 0) && (remoteFileName == NULL); --i) {
			if ((fileName[i] == '\\') || (fileName[i] == '/')) {
				remoteFileName = fileName + i + 1;
			}
		}
		/*If we couldn't find any slashes, just set it to the local file name */
		if (remoteFileName == NULL) {
			remoteFileName = fileName;
		}

		/* Prepend the IP address and the time */
		(void) xsnprintf(tmpFileName, sizeof (tmpFileName), "%s_%s_%s", ip_address, XDEBUG_Get_Current_Time(NULL, XTRUE), remoteFileName);
		remoteFileName = tmpFileName;

	}
	XDEBUG_LOW_REPORT_2(XDEBUG_UART_MSG_FLAG, "Preparing to copy via TFTP %s to %s", fileName, remoteFileName);

	/* Ofer recommended we align the read buffer so that XTVFS can use DMA to read */
	pReadBuf = readBuf;
	/* Assuming aligned on 32 bytes .. also covers 2, 4, 8, and 16 bytes. There is a way to find this out dynamically, but I
	 * don't know what it is... */
	while ((((unsigned long) pReadBuf) % 32u) != 0u) {
		pReadBuf++;
	}
	/*Store the offset that was needed */
	readBufOffset = (int) pReadBuf - (int) readBuf;

	/* Set the pointer to the end, so we our first read requires a flush from the disk */
	pReadBuf = readBuf + sizeof (readBuf);

	dst.sin_family = (XUCHAR) AF_INET;
	dst.sin_port = htons(69u);
	dst.sin_addr.s_addr = inet_addr(target);

	if (XSTATUS_OK != XDBG_FS_Open(fileName, XDBG_FS_OPEN_MODE_READ, &fd)) {
		XDEBUG_ERROR_1(XDEBUG_UART_MSG_FLAG, "TFTP: Couldn't open %s", fileName);
		return;
	}

	/* The first packet must be a WRQ */
	opcode = TFTP_WRQ;

	/* Loop until we're done or reach overflow (then exit with a break) */
	while (block_num) {
		/* Reset the buffer */
		memset(sendBuf, 0, sizeof (sendBuf));

		pSendBuf = sendBuf;

		/* Two byte opcode */
		*((unsigned short *) pSendBuf) = htons((XUSHORT) opcode);
		pSendBuf += 2;

		if (opcode == TFTP_WRQ) {
			/* File Name */
			len = (int) strlen(remoteFileName) + 1;
			strncpy((char *) pSendBuf, remoteFileName, (size_t) len);
			pSendBuf += len;
			/* mode (hardcoded OCTET) */
			strcpy((char *) pSendBuf, "octet");
			pSendBuf += 6;														 /* o,c,t,e,t,\0 */

			strcpy((char *) pSendBuf, "blksize");
			pSendBuf += 8;
			sprintf((char *) pSendBuf, "%04d", (unsigned short) TFTP_DESIRED_BLOCK_SIZE);
			pSendBuf += 5;

		} else if ((opcode == TFTP_DATA) || (just_wait == XFALSE)) {
			/* Block Number */
			*((unsigned short *) pSendBuf) = htons(block_num++);
			pSendBuf += 2;

			/*Check if we need to read more */
			if (((int) pReadBuf + tftp_block_size) > ((int) readBuf + (int) sizeof (readBuf))) {
				readBufIdx = 0;
				/* Reset the read pointer to the beginning of the (aligned) readBuf */
				pReadBuf = readBuf + readBufOffset;
				XDBG_FS_Read(fd, (char *) pReadBuf, XTVFS_BUFFER_SIZE, &len);
				if (len < XTVFS_BUFFER_SIZE) {
					/* The EOF is somewhere within this block */
					lastBlock = len / tftp_block_size;
					lastBlockLen = len % tftp_block_size;
					finished = ALMOST_FINISHED;
				}
			}

			if ((finished == ALMOST_FINISHED) && (readBufIdx == lastBlock)) {
				/* Partial block (might be 0, of course) */
				memcpy(pSendBuf, pReadBuf, (size_t) lastBlockLen);
				pSendBuf += lastBlockLen;
				finished = FINISHED;
			} else {
				memcpy(pSendBuf, pReadBuf, (size_t) tftp_block_size);
				readBufIdx++;
				pSendBuf += tftp_block_size;
				pReadBuf += tftp_block_size;
			}
			/* Packet's ready! */
		} else {
			XDEBUG_SERIAL_OUT1("9999 ^00000000 !ERR -XDBG >#### TFTP: We shouldn't be sending packets of type %d!\r\n", opcode);
		}

		retries = 5;
		/* Loop until the send complete and is acknowledged
		   (retries = 0 is the exit condition, where len<0 means it's an unsuccessful exit) */
		do {
			/* Calculate the length created so far */
			len = (int) pSendBuf - (int) sendBuf;
			if (just_wait == XFALSE) {
				if ((i = SENDTO(TftpSocket, (const char *) sendBuf, len, 0, (struct sockaddr *) (void *) &dst, sizeof (dst))) < 0) {
					XDEBUG_ERROR_1(XDEBUG_UART_MSG_FLAG, "Error sending buffer! (%d)", i);
					break;
				}
			}

			/* Three second timeout */
			tvp.tv_sec = 3;
			tvp.tv_usec = 0;

			/* only query for our socket */
			FD_ZERO(&fd_in);
			FD_SET(TftpSocket, &fd_in);

			switch (i = SELECT(TftpSocket + 1, &fd_in, NULL, NULL, &tvp)) {
				case 1:
					/* Data waiting */
					memset(&remote, 0, sizeof (remote));
					remoteLen = (int) sizeof (remote);
					/* Non blocking receive */
					len = RECVFROM(TftpSocket, (char *) sendBuf, sizeof (sendBuf), 0, (struct sockaddr *) (void *) &remote, (unsigned int *) &remoteLen);
					if (len == TIMEDOUT) {
						retries--;
						if (retries == 0) {
							/* Timed out */
							len = -1;
						} else {
							len = 0;
						}
						break;
					} else if (len < 0) {
						XDEBUG_ERROR_1(XDEBUG_UART_MSG_FLAG, "Error in recvfrom (%d)!", len);
					} else {
						/* Subsequent packets go to the port the server responded from */
						dst.sin_port = remote.sin_port;
						retries = 0;													 /* Use this as an exit condition */
					}
					break;
				case 0:
					/* Nothing to read */
					retries--;
					if (retries == 0) {
						/* Timed out */
						len = -1;
						break;
					}
					break;
				default:
					/* Unknown select response... shouldn't happen! */
					len = -1;
					XDEBUG_ERROR_1(XDEBUG_UART_MSG_FLAG, "Select returned an unexpected value (%d)!", i);
			}																					 /* switch */
		}
		while (retries && (len >= 0));

		if (len < 0) {
			/* Failed read, no retries remain, or unknown value from select */
			break;
		}

		/* Extract information from the returned packet */
		opcode = (int) ntohs(*((unsigned short *) sendBuf));

		/* We don't use a switch, since we want to use break to get out of the while loop */
		if (opcode == TFTP_ERROR) {
			XDEBUG_ERROR_2(XDEBUG_UART_MSG_FLAG, "The server sent an ERROR packet (code %d: %s)!", ntohs(*((unsigned short *) &sendBuf[2])), &sendBuf[4]);
			break;
		} else if (opcode == TFTP_ACK) {
			ack_block = ntohs(*((unsigned short *) &sendBuf[2]));
			if ((XUSHORT) ack_block == (block_num - 1u)) {	/* Acknowledging the last packet sent */
				/*This is the last ACK we expect to get */
				if ((finished == FINISHED) && (readBufIdx == lastBlock)) {
					break;
				}
				just_wait = XFALSE;
			} else {
				/*Wrong Ack */
				XDEBUG_WARNING_2(XDEBUG_UART_MSG_FLAG, "ACK %u received in response to DATA %u!", ack_block, block_num - 1u);
				if (ack_block < (block_num - 1u)) {
					/* Earlier Acknowledgement -- just wait again */
					if (just_wait == XFALSE) {
						block_num--;
						just_wait = XTRUE;
					}
				} else {
					break;
				}
			}																					 /* ack_block == block_num-1 */
			/* Get ready to send a DATA */
			opcode = TFTP_DATA;
			continue;
		} else if (opcode == TFTP_OACK) {
			/* FIXME: This is wrong -- we should be reading from the packet! */
			tftp_block_size = TFTP_DESIRED_BLOCK_SIZE;
			opcode = TFTP_DATA;
		} else {
			XDEBUG_ERROR_1(XDEBUG_UART_MSG_FLAG, "Unknown opcode received (%d)", opcode);
			break;
		}

		/* Done parsing, go back and send the next packet */
	}

	XDEBUG_LOW_REPORT_0(XDEBUG_UART_MSG_FLAG, "File Transfer finished");
	XDBG_FS_Close(fd);

	return;
}

#endif											 /* XDEBUG_CONFIG_NETWORKING */

#ifdef XDEBUG_CONFIG_READ_D2D
/* pos = 0 means BOF, pos = 1 means EOF */
/* file = -1 means autofind the most recent file */
void Read_D2D_File(XULONG file, XULONG pos, const XI64 * offset, XULONG lines)
{
#ifndef XTVSER_CONFIG_MW_MI_SLAVE
	XI64            size;
	XSTATUS         status;
	XLONG           hi;
	XULONG          low;
	XULONG          line = 0u;
	char            print_buf[XDEBUG_HDD_MAX_MSG_LENGTH + 2u];
	XULONG          len;
	XULONG          first;
	/* The throttling code is coped from Write_To_Serial */
#ifdef XDEBUG_CONFIG_UART_BAUDRATE
	XULONG          start_delay_ms;
	XULONG          end_delay_ms;
	XULONG          bytes_per_125ms = ((XULONG) XDEBUG_CONFIG_UART_BAUDRATE * 125u) / (10u * 1000u);
	XULONG          send_out_count = 0u;
#endif
	XDEBUG_DEFINE_FUNC(Read_D2D_File)
		;

	if (XDEBUG_Memory_Flags == NULL) {
		return;
	}

	/* Lock the serial port for our exclusive use */
	Exclusive_UART = XTRUE;

	if (file == (XULONG) - 1) {
		XDEBUG_SERIAL_OUT("9999 ^00000000 !MIL -XDBG >#### Looking for the last D2D file used...\r\n");
		Find_Last_Log_File(&file, &first);
	}

	status = XDEBUG_OpenDebugLog(file, &size);
	if (status == XSTATUS_OK) {
		XI64GetLong(&size, &hi, &low);
		XDEBUG_SERIAL_OUT("***********************************************************************\r\n");
		(void) xsnprintf(print_buf, sizeof (print_buf), "* About to dump (part of) file %02u (size is %08ld_%08lu bytes)   *\r\n", (int) file, hi, low);
		XDEBUG_SERIAL_OUT(print_buf);
		XDEBUG_SERIAL_OUT("***********************************************************************\r\n");

		if ((pos == 0u) && (offset != NULL)) {
			(void) XDEBUG_SeekDebugLog(file, XFS_SEEK_MODE_SET, *offset, &size);
		}
		if ((pos == 1u) && (offset != NULL)) {
			(void) XDEBUG_SeekDebugLog(file, XFS_SEEK_MODE_END, *offset, &size);
		}

		/* No line limit */
		if (lines == 0u) {
			lines = 0xFFFFFFFF;
		}

		memset(print_buf, 0, sizeof (print_buf));
		status = XDEBUG_GetLogLine(file, print_buf);
		while ((status == XSTATUS_OK) && (line < lines)) {
			len = (XULONG) strlen(print_buf);
			if (len >= (XDEBUG_MAX_MSG_LEN - 3u)) {
				len = XDEBUG_MAX_MSG_LEN - 3u;
				print_buf[len - 1u] = '>';
			}
			print_buf[len++] = '\r';
			print_buf[len++] = '\n';
			print_buf[len++] = '\0';

			XDEBUG_SERIAL_OUT(print_buf);
#ifdef XDEBUG_CONFIG_UART_BAUDRATE							 /* Needed only if the task is not blocked! */
			send_out_count += len;

			if (send_out_count > bytes_per_125ms) {
				start_delay_ms = XDEBUG_get_time_in_ms();
				X_NDS_OS_Time_Delay(Delay_of_125ms);
				end_delay_ms = XDEBUG_get_time_in_ms();
				if (end_delay_ms > start_delay_ms) {
					end_delay_ms = end_delay_ms - start_delay_ms;
				} else {
					end_delay_ms = (XDEBUG_MAX_MS_SIZE + end_delay_ms) - start_delay_ms;
				}

				if (end_delay_ms > 1000u) {
					end_delay_ms = 1000u;
				}

				bytes_per_125ms = ((XULONG) XDEBUG_CONFIG_UART_BAUDRATE * end_delay_ms) / (10u * 1000u);
				send_out_count = 0u;
			}
#endif

			memset(print_buf, 0, sizeof (print_buf));
			status = XDEBUG_GetLogLine(file, print_buf);
			line++;
		}
	}
	(void) XDEBUG_CloseDebugLog(file);
	XDEBUG_SERIAL_OUT("***********************************************************************\r\n");
	XDEBUG_SERIAL_OUT("* End D2D File Dump!                                                  *\r\n");
	XDEBUG_SERIAL_OUT("***********************************************************************\r\n");

	/* Release the serial port */
	Exclusive_UART = XFALSE;
#endif											 /* !XTVSER_CONFIG_MW_MI_SLAVE */
	return;
}
#endif											 /* XDEBUG_CONFIG_READ_D2D  */

#ifndef XDEBUG_STANDALONE
/*---------------------------------------------------------------------------*/
/** @brief  Display (on the serial port) information about the D2D files on this disk
  @return void
  */
void XDEBUG_Display_D2D_Files(void)
	/*---------------------------------------------------------------------------*/
{
#ifndef XTVSER_CONFIG_MW_MI_SLAVE
	XULONG          i;
	XDEBUG_DEFINE_FUNC(XDEBUG_Display_D2D_Files)
		;

	if (XDEBUG_Memory_Flags == NULL) {
		return;
	}

	XDEBUG_MILESTONE_0(XDEBUG_LABU_MSG_FLAG, "Looking for D2D Files...");

	for (i = 0u; i <= (MAX_DISK_FILES + LOOP_EXTRA_SIZE); i++) {
#if 0																						 /* FIXME ! */
		(void) xsnprintf(LogFileName, sizeof (LogFileName), FILE_NAME_FORMAT, "A:", i);
		if ((fsStat = XTVFS_stat(LogFileName, &fileInfo)) == XTVFS_SUCCEED) {
			XLONG           hi;
			XULONG          low;
			XUCHAR          day,
							month,
							year,
							hour,
							minute,
							sec;
			XI64GetLong(&fileInfo.st_size, &hi, &low);
			/* (word) ( ((year - 1980) << 9) | (month << 5) | day); month : 1 - 12, day: 1 - 31 */
			/* (word) ( (hour << 11) | (minute << 5) | sec) */
			year = (XUCHAR) ((XULONG) (long) fileInfo.st_x_atime.date >> 9u) - 20u;	/* Years start in 1980; + 80 - 100 */
			month = (XUCHAR) (((XULONG) (long) fileInfo.st_x_atime.date >> 5u) & 0xFu);
			day = (XUCHAR) ((XULONG) (long) fileInfo.st_x_atime.date & 0x1Fu);
			hour = (XUCHAR) ((XULONG) (long) fileInfo.st_x_atime.time >> 11u);
			minute = (XUCHAR) (((XULONG) (long) fileInfo.st_x_atime.time >> 5u) & 0x3Fu);
			sec = 2u * (XUCHAR) ((XULONG) (long) fileInfo.st_x_atime.time & 0x1Fu);
			XDEBUG_MILESTONE_1(XDEBUG_LABU_MSG_FLAG, "Found File %s", LogFileName);
			XDEBUG_MILESTONE_4(XDEBUG_LABU_MSG_FLAG, " Size %ld_%lu. %d blocks (* %d size).", hi, low, fileInfo.st_blocks, fileInfo.st_blksize);
			XDEBUG_MILESTONE_6(XDEBUG_LABU_MSG_FLAG, " Date %u/%u/%02u @ %02u:%02u:%02u", day, month, year, hour, minute, sec);
		} else {
			XDEBUG_MILESTONE_2(XDEBUG_LABU_MSG_FLAG, "Didn't Find File %s (%d)", LogFileName, fsStat);
		}
#endif											 /* 0 */
	}
	XDEBUG_MILESTONE_0(XDEBUG_LABU_MSG_FLAG, "Done.");
#endif											 /* XTVSER_CONFIG_MW_MI_SLAVE */
	return;
}
#endif											 /* XDEBUG_STANDALONE */

#ifdef XDEBUG_CONFIG_NETWORKING
/*---------------------------------------------------------------------------*/
/** @brief Download the D2D files via TFTP
  @return void
  */
XSTATUS XDEBUG_Download_D2D_Files(XUCHAR req_file)
	/*---------------------------------------------------------------------------*/
{
#ifndef XTVSER_CONFIG_MW_MI_SLAVE
	XUCHAR          min_file;
	XUCHAR          max_file;
	XUCHAR          cur_file;
	char            LogFileName[20];	/* current log file name */
	XBOOL           exists;
	XDEBUG_DEFINE_FUNC(XDEBUG_Download_D2D_Files)
		;

	if (XDEBUG_Memory_Flags == NULL) {
		return XSTATUS_ERROR;
	}

	if (req_file == (XUCHAR) - 1) {
		min_file = 0u;
		max_file = MAX_DISK_FILES + LOOP_EXTRA_SIZE;
	} else {
		min_file = (max_file = req_file);
	}
	XDEBUG_MILESTONE_2(XDEBUG_LABU_MSG_FLAG, "Sending D2D Files from %d to %d...", min_file, max_file);
	for (cur_file = min_file; cur_file <= max_file; cur_file++) {
		(void) GetFileName(cur_file, LogFileName);
		exists = XFALSE;
		(void) XDBG_FS_CheckExist(LogFileName, &exists);
		if (XTRUE == exists) {
			if (UDP_Initialized == XTRUE) {
				Flush_TFTP();
				TFTP_Put(LogFileName, NULL);
			} else {
				XDEBUG_WARNING_0(XDEBUG_UART_MSG_FLAG, "Not Sending because UDP not initialized!");
			}
		}
	}
	XDEBUG_MILESTONE_0(XDEBUG_LABU_MSG_FLAG, "Done.");
#endif											 /* XTVSER_CONFIG_MW_MI_SLAVE */
	return XSTATUS_OK;
}
#endif											 /* XDEBUG_CONFIG_NETWORKING */

#ifndef XDEBUG_STANDALONE
/*---------------------------------------------------------------------------*/
/** @brief  Delete all the D2D files on this disk
  @return void
  */
XSTATUS XDEBUG_Delete_D2D_Files(void)
	/*---------------------------------------------------------------------------*/
{
#ifndef XTVSER_CONFIG_MW_MI_SLAVE
	XSTATUS         status;
	unsigned int    i;
	char            LogFileName[20];	/* current log file name */
	XBOOL           exists;
	XDEBUG_DEFINE_FUNC(XDEBUG_Delete_D2D_Files)
		;

	if (XDEBUG_Memory_Flags == NULL) {
		return XSTATUS_NOT_AVAILABLE;
	}

	XDEBUG_MILESTONE_0(XDEBUG_LABU_MSG_FLAG, "Looking for D2D Files...");

#ifdef XDEBUG_CONFIG_SUPPORT_DISK_PRINT
	XDEBUG_Memory_Flags[XDEBUG_CUR_DISK_NUMBER] = 0u;
	(void) XDBG_FS_Close(Log_File_Handle);
#endif

	for (i = 0u; i <= (MAX_DISK_FILES + LOOP_EXTRA_SIZE); i++) {
		(void) DISKPRINT_GetFileName(LogFileName, (int) i);
		exists = XFALSE;
		(void) XDBG_FS_CheckExist(LogFileName, &exists);
		if (XTRUE == exists) {
			status = XDBG_FS_Delete(LogFileName);
			XDEBUG_MILESTONE_2(XDEBUG_LABU_MSG_FLAG, "Deletion of %s returned %d", LogFileName, status);
		}
	}

	XDEBUG_MILESTONE_0(XDEBUG_LABU_MSG_FLAG, "Done.");
#ifdef XDEBUG_CONFIG_SUPPORT_DISK_PRINT
	/* Force a start from 0 */
	XDEBUG_Memory_Flags[XDEBUG_CUR_DISK_NUMBER] = 0xFFFFFFFF;
	(void) XDEBUG_StartNewLogFile();
#endif
#endif											 /* XTVSER_CONFIG_MW_MI_SLAVE */
	return XSTATUS_OK;
}
#endif											 /* XDEBUG_STANDALONE */

#ifdef XDEBUG_CONFIG_SUPPORT_ZLIB
#include "../../zlib/inc/zlib.h"
#include "xmalloc.h"
#define ZLIB_BUFFER_SIZE (16384)
static char     CompressIn[ZLIB_BUFFER_SIZE];
static char     CompressOut[ZLIB_BUFFER_SIZE];

XSTATUS         CompressFile(char *filein, char *fileout, int window_bits, int mem_level, int level);
void           *local_calloc(voidpf opaque, size_t count, size_t eltsize);
void            local_free(voidpf opaque, void *ptr);

void           *local_calloc(voidpf opaque, size_t count, size_t eltsize)
{
	return xcalloc(count, eltsize);
}

void local_free(voidpf opaque, void *ptr)
{
	xfree(ptr);
	return;
}

XSTATUS CompressFile(char *filein, char *fileout, int window_bits, int mem_level, int level)
{
	int             ret,
					int             flush;
	unsigned        have;
	z_stream        strm;
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
#ifdef ENABLE_LP64_SUPPORT
	XLONG   fd_in;
	XLONG   fd_out;
#else
	samFileHandle   fd_in;
	samFileHandle   fd_out;
#endif
        SAM_STATUS      fsStat;
#else
        xtvfsFile       fd_in;
	xtvfsFile       fd_out;
        XTVFSSTATUS     fsStat;
#endif
	int             bytesWritten;
	int             len;


	XDEBUG_DEFINE_FUNC(CompressFile)
		;
	XDEBUG_MILESTONE_2(XDEBUG_LABU_MSG_FLAG, "Asked to compress %s to %s", filein, fileout);

	strm.zalloc = Z_NULL;
	strm.zalloc = local_calloc;
	strm.zfree = Z_NULL;
	strm.zfree = local_free;
	strm.opaque = Z_NULL;
	strm.next_in = (unsigned char *) CompressIn;

#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
        if ((fsStat = SAM_Open(XDEBUG_SAM_CLIENT_ID,filein,SAM_MODE_READ,NULL, &fd_in)) != SAM_OK) {
		XDEBUG_WARNING_2(XDEBUG_LABU_MSG_FLAG, "SAM_Open (%s) returned 0x%X!", filein, fsStat);
		return XSTATUS_ERROR;
	}

	/* For some reason, we can't use XFS_MODE_WRITE here */
	if ((fsStat = SAM_Open(XDEBUG_SAM_CLIENT_ID,fileout,SAM_MODE_RDWR | SAM_MODE_CREATE,NULL, &fd_out)) != SAM_OK) {
		XDEBUG_WARNING_2(XDEBUG_LABU_MSG_FLAG, "SAM_Open (%s) returned 0x%X!", fileout, fsStat);
		(void) SAM_Close(XDEBUG_SAM_CLIENT_ID,fd_in);
		return XSTATUS_ERROR;
	}
#else
	if ((fsStat = XTVFS_Open(filein, XFS_MODE_READ, NULL, &fd_in)) != XTVFS_SUCCEED) {
		XDEBUG_WARNING_2(XDEBUG_LABU_MSG_FLAG, "XTVFS_Open (%s) returned 0x%X!", filein, fsStat);
		return XSTATUS_ERROR;
	}

	/* For some reason, we can't use XFS_MODE_WRITE here */
	if ((fsStat = XTVFS_Open(fileout, XFS_MODE_RDWR | XFS_MODE_CREATE, NULL, &fd_out)) != XTVFS_SUCCEED) {
		XDEBUG_WARNING_2(XDEBUG_LABU_MSG_FLAG, "XTVFS_Open (%s) returned 0x%X!", fileout, fsStat);
		(void) XTVFS_Close(fd_in);
		return XSTATUS_ERROR;
	}
#endif
#if 0
	/* Basic zlib */
	ret = deflateInit(&strm, level);
#endif
	/* gzip */
	/* Memory Usage (from the zlib technical documents) = (1 << (windowBits+2)) + (1 << (memLevel+9)) */
	/* The default is (1 << (15 + 2)) + (1 << (8+9)) = 131072 + 131072 = 262144 (256KB) */
	/* The windowBits specify compression capacity, while memLevel controls speed */
	/* negative windowBits removes the zlib header. windowsBits > 16 adds a gzip header */
	/* 15, 8 */
	ret = deflateInit2(&strm, level, Z_DEFLATED, window_bits, mem_level, Z_DEFAULT_STRATEGY);
	if (ret != Z_OK) {
		XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG, "deflateInit returned %d!", ret);
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
                (void) SAM_Close(XDEBUG_SAM_CLIENT_ID,fd_in);
		(void) SAM_Close(XDEBUG_SAM_CLIENT_ID,fd_out);
#else
		(void) XTVFS_Close(fd_in);
		(void) XTVFS_Close(fd_out);
#endif
		return XSTATUS_ERROR;
	}

#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
        do {
		fsStat = SAM_Read(XDEBUG_SAM_CLIENT_ID,fd_in,CompressIn,ZLIB_BUFFER_SIZE,&len);
		if (fsStat != SAM_OK) {
			XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG, "Error reading from disk (0x%X)!", fsStat);
            (void) SAM_Close(XDEBUG_SAM_CLIENT_ID,fd_in);
            (void) SAM_Close(XDEBUG_SAM_CLIENT_ID,fd_out);
			(void) deflateEnd(&strm);
			return XSTATUS_ERROR;
		} else if (len == ZLIB_BUFFER_SIZE) {
			flush = Z_NO_FLUSH;
		} else {
			flush = Z_FINISH;
		}

		strm.avail_in = len;
		strm.next_in = (unsigned char *) CompressIn;
		do {
			strm.avail_out = ZLIB_BUFFER_SIZE;
			strm.next_out = (unsigned char *) CompressOut;
			ret = deflate(&strm, flush);
			XDEBUG_ASSERT(ret != Z_STREAM_ERROR);
			have = ZLIB_BUFFER_SIZE - strm.avail_out;

			if (SAM_OK != SAM_Write(XDEBUG_SAM_CLIENT_ID,fd_out, CompressOut, have, &bytesWritten) || (have != bytesWritten)) {
				(void) SAM_Close(XDEBUG_SAM_CLIENT_ID,fd_in);
				(void) SAM_Close(XDEBUG_SAM_CLIENT_ID,fd_out);
				(void) deflateEnd(&strm);
				return XSTATUS_ERROR;
			}
		} while (strm.avail_out == 0);
		XDEBUG_ASSERT(strm.avail_in == 0);
	} while (flush != Z_FINISH);
#else
	do {
		fsStat = XTVFS_ReadEx(fd_in, CompressIn, ZLIB_BUFFER_SIZE, &len);
		if (fsStat != XTVFS_SUCCEED) {
			XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG, "Error reading from disk (0x%X)!", fsStat);
			(void) XTVFS_Close(fd_in);
			(void) XTVFS_Close(fd_out);
			(void) deflateEnd(&strm);
			return XSTATUS_ERROR;
		} else if (len == ZLIB_BUFFER_SIZE) {
			flush = Z_NO_FLUSH;
		} else {
			flush = Z_FINISH;
		}

		strm.avail_in = len;
		strm.next_in = (unsigned char *) CompressIn;
		do {
			strm.avail_out = ZLIB_BUFFER_SIZE;
			strm.next_out = (unsigned char *) CompressOut;
			ret = deflate(&strm, flush);
			XDEBUG_ASSERT(ret != Z_STREAM_ERROR);
			have = ZLIB_BUFFER_SIZE - strm.avail_out;
			if (XTVFS_SUCCEED != XTVFS_WriteEx(fd_out, CompressOut, have, &bytesWritten) || (have != bytesWritten)) {
				(void) XTVFS_Close(fd_in);
				(void) XTVFS_Close(fd_out);
				(void) deflateEnd(&strm);
				return XSTATUS_ERROR;
			}
		} while (strm.avail_out == 0);
		XDEBUG_ASSERT(strm.avail_in == 0);
	} while (flush != Z_FINISH);
#endif
	XDEBUG_ASSERT(ret == Z_STREAM_END);
	(void) deflateEnd(&strm);
	XDEBUG_WARNING_0(XDEBUG_LABU_MSG_FLAG, "Done!");

#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
        (void) SAM_Close(XDEBUG_SAM_CLIENT_ID,fd_in);
	(void) SAM_Close(XDEBUG_SAM_CLIENT_ID,fd_out);
#else
	(void) XTVFS_Close(fd_in);
	(void) XTVFS_Close(fd_out);
#endif
	return XSTATUS_OK;
}
#endif											 /* XDEBUG_CONFIG_SUPPORT_ZLIB */

void XDEBUG_Test(XULONG p1)
{
	XDEBUG_DEFINE_FUNC(XDEBUG_Test)
		;
	XDEBUG_MILESTONE_2(XDEBUG_LABU_MSG_FLAG, "Asked to run XDEBUG Test %lu (0x%lX)!!!", p1, p1);
#ifdef XDEBUG_CONFIG_SUPPORT_ZLIB
	/* Format is: 0xGWMLFF, where G is 1 for GZIP (+16 to window_bits), W is an index to windowBits ([0,7] = [8,15]), M=mem_level [0,8]), L is the compression level [0,9], and FF is the file index */
	if (p1 >= 0x100u) {
		int             file;
		XBOOL           gzip;
		int             window_bits;
		int             mem_level;
		int             level;
		XSTATUS         status;
		char            infile[40];
		char            outfile[40];
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
                SAM_STATUS      fsStat;
                SAMXTVFSFileStatus  fileInfo;
#else
		XTVFSSTATUS     fsStat;
		XTVFSFileStatus fileInfo;
#endif
		XLONG           hi;
		XULONG          low;

		file = (p1 & 0xFFuL);
		gzip = (p1 & 0xF00000uL) ? XTRUE : XFALSE;
		window_bits = ((p1 & 0x0F0000uL) >> 16u) + 8u;
		mem_level = ((p1 & 0x00F000uL) >> 12u);
		level = ((p1 & 0x000F00) >> 8u);
		(void) GetFileName(file, infile);
		strcpy(outfile, infile);
		sprintf(&outfile[strlen(outfile) - (size_t) 4], ".zlb");
		/* Test extension */
		sprintf(outfile, "%X.zlb", p1);
		XDEBUG_MILESTONE_6(XDEBUG_LABU_MSG_FLAG, "About to compress %s to %s (%s W:%d, M:%d, L:%d)...", infile, outfile, (gzip == XTRUE) ? "gzip" : "zlib", window_bits, mem_level, level);
		if (gzip == XTRUE) {
			window_bits += 16;
		}
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
                if ((fsStat = SAM_Stat(XDEBUG_SAM_CLIENT_ID,infile, &fileInfo)) != SAM_OK) {
			XDEBUG_ERROR_2(XDEBUG_LABU_MSG_FLAG, "Can't get status for %s (%d)", infile, fsStat);
			return;
		}
#else
		if ((fsStat = XTVFS_stat(infile, &fileInfo)) != XTVFS_SUCCEED) {
			XDEBUG_ERROR_2(XDEBUG_LABU_MSG_FLAG, "Can't get status for %s (%d)", infile, fsStat);
			return;
		}
#endif

		XI64GetLong(&fileInfo.st_size, &hi, &low);
		XDEBUG_MILESTONE_3(XDEBUG_LABU_MSG_FLAG, "Starting size is %ld_%lu: time is %s", hi, low, XDEBUG_Get_Current_Time(NULL, XFALSE));

		status = CompressFile(infile, outfile, window_bits, mem_level, level);
		XDEBUG_MILESTONE_1(XDEBUG_LABU_MSG_FLAG, "Compression returned %d!", status);
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
                if ((fsStat = SAM_Stat(XDEBUG_SAM_CLIENT_ID,outfile, &fileInfo)) != SAM_OK) {
			XDEBUG_ERROR_2(XDEBUG_LABU_MSG_FLAG, "Can't get status for %s (%d)", outfile, fsStat);
			return;
		}
#else
		if ((fsStat = XTVFS_stat(outfile, &fileInfo)) != XTVFS_SUCCEED) {
			XDEBUG_ERROR_2(XDEBUG_LABU_MSG_FLAG, "Can't get status for %s (%d)", outfile, fsStat);
			return;
		}
#endif

		XI64GetLong(&fileInfo.st_size, &hi, &low);
		XDEBUG_MILESTONE_3(XDEBUG_LABU_MSG_FLAG, "Ending size is %ld_%lu: time is %s", hi, low, XDEBUG_Get_Current_Time(NULL, XFALSE));

	} else if (p1 == 99u) {
		/* GZIP */
		XDEBUG_Test(0x178600);
		/* Default */
		XDEBUG_Test(0x078600);
		/* High Compression */
		XDEBUG_Test(0x078900);
		/* Very Low Compression */
		XDEBUG_Test(0x078100);
		/* Very Low mem_level */
		XDEBUG_Test(0x071600);
		/* Medium mem_level */
		XDEBUG_Test(0x074600);
		/* Very Low window_bits */
		XDEBUG_Test(0x018600);
		/* Medium window_bits */
		XDEBUG_Test(0x048600);
	}
#endif											 /* XDEBUG_CONFIG_SUPPORT_ZLIB */
	return;
}

void XDEBUG_Perform_Unit_Test()
{
	XDEBUG_DEFINE_FUNC(XDEBUG_Perform_Unit_Test)
		;
	if (Unit_Test_Code & 0x80000000uL) {
		XDEBUG_UNIT_TEST func;
		func = (XDEBUG_UNIT_TEST) XDEBUG_Memory_Flags[XDEBUG_COMP_UNITTEST_POS + (Unit_Test_Code - 0x80000000uL)];
		(*func) (Unit_Test_Sub_Code);
		/* Component Unit Test */
	} else {
		switch (Unit_Test_Code) {
#if !defined(XDEBUG_STANDALONE)
			case XDEBUG_SYSTEM_INFO:
				break;

			case DISPLAY_D2D_FILES:
				XDEBUG_Display_D2D_Files();
				break;
#if defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT)
			case START_NEW_D2D_FILE:
				(void) XDEBUG_StartNewLogFile();
				break;
#endif
#if defined (XDEBUG_CONFIG_READ_D2D)
			case READ_D2D_FILES_ALL:
				Read_D2D_File((XULONG) - 1, 0u, NULL, 0u);
				break;

			case READ_D2D_FILES_FIRST_100:
				Read_D2D_File((XULONG) - 1, 0u, NULL, 100u);
				break;

			case READ_D2D_FILES_LAST_1MB:
				{
#ifndef XTVSER_CONFIG_MW_MI_SLAVE
					XI64            zero;
					XI64            offset;
					XI64            difference;

					XI64SetLong(&zero, 0, 0u);
					XI64SetLong(&offset, 0, 1u * 1024u * 1024u);
					XI64Sub(&difference, &zero, &offset);

					Read_D2D_File((XULONG) - 1, 1u, &difference, 0u);
#endif											 /* !XTVSER_CONFIG_MW_MI_SLAVE */
				}
				break;
#endif											 /* XDEBUG_CONFIG_READ_D2D */

#ifdef XDEBUG_CONFIG_NETWORKING
			case DOWNLOAD_D2D_FILES:
				(void) XDEBUG_Download_D2D_Files((XUCHAR) Unit_Test_Sub_Code);
				break;
#endif											 /* XDEBUG_CONFIG_NETWORKING */

			case DELETE_D2D_FILES:
				(void) XDEBUG_Delete_D2D_Files();
				break;

#ifdef XDEBUG_CONFIG_NETWORKING
			case TOGGLE_SERIAL:
				XDEBUG_Memory_Flags[D2S_DEST_POS] = E_TARGET_SERIAL;
				XDEBUG_SERIAL_OUT("9999 ^00000000 !MIL -XDBG >#### Switch to sending to RS-232\r\n");
				break;
			case TOGGLE_UDP:
				if (UDP_Initialized == XTRUE) {
					XDEBUG_Memory_Flags[D2S_DEST_POS] = E_TARGET_UDP;
					XDEBUG_SERIAL_OUT("9999 ^00000000 !MIL -XDBG >#### Switch to sending to UDP\r\n");
				} else {
					XDEBUG_SERIAL_OUT("9999 ^00000000 !ERR -XDBG >#### Not switching since IP not ready!\r\n");
				}
				break;
			case TOGGLE_TCP:
				if (UDP_Initialized == XTRUE) {
					XDEBUG_Memory_Flags[D2S_DEST_POS] = E_TARGET_TCP;
					XDEBUG_SERIAL_OUT("9999 ^00000000 !MIL -XDBG >#### Switch to sending to TCP\r\n");
				} else {
					XDEBUG_SERIAL_OUT("9999 ^00000000 !ERR -XDBG >#### Not switching since IP not ready!\r\n");
				}
				break;
#endif											 /* XDEBUG_CONFIG_NETWORKING */

#ifdef XDEBUG_CONFIG_NETWORKING
			case INITIALIZE_IP:
				(void) GetIPFromPM();
				(void) Init_IP();
				break;
#endif											 /* XDEBUG_CONFIG_NETWORKING */

#ifdef XDEBUG_CONFIG_NETWORKING
			case REFRESH_DHCP:
				Refresh_DHCP();
				break;
#endif											 /* XDEBUG_CONFIG_NETWORKING */

#ifdef XDEBUG_CONFIG_NETWORKING
			case RELEASE_DHCP:
				Release_DHCP();
				break;
#endif											 /* XDEBUG_CONFIG_NETWORKING */

#ifdef XDEBUG_CONFIG_NETWORKING
			case FLUSH_TFTP:
				Flush_TFTP();
				break;
#endif											 /* XDEBUG_CONFIG_NETWORKING */

#ifdef XDEBUG_CONFIG_NETWORKING_CALLBACK
			case INCIDENT_REPORT:
				Incident_Report();
				break;
#endif											 /* XDEBUG_CONFIG_NETWORKING_CALLBACK */
			case SAVE_CONFIG:
				(void) XDEBUG_SaveCurrentConfig();
				break;
			case LOAD_CONFIG:
				(void) XDEBUG_LoadCurrentConfig();
				break;
			case DELETE_CONFIG:
				(void) XDEBUG_DeleteCurrentConfig();
				break;

			case DISPLAY_DISK_LISTING:
#ifndef XTVSER_CONFIG_MW_MI_SLAVE
#ifndef XTVSER_DISABLE_XTVFS
				/* XTVFS internal function -- prototyped above */
				dir("\\", "*");
#endif
#endif
				break;

			case COMPONENTS_VERSION:
				XDEBUG_Print_Version();
				break;

#if defined(XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT) && defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT)
			case SWITCH_D2S:
				XDEBUG_SwitchOutput(UART_TYPE_BUF_MAGIC);
				break;
			case SWITCH_D2D:
				XDEBUG_SwitchOutput(DISK_TYPE_BUF_MAGIC);
				break;
			case SWITCH_NONE:
				XDEBUG_SwitchOutput(NONE_TYPE_BUF_MAGIC);
				break;
#endif

#if defined(XDEBUG_CONFIG_DEBUG_ON_DEMAND) && defined(XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT)
			case DUMP_BUFFER:
				SERIALPRINT_Write_Current_Buffer(XFALSE, 0u);
				break;
			case DUMP_BUFFER_SMART:
				SERIALPRINT_Write_Current_Buffer(XTRUE, 0u);
				break;
#endif											 /* defined(XDEBUG_CONFIG_DEBUG_ON_DEMAND) && !defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT) */

			case TEST_LONG_MESSAGE:
				XDEBUG_MILESTONE_0(0u, Test_Long_Msg);

				XDEBUG_MILESTONE_2(0u, "msg_size=%d, %s", strlen(Test_Long_Msg), Test_Long_Msg);

				XDEBUG_MILESTONE_0(0u, "This is a 200 character msg: 012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890");

				XDEBUG_MILESTONE_0(XDEBUG_RAW_MSG_FLAG, "This is a 200 character RAW: 012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890");

				XDEBUG_MILESTONE_0(0u, "This is a 260 character msg: 012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890");

				XDEBUG_MILESTONE_0(XDEBUG_RAW_MSG_FLAG, "This is a 260 character msg: 012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890123456789012345678901234567890");

				XDEBUG_MILESTONE_0(0u, "This is all printable chars !\"#$%%&'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_`abcdefghijklmnopqrstuvwxyz{|}~");

				/* XDEBUG_FullPrintf(unsigned char , unsigned char * file_name, unsigned char * func_name, int line, unsigned long flags, const char *format, ...) */
				/* XDEBUG_Printf(unsigned char  group_id, unsigned long level_flags, const char *format, ...) */
				{
					XUCHAR tmp_comp_id;
					RUNTIME_GetCompId("XDBG", &tmp_comp_id);
					(void) XDEBUG_Printf(tmp_comp_id, XDEBUG_LEVEL_ERROR, "printf \"Error\" test %d", 1);
					(void) XDEBUG_Printf(tmp_comp_id, XDEBUG_LEVEL_WARNING, "printf \"Warning\" test %d,%d", 2, 2);
					(void) XDEBUG_FullPrintf(tmp_comp_id, NULL, NULL, 0, XDEBUG_LEVEL_MILESTONE, "No Info");
					(void) XDEBUG_FullPrintf(tmp_comp_id, "file.c", NULL, 0, XDEBUG_LEVEL_MILESTONE, "File Info");
					(void) XDEBUG_FullPrintf(tmp_comp_id, "file2.c", "func.c", 0, XDEBUG_LEVEL_MILESTONE, "File Func Info");
					(void) XDEBUG_FullPrintf(tmp_comp_id, NULL, NULL, 123, XDEBUG_LEVEL_MILESTONE, "Line only");
					(void) XDEBUG_FullPrintf(tmp_comp_id, "file3.c", NULL, 75, XDEBUG_LEVEL_MILESTONE, "File Line");
				}

#ifdef OTV_XDEBUG_SUPPORT
				XDEBUG_Otv_Text_Msg((XUSHORT) strlen(Test_Long_Msg), Test_Long_Msg);
#endif
				break;

			case TEST_ASCII_CHARACTERS:
				PrintCharacters(0u, 127u);
				break;

			case TEST_ALL_CHARACTERS:
				PrintCharacters(0u, 255u);
				break;

#ifdef XDEBUG_CONFIG_SCRAMBLE
			case SCRAMBLE_MEMORY_FULL:
				ScrambleMemory(XTRUE);
				break;
			case SCRAMBLE_MEMORY_BUFFER:
				ScrambleMemory(XFALSE);
				break;
#endif
			case TEST_FATAL_ERROR:
			case TEST_FAILED_ASSERT:
			case TEST_CLEAR_ASSERT:
				/* Has to be done from the calling task! */
				break;

			case TEST_ERROR_MACROS:
				Test_Macros_1();
				break;

			case ABNORMAL_STB_KILL:
				Kill_Stb();
				break;

			case TEST_XCOM_INTERFACE:
				Test_Xcom_Msgs();
				break;
#endif											 /* !XDEBUG_STANDALONE */
			case TEST_STACK_CHECK:
				Test_Stack();
				break;

			default:
				break;
		}
	}
	Unit_Test_Code = (XULONG) LAST_UNIT_TEST;
}

static char    *na = "  N/A";

static void Reserve_Stubs(void)
{
	/* Start by saving space for the following components */
	/* TODO: Remove this when the component no longer uses XDEBUG_G_whatever */

	/* Components that only exist in DTV and/or only need registration for DTV */
#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
	strncpy((void *) &XDEBUG_Memory_Flags[XDEBUG_COMP_STR_POS + XDEBUG_G_PSC], "PSC", (size_t) 4);
	strncpy((void *) &XDEBUG_Memory_Flags[XDEBUG_COMP_STR_POS + XDEBUG_G_XSET], "XSET", (size_t) 4);
	strncpy((void *) &XDEBUG_Memory_Flags[XDEBUG_COMP_STR_POS + XDEBUG_G_CTLG], "CTLG", (size_t) 4);
	strncpy((void *) &XDEBUG_Memory_Flags[XDEBUG_COMP_STR_POS + XDEBUG_G_XSEG], "XSEG", (size_t) 4);
	strncpy((void *) &XDEBUG_Memory_Flags[XDEBUG_COMP_STR_POS + XDEBUG_G_SUPP], "SUPP", (size_t) 4);
	strncpy((void *) &XDEBUG_Memory_Flags[XDEBUG_COMP_STR_POS + XDEBUG_G_XFS], "XFS", (size_t) 4);
	strncpy((void *) &XDEBUG_Memory_Flags[XDEBUG_COMP_STR_POS + XDEBUG_G_PVR], "PVR", (size_t) 4);
	strncpy((void *) &XDEBUG_Memory_Flags[XDEBUG_COMP_STR_POS + XDEBUG_G_PANL], "PANL", (size_t) 4);
	strncpy((void *) &XDEBUG_Memory_Flags[XDEBUG_COMP_STR_POS + XDEBUG_G_XUTL], "XUTL", (size_t) 4);
	strncpy((void *) &XDEBUG_Memory_Flags[XDEBUG_COMP_STR_POS + XDEBUG_G_XPSH], "XPSH", (size_t) 4);
	strncpy((void *) &XDEBUG_Memory_Flags[XDEBUG_COMP_STR_POS + XDEBUG_G_EPG], "EPG", (size_t) 4);
	strncpy((void *) &XDEBUG_Memory_Flags[XDEBUG_COMP_STR_POS + XDEBUG_G_CRID], "CRID", (size_t) 4);
	strncpy((void *) &XDEBUG_Memory_Flags[XDEBUG_COMP_STR_POS + XDEBUG_G_XDB], "XDB", (size_t) 4);
	strncpy((void *) &XDEBUG_Memory_Flags[XDEBUG_COMP_STR_POS + XDEBUG_G_XOS], "XOS", (size_t) 4);
	strncpy((void *) &XDEBUG_Memory_Flags[XDEBUG_COMP_STR_POS + XDEBUG_G_XDEV], "XDEV", (size_t) 4);
	strncpy((void *) &XDEBUG_Memory_Flags[XDEBUG_COMP_STR_POS + XDEBUG_G_SERS], "SERS", (size_t) 4);
	strncpy((void *) &XDEBUG_Memory_Flags[XDEBUG_COMP_STR_POS + XDEBUG_G_XBGT], "XBGT", (size_t) 4);
	strncpy((void *) &XDEBUG_Memory_Flags[XDEBUG_COMP_STR_POS + XDEBUG_G_XCLT], "XCLT", (size_t) 4);
	strncpy((void *) &XDEBUG_Memory_Flags[XDEBUG_COMP_STR_POS + XDEBUG_G_XDAT], "XDAT", (size_t) 4);
	strncpy((void *) &XDEBUG_Memory_Flags[XDEBUG_COMP_STR_POS + XDEBUG_G_XRPC], "XRPC", (size_t) 4);
#endif
	/* Common components that need registration */
	strncpy((void *) &XDEBUG_Memory_Flags[XDEBUG_COMP_STR_POS + XDEBUG_G_MDI], "MDI", (size_t) 4);
	strncpy((void *) &XDEBUG_Memory_Flags[XDEBUG_COMP_STR_POS + XDEBUG_G_STB], "STB", (size_t) 4);
	strncpy((void *) &XDEBUG_Memory_Flags[XDEBUG_COMP_STR_POS + XDEBUG_G_HARM], "HARM", (size_t) 4);
#ifndef XTVSER_CONFIG_PROJECT_DIRECTV
	/* XTV6-only components that need registration */
	strncpy((void *) &XDEBUG_Memory_Flags[XDEBUG_COMP_STR_POS + XDEBUG_G_VER], "VER", (size_t) 4);
#ifdef XTVSER_CONFIG_MS_ON
	strncpy((void *) &XDEBUG_Memory_Flags[XDEBUG_COMP_STR_POS + XDEBUG_G_MS], "MS", (size_t) 4);
#endif /* XTVSER_CONFIG_MS_ON */
	strncpy((void *) &XDEBUG_Memory_Flags[XDEBUG_COMP_STR_POS + XDEBUG_G_MSP], "MSP", (size_t) 4);
#ifdef XTVSER_CONFIG_CTM_FT_ON
	strncpy((void *) &XDEBUG_Memory_Flags[XDEBUG_COMP_STR_POS + XDEBUG_G_CTM_FT], "CTM_FT", (size_t) 4);
#endif /* XTVSER_CONFIG_CTM_FT_ON */
#ifdef XTVSER_CONFIG_PDM_ON
	strncpy((void *) &XDEBUG_Memory_Flags[XDEBUG_COMP_STR_POS + XDEBUG_G_PDM], "PDM", (size_t) 4);
#endif
	strncpy((void *) &XDEBUG_Memory_Flags[XDEBUG_COMP_STR_POS + XDEBUG_G_PDLM], "PDLM", (size_t) 4);
	strncpy((void *) &XDEBUG_Memory_Flags[XDEBUG_COMP_STR_POS + XDEBUG_G_PDB], "PDB", (size_t) 4);
	strncpy((void *) &XDEBUG_Memory_Flags[XDEBUG_COMP_STR_POS + XDEBUG_G_SQLITE3], "SQLITE3", (size_t) 4);
#endif
#ifdef FUSION_PVR_PLAYBACK_SUPPORT
	strncpy((void *) &XDEBUG_Memory_Flags[XDEBUG_COMP_STR_POS + XDEBUG_G_FUSION_WRAPPER], "FUSION_WRAPPER", (size_t) 4);
#endif
	return;
}

void Register_Stubs(void)
{
	XUCHAR          temp_comp_id;
	/* Now register them (to store the version string, unit test, and default levels info */
	/* TODO: Remove this when the component registers itself */
	/* Components that only exist in DTV and/or only need registration for DTV */
#if !defined(XDEBUG_STANDALONE) || defined(XDEBUG_CONFIG_REGISTER_STUBS_FOR_STANDALONE)
#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
	(void) XDEBUG_RegisterComp("PSC", &temp_comp_id, XTRUE, EXTRA_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
	(void) XDEBUG_RegisterComp("XSET", &temp_comp_id, XTRUE, EXTRA_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
	(void) XDEBUG_RegisterComp("CTLG", &temp_comp_id, XTRUE, EXTRA_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
	(void) XDEBUG_RegisterComp("XSEG", &temp_comp_id, XTRUE, EXTRA_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
	(void) XDEBUG_RegisterComp("SUPP", &temp_comp_id, XTRUE, EXTRA_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
	(void) XDEBUG_RegisterComp("XFS", &temp_comp_id, XTRUE, EXTRA_DEBUG | XDEBUG_BIT_ID(XDEBUG_LEVEL_ALL_OLD), NULL, XDEBUG_UNIT_TEST_NONE);
	(void) XDEBUG_RegisterComp("PVR", &temp_comp_id, XTRUE, EXTRA_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
	(void) XDEBUG_RegisterComp("PANL", &temp_comp_id, XTRUE, EXTRA_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
	(void) XDEBUG_RegisterComp("XUTL", &temp_comp_id, XTRUE, EXTRA_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
	(void) XDEBUG_RegisterComp("XPSH", &temp_comp_id, XTRUE, EXTRA_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
	(void) XDEBUG_RegisterComp("EPG", &temp_comp_id, XTRUE, EXTRA_DEBUG | XDEBUG_BIT_ID(XDEBUG_LEVEL_ALL_OLD), NULL, XDEBUG_UNIT_TEST_NONE);
	(void) XDEBUG_RegisterComp("CRID", &temp_comp_id, XFALSE, EXTRA_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
	(void) XDEBUG_RegisterComp("XDB", &temp_comp_id, XFALSE, EXTRA_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
	(void) XDEBUG_RegisterComp("XOS", &temp_comp_id, XFALSE, EXTRA_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
	(void) XDEBUG_RegisterComp("XDEV", &temp_comp_id, XTRUE, EXTRA_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
	(void) XDEBUG_RegisterComp("SERS", &temp_comp_id, XTRUE, EXTRA_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
	(void) XDEBUG_RegisterComp("XBGT", &temp_comp_id, XTRUE, EXTRA_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
	(void) XDEBUG_RegisterComp("XCLT", &temp_comp_id, XTRUE, EXTRA_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
	(void) XDEBUG_RegisterComp("STB", &temp_comp_id, XTRUE, EXTRA_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
	(void) XDEBUG_RegisterComp("HARM", &temp_comp_id, XTRUE, EXTRA_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
	(void) XDEBUG_RegisterComp("XDAT", &temp_comp_id, XTRUE, EXTRA_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
	(void) XDEBUG_RegisterComp("XRPC", &temp_comp_id, XTRUE, EXTRA_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
#endif /* XTVSER_CONFIG_PROJECT_DIRECTV */
	/* Common components that need registration */
#ifdef XDEBUG_CONFIG_RUNTIME_SUPPORT
    (void) XDEBUG_RegisterComp("MDI", &temp_comp_id, XFALSE, EXTRA_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
#else
	(void) XDEBUG_RegisterComp("MDI", &temp_comp_id, XTRUE, EXTRA_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
#endif /*XDEBUG_CONFIG_RUNTIME_SUPPORT*/
#ifndef XTVSER_CONFIG_PROJECT_DIRECTV
	/* XTV6-only components that need registration */
	(void) XDEBUG_RegisterComp("EPG", &temp_comp_id, XTRUE, EXTRA_DEBUG | XDEBUG_BIT_ID(XDEBUG_LEVEL_ALL_OLD), NULL, XDEBUG_UNIT_TEST_NONE);
	(void) XDEBUG_RegisterComp("VER", &temp_comp_id, XFALSE, EXTRA_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
	(void) XDEBUG_RegisterComp("MSP", &temp_comp_id, XTRUE, EXTRA_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
#ifndef XTVSER_CONFIG_PROJECT_MOR
	(void) XDEBUG_RegisterComp("BDOM", &temp_comp_id, XFALSE, EXTRA_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
	(void) XDEBUG_RegisterComp("OTV", &temp_comp_id, XFALSE, EXTRA_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
#endif /*XTVSER_CONFIG_PROJECT_MOR*/
	(void) XDEBUG_RegisterComp("STB", &temp_comp_id, XFALSE, EXTRA_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
#ifdef XDEBUG_CONFIG_SSP_SUPPORT
	(void) XDEBUG_RegisterComp("SSP", &temp_comp_id, XFALSE, EXTRA_DEBUG, _what_string, XDEBUG_UNIT_TEST_NONE);
#endif /* XDEBUG_CONFIG_SSP_SUPPORT */
#ifdef XTVSER_CONFIG_MS_ON
#ifdef XDEBUG_CONFIG_RUNTIME_SUPPORT
    (void) XDEBUG_RegisterComp("MS", &temp_comp_id, XFALSE, EXTRA_DEBUG, MS_VersionString, XDEBUG_UNIT_TEST_NONE);
#else
	(void) XDEBUG_RegisterComp("MS", &temp_comp_id, XTRUE, EXTRA_DEBUG, MS_VersionString, XDEBUG_UNIT_TEST_NONE);
#endif /* XDEBUG_CONFIG_RUNTIME_SUPPORT*/
#endif /* XTVSER_CONFIG_MS_ON */
#ifdef XTVSER_CONFIG_CTM_FT_ON
	(void) XDEBUG_RegisterComp("CTM_FT", &temp_comp_id, XTRUE, EXTRA_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
#endif
#ifdef XTVSER_CONFIG_PDM_ON
	(void) XDEBUG_RegisterComp("PDM", &temp_comp_id, XTRUE, EXTRA_DEBUG, PDM_VersionString, XDEBUG_UNIT_TEST_NONE);
#endif /* XTVSER_CONFIG_PDM_ON */
	(void) XDEBUG_RegisterComp("PDLM", &temp_comp_id, XFALSE, EXTRA_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
	(void) XDEBUG_RegisterComp("PDB", &temp_comp_id, XFALSE, EXTRA_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
	(void) XDEBUG_RegisterComp("SQLITE3", &temp_comp_id, XFALSE, EXTRA_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
	(void) XDEBUG_RegisterComp("HARM", &temp_comp_id, XTRUE, EXTRA_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
#endif /* !XTVSER_CONFIG_PROJECT_DIRECTV */

#endif /* !defined(XDEBUG_STANDALONE) || defined(XDEBUG_CONFIG_REGISTER_STUBS_FOR_STANDALONE) */
#ifdef FUSION_PVR_PLAYBACK_SUPPORT
	(void) XDEBUG_RegisterComp("FUSION_WRAPPER", &temp_comp_id, XTRUE, EXTRA_DEBUG, NULL, XDEBUG_UNIT_TEST_NONE);
#endif
}

/*---------------------------------------------------------------------------*/
/** @brief  Load and parse the versions strings
  @return void
  */
static void Load_Version_Strings(void)
	/*---------------------------------------------------------------------------*/
{
	const char     *p;
	XULONG          i;
	XDEBUG_DEFINE_FUNC(Load_Version_Strings)
		;

#if !defined(XDEBUG_STANDALONE)
#if !defined(XTVSER_CONFIG_PROJECT_DIRECTV)
	p = XTV_VER_VersionName();
#endif											 /* XTVSER_CONFIG_PROJECT_DIRECTV) */
#if !defined(XTVSER_CONFIG_PROJECT_MOR) && !defined (XTVSER_CONFIG_PROJECT_SKYIT) && !defined(XTVSER_CONFIG_PROJECT_FOXTEL)
	/* If available, replace XTV Version with NDS Build Version */
	p = NDS_XTVSER_VersionName();
#endif											 /* !XTVSER_CONFIG_PROJECT_MOR */
#else												 /* XDEBUG_STANDALONE */
	p = "";
#endif											 /* XDEBUG_STANDALONE */

	if (p == NULL) {
		p = "";
	}

	while (*p != ':') {
		if (*p == '\0') {
			break;
		}
		p++;
	}

	if (*p == ':') {
		STB_SW_Version = ++p;
	} else {
		STB_SW_Version = na;
	}

	/* Copy to the local cached copy */
	memcpy(&XDEBUG_API_group_mask_large, &XDEBUG_Memory_Flags[XDEBUG_COMP_MASK_POS], sizeof (XDEBUG_API_group_mask_large));

	for (i = 0u; i < XDEBUG_MAX_COMPONENT; i++) {
		/*
		   memset(XDEBUG_component[i].c_name,0,sizeof(XDEBUG_component[i].c_name));
		   strncpy(XDEBUG_component[i].c_name,GET_COMP_NAME(i),4);
		   */
		if (XDEBUG_Memory_Flags[XDEBUG_COMP_STR_POS + i] != 0uL) {
			/* If there's no version string, we have a heuristic */
			if (XDEBUG_Memory_Flags[XDEBUG_COMP_VERSIONSTRING_POS + i] == 0uL) {
				XDEBUG_component[i].compile_type = COMPILED_TYPE_IS_UNKNOWN;
			} else {
				/* If we have a version string */
				p = (const char *) XDEBUG_Memory_Flags[XDEBUG_COMP_VERSIONSTRING_POS + i];
				while (*p != '\0') {
					if (!strncmp(" NONDEBUG", p, 9u)) {
						XDEBUG_component[i].compile_type = COMPILED_WITH_NONDEBUG;
						/* Forcibly disable debug for components that aren't believed to have traces */
						/* Removed due to bug 13071 */
						/* XDEBUG_CLR_MASK (i, XDEBUG_API_group_mask_large); */
						break;
					}
					if (!strncmp(" PRODUCT", p, 8u)) {
						XDEBUG_component[i].compile_type = COMPILED_AS_PRODUCT;
						break;
					}
					if (!strncmp(" release ", p, 9u)) {
						XDEBUG_component[i].compile_type = COMPILED_AS_PRODUCT;
						break;
					}
					if (!strncmp(" DEBUG", p, 6u)) {
						XDEBUG_component[i].compile_type = COMPILED_WITH_DEBUG;
						p += 6;
						break;
					}
					if (!strncmp(" debug ", p, 7u)) {
						XDEBUG_component[i].compile_type = COMPILED_WITH_DEBUG;
						p += 7;
						break;
					}
					p++;
				}																				 /* while */
				if (*p == '\0') {
					XDEBUG_component[i].compile_type = COMPILED_TYPE_IS_UNKNOWN;
				} else {
					if (XDEBUG_component[i].compile_type & COMPILED_WITH_DEBUG) {
						XUCHAR          tmp_id;
						if (XSTATUS_OK == RUNTIME_GetCompId("XFS", &tmp_id)) {
							if (i != tmp_id) {
								p += 2;
							}
						} else {
							p += 2;
						}
						/*We'll try and decide if it's FLD or LAB */
						if ((*p > '0') && (*p < '9')) {
							if ((*p - '0') < 6) {
								XDEBUG_component[i].compile_type |= COMPILED_TYPE_IS_FLD;
							}
						}
					}
				}
			}
		} else {
			XDEBUG_component[i].compile_type = COMPILED_TYPE_IS_UNKNOWN;
		}
	}
	memcpy(&XDEBUG_Memory_Flags[XDEBUG_COMP_MASK_POS], &XDEBUG_API_group_mask_large, sizeof (XDEBUG_API_group_mask_large));
}

/*===========================================================================*/
XSTATUS RUNTIME_TriggerSwitchD2S(void)
{
	XDEBUG_DEFINE_FUNC(RUNTIME_TriggerSwitchD2S)
		;

	if (XDEBUG_Memory_Flags == NULL) {
		return XSTATUS_NOT_AVAILABLE;
	}
#if defined(XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT) && defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT)
	if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == UART_TYPE_BUF_MAGIC) {
		XDEBUG_WARNING_0(0u, "D2S Already set!");
		return XSTATUS_IN_USE;
	}
	XDEBUG_MILESTONE_0(0u, "Switching to D2S");
	Unit_Test_Code = (XULONG) SWITCH_D2S;
	Unit_Test_Sub_Code = (XULONG) - 1;
	XDEBUG_Check_Unit_Test = XTRUE;
	return XSTATUS_OK;
#elif defined(XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT) && !defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT)
	XDEBUG_WARNING_0(0u, "Meaningless call; this build is D2S only!");
	return XSTATUS_IN_USE;
#elif !defined(XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT) && defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT)
	XDEBUG_WARNING_0(0u, "Meaningless call; can't switch to D2S in D2D only build!");
	return XSTATUS_NOT_AVAILABLE;
#else
	/* This should never happen */
	return XSTATUS_ERROR;
#endif
}

/*===========================================================================*/
XSTATUS RUNTIME_TriggerSwitchD2D(void)
{
	XDEBUG_DEFINE_FUNC(RUNTIME_TriggerSwitchD2D)
		;

	if (XDEBUG_Memory_Flags == NULL) {
		return XSTATUS_NOT_AVAILABLE;
	}
#if defined(XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT) && defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT)
	if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == DISK_TYPE_BUF_MAGIC) {
		XDEBUG_WARNING_0(0u, "D2D Already set!");
		return XSTATUS_IN_USE;
	}
	XDEBUG_MILESTONE_0(0u, "Switching to D2D");
	Unit_Test_Code = (XULONG) SWITCH_D2D;
	Unit_Test_Sub_Code = (XULONG) - 1;
	XDEBUG_Check_Unit_Test = XTRUE;
	return XSTATUS_OK;
#elif defined(XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT) && !defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT)
	XDEBUG_WARNING_0(0u, "Meaningless call; can't switch to D2D in D2S only build!");
	return XSTATUS_NOT_AVAILABLE;
#elif !defined(XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT) && defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT)
	XDEBUG_WARNING_0(0u, "Meaningless call; this build is D2D only!");
	return XSTATUS_IN_USE;
#else
	/* This should never happen */
	return XSTATUS_ERROR;
#endif
}

/*===========================================================================*/
XSTATUS RUNTIME_GetAllCompLevel(XUCHAR level, RUNTIME_CONFIG * status)
{
	RUNTIME_CONFIG  tmp_stat;
	XUCHAR          comp;
	XDEBUG_DEFINE_FUNC(RUNTIME_GetAllCompLevel)
		;

	if (XDEBUG_Memory_Flags == NULL) {
		return XSTATUS_NOT_AVAILABLE;
	}

	RUNTIME_GetCompLevel(0u, level, status);

	for (comp = 1u; comp < XDEBUG_MAX_COMPONENT; comp++) {
		RUNTIME_GetCompLevel(comp, level, &tmp_stat);
		if (tmp_stat != *status) {
			*status = E_RUNTIME_CONFIG_NA;
			break;
		}
	}
	return XSTATUS_OK;
}

/*===========================================================================*/
XSTATUS RUNTIME_GetFixedStatus(XUCHAR comp_id, RUNTIME_CONFIG * status)
{
	XDEBUG_DEFINE_FUNC(RUNTIME_GetFixedStatus)
		;

	if (XDEBUG_Memory_Flags == NULL) {
		return XSTATUS_NOT_AVAILABLE;
	}

	if (XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] & XDEBUG_BIT_ID(comp_id)) {
		*status = E_RUNTIME_CONFIG_ON;
	} else {
		*status = E_RUNTIME_CONFIG_OFF;
	}
	return XSTATUS_OK;
}

/*===========================================================================*/
XSTATUS RUNTIME_GetCompCompiledLevel(XUCHAR comp_id, RUNTIME_CONFIG * status)
{
	XDEBUG_DEFINE_FUNC(RUNTIME_GetCompCompiledLevel)
		;

	if (XDEBUG_Memory_Flags == NULL) {
		return XSTATUS_NOT_AVAILABLE;
	}

	if (XDEBUG_component[comp_id].compile_type & (COMPILED_AS_PRODUCT | COMPILED_WITH_NONDEBUG)) {
		*status = E_RUNTIME_CONFIG_NON;
	} else if (XDEBUG_component[comp_id].compile_type & COMPILED_TYPE_IS_FLD) {
		*status = E_RUNTIME_CONFIG_FLD;
	} else if (XDEBUG_component[comp_id].compile_type == COMPILED_TYPE_IS_UNKNOWN) {
		*status = E_RUNTIME_CONFIG_NA;
	} else {
		*status = E_RUNTIME_CONFIG_LAB;
	}

	return XSTATUS_OK;
}

/*===========================================================================*/
XSTATUS RUNTIME_GetCompStatus(XUCHAR comp_id, RUNTIME_CONFIG * status)
{
	XDEBUG_DEFINE_FUNC(RUNTIME_GetCompStatus)
		;

	if (XDEBUG_Memory_Flags == NULL) {
		return XSTATUS_NOT_AVAILABLE;
	}

	if (XDEBUG_CK_MASK(comp_id, XDEBUG_API_group_mask_large)) {
		*status = E_RUNTIME_CONFIG_ON;
	} else {
		*status = E_RUNTIME_CONFIG_OFF;
	}

	return XSTATUS_OK;
}

XSTATUS RUNTIME_GetCompLevels(XUCHAR comp_id, XULONG * bitmask, XBOOL * enabled)
{
	RUNTIME_CONFIG  status;
	XULONG          i;
	XDEBUG_DEFINE_FUNC(RUNTIME_GetCompLevels)
		;

	if (XDEBUG_Memory_Flags == NULL) {
		return XSTATUS_NOT_AVAILABLE;
	}

	*enabled = (XDEBUG_CK_MASK(comp_id, XDEBUG_API_group_mask_large)) ? XTRUE : XFALSE;
	*bitmask = 0u;
	for (i = XDEBUG_LEVEL_FATAL; i < XDEBUG_MAX_LEVELS; i++) {
		RUNTIME_GetCompLevel(comp_id, (XUCHAR) i, &status);
		if (status == E_RUNTIME_CONFIG_ON) {
			*bitmask |= XDEBUG_BIT_ID(i);
		}
	}
	return XSTATUS_OK;
}

XSTATUS RUNTIME_GetCompLevel(XUCHAR comp_id, XUCHAR level, RUNTIME_CONFIG * status)
{
	XDEBUG_DEFINE_FUNC(RUNTIME_GetCompLevel)
		;

	if (XDEBUG_Memory_Flags == NULL) {
		return XSTATUS_NOT_AVAILABLE;
	}

	if (XDEBUG_CK_MASK(comp_id, XDEBUG_API_level_mask_large[level])) {
		*status = E_RUNTIME_CONFIG_ON;
	} else {
		*status = E_RUNTIME_CONFIG_OFF;
	}
	return XSTATUS_OK;
}

XSTATUS RUNTIME_GetLowestCompLevel(XUCHAR comp_id, XUCHAR * level)
{
	XULONG          tmp_level;
	RUNTIME_CONFIG  status;
	XDEBUG_DEFINE_FUNC(RUNTIME_GetLowestCompLevel)
		;

	if (XDEBUG_Memory_Flags == NULL) {
		return XSTATUS_NOT_AVAILABLE;
	}

	*level = (XUCHAR) XDEBUG_LEVEL_DEV;

	for (tmp_level = XDEBUG_LEVEL_ERROR; tmp_level <= XDEBUG_LEVEL_DEV; tmp_level++) {
		RUNTIME_GetCompLevel(comp_id, (XUCHAR) tmp_level, &status);
		if (status == E_RUNTIME_CONFIG_OFF) {
			*level = ((XUCHAR) tmp_level - 1u);
			break;
		}
	}
	return XSTATUS_OK;
}

XSTATUS RUNTIME_SetLowestCompLevel(XUCHAR comp_id, XULONG level)
{
	XULONG          tmp_level;
	XDEBUG_DEFINE_FUNC(RUNTIME_SetLowestCompLevel)
		;

	if (XDEBUG_Memory_Flags == NULL) {
		return XSTATUS_NOT_AVAILABLE;
	}

	for (tmp_level = XDEBUG_LEVEL_FATAL; tmp_level <= level; tmp_level++) {
		RUNTIME_SetCompLevel(comp_id, (XUCHAR) tmp_level, E_RUNTIME_CONFIG_ON);
	}
	for (tmp_level = level + 1u; tmp_level <= XDEBUG_LEVEL_DEV; tmp_level++) {
		RUNTIME_SetCompLevel(comp_id, (XUCHAR) tmp_level, E_RUNTIME_CONFIG_OFF);
	}
	return XSTATUS_OK;
}

XSTATUS RUNTIME_SetCompLevels(XUCHAR comp_id, XULONG levels)
{
	XULONG          cur_level;

	if (XDEBUG_Memory_Flags == NULL) {
		return XSTATUS_NOT_AVAILABLE;
	}

	/* Always enable Fatal */
	levels |= XDEBUG_BIT_ID(XDEBUG_LEVEL_FATAL);
	for (cur_level = XDEBUG_LEVEL_FATAL; cur_level < XDEBUG_MAX_LEVELS; cur_level++) {
		if (levels & XDEBUG_BIT_ID(cur_level)) {
			RUNTIME_SetCompLevel((XUCHAR) comp_id, (XUCHAR) cur_level, E_RUNTIME_CONFIG_ON);
		} else {
			RUNTIME_SetCompLevel((XUCHAR) comp_id, (XUCHAR) cur_level, E_RUNTIME_CONFIG_OFF);
		}
	}
	return XSTATUS_OK;
}

XSTATUS RUNTIME_GetCompId(const char *comp_name, XUCHAR * comp_id)
{
	XUCHAR          tmp_comp_id;

	if (XDEBUG_Memory_Flags == NULL) {
		return XSTATUS_NOT_AVAILABLE;
	}

	for (tmp_comp_id = 0u; tmp_comp_id <= XDEBUG_MAX_COMPONENT; tmp_comp_id++) {
		if (strncmp(comp_name, (const char *) &XDEBUG_Memory_Flags[XDEBUG_COMP_STR_POS + tmp_comp_id], (size_t) 4) == 0) {
			*comp_id = (XUCHAR) tmp_comp_id;
			return XSTATUS_OK;
		}
	}
	*comp_id = 0xFFu;
	return XSTATUS_ERROR;
}

XSTATUS RUNTIME_SetCompLevelsByName(const char *comp_name, XULONG levels)
{
	XUCHAR          comp_id;

	if (XDEBUG_Memory_Flags == NULL) {
		return XSTATUS_NOT_AVAILABLE;
	}

	if (XSTATUS_OK == RUNTIME_GetCompId(comp_name, &comp_id)) {
		RUNTIME_SetCompLevels(comp_id, levels);
		return XSTATUS_OK;
	}
	return XSTATUS_ERROR;
}

/*===========================================================================*/
XSTATUS RUNTIME_SetCompStatus(XUCHAR comp_id, RUNTIME_CONFIG status)
{
	XDEBUG_DEFINE_FUNC(RUNTIME_SetCompStatus)
		;

	if (XDEBUG_Memory_Flags == NULL) {
		return XSTATUS_NOT_AVAILABLE;
	}

	if (status == E_RUNTIME_CONFIG_ON) {
		XDEBUG_SET_MASK(comp_id, XDEBUG_API_group_mask_large);
	} else {
		XDEBUG_CLR_MASK(comp_id, XDEBUG_API_group_mask_large);
	}
	XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] &= ~XDEBUG_BIT_ID((XULONG) NO_COMP_TRACE_E);
	XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] &= ~XDEBUG_BIT_ID((XULONG) DEFAULT_TRACE_E);
	XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] &= ~XDEBUG_BIT_ID((XULONG) SET_ONLY_PSC_TRACE_E);

	memcpy(&XDEBUG_Memory_Flags[XDEBUG_COMP_MASK_POS], &XDEBUG_API_group_mask_large, sizeof (XDEBUG_API_group_mask_large));

	XDEBUG_SET_CKSUM;

	return XSTATUS_OK;
}

XSTATUS RUNTIME_SetCompLevel(XUCHAR comp_id, XUCHAR level, RUNTIME_CONFIG status)
{
	XDEBUG_DEFINE_FUNC(RUNTIME_SetCompLevel)
		;

	if (XDEBUG_Memory_Flags == NULL) {
		return XSTATUS_NOT_AVAILABLE;
	}

	if (status == E_RUNTIME_CONFIG_ON) {
		XDEBUG_SET_MASK(comp_id, XDEBUG_API_level_mask_large[level]);
	} else {
		XDEBUG_CLR_MASK(comp_id, XDEBUG_API_level_mask_large[level]);
	}
	XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] &= ~XDEBUG_BIT_ID((XULONG) NO_COMP_TRACE_E);
	XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] &= ~XDEBUG_BIT_ID((XULONG) DEFAULT_TRACE_E);
	XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] &= ~XDEBUG_BIT_ID((XULONG) SET_ONLY_PSC_TRACE_E);

	memcpy(&XDEBUG_Memory_Flags[XDEBUG_COMP_MASK_POS], &XDEBUG_API_group_mask_large, sizeof (XDEBUG_API_group_mask_large));
	memcpy(&XDEBUG_Memory_Flags[XDEBUG_COMP_LEVEL_MASK_POS], XDEBUG_API_level_mask_large, sizeof (XDEBUG_API_level_mask_large));
	XDEBUG_SET_CKSUM;

	return XSTATUS_OK;
}

/*===========================================================================*/
XSTATUS RUNTIME_SetAllCompStatus(RUNTIME_CONFIG status)
{
	XDEBUG_DEFINE_FUNC(RUNTIME_SetAllCompStatus)
		;

	if (XDEBUG_Memory_Flags == NULL) {
		return XSTATUS_NOT_AVAILABLE;
	}

	XDEBUG_MILESTONE_1(XDEBUG_LABU_MSG_FLAG | XDEBUG_NO_STACK_CK_FLAG, "Setting all components to %s", (status == E_RUNTIME_CONFIG_ON) ? "ON" : "OFF");

	if (status == E_RUNTIME_CONFIG_ON) {
		/*FIXME - macrofy this */
		memset((void *) (&XDEBUG_API_group_mask_large), 0xFF, sizeof (XDEBUG_API_group_mask_large));
	} else {
		XDEBUG_ZERO_MASK(XDEBUG_API_group_mask_large);
	}
	XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] &= ~XDEBUG_BIT_ID((XULONG) NO_COMP_TRACE_E);
	XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] &= ~XDEBUG_BIT_ID((XULONG) DEFAULT_TRACE_E);
	XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] &= ~XDEBUG_BIT_ID((XULONG) SET_ONLY_PSC_TRACE_E);

	memcpy(&XDEBUG_Memory_Flags[XDEBUG_COMP_MASK_POS], &XDEBUG_API_group_mask_large, sizeof (XDEBUG_API_group_mask_large));

	XDEBUG_SET_CKSUM;

	return XSTATUS_OK;

}

/*===========================================================================*/
XSTATUS RUNTIME_SetAllCompLevel(XUCHAR level, RUNTIME_CONFIG status)
{
	XUCHAR          comp;
	XDEBUG_DEFINE_FUNC(RUNTIME_SetAllCompLevel)
		;

	if (XDEBUG_Memory_Flags == NULL) {
		return XSTATUS_NOT_AVAILABLE;
	}

	XDEBUG_MILESTONE_2(XDEBUG_LABU_MSG_FLAG | XDEBUG_NO_STACK_CK_FLAG, "Setting All Component's Level %d to %s", level, (status == E_RUNTIME_CONFIG_ON) ? "ON" : "OFF");
	if (status == E_RUNTIME_CONFIG_ON) {
		for (comp = 0u; comp < XDEBUG_MAX_COMPONENT; comp++) {
			XDEBUG_SET_MASK(comp, XDEBUG_API_level_mask_large[level]);
		}
	} else {
		for (comp = 0u; comp < XDEBUG_MAX_COMPONENT; comp++) {
			XDEBUG_CLR_MASK(comp, XDEBUG_API_level_mask_large[level]);
		}
	}

	memcpy(&XDEBUG_Memory_Flags[XDEBUG_COMP_LEVEL_MASK_POS], XDEBUG_API_level_mask_large, sizeof (XDEBUG_API_level_mask_large));

	XDEBUG_SET_CKSUM;

	return XSTATUS_OK;
}

/*===========================================================================*/
XSTATUS RUNTIME_SetFixedStatus(XUCHAR comp_id, RUNTIME_CONFIG status)
{
	XDEBUG_DEFINE_FUNC(RUNTIME_SetFixedStatus)
		;

	if (XDEBUG_Memory_Flags == NULL) {
		return XSTATUS_NOT_AVAILABLE;
	}

	XDEBUG_MILESTONE_2(XDEBUG_LABU_MSG_FLAG | XDEBUG_NO_STACK_CK_FLAG, "Setting fixed flags # %d to %s", comp_id, (status == E_RUNTIME_CONFIG_ON) ? "ON" : "OFF");

	if (status == E_RUNTIME_CONFIG_ON) {
		XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] |= XDEBUG_BIT_ID(comp_id);
	} else {
		XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] &= ~XDEBUG_BIT_ID(comp_id);
	}

	/* Special Cases -- additional handling required */
	switch (comp_id) {
		case (XUCHAR) DISABLE_ERRORS_E:
			if (status == E_RUNTIME_CONFIG_ON) {
				XDEBUG_API_enable_errors = (XUCHAR) XDEBUG_BIT_ID(XDEBUG_LEVEL_FATAL);
			} else {
				XDEBUG_API_enable_errors = (XUCHAR) XDEBUG_LEVEL_ERROR_GROUP;
			}
			break;
			/* FIXME MHM: Proper RB define ... */
#if !defined(XDEBUG_STANDALONE)
		case (XUCHAR) ENABLE_RB_4MIN_E:
			if (status == E_RUNTIME_CONFIG_ON) {
				RB_time_before_split = (4 * MILI_PER_MIN);
			} else {
				RB_time_before_split = (30 * MILI_PER_MIN);
			}
			break;
#endif											 /* !XDEBUG_STANDALONE */
		default:
			break;
	}																							 /* switch */

	XDEBUG_SET_CKSUM;

	return XSTATUS_OK;
}

/*===========================================================================*/
XSTATUS RUNTIME_GetCompName(XUCHAR comp_id, char **c_name)
{
	XDEBUG_DEFINE_FUNC(RUNTIME_GetCompName)
		;

	if (XDEBUG_Memory_Flags == NULL) {
		return XSTATUS_NOT_AVAILABLE;
	}

	if (comp_id != 0xFFu) {
#ifdef XDEBUG_CONFIG_UI_FORMAT
		*c_name = XDEBUG_component[comp_id].ui_name;
#else
		*c_name = XDEBUG_component[comp_id].c_name;
#endif
	} else {
		*c_name = na;
	}
	return XSTATUS_OK;
}

#if (!defined(XDEBUG_STANDALONE) || defined(XDEBUG_STANDALONE_WITH_FS)) && !defined(XTVSER_CONFIG_MW_MI_SLAVE)
XSTATUS GetFileName(XUCHAR idx, char *name)
{
	switch (idx) {
		case FILE_ROOT_DIR_CP0:
			sprintf(name, "%s%s%s", XDEBUG_CONFIG_FS_ROOT, XDEBUG_CONFIG_FS_SEPARATOR, "ROOT_DIR.CP0");
			break;
		case FILE_OTVERT_MAP:
			sprintf(name, "%s%s%s", XDEBUG_CONFIG_FS_ROOT, XDEBUG_CONFIG_FS_SEPARATOR, "OTVERT.MAP");
			break;
		case FILE_XCLIENT_DBF:
			sprintf(name, "%s%s%s", XDEBUG_CONFIG_FS_ROOT, XDEBUG_CONFIG_FS_SEPARATOR, "XCLIENT.DBF");
			break;
		case FILE_XSETUP_DBF:
			sprintf(name, "%s%s%s", XDEBUG_CONFIG_FS_ROOT, XDEBUG_CONFIG_FS_SEPARATOR, "XSETUP.DBF");
			break;
		case FILE_JOPA:
			sprintf(name, "%s%s%s", XDEBUG_CONFIG_FS_ROOT, XDEBUG_CONFIG_FS_SEPARATOR, "JOPA");
			break;
		case FILE_PMAN_DBF:
			sprintf(name, "%s%s%s", XDEBUG_CONFIG_FS_ROOT, XDEBUG_CONFIG_FS_SEPARATOR, "FILE_PMAN.DBF");
			break;
		case FILE_SIGNUP_DBF:
			sprintf(name, "%s%s%s", XDEBUG_CONFIG_FS_ROOT, XDEBUG_CONFIG_FS_SEPARATOR, "SIGNUP.DBF");
			break;
		case FILE_CMD_DBF:
			sprintf(name, "%s%s%s", XDEBUG_CONFIG_FS_ROOT, XDEBUG_CONFIG_FS_SEPARATOR, "CMD.DBF");
			break;
		case FILE_XSI_DB:
			sprintf(name, "%s%s%s", XDEBUG_CONFIG_FS_ROOT, XDEBUG_CONFIG_FS_SEPARATOR, "XSI.DB");
			break;
		case FILE_MDSKVT:
			sprintf(name, "%s%s%s", XDEBUG_CONFIG_FS_ROOT, XDEBUG_CONFIG_FS_SEPARATOR, "MDSKVT");
			break;
		case FILE_CRID_DBF:
			sprintf(name, "%s%s%s", XDEBUG_CONFIG_FS_ROOT, XDEBUG_CONFIG_FS_SEPARATOR, "CRID.DBF");
			break;
		default:
			sprintf(name, "%s%sDBG_%u.log", XDEBUG_CONFIG_FS_ROOT, XDEBUG_CONFIG_FS_SEPARATOR, idx);
	}
	return XSTATUS_OK;
}

XSTATUS RUNTIME_GetFileNameAndSize(XUCHAR cur_file, char **c_name)
{
#ifndef XTVSER_CONFIG_MW_MI_SLAVE
	char            LogFileName[20];	/* current log file name */
	XBOOL           exists;
	XI64            file_size;
	XSTATUS         status;
	XDEBUG_DEFINE_FUNC(RUNTIME_GetFileNameAndSize)
		;

	(void) GetFileName(cur_file, LogFileName);
	status = XDBG_FS_CheckExist(LogFileName, &exists);
	if ((status == XSTATUS_OK) && (XTRUE == exists)) {
		status = XDBG_FS_GetFileSize(LogFileName, &file_size);
		if (status == XSTATUS_OK) {
			XLONG           hi;
			XULONG          low;
			XI64GetLong(&file_size, &hi, &low);
			(void) hi;
			sprintf(D2DFileName[cur_file], "%s: %8lu", LogFileName + strlen(XDEBUG_CONFIG_FS_ROOT), low);
		} else {
			sprintf(D2DFileName[cur_file], "%s: XXX", LogFileName + strlen(XDEBUG_CONFIG_FS_ROOT));
		}
	} else {
		sprintf(D2DFileName[cur_file], "%s: XXX", LogFileName + strlen(XDEBUG_CONFIG_FS_ROOT));
	}
#else												 /* XTVSER_CONFIG_MW_MI_SLAVE */
	sprintf(D2DFileName[cur_file], "Check Master");
#endif											 /* XTVSER_CONFIG_MW_MI_SLAVE */
	*c_name = D2DFileName[cur_file];
	return XSTATUS_OK;
}
#endif

/*===========================================================================*/
XSTATUS RUNTIME_GetNumComps(int *num)
{
	*num = (int) XDEBUG_MAX_COMPONENT;
	return XSTATUS_OK;
}

/*===========================================================================*/
XSTATUS RUNTIME_ResetDefaults(XBOOL force, XUCHAR comp_id)
{
	XUCHAR          comp;
	XULONG          levels;
	XBOOL           enabled;
	XDEBUG_DEFINE_FUNC(RUNTIME_ResetDefaults)
		;

	if (force == XTRUE) {
		/* Set the "Default Flag" */
		XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] |= XDEBUG_BIT_ID((XULONG) DEFAULT_TRACE_E);
		XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] &= ~XDEBUG_BIT_ID((XULONG) NO_COMP_TRACE_E);
		XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] &= ~XDEBUG_BIT_ID((XULONG) SET_ONLY_PSC_TRACE_E);
		/* Enable Post Mortem */
#ifdef XDEBUG_CONFIG_POST_MORTEM_SUPPORTED
		XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] |= XDEBUG_BIT_ID((XULONG) POST_MORTEM_E);
#endif

		/* XDAT Configuration (don't touch this) */
#if defined(XTVSER_CONFIG_XDAT_ON)
		XDEBUG_ZERO_MASK(XDEBUG_API_group_mask_large);
		if (XSTATUS_OK == RUNTIME_GetCompId("XDAT", &comp)) {
			RUNTIME_SetCompStatus(comp, E_RUNTIME_CONFIG_ON);
		} else {
			XDEBUG_SERIAL_OUT("Error settings XDAT status; couldn't find component!\r\n");
		}

		XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] |= XDEBUG_BIT_ID((XULONG) ABORT_DISABLED_E);
#endif											 /* XTVSER_CONFIG_XDAT_ON */

		/* For any platform where XDEBUG_CONFIG_DIRECT_TO_UART is set, enable DIRECT_TO_UART */
#if defined(XDEBUG_CONFIG_DIRECT_TO_UART)
		XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] |= XDEBUG_BIT_ID((XULONG) DIRECT_TO_UART_E);
#endif

#ifdef XDEBUG_CONFIG_DISABLE_ABORT
		XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] |= XDEBUG_BIT_ID((XULONG) ABORT_DISABLED_E);
#endif											 /* XDEBUG_CONFIG_DISABLE_ABORT */

		/* Other nice flags */
		XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] |= XDEBUG_BIT_ID((XULONG) SHOW_LOST_MSGS_GAP_E);

#ifdef XDEBUG_CONFIG_NO_COMPONENT_SERIAL_OUT
		XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] &= ~XDEBUG_BIT_ID((XULONG) ENABLE_SERIAL_PRINTS_E);
#else												 /* !XDEBUG_CONFIG_NO_COMPONENT_SERIAL_OUT */
		XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] |= XDEBUG_BIT_ID((XULONG) ENABLE_SERIAL_PRINTS_E);
#endif											 /* !XDEBUG_CONFIG_NO_COMPONENT_SERIAL_OUT */
		/* By default, show errors, milestones, LOW, HIGH, and unidentified debug */
		XDEBUG_API_level_flags_mask = XDEBUG_LEVEL_ERROR_GROUP | XDEBUG_LEVEL_LOW_GROUP | XDEBUG_BIT_ID(XDEBUG_LEVEL_HIGH_REPORT) | XDEBUG_BIT_ID(XDEBUG_LEVEL_ALL_OLD);

		RUNTIME_SetAllCompLevel((XUCHAR) XDEBUG_LEVEL_FATAL, E_RUNTIME_CONFIG_ON);
		RUNTIME_SetAllCompLevel((XUCHAR) XDEBUG_LEVEL_ERROR, E_RUNTIME_CONFIG_ON);
		RUNTIME_SetAllCompLevel((XUCHAR) XDEBUG_LEVEL_WARNING, E_RUNTIME_CONFIG_ON);
		RUNTIME_SetAllCompLevel((XUCHAR) XDEBUG_LEVEL_CAUTION, E_RUNTIME_CONFIG_ON);
		RUNTIME_SetAllCompLevel((XUCHAR) XDEBUG_LEVEL_MILESTONE, E_RUNTIME_CONFIG_ON);
		RUNTIME_SetAllCompLevel((XUCHAR) XDEBUG_LEVEL_ALL_OLD, E_RUNTIME_CONFIG_ON);
		RUNTIME_SetAllCompLevel((XUCHAR) XDEBUG_LEVEL_LOW_REPORT, E_RUNTIME_CONFIG_ON);
		RUNTIME_SetAllCompLevel((XUCHAR) XDEBUG_LEVEL_HIGH_REPORT, E_RUNTIME_CONFIG_ON);

#if defined(XTVSER_CONFIG_PLATFORM_FOXTEL_PVR2) || defined(XTVSER_CONFIG_PLATFORM_FOXTEL_PACE_HD)
		RUNTIME_SetAllCompLevel((XUCHAR) XDEBUG_LEVEL_API, E_RUNTIME_CONFIG_ON);
#endif											 /* Foxtel */

		/* Enable errors for components with the debug disabled */
		XDEBUG_API_enable_errors = (XUCHAR) XDEBUG_LEVEL_ERROR_GROUP;

#if defined(XTVSER_CONFIG_XDAT_ON)
		XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] |= XDEBUG_BIT_ID((XULONG) DISABLE_ERRORS_E);
		XDEBUG_API_enable_errors = (XUCHAR) XDEBUG_BIT_ID(XDEBUG_LEVEL_FATAL);
#endif											 /* XTVSER_CONFIG_XDAT_ON */

		/* Load the configuration that each component comes with */
		for (comp = 0u; comp < XDEBUG_MAX_COMPONENT; comp++) {
			levels = XDEBUG_component[comp].default_levels & 0xFFFFuL;
			enabled = (XDEBUG_component[comp].default_levels & 0x80000000uL) ? XTRUE : XFALSE;
			if (levels) {
				RUNTIME_SetCompLevels(comp, levels);
				/*lint -save -e960 *//* The inline ?: is cleaner than the alternative */
				RUNTIME_SetCompStatus(comp, (enabled == XTRUE) ? E_RUNTIME_CONFIG_ON : E_RUNTIME_CONFIG_OFF);
				/*lint -restore */
			}
		}

#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
		/* For DirecTV, all components start out ON with the level of LOW_REPORT and up */
		for (comp = 0u; comp < XDEBUG_MAX_COMPONENT; comp++) {
			RUNTIME_SetCompStatus(comp, E_RUNTIME_CONFIG_ON);
			RUNTIME_SetLowestCompLevel(comp, XDEBUG_LEVEL_LOW_REPORT);
		}
		/* XTVFS Always reports everything at all old; but the EPG doesn't allow us control. We'll ignore their requests to change the level */
		if (XSTATUS_OK == RUNTIME_GetCompId("XFS", &comp)) {
			RUNTIME_SetLowestCompLevel(comp, XDEBUG_LEVEL_ALL_OLD);
		}
#endif											 /* XTVSER_CONFIG_PROJECT_DIRECTV */
#ifdef XTVSER_CONFIG_PROJECT_ASHI
		/* For ASHI, all components start out ON with the all debug levels */
		for (comp = 0u; comp < XDEBUG_MAX_COMPONENT; comp++) {
			RUNTIME_SetCompStatus(comp, E_RUNTIME_CONFIG_ON);
			RUNTIME_SetLowestCompLevel(comp, XDEBUG_LEVEL_DEV);
		}
#endif											 /* XTVSER_CONFIG_PROJECT_DIRECTV */

#ifdef XDEBUG_MILESTONES
		/* For a Milestones build, enable all components */
		for (comp = 0u; comp < XDEBUG_MAX_COMPONENT; comp++) {
			XDEBUG_SET_MASK(comp, XDEBUG_API_group_mask_large);
		}
#endif											 /* XDEBUG_MILESTONES */
	}

	/* Load the configuration that each component comes with */
	levels = XDEBUG_component[comp_id].default_levels & 0xFFFFuL;
	enabled = (XDEBUG_component[comp_id].default_levels & 0x80000000uL) ? XTRUE : XFALSE;
	if (levels) {
		RUNTIME_SetCompLevels(comp_id, levels);
		/*lint -save -e960 *//* The inline ?: is cleaner than the alternative */
		RUNTIME_SetCompStatus(comp_id, (enabled == XTRUE) ? E_RUNTIME_CONFIG_ON : E_RUNTIME_CONFIG_OFF);
		/*lint -restore */
	}

	/* Load the custom configuration. If nothing is desired, the makefile will create an empty file here */
	/*lint -save -e961 -e960 *//* We customize this fuction using the external function */
#define DEFAULT_LEVEL(comp,level) \
	{ \
		XUCHAR tmp_comp_id; \
		RUNTIME_GetCompId(#comp,&tmp_comp_id); \
		if ((force == XTRUE) || (tmp_comp_id == comp_id)) { \
			RUNTIME_SetCompLevels(tmp_comp_id,level); \
		} \
	} \

#define ENABLE_COMP(comp) \
	{ \
		XUCHAR tmp_comp_id; \
		RUNTIME_GetCompId(#comp,&tmp_comp_id); \
		if ((force == XTRUE) || (tmp_comp_id == comp_id)) { \
			RUNTIME_SetCompStatus(tmp_comp_id,E_RUNTIME_CONFIG_ON); \
		} \
	}
#define DISABLE_COMP(comp) \
	{ \
		XUCHAR tmp_comp_id; \
		RUNTIME_GetCompId(#comp,&tmp_comp_id); \
		if ((force == XTRUE) || (tmp_comp_id == comp_id)) { \
			RUNTIME_SetCompStatus(tmp_comp_id,E_RUNTIME_CONFIG_OFF); \
		} \
	}

#define ENABLE_ALL_COMP() \
	{ \
		if (force==XTRUE) { \
			XUCHAR tmp_comp_id; \
			for (tmp_comp_id=0u; tmp_comp_id<XDEBUG_MAX_COMPONENT; tmp_comp_id++) { \
				RUNTIME_SetCompStatus(tmp_comp_id,E_RUNTIME_CONFIG_ON); \
			} \
		} else { \
			RUNTIME_SetCompStatus(comp_id,E_RUNTIME_CONFIG_ON); \
		} \
	}

#define DISABLE_ALL_COMP() \
	{ \
		if (force==XTRUE) { \
			XUCHAR tmp_comp_id; \
			for (tmp_comp_id=0u; tmp_comp_id<XDEBUG_MAX_COMPONENT; tmp_comp_id++) { \
				RUNTIME_SetCompStatus(tmp_comp_id,E_RUNTIME_CONFIG_OFF); \
			} \
		} else { \
			RUNTIME_SetCompStatus(comp_id,E_RUNTIME_CONFIG_OFF); \
		} \
	}

#define ENABLE_GLOBAL_LEVEL(level) \
	{ \
		if (force==XTRUE) { \
			RUNTIME_SetAllCompLevel((XUCHAR) level,E_RUNTIME_CONFIG_ON); \
		} else { \
			RUNTIME_SetCompLevel(comp_id, (XUCHAR) level, E_RUNTIME_CONFIG_ON); \
		} \
	}

#define DISABLE_GLOBAL_LEVEL(level) \
	{ \
		if (force==XTRUE) { \
			RUNTIME_SetAllCompLevel((XUCHAR) level,E_RUNTIME_CONFIG_OFF); \
		} else { \
			RUNTIME_SetCompLevel(comp_id, (XUCHAR) level, E_RUNTIME_CONFIG_OFF); \
		} \
	}

#ifdef XDEBUG_CONFIG_USE_CUSTOM_PROJECT_DEFAULTS
#include "project_defaults.h"
#endif											 /* XDEBUG_CONFIG_USE_CUSTOM_PROJECT_DEFAULTS */
#include "custom_defaults.h"
	/*lint -restore */

	/* Save the flags in Memory */
	memcpy(&XDEBUG_Memory_Flags[XDEBUG_COMP_MASK_POS], &XDEBUG_API_group_mask_large, sizeof (XDEBUG_API_group_mask_large));
	XDEBUG_Memory_Flags[XDEBUG_LEVEL_MASK_POS] = XDEBUG_API_level_flags_mask;
	memcpy(&XDEBUG_Memory_Flags[XDEBUG_COMP_LEVEL_MASK_POS], XDEBUG_API_level_mask_large, sizeof (XDEBUG_API_level_mask_large));

	XDEBUG_SET_CKSUM;

	return XSTATUS_OK;
}

char * RUNTIME_GetCompLevelsStr(XUCHAR comp_id, char * str, int len)
{
	RUNTIME_CONFIG  stat;
	XULONG          i;
	char            level_str[]="FEWCMLHAMAEVD___";
	XDEBUG_DEFINE_FUNC(RUNTIME_GetCompLevelsStr)
		;

	if (XDEBUG_Memory_Flags == NULL) {
		return "not available";
	}

	/*lint -save -e506 -e960 *//* This is a constant, but we use it to check that the define and the array size aren't out of sync. */
	XDEBUG_ASSERT(((unsigned long) sizeof(level_str)-1u) == XDEBUG_MAX_LEVELS);
	/*lint -restore */
	XDEBUG_ASSERT(len == ((int) sizeof(level_str) + 2));

	for (i = XDEBUG_LEVEL_FATAL; i < XDEBUG_MAX_LEVELS; i++) {
		RUNTIME_GetCompLevel((XUCHAR) comp_id,(XUCHAR) i, &stat);
		if (stat == E_RUNTIME_CONFIG_ON) {
			str[i] = level_str[i];
		} else {
			str[i] = '-';
		}
	}

	str[i++] = ' ';
	str[i++] =(XDEBUG_CK_MASK(comp_id, XDEBUG_API_group_mask_large)) ? 'E' : 'D';

	str[i] = '\0';
	XDEBUG_ASSERT((int) i <= len);

	return str;
}

void RUNTIME_Status(void)
{
    XULONG          comp;
    XULONG          level;
    char            level_str[]="FEWCMLHAMAEVD___ E";
    XDEBUG_DEFINE_FUNC(RUNTIME_Status)
        ;
    XDEBUG_MILESTONE_5(XDEBUG_LABU_MSG_FLAG, "Fixed Mask=0x%lx, Comp Mask=0x%s (cache: 0x%s), Level Mask=0x%lx (cache: 0x%lx)", XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS], LARGE_BITMASK2STR((LARGE_BITMASK *) (void *) &(XDEBUG_Memory_Flags[XDEBUG_COMP_MASK_POS])), LARGE_BITMASK2STR(&XDEBUG_API_group_mask_large), XDEBUG_Memory_Flags[XDEBUG_LEVEL_MASK_POS], XDEBUG_API_level_flags_mask);
    for (level = XDEBUG_LEVEL_FATAL; level < XDEBUG_MAX_LEVELS; level++) {
        XDEBUG_MILESTONE_2(XDEBUG_LABU_MSG_FLAG, "Level %02lu: %s", level, LARGE_BITMASK2STR(&XDEBUG_API_level_mask_large[level]));
    }
    XDEBUG_MILESTONE_2(XDEBUG_LABU_MSG_FLAG, "%5s %s", "Ref", level_str);
    for (comp = 0u; comp < XDEBUG_MAX_COMPONENT; comp++) {
        XDEBUG_MILESTONE_2(XDEBUG_LABU_MSG_FLAG, "%5s %s", XDEBUG_component[comp].c_name, RUNTIME_GetCompLevelsStr((XUCHAR) comp, level_str, (int) sizeof(level_str)));
    }

#ifdef XDEBUG_CONFIG_SUPPORT_SERIAL_PRINT
    if (XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] & XDEBUG_BIT_ID((XULONG) DIRECT_TO_UART_E)) {
        XDEBUG_WARNING_0(XDEBUG_LABU_MSG_FLAG, "Direct to UART: Enabled");
        XDEBUG_WARNING_0(XDEBUG_LABU_MSG_FLAG, "Post Mortem: DISABLED - Direct to UART is set ");
    }
#endif
#ifdef XDEBUG_CONFIG_POST_MORTEM_SUPPORTED
    if (!(XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] & XDEBUG_BIT_ID((XULONG) POST_MORTEM_E))) {
        XDEBUG_WARNING_0(XDEBUG_LABU_MSG_FLAG, "Post Mortem: DISABLED - via OSD Menu");
    }
#else
    XDEBUG_WARNING_0(XDEBUG_LABU_MSG_FLAG, "Post Mortem: DISABLED - Not Supported");
#endif
    if (XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] & XDEBUG_BIT_ID((XULONG) ABORT_DISABLED_E)) {

        XDEBUG_WARNING_0(XDEBUG_LABU_MSG_FLAG, "XDEBUG Abort: DISABLED");
    }
    if (XDEBUG_API_enable_errors == (XUCHAR) XDEBUG_BIT_ID((XULONG) XDEBUG_LEVEL_FATAL)) {
        XDEBUG_WARNING_0(XDEBUG_LABU_MSG_FLAG, "Error Reporting for Disabled Components: DISABLED");
    }
    if (XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] & XDEBUG_BIT_ID((XULONG) ENABLE_RB_4MIN_E)) {
        XDEBUG_WARNING_0(XDEBUG_LABU_MSG_FLAG, "Review Buffer: 4 MIN");
    }
    if (XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] & XDEBUG_BIT_ID((XULONG) NO_COMP_TRACE_E)) {
        XDEBUG_WARNING_0(XDEBUG_LABU_MSG_FLAG, "All component debug: DISABLED (except XDebug itself)");
    }
    if (XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] & XDEBUG_BIT_ID((XULONG) STB_ABORT_HAPPEN_E)) {
        XDEBUG_WARNING_0(XDEBUG_LABU_MSG_FLAG, "An ABORT took place!");
        XDEBUG_Memory_Flags[XDEBUG_FIXED_TRACE_POS] &= ~XDEBUG_BIT_ID((XULONG) STB_ABORT_HAPPEN_E);
    }
#ifndef XDEBUG_CONFIG_STACK_CHECK
    XDEBUG_WARNING_0(XDEBUG_LABU_MSG_FLAG, "Stack Checking: DISABLED - Not Supported");
#endif
}

#endif											 /* XDEBUG_FLD_COMPILE_LEVEL */

/* Defined in non-debug as well, to keep the version strings */

/* define MI's prefix */
#ifdef XTVSER_CONFIG_SYSTEM_TYPE_DUAL_DECODE
#define STRINGIFY(x) #x
#ifdef XTVSER_CONFIG_MW_MI_SLAVE
#define MI_PREFIX(name)	STRINGIFY(S_##name)
#else												 /* not XTVSER_CONFIG_MW_MI_SLAVE */
#define MI_PREFIX(name)	STRINGIFY(M_##name)
#endif											 /* XTVSER_CONFIG_MW_MI_SLAVE */
#else												 /* not XTVSER_CONFIG_SYSTEM_TYPE_DUAL_DECODE */
#define MI_PREFIX(name)	#name
#endif											 /* XTVSER_CONFIG_SYSTEM_TYPE_DUAL_DECODE */

/*===========================================================================*/
void RUNTIME_Init(void)
{
	XDEBUG_DEFINE_FUNC(RUNTIME_Init)
		;

	/* Fixed Components (not yet migrated) */
#if defined(XDEBUG_LEVEL_FATAL_ENABLED)					 /* debug code needs to be generated */
	if (XDEBUG_Memory_Flags == NULL) {
		return;
	}

	Reserve_Stubs();
#endif
}

void RUNTIME_Start(void)
{
	XDEBUG_DEFINE_FUNC(RUNTIME_Start)
		;

#if defined(XDEBUG_LEVEL_FATAL_ENABLED)					 /* debug code needs to be generated */
	if (XDEBUG_Memory_Flags == NULL) {
		return;
	}

	Register_Stubs();
#endif

#if defined(XDEBUG_LEVEL_FATAL_ENABLED)					 /* debug code needs to be generated */

	/*Lookup compiled information */
	Load_Version_Strings();
#else
	/* We still need to reference the version strings, so that Inbal will be happy and not go crying to Dan... */
	{
		const char     *p;
#if !defined(XTVSER_CONFIG_PROJECT_DIRECTV)
		p = XTV_VER_VersionName();
#endif
#if !defined(XTVSER_CONFIG_PROJECT_MOR) && !defined (XTVSER_CONFIG_PROJECT_SKYIT) && !defined(XTVSER_CONFIG_PROJECT_FOXTEL)
		/* If available, replace XTV Version with NDS Build Version */
		p = NDS_XTVSER_VersionName();
#endif											 /* MOR or SKIT */
		/* Remove Warning */ p = (const char *) &p;
	}
#endif											 /* XDEBUG_FLD_COMPILE_LEVEL */
	return;
}
