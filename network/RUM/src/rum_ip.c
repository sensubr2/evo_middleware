/*****************************************************************************
*  Copyright (c) 2011       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        		: Evolution
*  Task/Module Name    	: Remote Ui Manager
*  File Name           		: rum_ip.c
*  Author              			: Sujit P
*  Originated          		: 16/09/2011
*
*  Description         		: Wrapper for IP calls. If underlying call changes, we only modify this file.
*
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/
#include <stdio.h>
#include <string.h>
#include "rum_ip.h"

#include "xtvtypes.h"
#include "upnp_mgr.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/



/*--------------------------------------------
             RUM_IPGetDefaultInterfaceIPAddress
--------------------------------------------*/
/*!
 *  \brief
 *       Call to get device IP address list
 *       Currently only one IPV4 address associated with the default interface
 *       is returned , later it has to be enhanced to support IPV6 if required
 *
 *  \param[out] ipList (list of ip's)
 *  \param[In/out] Size of the ipList passed , will return the actual no. of IP
 *                 addresses filled.
 *  \return RUM_IP_STATUS_OK / RUM_IP_STATUS_NOT_OK
*/
RUM_STATUS RUM_IPGetDefaultInterfaceIPAddress(RUM_IPList* ipList, uint8_t *numIP)
{
    RUM_STATUS ret_status = RUM_IP_STATUS_NOT_OK;
    STATUS status  = NOT_OK;

    RUM_DIAG_LOG_FN_ENTRY(("RUM_IPGetDefaultInterfaceIPAddress"));

    /* CQ 1274944 : Get the IP address from UPNP MGR which gives the IP address
       of the currently configured interface . This function can be enhanced later
       if IPV6 has to be supported */
    if ((ipList != NULL) && (numIP != NULL) && ((*numIP)!=0))
    {
        status = UPNP_MGR_GetIPv4AddressAsString((char *)(ipList[0].ipAddress));
        if (status == OK)
        {
            ipList[0].ipType = RUM_IP_TYPE_V4;
            *numIP = 1;
            ret_status = RUM_IP_STATUS_OK;
        }
        else
        {
            *numIP = 0;
            RUM_DIAG_LOG_ERROR(("UPNP_MGR_GetIPv4AddressAsString failed with status = %u",status));
        }
    }
    else
    {
        RUM_DIAG_LOG_ERROR(("Invalid Input passed !!!"));
    }

    RUM_DIAG_LOG_FN_EXIT((ret_status));
    return ret_status;
}


