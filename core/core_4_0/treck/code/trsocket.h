/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001.
 * No portions or the complete contents of this file may be copied or
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description:     Sockets & Extentions API
 * This file is intended for the user to include in their applications.
 * This file SHOULD NOT be modified.
 * Filename:        trsocket.h
 * Author:          Odile & Paul
 * Date Created:    9/22/97
 *
 * Modification History
 * Date: $Date:   Jun 15 2004 10:44:12  $
 * Author:
 * Version:  $Revision:   1.15  $
 * Description:
 *
*  Project Name        : Core 3.5
*  Task/Module Name    : Treck IP stack
*  File Name           : trsocket.h
*  Author              : Ian Walker
*  Originated          : 25th September 2001
*
*  Description         :     Sockets & Extentions API

*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.15  $$Author:   POWERC  $$Date:   Jun 15 2004 10:44:12  $
*
******************************************************************************
 */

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
 */

#ifndef _TRSOCKET_H_

#define _TRSOCKET_H_

#ifdef __cplusplus
extern "C" {
#endif

/*#include <stdio.h>
#include <string.h>*/
#include <ctype.h>
#include "trsystem.h"
#include "coresal.h"

#ifdef CDI
#include "trsal.h"
#else
#include "socket.h"
#endif

#ifdef TM_BSD_TYPES_CLASH
#include <sys/types.h>
#endif /* TM_BSD_TYPES_CLASH */


/*
 * PC-LINT error messages suppression
 */
#ifdef TM_PC_LINT

/* Suspicious use of ; */
#define LINT_SUSP_SEMICOLON_MACRO(x)    /*lint -emacro( (722), x ) */

/* Constant evaluate to zero and excessive shift value */
#define LINT_ZERO_EXSH_MACRO(x)          /*lint -emacro( (778,572), x) */

#else

#define LINT_SUSP_SEMICOLON_MACRO(x)
#define LINT_ZERO_EXSH_MACRO(x)

#endif /* TM_PC_LINT */


LINT_SUSP_SEMICOLON_MACRO(tm_thread_stop)
LINT_ZERO_EXSH_MACRO(ntohs)

/*
 * Turbo Treck TCP/IP version
 */
#define TM_VERSION         30   /* 3.0 */
#define TM_SUB_VERSION     22   /* .1.22 */

/*
 * Compiler/linker macros
 */
#ifndef TM_FAR
#define TM_FAR
#endif /* TM_FAR */

#ifndef TM_CODE_FAR
#define TM_CODE_FAR
#endif /* TM_CODE_FAR */

/*
 * Prototypes in trsocket.h and trmacro.h will not be declared as extern.
 */
#ifndef TM_PROTO_EXTERN
#define TM_PROTO_EXTERN
#endif /* TM_PROTO_EXTERN */



/*
 * Error macros (added TM_ERR_BASE to BSD 4.4 sys\types.h definitions)
 */
#define TM_ERR_BASE        200
/* Operation not permitted */
#define TM_EPERM           (TM_ERR_BASE+1)
/* No such file or directory */
#define TM_ENOENT          (TM_ERR_BASE+2)
/* No such process */
#define TM_ESRCH           (TM_ERR_BASE+3)
/* Interrupted system call */
#define TM_EINTR           (TM_ERR_BASE+4)
/* Input/output error */
#define TM_EIO             (TM_ERR_BASE+5)
/* Device not configured */
#define TM_ENXIO           (TM_ERR_BASE+6)
/* Bad file descriptor */
#define TM_EBADF           (TM_ERR_BASE+9)
/* No child processes */
#define TM_ECHILD          (TM_ERR_BASE+10)
/* Cannot allocate memory */
#define TM_ENOMEM          (TM_ERR_BASE+12)
/* Permission denied */
#define TM_EACCES          (TM_ERR_BASE+13)
/* Bad address */
#define TM_EFAULT          (TM_ERR_BASE+14)
/* File exists */
#define TM_EEXIST          (TM_ERR_BASE+17)
/* Operation not supported by device */
#define TM_ENODEV          (TM_ERR_BASE+19)
/* Not a directory */
#define TM_ENOTDIR         (TM_ERR_BASE+20)
/* Is a directory */
#define TM_EISDIR          (TM_ERR_BASE+21)
/* Invalid argument */
#define TM_EINVAL          (TM_ERR_BASE+22)
/* Too many open files */
#define TM_EMFILE          (TM_ERR_BASE+24)
/* No space left on device */
#define TM_ENOSPC          (TM_ERR_BASE+28)

/* Last error code of IO errors */
#define TM_ERR_IO_LAST        TM_ENOSPC

/*
 * Network errors.
 */
/*
 * non-blocking and interrupt i/o
 */
/* Operation would block */
#define TM_EWOULDBLOCK     (TM_ERR_BASE+35)
/* Resource temporarily unavailable */
#define TM_EAGAIN          TM_EWOULDBLOCK
/* Operation now in progress */
#define TM_EINPROGRESS     (TM_ERR_BASE+36)
/* Operation already in progress*/
#define TM_EALREADY        (TM_ERR_BASE+37)

/* Socket operation on non-socket */
#define TM_ENOTSOCK        (TM_ERR_BASE+38)
/* Destination address required */
#define TM_EDESTADDRREQ    (TM_ERR_BASE+39)
/* Message too long */
#define TM_EMSGSIZE        (TM_ERR_BASE+40)
/* Protocol wrong type for socket */
#define TM_EPROTOTYPE      (TM_ERR_BASE+41)
/* Protocol not available */
#define TM_ENOPROTOOPT     (TM_ERR_BASE+42)
/* Protocol not supported */
#define TM_EPROTONOSUPPORT (TM_ERR_BASE+43)
/* Socket type not supported */
#define TM_ESOCKTNOSUPPORT (TM_ERR_BASE+44)
/* Operation not supported */
#define TM_EOPNOTSUPP      (TM_ERR_BASE+45)
/* Protocol family not supported */
#define TM_EPFNOSUPPORT    (TM_ERR_BASE+46)
/* Address family not supported by protocol family */
#define TM_EAFNOSUPPORT    (TM_ERR_BASE+47)
/* Address already in use */
#define TM_EADDRINUSE      (TM_ERR_BASE+48)
/* Can't assign requested address */
#define TM_EADDRNOTAVAIL   (TM_ERR_BASE+49)

/* Network is down */
#define TM_ENETDOWN        (TM_ERR_BASE+50)
/* Network is unreachable */
#define TM_ENETUNREACH     (TM_ERR_BASE+51)
/* Network dropped connection on reset */
#define TM_ENETRESET       (TM_ERR_BASE+52)
/* Software caused connection abort */
#define TM_ECONNABORTED    (TM_ERR_BASE+53)
/* Connection reset by peer */
#define TM_ECONNRESET      (TM_ERR_BASE+54)
/* No buffer space available */
#define TM_ENOBUFS         (TM_ERR_BASE+55)
/* Socket is already connected */
#define TM_EISCONN         (TM_ERR_BASE+56)
/* Socket is not connected */
#define TM_ENOTCONN        (TM_ERR_BASE+57)
/* Can't send after socket shutdown */
#define TM_ESHUTDOWN       (TM_ERR_BASE+58)
/* Too many references: can't splice */
#define TM_ETOOMANYREFS    (TM_ERR_BASE+59)
/* Operation timed out */
#define TM_ETIMEDOUT       (TM_ERR_BASE+60)
/* Connection refused */
#define TM_ECONNREFUSED    (TM_ERR_BASE+61)
/* Host is down */
#define TM_EHOSTDOWN       (TM_ERR_BASE+64)
/* No route to host */
#define TM_EHOSTUNREACH    (TM_ERR_BASE+65)

#define TM_ERR_BASE_LAST   TM_EHOSTUNREACH

/* socket call failed */
#define TM_SOCKET_ERROR     -1
/* No error */
#define TM_ENOERROR         0

/* Error extensions to handle ICMP errors */
#define TM_EXT_ERROR_BASE   300
/* ICMP type unreach with code >= 13 */
#define TM_EXT_EHOSTUNREACH (TM_EXT_ERROR_BASE+1)
/* ICMP source quench */
#define TM_EXT_SRCQNCH      (TM_EXT_ERROR_BASE+2)
/* ICMP time xceeded in transit */
#define TM_EXT_TTLTRANSIT   (TM_EXT_ERROR_BASE+3)
/* ICMP time xceeded in reassemly */
#define TM_EXT_TTLREASS     (TM_EXT_ERROR_BASE+4)

/* Additional error codes for FTP application program interface */

/* Command requires user to be loggedin, and user is not. */
#define TM_ENOTLOGIN        (TM_EXT_ERROR_BASE+5)
/* Temporary server error. Re-sending the same command could succeed */
#define TM_ESERVERTEMP      (TM_EXT_ERROR_BASE+6)
/* Permanent server error. Re-sending the same command will always fail */
#define TM_ESERVERPERM      (TM_EXT_ERROR_BASE+7)
/* server replies are out of SYNC. FTP user should call tfFtpQuit() */
#define TM_ESERVERSYNC      (TM_EXT_ERROR_BASE+8)

#define TM_EXT_ERROR_LAST   TM_ESERVERSYNC

#if defined(TM_USE_IPSEC) || defined(TM_USE_IKE)
/* Error extensions to handle IPSEC errors */
#define TM_IPSEC_ERROR_BASE     500
#define TM_IPSEC_ERROR_LAST     TM_IPSEC_PACKET_QUEUED

/* send path error information */
/* policy not found*/
#define TM_EPOLICYNOTFOUND        (TM_IPSEC_ERROR_BASE + 0)
/* Security Association not found*/
#define TM_ESANOTFOUND            (TM_IPSEC_ERROR_BASE + 1)
/* Policy requires to discard the packet */
#define TM_EPOLICYDISCARD         (TM_IPSEC_ERROR_BASE + 2)
/* AH send path error */
#define TM_EAHSEND                (TM_IPSEC_ERROR_BASE + 3)
/* ESP send path error */
#define TM_EESPSEND               (TM_IPSEC_ERROR_BASE + 4)
/* Can't find the bundle SA */
#define TM_ESABUNDLENOTFOUND      (TM_IPSEC_ERROR_BASE + 5)
/* Can't add head or tail to the current packet */
#define TM_EADDHEADTAIL           (TM_IPSEC_ERROR_BASE + 6)
/* not supported IPsec protocol */
#define TM_EIPSECNOTSUPPORTED     (TM_IPSEC_ERROR_BASE + 7)
/* Packet queued, will be sent after IKE successly negotiate SAs*/
#define TM_IPSEC_PACKET_QUEUED    (TM_IPSEC_ERROR_BASE + 8)

#endif /* defined(TM_USE_IPSEC) || defined(TM_USE_IKE) */


/*
 * Unsigned long and signed long literal specifiers.  These can be redefined
 * in trsystem.h
 */
#ifndef TM_UL
#define TM_UL(x) x##UL
#endif /* TM_UL */

#ifndef TM_L
#define TM_L(x) x##L
#endif /* TM_L */

/* Allowed flags for send call */
#define TM_SEND_FLAGS             (   MSG_DONTWAIT | MSG_DONTROUTE | MSG_OOB \
                                    | MSG_WAITALL )
/* Allowed flags for sendto call */
#define TM_SENDTO_FLAGS           (MSG_DONTWAIT | MSG_DONTROUTE)
/* Allowed flags for tfZeroCopySend call (same as send) */
#define TM_ZEROCOPYSEND_FLAGS     (   MSG_DONTWAIT | MSG_DONTROUTE | MSG_OOB \
                                    | MSG_WAITALL  | MSG_SCATTERED )
/* Allowed flags for tfZeroCopySendTo call (same as sendto) */
#define TM_ZEROCOPYSENDTO_FLAGS   (   MSG_DONTWAIT | MSG_DONTROUTE           \
                                    | MSG_SCATTERED )

/* Allowed flags for recv call */
#define TM_RECV_FLAGS             (MSG_DONTWAIT | MSG_PEEK | MSG_OOB)
/* Allowed flags for recvfrom call */
#define TM_RECVFROM_FLAGS         (MSG_DONTWAIT | MSG_PEEK)
/*
 * Allowed flags for tfZeroCopyRecv call: same as recvfrom, but allow
 * MSG_SCATTERED for non TCP recv, and do not allow MSG_OOB
 */
#define TM_ZEROCOPYRECV_FLAGS     (MSG_DONTWAIT | MSG_PEEK | MSG_SCATTERED)
/*
 * Allowed flags for tfZeroCopyRecv call: same as recvfrom, but allow
 * MSG_SCATTERED.
 */
#define TM_ZEROCOPYRECVFROM_FLAGS (MSG_DONTWAIT | MSG_PEEK | MSG_SCATTERED)

/* Arp entry or Routing entry infinite time to live */
#define TM_RTE_INF        TM_UL(0x7FFFFFFF) /* Infinite time to live */

/*
 * If the user hasn't defined their own 32-bit type, use default
 */
#ifndef TM_USER_32BIT_TYPE
#define TM_USER_32BIT_TYPE
#ifdef ENABLE_LP64_SUPPORT
typedef uint32_t ttUser32Bit;
typedef int32_t   ttUserS32Bit;
#else
typedef unsigned long ttUser32Bit;
typedef signed long   ttUserS32Bit;
#endif
#endif /* !TM_USER_32BIT_TYPE */

#ifndef TM_USER_16BIT_TYPE
#define TM_USER_16BIT_TYPE
typedef unsigned short ttUser16Bit;
#endif /* !TM_USER_16BIT_TYPE */

#ifndef TM_USER_8BIT_TYPE
#define TM_USER_8BIT_TYPE
typedef unsigned char ttUser8Bit;
typedef ttUser8Bit TM_FAR * ttUser8BitPtr;
#endif /* !TM_USER_8BIT_TYPE */


/*
 * BSD Type Definitions
 */
#ifndef TM_BSD_TYPES_CLASH

typedef unsigned char    u_char;
typedef unsigned short   u_short;
typedef unsigned int     u_int;
typedef unsigned long      u_long;
typedef char    TM_FAR * caddr_t;

/*
 * Select uses bit masks of file descriptors in longs.  These macros
 * manipulate such bit fields (the filesystem macros use chars).
 */

#define FD_SET(n, p)                                                        \
    ((p)->fds_bits[(n)/(int)NFDBITS] |=                                 \
                           (ttUserS32Bit)((TM_UL(1) << ((n) % (int)NFDBITS))))
#define FD_CLR(n, p)                                                        \
    ((p)->fds_bits[(n)/(int)NFDBITS] &=                                 \
                           (ttUserS32Bit)(~(TM_UL(1) << ((n) % (int)NFDBITS))))
#define FD_ISSET(n, p) \
    (   (ttUser32Bit)((p)->fds_bits[(n)/(int)NFDBITS]) \
      & (TM_UL(1) << ((n) % (int)NFDBITS))  )

#define FD_COPY(f, t)  (void)memcpy( (void)(t), \
                                     (const void *)(f), \
                                     (unsigned int)(sizeof(*(f))) )
#define FD_ZERO(p)     (void)memset( (void *)(p), 0, \
                                     (unsigned int)(sizeof(*(p))) )

#elif defined __ANDROID__

#define FD_SET(n, p)                                                        \
    ((p)->fds_bits[(n)/(int)NFDBITS] |=                                 \
                           (ttUserS32Bit)((TM_UL(1) << ((n) % (int)NFDBITS))))
#define FD_CLR(n, p)                                                        \
    ((p)->fds_bits[(n)/(int)NFDBITS] &=                                 \
                           (ttUserS32Bit)(~(TM_UL(1) << ((n) % (int)NFDBITS))))
#define FD_ISSET(n, p) \
    (   (ttUser32Bit)((p)->fds_bits[(n)/(int)NFDBITS]) \
      & (TM_UL(1) << ((n) % (int)NFDBITS))  )

#define FD_COPY(f, t)  (void)memcpy( (void)(t), \
                                     (const void *)(f), \
                                     (unsigned int)(sizeof(*(f))) )
#define FD_ZERO(p)     (void)memset( (void *)(p), 0, \
                                     (unsigned int)(sizeof(*(p))) )

#endif /* TM_BSD_TYPES_CLASH */

/* Null sockaddr pointer */
#define TM_SOCKADDR_NULL_PTR        (struct sockaddr TM_FAR *)0

/* Bind to this port to allow listening on all the ports */
#define TM_WILD_PORT                (u_short)0xffff


/* Refer to [RFC2553]. Because the sockaddr type isn't big enough to hold an
   IPv6 address, the application instead uses the sockaddr_storage type to
   allocate a large enough buffer for an IPv6 address returned by
   getsockname(). Additionally, all of the Elmic tfNg "Next Generation" APIs
   expect IP address parameters to be of type sockaddr_storage, which
   can hold either an IPv4 or an IPv6 address, the ss_family field of
   sockaddr_storage being used to differentiate between the two address
   formats. */
struct sockaddr_storage
{
    union {
        struct sockaddr_in      ipv4;
        struct sockaddr         ipSockAddr; /* For PC-LINT */
    } addr;
};
#define ss_len      addr.ipv4.sin_len
#define ss_family   addr.ipv4.sin_family

/* Null sockaddr_storage pointer */
#define TM_SOCKADDR_STORAGE_NULL_PTR    (struct sockaddr_storage TM_FAR *)0

struct iovec
{
    caddr_t iov_base;
    int     iov_len;
};

/*
 * Message header for recvmsg and sendmsg calls.
 * Used value-result for recvmsg, value only for sendmsg.
 */
struct msghdr {
    caddr_t                msg_name;         /* optional address */
    u_int                  msg_namelen;      /* size of address */
    struct  iovec TM_FAR * msg_iov;          /* scatter/gather array */
    u_int                  msg_iovlen;       /* # elements in msg_iov */
    caddr_t                msg_control;      /* UNUSED For Embedded */
    u_int                  msg_controllen;   /* UNUSED For Embedded */
    int                    msg_flags;        /* flags on received message */
};

#ifdef TM_KERNEL_LINUX
#define socket  tfSocket
#define bind    tfBind
#define send    tfSend
#define listen  tfListen
#define connect tfConnect
#define accept  tfAccept
#define recv    tfRecv
#endif /* TM_KERNEL_LINUX */

#ifndef CDI
/*
 * BSD Sockets Interface Function Prototypes
 */
TM_PROTO_EXTERN ttUser32Bit inet_addr(char TM_FAR * ipAddressDottedStringPtr);
TM_PROTO_EXTERN ttUser32Bit inet_aton(char TM_FAR * ipAddressDottedStringPtr);
TM_PROTO_EXTERN char TM_FAR * inet_ntoa(struct in_addr  in);
TM_PROTO_EXTERN int socket(int addressFamily, int socketType, int protocol);
TM_PROTO_EXTERN int listen(int socketDescriptor, int backLog);
TM_PROTO_EXTERN int bind(int socketDescriptor,
                         const struct sockaddr TM_FAR * myAddressPtr,
                         int addressLength);

TM_PROTO_EXTERN int recv( int           socketDescriptor,
                          char TM_FAR * bufferPtr,
                          int           bufferLength,
                          int           flags );

TM_PROTO_EXTERN int sendto(int socketDescriptor,
                           char TM_FAR * bufferPtr,
                           int bufferLength,
                           int flags,
                           const struct sockaddr TM_FAR * toAddressPtr,
                           int addressLength);

TM_PROTO_EXTERN int recvfrom(int socketDescriptor,
                             char TM_FAR * bufferPtr,
                             int bufferLength,
                             int flags,
                             struct sockaddr TM_FAR * fromAddressPtr,
                             int TM_FAR * addressLengthPtr);

TM_PROTO_EXTERN PFHOSTENT gethostbyname(char *name);

TM_PROTO_EXTERN int sethostbyname(char * domain_name, unsigned long ip_address);


TM_PROTO_EXTERN int accept(int socketDescriptor,
                           struct sockaddr TM_FAR * peerAddressPtr,
                           int TM_FAR * addressLengthPtr );

TM_PROTO_EXTERN int setsockopt(int socketDescriptor,
                               int levelOfLayer,
                               int optionName,
                               const char TM_FAR * optionValuePtr,
                               int optionLength);

TM_PROTO_EXTERN int getsockopt(int socketDescriptor,
                               int levelOfLayer,
                               int optionName,
                               char TM_FAR * optionValuePtr,
                               int  TM_FAR * optionLengthPtr);

TM_PROTO_EXTERN int getpeername(int socketDescriptor,
                                struct sockaddr TM_FAR * fromAddressPtr,
                                int TM_FAR * addressLengthPtr);

TM_PROTO_EXTERN int getsockname(int socketDescriptor,
                                struct sockaddr TM_FAR * myAddressPtr,
                                int TM_FAR * addressLengthPtr);

TM_PROTO_EXTERN int select(int maxSocketDescriptor,
                           fd_set TM_FAR * readSocketSetPtr,
                           fd_set TM_FAR * writeSocketSetPtr,
                           fd_set TM_FAR * exceptionSocketSetPtr,
                           const struct timeval TM_FAR * timeOut);

TM_PROTO_EXTERN int connect(int socketDescriptor,
                            const struct sockaddr TM_FAR *addressPtr,
                            int addressLength);


/*
 * socket call back function type
 */
/*
 * Flags
 * TM_CB_CONNECT_COMPLT
 * TM_CB_ACCEPT
 * TM_CB_RECV
 * TM_CB_RECV_OOB
 * TM_CB_SEND_COMPLT
 * TM_CB_REMOTE_CLOSE
 * TM_CB_SOCKET_ERROR
 * TM_CB_RESET
 * TM_CB_CLOSE_COMPLT
 * TM_CB_WRITE_READY
 */

typedef void (TM_CODE_FAR * ttUserSocketCBFuncPtr)(
                                int             socketDescriptor,
                                int             flags );

