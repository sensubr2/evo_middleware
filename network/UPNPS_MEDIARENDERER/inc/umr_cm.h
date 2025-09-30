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
*  Task/Module Name    	    : Connection Manager Service
*  File Name           		: umr_cm.h
*  Author              		: Suresh Gani
*  Originated          		: 05/04/2012
*
*  Description         		: Support for connection manager service.
*
*
******************************************************************************/
#ifndef _UMR_CM_H_
#define _UMR_CM_H_

typedef UMR_PL_ACTION_REQUEST UMR_CM_PL_ACTION_REQUEST;


/* Init, Term routines */
SYSTEM_STATUS UMR_CM_Initialise(void);
SYSTEM_STATUS UMR_CM_Terminate(void);

/* There is no API routine defined for CM as there is no interaction between CM and Engine */

/*******************************************************************************
*  Function     : UMR_CM_ActionCB
*
*  Description  : On a perticular action request from Companion Device this adds
*                  corresponding Handler in CM module to UMR_MESSAGE and posts
*                  message to UMR Task

*  Parameters	: @service_handle, SSM_UPNP_ServiceHdl, CM Service handle
*                  @action_name, char *, CM Action Name requested by Companion Dev
*                  @action_request, SYSTEMUTIL_XML_Node_t, Request Node pointer
*                  @action_result, SYSTEMUTIL_XML_Node_t, Result Node pointer
*                  @cookie, void*, Holds cookie

*  Returns      : None
********************************************************************************/
void UMR_CM_ActionCB(SSM_UPNP_ServiceHdl service_handle,
                                    const char *action_name,
                                    SYSTEMUTIL_XML_Node_t action_request,
                                    SYSTEMUTIL_XML_Node_t action_result,
                                    void *cookie);

/* Enabling UMR_CM Service */
SYSTEM_STATUS CM_StartService(void);

/* Enabling UMR_CM Service */
SYSTEM_STATUS CM_StopService(void);

#endif /* end of _UMR_CM_H_ */

