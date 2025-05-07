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
 * Description: BSD Sockets Interface (tfGetPppDnsIpAddress)
 * Get the DNS Address as given to us by the remote
 *
 * Filename: trgpppdn.c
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
 * Get the IP address of a PPP DNS server (primary, or secondary), as given
 * to us by the peer PPP.
 */
int tfGetPppDnsIpAddress (ttUserInterface         interfaceHandle,
                          ttUserIpAddress TM_FAR *dnsIpAddressPtr,
                          int                     flag)
{
    ttDeviceEntryPtr devEntryPtr;
    ttPppVectPtr     pppVectPtr;
    int              errorCode;
    
    devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
    errorCode = tfValidConfigInterface( devEntryPtr,
                                        TM_8BIT_ZERO );
    if (errorCode == TM_ENOERROR)
    {
        errorCode = TM_EINVAL; /* assume failure */
        if (    (dnsIpAddressPtr != (ttUserIpAddress TM_FAR *)0)
             && (flag == TM_DNS_PRIMARY || flag == TM_DNS_SECONDARY) )
        {
/* Zero the outgoing address in the event we have an error */
            tm_ip_copy(TM_IP_ZERO, *dnsIpAddressPtr);
            if (tm_ll_is_ppp(devEntryPtr))
            {
                tm_call_lock_wait(&(devEntryPtr->devLockEntry));
                pppVectPtr = (ttPppVectPtr)devEntryPtr->devStateVectorPtr;
                if ( pppVectPtr != (ttPppVectPtr)0 )
                {
/* CHeck to see which DNS server the caller wants */
                    if (flag == TM_DNS_PRIMARY)
                    {
/* Copy the Primary DNS IP from the PPP State Vector */
                        tm_ip_copy( pppVectPtr->pppsIpcpState.
                                       ipcpsLocalNegOptions.ipcpDnsPriAddress,
                                    *dnsIpAddressPtr );
                    }
                    else
                    {
/* Copy the Secondary DNS IP from the PPP State Vector */
                        tm_ip_copy(  pppVectPtr->pppsIpcpState.
                                      ipcpsLocalNegOptions.ipcpDnsSecAddress,
                                    *dnsIpAddressPtr );
                    }
                    errorCode = TM_ENOERROR; /* copied address */
                }
                tm_call_unlock(&(devEntryPtr->devLockEntry));
            }
        }
    }
    return errorCode;
}