/*
 * Used to register a function to call upon completion of any socket
 * event set in the flags parameters.
 */
TM_PROTO_EXTERN int tfRegisterSocketCB(
                                    int                      socketDescriptor,
                                    ttUserSocketCBFuncPtr    socketCBFuncPtr,
                                    int                      flags );


typedef void (TM_CODE_FAR * ttUserSocketCBParamFuncPtr)(
                                int               socketDescriptor,
                                void TM_FAR     * userParamPtr,
                                int               flags );

/*
 * Used to register a function to call upon completion of any socket
 * event set in the flags parameters. User pointer 'socketUserPtr', is
 * being passed as an extra parameter by the call back function.
 */
TM_PROTO_EXTERN int tfRegisterSocketCBParam(
                            int                         socketDescriptor,
                            ttUserSocketCBParamFuncPtr  socketCBParamFuncPtr,
                            void               TM_FAR * socketUserPtr,
                            int                         flags );

#endif

TM_PROTO_EXTERN int rresvport(int TM_FAR * portToReservePtr);
/*
 * Same as bind, but does not check that the IP address is a configured
 * IP address on an interface.
 */
TM_PROTO_EXTERN int tfBindNoCheck(
                                int                      socketDescriptor,
                          const struct sockaddr TM_FAR * myAddressPtr,
                                int                      addressLength );

TM_PROTO_EXTERN int tr_send(
                          int           socketDescriptor,
                          char TM_FAR * bufferPtr,
                          int           bufferLength,
                          int           flags);

TM_PROTO_EXTERN int readv( int                   socketDescriptor,
                           struct iovec TM_FAR * io,
                           int                   iocount );

TM_PROTO_EXTERN int writev( int                   socketDescriptor,
                            struct iovec TM_FAR * io,
                            int                   iocount );

TM_PROTO_EXTERN int socketpair( int addressFamily,
                                int socketType,
                                int protocol,
                                int socketVector[2] );
/*
 * values for shutdown second argument
 * howToShutdown == 0       shutdown the read-half of the connection
 * howToShutdown == 1       shutdown the write-half of the connection
 * howToShutdown == 2       shutdown both halves of the connection
 */
TM_PROTO_EXTERN int shutdown(int socketDescriptor, int howToShutdown);

/*
 * Treck Extentions to BSD Sockets
 * ntohl and ntohs are macro's not functions here
 */



/*
 * Treck Extention Typedefs
 */
typedef ttUser32Bit              ttUserIpAddress;
typedef unsigned short           ttUserIpPort;
typedef void            TM_FAR * ttUserInterface;
typedef void            TM_FAR * ttUserMessage;
typedef void            TM_FAR * ttUserBuffer;
typedef ttUserBuffer    TM_FAR * ttUserBufferPtr;
typedef void            TM_FAR * ttUserVoidPtr;
typedef ttUserIpAddress TM_FAR * ttUserIpAddressPtr;
typedef ttUserIpPort    TM_FAR * ttUserIpPortPtr;
typedef void            TM_FAR * ttUserLinkLayer;
typedef void (TM_CODE_FAR      * ttUserIsrHandlerPtr)(void);
#ifdef TM_MULTIPLE_CONTEXT
typedef void            TM_FAR * ttUserContext;
#endif /* TM_MULTIPLE_CONTEXT */

/*
 * Generic Parameter Passing Union Typedef
 */
typedef union tuUserGenericUnion
{
    ttUser32Bit     gen32bitParm;
    ttUserS32Bit    genSlongParm;
    void TM_FAR    *genVoidParmPtr;
    unsigned short  gen16BitParm;
    short           genS16BitParm;
    unsigned int    genUintParm;
    int             genIntParm;
    unsigned char   gen8BitParm;
    char            genCharParm;
} ttUserGenericUnion;

typedef ttUserGenericUnion TM_FAR * ttUserGenericUnionPtr;


/*
 * Treck Sockets Extention Macros
 */

/* Blocking States for tfBlockingState() function */
#define TM_BLOCKING_OFF 0
#define TM_BLOCKING_ON  1

/* Address Lengths */
#define TM_ETHERNET_PHY_ADDR_LEN 6

/*
 * Link Layers
 */

/* LAN Link Layer Mask */
#define TM_LINK_LAN_MASK       0x40

/* Pt2Pt Link Layer mask */
#define TM_LINK_PT2PT_MASK     0x20

/* Ethernet link layer */
#define TM_LINK_LAYER_ETHERNET TM_LINK_LAN_MASK

/* PPP link layer */
#define TM_LINK_LAYER_PPP      TM_LINK_PT2PT_MASK
/* SLIP link layer */
#define TM_LINK_LAYER_SLIP     (TM_LINK_PT2PT_MASK | 0x01)
/* TRANSP link layer */
#define TM_LINK_LAYER_TRANSP   (TM_LINK_PT2PT_MASK | 0x02)

/* Non LAN, non PT2PT (bit 0x40, and 0x20 not sets) */
#define TM_LINK_LAYER_NULL     0x10


/*
 * Link Layer Flags
 */
#define TM_LL_OKAY            0x0000
#define TM_LL_OPEN_STARTED    0x0001
#define TM_LL_OPEN_COMPLETE   0x0002
#define TM_LL_OPEN_FAILED     0x0004
#define TM_LL_CLOSE_STARTED   0x0008
#define TM_LL_CLOSE_COMPLETE  0x0010
#define TM_LL_LCP_UP          0x0020
#define TM_LL_PAP_UP          0x0040
#define TM_LL_CHAP_UP         0x0080


/*
 * Flags for device configuration tfConfigInterface()
 * NOTE flags 0x1, 0x2, 0x4, 0x8, and 0x10 are reserved.
 */

/* This device can support multiple buffers per frame */
#define TM_DEV_SCATTER_SEND_ENB     0x0020
/* Ethernet multicast enabled on interface */
#define TM_DEV_MCAST_ENB            0x0040
/* IP forwarding enabled */
#define TM_DEV_IP_FORW_ENB          0x0080
 /* IP forwarding of directed broadcast enabled */
#define TM_DEV_IP_FORW_DBROAD_ENB   0x0100
/* User will finish configuration */
#define TM_DEV_IP_USER_BOOT         0x0200
/* Configure IP address via BOOTP protocol */
#define TM_DEV_IP_BOOTP             0x0400
/* Configure IP address via DHCP protocol */
#define TM_DEV_IP_DHCP              0x0800
/* Do not check that Destination IP address is on an interface */
#define TM_DEV_IP_NO_CHECK          0x1000
/* IP forwarding of multicast enabled */
#define TM_DEV_IP_FORW_MCAST_ENB    0x2000
/* Allow mcast destination send only through the routing table */
#define TM_DEV_IP_MCAST_ROUTE       0x4000

/* Flags user is allowed to set in the flags field of tfConfigInterface() */
#define TM_DEV_USER_ALLOWED     ( TM_DEV_SCATTER_SEND_ENB|TM_DEV_MCAST_ENB | \
                                  TM_DEV_IP_FORW_ENB |                       \
                                  TM_DEV_IP_FORW_DBROAD_ENB|                 \
                                  TM_DEV_IP_USER_BOOT |                      \
                                  TM_DEV_IP_BOOTP|TM_DEV_IP_DHCP |           \
                                  TM_DEV_IP_NO_CHECK |                       \
                                  TM_DEV_IP_FORW_MCAST_ENB |                 \
                                  TM_DEV_IP_MCAST_ROUTE )

#define TM_DEV_BOOT_FLAGS       ( TM_DEV_IP_USER_BOOT |                      \
                                  TM_DEV_IP_BOOTP     |                      \
                                  TM_DEV_IP_DHCP        )

/*
 * tfSendCompleteInterface flag value when it is called from either
 * a send task, or the main loop.
 */
#define TM_DEV_SEND_COMPLETE_APP       0x00
/*
 * tfSendCompleteInterface flag value when it is called from the driver
 */
#define TM_DEV_SEND_COMPLETE_DRIVER    0x01
/*
 * tfSendCompleteInterface flag value when it is called from a device
 * driver send which was called by GHS INDRT.
 * (Always ORed with TM_DEV_SEND_COMPLETE_DRIVER, since it is always
 *  called from the driver.)
 */
#define TM_DEV_SEND_COMPLETE_INDRT     0x02
/*
 * tfSendCompleteInterface() flag value when it is called because a
 * previous call had been postponed, as indicated by a non zero
 * devSendCompltCount. (Always ORed with TM_DEV_SEND_COMPLETE_APP, since
 * it is always called from an application.)
 */
#define TM_DEV_SEND_COMPLETE_DELAYED   0x04

/* Defines for scattered data sending */
#define TM_USER_BUFFER_MORE         0x00
#define TM_USER_BUFFER_LAST         0x01
/*
 * Additional flag when call is made from GHS INDRT, i.e. ISR level. Has
 * to match TM_DEV_SEND_COMPLETE_INDRT. Always ORed with TM_USER_BUFFER_LAST,
 * as GHS INDRT data is never scattered.
 */
#define TM_USER_BUFFER_INDRT        0x02

/* Offset to start Ethernet header, to allow 4-byte alignment of IP header */
#define TM_ETHER_IP_ALIGN           2

/*
 * Word packing and DSP macros
 */
#ifdef TM_TMS320_C3

/* Convert the number of bytes to the number of packed 32 bit words */
#define tm_packed_byte_count(bytes) (((bytes) + 3) >> 2)
/* Convert the number of packed 32-bit words to bytes */
#define tm_byte_count(packedBytes)  ((packedBytes) << 2)
/* Convert the number of bytes to the number of full packed 32 bit words.
   Used when incrementing a pointer when we're tracking the offset. */
#define tm_packed_byte_len(bytes) ((bytes) >> 2)

#define TM_DSP_BYTES_PER_WORD 4
#define TM_DSP_ROUND_PTR      3
#define TM_TMS320_C3_C5

#else /* !TM_TMS320_C3 */
#ifdef TM_TMS320_C5

/* Convert the number of bytes to the number of packed 16 bit words */
#define tm_packed_byte_count(bytes) (((bytes) + 1) >> 1)
/* Convert the number of packed 16-bit words to bytes */
#define tm_byte_count(packedBytes)  ((packedBytes) << 1)
/* Convert the number of bytes to the number of full packed 16 bit words.
   Used when incrementing a pointer when we're tracking the offset. */
#define tm_packed_byte_len(bytes) ((bytes) >> 1)

#define TM_DSP_BYTES_PER_WORD 2
#define TM_DSP_ROUND_PTR      1
#define TM_TMS320_C3_C5

#else /* !TM_TMS320_C5 */

/* No op on non DSP processor */
#define tm_packed_byte_count(bytes) (bytes)
/* No op on non DSP processor */
#define tm_byte_count(packedBytes)  (packedBytes)
/* No op on non DSP processor */
#define tm_packed_byte_len(bytes) (bytes)
#endif
#endif /* TM_TMS320_C3 */

#ifdef TM_TMS320_C3
/*
 * Maximum ethernet packet size is:
 *  Data length in 32 bit words PLUS
 *  Ethernet header size (6 words for src and dest addr, 1 word for type, 1
 *      dummy word to round to 14) PLUS
 *  1 word for the CRC.
 */
#define TM_ETHER_MAX_PACKET_CRC     (375 + TM_ETHER_HEADER_SIZE + 1)
#else /* !TM_TMS320_C3 */
/* Maximum ethernet packet size (including CRC) */
#define TM_ETHER_MAX_PACKET_CRC     1518
#endif /* TM_TMS320_C3 */

/*
 * String Compare Values
 */
#define TM_STRCMP_EQUAL   0
/* Used only to set in memcmp of similar function */
#define TM_STRCMP_LESS   -1
/* Used only to set in memcmp of similar function */
#define TM_STRCMP_GREATER 1

/* Read and write compatible functions as listed in the documentation */
#ifdef TM_OPTIMIZE_SPEED
#define tfRead(a,b,c)   recv(a, b, c, 0)
#define tfWrite(a,b,c)  send(a, b, c, 0)
#else /* !TM_OPTIMIZE_SPEED */
TM_PROTO_EXTERN int tfRead( int           socketDescriptor,
                            char TM_FAR * bufferPtr,
                            int           bufferLength );
TM_PROTO_EXTERN int tfWrite( int           socketDescriptor,
                             char TM_FAR * bufferPtr,
                             int           bufferLength );
#endif /* TM_OPTIMIZE_SPEED */

/* Backward compatibility of read and write compatible functions */
#define tfread          tfRead
#define tfwrite         tfWrite

/*
 * Kernel Macros
 */
#define TM_KERN_ERROR     -1
#define TM_KERN_OKAY       0
#ifndef tm_thread_stop
extern void OSTimeDly(unsigned short ticks);
#define tm_thread_stop     {for(;;){OSTimeDly(0xFFFF);}}
#endif /*tm_thread_stop */

/*
 * Device macros
 */
#define TM_DEV_ERROR       -1
#define TM_DEV_OKAY         0


/*
 * IP addresses macros
 * NOTE: ALl IP addresses macros assume that IP addresses are in
 * network byte order. All IP addresses comparison are
 * done on 32-bit quantities. (ttUserIpAddress is a 32-bit long.)
 */

#ifdef CDI
#ifndef treck_ntohl
#ifdef TM_LITTLE_ENDIAN

#define treck_ntohl(x) (ttUserIpAddress)((ttUserIpAddress)(((x)>>24)&TM_UL(0xff))\
                              |(ttUserIpAddress)(((x)>>8)&TM_UL(0xff00))\
                              |(ttUserIpAddress)(((x)<<8)&TM_UL(0xff0000))\
                              |(ttUserIpAddress)(((x)<<24)&TM_UL(0xff000000)))

#else /* TM_LITTLE_ENDIAN */
#define treck_ntohl(x) (ttUserIpAddress)(x)
#endif /* TM_LITTLE_ENDIAN */
#endif /* ntohl */

#ifndef treck_ntohs
#ifdef TM_LITTLE_ENDIAN
#define treck_ntohs(x)    (unsigned short)((unsigned short)(((x)>>8)&0xffU)\
                            | (unsigned short)(((x)<<8)&0xff00U) )


#else /* TM_LITTLE_ENDIAN */
#define treck_ntohs(x) (unsigned short)(x)
#endif /* TM_LITTLE_ENDIAN */
#endif /* ntohs */

#ifndef treck_htonl
#define treck_htonl(x) treck_ntohl(x)
#endif /* htonl */

#ifndef treck_htons
#define treck_htons(x) treck_ntohs(x)
#endif /* htons */

#else /* HDI */

#ifndef ntohl
#ifdef TM_LITTLE_ENDIAN

#define ntohl(x) (ttUserIpAddress)((ttUserIpAddress)(((x)>>24)&TM_UL(0xff))\
                              |(ttUserIpAddress)(((x)>>8)&TM_UL(0xff00))\
                              |(ttUserIpAddress)(((x)<<8)&TM_UL(0xff0000))\
                              |(ttUserIpAddress)(((x)<<24)&TM_UL(0xff000000)))

#else /* TM_LITTLE_ENDIAN */
#define ntohl(x) (ttUserIpAddress)(x)
#endif /* TM_LITTLE_ENDIAN */
#endif /* ntohl */

#ifndef ntohs
#ifdef TM_LITTLE_ENDIAN
#define ntohs(x)    (unsigned short)((unsigned short)(((x)>>8)&0xffU)\
                  | (unsigned short)(((x)<<8)&0xff00U) )


#else /* TM_LITTLE_ENDIAN */
#define ntohs(x) (unsigned short)(x)
#endif /* TM_LITTLE_ENDIAN */
#endif /* ntohs */

#ifndef htonl
#define htonl(x) ntohl(x)
#endif /* htonl */

#ifndef htons
#define htons(x) ntohs(x)
#endif /* htons */
#endif
/*
 * PPP Macros
 */

#define TM_PPP_OPT_WANT  0
#define TM_PPP_OPT_ALLOW 1

/*
 * LCP Options
 */
/* The maximum receive unit that we support RFC1661*/
#define TM_LCP_MAX_RECV_UNIT     1
/* The Async Control Character Map RFC1662*/
#define TM_LCP_ACCM              2
/* The authentication protocol that we require to us RFC1661*/
#define TM_LCP_AUTH_PROTOCOL     3
/* The link quality protocol we wish to use RFC1661*/
#define TM_LCP_QUALITY_PROTOCOL  4
/* Magic Number for loopback Detection RFC1661*/
#define TM_LCP_MAGIC_NUMBER      5
/* Turn on protocol field compression RFC1661*/
#define TM_LCP_PROTOCOL_COMP     7
/* Turn on address/control field compression RFC1661*/
#define TM_LCP_ADDRCONTROL_COMP  8
/* LCP timeout, retry options */
#define TM_LCP_TERM_RETRY        9
#define TM_LCP_CONFIG_RETRY      10
#define TM_LCP_TIMEOUT           11
/* LCP maximum failure option */
#define TM_LCP_MAX_FAILURES      12

/*
 * IPCP Options
 */
/* The compression protocol that the requesting system wishes to use */
#define TM_IPCP_COMP_PROTOCOL    2
/* The IP Address the requesting system wishes to use */
#define TM_IPCP_IP_ADDRESS       3
/* The number of VJ compression slots to use */
#define TM_IPCP_VJ_SLOTS         4
/* IPCP Timeout, retry options */
#define TM_IPCP_RETRY            5
#define TM_IPCP_TIMEOUT          6
/* LCP maximum failure option */
#define TM_IPCP_MAX_FAILURES      7

/*
 * We overlap these with the option numbers since 29/31 are
 * unused by the stack to save space
 * We simple add 100 or subtract 100 when sending an receiving
 */
#define TM_IPCP_DNS_PRI          29
#define TM_IPCP_DNS_SEC          31

/*
 * LQM (Link Quality Monitoring) macros
 */

/* values for reasonCode passed to user-defined link quality
   monitoring function (refer to tfLqmRegisterMonitor) */
#define TM_LQM_MONITOR_LQR 0
#define TM_LQM_MONITOR_TIMEOUT 1

/* [RFC1989].R2.9:40
   max retransmission count for retransmission of Link-Quality-Report if we
   expect a LQR response from the peer and we receive no response. */
#define TM_LQM_RETX_MAX_RETRIES 1

/* PPP callback flag indicates that LQM has been enabled on the link */
#define TM_LL_LQM_UP 0x0100

/* PPP callback flag indicates that LQM has been disabled on the link */
#define TM_LL_LQM_DISABLED 0x0200

/* PPP callback flag indicates that link quality is bad and recovery
   should be attempted */
#define TM_LL_LQM_LINK_BAD 0x0400

/*
 * DNS Flags
 */
#define TM_DNS_PRIMARY           1
#define TM_DNS_SECONDARY         2


/*
 * PAP Options
 */
/* The local username to authenticate with */
#define TM_PAP_USERNAME 1
/* The local password to authenticate with */
#define TM_PAP_PASSWORD 2
/* PAP timeout, retry options */
#define TM_PAP_RETRY    3
#define TM_PAP_TIMEOUT  4



/*
 * CHAP options
 */
/* The local username to authenticate with */
#define TM_CHAP_USERNAME 1
/* The local secret to authenticate with */
#define TM_CHAP_SECRET   2
/* CHAP timeout, retry options */
#define TM_CHAP_RETRY    3
#define TM_CHAP_TIMEOUT  4

/*
 * General PPP options
 */
#define TM_PPP_SEND_BUFFER_SIZE 1

/*
 * PPP Protocols
 */
#ifdef CDI
#define TM_PPP_PROTOCOL                 treck_htons(0x0000)
#define TM_PPP_LCP_PROTOCOL             treck_htons(0xc021)
#define TM_PPP_IPCP_PROTOCOL            treck_htons(0x8021)
#define TM_PPP_PAP_PROTOCOL             treck_htons(0xc023)
#define TM_PPP_CHAP_PROTOCOL            treck_htons(0xc223)
#define TM_PPP_COMP_TCP_PROTOCOL        treck_htons(0x002d)
#define TM_PPP_UNCOMP_TCP_PROTOCOL      treck_htons(0x002f)
#define TM_PPP_IP_PROTOCOL              treck_htons(0x0021)
#define TM_PPP_LQR_PROTOCOL             treck_htons(0xc025)
#else
#define TM_PPP_PROTOCOL                 htons(0x0000)
#define TM_PPP_LCP_PROTOCOL             htons(0xc021)
#define TM_PPP_IPCP_PROTOCOL            htons(0x8021)
#define TM_PPP_PAP_PROTOCOL             htons(0xc023)
#define TM_PPP_CHAP_PROTOCOL            htons(0xc223)
#define TM_PPP_COMP_TCP_PROTOCOL        htons(0x002d)
#define TM_PPP_UNCOMP_TCP_PROTOCOL      htons(0x002f)
#define TM_PPP_IP_PROTOCOL              htons(0x0021)
#define TM_PPP_LQR_PROTOCOL             htons(0xc025)
#endif

/*
 * Treck TCP/IP Stack Options
 */
/*
 * Options that can only be used with tfInitTreckOptions()
 */
/* Option to set Tick length */
#define TM_OPTION_TICK_LENGTH            1
/* Option to set Maximum number of sockets on the system */
#define TM_OPTION_SOCKETS_MAX            2
/*
 * Option to set maximum of user DHCP entries per interface (not including
 * automatic tfConfigInterface DHCP configuration entries).
 */
#define TM_OPTION_DHCP_MAX_ENTRIES       3

/*
 * Options that can be used with tfInitTreckOptions() or tfSetTreckOptions()
 */
