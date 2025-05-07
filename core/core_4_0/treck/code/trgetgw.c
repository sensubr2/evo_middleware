/*
 * Copyright Notice:
 * Copyright Elmic Systems Japan 1997, 1998, 1999
 * Copyright Treck Incorporated 1997, 1998, 1999
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Treck Incorporated OR
 * Elmic Systems.  Copyright laws and International Treaties protect the 
 * contents of this file.  Unauthorized use is prohibited.  All rights 
 * reserved.
 *
 * Description: BSD Sockets Interface (tfGetDefaultGateway)
 *
 * Filename: trgetgw.c
 * Author: Odile
 * Date Created: 03/22/99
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

/*
 * Called from the socket interface to get the default gateway IP address
 * in network byte order.
 * Parameters:
 * gatewayIpAddressPtr: pointer to gateway IP address to store result into.
 * Return values:
 * TM_ENOERROR  success
 * TM_EINVAL    bad parameter
 * TM_ENOENT    no default gateway
 *
 */
int tfGetDefaultGateway (ttUserIpAddress TM_FAR * gatewayIpAddressPtr)
{
    int errorCode;

    if ( gatewayIpAddressPtr != (ttUserIpAddress TM_FAR *)0 )
    {
        errorCode = tfRtGetDefault((ttIpAddressPtr)gatewayIpAddressPtr);
    }
    else
    {
        errorCode = TM_EINVAL;
    }
    return (errorCode);
}
