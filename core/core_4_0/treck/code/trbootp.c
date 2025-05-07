/*
 * Copyright Notice:
 * Copyright Elmic Systems Japan 1997, 1998
 * Copyright Treck Incorporated 1997, 1998
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Treck Incorporated OR
 * Elmic Systems.  Copyright laws and International Treaties protect the 
 * contents of this file.  Unauthorized use is prohibited.  All rights 
 * reserved.
 *
 * Description: BOOTP Client protocol
 *
 * Filename: trbootp.c
 * Author: Odile
 * Date Created: 05/24/98
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:04:14  $
 * Author:
 * Version:  $Revision:   1.3  $
 * Description:
 *
 */ 

/* ANSI includes */
#include <string.h>

/* Intramodule includes */
#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"
#include "trglobal.h"

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT            
/* HDI includes */
#include "type.h"

/* API includes */
#include "apitype.h"
#include "apirtc.h"
#include "apixdbg.h"
#include "apiofs.h"
#endif

/* Define unreferenced macro for PC-LINT compile error suppression */
#ifdef TM_LINT
LINT_UNREF_MACRO(TM_TIMEOFFSET_TAG)
LINT_UNREF_MACRO(TM_TIMESERVER_TAG)
LINT_UNREF_MACRO(TM_NAMESERVER_TAG)
LINT_UNREF_MACRO(TM_LOGSERVER_TAG)
LINT_UNREF_MACRO(TM_QUOTESERVER_TAG)
LINT_UNREF_MACRO(TM_LPRSERVER_TAG)
LINT_UNREF_MACRO(TM_IMPRESSSERVER_TAG)
LINT_UNREF_MACRO(TM_RLPSERVER_TAG)
LINT_UNREF_MACRO(TM_HOSTNAME_TAG)
#endif/* TM_LINT */

/*
 *  BOOTP header (from RFC 1542)
 *
 * 0                   1                   2                   3
 * 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1
 * +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
 * |     op (1)    |   htype (1)   |   hlen (1)    |   hops (1)    |
 * +---------------+---------------+---------------+---------------+
 * |                            xid (4)                            |
 * +-------------------------------+-------------------------------+
 * |           secs (2)            |           flags (2)           |
 * +-------------------------------+-------------------------------+
 * |                           ciaddr (4)                          |
 * +---------------------------------------------------------------+
 * |                           yiaddr (4)                          |
 * +---------------------------------------------------------------+
 * |                           siaddr (4)                          |
 * +---------------------------------------------------------------+
 * |                           giaddr (4)                          |
 * +---------------------------------------------------------------+
 * |                                                               |
 * |                           chaddr (16)                         |
 * |                                                               |
 * |                                                               |
 * +---------------------------------------------------------------+
 * |                                                               |
 * |                           sname  (64)                         |
 * +---------------------------------------------------------------+
 * |                                                               |
 * |                           file   (128)                        |
 * +---------------------------------------------------------------+
 * |                                                               |
 * |                           vend   (64)                         |
 * +---------------------------------------------------------------+
 */


/*
 * FROM RFC 1700        Assigned Numbers                October 1994
 * BOOTP AND DHCP PARAMETERS
 *
 * The Bootstrap Protocol (BOOTP) [RFC951] describes an IP/UDP
 * bootstrap protocol (BOOTP) which allows a diskless client machine to
 * discover its own IP address, the address of a server host, and the
 * name of a file to be loaded into memory and executed.  The Dynamic
 * Host Configuration Protocol (DHCP) [RFC1531] provides a framework for
 * automatic configuration of IP hosts.  The "DHCP Options and BOOTP
 * Vendor Information Extensions" [RFC2132] describes the additions to the
 * Bootstrap Protocol (BOOTP) which can also be used as options with the
 * Dynamic Host Configuration Protocol (DHCP).
 *
 * BOOTP Vendor Extensions and DHCP Options are listed below:
 *
 */

/*
 * Option FIELDS in the vendor information area (vendFields)
 */
