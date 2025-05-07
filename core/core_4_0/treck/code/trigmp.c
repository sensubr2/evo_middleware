/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: IGMP functions
 * Filename: trigmp.c
 * Author: Odile
 * Date Created: 08/18/99
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:54  $
 * Author:
 * Version:  $Revision:   1.3  $
 * Description:
 *
 */ 

#include "trsocket.h"  /* For TM_IGMP */
#include "trmacro.h"   /* For LINT_UNUSED_HEADER */

#ifdef TM_IGMP

#include "trtype.h"
#include "trproto.h"
#include "trglobal.h"

/*
 * Introduction
 * This module contains the Treck implementation of the host extension
 * for IP multicasting, and IP hosts IGMP version 1, and version 2
 * protocol, as described in RFC 1112, and RFC 2236. The IP router
 * alert option, described in RFC 2113, is also used as required by
 * RFC 2236.
 * 
 * IP multicasting is the transmission of an IP datagram to a "host group",
 * a set of zero or more hosts identified by a single IP destination address.
 * A host group IP address is a multicast IP address, or class D IP address,
 * where the first 4 bits of the address are 1110. The range of host group
 * IP addresses (class D) are from 224.0.0.1 to 239.255.255.255.
 * Class D addresses starting with 224.0.0.x and 224.0.1.x have been reserved
 * for various permanent assignments (see RFC 1700). The range of addresses
 * between 224.0.0.1 and 224.0.0.255 are local multicast addresses (i.e. they
 * cannot be forwarded beyond the local subnet), and have been reserved
 * for the use of routing protocols and other low-level topology discovery
 * or maintenance protocols, such as gateway discovery and group membership
 * recording.
 * The membership of a host group is dynamic: hosts may join and leave groups
 * at any time.
 * 
 * IGMP (Internet Group Management Protocol) is the protocol used by IP hosts
 * to report their multicast group memberships to multicast routers. Local
 * host groups (224.0.0.0 through 224.0.0.255) memberships do not need to be
 * reported, since as indicated above they cannot be forwarded beyond the
 * local subnet. Without the IGMP protocol, a host can send multicast IP
 * datagrams, but cannot receive any.
 * 
 * Description
 * We will describe the design of the IP multicasting, and the host IP IGMP
 * protocol implementation in the Treck stack in detail in two sections:
 * 1. sending multicast packets
 * 2. IGMP protocol
 * 
 * SENDING MULTICAST PACKETS:
 * send multicast API:
 * Sending multicast packets does not require new API functions. The user
 * uses the send(), and sendto() functions on a UDP socket with a multicast
 * IP address destination.
 * 
 * IP outgoing interface for multicast packets:
 * The user can choose a per socket default interface to send multicast
 * packets by using a new setsockopt() option (IPO_MULTICAST_IF) at the
 * IPPROTO_IP level with the IP address of the outgoing interface as the
 * option value. If the user does not specify a destination interface that
 * way, then we will use a default outgoing interface if the user specified
 * a system wide one after having configured the interface with the
 * tfSetMulticastInterface() call. Otherwise the multicast sendto() will fail.
 * 
 * 
 * IP ttl for multicast packets:
 * By default the IP layer will send a multicast packet with a TTL value of 1,
 * unless the user changes the default Multicast IP ttl value for the
 * socket with a setsockopt(). A TTL value of 1, will not allow the
 * multicast IP datagram to be forwarded beyond the local subnet.
 * The option IPO_MULTICAST_TTL at the IPPROTO_IP level has been added
 * to setsockopt()/getsockopt.
 * 
 * Mapping multicast packets to layer 2 addresses:
 * No work is required here. The current tfIpBroadMcastToLan() function
 * already maps from multicast address to ethernet multicast if the
 * multicast mapping is enabled for the outgoing device. The flag enabling
 * the multicast mapping, TM_DEV_MCAST_ENB, is already documented in the
 * user's manual.
 * 
 * IGMP PROTOCOL:
 * 
 * 1. RECEIVING UDP MULTICAST PACKETS:
 * When an IP datagram whose destination IP address is a multicast address
 * arrives on an interface from the network, and that IP datagram ULP (upper
 * level protocol) is not IGMP, we need to check that the host is a member
 * of the multicast group on the interface it came in. The existing IP code
 * already performs those checks and calls tfIgmpMember() to execute the
 * check. But the actual function tfIgmpMember() need to be implemented:
 * given an interface handle, and a destination multicast IP address,
 * return TM_ENOERROR if the host is a member of the destination multicast
 * IP address on the interface it came in, return TM_ENOERROR otherwise.
 * A host is a member of a group address for a given interface, if it
 * joined that multicast group.
 * 
 * 2. RECEIVING IGMP multicast packets:
 * When IGMP packets come from the network, tfIgmpIncomingPacket() is called.
 * The packet is checked for minimum length requirements, checksum, and IGMP
 * type.
 * 
 * 3. JOINING A HOST GROUP
 * To join a host group, a user socket application will use setsockopt()
 * with the IPO_ADD_MEMBERSHIP option at the IPPROTO_IP level. The option
 * pointer points to a structure containing the IP host group address, and
 * the interface (defined by its IP address).
 * It will return TM_EINVAL if the IP host group address is not a class D
 * address, or there is no interface configured with the IP address stored
 * in the structure. It will then call tfIgmpJoinHostGroup().
 * It will return TM_EADDRINUSE, if there was a previous
 * successful IPO_ADD_MEMBERSHIP call for that host group on the same
 * interface. Otherwise, this is the first call to IPO_ADD_MEMBERSHIP for
 * the pair. The IP host group address will be added to the interface, then
 * tfEnetMcast() will be called (for a LAN interface) to add an entry to the
 * list of ethernet multicast addresses for the device, then
 * a driver specific ioctl call will be made to enable reception of that
 * multicast address.
 * This is achieved by using the driver ioctl command with the
 * TM_DEV_SET_MCAST_LIST flag, and passing a pointer
 * to a list of ethernet multicast addresses, and the number of those
 * addresses. We keep track of the list of ethernet multicast addresses, so
 * that the driver does not have to. Then an IGMP report is sent.
 * 
 * 4. TRECK STACK INITIALIZATION OF THE IGMP PROTOCOL:
 * The IGMP protocol initialization routine, tfIgmpInit() is called from
 * tfInit(). Initialize recycle list of IGMP
 * entries, tvEnetMcastMaxEntries (initialized  to TM_BUF_Q1_SIZE/8)
 * tfIgmpDevInit() called from each configured interface.
 * When a new interface is configured, the 224.0.0.1 host group will be
 * joined for that interface. If RIP is enabled, then make also that
 * interface join the 224.0.0.2 host group.
 * 
 * 
 * Limitations
 * This implementation is for IP hosts only. It does not include multicast
 * routing.
 * A host group can only be joined once on a given interface. This will
 * prevent multiple sockets on the IP host from sharing
 * the same multicast address, i.e. only one process on the IP host could
 * receive multicast packets for a given multicast destination IP address.
 * No loop back of multicast packet is allowed.
 *
 */
/*
 * local macros
 */
/* IGMP V1 response time (10 seconds) */
#define TM_IGMP_V1_RESP_TIME        10
/* IGMP entry is in the non member state (igmpState) */
#define TM_IGMP_NON_MEMBER          0
/* IGMP entry is in the idle member state (igmpState) */
#define TM_IGMP_IDLE_MEMBER         1
/* IGMP entry is in the delaying member state (igmpState) */
#define TM_IGMP_DELAYING_MEMBER     2
/* IGMP entry saw another host sending a report (igmpFlag) */
#define TM_IGMP_OTHER_GROUP_REPORT  0
/* IGMP entry was last group to report (igmpFlag) */
#define TM_IGMP_LAST_GROUP_REPORT   1
/* No IGMPv1 router present on that interface (default) */
#define TM_IGMP_DEV_NO_V1           0
/* IGMP v1 router present */
#define TM_IGMP_DEV_V1              1
/* IGMP minimum length */
#define TM_IGMP_MIN_LEN             8
/* IGMP header types */
#define TM_IGMP_QUERY               0x11
#define TM_IGMP_V2_REPORT           0x16
#define TM_IGMP_LEAVE               0x17
#define TM_IGMP_V1_REPORT           0x12

