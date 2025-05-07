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
*  Project Name        :
*  Task/Module Name    : BSD Sockets interface header
*  File Name           : socket.h
*  Author              : Will Fookes
*  Originated          : 19 June 2000
*
*  Description         : This file is based on RTIP sockets.h modified to
*                        remove dependencies on other RTIP headers
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.17  $$Author:   DuplockP  $$Date:   May 06 2003 15:20:16  $
*
******************************************************************************/

/*
 * Copyright (c) 1982,1985,1986,1988 Regents of the University of California.
 * All rights reserved.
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
 *  @(#)socket.h    7.13 (Berkeley) 4/20/91
 */

#ifndef __SOCKET__
#define __SOCKET__ 1


/*! \file Socket.h
 *  \brief API for Definitions related to sockets.
 *
 *  Definitions related to sockets: types, address families, options
 *  This file is based on RTIP sockets.h modified to remove dependencies on other RTIP headers.
 */

/**************
 *  Defines   *
 **************/

/*! \ingroup socket_defines 
 * @{
 * \brief  Defines added here to allow stand-alone use as apiSock.h
 */
#ifndef TRECK_USED

/* =====================================================================
*/
#ifndef __XNCONF__
#define INCLUDE_RTIP               /* must match define in core_3_0\rtip\code\xnconf.h */
            /*!< RTIP enabled    */
#define INCLUDE_TCP_TIMESTAMP 1    /* must match define in core_3_0\rtip\code\xnconf.h */
            /*!< TCP timestamp enabled    */
#define INCLUDE_DNS 1              /* must match define in core_3_0\rtip\code\xnconf.h */
            /*!< DNS enabled    */
#define INCLUDE_DNS_CACHE 1        /* must match define in core_3_0\rtip\code\xnconf.h */
            /*!< DNS cache enabled    */
#define CFG_NUDPPORTS   4          /* must match define in core_3_0\rtip\code\xnconf.h */
            /*!< configure number of UDP ports    */
#define CFG_NTCPPORTS  10          /* must match define in core_3_0\rtip\code\xnconf.h */
            /*!< configure number of TCP ports    */
#define CFG_DNS_NAME_LEN  100      /* must match define in core_3_0\rtip\code\xnconf.h */
            /*!< maximum DNS address length    */
#define CFG_MAX_HX_ADDRS  3        /* must match define in core_3_0\rtip\code\xnconf.h */
            /*!< maximum number of HX addresses    */
#define CFG_MAX_HX_ALIAS  1        /* must match define in core_3_0\rtip\code\xnconf.h */
            /*!< maximum HX aliases   */
#endif
#define INVALID_SOCKET (-1)        /*!<  BSD name for return code from socket functions */
           
/*! @} */

/*
#ifndef __OS_ENV__   No longer needed.
*/
/* #define KS_FAR             */       /* (empty) as in core_3_0\rtip\code\osenv.h */
/* #define KS_CONSTANT const   */       /* as defined in core_3_0\rtip\code\osenv.h */
/* #endif */
/**************
 *  typedefs  *
 **************/

/*! \ingroup socket_typedefs
 * @{
 */
#ifndef __RTIP_TYPES__
typedef unsigned char byte;        /* as defined in core_3_0\rtip\code\ostype.h */
typedef unsigned short word;       /* as defined in core_3_0\rtip\code\ostype.h */
#ifdef ENABLE_LP64_SUPPORT
typedef uint32_t dword;       /* as defined in core_3_0\rtip\code\ostype.h */
#else
typedef unsigned long dword;       /* as defined in core_3_0\rtip\code\ostype.h */
#endif
typedef int   *PFINT;       /* as defined in core_3_0\rtip\code\ostype.h */
typedef char  *PFCHAR;      /* as defined in core_3_0\rtip\code\ostype.h */
typedef const byte *PFCBYTE;  /* as in core_3_0\rtip\code\ostype.h */
typedef const char *PFCCHAR;  /* as in core_3_0\rtip\code\ostype.h */
#endif
/*! @} */

#ifdef _WIN32
  __declspec(dllimport) int __stdcall htons(int);
  __declspec(dllimport) int __stdcall ntohs(int);
#else /*!_WIN32*/
  extern word htons(word w);      /* in core_3_0\rtip\code\socket.c */
  extern word ntohs(word w);      /* in core_3_0\rtip\code\socket.c */
#endif /*_WIN32*/

#ifdef _WIN32
  __declspec(dllimport) int __stdcall htonl(int);
  __declspec(dllimport) int __stdcall ntohl(int);
#else
  extern dword htonl(dword dw);      /* in core_3_0\rtip\code\socket.c */
  extern dword ntohl(dword dw);      /* in core_3_0\rtip\code\socket.c */
#endif


extern int IpGetLastError(void);   /* in core_3_0\rtip\code\ipIface.c */
extern void IpClearLastError(void); /* in core_3_0\rtip\code\ipIface.c */

/*! \ingroup socket_defines
* \brief   Error codes returned by IpGetLastError
*   NB. These are closely related to the corresponding error codes
*       defined in rtip.h
*/
/* CP 13-03-02
 * Added no error value to allow an error to be cleared before a call to select
 */
