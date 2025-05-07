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
*  Project Name        : Core Phase 3.1
*  Task/Module Name    : BSD Sockets interface header
*  File Name           : coresock.h
*  Author              : Richard Mckee
*  Originated          : 29 June 2003
*
*  Description         : Socket interface to the TCP/IP stack of the CORE.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.0  $$Author:   ravis  $$Date:   Jan 17 2007 15:12:10  $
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
 * Definitions related to sockets: types, address families, options.
 */

/*
    IMPORTANT !! - Whenever there is a change in coresal.h,
                   the corresponding changes should be applied here as well
*/
#ifndef CORESOCK_H
#define CORESOCK_H

#if defined(ENABLE_GCC_COMPILATION) || defined(USE_TIMEVAL_FROM_TIME_H)
#include <time.h>
#endif

#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif /* ENABLE_LP64_SUPPORT */

/*! \file  coresock.h
 *  \brief   API for Socket interface to the TCP/IP stack of the CORE.
 */

/**************
 *  Defines   *
 **************/

/*! \ingroup coresock_defines
 * @{
 */
#ifndef _TRSOCKET_H_
#define socket          sal_socket
         /*!<socket() Creates a socket     */
#define listen          sal_listen
         /*!< listen() causes a bound TCP socket to enter listening state      */
#define accept          sal_accept
         /*!< accept() accepts a received incoming attempt to create a new TCP connection, and creates a new socket */
#define connect         sal_connect
         /*!< connect() assigns a free local port number to a socket.       */
#define send            sal_send
         /*!< send() is used for sending data to a remote socket        */
#define recv            sal_recv
         /*!< recv() is used for recieving data from a remote socket       */
#define select          sal_select
         /*!< select() checks to see if any sockets are ready for reading, writing, or have an exceptional condition pending.  */
#define sendto          sal_sendto
         /*!< sendto() function sends a message through a connection-mode or connectionless-mode socket        */
#define recvfrom        sal_recvfrom
         /*!<recvfrom()  receives a message from a connection-mode or connectionless-mode socket.        */
#define setsockopt      sal_setsockopt
         /*!<setsockopt() function sets the option , at the protocol level, to a value for a socket.       */
#define getsockopt      sal_getsockopt
         /*!<getsockopt() function manipulates options associated with a socket        */
#define bind            sal_bind
         /*!<bind() associates a socket with a socket address structure        */
#define inet_addr       sal_inet_addr
         /*!<inet_addr() accepts an address in dotted decimal and returns it in network byte order.        */
#define gethostbyname   sal_gethostbyname
         /*!<gethostbyname() used to resolve host names and addresses in the domain name system         */
#define closesocket     sal_closesocket
         /*!<closesocket() closes a socket        */
#define ioctlsocket     sal_ioctlsocket
         /*!< ioctlsocket()  function controls the I/O mode of a socket        */
#define IpGetLastError  sal_getlasterror
         /*!<IPGetLastError() obtains the error code returned by the the IP task.        */
#define IpClearLastError sal_clearlasterror
         /*!<IPClearLastError() clears the last error reported by IpGetLastError()        */
#define GetSocketError   sal_getsocketerror
         /*!< GetSocketError()  returns the error code of the last socket-related error        */
#define IpGetPeerName    sal_getpeername
         /*!< IpGetPeerName() gets name of connected TCP/IP peer        */
#define getsockname      sal_getsockname
         /*!< getsockname() retrieves the locally-bound name of the specified socket        */
#define tfGetWaitingBytes       sal_getwaitingbytes
         /*!<tfGetWaitingBytes() is used to get the number of bytes waiting to be read on a socket        */
#define tfRegisterSocketCB      sal_register_socket_cb
         /*!<tfRegisterSocketCB() is used to register a function call upon completion of one of more socket events.        */
#define tfUnRegisterSocketCB    sal_unregister_socket_cb
         /*!<tfUnRegisterSocketCB() is used to unregister a function call registered by tfRegisterSocketCB()        */
#define read_socket_CB          sal_one_time_sock_cb
         /*!< read_socket_CB() is used to read the socket Callback         */
#define inet_aton               sal_inet_aton
         /*!< inet_aton() converts an IP address from the decimal dotted notation to an unsigned long.       */
#define inet_ntoa            sal_inet_ntoa
         /*!<inet_ntoa() converts an IP address structure to an ASCII string in dotted decimal notation.        */
#define sethostbyname sal_sethostbyname
         /*!<sethostbyname() sets the host name and corresponding ip address in DNS cache, this is not posix complaint      */
#define tfRegisterSocketCBParam sal_register_socket_cb_param
         /*!<ULive01115466: tfRegisterSocketCBParam used to register a function to call upon completion of any socket event as set in flags.  */
         /*     socketCBParamFuncPtr is a user defined pointer and is passed as an extra parameter by the call back function. */
/*CQ 875334 - [IPV6] Add IPV6 support to MHCORE*/
#define getaddrinfo sal_getaddrinfo
        /*!< getaddrinfo() resolves hostname to both IPV4 and IPv6 address        */
#define freeaddrinfo sal_freeaddrinfo
        /*!< freeaddrinfo() notifies kernel to free structure allocated during getaddrinfo        */
#define inet_ntop sal_inet_ntop
        /*!< inet_ntop() converts V4 and V6 IPaddress from network order to presenation order in dotted and colon representation respectively       */
#define inet_pton sal_inet_pton
        /*!< inet_pton() coverts V4 and V6 address from presentaion order to network order        */
/* End ENABLE_IPV6_SUPPORT */
#endif
/*! @} */


/*! \ingroup coresock_typedefs
 * @{
 */
/*! \brief     */
typedef int SOCKET;
/*! @} */

/*! \ingroup coresock_defines
 * @{
 */
#define SIN_ZERO_SIZE SAL_SIN_ZERO_SIZE
         /*!< size of the sin_zero field in sal_sockaddr_in       */
#define CFG_DNS_NAME_LEN  SAL_CFG_DNS_NAME_LEN
         /*!< maximum dns name length        */
#define CFG_MAX_HX_ADDRS  SAL_CFG_MAX_HX_ADDRS
         /*!<maximum number of addresses in h_addr_list in sal_hostentext structure       */
#define CFG_MAX_HX_ALIAS  SAL_CFG_MAX_HX_ALIAS
         /*!<maximum number of aliases in h_aliases in sal_hostentext structure             */
#define FD_SETSIZE  SAL_FD_SETSIZE
         /*!< value of FD_SETSIZE is the maximum number of file descriptors that a sal_fd_set object can hold information about        */
#define NBBY        SAL_NBBY
         /*!<number of bits in a byte         */
#define NFDBITS     SAL_NFDBITS
         /*!< bits per mask        */
#define howmany     sal_howmany
         /*!< howmany(x,y) returns how many y are there in x       */
#define in_addr     sal_in_addr
         /*!< structure represents a host by its Internet address        */
#define un_in_addr  sal_un_in_addr
         /*!<structure to store addresses 4 bytes and 3 words long        */
#define sockaddr    sal_sockaddr
         /*!< SOCKADDR structure is used to store an Internet Protocol (IP) address for Socket communication       */
#define sockaddr_in sal_sockaddr_in
         /*!< used to store a INET socket addres for the Bind, Recv and Send calls       */
#define ip_mreq     sal_ip_mreq
         /*!< ip_mreq structure provides multicast group information for IPv4 addresses       */
#define timeval     sal_timeval
         /*!<The timeval structure specifies time intervals        */
#define linger      sal_linger
         /*!< The linger structure specifies the setting or resetting of the socket option for the time interval that the socket lingers for data        */
#define hostentext  sal_hostentext
         /*!< format of host table, host cache and structure returned by gethostbyname()        */
#define hostent     sal_hostent
         /*!< format of host table, host cache and structure returned by gethostbyname()           */
#define sal_hostent sal_hostentext
         /*!<format of host table, host cache and structure returned by gethostbyname()         */
#define fd_set      sal_fd_set
         /*!< fd set structure       */
#define fd_mask     sal_fd_mask
         /*!< mask used by  Number of FD bits      */
#define LINGER   SAL_LINGER
         /*!< Structure used for manipulating linger option       */
#define PLINGER SAL_PLINGER
         /*!< Pointer of type SAL_LINGER       */
#define byte SAL_BYTE
         /*!< typedef for BYTE       */
#define word SAL_WORD
         /*!< typedef for WORD       */
#define dword SAL_DWORD
         /*!< typedef for Double Word       */
#define PFBYTE  SAL_PFBYTE
         /*!< Byte pointer        */
#define PFINT   SAL_PFINT
         /*!< int pointer        */
#define PFWORD  SAL_PFWORD
         /*!< Word pointer        */
#define PFLONG  SAL_PFLONG
         /*!< long pointer        */
#define PFDWORD SAL_PFDWORD
         /*!< Dword pointer       */
#define PFCHAR  SAL_PFCHAR
         /*!< Char pointer        */
#define PFVOID  SAL_PFVOID
         /*!< Void pointer       */
#define PFCCHAR SAL_PFCCHAR
         /*!< Const Char pointer        */
#define PFCBYTE SAL_PFCBYTE
         /*!< const byte pointer       */
#define PFCVOID SAL_PFCVOID
         /*!<const void pointer        */

#ifndef _TRSOCKET_H_
#define fdSet   sal_fdset
         /*!< Sets the bit for the file descriptor socket in the file descriptor set PFDSET        */
#define fdClr   sal_fdclr
         /*!< Clears the bit for the file descriptor socket in the file descriptor set PFDSET        */