#define TM_OPTION_ARP_MAX_RETRY          4
#define TM_OPTION_ARP_TIMEOUT_TIME       5
#define TM_OPTION_ARP_QUIET_TIME         6
#define TM_OPTION_ARP_TTL                7
#define TM_OPTION_ROUTER_ID              8
#define TM_OPTION_ROUTER_AGE_LIMIT       9
#define TM_OPTION_RIP_ENABLE             10
#define TM_OPTION_RIP_SEND_MODE          11
#define TM_OPTION_RIP_RECV_MODE          12
#define TM_OPTION_IP_FORWARDING          13
#define TM_OPTION_IP_DBCAST_FORWARD      14
#define TM_OPTION_IP_FRAGMENT            15
#define TM_OPTION_IP_TTL                 16
#define TM_OPTION_IP_TOS                 17
#define TM_OPTION_IP_FRAG_TTL            18
#define TM_OPTION_ICMP_ADDR_MASK_AGENT   19
#define TM_OPTION_UDP_CHECKSUM           20
#define TM_OPTION_ARP_MAX_ENTRIES        21
#define TM_OPTION_ROUTE_MAX_ENTRIES      22
#define TM_OPTION_DECREASED_PMTU_TTL     23
#define TM_OPTION_LARGER_PMTU_TTL        24
#define TM_OPTION_ARP_SMART              25
/* Option to change the default maximum number of NAT routing entries */
#define TM_OPTION_NAT_MAX_ENTRIES        26
#define TM_OPTION_SEND_TRAILER_SIZE      27
#define TM_OPTION_TIMER_MAX_EXECUTE      28
/*
 * Option to change the maximum number of IP datagrams waiting to be
 * reassembled. If any fragment of a new datagram arrives when the
 * maximum number of IP datagrams waiting to be reassembled has been reached,
 * it is dropped. Default value is 5.
 */
#define TM_OPTION_IP_FRAG_MAX_Q_SIZE     29
/*
 * Option to change the maximum size of an IP datagram waiting to be
 * reassembled. Beyond that size, we drop the entire IP datagram. Default value
 * is 8 KB.
 */
#define TM_OPTION_IP_FRAG_ENTRY_MAX_SIZE 30


/*
 * Treck Sockets Extention Function Prototypes
 */

/* Initialize and Start the Treck TCP/IP Protocol Stack*/
/*
 * This is the main routine that must be called prior to any other
 * call into the stack.  This routine will initialize the stack variables,
 * socket table etc.
 */
TM_PROTO_EXTERN int tfStartTreck(void);

/*
 * Set various options for the TCP/IP stack
 * AFTER a call to tfStartTreck()
 */
TM_PROTO_EXTERN int tfSetTreckOptions( int         optionName,
                                       ttUser32Bit optionValue );

/*
 * Set various options for the TCP/IP stack
 * BEFORE a call to tfStartTreck()
 */
TM_PROTO_EXTERN int tfInitTreckOptions( int         optionName,
                                        ttUser32Bit optionValue );

/*
 * Free all memory allocated dynamically by the Treck internal memory
 * management system. Called by the user, when the user does not
 * want to use the treck stack anymore, and wants all currently unused
 * memory to be returned to the user's system.
 */
TM_PROTO_EXTERN int tfFreeDynamicMemory(void);

#ifdef TM_ERROR_CHECKING
void tfLockCheck(void);
#endif /* TM_ERROR_CHECKING */

/* Add an Interface */
/*
 * This function is the main function to use when adding an interface to
 * the Treck TCP/IP system.  Note: Interface are added in the CLOSED state
 * An example would be as follows:
 *
 * tfAddInterface("NE2000.001",
 *                linkLayerHandle,
 *                NE2kOpen,
 *                NE2kClose,
 *                NE2KSend,
 *                NE2kRecv,
 *                (ttDevFreeRecvFuncPtr)0,
 *                NE2kIoctl,
 *                NE2KGetPhysicalAAddr,
 *                &errorValue);
 *
 */
typedef int (TM_CODE_FAR *ttDevOpenCloseFuncPtr)(
                                        ttUserInterface interfaceHandle );

typedef int (TM_CODE_FAR *ttDevSendFuncPtr)(
                                        ttUserInterface interfaceHandle,
                                        char   TM_FAR * dataPtr,
                                        int             dataLength,
                                        int             flag );

typedef int (TM_CODE_FAR *ttDevRecvFuncPtr)(
                             ttUserInterface            interfaceHandle,
                             char     TM_FAR * TM_FAR * dataPtr,
                             int               TM_FAR * dataLength,
                             ttUserBufferPtr            userBufferHandlePtr );

typedef int (TM_CODE_FAR *ttDevFreeRecvFuncPtr)(
                                     ttUserInterface    interfaceHandle,
                                     char      TM_FAR * dataPtr );

typedef int (TM_CODE_FAR *ttDevIoctlFuncPtr)(
                                        ttUserInterface interfaceHandle,
                                        int             flag,
                                        void   TM_FAR * optionPtr,
                                        int             optionLen );

typedef int (TM_CODE_FAR *ttDevGetPhysAddrFuncPtr)(
                                       ttUserInterface  interfaceHandle,
                                       char    TM_FAR * physicalAddress );

typedef int (TM_CODE_FAR * ttPapAuthenticateFunctPtr)(
                                        char TM_FAR * username,
                                        char TM_FAR * password );

typedef char TM_FAR * (TM_CODE_FAR * ttChapAuthenticateFunctPtr)(
                                        char TM_FAR * username );

TM_PROTO_EXTERN ttUserInterface tfAddInterface (
                                const char    TM_FAR  * namePtr,
                                ttUserLinkLayer         linkLayerHandle,
                                ttDevOpenCloseFuncPtr   drvOpenFuncPtr,
                                ttDevOpenCloseFuncPtr   drvCloseFuncPtr,
                                ttDevSendFuncPtr        drvSendFuncPtr,
                                ttDevRecvFuncPtr        drvRecvFuncPtr,
                                ttDevFreeRecvFuncPtr    drvFreeRecvFuncPtr,
                                ttDevIoctlFuncPtr       drvIoctlFuncPtr,
                                ttDevGetPhysAddrFuncPtr drvGetPhysAddrFuncPtr,
                                int            TM_FAR * drvAddErrorPtr );

#ifdef ENABLE_DYNAMIC_RETURNPATH
TM_PROTO_EXTERN void tfUpdateInterface (
                ttUserInterface         userInterface,
                const char TM_FAR     * namePtr,
                int  TM_FAR           * drvAddErrorPtr);
#endif /* ENABLE_DYNAMIC_RETURNPATH */

/*
 * (* drvIoctlFunctPtr)() flags parameter value for IGMP multicast support
 */
/* Set the device to receive all multicast addresses provided in a list */
#define TM_DEV_SET_MCAST_LIST          0x1000
/* Set the device to receive all multicast addresses */
#define TM_DEV_SET_ALL_MCAST           0x2000

/*
 * Device driver scattered send buffer interface using a single call
 * to the device driver send with a linked list of packets.
 */

/*
 * Packet length type. NOTE if this is changed check for alignment in
 * all structures containing it
 */
typedef unsigned ttPktLen;

/*
 * Data type used for the linked list of packets passed to the device
 * driver single call scattered send function prototype.
 */
typedef struct tsUserPacket
{
/* Next tsUserPacket for scattered data  */
/*    struct tsUserPacket TM_FAR   *pktuLinkNextPtr; */
    void               TM_FAR   *pktuLinkNextPtr;
/* Pointer to data */
    ttUser8BitPtr                pktuLinkDataPtr;
/* Size of data pointed by pktuLinkDataPtr */
    ttPktLen                     pktuLinkDataLength;
/*
 * Total packet length (of chained scattered data). Valid in first link
 * only
 */
    ttPktLen                     pktuChainDataLength;
/*
 * Number of links linked to this one (not including this one).
 * Valid in first link only.
 */
    int                          pktuLinkExtraCount;
} ttUserPacket;

typedef ttUserPacket TM_FAR * ttUserPacketPtr;

#ifdef TM_USE_DRV_ONE_SCAT_SEND
/*
 * Device driver single call scattered send function prototype.
 */
typedef int (TM_CODE_FAR *ttDevOneScatSendFuncPtr)(
                                        ttUserInterface interfaceHandle,
                                        ttUserPacketPtr packetUPtr );

/*
 * Specify a driver driver scattered send function, that is called with
 * a linked list of packets on a given interface.
 * Must be called prior to calling tfConfigInterface, and after having called
 * tfAddInterface. The device send logic in the Turbo Treck stack will call
 * this driver send function, instead of the one provided in tfAddInterface(),
 * if this call is made.
 * Note that this call is not supported for Point to Point interface, and is
 * not supported in combination with an interface transmit queue.
 */
TM_PROTO_EXTERN int tfUseInterfaceOneScatSend(
                ttUserInterface         interfaceHandle,
                ttDevOneScatSendFuncPtr drvOneScatSendFuncPtr );
#endif /* TM_USE_DRV_ONE_SCAT_SEND */

#ifdef TM_USE_DRV_SCAT_RECV

/*
 * . Data type to convey information from the device driver scattered
 *   recv function to the tfRecvScatInterface() API.
 */
typedef struct tsDruBlock
{
#define druBufferPtr      druBufferUnion.druUnBufferPtr
#define druStackBufferPtr druBufferUnion.druUnStackBufferPtr
    union
    {
/*
 * Device Driver Scattered Recv API:
 * . using non pre-allocated device driver buffers, or
 * . using Turbo Treck pre-allocated device driver buffer (from
 *   tfGetDriverBuffer/tfGetEthernetBuffer) (pointer to buffer as gotten
 *   from the first parameter of tfGetDriverBuffer/tfGetEthernetBuffer).
 *
 * Pointer to buffer that will be passed to the device driver scattered
 * free routine (non pre-allocated device driver buffers, or to the
 * stack (pre-allocated device driver buffers)
 */
        char     TM_FAR * druUnBufferPtr;
        ttUserBufferPtr   druUnStackBufferPtr;
    } druBufferUnion;
/* Pointer to beginning of data */
    char TM_FAR * druDataPtr;
/* Data length */
    int           druDataLength;
} ttDruBlock;

typedef ttDruBlock    TM_FAR * ttDruBlockPtr;
typedef ttDruBlockPtr TM_FAR * ttDruBlockPtrPtr;


#define TM_DEV_SCAT_RECV_USER_BUFFER  1
#define TM_DEV_SCAT_RECV_STACK_BUFFER 2

/*
 * Allowable flag value set in the flag parameter of the
 * (*drvScatRecvFuncPtr) call.
 */
#define TM_DEV_SCAT_RECV_FLAGS \
    ( TM_DEV_SCAT_RECV_USER_BUFFER  | TM_DEV_SCAT_RECV_STACK_BUFFER )

/*
 * device driver scattered recv function prototype. Allows the user
 * to pass scattered buffers up the stack, when tfRecvScatInterface() is
 * called. Flag should be set to
 * TM_DEV_SCAT_RECV_USER_BUFFER if the user used its own buffers,
 * or
 * TM_DEV_SCAT_RECV_STACK_BUFFER if the user used pre-allocated stack buffers.
 */
TM_PROTO_EXTERN typedef int (TM_CODE_FAR *ttDevScatRecvFuncPtr)(
                             ttUserInterface            interfaceHandle,
                             ttDruBlockPtrPtr           uDevBlockPtrPtr,
                             int               TM_FAR * uDevBlockCountPtr,
                             int               TM_FAR * flagPtr );

/*
 * Specify a driver driver scattered recv function. This enables the device
 * driver to use scattered recv buffers.
 * User need to call tfUseInterfaceScatRecv between the
 * tfAddInterface, and tfOpenInterface/tfConfigInterface calls.
 */
TM_PROTO_EXTERN int tfUseInterfaceScatRecv(
                ttUserInterface      interfaceHandle,
                ttDevScatRecvFuncPtr drvScatRecvFunc );

/*
 * If the user has called tfUseInterfaceScatRecv:
 * When user has been notified that an incoming packet has arrived (via
 * either tfCheckReceiveInterface(), or tfWaitReceiveInterface()), it
 * then calls tfRecvScatInterface() so that the stack can call the
 * driver scattered receive function, and retrieve the data
 * If the user has not called tfUseInterfaceScatRecv, then tfRecvInterface()
 * shoudl be used instead. See below.
 */
TM_PROTO_EXTERN int tfRecvScatInterface(ttUserInterface interfaceHandle);

#endif /* TM_USE_DRV_SCAT_RECV */



#ifdef TM_KERNEL_LINUX_APP
/* Add a driver interface below link layer. Retuns an interface handle */
TM_PROTO_EXTERN ttUserInterface tfUseLinuxDriver (
                                   char          TM_FAR  * namePtr,
                                   ttUserLinkLayer         linkLayerHandle,
                                   int           TM_FAR  * errorCode );
#endif /* TM_KERNEL_LINUX_APP */

/* Add a loop back driver below link layer. Retuns an interface handle */
TM_PROTO_EXTERN ttUserInterface tfUseIntfDriver (
                                   char          TM_FAR  * namePtr,
                                   ttUserLinkLayer         linkLayerHandle,
                                   int           TM_FAR  * errorCode );

/* Add a loop back driver below link layer using one scattered device
 * driver send call, and scattered device driver recv.
 * Retuns an interface handle
 */
ttUserInterface tfUseScatIntfDriver (
                                   char          TM_FAR  * namePtr,
                                   ttUserLinkLayer         linkLayerHandle,
                                   int           TM_FAR  * errorCode );

typedef void (TM_CODE_FAR * ttDevNotifyFuncPtr)(
                                        ttUserInterface interfaceHandle,
                                        int             errorCode);
#define TM_DEV_NOTIFY_FUNC_NULL_PTR  (ttDevNotifyFuncPtr)0


/* Use BOOTP protocol */
TM_PROTO_EXTERN int tfUseBootp( ttUserInterface         interfaceHandle,
                                ttDevNotifyFuncPtr      intfNotifyFuncPtr );

/* Use DHCP protocol */
TM_PROTO_EXTERN int tfUseDhcp( ttUserInterface          interfaceHandle,
                               ttDevNotifyFuncPtr       intfNotifyFuncPtr );

/*
 * Configure an interface with an IP address. Can only be used for first
 * IP address configuration on the interface. For additional multi-home
 * IP addresses, use tfConfigInterface().
 */
TM_PROTO_EXTERN int tfOpenInterface( ttUserInterface interfaceId,
                                     ttUserIpAddress ipAddress,
                                     ttUserIpAddress netMask,
                                     int             flags,
                                     int             buffersPerFrameCount );

/*
 * Configure an interface with an IP address. Can be used for additional
 * IP Addresses on an Interface (Multihoming). For first IP address
 * configuration (first multi-home), use tfOpenInterface instead.
 */
TM_PROTO_EXTERN int tfConfigInterface( ttUserInterface interfaceId,
                                       ttUserIpAddress ipAddress,
                                       ttUserIpAddress netMask,
                                       int             flags,
                                       int             buffersPerFrameCount,
                                       unsigned char   multiHomeIndex );

/*
 * User finish configuring an Interface. Only valid if user
 * called tfOpenInterface with TM_DEV_IP_USER_BOOT flag.
 */
TM_PROTO_EXTERN int tfFinishOpenInterface( ttUserInterface interfaceHandle,
                                           ttUserIpAddress ipAddress,
                                           ttUserIpAddress ipNetMask );

/*
 * Remove IP address from an interface for a particular multi home index.
 */
TM_PROTO_EXTERN int tfUnConfigInterface(
                  ttUserInterface interfaceHandle,     /* Interface */
                  unsigned char   multiHomeIndex ); /* Index for IP Address */

/* Close an Interface will shutdown driver and remove the ISR */
/* For PPP this will also attempt to shutdown the connection */
TM_PROTO_EXTERN int tfCloseInterface(ttUserInterface interfaceHandle);

/*
 * Wait for outgoing data to be transmitted, if there is none, then wait.
 * when tfWaitXmitInterface returns, the user can then call
 * tfXmitInterface() so that the stack can transmit the next packet ready
 * to be sent in the interface send queue.
 * VERY IMPORTANT:
 * This is task pending method. Can only be used when there is a separate
 * transmit task, and TM_TASK_XMIT is defined in trsystem.h.
 * Also the user has to set the option TM_DEV_OPTIONS_XMIT_TASK with
 * tfInterfaceSetOptions(), to let the treck stack know that it needs
 * to interface to a transmit task, instead of the driver.
 */
TM_PROTO_EXTERN int tfWaitXmitInterface(ttUserInterface interfaceHandle);

/*
 * Check to see if data is waiting to be transmitted (polling method)
 * When tfCheckXmitInterface returns 0, the user can then call
 * tfXmitInterface() so that the stack can transmit the next packet ready
 * to be sent in the interface send queue.
 * VERY IMPORTANT:
 * This is task polling method. Can only be used if the user has set
 * the option TM_DEV_OPTIONS_XMIT_TASK with tfInterfaceSetOptions(), to
 * let the treck stack know that it needs to interface to a transmit task,
 * instead of the driver.
 * Returns TM_ENOERROR    if there is a packet ready to be transmitted,
 *         TM_EWOULDBLOCK if there is no packet ready to be transmitted
 */
TM_PROTO_EXTERN int tfCheckXmitInterface(ttUserInterface interfaceHandle);

/*
 * Transmit a packet from the Interface. Called from the transmit task
 * by the user. Used in conjunction with either tfCheckXmitInterface(), or
 * tfWaitXmitInterface().
 * Returns:
 * TM_ENOERROR A packet was successfully sent to the driver.
 * TM_ENOENT   No packet waiting to be sent
 * TM_ENXIO    Device was not opened/configured.
 * TM_EIO      At least the last buffer in the packet was not sent by the
 *             device driver. It was then removed from the send queue,
 *             and freed.
 */
TM_PROTO_EXTERN int tfXmitInterface(ttUserInterface interfaceHandle);

/*
 * Called from the device driver send routine to yield the CPU to
 * allow spin lock while waiting for room to transmit the data.
 * This function will release the device driver lock, and yield the CPU,
 * but only if the user is using a transmit
 * task to interface between the Treck stack and the device driver,
 * i.e the user set the option TM_DEV_OPTIONS_XMIT_TASK with
 * tfInterfaceSetOptions(). Otherwise the function will just return.
 */
TM_PROTO_EXTERN int tfInterfaceSpinLock(ttUserInterface interfaceHandle);

/*
 * tfNotifyInterfaceIsr() function description
 * Function Called by driver ISR routine.
 * Replaces both tfNotifyReceiveInterfaceIsr() and tfNotifySentInterfaceIsr()
 * which are now obsolote.
 * VERY IMPORTANT: should be only called once per ISR.
 * Notify the user with the number of packets received in one ISR,
 * and the number of packets that have been transmitted by the chip.
 * 1. If number of packets received is non zero:
 *   Will cause:
 *    tfCheckReceiveInterface to return 0 (polling check method),
 *   or
 *    tfWaitReceiveInterface (task pending check method) to return.
 * 2. If number of packets transmitted by the chip is non zero:
 *    Will cause:
 *     tfCheckSentInterface to return 0 (polling check method),
 *    or
 *     tfWaitSentInterface (task pending check method) to return.
 *    But only if number of bytes that have been transmitted reaches a
 *    configurable threshold tvNotifySendCompLowWater.
 * Parmaeters:
 * interfaceHandle           Interface handle as returned by tfAddInterface()
 * numberRecvPackets         Count of Number of packets received in the ISR.
 *                           A zero value indicates that the ISR did not
 *                           get any recv packet hit.
 * numberSendCompletePackets Total number of send complete packets. A zero
 *                           value indicates that the ISR did not get any
 *                           send complete hit.
 * totalNumberBytesSent      Total number of bytes sent in the send complete
 *                           packets.
 * Return
 * No return
 */
void tfNotifyInterfaceIsr ( ttUserInterface interfaceHandle,
                            int             numberRecvPackets,
                            int             numberSendCompletePackets,
                            ttUser32Bit     totalNumberBytesSent,
                            ttUser32Bit     flag );

/*
 * tfNotifyInterfaceTask() function description
 * Function Called by driver, but NOT from an ISR routine.
 * VERY IMPORTANT: should be called from a driver routine, but NOT from an ISR
 * Only to be used if the chip fails to interrupt for events such as received
 * packets, or send completions. Should not be used, if the chip is not buggy.
 * Notify the user with the number of packets received
 * and the number of packets that have been transmitted by the chip.
 * 1. If number of packets received is non zero:
 *   Will cause:
 *    tfCheckReceiveInterface to return 0 (polling check method),
 *   or
 *    tfWaitReceiveInterface (task pending check method) to return.
 * 2. If number of packets transmitted by the chip is non zero:
 *    Will cause:
 *     tfCheckSentInterface to return 0 (polling check method),
 *    or
 *     tfWaitSentInterface (task pending check method) to return.
 *    But only if number of bytes that have been transmitted reaches a
 *    configurable threshold tvNotifySendCompLowWater.
 * Parmaeters:
 * interfaceHandle           Interface handle as returned by tfAddInterface()
 * numberRecvPackets         Count of Number of packets received in the ISR.
 *                           A zero value indicates that the ISR did not
 *                           get any recv packet hit.
 * numberSendCompletePackets Total number of send complete packets. A zero
 *                           value indicates that the ISR did not get any
 *                           send complete hit.
 * totalNumberBytesSent      Total number of bytes sent in the send complete
 *                           packets.
 * Return
 * No return
 */
void tfNotifyInterfaceTask ( ttUserInterface interfaceHandle,
                             int             numberRecvPackets,
                             int             numberSendCompletePackets,
                             ttUser32Bit     totalNumberBytesSent,
                             ttUser32Bit     flag );


/*
 * Called by driver ISR routine.
 * (DEPRECATED. Use tfNotifyInterfaceIsr() instead.)
 * Notify the user that there have been packets sent so that they can call
 * send complete
 * Will cause:
 *  tfCheckSentInterface to return 0 (polling check method),
 * or
 *  tfWaitSentInterface (task pending check method) to return.
 */
