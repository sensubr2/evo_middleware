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
 * Description: BSD Sockets Interface (tfAddStaticRoute)
 *
 * Filename: traddsrt.c
 * Author: Paul & Odile
 * Date Created: 11/10/97
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:04:16  $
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

#ifdef TM_SINGLE_INTERFACE_HOME
/* Route IP address does not match my zero host IP address */
#define tm_rt_network_not_match(devPtr, ipAddr, ifaceMhomePtr) \
        ( (~devPtr->devNetMask) & ipAddr )
/* Route IP address does not match my dbroad cast IP address */
#define tm_rt_dbroad_not_match(devPtr, ipAddr, ifaceMhomePtr) \
        ( tm_ll_is_lan(devPtr) \
          && tm_ip_not_match(ipAddr, devPtr->devDBroadIpAddr))

#else /* !TM_SINGLE_INTERFACE_HOME */
/* Route IP address does not match mhome zero host IP address */
#define tm_rt_network_not_match(devPtr, ipAddr, ifaceMhomePtr) \
        ( (tfMhomeNetMatch(devPtr, ipAddr, ifaceMhomePtr) != TM_ENOERROR) \
        ||((~(devPtr->devNetMaskArray[*ifaceMhomePtr]))&ipAddr) )
/* Route IP address does not match mhome dbroad cast IP address */
#define tm_rt_dbroad_not_match(devPtr, ipAddr, ifaceMhomePtr) \
        (tfMhomeDBroadMatch(devPtr, ipAddr, ifaceMhomePtr) != TM_ENOERROR)

#endif /* TM_SINGLE_INTERFACE_HOME */

/*
 * Called from the socket interface to add a static route.
 * Parameters:
 * InterfaceId: pointer to the device entry
 * destIpAddress: destination IP address
 * destNetMask: destination Network mask
 * gateway: IP address of the gateway for this route
 * Hops: Number of gateway hops to destination
 * Return values:
 * TM_EINVAL if any of the first 4 parameters is zero
 * for additional error values see tfRtAddEntry()
 */
int tfAddStaticRoute (ttUserInterface interfaceId,
                      ttIpAddress     destIpAddress,
                      ttIpAddress     destNetMask,
                      ttIpAddress     gateway,
                      int             hops)
{
    ttRteHostGwayUnion  gwayUnion;
    tt16Bit             flags;
    int                 errorCode;
    tt8Bit              mHomeIndex;
    ttDeviceEntryPtr    devPtr;

    mHomeIndex = 0;
    devPtr = (ttDeviceEntryPtr)interfaceId;
    errorCode = tfValidConfigInterface( devPtr, TM_8BIT_ZERO );
    if (errorCode == TM_ENOERROR)
    {
        if (  (tm_ip_not_zero(destIpAddress))
           && (tm_ip_not_zero(destNetMask))
           && (tm_ip_not_zero(tm_ip_net( (ttIpAddress)destIpAddress,
                                         (ttIpAddress)destNetMask )))
           && (tm_ip_not_zero(gateway))
/*
 * BUG ID 201: Broadcast and zero host address should not be used as
 * static route.
 */
           && ( (tm_ip_match(TM_IP_LOOP_BACK_ADDR, gateway)) ||
                (tm_rt_network_not_match(devPtr,gateway,&mHomeIndex)))
           && (tm_rt_dbroad_not_match(devPtr, gateway, &mHomeIndex))
           && (hops > 0) )
        {
            if (tm_ip_is_loop_back(destIpAddress))
            {
                flags = TM_RTE_REJECT|TM_RTE_INDIRECT|TM_RTE_STATIC;
            }
            else
            {
                flags = TM_RTE_INDIRECT|TM_RTE_STATIC;
            }
            tm_bzero((ttVoidPtr)&gwayUnion, sizeof(ttRteHostGwayUnion));
            tm_ip_copy(gateway, gwayUnion.GSGateway);
            errorCode = tfRtLockAdd(devPtr, 
                                    destIpAddress, destNetMask,
                                    &gwayUnion,
                                    (tt8Bit)0, hops , TM_RTE_INF,
                                    flags, (tt8Bit)1);
        }
        else
        {
            errorCode=TM_EINVAL;
        }
    }
    return errorCode;
}