#define fdIsset sal_fdisset
         /*!< Returns a non-zero value if the bit for the file descriptor socket is set in the file descriptor set pointed to by PFDSET, and 0 otherwise        */
#define fdZero  sal_fdzero
         /*!< Initializes the file descriptor set PFDSET to have zero bits for all file descriptors        */
#define htons  sal_htons
         /*!< host to network short */
#define ntohs  sal_ntohs
         /*!< network to host short       */
#define htonl  sal_htonl
         /*!<host to network long        */
#define ntohl  sal_ntohl
         /*!< network to host long        */
#endif

/*
 * Defined per BSD 4.4
 * Changing these values may affect operation through a firewall
 * If these values are changed, the stack should be recompiled to
 * reflect the change.
 *
 * It is provided here for BSD compatibility
 */
#define IPPORT_RESERVEDSTART SAL_IPPORT_RESERVEDSTART
         /*!< start of the reserved ports       */
#define IPPORT_RESERVED      SAL_IPPORT_RESERVED
         /*!< Ports < IPPORT_RESERVED are reserved for privileged processes        */
#define AF_INET  SAL_AF_INET
         /*!< Address family Internet IP Protocol  */
#define PF_INET  SAL_PF_INET
         /*!< Protocol family Internet IP protocol        */
#define AF_INET6 SAL_AF_INET6
         /*!< AF_INET6 sockets provide support for Internet Protocol version 6 */
#define PF_INET6 SAL_PF_INET6
         /*!< PF_INET6 sockets provide support for Internet Protocol version 6*/

/*! \brief   Protocol Numbers - Old BSD way */
#define IP_PROTOIP       SAL_IP_PROTOIP
         /*!< Dummy protocol for TCP                       */
#define IP_PROTOICMP     SAL_IP_PROTOICMP
         /*!< Internet Control Message Protocol           */
#define IP_PROTOIGMP     SAL_IP_PROTOIGMP
         /*!< Internet Gateway Management Protocol        */
#define IP_PROTOTCP      SAL_IP_PROTOTCP
         /*!< Transmission Control Protocol          */
#define IP_PROTOUDP      SAL_IP_PROTOUDP
         /*!<  User Datagram Protocol         */
#define IP_PROTORDP      SAL_IP_PROTORDP
         /*!< Reliable Data        */
#define IP_PROTOOSPF     SAL_IP_PROTOOSPF
         /*!< Open Shortest Path First Interior Gateway Protocol      */
#define IP_PROTOTPACKET  SAL_IP_PROTOTPACKET
         /*!< Tpacket        */

/*! \brief   Protocol Numbers - New BSD way */
#define IPPROTO_IP      SAL_IPPROTO_IP
         /*!< Dummy protocol for TCP         */
#define IPPROTO_ICMP    SAL_IPPROTO_ICMP
         /*!<Internet Control Message Protocol         */
#define IPPROTO_IGMP    SAL_IPPROTO_IGMP
         /*!< Internet Gateway Management Protocol        */
#define IPPROTO_TCP     SAL_IPPROTO_TCP
         /*!< Transmission Control Protocol         */
#define IPPROTO_UDP     SAL_IPPROTO_UDP
         /*!< User Datagram Protocol          */
#define IPPROTO_RDP     SAL_IPPROTO_RDP
         /*!< Reliable Data           */
#define IPPROTO_OSPF    SAL_IPPROTO_OSPF
         /*!<  OSPFIGP             */
#define IPPROTO_TPACKET SAL_IPPROTO_TPACKET
         /*!< T packet        */

/*\brief   Protocol Numbers (New BSD way) */
#define SAL_IPPROTO_IP          SAL_IP_PROTOIP
         /*!< Dummy protocol for TCP         */
#define SAL_IPPROTO_ICMP        SAL_IP_PROTOICMP
         /*!< Internet Control Message Protocol         */
#define SAL_IPPROTO_IGMP        SAL_IP_PROTOIGMP
         /*!< Internet Gateway Management Protocol        */
#define SAL_IPPROTO_TCP         SAL_IP_PROTOTCP
         /*!< Transmission Control Protocol          */
#define SAL_IPPROTO_UDP         SAL_IP_PROTOUDP
         /*!< User Datagram Protocol            */
#define SAL_IPPROTO_RDP         SAL_IP_PROTORDP
         /*!< Reliable Data            */
#define SAL_IPPROTO_OSPF        SAL_IP_PROTOOSPF
         /*!< OSPFIGP               */
#define SAL_IPPROTO_TPACKET     SAL_IP_PROTOTPACKET
         /*!<T packet        */
#define SOCK_STREAM     SAL_SOCK_STREAM
         /*!< stream socket */
#define SOCK_DGRAM      SAL_SOCK_DGRAM
         /*!< datagram socket */
#define SOCK_RAW        SAL_SOCK_RAW
         /*!< raw-protocol interface */
#ifndef STBS /*CQ1279810*/
#define SOCK_RDM        SAL_SOCK_RDM
         /*!< reliably-delivered message */
#define SOCK_SEQPACKET  SAL_SOCK_SEQPACKET
         /*!< sequenced packet stream */
#endif
#define INADDR_ANY      SAL_INADDR_ANY
         /*!< any address define        */

/*! \brief  Option flags per-socket */
#define SO_DEBUG               SAL_SO_DEBUG
         /*!<  turn on debugging info recording */
#define SO_ACCEPTCONN          SAL_SO_ACCEPTCONN
         /*!< socket has had listen() */
#define SO_REUSEADDR           SAL_SO_REUSEADDR
         /*!< socket binding to device */
#define SO_BINDTODEVICE           SAL_SO_BINDTODEVICE 
         /*!< allow local address reuse */
#define SO_KEEPALIVE           SAL_SO_KEEPALIVE
         /*!< keep connections alive */
#define SO_DONTROUTE           SAL_SO_DONTROUTE
         /*!< just use interface addresses */
#define SO_BROADCAST           SAL_SO_BROADCAST
         /*!< permit sending of broadcast msgs */
#define SO_USELOOPBACK         SAL_SO_USELOOPBACK
         /*!< bypass hardware when possible */
#define SO_LINGER              SAL_SO_LINGER
         /*!< linger on close if data present */
#define SO_OOBINLINE           SAL_SO_OOBINLINE
         /*!< leave received OOB data in line */
#define SO_REUSEPORT           SAL_SO_REUSEPORT
         /*!< allow local address & port reuse */
#define SO_TIMESTAMP           SAL_SO_TIMESTAMP
         /*!< timestamp received dgram traffic */
#define SO_IPHDRINCL           SAL_SO_IPHDRINCL
         /*!< IP Header included on the socket */
#define SO_UNPACKEDDATA        SAL_SO_UNPACKEDDATA
        /*!< DSP only: user data is unpacked */

/*! \brief   Added for compatibiltiy with previous RTIP stack */
#define SO_DELAYED_ACK         SAL_SO_DELAYED_ACK
         /*!< delay sending ACK */
#define SO_REUSESOCK           SAL_SO_REUSESOCK
         /*!< allow reuse of socket in wait state */

/*! \brief   Additional options, not kept in so_options */
#define SO_SNDBUF              SAL_SO_SNDBUF
         /*!< send buffer size */
#define SO_RCVBUF              SAL_SO_RCVBUF
         /*!< receive buffer size */
#define SO_SNDLOWAT            SAL_SO_SNDLOWAT
         /*!< send low-water mark */
#define SO_RCVLOWAT            SAL_SO_RCVLOWAT
         /*!< receive low-water mark */
#define SO_SNDTIMEO            SAL_SO_SNDTIMEO
         /*!< send timeout */
#define SO_RCVTIMEO            SAL_SO_RCVTIMEO
         /*!< receive timeout */
#define SO_ERROR               SAL_SO_ERROR
         /*!< get error status and clear */
#define SO_TYPE                SAL_SO_TYPE
         /*!< get socket type */
#define TM_SO_SNDAPPEND        SAL_TM_SO_SNDAPPEND
         /*!< send buffer copy threshold in bytes */
#define TM_SO_RCVCOPY          SAL_TM_SO_RCVCOPY
         /*!< recv buffer copy fraction */

/*! \brief   TCP Options.
                 options below 0x4000 are settable flags,
                 options 0x4000 and beyond, set values  */
/*
 * \brief   Turn ON/OFF disabling Nagle Algorithm (default OFF, Nagle algoritm
 *            enabled: delay sending non full-size segments when it does not empty
 *            the queue.)
 */
#define TCP_NODELAY            SAL_TCP_NODELAY
         /*!< allow client’s TCP to send small packets as soon as possible       */
#define TCP_NOPUSH             SAL_TCP_NOPUSH
         /*!< TCP delays sending any TCP data until  a full sized segment is buffered in the TCP buffers.        */
#define TCP_STDURG             SAL_TCP_STDURG
         /*!<urgent data pointer points to the last bye of urgent data + 1, like in Berkeley system        */
#define TCP_MAXRT              SAL_TCP_MAXRT
         /*!<Sets the amount of time in seconds before the connection is broken    */
#define TCP_MAXSEG             SAL_TCP_MAXSEG
         /*!< Sets the maximum TCP segment size sent on the network. */
#define TCP_KEEPALIVE          SAL_TCP_KEEPALIVE
         /*!<Sets the idle time in seconds for a TCP connection, before it starts sending keep alive probes        */
#define TM_TCP_SEL_ACK         SAL_TM_TCP_SEL_ACK
         /*!< enable sending the TCP selective Acknowlegment option.         */
#define TM_TCP_WND_SCALE       SAL_TM_TCP_WND_SCALE
         /*!< enable sending the TCP window scale option        */