#define E_NOERROR         0   /*!<   */
#define E_ADDRNOTAVAIL    1   /*!<  endpoint address not available */
#define E_ADDRINUSE       2   /*!<  address in use */
#define E_AFNOSUPPORT     3   /*!<  family not supported */
#define E_ARPFULL         4   /*!<  arp table full */
#define E_BADBAUD         5   /*!<  invalid baud rate */
#define E_BADCOMMNUM      6   /*!<  invalid comm port number */
#define E_BADDEVICE       7   /*!<  invalid device type */
#define E_BADIFACE        8   /*!<  invalid interface number */
#define E_BADMASK         9   /*!<  invalid mask (ether must not be all fs) */
#define E_BADRESP        10   /*!<  invalid ping response */
#define E_CONNREFUSED    11   /*!<  endpoint refused connection */
#define E_DESTADDREQ     12   /*!<  destination address is required */
#define E_DESTUNREACH    13   /*!<  destination unreachable (ICMP) */
#define E_FAULT          14   /*!<  invalid parameter (pointer is 0) */
#define E_IFACECLOSED    15   /*!<  interface closed */
#define E_IFACEFULL      16   /*!<  interface table full */
#define E_IFACEOPENFAIL  17   /*!<  interface open failed */
#define E_INPROGRESS     18   /*!<  operation (connect) is in progress */
                              /*       (non-blocking mode)   */
#define E_INVAL          19   /*!<  invalid function call (parameter) */
#define E_ISCONN         20   /*!<  socket is already connected */
#define E_MCASTFULL      21   /*!<  multicast table full */
#define E_MCASTNOTFOUND  22   /*!<  multicast address not found */
#define E_MFILE          23   /*!<  out of ports */
#define E_NETDOWN        24   /*!<  network is down (send failed) */
#define E_NETUNREACH     25   /*!<  network unreachable (keepalive failed) */
#define E_NOPKTS         26   /*!<  out of DCUs (packets) */
#define E_NOPROTOOPT     27   /*!<  option parameter is invalid */
#define E_NOTCONN        28   /*!<  socket is not connected */
#define E_NOTINITIALIZED 29   /*!<  RTIP not initialized (i.e. xn_rtip_init  */
                              /*      not called)   */
#define E_NOTSOCK        30   /*!<  invalid socket descriptor */
#define E_NUMDEVICE      31   /*!<  not enough devices (see CFG_NUM_ED,  */
                              /*      CFG_NUM_SMCX, NUM_3C, NUM_RS232 etc)   */
#define E_OPNOTSUPPORT   32   /*!<  socket type or specified operation not  */
                              /*      supported for this function   */
#define E_OUTPUTFULL     33   /*!<  send failed due to output list  */
                              /*      being full   */
#define E_PROBEFAIL      34   /*!<  could not determine device */
#define E_RENTRANT       35   /*!<  non-reentrancy error */
#define E_RTNOTFOUND     36   /*!<  routing table entry not found */
#define E_RTFULL         37   /*!<  routing table full */
#define E_RSCINITFAIL    38   /*!<  resource initialization failed */
#define E_SHUTDOWN       39   /*!<  illegal operation due to socket shutdown */
#define E_TIMEDOUT       40   /*!<  timeout */
#define E_TNOSUPPORT     41   /*!<  type not supported (only SOCK_STREAM and */
                              /*      SOCK_DGRAM are supported)   */
#define E_WOULDARP       42   /*!<  send needs to ARP but ARP is disabled */
                              /*      (see INCLUDE_ARP)   */
#define E_WOULDBLOCK     E_INPROGRESS  /*!<  socket non-blocking but function would    */
                                       /*      block                                     */

/*! \brief   DNS and database   */
#define E_HTABLEFULL     100  /*!<  The global host table is full */
#define E_ENTRYNOTFOUND  101  /*!<  The host table entry wasn't found */
#define E_TOOMANYSERVERS 102  /*!<  For xn_set_server_list(). Means */
                              /*     # of servers is greater than   */
                              /*      CFG_MAX_DNS_SERVERS            */
#define E_NO_RECOVERY    103  /*!<  DNS server returned error */
#define E_NAME_TOO_LONG  104  /*!<  DNS name is too long */
#define E_TRYAGAIN       105  /*!<  DNS call to socket function failed */
#define E_NODATA         106  /*!<  data not available */
#define E_NORESPONSE     107  /*!<  socket call within DNS failed; probably */
                              /*      No response recieved from server   */
#define E_NOSERVERS      108  /*!<  No server in server table */

/*! \brief   MODEM CONTROL   */
#define E_MODEMNORING     109 /*!<  No ring received in specified time */
#define E_MODEMSENDFAILED 110 /*!<  sending char failed */
#define E_MODEMBADRESP    111 /*!<  unexpected response from modem */

/*! \brief   PPP   */
#define E_PPPFULL        200  /*!<  PPP - table full  */
#define E_PPPNOTOPEN     201  /*!<  PPP - not open for IP traffic (IPCP not  */
                              /*       open)   */
