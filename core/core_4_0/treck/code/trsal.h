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
*  File Name           : trsal.h
*  Author              : Felix J
*  Originated          : 26 June 2007
*
*  Description         : This file is same as that of TRECK with sal or SAL
*                        replaced by treck or TRECK.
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

    IMPORTANT !! - Whenever there is a change in coresal.h,
                   the corresponding changes should be applied here as well
*/

#ifndef _TRSAL_H
#define _TRSAL_H

#if defined(ENABLE_GCC_COMPILATION) || defined(USE_TIMEVAL_FROM_TIME_H)
#include <time.h>
#endif

#define socket          treck_socket
#define listen          treck_listen
#define accept          treck_accept
#define connect         treck_connect
#define send            treck_send
#define recv            treck_recv
#define select          treck_select
#define sendto          treck_sendto
#define recvfrom        treck_recvfrom
#define setsockopt      treck_setsockopt
#define getsockopt      treck_getsockopt
#define bind            treck_bind
#define inet_addr       treck_inet_addr
#define gethostbyname   treck_gethostbyname
#define sethostbyname   treck_sethostbyname
#define closesocket     treck_closesocket
#define ioctlsocket     treck_ioctlsocket
#define IpGetLastError  treck_getlasterror
#define IpClearLastError treck_clearlasterror
#define GetSocketError   treck_getsocketerror
#define IpGetPeerName    treck_ipgetpeername
#define getpeername      treck_getpeername
#define getsockname      treck_getsockname
#define tfGetWaitingBytes   treck_getwaitingbytes
#define tfRegisterSocketCB  treck_register_socket_cb
#define tfUnRegisterSocketCB    treck_unregister_socket_cb
#define read_socket_CB          treck_one_time_sock_cb
#define inet_aton               treck_inet_aton
#define inet_ntoa               treck_inet_ntoa
#define tfRegisterSocketCBParam treck_register_socket_cb_param
#define shutdown                treck_shutdown


#define SOCKET        TRECK_SOCKET
#define SIN_ZERO_SIZE TRECK_SIN_ZERO_SIZE

#define CFG_DNS_NAME_LEN  TRECK_CFG_DNS_NAME_LEN
#define CFG_MAX_HX_ADDRS  TRECK_CFG_MAX_HX_ADDRS
#define CFG_MAX_HX_ALIAS  TRECK_CFG_MAX_HX_ALIAS

#define FD_SETSIZE  TRECK_FD_SETSIZE
#define NBBY        TRECK_NBBY

#define NFDBITS     TRECK_NFDBITS

#define howmany     treck_howmany

#define in_addr     treck_in_addr
#define un_in_addr  treck_un_in_addr
#define sockaddr   treck_sockaddr
#define sockaddr_in treck_sockaddr_in
#define ip_mreq     treck_ip_mreq
#define timeval     treck_timeval
#define linger      treck_linger
#define hostentext  treck_hostentext
#define hostent     treck_hostent
#define treck_hostent treck_hostentext
#define fd_set      treck_fd_set
#define fd_mask     treck_fd_mask

#define byte TRECK_BYTE
#define word TRECK_WORD
#define dword TRECK_DWORD

#define PFBYTE  TRECK_PFBYTE
#define PFINT   TRECK_PFINT
#define PFWORD  TRECK_PFWORD
#define PFLONG  TRECK_PFLONG
#define PFDWORD TRECK_PFDWORD
#define PFCHAR  TRECK_PFCHAR
#define PFVOID  TRECK_PFVOID
#define PFCCHAR TRECK_PFCCHAR
#define PFCBYTE TRECK_PFCBYTE
#define PFCVOID TRECK_PFCVOID

#define fdSet   treck_fdset
#define fdClr   treck_fdclr
#define fdIsset treck_fdisset
#define fdZero  treck_fdzero

#define htons  treck_htons
#define ntohs  treck_ntohs
#define htonl  treck_htonl
#define ntohl  treck_ntohl

#define AF_INET  TRECK_AF_INET
#define PF_INET  TRECK_PF_INET
#define AF_INET6 TRECK_AF_INET6
#define PF_INET6 TRECK_PF_INET6

#define TRECK_PF_INET  TRECK_AF_INET
#define TRECK_AF_INET  2
#define TRECK_PF_INET6 TRECK_AF_INET6
#define TRECK_AF_INET6 28


/*
 * Defined per BSD 4.4
 * Changing these values may affect operation through a firewall
 * If these values are changed, the stack should be recompiled to
 * reflect the change.
 *
 * It is provided here for BSD compatibility
 */
#define IPPORT_RESERVEDSTART TRECK_IPPORT_RESERVEDSTART
#define IPPORT_RESERVED      TRECK_IPPORT_RESERVED

#define TRECK_IPPORT_RESERVEDSTART (int)600
#define TRECK_IPPORT_RESERVED      (int)1024