TM_PROTO_EXTERN void tfNotifySentInterfaceIsr(
                                         ttUserInterface interfaceHandle,
                                         int             bytesSent );

/*
 * Check to see if data has been sent and is waiting to be freed
 */
TM_PROTO_EXTERN int tfCheckSentInterface(ttUserInterface interfaceHandle);

/*
 * Wait for incoming data, if there is none, then wait
 * VERY IMPORTANT:
 * Can only be used when there is a separate send task (TM_TASK_SEND
 * defined in trsystem.h).
 */
TM_PROTO_EXTERN int tfWaitSentInterface(ttUserInterface interfaceHandle);

/*
 * Notify stack that send has completed, so that the stack can remove
 * the first packet from the send queue, and free it.
 * VERY IMPORTANT:
 * . flag should be set to TM_DEV_SEND_COMPLETE_DRIVER if
 *   tfSendCompleteInterface is called from any device driver routine (
 *   in line send complete mechanism).
 * . flag should be set to TM_DEV_SEND_COMPLETE_APP if
 *   tfSendCompleteInterface is called from either a send task, or the main
 *   loop (tfWaitSentInterface(), or tfCheckSentInterface() mechanism).
 */
TM_PROTO_EXTERN void tfSendCompleteInterface(
                                         ttUserInterface interfaceHandle,
                                         int             devDriverLockFlag );

/*
 * Notify stack that send has completed for a given packetPtr, so that the
 * stack can remove it from the send queue, and free it.
 * VERY IMPORTANT:
 * . flag should be set to TM_DEV_SEND_COMPLETE_DRIVER if
 *    tfSendCompletePacketInterface is called from any device driver routine
 *    (in line send complete mechanism).
 * . flag should be set to TM_DEV_SEND_COMPLETE_APP if
 *    tfSendCompletePacketInterface is called from either a send task, or the
 *    main loop (tfWaitSentInterface(), or tfCheckSentInterface() mechanism).
 */
TM_PROTO_EXTERN void tfSendCompletePacketInterface(
                                         ttUserInterface interfaceHandle,
                                         ttUserPacketPtr packetPtr,
                                         int             devDriverLockFlag );


/*
 * Called at ISR time.
 * (DEPRECATED. Use tfNotifyInterfaceIsr() instead.)
 * Notify the user that there have been packets received.
 * Will cause:
 *  tfCheckReceiveInterface to return 0 (polling check method),
 * or
 *  tfWaitReceiveInterface (task pending check method) to return.
 */
TM_PROTO_EXTERN void tfNotifyReceiveInterfaceIsr(
                                         ttUserInterface interfaceHandle);

/*
 * Check to see if data is waiting to be received
 * Returns 0              if there is data ready to be received
 *         TM_EWOULDBLOCK if there is no data waiting to be received.
 */
TM_PROTO_EXTERN int tfCheckReceiveInterface(ttUserInterface interfaceHandle);

/*
 * Wait for incoming data, if there is none, then wait
 * VERY IMPORTANT:
 * Can only be used when there is a separate receive task (TM_TASK_RECV
 * defined in trsystem.h)
 */
TM_PROTO_EXTERN int tfWaitReceiveInterface(ttUserInterface interfaceHandle);

/*
 * When user has been notified that an incoming packet has arrived (via
 * either tfCheckReceiveInterface(), or tfWaitReceiveInterface()), it
 * then calls tfRecvInterface() so that the stack can call the
 * driver receive function, and retrieve the data
 */
TM_PROTO_EXTERN int tfRecvInterface(ttUserInterface interfaceHandle);

/*
 * This routine is used to call any other driver functions
 * (i.e. refresh receive pools, empty the device driver transmit queue)
 * Empty the device driver transmit queue:
 * If the user uses the interface transmit queue, he should call
 * tfIoctlInterface(interfaceHandle, TM_DEV_IOCTL_EMPTY_XMIT_FLAG, 0, 0)
 * periodically to try and empty the device transmit queue (which
 * contains all the buffers that the device driver could not send right away).
 * Refill the Treck recv pool:
 * If the user uses the Treck pre-allocated recv pool of buffers, he
 * should call:
 * tfIoctlInterface(interfaceHandle, TM_DEV_IOCTL_REFILL_POOL_FLAG, 0, 0)
 * periodically to try and refill the Treck recv pool of pre-allocated
 * recv buffers.
 * Returns
 * TM_ENOERROR    (xmit)   All buffers have been transmitted.
 *                (refill) All buffers are allocated
 * TM_EINPROGRESS (xmit)   Some buffers (but not all) have been transmitted
 *                (refill) Some buffers (but not all) have been allocated
 * TM_EPERM       (xmit)   if transmit queue not enabled (i.e user did not
 *                         call tfUseInterfaceXmitQueue() successfully.
 *                (refill) if the user did not create a recv pool
 * TM_ENOBUFS     (refill) No buffer could be allocated.
 * Other          As returned from the device driver send routine.
 *                Buffers are still in the interface transmit queue.
 *                None was sent.
 */
#define TM_DEV_IOCTL_EMPTY_XMIT_FLAG  0x0400
#define TM_DEV_IOCTL_REFILL_POOL_FLAG 0x0800
TM_PROTO_EXTERN int tfIoctlInterface( ttUserInterface interfaceHandle,
                                      int             flag,
                                      void   TM_FAR * optionPtr,
                                      int             optionLen );

/*
 * Interface options flags.
 */
/* Options not allowed on a Pt2Pt connection */
#define TM_DEV_OFLAG_NOT_PT2PT  0x0100
/* Option length is a short */
#define TM_DEV_OFLAG_SHORT      0x0200
/* Option value should be >= 0 */
#define TM_DEV_OFLAG_ABSOLUTE   0x0400
/* Option only allowed when device is not opened (or configured) */
#define TM_DEV_OFLAG_NOT_OPEN   0x0800
/* Option length is a unsigned char */
#define TM_DEV_OFLAG_UCHAR      0x1000

/*
 * Interface options macros
 */
/*
 * Copy received driver buffers whose length is smaller than a given
 * user threshold. This option does not need to be used on a point to point
 * device, because buffer is copied anyways in the link layer recv functino.
 */
#define TM_DEV_OPTIONS_RECV_COPY  (   0x01                   \
                                    | TM_DEV_OFLAG_SHORT     \
                                    | TM_DEV_OFLAG_ABSOLUTE  \
                                    | TM_DEV_OFLAG_NOT_PT2PT )
/*
 * Turn on/off a transmit task for flow control between the TCP/IP stack and
 * a device driver. Can only be changed when device is not opened
 * (i.e not configured). Cannot be set if the transmit buffer queue is used.
 */
#define TM_DEV_OPTIONS_XMIT_TASK  (   0x02                   \
                                    | TM_DEV_OFLAG_SHORT     \
                                    | TM_DEV_OFLAG_ABSOLUTE  \
                                    | TM_DEV_OFLAG_NOT_OPEN )

/* BOOTP/DHCP option: Number of retries */
#define TM_DEV_OPTIONS_BOOT_RETRIES (   0x03                   \
                                      | TM_DEV_OFLAG_UCHAR     \
                                      | TM_DEV_OFLAG_ABSOLUTE )

/* BOOTP/DHCP option: Initial timeout value */
#define TM_DEV_OPTIONS_BOOT_TIMEOUT (   0x04                   \
                                      | TM_DEV_OFLAG_UCHAR     \
                                      | TM_DEV_OFLAG_ABSOLUTE )

#ifdef TM_USE_DRV_SCAT_RECV
/*
 * For driver scattered recv only. Set the minimum number of
 * bytes at the head of a packet that have to be contiguous.
 * If a scattered recv buffer is received with a first link length below that
 * minimum, that minimum number of bytes is copied into a new buffer.
 * If not set, default value is TM_DEV_DEF_RECV_CONT_HDR_LENGTH .
 */
#define TM_DEV_OPTIONS_SCAT_RECV_LENGTH                        \
                                    (   0x05                   \
                                      | TM_DEV_OFLAG_SHORT     \
                                      | TM_DEV_OFLAG_ABSOLUTE )
#endif /* TM_USE_DRV_SCAT_RECV */

/* Allows user to set above options on the interface */
TM_PROTO_EXTERN int tfInterfaceSetOptions(
                                            ttUserInterface interfaceHandle,
                                            int             optionName,
                                            void   TM_FAR * optionValuePtr,
                                            int             optionLength );

/*
 * Enable/Disable the use of an interface transmit queue:
 * Device driver wants to use a device transmit queue of specified depth,
 * to queue packets that it cannot transmit right away in the driver send
 * routine. If specified depth is zero, this option is turned off.
 * Can only be called when the device is not configured.
 * Cannot be called for a point to point interface.
 * Cannot be called if a transmit task is used.
 * Parameters:
 * interfaceHandle        Interface handle as returned by tfAddInterface()
 * numberXmitDescriptors  Length of the transmit queue. If positive, the
 *                        interface transmit queue is enabled. If 0, it
 *                        is disabled.
 * Returns:
 * TM_ENOERROR         no error
 * TM_ENOBUFS          Not enough memory to allocate the empty transmit ring
 * TM_EPERM            Device is configured, or transmit queue is used,
 *                     or point to point link layer is used.
 * TM_EINVAL           Invalid interface handle, or numberXmitDescriptors < 0
 */
TM_PROTO_EXTERN int tfUseInterfaceXmitQueue(
                                         ttUserInterface interfaceHandle,
                                         short           transmitQueueDepth );

/* Check whether the user has turned on the interface XMIT queue */
TM_PROTO_EXTERN int tfInterfaceXmitQueueOn(ttUserInterface interfaceHandle);

/* Query for the user's scatter send buffer count */
TM_PROTO_EXTERN int tfInterfaceScatterCount(ttUserInterface interfaceHandle);

/*
 * Set the virutal channel on an interface for a given multihome.
 */
TM_PROTO_EXTERN int tfInterfaceSetVirtualChannel(
                                          ttUserInterface interfaceHandle,
                                          ttUser32Bit     virtualChannel,
                                          int             mhomeIndex );
/*
 * Get the virutal channel associated with the packet currently being sent
 * Function should only be called from the device driver send function.
 */
TM_PROTO_EXTERN int tfInterfaceGetVirtualChannel(
                                  ttUserInterface      interfaceHandle,
                                  ttUser32Bit TM_FAR * virtualChannelPtr );


/*
 * Get a pre-allocated buffer from the created interface recv pool.
 * Called from an ISR
 */
TM_PROTO_EXTERN char TM_FAR * tfPoolIsrGetBuffer(ttUserInterface interfaceHandle, int size);

/*
 * Free the buffer returned by tfPoolIsrGetBuffer() from within the same
 * Recv ISR.
 */
TM_PROTO_EXTERN void tfPoolIsrFreeBuffer( ttUserInterface interfaceHandle,
                                          int             size );

/* Flag for last parameter of tfPoolCreate */

#define TM_POOL_REFILL_IN_LINE 1
/*
 * Create a pool of receive buffers on the given interface
 */
TM_PROTO_EXTERN int tfPoolCreate(ttUserInterface interfaceHandle,
                                 int             numberFullSizeBuffers,
                                 int             numberSmallSizebuffers,
                                 int             fullBufferSize,
                                 int             smallBufferSize,
                                 int             alignment,
/* 0, or TM_POOL_REFILL_IN_LINE. Indicates whether to re-allocate in line */
                                 int             flag );
/*
 * Free all allocated receive buffers in the interface pool, and delete
 * pool from the interface.
 */
TM_PROTO_EXTERN int tfPoolDelete(ttUserInterface interfaceHandle);

/*
 * Receive next buffer ready to be received by the stack.
 * Can be used as the driver receive function, when driver uses the Treck
 * recv pool.
 * Fill in parameters.
 * TM_DEV_OKAY if there exists a recv buffer, otherwise TM_DEV_ERROR
 */
TM_PROTO_EXTERN int tfPoolReceive( ttUserInterface        interfaceHandle,
                                   char TM_FAR * TM_FAR * dataPtrPtr,
                                   int  TM_FAR *          dataLengthPtr,
                                   ttUserBufferPtr        bufHandlePtr );

/* User uses GHS INDRT debugger on this interface. */
TM_PROTO_EXTERN int tfUseIndrt(ttUserInterface interfaceHandle);
/*
 * Transmit done notification to GHS INDRT.
 * Called from transmit done ISR either directly from the driver ISR, if
 * tfNotifyInterfaceIsr() is not called for a transmit done interrupt,
 * or from tfNotifyInterfaceIsr() otherwise.
 * Returns 1, if one of the packet notified is an INDRT packet.
 * Returns 0 otherwise.
 */
TM_PROTO_EXTERN int tfIndrtSentIsr( ttUserInterface   interfaceHandle,
                                    int               sentPacketCount );
/*
 * Called from device driver recv ISR, so that GHS INDRT packet
 * can be processed during ISR.
 * Returns 1, if the packet received is a GHS INDRT packet.
 * Returns 0, otherwise.
 */
TM_PROTO_EXTERN int tfIndrtRecvIsr( ttUserInterface interfaceHandle,
                                    char  TM_FAR *  bufDataPtr,
                                    int             stackBuffer );

/* Add and Delete System Default Gateway */
TM_PROTO_EXTERN int tfAddDefaultGateway( ttUserInterface interfaceHandle,
                                         ttUserIpAddress gatewayIpAddress );
TM_PROTO_EXTERN int tfDelDefaultGateway(ttUserIpAddress gatewayIpAddress);

/*
 * tfAddInterfaceMhomeAddress():
 * Add a multihome IP address to the interface without adding it to
 * the routing table
 * Parameters:
 * interfaceHandle  User device interface handle
 * ipAddress        User IP address
 * mhomeIndex       Mhome index of the configuration on the interface
 * Return value:
 * TM_ENOERROR      No error
 * TM_EADDRNOTAVAIL Invalid IP address
 * TM_EINVAL        Invalid interface
 * TM_EALREADY      Interface already configured for that mhome address
 */
TM_PROTO_EXTERN int tfAddInterfaceMhomeAddress(
                                             ttUserInterface interfaceHandle,
                                             ttUserIpAddress ipAddress,
                                             unsigned char   mHomeIndex );


/*
 * Start BOOTP relay agent. BOOTP/DHCP server can be reached via
 * interfaceHandle, multihomeindex. Server Ip address is: ipAddress.
 */
TM_PROTO_EXTERN int tfStartBootRelayAgent( ttUserIpAddress ipAddress,
                                           ttUserInterface interfaceHandle,
                                           unsigned char   multiHomeIndex );

/* STOP BOOTP relay agent */
TM_PROTO_EXTERN int tfStopBootRelayAgent(void);

/* Use Ethernet Link layer */
TM_PROTO_EXTERN ttUserLinkLayer tfUseEthernet(void);

/* Use Null Link Layer */
TM_PROTO_EXTERN ttUserLinkLayer tfUseNullLinkLayer(void);

/* Use Transparent Link layer */
TM_PROTO_EXTERN ttUserLinkLayer tfUseTransp(void);

typedef void (TM_CODE_FAR * ttUserLnkNotifyFuncPtr)(
                                        ttUserInterface interfaceHandle,
                                        int             flags );

#define TM_LNK_NOTIFY_FUNC_NULL_PTR  (ttUserLnkNotifyFuncPtr)0

#ifdef TM_PPP_LQM
/* function prototype for user-defined handler for PPP LCP Echo-Reply
   message */
typedef int (TM_CODE_FAR * ttEchoReplyFuncPtr)(
                                ttUserInterface         interfaceHandle,
                                ttUser8Bit              echoRequestId,
                                const char TM_FAR *     dataPtr,
                                int                     dataLen);

#define TM_PPP_ECHO_REPLY_FUNC_NULL_PTR (ttEchoReplyFuncPtr)0

typedef struct tsLqrCounts
{
    ttUser32Bit lastOutLqrs;
    ttUser32Bit lastOutPackets;
    ttUser32Bit lastOutOctets;
    ttUser32Bit peerInLqrs;
    ttUser32Bit peerInPackets;
    ttUser32Bit peerInDiscards;
    ttUser32Bit peerInErrors;
    ttUser32Bit peerInOctets;
    ttUser32Bit peerOutLqrs;
    ttUser32Bit peerOutPackets;
    ttUser32Bit peerOutOctets;
    ttUser32Bit saveInLqrs;
    ttUser32Bit saveInPackets;
    ttUser32Bit saveInDiscards;
    ttUser32Bit saveInErrors;
    ttUser32Bit saveInOctets;
} ttLqrCounts;
typedef ttLqrCounts TM_FAR * ttLqrCountsPtr;
typedef const ttLqrCounts TM_FAR * ttConstLqrCountsPtr;

typedef struct  tsLqrCountDeltas
{
    unsigned long deltaLastOutLqrs;
    unsigned long deltaLastOutPackets;
    unsigned long deltaLastOutOctets;
    unsigned long deltaPeerInLqrs;
    unsigned long deltaPeerInPackets;
    unsigned long deltaPeerInDiscards;
    unsigned long deltaPeerInErrors;
    unsigned long deltaPeerInOctets;
    unsigned long deltaPeerOutLqrs;
    unsigned long deltaPeerOutPackets;
    unsigned long deltaPeerOutOctets;
    unsigned long deltaSaveInLqrs;
    unsigned long deltaSaveInPackets;
    unsigned long deltaSaveInDiscards;
    unsigned long deltaSaveInErrors;
    unsigned long deltaSaveInOctets;
} ttLqrCountDeltas;
typedef ttLqrCountDeltas TM_FAR * ttLqrCountDeltasPtr;

/* function prototype for user-defined link quality monitoring function */
typedef ttUser8Bit (TM_CODE_FAR * ttLqmMonitorFuncPtr)(
                                ttUserInterface         interfaceHandle,
                                int                     reasonCode,
                                unsigned long           timeElapsedMsec,
                                ttLqrCountDeltasPtr     countDeltasPtr,
                                ttConstLqrCountsPtr     countsPtr,
                                ttUser32Bit             outLqrs,
                                ttUser32Bit             outPackets,
                                ttUser32Bit             outOctets);
#endif /* TM_PPP_LQM */

/* Use SLIP Link Layer */
TM_PROTO_EXTERN ttUserLinkLayer tfUseSlip(void);

/*
 * SLIP options
 */
/* Set SLIP send buffer size (to send to driver) */
#define TM_SLIP_OPT_SEND_BUF_SIZE      0x01

/*
 * Configure SLIP options. Only option supported is
 * TM_SLIP_OPT_SEND_BUF_SIZE
 */
int tfSlipSetOptions( ttUserInterface interfaceHandle,
                      int             optionName,
                      void   TM_FAR * optionValuePtr,
                      int             optionLength );

/* Use PPP Async Link Layer */
TM_PROTO_EXTERN ttUserLinkLayer tfUseAsyncPpp(
                                    ttUserLnkNotifyFuncPtr linkNotifyFuncPtr);
TM_PROTO_EXTERN ttUserLinkLayer tfUseAsyncServerPpp(
                                    ttUserLnkNotifyFuncPtr linkNotifyFuncPtr);
#ifdef TM_PPP_LQM
/* Use PPP Link Quality Monitoring */
TM_PROTO_EXTERN int tfUsePppLqm(
                        ttUserInterface interfaceHandle,
                        ttUser32Bit     lqrReTxPeriodMsec);

/* Deallocate/free PPP Link Quality Monitoring */
TM_PROTO_EXTERN int tfFreePppLqm(
                        ttUserInterface interfaceHandle);

/* Register a user-defined link quality monitoring function */
TM_PROTO_EXTERN int tfLqmRegisterMonitor(
                        ttUserInterface         interfaceHandle,
                        ttLqmMonitorFuncPtr     monitorFuncPtr,
                        ttUser16Bit             hysteresisMaxFailures,
                        ttUser16Bit             hysteresisSamples);

TM_PROTO_EXTERN int tfLqmSendLinkQualityReport(
                        ttUserInterface interfaceHandle);

TM_PROTO_EXTERN int tfPppSendEchoRequest(
                        ttUserInterface         interfaceHandle,
                        ttUser8Bit              echoRequestId,
                        const char TM_FAR *     dataPtr,
                        int                     dataLen,
                        ttEchoReplyFuncPtr      echoReplyFuncPtr);

TM_PROTO_EXTERN int tfLqmSetLqrTimerPeriod(
                        ttUserInterface interfaceHandle,
                        ttUser32Bit     lqrTimerPeriodMsec);

TM_PROTO_EXTERN ttUser32Bit tfLqmGetLocalLqrTimerPeriod(
                        ttUserInterface interfaceHandle);

TM_PROTO_EXTERN ttUser32Bit tfLqmGetPeerLqrTimerPeriod(
                        ttUserInterface interfaceHandle);
#endif /* TM_PPP_LQM */


/* Configure PPP Options */
TM_PROTO_EXTERN int tfPppSetOption( ttUserInterface     interfaceHandle,
                                    int                 protocolLevel,
                                    int                 remoteLocalFlag,
                                    int                 optionName,
                                    const char TM_FAR * optionValuePtr,
                                    int                 optionLength );

/*
 * Macros used for return values from the PPP CHAP user authentication
 * function.  One is an actual null pointer (indicating failure) and the
 * second is a empty string, corresponding to an actual empty password.
 */
extern char tvChapEmptyString[1];

#define TM_CHAP_INVALID_USER  (char TM_FAR *) 0
#define TM_CHAP_NULL_PASSWORD tvChapEmptyString


/*
 * Dialer API
 */

/* Add a dialer send->expect pair */
int tfDialerAddSendExpect(ttUserInterface interfaceHandle,
                          char TM_FAR *   sendString,
                          char TM_FAR *   expectString,
                          char TM_FAR *   errorString,
                          int             numRetries,
                          int             timeout,
                          unsigned char   flags);

