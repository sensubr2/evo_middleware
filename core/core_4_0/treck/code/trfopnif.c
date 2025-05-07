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
 * Description: tfFinishOpenInterface(). Finish an Interface configuration
 *              when user knows its IP address/IP netmask.
 *
 * Filename: trfopnif.c
 * Author: Odile
 * Date Created: 02/10/00
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:58  $
 * Author:
 * Version:  $Revision:   1.3  $
 * Description:
 *
 */


/*
 * Include
 */
#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"
#ifdef TM_LOCK_NEEDED
#include "trglobal.h"
#endif /* TM_LOCK_NEEDED */

/*
 * tfFinishOpenInterface function description.
 * Finish opening an Interface that the user had started to open with
 * the TM_DEV_IP_USER_BOOT flag. That flag caused the Treck stack not
 * to store the IP address/netmask in the routing table, leaving
 * the interface in a half configured state. In this function,
 * we will attempt to insert the ipaddress/netmask into the routing table.
 *
 * Parameters
 * Parameter            Description
 * interfaceHandle      Interface handle as returned by tfAddInterface
 * ipAddress            IP address to configure the interface at multihome
 *                      index 0 with
 * ipNetmask            IP netmask of the IP address to configure.
 * Returns
 * Value                Meaning
 * TM_ENOBUFS           Not enough memory to complete the operation
 * TM_EINVAL            Bad parameter
 * TM_EADDRNOTAVAIL     Addempt to configure the device with a broadcast
 *                      address
 * TM_EALREADY          IP address/netmask already in the routing table
 * TM_EPERM             User did not set the TM_DEV_IP_USER_BOOT flag
 *                      when tfOpenInterface() was called.
 */     
int tfFinishOpenInterface ( ttUserInterface interfaceHandle,
                            ttUserIpAddress ipAddress,
                            ttUserIpAddress ipNetMask )
{
    ttDeviceEntryPtr devEntryPtr;
    int              errorCode;

    errorCode = TM_EINVAL;
    devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
    if ( tfValidInterface(devEntryPtr) == TM_ENOERROR )
    {
        tm_call_lock_wait(&(devEntryPtr->devLockEntry));
        if ( devEntryPtr->devFlag & TM_DEV_IP_USER_BOOT )
        {
            tm_ip_copy( ipAddress,
                        tm_ip_dev_addr(devEntryPtr, 0) );
            tm_ip_copy( ipNetMask,
                        tm_ip_dev_mask(devEntryPtr, 0) );
/* To allow tfDeviceStart() to execute */
            devEntryPtr->devFlag &= ~TM_DEV_IP_USER_BOOT;
            errorCode = tfDeviceStart( (ttDeviceEntryPtr) interfaceHandle, 
                                       (tt8Bit) 0 );
            if (errorCode != TM_ENOERROR)
/*
 * Could not configure that IP address. Let the user retry.
 */
            {
                devEntryPtr->devFlag |= TM_DEV_IP_USER_BOOT;
            }
        }
        else
        {
/* Only allowed if user had set the TM_DEV_IP_USER_BOOT flag */
            errorCode = TM_EPERM;
        }
        tm_call_unlock(&(devEntryPtr->devLockEntry));
    }
    return errorCode;
}