/* Protocol Numbers - Old BSD way */
#define IP_PROTOIP       TRECK_IP_PROTOIP
#define IP_PROTOICMP     TRECK_IP_PROTOICMP
#define IP_PROTOIGMP     TRECK_IP_PROTOIGMP
#define IP_PROTOTCP      TRECK_IP_PROTOTCP
#define IP_PROTOUDP      TRECK_IP_PROTOUDP
#define IP_PROTORDP      TRECK_IP_PROTORDP
#define IP_PROTOOSPF     TRECK_IP_PROTOOSPF
#define IP_PROTOTPACKET  TRECK_IP_PROTOTPACKET


/*
 * Protocol Numbers
 * (OLD BSD WAY)
 */
#define TRECK_IP_PROTOIP        0
#define TRECK_IP_PROTOICMP      1
#define TRECK_IP_PROTOIGMP      2
#define TRECK_IP_PROTOTCP       6
#define TRECK_IP_PROTOUDP      17
#define TRECK_IP_PROTORDP      46
#define TRECK_IP_PROTOOSPF     89
#define TRECK_IP_PROTOTPACKET 127

/* Protocol Numbers - New BSD way */
#define IPPROTO_IP      TRECK_IPPROTO_IP
#define IPPROTO_ICMP    TRECK_IPPROTO_ICMP
#define IPPROTO_IGMP    TRECK_IPPROTO_IGMP
#define IPPROTO_TCP     TRECK_IPPROTO_TCP
#define IPPROTO_UDP     TRECK_IPPROTO_UDP
#define IPPROTO_RDP     TRECK_IPPROTO_RDP
#define IPPROTO_OSPF    TRECK_IPPROTO_OSPF
#define IPPROTO_TPACKET TRECK_IPPROTO_TPACKET

/*
 * Protocol Numbers
 * (New BSD way)
 */
#define TRECK_IPPROTO_IP          TRECK_IP_PROTOIP
#define TRECK_IPPROTO_ICMP        TRECK_IP_PROTOICMP
#define TRECK_IPPROTO_IGMP        TRECK_IP_PROTOIGMP
#define TRECK_IPPROTO_TCP         TRECK_IP_PROTOTCP
#define TRECK_IPPROTO_UDP         TRECK_IP_PROTOUDP
#define TRECK_IPPROTO_RDP         TRECK_IP_PROTORDP
#define TRECK_IPPROTO_OSPF        TRECK_IP_PROTOOSPF
#define TRECK_IPPROTO_TPACKET     TRECK_IP_PROTOTPACKET




#define SOCK_STREAM     TRECK_SOCK_STREAM /* stream socket */
#define SOCK_DGRAM      TRECK_SOCK_DGRAM  /* datagram socket */
#define SOCK_RAW        TRECK_SOCK_RAW    /* raw-protocol interface */
#ifndef STBS /*CQ1279810*/
#define SOCK_RDM        TRECK_SOCK_RDM    /* reliably-delivered message */
#define SOCK_SEQPACKET  TRECK_SOCK_SEQPACKET /* sequenced packet stream */
#endif

#define INADDR_ANY      TRECK_INADDR_ANY

#define TRECK_SOCK_STREAM     1              /* stream socket */
#define TRECK_SOCK_DGRAM      2              /* datagram socket */
#define TRECK_SOCK_RAW        3              /* raw-protocol interface */
#define TRECK_SOCK_RDM        4              /* reliably-delivered message */
#define TRECK_SOCK_SEQPACKET  5              /* sequenced packet stream */

#define TRECK_INADDR_ANY      0x00000000UL


/*
 * Option flags per-socket.
 */
#define SO_DEBUG               TRECK_SO_DEBUG  /* turn on debugging info recording */
#define SO_ACCEPTCONN          TRECK_SO_ACCEPTCONN  /* socket has had listen() */
#define SO_REUSEADDR           TRECK_SO_REUSEADDR  /* allow local address reuse */
#define SO_KEEPALIVE           TRECK_SO_KEEPALIVE  /* keep connections alive */
#define SO_DONTROUTE           TRECK_SO_DONTROUTE  /* just use interface addresses */
#define SO_BROADCAST           TRECK_SO_BROADCAST  /* permit sending of broadcast msgs */
#define SO_USELOOPBACK         TRECK_SO_USELOOPBACK  /* bypass hardware when possible */
#define SO_LINGER              TRECK_SO_LINGER  /* linger on close if data present */
#define SO_OOBINLINE           TRECK_SO_OOBINLINE  /* leave received OOB data in line */
#define SO_REUSEPORT           TRECK_SO_REUSEPORT  /* allow local address & port reuse */
#define SO_TIMESTAMP           TRECK_SO_TIMESTAMP  /* timestamp received dgram traffic */
#define SO_IPHDRINCL           TRECK_SO_IPHDRINCL  /* IP Header included on the socket */
#define SO_UNPACKEDDATA        TRECK_SO_UNPACKEDDATA  /* DSP only: user data is unpacked */

/* Added for compatibiltiy with previous RTIP stack */
#define SO_DELAYED_ACK         TRECK_SO_DELAYED_ACK  /* delay sending ACK */
#define SO_REUSESOCK           TRECK_SO_REUSESOCK  /* allow reuse of socket in wait state */

/*
 * Additional options, not kept in so_options.
 */