#define TM_TCP_TS              SAL_TM_TCP_TS
         /*!< enable sending the Time stamp option.        */
#define TM_TCP_SLOW_START      SAL_TM_TCP_SLOW_START
         /*!< disable the TCP slow start algorithm        */
#define TM_TCP_PUSH_ALL        SAL_TM_TCP_PUSH_ALL
         /*!< TCP push all option        */
#define TM_TCP_PACKET          SAL_TM_TCP_PACKET
         /*!<TCP behaves like a message-oriented protocol (i.e. respects packet boundaries)
                 at the application level in both send and receive directions of data transfver       */
#define TM_TCP_DELAY_ACK       SAL_TM_TCP_DELAY_ACK
         /*!<Sets the TCP delay ack time in milliseconds.        */
#define TM_TCP_MAX_REXMIT      SAL_TM_TCP_MAX_REXMIT
         /*!<Sets the maximum number of retransmissions        */
#define TM_TCP_KEEPALIVE_INTV  SAL_TM_TCP_KEEPALIVE_INTV
         /*!<Sets the interval between Keep Alive probes in seconds.        */
#define TM_TCP_KEEPALIVE_CNT   SAL_TM_TCP_KEEPALIVE_CNT
         /*!< the maximum number of keep alive probes        */
#define TM_TCP_FINWT2TIME      SAL_TM_TCP_FINWT2TIME
         /*!<the maximum amount of time TCP will wait for the remote side to close, after
               it initiated a close        */
#define TM_TCP_2MSLTIME        SAL_TM_TCP_2MSLTIME
         /*!<the maximum amount of time TCP will wait in the TIME WAIT state, once it
              has initiated a close of the connection        */
#define TM_TCP_RTO_DEF         SAL_TM_TCP_RTO_DEF
         /*!<the TCP default retransmission timeout value in milliseconds        */
#define TM_TCP_RTO_MIN         SAL_TM_TCP_RTO_MIN
         /*!<Sets the minimum retransmission timeout in milliseconds        */
#define TM_TCP_RTO_MAX         SAL_TM_TCP_RTO_MAX
         /*!< the maximum retransmission timeout in milliseconds.        */
#define TM_TCP_PROBE_MIN       SAL_TM_TCP_PROBE_MIN
         /*!<the minimum window probe timeout interval in milliseconds.        */
#define TM_TCP_PROBE_MAX       SAL_TM_TCP_PROBE_MAX
         /*!< the maximum window probe timeout interval in milliseconds.        */

/*! \brief   IP Options */
#define IPO_TTL                SAL_IPO_TTL
         /*!< IP Time To Live in seconds.       */
#define IPO_TOS                SAL_IPO_TOS
         /*!< IP type of service.        */
#define IPO_SRCADDR            SAL_IPO_SRCADDR
         /*!< the IP source address for the connection.        */
#define IPO_MULTICAST_TTL      SAL_IPO_MULTICAST_TTL
         /*!< the default IP TTL for outgoing multicast datagrams        */
#define IPO_MULTICAST_IF       SAL_IPO_MULTICAST_IF
         /*!< the configured IP address that uniquely identifies the outgoing
                  interface for multicast datagrams        */
#define IPO_ADD_MEMBERSHIP     SAL_IPO_ADD_MEMBERSHIP
         /*!< Add group multicast IP address to given interface        */
#define IPO_DROP_MEMBERSHIP    SAL_IPO_DROP_MEMBERSHIP
         /*!< Delete group multicast IP address        */
#define IPO_HDRINCL            SAL_IPO_HDRINCL
         /*!< the user is including the IP header when sending data.        */
#define IP_TTL                 SAL_IP_TTL
         /*!< IP Time To Live in seconds.        */
#define IP_TOS                 SAL_IP_TOS
         /*!<  IP type of service.             */
#define IP_MULTICAST_TTL       SAL_IP_MULTICAST_TTL
         /*!<  the default IP TTL for outgoing multicast datagrams        */
#define IP_MULTICAST_IF        SAL_IP_MULTICAST_IF
         /*!< the configured IP address that uniquely identifies the outgoing
                  interface for multicast datagrams        */
#define IP_HDRINCL             SAL_IP_HDRINCL
         /*!< the user is including the IP header when sending data.        */

/*! \brief   IP TOS option values */
#define IPTOS_MINCOST          SAL_IPTOS_MINCOST
         /*!< Minimize Monetary Cost  (obsolete)        */
#define IPTOS_RELIABILITY      SAL_IPTOS_RELIABILITY
         /*!< Maximize Reliability (obsolete)       */
#define IPTOS_THROUGHPUT       SAL_IPTOS_THROUGHPUT
         /*!< Maximize Throughput    (obsolete)       */
#define IPTOS_LOWDELAY         SAL_IPTOS_LOWDELAY
         /*!< Minimize Delay (obsolete)       */
#define MSG_OOB                SAL_MSG_OOB
         /*!< process out-of-band data */
#define MSG_PEEK               SAL_MSG_PEEK
         /*!< peek at incoming message */
#define MSG_DONTROUTE          SAL_MSG_DONTROUTE
         /*!< send without using routing tables */
#define MSG_EOR                SAL_MSG_EOR
         /*!< data completes record */
#define MSG_TRUNC              SAL_MSG_TRUNC
         /*!< data discarded before delivery */
#define MSG_CTRUNC             SAL_MSG_CTRUNC
         /*!< control data lost before delivery */
#define MSG_WAITALL            SAL_MSG_WAITALL
         /*!< wait for full request or error */
#define MSG_DONTWAIT           SAL_MSG_DONTWAIT
         /*!< this message should be nonblocking */
#define MSG_EOF                SAL_MSG_EOF
         /*!< data completes connection */
#define MSG_BROADCAST          SAL_MSG_BROADCAST
         /*!< Broadcast Packet */

/*! \brief   User send data or non TCP recv data is scattered: */
#define MSG_SCATTERED          SAL_MSG_SCATTERED
         /*!< User send data is scattered */
#define MSG_IPHDRINCL          SAL_MSG_IPHDRINCL
         /*!< IP header included in data */
#define MSG_MASK               SAL_MSG_MASK
         /*!< Upper Nibble is reserved */

/*! \brief   Socket call back function flags */
#define TM_CB_CONNECT_COMPLT            SAL_CB_CONNECT_COMPLT
         /*!< Register for a connection complete call back (TCP socket only)        */
#define TM_CB_ACCEPT                    SAL_CB_ACCEPT
         /*!< Register for a call back when a remote host has established a
                        connection to our listening server        */
#define TM_CB_RECV                      SAL_CB_RECV
         /*!< Register for a call back when ncoming data has arrived from our peer        */
#define TM_CB_RECV_OOB                  SAL_CB_RECV_OOB
         /*!< Register for a call back when out-ofband data has arrived from our peer       */
#define TM_CB_SEND_COMPLT               SAL_CB_SEND_COMPLT
         /*!< Register for a call back when the data that we are sending has been acked
               by the peer host        */
#define TM_CB_REMOTE_CLOSE              SAL_CB_REMOTE_CLOSE
         /*!< Register for a call back when our peer has shutdown the connection       */
#define TM_CB_SOCKET_ERROR              SAL_CB_SOCKET_ERROR
         /*!< Register for a call back when an error occured on the connection.        */
#define TM_CB_RESET                     SAL_CB_RESET
         /*!< Register for a call back when the peer has sent a reset on the connection       */
#define TM_CB_CLOSE_COMPLT              SAL_CB_CLOSE_COMPLT
         /*!< Register for a call back when the user issued close has completed       */
#define TM_CB_WRITE_READY               SAL_CB_WRITE_READY
         /*!< Indicates that there is more room on the send queue.       */

/*! \brief   ioctlsocket command parameter values */
#define FIONBIO         SAL_FIONBIO
         /*!< Set/clear nonbllocking I/O       */
#define FIONREAD        SAL_FIONREAD
         /*!< Stores in the int cell pointed to by argumentPtr the number of bytes
                        available to read from the socket descriptor       */
#define FIONWRITE       SAL_FIONWRITE
         /*!<         */
#define SIOCATMARK      SAL_SIOCATMARK
         /*!< Stores in the int cell pointed to by Ptr a non-zero value if the specified socket’s read pointer is
                currently at the out-of-band mark,        */
#define INVALID_SOCKET SAL_INVALID_SOCKET
         /*!< Invalid socket       */

/*! \brief   Level number for (get/set)sockopt() to apply to socket itself */
#define SOL_SOCKET             SAL_SOL_SOCKET
         /*!< options for socket level       */
#define PSOCKADDR_IN  SAL_PSOCKADDR_IN
         /*!< pointer to SOCKADDR_IN structure       */
#define PSOCKADDR  SAL_PSOCKADDR
         /*!< pointer to SOCKADDR structure        */
#define PCSOCKADDR SAL_PCSOCKADDR
         /*!< const pointer to SOCKADDR structure        */
#define PTIMEVAL SAL_PTIMEVAL
         /*!< pointer to socket time structure        */
#define PCTIMEVAL SAL_PCTIMEVAL
         /*!< const pointer to socket time structre       */
#define PFHOSTENT  SAL_PFHOSTENT
         /*!< pointer to HOSTENT structure        */
#define HOSTENT    SAL_HOSTENT
         /*!< typedef for HOSTENT structre       */
#define PFDSET  SAL_PFDSET
         /*!< pointer to FDSET structre        */

#ifndef _TRSOCKET_H_
#define FD_SET      SAL_FD_SET
         /*!< Sets the bit for the file descriptor socket in the file descriptor set PFDSET             */
