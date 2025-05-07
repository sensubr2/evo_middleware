/*
 * Copyright Notice:
 * Copyright Elmic Systems Japan 1997, 1998, 1999, 2000
 * Copyright Treck Incorporated 1997, 1998, 1999, 2000
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Treck Incorporated OR
 * Elmic Systems.  Copyright laws and International Treaties protect the 
 * contents of this file.  Unauthorized use is prohibited.  All rights 
 * reserved.
 *
 * Description: BSD Sockets Interface (tfAddDefaultGateway)
 *
 * Filename: traddgw.c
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

/* Intra module includes */
#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"
#include "trglobal.h"

/*
 * Called from the socket interface to add a default gateway 
 * If interface is a Pt2Pt (SLIP or PPP) interface, ignore the gateway
 * IP address given by the user, and use the Pt2Pt peer IP address instead.
 * Parameters:
 * InterfaceHandle:  pointer to the device entry
 * GatewayIpAddress: IP address of the default gateway
 * Return values:
 * See tfRtAddEntry()
 */
int tfAddDefaultGateway (ttUserInterface interfaceHandle,
                         ttUserIpAddress gatewayIpAddress)
{
    ttDeviceEntryPtr    devEntryPtr;
    ttRteHostGwayUnion  gwayUnion;
    int                 errorCode;
    
    devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
    errorCode = tfValidConfigInterface( devEntryPtr,
                                        TM_8BIT_ZERO );
    if (errorCode == TM_ENOERROR)
    {
        errorCode = TM_EINVAL; /* assume failure */
        if (devEntryPtr != tm_context(tvLoopbackDevPtr))
        {
            if ( tm_ll_is_pt2pt(devEntryPtr) )
            {
                tm_call_lock_wait( &(devEntryPtr->devLockEntry) );
                tm_ip_copy( tfDeviceDestIpAddress(devEntryPtr),
                            gatewayIpAddress);
                tm_call_unlock( &(devEntryPtr->devLockEntry) );
            }
            if ( tm_ip_not_zero(gatewayIpAddress) )
            {
                tm_bzero((ttVoidPtr)&gwayUnion, sizeof(ttRteHostGwayUnion));
                tm_ip_copy(gatewayIpAddress, gwayUnion.GSGateway);
/* Add the default gateway into the routing table */
                errorCode = tfRtLockAdd( devEntryPtr, TM_IP_ZERO, TM_IP_ZERO,
                                         &gwayUnion, (tt8Bit)0, 1,
                                         TM_RTE_INF,
                                         TM_RTE_STATIC | TM_RTE_INDIRECT,
                                         (tt8Bit)1 );
            }
        }
    }
    return errorCode;
}
