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
*  File Name           : coresal.h
*  Author              : Felix J
*  Originated          : 26 June 2007
*
*  Description         : This interface provides an abstraction over the
*                        BSD socket interface, inorder to provide more control
*                        for Core in future.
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
 */

/*
   Socket Abstraction Layer Header -
   This header has been defined for the following reasons,
    1)  Single Header for systems which have
        IP Stack in Middleware & CDI systems, where the
        IP Stack is in the OS (interface may vary
        depending upon the OS used)
    2)  Provide an abstraction for Verifier, iEngine & other internal
        Core components which use the coresock.h,
        independent of different IP Stacks.

    IMPORTANT !! - coresock.h & coresal.h should be in sync always.
*/

#ifndef CORESAL_H
#define CORESAL_H

#ifdef ENABLE_LP64_SUPPORT
#include "stdint.h"
#endif /* ENABLE_LP64_SUPPORT */

#define SAL_INVALID_SOCKET (-1)

typedef unsigned char  SAL_BYTE;
typedef unsigned short SAL_WORD;
#ifdef ENABLE_LP64_SUPPORT
typedef uint32_t  SAL_DWORD;
#else
typedef unsigned long  SAL_DWORD;
#endif /* ENABLE_LP64_SUPPORT */

typedef SAL_BYTE        *SAL_PFBYTE;
typedef int             *SAL_PFINT;
typedef SAL_WORD        *SAL_PFWORD;
typedef long            *SAL_PFLONG;
typedef SAL_DWORD       *SAL_PFDWORD;
typedef char            *SAL_PFCHAR;
typedef void            *SAL_PFVOID;
typedef const char      *SAL_PFCCHAR;
typedef const SAL_BYTE  *SAL_PFCBYTE;
typedef const void      *SAL_PFCVOID;

#define SAL_AF_INET  2
#define SAL_PF_INET  SAL_AF_INET
#define SAL_AF_INET6 28
#define SAL_PF_INET6 SAL_AF_INET6
#define SAL_IPPORT_RESERVEDSTART (int)600
#define SAL_IPPORT_RESERVED      (int)1024

/*
 * Option flags per-socket.
 */
#define SAL_SO_DEBUG               0x0001  /* turn on debugging info recording */
#define SAL_SO_ACCEPTCONN          0x0002  /* socket has had listen() */
#define SAL_SO_REUSEADDR           0x0004  /* allow local address reuse */
#define SAL_SO_KEEPALIVE           0x0008  /* keep connections alive */
#define SAL_SO_DONTROUTE           0x0010  /* just use interface addresses */
#define SAL_SO_BINDTODEVICE        0x0019  /* to allow socket binding to device*/
#define SAL_SO_BROADCAST           0x0020  /* permit sending of broadcast msgs */
#define SAL_SO_USELOOPBACK         0x0040  /* bypass hardware when possible */
#define SAL_SO_LINGER              0x0080  /* linger on close if data present */
#define SAL_SO_OOBINLINE           0x0100  /* leave received OOB data in line */
#define SAL_SO_REUSEPORT           0x0200  /* allow local address & port reuse */
#define SAL_SO_TIMESTAMP           0x0400  /* timestamp received dgram traffic */
#define SAL_SO_IPHDRINCL           0x0800  /* IP Header included on the socket */
#define SAL_SO_UNPACKEDDATA        0x4000  /* DSP only: user data is unpacked */

/* Added for compatibiltiy with previous RTIP stack */
#define SAL_SO_DELAYED_ACK         0x4001  /* delay sending ACK */
#define SAL_SO_REUSESOCK           0x4002  /* allow reuse of socket in wait state */

/*
 * Additional options, not kept in so_options.
 */
#define SAL_SO_SNDBUF              0x1001  /* send buffer size */
#define SAL_SO_RCVBUF              0x1002  /* receive buffer size */
#define SAL_SO_SNDLOWAT            0x1003  /* send low-water mark */
#define SAL_SO_RCVLOWAT            0x1004  /* receive low-water mark */
#define SAL_SO_SNDTIMEO            0x1005  /* send timeout */
#define SAL_SO_RCVTIMEO            0x1006  /* receive timeout */
#define SAL_SO_ERROR               0x1007  /* get error status and clear */
#define SAL_SO_TYPE                0x1008  /* get socket type */
#define SAL_TM_SO_SNDAPPEND        0x1009  /* send buffer copy threshold in bytes */
#define SAL_TM_SO_RCVCOPY          0x100A  /* recv buffer copy fraction */


/*
 * TCP Options.
 * options below 0x4000 are settable flags,
 * options 0x4000 and beyond, set values.
 */
/*
 * Turn ON/OFF disabling Nagle Algorithm (default OFF, Nagle algoritm
 * enabled: delay sending non full-size segments when it does not empty
 * the queue.)
 */
#define SAL_TCP_NODELAY            0x0001
/* 0x0002 is reserved */
/*
 * Turn ON/OFF non usage of push bit when send queue is emptied.
 * (Default OFF: Push bit set when send queue is emptied)
 */
#define SAL_TCP_NOPUSH             0x0004
/*
 * Make urgent pointer point to last byte of urgent data (RFC1122)
 * (Default on)
 */
#define SAL_TCP_STDURG             0x0008
/*
 * Set amount of time before a connection is broken once TCP starts
 * retransmission, or probing a zero window. 0 means use default value,
 * -1 means retransmit forever. If a positive value is specified, it may be
 * rounded up to the implementation's next retransmission time.
 * (Note set both a value and a flag.)
 */
#define SAL_TCP_MAXRT              0x0010
/* 0x0020 is reserved */

#define SAL_TCP_MAXSEG             0x4000 /* Set Maximum TCP segment */
/* Set keep alive timeout (default 7200 seconds) */
#define SAL_TCP_KEEPALIVE          0x4001

