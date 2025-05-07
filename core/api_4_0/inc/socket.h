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

/* This is for backward compatibility, avoiding changes from all components which define
   TRECK_USED and includes socket.h directly instead of coresock.h. 
   SAL_USED will be defined for all projects which uses Linux or TRECK or NCM IP stack.
   Previously it was bound with only TRECK_USED defines which cannot be defined for the 
   new IP stack using NCM component. Hence a common define is derived which can serve any
   IP stack i.e. Linux or TRECK or NCM.
   Going forward for CDI projects only SAL_USED should be defined and TRECK_USED will
   fade out slowly.
*/
#ifdef TRECK_USED
#define SAL_USED
#endif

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
#ifndef SAL_USED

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
typedef unsigned int dword; 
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


#else /* SAL_USED */

#include "coresock.h"

#endif /* SAL_USED */

#endif /* __SOCKET__ */

