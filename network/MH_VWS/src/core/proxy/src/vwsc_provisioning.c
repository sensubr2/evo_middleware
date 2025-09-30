/*
Copyright (c) Cisco Systems, Inc. 2013

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

 Scope: Implementation of VWSC network provisioning
 ======

 History
 ========

 +----------+-------------+---------------------------------------------------------+
 |  Author  |   Date      |  Comments                                               |
 +----------+-------------+---------------------------------------------------------+
 | N. HENIG | 30/10/2013  |                                                         |
 +----------+-------------+---------------------------------------------------------+
*/
/*########################## INCLUDE ######################*/
#include "vwsc_provisioning.h"

/*########################## TYPES ########################*/

/*########################## MACROS #######################*/



/*#################### INTERNAL FUNCTIONS ##################*/
static SYSTEM_STATUS CheckNetworkIPAvailablity(void);
static SYSTEM_STATUS getIpPortFromUri(char *uri, char **pIp, int *pIpLength, int *pPort);

/*********************************************************/

/*********************************************************/


/*#################### PUBLIC FUNCTIONS ##################*/
/* STUB implementation for EVO */
/** ---------------------------------------------- **/
SYSTEM_STATUS VWSC_PROVISIONING_Init(void)
{
    SYSTEM_STATUS status = VWS_STATUS_OK;

    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_PROVISIONING_Init"));

    VWSC_DIAG_LOG_INFO(("VWSC_PROVISIONING_Init"));

    return status;
}

/** ---------------------------------------------- **/
SYSTEM_STATUS VWSC_PROVISIONING_Term(void)
{
    SYSTEM_STATUS status = VWS_STATUS_OK;

    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_PROVISIONING_Term"));

    VWSC_DIAG_LOG_INFO(("VWSC_PROVISIONING_Term"));

    return status;
}

/** ---------------------------------------------- **/
SYSTEM_STATUS VWSC_PROVISIONING_ProcessUpdate(void)
{

    return CheckNetworkIPAvailablity();
}

static SYSTEM_STATUS CheckNetworkIPAvailablity(void)
{

    SYSTEM_STATUS     status = VWS_STATUS_OK;

    VWSC_DIAG_LOG_FN_ENTRY(("CheckNetworkIPAvailablity"));

    return status;
}

/** ---------------------------------------------- **/
static SYSTEM_STATUS getIpPortFromUri(char *uri, char **pIp, int *pIpLength, int *pPort)
{
    SYSTEM_STATUS status = VWS_STATUS_ERROR;
    char *curPos;

    if (strstr(uri,"http://") == uri)
    {
        *pIp = uri + strlen("http://");
        curPos = strchr(*pIp,':');
        if (curPos != NULL)
        {
            *pIpLength = (curPos - (*pIp) + 1);
            *curPos = '\0';
            curPos++;
            *pPort  = strtol(curPos, NULL, 10);
            if ( (*pPort) != 0)
            {
                status = VWS_STATUS_OK;
            }
        }
    }
    return status;
}

