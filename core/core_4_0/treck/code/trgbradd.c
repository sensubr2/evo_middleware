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
 * Description: BSD Sockets Interface (tfGetBroadcastAddress)
 *
 * Filename: trgbradd.c
 * Author: Paul & Odile
 * Date Created: 11/10/97
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:56  $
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

/* Get the Broadcast address of an interface */
int tfGetBroadcastAddress(ttUserInterface         interfaceId,
                          ttUserIpAddress TM_FAR  *ifBroadcastAddressPtr,
                          unsigned char           mHomeIndex)
{
    ttDeviceEntryPtr    devEntryPtr;
	int                 errorCode;

    devEntryPtr = (ttDeviceEntryPtr)interfaceId;
/* Check ifBroadCastAddressPtr parameter */
    if (ifBroadcastAddressPtr != (ttUserIpAddress TM_FAR *)0)
    {
/* Check interface ID parameter */
        errorCode = tfValidConfigInterface( devEntryPtr, mHomeIndex );
        if (errorCode == TM_ENOERROR)
        {
            tm_call_lock_wait(&(devEntryPtr->devLockEntry));
            if (tm_ll_is_lan(devEntryPtr))
            {
                tm_ip_copy( tm_ip_dev_dbroad_addr(devEntryPtr, mHomeIndex),
                            *ifBroadcastAddressPtr );
            }
            else
            {
                tm_ip_copy( tm_ip_dev_mask(devEntryPtr,mHomeIndex),
                            *ifBroadcastAddressPtr );
            }
            tm_call_unlock(&(devEntryPtr->devLockEntry));
        }
    }
    else
    {
        errorCode = TM_EINVAL;
    }
    return (errorCode);
}
