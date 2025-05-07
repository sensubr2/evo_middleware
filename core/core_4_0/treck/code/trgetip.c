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
 * Description: BSD Sockets Interface (tfGetIpAddress)
 *
 * Filename: trgetip.c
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

/* Get the IP address of an interface */
int tfGetIpAddress(ttUserInterface         interfaceId,
                   ttUserIpAddress TM_FAR  *ifIpAddressPtr,
                   unsigned char           mHomeIndex)
{
    ttDeviceEntryPtr    devEntryPtr;
    int                 errorCode;

    devEntryPtr = (ttDeviceEntryPtr)interfaceId;
/* Check ifIpAddressPtr parameter */
    if (ifIpAddressPtr != (ttUserIpAddress TM_FAR *)0)
    {
/* Check interfaceId, and mHomeIndex parameter */
        errorCode = tfValidConfigInterface(devEntryPtr, mHomeIndex);
        if (errorCode == TM_ENOERROR)
        {
            tm_call_lock_wait(&(devEntryPtr->devLockEntry));
            tm_ip_copy( tm_ip_dev_addr(devEntryPtr,mHomeIndex),
                        *ifIpAddressPtr );
            tm_call_unlock(&(devEntryPtr->devLockEntry));
        }
    }
    else
    {
        errorCode = TM_EINVAL;
    }
    return (errorCode);
}

