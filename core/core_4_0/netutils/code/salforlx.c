/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core
*  Task/Module Name    : Socket Abstraction Layer
*  File Name           : salforlx.c
*  Author              : Ashish S
*  Originated          : 27 June 2007
*
*  Description         : This interface provides an abstraction over the
*                              standard BSD or TRECK socket interface.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.0  $$Author:   felixj  $$Date:   Jan 17 2007 15:12:10  $
*
******************************************************************************/

/*
 * NOTICE:
 * Since the Sockets interface was designed and developed at the University of
 * California, the following copyright is included.  Portions of the following
 * definitions are protected by that copyright
 */

/*-
 * Copyright (c) 1982, 1986, 1991, 1993, 1994
 *  The Regents of the University of California.  All rights reserved.
 * (c) UNIX System Laboratories, Inc.
 * All or some portions of this file are derived from material licensed
 * to the University of California by American Telephone and Telegraph
 * Co. or Unix System Laboratories, Inc. and are reproduced herein with
 * the permission of UNIX System Laboratories, Inc.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. All advertising materials mentioning features or use of this software
 *    must display the following acknowledgement:
 *  This product includes software developed by the University of
 *  California, Berkeley and its contributors.
 * 4. Neither the name of the University nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE REGENTS AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE REGENTS OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 *
 *******************************************************************************/
#ifdef CDI
/* ANSI includes */

/* We can supress warnings from header file */
/*lint -e19 -e10 -e612 -e49 -e601 -e652 -e129 -e132 -e101 */
/*lint -e830 -e38 -e830 -e452 -e578 -e132 -e652 -e40 -e148*/

#include <stdio.h>
#include <string.h>

#include <arpa/inet.h>
#include <sys/select.h>
#include <sys/time.h>
#include <errno.h>
#include <netdb.h>
#include <netinet/in.h>
#include <unistd.h>

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/tcp.h>

#ifndef STBS /*CQ1279810*/
#include <sys/ioctl.h>
#else
#include "ip_stbs_ext.h"
#endif

/* General includes */
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"

/* Intermodule includes*/
#include "coresal.h"
#include "nwtype.h"
#include "nwapi.h"
#include "coredbg.h"

/* Intramodule includes*/
#include "salforlx.h"
#include "ip_stack_type.h"

/*lint +e19 +e10 +e612 +e49 +e601 +e652 +e129 +e132 +e101 */
/*lint +e830 +e38 +e830 +e452 +e578 +e132 +e652 +e40 +e148*/

extern IP_STACK_TYPE g_ip_stack_type;

extern SAL_PFHOSTENT treck_gethostbyname(const SAL_PFCHAR name);
#ifdef ENABLE_LP64_SUPPORT
extern int treck_sethostbyname(SAL_PFCHAR name, uint32_t ipaddr);
#else
extern int treck_sethostbyname(SAL_PFCHAR name, ULONG ipaddr);
#endif


static SAL_SOCKET_IF_CLASS sal_lnx_socket_class = {
                                                    (SAL_FDSET)sal_lnx_fdset,
                                                    (SAL_FDCLR)sal_lnx_fdclr,
                                                    (SAL_FDISSET)sal_lnx_fdisset,
                                                    (SAL_FDZERO)sal_lnx_fdzero,

                                                    (SAL_HTONS)sal_lnx_htons,
                                                    (SAL_NTOHS)sal_lnx_ntohs,
                                                    (SAL_HTONL)sal_lnx_htonl,
                                                    (SAL_NTOHL)sal_lnx_ntohl,

                                                    (SAL_GETLASTERROR)sal_lnx_getlasterror,
                                                    (SAL_CLEARLASTERROR)sal_lnx_clearlasterror,
                                                    (SAL_GETPEERNAME)sal_lnx_getpeername,
                                                    (SAL_GETSOCKNAME)sal_lnx_getsockname,
                                                    (SAL_GETWAITINGBYTES)sal_lnx_getwaitingbytes,

                                                    (SAL_GETSOCKETERROR)sal_lnx_getsocketerror,

                                                    (SAL_CLOSESOCKET)sal_lnx_closesocket,
                                                    (SAL_CREATE_SOCKET)sal_lnx_socket,
                                                    (SAL_LISTEN)sal_lnx_listen,
                                                    (SAL_ACCEPT)sal_lnx_accept,
                                                    (SAL_CONNECT)sal_lnx_connect,
                                                    (SAL_SEND)sal_lnx_send,
                                                    (SAL_RECV)sal_lnx_recv,
                                                    (SAL_IOCTLSOCKET)sal_lnx_ioctlsocket,

                                                    (SAL_SELECT)sal_lnx_select,
                                                    (SAL_SENDTO)sal_lnx_sendto,
                                                    (SAL_RECVFROM)sal_lnx_recvfrom,

                                                    (SAL_SETSOCKOPT)sal_lnx_setsockopt,
                                                    (SAL_GETSOCKOPT)sal_lnx_getsockopt,
                                                    (SAL_BIND)sal_lnx_bind,
                                                    (SAL_INET_ADDR)sal_lnx_inet_addr,
                                                    (SAL_INET_ATON)sal_lnx_inet_aton,
                                                    (SAL_INET_NTOA)sal_lnx_inet_ntoa,
                                                    (SAL_REGISTER_SOCKET_CB)sal_lnx_register_socket_cb,
                                                    (SAL_UNREGISTER_SOCKET_CB)sal_lnx_unregister_socket_cb,
                                                    (SAL_ONE_TIME_SOCK_CB)sal_lnx_one_time_sock_cb,
#ifndef DISABLE_TRECK_DNS_CLIENT
                                                    /*Use this macro only when you
                                                    want to use linux ip stack and not treck*/
                                                    (SAL_GETHOSTBYNAME)treck_gethostbyname,
                                                    (SAL_SETHOSTBYNAME)treck_sethostbyname,
#else
                                                    (SAL_GETHOSTBYNAME)sal_lnx_gethostbyname,
                                                    (SAL_SETHOSTBYNAME)sal_lnx_sethostbyname,
#endif/*DISABLE_TRECK_DNS_CLIENT*/
                                                    (SAL_REGISTER_SOCKET_CB_PARAM)sal_lnx_register_socket_cb_param,
#ifdef ENABLE_IPV6_SUPPORT
                                                    (SAL_GETADDRINFO)sal_lnx_getaddrinfo,  /* IPV6 changes start*/
                                                    (SAL_FREEADDRINFO)sal_lnx_freeaddrinfo,
                                                    (SAL_INET_NTOP)sal_lnx_inet_ntop,  
                                                    (SAL_INET_PTON)sal_lnx_inet_pton    /* IPV6 changes end*/
#endif
                                                  };

#define MIN(A, B)       ( ((A) < (B)) ? (A) : (B) )

#define SAL_LX_MAX_SUPPORTED_ERRORS   (151)

/* These pointers are standard BSD specific. */
/* The convention used here is all variables/pointers which are standard BSD specific starts with std_ */
typedef struct hostent                *STD_PFHOSTENT;
typedef struct sockaddr               *STD_PSOCKADDR;
typedef const struct sockaddr         *STD_PCSOCKADDR;
typedef struct timeval                *STD_PTIMEVAL;
typedef const struct timeval          *STD_PCTIMEVAL;

/*
 * Nearest appropriate STANDARD BSD  Error codes mapped to Sal error codes,
 */