/*
 * Treck Extended
 */
/* Turn ON/OFF Selective Acknowledgements (default off) */
#define SAL_TM_TCP_SEL_ACK         0x0040
/* Turn ON/OFF Big Window Scaling (default off) */
#define SAL_TM_TCP_WND_SCALE       0x0080
/* Turn ON/OFF Time stamp (default off) */
#define SAL_TM_TCP_TS              0x0100
/* Turn ON/OFF Slow Start (default on) */
#define SAL_TM_TCP_SLOW_START      0x0200
/*
 * Set PUSH on every packet even when not emptying the send queue! Use
 * sparingly. TCP_NODELAY option is preferable to this option.
 * OL 8/27/01 change: Also preserve packet boundaries when sending data.
 *                    (See TM_TCP_PACKET flag below.)
 */
#define SAL_TM_TCP_PUSH_ALL        0x0400
/*
 * Preserve user packet boundary when sending data:
 * . Set PUSH on every packet even when not emptying the send queue.
 *   (TM_TCP_PUSH_ALL)
 * . Preserve packet boundaries even on retransmissions.
 */
#define SAL_TM_TCP_PACKET          0x0400
/* 0x0800, and beyond are reserved */

/* Set Delay Ack time (default 200ms) */
#define SAL_TM_TCP_DELAY_ACK       0x4002
/* Set Maximum number of retransmissions (default 12) */
#define SAL_TM_TCP_MAX_REXMIT      0x4003
/* Set keep alive interval probes (default 75 seconds) */
#define SAL_TM_TCP_KEEPALIVE_INTV  0x4004
/* Set keep alive probe count (default 8). */
#define SAL_TM_TCP_KEEPALIVE_CNT   0x4005
/*
 * Set amount of time to stay in FIN WAIT 2 when socket has been closed
 * (default 600 seconds).
 */
#define SAL_TM_TCP_FINWT2TIME      0x4006
/*
 * set TIME WAIT time
 * (Default 2*Maximum segment life time (2*30 seconds, or 60 seconds))
 */
#define SAL_TM_TCP_2MSLTIME        0x4007
/*
 * Set default retransmission timeout value in milliseconds
 * (default 3,000 milliseconds)
 */
#define SAL_TM_TCP_RTO_DEF         0x4008
/*
 * Set minimum retransmission timeout value in milliseconds
 * (default 100 milliseconds)
 */
#define SAL_TM_TCP_RTO_MIN         0x4009
/*
 * Set maximum retransmission timeout value in milliseconds
 * (default 64,000 milliseconds)
 */
#define SAL_TM_TCP_RTO_MAX         0x400A
/*
 * Set minimum zero window probe timeout value in milliseconds
 * (default 500 milliseconds)
 */
#define SAL_TM_TCP_PROBE_MIN       0x400B
/*
 * Set maximum zero window probe timeout value in milliseconds
 * (default 60,000 milliseconds)
 */
#define SAL_TM_TCP_PROBE_MAX       0x400C



/*
 * IP Options
 */
#define SAL_IPO_TTL                0x0001
#define SAL_IPO_TOS                0x0002
#define SAL_IPO_SRCADDR            0x0004
#define SAL_IPO_MULTICAST_TTL      0x0008
#define SAL_IPO_MULTICAST_IF       0x0010
#define SAL_IPO_ADD_MEMBERSHIP     0x0020
#define SAL_IPO_DROP_MEMBERSHIP    0x0040
#define SAL_IPO_HDRINCL            0x0080

/* IP TOS option values */
#define SAL_IPTOS_MINCOST          0x02
#define SAL_IPTOS_RELIABILITY      0x04
#define SAL_IPTOS_THROUGHPUT       0x08
#define SAL_IPTOS_LOWDELAY         0x10


/*
 * Protocol Numbers
 * (OLD BSD WAY)
 */
#define SAL_IP_PROTOIP        0
#define SAL_IP_PROTOICMP      1
#define SAL_IP_PROTOIGMP      2
#define SAL_IP_PROTOTCP       6
#define SAL_IP_PROTOUDP      17
#define SAL_IP_PROTORDP      46
#define SAL_IP_PROTOOSPF     89
#define SAL_IP_PROTOTPACKET 127

#define SAL_SOCK_STREAM     1              /* stream socket */
#define SAL_SOCK_DGRAM      2              /* datagram socket */
#define SAL_SOCK_RAW        3              /* raw-protocol interface */
#define SAL_SOCK_RDM        4              /* reliably-delivered message */
#define SAL_SOCK_SEQPACKET  5              /* sequenced packet stream */

#define SAL_INADDR_ANY      0x00000000UL


#define SAL_SOL_SOCKET             0x7fff  /* options for socket level */

#define SAL_MSG_OOB                0x0001  /* process out-of-band data */
#define SAL_MSG_PEEK               0x0002  /* peek at incoming message */
#define SAL_MSG_DONTROUTE          0x0004  /* send without using routing tables */
#define SAL_MSG_EOR                0x0008  /* data completes record */
#define SAL_MSG_TRUNC              0x0010  /* data discarded before delivery */
#define SAL_MSG_CTRUNC             0x0020  /* control data lost before delivery */
#define SAL_MSG_WAITALL            0x0040  /* wait for full request or error */
#define SAL_MSG_DONTWAIT           0x0080  /* this message should be nonblocking */
#define SAL_MSG_EOF                0x0100  /* data completes connection */
#define SAL_MSG_BROADCAST          0x0200  /* Broadcast Packet */
/* User send data or non TCP recv data is scattered: */
#define SAL_MSG_SCATTERED          0x0400  /* User send data is scattered */
#define SAL_MSG_IPHDRINCL          0x0800  /* IP header included in data */