#define E_PPPLINEDOWN    202  /*!<  PPP - line not up */
#define E_PPPNOLINKHDR   203  /*!<  PPP - link header missing */
#define E_PPPBADPKT      204  /*!<  PPP - bad IP packet  */
#define E_PPPTIMEDOUT    205  /*!<  PPP - LCP open timed out */
#define E_PPPNOTCLOSED   206  /*!<  PPP - previous CLOSE not done */

/*! \brief   SNMP   */
#define E_SNMPFOUND      300  /*!<  SNMP - trap manager already in table */
#define E_SNMPFULL       301  /*!<  SNMP - trap manager table full or */
                              /*         too many community names   */
#define E_SNMPNOTFOUND   302  /*!<  SNMP - trap manager not found in table */
#define E_SNMPSEND       303  /*!<  SNMP - sending the response to a request */
                              /*         failed   */

/*! \brief   WEB   */
#define E_RTFSINITFAIL   400  /*!<  WEB - RTFS - pc_memory_init failed */

/*! \brief   DHCP   */
#define E_DHCPSERVNORESP   500 /*!<  DHCP - DHCP server not responding */
#define E_DHCPSERVBADRESP  501 /*!<  DHCP - Bad response from server (NI) */
#define E_DHCPSERVNOOFFER  502 /*!<  DHCP - no DHCPOFFERS from server met */
                               /*          user's criteria   */
#define E_DHCPSERVNOACK    503 /*!<  DHCP - acknowledgement not received (NI) */
#define E_DHCPSERVNOACKNAK 504 /*!<  DHCP - nak not received (NI) */
#define E_DHCPOPNOTFOUND   505 /*!<  DHCP - option not found in server */
                               /*         response   */
#define E_DHCPOPOVERFLOW   506 /*!<  DHCP - size of option exceeds allocated */
                               /*         buffer   */
#define E_DHCPOPBADLEN     507 /*!<  DHCP - bad length (NI) */
#define E_DHCPBADPARAM     508 /*!<  DHCP - bad parmameter (NI) */

/*! \brief   NFS SERVER   */
#define E_NFSEXPORTFOUND     600  /*!<  NFS - entry already in export table  */
#define E_NFSEXPORTFULL      601  /*!<  NFS - export table is full  */
                                  /*        (CFG_NS_EXPORT_DIRS)   */
#define E_NFSEXPORTNOTFOUND  602  /*!<  NFS - entry not found export table  */
#define E_NFSNOBUFS          603  /*!<  NFS - out of server structures (svcxprt */
                                  /*        or svc_buf (CFG_NSERVERS)   */
#define E_NFSNOPROC          604  /*!<  NFS - out of procedure structures  */
                                  /*        (CFG_NUM_PROC)   */
#define E_NFSNOPROG          605  /*!<  NFS - out of program structures  */
                                  /*        (CFG_NUM_PROGRAM)   */
#define E_NFSPMAPFULL        606  /*!<  NFS - port map table full (CFG_MAX_PMAP) */
#define E_NFSREGERR          607  /*!<  NFS - program register error */
#define E_NFSUSERFOUND       608  /*!<  NFS - user already in unix user table  */
#define E_NFSUSERFULL        609  /*!<  NFS - unix user table is full  */
                                  /*      (CFG_NS_UNIX_USERS)   */
#define E_NFSUSERNOTFOUND    610  /*!<  NFS - user not found unix user table  */

/*! \brief   SMTP and POP   */
#define E_SRVBADRESP         700  /*!<  SMTP/POP3 server sent invalid response  */
                                  /*      or error response   */
#define E_SRVDOWN            701  /*!<  SMTP/POP3 server not responding */

/*! \brief   TFTP   */
#define E_REQNOTSUPPORT      702  /*!<  TFTP Server - requested from */
                                  /*      client unrecognized or not     */
                                  /*      supported (i.e. not            */
                                  /*      Read request or Write request) */
#define E_BADREQ             703  /*!<  TFTP Server - request */
                                  /*      incorrectly formatted   */
#define E_MODENOTSUPPORT     704  /*!<  TFTP Server - mode in request */
                                  /*      was unsupported or unrecognized   */
#define E_IOERR              705  /*!<  TFTP Server - file system */
                                  /*      error   */
#define E_SENDFAILED         706  /*!<  TFTP Server - send did not */
                                  /*      send the requested number   */
                                  /*      of bytes                    */
#define E_CLIERROR           707  /*!<  TFTP Server - client sent */
                                  /*      an error response   */
#define E_TFTPERROR          708  /*!<  TFTP Client - TTFTPERROR */
                                  /*      response received from   */
                                  /*      server                   */

/*! \brief   FILE I/O LAYER   */
#define E_FOPENFAILED        800  /*!<  File open failed */
#define E_FREADFAILED        801  /*!<  File read failed */
#define E_FWRITEFAILED       802  /*!<  File write failed */

/* End of added defines for stand-alone use
   =====================================================================
*/