#define FD_CLR      SAL_FD_CLR
         /*!< Clears the bit for the file descriptor socket in the file descriptor set PFDSET         */
#define FD_ISSET    SAL_FD_ISSET
         /*!< Returns a non-zero value if the bit for the file descriptor socket is set in the file descriptor set pointed to by PFDSET, and 0 otherwise           */
#define FD_ZERO     SAL_FD_ZERO
         /*!<  Initializes the file descriptor set PFDSET to have zero bits for all file descriptors              */
#endif

#define SAL_FD_SET(socket, fd)   sal_fdset(socket, (SAL_PFDSET)(fd))
         /*!< Sets the bit for the file descriptor socket in the file descriptor set PFDSET              */
#define SAL_FD_CLR(socket, fd)   sal_fdclr(socket, (SAL_PFDSET)(fd))
         /*!< Clears the bit for the file descriptor socket in the file descriptor set PFDSET         */
#define SAL_FD_ISSET(socket, fd) sal_fdisset(socket, (SAL_PFDSET)(fd))
         /*!< Returns a non-zero value if the bit for the file descriptor socket is set in the file descriptor set pointed to by PFDSET, and 0 otherwise           */
#define SAL_FD_ZERO(fd)          sal_fdzero((SAL_PFDSET)(fd))
         /*!<  Initializes the file descriptor set PFDSET to have zero bits for all file descriptors             */

#ifndef _TRSOCKET_H_
/* Values Start here */
#define SAL_INVALID_SOCKET (-1)
         /*!< invalid socket        */
/*! @} */

/*! \ingroup coresock_typedefs
 * @{
 */

typedef unsigned char  SAL_BYTE;
/*! \brief typedef for byte    */
typedef unsigned short SAL_WORD;
/*! \brief typedef for word    */
#ifdef ENABLE_LP64_SUPPORT
typedef uint32_t  SAL_DWORD;
#else
typedef unsigned long  SAL_DWORD;
#endif /* ENABLE_LP64_SUPPORT */
/*! \brief typedef for Double word     */
typedef byte  * SAL_PFBYTE;
/*! \brief typedef for pointer to byte     */
typedef int   * SAL_PFINT;
/*! \brief typedef for pointer to int      */
typedef word  * SAL_PFWORD;
/*! \brief typedef for pointer to word      */
typedef long  * SAL_PFLONG;
/*! \brief typedef for pointer to long     */
typedef dword * SAL_PFDWORD;
/*! \brief typedef for pointer to Dword        */
typedef char  * SAL_PFCHAR;
/*! \brief typedef for pointer to char     */
typedef void  * SAL_PFVOID;
/*! \brief typedef for void pointer    */
typedef const char  * SAL_PFCCHAR;
/*! \brief typedef for const char pointer      */
typedef const byte  * SAL_PFCBYTE;
/*! \brief typedef for const byte pointer      */
typedef const void  * SAL_PFCVOID;
/*! \brief typedef for const void pointer      */

/*! @} */

/*! \ingroup coresock_defines
 * @{
 */
#define SAL_AF_INET  2
         /*!< Address family Internet IP Protocol         */
#define SAL_PF_INET  SAL_AF_INET
         /*!< Protocol family Internet IP protocol       */
#define SAL_AF_INET6 28
         /*!< AF_INET6 sockets provide support for Internet Protocol version 6       */
#define SAL_PF_INET6 SAL_AF_INET6
         /*!< PF_INET6 sockets provide support for Internet Protocol version 6        */
#define SAL_IPPORT_RESERVEDSTART (int)600
         /*!< start of the reserved ports             */
#define SAL_IPPORT_RESERVED      (int)1024
         /*!< Ports < IPPORT_RESERVED are reserved for privileged processes       */

/*! \brief   Option flags per-socket */
#define SAL_SO_DEBUG               0x0001
         /*!< turn on debugging info recording */
#define SAL_SO_ACCEPTCONN          0x0002
         /*!< socket has had listen() */
#define SAL_SO_REUSEADDR           0x0004
         /*!< allow local address reuse */
#define SAL_SO_KEEPALIVE           0x0008
         /*!< keep connections alive */
#define SAL_SO_DONTROUTE           0x0010
         /*!< just use interface addresses */
#define SAL_SO_BINDTODEVICE        0x0019  
		/* to allow socket binding to device*/
#define SAL_SO_BROADCAST           0x0020
         /*!< permit sending of broadcast msgs */
#define SAL_SO_USELOOPBACK         0x0040
         /*!< bypass hardware when possible */
#define SAL_SO_LINGER              0x0080
         /*!< linger on close if data present */
#define SAL_SO_OOBINLINE           0x0100
         /*!< leave received OOB data in line */
#define SAL_SO_REUSEPORT           0x0200
         /*!< allow local address & port reuse */
#define SAL_SO_TIMESTAMP           0x0400
         /*!< timestamp received dgram traffic */
#define SAL_SO_IPHDRINCL           0x0800
         /*!< IP Header included on the socket */
#define SAL_SO_UNPACKEDDATA        0x4000
         /*!< DSP only: user data is unpacked */

/*! \brief   Added for compatibiltiy with previous RTIP stack */
#define SAL_SO_DELAYED_ACK         0x4001
         /*!< delay sending ACK */
#define SAL_SO_REUSESOCK           0x4002
         /*!< allow reuse of socket in wait state */

/*! \brief   Additional options, not kept in so_options */
#define SAL_SO_SNDBUF              0x1001
         /*!< send buffer size */
#define SAL_SO_RCVBUF              0x1002
         /*!< receive buffer size */
#define SAL_SO_SNDLOWAT            0x1003
         /*!< send low-water mark */
#define SAL_SO_RCVLOWAT            0x1004
         /*!< receive low-water mark */
#define SAL_SO_SNDTIMEO            0x1005
         /*!< send timeout */
#define SAL_SO_RCVTIMEO            0x1006
         /*!< receive timeout */
#define SAL_SO_ERROR               0x1007
         /*!< get error status and clear */
#define SAL_SO_TYPE                0x1008
         /*!< get socket type */
#define SAL_TM_SO_SNDAPPEND        0x1009
         /*!< send buffer copy threshold in bytes */
#define SAL_TM_SO_RCVCOPY          0x100A
         /*!< recv buffer copy fraction */

/*! \brief  TCP Options.
 *              options below 0x4000 are settable flags,
 *              options 0x4000 and beyond, set values */
#define SAL_TCP_NODELAY            0x0001
         /*!< Turn ON/OFF disabling Nagle Algorithm (default OFF, Nagle algoritm enabled: delay sending non full-size segments when it does not empty the queue.) */

/*! \brief   0x0002 is reserved */
#define SAL_TCP_NOPUSH             0x0004
         /*!< Turn ON/OFF non usage of push bit when send queue is emptied. (Default OFF: Push bit set when send queue is emptied) */
#define SAL_TCP_STDURG             0x0008
         /*!< Make urgent pointer point to last byte of urgent data (RFC1122) (Default on) */
#define SAL_TCP_MAXRT              0x0010
         /*!< Set amount of time before a connection is broken once TCP starts retransmission, or probing a zero window.
            0 means use default value, -1 means retransmit forever.
            If a positive value is specified, it may be rounded up to the implementation's next retransmission time.
            (Note set both a value and a flag.)   */

/*! \brief   0x0020 is reserved */
#define SAL_TCP_MAXSEG             0x4000
         /*!< Set Maximum TCP segment */
#define SAL_TCP_KEEPALIVE          0x4001
         /*!< Set keep alive timeout (default 7200 seconds) */

/*! \brief   Treck Extended */
#define SAL_TM_TCP_SEL_ACK         0x0040
         /*!< Turn ON/OFF Selective Acknowledgements (default off) */
#define SAL_TM_TCP_WND_SCALE       0x0080
         /*!<  Turn ON/OFF Big Window Scaling (default off) */
#define SAL_TM_TCP_TS              0x0100
        /*!< Turn ON/OFF Time stamp (default off) */
#define SAL_TM_TCP_SLOW_START      0x0200
        /*!< Turn ON/OFF Slow Start (default on) */
#define SAL_TM_TCP_PUSH_ALL        0x0400
    /*!< Set PUSH on every packet even when not emptying the send queue! Use
     sparingly. TCP_NODELAY option is preferable to this option.
     OL 8/27/01 change: Also preserve packet boundaries when sending data.
        (See TM_TCP_PACKET flag below.)     */

#define SAL_TM_TCP_PACKET          0x0400
    /*!< Preserve user packet boundary when sending data:
     Set PUSH on every packet even when not emptying the send queue.
     (TM_TCP_PUSH_ALL)
     Preserve packet boundaries even on retransmissions. */

/*! \brief   0x0800, and beyond are reserved */
#define SAL_TM_TCP_DELAY_ACK       0x4002
        /*!< Set Delay Ack time (default 200ms) */
#define SAL_TM_TCP_MAX_REXMIT      0x4003
        /*!< Set Maximum number of retransmissions (default 12) */
#define SAL_TM_TCP_KEEPALIVE_INTV  0x4004
        /*!< Set keep alive interval probes (default 75 seconds) */
#define SAL_TM_TCP_KEEPALIVE_CNT   0x4005
        /*!< Set keep alive probe count (default 8). */
#define SAL_TM_TCP_FINWT2TIME      0x4006
        /*!<Set amount of time to stay in FIN WAIT 2 when socket has been closed
                    (default 600 seconds). */