/* IP router alert option length (RFC 2113) */
#define TM_IP_ROUTER_ALERT_LEN      4
/* IP router alert option (RFC 2113) */
#define TM_IP_ROUTER_ALERT_WORD     tm_const_htonl(TM_UL(0x94040000))

/*
 * Local types.
 */


/* IGMP Network header */
typedef struct tsIgmpHeader
{
/*
 * IGMP type
 * (TM_IGMP_QUERY, TM_IGMP_V2_REPORT TM_IGMP_LEAVE, TM_IGMP_V1_REPORT )
 */
    tt8Bit                      igmphType;
/* Max response time in 10th of a second (0 for V1, which means 10) */
    tt8Bit                      igmphMaxRespTime;
/* Igmp Checksum */
    tt16Bit                     igmphChecksum;
/*
 * multicast group address (used for report, leave, or group specific query)
 */
    ttIpAddress                 igmphGroupAddress;
} ttIgmpHeader;

#define TM_IGMP_BYTES_HDR  8

typedef ttIgmpHeader TM_FAR * ttIgmpHeaderPtr;

/*
 * Local IGMP variables
 */

/*
 * Local functions:
 */
void tfIgmpTimer(ttVoidPtr voidParmPtr);

void tfIgmpV1Timer(ttVoidPtr devEntryPtr);

static ttIgmpEntryPtr tfIgmpEntry( ttIpAddress      mcastGroup,
                                   ttDeviceEntryPtr devEntryPtr );

static int tfIgmpSend(ttIgmpEntryPtr igmpEntryPtr, int type);

static tt32Bit tfIgmpRandom(tt32Bit maxTimeoutInMilliSecs);

static void tfIgmpTimerRemove(ttIgmpEntryPtr igmpEntryPtr);

static int tfIgmpEntryLeaveHostGroup( ttIgmpEntryPtr   igmpEntryPtr,
                                      ttDeviceEntryPtr devEntryPtr );

/*
 * tfIgmpJoinHostGroup Function Description
 * The tfIgmpJoinHostGroup function requests that this hosts become a member
 * of the host group identified by groupAddress on the given network
 * interface.
 * This function is called with the device locked.
 * 1. Call tfIgmpEntry() to find out if groupAddress is already in the list
 *    of IGMP entries on the interface. If it is, exit with TM_EADDRINUSE
 *    error code.
 * 2. Allocate a new ttIgmpEntry entry, zero it. Use tm_recycle_alloc().
 * 3. Fill in groupAddress, devEntryPtr, and mhomeIndex
 * 4. Call LinkLayer (*lnkMcastFuncPtr)( devEntryPtr, groupAddress,
 *                                       TM_LNK_ADD_MCAST)
 * 5. If (*lnkMcastFuncPtr)() is successful and group is not 224.0.0.1,
 *    (TM_IP_MCAST_ALL_HOSTS), call
 *    tfIgmpSend(igmpEntryPtr, TM_IGMP_V2_REPORT), and
 * 6. If no error
 * 6.1 insert new entry in queue of IGMP entries for the interface.
 * 6.2 If group is not 224.0.0.1:
 *     . set state to TM_IGMP_DELAYING_MEMBER
 *     . start a non auto timer with call back function tfIgmpTimer() to
 *       expire in a random value between 0, and
 *       tvIgmpUnsolReportIntv (10 seconds)
 *     Note that 224.0.0.1 group entry stays in the TM_IGMP_NON_MEMBER state
 *     so that we do not send a report, and ignore queries for the
 *     224.0.0.1 group.
 * 7. Else (we encountered an error) (tfEnetMcast, or allocating a packet, or
 *    tfIgmpSend), Recycle the allocated entry by calling tm_recycle_free()
 * Parameters
 * Parameter        Description
 * group Address    Multicast host group address
 * devEntryPtr      Pointer to interface to which we want to add the host
 *                  group address membership.
 * mhomeIndex       multi home index for unicast interface IP address.
 * Return value     meaning
 * TM_ENOERROR      success
 * TM_EADDRINUSE    This host group has already been added to the interface.
 * TM_ENOBUF        Not enough memory to store the new entry, or send a
 *                  report.
 *
 */
int tfIgmpJoinHostGroup (ttIpAddress      groupAddress,
                         ttDeviceEntryPtr devEntryPtr,
                         tt8Bit           mhomeIndex)
{
    ttIgmpEntryPtr      igmpEntryPtr;
    ttIgmpEntryPtr      igmpEntryHdPtr;
    ttLinkLayerEntryPtr devLinkLayerProtocolPtr;
    int                 errorCode;

    igmpEntryPtr = tfIgmpEntry(groupAddress, devEntryPtr);
    if (igmpEntryPtr == (ttIgmpEntryPtr)0)
    {
        igmpEntryPtr = (ttIgmpEntryPtr)tm_recycle_alloc( sizeof(ttIgmpEntry),
                                                         TM_RECY_IGMP );

        if (igmpEntryPtr != (ttIgmpEntryPtr)0)
        {
            errorCode = TM_ENOERROR;
            igmpEntryPtr->igmpDevPtr = devEntryPtr;
            tm_ip_copy(groupAddress, igmpEntryPtr->igmpHostGroup);
            igmpEntryPtr->igmpMhomeIndex = mhomeIndex;
            devLinkLayerProtocolPtr = devEntryPtr->devLinkLayerProtocolPtr;
            if (devLinkLayerProtocolPtr->lnkMcastFuncPtr
                                                 != TM_LL_MCAST_FUNC_NULL_PTR)
            {
                errorCode = (*(devLinkLayerProtocolPtr->lnkMcastFuncPtr))(
                                                      (ttVoidPtr)devEntryPtr,
                                                      groupAddress,
                                                      TM_LNK_ADD_MCAST );
            }
            if (errorCode == TM_ENOERROR)
            {
                if ( tm_ip_not_match(groupAddress, TM_IP_MCAST_ALL_HOSTS) )
                {
                    errorCode = tfIgmpSend(igmpEntryPtr, TM_IGMP_V2_REPORT);
                }
            }
            if (errorCode == TM_ENOERROR)
            {
                igmpEntryHdPtr = (ttIgmpEntryPtr)devEntryPtr->devIgmpPtr;
                igmpEntryPtr->igmpNextPtr = igmpEntryHdPtr;
                if (igmpEntryHdPtr != (ttIgmpEntryPtr)0)
                {
                    igmpEntryHdPtr->igmpPrevPtr = igmpEntryPtr;
                }
                devEntryPtr->devIgmpPtr = (ttVoidPtr)igmpEntryPtr;
                if ( tm_ip_not_match(groupAddress, TM_IP_MCAST_ALL_HOSTS) )
                {
                    igmpEntryPtr->igmpState = TM_IGMP_DELAYING_MEMBER;
/*
 * Initialize the time out with a random value between 0, and
 * tvIgmpUnsolReportIntv time value (in milliseconds).
 */
                    igmpEntryPtr->igmpTimerPtr = 
                        tfTimerAdd( tfIgmpTimer,
                                    (ttVoidPtr)igmpEntryPtr,
                                    tfIgmpRandom( 
                                        (tt32Bit) tm_context(tvIgmpUnsolReportIntv) * 
                                            TM_UL(1000)),
                                    0 );
                }
            }
            else
            {
                tm_recycle_free(igmpEntryPtr, TM_RECY_IGMP);
            }
        }
        else
        {
            errorCode = TM_ENOBUFS;
        }
    }
    else
    {
        errorCode = TM_EADDRINUSE;
    }
    return errorCode;
}


/*
 * tfIgmpLeaveHostGroup Function Description
 * The tfIgmpLeaveHostGroup function requests that this hosts give up its
 * membership in the host group identified by groupAddress on the given
 * network interface. This function is called with the device locked.
 * 1. Call tfIgmpEntry() to locate the group address in the list of IGMP
 *    entries for that interface.
 * 2. If groupAddress is not in the list of IGMP entries on
 *    the interface exit with TM_ENOENT error code.
 * 3. call tfIgmpEntryLeaveHostGroup()
 * Parameters
 * Parameter        Description
 * group Address    Multicast host group address
 * devEntryPtr      Pointer to interface to which we want to add the host
 *                  group address membership.
 * mhomeIndex       multi home index for unicast interface IP address.
 * Return value     meaning
 * TM_ENOERROR      success
 * TM_ENOENT        This host group was not joined on that interface
 * TM_EADDRNOTAVAIL Multicast bit not enabled, or address is not multicast IP
 * Other            As returned by device driver
 */