static UBYTE std_err_to_sal_err[SAL_LX_MAX_SUPPORTED_ERRORS] =
{
    E_NOERROR,  /*   0             (ERR_BASE = 0)  */
    E_PERM,     /*   EPERM         (ERR_BASE+1)ERR_BASE = 0  */
    E_NOENT,    /*   ENOENT        (ERR_BASE+2)  */
    E_PERM,     /*   ESRCH         (ERR_BASE+3)  */
    E_INTR,     /*   EINTR         (ERR_BASE+4)  */
    E_IO,       /*   EIO           (ERR_BASE+5)  */
    E_NXIO,     /*   ENXIO         (ERR_BASE+6)  */
    E_PERM,     /*   E2BIG         (ERR_BASE+7)  */
    E_PERM,     /*   ENOEXEC       (ERR_BASE+8)  */
    E_BADF,     /*   EBADF         (ERR_BASE+9)  */
    E_PERM,     /*   ECHILD        (ERR_BASE+10) */
    E_WOULDBLOCK,/*   EAGAIN  (ERR_BASE+11) */
    E_NOPKTS,   /*   ENOMEM        (ERR_BASE+12) */
    E_ACCESS,   /*   EACCES        (ERR_BASE+13) */
    E_FAULT,    /*   EFAULT        (ERR_BASE+14) */
    E_PERM,     /*   ENOTBLK       (ERR_BASE+15) */
    E_PERM,     /*   EBUSY         (ERR_BASE+16) */
    E_PERM,     /*   EEXIST        (ERR_BASE+17) */
    E_PERM,     /*   EXDEV         (ERR_BASE+18) */
    E_NODEV,    /*   ENODEV        (ERR_BASE+19) */
    E_PERM,     /*   ENOTDIR       (ERR_BASE+20) */
    E_PERM,     /*   EISDIR        (ERR_BASE+21) */
    E_INVAL,    /*   EINVAL        (ERR_BASE+22) */
    E_PERM,     /*   ENFILE        (ERR_BASE+23) */
    E_MFILE,    /*   EMFILE        (ERR_BASE+24) */
    E_PERM,     /*   ENOTTY        (ERR_BASE+25) */
    E_PERM,     /*   ETXTBSY       (ERR_BASE+26) */
    E_PERM,     /*   EFBIG         (ERR_BASE+27) */
    E_PERM,     /*   ENOSPC        (ERR_BASE+28) */
    E_PERM,     /*   ESPIPE        (ERR_BASE+29)  */
    E_PERM,     /*   EROFS         (ERR_BASE+30)  */
    E_PERM,     /*   EMLINK        (ERR_BASE+31)  */
    E_PERM,     /*   EPIPE         (ERR_BASE+32)  */
    E_PERM,     /*   EDOM          (ERR_BASE+33)  */
    E_PERM,     /*   ERANGE        (ERR_BASE+34)  */
    E_PERM,     /*   ENOMSG        (ERR_BASE+35)  */
    E_PERM,     /*   EIDRM         (ERR_BASE+36)  */
    E_PERM,     /*   ECHRNG        (ERR_BASE+37)  */
    E_PERM,     /*   EL2NSYNC      (ERR_BASE+38) */
    E_PERM,     /*   EL3HLT        (ERR_BASE+39) */
    E_PERM,     /*   EL3RST        (ERR_BASE+40) */
    E_PERM,     /*   ELNRNG        (ERR_BASE+41) */
    E_PERM,     /*   EUNATCH       (ERR_BASE+42) */
    E_PERM,     /*   ENOCSI        (ERR_BASE+43) */
    E_PERM,     /*   EL2HLT        (ERR_BASE+44) */
    E_PERM,     /*   EDEADLK       (ERR_BASE+45) */
    E_PERM,     /*   ENOLCK        (ERR_BASE+46) */
    E_PERM,     /*   NOTUSED       (ERR_BASE+47) */
    E_PERM,     /*   NOTUSED       (ERR_BASE+48) */
    E_PERM,     /*   NOTUSED       (ERR_BASE+49) */
    E_PERM,     /*   EBADE         (ERR_BASE+50) */
    E_PERM,     /*   EBADR         (ERR_BASE+51) */
    E_PERM,     /*   EXFULL        (ERR_BASE+52) */
    E_PERM,     /*   ENOANO        (ERR_BASE+53) */
    E_PERM,     /*   EBADRQC       (ERR_BASE+54) */
    E_PERM,     /*   EBADSLT       (ERR_BASE+55) */
    E_PERM,     /*   EDEADLOCK     (ERR_BASE+56) */
    E_PERM,     /*   NOTUSED       (ERR_BASE+57) */
    E_PERM,     /*   NOTUSED       (ERR_BASE+58) */
    E_PERM,     /*   EBFONT        (ERR_BASE+59) */
    E_PERM,     /*   ENOSTR        (ERR_BASE+60) */
    E_PERM,     /*   ENODATA       (ERR_BASE+61) */
    E_PERM,     /*   ETIME         (ERR_BASE+62) */
    E_PERM,     /*   ENOSR         (ERR_BASE+63) */
    E_PERM,     /*   ENONET        (ERR_BASE+64) */
    E_PERM,     /*   ENOPKG        (ERR_BASE+65) */
    E_PERM,     /*   EREMOTE       (ERR_BASE+66) */
    E_PERM,     /*   ENOLINK       (ERR_BASE+67) */
    E_PERM,     /*   EADV          (ERR_BASE+68) */
    E_PERM,     /*   ESRMNT        (ERR_BASE+69) */
    E_PERM,     /*   ECOMM         (ERR_BASE+70) */
    E_PERM,     /*   EPROTO        (ERR_BASE+71) */
    E_PERM,     /*   NOTUSED       (ERR_BASE+72) */
    E_PERM,     /*   EDOTDOT       (ERR_BASE+73) */
    E_PERM,     /*   EMULTIHOP     (ERR_BASE+74) */
    E_PERM,     /*   NOTUSED       (ERR_BASE+75) */
    E_PERM,     /*   NOTUSED       (ERR_BASE+76) */
    E_PERM,     /*   EBADMSG       (ERR_BASE+77) */
    E_PERM,     /*   ENAMETOOLONG  (ERR_BASE+78) */
    E_PERM,     /*   EOVERFLOW     (ERR_BASE+79) */
    E_PERM,     /*   ENOTUNIQ      (ERR_BASE+80) */
    E_PERM,     /*   EBADFD        (ERR_BASE+81) */
    E_PERM,     /*   EREMCHG       (ERR_BASE+82) */
    E_PERM,     /*   ELIBACC       (ERR_BASE+83) */
    E_PERM,     /*   ELIBBAD       (ERR_BASE+84) */
    E_PERM,     /*   ELIBSCN       (ERR_BASE+85) */
    E_PERM,     /*   ELIBMAX       (ERR_BASE+86) */
    E_PERM,     /*   ELIBEXEC      (ERR_BASE+87) */
    E_PERM,     /*   EILSEQ        (ERR_BASE+88) */
    E_PERM,     /*   ENOSYS        (ERR_BASE+89) */
    E_PERM,     /*   ELOOP         (ERR_BASE+90) */
    E_PERM,     /*   ERESTART(     (ERR_BASE+91) */
    E_PERM,     /*   ESTRPIPE      (ERR_BASE+92) */
    E_PERM,     /*   ENOTEMPTY     (ERR_BASE+93) */
    E_PERM,     /*   EUSERS        (ERR_BASE+94) */
    E_NOTSOCK,      /*ENOTSOCK          (ERR_BASE+95) */
    E_DESTADDREQ,   /*EDESTADDRREQ      (ERR_BASE+96) */
    E_OUTPUTFULL,   /*EMSGSIZE          (ERR_BASE+97) */
    E_OPNOTSUPPORT, /*EPROTOTYPE            (ERR_BASE+98) */
    E_NOPROTOOPT,   /*ENOPROTOOPT           (ERR_BASE+99) */
    E_PERM,     /*   NOTUSED       (ERR_BASE+100) */
    E_PERM,     /*   NOTUSED       (ERR_BASE+101) */
    E_PERM,     /*   NOTUSED       (ERR_BASE+102) */
    E_PERM,     /*   NOTUSED       (ERR_BASE+103) */
    E_PERM,     /*   NOTUSED       (ERR_BASE+104) */
    E_PERM,     /*   NOTUSED       (ERR_BASE+105) */
    E_PERM,     /*   NOTUSED       (ERR_BASE+106) */
    E_PERM,     /*   NOTUSED       (ERR_BASE+107) */
    E_PERM,     /*   NOTUSED       (ERR_BASE+108) */
    E_PERM,     /*   NOTUSED       (ERR_BASE+109) */
    E_PERM,     /*   NOTUSED       (ERR_BASE+110) */
    E_PERM,     /*   NOTUSED       (ERR_BASE+111) */
    E_PERM,     /*   NOTUSED       (ERR_BASE+112) */
    E_PERM,     /*   NOTUSED       (ERR_BASE+113) */
    E_PERM,     /*   NOTUSED       (ERR_BASE+114) */
    E_PERM,     /*   NOTUSED       (ERR_BASE+115) */
    E_PERM,     /*   NOTUSED       (ERR_BASE+116) */
    E_PERM,     /*   NOTUSED       (ERR_BASE+117) */
    E_PERM,     /*   NOTUSED       (ERR_BASE+118) */
    E_PERM,     /*   NOTUSED       (ERR_BASE+119) */
    E_NOPROTOOPT,   /*EPROTONOSUPPORT   (ERR_BASE+120) */
    E_TNOSUPPORT,   /*ESOCKTNOSUPPORT   (ERR_BASE+121) */
    E_OPNOTSUPPORT, /*EOPNOTSUPP        (ERR_BASE+122) */
    E_AFNOSUPPORT,  /*EPFNOSUPPORT      (ERR_BASE+123) */
    E_AFNOSUPPORT,  /*EAFNOSUPPORT      (ERR_BASE+124) */
    E_ADDRINUSE,    /*EADDRINUSE        (ERR_BASE+125) */
    E_ADDRNOTAVAIL, /*EADDRNOTAVAIL     (ERR_BASE+126) */
    E_NETDOWN,      /*ENETDOWN          (ERR_BASE+127) */
    E_NETUNREACH,   /*ENETUNREACH           (ERR_BASE+128) */
    E_NOTCONN,      /*ENETRESET         (ERR_BASE+129) */
    E_NOTCONN,      /*ECONNABORTED      (ERR_BASE+130) */
    E_NOTCONN,      /*ECONNRESET            (ERR_BASE+131) */
    E_NOPKTS,       /*ENOBUFS               (ERR_BASE+132) */
    E_ISCONN,       /*EISCONN               (ERR_BASE+133) */
    E_NOTCONN,      /*ENOTCONN          (ERR_BASE+134) */
    E_PERM,         /*EUCLEAN               (ERR_BASE+135) */
    E_PERM,         /*NOTUSED       (ERR_BASE+136) */
    E_PERM,         /*ENOTNAM               (ERR_BASE+137) */
    E_PERM,         /*ENAVAIL               (ERR_BASE+138) */
    E_PERM,         /*EISNAM                (ERR_BASE+139) */
    E_PERM,         /*EREMOTEIO         (ERR_BASE+140) */
    E_PERM,         /*EINIT             (ERR_BASE+141) */
    E_PERM,         /*EREMDEV               (ERR_BASE+142) */
    E_SHUTDOWN,     /*ESHUTDOWN         (ERR_BASE+143) */
    E_PERM,         /*ETOOMANYREFS        (ERR_BASE+144) */
    E_TIMEDOUT,     /*ETIMEDOUT         (ERR_BASE+6145) */
    E_CONNREFUSED,  /*ECONNREFUSED        (ERR_BASE+146) */
    E_PERM,         /*EHOSTDOWN         (ERR_BASE+147) */
    E_NETUNREACH,   /*EHOSTUNREACH        (ERR_BASE+148) */
    E_INPROGRESS,   /*EALREADY            (ERR_BASE+149) */
    E_INPROGRESS    /*EINPROGRESS         (ERR_BASE+150) */
};

static int SalSockOptToStdSockOpt(int option_name);
static int SalTCPOptToStdTCPOpt(int option_name);
static int SalIPOptToStdIPOpt(int option_name);
static int SalAddrFamilyToStdAddrFamily(int sal_family);
static int SalSocTypeToStdSockType(int sal_type);
static int SalProtocolToStdProtocol(int sal_protocol);
static int SalFlagsToStdFlags(int sal_flags);
static int SalLevelToStdLevel(int sal_level);

#ifdef ENABLE_IPV6_SUPPORT
/*CQ 875334 - [IPV6] Add IPV6 support to MHCORE*/
static int SalIPV6OptToStdIPV6Opt(int option_name);
static int StdAddrFamilyToSalAddrFamily(int std_family);
static int StdProtocolToSalProtocol(int std_protocol);
static int StdSocTypeToSalSockType(int std_type);
#endif

/* CQ1000461: This function does the mapping of underlying architecture
    BSD error codes to SAL error codes, currently BSD error codes having
    upto 150 values are considered */
static void SalLnxInit();

#define INIT_SAL_LNX_ERROR(array,sizeof_array,index,value) do{ \
                                if(index < sizeof_array)   \
                                {                          \
                                    array[index]=value;    \
                                }                          \
                            }while(FALSE)


/* Local Function definitions */

/******************************************************************************
 *  Function Name : SalLnxInit
 *
 *  Description      : Maps standard BSD error codes supported by the underlying architecture
 *                           to SAL error codes
 *
 *  Input Params   : None
 *  Output Params : None
 *  Returns           : None
 ******************************************************************************/

