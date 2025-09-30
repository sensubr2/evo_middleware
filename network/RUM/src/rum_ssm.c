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
*  File Name           		: rum_ssm.c
*  Author              			: Sujit P
*  Originated          		: 16/09/2011
*
*  Description         		: Calls related to ssm callback and action handler
*
*
******************************************************************************/
#include "rum_ssm.h"
#include "rum.h"
#include "rum_service.h"
#include "string.h"

#ifndef RUM_DEVICE_ACTION_NAME_MAXLEN
#define RUM_DEVICE_ACTION_NAME_MAXLEN 64 /*As taken from fusion*/
#endif

extern RUM_DATA  g_remote_ui_data;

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
void RUM_SSM_UPNP_StartStopCallback(SSM_UPNP_ListenerHdl listener_handle, bool upnp_flag)
{

	RUM_UPNP_STATUS l_payload = {0};
	SSM_UPNP_ListenerHdl listHandle = 0;
	RUM_STATUS ret_status = RUM_SERVICE_STATUS_NOT_OK;
	RUM_DIAG_LOG_FN_ENTRY(("RUM_SSM_UPNP_StartStopCallback"));
	
	ret_status = RUM_GetListenerHandle(&listHandle);
	if (ret_status == RUM_SERVICE_STATUS_OK)
	{
		if((listener_handle != SSM_UPNP_LISTENER_HDL_INVALID) && 
				(listener_handle == listHandle))
		{
			l_payload.upnp_flag = upnp_flag;
		
			if (RUM_TASK_STATUS_OK != (RUM_API_PostEventToRUM((uint32_t)RUM_EV_SSM_UPNP_STATUS, &l_payload, sizeof(l_payload))))
			{
				RUM_DIAG_LOG_ERROR(("Failed to post to queue"));
			}
		}
		else
		{
			RUM_DIAG_LOG_ERROR((" Canot retrieve remote UI listener Handle"));    
		}
	}
	else
	{
		RUM_DIAG_LOG_ERROR((" Canot retrieve remote UI Listener Handle"));    
		ret_status = RUM_SERVICE_STATUS_NOT_OK;	
	}
	RUM_DIAG_LOG_FN_EXIT( (0));
}

/*--------------------------------------------
			 RUM_Action_Listener 
--------------------------------------------*/
/*! 
	\brief 
		 Callback registered with SSM for service actions. 
		Currently only GetCompatibleUIs action is supported.
		Posts event to process in RUM contecxt
	\param[in] 	service_handle  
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
                                             void* cookie )
{
	RUM_PL_DATA l_payload = {0};
	SSM_UPNP_ServiceHdl servHandle = 0;
	RUM_STATUS ret_status = RUM_SERVICE_STATUS_NOT_OK;
	char * l_error_string = NULL;
	int32_t l_action_status = RUM_NO_ERROR;
	RUM_DIAG_LOG_FN_ENTRY(("RUM_SSM_Action_Listener"));

	ret_status = RUM_GetServiceHandle(&servHandle);
	if (ret_status == RUM_SERVICE_STATUS_OK)
	{
		if((service_handle != SSM_UPNP_SERVICE_HDL_INVALID) && 
			(service_handle == servHandle))
		{
			l_payload.action_request = action_request;
			l_payload.action_result = action_result;
			l_payload.ssm_cookie = cookie;
			(void) strncpy(l_payload.action_name, action_name, (size_t) RUM_DEVICE_ACTION_NAME_MAXLEN);
			if (0 == strcmp(l_payload.action_name,"GetCompatibleUIs"))
			{
				if (RUM_TASK_STATUS_OK != (RUM_API_PostEventToRUM((uint32_t)RUM_EV_GET_COMPATIBLE_UIS, &l_payload, sizeof(l_payload))))
				{
					RUM_DIAG_LOG_ERROR(("Failed to post RUM_EV_GET_COMPATIBLE_UIS to queue"));
					ret_status = RUM_SERVICE_STATUS_NOT_OK;
				}
			}
			else
			{
				RUM_DIAG_LOG_ERROR(("Action not supported. If new action, extend here"));
			}
		}
		else
		{
			RUM_DIAG_LOG_ERROR(("Invalid remote UI Service Handle"));    
			ret_status = RUM_SERVICE_STATUS_NOT_OK;
		}
	}
	else
	{
		RUM_DIAG_LOG_ERROR((" Canot retrieve remote UI Service Handle"));    
		ret_status = RUM_SERVICE_STATUS_NOT_OK;
	}

	if (ret_status == RUM_SERVICE_STATUS_NOT_OK)
	{
		/*Notify SSM of action results in case of error case because of post failure. */
		l_action_status = RUM_ERROR_ACTION_FAILED;
		l_error_string = RUM_GetErrorStringFromErrorCode(ret_status);
		if(SSM_STATUS_OK != SSM_UPNP_Device_ServiceActionResults( g_remote_ui_data.server_service_handle,
		                  (const char*)action_name,
		                  action_request,
		                  action_result,
		                  &l_action_status,
		                  &l_error_string,
		                  cookie ))
		{
			RUM_DIAG_LOG_ERROR(("Failed notify SSM of action error!"));
			ret_status = RUM_SERVICE_STATUS_NOT_OK;
		}	
	}
	RUM_DIAG_LOG_FN_EXIT((0U));
}