/*
 *    14      Merit Dump File              Client to dump and name
 *                                         the file to dump it to
 *    15      Domain Name       N          The DNS domain name of the
 *                                         client
 *    16      Swap Server       N          Swap Server addeess
 *    17      Root Path         N          Path name for root disk
 *    18      Extension File    N          Path name for more BOOTP info
 *
 *    19      Forward On/Off    1          Enable/Disable IP Forwarding
 *    20      SrcRte On/Off     1          Enable/Disable Source Routing
 *    21      Policy Filter     N          Routing Policy Filters
 *    22      Max DG Assembly   2          Max Datagram Reassembly Size
 *    23      Default IP TTL    1          Default IP Time to Live
 *    24      MTU Timeout       4          Path MTU Aging Timeout
 *    25      MTU Plateau       N          Path MTU  Plateau Table
 *    26      MTU Interface     2          Interface MTU Size
 *    27      MTU Subnet        1          All Subnets are Local
 *    28      Broadcast Address 4          Broadcast Address
 *    29      Mask Discovery    1          Perform Mask Discovery
 *    30      Mask Supplier     1          Provide Mask to Others
 *    31      Router Discovery  1          Perform Router Discovery
 *    32      Router Request    4          Router Solicitation Address
 *    33      Static Route      N          Static Routing Table
 *    34      Trailers          1          Trailer Encapsulation
 *    35      ARP Timeout       4          ARP Cache Timeout
 *    36      Ethernet          1          Ethernet Encapsulation
 *    37      Default TCP TTL   1          Default TCP Time to Live
 *    38      Keepalive Time    4          TCP Keepalive Interval
 *    39      Keepalive Data    1          TCP Keepalive Garbage
 *    40      NIS Domain        N          NIS Domain Name
 *    41      NIS Servers       N          NIS Server Addresses
 *    42      NTP Servers       N          NTP Server Addresses
 *    43      Vendor Specific   N          Vendor Specific Information
 *    44      NETBIOS Name Srv  N          NETBIOS Name Servers
 *    45      NETBIOS Dist Srv  N          NETBIOS Datagram Distribution
 *    46      NETBIOS Note Type 1          NETBIOS Note Type
 *    47      NETBIOS Scope     N          NETBIOS Scope
 *    48      X Window Font     N          X Window Font Server
 *    49      X Window Manmager N          X Window Display Manager
 *    50      Address Request   4          Requested IP Address
 *    51      Address Time      4          IP Address Lease Time
 *    52      Overload          1          Overloaf "sname" or "file"
 *    53      DHCP Msg Type     1          DHCP Message Type
 *    54      DHCP Server Id    4          DHCP Server Identification
 *    55      Parameter List    N          Parameter Request List
 *    56      DHCP Message      N          DHCP Error Message
 *    57      DHCP Max Msg Size 2          DHCP Maximum Message Size
 *    58      Renewal Time      4          DHCP Renewal (T1) Time
 *    59      Rebinding Time    4          DHCP Rebinding (T2) Time
 *    60      Class Id          N          Class Identifier
 *    61      Client Id         N          Client Identifier
 *    62      Netware/IP Domain N          Netware/IP Domain Name
 *    63      Netware/IP Option N          Netware/IP sub Options
 *   64-127  Unassigned
 *   128-154 Reserved
 *   255     End               0          None
 */

/*
 * Local macros
 */

/*
 *    Tag     Name          Data Length    Meaning
 *    ---     ----          -----------    -------
 *     0      Pad               0          None
 */
/* defined in trmacro.h */
/* #define TM_BOOT_PAD_TAG         (tt8Bit)0   *//* padding fields */
/*
 *    Tag     Name          Data Length    Meaning
 *    ---     ----          -----------    -------
 *   255     End               0          None
 */
/* defined in trmacro.h */
/* #define TM_BOOT_END_TAG         (tt8Bit)255 */ /* end of usable data */
/*
 *    Tag     Name          Data Length    Meaning
 *    ---     ----          -----------    -------
 *     1      Subnet Mask       4          Subnet Mask Value
 */
/* #define TM_SUBNETMASK_TAG  (tt8Bit)1 */ /* defined in trmacro.h */
/*
 *    Tag     Name          Data Length    Meaning
 *    ---     ----          -----------    -------
 *     2      Time Offset       4          Time Offset in Seconds from UTC
 *     2      Time Offset       4          Time Offset in Seconds from UTC
 */
