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
 * Description: BSD Sockets Interface (tfSetPppPeerIpAddress)
 *
 * Filename: trspppip.c
 * Author: Paul & Odile
 * Date Created: 11/10/97
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:30  $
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
 * Set the IP address of a Pt2Pt peer (PPP, or SLIP)
 */
int tfSetPppPeerIpAddress ( ttUserInterface interfaceHandle,
                            ttUserIpAddress ifIpAddress )
{
    ttDeviceEntryPtr devEntryPtr;
    int              errorCode;
    
    devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
    errorCode = tfValidInterface(devEntryPtr);
    if (errorCode == TM_ENOERROR)
    {
        errorCode = TM_EINVAL; /* assume failure */
        if (tm_ll_is_pt2pt(devEntryPtr))
        {
            tm_call_lock_wait(&(devEntryPtr->devLockEntry));
            if ( !(   tm_ip_dev_conf_flag(devEntryPtr, 0)
                    & TM_DEV_IP_CONFIG ) )
/* If interface is not configured yet */
            {
/*
 * If IP address is non zero, and tfConfigInterface() call had started
 * (non zero devFlag), do not allow IP address to be the same as the
 * configuration IP address. Otherwise:
 */
                if (    tm_ip_zero(ifIpAddress)
                     || (devEntryPtr->devFlag == 0)
                     || tm_ip_not_match( (ttIpAddress)ifIpAddress,
                                         tm_ip_dev_addr(devEntryPtr, 0) ) )
                {
                    tm_ip_copy( ((ttIpAddress)ifIpAddress),
                                devEntryPtr->devPt2PtPeerIpAddr );
                    errorCode = TM_ENOERROR;
                }
            }
            else
            {
/* Cannot set Peer PPP ip address after connection */
                errorCode = TM_EISCONN;
            }
            tm_call_unlock(&(devEntryPtr->devLockEntry));
        }
    }
    return (errorCode);
}