/* Add a dialer expect->send pair */
int tfDialerAddExpectSend(ttUserInterface interfaceHandle,
                          char TM_FAR *   sendString,
                          char TM_FAR *   expectString,
                          char TM_FAR *   errorString,
                          int             numRetries,
                          int             timeout,
                          unsigned char   flags);

/* Initialize the dialer (does NOT start dialing) */
int tfUseDialer(ttUserInterface        interfaceHandle,
                ttUserLnkNotifyFuncPtr notifyFuncPtr);


#define TM_DIALER_FAIL_ON_ERROR 0x01
#define TM_DIALER_COMPLETE      0x02
#define TM_DIALER_EXPECT_FIRST  0x04

/* Dialer notification flags */
#define TM_DIALER_OPEN_COMPLETE 1
#define TM_DIALER_OPEN_FAILED   2


/*
 * Get a buffer of specified length from the system for the User to use
 * for a device driver. Return value is a pointer to the allocated buffer.
 * uBufferPtr    Pointer to the user buffer handle to be filled in by
 *               this routine.
 * length        Length of the data that the user need to copy
 * alignment     Buffer pointer will be aligned on a multiple of this value
 * Note: It is not required for a user to use our buffer pool because
 * some devices may not support it.
 */
char TM_FAR * tfGetDriverBuffer ( ttUserBufferPtr uBufferPtr,
                                  int             length,
                                  int             alignment );

/*
 * Get a buffer of maximum ethernet size from the system for the User to
 * use for an ethernet device driver.
 * The data pointer is offset by two bytes to allow the data portion
 * to be long word aligned
 * Note: It is not required for a user to use our buffer pool because
 * some devices may not support it.
 */
TM_PROTO_EXTERN char TM_FAR *tfGetEthernetBuffer(
                                        ttUserBufferPtr userBufferPtr);

/*
 * User free a buffer that he allocated with either tfGetEthernetBuffer(),
 * or tfGetDriverBuffer(), and did not hand to the stack.
 */
TM_PROTO_EXTERN int tfFreeDriverBuffer (ttUserBuffer userBuffer);

/* User RIP protocol */
TM_PROTO_EXTERN int             tfUseRip(void);

/*
 * Routine to call when any socket call fails (TM_SOCKET_ERROR), to get
 * the error value back.
 */
TM_PROTO_EXTERN int tfGetSocketError (int socketDescriptor);

/*
 * Set blocking or nonblocking on a socket.
 * (Can Also be done with tfIoctl)
 */
TM_PROTO_EXTERN int tfBlockingState(int socketDescriptor, int blockingState);

/*
 * Get the number of bytes waiting to be read on a socket.
 * (Can Also be done with tfIoctl)
 */
TM_PROTO_EXTERN int tfGetWaitingBytes(int socketDescriptor);

/*
 * Get the number of bytes sent and acked on a socket.
 */
TM_PROTO_EXTERN int tfGetSendCompltBytes(int socketDescriptor);

/*
 * Get the offset for out of band (OOB) data in the Receive Queue
 *  (Can Also be done with tfIoctl, but with tfIoctl we only can query
 *   whether we are at the OOB mark)
 */
TM_PROTO_EXTERN int tfGetOobDataOffset(int socketDescriptor);

/*
 * BSD ioctl. Valid 'request' values are:
 *             FIONBIO (can also be done with tfBlockingState()),
 *             FIONREAD (can also be done with tfGetWaitingBytes()), and
 *             SIOCATMARK (can also be done with tfGetOobDataOffset()).
 * tfIoctl will return an error for any other request.
 */
TM_PROTO_EXTERN int tfIoctl( int           socketDescriptor,
                             ttUser32Bit   request,
                             int  TM_FAR * dataArg );

/* Same as sendto + specify interface handle for data output */
TM_PROTO_EXTERN int tfSendToInterface(int                    socketDescriptor,
                                      char           TM_FAR *bufferPtr,
                                      int                    bufferLength,
                                      int                    flags,
                               const struct sockaddr TM_FAR *toAddressPtr,
                                      int                    toAddressLength,
                                      ttUserInterface        interfaceHandle,
                                      unsigned char          mhomeIndex);

/* Get the Physical Address for an Interface */
TM_PROTO_EXTERN int tfGetIfPhysAddr( ttUserInterface interfaceHandle,
                                     char   TM_FAR * physAddrPtr,
                                     int             physAddrLength );

/* Set the MTU for an interface */
TM_PROTO_EXTERN int tfSetIfMtu(ttUserInterface interfaceHandle, int ifMtu);

/* Get the MTU for an interface */
TM_PROTO_EXTERN int tfGetIfMtu(ttUserInterface interfaceHandle,
                               int    TM_FAR * ifMtuPtr);

/* Get the IP address of an interface */
TM_PROTO_EXTERN int tfGetIpAddress( ttUserInterface          interfaceHandle,
                                    ttUserIpAddress TM_FAR * ifIpAddressPtr,
                                    unsigned char            multiHomeIndex );

/* Get the Broadcast address of an interface */
TM_PROTO_EXTERN int tfGetBroadcastAddress(
                           ttUserInterface          interfaceHandle,
                           ttUserIpAddress TM_FAR * ifBroadcastAddressPtr,
                           unsigned char            mHomeIndex );

/* Convert an IP address to a dotted string */
TM_PROTO_EXTERN void tfInetToAscii( ttUser32Bit   ipAddress,
                                    char TM_FAR * outputIpAddressString );

/* Get the Net Mask of an interface */
TM_PROTO_EXTERN int tfGetNetMask( ttUserInterface          interfaceHandle,
                                  ttUserIpAddress TM_FAR * netMaskPtr,
                                  unsigned char            multiHomeIndex );

/*
 * Get the IP address of any configured interface
 */
TM_PROTO_EXTERN ttUserIpAddress tfGetRouterId(void);

/* Add an ARP Entry to ARP table */
TM_PROTO_EXTERN int tfAddArpEntry( ttUserIpAddress arpIpAddress,
                                   char   TM_FAR * physAddrPtr,
                                   int             physAddrLength );

/* Delete an ARP Entry from ARP table using IP address to locate entry*/
TM_PROTO_EXTERN int tfDelArpEntryByIpAddr(ttUserIpAddress arpIpAddress);

/* Delete an ARP Entry from ARP table using physical address to locate entry*/
TM_PROTO_EXTERN int tfDelArpEntryByPhysAddr( char TM_FAR * physAddrPtr,
                                             int           physAddrLen );

/* Get an ARP Entry from ARP table using physical address to locate entry*/
TM_PROTO_EXTERN int tfGetArpEntryByPhysAddr(
                                   char            TM_FAR * physAddrPtr,
                                   int                      physAddrLen,
                                   ttUserIpAddress TM_FAR * arpIpAddressPtr );

/* Get an ARP Entry from ARP table using IP Address to locate entry*/
TM_PROTO_EXTERN int tfGetArpEntryByIpAddr( ttUserIpAddress   arpIpAddress,
                                           char     TM_FAR * physAddrPtr,
                                           int               physAddrLen );

/* Add a Proxy Arp entry */
TM_PROTO_EXTERN int tfAddProxyArpEntry(ttUserIpAddress arpIpAddress);

/* Delete a Proxy Arp entry */
TM_PROTO_EXTERN int tfDelProxyArpEntry(ttUserIpAddress arpIpAddress);


/* Set the IP address for a PPP peer */
TM_PROTO_EXTERN int tfSetPppPeerIpAddress( ttUserInterface interfaceHandle,
                                           ttUserIpAddress ifIpAddress );

/* Get the IP address of a PPP peer */
TM_PROTO_EXTERN int tfGetPppPeerIpAddress(
                                    ttUserInterface          interfaceHandle,
                                    ttUserIpAddress TM_FAR * ifIpAddressPtr );

/* Get the IP address of a PPP DNS Server */
TM_PROTO_EXTERN int tfGetPppDnsIpAddress(
                                    ttUserInterface          interfaceHandle,
                                    ttUserIpAddress TM_FAR * dnsIpAddressPtr,
                                    int                      flag );

/* Add and Delete Local Route. Users use tfConfigInterface() and
 * tfUnconfigInterface()
 */

/* Add and Delete Destination Route */
TM_PROTO_EXTERN int tfAddStaticRoute( ttUserInterface interfaceHandle,
                                      ttUserIpAddress destIpAddress,
                                      ttUserIpAddress destNetMask,
                                      ttUserIpAddress gateway,
                                      int             hops );

TM_PROTO_EXTERN int tfDelStaticRoute( ttUserIpAddress DestIpAddress,
                                      ttUserIpAddress DestNetMask );

TM_PROTO_EXTERN int tfAddMcastRoute( ttUserInterface interfaceId,
                                     ttUserIpAddress mcastAddress,
                                     ttUserIpAddress netmask,
                                     unsigned char   mhomeIndex );

/*
 * Find out if a route to a destination IP address/destination netmask
 * exists
 */
TM_PROTO_EXTERN int tfRtDestExists( ttUserIpAddress ipAddress,
                                    ttUserIpAddress netMask );
#ifdef TM_RT_OUTPUT
/* Print a snaphot of the routing tree */
TM_PROTO_EXTERN void tfRtTreePrint(void);
#endif /* TM_RT_OUTPUT */

/*
 * Disable Path MTU discovery, by adding a static indirect route with a
 * path MTU discovery disabled flag. If pathMtu is zero, then the device
 * MTU is used as path MTU, otherwise the pathMTU parameter is used instead.
 */
TM_PROTO_EXTERN int tfDisablePathMtuDisc( ttUserIpAddress     destIpAddress,
                                          unsigned short      pathMtu );


/* Used to get the last errno value for the socket */
TM_PROTO_EXTERN int tfError(int socketDescriptor);

/* Used to Get a Message Buffer for Zero Copy */
TM_PROTO_EXTERN ttUserMessage tfGetZeroCopyBuffer(
                                          int                    size,
                                          char TM_FAR * TM_FAR * dataPtrPtr );

/* Get the default gateway */
TM_PROTO_EXTERN int tfGetDefaultGateway(
                                ttUserIpAddress TM_FAR * gatewayIpAddressPtr);

/*
 * User specified default interface to be used to send multicast
 * destination IP packets.
 */
int tfSetMcastInterface( ttUserInterface interfaceHandle,
                         unsigned char   mhomeIndex );

/* Free a zero copy message buffer */
TM_PROTO_EXTERN int tfFreeZeroCopyBuffer(ttUserMessage bufferHandle);

/* Used to send a zero copy message */
TM_PROTO_EXTERN int tfZeroCopySendTo(
                                   int                      socketDescriptor,
                                   ttUserMessage            bufferHandle,
                                   int                      bufferLength,
                                   int                      flags,
                             const struct sockaddr TM_FAR * toAddressPtr,
                                   int                      toAddressLength );

/* Used to send a zero copy message */
TM_PROTO_EXTERN int tfZeroCopySend( int           socketDescriptor,
                                    ttUserMessage bufferHandle,
                                    int           bufferLength,
                                    int           flags );

/* Used to receive a network message without a copy */
TM_PROTO_EXTERN int tfZeroCopyRecv( int                    socketDescriptor,
                                    ttUserMessage TM_FAR * bufferHandlePtr,
                                    char TM_FAR * TM_FAR * dataPtrPtr,
                                    int                    maxDataLength,
                                    int                    flags );

/* Used to receive a network message without a copy */
TM_PROTO_EXTERN int tfZeroCopyRecvFrom(
                                  int                     socketDescriptor,
                                  ttUserMessage   TM_FAR * bufferHandlePtr,
                                  char   TM_FAR * TM_FAR * dataPtrPtr,
                                  int                      maxDataLength,
                                  int                      flags,
                                  struct sockaddr TM_FAR * fromAddressPtr,
                                  int             TM_FAR * addressLengthPtr );

/* Same as sento, but also specifies the source address */
TM_PROTO_EXTERN int tfSendToFrom( int                      socketDescriptor,
                                  char            TM_FAR * bufferPtr,
                                  int                      bufferLength,
                                  int                      flags,
                            const struct sockaddr TM_FAR * toAddressPtr,
                                  int                      addressLength,
                            const struct sockaddr TM_FAR * fromAddressPtr );

/* Same as recvfrom, but also get the destination address */
TM_PROTO_EXTERN int tfRecvFromTo( int                      socketDescriptor,
                                  char            TM_FAR * bufferPtr,
                                  int                      bufferLength,
                                  int                      flags,
                                  struct sockaddr TM_FAR * fromAddressPtr,
                                  int             TM_FAR * addressLengthPtr,
                                  struct sockaddr TM_FAR * toAddressPtr );

/* Flush a socket receive queue */
TM_PROTO_EXTERN int tfFlushRecvQ(int socketDescriptor);

/*
 * Data type to convey information about scattered send user buffers,
 * in the tfSocketScatteredSendTo() API, and tfIpScatteredSend() API.
 */
typedef struct tsUserBlock
{
/* Pointer to buffer (passed to the free routine) */
    char TM_FAR * userBufferPtr;
/* Pointer to beginning of data */
    char TM_FAR * userDataPtr;
/* Data length */
    int           userDataLength;
} ttUserBlock;
typedef ttUserBlock TM_FAR * ttUserBlockPtr;

/*
 * Data type for user free function pointer passed to tfIpScatteredSend()
 * and tfSocketScatteredSendTo API's.
 */
typedef int (TM_CODE_FAR *ttUserFreeFuncPtr)(char TM_FAR * bufferPtr);

/*
 * User send non TCP scattered data on a socket, using its own buffers.
 */
TM_PROTO_EXTERN int tfSocketScatteredSendTo(
                                   int                      socketDescriptor,
                                   ttUserBlockPtr           userBlockPtr,
                                   int                      userBlockCount,
                                   ttUserFreeFuncPtr        userFreeFunction,
                                   int                      flags,
                             const struct sockaddr TM_FAR * toAddressPtr,
                                   int                      toAddressLength );

/*
 * User send scattered data, using its own buffers, on a given interface,
 * Data already contains the IP header.
 */
TM_PROTO_EXTERN int tfIpScatteredSend( ttUserInterface     interfaceHandle,
                                       ttUserBlockPtr      userBlockPtr,
                                       int                 userBlockCount,
                                       ttUserFreeFuncPtr   userFreeFunction );

/*
 * User opens a raw socket, specifying the IP address to bind to,
 * and specifying the transport layer protocol.
 */
TM_PROTO_EXTERN int tfRawSocket(ttUserIpAddress ipAddress, int protocol);

/* To Avoid Close conflicts with File System Close */
TM_PROTO_EXTERN int tfClose(int socketDescriptor);

/*
 * User Call Back Function type for tfSocketArrayWalk.
 */
typedef int (TM_CODE_FAR * ttWalkCBFuncPtr)( int           socketDesc,
                                             ttUserVoidPtr argPtr );
/*
 * Walk the list of sockets, calling the user supplied call back function,
 * passing the socket index, and user argPtr, until we reach the end
 * of the list, or the user call back function returns an error whichever
 * comes first. Return error value from the call back function to the user.
 */
TM_PROTO_EXTERN int tfSocketArrayWalk( ttWalkCBFuncPtr callBackFuncPtr,
                                       ttUserVoidPtr   argPtr );


/* To Avoid IOCTL conflicts with Operating System */
/*Redundantly declared, previouly declared at line 2056
 *TM_PROTO_EXTERN int tfIoctl( int              socketDescriptor,
                             ttUser32Bit      request,
                             int     TM_FAR * argumentPtr );
 */

/* To Abort the TCP Connection */
TM_PROTO_EXTERN int tfResetConnection(int socketDescriptor);

/* IP forward call back function type. See below */
typedef int (TM_CODE_FAR * ttUserIpForwCBFuncPtr)(
                                              ttUserIpAddress srcIpAddress,
                                              ttUserIpAddress destIpAddress );

/*
 * Used to register a function for the Treck stack to call when a packet
 * cannot be forwarded. The function's parameters will indicate the source
 * IP address, and destination IP address of the packet in network byte order.
 * If the call back function returns an error code, then the stack will
 * send a host unreachable ICMP error message as before.
 * If the call back function returns TM_ENOERROR, then the stack
 * will silently drop the packet.
 */
TM_PROTO_EXTERN int tfRegisterIpForwCB(ttUserIpForwCBFuncPtr ipForwCBFuncPtr);


/* To Copy Data */
TM_PROTO_EXTERN void tfBcopy( const void TM_FAR * source,
                                    void TM_FAR * destination,
                                    unsigned int  length);

/* To Zero a Data Area */
TM_PROTO_EXTERN void tfBzero( void TM_FAR * bufferPtr,
                              unsigned int  length );

/* To copy a string */
TM_PROTO_EXTERN void tfStrCpy(       char TM_FAR * destinationPtr,
                               const char TM_FAR * sourcePtr );

/* To compute a string length */
TM_PROTO_EXTERN unsigned int tfStrLen(const char TM_FAR  *strPtr);

/*
 * Compare two strings to see if they are equal
 */
TM_PROTO_EXTERN int tfStrCmp( const char TM_FAR * stringPtr1,
                              const char TM_FAR * stringPtr2 );

/*
 * Compare two strings to see if they are equal up to nBytes.
 */
TM_PROTO_EXTERN int tfStrNCmp( const char TM_FAR * stringPtr1,
                               const char TM_FAR * stringPtr2,
                                     unsigned int  nBytes );

/*
 * Return the length of the initial segment of bufferString that consists
 * entirely of characters not included in string.
 */
TM_PROTO_EXTERN unsigned int tfStrCSpn( const char TM_FAR * bufferStringPtr,
                                        const char TM_FAR * stringPtr );

/*
 * Check whether stringBuffer contains string. If so return pointer to
 * copy of string within stringBuffer, otherwise return null pointer.
 */
TM_PROTO_EXTERN char TM_FAR * tfStrStr( const char TM_FAR * stringBufferPtr,
                                        const char TM_FAR * stringPtr );

/* Concatenate (append) stringSrc to stringDest */
TM_PROTO_EXTERN char TM_FAR * tfStrCat(       char TM_FAR * stringDestPtr,
                                        const char TM_FAR * stringSrcPtr );

/*
 * Return pointer to first instance of character inside string. If no match
 * return NULL.
 */
TM_PROTO_EXTERN char TM_FAR * tfStrChr(const char TM_FAR * stringPtr,
                                             int           character);

/*
 * Return pointer to last instance of character in string. Return null if
 * no match is found.
 */
TM_PROTO_EXTERN char TM_FAR * tfStrRChr( const char TM_FAR * stringPtr,
                                               int           character );

/*
 * Copy stringSrc to stringDest up to nBytes. If nBytes bigger than
 * string length of stringSrc, append 0 up to nbytes.
 * Return pointer to Destination string.
 */
TM_PROTO_EXTERN char TM_FAR * tfStrNCpy (       char TM_FAR * stringDestPtr,
                                          const char TM_FAR * stringSrcPtr,
                                                unsigned int  nBytes );

/*
 * Map error code to an error string.
 */
TM_PROTO_EXTERN char TM_FAR * tfStrError( int errorCode );

/*
 * Convert strings to a long-integer value.
 */
TM_PROTO_EXTERN ttUserS32Bit tfStrToL( const char          TM_FAR * nptr,
                                             char TM_FAR * TM_FAR * endptr,
                                             int                    base );

/*
 * Convert strings to a unsigned long-integer value.
 */
TM_PROTO_EXTERN ttUser32Bit tfStrToUl( const char          TM_FAR * nptr,
                                             char TM_FAR * TM_FAR * endptr,
                                             int                    base );

/*
 * Access variable-argument lists.
 */

#include <stdarg.h>

/*
 * Write formatted output using a pointer to a list of arguments.
 */
TM_PROTO_EXTERN int tfVSPrintF(       char TM_FAR * buf0,
                                const char TM_FAR * fmt0,
                                      va_list       ap );

/*
 * Write formatted data to a string.
 */
TM_PROTO_EXTERN int tfSPrintF(       char TM_FAR * pszBuffer,
                               const char TM_FAR * pszFormat, ... );

/*
 * Read formatted input using a pointer to a list of arguments.
 */
TM_PROTO_EXTERN int tfVSScanF( const char TM_FAR * pszBuffer,
                               const char TM_FAR * pszFormat,
                                     va_list       ap );

/*
 * Read formatted data from a string
 */
TM_PROTO_EXTERN int tfSScanF( const char TM_FAR * pszBuffer,
                              const char TM_FAR * pszFormat, ... );

/*
 * Performs a quick sort.
 */
typedef  int (TM_CODE_FAR * ttCmpFuncPtr)( const void TM_FAR * parmPtr1,
                                           const void TM_FAR * parmPtr2 );

TM_PROTO_EXTERN void tfQSort( void TM_FAR * a,
                              unsigned int  n,
                              unsigned int  es,
                              ttCmpFuncPtr  cmpFuncPtr );

/*
 * Subtract the (TM_MS_TICK_LENGTH * tlTimerUpdateCount) from countdown for
 * each timer in the active list, execute timers that have countdown <= 0
 * and Add initial time back to countdown then it is AutoCycle
 * otherwise move it to the recycle queue
 */
TM_PROTO_EXTERN void tfTimerExecute(void);

/*
 * Identical routines.
 * Just increase the tlTimerUpdateCount.
 */
TM_PROTO_EXTERN void tfTimerUpdate(void);
TM_PROTO_EXTERN void tfTimerUpdateIsr(void);

/*
 * Kernel Entry Points
 */

/*
 * Initialize the Kernel Data Structures
 */
TM_PROTO_EXTERN void  tfKernelInitialize(void);

/*
 * Begin a Critical Section
 */
TM_PROTO_EXTERN void  tfKernelSetCritical(void);

/*
 * End a Critical Section
 */
TM_PROTO_EXTERN void  tfKernelReleaseCritical(void);

