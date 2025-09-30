
/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Netfront Browser
*  Task/Module Name    :  ip_config
*  File Name           :  nfp_ipconfig.h
*  Author              :
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#ifndef NFP_IPCONFIG_H_
#define NFP_IPCONFIG_H_

/* Payload associated with Ping status event AP_EV_ITV_PING_STATUS */
typedef struct _ITV_PING_PAYLOAD
{
    PING_HANDLE handle;
    ULONG round_trip_time;
    PING_STATUS ping_status;
    PING_ERROR_CODE error_code;
} ITV_PING_PAYLOAD;


/*****************************************************************************
* Function Name :   IpConfig_HandleGetHostByNameRequest
* Description   :   Send a request to resolve the name to lower layer & give a 
*                   call back to application once name is resolved
*                   
* Parameters    :   void.
* Changes       :
* Returns       :   void
*****************************************************************************/
void IpConfig_HandleGetHostByNameRequest(void);

/*****************************************************************************
* Function Name :   IPCONFIG_HandlePingStatus
* Description   :   Handle the ping status and notify the status to the application
*                   
* Parameters    :   event: Event posted for Ping status
*                   payload: Payload assoicated with the Ping 
* Changes       :
* Returns       :   STATUS
*****************************************************************************/
STATUS IPCONFIG_HandlePingStatus(_in_ ULONG event, _in_ void* payload);


#endif /*NFP_IPCONFIG_H_*/