#define SO_SNDBUF              TRECK_SO_SNDBUF  /* send buffer size */
#define SO_RCVBUF              TRECK_SO_RCVBUF  /* receive buffer size */
#define SO_SNDLOWAT            TRECK_SO_SNDLOWAT  /* send low-water mark */
#define SO_RCVLOWAT            TRECK_SO_RCVLOWAT  /* receive low-water mark */
#define SO_SNDTIMEO            TRECK_SO_SNDTIMEO  /* send timeout */
#define SO_RCVTIMEO            TRECK_SO_RCVTIMEO  /* receive timeout */
#define SO_ERROR               TRECK_SO_ERROR  /* get error status and clear */
#define SO_TYPE                TRECK_SO_TYPE  /* get socket type */
#define TM_SO_SNDAPPEND        TRECK_TM_SO_SNDAPPEND  /* send buffer copy threshold in bytes */
#define TM_SO_RCVCOPY          TRECK_TM_SO_RCVCOPY  /* recv buffer copy fraction */



/*
 * Option flags per-socket.
 */
#define TRECK_SO_DEBUG               0x0001  /* turn on debugging info recording */
#define TRECK_SO_ACCEPTCONN          0x0002  /* socket has had listen() */
#define TRECK_SO_REUSEADDR           0x0004  /* allow local address reuse */
#define TRECK_SO_KEEPALIVE           0x0008  /* keep connections alive */
#define TRECK_SO_DONTROUTE           0x0010  /* just use interface addresses */
#define TRECK_SO_BROADCAST           0x0020  /* permit sending of broadcast msgs */
#define TRECK_SO_USELOOPBACK         0x0040  /* bypass hardware when possible */
#define TRECK_SO_LINGER              0x0080  /* linger on close if data present */
#define TRECK_SO_OOBINLINE           0x0100  /* leave received OOB data in line */
#define TRECK_SO_REUSEPORT           0x0200  /* allow local address & port reuse */
#define TRECK_SO_TIMESTAMP           0x0400  /* timestamp received dgram traffic */
#define TRECK_SO_IPHDRINCL           0x0800  /* IP Header included on the socket */
#define TRECK_SO_UNPACKEDDATA        0x4000  /* DSP only: user data is unpacked */

/* Added for compatibiltiy with previous RTIP stack */
#define TRECK_SO_DELAYED_ACK         0x4001  /* delay sending ACK */
#define TRECK_SO_REUSESOCK           0x4002  /* allow reuse of socket in wait state */

/*
 * Additional options, not kept in so_options.
 */
#define TRECK_SO_SNDBUF              0x1001  /* send buffer size */
#define TRECK_SO_RCVBUF              0x1002  /* receive buffer size */
#define TRECK_SO_SNDLOWAT            0x1003  /* send low-water mark */
#define TRECK_SO_RCVLOWAT            0x1004  /* receive low-water mark */
#define TRECK_SO_SNDTIMEO            0x1005  /* send timeout */
#define TRECK_SO_RCVTIMEO            0x1006  /* receive timeout */
#define TRECK_SO_ERROR               0x1007  /* get error status and clear */
#define TRECK_SO_TYPE                0x1008  /* get socket type */
#define TRECK_TM_SO_SNDAPPEND        0x1009  /* send buffer copy threshold in bytes */
#define TRECK_TM_SO_RCVCOPY          0x100A  /* recv buffer copy fraction */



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
#define TCP_NODELAY            TRECK_TCP_NODELAY
#define TCP_NOPUSH             TRECK_TCP_NOPUSH
#define TCP_STDURG             TRECK_TCP_STDURG
#define TCP_MAXRT              TRECK_TCP_MAXRT
#define TCP_MAXSEG             TRECK_TCP_MAXSEG /* Set Maximum TCP segment */
#define TCP_KEEPALIVE          TRECK_TCP_KEEPALIVE
#define TM_TCP_SEL_ACK         TRECK_TM_TCP_SEL_ACK
#define TM_TCP_WND_SCALE       TRECK_TM_TCP_WND_SCALE
#define TM_TCP_TS              TRECK_TM_TCP_TS
#define TM_TCP_SLOW_START      TRECK_TM_TCP_SLOW_START
#define TM_TCP_PUSH_ALL        TRECK_TM_TCP_PUSH_ALL
#define TM_TCP_PACKET          TRECK_TM_TCP_PACKET
#define TM_TCP_DELAY_ACK       TRECK_TM_TCP_DELAY_ACK
#define TM_TCP_MAX_REXMIT      TRECK_TM_TCP_MAX_REXMIT
#define TM_TCP_KEEPALIVE_INTV  TRECK_TM_TCP_KEEPALIVE_INTV
#define TM_TCP_KEEPALIVE_CNT   TRECK_TM_TCP_KEEPALIVE_CNT
#define TM_TCP_FINWT2TIME      TRECK_TM_TCP_FINWT2TIME
#define TM_TCP_2MSLTIME        TRECK_TM_TCP_2MSLTIME
#define TM_TCP_RTO_DEF         TRECK_TM_TCP_RTO_DEF
#define TM_TCP_RTO_MIN         TRECK_TM_TCP_RTO_MIN
#define TM_TCP_RTO_MAX         TRECK_TM_TCP_RTO_MAX
#define TM_TCP_PROBE_MIN       TRECK_TM_TCP_PROBE_MIN
#define TM_TCP_PROBE_MAX       TRECK_TM_TCP_PROBE_MAX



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
#define TRECK_TCP_NODELAY            0x0001
/* 0x0002 is reserved */
/*
 * Turn ON/OFF non usage of push bit when send queue is emptied.
 * (Default OFF: Push bit set when send queue is emptied)
 */