#define SAL_TM_TCP_2MSLTIME        0x4007
        /*!< set TIME WAIT time
                   (Default 2*Maximum segment life time (2*30 seconds, or 60 seconds)) */
#define SAL_TM_TCP_RTO_DEF         0x4008
        /*!< Set default retransmission timeout value in milliseconds
                    (default 3,000 milliseconds)*/
#define SAL_TM_TCP_RTO_MIN         0x4009
        /*!< Set minimum retransmission timeout value in milliseconds
                    (default 100 milliseconds)*/
#define SAL_TM_TCP_RTO_MAX         0x400A
        /*!< Set maximum retransmission timeout value in milliseconds
                    (default 64,000 milliseconds)   */
#define SAL_TM_TCP_PROBE_MIN       0x400B
        /*!< Set minimum zero window probe timeout value in milliseconds
                    (default 500 milliseconds)      */

#define SAL_TM_TCP_PROBE_MAX       0x400C
        /*!< Set maximum zero window probe timeout value in milliseconds
                     (default 60,000 milliseconds)  */

/*! \brief   IP Options */
#define SAL_IPO_TTL                0x0001
         /*!< IP Time To Live in seconds.         */
#define SAL_IPO_TOS                0x0002
         /*!< IP type of service.            */
#define SAL_IPO_SRCADDR            0x0004
         /*!< the IP source address for the connection.        */
#define SAL_IPO_MULTICAST_TTL      0x0008
         /*!< the default IP TTL for outgoing multicast datagrams          */
#define SAL_IPO_MULTICAST_IF       0x0010
         /*!< the configured IP address that uniquely identifies the outgoing
                  interface for multicast datagrams        */
#define SAL_IPO_ADD_MEMBERSHIP     0x0020
         /*!< Add group multicast IP address to given interface            */
#define SAL_IPO_DROP_MEMBERSHIP    0x0040
         /*!< Delete group multicast IP address            */
#define SAL_IPO_HDRINCL            0x0080
         /*!<  the user is including the IP header when sending data.        */
#define SAL_IP_TTL                 SAL_IPO_TTL
         /*!< IP Time To Live in seconds.         */
#define SAL_IP_TOS                 SAL_IPO_TOS
         /*!< IP type of service.           */
#define SAL_IP_MULTICAST_TTL       SAL_IPO_MULTICAST_TTL
         /*!< the default IP TTL for outgoing multicast datagrams         */
#define SAL_IP_MULTICAST_IF        SAL_IPO_MULTICAST_IF
         /*!< the configured IP address that uniquely identifies the outgoing
                  interface for multicast datagrams        */
#define SAL_IP_HDRINCL             SAL_IPO_HDRINCL
         /*!< the user is including the IP header when sending data.         */

/*! \brief    IP TOS option values */
#define SAL_IPTOS_MINCOST          0x02
         /*!< Minimize Monetary Cost  (obsolete)          */
#define SAL_IPTOS_RELIABILITY      0x04
         /*!< Maximize Reliability (obsolete)           */
#define SAL_IPTOS_THROUGHPUT       0x08
         /*!< Maximize Throughput    (obsolete)          */
#define SAL_IPTOS_LOWDELAY         0x10
         /*!< Minimize Delay (obsolete)         */

/*! \brief   Protocol Numbers
               (OLD BSD WAY)  */
#define SAL_IP_PROTOIP        0
         /*!< Dummy protocol for TCP          */
#define SAL_IP_PROTOICMP      1
         /*!< Internet Control Message Protocol         */
#define SAL_IP_PROTOIGMP      2
         /*!< Internet Gateway Management Protocol         */
#define SAL_IP_PROTOTCP       6
         /*!< Transmission Control Protocol             */
#define SAL_IP_PROTOUDP      17
         /*!< User Datagram Protocol        */
#define SAL_IP_PROTORDP      46
         /*!< Reliable Data           */
#define SAL_IP_PROTOOSPF     89
         /*!< OSPFIGP        */
#define SAL_IP_PROTOTPACKET 127
         /*!< tpacket       */
#define SAL_SOCK_STREAM     1
         /*!<  stream socket */
#define SAL_SOCK_DGRAM      2
         /*!<  datagram socket */
#define SAL_SOCK_RAW        3
         /*!< raw-protocol interface */
#define SAL_SOCK_RDM        4
         /*!< reliably-delivered message */
#define SAL_SOCK_SEQPACKET  5
         /*!< sequenced packet stream */

#define SAL_INADDR_ANY      0x00000000UL
         /*!< any IP address        */
#define SAL_MSG_OOB                0x0001
         /*!< process out-of-band data */
#define SAL_MSG_PEEK               0x0002
         /*!< peek at incoming message */
#define SAL_MSG_DONTROUTE          0x0004
         /*!< send without using routing tables */
#define SAL_MSG_EOR                0x0008
         /*!< data completes record */
#define SAL_MSG_TRUNC              0x0010
         /*!< data discarded before delivery */
#define SAL_MSG_CTRUNC             0x0020
         /*!< control data lost before delivery */
#define SAL_MSG_WAITALL            0x0040
         /*!< wait for full request or error */
#define SAL_MSG_DONTWAIT           0x0080
         /*!< this message should be nonblocking */
#define SAL_MSG_EOF                0x0100
         /*!< data completes connection */
#define SAL_MSG_BROADCAST          0x0200
         /*!< Broadcast Packet */

/*! \brief    User send data or non TCP recv data is scattered: */
#define SAL_MSG_SCATTERED          0x0400
         /*!< User send data is scattered */
#define SAL_MSG_IPHDRINCL          0x0800
         /*!< IP header included in data */
#define SAL_MSG_MASK               0x0fff
         /*!< Upper Nibble is reserved */
#define SAL_SOL_SOCKET             0x7fff
         /*!<  options for socket level */

/*! \brief   Socket Callback flags */
#define SAL_CB_CONNECT_COMPLT            0x0001
         /*!< Register for a connection complete call back (TCP socket only)         */
#define SAL_CB_ACCEPT                    0x0002
         /*!< Register for a call back when a remote host has established a
                        connection to our listening server        */
#define SAL_CB_RECV                      0x0004
         /*!< Register for a call back when ncoming data has arrived from our peer         */
#define SAL_CB_RECV_OOB                  0x0008
         /*!< Register for a call back when out-ofband data has arrived from our peer        */
#define SAL_CB_SEND_COMPLT               0x0010
         /*!< Register for a call back when the data that we are sending has been acked
               by the peer host        */
#define SAL_CB_REMOTE_CLOSE              0x0020
         /*!< Register for a call back when our peer has shutdown the connection           */
#define SAL_CB_SOCKET_ERROR              0x0040
         /*!< Register for a call back when an error occured on the connection.         */
#define SAL_CB_RESET                     0x0080
         /*!< Register for a call back when the peer has sent a reset on the connection        */
#define SAL_CB_CLOSE_COMPLT              0x0100
         /*!< Register for a call back when the user issued close has completed        */
#define SAL_CB_WRITE_READY               0x0200
         /*!< Indicates that there is more room on the send queue.           */
#define SAL_FIONBIO         1L
         /*!< Set/clear nonbllocking I/O         */
#define SAL_FIONREAD        2L
         /*!< Stores in the int cell pointed to by argumentPtr the number of bytes
                        available to read from the socket descriptor       */
#define SAL_FIONWRITE       3L
         /*!< Get the number of bytes in the descriptor's send queue        */
#define SAL_SIOCATMARK      4L
         /*!< Stores in the int cell pointed to by Ptr a non-zero value if the specified socket’s read pointer is
                currently at the out-of-band mark,        */


/*! \brief   Error codes returned by sal_getlasterror() */
#define E_NOERROR         0
         /*!< No Error */
#define E_ADDRNOTAVAIL    1
         /*!< endpoint address not available */
#define E_ADDRINUSE       2
         /*!< address in use */
#define E_AFNOSUPPORT     3
         /*!< family not supported */
#define E_ARPFULL         4
         /*!< arp table full */
#define E_BADBAUD         5
         /*!< invalid baud rate */
#define E_BADCOMMNUM      6
         /*!< invalid comm port number */
#define E_BADDEVICE       7
         /*!< invalid device type */
#define E_BADIFACE        8
        /*!< invalid interface number */
#define E_BADMASK         9
        /*!< invalid mask (ether must not be all fs) */
#define E_BADRESP        10
        /*!< invalid ping response */
#define E_CONNREFUSED    11
        /*!< endpoint refused connection */
#define E_DESTADDREQ     12
        /*!< destination address is required */
#define E_DESTUNREACH    13
        /*!< destination unreachable (ICMP) */
#define E_FAULT          14
        /*!< invalid parameter (pointer is 0) */
#define E_IFACECLOSED    15
        /*!< interface closed */
#define E_IFACEFULL      16
        /*!< interface table full */
#define E_IFACEOPENFAIL  17
        /*!< interface open failed */
#define E_INPROGRESS     18
        /*!< operation (connect) is in progress */
#define E_INVAL          19
        /*!< invalid function call (parameter) */
#define E_ISCONN         20
        /*!< socket is already connected */
#define E_MCASTFULL      21
        /*!< multicast table full */
#define E_MCASTNOTFOUND  22
        /*!< multicast address not found */
#define E_MFILE          23
        /*!< out of ports */
#define E_NETDOWN        24
        /*!< network is down (send failed) */
#define E_NETUNREACH     25
        /*!< network unreachable (keepalive failed) */
#define E_NOPKTS         26
        /*!< out of memory (packets) */
#define E_NOPROTOOPT     27
        /*!< option parameter is invalid */
#define E_NOTCONN        28
        /*!<socket is not connected */
