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
 * Description: BSD Sockets Interface (tfDisablePathMtuDisc)
 *
 * Filename: trpmtu.c
 * Author: Odile
 * Date Created: 11/12/99
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:46  $
 * Author:
 * Version:  $Revision:   1.3  $
 * Description:
 *
 */ 


/*
 * Include
 */
#include "trsocket.h" /* for TM_PMTU_DISC conditions */
#include "trmacro.h" /* for TM_PMTU_DISC & LINT_UNUSED_HEADER */
#ifdef TM_PMTU_DISC
#include "trtype.h"
#include "trproto.h"
#else /* !TM_PMTU_DISC */
/* Suppress PC-LINT compile error for unused header file */
#ifdef TM_LINT
LINT_UNUSED_HEADER
#endif/*TM_LINT*/
#endif /* TM_PMTU_DISC */


/*
 * Called from the socket interface to add a host static routing entry with
 * a set Path MTU, and a disable Path MTU discovery flag, which will
 * disable path MTU discovery for packets sent to that destination.
 * If the user does not specify the Path MTU, then the default
 * outgoing interface MTU will be used.
 * Parameters:
 * destIpAddress: host destination IP address
 * pathMtu:       If 0, use interface MTU. Otherwise use this MTU.
 * Return values:
 * TM_EINVAL       If destIpAddress is zero
 * TM_EHOSTUNREACH If there is no route to the destination IP addres
 * TM_EPERM        Route is direct, no need to enable Path MTU discovery.
 * TM_ENOBUFS      Not enough memory to allocate new routing entry
 */
int tfDisablePathMtuDisc ( ttUserIpAddress     destIpAddress,
                           unsigned short      pathMtu )
{
    int     errorCode;

#ifdef TM_PMTU_DISC
    if ( tm_ip_not_zero(destIpAddress) )
    {
        errorCode = tfRtNextHopMtu(destIpAddress, pathMtu, (ttIpHeaderPtr)0);
    }
    else
    {
        errorCode = TM_EINVAL;
    }
#else /* !TM_PMTU_DISC */
    destIpAddress = destIpAddress;
    pathMtu = pathMtu;
    errorCode = TM_EOPNOTSUPP;
#endif /* TM_PMTU_DISC */
    return errorCode;
}
