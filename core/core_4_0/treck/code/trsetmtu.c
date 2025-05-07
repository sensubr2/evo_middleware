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
 * Description: BSD Sockets Interface (tfSetIfMtu)
 *
 * Filename: trsetmtu.c
 * Author: Paul & Odile
 * Date Created: 11/10/97
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:32  $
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
 * Set the MTU for an interface 
 */
int tfSetIfMtu (ttUserInterface interfaceId, int ifMtu)
{
    int errorCode;

    if (ifMtu >= TM_IP_MIN_MTU)
    {
        errorCode = tfValidInterface((ttDeviceEntryPtr)interfaceId);
        if (errorCode == TM_ENOERROR)
        {
            tm_call_lock_wait(
                        &(((ttDeviceEntryPtr)interfaceId)->devLockEntry));
            ((ttDeviceEntryPtr)interfaceId)->devMtu=(tt16Bit)ifMtu;
            tm_call_unlock(
                        &(((ttDeviceEntryPtr)interfaceId)->devLockEntry));
        }
    }
    else
    {
        errorCode = TM_EINVAL;
    }
    return(errorCode);
}