#define TM_TIMEOFFSET_TAG  (tt8Bit)2

/*
 *    Tag     Name          Data Length    Meaning
 *    ---     ----          -----------    -------
 *     3      Router          N          N/4 Router addresses
 */
/*#define TM_ROUTER_TAG     (tt8Bit)3*/ /* defined in trmacro.h */

/*
 *    Tag     Name          Data Length    Meaning
 *    ---     ----          -----------    -------
 *     4      Time Server       N          N/4 Timeserver addresses
 */
#define TM_TIMESERVER_TAG  (tt8Bit)4

/*
 *    Tag     Name          Data Length    Meaning
 *    ---     ----          -----------    -------
 *     5      Name Server       N          N/4 IEN-116 Server addresses
 */
#define TM_NAMESERVER_TAG  (tt8Bit)5

/*
 *    Tag     Name          Data Length    Meaning
 *    ---     ----          -----------    -------
 *     6      Domain Server     N          N/4 DNS Server IP addresses
 */
/*#define TM_DOMAINSERVER_TAG (tt8Bit)6 */ /* in trmacro.h */

/*
 *    Tag     Name          Data Length    Meaning
 *    ---     ----          -----------    -------
 *     7      Log Server        N          N/4 Logging Server addresses
 */
/* IP addresses of N/4 MIT-LCS UDP log server */
#define TM_LOGSERVER_TAG   (tt8Bit)7 

/*
 *    Tag     Name          Data Length    Meaning
 *    ---     ----          -----------    -------
 *     8      Quotes Server     N          N/4 Quotes Server addresses
 */
#define TM_QUOTESERVER_TAG (tt8Bit)8

/*
 *    Tag     Name          Data Length    Meaning
 *    ---     ----          -----------    -------
 *     9      LPR Server        N          N/4 Printer Server addresses
 */
#define TM_LPRSERVER_TAG   (tt8Bit)9

/*
 *    Tag     Name          Data Length    Meaning
 *    ---     ----          -----------    -------
 *    10      Impress Server    N          N/4 Impress Server addresses
 */
#define TM_IMPRESSSERVER_TAG (tt8Bit)10

/*
 *    Tag     Name          Data Length    Meaning
 *    ---     ----          -----------    -------
 *   11      RLP Server        N          N/4 Ressource Location Protocol
 *                                        Server addresses
 */
#define TM_RLPSERVER_TAG   (tt8Bit)11

/*
 *    Tag     Name          Data Length    Meaning
 *    ---     ----          -----------    -------
 *    12      Hostname          N         Hostname string. Name of the client
 */
#define TM_HOSTNAME_TAG    (tt8Bit)12

/*
 *    Tag     Name          Data Length    Meaning
 *    ---     ----          -----------    -------
 *    13      Boot File Size    2          Size of boot file in 512 byte
 *                                         chunks
 */
/*#define TM_BOOTFILESIZE_TAG (tt8Bit)13*/ /* in trmacro.h*/

/*
 * DHCP messages
 */
/*
 *    Tag     Name          Data Length    Meaning
 *    ---     ----          -----------    -------
 *    53      DHCP Msg Type     1          DHCP Message Type
 */
#define TM_DHCP_MSG_TYPE   (tt8Bit)53     /* 0x35 */

/*
 * Local types
 */


/*
 * Local functions
 */
static void  tfBootpTimer (ttVoidPtr voidPtr);

static void tfBootpRecvCB(ttPacketPtr  packetPtr,
                          ttBtEntryPtr btEntryPtr);

static int  tfBootpConfig( ttVoidPtr     voidPtr,
                           int           flag,
                           unsigned char multiHomeIndex );

static int  tfBootpSendPacket (ttBtEntryPtr btEntryPtr);

#ifdef TM_USE_AUTO_IP
static int tfBootpFinish ( ttUserInterface    interfaceHandle,
                           ttUserIpAddress    ipAddress,
                           int                errorCode,
                           ttUserGenericUnion bootpParam );