int tfIgmpLeaveHostGroup( ttIpAddress      groupAddress,
                          ttDeviceEntryPtr devEntryPtr )
{
    ttIgmpEntryPtr      igmpEntryPtr;
    int                 errorCode;

    igmpEntryPtr = tfIgmpEntry(groupAddress, devEntryPtr);
    if (igmpEntryPtr != (ttIgmpEntryPtr)0)
    {
        errorCode = tfIgmpEntryLeaveHostGroup(igmpEntryPtr, devEntryPtr);
    }
    else
    {
        errorCode = TM_ENOENT;
    }
    return errorCode;
}

/*
 * tfIgmpEntryLeaveHostGroup Function Description
 * The tfIgmpEntryLeaveHostGroup function requests that this hosts give up its
 * membership in the host group identified by igmpEntryPtr->igmpHostGroup
 * on the given network interface. This function is called with the device
 * locked.
 * 1. Delete the timer (if any), and change state to TM_IGMP_NON_MEMBER
 * 2. remove entry from the list of IGMP entries for that interface
 * 3. Call LinkLayer (*lnkMcastFuncPtr)( groupAddress, interfaceHandle,
 *                                       TM_LNK_DEL_MCAST)
 * 4. If multicast address is not 224.0.0.1 (TM_IP_MCAST_ALL_HOSTS) (i.e.
 *    IGMP entry state was not TM_IGMP_NON_MEMBER upon entry of this routine),
 *    and Interface used IGMP v2 (devIgmpV1Flag is TM_IGMP_DEV_NO_V1),
 *    and the last report flag in the igmp entry is set
 *    (TM_IGMP_LAST_GROUP_REPORT), generate an IGMP leave for that
 *    group address, by calling:
 *    tfIgmpSend(igmpEntryPtr, TM_IGMP_LEAVE)
 * 5. Recycle the entry, by calling tm_recycle_free().
 * Parameters
 * Parameter        Description
 * igmpEntryPtr     Pointer to igmp entry
 * devEntryPtr      Pointer to interface to which we want to add the host
 *                  group address membership.
 * mhomeIndex       multi home index for unicast interface IP address.
 * Return value     meaning
 * TM_ENOERROR      success
 * TM_ENOENT        entry not found at the link layer level
 * TM_EADDRNOTAVAIL Multicast bit not enabled, or address is not multicast IP
 * Other            As returned by device driver
 *
 */
static int tfIgmpEntryLeaveHostGroup( ttIgmpEntryPtr   igmpEntryPtr,
                                      ttDeviceEntryPtr devEntryPtr )
{
    ttIgmpEntryPtr      nextIgmpPtr;
    ttLinkLayerEntryPtr devLinkLayerProtocolPtr;
    int                 errorCode;
    tt8Bit              igmpState;

    errorCode = TM_ENOERROR;
    igmpState = igmpEntryPtr->igmpState;
    tfIgmpTimerRemove(igmpEntryPtr);
    nextIgmpPtr = igmpEntryPtr->igmpNextPtr;
    if (nextIgmpPtr != (ttIgmpEntryPtr)0)
    {
        nextIgmpPtr->igmpPrevPtr = igmpEntryPtr->igmpPrevPtr;
    }
    if (igmpEntryPtr->igmpPrevPtr != (ttIgmpEntryPtr)0)
    {
        igmpEntryPtr->igmpPrevPtr->igmpNextPtr = nextIgmpPtr;
    }
    else
    {
        devEntryPtr->devIgmpPtr = (ttVoidPtr)nextIgmpPtr;
    }
    igmpEntryPtr->igmpState = TM_IGMP_NON_MEMBER;
    devLinkLayerProtocolPtr = devEntryPtr->devLinkLayerProtocolPtr;
    if (devLinkLayerProtocolPtr->lnkMcastFuncPtr
                                         != TM_LL_MCAST_FUNC_NULL_PTR)
    {
        errorCode = (*(devLinkLayerProtocolPtr->lnkMcastFuncPtr))(
                                                  (ttVoidPtr)devEntryPtr,
                                                  igmpEntryPtr->igmpHostGroup,
                                                  TM_LNK_DEL_MCAST );
    }
    if (    (igmpState != TM_IGMP_NON_MEMBER)
         && (devEntryPtr->devIgmpV1Flag == TM_IGMP_DEV_NO_V1)
         && (igmpEntryPtr->igmpFlag == TM_IGMP_LAST_GROUP_REPORT) )
    {
        (void)tfIgmpSend(igmpEntryPtr, TM_IGMP_LEAVE);
    }
    tm_recycle_free(igmpEntryPtr, TM_RECY_IGMP);
    return errorCode;
}

/*
 * tfIgmpMember function description
 * Given a device (interface), and a destination multicast IP address,
 * returns TM_ENOERROR if the host is a member of the destination multicast
 * IP address on the interface it came in, TM_ENOENT otherwise.
 * .Lock the device
 * .call tfIgmpEntry(multicastGroup, devEntryPtr)
 * .if tfIgmpEntry() returns a non null entry pointer, set *mhomeIndexPtr
 *  with the entry mhomeIndex, and set errorCode to TM_ENOERROR.
 * .else set errorCode to TM_ENOENT.
 * .Unlock the device
 * .return errorCode.
 *
 * Parameters
 * Parameter        Description
 * devEntryPtr      Pointer to interface
 * multiCastGroup   Ip address of multicast group
 * mhomeIndexPtr    Pointer to multi home index to be filled by tfIgmpMember.
 * 
 * Return value     meaning
 * TM_ENOERROR      success
 * TM_EINVAL        Invalid interface handle
 * TM_ENETDOWN      Interface not configured yet
 * TM_EALREADY      Default multicast interface already set
 *
 */
int tfIgmpMember(  ttDeviceEntryPtr   devEntryPtr
                 , ttIpAddress        multiCastGroup
#ifndef TM_SINGLE_INTERFACE_HOME
                 , tt8BitPtr          mhomeIndexPtr
#endif /* TM_SINGLE_INTERFACE_HOME */
                 )
{
    ttIgmpEntryPtr  igmpEntryPtr;
    int             errorCode;

    tm_lock_wait(&(devEntryPtr->devLockEntry));
    igmpEntryPtr = tfIgmpEntry(multiCastGroup, devEntryPtr);
    if (igmpEntryPtr != (ttIgmpEntryPtr)0)
    {
#ifndef TM_SINGLE_INTERFACE_HOME
        *mhomeIndexPtr = igmpEntryPtr->igmpMhomeIndex;
#endif /* TM_SINGLE_INTERFACE_HOME */
        errorCode = TM_ENOERROR;
    }
    else
    {
        errorCode = TM_ENOENT;
    }
    tm_unlock(&(devEntryPtr->devLockEntry));
    return errorCode;
}



/*
 * Function description
 * Called from tfInit() if TM_IGMP is defined.
 * . tvEnetMcastMaxEntries initialized to TM_BUF_Q1_SIZE/8
 * . tvIgmpUnsolReportIntv initialized to TM_IGMP_UNSOL_REPORT_INTV
 * . tvIgmpRouterV1Timeout initialized to TM_IGMP_ROUTER_V1_TIMEOUT
 * Parameters       none
 *
 * Return value     none
 */
void tfIgmpInit(void)
{
    tm_context(tvEnetMcastBlockEntries)   = TM_DEF_ENET_MCAST_ENTRIES;
    tm_context(tvEnetMcastMaxAllocations) = TM_DEF_ENET_MCAST_ALLOCATIONS;
    tm_context(tvIgmpUnsolReportIntv)     = TM_IGMP_UNSOL_REPORT_INTV;
    tm_context(tvIgmpRouterV1Timeout)     = TM_IGMP_ROUTER_V1_TIMEOUT;
}

/*
 * Function Description
 * Called for each configured interface.
 * . Initialize mcastAddress to 224.0.0.1 (TM_IP_MCAST_ALL_HOSTS)
 * . Call tfIgmpJoinHostGroup(mcastAddress, devEntryPtr, mhomeIndex)
 * . If tfIgmpJoinHostGroup returns no error, initialize interface to use
 *   IGMP v2.
 * . If RIP is enabled, initialize mcastAddress to TM_IP_MCAST_ALL_RTRS,
 *   and call (void)tfIgmpJoinHostGroup(devEntryPtr, mhomeIndex, mcastAddress)
 * Parameters
 * Parameter   meaning
 * devEntryPtr Pointer to interface that is being configured
 * mhomeIndex  multihome index of the device slot being configured.
 */