static void SalLnxInit()
{
    
    /*lint -e717*/
    /*lint -e506*/
    /*Errnos from /asm-generic/errno-base.h of linux*/
#ifdef EPERM
    INIT_SAL_LNX_ERROR(std_err_to_sal_err,sizeof(std_err_to_sal_err),EPERM,E_PERM);
#endif /* EPERM */

#ifdef EPIPE
    INIT_SAL_LNX_ERROR(std_err_to_sal_err,sizeof(std_err_to_sal_err),EPIPE,E_NOTCONN);
#endif /* EPIPE */

#ifdef EINTR
    INIT_SAL_LNX_ERROR(std_err_to_sal_err,sizeof(std_err_to_sal_err),EINTR,E_INTR);
#endif /* EINTR */

#ifdef EBADF
    INIT_SAL_LNX_ERROR(std_err_to_sal_err,sizeof(std_err_to_sal_err),EBADF,E_BADF);
#endif /* EBADF */

#ifdef EAGAIN
    /*We dont eagain in treck so mapping it to e_wouldblock*/
    INIT_SAL_LNX_ERROR(std_err_to_sal_err,sizeof(std_err_to_sal_err),EAGAIN,E_WOULDBLOCK);
#endif /* EAGAIN */    

/*Errnos from /asm-generic/errno.h*/
#ifdef EWOULDBLOCK
    INIT_SAL_LNX_ERROR(std_err_to_sal_err,sizeof(std_err_to_sal_err),EWOULDBLOCK ,E_WOULDBLOCK);
#endif /* EWOULDBLOCK */

#ifdef ENOLINK
    INIT_SAL_LNX_ERROR(std_err_to_sal_err,sizeof(std_err_to_sal_err),ENOLINK,E_PERM);
#endif /* ENOLINK */

#ifdef EPROTO
    INIT_SAL_LNX_ERROR(std_err_to_sal_err,sizeof(std_err_to_sal_err),EPROTO,E_PERM);
#endif /* EPROTO */

#ifdef EBADFD
    INIT_SAL_LNX_ERROR(std_err_to_sal_err,sizeof(std_err_to_sal_err),EBADFD,E_BADF);
#endif /* EBADFD */    

#ifdef ERESTART
    INIT_SAL_LNX_ERROR(std_err_to_sal_err,sizeof(std_err_to_sal_err),ERESTART,E_INTR);
#endif /* ERESTART */    

#ifdef ENOTSOCK
    INIT_SAL_LNX_ERROR(std_err_to_sal_err,sizeof(std_err_to_sal_err),ENOTSOCK,E_NOTSOCK);
#endif /* ENOTSOCK */

/*Errnos from arch/machine type /include/asm/errno.h*/
#ifdef EDESTADDRREQ
    INIT_SAL_LNX_ERROR(std_err_to_sal_err,sizeof(std_err_to_sal_err),EDESTADDRREQ ,E_DESTADDREQ);
#endif /* EDESTADDRREQ */    

#ifdef EPROTOTYPE
    INIT_SAL_LNX_ERROR(std_err_to_sal_err,sizeof(std_err_to_sal_err),EPROTOTYPE ,E_OPNOTSUPPORT);
#endif /* EPROTOTYPE */    

#ifdef ENOPROTOOPT
    INIT_SAL_LNX_ERROR(std_err_to_sal_err,sizeof(std_err_to_sal_err),ENOPROTOOPT,E_NOPROTOOPT);
#endif /* ENOPROTOOPT */

#ifdef EPROTONOSUPPORT
    INIT_SAL_LNX_ERROR(std_err_to_sal_err,sizeof(std_err_to_sal_err),EPROTONOSUPPORT,E_NOPROTOOPT);
#endif /* EPROTONOSUPPORT */

#ifdef ESOCKTNOSUPPORT
    INIT_SAL_LNX_ERROR(std_err_to_sal_err,sizeof(std_err_to_sal_err),ESOCKTNOSUPPORT,E_TNOSUPPORT);
#endif /* ESOCKTNOSUPPORT */    

#ifdef EOPNOTSUPP
    INIT_SAL_LNX_ERROR(std_err_to_sal_err,sizeof(std_err_to_sal_err),EOPNOTSUPP,E_OPNOTSUPPORT);
#endif /* EOPNOTSUPP */

#ifdef EPFNOSUPPORT    
    INIT_SAL_LNX_ERROR(std_err_to_sal_err,sizeof(std_err_to_sal_err),EPFNOSUPPORT,E_AFNOSUPPORT); 
#endif /* EPFNOSUPPORT */

#ifdef EAFNOSUPPORT
    INIT_SAL_LNX_ERROR(std_err_to_sal_err,sizeof(std_err_to_sal_err),EAFNOSUPPORT,E_AFNOSUPPORT);
#endif /* EAFNOSUPPORT */

#ifdef EADDRINUSE
    INIT_SAL_LNX_ERROR(std_err_to_sal_err,sizeof(std_err_to_sal_err),EADDRINUSE,E_ADDRINUSE);
#endif /* EADDRINUSE */

#ifdef EADDRNOTAVAIL
    INIT_SAL_LNX_ERROR(std_err_to_sal_err,sizeof(std_err_to_sal_err),EADDRNOTAVAIL,E_ADDRNOTAVAIL);
#endif /* EADDRNOTAVAIL */

#ifdef ENETDOWN
    INIT_SAL_LNX_ERROR(std_err_to_sal_err,sizeof(std_err_to_sal_err),ENETDOWN,E_NETDOWN);
#endif /* ENETDOWN */    

#ifdef ENETUNREACH
    INIT_SAL_LNX_ERROR(std_err_to_sal_err,sizeof(std_err_to_sal_err),ENETUNREACH,E_NETUNREACH);
#endif /* ENETUNREACH */

#ifdef ENETRESET
    INIT_SAL_LNX_ERROR(std_err_to_sal_err,sizeof(std_err_to_sal_err),ENETRESET,E_NETDOWN);
#endif /* ENETRESET */

/*Connection related*/
#ifdef ECONNABORTED
    INIT_SAL_LNX_ERROR(std_err_to_sal_err,sizeof(std_err_to_sal_err),ECONNABORTED,E_NOTCONN);
#endif /* ECONNABORTED */

#ifdef ECONNRESET
    INIT_SAL_LNX_ERROR(std_err_to_sal_err,sizeof(std_err_to_sal_err),ECONNRESET,E_NOTCONN);
#endif /* ECONNRESET */

#ifdef ENOBUFS    
    INIT_SAL_LNX_ERROR(std_err_to_sal_err,sizeof(std_err_to_sal_err),ENOBUFS,E_NOPKTS);
#endif /* ENOBUFS */

#ifdef EISCONN    
    INIT_SAL_LNX_ERROR(std_err_to_sal_err,sizeof(std_err_to_sal_err),EISCONN,E_ISCONN);
#endif /* EISCONN */

#ifdef ENOTCONN
    INIT_SAL_LNX_ERROR(std_err_to_sal_err,sizeof(std_err_to_sal_err),ENOTCONN,E_NOTCONN);
#endif /* ENOTCONN */

#ifdef ESHUTDOWN    
    INIT_SAL_LNX_ERROR(std_err_to_sal_err,sizeof(std_err_to_sal_err),ESHUTDOWN,E_SHUTDOWN);
#endif /* ESHUTDOWN */

#ifdef ETIMEDOUT    
    INIT_SAL_LNX_ERROR(std_err_to_sal_err,sizeof(std_err_to_sal_err),ETIMEDOUT,E_TIMEDOUT);
#endif /* ETIMEDOUT */

#ifdef ECONNREFUSED
    INIT_SAL_LNX_ERROR(std_err_to_sal_err,sizeof(std_err_to_sal_err),ECONNREFUSED,E_CONNREFUSED);
#endif /* ECONNREFUSED */

#ifdef EHOSTDOWN
    INIT_SAL_LNX_ERROR(std_err_to_sal_err,sizeof(std_err_to_sal_err),EHOSTDOWN,E_PERM);
#endif /* EHOSTDOWN */

#ifdef EHOSTUNREACH
    INIT_SAL_LNX_ERROR(std_err_to_sal_err,sizeof(std_err_to_sal_err),EHOSTUNREACH,E_NETUNREACH);
#endif /* EHOSTUNREACH */

#ifdef EWOULDBLOCK
    INIT_SAL_LNX_ERROR(std_err_to_sal_err,sizeof(std_err_to_sal_err),EWOULDBLOCK,E_WOULDBLOCK);
#endif /* EWOULDBLOCK */

#ifdef EALREADY
    INIT_SAL_LNX_ERROR(std_err_to_sal_err,sizeof(std_err_to_sal_err),EALREADY,E_INPROGRESS);
#endif /* EALREADY */

#ifdef EINPROGRESS
    INIT_SAL_LNX_ERROR(std_err_to_sal_err,sizeof(std_err_to_sal_err),EINPROGRESS,E_INPROGRESS);
#endif /* EINPROGRESS */    

/*lint +e717*/
/*lint +e506*/

}


/******************************************************************************
 *  Function Name : SalSockOptToStdSockOpt
 *
 *  Description   : Converts SAL specifc socket options to corresponding standard  BSD
 *                       socket options.
 *
 *  Input Params  : int option_name
 *  Output Params :
 *  Returns       : valid std_option_name if successful, -1 in case of error.
 ******************************************************************************/
static int SalSockOptToStdSockOpt(int option_name)
{
    int std_option_name = -1; /*Initialise to error value */

    switch(option_name)
    {
        case SAL_SO_DEBUG:
            std_option_name = SO_DEBUG;
            break;
        case SAL_SO_ACCEPTCONN:
            std_option_name = SO_ACCEPTCONN;
            break;
        case SAL_SO_REUSEADDR:
            std_option_name = SO_REUSEADDR;
            break;
        case SAL_SO_KEEPALIVE:
            std_option_name = SO_KEEPALIVE;
            break;
        case SAL_SO_DONTROUTE:
            std_option_name = SO_DONTROUTE;
            break;
        case SAL_SO_BROADCAST:
            std_option_name = SO_BROADCAST;
            break;
        case SAL_SO_LINGER:
            std_option_name = SO_LINGER;
            break;
        case SAL_SO_OOBINLINE:
            std_option_name = SO_OOBINLINE;
            break;
        case SAL_SO_TIMESTAMP:
            std_option_name = SO_TIMESTAMP;
            break;
        case SAL_SO_SNDBUF:
            std_option_name = SO_SNDBUF;
            break;
        case SAL_SO_RCVBUF:
            std_option_name = SO_RCVBUF;
            break;
        case SAL_SO_SNDLOWAT:
            std_option_name = SO_SNDLOWAT;
            break;
        case SAL_SO_RCVLOWAT:
            std_option_name = SO_RCVLOWAT;
            break;
        case SAL_SO_SNDTIMEO:
            std_option_name = SO_SNDTIMEO;
            break;
        case SAL_SO_RCVTIMEO:
            std_option_name = SO_RCVTIMEO;
            break;
        case SAL_SO_ERROR:
            std_option_name = SO_ERROR;
            break;
        case SAL_SO_BINDTODEVICE:
            std_option_name = SO_BINDTODEVICE;
            break;
        case SAL_SO_TYPE:
            std_option_name = SO_TYPE;
            break;
        case SAL_SO_USELOOPBACK:
        case SAL_SO_REUSEPORT:
        case SAL_SO_IPHDRINCL:
        case SAL_SO_UNPACKEDDATA:
        case SAL_SO_DELAYED_ACK:
        case SAL_SO_REUSESOCK:
        case SAL_TM_SO_SNDAPPEND:
        case SAL_TM_SO_RCVCOPY:
            /* Not supported in STD BSD */
            break;
        default:
            /* Not supported in STD BSD */
                    break;

    }

    return std_option_name;
}


/******************************************************************************
 *  Function Name : SalTCPOptToStdTCPOpt
 *
 *  Description   : Converts SAL specifc TCP options to corresponding standard
 *                  BSD TCP options.
 *
 *  Input Params  : int option_name
 *  Output Params :
 *  Returns       : valid std_option_name if successful, -1 in case of error.
 ******************************************************************************/
static int SalTCPOptToStdTCPOpt(int option_name)
{
    int std_option_name = -1;/*Initialise to error value */

    switch(option_name)
    {
        case SAL_TCP_NODELAY:
            std_option_name = TCP_NODELAY;
            break;
        case SAL_TCP_MAXSEG:
            std_option_name = TCP_MAXSEG;
            break;
        case SAL_TCP_NOPUSH:
        case SAL_TCP_STDURG:
        case SAL_TCP_MAXRT:
        case SAL_TCP_KEEPALIVE:
        case SAL_TM_TCP_SEL_ACK:
        case SAL_TM_TCP_WND_SCALE:
        case SAL_TM_TCP_TS:
        case SAL_TM_TCP_SLOW_START:
        case SAL_TM_TCP_PUSH_ALL:
        case SAL_TM_TCP_DELAY_ACK:
        case SAL_TM_TCP_MAX_REXMIT:
        case SAL_TM_TCP_KEEPALIVE_INTV:
        case SAL_TM_TCP_KEEPALIVE_CNT:
        case SAL_TM_TCP_FINWT2TIME:
        case SAL_TM_TCP_2MSLTIME:
        case SAL_TM_TCP_RTO_DEF:
        case SAL_TM_TCP_RTO_MIN:
        case SAL_TM_TCP_RTO_MAX:
        case SAL_TM_TCP_PROBE_MIN:
        case SAL_TM_TCP_PROBE_MAX:
            /* Not supported in STD BSD */
            break;

        default:
            /* Not supported in STD BSD */
                    break;
    }

    return std_option_name;
}