#endif /* TM_USE_AUTO_IP */

/*
 * tfBootpConfig() function description
 * tfBootpConfig function pointer is stored in the device structure
 * at devBootFuncPtr.
 * When the user wants to configure the interface with the BOOTP
 * client protocol, tfConfigInterface() is called, which in turns calls
 * the device link layer open function, which in turns calls the device
 * boot function: tfBootpConfig(). Note that tfConfigInterface() prevents
 * re_entrancy as long as the configuration as not completed or failed.
 * 1. If the BOOTP client UDP socket is not opened, open it.
 * 2. Send a BOOTP request. Retransmission will be handled by
 *    tfBootpSendPacket
 * Parameter        meaning
 * voidPtr          pointer to device entry
 * flag             Open, or close
 *
 * Return value     meaning
 * TM_EINPROGRESS   success
 * TM_EMFILE        Not enough sockets
 * TM_ENOBUFS       Not enough memory
 * other error code UDP send failed
 */
static int tfBootpConfig ( ttVoidPtr     voidPtr,
                           int           flag,
                           unsigned char multiHomeIndex )
{
    ttBtEntryPtr     btEntryPtr;
    ttDeviceEntryPtr devEntryPtr;
    int              errorCode;

    devEntryPtr = (ttDeviceEntryPtr)voidPtr;
    errorCode = TM_ENOERROR;
    if (flag == TM_LL_OPEN_STARTED)
/* Open */
    {
        if ( tm_16bit_one_bit_set( devEntryPtr->devFlag, TM_DEV_IP_BOOTP ) )
        {
            errorCode = tfBtInit( devEntryPtr,
                                  TM_DHCP_NOTIFY_FUNC_NULL_PTR,
                                  (int)multiHomeIndex,
                                  TM_BT_CONF );
            if (errorCode == TM_ENOERROR)
            {
/* Allocate, fill in and send a BOOT request */
                btEntryPtr = 
                        devEntryPtr->devBtConfEntryTablePtr[multiHomeIndex];
                errorCode = tfBootpSendPacket(btEntryPtr);
                if (errorCode == TM_ENOERROR)
                {
                    errorCode = TM_EINPROGRESS;
                }
            }
        }
        else
        {
/* Need to use tfUseDhcp with TM_DEV_IP_DHCP */
            errorCode = TM_EPERM;
        }
    }
    else
/* close */
    {
        btEntryPtr = devEntryPtr->devBtConfEntryTablePtr[multiHomeIndex];
        if (btEntryPtr != (ttBtEntryPtr)0)
        {
            btEntryPtr->btDhcpState = TM_DHCPS_INIT;
            tfBtRemoveRetryTimer(btEntryPtr);

            devEntryPtr->devFlag &= ~(TM_DEV_CONNECTING | TM_DEV_IP_BOOTP);
        }
    }
    return errorCode;
}

/*
 * tfUseBootp function description:
 * 1. Check that the device entry is valid.
 * 2. If a BOOTP client socket has not been opened yet, call
 *    tfBtOpenSocket() to do so.
 * 3. Check that the interface is not opened. 
 * 4. Initialize device boot function with tfBootpConfig()
 * 5. Initialize device recv call back function with tfBootpRecvCB()
 *
 * Parameters       meaning
 * interfaceHandle  Pointer to interface
 * devNotifyFuncPtr Pointer to a user notify function (for notification of
 *                  configuration completion)
 *
 * Return value     meaning
 * TM_ENOERROR      success
 * TM_EINVAL        Invalid link layer handle
 * TM_EADDRINUSE    A UDP socket is already bound to the BOOTP client port
 * TM_EPERM         Interface is already opened. 
 * TM_EMFILE        No more sockets
 */