void tfIgmpDevInit (ttDeviceEntryPtr devEntryPtr, tt8Bit mhomeIndex)
{
    int              errorCode;

    devEntryPtr->devLnkMcastAllAddresses = TM_8BIT_ZERO;
    errorCode = tfIgmpJoinHostGroup( TM_IP_MCAST_ALL_HOSTS,
                                     devEntryPtr,
                                     mhomeIndex);
    if (errorCode == TM_ENOERROR)
    {
        devEntryPtr->devIgmpV1Flag = TM_IGMP_DEV_NO_V1;
        if (tm_context(tvRipOn))
        {
            (void)tfIgmpJoinHostGroup( TM_IP_MCAST_ALL_RTRS,
                                       devEntryPtr,
                                       mhomeIndex );
        }
    }
    return;
}


/*
 * Function Description
 * Called when an interface is closed to clean up the groups associated with
 * that device.  This includes the all hosts and (possibly) the all routers
 * groups which were added when the interface was configured in tfIgmpDevInit.
 * Called with the device locked.
 * . For each multicast group associated with this device, call 
 *   tfIgmpEntryLeaveHostGroup which will remove this address from the
 *   Ethernet device and free the memory associated with this group entry.
 * Parameters
 * Parameter   meaning
 * devEntryPtr Pointer to interface that is being configured
 * mhomeIndex  multihome index of the device slot being configured.
 */
int tfIgmpDevClose (ttDeviceEntryPtr devEntryPtr)
{
    ttIgmpEntryPtr igmpEntryPtr;
    ttIgmpEntryPtr nxtIgmpEntryPtr;

    igmpEntryPtr = devEntryPtr->devIgmpPtr;
    while (igmpEntryPtr != (ttIgmpEntryPtr)0)
    {
        nxtIgmpEntryPtr = igmpEntryPtr->igmpNextPtr;
/* Leave this multicast group, which will free the memory for this entry */
        (void)tfIgmpEntryLeaveHostGroup(igmpEntryPtr, devEntryPtr);
        igmpEntryPtr = nxtIgmpEntryPtr;
    }
    return TM_ENOERROR;
}


/*
 * tfIgmpEntry Function Description
 * Called to retrieve an IGMP entry on an interface for the given mcast group.
 * Always called with the device locked.
 * . Search through the devIgmpPtr list for the devEntryPtr interface
 * . If found return pointer to the IGMP entry
 * . Otherwise return null.
 * Parameters
 * Parameter        Description
 * group Address     Multicast host group address
 * devEntryPtr            Pointer to interface
 *
 * Return value      meaning
 * (ttIgmpEntryPtr)0 No entry found
 * igmpEntryPtr      Pointer to entry
 */
static ttIgmpEntryPtr tfIgmpEntry( ttIpAddress      mcastGroup,
                                   ttDeviceEntryPtr devEntryPtr )
{
    ttIgmpEntryPtr igmpEntryPtr;

    igmpEntryPtr = devEntryPtr->devIgmpPtr;
    while (igmpEntryPtr != (ttIgmpEntryPtr)0)
    {
        if ( tm_ip_match(igmpEntryPtr->igmpHostGroup, mcastGroup) )
        {
            break;
        }
        igmpEntryPtr = igmpEntryPtr->igmpNextPtr;
    }
    return igmpEntryPtr;
}

/*
 * tfIgmpSend Function description
 * Generate an IGMP packet for membership report, or leave message. Queries
 * are not supported since we are a host:
 * 1. allocate a ttPacket/ttSharedData with minimum IP header length +
 *    router alert option length + LL header size,
 *    and TM_IGMP_MIN_LEN data size. If failed, exit with error.
 * 2. If type is TM_IGMP_V2_REPORT
 *    . If devIgmpV1Flag is not TM_IGMP_DEV_NO_V1, convert to
 *      TM_IGMP_V1_REPORT,
 *    . set last report flag in IGMP entry (TM_IGMP_LAST_GROUP_REPORT).
 * 3: Fill the IGMP header fields: with type, max resp time set to 0
 *    igmphType <- type
 *    igmphMaxRespTime <- 0
 *    igmphGroupAddress <- groupAddress from IGMP entry
 * 4. Zero checksum field, and compute IGMP checksum
 * 5. We initialize pktDeviceEntryPtr and pktMhomeIndex with values from
 *    the IGMP entry, OR the pktFlags with TM_OUTPUT_DEVICE_FLAG so that
 *    the IP layer knows the destination device and does not query the
 *    routing table.
 *    We initialize pktIpHdrLen with TM_IP_MIN_HDR_LEN+TM_IP_ROUTER_ALERT_LEN
 *    We point to IP header by subtracting the IP header length
 *    (minimum IP header length + router alert option length) from
 *    pktLinkDataPtr, and adding it to both pktLinkDataLength, and
 *    pktChainDataLength,
 *    initialize iphTtl with TM_IP_DEF_MULTICAST_TTL,
 *    iphUlp with TM_IP_IGMP, iphFlagsFragOff with 0,
 *    iphSrcAddr with the IGMP entry device/mhome address,
 *    iphDestAddr with 224.0.0.2 (TM_IP_MCAST_ALL_RTRS) for type
 *    TM_IGMP_LEAVE, otherwise iphDestAddr is groupAddress from IGMP entry.
 *    Unlock the device
 *    we call tfIpSendPacket(packetPtr, (ttLockEntryPtr)0);
 *    Relock the device
 *
 * Parameters
 * Parameter        Description
 * igmpEntryPtr      Pointer to entry
 * 
 * Return value      meaning
 * TM_ENOBUF         Not enough memory to allocate a packet
 * TM_ENETDOWN       Network is down
 */