#define TRECK_TCP_NOPUSH             0x0004
/*
 * Make urgent pointer point to last byte of urgent data (RFC1122)
 * (Default on)
 */
#define TRECK_TCP_STDURG             0x0008
/*
 * Set amount of time before a connection is broken once TCP starts
 * retransmission, or probing a zero window. 0 means use default value,
 * -1 means retransmit forever. If a positive value is specified, it may be
 * rounded up to the implementation's next retransmission time.
 * (Note set both a value and a flag.)
 */
#define TRECK_TCP_MAXRT              0x0010
/* 0x0020 is reserved */

#define TRECK_TCP_MAXSEG             0x4000 /* Set Maximum TCP segment */
/* Set keep alive timeout (default 7200 seconds) */
#define TRECK_TCP_KEEPALIVE          0x4001

/*
 * Treck Extended
 */
/* Turn ON/OFF Selective Acknowledgements (default off) */
#define TRECK_TM_TCP_SEL_ACK         0x0040
/* Turn ON/OFF Big Window Scaling (default off) */
#define TRECK_TM_TCP_WND_SCALE       0x0080
/* Turn ON/OFF Time stamp (default off) */
#define TRECK_TM_TCP_TS              0x0100
/* Turn ON/OFF Slow Start (default on) */
#define TRECK_TM_TCP_SLOW_START      0x0200
/*
 * Set PUSH on every packet even when not emptying the send queue! Use
 * sparingly. TCP_NODELAY option is preferable to this option.
 * OL 8/27/01 change: Also preserve packet boundaries when sending data.
 *                    (See TM_TCP_PACKET flag below.)
 */
#define TRECK_TM_TCP_PUSH_ALL        0x0400
/*
 * Preserve user packet boundary when sending data:
 * . Set PUSH on every packet even when not emptying the send queue.
 *   (TM_TCP_PUSH_ALL)
 * . Preserve packet boundaries even on retransmissions.
 */
#define TRECK_TM_TCP_PACKET          0x0400
/* 0x0800, and beyond are reserved */

/* Set Delay Ack time (default 200ms) */
#define TRECK_TM_TCP_DELAY_ACK       0x4002
/* Set Maximum number of retransmissions (default 12) */
#define TRECK_TM_TCP_MAX_REXMIT      0x4003
/* Set keep alive interval probes (default 75 seconds) */
#define TRECK_TM_TCP_KEEPALIVE_INTV  0x4004
/* Set keep alive probe count (default 8). */
#define TRECK_TM_TCP_KEEPALIVE_CNT   0x4005
/*
 * Set amount of time to stay in FIN WAIT 2 when socket has been closed
 * (default 600 seconds).
 */
#define TRECK_TM_TCP_FINWT2TIME      0x4006
/*
 * set TIME WAIT time
 * (Default 2*Maximum segment life time (2*30 seconds, or 60 seconds))
 */
#define TRECK_TM_TCP_2MSLTIME        0x4007
/*
 * Set default retransmission timeout value in milliseconds
 * (default 3,000 milliseconds)
 */
#define TRECK_TM_TCP_RTO_DEF         0x4008
/*
 * Set minimum retransmission timeout value in milliseconds
 * (default 100 milliseconds)
 */
#define TRECK_TM_TCP_RTO_MIN         0x4009
/*
 * Set maximum retransmission timeout value in milliseconds
 * (default 64,000 milliseconds)
 */
#define TRECK_TM_TCP_RTO_MAX         0x400A
/*
 * Set minimum zero window probe timeout value in milliseconds
 * (default 500 milliseconds)
 */
#define TRECK_TM_TCP_PROBE_MIN       0x400B
/*
 * Set maximum zero window probe timeout value in milliseconds
 * (default 60,000 milliseconds)
 */
#define TRECK_TM_TCP_PROBE_MAX       0x400C



/*
 * IP Options
 */
#define IPO_TTL                TRECK_IPO_TTL
#define IPO_TOS                TRECK_IPO_TOS
#define IPO_SRCADDR            TRECK_IPO_SRCADDR
#define IPO_MULTICAST_TTL      TRECK_IPO_MULTICAST_TTL
#define IPO_MULTICAST_IF       TRECK_IPO_MULTICAST_IF
#define IPO_ADD_MEMBERSHIP     TRECK_IPO_ADD_MEMBERSHIP
#define IPO_DROP_MEMBERSHIP    TRECK_IPO_DROP_MEMBERSHIP
#define IPO_HDRINCL            TRECK_IPO_HDRINCL

#define IP_TTL                 TRECK_IP_TTL
#define IP_TOS                 TRECK_IP_TOS
#define IP_MULTICAST_TTL       TRECK_IP_MULTICAST_TTL
#define IP_MULTICAST_IF        TRECK_IP_MULTICAST_IF
#define IP_HDRINCL             TRECK_IP_HDRINCL

