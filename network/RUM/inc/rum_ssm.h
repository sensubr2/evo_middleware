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
*  File Name           		: rum_protocol.h
*  Author              			: Sujit P
*  Originated          		: 16/09/2011
*
*  Description         		: Calls to support calls to underlying protocol. (VNC for now)
*
*
******************************************************************************/
#ifndef _INC_SSM_RUM_
#define _INC_SSM_RUM_

#include "rum.h"
#include "rum_common.h"


/*--------------------------------------------
			 RUM_Action_Listener 
--------------------------------------------*/
/*! 
	\brief 
		 Callback registered with SSM for service actions. 
		Currently only GetCompatibleUIs action is supported.
		Posts event to process in RUM contecxt
	\param[in] 	listener_handle  
	\param[in] 	action_name
	\param[in] 	pointer to action_request XML from client
	\param[out] 	pointer to action_result xml which ill be sent out after processing
	\param[in]	cookie (sent by SSM, we send it back as is. Used for message pool handling in SSM)
	\return RUM_SERVICE_STATUS_OK / RUM_SERVICE_STATUS_NOT_OK
*/

void RUM_SSM_Action_Listener(SSM_UPNP_ServiceHdl service_handle,
                                             const char* action_name,
                                             SYSTEMUTIL_XML_Node_t action_request,
                                             SYSTEMUTIL_XML_Node_t action_result,
                                             void* cookie );


/*--------------------------------------------
			 RUM_SSM_UPNP_StartStopCallback 
--------------------------------------------*/
/*! 
	\brief 
		 Callback registered with SSM for UPnP status change. 
		This is also called on network up/down. Posts message to process in RUM context.
	\param[in] listener_handle  
	\param[in] upnp flag (upnp up or down)
	\return RUM_SERVICE_STATUS_OK / RUM_SERVICE_STATUS_NOT_OK
*/
void RUM_SSM_UPNP_StartStopCallback(SSM_UPNP_ListenerHdl listener_handle, bool upnp_flag);

#endif
