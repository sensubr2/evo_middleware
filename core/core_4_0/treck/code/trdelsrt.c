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
 * Description: BSD Sockets Interface (tfDelStaticRoute)
 *
 * Filename: trdelsrt.c
 * Author: Paul & Odile
 * Date Created: 11/10/97
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:04:08  $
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

/*
 * Delete a static route from the routing table
 */
int tfDelStaticRoute (ttUserIpAddress destIpAddress,
                      ttUserIpAddress destNetMask)
{
    int errorCode;
    
    if (    (tm_ip_not_zero((ttIpAddress)destIpAddress))
         && (tm_ip_not_zero((ttIpAddress)destNetMask))
         && (tm_ip_not_zero(tm_ip_net( (ttIpAddress)destIpAddress,
                                       (ttIpAddress)destNetMask ))) )
    {
        errorCode = tfDelRoute((ttIpAddress)destIpAddress,
                               (ttIpAddress)destNetMask,
                               TM_RTE_STATIC);
    }
    else
    {
        errorCode = TM_EINVAL;
    }
    return (errorCode);
} 