static int tfIgmpSend(ttIgmpEntryPtr igmpEntryPtr, int type)
{
    ttPacketPtr      packetPtr;
    ttDeviceEntryPtr devEntryPtr;
    ttIgmpHeaderPtr  igmpHdrPtr;
    ttIpHeaderPtr    iphPtr;
    tt32BitPtr       iphOptionPtr;
    int              errorCode;

    packetPtr = tfGetSharedBuffer(
               (int)(TM_LL_MAX_SIZE+TM_IP_MIN_HDR_LEN+TM_IP_ROUTER_ALERT_LEN),
               (ttPktLen)TM_IGMP_MIN_LEN,
               TM_16BIT_ZERO);
    if (packetPtr != (ttPacketPtr)0)
    {
        devEntryPtr = igmpEntryPtr->igmpDevPtr;
        if (type == TM_IGMP_V2_REPORT)
        {
            if (devEntryPtr->devIgmpV1Flag != TM_IGMP_DEV_NO_V1)
            {
                type = TM_IGMP_V1_REPORT;
            }

            igmpEntryPtr->igmpFlag = TM_IGMP_LAST_GROUP_REPORT;
        }
/*
 * Fill the IGMP header fields: with type, 0 max resp time, and group address
 * from IGMP entry
 */
        igmpHdrPtr = (ttIgmpHeaderPtr)packetPtr->pktLinkDataPtr;
        igmpHdrPtr->igmphType = (tt8Bit)type;
        igmpHdrPtr->igmphMaxRespTime = 0;
        tm_ip_copy( igmpEntryPtr->igmpHostGroup,
                    igmpHdrPtr->igmphGroupAddress );
/* Zero IGMP header checksum */
        igmpHdrPtr->igmphChecksum = (tt16Bit)0;
/* Compute checksum on IGMP header */
        igmpHdrPtr->igmphChecksum = tfPacketChecksum(packetPtr,
                                               packetPtr->pktChainDataLength);
/*
 * Initialize pktDeviceEntryPtr and pktMhomeIndex with values from
 *    the IGMP entry
 */
        packetPtr->pktDeviceEntryPtr = igmpEntryPtr->igmpDevPtr;
        packetPtr->pktMhomeIndex = igmpEntryPtr->igmpMhomeIndex;
/*
 * OR the pktFlags with TM_OUTPUT_DEVICE_FLAG so that the IP layer
 * knows the destination device is valid and does not query the routing table.
 */
        packetPtr->pktFlags |=   TM_OUTPUT_DEVICE_FLAG
                               | TM_IP_DEST_ROUTE_SET;
/* Initialize pktIpHdrLen with TM_IP_MIN_HDR_LEN+TM_IP_ROUTER_ALERT_LEN */
        packetPtr->pktIpHdrLen = TM_IP_MIN_HDR_LEN + TM_IP_ROUTER_ALERT_LEN;
/* Point to new IP header */
        tm_pkt_llp_hdr(packetPtr, (TM_IP_MIN_HDR_LEN + TM_IP_ROUTER_ALERT_LEN));
        iphPtr = (ttIpHeaderPtr)packetPtr->pktLinkDataPtr;
/* initialize iphTtl with TM_IP_DEF_MULTICAST_TTL */
        iphPtr->iphTtl = TM_IP_DEF_MULTICAST_TTL;
/* Initialize iphUlp with TM_IP_IGMP */
        iphPtr->iphUlp = TM_IP_IGMP;
/* Initialize iphFlagsFragOff with 0 */
        iphPtr->iphFlagsFragOff = TM_16BIT_ZERO;
        iphOptionPtr = (tt32BitPtr)((ttCharPtr)iphPtr + TM_IP_MIN_HDR_LEN);
        *iphOptionPtr = TM_IP_ROUTER_ALERT_WORD;
        if (type == TM_IGMP_LEAVE)
        {
/*
 * Initialize iphDestAddr with 224.0.0.2 (TM_IP_MCAST_ALL_RTRS) for type
 * TM_IGMP_LEAVE,
 */
            tm_ip_copy(TM_IP_MCAST_ALL_RTRS, iphPtr->iphDestAddr);
        }
        else
        {
/* otherwise iphDestAddr is groupAddress from IGMP entry. */
            tm_ip_copy(igmpEntryPtr->igmpHostGroup, iphPtr->iphDestAddr);
        }
/* Initialize iphSrcAddr with the IGMP entry device/mhome address */
        tm_ip_copy( tm_ip_dev_addr( packetPtr->pktDeviceEntryPtr,
                                    packetPtr->pktMhomeIndex ),
                     iphPtr->iphSrcAddr );
/* UNLOCK the device before sending */
        tm_call_unlock(&(devEntryPtr->devLockEntry));
        errorCode = tfIpSendPacket(packetPtr, (ttLockEntryPtr)0);
/* RELOCK the device after sending */
        tm_call_lock_wait(&(devEntryPtr->devLockEntry));
    }
    else
    {
        errorCode = TM_ENOBUFS;
    }
    return errorCode;
}

/*
 * tfIgmpTimer function description
 * Called by the timer execute thread to re-send a report, in case the
 * first one is lost. Timer Expired, send report, set flag:
 *   . Lock the device
 *   . If IgmpEntry Timer pointer is non null (Delaying member state),
 *     and has not been re-initialized:
 *     . call tfIgmpSend(igmpEntryPtr, TM_IGMP_V2_REPORT);
 *     . set state to TM_IGMP_IDLE_MEMBER
 *     . Reset igmp entry timer pointer.
 *   . Unlock the device
 *   . Return.
 */
void tfIgmpTimer(ttVoidPtr voidParmPtr)
{
    ttTimerPtr       tmrPtr;
#ifdef TM_LOCK_NEEDED
    ttDeviceEntryPtr devEntryPtr;
#endif /* TM_LOCK_NEEDED */
#define igmpEntryPtr    ((ttIgmpEntryPtr)voidParmPtr)

#ifdef TM_LOCK_NEEDED
    devEntryPtr = igmpEntryPtr->igmpDevPtr;
#endif /* TM_LOCK_NEEDED */
    tm_call_lock_wait(&(devEntryPtr->devLockEntry));
    tmrPtr = igmpEntryPtr->igmpTimerPtr;
    if ( (tmrPtr != (ttTimerPtr)0) && tm_timer_not_reinit(tmrPtr) )
    {
        igmpEntryPtr->igmpState = TM_IGMP_IDLE_MEMBER;
        igmpEntryPtr->igmpTimerPtr = (ttTimerPtr)0;
        (void)tfIgmpSend(igmpEntryPtr, TM_IGMP_V2_REPORT);
    }
    tm_call_unlock(&(devEntryPtr->devLockEntry));
    return;
#undef igmpEntryPtr
}

/*
 * tfIgmpV1Timer Function description
 * Timer added when any v1 query is received on the interface.
 * When this timer expires reset the devEntryPtr->devIgmpV1Flag to
 * TM_IGMP_DEV_NO_V1, and reset the devIgmpV1TmrPtr.
 * If timer has not already been reset, or re-initialized:
 * . Lock the device
 * . reset devIgmpV1TmrPtr
 * . set devIgmpV1Flag to TM_IGMP_DEV_NO_V1
 * . Unlock the device
 */
void tfIgmpV1Timer(ttVoidPtr interfaceHandle)
{
    ttTimerPtr       tmrPtr;
    ttDeviceEntryPtr devEntryPtr;

    devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
    tm_call_lock_wait(&(devEntryPtr->devLockEntry));
    tmrPtr = devEntryPtr->devIgmpV1TmrPtr;
    if ( (tmrPtr != (ttTimerPtr)0) && tm_timer_not_reinit(tmrPtr) )
    {
        devEntryPtr->devIgmpV1TmrPtr = (ttTimerPtr)0;
        devEntryPtr->devIgmpV1Flag = TM_IGMP_DEV_NO_V1;
    }
    tm_call_unlock(&(devEntryPtr->devLockEntry));
}

/*
 * tfIgmpIncomingPacket Function Description
 * Called when an IGMP packet is received from the network.
 * 1. Check that the IGMP length is at least 8 bytes (TM_IGMP_MIN_LEN).
 * 2. Make packet point to IGMP header, save IGMP length.
 * 3. Check the IGMP checksum. Lock the device packet is coming from.
 * 4. case statement for the following IGMP fields
 *    4.1  TM_IGMP_QUERY
 *         Initialize local max Response time with IGMP header value.
 *         4.1.1 If igmphMaxRespTime is 0, request comes from a version 1
 *              router:
 *              . validate IGMP query, by checking that header group address
 *                igmphGroupAddress is 0, and that packet destination is
 *                224.0.0.1 (TM_IP_MCAST_ALL_HOSTS)
 *              . If IGMP query is valid:
 *                add or re-initialize (if already added) the device v1
 *                router timer to tvIgmpRouterV1Timeout*1000 milliseconds,
 *                and set the device devIgmpV1Flag to TM_IGMP_DEV_V1.
 *                Initialize max response time to TM_IGMP_V1_RESP_TIME
 *                (10 seconds)
 *         4.1.2. else
 *              . validate IGMP query, by checking that igmphGroupAddress is
 *                0, or igmphGroupAddress is multicast
 *              . If Igmp query is valid, convert in seconds (IGMP header
 *                value is in 10th of second), otherwise reset to zero.
 *         4.1.3. If max response time is non zero (IGMP query v1 or v2
 *                is valid):
 *              loop through all entries in the device list, and for each
 *              entry:
 *              If state is not TM_IGMP_NON_MEMBER and IGMP group address
 *              matches the IGMP entry group address (i.e. either it is 0, or
 *              the same):
 *              . Initialize the response time with a random value between 0
 *                and max response time value.
 *              . If state is TM_IGMP_IDLE_MEMBER, add a per IGMP entry timer,
 *                and set the state to TM_IGMP_DELAYING_MEMBER
 *              . Else, if state is TM_IGMP_DELAYING_MEMBER, re-initialize
 *                the timer if max response time is < current timer.
 *     4.2 TM_IGMP_LEAVE (version 2 only)
 *         Ignore (we are not a multicast router).
 *     4.3 TM_IGMP_V2_REPORT
 *         TM_IGMP_V1_REPORT
 *         Call tfIgmpEntry() with the IGMP header group address, to
 *         get the IGMP entry being reported. If entry is found, and
 *         IGMP entry state is TM_IGMP_DELAYING_MEMBER,
 *         delete the timer, reset timer field, clear the last
 *         entry to report flag in the IGMP entry, and set state to
 *         TM_IGMP_IDLE_MEMBER.
 * 5. Unlock the device
 * 6. If the user uses raw sockets
 *      give the packet to the raw socket, after pointing to the IP header
 *    else
 *      free the packet.
 * Parameters
 * Parameter    Description
 * packetPtr    Pointer to ttPacket containing the IGMP incoming data.
 *              packetPtr->pktLinkDataPtr points to the IP header,
 *              packetPtr->pktTotalLength is the length of the IP packet.
 *              packetPtr->pktSpecDestIpAddr contains the IP multicast
 *              destination address, and packetPtr->pktSrcIpAddr
 *              contains the source address of the IGMP datagram.
 *              packetPtr->pktFlags indicates that the destination
 *              IP address is multicast. packetPtr->pktIpHdrLen contains
 *              the IP header length in bytes
 *              (so that we know whether there are options)
 * Return
 * NONE
 */