/* enables using code as DLL          */
/* NOTE: the same define in in rtip.h */

#if (defined(INCLUDE_RTIP))
 /*! \brief    Types  */
#define SOCK_STREAM     1       /*!<  stream socket */
#define SOCK_DGRAM      2       /*!<  datagram socket */
#define SOCK_RAW        3       /*!<  raw-protocol interface */
#define SOCK_RDM        4       /*!<  reliably-delivered message */
#define SOCK_SEQPACKET  5       /*!<  sequenced packet stream */

/*! \brief    Option flags per-socket. - NOTE: options in effect for a socket
                    are stored in options field of ANYPORT structure (see rtip.h) */
#define SO_NAGLE         0x0001     /*!<  NAGLE algorithm enabled/disabled */
#define SO_TCP_STREAM    0x0002     /*!<  do not send unless can send MSS */
#define SO_REUSEADDR     0x0004     /*!<  allow local address reuse */
#define SO_KEEPALIVE     0x0008     /*!<  keep connections alive */
#define SO_MAX_UDP_QUE   0x0010     /*!<  max number of input UDP pkt to que */
#define SO_UDPCKSUM_IN   0x0020     /*!<  check UDP checksum on input pkts */
#define SO_UDPCKSUM_OUT  0x0040     /*!<  generate UDP checksum output pkts */
#define SO_LINGER        0x0080     /*!<  linger on close if data present */
#define SO_TCP_NO_COPY   0x0100     /*!<  TCP is in packet mode vs window mode */
#define SO_REUSESOCK     0x0200     /*!<  allow reuse of socket in TWAIT state */
#define SO_DEBUG         0x0400     /*!<  turn on debugging info recording  */
#define SO_DELAYED_ACK   0x0800     /*!<  delay sending ACK */
#define SO_IP_TTL        0x1000     /*!<  IP time-to-live */
#define SO_MCAST_LOOP    0x2000     /*!<  send multicast to loopback if  */
#define SO_SELECT_SIZE   0x4000     /*!<  TCP write select: wake up when */
                                    /*      specifed room in window   */
#define IO_BLOCK_OPT     0x4000     /*!<  blocking mode: set by ioctlsocket() */
                                    /*      listening to dest address (UDP only)   */

#if (INCLUDE_TCP_TIMESTAMP)
#define SO_TCP_TIMESTAMP 0x8000     /*!<  TCP timestamp option */
#endif

/*! \brief    Options for multicast  - level will always be IPPROTO_IP   
                   constants taken from Berkeley values  */
#define IP_MULTICAST_IF     9   /*!<  set/get IP multicast interface */
#define IP_MULTICAST_TTL   10   /*!<  set/get IP multicast TTL */
#define IP_MULTICAST_LOOP  11   /*!<  set/get IP multicast loopback */
#define IP_ADD_MEMBERSHIP  12   /*!<  join multicast group */
#define IP_DROP_MEMBERSHIP 13   /*!<  leave multicast group */

#define MIN_VALID_MCADDR 0xE0000000UL /*!< specifies the minimum valid MAC ID   */
#define MAX_VALID_MCADDR 0xEFFFFFFFUL /*!< specifies the maximum valid MAC ID  */
/*! @} */

/*! \ingroup socket_typedefs
 * @{
 */
/*! \brief  Structure used for manipulating linger option */
typedef struct linger
{
    int l_onoff;        /*!<  option on/off */
    int l_linger;       /*!<  linger time */
} LINGER;
typedef struct linger * PLINGER;
/*! @} */

/*! \ingroup socket_defines 
 *  \brief Level number for (get/set)sockopt() to apply to socket itself.
 * @{
 */
#define SOL_SOCKET  0x7fff      /*!<  options for socket level */

/*! \brief  Address families */
#define AF_UNSPEC   0       /*!<  unspecified */
#define AF_UNIX     1       /*!<  local to host (pipes, portals) */
#define AF_INET     2       /*!<  internetwork: UDP, TCP, etc. */
#define AF_IMPLINK  3       /*!<  arpanet imp addresses */
#define AF_PUP      4       /*!<  pup protocols: e.g. BSP */
#define AF_CHAOS    5       /*!<  mit CHAOS protocols */
#define AF_NS       6       /*!<  XEROX NS protocols */
#define AF_ISO      7       /*!<  ISO protocols */
#define AF_OSI      AF_ISO  /*!<     */
#define AF_ECMA     8       /*!<  european computer manufacturers */
#define AF_DATAKIT  9       /*!<  datakit protocols */
#define AF_CCITT    10      /*!<  CCITT protocols, X.25 etc */
#define AF_SNA      11      /*!<  IBM SNA */
#define AF_DECnet   12      /*!<  DECnet */
#define AF_DLI      13      /*!<  DEC Direct data link interface */
#define AF_LAT      14      /*!<  LAT */
#define AF_HYLINK   15      /*!<  NSC Hyperchannel */
#define AF_APPLETALK    16  /*!<  Apple Talk */
#define AF_ROUTE    17      /*!<  Internal Routing Protocol */
#define AF_LINK     18      /*!<  Link layer interface */
#define pseudo_AF_XTP   19  /*!<  eXpress Transfer Protocol (no AF) */
#define AF_INET6        20  /*!<  IPv6: UDP, TCP, etc. */
#define AF_MAX      21      /*!<  maximum address family      */