#define SAL_MSG_MASK               0x0fff  /* Upper Nibble is reserved */

/* Call back function with parameters Socket descriptor, flags( type of
 * the operation for which call back has been called). */
typedef void (*SAL_USER_SOCKET_CB_FN_PTR)(int sock_fd,
                                          int flags);

/* ULive01115466
 *  Call back function with an extra parameter (event queue of App Task) to which the status will be posted.
 */
typedef void (*SAL_USER_SOCKET_CB_PARAM_FN_PTR)(int sock_fd,
                                          void *user_param_ptr,
                                          int flags);

/* Socket Callback flags */
#define SAL_CB_CONNECT_COMPLT            0x0001
#define SAL_CB_ACCEPT                    0x0002
#define SAL_CB_RECV                      0x0004
#define SAL_CB_RECV_OOB                  0x0008
#define SAL_CB_SEND_COMPLT               0x0010
#define SAL_CB_REMOTE_CLOSE              0x0020
#define SAL_CB_SOCKET_ERROR              0x0040
#define SAL_CB_RESET                     0x0080
#define SAL_CB_CLOSE_COMPLT              0x0100
#define SAL_CB_WRITE_READY               0x0200

#define SAL_FIONBIO         1L
#define SAL_FIONREAD        2L
#define SAL_FIONWRITE       3L
#define SAL_SIOCATMARK      4L

/* Error codes returned by sal_getlasterror() */
#define E_NOERROR         0
#define E_ADDRNOTAVAIL    1   /* endpoint address not available */
#define E_ADDRINUSE       2   /* address in use */
#define E_AFNOSUPPORT     3   /* family not supported */
#define E_ARPFULL         4   /* arp table full */
#define E_BADBAUD         5   /* invalid baud rate */
#define E_BADCOMMNUM      6   /* invalid comm port number */
#define E_BADDEVICE       7   /* invalid device type */
#define E_BADIFACE        8   /* invalid interface number */
#define E_BADMASK         9   /* invalid mask (ether must not be all fs) */
#define E_BADRESP        10   /* invalid ping response */
#define E_CONNREFUSED    11   /* endpoint refused connection */
#define E_DESTADDREQ     12   /* destination address is required */
#define E_DESTUNREACH    13   /* destination unreachable (ICMP) */
#define E_FAULT          14   /* invalid parameter (pointer is 0) */
#define E_IFACECLOSED    15   /* interface closed */
#define E_IFACEFULL      16   /* interface table full */
#define E_IFACEOPENFAIL  17   /* interface open failed */
#define E_INPROGRESS     18   /* operation (connect) is in progress */
                              /* (non-blocking mode) */
#define E_INVAL          19   /* invalid function call (parameter) */
#define E_ISCONN         20   /* socket is already connected */
#define E_MCASTFULL      21   /* multicast table full */
#define E_MCASTNOTFOUND  22   /* multicast address not found */
#define E_MFILE          23   /* out of ports */
#define E_NETDOWN        24   /* network is down (send failed) */
#define E_NETUNREACH     25   /* network unreachable (keepalive failed) */
#define E_NOPKTS         26   /* out of memory (packets) */
#define E_NOPROTOOPT     27   /* option parameter is invalid */
#define E_NOTCONN        28   /* socket is not connected */
#define E_NOTINITIALIZED 29   /* not initialized */
#define E_NOTSOCK        30   /* invalid socket descriptor */
#define E_NUMDEVICE      31   /* not enough devices */
#define E_OPNOTSUPPORT   32   /* socket type or specified operation not  */
                              /* supported for this function   */
#define E_OUTPUTFULL     33   /* send failed due to output list  */
                              /* being full   */
#define E_PROBEFAIL      34   /* could not determine device */
#define E_RENTRANT       35   /* non-reentrancy error */
#define E_RTNOTFOUND     36   /* routing table entry not found */
#define E_RTFULL         37   /* routing table full */
#define E_RSCINITFAIL    38   /* resource initialization failed */
#define E_SHUTDOWN       39   /* illegal operation due to socket shutdown */
#define E_TIMEDOUT       40   /* timeout */
#define E_TNOSUPPORT     41   /* type not supported (only SOCK_STREAM and */
                              /* SOCK_DGRAM are supported)   */
#define E_WOULDARP       42   /* send needs to ARP but ARP is disabled */
#define E_WOULDBLOCK     E_INPROGRESS  /* socket non-blocking but function */
                                       /* would block */
#define E_INTR           43   /*Interrupted system Call*/

#define E_PERM           50   /* Operation not permitted */
#define E_NOENT          51   /* No such file or directory */
#define E_IO             52   /* Input/output error */
#define E_NXIO           53   /* Device not configured */
#define E_BADF           54   /* Bad file descriptor */
#define E_ACCESS         55   /* Permission denied */
#define E_NODEV          56   /* Operation not supported by device */

/* DNS and database   */
#define E_HTABLEFULL     100  /* The global host table is full */
#define E_ENTRYNOTFOUND  101  /* The host table entry wasn't found */
#define E_TOOMANYSERVERS 102  /* For xn_set_server_list(). Means */
                              /* # of servers is greater than   */
                              /* CFG_MAX_DNS_SERVERS            */
#define E_NO_RECOVERY    103  /* DNS server returned error */
#define E_NAME_TOO_LONG  104  /* DNS name is too long */
#define E_TRYAGAIN       105  /* DNS call to socket function failed */
#define E_NODATA         106  /* data not available */
#define E_NORESPONSE     107  /* socket call within DNS failed; probably */
                              /* No response recieved from server   */
#define E_NOSERVERS      108  /* No server in server table */

/* MODEM CONTROL   */
#define E_MODEMNORING     109 /* No ring received in specified time */
#define E_MODEMSENDFAILED 110 /* sending char failed */
#define E_MODEMBADRESP    111 /* unexpected response from modem */