#define E_NOTINITIALIZED 29
        /*!< not initialized */
#define E_NOTSOCK        30
        /*!< invalid socket descriptor */
#define E_NUMDEVICE      31
        /*!< not enough devices */
#define E_OPNOTSUPPORT   32
        /*!< socket type or specified operation not  */
#define E_OUTPUTFULL     33
        /*!< send failed due to output list  */
#define E_PROBEFAIL      34
        /*!< could not determine device */
#define E_RENTRANT       35
        /*!< non-reentrancy error */
#define E_RTNOTFOUND     36
        /*!< routing table entry not found */
#define E_RTFULL         37
        /*!< routing table full */
#define E_RSCINITFAIL    38
        /*!< resource initialization failed */
#define E_SHUTDOWN       39
        /*!< illegal operation due to socket shutdown */
#define E_TIMEDOUT       40
        /*!< timeout */
#define E_TNOSUPPORT     41
        /*!< type not supported (only SOCK_STREAM and SOCK_DGRAM are supported)   */
#define E_WOULDARP       42
        /*!< send needs to ARP but ARP is disabled */
#define E_WOULDBLOCK     E_INPROGRESS
        /*!< socket non-blocking but function would block */
#define  E_INTR          43
        /*!< Interrupted system Call*/
#define E_PERM           50
        /*!< Operation not permitted */
#define E_NOENT          51
        /*!< No such file or directory */
#define E_IO             52
        /*!< Input/output error */
#define E_NXIO           53
        /*!< Device not configured */
#define E_BADF           54
        /*!< Bad file descriptor */
#define E_ACCESS         55
        /*!< Permission denied */
#define E_NODEV          56
        /*!< Operation not supported by device */

/*! \brief   DNS and database  */
#define E_HTABLEFULL     100
        /*!< The global host table is full */
#define E_ENTRYNOTFOUND  101
        /*!< The host table entry wasn't found */
#define E_TOOMANYSERVERS 102
        /*!< For xn_set_server_list(). Means  of servers is greater than CFG_MAX_DNS_SERVERS            */
#define E_NO_RECOVERY    103
        /* DNS server returned error */
#define E_NAME_TOO_LONG  104
        /*!< DNS name is too long */
#define E_TRYAGAIN       105
        /*!< DNS call to socket function failed */
#define E_NODATA         106
        /*!< data not available */
#define E_NORESPONSE     107
        /*!< socket call within DNS failed; probably No response recieved from server   */
#define E_NOSERVERS      108
        /*!< No server in server table */

/*! \brief   MODEM CONTROL   */
#define E_MODEMNORING     109
        /*!< No ring received in specified time */
#define E_MODEMSENDFAILED 110
        /*!< sending char failed */
#define E_MODEMBADRESP    111
        /*!< unexpected response from modem */

/*! \brief  PPP   */
#define E_PPPFULL        200
        /*!< PPP - table full  */
#define E_PPPNOTOPEN     201
        /*!< PPP - not open for IP traffic (IPCP not open) */
#define E_PPPLINEDOWN    202
        /*!< PPP - line not up */
#define E_PPPNOLINKHDR   203
        /*!< PPP - link header missing */
#define E_PPPBADPKT      204
        /*!< PPP - bad IP packet  */
#define E_PPPTIMEDOUT    205
        /*!< PPP - LCP open timed out */
#define E_PPPNOTCLOSED   206
        /*!< PPP - previous CLOSE not done */

/*! \brief   SNMP   */
#define E_SNMPFOUND      300
        /*!< SNMP - trap manager already in table */
#define E_SNMPFULL       301
        /*!< SNMP - trap manager table full or  too many community names   */
#define E_SNMPNOTFOUND   302
        /*!< SNMP - trap manager not found in table */
#define E_SNMPSEND       303
        /*!< SNMP - sending the response to a request failed   */

/*! \brief  WEB   */
#define E_RTFSINITFAIL   400
        /*!< WEB - RTFS - pc_memory_init failed */

/*! \brief   DHCP   */
#define E_DHCPSERVNORESP   500
        /*!< DHCP - DHCP server not responding */
#define E_DHCPSERVBADRESP  501
        /*!< DHCP - Bad response from server (NI) */
#define E_DHCPSERVNOOFFER  502
        /*!< DHCP - no DHCPOFFERS from server met user's criteria   */
#define E_DHCPSERVNOACK    503
        /*!< DHCP - acknowledgement not received (NI) */
#define E_DHCPSERVNOACKNAK 504
        /*!< DHCP - nak not received (NI) */
#define E_DHCPOPNOTFOUND   505
        /*!< DHCP - option not found in server  response   */
#define E_DHCPOPOVERFLOW   506
        /*!< DHCP - size of option exceeds allocated buffer   */
#define E_DHCPOPBADLEN     507
        /*!< DHCP - bad length (NI) */
#define E_DHCPBADPARAM     508
        /*!< DHCP - bad parmameter (NI) */

/*! \brief   NFS SERVER   */
#define E_NFSEXPORTFOUND     600
        /*!< NFS - entry already in export table  */
#define E_NFSEXPORTFULL      601
        /*!< NFS - export table is full (CFG_NS_EXPORT_DIRS)   */
#define E_NFSEXPORTNOTFOUND  602
        /*!< NFS - entry not found export table  */
#define E_NFSNOBUFS          603
        /*!< NFS - out of server structures (svcxprt or svc_buf (CFG_NSERVERS)   */
#define E_NFSNOPROC          604
        /*!< NFS - out of procedure structures (CFG_NUM_PROC)   */
#define E_NFSNOPROG          605
        /*!< NFS - out of program structures  (CFG_NUM_PROGRAM)   */
#define E_NFSPMAPFULL        606
        /*!< NFS - port map table full (CFG_MAX_PMAP)*/
#define E_NFSREGERR          607
        /*!< NFS - program register error */
#define E_NFSUSERFOUND       608
        /*!< NFS - user already in unix user table  */
#define E_NFSUSERFULL        609
        /*!< NFS - unix user table is full (CFG_NS_UNIX_USERS)   */
#define E_NFSUSERNOTFOUND    610
        /*!< NFS - user not found unix user table  */

/*! \brief   SMTP and POP   */
#define E_SRVBADRESP         700
        /*!< SMTP/POP3 server sent invalid response or error response   */
#define E_SRVDOWN            701
        /*!< SMTP/POP3 server not responding */

/*! \brief   TFTP   */
#define E_REQNOTSUPPORT      702
        /*!< TFTP Server - requested from client unrecognized or not supported (i.e. not Read request or Write request) */
#define E_BADREQ             703
        /*!< TFTP Server - request incorrectly formatted   */
#define E_MODENOTSUPPORT     704
        /*!< TFTP Server - mode in request was unsupported or unrecognized   */
#define E_IOERR              705
        /*!< TFTP Server - file system error   */
#define E_SENDFAILED         706
        /*!< TFTP Server - send did not send the requested number of bytes */
#define E_CLIERROR           707
        /*!< TFTP Server - client sent an error response   */
#define E_TFTPERROR          708
        /*!< TFTP Client - TTFTPERROR response received from server */

/*! \brief   FILE I/O LAYER   */
#define E_FOPENFAILED        800
        /*!< File open failed */
#define E_FREADFAILED        801
        /*!< File read failed */
#define E_FWRITEFAILED       802
        /*!< File write failed */
/*! @}*/

/*! \ingroup coresock_structs
 * @{
 */
/*! \brief   Socket Data Structures */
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
        SAL_DWORD s_addr;
    } s_un;
};

/*! \brief    Structure used to store an IPv4 address */
struct sal_in_addr
{
    SAL_DWORD s_addr; /*!< 32bit netid/hostid address in network byte order */
};
/*! @}*/

/*! \ingroup coresock_typedefs
 * @{
 */
/*! \brief socket data structure that stores with char     */
typedef struct sal_sockaddr
{
    SAL_BYTE    sa_len;         /*!< total length */
    SAL_BYTE    sa_family;      /*!< address family */
    char        sa_data[14];    /*!< actually longer; address value */
} sal_sockaddr;

/*! \brief pointer to SOCKADDR structure       */
typedef struct sal_sockaddr *SAL_PSOCKADDR;
/*! \brief const pointer to SOCKADDR structure     */
typedef const struct sal_sockaddr *SAL_PCSOCKADDR;

#define SAL_SIN_ZERO_SIZE 8
        /*!< used for padding    */

/*! \brief structure fot storing sockets       */
typedef struct sal_sockaddr_in
{
    unsigned char          sin_len;    /*!< length of struct sockaddr_in */
    unsigned char          sin_family; /*!< AF_INET */
    unsigned short         sin_port;   /*!< 16bit Port Number in network byte order */
    SAL_DWORD              sin_addr;   /*!< 32bit netid/hostid in network byte order */
    char                   sin_zero[SAL_SIN_ZERO_SIZE];/* unused */
} sal_sockaddr_in;

/*! \brief pointer to SOCKADDR_IN structure    */
typedef struct sal_sockaddr_in * SAL_PSOCKADDR_IN;

/*! \brief   Joining or Leaving multicast group IP address */
struct sal_ip_mreq
{
    struct sal_in_addr imr_multiaddr; /*!< IPv4 Class D multicast address */
    struct sal_in_addr imr_interface; /*!< IPv4 address of local interface */
};

/*! \brief socket time structure       */
#ifdef ENABLE_LP64_SUPPORT
typedef struct sal_timeval
{
    int32_t tv_sec;
    int32_t tv_usec;
} timeval;
#else
typedef struct sal_timeval
{
    long tv_sec;
    long tv_usec;
} timeval;
#endif

