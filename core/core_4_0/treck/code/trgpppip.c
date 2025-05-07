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
 * Description: BSD Sockets Interface (tfGetPppPeerIpAddress)
 *
 * Filename: trgpppip.c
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

/* 
 * Get the IP address of a point to point peer (PPP, or SLIP)
 */
int tfGetPppPeerIpAddress (ttUserInterface interfaceHandle,
                           ttUserIpAddress TM_FAR *ifIpAddressPtr)
{
    ttDeviceEntryPtr devEntryPtr;
    int              errorCode;
    
    devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
    errorCode = tfValidConfigInterface( devEntryPtr, TM_8BIT_ZERO );
    if (errorCode == TM_ENOERROR)
    {
        errorCode = TM_EINVAL; /* assume failure */
        if (ifIpAddressPtr != (ttUserIpAddress TM_FAR *)0)
        {
            if (tm_ll_is_pt2pt(devEntryPtr))
            {
                tm_call_lock_wait( &(devEntryPtr->devLockEntry) );
                tm_ip_copy( tfDeviceDestIpAddress(devEntryPtr),
                            *ifIpAddressPtr );
                tm_call_unlock( &(devEntryPtr->devLockEntry) );
                errorCode = TM_ENOERROR; /* success */
            }
        }
    }
    return errorCode;
}
