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
 * Description: Sockets Interface (tfAddInterfaceMhomeAddress)
 *
 * Filename: traddmhm.c
 * Author: Odile
 * Date Created: 10/01/99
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
#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"
#include "trglobal.h"

/*
 * tfAddInterfaceMhomeAddress() function description:
 * Add a multihome IP address to the interface without adding it to
 * the routing table
 * Parameters:
 * interfaceHandle  User device interface handle
 * ipAddress        User IP address
 * mhomeIndex       Mhome index of the configuration on the interface
 * Return value:
 * TM_ENOERROR      No error
 * TM_EADDRNOTAVAIL Invalid IP address
 * TM_EINVAL        Invalid interface
 * TM_EALREADY      Interface already configured for that mhome address
 */
int tfAddInterfaceMhomeAddress ( ttUserInterface interfaceId,
                                 ttUserIpAddress ipAddress,
                                 unsigned char   mHomeIndex )
{
    ttDeviceEntryPtr  devEntryPtr;
	int               errorCode;

    devEntryPtr = (ttDeviceEntryPtr)interfaceId;
    errorCode = TM_ENOERROR;
/*
 * Parameter check: check that Ip address is not limited broadcast,
 * or zero IP address, or class D or E address.
 */
    if (    tm_ip_match(ipAddress, TM_IP_LIMITED_BROADCAST)
         || tm_ip_zero(ipAddress)
         || tm_ip_is_class_d_e(ipAddress) )
    {
        errorCode = TM_EADDRNOTAVAIL;
        goto addMhomeFinish;
    }
/*
 * Parameters check: check that mhome is within range allowed, that
 * interface is valid
 */
    if (    ((int)mHomeIndex >= TM_MAX_IPS_PER_IF)
         || ((int)mHomeIndex == 0)
         || (tfValidInterface(devEntryPtr) != TM_ENOERROR) )
    {
        errorCode = TM_EINVAL;
        goto addMhomeFinish;
    }
/* lock the entry */
    tm_call_lock_wait(&(devEntryPtr->devLockEntry));
    if ( ! (tm_ip_dev_conf_flag(devEntryPtr, mHomeIndex) & TM_DEV_IP_CONFIG) )
    {
        tm_ip_copy( (ttIpAddress)ipAddress,
                    tm_ip_dev_addr(devEntryPtr, mHomeIndex) );
        tm_ip_copy( (ttIpAddress)TM_IP_HOST_MASK,
                    tm_ip_dev_mask(devEntryPtr, mHomeIndex) );
/* Ip address has been configured successfully */
        tm_ip_dev_conf_flag(devEntryPtr, mHomeIndex) = TM_DEV_IP_CONFIG;
#ifndef TM_SINGLE_INTERFACE_HOME
/* Keep track of maximum configured interface */
        if (((tt16Bit) mHomeIndex) >= devEntryPtr->devMhomeUsedEntries)
        {
            devEntryPtr->devMhomeUsedEntries = (tt16Bit)((int)mHomeIndex + 1);
        }
        if (devEntryPtr != tm_context(tvLoopbackDevPtr))
#endif /* TM_SINGLE_INTERFACE_HOME */
        {
            tm_context(tvActiveInterfaces)++;
        }
    }
    else
    {
/*
 * If this interface/mHomeIndex index has already been configured, return with
 * TM_EALREADY error
 */
        errorCode = TM_EALREADY;
    }
/* unlock the entry */
    tm_call_unlock(&(devEntryPtr->devLockEntry));
addMhomeFinish:
    return errorCode;
#undef devEntryPtr
}