/* PPP   */
#define E_PPPFULL        200  /* PPP - table full  */
#define E_PPPNOTOPEN     201  /* PPP - not open for IP traffic (IPCP not open) */
#define E_PPPLINEDOWN    202  /* PPP - line not up */
#define E_PPPNOLINKHDR   203  /* PPP - link header missing */
#define E_PPPBADPKT      204  /* PPP - bad IP packet  */
#define E_PPPTIMEDOUT    205  /* PPP - LCP open timed out */
#define E_PPPNOTCLOSED   206  /* PPP - previous CLOSE not done */

/* SNMP   */
#define E_SNMPFOUND      300  /* SNMP - trap manager already in table */
#define E_SNMPFULL       301  /* SNMP - trap manager table full or */
                              /*        too many community names   */
#define E_SNMPNOTFOUND   302  /* SNMP - trap manager not found in table */
#define E_SNMPSEND       303  /* SNMP - sending the response to a request */
                              /*        failed   */
/* WEB   */
#define E_RTFSINITFAIL   400  /* WEB - RTFS - pc_memory_init failed */

/* DHCP   */
#define E_DHCPSERVNORESP   500 /* DHCP - DHCP server not responding */
#define E_DHCPSERVBADRESP  501 /* DHCP - Bad response from server (NI) */
#define E_DHCPSERVNOOFFER  502 /* DHCP - no DHCPOFFERS from server met */
                               /*        user's criteria   */
#define E_DHCPSERVNOACK    503 /* DHCP - acknowledgement not received (NI) */
#define E_DHCPSERVNOACKNAK 504 /* DHCP - nak not received (NI) */
#define E_DHCPOPNOTFOUND   505 /* DHCP - option not found in server */
                               /*        response   */
#define E_DHCPOPOVERFLOW   506 /* DHCP - size of option exceeds allocated */
                               /*        buffer   */
#define E_DHCPOPBADLEN     507 /* DHCP - bad length (NI) */
#define E_DHCPBADPARAM     508 /* DHCP - bad parmameter (NI) */

/* NFS SERVER   */
#define E_NFSEXPORTFOUND     600  /* NFS - entry already in export table  */
#define E_NFSEXPORTFULL      601  /* NFS - export table is full  */
                                  /*       (CFG_NS_EXPORT_DIRS)   */
#define E_NFSEXPORTNOTFOUND  602  /* NFS - entry not found export table  */
#define E_NFSNOBUFS          603  /* NFS - out of server structures (svcxprt */
                                  /*       or svc_buf (CFG_NSERVERS)   */
#define E_NFSNOPROC          604  /* NFS - out of procedure structures  */
                                  /*       (CFG_NUM_PROC)   */
#define E_NFSNOPROG          605  /* NFS - out of program structures  */
                                  /*       (CFG_NUM_PROGRAM)   */
#define E_NFSPMAPFULL        606  /* NFS - port map table full (CFG_MAX_PMAP)
*/
#define E_NFSREGERR          607  /* NFS - program register error */
#define E_NFSUSERFOUND       608  /* NFS - user already in unix user table  */
#define E_NFSUSERFULL        609  /* NFS - unix user table is full  */
                                  /*       (CFG_NS_UNIX_USERS)   */
#define E_NFSUSERNOTFOUND    610  /* NFS - user not found unix user table  */

/* SMTP and POP   */
#define E_SRVBADRESP         700  /* SMTP/POP3 server sent invalid response  */
                                  /* or error response   */
#define E_SRVDOWN            701  /* SMTP/POP3 server not responding */

/* TFTP   */
#define E_REQNOTSUPPORT      702  /* TFTP Server - requested from */
                                  /* client unrecognized or not     */
                                  /* supported (i.e. not            */
                                  /* Read request or Write request) */
#define E_BADREQ             703  /* TFTP Server - request */
                                  /* incorrectly formatted   */
#define E_MODENOTSUPPORT     704  /* TFTP Server - mode in request */
                                  /* was unsupported or unrecognized   */
#define E_IOERR              705  /* TFTP Server - file system */
                                  /* error   */
#define E_SENDFAILED         706  /* TFTP Server - send did not */
                                  /* send the requested number   */
                                  /* of bytes                    */
#define E_CLIERROR           707  /* TFTP Server - client sent */
                                  /* an error response   */
#define E_TFTPERROR          708  /* TFTP Client - TTFTPERROR */
                                  /* response received from   */
                                  /* server                   */
/* FILE I/O LAYER   */
#define E_FOPENFAILED        800  /* File open failed */
#define E_FREADFAILED        801  /* File read failed */
#define E_FWRITEFAILED       802  /* File write failed */

/* Socket Data Structures */
struct sal_un_in_addr
{
    union
    {
        struct
        {
            SAL_BYTE s_b1;
            SAL_BYTE s_b2;
            SAL_BYTE s_b3;
            SAL_BYTE s_b4;
        } s_un_b;
        struct
        {
            SAL_WORD s_w1;
            SAL_WORD s_w2;
        } s_un_w;

#ifdef _WINDOWS
        SAL_DWORD sal_s_addr;
#else
        SAL_DWORD s_addr; /* In Windows, s_addr has been #defined to ,... */
#endif
    } s_un;
};

/* Structure used to store an IPv4 address */
struct sal_in_addr
{

#ifdef _WINDOWS
        SAL_DWORD sal_s_addr;
#else
        SAL_DWORD s_addr;
#endif
        /* 32bit netid/hostid address in network byte order */
};


typedef struct sal_sockaddr
{
    SAL_BYTE    sa_len;         /* total length */
    SAL_BYTE    sa_family;      /* address family */
    char        sa_data[14];    /* actually longer; address value */
} sal_sockaddr;