void tfIgmpIncomingPacket(ttPacketPtr packetPtr)
{
    ttIgmpHeaderPtr   igmpHdrPtr;
    ttIgmpEntryPtr    igmpEntryPtr;
    ttDeviceEntryPtr  devEntryPtr;
    ttIpAddress       groupIpAddress;
    tt32Bit           timeout;
    tt32Bit           maxResponseTime;
    ttPktLen          igmpLength;
    tt16Bit           ipHdrLen;

/* IP header length */
    ipHdrLen = packetPtr->pktIpHdrLen;
/* Point to IGMP header, update pktLinkDataLength, and pktChainDataLength */
    tm_pkt_ulp_hdr(packetPtr, ipHdrLen);
#ifdef TM_USE_DRV_SCAT_RECV
/* If IGMP header is not contiguous, make it contiguous */
    if (tm_pkt_hdr_is_not_cont(packetPtr, TM_IGMP_BYTES_HDR))
    {
        packetPtr = tfContiguousSharedBuffer(packetPtr, TM_IGMP_BYTES_HDR);
        if (packetPtr == (ttPacketPtr)0)
        {
            goto igmpIncomingExit;
        }
    }
#endif /* TM_USE_DRV_SCAT_RECV */
/* IGMP length from packet/IP information */
    igmpLength = packetPtr->pktChainDataLength;
/* Check that the IGMP length is at least 8 bytes (TM_IGMP_MIN_LEN) */
    if (igmpLength >= (ttPktLen)(TM_IGMP_MIN_LEN))
    {
/* Save pointer to IGMP header */
        igmpHdrPtr = (ttIgmpHeaderPtr)(packetPtr->pktLinkDataPtr);
/* Check that the IGMP checksum is valid. */
        if ( tfPacketChecksum(packetPtr, igmpLength) == (tt16Bit)0 )
        {
            devEntryPtr = packetPtr->pktDeviceEntryPtr;
            tm_ip_copy(igmpHdrPtr->igmphGroupAddress, groupIpAddress);
            tm_call_lock_wait(&(devEntryPtr->devLockEntry));
            switch (igmpHdrPtr->igmphType)
            {
                case TM_IGMP_QUERY:
                    maxResponseTime = (tt32Bit)igmpHdrPtr->igmphMaxRespTime;
                    if (maxResponseTime == TM_UL(0))
                    {
/*
 * Query from a version 1 multicast router:
 * check that IGMP header group address igmphGroupAddress is 0, and
 * that packet destination is 224.0.0.1 (TM_IP_MCAST_ALL_HOSTS)
 */
                        if (    tm_ip_zero(groupIpAddress)
                             && tm_ip_match( packetPtr->pktSpecDestIpAddress,
                                             TM_IP_MCAST_ALL_HOSTS ) )
                        {
/*
 * add or re-initialize (if already added) the device v1
 * router timer to tvIgmpRouterV1Timeout*1000 milliseconds,
 * and set the device devIgmpV1Flag to TM_IGMP_DEV_V1.
 */
                            timeout =
                                  (tt32Bit)tm_context(tvIgmpRouterV1Timeout)
                                * TM_UL(1000);
                            if (devEntryPtr->devIgmpV1TmrPtr == (ttTimerPtr)0)
                            {
                                devEntryPtr->devIgmpV1TmrPtr = tfTimerAdd(
                                                                tfIgmpV1Timer,
                                                                devEntryPtr,
                                                                timeout,
                                                                0);
                            }
                            else
                            {
                                tm_timer_new_time (devEntryPtr->devIgmpV1TmrPtr,
                                                   timeout );
                            }
                            devEntryPtr->devIgmpV1Flag = TM_IGMP_DEV_V1;
/* Initialize max response time to TM_IGMP_V1_RESP_TIME */
                            maxResponseTime = 
                                TM_IGMP_V1_RESP_TIME * TM_UL(1000);
                        }
                    }
                    else
                    {
/* Query from a version 2 multicast router */
                        if (    tm_ip_zero(groupIpAddress)
                             || tm_ip_is_multicast(groupIpAddress) )
                        {
                            maxResponseTime *= TM_UL(100); /* In milliseconds */
                        }
                        else
                        {
                            maxResponseTime = 0; /* invalid query */
                        }
                    }
                    if (maxResponseTime != 0)
                    {
/* Valid query */
                        igmpEntryPtr = devEntryPtr->devIgmpPtr;
                        while (igmpEntryPtr != (ttIgmpEntryPtr)0)
                        {
                            if (   (    tm_ip_zero(groupIpAddress)
                                     || tm_ip_match(
                                                 igmpEntryPtr->igmpHostGroup,
                                                 groupIpAddress) )
                                 && (    igmpEntryPtr->igmpState
                                      != TM_IGMP_NON_MEMBER ) )
/*
 * Query is non specific, or found a specific query match, and state is
 * either delaying member or idle member
 */
                            {
/*
 * If state is TM_IGMP_IDLE_MEMBER, add a per IGMP entry timer
 * Else, if state is TM_IGMP_DELAYING_MEMBER, reset the timer
 * if max response time is < current timer.
 */
#ifdef TM_ERROR_CHECKING
                                if (     (    igmpEntryPtr->igmpTimerPtr
                                           == (ttTimerPtr)0 )
                                     &&  (    igmpEntryPtr->igmpState
                                           != TM_IGMP_IDLE_MEMBER ) )
                                {
                                    tfKernelWarning("tfIgmpIncomingPacket",
                         "IGMP entry in delaying member state with no timer");
                                }
#endif /* TM_ERROR_CHECKING */
                                timeout = tfIgmpRandom(maxResponseTime);
                                if (    igmpEntryPtr->igmpTimerPtr
                                     == (ttTimerPtr)0 )
                                {
                                    igmpEntryPtr->igmpState =
                                                     TM_IGMP_DELAYING_MEMBER;
                                    igmpEntryPtr->igmpTimerPtr =
                                            tfTimerAdd( tfIgmpTimer,
                                                        igmpEntryPtr,
                                                        timeout,
                                                        0);
                                }
                                else
                                {
                                    if (maxResponseTime
                                        < tfTimerMsecLeft(
                                            igmpEntryPtr->igmpTimerPtr))
                                    {
                                        tm_timer_new_time (
                                                   igmpEntryPtr->igmpTimerPtr,
                                                   timeout);
                                    }
                                }
                            }

/* Move to next group on this device */                        
                            igmpEntryPtr = igmpEntryPtr->igmpNextPtr;
                        }
                    }
                    break;
                case TM_IGMP_V2_REPORT:
                case TM_IGMP_V1_REPORT:
/*
 * Call tfIgmpEntry() with the IGMP header group address, to
 * get the IGMP entry being reported.
 */
                    igmpEntryPtr = tfIgmpEntry(groupIpAddress, devEntryPtr);
                    if (igmpEntryPtr != (ttIgmpEntryPtr)0)
/* Entry found */
                    {
                        tfIgmpTimerRemove(igmpEntryPtr);
/* Other host last report */
                        igmpEntryPtr->igmpFlag = TM_IGMP_OTHER_GROUP_REPORT;
                    }
                    break;
                case TM_IGMP_LEAVE:
/* Ignore on a host */
                default:
                    break;
            }
            tm_call_unlock(&(devEntryPtr->devLockEntry));
        }
    }
#ifdef TM_USE_RAW_SOCKET
/* Point to IP header */
    tm_pkt_llp_hdr(packetPtr, ipHdrLen);
    tfRawIncomingPacket(packetPtr);
#else /* !TM_USE_RAW_SOCKET */
    tfFreePacket(packetPtr, TM_SOCKET_UNLOCKED);
#endif /* TM_USE_RAW_SOCKET */
#ifdef TM_USE_DRV_SCAT_RECV
igmpIncomingExit:
#endif /* TM_USE_DRV_SCAT_RECV */
    return;
}

