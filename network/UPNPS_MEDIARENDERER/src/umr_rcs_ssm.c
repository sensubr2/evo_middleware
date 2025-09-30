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
*  Task/Module Name    	: Rendering Control Service
*  File Name           		: umr_rcs.c
*  Author              			: Sujit P
*  Originated          		: 16/01/2012
*
*  Description         		: callback of RCS with SSM.
*
*
******************************************************************************/
#include <string.h>
#include <stdio.h>
#include "type.h"
#include "apitype.h"
#include "apixdbg.h"
#include "ucos.h"
#include "coretask.h"
#include "coredbg.h"
#include "api_cmm.h"
#include "api_upnp.h"

#include "system_common.h"
#include "systemutil_xml.h"
#include "systemitc_api.h"
#include "systemitc_common.h"
#include "memman.h"
#include "memman_api.h"
#include "systemalarm.h"
#include "systemconfig.h"
#include "ssm_upnp_device.h"
#include "umr.h"
#include "umr_rcs.h"
#include "umr_rcs_priv.h"
#include "umr_xml_util.h"
#include "umr_rcs_actions.h"


static const char* RCS_LIST_PRESETS_ACTION = "ListPresets";
static const char* RCS_SELECT_PRESET_ACTION = "SelectPreset";
static const char* RCS_GET_MUTE_ACTION = "GetMute";
static const char* RCS_SET_MUTE_ACTION = "SetMute";
static const char* RCS_GET_VOLUMEDB_ACTION = "GetVolumeDB";
static const char* RCS_SET_VOLUMEDB_ACTION = "SetVolumeDB";
static const char* RCS_GETVOLUMEDB_RANGE_ACTION = "GetVolumeDBRange";

extern MEMMAN_API_MemoryPoolHandle     *g_umr_pool_handle;
extern SYSTEMUTIL_CTX_Context g_umr_xml_ctx;
extern SSM_UPNP_ServiceHdl g_rcs_service_handle;