/*
 * Create a counting semaphore
 */
TM_PROTO_EXTERN int   tfKernelCreateCountSem(
                                    ttUserGenericUnionPtr countingSemaphore );

/*
 * Wait on a counting semaphore
 */
TM_PROTO_EXTERN int   tfKernelPendCountSem(
                                    ttUserGenericUnionPtr countingSemaphore );

/*
 * Signal Processes waiting on a counting semaphore
 */
TM_PROTO_EXTERN int   tfKernelPostCountSem(
                                    ttUserGenericUnionPtr countingSemaphore );

/*
 * Remove a counting semaphore
 */
TM_PROTO_EXTERN int   tfKernelDeleteCountSem(
                                    ttUserGenericUnionPtr countingSemaphore );

/*
 * Dynamically allocate the Treck simple heap. Only called when
 * TM_DYNAMIC_CREATE_SHEAP has been #define'd. The size of the simple heap
 * allocated must be sheapSize, with the start of the simple
 * heap (i.e. the pointer returned) being aligned on a 32-bit boundary.
 */
TM_PROTO_EXTERN ttUser32Bit TM_FAR * tfKernelSheapCreate(
                                              ttUser32Bit TM_FAR * sheapSize);

/*
 * Allocate a block of memory
 */
TM_PROTO_EXTERN void TM_FAR * tfKernelMalloc(unsigned size);

/*
 * Free a block of memory
 */
TM_PROTO_EXTERN void tfKernelFree(void TM_FAR *memoryBlock);

/*
 * Report an error and stop the system (DEBUG ONLY)
 */
TM_PROTO_EXTERN void tfKernelError( char TM_FAR * functionName,
                                    char TM_FAR * errorMessage);

/*
 * Current task yields the CPU.
 */
TM_PROTO_EXTERN void tfKernelTaskYield(void);

/*
 *  Re-allocate the previously allocated block
 *  in userPtr, making the new block size bytes long.
 */
TM_PROTO_EXTERN void TM_FAR * tfRealloc( void TM_FAR * ptr,
                                         unsigned int  size );

#define tm_realloc(ptr, size) tfRealloc(ptr, size)

#ifdef TM_USE_SHEAP

TM_PROTO_EXTERN void                      tfMallocInit(void);
#define tm_malloc_init()                  tfMallocInit();
/* Allocate SIZE bytes of memory.  */
TM_PROTO_EXTERN void TM_FAR *             tfMalloc(unsigned int size);
/* Free a block allocated by `tfMalloc', `tfRealloc'.  */
TM_PROTO_EXTERN void                      tfFree(void TM_FAR * ptr);
#define tm_malloc(size)                   tfMalloc(size)
#define tm_free                           tfFree

#else /* !TM_USE_SHEAP */

#define tm_malloc(size)                   tfKernelMalloc(size)
#define tm_free                           tfKernelFree
#define tm_malloc_init()

#endif /* TM_USE_SHEAP */

TM_PROTO_EXTERN void tfMemCpy(       void TM_FAR * destination,
                               const void TM_FAR * source,
                                     unsigned      length );

TM_PROTO_EXTERN void tfMemSet( void TM_FAR * buffer,
                               int           fillCharacter,
                               unsigned      length );

/*
 * Finds characters in a buffer.
 * If nByte isn't found then NULL is returned.
 */

TM_PROTO_EXTERN void TM_FAR * tfMemChr( const void TM_FAR * pBuf,
                                              int           nByte,
                                              unsigned int  uCount );

/*
 * Compare buffer1 to buffer2 up to length bytes. Return TM_STRCMP_EQUAL
 * if they match, TM_STRCMP_LESS if string1 is less than string2,
 * TM_STRCMP_MORE otherwise.
 */
TM_PROTO_EXTERN int tfMemCmp( const void TM_FAR * bufPtr1,
                              const void TM_FAR * bufPtr2,
                                    unsigned int  length );

/*
 * Log a network error.
 */
TM_PROTO_EXTERN void  tfKernelWarning( char TM_FAR * functionName,
                                       char TM_FAR * errorMessage );

/*
 * Return the Kernel Task Id
 */
TM_PROTO_EXTERN ttUser32Bit tfKernelTaskId(void);

/*
 * Create an event structure for pend/post from an ISR
 */
TM_PROTO_EXTERN void tfKernelCreateEvent(ttUserGenericUnionPtr eventPtr);

/*
 * Wait on an Event from an ISR or a task.
 */
TM_PROTO_EXTERN void tfKernelPendEvent(ttUserGenericUnionPtr eventPtr);

/*
 * Resume task that is waiting on this event
 * CALLED FROM AN ISR
 */
TM_PROTO_EXTERN void tfKernelIsrPostEvent(ttUserGenericUnionPtr eventPtr);

/*
 * Resume task that is waiting on this event.
 * CALLED FROM A TASK.
 */
TM_PROTO_EXTERN void tfKernelTaskPostEvent(ttUserGenericUnionPtr eventPtr);


/*
 * Install an ISR handler (for Device Drivers)
 */
TM_PROTO_EXTERN void tfKernelInstallIsrHandler( ttUserIsrHandlerPtr funcPtr,
                                                ttUser32Bit         offSet );

/*
 * Simple heap malloc.
 * This call used by the TRECK stack only when
 *    1. TM_USE_SHEAP, and TM_SHEAP_SIZE are defined in trsystem.h,
 * or
 *    2. when it is called from tfKernelMalloc() and TM_SHEAP_SIZE is defined
 *       in trsystem.h.
 * SHOULD NEVER be called directly by a user application.
 */
TM_PROTO_EXTERN void TM_FAR *tfSheapMalloc(unsigned size);

/*
 * Simple heap free
 * This call used by the TRECK stack only when
 *    1. TM_USE_SHEAP, and TM_SHEAP_SIZE are defined in trsystem.h,
 * or
 *    2. when it is called from tfKernelFree() and TM_SHEAP_SIZE is defined
 *       in trsystem.h.
 * SHOULD NEVER be called directly by a user application.
 */
TM_PROTO_EXTERN void tfSheapFree(void TM_FAR * memoryBlockPtr);

/* Used to register a function to validate a PAP request */
TM_PROTO_EXTERN int tfPapRegisterAuthenticate(
                                   ttUserInterface           interfaceHandle,
                                   ttPapAuthenticateFunctPtr functPtr );

/* Used to register a function to validate a CHAP request */
TM_PROTO_EXTERN int tfChapRegisterAuthenticate(
                                   ttUserInterface            interfaceHandle,
                                   ttChapAuthenticateFunctPtr functPtr );
/*
 * DHCP User interface
 */

/*
 * Boot entry type. To store information collected from the BOOPT/DHCP
 * server.
 */
typedef struct tsUserBtEntry
{
/* 2nd phase BOOT Server (TFTP server) */
    ttUserIpAddress                   btuBootSIpAddress;
/* Domain name server (for DNS) */
    ttUserIpAddress                   btuDns1ServerIpAddress;
/* Second domain name server (for DNS) */
    ttUserIpAddress                   btuDns2ServerIpAddress;
/* Our (leased) IP address */
    ttUserIpAddress                   btuYiaddr;
/* Our subnet mask */
    ttUserIpAddress                   btuNetMask;
/* Default router */
    ttUserIpAddress                   btuDefRouter;
/* DHCP selected server IP address */
    ttUserIpAddress                   btuDhcpServerId;
/* Time stamp of DHCP request (Internal) */
    ttUser32Bit                       btuDhcpRequestTimeStamp;
/* DHCP Address lease time (internal) */
    ttUser32Bit                       btuDhcpLeaseTime;
/* DHCP T1 time (internal) */
    ttUser32Bit                       btuDhcpT1;
/* DHCP T2 time (internal) */
    ttUser32Bit                       btuDhcpT2;
/* Boot file size (in 512-bytes blocks) (for TFTP download) */
    unsigned short                    btuBootFileSize;
/* seconds since we started sending a BOOTP request/DHCP discover*/
    unsigned short                    btuSeconds;
    unsigned char                     btuFiller[3];
    unsigned char                     btuDhcpClientIdLength;
#ifndef TM_DHCP_CLIENTID_SIZE
#define TM_DHCP_CLIENTID_SIZE 16
#endif /* TM_DHCP_CLIENTID_SIZE */
    unsigned char                     btuDhcpClientIDPtr[
                                        ((TM_DHCP_CLIENTID_SIZE + 3) /4) * 4];
/* BOOTP or DHCP server host name array size */
#define TM_BOOTSNAME_SIZE             64
/* Domain name (64 bytes) (for DNS) */
    unsigned char                      btuDomainName[TM_BOOTSNAME_SIZE];
/* TFTP server name (64 bytes) (for TFTP download) */
    unsigned char                      btuBootSname[TM_BOOTSNAME_SIZE];
/* BOOTP or DHCP boot file name array size */
#define TM_BOOTFILENAME_SIZE          128
/* Boot file name (128 bytes) (for TFTP download) */
    unsigned char                      btuBootFileName[TM_BOOTFILENAME_SIZE];

#define NODE_GROUP_ID_LENGTH  6
#define FIPS_CODE_LENGTH      6
#define MAX_FIPS_CODES       10

/* Localisation information */
    unsigned short                btuRegionId;
    unsigned char                 btuNodeGroupId[NODE_GROUP_ID_LENGTH];
    unsigned char                 btuFipsCodeList[FIPS_CODE_LENGTH*MAX_FIPS_CODES];
    unsigned short                btuNumFIPSCodes;
    ttUserIpAddress               btuOOBConfigAddress;
    unsigned int                  btuSnmpTrapNo;
#define TM_LOCALE_ID_SIZE 12
#define TM_SERVER_ADDRESS_LENGTH_MAX            256
#define TM_SERVER_PORT_LENGTH_MAX               6
    unsigned char                 btuLocaleID[TM_LOCALE_ID_SIZE];
    unsigned short          btuLocaleIdLength;
    unsigned char                 btuServerAddress[TM_SERVER_ADDRESS_LENGTH_MAX];
    unsigned short                btuServerPort[TM_SERVER_PORT_LENGTH_MAX];
    unsigned long                  btuLanUpTime;
} ttUserBtEntry;

typedef ttUserBtEntry TM_FAR * ttUserBtEntryPtr;

/*
 * Notify function, called when a DHCP IP address has been obtained
 * (errorCode == TM_ENOERROR), or when an error occur either while
 * trying to obtain it (TM_ETIMEDOUT), or because the DHCP server
 * has cancelled our lease.
 */
typedef void (TM_CODE_FAR * ttUserDhcpNotifyFuncPtr) (
                        ttUserInterface     interfaceHandle,
                        int                 errorCode,
                        int                 userIndex );

#define TM_DHCP_NOTIFY_FUNC_NULL_PTR  (ttUserDhcpNotifyFuncPtr)0

/*
 * Flags bit of the flags field of tfDhcpUserSet(), or tfDhcpConfSet()
 */
#define TM_DHCPF_INIT_REBOOT          0x1 /* Start in INIT-REBOOT state */
#define TM_DHCPF_REQUESTED_IP_ADDRESS 0x2 /* Use requested IP address field */
#define TM_DHCPF_SUPPRESS_CLIENT_ID   0x4 /* Suppress Client ID option */

#define TM_DHCPF_FLAGS (   TM_DHCPF_INIT_REBOOT                         \
                         | TM_DHCPF_REQUESTED_IP_ADDRESS                \
                         | TM_DHCPF_SUPPRESS_CLIENT_ID )

/*
 * Set the DHCP initial state (TM_DHCP_INIT, or TM_DHCP_INITREBOOT) prior
 * to calling tfDhcpUserStart(). This call is optional.
 * Use this only:
 *  1. if you want to specify your own Client ID, or
 *  2. if you want to start in INIT-REBOOT state, or
 *  3. if you want to specify a requested IP address in INIT sate, or
 *  4. if you want to prevent the stack from using a CLIENT ID option.
 *
 * 1. If the TM_DHCPF_INITREBOOT bit is set in the flags field, the stack
 * will set DHCP in the INIT-REBOOT state. In that case, specify
 * the IP address, and Client ID option that was used in the previous lease.
 * If no Client ID option was used in the previously obtained lease, set
 * the Client ID option pointer to NULL, and set the
 * TM_DHCPF_SUPPRESS_CLIENT_ID bit in the flags field, to prevent the stack
 * from generating a CLIENT ID option.
 * 2. If the TM_DHCPF_INITREBOOT bit is not set in the flags field, the stack
 * will set DHCP in the INIT state. In that case, optionally specify
 * a requested IP address, and/or the CLIENT ID option, and/or suppress
 * the CLIENT ID option insertion by the stack.
 * If CLIENT ID pointer is null, and the TM_DHCPF_SUPPRESS_CLIENT bit is not
 * set in the flags field, the stack will pick a CLIENT ID for you, and insert
 * it in all messages. Note that the stack will pick a CLIENT ID that will
 * be the same across reboots provided that you use tfDhcpUserSet
 * with the same physical board, and same index.
 *
 * Index has to be between 0 and and tvMaxUserDhcpEntries - 1.
 * (tvMaxUserDhcpEntries can be set to a
 * value different from its default 0 value, with tfInitTreckOptions
 * with option name TM_OPTION_DHCP_MAX_ENTRIES).
 * In INITREBOOT state, make sure that you use the Client ID used in a
 * previous lease (if not suppressed). If you had let the stack pick its own,
 * make sure that you retrieve it in the structure returned by
 * tfDhcpUserGetBootEntry().
 */
TM_PROTO_EXTERN int tfDhcpUserSet (ttUserInterface interfaceHandle,
                                   int             indx,
                                   int             flags,
                                   ttUserIpAddress requestedIpAddress,
                                   unsigned char   TM_FAR * clientIdPtr,
                                   int             clientIdLength );

/*
 * Start sending DHCP request. index has to be between 0 and
 * and tvMaxUserDhcpEntries - 1. (tvMaxUserDhcpEntries can be
 * set to a value different from its default 0 value, with tfInitTreckOptions
 * with option name TM_OPTION_DHCP_MAX_ENTRIES).
 */
TM_PROTO_EXTERN int tfDhcpUserStart( ttUserInterface         interfaceHandle,
                                     int                     indx,
                                     ttUserDhcpNotifyFuncPtr dhcpNotifyFunc);

/*
 * Get the user DHCP boot entry where all the information gathered from
 * the DHCP server has been stored. (Result from a tfDhcpUserStart())
 * Returns a pointer only if we got a bound IP addres from the DHCP server.
 */
TM_PROTO_EXTERN ttUserBtEntryPtr tfDhcpUserGetBootEntry(
                                     ttUserInterface interfaceHandle,
                                     int             indx );

/*
 * Cancel DHCP request and/or DHCP lease.
 */
TM_PROTO_EXTERN int tfDhcpUserRelease( ttUserInterface    interfaceHandle,
                                       int                userIndex );

/*
 * Set the DHCP initial state (TM_DHCP_INIT, or TM_DHCP_INITREBOOT) prior
 * to calling tfOpenInterface/tfConfigInterface()). This call is optional
 * Use this only:
 *  1. if you want to specify your own Client ID, or
 *  2. if you want to start in INIT-REBOOT state, or
 *  3. if you want to specify a requested IP address in INIT sate, or
 *  4. if you want to prevent the stack from using a CLIENT ID option.
 *
 * 1. If the TM_DHCPF_INITREBOOT bit is set in the flags field, the stack
 * will set DHCP in the INIT-REBEBOOT state. In that case, specify
 * the IP address, and Client ID option that was used in the previous lease.
 * If no Client ID option was used in the previously obtained lease, set
 * the Client ID option pointer to NULL, and set the
 * TM_DHCPF_SUPPRESS_CLIENT_ID bit in the flags field, to prevent the stack
 * from generating a CLIENT ID option.
 * 2. If the TM_DHCPF_INITREBOOT bit is not set in the flags field, the stack
 * will set DHCP in the INIT state. In that case, optionally specify
 * a requested IP address, and/or the CLIENT ID option, and/or suppress
 * the CLIENT ID option insertion by the stack.
 * If CLIENT ID pointer is null, and the TM_DHCPF_SUPPRESS_CLIENT bit is not
 * set in the flags field, the stack will pick a CLIENT ID for you, and insert
 * it in all messages. Note that the stack will pick a CLIENT ID that will
 * be the same across reboots provided that you use tfDhcpConfSet()
 * with the same physical board, and same index.
 *
 * In INITREBOOT state, make sure that you use the Client ID used in a
 * previous lease (if not suppressed). If you had let the stack pick its own,
 * make sure that you retrieve it in the structure returned by
 * tfConfGetBootEntry().
 */
TM_PROTO_EXTERN int tfDhcpConfSet( ttUserInterface interfaceHandle,
                                   int             mHomeIndex,
                                   int             flags,
                                   ttUserIpAddress requestedIpAddress,
                                   unsigned char   TM_FAR * clientIdPtr,
                                   int             clientIdLength );

/*
 * Get the DHCP/BOOTP boot entry where all the information gathered from
 * the DHCP/BOOTP server has been stored. (Result from a tfConfigInterface()
 * with either flag TM_DEV_IP_BOOTP, or flag TM_DEV_IP_DHCP)
 * Returns a pointer only if we got a bound IP addres from the DHCP server,
 * or a valid response from the BOOTP server.
 */
TM_PROTO_EXTERN ttUserBtEntryPtr tfConfGetBootEntry(
                                            ttUserInterface interfaceHandle,
                                            unsigned char   multiHomeIndex );


/*
 * Ping interface
 */
/*
 * 1. ICMP seqno from 0 to 0x3FF inclusive are reserved for Treck PING API
 * 2. ICMP seqno from 0x400 to 0x1FFF inclusive are reserved for future TRECK
 *    usage
 * 3. ICMP seqno from 0x2000 to 0x2FFF inclusive are available for users
 *    not wanting to use the TRECK PING API, and wanting to write their own
 *    PING application, and not wanting to receive the rejected PING echo
 *    request messages that they sent.
 * 4. ICMP seqno beyond 0x3000 are reserved for users not wanting to use
 *    the TRECK PING API, and who want to write their own PING application,
 *    and who want to receive the rejected PING echo requests messages
 *    that they sent.
 */
#define TM_PING_SQN_RESERVED         0x1FFF
#define TM_PING_SQN_RECV_BAD_ICMP    0x3000

/*
 * Ping info Structure where statistics on the PING connection are kept.
 */
typedef struct tsPingInfo
{
/* Last round trip time computed */
    ttUser32Bit                  pgiLastRtt;
/* maximum round trip time */
    ttUser32Bit                  pgiMaxRtt;
/* minimum round trip time */
    ttUser32Bit                  pgiMinRtt;
/* average round trip time */
    ttUser32Bit                  pgiAvgRtt;
/* sum of all round trip time received so far (to compute average) */
    ttUser32Bit                  pgiSumRtt;
/* number of ping transmitted packets */
    ttUser32Bit                  pgiTransmitted;
/*
 * number of received echo replies packets (not including duplicated
 * packets)
 */
    ttUser32Bit                  pgiReceived;
/* Number of duplicated ping echo replies packets */
    ttUser32Bit                  pgiDuplicated;
/* Send Error code if any that occured */
    int                          pgiSendErrorCode;
/* Recv CB Error code if any that occured */
    int                          pgiRecvErrorCode;
} ttPingInfo;

/* Pointer to a ping info structure */
typedef ttPingInfo TM_FAR * ttPingInfoPtr;

/* Ping info function call back */
typedef  void  (TM_CODE_FAR * ttPingCBFuncPtr)(int pingSocketDescriptor);

/*
 * PING User API
 */

/*
 * Open a PING ICMP socket, start sending PING requests to remoteHostName,
 * and keep sending PING requests at every pingInterval seconds (which
 * defaults to 1 second if set to zero). Size of the ping request data is
 * pingDataLength (which defaults to 56 if set to zero).
 * If pingUserCBFuncPtr is non nil then this function is called upon
 * receiving a PING echo reply.
 * To stop the system from sending PING ICMP echo requests, the user
 * need to call tfPingClose(pingSocketDesc);
 * tfPingOpen returns a valid socket descriptor upon success,
 * TM_SOCKET_ERROR otherwise.
 */
TM_PROTO_EXTERN int tfPingOpenStart (
                                    char         TM_FAR * remoteHostName,
                                    int                   pingInterval,
                                    int                   pingDataLength,
                                    ttPingCBFuncPtr       pingUserCBFuncPtr );

/*
 * Get PING statistics in the ttPingInfo structure that pingInfoPtr
 * points to. pingSocketDesc should match the tfPingOpenStart return value.
 * pingInfoPtr should point to a ttPingInfo structure that is
 * allocated by the user.
 */
TM_PROTO_EXTERN int tfPingGetStatistics ( int           pingSocketDesc,
                                          ttPingInfoPtr pingInfoPtr );

/*
 * Stop sending PING requests to remoteHostName, and close pingSocketDesc.
 * pingSocketDesc should match the tfPingOpenStart() return value.
 */
TM_PROTO_EXTERN int tfPingClose (int pingSocketDesc);

/*
 * Functions and macros for the FTP and FTPD application program interface
 */

/*
 * File system flags. What the file system allows:
 */
#define TM_FS_CWD_FLAG    0x0001 /* supports change working directory */
#define TM_FS_SMNT_FLAG   0x0002 /* supports structure mount */
#define TM_FS_RETR_FLAG   0x0004 /* supports reading from a file */
#define TM_FS_STOR_FLAG   0x0008 /* supports writing to a file */
#define TM_FS_STORU_FLAG  0x0010 /* supports writing to a file with a
                                  * unique name
                                  */