typedef struct sal_sockaddr * SAL_PSOCKADDR;
typedef const struct sal_sockaddr * SAL_PCSOCKADDR;

#define SAL_SIN_ZERO_SIZE 8

typedef struct sal_sockaddr_in
{
    unsigned char          sin_len;    /* length of struct sockaddr_in */
    unsigned char          sin_family; /* AF_INET */
    unsigned short         sin_port;   /* 16bit Port Number in network byte order */
    SAL_DWORD              sin_addr;   /* 32bit netid/hostid in network byte order */
    char                   sin_zero[SAL_SIN_ZERO_SIZE];/* unused */
} sal_sockaddr_in;

typedef struct sal_sockaddr_in * SAL_PSOCKADDR_IN;


/* Joining or Leaving multicast group IP address */
struct sal_ip_mreq
{
    struct sal_in_addr imr_multiaddr; /* IPv4 Class D multicast address */
    struct sal_in_addr imr_interface; /* IPv4 address of local interface */
};

typedef struct sal_timeval
{
#ifdef ENABLE_LP64_SUPPORT
    int32_t tv_sec;
    int32_t tv_usec;
#else
    long tv_sec;
    long tv_usec;
#endif	
} sal_timeval;

typedef struct sal_timeval * SAL_PTIMEVAL;
typedef const struct sal_timeval * SAL_PCTIMEVAL;

/* Structure used for manipulating linger option */
typedef struct sal_linger
{
    int l_onoff;        /* option on/off */
    int l_linger;       /* linger time */
} SAL_LINGER;

typedef struct sal_linger * SAL_PLINGER;

#define SAL_CFG_DNS_NAME_LEN  100
#define SAL_CFG_MAX_HX_ADDRS  3
#define SAL_CFG_MAX_HX_ALIAS  1

/* format of host table, host cache and structure returned by gethostbyname() */
struct sal_hostentext
{
    SAL_PFCHAR  h_name;                         /* official name of host   */
    SAL_PFCHAR  h_aliases[SAL_CFG_MAX_HX_ALIAS];    /* alias list              */
    SAL_WORD    h_addrtype;                     /* host address type       */
    SAL_WORD    h_length;                       /* length of address       */
    SAL_PFCHAR  h_addr_list[SAL_CFG_MAX_HX_ADDRS];  /* list of addresses       */
    SAL_DWORD   h_ttl;                          /* Time to live for entry. */

    /* Host table part  */
    char                    sz_name[SAL_CFG_DNS_NAME_LEN + 1];
    struct sal_un_in_addr   ip_addr;
    char                    alias[SAL_CFG_DNS_NAME_LEN + 1];
};

#define h_addr  h_addr_list[0]

typedef struct sal_hostentext * SAL_PFHOSTENT;
typedef struct sal_hostentext SAL_HOSTENT;

#define sal_hostent sal_hostentext

extern SAL_PFHOSTENT sal_gethostbyname(SAL_PFCHAR name);

#ifdef ENABLE_LP64_SUPPORT
extern int sal_sethostbyname(SAL_PFCHAR domain_name,uint32_t ip_address);
#else
extern int sal_sethostbyname(SAL_PFCHAR domain_name,unsigned long ip_address);
#endif


#define SAL_FD_SETSIZE  64

/* Number of bits in a byte */
#define SAL_NBBY 8
#ifdef ENABLE_LP64_SUPPORT
typedef int32_t sal_fd_mask;
#else
typedef signed long sal_fd_mask;
#endif

#define SAL_NFDBITS (sizeof(sal_fd_mask) * SAL_NBBY)    /* bits per mask */

#ifndef sal_howmany
#define sal_howmany(x, y)   (((x) + ((y) - 1)) / (y))
#endif

/* following defines only made for integration of RTIP FD_SET struct with TRECK */
#define CFG_NUDPPORTS       4          /* must match define in core_3_0\rtip\code\xnconf.h */
#define CFG_NTCPPORTS       10          /* must match define in core_3_0\rtip\code\xnconf.h */
#define RTIP_FD_SETSIZE     (CFG_NTCPPORTS + CFG_NUDPPORTS)  /* move to xnconf.h later */

/**********************************************************
 The fd_set structure has been modified to cater for two
 different TCP/IP STACK implementations, RTIP and TRECK.
 The structure members MUST NOT be accessed directly.
 Use the FD_SET, FD_CLR, FD_ISSET and FD_ZERO macros.
***********************************************************/
typedef struct sal_fd_set
{
    /*** start of RTIP fd_set struct members ***/
    int num_sockets;
    int sockets[RTIP_FD_SETSIZE];
    /*** end of RTIP fd_set struct members ***/
    /*** start of TRECK fd_set struct members ***/
    sal_fd_mask fds_bits[sal_howmany(SAL_FD_SETSIZE, SAL_NFDBITS)];
    /*** end of TRECK fd_set struct members ***/
} sal_fd_set;

typedef struct sal_fd_set * SAL_PFDSET;

/* For CDI systems, we use TRECK IP Stack for PPP over PSTN
   and Linux IP Stack for Ethernet.
   This necessitates the updation of the SAL function pointers, either
   of treck or Linux, dynamically, which gives raise to this data structure
*/
typedef void (*SAL_FDSET)(int sal_sock_info, SAL_PFDSET fd);
typedef void (*SAL_FDCLR)(int sal_sock_info, SAL_PFDSET fd);
typedef int  (*SAL_FDISSET)(int sal_sock_info, SAL_PFDSET fd);
typedef void (*SAL_FDZERO)(SAL_PFDSET fd);

typedef SAL_WORD  (*SAL_HTONS)(SAL_WORD w);
typedef SAL_WORD  (*SAL_NTOHS)(SAL_WORD w);
typedef SAL_DWORD (*SAL_HTONL)(SAL_DWORD dw);
typedef SAL_DWORD (*SAL_NTOHL)(SAL_DWORD dw);