/******************************************************************************
 *  Function Name : SalIPOptToStdIPOpt
 *
 *  Description   : Converts SAL specifc IP options to corresponding standard  BSD
 *                       IP options.
 *
 *  Input Params  : int option_name
 *  Output Params :
 *  Returns       : valid std_option_name if successful, -1 in case of error.
 ******************************************************************************/
static int SalIPOptToStdIPOpt(int option_name)
{
    int std_option_name = -1; /*Initialise to error value */

    switch(option_name)
    {
        case SAL_IPO_TTL:
            std_option_name = IP_TTL;
            break;
        case SAL_IPO_TOS:
            std_option_name = IP_TOS;
            break;
        case SAL_IPO_MULTICAST_TTL:
            std_option_name = IP_MULTICAST_TTL;
            break;
        case SAL_IPO_MULTICAST_IF:
            std_option_name = IP_MULTICAST_IF;
            break;
        case SAL_IPO_ADD_MEMBERSHIP:
            std_option_name = IP_ADD_MEMBERSHIP;
            break;
        case SAL_IPO_DROP_MEMBERSHIP:
            std_option_name = IP_DROP_MEMBERSHIP;
            break;
        case SAL_IPO_HDRINCL:
            std_option_name = IP_HDRINCL;
            break;
        case SAL_IPO_SRCADDR:
        default:
            /* Not supported in STD BSD */
            break;
    }

    return std_option_name;
}

/******************************************************************************
 *  Function Name : SalAddrFamilyToStdAddrFamily
 *
 *  Description   : Converts SAL specifc address family to corresponding standard  BSD
 *                       address family.
 *
 *  Input Params  : int sal_family
 *  Output Params :
 *  Returns       : valid std_family if successful, -1 in case of error.
 ******************************************************************************/
static int SalAddrFamilyToStdAddrFamily(int sal_family)
/*CQ 875334 - [IPV6] Add IPV6 support to MHCORE*/
{
    int std_family = -1;/*Initialise to error value */

    switch (sal_family)
    {
        case SAL_AF_INET:
            std_family = AF_INET;
            break;
        case SAL_AF_INET6:
            std_family = AF_INET6;
            break;
        #ifdef ENABLE_IPV6_SUPPORT  
        case SAL_AF_UNSPEC: 
            std_family = AF_UNSPEC;
            break;
        #endif  
        default:
            break;
    }

    return std_family;
}

/******************************************************************************
 *  Function Name : SalSocTypeToStdSockType
 *
 *  Description   : Converts SAL specifc socket type to corresponding standard  BSD
 *                  socket type.
 *
 *  Input Params  : int sal_type
 *  Output Params :
 *  Returns       : valid std_type if successful, -1 in case of error.
 ******************************************************************************/
static int SalSocTypeToStdSockType(int sal_type)
{
    int std_type = -1;/*Initialise to error value */

    switch (sal_type)
    {
        case SAL_SOCK_STREAM:
            std_type = (int)SOCK_STREAM;
            break;
        case SAL_SOCK_DGRAM:
            std_type = (int)SOCK_DGRAM;
            break;
        case SAL_SOCK_RAW:
            std_type = (int)SOCK_RAW;
            break;
        case SAL_SOCK_RDM:
            std_type = (int)SOCK_RDM;
            break;
        case SAL_SOCK_SEQPACKET:
            std_type = (int)SOCK_SEQPACKET;
            break;
        default:
            /* Not supported in STD BSD */
            break;
    }

    return std_type;
}

/******************************************************************************
 *  Function Name : SalSocTypeToStdSockType
 *
 *  Description   : Converts SAL specifc protocol to corresponding standard  BSD
 *                  protocol.
 *
 *  Input Params  : int sal_protocol
 *  Output Params :
 *  Returns       : valid std_protocol if successful, -1 in case of error.
 ******************************************************************************/
static int SalProtocolToStdProtocol(int sal_protocol)
{
    int std_protocol = -1; /*Initialise to error value */

    switch (sal_protocol)
    {
        case SAL_IP_PROTOIP:
            std_protocol = IPPROTO_IP;
            break;
        case SAL_IP_PROTOICMP:
            std_protocol = IPPROTO_ICMP;
            break;
        case SAL_IP_PROTOIGMP:
            std_protocol = IPPROTO_IGMP;
            break;
        case SAL_IP_PROTOTCP:
            std_protocol = IPPROTO_TCP;
            break;
        case SAL_IP_PROTOUDP:
            std_protocol = IPPROTO_UDP;
            break;
        default:
            /* Note: SAL_IP_PROTORDP, SAL_IP_PROTOOSPF, SAL_IP_PROTOTPACKET are not supported in BSD. */
            /* Not supported in STD BSD */
            break;

    }
      return std_protocol;
}

/******************************************************************************
 *  Function Name : SalFlagsToStdFlags
 *
 *  Description   : Converts SAL specifc flags to corresponding standard  BSD
 *                       flags.
 *
 *  Input Params  : int sal_flags
 *  Output Params :
 *  Returns       : valid std_flags if successful, -1 in case of error.
 ******************************************************************************/
static int SalFlagsToStdFlags(int sal_flags)
{
    int std_flags = 0;

    /* Currently we support conversion for these 3 flags. Add more flags as an when used. */
    if (sal_flags & SAL_MSG_OOB)
    {
        std_flags |= MSG_OOB;
    }

    if (sal_flags & SAL_MSG_PEEK)
    {
        std_flags |= MSG_PEEK;
    }

    if (sal_flags & SAL_MSG_WAITALL)
    {
        std_flags |= MSG_WAITALL;
    }


    return std_flags;
}

/******************************************************************************
 *  Function Name : SalLevelToStdLevel
 *
 *  Description   : Converts SAL specifc level to corresponding standard  BSD
 *                       level.
 *
 *  Input Params  : int sal_level
 *  Output Params :
 *  Returns       : valid std_level if successful, -1 in case of error.
 ******************************************************************************/
static int SalLevelToStdLevel(int sal_level)
{
    int std_level = -1;/*Initialise to error value */

    if (sal_level == SAL_SOL_SOCKET)
        std_level = SOL_SOCKET;
    else if (sal_level == SAL_IP_PROTOTCP)
        std_level = IPPROTO_TCP;
    else if (sal_level == SAL_IP_PROTOIP)
        std_level = IPPROTO_IP;
    
    #ifdef ENABLE_IPV6_SUPPORT
    else if (sal_level == SAL_IPPROTO_IPV6)
            std_level = IPPROTO_IPV6;
    #endif

    return std_level;
}

/******************************************************************************
 *  Function Name : sal_socket
 *
 *  Description   : Converts SAL params to BSD params and calls BSD socket().
 *
 *  Input Params  : int family, int type, int protocol
 *  Output Params : int
 *  Returns       : 0 if successful, -1 if error.
 ******************************************************************************/
int sal_lnx_socket(int family, int type, int protocol)
{
    int std_family = 0;
    int std_type = 0;
    int std_protocol = 0;
    int result = -1;    /*Initialise to error value */

    std_family = SalAddrFamilyToStdAddrFamily(family);

    if (std_family != -1)
    {
        std_type = SalSocTypeToStdSockType(type);

        if (std_type != -1)
        {
            std_protocol = SalProtocolToStdProtocol(protocol);

            if (std_protocol != -1)
            {
                /* To avoid unexpected results,
                   we will call STD BSD socket functions with only correct known parameters. */
                result = socket(std_family, std_type, std_protocol);
            }
        }
    }
    SAL_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "sal_lnx_socket", "Socket descriptor %d",result));
    return result;
}

/******************************************************************************
 *  Function Name : sal_lnx_listen
 *
 *  Description   : Calls BSD listen().
 *
 *  Input Params  : int socketDescriptor, int backLog
 *  Output Params : int
 *  Returns       : 0 if successful, -1 if error.
 ******************************************************************************/
int sal_lnx_listen(int socketDescriptor, int backLog)
{
    return listen(socketDescriptor, backLog);
}

/******************************************************************************
 *  Function Name : sal_lnx_accept
 *
 *  Description   : Converts SAL params to BSD params and calls BSD accept().
 *                  peerAddressPtr is coverted back to SAL specific.
 *
 *  Input Params  : int listenSocketDescriptor, SAL_PSOCKADDR peerAddressPtr, SAL_PFINT addressLengthPtr
 *  Output Params : int
 *  Returns       : non negative value if successful, -1 if error
 ******************************************************************************/
int sal_lnx_accept(int listenSocketDescriptor, SAL_PSOCKADDR peerAddressPtr, SAL_PFINT addressLengthPtr)
#ifdef ENABLE_IPV6_SUPPORT
{
    int result = -1;
    struct sockaddr_storage std_sockaddr;
    STD_PSOCKADDR   std_addr = (STD_PSOCKADDR)&std_sockaddr;
    int templength;

    if ( (NULL != addressLengthPtr) && (NULL != peerAddressPtr) )
    {   
        templength = *addressLengthPtr;
        result = accept(listenSocketDescriptor, (STD_PSOCKADDR)std_addr, addressLengthPtr);
        if ((-1 != result) && (*addressLengthPtr <= templength))
        {
            /* Standard structure was passed to the accept call,so before passing the structure */
            /* to the caller copying the fields to sal structure passed as input to this function*/

            memcpy(peerAddressPtr,std_addr,*addressLengthPtr);
            peerAddressPtr->sa_len = *addressLengthPtr;

            /* sal_sockaddr has sa_len as 1st field and sa_family as 2nd field. */
            /* But in std_sockaddr, there is no member as sa_len, instead sa_family is 2bytes. */
            /* Hence we need to copy sa_family of std_sockaddr to 2nd field of sal_sockaddr    */
            peerAddressPtr->sa_family=StdAddrFamilyToSalAddrFamily(std_addr->sa_family);
        }
     }
    return result;
}

#else

{
    int result = 0;

    if(addressLengthPtr == NULL)
    {
        result = -1;
    }
    if (result == 0)
    {
        if(peerAddressPtr != NULL)
        {
            peerAddressPtr->sa_len = 0;
        }
        result = accept(listenSocketDescriptor, (STD_PSOCKADDR)peerAddressPtr, addressLengthPtr);
        if((result == 0) && (peerAddressPtr != NULL))
        {
            peerAddressPtr->sa_len = sizeof(struct sal_sockaddr);
        }
    }

    return result;
}

#endif


/******************************************************************************
 *  Function Name : sal_lnx_connect
 *
 *  Description   : Converts SAL params to BSD params and calls BSD connect().
 *                  .
 *
 *  Input Params  : int socket, SAL_PCSOCKADDR addr, int addrlen
 *  Output Params : int
 *  Returns       : 0 if successful, -1 if error.
 ******************************************************************************/