/*
 * tfIgmpSetSockOpt function description:
 * Function called from setsockopt() for an IGMP IP_PROTOIP level socket
 * option.
 * switch on optName:
 *
 * IPO_MULTICAST_TTL  specify the IP ttl for outgoing multicast datagrams
 * argument type is at least an unsigned char
 * . verify that option length is sizeof(unsigned char)
 * . copy argument to socIpMcastTtl.
 *
 * IPO_MULTICAST_IF:
 * specify configured IP address of outgoing interface for multicast
 * UDP datagrams sent on this socket. A zero IP address parameter
 * indicates that the user want to reset the multicast socket outgoing
 * interface.
 * data type: struct in_addr
 *
 * . Verify that option length is at least sizeof(struct in_addr)
 * . If address option is zero IP address, set socMcastDevPtr to null pointer.
 * . otherwise find matching interface:
 * . If valid interface, set in socMcastDevPtr, and socMcastMhomeIndex
 * . If invalid interface return TM_EINVAL.
 *
 * IPO_DROP_MEMBERSHIP/IPO_ADD_MEMBERSHIP:
 * . Verify that optionLength is sizeof(struct ip_mreq) otherwise exit
 *   with TM_EINVAL error code.
 * . If imrPtr->imr_multiaddr.s_addr is not a class D address,
 *   exit with TM_EINVAL error code
 * . If imrPtr->imr_interface.s_addr is non-zero, then find the matching
 *   interface.
 *   devEntryPtr = tfIfaceMatch( imrPtr->imr_interface.s_addr,
 *                               tfMhomeAddrMatch,
 *                               mhomeIndex );
 *. If imrPtr->imr_interface.s_addr is zero, find the interface through the
 *  routing table
 *. If invalid interface exit with TM_EINVAL errorCode.
 *. Lock the interface
 *. If option is IPO_ADD_MEMBERSHIP, call
 *   tfIgmpJoinHostGroup(imrPtr->imr_multiaddr.s_addr, devEntryPtr,
 *                       mhomeIndex);
 *  Otherwise call:
 *    tfIgmpLeaveHostGroup(imrPtr->imr_multiaddr.s_addr, devEntryPtr);
 *. unlock the interface
 *
 * Returns:
 * IPO_MULTICAST_TTL
 * Return value     meaning
 * TM_ENOERROR      success
 * TM_EINVAL        Invalid option length
 * IPO_MULTICAST_IF
 * Return value     meaning
 * TM_ENOERROR      success
 * TM_EINVAL        Invalid option length, or interface
 * IPO_ADD_MEMBERSHIP
 * Return value     meaning
 * TM_ENOERROR      success
 * TM_EINVAL        Invalid interface IP address
 * TM_EADDRINUSE    This host group has already been added to the interface.
 * TM_ENOBUF        Not enough memory to store the new entry.
 *
 * IPO_DROP_MEMBERSHIP
 * Return value     meaning
 * TM_ENOERROR      success
 * TM_EINVAL        Invalid interface IP address
 * TM_ENOENT        This host group had not been added to the interface
 */
int tfIgmpSetSockOpt ( ttSocketEntryPtr   socketEntryPtr,
                       int                optionName,
                       ttConstCharPtr     optionValuePtr,
                       int                optionLength )
{
    ttDeviceEntryPtr    devEntryPtr;
    ttRtCacheEntry      rtCache;
    ttRtCacheEntryPtr   rtcPtr;
    ttIpAddress         ipAddress;
    tt8Bit              mhomeIndex;
    int                 errorCode;
#define imrPtr ((struct ip_mreq TM_FAR *)(optionValuePtr))

    errorCode = TM_ENOERROR;
    mhomeIndex = 0;
    switch (optionName)
    {
        case IPO_MULTICAST_TTL:
/* IPO_MULTICAST_TTL  specify the IP ttl for outgoing multicast datagrams */
            if (optionLength < (int)sizeof(unsigned char))
            {
/* Verify that option length is sizeof(unsigned char) */
                errorCode = TM_EINVAL;
            }
            else
            {
/* Copy argument to socIpMcastTtl. */
                socketEntryPtr->socIpMcastTtl =
                                 *((unsigned char TM_FAR *)(optionValuePtr));
            }
            break;
        case IPO_MULTICAST_IF:
            if (optionLength < (int)sizeof(struct in_addr))
            {
/* Verify that option length is at least sizeof(struct in_addr) */
                errorCode = TM_EINVAL;
            }
            else
            {
                tm_ip_copy(
                        ((struct in_addr TM_FAR *)(optionValuePtr))->s_addr,
                        ipAddress );
                if (tm_ip_zero(ipAddress))
                {
/* If address option is zero IP address, set socMcastDevPtr to null pointer */
                    socketEntryPtr->socMcastDevPtr = (ttDeviceEntryPtr)0;
                }
                else
                {
/* Otherwise find matching interface */
#ifdef TM_SINGLE_INTERFACE_HOME
                    devEntryPtr = tfIfaceConfig(0);
                    if ( devEntryPtr != (ttDeviceEntryPtr)0 )
                    {
                        if ( !tm_ip_match( ipAddress,
                                           tm_ip_dev_addr(devEntryPtr, 0)) )
                        {
                            devEntryPtr = (ttDeviceEntryPtr)0;
                        }
                    }
                    mhomeIndex = 0;
#else /* TM_SINGLE_INTERFACE_HOME */
                    devEntryPtr = tfIfaceMatch(ipAddress, tfMhomeAddrMatch,
                                               &mhomeIndex);
#endif /* TM_SINGLE_INTERFACE_HOME */
                    if ( devEntryPtr == (ttDeviceEntryPtr)0 )
                    {
/* Invalid interface, return TM_EINVAL */
                        errorCode = TM_EINVAL;
                    }
                    else
                    {
/* If valid interface, set in socMcastDevPtr, and socMcastMhomeIndex */
                        socketEntryPtr->socMcastDevPtr = devEntryPtr;
                        socketEntryPtr->socMcastMhomeIndex = mhomeIndex;
                    }
                }
            }
            break;
        case IPO_ADD_MEMBERSHIP:
        case IPO_DROP_MEMBERSHIP:
/*
 * IPO_DROP_MEMBERSHIP/IPO_ADD_MEMBERSHIP:
 * . If imrPtr->imr_interface.s_addr is non-zero, then find the matching
 *   interface.
 *   devEntryPtr = tfIfaceMatch( imrPtr->imr_interface.s_addr,
 *                               tfMhomeAddrMatch, mhomeIndex );
 *. If imrPtr->imr_interface.s_addr is zero, find the interface through the
 *  routing table
 *. If invalid interface exit with TM_EINVAL errorCode.
 *. Lock the interface
 *. If option is IPO_ADD_MEMBERSHIP, call
 *   tfIgmpJoinHostGroup(imrPtr->imr_multiaddr.s_addr, devEntryPtr, mhomeIndex);
 *  Otherwise call:
 *    tfIgmpLeaveHostGroup(imrPtr->imr_multiaddr.s_addr, devEntryPtr);
 *. unlock the interface
 *
 */
            if (optionLength < (int)sizeof(struct ip_mreq))
            {
/* Verify that optionLength is at least sizeof(struct ip_mreq) */
                errorCode = TM_EINVAL;
            }
            else
            {
/* 
 * Verify that imrPtr->imr_multiaddr.s_addr is a valid multicast address 
 * and the user is not trying to drop membership from the all hosts group
 * (224.0.0.1) or the all routers group (224.0.0.2).
 */

                if (( !tm_ip_is_multicast(imrPtr->imr_multiaddr.s_addr) ) || 
                    ( optionName == IPO_DROP_MEMBERSHIP && 
                        ( tm_ip_match(imrPtr->imr_multiaddr.s_addr, 
                                                      TM_IP_MCAST_ALL_HOSTS) ||
                          tm_ip_match(imrPtr->imr_multiaddr.s_addr,
                                                      TM_IP_MCAST_ALL_RTRS) ) ))
                {
                    errorCode = TM_EINVAL;
                }
                else
                {
                    if (tm_ip_zero(imrPtr->imr_interface.s_addr))
                    {
                        if (    socketEntryPtr->socMcastDevPtr
                             != (ttDeviceEntryPtr)0 )
                        {
                           devEntryPtr = socketEntryPtr->socMcastDevPtr;
                           mhomeIndex = socketEntryPtr->socMcastMhomeIndex;
                        }
                        else
                        {
/*
 * If imrPtr->imr_interface.s_addr is zero, find the interface, corresponding
 * to the multicast destination address through the routing table. This will
 * only work if the user chose a default multicast interface with the
 * tfSetMcastInterface() call.
 */
                            rtcPtr = &rtCache;
                            tm_ip_copy(imrPtr->imr_multiaddr.s_addr,
                                       rtcPtr->rtcDestIpAddr);
                            errorCode = tfRtGet(rtcPtr);
                            if (errorCode == TM_ENOERROR)
                            {
                                devEntryPtr = rtcPtr->rtcRtePtr->rteDevPtr;
                                mhomeIndex = rtcPtr->rtcRtePtr->rteMhomeIndex;
                                tfRtUnGet(rtcPtr->rtcRtePtr);
                            }
                            else
                            {
                                devEntryPtr = (ttDeviceEntryPtr)0;
                            }
                        }
                    }
                    else
                    {
/*
 * If imrPtr->imr_interface.s_addr is non-zero, then find the matching
 * interface
 */
#ifdef TM_SINGLE_INTERFACE_HOME
                        devEntryPtr = tfIfaceConfig(0);
                        if ( devEntryPtr != (ttDeviceEntryPtr)0 )
                        {
                            if ( !tm_ip_match(
                                      imrPtr->imr_interface.s_addr,
                                      tm_ip_dev_addr(devEntryPtr, 0)) )
                            {
                                devEntryPtr = (ttDeviceEntryPtr)0;
                            }
                        }
                        mhomeIndex = 0;
#else /* TM_SINGLE_INTERFACE_HOME */
                        devEntryPtr = tfIfaceMatch(
                                                 imrPtr->imr_interface.s_addr,
                                                 tfMhomeAddrMatch,
                                                 &mhomeIndex);
#endif /* TM_SINGLE_INTERFACE_HOME */
                    }
                    if ( devEntryPtr == (ttDeviceEntryPtr)0 )
                    {
                        if (errorCode == TM_ENOERROR)
                        {
                            errorCode = TM_ENETDOWN;
                        }
                    }
                    else
                    {
                        tm_call_lock_wait(&(devEntryPtr->devLockEntry));
                        if (optionName == IPO_ADD_MEMBERSHIP)
                        {
                            errorCode = tfIgmpJoinHostGroup(
                                                 imrPtr->imr_multiaddr.s_addr,
                                                 devEntryPtr, mhomeIndex);
                        }
                        else
                        {
                            errorCode = tfIgmpLeaveHostGroup(
                                                 imrPtr->imr_multiaddr.s_addr,
                                                 devEntryPtr);
                        }
                        tm_call_unlock(&(devEntryPtr->devLockEntry));
                    }
                }
            }
            break;
        default:
            break;
    }
    return errorCode;
#undef imrPtr
}