/*! \brief pointer to socket time structure    */
typedef struct sal_timeval * SAL_PTIMEVAL;
/*! \brief const pointer to the socket time structure      */
typedef const struct sal_timeval * SAL_PCTIMEVAL;

/*! \brief    Structure used for manipulating linger option  */
typedef struct sal_linger
{
    int l_onoff;        /*!< option on/off */
    int l_linger;       /*!< linger time */
} SAL_LINGER;

/*! \brief pointer to the LINGER structure     */
typedef struct sal_linger * SAL_PLINGER;
/*! @}*/

/*! \ingroup coresock_defines
 * @{
 */
#define SAL_CFG_DNS_NAME_LEN  100
         /*!< maximum dns name length        */
#define SAL_CFG_MAX_HX_ADDRS  3
         /*!< maximum number of addresses in h_addr_list in sal_hostentext structure         */
#define SAL_CFG_MAX_HX_ALIAS  1
         /*!< maximum number of aliases in h_aliases in sal_hostentext structure        */
/*! @}*/

/*! \ingroup coresock_structs
 * @{
 */
/*! \brief   format of host table, host cache and structure returned by gethostbyname() */
struct sal_hostentext
{
    SAL_PFCHAR  h_name;                         /*!< official name of host   */
    SAL_PFCHAR  h_aliases[CFG_MAX_HX_ALIAS];    /*!< alias list              */
    SAL_WORD    h_addrtype;                     /*!< host address type       */
    SAL_WORD    h_length;                       /*!< length of address       */
    SAL_PFCHAR  h_addr_list[CFG_MAX_HX_ADDRS];  /*!< list of addresses       */
    SAL_DWORD   h_ttl;                          /*!< Time to live for entry. */

    /* Host table part  */
    char                    sz_name[CFG_DNS_NAME_LEN + 1];
    struct sal_un_in_addr   ip_addr;
    char                    alias[CFG_DNS_NAME_LEN + 1];
};
/*! @}*/

/*! \ingroup coresock_defines
 * @{
 */
#define h_addr  h_addr_list[0]
         /*!< addr list        */
/*! @}*/

/*! \ingroup coresock_structs
 * @{
 */
/*! \brief pointer to HOSTENTEXT structure    */
typedef struct sal_hostentext * SAL_PFHOSTENT;
/*! \brief typedef for HOSTENT     */
typedef struct sal_hostentext SAL_HOSTENT;
/*! @}*/

extern SAL_PFHOSTENT sal_gethostbyname(SAL_PFCHAR name);

/*! \ingroup coresock_defines
 * @{
 */
#define SAL_FD_SETSIZE  64
         /*!< value of FD_SETSIZE is the maximum number of file descriptors that a sal_fd_set object can hold information about         */
#define SAL_NBBY 8
         /*!< Number of bits in a byte */
/*! @}*/

/*! \ingroup coresock_typedefs
 * @{
 */
/*! \brief mask used by  NFDBITS       */
#ifdef ENABLE_LP64_SUPPORT
typedef int32_t sal_fd_mask;
#else
typedef signed long sal_fd_mask;
#endif
/*! @}*/

/*! \ingroup coresock_defines
 * @{
 */
#define SAL_NFDBITS (sizeof(sal_fd_mask) * SAL_NBBY)
         /*!< bits per mask */

#ifndef sal_howmany
#define sal_howmany(x, y)   (((x) + ((y) - 1)) / (y))
         /*!< how many Y are there in X       */
#endif

/*! \brief   following defines only made for integration of RTIP SAL_FD_SET struct with TRECK */
#define CFG_NUDPPORTS       4
         /*!< configure number of UDP ports*/
#define CFG_NTCPPORTS       10
         /*!< configure number of TCP ports */
#define RTIP_FD_SETSIZE     (CFG_NTCPPORTS + CFG_NUDPPORTS)
         /*!<  RTIP FD size (sum of no of TCP ports and No. of UDP ports)s */
/*! @}*/

/**********************************************************
 The fd_set structure has been modified to cater for two
 different TCP/IP STACK implementations, RTIP and TRECK.
 The structure members MUST NOT be accessed directly.
 Use the SAL_FD_SET, SAL_FD_CLR, SAL_FD_ISSET and SAL_FD_ZERO macros.
***********************************************************/

/*! \ingroup coresock_typedefs
 * @{
 */
/*! \brief     */
typedef struct sal_fd_set
{
    /*** start of RTIP fd_set struct members ***/
    int num_sockets;
    int sockets[RTIP_FD_SETSIZE];
    /*** end of RTIP fd_set struct members ***/
    /*** start of TRECK fd_set struct members ***/
    sal_fd_mask fds_bits[howmany(SAL_FD_SETSIZE, SAL_NFDBITS)];
    /*** end of TRECK fd_set struct members ***/
} sal_fd_set;

/*! \brief     */
typedef struct sal_fd_set * SAL_PFDSET;

/*! \brief     */
typedef int SAL_SOCKET;
/*! @}*/

extern void sal_fdset(int socket, SAL_PFDSET fd);
extern void sal_fdclr(int socket, SAL_PFDSET fd);
extern int  sal_fdisset(int socket, SAL_PFDSET fd);
extern void sal_fdzero(SAL_PFDSET fd);

extern SAL_WORD sal_htons(SAL_WORD w);
extern SAL_WORD sal_ntohs(SAL_WORD w);
extern SAL_DWORD sal_htonl(SAL_DWORD dw);
extern SAL_DWORD sal_ntohl(SAL_DWORD dw);

extern int sal_getlasterror(void);
extern void sal_clearlasterror(void);

/*CQ 875334 :Signature of the function is different
 *SAL_PSOCKADDR is used for both V4 and V6 address
 */
extern int sal_getpeername(int socket, SAL_PSOCKADDR peer_addr);

extern int sal_getsockname(int socket,
                           struct sal_sockaddr *my_address_ptr,
                           int *address_len_ptr);

extern int sal_getwaitingbytes(int sock_desc);

extern int sal_getsocketerror(int socket);

extern int sal_closesocket(int socket);
extern int sal_socket(int family, int type, int protocol);
extern int sal_listen(int socketDescriptor, int backLog);
extern int sal_accept(int listenSocketDescriptor, SAL_PSOCKADDR peerAddressPtr, SAL_PFINT addressLengthPtr);
extern int sal_connect(int socket, SAL_PCSOCKADDR addr, int addrlen);
extern int sal_send(int socket, SAL_PFCCHAR buffer, int buflen, int flags);
extern int sal_recv(int socket, SAL_PFCHAR buffer, int buflen, int flags);
extern int sal_ioctlsocket(int socket, long command, unsigned long *argp);

/* NOTE: The fd parameter of select MUST be at least one greater
         than the maximum socket number being tested and <= FD_SETSIZE.
         e.g. if testing socket number 0, fd must be at least 1.
 */
extern int sal_select(int fd, SAL_PFDSET fread, SAL_PFDSET fwrite,
                      SAL_PFDSET fexception,  SAL_PCTIMEVAL timeout);

extern int sal_sendto(int socket, SAL_PFCCHAR buffer, int buflen, int flags,
                      SAL_PCSOCKADDR to, int tolen);

/*
    The behaviour of this function is different to that documented
    in the Treck manuals. If the next datagram to be read is too long to
    fit in the supplied buffer, and MSG_PEEK is not set in the flags
    argument, then buflen bytes will be copied and the remaining bytes
    will be discarded. The function will return -1 and will set the
    socket error code to TM_EMSGSIZE as before.
*/
extern int sal_recvfrom(int socket, SAL_PFCHAR buffer, int buflen, int flags,
                        SAL_PSOCKADDR from, SAL_PFINT fromlen);

extern int sal_setsockopt(int socket, int level, int option_name,
                      SAL_PFCCHAR option_value, int optionlen);

extern int sal_getsockopt(int socket, int level, int option_name,
                      SAL_PFCCHAR option_value, SAL_PFINT optionlen);

extern int sal_bind(int socketDescriptor,
                SAL_PCSOCKADDR localAddressPtr,
                int localAddressLength);

extern unsigned long sal_inet_addr(char *ip_address_dotted_string_ptr);
extern unsigned int sal_inet_aton(char *address);
extern char *sal_inet_ntoa(struct sal_in_addr in);

/*! \ingroup coresock_defines
 * @{
 */
/*! \brief  Includes for sockcb.c */
#define SOCK_CB_SUCCESS     0
         /*!< socket call back success       */
#define SOCK_CB_ERROR           -1
         /*!< socket callback error        */
#define SOCK_CB_UPDATE              1
         /*!< socket callback update       */
#define SOCKET_CB_ONCE      0x70000000
         /*!< The bit 31 is used to indicate it is one time notify */
#define CB_CONNECT_COMPLT            0x0001
         /*!< Register for a connection complete call back (TCP socket only)          */
#define CB_ACCEPT                    0x0002
        /*!< Register for a call back when a remote host has established a
                        connection to our listening server        */
#define CB_RECV                      0x0004
         /*!< Register for a call back when ncoming data has arrived from our peer           */
#define CB_RECV_OOB                  0x0008
         /*!< Register for a call back when out-ofband data has arrived from our peer          */
#define CB_SEND_COMPLT               0x0010
         /*!< Register for a call back when the data that we are sending has been acked
               by the peer host        */
#define CB_REMOTE_CLOSE              0x0020
         /*!< Register for a call back when our peer has shutdown the connection       */
#define CB_SOCKET_ERROR              0x0040
         /*!< Register for a call back when an error occured on the connection.           */