#define TM_FS_APPEND_FLAG 0x0020 /* supports appending to a file */
#define TM_FS_RENAME_FLAG 0x0040 /* supports renaming of file name */
#define TM_FS_DELETE_FLAG 0x0080 /* supports renaming of file name */
#define TM_FS_RMD_FLAG    0x0100 /* supports removing directory */
#define TM_FS_MKD_FLAG    0x0200 /* supports making directory */
#define TM_FS_PWD_FLAG    0x0400 /* supports printing the working directory */
#define TM_FS_LIST_FLAG   0x0800 /* supports long listing of directory */
#define TM_FS_NLST_FLAG   0x1000 /* supports short listing of directory */
#define TM_FS_CRLF_FLAG   0x2000 /* end of line is <CR>,<LF> */
#define TM_FS_RECORD_FLAG 0x4000 /* Interpret FTP record structure */

/* All of the above flags ORed together */
#define TM_FS_ALLCMND_MASK 0x7FFF

/* Read, write, or append flag. Used when opening a file */
#define TM_FS_READ          0
#define TM_FS_WRITE         1
#define TM_FS_APPEND        2

/*
 * Type Asccii, or type Binary. Used when opening a file, and also when
 * giving an FTP TYPE command
 */
#define TM_TYPE_ASCII       0  /* Ascii (default) */
#define TM_TYPE_BINARY      2  /* Image */

/*
 * Structure stream, or structure record. Used when opening a file, and
 * also when giving an FTP STRU command
 */
#define TM_STRU_STREAM      0  /* File */
#define TM_STRU_RECORD      1  /* Record */
/*
 * Long listing of directory. Used when opening a directory, and also
 * to differentiate between FTP NLST and LIST commands.
 */
#define TM_DIR_SHORT    0
#define TM_DIR_LONG     1

/* Syntax error, command unrecognized */
#define TM_FTP_SYNTAXCMD        8500

/* Syntax error in parameters or arguments */
#define TM_FTP_SYNTAXARG        8501

/* Command not implemented */
#define TM_FTP_NOCMD            8502

/* Bad sequence of commands */
#define TM_FTP_BADCMDSEQ        8503

/* Command not implemented for that parameter */
#define TM_FTP_NOCMDPARAM       8504

/* Restart marker reply */
#define TM_FTP_RESTARTMARK      8110

/* Service ready in nnn minutes */
#define TM_FTP_SERVREADY        8120

/* Service not available, closing TELNET connection */
#define TM_FTP_SERVNAVAIL       8421

/* Data connection already open; transfer starting */
#define TM_FTP_XFERSTART        8125

/* Can't open data connection */
#define TM_FTP_DATAOPEN         8425

/* Connection trouble, closed; transfer aborted */
#define TM_FTP_XFERABOR         8426

/* Not logged in */
#define TM_FTP_NOTLOGIN         8530

/* User name okay, need password */
#define TM_FTP_NEEDPASS         8331

/* Need account for login */
#define TM_FTP_NEEDACCTLOGIN    8332

/* Need account for storing files */
#define TM_FTP_NEEDACCTFILE     8532

/* File status okay; about to open data connection */
#define TM_FTP_FILEOKAY         8150

/* Requested file action pending further information */
#define TM_FTP_FILEPEND         8350

/* Requested file action not taken: file unavailable */
#define TM_FTP_FILENAVAIL       8450

/* Requested action not taken: file unavailable */
#define TM_FTP_NAVAIL           8550

/* Requested action aborted: local error in processing */
#define TM_FTP_LOCALERR         8451

/* Requested action not taken: insufficient storage */
#define TM_FTP_NOSPACE          8452

/* Requested action not taken: exceeded storage */
#define TM_FTP_EXSPACE          8552

/* Requested action not taken: file name not allowed */
#define TM_FTP_FILENAME         8553

/* Start mail input; end with <CR><LF>.<CR><LF> */
#define TM_FTP_STARTMAIL        8354

/* Passvie mode flags, used for tfFtpTurnPasv() */
#define TM_FTP_PASSIVE_MODE_ON      1
#define TM_FTP_PASSIVE_MODE_OFF     0


/*
 * FTPD USER API
 */
/* Stop the FTP server */
TM_PROTO_EXTERN int tfFtpdUserStop(void);
/* Execute the FTP server (non blocking mode only) */
TM_PROTO_EXTERN int tfFtpdUserExecute(void);
/* Start the FTP server */
TM_PROTO_EXTERN int tfFtpdUserStart( int fileSystemFlags,
                                     int maxConnections,
                                     int maxBackLog,
                                     int idleTimeout,
                                     int blockingState );

/*
 * FTP USER API
 */
typedef void TM_FAR * ttUserFtpHandle;

/* Allocate and initialize a new session */
TM_PROTO_EXTERN ttUserFtpHandle tfFtpNewSession (int           fileSystemFlags,
                                                 int           blockingState,
                                                 char TM_FAR * fsUsernamePtr,
                                                 char TM_FAR * fsPasswordPtr);
/* Deallocate a session */
TM_PROTO_EXTERN int tfFtpFreeSession(ttUserFtpHandle ftpSessionPtr);

/*
 * PORT command. Turn on, or off the port usage. Default is on with FTP.
 * If onFlag is 1, turns on the FTP port usage. If onFlag is 0
 * turns it off.
 */
TM_PROTO_EXTERN int tfFtpTurnPort( ttUserFtpHandle ftpSessionPtr,
                                   int             onFlag );

/*
 * PASV command. Turn on, or off the pasv usage. Default is off with FTP.
 * If onFlag is 1, turns on the FTP port usage. If onFlag is 0
 * turns it off.
 */
TM_PROTO_EXTERN int tfFtpTurnPasv( ttUserFtpHandle ftpSessionPtr,
                                   int             onFlag );

/*
 * Close an FTP client socket, without sending a QUIT command. Useful in
 * case the connection failed, and hence the tfFtpQuit() could not be
 * executed, or tfFtpQuit() failed for any other reason.
 */
TM_PROTO_EXTERN int tfFtpClose(ttUserFtpHandle ftpSessionPtr);

/* Connect to an FTP server */
TM_PROTO_EXTERN int tfFtpConnect( ttUserFtpHandle ftpSessionPtr,
                                  char TM_FAR   * ipAddressPtr );

/* Login command */
TM_PROTO_EXTERN int tfFtpLogin( ttUserFtpHandle ftpsessionPtr,
                                char   TM_FAR * userNamePtr,
                                char   TM_FAR * passwordNamePtr,
                                char   TM_FAR * accountNamePtr );

/* CWD command */
TM_PROTO_EXTERN int tfFtpCwd( ttUserFtpHandle ftpSessionPtr,
                              char   TM_FAR * pathNamePtr );
/* CDUP command */
TM_PROTO_EXTERN int tfFtpCdup(ttUserFtpHandle ftpSessionPtr);

/* QUIT command */
TM_PROTO_EXTERN int tfFtpQuit(ttUserFtpHandle ftpSessionPtr);

/* SMNT (structure mount) command */
TM_PROTO_EXTERN int tfFtpSmnt( ttUserFtpHandle ftpSessionPtr,
                               char   TM_FAR * mountPathPtr );

/* REIN (reinitialize) command */
TM_PROTO_EXTERN int tfFtpRein(ttUserFtpHandle ftpSessionPtr);


/* PASV (passive) command */
TM_PROTO_EXTERN int tfFtpPasv( ttUserFtpHandle             ftpSessionPtr,
                               struct sockaddr_in TM_FAR * portAddrPtr );

/* TYPE command, type one of TM_ASCII, TM_BINARY */
TM_PROTO_EXTERN int tfFtpType( ttUserFtpHandle ftpSessionPtr,
                               int             type );
/* STRU command, structure one of TM_STRU_STREAM, TM_STRU_RECORD */
TM_PROTO_EXTERN int tfFtpStru( ttUserFtpHandle ftpSessionPtr,
                               int             structure );

/* RETR command */
TM_PROTO_EXTERN int tfFtpRetr( ttUserFtpHandle   ftpUserHandleA,
                               ttUserFtpHandle   ftpUserHandleB,
                               char TM_FAR *     fromFileNamePtr,
                               char TM_FAR *     toFileNamePtr  );

/* STOR command */
TM_PROTO_EXTERN int tfFtpStor( ttUserFtpHandle   ftpUserHandleA,
                               ttUserFtpHandle   ftpUserHandleB,
                               char TM_FAR *     fromFileNamePtr,
                               char TM_FAR *     toFileNamePtr  );
/* STOU command */
TM_PROTO_EXTERN int tfFtpStou ( ttUserFtpHandle  ftpUserHandleA,
                                ttUserFtpHandle  ftpUserHandleB,
                                char TM_FAR *    fromFileNamePtr,
                                char TM_FAR *    toFileNamePtr,
                                int              bufferSize );

/* APPE command */
TM_PROTO_EXTERN int tfFtpAppe( ttUserFtpHandle   ftpUserHandleA,
                               ttUserFtpHandle   ftpUserHandleB,
                               char TM_FAR *     fromFileNamePtr,
                               char TM_FAR *     toFileNamePtr  );

/* ALLO command */
TM_PROTO_EXTERN int tfFtpAllo( ttUserFtpHandle ftpSessionPtr,
                               ttUser32Bit     sizeBytes,
                               int             recordSizeBytes );

/* RNFR, RNTO command */
TM_PROTO_EXTERN int tfFtpRename( ttUserFtpHandle ftpSessionPtr,
                                 char   TM_FAR * fromNamePtr,
                                 char   TM_FAR * toNamePtr );

/* ABOR command */
TM_PROTO_EXTERN int tfFtpAbor(ttUserFtpHandle ftpSessionPtr);

/* DELE command */
TM_PROTO_EXTERN int tfFtpDele( ttUserFtpHandle ftpSessionPtr,
                               char   TM_FAR * pathNamePtr );

/* RMD command */
TM_PROTO_EXTERN int tfFtpRmd( ttUserFtpHandle ftpSessionPtr,
                              char   TM_FAR * directoryPathNamePtr );

/* MKD command */
TM_PROTO_EXTERN int tfFtpMkd( ttUserFtpHandle ftpSessionPtr,
                              char   TM_FAR * directoryPathNamePtr,
                              char   TM_FAR * bufferPtr,
                              int             bufferSize );

/* PWD command */
TM_PROTO_EXTERN int tfFtpPwd( ttUserFtpHandle ftpSessionPtr,
                              char   TM_FAR * bufferPtr,
                              int             bufferSize );

typedef int (TM_CODE_FAR * ttFtpCBFuncPtr)( ttUserFtpHandle ftpSessionPtr,
                                            char   TM_FAR * bufferPtr,
                                            int             bufferSize );
/*
 * LIST/NLST command. (*ftpDirCBFuncPtr)() called for each line of
 * directory entry
 */
TM_PROTO_EXTERN int tfFtpDirList( ttUserFtpHandle     ftpSessionPtr,
                                  char       TM_FAR * pathNamePtr,
                                  int                 directoryFlag,
                                  ttFtpCBFuncPtr      ftpDirCBFuncPtr );


/* SITE command */
TM_PROTO_EXTERN int tfFtpSite( ttUserFtpHandle ftpSessionPtr,
                               char   TM_FAR * sitePtr );

/* SYST command */
TM_PROTO_EXTERN int tfFtpSyst( ttUserFtpHandle ftpSessionPtr,
                               char   TM_FAR * bufferPtr,
                               int             bufferSize );

/* STAT command */
TM_PROTO_EXTERN int tfFtpStat( ttUserFtpHandle ftpSessionPtr,
                               char   TM_FAR * fileNamePtr,
                               char   TM_FAR * bufferPtr,
                               int             bufferSize );

/*
 * HELP command. (*ftpCBFuncPtr)() called for each help line.
 */
TM_PROTO_EXTERN int tfFtpHelp( ttUserFtpHandle ftpSessionPtr,
                               char   TM_FAR * commandPtr,
                               ttFtpCBFuncPtr  ftpCBFuncPtr );

/* MODE command */
TM_PROTO_EXTERN int tfFtpMode (ttUserFtpHandle ftpUserHandle, int mode);

/* NOOP command */
TM_PROTO_EXTERN int tfFtpNoop (ttUserFtpHandle ftpUserHandle);

/* Sets the incoming data port for FTP client operations */
TM_PROTO_EXTERN int tfFtpPort (ttUserFtpHandle ftpUserHandle,
                               ttUserIpPort    ftpPortNo);

/* Returns full reply text for most recent command */
TM_PROTO_EXTERN int tfFtpGetReplyText(ttUserFtpHandle ftpUserHandle,
                                      char TM_FAR *   replyStrPtr,
                                      int             replyStrLen);

/*
 * Execute and check on the status of the last FTP client command
 * (non blocking mode only)
 */
TM_PROTO_EXTERN int tfFtpUserExecute(ttUserFtpHandle ftpSessionPtr);

/*
 * TFTP Client User API
 */

/* TFTP return codes */
#define TM_TFTP_SUCCESS         (ttUser32Bit)  0
#define TM_TFTP_EXECUT          ((ttUser32Bit) -1)
#define TM_TFTP_TIMEOUT         ((ttUser32Bit) -2)
#define TM_TFTP_EBUF            ((ttUser32Bit) -3)
#define TM_TFTP_EINVAL          ((ttUser32Bit) -4)
#define TM_TFTP_ESOCK           ((ttUser32Bit) -5)
#define TM_TFTP_ERROR           ((ttUser32Bit) -6)
#define TM_TFTP_PROTOCOL_ERROR  ((ttUser32Bit) -7)

#define NDS_TRECK_TFTP_ALLOW_NO_ACK (0x01)

/* Initialize the TFTP client */
TM_PROTO_EXTERN void tfTftpInit(void);
/* Retrieve a file from the server */
TM_PROTO_EXTERN ttUser32Bit tfTftpGet( char            TM_FAR * filename,
                                       struct sockaddr TM_FAR * remoteAddr,
                                       char            TM_FAR * tftpbuf,
                                       ttUser32Bit              bufsize,
                                       unsigned short           mode,
                                       int                      blocking );

TM_PROTO_EXTERN ttUser32Bit ExtendedTftpGet(char TM_FAR *filename,
                                            struct sockaddr TM_FAR *remote_addr,
                                            char TM_FAR *tftpbuf,
                                            ttUser32Bit bufsize,
                                            unsigned short mode,
                                            int blocking,
                                            ttUser8Bit nds_flags);

/* Transmit a file to the server */
TM_PROTO_EXTERN ttUser32Bit tfTftpPut( char            TM_FAR * filename,
                                       struct sockaddr TM_FAR * remoteAddr,
                                       char            TM_FAR * tftpbuf,
                                       ttUser32Bit              bufsize,
                                       unsigned short           mode,
                                       int                      blocking );
/* Execute TFTP main loop iteration (non-blocking only) */
TM_PROTO_EXTERN ttUser32Bit tfTftpUserExecute(void);
/* Set timeout value for TFTP client */
TM_PROTO_EXTERN int tfTftpSetTimeout(int timeout, int retry);

/*
 * TFTP Server User API
 */
 /* Initialize the TFTP server */
TM_PROTO_EXTERN void tfTftpdInit(void);
/* Start the TFTP server */
TM_PROTO_EXTERN int tfTftpdUserStart( int maxConnections,
                                      int sendTimeout,
                                      int timeoutTime,
                                      int blockingState );
/* Stop the TFTP server */
TM_PROTO_EXTERN int tfTftpdUserStop(void);
/* Execute TFTP server main loop iteration (non-blocking only) */
TM_PROTO_EXTERN int tfTftpdUserExecute(void);

/*
 * File system interface API for FTP and FTPD
 */

TM_PROTO_EXTERN int tfFSUserAllowed(char TM_FAR *  userNamePtr);
TM_PROTO_EXTERN void TM_FAR * tfFSUserLogin( char TM_FAR * userNamePtr,
                                             char TM_FAR * passwordPtr );
TM_PROTO_EXTERN void tfFSUserLogout(void TM_FAR *  userDataPtr);
TM_PROTO_EXTERN int tfFSSystem(char TM_FAR * bufferPtr, int bufferSize);
TM_PROTO_EXTERN int tfFSStructureMount( void TM_FAR * userDataPtr,
                                        char TM_FAR * pathNamePtr );
TM_PROTO_EXTERN int tfFSRenameFile( void TM_FAR * userDataPtr,
                                    char TM_FAR * fromPathNamePtr,
                                    char TM_FAR * toPathNamePtr );
TM_PROTO_EXTERN int tfFSGetUniqueFileName( void TM_FAR * userDataPtr,
                                           char TM_FAR * bufferPtr,
                                           int           bufferSize );
TM_PROTO_EXTERN int tfFSDeleteFile( void TM_FAR * userDataPtr,
                                    char TM_FAR * pathNamePtr );

/*
 * flag      TM_FS_READ, TM_FS_WRITE, TM_FS_APPEND,
 * type      TM_TYPE_ASCII, TM_TYPE_BINARY,
 * structure TM_STRU_STREAM, TM_STRU_RECORD
 */
TM_PROTO_EXTERN void TM_FAR * tfFSOpenFile( void TM_FAR * userDataPtr,
                                            char TM_FAR * pathNamePtr,
                                            int           flag,
                                            int           type,
                                            int           structure );
TM_PROTO_EXTERN int tfFSReadFile( void TM_FAR * userDataPtr,
                                  void TM_FAR * fileDataPtr,
                                  char TM_FAR * bufferPtr,
                                  int           bytes );
TM_PROTO_EXTERN int tfFSReadFileRecord( void TM_FAR * userDataPtr,
                                        void TM_FAR * fileDataPtr,
                                        char TM_FAR * bufferPtr,
                                        int           bytes,
                                        int  TM_FAR * eorPtr );
TM_PROTO_EXTERN int tfFSWriteFile( void TM_FAR * userDataPtr,
                                   void TM_FAR * fileDataPtr,
                                   char TM_FAR * bufferPtr,
                                   int           bytes );
TM_PROTO_EXTERN int tfFSWriteFileRecord( void TM_FAR * userDataPtr,
                                         void TM_FAR * fileDataPtr,
                                         char TM_FAR * bufferPtr,
                                         int           bytes,
                                         int           eor );
TM_PROTO_EXTERN int tfFSCloseFile( void TM_FAR * userDataPtr,
                                   void TM_FAR * fileDataPtr );
/* Flag is either TM_DIR_SHORT or TM_DIR_LONG */
TM_PROTO_EXTERN void TM_FAR * tfFSOpenDir( void TM_FAR * userDataPtr,
                                           char TM_FAR * pathNamePtr,
                                           int           flag );
TM_PROTO_EXTERN void tfFSCloseDir( void TM_FAR * userDataPtr,
                                   void TM_FAR * dirDataPtr );
TM_PROTO_EXTERN int tfFSChangeDir( void TM_FAR * userDataPtr,
                                   char TM_FAR * pathNamePtr );
TM_PROTO_EXTERN int tfFSChangeParentDir(void TM_FAR * userDataPtr);
TM_PROTO_EXTERN int tfFSRemoveDir( void TM_FAR * userDataPtr,
                                   char TM_FAR * pathNamePtr );
TM_PROTO_EXTERN int tfFSMakeDir( void TM_FAR * userDataPtr,
                                 char TM_FAR * pathNamePtr,
                                 char TM_FAR * bufferPtr,
                                 int           bufferSize );
TM_PROTO_EXTERN int tfFSGetWorkingDir( void TM_FAR * userDataPtr,
                                       char TM_FAR * bufferPtr,
                                       int           bufferSize );
TM_PROTO_EXTERN int tfFSGetNextDirEntry( void TM_FAR * userDataPtr,
                                         void TM_FAR * dirDataPtr,
                                         char TM_FAR * bufferPtr,
                                         int           maxBytes );
/*
 * SNMP agent entry point
 */
TM_PROTO_EXTERN int tfSnmpdMain( int           blockingState,
                                 unsigned long timerInterval );


/*
 * TELNETD USER API
 */
/*
 * Telnet server flags. What options the user allows the telnet client
 * Used as flags in the telnetOptionsAllowed of tfTeldUserStart().
 */

#define TM_TELD_BINARY_ON 0x1
#define TM_TELD_ECHO_ON   0x2

/* TELNETD handle */
typedef void TM_FAR * ttUserTeldHandle;

/* Stop the TELNET server */
TM_PROTO_EXTERN int tfTeldUserStop(void);
/* Execute the TELNET server (non blocking mode only) */
TM_PROTO_EXTERN int tfTeldUserExecute(void);
/* Start the TELNET server */
TM_PROTO_EXTERN int tfTeldUserStart( int telnetOptionsAllowed,
                                     int maxConnections,
                                     int maxBackLog,
                                     int blockingState );
/*
 * Increase the default 300 seconds idle telnet server timeout. Should be
 * called after tfTeldUserStart() for the change to take effect.
 */
int tfTeldUserIdleTimeout(ttUser32Bit timeout);


/*
 * User give data to the telnet server to send to the telnet client.
 * If TM_TELD_SEND_EOL flag is set, indicates whether end of line has been
 * reached, and means that the telnet server need to send CR, LF in ascii
 * mode, or IAC, EOR in binary mode .
 * If TM_TELD_SEND_COMMAND flag is set, indicates that the user wants to send
 * an IAC command, rather than data, and that the IAC character should
 * not be mapped.
 * Returns TM_ENOERROR if the telnet server buffered the data,
 * TM_EWOULDBLOCK if there is no room for the data, or TM_ENOBUFS if
 * we failed to allocate a buffer.
 */
#define TM_TELD_SEND_EOL     0x01
#define TM_TELD_SEND_COMMAND 0x02
TM_PROTO_EXTERN int tfTeldUserSend( ttUserTeldHandle teldHandle,
                                    char TM_FAR *    teldSendBufPtr,
                                    int              teldBytes,
                                    int              flag );

/*
 * User forces the telnet server to close the specified telnet connection
 */
TM_PROTO_EXTERN int tfTeldUserClose( ttUserTeldHandle teldHandle );