/*
 * tfIgmpGetSockOpt function description:
 * Function called from getsockopt() for an IGMP IP_PROTOIP level socket
 * option.
 * switch on optName:
 *
 * IPO_MULTICAST_TTL  IP ttl for outgoing multicast datagrams
 * . verify that option length pointer points to a value that is at least
 *   sizeof(unsigned char) otherwise exit with TM_EINVAL error code.
 * . set value pointed to by option length pointer to sizeof(unsigned char)
 * . copy socIpMcastTtl to argument.
 *
 * IPO_MULTICAST_IF:
 * . verify that option length pointer points to a value that is at least
 *   sizeof(struct in_addr) otherwise exit with TM_EINVAL error code.
 * . set value pointed to by option length pointer to sizeof(struct in_addr)
 * . If the socket default outgoing multicast interface is not set, store
 *   0 IP address in the argument, otherwise store IP address of socket
 *   default outgoing interface for multicast UDP datagrams sent on this
 *   socket. 
 *
 *
 * Returns:
 * Return value     meaning
 * TM_ENOERROR      success
 * TM_EINVAL        Invalid option length
 * TM_ENOPROTOOPT   Unsupported option
 */
int tfIgmpGetSockOpt ( ttSocketEntryPtr   socketEntryPtr,
                       int                optionName,
                       ttConstCharPtr     optionValuePtr,
                       ttIntPtr           optionLengthPtr )
{
    int                 errorCode;

    errorCode = TM_ENOERROR;
    switch (optionName)
    {
        case IPO_MULTICAST_TTL:
/* IPO_MULTICAST_TTL get the IP ttl for outgoing multicast datagrams */
            if (*optionLengthPtr < (int)sizeof(unsigned char))
            {
                errorCode = TM_EINVAL;
            }
            else
            {
                *optionLengthPtr = (int)sizeof(unsigned char);
                *((unsigned char TM_FAR *)(optionValuePtr)) =
                                socketEntryPtr->socIpMcastTtl;
            }
            break;
        case IPO_MULTICAST_IF:
/*
 * IPO_MULTICAST_IF get the IP address of default socket outgoing multicast
 * interface
 */
            if (*optionLengthPtr < (int)sizeof(struct in_addr))
            {
/* Verify that option length is at least sizeof(struct in_addr) */
                errorCode = TM_EINVAL;
            }
            else
            {
                *optionLengthPtr = (int)sizeof(struct in_addr);
                if (socketEntryPtr->socMcastDevPtr != (ttDeviceEntryPtr)0)
                {
/*
 * If socket multicast interface set, get IP address of interface/mhome
 * index.
 */
                        tm_ip_copy(
                         tm_ip_dev_addr(socketEntryPtr->socMcastDevPtr,
                                        socketEntryPtr->socMcastMhomeIndex),
                         ((struct in_addr TM_FAR *)(optionValuePtr))->s_addr);
                }
                else
                {
/* If socket multicast interface not set, return 0. */
                    tm_ip_copy( TM_IP_ZERO,
                                *((ttIpAddressPtr)(optionValuePtr)) );
                }
            }
            break;
        default:
            errorCode = TM_ENOPROTOOPT;
            break;
    }
    return errorCode;
}

/*
 * tfIgmpRandom Function Description
 * Compute a random value in milliseconds between 0 and maxTimeoutInSeconds
 * . get a random number
 * . Get the remainder of the division between the random number and
 *   the maximum timeout value in milliseconds.
 * . return that value
 * Parameters:
 * Parameter            Description
 * maxTimeoutInSeconds  maximum timeout in seconds
 */
static tt32Bit tfIgmpRandom( tt32Bit maxTimeoutInMilliSecs )
{
    tt32Bit timeout;

    timeout = tfGetRandom();
    timeout = timeout % (tt32Bit)(maxTimeoutInMilliSecs);
    return timeout;
}

/*
 * tfIgmpTimerRemove Function Description
 * Remove IGMP report timer if any for a given IGMP entry.
 * If a Timer is running on the IGMP entry
 * . Remove it
 * . Reset the timer pointer
 * . change state to IDLE_MEMBER
 * Parameters
 * Parameter        Description
 * igmpEntryPtr     Pointer to IGMP entry
 */
static void tfIgmpTimerRemove (ttIgmpEntryPtr igmpEntryPtr)
{
    if ( igmpEntryPtr->igmpTimerPtr != (ttTimerPtr)0 )
/* Delaying member state */
    {
#ifdef TM_ERROR_CHECKING
        if ( igmpEntryPtr->igmpState != TM_IGMP_DELAYING_MEMBER )
        {
            tfKernelWarning("tfIgmpTimerRemove",
              "IGMP entry with timer and state is not delaying member state");
        }
#endif /* TM_ERROR_CHECKING */
/* Delete the timer */
        tm_timer_remove(igmpEntryPtr->igmpTimerPtr);
/* Reset timer field */
        igmpEntryPtr->igmpTimerPtr = (ttTimerPtr)0;
/* Idle member */
        igmpEntryPtr->igmpState = TM_IGMP_IDLE_MEMBER;
    }
    return;
}

#else /* !TM_IGMP */

#ifdef TM_LINT
LINT_UNUSED_HEADER
#endif/* TM_LINT */
/* To allow link for builds when TM_IPGMP is not defined */
int tvIgmpDummy = 0;

#endif /* TMP_IGMP */