/*--------------------------------------------
			 UMR_RCS_ActionCB
--------------------------------------------*/
/*!
	\brief
		 Callback registered with SSM for service actions.
		Posts event to process in UMRcontext
	\param[in] 	service_handle
	\param[in] 	action_name
	\param[in] 	pointer to action_request XML from client
	\param[out] 	pointer to action_result xml which ill be sent out after processing
	\param[in]	cookie (sent by SSM, we send it back as is. Used for message pool handling in SSM)
	\return
*/
void UMR_RCS_ActionCB(SSM_UPNP_ServiceHdl service_handle,
                                             const char* action_name,
                                             SYSTEMUTIL_XML_Node_t action_request,
                                             SYSTEMUTIL_XML_Node_t action_result,
                                             void* cookie )
{
	SYSTEM_STATUS status                = SYSTEM_STATUS_OK;
	UMR_MESSAGE msg                    = {UMR_EV_INVALID, NULL, NULL, 0};
	UMR_RCS_PL_ACTION_REQUEST *payload  = NULL;
	int32_t	l_action_error_code 		= RCS_NO_ERROR;
	char * l_error_string = NULL;

	status = status; /*pclint*/ /*It is used to note error case only*/
	UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_RCS_ActionCB", \
						   "Entry "));

	if((service_handle != SSM_UPNP_SERVICE_HDL_INVALID) && (service_handle == g_rcs_service_handle))
	{
		if ((action_name!=NULL) && (action_request != NULL) && (action_result != NULL))
		{

			/* allocate memory for the payload and then populate valuese */
			/*This is freed from the action handler*/
			payload = (UMR_RCS_PL_ACTION_REQUEST *)MEMMAN_API_AllocStaticP(g_umr_pool_handle,
															sizeof(UMR_RCS_PL_ACTION_REQUEST));
			if((NULL != payload))
			{
				if((strcmp(action_name, RCS_LIST_PRESETS_ACTION) == 0))
				{
					msg.event	 = UMR_EV_RCS_ACTION_LIST_PRESET;
					msg.handler = UMR_RCS_ActionListPresetHandler;

				}
				else if((strcmp(action_name, RCS_SELECT_PRESET_ACTION)) == 0)
				{
					msg.event	 = UMR_EV_RCS_ACTION_SELECT_PRESET;
					msg.handler = UMR_RCS_ActionSelectPresetHandler;
				}
				else if((strcmp(action_name, RCS_GET_MUTE_ACTION)) == 0)
				{
					msg.event	 = UMR_EV_RCS_ACTION_GETMUTE;
					msg.handler = UMR_RCS_ActionGetHandler;
				}
				else if((strcmp(action_name, RCS_GET_VOLUMEDB_ACTION)) == 0)
				{
					msg.event	 = UMR_EV_RCS_ACTION_GETVOLUMEDB;
					msg.handler = UMR_RCS_ActionGetHandler;
				}
				else if((strcmp(action_name, RCS_GETVOLUMEDB_RANGE_ACTION)) == 0)
				{
					msg.event	 = UMR_EV_RCS_ACTION_GETVOLUMEDB_RANGE;
					msg.handler = UMR_RCS_ActionGetHandler;
				}
				else if((strcmp(action_name, RCS_SET_VOLUMEDB_ACTION)) == 0)
				{
					msg.event	 = UMR_EV_RCS_ACTION_SETVOLUMEDB;
					msg.handler = UMR_RCS_ActionSetHandler;
				}
				else if((strcmp(action_name, RCS_SET_MUTE_ACTION)) == 0)
				{
					msg.event	 = UMR_EV_RCS_ACTION_SETMUTE;
					msg.handler = UMR_RCS_ActionSetHandler;
				}
				else
				{
					l_action_error_code = RCS_ERROR_ACTION_FAILED;
					/* Some invalid action which we dont support!!*/
				}

				if (l_action_error_code == RCS_NO_ERROR)
				{
					payload->service_handle = service_handle;
					payload->action_request = action_request;
					payload->action_result	= action_result;
					payload->cookie 		= cookie;
					strcpy((char *)payload->action_name, (char *)action_name);
					msg.payload = (void *)payload;
					msg.umr_msg_size = sizeof(UMR_MESSAGE);
					if (!SYSTEM_STATUS_IS_OK(UMR_PostEvent(&msg))) /* Posting message to UMR Task */
					{
						/*UMR_POst failure. So we can call SSM_UPNP_Device_ServiceActionResults from here itself
						    No other option since we cant process in UMR context as UMR post can fail again if it fails once*/
						    l_error_string = UMR_RCS_GetErrorStringFromErrorCode(l_action_error_code);
							if(SSM_STATUS_OK != SSM_UPNP_Device_ServiceActionResults( g_rcs_service_handle,
																								  (const char*)action_name,
																								   action_request,
																								   action_result,
																								   &l_action_error_code,
																								   &l_error_string,
																								   cookie ))

							{
								UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,"UMR_RCS_CBAction","Failure to post to UMR task. Return error to UPNP!"));
							}
					}
					else
					{
						UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_RCS_ActionCB", \
						   "UMR_RCS_ActionCB() Posted event 0x%x ",msg.event));
					}
				}
				else
				{
					UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_RCS_ActionCB", \
						   "MEMMAN_API_AllocStaticP() Failed to create msg or payload !"));
					/* Memory allocation failed */
					if(NULL != payload)
					{
						 /* Free the data storage passed in from AVT. */
						 status = MEMMAN_API_FreeStaticP(g_umr_pool_handle, (void *)payload);
						 payload = NULL;
					}
				}
			}
			else
			{
				UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMR_RCS_ActionCB", "MEM Alloc failed"));
			}
		}
		else
		{
			UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMR_RCS_ActionCB", "NULL inputs"));
		}
	}
	else
	{
		UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMR_RCS_ActionCB", "Invalid Service handle"));
	}
	UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_RCS_ActionCB", "Status = 0x%X", status));
}