typedef int  (*SAL_GETLASTERROR)(void);
typedef void (*SAL_CLEARLASTERROR)(void);

/*CQ 875334 - [IPV6] Add IPV6 support to MHCORE*/

/*
 *Signature of the function is different
 *SAL_PSOCKADDR is get both IPV4 and IPV6 address 
 */
typedef int (*SAL_GETPEERNAME)(int sal_sock_info, SAL_PSOCKADDR peer_addr);

typedef int  (*SAL_GETSOCKNAME)(int sal_sock_info,
                                struct sal_sockaddr *my_address_ptr,
                                int *address_len_ptr);
typedef int  (*SAL_GETWAITINGBYTES)(int sock_desc);

typedef int (*SAL_GETSOCKETERROR)(int sal_sock_info);

typedef int (*SAL_CLOSESOCKET)(int sal_sock_info);
typedef int (*SAL_CREATE_SOCKET)(int family, int type, int protocol);
typedef int (*SAL_LISTEN)(int socketDescriptor, int backLog);
typedef int (*SAL_ACCEPT)(int listenSocketDescriptor,
                          SAL_PSOCKADDR peerAddressPtr,
                          SAL_PFINT addressLengthPtr);
typedef int (*SAL_CONNECT)(int sal_sock_info, SAL_PCSOCKADDR addr, int addrlen);
typedef int (*SAL_SEND)(int sal_sock_info, SAL_PFCCHAR buffer, int buflen, int flags);
typedef int (*SAL_RECV)(int sal_sock_info, SAL_PFCHAR buffer, int buflen, int flags);
typedef int (*SAL_IOCTLSOCKET)(int sal_sock_info, long command, unsigned long *argp);

typedef int (*SAL_SELECT)(int fd,
                          SAL_PFDSET f_read,
                          SAL_PFDSET f_write,
                          SAL_PFDSET fexception,
                          SAL_PCTIMEVAL timeout);

typedef int (*SAL_SENDTO)(int sal_sock_info,
                          SAL_PFCCHAR buffer,
                          int buflen,
                          int flags,
                          SAL_PCSOCKADDR to,
                          int tolen);

typedef int (*SAL_RECVFROM)(int sal_sock_info,
                            SAL_PFCHAR buffer,
                            int buflen,
                            int flags,
                            SAL_PSOCKADDR from,
                            SAL_PFINT fromlen);

typedef int (*SAL_SETSOCKOPT)(int sal_sock_info,
                              int level,
                              int option_name,
                              SAL_PFCCHAR option_value,
                              int optionlen);

typedef int (*SAL_GETSOCKOPT)(int sal_sock_info,
                              int level,
                              int option_name,
                              SAL_PFCCHAR option_value,
                              SAL_PFINT optionlen);

typedef int (*SAL_BIND)(int socketDescriptor,
                        SAL_PCSOCKADDR localAddressPtr,
                        int localAddressLength);

#ifdef ENABLE_LP64_SUPPORT
typedef uint32_t (*SAL_INET_ADDR)(char *ip_address_dotted_string_ptr);
#else
typedef unsigned long (*SAL_INET_ADDR)(char *ip_address_dotted_string_ptr);
#endif

typedef unsigned int (*SAL_INET_ATON)(char *address);
typedef char *(*SAL_INET_NTOA)(struct sal_in_addr in);


typedef int (*SAL_REGISTER_SOCKET_CB)(int sock_fd,
                                      SAL_USER_SOCKET_CB_FN_PTR sock_cb_fn_ptr,
                                      int flags);

typedef int (*SAL_UNREGISTER_SOCKET_CB)(int sock_fd,
                                        int flags);

typedef int (*SAL_ONE_TIME_SOCK_CB)(int sock_fd,
                                    SAL_USER_SOCKET_CB_FN_PTR sock_cb_fn_ptr);

typedef SAL_PFHOSTENT (*SAL_GETHOSTBYNAME)(SAL_PFCHAR name);

#ifdef ENABLE_LP64_SUPPORT
typedef int (*SAL_SETHOSTBYNAME)(SAL_PFCHAR domain_name,uint32_t ip_address);
#else
typedef int (*SAL_SETHOSTBYNAME)(SAL_PFCHAR domain_name,unsigned long ip_address);
#endif

typedef int (*SAL_REGISTER_SOCKET_CB_PARAM)(int sock_fd,
                                      SAL_USER_SOCKET_CB_PARAM_FN_PTR sock_cb_param_fn_ptr,
                                      void *user_param_ptr,
                                      int flags);

#ifdef ENABLE_IPV6_SUPPORT
/*Structures,macro and socket class for IPV6 */

#define SAL_AF_UNSPEC 0
        /*!<AF_UNSPEC used to get both IPV4 and IPV6 address */

/*IPV6 options */
#define  SAL_IPV6_V6ONLY  0x001A
        /*!<v6 only option has the value 26 */

#define SAL_IPPROTO_IPV6     41
        /*!<v6 level for setting the socket options */
#define IPV6_ADDR_LEN 16

/*Flags passed in the hint structure
 *SAL values are same as Linux values */
#define SAL_AI_PASSIVE 1
        /*!<Used by server to accept clients on any network address */
#define SAL_AI_V4MAPPED 8
        /*!<Used to get a IPV4 mapped IPV6 address */
#define SAL_AI_NUMERICHOST 4
        /*!<Supresses any potential network address lookup */
#define SAL_AI_ALL 16
        /*!<This returns IPV6 and IPV4 mapped IPV6 address
         * Used with SAL_AI_V4MAPPED
         */