/* IP TOS option values */
#define IPTOS_MINCOST          TRECK_IPTOS_MINCOST
#define IPTOS_RELIABILITY      TRECK_IPTOS_RELIABILITY
#define IPTOS_THROUGHPUT       TRECK_IPTOS_THROUGHPUT
#define IPTOS_LOWDELAY         TRECK_IPTOS_LOWDELAY

#define MSG_OOB                TRECK_MSG_OOB        /* process out-of-band data */
#define MSG_PEEK               TRECK_MSG_PEEK       /* peek at incoming message */
#define MSG_DONTROUTE          TRECK_MSG_DONTROUTE  /* send without using routing tables */
#define MSG_EOR                TRECK_MSG_EOR        /* data completes record */
#define MSG_TRUNC              TRECK_MSG_TRUNC      /* data discarded before delivery */
#define MSG_CTRUNC             TRECK_MSG_CTRUNC     /* control data lost before delivery */
#define MSG_WAITALL            TRECK_MSG_WAITALL    /* wait for full request or error */
#define MSG_DONTWAIT           TRECK_MSG_DONTWAIT   /* this message should be nonblocking */
#define MSG_EOF                TRECK_MSG_EOF        /* data completes connection */
#define MSG_BROADCAST          TRECK_MSG_BROADCAST  /* Broadcast Packet */
/* User send data or non TCP recv data is scattered: */
#define MSG_SCATTERED          TRECK_MSG_SCATTERED   /* User send data is scattered */
#define MSG_IPHDRINCL          TRECK_MSG_IPHDRINCL   /* IP header included in data */

#define MSG_MASK               TRECK_MSG_MASK        /* Upper Nibble is reserved */




/*
 * IP Options
 */
#define TRECK_IPO_TTL                0x0001
#define TRECK_IPO_TOS                0x0002
#define TRECK_IPO_SRCADDR            0x0004
#define TRECK_IPO_MULTICAST_TTL      0x0008
#define TRECK_IPO_MULTICAST_IF       0x0010
#define TRECK_IPO_ADD_MEMBERSHIP     0x0020
#define TRECK_IPO_DROP_MEMBERSHIP    0x0040
#define TRECK_IPO_HDRINCL            0x0080

#define TRECK_IP_TTL                 TRECK_IPO_TTL
#define TRECK_IP_TOS                 TRECK_IPO_TOS
#define TRECK_IP_MULTICAST_TTL       TRECK_IPO_MULTICAST_TTL
#define TRECK_IP_MULTICAST_IF        TRECK_IPO_MULTICAST_IF
#define TRECK_IP_HDRINCL             TRECK_IPO_HDRINCL

/* IP TOS option values */
#define TRECK_IPTOS_MINCOST          0x02
#define TRECK_IPTOS_RELIABILITY      0x04
#define TRECK_IPTOS_THROUGHPUT       0x08
#define TRECK_IPTOS_LOWDELAY         0x10

#define TRECK_MSG_OOB                0x0001  /* process out-of-band data */
#define TRECK_MSG_PEEK               0x0002  /* peek at incoming message */
#define TRECK_MSG_DONTROUTE          0x0004  /* send without using routing tables */
#define TRECK_MSG_EOR                0x0008  /* data completes record */
#define TRECK_MSG_TRUNC              0x0010  /* data discarded before delivery */
#define TRECK_MSG_CTRUNC             0x0020  /* control data lost before delivery */
#define TRECK_MSG_WAITALL            0x0040  /* wait for full request or error */
#define TRECK_MSG_DONTWAIT           0x0080  /* this message should be nonblocking */
#define TRECK_MSG_EOF                0x0100  /* data completes connection */
#define TRECK_MSG_BROADCAST          0x0200  /* Broadcast Packet */
/* User send data or non TCP recv data is scattered: */
#define TRECK_MSG_SCATTERED          0x0400  /* User send data is scattered */
#define TRECK_MSG_IPHDRINCL          0x0800  /* IP header included in data */

#define TRECK_MSG_MASK               0x0fff  /* Upper Nibble is reserved */

/* Socket call back function flags */
#define TM_CB_CONNECT_COMPLT            TRECK_CB_CONNECT_COMPLT
#define TM_CB_ACCEPT                    TRECK_CB_ACCEPT
#define TM_CB_RECV                      TRECK_CB_RECV
#define TM_CB_RECV_OOB                  TRECK_CB_RECV_OOB
#define TM_CB_SEND_COMPLT               TRECK_CB_SEND_COMPLT
#define TM_CB_REMOTE_CLOSE              TRECK_CB_REMOTE_CLOSE
#define TM_CB_SOCKET_ERROR              TRECK_CB_SOCKET_ERROR
#define TM_CB_RESET                     TRECK_CB_RESET
#define TM_CB_CLOSE_COMPLT              TRECK_CB_CLOSE_COMPLT
#define TM_CB_WRITE_READY               TRECK_CB_WRITE_READY

/* ioctlsocket command parameter values */
#define FIONBIO         TRECK_FIONBIO
#define FIONREAD        TRECK_FIONREAD
#define FIONWRITE       TRECK_FIONWRITE
#define SIOCATMARK      TRECK_SIOCATMARK