int sal_lnx_connect(int socket_info, SAL_PCSOCKADDR addr, int addrlen)
#ifdef ENABLE_IPV6_SUPPORT
{
    struct sockaddr_storage std_sockaddr;
    STD_PSOCKADDR   std_addr = (STD_PSOCKADDR)&std_sockaddr;
    int ret_val = -1;
    int sock_err = 0;

    if ((addr != NULL) && (addrlen > 0 ))
    {
        memcpy(std_addr, addr, addrlen);

        /* sal_sockaddr has sa_len as 1st field and sa_family as 2nd field. */
        /* But in std_sockaddr, there is no member as sa_len, instead sa_family is 2bytes. */
        /* Hence we need to copy only 2nd field of sal_sockaddr as sa_family of std_sockaddr */

        std_addr->sa_family =SalAddrFamilyToStdAddrFamily(addr->sa_family);
        
    }
    ret_val = connect(socket_info, (STD_PCSOCKADDR)std_addr, addrlen);

    /*
        1. If -1 is the return value, then get the last error
        2. If the last error is E_INPROGRESS, then tell socket callback module
           to monitor connect completion or for error.
        3. Return the return value of connect() call.
    */

        /*
            PS:- We dont have to start monitoring sockets which are connected
                immediately(by luck ).
        */
    sock_err = sal_lnx_getsocketerror(socket_info);        
    if(-1 == ret_val)
    {

        if ((sock_err == E_INPROGRESS) ||
               (sock_err == E_INTR))
           {
                NWUpdateSocketStatus(socket_info, NW_SOCK_CB_MONITOR_CONNECT);
                SAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"sal_lnx_connect", "ERROR %d",ret_val));
           }
    }
    else if(0 == ret_val)
    {
            /*
                Sometimes connect returns 0 but still the errno is set as
                E_INPROGRESS. Writing to such socket results in getting SIG_PIPE
                It is responsiblity of individual socket user that its connected
                before sending any data. But we can ask the socketCBtask to start
                monitoring such Sockets( If necessary)
            */
           if ((sock_err == E_INPROGRESS))
           {
                NWUpdateSocketStatus(socket_info, NW_SOCK_CB_MONITOR_CONNECT);
           }

    }

    return ret_val;
}

#else

{
    struct sockaddr std_sockaddr;
    STD_PSOCKADDR   std_addr = NULL;
    int ret_val = -1;
    int sock_err = 0;

    if (addr != NULL)
    {
        std_addr = &std_sockaddr;
        memcpy(std_addr, addr, addrlen);

        /* sal_sockaddr has sa_len as 1st byte and sa_family as 2nd byte. */
        /* But in std_sockaddr, there is no member as sa_len, instead sa_family is 2bytes. */
        /* Hence we need to copy only 2nd byte of sal_sockaddr as sa_family of std_sockaddr */
        std_addr->sa_family = addr->sa_family;
    }

    ret_val = connect(socket_info, (STD_PCSOCKADDR)std_addr, addrlen);

    /*
        1. If -1 is the return value, then get the last error
        2. If the last error is E_INPROGRESS, then tell socket callback module
           to monitor connect completion or for error.
        3. Return the return value of connect() call.
    */

    /*
        PS:- We dont have to start monitoring sockets which are connected
            immediately(by luck ).
    */
       sock_err = sal_lnx_getsocketerror(socket_info);

    if(-1 == ret_val)
    {

       if ((sock_err == E_INPROGRESS) ||
           (sock_err == E_INTR))
       {
            NWUpdateSocketStatus(socket_info, NW_SOCK_CB_MONITOR_CONNECT);
       }
    }
    else if(0 == ret_val)
    {
        /*
            Sometimes connect returns 0 but still the errno is set as
            E_INPROGRESS. Writing to such socket results in getting SIG_PIPE
            It is responsiblity of individual socket user that its connected
            before sending any data. But we can ask the socketCBtask to start
            monitoring such Sockets( If necessary)
        */
       if ((sock_err == E_INPROGRESS))
       {
            NWUpdateSocketStatus(socket_info, NW_SOCK_CB_MONITOR_CONNECT);
       }

    }


    return ret_val;
}

#endif

/******************************************************************************
 *  Function Name : sal_lnx_GetWaitingBytes
 *
 *  Description   : Calls BSD recv(). This function returns number of bytes unread in socket buffer.
 *                  .
 *
 *  Input Params  : int sock_desc
 *  Output Params : int
 *  Returns       : 0 if successful, -1 if error.
 ******************************************************************************/
int sal_lnx_getwaitingbytes(int sock_desc)
{
    int nbytes = 0;
	
    ioctl(sock_desc, FIONREAD, &nbytes);

    return nbytes;
}

/******************************************************************************
 *  Function Name : sal_lnx_send
 *
 *  Description   : Calls BSD send().
 *                  .
 *
 *  Input Params  : int socket, const void* buffer, int buflen, int flags
 *  Output Params : int
 *  Returns       : 0 if successful, -1 if error.
 ******************************************************************************/
int sal_lnx_send(int socket_info, SAL_PFCCHAR buffer, int buflen, int flags)
{
    int std_flags = 0;
    int return_value = -1, sock_err = 0;

    if (flags != 0)
        std_flags = SalFlagsToStdFlags(flags);

/*So that we dont receive sig_pipe and receive epipe as return*/
    std_flags|= MSG_NOSIGNAL; /*
                                When the remote server closes the connection
                                and when we try to send data, it results in SIG_PIPE
                                This is handled in ucos_opt.c, but we really dont come
                                to know which socket resulted in this. This would force
                                send to return -1/ 0 and set errno as EPIPE. Now it's
                                responsiblity of individual module to handle this errno.
                             */

    return_value = send(socket_info, buffer, buflen, std_flags);

    sock_err = sal_lnx_getsocketerror(socket_info);

/*
    send would return EWOULDBLOCK or EAGAIN when there is no more space in buffer
    when buffer space is unavailable we ask socketcbtask to start monitoring the
    socket for free output buffer.

    Fix me :-
    There is a slight deviation here wrt to TRECK behaviour.
    TRECK :- Gives cb if space is available
    Linux :- We start monitoring only when space is no more available, application
             has to resend the data when send return -1 and errno is EAGAIN or
             EWOULDBLOCK

*/
    if(( return_value == -1 ) &&
       ((EWOULDBLOCK == sock_err)||(EAGAIN == sock_err)))
    {
        NWUpdateSocketStatus(socket_info, NW_SOCK_CB_MONITOR_SEND);
    }
    else if(return_value > 0) /*Send returns value greater then 0 for successful send
                                ie number of bytes send*/
    {
        NWUpdateSocketStatus(socket_info, NW_SOCK_CB_SEND_SUCCESS);
    }

    return return_value;
}

/******************************************************************************
 *  Function Name : sal_lnx_recv
 *
 *  Description   : Calls BSD recv().
 *                  .
 *
 *  Input Params  : int socket, void* buffer, int buflen, int flags
 *  Output Params : int
 *  Returns       : 0 if successful, -1 if error.
 ******************************************************************************/
int sal_lnx_recv(int socket_info, SAL_PFCHAR buffer, int buflen, int flags)
{
    int std_flags = 0;

    if (flags != 0)
        std_flags = SalFlagsToStdFlags(flags);

    return recv(socket_info, buffer, buflen, std_flags);
}


/******************************************************************************
 *  Function Name : sal_lnx_select
 *
 *  Description   : Coverts SAL params to BSD params and then calls BSD select().
 *                  Coverts the result back to SAL specific.
 *
 *  Input Params  : int fd, SAL_PFDSET fread, SAL_PFDSET fwrite,
 *                     SAL_PFDSET fexception,  SAL_PCTIMEVAL timeout
 *  Output Params : int
 *  Returns       : 0 if successful, -1 if error.
 ******************************************************************************/
int sal_lnx_select(int fd, SAL_PFDSET f_read, SAL_PFDSET f_write,
                      SAL_PFDSET fexception, SAL_PCTIMEVAL timeout)
{
    int result = 0;
    fd_set std_fread, std_fwrite, std_fexception;
    fd_set *stdfread = NULL, *stdfwrite = NULL, *stdfexception = NULL;
    int  len_to_cpy = 0;

   /* sizeof(sal_fd_set) is 68 and sizeof(std_fread) is 128.
      So we need to make sure that we copy only relevant length */
   len_to_cpy = MIN(sizeof(sal_fd_set), sizeof(std_fread));

    if (f_read != NULL)
    {
        stdfread = &std_fread;
        memcpy(stdfread, f_read, len_to_cpy);
    }

    if (f_write != NULL)
    {
        stdfwrite = &std_fwrite;
        memcpy(stdfwrite, f_write, len_to_cpy);
    }

    if (fexception != NULL)
    {
        stdfexception = &std_fexception;
        memcpy(stdfexception, fexception, len_to_cpy);
    }

    result = select(fd, stdfread, stdfwrite, stdfexception, (STD_PTIMEVAL)timeout);

    if (stdfread != NULL)
        memcpy(f_read, stdfread, len_to_cpy);
    if (stdfwrite != NULL)
        memcpy(f_write, stdfwrite, len_to_cpy);
    if (stdfexception != NULL)
        memcpy(fexception, stdfexception, len_to_cpy);

    return result;
}

/******************************************************************************
 *  Function Name : sal_lnx_sendto
 *
 *  Description   : Coverts SAL params to BSD params and then calls BSD sendto().
 *
 *
 *  Input Params  : int socket, const void* buffer, int buflen, int flags,
 *                     SAL_PCSOCKADDR to, int tolen
 *  Output Params : int
 *  Returns       : 0 if successful, -1 if error.
 ******************************************************************************/
int sal_lnx_sendto(int socket_info, SAL_PFCCHAR buffer, int buflen, int flags,
                      SAL_PCSOCKADDR to, int tolen)
#ifdef ENABLE_IPV6_SUPPORT
{
    struct sockaddr_storage std_sockaddr;
    STD_PSOCKADDR   std_to = (STD_PSOCKADDR)&std_sockaddr;
    int std_flags = 0;
    int bytes_sent = -1;
    if (flags != 0)
        std_flags = SalFlagsToStdFlags(flags);

    if ((to != NULL) && (tolen != 0) && (buffer != NULL) && (buflen != 0))
    {
        memcpy(std_to, to, tolen);

        /* sal_sockaddr has sa_len as 1st field and sa_family as 2nd field. */
        /* But in std_sockaddr, there is no member as sa_len, instead sa_family is 2bytes. */
        /* Hence we need to copy only 2nd field of sal_sockaddr as sa_family of std_sockaddr */
        std_to->sa_family = SalAddrFamilyToStdAddrFamily(to->sa_family);
        bytes_sent = sendto(socket_info, buffer, buflen, std_flags, (STD_PCSOCKADDR)std_to, tolen);
    }
    return bytes_sent;
}

#else

{
    struct sockaddr std_sockaddr;
    STD_PSOCKADDR   std_to = NULL;
    int std_flags = 0;

    if (flags != 0)
        std_flags = SalFlagsToStdFlags(flags);

    if (to != NULL)
    {
        std_to = &std_sockaddr;

        memcpy(std_to, to, tolen);

        /* sal_sockaddr has sa_len as 1st byte and sa_family as 2nd byte. */
        /* But in std_sockaddr, there is no member as sa_len, instead sa_family is 2bytes. */
        /* Hence we need to copy only 2nd byte of sal_sockaddr as sa_family of std_sockaddr */
        std_to->sa_family = to->sa_family;
    }

    return sendto(socket_info, buffer, buflen, std_flags, (STD_PCSOCKADDR)std_to, tolen);
}

#endif


/******************************************************************************
 *  Function Name : sal_lnx_recvfrom
 *
 *  Description   : Coverts SAL params to BSD params and then calls BSD recvfrom().
 *
 *
 *  Input Params  : int socket, void* buffer, int buflen, int flags,
 *                       SAL_PSOCKADDR from, SAL_PFINT fromlen
 *  Output Params : int
 *  Returns       : 0 if successful, -1 if error.
 ******************************************************************************/
int sal_lnx_recvfrom(int socket_info, SAL_PFCHAR buffer, int buflen, int flags,
                        SAL_PSOCKADDR from, SAL_PFINT fromlen)