/*Structure has these fields in union for alignment purpose */
typedef struct sal_in6_addr 
{
    union 
    {
        SAL_BYTE  _S6_u8[16];
        SAL_DWORD _S6_u32[4];
    } _S6_un;
}sal_in6_addr;

#ifndef s6_addr
#define s6_addr _S6_un._S6_u8
#endif

typedef unsigned int socklen_t; 

/*sockaddr structure for IPv6 */
typedef struct sal_sockaddr_in6
{
    unsigned char           sin6_len;       /*!< length of struct sockaddr_in6 */
    unsigned char           sin6_family;    /*!< AF_INET6 */
    unsigned short          sin6_port;      /*!< 16bit Port Number in network byte order */
    SAL_DWORD               sin6_flowinfo;  /*!< IPV6 traffic class and flow info */
    sal_in6_addr            sin6_addr;      /*!< 128bit netid/hostid address in network byte order */
    SAL_DWORD               sin6_scope_id;  /*!< set of interfaces for a scope */
} sal_sockaddr_in6;

typedef struct sal_sockaddr_in6 * SAL_PSOCKADDR_IN6;

#define SAL_SIN6_ZERO_SIZE 100
    /*! size of standard sockaddr_storage is 128,size of union:addr of sal_sockaddr_storage is 28 ;
     *  SAL_SIN6_ZERO_SIZE "100" is used for padding */

/*Union for both V4 and V6 structures */ 
typedef struct sal_sockaddr_storage
{
    union {
        struct sal_sockaddr_in      ipv4;
        struct sal_sockaddr_in6     ipv6;
        } addr;
    unsigned char sin6_zero[SAL_SIN6_ZERO_SIZE];
    
}sal_sockaddr_storage;

typedef struct sal_sockaddr_storage * SAL_PSOCKADDR_STORAGE;

#define ss_len      addr.ipv4.sin_len
#define ss_family   addr.ipv4.sin_family

/* Socket Data Structures 
   Addrinfo structure   */

typedef struct sal_addrinfo
{
    int                 ai_flags;       /*!< AI_XXX */
    int                 ai_family;      /*!< AF_XXX */
    int                 ai_socktype;    /*!< SOCK_XXX */
    int                 ai_protocol;    /*!< 0 or IPPROTO_XXX for IPV4 and IPV6 */
    unsigned int        ai_addrlen;     /*!< Length of ai_addr structure */
    SAL_PSOCKADDR       ai_addr;        /*!< IPV4 or IPV6 structure */
    char                *ai_canonname;  /*!< Canonical name for hostname */
    struct sal_addrinfo *ai_next;       /*!< next structure in linked list */
} sal_addrinfo ;

typedef struct sal_addrinfo * SAL_PADDRINFO;

/*hints parameter is not constant in SAL as in linux, as we need to map the flags from SAL to STD */
typedef int (*SAL_GETADDRINFO) (SAL_PFCCHAR hostname,SAL_PFCCHAR service,SAL_PADDRINFO hints,SAL_PADDRINFO *res);

typedef void (*SAL_FREEADDRINFO)(SAL_PADDRINFO src);

typedef SAL_PFCCHAR (*SAL_INET_NTOP) (int family,SAL_PFCVOID src,SAL_PFCHAR dst,SAL_DWORD size);

typedef int (*SAL_INET_PTON) (int family,SAL_PFCCHAR src,SAL_PFVOID dst);

extern int sal_getaddrinfo (SAL_PFCCHAR hostname,SAL_PFCCHAR service,SAL_PADDRINFO hints,SAL_PADDRINFO *res);

extern void sal_freeaddrinfo (SAL_PADDRINFO src);

extern SAL_PFCCHAR sal_inet_ntop(int family,SAL_PFCVOID src,SAL_PFCHAR dst,SAL_DWORD size);

extern int sal_inet_pton(int family,SAL_PFCCHAR src,SAL_PFVOID dst);
#endif
/* Socket class with additional fields for v6 */
typedef struct _sal_socket_if_class
{
    SAL_FDSET sal_fdset;
    SAL_FDCLR sal_fdclr;
    SAL_FDISSET sal_fdisset;
    SAL_FDZERO sal_fdzero;

    SAL_HTONS sal_htons;
    SAL_NTOHS sal_ntohs;
    SAL_HTONL sal_htonl;
    SAL_NTOHL sal_ntohl;

    SAL_GETLASTERROR sal_getlasterror;
    SAL_CLEARLASTERROR sal_clearlasterror;
    SAL_GETPEERNAME sal_getpeername;
    SAL_GETSOCKNAME sal_getsockname;
    SAL_GETWAITINGBYTES sal_getwaitingbytes;

    SAL_GETSOCKETERROR sal_getsocketerror;

    SAL_CLOSESOCKET sal_closesocket;
    SAL_CREATE_SOCKET sal_socket;
    SAL_LISTEN sal_listen;
    SAL_ACCEPT sal_accept;
    SAL_CONNECT sal_connect;
    SAL_SEND sal_send;
    SAL_RECV sal_recv;
    SAL_IOCTLSOCKET sal_ioctlsocket;

    SAL_SELECT sal_select;
    SAL_SENDTO sal_sendto;
    SAL_RECVFROM sal_recvfrom;

    SAL_SETSOCKOPT sal_setsockopt;
    SAL_GETSOCKOPT sal_getsockopt;
    SAL_BIND sal_bind;
    SAL_INET_ADDR sal_inet_addr;
    SAL_INET_ATON sal_inet_aton;
    SAL_INET_NTOA sal_inet_ntoa;
    SAL_REGISTER_SOCKET_CB sal_register_socket_cb;
    SAL_UNREGISTER_SOCKET_CB sal_unregister_socket_cb;
    SAL_ONE_TIME_SOCK_CB sal_one_time_sock_cb;
    SAL_GETHOSTBYNAME sal_gethostbyname;
    SAL_SETHOSTBYNAME sal_sethostbyname;
    SAL_REGISTER_SOCKET_CB_PARAM sal_register_socket_cb_param;
    #ifdef ENABLE_IPV6_SUPPORT
    SAL_GETADDRINFO sal_getaddrinfo;  /* IPV6 changes start*/
    SAL_FREEADDRINFO sal_freeaddrinfo;
    SAL_INET_NTOP sal_inet_ntop;
    SAL_INET_PTON sal_inet_pton;       /* IPV6 changes end */
    #endif  
}SAL_SOCKET_IF_CLASS;