#define INADDR_ANY          0x00000000UL /*!< Any Address  */
#define INADDR_BROADCAST    0xffffffffUL /*!< Broadcast Address  */
#define INADDR_NONE         0xffffffffUL /*!< No address  */

/*! \brief   protocols   */
#define IPROTO_TCP  6 /*!< Transfer Control Protocol (TCP) */
#define IPROTO_UDP  17 /*!< User Data protocol(UDP)  */
#define IPROTO_IP   8 /*!< Internet Protocol(IP)  */

/*! @} */

/*! \ingroup socket_structs
 * @{
 */
/*! \brief  structure to store addresses in unix format    */
struct un_in_addr
{
    union
    {
        struct
        {
            byte s_b1;
            byte s_b2;
            byte s_b3;
            byte s_b4;
        } s_un_b;
        struct
        {
            word s_w1;
            word s_w2;
        } s_un_w;
        dword s_addr;
    } s_un;
};

/*! \brief  Structure used to store an IPv4 address */
struct in_addr
{
    dword s_addr;
};

 /*! \brief  Structure used by kernel to store most addresses  */
typedef struct sockaddr
{
    byte    sa_len;         /*!<  total length */
    byte    sa_family;      /*!<  address family */
    char    sa_data[14];    /*!<  actually longer; address value */
} sockaddr;
typedef struct sockaddr * PSOCKADDR;
typedef const struct sockaddr * PCSOCKADDR;

#define SIN_ZERO_SIZE 8  /*!< Used for Padding  */
/*! \brief   Structure used by kernel to store most  addresses.*/
typedef struct sockaddr_in
{
    unsigned char          sin_len;    /*!<  length of struct sockaddr_in */
    unsigned char          sin_family; /*!<  AF_INET */
    unsigned short         sin_port;   /*!<  16bit Port Number in network byte order */
    dword                  sin_addr;   /*!<  32bit netid/hostid in network byte order */
    char                   sin_zero[SIN_ZERO_SIZE];/*!<  unused */
} sockaddr_in;
typedef struct sockaddr_in * PSOCKADDR_IN;

/*! \brief   Structure used for IP add and drop membership options */
typedef struct ip_mreq
{
    struct in_addr imr_multiaddr;  /*!<  multicast group to join */
    struct in_addr imr_interface;  /*!<  local IP address for this interface */
} IP_MREQ;

typedef struct ip_mreq *PIPMREQ;

typedef struct un_in_addr *PINADDR;
/*! @} */

/*! \ingroup socket_defines 
 *  \brief   Protocol families, same as address families for now 
 * @{
 */
#define PF_UNSPEC   AF_UNSPEC  /*!< address family unspecified   */
#define PF_UNIX     AF_UNIX /*!< local to host (pipes, portals)   */
#define PF_INET     AF_INET /*!< internetwork: UDP, TCP, etc.  */
#define PF_IMPLINK  AF_IMPLINK /*!< arpanet imp addresses   */
#define PF_PUP      AF_PUP /*!< pup protocols: e.g. BSP    */
#define PF_CHAOS    AF_CHAOS /*!< mit CHAOS protocols    */
#define PF_NS       AF_NS /*!< XEROX NS protocols    */
#define PF_ISO      AF_ISO /*!< umbrella for all families used by OSI  */
#define PF_OSI      AF_ISO /*!< umbrella for all families used by OSI    */
#define PF_ECMA     AF_ECMA /*!< european computer manufacturers    */
#define PF_DATAKIT  AF_DATAKIT /*!< datakit protocols   */
#define PF_CCITT    AF_CCITT /*!< CCITT protocols, X.25 etc    */
#define PF_SNA      AF_SNA /*!<IBM SNA    */
#define PF_DECnet   AF_DECnet /*!< DECnet  */
#define PF_DLI      AF_DLI /*!< Direct data link interface    */
#define PF_LAT      AF_LAT /*!< LAT    */
#define PF_HYLINK   AF_HYLINK /*!< NSC Hyperchannel    */
#define PF_APPLETALK    AF_APPLETALK /*!<  Apple Talk    */
#define PF_ROUTE    AF_ROUTE /*!<Alias to emulate 4.4BSD   */
#define PF_LINK     AF_LINK /*!< Link-layer interface    */
#define PF_XTP      pseudo_AF_XTP   /*!<  really just proto family, no AF */
#define PF_INET6        AF_INET6 /*!< internetwork for IPv6   */
#define PF_MAX      AF_MAX /*!< Maximum address family value  */

/*! \brief    Message header for recvmsg and sendmsg calls.
 * Used value-result for recvmsg, value only for sendmsg.
 */