#ifdef ENABLE_IPV6_SUPPORT
{
    int result = -1;
    int std_flags = 0;
    struct sockaddr_storage std_sockaddr;
    STD_PSOCKADDR   std_addr =(STD_PSOCKADDR)&std_sockaddr;

    if (flags != 0)
        std_flags = SalFlagsToStdFlags(flags);

    if  ((from != NULL) && (buffer != NULL) && (buflen != 0) && (fromlen != 0))
    {
        result =  recvfrom(socket_info, buffer, buflen, std_flags, (STD_PSOCKADDR)std_addr, fromlen);
        memcpy(from,std_addr,*fromlen);
        from->sa_len = *fromlen;
        /* sal_sockaddr has sa_len as 1st field and sa_family as 2nd field. */
        /* But in std_sockaddr, there is no member as sa_len, instead sa_family is 2bytes. */
        /* Hence we need to copy sa_family of std_sockaddr to 2nd field of sal_sockaddr   */
        from->sa_family=StdAddrFamilyToSalAddrFamily(std_addr->sa_family);
    }
    return result;

}

#else

{
    int result = -1;
    int std_flags = 0;

    if (flags != 0)
        std_flags = SalFlagsToStdFlags(flags);

    if (from != NULL)
    {
        from->sa_len = 0;
    }

    /* CQ 1264861 - CLONE of 1145528: Remove compilation warnings from core component */
    result =  recvfrom(socket_info, buffer, buflen, std_flags, (STD_PSOCKADDR)from, fromlen);

    if (from != NULL)
    {
        from->sa_len = sizeof(struct sal_sockaddr);
    }

    return result;

}

#endif

/******************************************************************************
 *  Function Name : sal_lnx_setsockopt
 *
 *  Description   : Calls BSD setsockopt().
 *
 *
 *  Input Params  : int socket, int level, int option_name,
 *                     const void* option_value, int optionlen
 *  Output Params : int
 *  Returns       : 0 if successful, -1 if error.
 ******************************************************************************/
int sal_lnx_setsockopt(int socket_info, int level, int option_name,
                      SAL_PFCCHAR option_value, int optionlen)
{
    int result = -1;
    int  std_option_name = 0;
    int std_level;

    std_level = SalLevelToStdLevel(level);

    if (std_level != -1)
    {
        if (std_level == SOL_SOCKET)
            std_option_name = SalSockOptToStdSockOpt(option_name);
        else if (std_level == IPPROTO_TCP)
            std_option_name = SalTCPOptToStdTCPOpt(option_name);
        else if (std_level == IPPROTO_IP)
            std_option_name = SalIPOptToStdIPOpt(option_name);
        #ifdef ENABLE_IPV6_SUPPORT
        else if (std_level == IPPROTO_IPV6)
            std_option_name = SalIPV6OptToStdIPV6Opt(option_name);
        #endif
        if (std_option_name != -1)
            result = setsockopt(socket_info, std_level, std_option_name, option_value, optionlen);
    }
    return result;
}

/******************************************************************************
 *  Function Name : sal_lnx_getsockopt
 *
 *  Description   : Calls BSD getsockopt().
 *
 *
 *  Input Params  : int socket, int level, int option_name,
 *                     void *option_value, SAL_PFINT optionlen
 *  Output Params : int
 *  Returns       : 0 if successful, -1 if error.
 ******************************************************************************/
int sal_lnx_getsockopt(int socket_info,
                       int level,
                       int option_name,
                       SAL_PFCHAR option_value,
                       SAL_PFINT optionlen)
{
    int result = -1;
    int  std_option_name = 0;
    int std_level;
    int error_code;
    int *error_code_ptr = NULL;
    void *temp_ptr = NULL;

    std_level = SalLevelToStdLevel(level);

    if (std_level != -1)
    {
        if (std_level == SOL_SOCKET)
            std_option_name = SalSockOptToStdSockOpt(option_name);
        else if (std_level == IPPROTO_TCP)
            std_option_name = SalTCPOptToStdTCPOpt(option_name);
        else if (std_level == IPPROTO_IP)
            std_option_name = SalIPOptToStdIPOpt(option_name);
        #ifdef ENABLE_IPV6_SUPPORT
        else if (std_level == IPPROTO_IPV6)
            std_option_name = SalIPV6OptToStdIPV6Opt(option_name);
        #endif
        if (std_option_name != -1)
        {
            result = getsockopt(socket_info, std_level, std_option_name, option_value, optionlen);

            /*  CQ866199: [IN]when network connectivity is removed in hub side 
             *            EPG displays unspecified error (220)  */
            /* Convert POSIX error code to SAL error code */
            if(SAL_SO_ERROR == option_name)
            {   
                temp_ptr = (void *)option_value; /*Just to avoid PC Lints warnings */
                error_code_ptr = (int*)temp_ptr;

                error_code = *error_code_ptr;
                if ((error_code >= 0) && (error_code < SAL_LX_MAX_SUPPORTED_ERRORS))
                {
                    *((UBYTE *)option_value) = std_err_to_sal_err[error_code];
                }
            }
        }
    }

    return result;
}


/******************************************************************************
 *  Function Name : sal_lnx_bind
 *
 *  Description   : Coverts SAL params to BSD params and then calls BSD bind().
 *
 *
 *  Input Params  : int socketDescriptor,SAL_PCSOCKADDR localAddressPtr, int localAddressLength
 *  Output Params : int
 *  Returns       : 0 if successful, -1 if error.
 ******************************************************************************/
int sal_lnx_bind(int socketDescriptor, SAL_PCSOCKADDR localAddressPtr, int localAddressLength)
#ifdef ENABLE_IPV6_SUPPORT
{
    struct sockaddr_storage std_sockaddr;
    STD_PSOCKADDR   std_localAddressPtr = (STD_PSOCKADDR)&std_sockaddr;

    if (localAddressPtr != NULL)
    {
        memcpy(std_localAddressPtr, localAddressPtr, localAddressLength);
        /* sal_sockaddr has sa_len as 1st field and sa_family as 2nd field. */
        /* But in std_sockaddr, there is no member as sa_len, instead sa_family is 2bytes. */
        /* Hence we need to copy only 2nd field of sal_sockaddr as sa_family of std_sockaddr */
        std_localAddressPtr->sa_family = SalAddrFamilyToStdAddrFamily(localAddressPtr->sa_family);
    }

    return bind(socketDescriptor, (STD_PCSOCKADDR)std_localAddressPtr, localAddressLength);
}

#else

{
    struct sockaddr std_sockaddr;
    STD_PSOCKADDR   std_localAddressPtr = NULL;

    if (localAddressPtr != NULL)
    {
         std_localAddressPtr = &std_sockaddr;
         memcpy(std_localAddressPtr, localAddressPtr, localAddressLength);
         /* sal_sockaddr has sa_len as 1st byte and sa_family as 2nd byte. */
      /* But in std_sockaddr, there is no member as sa_len, instead sa_family is 2bytes. */
      /* Hence we need to copy only 2nd byte of sal_sockaddr as sa_family of std_sockaddr */
         std_localAddressPtr->sa_family = localAddressPtr->sa_family;
    }

    return bind(socketDescriptor, (STD_PCSOCKADDR)std_localAddressPtr, localAddressLength);
}

#endif

/******************************************************************************
 *  Function Name : sal_lnx_inet_addr
 *
 *  Description   : Calls BSD inet_addr().
 *
 *
 *  Input Params  : char *ip_address_dotted_string_ptr
 *  Output Params : unsigned long
 *  Returns       : addr.
 ******************************************************************************/
unsigned long sal_lnx_inet_addr(char *ip_address_dotted_string_ptr)
{
    return inet_addr(ip_address_dotted_string_ptr);
}

/******************************************************************************
 *  Function Name : sal_lnx_gethostbyname
 *
 *  Description   : Calls BSD gethostbyname().
 *                  Coverts the result back to SAL specific.
 *
 *
 *  Input Params  : const SAL_PFCHAR name
 *  Output Params : SAL_PFHOSTENT
 *  Returns       : SAL_PFHOSTENT.
 ******************************************************************************/
SAL_PFHOSTENT sal_lnx_gethostbyname(const SAL_PFCHAR name)
{
    STD_PFHOSTENT std_pfhostent;
    static SAL_HOSTENT sal_he;
    SAL_PFHOSTENT sal_pfhostent = &sal_he;

    std_pfhostent = gethostbyname(name);

    #ifdef ENABLE_IPV6_SUPPORT
    if ( (std_pfhostent!=NULL) && (std_pfhostent->h_length == sizeof(SAL_DWORD)) )
    #else
    if(std_pfhostent!=NULL)
    #endif
    {
        /*Additional check of the address length to avoid passing V6 address to the client*/ 
        sal_pfhostent->h_name = std_pfhostent->h_name;
        sal_pfhostent->h_aliases[0] = *(std_pfhostent->h_aliases);
        sal_pfhostent->h_addrtype = (SAL_WORD)std_pfhostent->h_addrtype;
        sal_pfhostent->h_length = (SAL_WORD)std_pfhostent->h_length;
        sal_pfhostent->h_addr_list[0] = *(std_pfhostent->h_addr_list);

#if _WINDOWS
        sal_pfhostent->ip_addr.s_un.sal_s_addr = ((struct in_addr *) *(std_pfhostent->h_addr_list))->s_addr;
#else
        sal_pfhostent->ip_addr.s_un.s_addr = ((struct in_addr *) *(std_pfhostent->h_addr_list))->s_addr;
#endif /* _UCOS */
    }
    else
    {
        sal_pfhostent = NULL;
    }

    return sal_pfhostent;
}


/******************************************************************************
 *  Function Name : sal_lnx_closesocket
 *
 *  Description   : Calls BSD close().
 *
 *
 *
 *  Input Params  : int socket
 *  Output Params : int
 *  Returns       : 0 if successful, -1 if error.
 ******************************************************************************/
int sal_lnx_closesocket(int socket_info)
{
    int ret_val = -1;

    NWUpdateSocketStatus(socket_info, NW_SOCK_CB_CLOSE_SUCCESS);
    ret_val = close(socket_info);

    return ret_val;
}


/******************************************************************************
 *  Function Name : sal_lnx_ioctlsocket
 *
 *  Description   : Coverts SAL params to BSD params and calls BSD ioctl().
 *
 *
 *
 *  Input Params  : int socket, long command, unsigned long *argp
 *  Output Params : int
 *  Returns       : 0 if successful, -1 if error.
 ******************************************************************************/
int sal_lnx_ioctlsocket(int socket_info, long command, unsigned long *argp)
{
    int result = -1;
    long std_command = command;
    int sock_recv_buf_size;
    socklen_t arg_size = sizeof(int);

    switch (command)
    {
        case SAL_FIONBIO:
            std_command = FIONBIO;
            break;
        case SAL_FIONREAD:
            std_command = FIONREAD;
            break;
        default:
            break;

    }

    /* SAL_FIONWRITE is not supported by standard BSD, so it is implemented here. */
    /* It says, how many bytes are available(empty) in socket buffer. */
    if (command == SAL_FIONWRITE)
    {
        /*CQ 987464 - [IL]Box crash during PDL browsing*/
        /* sal_lnx_getwaitingbytes is using a local buffer of size 128KB which can
           cause stack overflow and there is no need to peek the recv buffer as
           linux have separate buffer for reading and writing so no need to call
           sal_lnx_getwaitingbytes
        */
        /* Actual size of sock buffer */
        result = sal_lnx_getsockopt(socket_info, SAL_SOL_SOCKET, SAL_SO_RCVBUF, (SAL_PFCHAR)&sock_recv_buf_size, &arg_size);

        *argp = sock_recv_buf_size;
    }
    else
    {
        result = ioctl(socket_info, std_command, argp);
    }

    return result;
}