/*
 * Called from the telnet server to let the user know that the specified
 * telnet client has established an new connection to the telnet server.
 */
TM_PROTO_EXTERN void tfTeldOpened( ttUserTeldHandle            teldHandle,
                                   struct sockaddr_in TM_FAR * sockAddrPtr );


/*
 * Called from the telnet server to give incoming data to the user
 * If eolFlag is set, then CR,LF, or CR,NUL has been received in ascii mode.
 * In binary mode, then IAC,EOR has been received.
 * Return TM_ENOERROR on success, TM_EWOULDBLOCK if the user has
 * no room for the data.
 */
TM_PROTO_EXTERN int tfTeldIncoming( ttUserTeldHandle teldHandle,
                                    char    TM_FAR * teldRecvBufPtr,
                                    int              teldBytes,
                                    int              eolFlag );
/*
 * Called from the telnet server to let the user know that
 * the telnet client has closed the specified telnet connection.
 */
TM_PROTO_EXTERN void tfTeldClosed(ttUserTeldHandle teldHandle);

/*
 * Returns the number of bytes currently in the TCP socket send queue for
 * this telnet session.
 */
TM_PROTO_EXTERN int tfTeldSendQueueBytes(ttUserTeldHandle teldHandle);

/*
 * Returns the total size of the TCP socket send queue for this telnet
 * session.
 */
TM_PROTO_EXTERN int tfTeldSendQueueSize(ttUserTeldHandle teldHandle);

/*
 * Treck Test API
 */

/*
 * Test type macros
 */
#define TM_TEST_UDP                (0)
#define TM_TEST_UDP_SEND           (1)
#define TM_TEST_UDP_RECV           (2)
#define TM_TEST_UDP_ECHO_CLIENT    (3)
#define TM_TEST_UDP_ECHO_SERVER    (4)

#define TM_TEST_TCP                (256)
#define TM_TEST_TCP_SEND           (257)
#define TM_TEST_TCP_RECV           (258)
#define TM_TEST_TCP_ECHO_CLIENT    (259)
#define TM_TEST_TCP_ECHO_SERVER    (260)
#define TM_TEST_TCP_CONNECT        (261)

#define TM_TEST_MISC               (512)
#define TM_TEST_LOCK               (513)

/* Test flags */
#define TM_TEST_FLAG_ZEROCOPY      (0x0001)
#define TM_TEST_FLAG_NONBLOCKING   (0x0002)
#define TM_TEST_FLAG_UDP_CONNECT   (0x0004)
#define TM_TEST_FLAG_UDP_CS_OFF    (0x0008)
#define TM_TEST_FLAG_TCP_NODELAY   (0x0010)
#define TM_TEST_FLAG_VALIDATE      (0x0020)
#define TM_TEST_FLAG_RANDOM        (0x0040)
#define TM_TEST_FLAG_FILL_DATA     (0x0080)

#define TM_TEST_VALID_FLAGS        (0x00FF)

typedef void TM_FAR * ttUserTestHandle;
typedef ttUserTestHandle TM_FAR * ttUserTestHandlePtr;

/*
 * Performs the specified test.  In blocking mode, returns when the test is
 * complete; in non-blocking mode, returns immediately, and the user should
 * call tfTestUserExecute with the returned test handle.
 */
TM_PROTO_EXTERN int tfTestTreck( int                 testType,
                                 char TM_FAR *       ipAddress,
                                 int                 portNumber,
                                 int                 dataSize,
                                 ttUser32Bit         testCount,
                                 ttUser32Bit         flags,
                                 ttUserTestHandlePtr testHandlePtr,
                                 void TM_FAR *       testParam );

TM_PROTO_EXTERN int tfTestUserExecute(ttUserTestHandle testSessionPtr);

/*
 * DNS Resolver User API
 */

/*
 * DNS error codes
 */

#define TM_DNS_ERROR_BASE   7000

/* Format error - The name server was unable to interpret the query */
#define TM_DNS_EFORMAT      (TM_DNS_ERROR_BASE + 1)


/*
 * Server Failure - The name server was unable to process this query due to a
 * problem with the name server.
 */
#define TM_DNS_ESERVER      (TM_DNS_ERROR_BASE + 2)

/*
 * Name Error - Meaningful only for responses from an authoritative name
 * server, this code signifies that the domain name referenced in the query
 * does not exist.
 */
#define TM_DNS_ENAME_ERROR  (TM_DNS_ERROR_BASE + 3)

/*
 * Not Implemented - The name server does not support the requested kind of
 * query.
 */
#define TM_DNS_ENOT_IMPLEM  (TM_DNS_ERROR_BASE + 4)

/*
 * Refused - The name server refuses to perform the specified operation for
 * policy reasons.  For example, a name server may not wish to provide the
 * information to the particular requester, or a name server may not wish to
 * perform a particular operation (e.g., zone transfer) for particular data.
 */
#define TM_DNS_EREFUSED     (TM_DNS_ERROR_BASE + 5)

/* Error codes 6-15 are reserver, per RFC */

/*
 * No answer received from name server (i.e., response packet received,
 * but it did not contain the answer to our query).
 */
#define TM_DNS_EANSWER      (TM_DNS_ERROR_BASE + 16)

/*
 * DNS request/reply cache is full.
 */
#define TM_DNS_ECACHE_FULL  (TM_DNS_ERROR_BASE + 17)


/*
 * DNS Option types
 */
#define TM_DNS_OPTION_CACHE_SIZE 0
#define TM_DNS_OPTION_RETRIES    1
#define TM_DNS_OPTION_TIMEOUT    2

/*
 * DNS Server numbers
 */
#define TM_DNS_PRI_SERVER 0
#define TM_DNS_SEC_SERVER 1

/* Initializes the resolver services; called once when the system is started */
TM_PROTO_EXTERN int tfDnsInit(int blockingMode);

/* Sets various options for the DNS resolver (cache size, timeouts, etc). */
TM_PROTO_EXTERN int tfDnsSetOption(int optionType, int optionValue);

/* Sets the primary or secondary name server address */
TM_PROTO_EXTERN int tfDnsSetServer(ttUserIpAddress serverIpAddr,
                                   int             serverNumber);

/* Returns the IP Address associated with the given hostname. */
TM_PROTO_EXTERN int tfDnsGetHostByName( const char TM_FAR * hostnameStr,
                                        ttUserIpAddressPtr  ipAddressPtr );

/* Returns the IP address associated with the given hostname.  */
TM_PROTO_EXTERN int tfDnsGetHostByAddr( ttUserIpAddress serverIpAddr,
                                        char TM_FAR *   hostnameStr,
                                        int             hostnameStrLength );

/* Returns the IP address of any additional mail server for this hostname */
TM_PROTO_EXTERN int tfDnsGetNextMailHost(
                                      const char TM_FAR *     hostnameStr,
                                      ttUserIpAddress         lastIpAddress,
                                      unsigned short          lastPref,
                                      ttUserIpAddressPtr      ipAddressPtr,
                                      unsigned short TM_FAR * mxPrefPtr );

/* Returns the IP address of the primary mail server for this hostname.  */
TM_PROTO_EXTERN int tfDnsGetMailHost( const char TM_FAR *      hostnameStr,
                                      ttUserIpAddressPtr       ipAddressPtr,
                                      unsigned short TM_FAR *  mxPrefPtr );

#ifdef TM_USE_AUTO_IP

/* AUTO IP address net mask */
#ifdef TM_LITTLE_ENDIAN
#define TM_IP_LOCAL_NETMASK        TM_UL(0x0000FFFF)
#else /* TM_BIG_ENDIAN */
#define TM_IP_LOCAL_NETMASK        TM_UL(0xFFFF0000)
#endif /* TM_LITTLE_ENDIAN */

/* Pick a random IP address in the AUTO IP range */
ttUserIpAddress tfAutoIPPickIpAddress (void);

/* Collision detection call back function */
typedef int (TM_CODE_FAR * ttArpChkCBFunc)(ttUserInterface    interfaceHandle,
                                           ttUserIpAddress    ipAddress,
                                           int                errorCode,
                                           ttUserGenericUnion cbParam);
#ifndef TM_MAX_PROBE
#define TM_MAX_PROBE      4
#endif /* TM_MAX_PROBE */
#ifndef TM_PROBE_INTERVAL
#define TM_PROBE_INTERVAL TM_UL(2000)
#endif /* TM_PROBE_INTERVAL */

/* Register for collision detection on a given IP address */
TM_PROTO_EXTERN int tfUseCollisionDetection (
                                          ttUserIpAddress    ipAddress,
                                          ttArpChkCBFunc     userCbFunc,
                                          ttUserGenericUnion userCbParamPtr );

/* Cancel collision detection on a given IP address */
TM_PROTO_EXTERN int tfCancelCollisionDetection ( ttUserIpAddress ipAddress );

/* Start collision detection on a given IP address */
TM_PROTO_EXTERN int tfUserStartArpSend ( ttUserInterface interfaceHandle,
                                         ttUserIpAddress ipAddress,
                                         int             numberArpProbes,
                                         ttUser32Bit     arpProbeInterval,
                                         ttUser32Bit     timeout );

#endif /* TM_USE_AUTO_IP */

TM_PROTO_EXTERN void TM_FAR * tfDeviceClearPointer(
                                          ttUserInterface interfaceHandle);

TM_PROTO_EXTERN void TM_FAR * tfDeviceGetPointer(
                                          ttUserInterface interfaceHandle);

TM_PROTO_EXTERN int tfDeviceStorePointer(ttUserInterface interfaceHandle,
                                         void TM_FAR   * deviceDriverPtr);

#ifdef TM_MULTIPLE_CONTEXT

TM_PROTO_EXTERN ttUserContext tfCreateTreckContext(void);

TM_PROTO_EXTERN ttUserContext tfGetCurrentContext (void);

TM_PROTO_EXTERN void tfSetCurrentContext(ttUserContext contextHandle);

#define tm_set_current_context(contextHandle)           \
                    tfSetCurrentContext(contextHandle)
#define tm_get_current_context(contextHandle)           \
                    contextHandle = tfGetCurrentContext()
#else  /* !TM_MULTIPLE_CONTEXT */

#define tm_set_current_context(contextHandle)
#define tm_get_current_context(contextHandle)

#endif /* TM_MULTIPLE_CONTEXT */

TM_PROTO_EXTERN void tfInitTreckMultipleContext(void);



/*
 * IP header compression entry point
 */
TM_PROTO_EXTERN int tfUseIpHdrComp(ttUserLinkLayer linkLayer);


/*
 * Mobile IP notification events
 */

/* Mobile IP is opened and the mobile node has left it's home subnet. */
#define TM_MIP_NOTIFY_OPEN   0

/* The mobile node has bound to either it's home agent or to a foreign agent. */
#define TM_MIP_NOTIFY_BOUND  1

/*
 * Mobile IP is closed, either due to a user request or because the node has
 * moved back to it's home subnet.
 */
#define TM_MIP_NOTIFY_CLOSE  2

/*
 * The mobile node is on a foreign subnet but couldn't obtain a valid
 * care-of address.
 */
#define TM_MIP_NOTIFY_NO_COA 3

#define TM_MIP_NOTIFY_UNREG  4

/*
 * Mobile IP foreign agent authentication return codes
 */

/*
 * Authentication information is not currently available and must be
 * acquired.
 */
#define TM_MIP_AUTH_WAIT 1

/*
 * An error occurred while retrieving authentication information.  Retry
 * registration without using foreign agent authentication.
 */
#define TM_MIP_AUTH_NONE 2

/*
 * An error occurred while retrieving authentication information.  Do not
 * try to re-register with this foreign agent.
 */
#define TM_MIP_AUTH_FAIL 3

/*
 *tfMipSetGetOption flags
 */
/* Set Mobile IP option. */
#define TM_MIP_SET_OPTION 0
/* Get Mobile IP option/status. */
#define TM_MIP_GET_OPTION 1


/*
 * tfMipConfig flags
 */

/* Mobile IP is being opened. */
#define TM_MIP_OPEN  0
/* Mobile IP is being closed. */
#define TM_MIP_CLOSE 1

/*
 * Errors returned from foreign agent
 */
/* reason unspecified */
#define TM_MIP_EUNSPEC_FA   64

/* administratively prohibited */
#define TM_MIP_EADMIN_FA    65

/* insufficient resources */
#define TM_MIP_ERESRC_FA    66

/* mobile node failed authentication */
#define TM_MIP_EMNAUTH _FA  67

/* home agent failed authentication */
#define TM_MIP_EHAAUTH _FA  68

/* requested Lifetime too long */
#define TM_MIP_ELIFETIME    69

/* poorly formed Request */
#define TM_MIP_EBADREQ_FA   70

/* poorly formed Reply */
#define TM_MIP_EBADREP      71

/* requested encapsulation unavailable */
#define TM_MIP_EENCUNAVAIL  72

/* requested Van Jacobson compression unavailable */
#define TM_MIP_EVJUNAVAIL   73

/* home network unreachable (ICMP error received) */
#define TM_MIP_ENETUNREACH  80

/* home agent host unreachable (ICMP error received) */
#define TM_MIP_EHOSTUNREACH 81

/* home agent port unreachable (ICMP error received) */
#define TM_MIP_EPORTUNREACH 82

/* home agent unreachable (other ICMP error received) */
#define TM_MIP_EUNREACH     88

/*
 * Errors returned from home agent
 */
/* reason unspecified */
#define TM_MIP_EUNSPEC_HA   128

/* administratively prohibited */
#define TM_MIP_EADMIN_HA    129

/* insufficient resources */
#define TM_MIP_ERESRC_HA    130

/* mobile node failed authentication */
#define TM_MIP_EMNAUTH_HA   131

/* foreign agent failed authentication */
#define TM_MIP_EFAAUTH_HA   132

/* registration Identification mismatch */
#define TM_MIP_EIDENT       133

/* poorly formed Request */
#define TM_MIP_EBADREQ_HA   134

/* too many simultaneous mobility bindings */
#define TM_MIP_EBINDINGS    135

/* unknown home agent address */
#define TM_MIP_EHAADDR      136

#define TM_MIP_OPTION_BASE 0x8000
/* Enable DHCP */
#define TM_MIP_OPT_DHCP_ENB       TM_MIP_OPTION_BASE
/* IP address of the node's home agent */
#define TM_MIP_HOME_AGENT         (TM_MIP_OPTION_BASE+1)
/* The mobile node's home IP address. */
#define TM_MIP_HOME_ADDR          (TM_MIP_OPTION_BASE+2)
/* The mobile node's home IP netmask. */
#define TM_MIP_HOME_NETMASK       (TM_MIP_OPTION_BASE+3)
/* Always attempt to use a co-located care-of address. */
#define TM_MIP_OPT_COLOCATE       (TM_MIP_OPTION_BASE+4)
/* Number of times to retry sending a registration request. */
#define TM_MIP_REG_RETRY          (TM_MIP_OPTION_BASE+5)
/* Minimum amount of time to wait before resending a registration request. */
#define TM_MIP_REG_TIMEOUT        (TM_MIP_OPTION_BASE+6)
/* Number of times to retry sending an agent solicitation. */
#define TM_MIP_AGT_DISC_RETRY     (TM_MIP_OPTION_BASE+7)
/* Amount of time (in secs) to wait before resending a agent solicitation. */
#define TM_MIP_AGT_DISC_TIMEOUT   (TM_MIP_OPTION_BASE+8)
/*
 * Number of times to retry sending an agent solicitation when rediscovering
 * an agent.
 */
#define TM_MIP_AGT_RDISC_RETRY    (TM_MIP_OPTION_BASE+9)
/*
 * Amount of time (in seconds) to wait before resending an agent solicitation
 * when rediscovering an agent.
 */
#define TM_MIP_AGT_RDISC_TIMEOUT  (TM_MIP_OPTION_BASE+10)
/*
 * A pointer to a function used for authenticating the mobile node to a
 * foreign node.
 */
#define TM_MIP_FA_AUTH_FUNC       (TM_MIP_OPTION_BASE+11)
/* The shared secret used to authenticate the mobile node to the home agent. */
#define TM_MIP_HA_SECRET          (TM_MIP_OPTION_BASE+12)
/*
 * Security Parameter Index.  An index identifying a security context between
 * a pair of nodes.
 */
#define TM_MIP_HA_SPI             (TM_MIP_OPTION_BASE+13)
/*
 * Use the Prefix-Length extension in Agent Advertisements for move
 * detection.
 */
#define TM_MIP_USE_PREFIX_LEN     (TM_MIP_OPTION_BASE+14)
/*
 * Request that the home agent tunnel any broadcast packets received on the
 * home network to the mobile node.
 */
#define TM_MIP_BCAST              (TM_MIP_OPTION_BASE+15)
/*
 * The amount of time, in seconds, to downward bias the Registration Lifetime
 * returned from the mobility agent.  This can be used to force Mobile IP to
 * re-register more frequently than required by the agent.
 */
#define TM_MIP_REG_LT_BIAS        (TM_MIP_OPTION_BASE+16)
/*
 * If the mobile node cannot register with a foreign agent, retry with the
 * home agent.
 */
#define TM_MIP_REG_RETRY_HA       (TM_MIP_OPTION_BASE+17)
/*
 * If the mobile node cannot register with the home agent, try to discover
 * the address of an additional home agent.
 */
#define TM_MIP_REG_RETRY_DISC     (TM_MIP_OPTION_BASE+18)
/* Default lifetime (in seconds) to request from the mobility agent. */
#define TM_MIP_DEF_REG_LIFETIME   (TM_MIP_OPTION_BASE+19)
/*
 * The current registration status of this mobile node (registration pending,
 * deregistered on home network, etc)
 */
#define TM_MIP_REG_STATUS         (TM_MIP_OPTION_BASE+20)

#define TM_MIP_LAST_OPTION        TM_MIP_REG_STATUS

/*
 * User registration status codes
 */

/* Deregistration pending on home subnet */
#define TM_MIP_DEREG_PENDING 0

/* Deregistered on home subnet */
#define TM_MIP_DEREG         1

/* Move detection pending */
#define TM_MIP_MOVE_PENDING  2

/* Registration pending on foreign subnet */
#define TM_MIP_REG_PENDING   3

/* Registered on foreign subnet */
#define TM_MIP_REG           4

/* Registration stopped/failed on foreign subnet */
#define TM_MIP_REG_STOPPED   5


/* Pointer to user's Mobile IP notification function */
typedef void (TM_CODE_FAR *ttUserMobileNotifyFuncPtr)(
                                    ttUserInterface interfaceHandle,
                                    ttUserIpAddress ipAddress,
                                    int             event,
                                    int             errorCode);


/* Pointer to user's Mobile IP authentication function */
typedef int (TM_CODE_FAR *ttUserMobileAuthFuncPtr)(
                                    ttUserInterface        interfaceHandle,
                                    ttUserIpAddress        ipAddress,
                                    char TM_FAR * TM_FAR * secretPtrPtr,
                                    int TM_FAR *           secretLen,
                                    ttUser32Bit TM_FAR *   secParamIndexPtr);



/* Enables the use of Mobile IP on the specified interface.  */
int tfUseMobileIp(ttUserInterface           interfaceHandle,
                  ttUserMobileNotifyFuncPtr notifyFuncPtr,
                  ttUser32Bit               flags);

int tfMobileIpReRegister(ttUserInterface interfaceHandle,
                         int             flags);

int tfMobileIpMoveDetect(ttUserInterface interfaceHandle);

int tfMobileIpMoveNotify(ttUserInterface interfaceHandle,
                         int             flags);


/* Enables the reception of encapsulated IP packets. */
void tfUseIpTunneling( void );


/*
 * NAT user API.
 * (All IP addresses and ports are in host byte order.)
 */

int tfNatConfig ( ttUserInterface interfaceHandle );

int tfNatUnConfig ( ttUserInterface interfaceHandle );

int tfNatConfigStatic ( ttUserInterface interfaceHandle,
                        ttUserIpAddress ipPublic,
                        ttUserIpAddress ipPrivate );

int tfNatConfigDynamic ( ttUserInterface interfaceHandle,
                         ttUserIpAddress ipPublic );

int tfNatConfigNapt ( ttUserInterface interfaceHandle,
                      ttUserIpAddress ipPublic,
                      ttUserIpPort    portPublicMin,
                      ttUserIpPort    portPublicMax );  /* inclusive */

int tfNatConfigInnerTcpServer ( ttUserInterface interfaceHandle,
                                ttUserIpAddress ipPublic,
                                ttUserIpAddress ipPrivate,
                                ttUserIpPort    portPublic,
                                ttUserIpPort    portPrivate );

int tfNatConfigInnerFtpServer ( ttUserInterface interfaceHandle,
                                ttUserIpAddress ipPublic,
                                ttUserIpAddress ipPrivate,
                                ttUserIpPort    portPublicMin,   /* for PASV */
                                ttUserIpPort    portPublicMax ); /* connects */

int tfNatConfigInnerUdpServer ( ttUserInterface interfaceHandle,
                                ttUserIpAddress ipPublic,
                                ttUserIpAddress ipPrivate,
                                ttUserIpPort    portPublic,
                                ttUserIpPort    portPrivate );

void tfNatConfigMaxEntries ( int maxentries );
void InitIpTaskErrno(void);
void IpSetLastError(int errorCode);



#ifdef TM_DEBUG_LOGGING
void tfNatDump ( ttUserInterface interfaceHandle );
#endif

/* User-specified function used to walk the debug/error/trace log, refer to
   tfWalkLog. Returns 0 to continue the walk, otherwise returns non-zero to
   terminate the walk. */
typedef int (*ttLogWalkFuncPtr)
    (int msgSeqNo, const char TM_FAR *pszLogMsg, ttUserGenericUnion genParam);

#ifdef __cplusplus
}
#endif

#endif /* _TRSOCKET_H_ */