typedef int SAL_SOCKET;

extern void sal_fdset(int sal_sock_info, SAL_PFDSET fd);
extern void sal_fdclr(int sal_sock_info, SAL_PFDSET fd);
extern int  sal_fdisset(int sal_sock_info, SAL_PFDSET fd);
extern void sal_fdzero(SAL_PFDSET fd);

extern SAL_WORD sal_htons(SAL_WORD w);
extern SAL_WORD sal_ntohs(SAL_WORD w);
extern SAL_DWORD sal_htonl(SAL_DWORD dw);
extern SAL_DWORD sal_ntohl(SAL_DWORD dw);

extern int sal_getlasterror(void);
extern void sal_clearlasterror(void);

/*Signature of the function is different 
 *SAL_PSOCKADDR is used for both V4 and V6 address
 */
extern int sal_getpeername(int sal_sock_info, SAL_PSOCKADDR peer_addr);

extern int sal_getsockname(int sal_sock_info,
                           struct sal_sockaddr *my_address_ptr,
                           int *address_len_ptr);

extern int sal_getwaitingbytes(int sock_desc);

extern int sal_getsocketerror(int sal_sock_info);

extern int sal_closesocket(int sal_sock_info);
extern int sal_socket(int family, int type, int protocol);
extern int sal_listen(int socketDescriptor, int backLog);
extern int sal_accept(int listenSocketDescriptor, SAL_PSOCKADDR peerAddressPtr, SAL_PFINT addressLengthPtr);
extern int sal_connect(int sal_sock_info, SAL_PCSOCKADDR addr, int addrlen);
extern int sal_send(int sal_sock_info, SAL_PFCCHAR buffer, int buflen, int flags);
extern int sal_recv(int sal_sock_info, SAL_PFCHAR buffer, int buflen, int flags);
extern int sal_ioctlsocket(int sal_sock_info, long command, unsigned long *argp);

/* NOTE: The fd parameter of select MUST be at least one greater
         than the maximum socket number being tested and <= FD_SETSIZE.
         e.g. if testing socket number 0, fd must be at least 1.
 */
extern int sal_select(int fd, SAL_PFDSET f_read, SAL_PFDSET f_write,
                      SAL_PFDSET fexception,  SAL_PCTIMEVAL timeout);

extern int sal_sendto(int sal_sock_info, SAL_PFCCHAR buffer, int buflen, int flags,
                      SAL_PCSOCKADDR to, int tolen);

/*
    The behaviour of this function is different to that documented
    in the Treck manuals. If the next datagram to be read is too long to
    fit in the supplied buffer, and MSG_PEEK is not set in the flags
    argument, then buflen bytes will be copied and the remaining bytes
    will be discarded. The function will return -1 and will set the
    socket error code to TM_EMSGSIZE as before.
*/
extern int sal_recvfrom(int sal_sock_info, SAL_PFCHAR buffer, int buflen, int flags,
                        SAL_PSOCKADDR from, SAL_PFINT fromlen);

extern int sal_setsockopt(int sal_sock_info, int level, int option_name,
                      SAL_PFCCHAR option_value, int optionlen);

extern int sal_getsockopt(int sal_sock_info, int level, int option_name,
                      SAL_PFCCHAR option_value, SAL_PFINT optionlen);

extern int sal_bind(int socketDescriptor,
                SAL_PCSOCKADDR localAddressPtr,
                int localAddressLength);

#ifdef ENABLE_LP64_SUPPORT
extern uint32_t sal_inet_addr(char *ip_address_dotted_string_ptr);
#else
extern unsigned long sal_inet_addr(char *ip_address_dotted_string_ptr);
#endif /* ENABLE_LP64_SUPPORT */
extern unsigned int sal_inet_aton(char *address);
extern char *sal_inet_ntoa(struct sal_in_addr in);

extern int sal_register_socket_if(SAL_SOCKET_IF_CLASS *socket_if_class);

/*
 * Used to register a function to call upon completion of any socket
 * event as set in flags.
 */
extern int sal_register_socket_cb(int sock_fd,
                                  SAL_USER_SOCKET_CB_FN_PTR sock_cb_fn_ptr,
                                  int flags);

/*
 * Used to unregister a callback function which was registered using
 * tfRegisterSocketCB function.
 */
extern int sal_unregister_socket_cb(int sock_fd,
                                    int flags);

/*
 * This function is used for registering the callback for performing reading
 * on the particular socket for only once. after that it will be unregistered.
 */
extern int sal_one_time_sock_cb(int sock_fd,
                                SAL_USER_SOCKET_CB_FN_PTR sock_cb_fn_ptr);

/* ULive01115466
 * Used to register a function to call upon completion of any socket
 * event as set in flags. sock_cb_param_fn_ptr is a user defined pointer,
 * and is passed with an extra parameter (event queue) by the call back function.
 */
extern int sal_register_socket_cb_param(int sock_fd,
                           SAL_USER_SOCKET_CB_PARAM_FN_PTR sock_cb_param_fn_ptr,
                           void *queue,
                           int flags);

/* End of Includes for sockcb.c */

int sal_lnx_register_socket_if(void);

int sal_treck_register_socket_if(void);

#endif /*#ifndef CORESAL_H */