/******************************************************************************
 *  Function Name : sal_lnx_getlasterror
 *
 *  Description   : Coverts BSD error to TRCK error.
 *
 *
 *
 *  Input Params  : void
 *  Output Params : int
 *  Returns       : error value.
 ******************************************************************************/
int sal_lnx_getlasterror(void)
{
    int sal_error = E_PERM;

    if ((errno >= 0) && (errno < SAL_LX_MAX_SUPPORTED_ERRORS))
    {
        sal_error = std_err_to_sal_err[errno];
    }

    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "sal_lnx_getlasterror","sal_getlasterror = %d ", errno));
    return sal_error;
}


/******************************************************************************
 *  Function Name : sal_clearlasterror
 *
 *  Description   : Stub fn.Useless function.But I cant throw it away!!!
 *
 *
 *
 *  Input Params  : void
 *  Output Params : void
 *  Returns       : void.
 ******************************************************************************/
void sal_lnx_clearlasterror(void)
{

}

/******************************************************************************
 *  Function Name : sal_lnx_getsocketerror
 *
 *  Description   : Coverts BSD error to TRCK error.But it doesnt give any
 *                  error based on socket. It simply gives the last error,
 *                  irrespective of on which socket it occured.
 *
 *
 *
 *  Input Params  : int socket
 *  Output Params : int
 *  Returns       : error value.
 ******************************************************************************/
int sal_lnx_getsocketerror(int socket_info)
{
    int sal_error = 0;
    socket_info = socket_info;
    if ((errno >= 0) && (errno < SAL_LX_MAX_SUPPORTED_ERRORS))
    {
        sal_error = std_err_to_sal_err[errno];
    }

    return sal_error;
}



/******************************************************************************
 *  Function Name : sal_lnx_getpeername
 *
 *  Description   : Coverts SAL params to BSD params and calls BSD getpeername.
 *                       Result is converted back to SAL specific
 *               peer_addr parameter is converted to sockaddr structure
 *               for both V4 and V6 
 *
 *
 *  Input Params  : int socket, SAL_PSOCKADDR peer_addr
 *  Output Params : 
 *  Returns       : 0 if successful,-1 if error.
 *  NEEDS TO BE CHANGED
 ******************************************************************************/
int sal_lnx_getpeername(int socket_info, SAL_PSOCKADDR peer_addr)
#ifdef ENABLE_IPV6_SUPPORT
{
    int result = -1;
    struct sockaddr_storage std_sockaddrstorage;
    STD_PSOCKADDR std_sockaddr = (STD_PSOCKADDR)&std_sockaddrstorage;

    socklen_t addr_size = sizeof(struct sockaddr_storage);

    if (peer_addr != NULL)
    {
        result = getpeername(socket_info, std_sockaddr, &addr_size);
        if((result == 0) && (peer_addr != NULL))
        {
            memcpy(peer_addr,std_sockaddr,addr_size);
            peer_addr->sa_len = addr_size;
            peer_addr->sa_family = StdAddrFamilyToSalAddrFamily(std_sockaddr->sa_family);
        }
    }
    
    return result;
}
#else
{
    int result = 0;
    socklen_t addr_size = sizeof(struct sal_sockaddr);

    if (peer_addr != NULL)
    {
        ((SAL_PSOCKADDR_IN)peer_addr)->sin_len = 0;
    }
    result = getpeername(socket_info, (STD_PSOCKADDR)peer_addr, &addr_size);

    if((result == 0) && (peer_addr != NULL))
    {
        ((SAL_PSOCKADDR_IN)peer_addr)->sin_len = sizeof(struct sal_sockaddr);
     ((SAL_PSOCKADDR_IN)peer_addr)->sin_family = AF_INET;
    /*[IPV6]sin_family field was not updated*/
    }

    return result;
}
#endif

/******************************************************************************
 *  Function Name : sal_lnx_fdset
 *
 *  Description   : Coverts SAL params to BSD params and calls BSD FD_SET.
 *                  Result is converted back to SAL specific
 *
 *
 *
 *
 *  Input Params  : int socket, SAL_PFDSET fd
 *  Output Params : void
 *  Returns       : void.
 ******************************************************************************/
void sal_lnx_fdset(int socket_info, SAL_PFDSET fd)
{
    fd_set std_fd_set;
    int  len_to_cpy = 0;

   if (fd != NULL)
   {
       /* sizeof(sal_lnx_fd_set) is 68 and sizeof(std_fread) is 128. So we need to make sure that we copy only relevant length */
        len_to_cpy = MIN(sizeof(sal_fd_set), sizeof(std_fd_set));

        memcpy(&std_fd_set, fd, len_to_cpy);
        FD_SET(socket_info, &std_fd_set);

        memcpy(fd, &std_fd_set, len_to_cpy);
   }

}

/******************************************************************************
 *  Function Name : sal_lnx_fdclr
 *
 *  Description   : Coverts SAL params to BSD params and calls BSD FD_CLR.
 *                  Result is converted back to SAL specific
 *
 *
 *
 *
 *  Input Params  : int socket, SAL_PFDSET fd
 *  Output Params : void
 *  Returns       : void.
 ******************************************************************************/
void sal_lnx_fdclr(int socket_info, SAL_PFDSET fd)
{
    fd_set std_fd_set;
    int  len_to_cpy = 0;

   if (fd != NULL)
   {
       /* sizeof(sal_fd_set) is 68 and sizeof(std_fread) is 128. So we need to make sure that we copy only relevant length */
       len_to_cpy = MIN(sizeof(sal_fd_set), sizeof(std_fd_set));


        memcpy(&std_fd_set, fd, len_to_cpy);
        FD_CLR(socket_info, &std_fd_set);
        memcpy(fd, &std_fd_set, len_to_cpy);
   }
}


/******************************************************************************
 *  Function Name : sal_lnx_fdisset
 *
 *  Description   : Coverts SAL params to BSD params and calls BSD FD_ISSET.
 *                  Result is converted back to SAL specific
 *
 *
 *
 *
 *  Input Params  : int socket, SAL_PFDSET fd
 *  Output Params : int
 *  Returns       : int.
 ******************************************************************************/
int  sal_lnx_fdisset(int socket_info, SAL_PFDSET fd)
{
    fd_set std_fd_set;
    int  len_to_cpy = 0;

    if (fd != NULL)
    {
       /* sizeof(sal_fd_set) is 68 and sizeof(std_fread) is 128. So we need to make sure that we copy only relevant length */
       len_to_cpy = MIN(sizeof(sal_fd_set), sizeof(std_fd_set));


        memcpy(&std_fd_set, fd, len_to_cpy);
        return FD_ISSET(socket_info, &std_fd_set);
    }
    else
    {
       return -1;
    }
}

/******************************************************************************
 *  Function Name : sal_lnx_fdzero
 *
 *  Description   : Coverts SAL params to BSD params and calls BSD FD_ZERO.
 *                  Result is converted back to SAL specific
 *
 *
 *
 *
 *  Input Params  : SAL_PFDSET fd
 *  Output Params : void
 *  Returns       : void.
 ******************************************************************************/
void sal_lnx_fdzero(SAL_PFDSET fd)
{
    fd_set std_fd_set;
    int  len_to_cpy = 0;

   if (fd != NULL)
   {
       /* sizeof(sal_fd_set) is 68 and sizeof(std_fread) is 128. So we need to make sure that we copy only relevant length */
       len_to_cpy = MIN(sizeof(sal_fd_set), sizeof(std_fd_set));


        memcpy(&std_fd_set, fd, len_to_cpy);
        FD_ZERO(&std_fd_set);
        memcpy(fd, &std_fd_set, len_to_cpy);
   }
}


/******************************************************************************
 *  Function Name : sal_lnx_htons
 *
 *  Description   : Calls BSD htons.
 *
 *
 *
 *
 *
 *  Input Params  : SAL_WORD w
 *  Output Params : SAL_WORD
 *  Returns       : SAL_WORD.
 ******************************************************************************/
SAL_WORD sal_lnx_htons(SAL_WORD w)
{
    return htons(w);
}

/******************************************************************************
 *  Function Name : sal_lnx_htons
 *
 *  Description   : Calls BSD ntohs.
 *
 *
 *
 *
 *
 *  Input Params  : SAL_WORD w
 *  Output Params : SAL_WORD
 *  Returns       : SAL_WORD.
 ******************************************************************************/
SAL_WORD sal_lnx_ntohs(SAL_WORD w)
{
    return ntohs(w);
}

/******************************************************************************
 *  Function Name : sal_lnx_htonl
 *
 *  Description   : Calls BSD htonl.
 *
 *
 *
 *
 *
 *  Input Params  : SAL_DWORD dw
 *  Output Params : SAL_DWORD
 *  Returns       : SAL_DWORD.
 ******************************************************************************/
SAL_DWORD sal_lnx_htonl(SAL_DWORD dw)
{
    return htonl(dw);
}


/******************************************************************************
 *  Function Name : sal_lnx_ntohl
 *
 *  Description   : Calls BSD ntohl.
 *
 *
 *
 *
 *
 *  Input Params  : SAL_DWORD dw
 *  Output Params : SAL_DWORD
 *  Returns       : SAL_DWORD.
 ******************************************************************************/
SAL_DWORD sal_lnx_ntohl(SAL_DWORD dw)
{
    return ntohl(dw);
}

unsigned int sal_lnx_inet_aton(char *address)
{
    struct in_addr addr;

    if(inet_aton(address, &addr))
    {
        return addr.s_addr;
    }
    else
    {
        return 0;
    }
}

char *sal_lnx_inet_ntoa(struct sal_in_addr in)
{
    struct in_addr addr;

    addr.s_addr = in.s_addr;

    return inet_ntoa(addr);
}

/******************************************************************************
 *  Function Name : sal_lnx_getsockname
 *
 *  Description   : Gets the address structure for a socket descriptor
 *
 *
 *  Input Params  : int socket_info,struct sal_sockaddr *my_address_ptr,int *address_len_ptr
 *  Output Params : int
 *  Returns       : 0 if successful, -1 if error.
 ******************************************************************************/

int sal_lnx_getsockname(int socket_info,
                        struct sal_sockaddr *my_address_ptr,
                        int *address_len_ptr)
#ifdef ENABLE_IPV6_SUPPORT
{
    int ret_value = -1;
    struct sockaddr_storage std_sockaddr;
    STD_PSOCKADDR   std_addr = (STD_PSOCKADDR)&std_sockaddr;
    int templength = *address_len_ptr;

    ret_value = getsockname(socket_info, (struct sockaddr*)std_addr, address_len_ptr);
    if ((-1 != ret_value) && (*address_len_ptr <= templength))
    {
        memcpy( my_address_ptr,std_addr,*address_len_ptr);
        my_address_ptr->sa_len = *address_len_ptr;
        /* sal_sockaddr has sa_len as 1st byte and sa_family as 2nd field. */
        /* But in std_sockaddr, there is no member as sa_len, instead sa_family is 2bytes. */
        /* Hence we need to copy sa_family of std_sockaddr to 2nd field of sal_sockaddr   */
        my_address_ptr->sa_family = StdAddrFamilyToSalAddrFamily(std_addr->sa_family);
    }

    return ret_value;
}
#else
{
    return getsockname(socket_info, (struct sockaddr*)my_address_ptr, address_len_ptr);
}
#endif

int sal_lnx_register_socket_cb(int sock_fd,
                               SAL_USER_SOCKET_CB_FN_PTR sock_cb_fn_ptr,
                               int flags)
{
    return (int)(NWSocketCallbackRegister(sock_fd,
                                     (NW_SOCKET_CALLBACK_FN_PTR)sock_cb_fn_ptr,
                                     flags));
}