int tfUseBootp (ttUserInterface    interfaceHandle,
                ttDevNotifyFuncPtr notifyFuncPtr)
{
    ttDeviceEntryPtr devEntryPtr;
    int              errorCode;
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    tt32Bit     nwDevType ;
#endif

    devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
    errorCode = tfValidInterface(devEntryPtr);
    if (errorCode == TM_ENOERROR)
    {
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
        errorCode = tfGetNwTypeFromIFName(devEntryPtr->devNameArray , &nwDevType); 
        if ((errorCode == TM_ENOERROR) && (tm_context(tvBootSocketDescriptor[nwDevType]) == TM_SOCKET_ERROR))
#else
        if (tm_context(tvBootSocketDescriptor) == TM_SOCKET_ERROR)

#endif
        {
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
            errorCode = tfBtOpenSocket(devEntryPtr->devNameArray);
#else
            errorCode = tfBtOpenSocket();
#endif
        }
        if (errorCode == TM_ENOERROR)
        {
            tm_call_lock_wait(&(devEntryPtr->devLockEntry));
            if ( tm_16bit_bits_not_set( devEntryPtr->devFlag,
                                          TM_DEV_OPENED | TM_DEV_CONNECTING
                                        | TM_DEV_CONNECTED ) )
            {
                devEntryPtr->devBootFuncPtr = tfBootpConfig;
/* receive call back from tfBootpRecvCB */
                devEntryPtr->devBootRecvFuncPtr = tfBootpRecvCB;
/* User notify */
                devEntryPtr->devNotifyFuncPtr = notifyFuncPtr;
            }
            else
            {
                errorCode = TM_EPERM;
            }
            tm_call_unlock(&(devEntryPtr->devLockEntry));
        }
    }
    return errorCode;
}

/*
 * tfBootpTimer function description:
 * Retransmission timer, called by the timer interface to try and
 * and re-send a BOOTP request.
 * 1. Lock the device.
 * 2. If device not configured yet, and number of retries has not been
 *    reached send a BOOTP request and add this retry timer.
 * 3. If number of retries has been reached, reset the retry timer pointer,
 *    and notify the user of tfConfigInterface timeout.
 *
 * Parameters   Meaning
 * voidPtr      pointer to BOOT entry
 */
static void tfBootpTimer (ttVoidPtr voidPtr)
{
    ttDeviceEntryPtr    devEntryPtr;
    ttBtEntryPtr        btEntryPtr;
#ifndef TM_SINGLE_INTERFACE_HOME
    tt8Bit              mhomeIndex;
#endif /* TM_SINGLE_INTERFACE_HOME */
        
    btEntryPtr = (ttBtEntryPtr)voidPtr;
/* If BOOT client socket descriptor open */
    if (tm_context(tvBootSocketDescriptor) != TM_SOCKET_ERROR)
    {
        devEntryPtr = btEntryPtr->btDevEntryPtr;
        tm_call_lock_wait(&(devEntryPtr->devLockEntry));
#ifndef TM_SINGLE_INTERFACE_HOME
        mhomeIndex = btEntryPtr->btIndex;
#endif /* TM_SINGLE_INTERFACE_HOME */
/*
 * and if we trying to configure using BOOTP protocol
 * and device not configured yet
 */
        if (    (btEntryPtr->btRetryTimerPtr != TM_TMR_NULL_PTR)
             && (tm_16bit_one_bit_set( devEntryPtr->devFlag,
                                       TM_DEV_IP_BOOTP ))
             && (    (   tm_ip_dev_conf_flag(devEntryPtr, mhomeIndex)
                       & TM_DEV_IP_CONFIG )
                  == 0 ) )
        {
            if ( btEntryPtr->btRetries < devEntryPtr->devBtMaxRetries )
            {
                (void)tfBootpSendPacket(btEntryPtr);
            }
            else
            {
                btEntryPtr->btRetryTimerPtr = TM_TMR_NULL_PTR;
                (void)tfBtFinishConfig(btEntryPtr, TM_ETIMEDOUT);
            }
        }
        tm_call_unlock(&(devEntryPtr->devLockEntry));
    }
}

/*
 * tfBootpSendPacket() Function Description
 * 1. Get a BOOTP packet, pre-initialized with default values. Arrange
 *    for retransmission.
 * 2. Zero the options fields.
 * 2. Add boot end tag.
 * 3. Broadcast the BOOTP request.
 *
 * Parameters   Meaning
 * btEntryPtr   pointer to BOOT entry
 *
 * Return
 * TM_ENOERROR  no error
 * TM_ENOBUFS   no memory to allocate BOOTP header
 * other        from Send call
 */