/* values for flag parameter (MSG_PEEK, MSG_QUEUE and MSG_WAITALL are the only    */
/* flags supported and they are supported for TCP only)                           */
#define MSG_OOB     0x1         /*!<  process out-of-band data */
#define MSG_PEEK    0x2         /*!<  peek at incoming message */
#define MSG_DONTROUTE   0x4     /*!<  send without using routing tables */
#define MSG_EOR     0x8         /*!<  data completes record */
#define MSG_TRUNC   0x10        /*!<  data discarded before delivery */
#define MSG_CTRUNC  0x20        /*!<  control data lost before delivery */
#define MSG_WAITALL 0x40        /*!<  wait for full request or error */
#define MSG_QUEUE   0x80        /*!<  just queue the buffer; dont send it */
/*! @} */

/*! \ingroup socket_structs
 * @{
 */
/*! \brief   Header for ancillary data objects in msg_control buffer.
 * Used for additional information with/about a datagram
 * not expressible by flags.  The format is a sequence
 * of message elements headed by cmsghdr structures.
 */
struct cmsghdr
{
    word    cmsg_len;       /*!<  data byte count, including hdr */
    int cmsg_level;         /*!<  originating protocol */
    int cmsg_type;          /*!<  protocol-specific type */
/* followed by  byte  cmsg_data[];   */
};
/*! @} */

/*! \ingroup socket_defines 
 * @{
 */
#define CMSG_DATA(cmsg)     ((byte *)((cmsg) + 1))
        /*!< given pointer to struct adatahdr, return pointer to data   */

#define CMSG_NXTHDR(mhdr, cmsg)                                     \
    (((caddr_t)(cmsg) + (cmsg)->cmsg_len + sizeof(struct cmsghdr) > \
        (mhdr)->msg_control + (mhdr)->msg_controllen) ?             \
        (struct cmsghdr *)NULL :                                    \
        (struct cmsghdr *)((caddr_t)(cmsg) + ALIGN((cmsg)->cmsg_len)))
     /*!< given pointer to struct adatahdr, return pointer to next adatahdr   */
    
#define CMSG_FIRSTHDR(mhdr) ((struct cmsghdr *)(mhdr)->msg_control) /*!<  */

/* ********************************************************************   */
/* select                                                                 */

/* max number of select requests; set to max number of ports but can   */
/* be cut down to conserve space in fd_set                             */
#ifdef _WIN32
#define FD_SETSIZE      64 /*!<  defined in windows socket.h */
#else
#define FD_SETSIZE (CFG_NTCPPORTS+CFG_NUDPPORTS)  /*!<  move to xnconf.h later */
#endif
/*! @} */

/*! \ingroup socket_typedefs
 * @{
 */
#ifndef __Itime     /*!<  POWERPC diab includes struct timeval in time.h */
#if defined(BCM7454) || defined(BCM7324) || defined(BCM7400S_LE)
typedef struct timeval timeval;
#else
/*! \brief   Socket timer structure  */
typedef struct timeval
{
    long tv_sec;
    long tv_usec;
} timeval;

#endif
#endif

typedef struct timeval * PTIMEVAL;
typedef const struct timeval * PCTIMEVAL;
/*! @} */

/*! \ingroup socket_defines
 * @{
 */
/*! \brief    for Treck integration */
#define TRECK_FD_SETSIZE      64
#define NBBY 8 /*!<  Number of bits in a byte */
typedef signed long fd_mask;
#define NFDBITS (sizeof(fd_mask) * NBBY)    /*!< bits per mask */
#ifndef howmany
#define howmany(x, y)   (((x) + ((y) - 1)) / (y))
#endif
/*! @} */

/*! \ingroup socket_typedefs
 * @{
 */
/*! \brief  socket file descriptor structure  */
typedef struct fd_set
{
    /*** start of RTIP fd_set struct members ***/
    int num_sockets;
    int sockets[FD_SETSIZE];
    /*** end of RTIP fd_set struct members ***/
    /*** start of TRECK fd_set struct members ***/
    fd_mask fds_bits[howmany(TRECK_FD_SETSIZE, NFDBITS)];
    /*** end of TRECK fd_set struct members ***/
} fd_set;

typedef struct fd_set * PFDSET;
/*! @} */

extern void fdSet(int socket, PFDSET fd);
extern void fdClr(int socket, PFDSET fd);
extern int  fdIsset(int socket, PFDSET fd);
extern void fdZero(PFDSET fd);

/*! \ingroup socket_defines 
 * @{
 */
#define FD_SET(socket, fd)   fdSet(socket, (PFDSET)(fd))
#define FD_CLR(socket, fd)   fdClr(socket, (PFDSET)(fd))
#define FD_ISSET(socket, fd) fdIsset(socket, (PFDSET)(fd))
#define FD_ZERO(fd)          fdZero((PFDSET)(fd))
                            
/*!  \brief  ioctlsocket command parameter values      */
#ifdef _WIN32
#define FIONBIO     (0x80000000|(((long)sizeof(unsigned long)&0x7f)<<16)|(('f')<<8)|(126)) /*!<  */
#define FIONREAD    (0x40000000|(((long)sizeof(unsigned long)&0x7f)<<16)|(('f')<<8)|(127)) /*!<  */
#else
#define FIONBIO         1L /*!<  */
#define FIONREAD        2L /*!<  */
#endif /*_WIN32 */

