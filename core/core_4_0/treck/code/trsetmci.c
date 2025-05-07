/*
 * Copyright Notice:
 * Copyright Elmic Systems Japan 1997, 1998, 1999
 * Copyright Treck Incorporated 1997, 1998, 1999
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Treck Incorporated OR
 * Elmic Systems.  Copyright laws and International Treaties protect the 
 * contents of this file.  Unauthorized use is prohibited.  All rights 
 * reserved.
 *
 * Description: tfSetMcastInterface && tfAddMcastRoute API
 * Filename: trsetmci.c
 * Author: Odile
 * Date Created: 08/25/99
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:34  $
 * Author:
 * Version:  $Revision:   1.3  $
 * Description:
 *
 */ 

/*
 * Include
 */

/* ANSI includes */
#include <string.h>

/* Intramodule includes */
#include "trsocket.h" 
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"

/*
 * tfSetMcastInterface Function description:
 * User can specify a default interface to be used to send multicast
 * destination IP packets. This default interface will be used to send
 * outgoing multicast packets, when the user application does not specify an
 * interface (via the IPO_MULTICAST_IF setsockopt()) on the socket.
 *
 * . Call tfAddMcastRoute with IP address 224.0.0.0, and class A
 *   netmask 255.0.0.0, interfaceHandle, and mhomeIndex.
 *
 * Parameters       meaning
 * interfaceHandle  Pointer to interface to be used as default output
 *                  interface for outgoing multicast packets.
 *
 * Return value     meaning
 * TM_ENOERROR      success
 * TM_EINVAL        Invalid interface handle
 * TM_ENETDOWN      Interface not configured yet
 * TM_EADDRNOTAVAIL Interface not configured with the multicast enabled flag
 * TM_EALREADY      Default multicast interface already set
 */
int tfSetMcastInterface (ttUserInterface interfaceId, tt8Bit mhomeIndex)
{
    return tfAddMcastRoute (interfaceId, TM_IP_MCAST_UNSPEC_HOST,
                            TM_IP_FOUR_HIGH_BITS, mhomeIndex);
}

/*
 * tfAddMcastRoute Function description:
 * User can specify an interface to be used to send multicast
 * IP packets for the specified multicast destination address, destination
 * netmask.
 * This interface will be used to send matching outgoing multicast packets,
 * when the user application does not specify an
 * interface (via the IPO_MULTICAST_IF setsockopt()) on the socket.
 *
 *   1. Check that ttUserHandle is a valid configured interface
 *   2. Check that the destination address is multicast, and that it is
 *      multicast enabled.
 *   3. If netmask is a host mask (i.e. host route):
 *      . Map from mcast IP address to mcast ethernet address
 *      . Call tfRtLockAdd to insert a static host route with resolved
 *        Ethernet address, storing the mapped ethernet address in the route.
 *   4. Otherwise (if netmask is not a host mask), call tfRtLockAdd with
 *      TM_RTE_CLONE flag, mcastAddress, and netmask, to insert a static
 *      route.
 *
 * Parameters       meaning
 * interfaceHandle  Pointer to interface to be used as default output
 *                  interface for outgoing multicast packets.
 *
 * Return value     meaning
 * TM_ENOERROR      success
 * TM_EINVAL        Invalid interface handle
 * TM_ENETDOWN      Interface not configured yet
 * TM_EADDRNOTAVAIL Interface not configured with the multicast enabled flag
 *                  or IP address is not multicast.
 * TM_EALREADY      multicast route already set
 */
int tfAddMcastRoute (ttUserInterface interfaceId,
                     ttUserIpAddress mcastAddress,
                     ttUserIpAddress netmask,
                     tt8Bit          mhomeIndex)
{
    ttDeviceEntryPtr    devPtr;
    ttRteHostGwayUnion  hostGwayUnion;
    int                 errorCode;
    tt16Bit             flags;

    devPtr = (ttDeviceEntryPtr)interfaceId;

    errorCode = tfValidConfigInterface( devPtr,
                                        mhomeIndex );
    if (errorCode == TM_ENOERROR)
    {
        if ( tm_ip_is_multicast(mcastAddress) && (tm_dev_mcast_enb(devPtr)) )
        {
            tm_bzero((ttVoidPtr)&hostGwayUnion, sizeof(ttRteHostGwayUnion));
            if (tm_ip_match(netmask, TM_IP_HOST_MASK))
            {
                (void)tfIpBroadMcastToLan(
                                   mcastAddress,
                                   devPtr,
                                   mhomeIndex,
                                   (tt8BitPtr)&(hostGwayUnion.HSEnetAdd[0]) );
/*
 * Multicast host entry.
 */
                flags = (tt16Bit)(   TM_RTE_CLONED
                                   | TM_RTE_STATIC
                                   | TM_RTE_LINK_LAYER
                                   | TM_RTE_MCAST );
            }
            else
            {
                flags = TM_RTE_CLONE | TM_RTE_STATIC;
                tm_ip_copy( tm_ip_and(netmask, mcastAddress),
                            hostGwayUnion.GSGateway );
            }
            errorCode = tfRtLockAdd( devPtr,
                                     mcastAddress,
                                     netmask,
                                     &hostGwayUnion,
                                     mhomeIndex,
                                     0,
                                     TM_RTE_INF,
                                     flags,
                                     TM_8BIT_YES );
        }
        else
        {
            errorCode = TM_EADDRNOTAVAIL;
        }
    }
    return errorCode;
}