#define INVALID_SOCKET TRECK_INVALID_SOCKET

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

    IMPORTANT !! - Whenever there is a change in treck.h,
                   the corresponding changes should be applied here as well
*/

#define TRECK_INVALID_SOCKET (-1)

typedef unsigned char  TRECK_BYTE;
typedef unsigned short TRECK_WORD;
#ifdef ENABLE_LP64_SUPPORT
typedef uint32_t  TRECK_DWORD;
#else
typedef unsigned long  TRECK_DWORD;
#endif

typedef byte  * TRECK_PFBYTE;
typedef int   * TRECK_PFINT;
typedef word  * TRECK_PFWORD;
typedef long  * TRECK_PFLONG;
typedef dword * TRECK_PFDWORD;
typedef char  * TRECK_PFCHAR;
typedef void  * TRECK_PFVOID;
typedef const char  * TRECK_PFCCHAR;
typedef const byte  * TRECK_PFCBYTE;
typedef const void  * TRECK_PFCVOID;

/* Level number for (get/set)sockopt() to apply to socket itself */
#define SOL_SOCKET             TRECK_SOL_SOCKET

#define TRECK_SOL_SOCKET             0x7fff  /* options for socket level */

/* Socket Callback flags */
#define TRECK_CB_CONNECT_COMPLT            0x0001
#define TRECK_CB_ACCEPT                    0x0002
#define TRECK_CB_RECV                      0x0004
#define TRECK_CB_RECV_OOB                  0x0008
#define TRECK_CB_SEND_COMPLT               0x0010
#define TRECK_CB_REMOTE_CLOSE              0x0020
#define TRECK_CB_SOCKET_ERROR              0x0040
#define TRECK_CB_RESET                     0x0080
#define TRECK_CB_CLOSE_COMPLT              0x0100
#define TRECK_CB_WRITE_READY               0x0200

#define TRECK_FIONBIO         1L
#define TRECK_FIONREAD        2L
#define TRECK_FIONWRITE       3L
#define TRECK_SIOCATMARK      4L

/* Error codes returned by treck_getlasterror() */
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
struct treck_un_in_addr
{
    union
    {
        struct
        {
            TRECK_BYTE s_b1;
            TRECK_BYTE s_b2;
            TRECK_BYTE s_b3;
            TRECK_BYTE s_b4;
        } s_un_b;
        struct
        {
            TRECK_WORD s_w1;
            TRECK_WORD s_w2;
        } s_un_w;
        TRECK_DWORD s_addr;
    } s_un;
};

/* Structure used to store an IPv4 address */
struct treck_in_addr
{
    TRECK_DWORD s_addr; /* 32bit netid/hostid address in network byte order */
};


typedef struct treck_sockaddr
{
    TRECK_BYTE    sa_len;         /* total length */
    TRECK_BYTE    sa_family;      /* address family */
    char        sa_data[14];    /* actually longer; address value */
} treck_sockaddr;

#define PSOCKADDR  TRECK_PSOCKADDR
#define PCSOCKADDR TRECK_PCSOCKADDR
typedef struct treck_sockaddr *TRECK_PSOCKADDR;
typedef const struct treck_sockaddr *TRECK_PCSOCKADDR;

#define TRECK_SIN_ZERO_SIZE 8

typedef struct treck_sockaddr_in
{
    unsigned char          sin_len;    /* length of struct sockaddr_in */
    unsigned char          sin_family; /* AF_INET */
    unsigned short         sin_port;   /* 16bit Port Number in network byte order */
    TRECK_DWORD              sin_addr;   /* 32bit netid/hostid in network byte order */
    char                   sin_zero[TRECK_SIN_ZERO_SIZE];/* unused */
} treck_sockaddr_in;

#define PSOCKADDR_IN  TRECK_PSOCKADDR_IN
typedef struct treck_sockaddr_in * TRECK_PSOCKADDR_IN;


/* Joining or Leaving multicast group IP address */
struct treck_ip_mreq
{
    struct treck_in_addr imr_multiaddr; /* IPv4 Class D multicast address */
    struct treck_in_addr imr_interface; /* IPv4 address of local interface */
};

typedef struct treck_timeval
{
    long tv_sec;
    long tv_usec;
} treck_timeval;

#define PTIMEVAL TRECK_PTIMEVAL
#define PCTIMEVAL TRECK_PCTIMEVAL

typedef struct treck_timeval * TRECK_PTIMEVAL;
typedef const struct treck_timeval * TRECK_PCTIMEVAL;

#define PLINGER TRECK_PLINGER
#define LINGER TRECK_LINGER

/* Structure used for manipulating linger option */

typedef struct treck_linger
{
    int l_onoff;        /* option on/off */
    int l_linger;       /* linger time */
} TRECK_LINGER;

typedef struct treck_linger * TRECK_PLINGER;

#define TRECK_CFG_DNS_NAME_LEN  100
#define TRECK_CFG_MAX_HX_ADDRS  3
#define TRECK_CFG_MAX_HX_ALIAS  1