#define FIONWRITE       3L /*!<  */

/* ********************************************************************   */
/*! \brief    DNS and database stuff                                                 */
#define DNS_PORT    53          /*!<  Well known DNS port */
#define DOMSIZE     512         /*!<  maximum domain message size to mess with */
#define DRCODE      0x000F      /*!<  response code, see below  */
#define DQR         0x8000      /*!<  query=0, response=1  */
#define DIN         1           /*!<  ARPA internet class  */
#define DRD         0x0100      /*!<  Recursion desired  */

/*! \brief   QTYPE field of DNS query (follows the QNAME field)   */
#define DTYPEPTR    12          /*!<  a domain name ptr  */
#define DTYPEA      1           /*!<  host address resource record (RR)  */
/*! @} */

/* *************************************************************   */
/* DATABASE                                                        */

/*! \ingroup socket_structs
 * @{
 * \brief  ioctlsocket command parameter values      
 */
struct  protoent
{
    PFCHAR          p_name;         /*!<  official protocol name */
    PFCHAR * p_aliases;             /*!<  alias list */
    short           p_proto;        /*!<  protocol # */
    PFCHAR          alias;          /*!<  extended part for actual string */
};
/*! @} */

/*! \ingroup socket_typedefs   
 * @{
 */
typedef struct protoent *PFPROTOENT;
/*! @} */

/*! \ingroup socket_defines   
 * @{
 */
#define NUM_PROTOENT 20             /*!<  number of protent entries */
/*! @} */

/*! \ingroup socket_structs
 * @{
 */
/*! \brief    */
struct servent
{
    PFCHAR         s_name;          /*!<  official name of the service */
    PFCHAR *s_aliases;              /*!<  alternative names (NI) */
    int            s_port;          /*!<  port number in network byte order */
    PFCHAR         s_proto;         /*!<  name of the protocol */
};
/*! @} */

/*! \ingroup socket_typedefs
 * @{
 */
/*! \brief    */
typedef struct servent *PFSERVENT;
/*! @} */

/*! \ingroup socket_defines
 * @{
 */
#define NUM_SERVENT 135             /*!<  number of servent entries */
/*! @} */

/*! \ingroup socket_structs
 * @{
 */
/*! \brief   format of host table, host cache and structure returned by gethostbyname()  
                 and gethostbyaddr()                                                          */
struct hostentext
{
    PFCHAR          h_name;                         /*!<  official name of host             */
    PFCHAR          h_aliases[CFG_MAX_HX_ALIAS];    /*!<  alias list                            */
    word            h_addrtype;                     /*!<  host address type                 */
    word            h_length;                       /*!<  length of address                 */
    PFCHAR          h_addr_list[CFG_MAX_HX_ADDRS];  /*!<  list of addresses                 */
    dword           h_ttl;                          /*!<  Time to live for entry. */

    /* Host table part   */
    char            sz_name[CFG_DNS_NAME_LEN+1];
    struct un_in_addr  ip_addr;
    char            alias[CFG_DNS_NAME_LEN+1];
};
/*! @} */

/*! \ingroup socket_defines
 * @{
 */
#define h_addr  h_addr_list[0]              /*!<  address, for backward compat      */
/*! @} */

/*! \ingroup socket_typedefs
 * @{
 */
typedef struct hostentext *PFHOSTENT;
/*! @} */

/*! \ingroup socket_defines
 * @{
 */
#define hostent hostentext       /*!<  */
/*! @} */

/*! \ingroup socket_structs
 * @{
 */
/*! \brief   format of DNS Request/Response header; the header is followed
                 by Question section */
struct dhead
{
    word ident;
    #define  DNS_RSP_NO_ERR     0   /*!<  successful */
    #define  DNS_RSP_FMT_ERR    1   /*!<  unable to interpret inquery (internal */
                                    /*!<  DNS error - should never happen)   */
    #define  DNS_RSP_SRV_FAIL   2   /*!<  unsuccessful due to problem with */
                                    /*!<  name server   */
    #define  DNS_RSP_NAME_ERR   3   /*!<  requested name does not exist */
    #define  DNS_RSP_REFUSED    5   /*!<  server refused due to policy reasons */
    word flags;
    word qdcount;
    word ancount;
    word nscount;
    word arcount;
};

/*! \brief   Structure giving DNS Request/Response header and size  */
struct useek
{
    struct dhead h;
    byte         x[DOMSIZE];        /*!<  Question */
};
/*! @} */

/*! \ingroup socket_typedefs
 * @{
 */
typedef struct useek * PFUSEEK;
/*! @} */

/*! \ingroup socket_structs
 * @{
 */
/*! \brief   Structure giving deatils about  resource record  */
struct rrpart
{
    word  rtype;
    word  rclass;
    dword rttl;
    word  rdlength;
    byte  rdata[DOMSIZE];
};
/*! @} */

/*! \ingroup socket_structs
 * @{
 */