static int tfBootpSendPacket (ttBtEntryPtr btEntryPtr)
{
    ttPacketPtr          packetPtr;
    ttBootHeaderPtr      bootHdrPtr;
    int                  errorCode;

/*
 * We first allocate a zero copy BOOTP buffer of length corresponding to a
 * BOOTP send request
 */
    packetPtr = tfBtGetFillHeader (btEntryPtr,
                                   TM_BOOTP_HEADER_SIZE,
                                   tfBootpTimer);
    if (packetPtr != TM_PACKET_NULL_PTR)
    {
        bootHdrPtr = (ttBootHeaderPtr)packetPtr->pktLinkDataPtr;
/*
 * We have set optMagic to the dotted decimal value 99.130.83.99, in
 * tfBtGetFillHeader().
 * RFC 1542: In this case, if the client has no information to
 * communicate to the server, the octet immediately following the magic
 * cookie SHOULD be set to the "End" tag (255) and the remaining octets
 * of the 'vend' field SHOULD be set to zero.
 * (Set to zero in tfBtGetFillHeader())
 */
        bootHdrPtr->bootOptions.optFields[0] = TM_BOOT_END_TAG;

/*
 * destination address is: IP limited Broadcast,
 *                         TM_BOOTPS_PORT (BOOTP UDP server port)
 */
        errorCode = tfBtSendPacket(packetPtr, TM_IP_LIMITED_BROADCAST, btEntryPtr->btDhcpState);
    }
    else
    {
        errorCode = TM_ENOBUFS;
    }
    return errorCode;
}

/*
 * tfBootpRecvCB() Function Description
 * Process an recvCB packet for the BOOTP client
 * 1. Lock the device
 * 2. Retrieve BOOTP information from the BOOTP header
 * 3. Remove the retry timer.
 * 4. Finish configuring the device.
 * 5. Unlock the device
 *
 * Parameters:
 * socketDescriptor socketDescritor of the BOOT socket opened in
 *                  tfBootpConfig()
 * socketCBFlags    event flag (TM_CB_RECV always, since it is the only
 *                  flag we have registered for)
 *
 * No return value
 */