/* format of host table, host cache and structure returned by gethostbyname() */
struct treck_hostentext
{
    TRECK_PFCHAR  h_name;                         /* official name of host   */
    TRECK_PFCHAR  h_aliases[CFG_MAX_HX_ALIAS];    /* alias list              */
    TRECK_WORD    h_addrtype;                     /* host address type       */
    TRECK_WORD    h_length;                       /* length of address       */
    TRECK_PFCHAR  h_addr_list[CFG_MAX_HX_ADDRS];  /* list of addresses       */
    TRECK_DWORD   h_ttl;                          /* Time to live for entry. */

    /* Host table part  */
    char                    sz_name[CFG_DNS_NAME_LEN + 1];
    struct treck_un_in_addr   ip_addr;
    char                    alias[CFG_DNS_NAME_LEN + 1];
};

#define h_addr  h_addr_list[0]

#define PFHOSTENT  TRECK_PFHOSTENT
#define HOSTENT    TRECK_HOSTENT

typedef struct treck_hostentext * TRECK_PFHOSTENT;
typedef struct treck_hostentext TRECK_HOSTENT;

extern TRECK_PFHOSTENT treck_gethostbyname(TRECK_PFCHAR name);
extern int treck_sethostbyname(TRECK_PFCHAR name, unsigned long ipaddr);


#define TRECK_FD_SETSIZE  64

/* Number of bits in a byte */
#define TRECK_NBBY 8

#ifdef ENABLE_LP64_SUPPORT
typedef int32_t treck_fd_mask;
#else
typedef signed long treck_fd_mask;
#endif

#define TRECK_NFDBITS (sizeof(treck_fd_mask) * TRECK_NBBY)    /* bits per mask */

#ifndef treck_howmany
#define treck_howmany(x, y)   (((x) + ((y) - 1)) / (y))
#endif

/* following defines only made for integration of RTIP TRECK_FD_SET struct with TRECK */
#define CFG_NUDPPORTS       4          /* must match define in core_3_0\rtip\code\xnconf.h */
#define CFG_NTCPPORTS       10          /* must match define in core_3_0\rtip\code\xnconf.h */
#define RTIP_FD_SETSIZE     (CFG_NTCPPORTS + CFG_NUDPPORTS)  /* move to xnconf.h later */

/**********************************************************
 The fd_set structure has been modified to cater for two
 different TCP/IP STACK implementations, RTIP and TRECK.
 The structure members MUST NOT be accessed directly.
 Use the TRECK_FD_SET, TRECK_FD_CLR, TRECK_FD_ISSET and TRECK_FD_ZERO macros.
***********************************************************/
typedef struct treck_fd_set
{
    /*** start of RTIP fd_set struct members ***/
    int num_sockets;
    int sockets[RTIP_FD_SETSIZE];
    /*** end of RTIP fd_set struct members ***/
    /*** start of TRECK fd_set struct members ***/
    treck_fd_mask fds_bits[howmany(TRECK_FD_SETSIZE, TRECK_NFDBITS)];
    /*** end of TRECK fd_set struct members ***/
} treck_fd_set;

#define PFDSET  TRECK_PFDSET
typedef struct treck_fd_set * TRECK_PFDSET;


typedef int TRECK_SOCKET;



extern void treck_fdset(int sock_desc, TRECK_PFDSET fd);
extern void treck_fdclr(int sock_desc, TRECK_PFDSET fd);
extern int  treck_fdisset(int sock_desc, TRECK_PFDSET fd);
extern void treck_fdzero(TRECK_PFDSET fd);

/* FELIXJ - Not required here as implemented as macros in trsocket.h
#define FD_SET      TRECK_FD_SET
#define FD_CLR      TRECK_FD_CLR
#define FD_ISSET    TRECK_FD_ISSET
#define FD_ZERO     TRECK_FD_ZERO

#define TRECK_FD_SET(sock_desc, fd)   treck_fdset(sock_desc, (TRECK_PFDSET)(fd))
#define TRECK_FD_CLR(sock_desc, fd)   treck_fdclr(sock_desc, (TRECK_PFDSET)(fd))
#define TRECK_FD_ISSET(sock_desc, fd) treck_fdisset(sock_desc, (TRECK_PFDSET)(fd))
#define TRECK_FD_ZERO(fd)          treck_fdzero((TRECK_PFDSET)(fd))

*/
extern TRECK_WORD treck_htons(TRECK_WORD w);
extern TRECK_WORD treck_ntohs(TRECK_WORD w);
extern TRECK_DWORD treck_htonl(TRECK_DWORD dw);
extern TRECK_DWORD treck_ntohl(TRECK_DWORD dw);



extern int treck_getlasterror(void);
extern void treck_clearlasterror(void);
extern int treck_ipgetpeername(int sock_desc, PSOCKADDR peer_addr);
extern int treck_getpeername(int sock_desc,PSOCKADDR addr,PFINT addrlen);
extern int treck_getsockname(int socket,
                             struct treck_sockaddr *my_address_ptr,
                             int *address_len_ptr);

extern int treck_getwaitingbytes(int sock_desc);

extern int treck_getsocketerror(int sock_desc);