#define CB_RESET                     0x0080
         /*!< Register for a call back when the peer has sent a reset on the connection         */
#define CB_CLOSE_COMPLT              0x0100
         /*!< Register for a call back when the user issued close has completed         */
#define CB_WRITE_READY               0x0200
         /*!<  Indicates that there is more room on the send queue.           */
#define ttUserSocketCBFuncPtr SAL_USER_SOCKET_CB_FN_PTR
         /*!< Call back function with parameters Socket descriptor, flags( type of the operation for which call back has been called)       */
#define ttUserSocketCBParamFuncPtr SAL_USER_SOCKET_CB_PARAM_FN_PTR
        /*! \brief Call back function with parameters Socket descriptor, event_queue, flags( type of the operation for which call back has been called).  */
/*! @}*/

/*! \ingroup coresock_typedefs
 * @{
 */
/*! \brief Call back function with parameters Socket descriptor, flags( type of the operation for which call back has been called).  */
typedef void (*SAL_USER_SOCKET_CB_FN_PTR)(int sock_fd,
                                          int flags);

/*! \ingroup coresock_typedefs
 * @{
 */
/*! \brief Call back function with parameters Socket descriptor, event_queue, flags( type of the operation for which call back has been called).  */
typedef void (*SAL_USER_SOCKET_CB_PARAM_FN_PTR)(int sock_fd,
                                          void *user_param_ptr,
                                          int flags);

/*! @}*/

/*
 * Used to register a function to call upon completion of any socket
 * event as set in flags.
 */
int sal_register_socket_cb(int sock_fd,
                           SAL_USER_SOCKET_CB_FN_PTR sock_cb_fn_ptr,
                           int flags);

/*
 * Used to unregister a callback function which was registered using
 * tfRegisterSocketCB function.
 */
int sal_unregister_socket_cb(int sock_fd,
                             int flags);

/*
 * This function is used for registering the callback for performing reading
 * on the particular socket for only once. after that it will be unregistered.
 */
int sal_one_time_sock_cb(int sock_fd,
                         SAL_USER_SOCKET_CB_FN_PTR sock_cb_fn_ptr);

/* ULive01115466
 * Used to register a function to call upon completion of any socket
 * event as set in flags. sock_cb_param_fn_ptr is a user defined pointer,
 * and is passed with an extra parameter(event queue) by the call back function.
 */
int sal_register_socket_cb_param(int sock_fd,
                           SAL_USER_SOCKET_CB_PARAM_FN_PTR sock_cb_param_fn_ptr,
                           void *user_param_ptr,
                           int flags);

/*
    This function is used to set the host name and ip address in dns
    cache.
*/
int sal_sethostbyname(SAL_PFCHAR domain_name,unsigned long ip_address);


/*! coresock_defines,structures for IPv6
 * @{
 */
#define sockaddr_in6 sal_sockaddr_in6
        /*!<sockaddr structure for ipv6    */
#define addrinfo sal_addrinfo
        /*!<addrinfo structure for IPV6  and IPV4  */
#define sockaddr_storage sal_sockaddr_storage
        /*!<sockaddr storage structure for storing ipv6 or ipv4 address*/
#define in6_addr sal_in6_addr
    /*!<in6_addr structure for storing IPV6 address of 128 bytes */
#define PSOCKADDR_IN6 SAL_PSOCKADDR_IN6
    /*!<pointer to sockaddr_in6 structure for storing IPV6 structure  */
#define PSOCKADDR_STORAGE SAL_PSOCKADDR_STORAGE
    /*!<pointer to sockaddr_storage  structure for storing either IPV6 or IPV4 address  */


#define AF_UNSPEC   SAL_AF_UNSPEC
        /*AF_UNSPEC is address family used to get both IPV4 and IPV6 address*/

#define IPPROTO_IPV6  SAL_IPPROTO_IPV6
         /*!< IPV6 protocol        */

#define SAL_AF_UNSPEC 0
         /*!< AF_UNSPEC to get both IPV4 and IPV6 address    */

/* IPV6 socket options*/
#define  IPV6_V6ONLY  SAL_IPV6_V6ONLY
         /*IPV6_V6ONLY signifies that client supports only IPV6  */
#define  SAL_IPV6_V6ONLY  0x001A
         /*v6 only option has the value 26 */

#define SAL_IPPROTO_IPV6    41
          /*!< V6 level for setting the socket options    */


#define IPV6_ADDR_LEN 16
        /*!< IPV6 address length is 16 bytes */
#define AI_PASSIVE SAL_AI_PASSIVE
        /*!< AI_PASSIVE flag when used returns address IN_ADDR_ANY or IN_ADDR_ANY6 which can be used to bind  */
#define AI_V4MAPPED SAL_AI_V4MAPPED
        /*!< USed to get a V4 mapped V6 address in format ::FFFF:x.x.x.x  */
#define AI_NUMERICHOST SAL_AI_NUMERICHOST
        /*!< hostname passed includes numeric address of the server */
#define AI_ALL SAL_AI_ALL
        /*SAL values are same as Linux values */
#define SAL_AI_PASSIVE 1
        /*!<Used by server to accept clients on any network address */
#define SAL_AI_V4MAPPED 8
        /*!<Used to get a IPV4 mapped IPV6 address */
#define SAL_AI_NUMERICHOST 4
        /*!<Supresses any potential network address lookup */
#define SAL_AI_ALL 16
        /*!<This returns IPV6 and IPV4 mapped IPV6 address
         * Must be used with SAL_AI_V4MAPPED
         */

/*! \ingroup coresock_typedefs
 * @{
 */
typedef struct sal_in6_addr
{
    SAL_BYTE s6_addr[IPV6_ADDR_LEN]; /*!< 128bit netid/hostid address in network byte order */
}sal_in6_addr;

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
    /*! SS_MAXSIZE(128) - sizeof union addr of sal_sockaddr_storage(28) ;
     *  Used for padding */

/*Union for both V4 and V6 structures */
typedef struct sal_sockaddr_storage
{
    union {
        struct sal_sockaddr_in      ipv4;
        struct sal_sockaddr_in6     ipv6;
       /*struct sockaddr  ipSockAddr;  For PC-LINT * Removing this as one more field added*/
    } addr;
    unsigned char sin6_zero[SAL_SIN6_ZERO_SIZE];

}sal_sockaddr_storage;

typedef struct sal_sockaddr_storage * SAL_PSOCKADDR_STORAGE;

#define ss_len      addr.ipv4.sin_len
#define ss_family   addr.ipv4.sin_family

/*addrinfo structure */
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

typedef const struct sal_addrinfo * SAL_PCADDRINFO;


/*hints parameter is not constant in SAL as in linux, as we need to map the flags from SAL to STD */
extern  int         sal_getaddrinfo (SAL_PFCCHAR hostname,SAL_PFCCHAR service,SAL_PADDRINFO hints,SAL_PADDRINFO *res);

extern  void        sal_freeaddrinfo (SAL_PADDRINFO src);
extern  SAL_PFCCHAR sal_inet_ntop(int family,SAL_PFCVOID src,SAL_PFCHAR dst,SAL_DWORD size);
extern  int         sal_inet_pton(int family,SAL_PFCCHAR src,SAL_PFVOID dst);
/* IPV6 changes end */


/* End of Includes for sockcb.c */
#endif

/*start of includes for  Async DNS */
typedef enum _util_dns_status_
{
    UTIL_DNS_OK = 0,                   /*0*//*dns is resolved successfully*/
    UTIL_DNS_NOT_OK = 1,               /*1*//*dns resolution msg could not be posted*/
    UTIL_DNS_NAME_RESOLVE_ERROR = 2,    /*2*//*error when resolving dns request*/
    UTIL_DNS_REQUEST_OVERLOAD = 3,      /*3*//*dns request queue was full*/
    UTIL_DNS_REQUEST_SENT = 4,          /*4*//*dns request was sent to the server*/
    UTIL_DNS_TIMED_OUT = 5              /*5*//*dns request timed out*/

}ASYNC_DNS_STATUS;

#define INVALID_DNS_HANDLE (0xFFFFFFFF)
#define     DNS_REQ_TYPE_SYNC  (0x00) /*used when dns is to be resolved synchronously*/
#define     DNS_REQ_TYPE_ASYNC  (0x01)/*used when dns is to be resolved asynchronously*/
#define     DNS_REQ_TYPE_NO_CACHE (0x02)/*used when dns is to be resolved without referring to cache entries*/

typedef void (*DNS_RESP_CB)(ASYNC_DNS_STATUS dns_status, unsigned long  dns_cb_handle , PFHOSTENT *p_host);

typedef struct _async_dns_query
{
  DNS_RESP_CB dns_resp_callback; /* input */
  unsigned long dns_handle; /* output */
}ASYNC_DNS_QUERY;

/****************************************************************************
 *
 *  Function Name : gethostbynameex
 *  Description   : This would resolve the host name with the DNS server given the fqdn and
 *                       returns the IP address synchronous or asynchronous based on dns_query_flag
 *                       set. dns_query_flag can also specify if forced dns query has to be made.
 *  Input Params  : name -  Fully qualified domain name
 *                         dns_query_flag - specifies synch/asynch and forced or not
 *  Output Params :A hostent structure containing the IP address, or NULL for synch case
 *  Changes       :
 *  Returns       : success - 0,  Failure -1
 *
 ****************************************************************************/
int gethostbynameex(char *name, int dns_query_flag, ASYNC_DNS_QUERY * async_dns_query, PFHOSTENT *p_host);
/*end of includes for  Async DNS */


#endif /* CORESOCK_H */