static void tfBootpRecvCB ( ttPacketPtr  packetPtr,
                            ttBtEntryPtr btEntryPtr )
{
/* point to BOOT header */
    ttBootHeaderPtr     bootHdrPtr;
    tt8BitPtr           optionPtr;
    tt8BitPtr           lastOptionPtr;
#ifdef TM_USE_AUTO_IP
    ttUserGenericUnion  bootpParam;
    int                 errorCode;
#endif /* TM_USE_AUTO_IP */
    int                 optionLength;
    tt16Bit             bootFileSize;
 
    bootHdrPtr = (ttBootHeaderPtr)packetPtr->pktLinkDataPtr;
/* 
 * Gather information from the vendor specific area, if any. Check that
 * message is not a DHCP message.
 */
/* check RFC2132 compliant BOOTP vendor field */
    if (bootHdrPtr->bootOptions.optMagic == TM_BOOT_MAGIC)
    {
        optionPtr = bootHdrPtr->bootOptions.optFields;
/* Allow for options bigger than 64 bytes */
        lastOptionPtr = ((tt8BitPtr)bootHdrPtr) +
                        (int)packetPtr->pktChainDataLength - 1;
        while (   (*optionPtr != TM_BOOT_END_TAG)
               && (optionPtr <= lastOptionPtr) )
        {
            switch(*optionPtr) {
/* Fixed length field */
                case TM_BOOT_PAD_TAG:
                    optionPtr++;
                    break;
                case TM_DHCP_MSG_TYPE:
                    goto bootpRecvCBExit;
/* TFTP boot file size (for TFTP download) */
                case TM_BOOTFILESIZE_TAG:
                    optionLength = *(optionPtr+TM_BOOT_TAGCODE_SIZE);
/* Copy boot file size from &optionPtr[TM_BOOT_TAG_OFFSET] */
                    if (optionLength == 2)
                    {
                        tm_bcopy(&optionPtr[TM_BOOT_TAG_OFFSET],
                                 &bootFileSize,
                                 sizeof(tt16Bit));
                        btEntryPtr->btBootFileSize = ntohs(bootFileSize);
                    }
/* point to next tag */
                    optionPtr += optionLength+TM_BOOT_TAGCODELEN_SIZE;
                    break;
/* Domain Name Servers (BIND) */
                case TM_DOMAINSERVER_TAG:
                    optionLength = *(optionPtr+TM_BOOT_TAGCODE_SIZE);
/* copy first 2 domain name servers from &optionPtr[TM_BOOT_TAG_OFFSET] */
                    if ( optionLength >= TM_IP_ADDRESS_LENGTH )
                    {
                        tm_bcopy(&optionPtr[TM_BOOT_TAG_OFFSET],
                                 &btEntryPtr->btDns1ServerIpAddress,
                                 TM_IP_ADDRESS_LENGTH);
                    }
                    if ( optionLength >= (2 * TM_IP_ADDRESS_LENGTH) )
                    {
                        tm_bcopy(&optionPtr[TM_BOOT_TAG_OFFSET+
                                            TM_IP_ADDRESS_LENGTH],
                                 &btEntryPtr->btDns2ServerIpAddress,
                                 TM_IP_ADDRESS_LENGTH);
                    }
/* point to next tag */
                    optionPtr += optionLength+TM_BOOT_TAGCODELEN_SIZE;
                    break;
/* Domain Name */
                case TM_DOMAINNAME_TAG:
                    optionLength = *(optionPtr+TM_BOOT_TAGCODE_SIZE);
                    if ((unsigned int)optionLength < sizeof(btEntryPtr->btDomainName))
                    {
                        tm_bcopy(&optionPtr[TM_BOOT_TAG_OFFSET],
                                 &btEntryPtr->btDomainName[0],
                                 optionLength);
                        btEntryPtr->btDomainName[optionLength] = '\0';
                    }
/* point to next tag */
                    optionPtr += optionLength+TM_BOOT_TAGCODELEN_SIZE;
                    break;
                case TM_SUBNETMASK_TAG: /* Subnet Mask */
                    optionLength = *(optionPtr+TM_BOOT_TAGCODE_SIZE);
/* optionLength should be 4 bytes */
/* copy subnet mask from &optionPtr[TM_BOOT_TAG_OFFSET], set flag */
                    if (optionLength == TM_IP_ADDRESS_LENGTH)
                    {
                        tm_bcopy(&optionPtr[TM_BOOT_TAG_OFFSET],
                                 &btEntryPtr->btNetMask,
                                 TM_IP_ADDRESS_LENGTH);
                    }
/* point to next tag */
                    optionPtr += optionLength+TM_BOOT_TAGCODELEN_SIZE;
                    break;
                case TM_ROUTER_TAG: /* routers */
                    optionLength = *(optionPtr+TM_BOOT_TAGCODE_SIZE);
/* copy routing entries, set flag */
                    if (optionLength >= TM_IP_ADDRESS_LENGTH)
                    {
                        tm_bcopy(&optionPtr[TM_BOOT_TAG_OFFSET],
                                 &btEntryPtr->btDefRouter,
                                 TM_IP_ADDRESS_LENGTH);
                    }
/* point to next tag */
                    optionPtr += optionLength+TM_BOOT_TAGCODELEN_SIZE;
                    break;
                case TM_IPFORWARD_TAG:
/* Enable/disable IP forwarding at the IP level (tvIpForward) */
                    optionLength = *(optionPtr+TM_BOOT_TAGCODE_SIZE);
                    if (optionLength == 1)
                    {
                        tm_context(tvIpForward) =
                                                optionPtr[TM_BOOT_TAG_OFFSET];
                    }
/* point to next tag */
                    optionPtr += optionLength+TM_BOOT_TAGCODELEN_SIZE;
                    break;
                default:
/* pass over variable tag data */
                    optionPtr += *(optionPtr+TM_BOOT_TAGCODE_SIZE)+
                                 TM_BOOT_TAGCODELEN_SIZE;
                    break;
            } /* switch */
        } /* while */
    }/* RFC 2132 if */
    if (tm_ip_zero(bootHdrPtr->bootYiaddr))
    {
#ifdef TM_ERROR_CHECKING
        tfKernelWarning("tfBootpRecvCB", "Bad Client IP address");
#endif /* TM_ERROR_CHECKING */
        goto bootpRecvCBExit;
    }
/* TFTP server name (for TFTP download) */
    tm_bcopy( &bootHdrPtr->bootSname[0],
              &btEntryPtr->btBootSname[0],
              TM_BOOTSNAME_SIZE);
/* TFTP boot file name (for TFTP download) */
    tm_bcopy( &bootHdrPtr->bootFile[0],
              &btEntryPtr->btBootFileName[0],
              TM_BOOTFILENAME_SIZE);
/* copy my ip address (Yiaddr) in btEntry */
    tm_ip_copy( bootHdrPtr->bootYiaddr,
                btEntryPtr->btYiaddr);
/* TFTP server name (for TFTP download) */
    tm_ip_copy( bootHdrPtr->bootSiaddr,
                btEntryPtr->btBootSIpAddress);
/*
 * Finish configuring the local route
 */
    tfBtRemoveRetryTimer(btEntryPtr);
#ifdef TM_USE_AUTO_IP
    bootpParam.genVoidParmPtr = (ttVoidPtr)btEntryPtr;
/*
 * Make sure that there is not a collision detection started on that IP 
 * address 
 */
    (void)tfCancelCollisionDetection(bootHdrPtr->bootYiaddr);
/* Register the call back function for that IP address with the stack */
    errorCode = tfUseCollisionDetection( bootHdrPtr->bootYiaddr,
                                         tfBootpFinish, bootpParam );
    if (errorCode == TM_ENOERROR)
    {
        errorCode = tfStartArpSend( packetPtr->pktDeviceEntryPtr, 
                                    bootHdrPtr->bootYiaddr, 0, 0, 0);
        if (errorCode != TM_ENOERROR)
        {
/* We could not start sending probles. We will not check this. */
            (void)tfCancelCollisionDetection(bootHdrPtr->bootYiaddr);
/* To let the user take a pick at the BOOT entry (tfConfGetBootEntry()) */
            btEntryPtr->btDhcpState = TM_DHCPS_BOUND;
            (void)tfBtFinishConfig(btEntryPtr, TM_ENOERROR);
        }
    }
    else
    {
/* Collision in ARP table */
        (void)tfBtFinishConfig(btEntryPtr, errorCode);
    }
#else /* TM_USE_AUTO_IP */
/* To let the user take a pick at the BOOT entry (tfConfGetBootEntry()) */
    btEntryPtr->btDhcpState = TM_DHCPS_BOUND;
    (void)tfBtFinishConfig(btEntryPtr, TM_ENOERROR);
#endif /* TM_USE_AUTO_IP */
bootpRecvCBExit:
    return;
}

#ifdef TM_USE_AUTO_IP
static int tfBootpFinish ( ttUserInterface    interfaceHandle,
                           ttUserIpAddress    ipAddress,
                           int                errorCode,
                           ttUserGenericUnion bootpParam )
{
    ttBtEntryPtr     btEntryPtr;
    ttDeviceEntryPtr devEntryPtr;

    (void)tfCancelCollisionDetection(ipAddress);
    btEntryPtr = (ttBtEntryPtr)bootpParam.genVoidParmPtr;
    devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
/* Lock the device */
    tm_call_lock_wait(&(devEntryPtr->devLockEntry));
/* To let the user take a pick at the BOOT entry (tfConfGetBootEntry()) */
    if (errorCode == TM_ENOERROR)
    {
        btEntryPtr->btDhcpState = TM_DHCPS_BOUND;
    }
    (void)tfBtFinishConfig(btEntryPtr, errorCode);
/* UnLock the device */
    tm_call_unlock(&(devEntryPtr->devLockEntry));
    return TM_ENOERROR;
}
#endif /* TM_USE_AUTO_IP */