typedef struct rrpart *PFRRPART;
/*! @} */


/* ********************************************************************   */
/* FUNCTION DECLARATIONS                                                  */
/* ********************************************************************   */
#ifdef __cplusplus
extern "C" {
#endif

/* ********************************************************************   */
/* SOCKET function declarations                                           */

#ifdef _WIN32
/* _WIN32 definitions */
__declspec(dllimport) int  __stdcall accept (int, PSOCKADDR, PFINT);

__declspec(dllimport) int  __stdcall bind (int, PCSOCKADDR, int);
__declspec(dllimport) int  __stdcall closesocket(int socket);
__declspec(dllimport) int  __stdcall connect (int, PCSOCKADDR, int);
__declspec(dllimport) int  __stdcall ioctlsocket(int socket, long cmd, unsigned long *argp);
__declspec(dllimport) int  __stdcall getpeername (int, PSOCKADDR, PFINT);
__declspec(dllimport) int  __stdcall getsockname (int, PSOCKADDR, PFINT);
__declspec(dllimport) int  __stdcall getsockopt    (int socket, int level, int option_name,
                 PFCCHAR option_value, PFINT optionlen);
__declspec(dllimport) int  __stdcall listen (int, int);
__declspec(dllimport) int  __stdcall recv (int, PFCHAR, int, int);
__declspec(dllimport) int  __stdcall recvfrom (int, PFCHAR, int, int, PSOCKADDR, PFINT);
/*int    recvmsg (int, struct msghdr *, int);   */
__declspec(dllimport) int  __stdcall select(int fd, PFDSET fread, PFDSET fwrite, PFDSET fexception,
                     PCTIMEVAL timeout);
__declspec(dllimport) int  __stdcall sendto (int, PFCCHAR, int, int, PCSOCKADDR, int);

/*   int send (int, PFCCHAR, int, int);   */
#define send(socket, buffer, buf_len, flags)  \
    sendto((socket), (buffer), (buf_len), (flags), (PSOCKADDR)0, 0)

/*int    sendmsg (int, const struct msghdr *, int);   */
__declspec(dllimport) int  __stdcall setsockopt (int, int, int, PFCCHAR, int);
__declspec(dllimport) int  __stdcall shutdown (int, int);
__declspec(dllimport) int  __stdcall socket (int, int, int);

__declspec(dllimport) unsigned long __stdcall inet_addr (PFCCHAR string);

#else /*!_WIN32*/
/* non-WIN32 definitions */
int  accept (int, PSOCKADDR, PFINT);
int  bind (int, PCSOCKADDR, int);
int  closesocket(int socket);
int  connect (int, PCSOCKADDR, int);
int  ioctlsocket(int socket, long cmd, unsigned long *argp);
int  getpeername (int, PSOCKADDR, PFINT);
int  getsockname (int, PSOCKADDR, PFINT);
int  getsockopt    (int socket, int level, int option_name,
                 PFCCHAR option_value, PFINT optionlen);
int  listen (int, int);
int  recv (int, PFCHAR, int, int);
int  recvfrom (int, PFCHAR, int, int, PSOCKADDR, PFINT);
/*int    recvmsg (int, struct msghdr *, int);   */
int  select(int fd, PFDSET fread, PFDSET fwrite, PFDSET fexception,
                     PCTIMEVAL timeout);
int  sendto (int, PFCCHAR, int, int, PCSOCKADDR, int);

int send (int, PFCCHAR, int, int);

/*int    sendmsg (int, const struct msghdr *, int);   */
int  setsockopt (int, int, int, PFCCHAR, int);
int  shutdown (int, int);
int  socket (int, int, int);

unsigned long inet_addr (PFCCHAR string);
#endif /*_WIN32*/


PFCHAR        inet_ntoa(struct in_addr in);

#if (INCLUDE_DNS)
PFPROTOENT  getprotobynumber(int proto);
PFPROTOENT  getprotobyname(PFCHAR name);
PFSERVENT   getservbyname(PFCHAR name, PFCHAR proto);
PFSERVENT   getservbyport(int port, PFCHAR proto);

#ifdef _WIN32
PFHOSTENT WIN32gethostbyname(PFCHAR name);
#else
PFHOSTENT gethostbyname(PFCHAR name);
#endif
PFHOSTENT gethostbyaddr(PFCHAR addr, int len, int type);

#if (INCLUDE_DNS_CACHE)
int  xn_clear_host_cache(void);
#endif

PFCHAR xn_get_domain_name(void);
int    xn_set_domain_name(PFCCHAR name);

int IpGetDns(void *pBuff, USHORT buffsize);
int IpSetDns(char **pDnsAddrList);

int    xn_add_host_table_entry(PFCHAR name, dword ipaddr);
int    xn_delete_host_table_entry(PFCHAR name);

#endif  /* INCLUDE_DNS */

#ifdef __cplusplus
}
#endif

#endif /* (INCLUDE_RTIP) */

#else /* TRECK_USED */

#include "coresock.h"

#endif /* TRECK_USED */

#endif /* __SOCKET__ */