/*
 * Used to unregister a callback function which was registered using
 * tfRegisterSocketCB function.
 */
int sal_lnx_unregister_socket_cb(int sock_fd,
                                 int flags)
{
    return (int)NWSocketCallbackUnRegister(sock_fd);
}

/*
 * This function is used for registering the callback for performing reading
 * on the particular socket for only once. after that it will be unregistered.
 */
int sal_lnx_one_time_sock_cb(int sock_fd,
                             SAL_USER_SOCKET_CB_FN_PTR sock_cb_fn_ptr)
{
    return (int)NWSocketCallbackRegister(sock_fd,  (NW_SOCKET_CALLBACK_FN_PTR)sock_cb_fn_ptr, NW_SOCK_CB_RECV);
}

/* ULive01115466
 * Used to register a function to call upon completion of any socket
 * event as set in flags. sock_cb_param_fn_ptr is a user defined pointer,
 * and is passed with an extra parameter by the call back function.
 */
int sal_lnx_register_socket_cb_param(int sock_fd,
                               SAL_USER_SOCKET_CB_PARAM_FN_PTR sock_cb_param_fn_ptr,
                               void *user_param_ptr,
                               int flags)
{
    return ((int)NWSocketCallbackRegisterEx(sock_fd,
                                     (NW_SOCKET_CALLBACK_PARAM_FN_PTR) sock_cb_param_fn_ptr,
                                     user_param_ptr,
                                     flags));
}

/* Register Linux as the socket interface with SAL */
int sal_lnx_register_socket_if(void)
{
    /* CQ1000461 */
    g_ip_stack_type = LinuxIPStack;
    SalLnxInit();
    return sal_register_socket_if(&sal_lnx_socket_class);
}

int sal_lnx_sethostbyname(SAL_PFCHAR domain_name,unsigned long ip_address)
{

    int ret_status = -1;
    const int total_table_entries = 1;
    NW_HOSTS_FILE_ENTRIES host_entries;
    struct in_addr addr;

    addr.s_addr = ip_address;

    memset(&host_entries,0,sizeof(NW_HOSTS_FILE_ENTRIES));

    strncpy(host_entries.ip_address,inet_ntoa(addr),NW_HOSTS_MAX_IP_ADDRESS_LENGTH-1);
    strncpy(host_entries.domain_name,domain_name,NW_HOSTS_MAX_DOMAIN_NAME_LENGTH-1);

    host_entries.ip_address[NW_HOSTS_MAX_IP_ADDRESS_LENGTH-1] = '\0';
    host_entries.domain_name[NW_HOSTS_MAX_DOMAIN_NAME_LENGTH-1] = '\0';

    ret_status = (int)NWSetHostsEntry(&host_entries, total_table_entries);

    return ret_status;

}


#ifdef ENABLE_IPV6_SUPPORT

/******************************************************************************
 *  Function Name : SalIPV6OptToStdIPV6Opt
 *
 *  Description   : Converts SAL specifc IP options to corresponding standard  BSD
 *                       IP options.
 *
 *  Input Params  : int option_name
 *  Output Params :
 *  Returns       : valid std_option_name if successful, -1 in case of error.
 ******************************************************************************/
static int SalIPV6OptToStdIPV6Opt(int option_name)
{
    int std_option_name = -1;
    switch(option_name)
    {
        case SAL_IPV6_V6ONLY:
        {
            std_option_name = IPV6_V6ONLY;
        }
        break;
    }
    return std_option_name;
}



/******************************************************************************
 *  Function Name : StdAddrFamilyToSalAddrFamily
 *
 *  Description   : Converts standard BSD address family SAL specifc address family
 *                  to corresponding SAL specifc address family
 *
 *  Input Params  : int std_family
 *  Output Params :
 *  Returns       : valid std_family if successful, -1 in case of error.
 ******************************************************************************/
static int StdAddrFamilyToSalAddrFamily(int std_family)
{
    int sal_family = -1;/*Initialise to error value */
    switch (std_family)
    {
        case AF_INET:
        {
            sal_family = SAL_AF_INET;
        }
        break;
        case AF_INET6:
        {
            sal_family = SAL_AF_INET6;
        }
        break;
        case AF_UNSPEC: /* IPV6 changes start*/
        {
            sal_family  = SAL_AF_UNSPEC;/* IPV6 changes end*/
        }
        break;
        default:
        break;
    }
    return sal_family;
}

/******************************************************************************
 *  Function Name : StdSocTypeToSalSockType
 *
 *  Description   : Converts standard  BSD socket type to corresponding SAL
 *                  specifc socket type
 *
 *  Input Params  : int std_type
 *  Output Params :
 *  Returns       : valid sal_type if successful, -1 in case of error.
 ******************************************************************************/
static int StdSocTypeToSalSockType(int std_type)
{
    int sal_type = -1;/*Initialise to error value */

    switch (std_type)
    {
        case SOCK_STREAM:
        {
            sal_type = (int)SAL_SOCK_STREAM;
        }
        break;
        case SOCK_DGRAM:
        {
            sal_type = (int)SAL_SOCK_DGRAM;
        }
        break;
        case SOCK_RAW:
        {
            sal_type = (int)SAL_SOCK_RAW;
        }
        break;
        case SOCK_RDM:
        {
            sal_type = (int)SAL_SOCK_RDM;
        }
        break;
        case SOCK_SEQPACKET:
        {
            sal_type = (int)SAL_SOCK_SEQPACKET;
        }
        break;
        default:
        {
            /* Not supported in STD BSD */
        }
        break;
    }
return sal_type;
}

/******************************************************************************
 *  Function Name : StdProtocolToSalProtocol
 *
 *  Description   : Converts standard  BSD protocol to corresponding  SAL specifc
 *                  protocol
 *
 *  Input Params  : int std_protocol
 *  Output Params :
 *  Returns       : valid sal_protocol if successful, -1 in case of error.
 ******************************************************************************/
 static int StdProtocolToSalProtocol(int std_protocol)
{
    int sal_protocol = -1; /*Initialise to error value */

    switch (std_protocol)
    {
        case IPPROTO_IP:
        {
            sal_protocol = SAL_IP_PROTOIP;
        }
        break;
        case IPPROTO_ICMP:
        {
            sal_protocol = SAL_IP_PROTOICMP;
        }
        break;
        case IPPROTO_IGMP:
        {
            sal_protocol = SAL_IP_PROTOIGMP;
        }
        break;
        case IPPROTO_TCP:
        {
            sal_protocol = SAL_IP_PROTOTCP;
        }
        break;
        case IPPROTO_UDP:
        {
            sal_protocol = SAL_IP_PROTOUDP;
        }
        break;
        default:
        {
            /* Note: SAL_IP_PROTORDP, SAL_IP_PROTOOSPF, SAL_IP_PROTOTPACKET are not supported in BSD. */
            /* Not supported in STD BSD */
        }
        break;
    }
    return sal_protocol;
}


/******************************************************************************
 *  Function Name : sal_lnx_getaddrinfo
 *
 *  Description   : Resolves Host name to IPV4 and/or IPV6 address
 *
 *
 *  Input Params  : SAL_PFCCHAR hostname,SAL_PFCCHAR service,SAL_PADDRINFO hints,SAL_PADDRINFO *res
 *  Output Params : int
 *  Returns       : 0 if successful, -1 if error.
 ******************************************************************************/

int sal_lnx_getaddrinfo (SAL_PFCCHAR hostname,SAL_PFCCHAR service,SAL_PADDRINFO hints,SAL_PADDRINFO *res)
{
    int retvalue = -1;
    struct addrinfo *temp = NULL;
    struct sal_sockaddr* sal_internal_sockaddr = NULL;
    struct sockaddr* bsd_sockaddr = NULL;
    
    hints->ai_family = SalAddrFamilyToStdAddrFamily(hints->ai_family);
    hints->ai_socktype = SalSocTypeToStdSockType(hints->ai_socktype);
    hints->ai_protocol = SalProtocolToStdProtocol(hints->ai_protocol);
    
    if ((-1 != (hints->ai_family)) && (-1 != hints->ai_socktype) && (-1 != hints->ai_protocol))
    {
        retvalue = getaddrinfo(hostname,service,(struct addrinfo *)hints,(struct addrinfo**)res);
        if (0 == retvalue )
        {
            for (temp =(struct addrinfo *)*res;temp != NULL;temp = temp->ai_next)
            {
                temp->ai_family = StdAddrFamilyToSalAddrFamily(temp->ai_family);
                temp->ai_socktype = StdSocTypeToSalSockType(temp->ai_socktype);
                temp->ai_protocol = StdProtocolToSalProtocol(temp->ai_protocol);
                sal_internal_sockaddr = (struct sal_sockaddr *)(temp->ai_addr);
                bsd_sockaddr = (struct sockaddr *)(temp->ai_addr);
                /* 
                 * sal_sockaddr has sa_len as 1st byte and sa_family as 2nd byte
                 * But in std_sockaddr, there is no member as sa_len, instead sa_family is 2bytes 
                 * Hence we need to copy 2nd field of sal_sockaddr to sa_family of std_sockaddr 
                 */    
                sal_internal_sockaddr->sa_family = StdAddrFamilyToSalAddrFamily(bsd_sockaddr->sa_family);
                sal_internal_sockaddr->sa_len = temp->ai_addrlen;
            }
        }
        else
            SAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "sal_lnx_getaddrinfo","sal_lnx_getaddrinfo = %s",gai_strerror(retvalue)));  
    }
    return retvalue;
}
/******************************************************************************
 *  Function Name : sal_lnx_freeaddrinfo
 *
 *  Description   : Frees the structure allocated by the kernel during getaddrinfo
 *
 *
 *  Input Params  : SAL_PADDRINFO src
 *  Output Params : 
 *  Returns       : void
 ******************************************************************************/

void sal_lnx_freeaddrinfo (SAL_PADDRINFO src)
{
    freeaddrinfo((struct addrinfo*)src);
    src=NULL;
}

/******************************************************************************
 *  Function Name : sal_lnx_inet_ntop
 *
 *  Description   : Converts the network address structure into a character string
 *
 *
 *  Input Params  : int family,SAL_PFCVOID src,SAL_PFCHAR dst,size_t cnt
 *  Output Params : 
 *  Returns       : non NULL pointer if successful and NULL pointer if error
 ******************************************************************************/

SAL_PFCCHAR sal_lnx_inet_ntop(int family,SAL_PFCVOID src,SAL_PFCHAR dst,size_t cnt)
{
    int std_family;
    SAL_PFCCHAR return_char = NULL;
    std_family = SalAddrFamilyToStdAddrFamily(family);
    if (-1 != std_family)
        return_char = (SAL_PFCCHAR)inet_ntop(std_family,(const char*)src,dst,cnt);

    return return_char;
}
/******************************************************************************
 *  Function Name : sal_lnx_inet_pton
 *
 *  Description   : Converts the character string into a network address structure 
 *
 *
 *  Input Params  : int family,SAL_PFCVOID src,SAL_PFVOID dst
 *  Output Params : 
 *  Returns       : Negative value if family is not a valid type,0 if src does not contain address 
 *                  corresponding to family,positive value if conversion was successful
 ******************************************************************************/

int sal_lnx_inet_pton(int family,SAL_PFCCHAR src,SAL_PFVOID dst)
{
    int std_family;
    int return_value = -1;
    std_family = SalAddrFamilyToStdAddrFamily(family);
    if (-1 != std_family)
        return_value = inet_pton(std_family,(const char *)src,dst);

    return return_value;
}

/*IPV6 changes end */
#endif 

#else
/* nothing is needed */
#endif /*CDI*/