extern int treck_closesocket(int sock_desc);
extern int treck_socket(int family, int type, int protocol);
extern int treck_listen(int socketDescriptor, int backLog);
extern int treck_accept(int listenSocketDescriptor, TRECK_PSOCKADDR peerAddressPtr, TRECK_PFINT addressLengthPtr);
extern int treck_connect(int sock_desc, TRECK_PCSOCKADDR addr, int addrlen);
extern int treck_send(int sock_desc, TRECK_PFCCHAR buffer, int buflen, int flags);
extern int treck_recv(int sock_desc, TRECK_PFCHAR  buffer, int buflen, int flags);
extern int treck_ioctlsocket(int sock_desc, long command, unsigned long *argp);

/* NOTE: The fd parameter of select MUST be at least one greater
         than the maximum sock number being tested and <= FD_SETSIZE.
         e.g. if testing sock number 0, fd must be at least 1.
 */
extern int treck_select(int fd, TRECK_PFDSET fd_read, TRECK_PFDSET fd_write,
                      TRECK_PFDSET fexception,  TRECK_PCTIMEVAL timeout);

extern int treck_sendto(int sock_desc, TRECK_PFCHAR buffer, int buflen, int flags,
                      TRECK_PCSOCKADDR to, int tolen);

/*
    The behaviour of this function is different to that documented
    in the Treck manuals. If the next datagram to be read is too long to
    fit in the supplied buffer, and MSG_PEEK is not set in the flags
    argument, then buflen bytes will be copied and the remaining bytes
    will be discarded. The function will return -1 and will set the
    sock error code to TM_EMSGSIZE as before.
*/
extern int treck_recvfrom(int sock_desc, TRECK_PFCHAR buffer, int buflen, int flags,
                        TRECK_PSOCKADDR from, TRECK_PFINT fromlen);

extern int treck_setsockopt(int sock_desc, int level, int option_name,
                      TRECK_PFCCHAR option_value, int optionlen);

extern int treck_getsockopt(int sock_desc, int level, int option_name,
                      TRECK_PFCHAR option_value, TRECK_PFINT optionlen);

extern int treck_bind(int socketDescriptor,
                TRECK_PCSOCKADDR localAddressPtr,
                int localAddressLength);

#ifdef ENABLE_LP64_SUPPORT
extern uint32_t treck_inet_addr(char *ip_address_dotted_string_ptr);
extern uint32_t treck_inet_aton(char *address);
#else
extern unsigned long treck_inet_addr(char *ip_address_dotted_string_ptr);
extern unsigned long treck_inet_aton(char *address);
#endif
extern char *treck_inet_ntoa(struct treck_in_addr in);

#ifdef ENABLE_LP64_SUPPORT
extern int treck_sethostname(uint32_t ip_address, char *domain_name);
#else
extern int treck_sethostname(unsigned long ip_address, char *domain_name);
#endif

#define CB_CONNECT_COMPLT            0x0001
#define CB_ACCEPT                    0x0002
#define CB_RECV                      0x0004
#define CB_RECV_OOB                  0x0008
#define CB_SEND_COMPLT               0x0010
#define CB_REMOTE_CLOSE              0x0020
#define CB_SOCKET_ERROR              0x0040
#define CB_RESET                     0x0080
#define CB_CLOSE_COMPLT              0x0100
#define CB_WRITE_READY               0x0200

#define ttUserSocketCBFuncPtr TRECK_USER_SOCKET_CB_FN_PTR

/* Call back function with parameters Socket descriptor, flags( type of
 * the operation for which call back has been called). */
typedef void (*TRECK_USER_SOCKET_CB_FN_PTR)(int sock_fd,
                                            int flags);

/*
 * Used to register a function to call upon completion of any sock
 * event as set in flags.
 */
int treck_register_socket_cb(int sock_fd,
                             TRECK_USER_SOCKET_CB_FN_PTR sock_cb_fn_ptr,
                             int flags);

/*
 * Used to unregister a callback function which was registered using
 * tfRegisterSocketCB function.
 */
int treck_unregister_socket_cb(int sock_fd,
                               int flags);

/*
 * This function is used for registering the callback for performing reading
 * on the particular sock for only once. after that it will be unregistered.
 */
int treck_one_time_sock_cb(int sock_fd,
                           TRECK_USER_SOCKET_CB_FN_PTR sock_cb_fn_ptr);

#define ttUserSocketCBParamFuncPtr TRECK_USER_SOCKET_CB_PARAM_FN_PTR

/* ULive01115466: Call back function with parameters Socket descriptor, userParamPtr,  flags( type of
 * the operation for which call back has been called). */
typedef void (*TRECK_USER_SOCKET_CB_PARAM_FN_PTR)(int sock_fd,
                                            void *userParamPtr,
                                            int flags);

/* ULive01115466
 * Used to register a function to call upon completion of any sock
 * event as set in flags.
 */
int treck_register_socket_cb_param(int sock_fd,
                             TRECK_USER_SOCKET_CB_PARAM_FN_PTR sock_cb_param_fn_ptr,
                             void *userParamPtr,
                             int flags);


/*
  *   ULive01151086: DBS Evolution image got killed while trying fast trick mode.
  */

extern int treck_shutdown(int socketDescriptor, int howToShutdown);

#endif /* _TRSAL_H */

