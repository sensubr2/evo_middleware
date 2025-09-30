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
*  Description         		: Support for rendering control service.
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
#include "system_common.h"
#include "systemutil_xml.h"
#include "systemitc_api.h"
#include "systemitc_common.h"
#include "memman.h"
#include "memman_api.h"
#include "systemalarm.h"
#include "systemconfig.h"
#include "ssm_upnp_device.h"
#include "api_upnp.h"
#include "umr.h"
#include "umr_rcs.h"
#include "umr_rcs_priv.h"
#include "umr_rcs_actions.h"
#define NUM_OF_RCS_STATE_VARS 2

/*Only mandatory state variables are being maintained. LastChange is an evented variable, so it HAS to be maintained.
   For volume/mute etc, can be evented only through lastChange. We will maintain the changes locally and finally update when timer for lastchange variable.
   We are not going to depend on UPNP state variabled for mute/ audio status as UPNP keeps track of only one state variable and channel,
   but for mute / volume we can have different  values for channel. So when we get GetMute status, we cannot return the value only from the state variable as it will be avaiable only
   for one channel.  See umr_rcs_actions.c  f_rcs_mute_value for more detailed explanation.
*/
static char *f_rcs_state_var_names[] = {"LastChange","PresetNameList"};

extern SYSTEMUTIL_CTX_Context g_umr_xml_ctx;

static SSM_UPNP_DeviceHdl f_rcs_device_handle = UMR_DEVICE_HDL_INVALID;
SSM_UPNP_ServiceHdl g_rcs_service_handle = UMR_RCS_SERVICE_HDL_INVALID;
SYSTEMALARM_ALARM_HANDLE g_rcs_comm_accp_alarm_handle;
SYSTEMALARM_ALARM_HANDLE g_rcs_lastchange_alarm_handle;

/* RCS Service Enabling/Disabling
    A flag holds status of the RCS Service associated Device */
static BOOLEAN f_rcs_device_enabled = FALSE;

/*--------------------------------------------
             RCS_StartService
--------------------------------------------*/
/*!
    \brief
         RCS_StartService starts the RCS service by enabling the device

    \param None
    \return SYSTEM_STATUS_OK / SYSTEM_STATUS_NOT_OK
*/
SYSTEM_STATUS RCS_StartService()
{
    SYSTEM_STATUS l_status = SYSTEM_STATUS_OK;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "RCS_StartService","ENTRY"));

    /* Enable service only if it is disabled */
    if (f_rcs_device_enabled == FALSE)
    {
        if (SSM_STATUS_OK != SSM_UPNP_Device_Enable(
                             f_rcs_device_handle,
                             SSM_UPNP_DEFAULT_EXPIRY_TIME ))
        {
            UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "RCS_StartService","SSM_UPNP_Device_Enable failed !!!"));
            l_status = SYSTEM_STATUS_NOT_OK;
        }
        else
        {
            /* set the service enable/disable flag*/
            f_rcs_device_enabled = TRUE;
        }
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "RCS_StartService","EXIT"));

    return l_status;
}

/*--------------------------------------------
             RCS_StopService
--------------------------------------------*/
/*!
    \brief
         RCS_StopService stops the RCS service by disabling the device

    \param None
    \return SYSTEM_STATUS_OK / SYSTEM_STATUS_NOT_OK
*/

SYSTEM_STATUS RCS_StopService()
{
    SYSTEM_STATUS l_status = SYSTEM_STATUS_OK;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "RCS_StopService","ENTRY"));

    /* Disable service only if it is enabled */
    if (f_rcs_device_enabled == TRUE)
    {
        if (SSM_STATUS_OK != SSM_UPNP_Device_Disable(f_rcs_device_handle))
        {
            UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "RCS_StopService","SSM_UPNP_Device_Disable failed !!!"));
            l_status = SYSTEM_STATUS_NOT_OK;
        }
        else
        {
            /* set the service enable/disable flag*/
            f_rcs_device_enabled = FALSE;
        }
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "RCS_StopService","EXIT"));
    return l_status;
}

/******************************************************************************
 *  Function Name : UMR_RCS_Initialize
 *****************************************************************************/
 /*!
 *  \brief        : Register callbacks for RCS and set state variables
 *
 *  \param[in]    : void
 *
 *  \return       : .
 *
 *****************************************************************************/
SYSTEM_STATUS UMR_RCS_Initialise(void)
{
    SYSTEM_STATUS l_status = SYSTEM_STATUS_NOT_OK;
    char *value_exp[] = {"","FactoryDefaults"};
    BOOLEAN umr_rcs_device_created = TRUE;
    BOOLEAN umr_rcs_service_created = TRUE;

	UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"UMR_RCS_Initialize", "ENTRY"));

    if(SSM_STATUS_OK != SSM_UPNP_Device_CreateEx(SSM_UPNP_DeviceType_MediaRenderer, &f_rcs_device_handle))
    {
        umr_rcs_device_created = FALSE;
        UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_RCS_Initialize", \
                                                    "SSM_UPNP_Device_CreateEx RCS failed"));
    }
    else if(SSM_STATUS_OK != SSM_UPNP_Device_CreateServiceEx(f_rcs_device_handle, "umr_rcs.xml",
                            "upnp-org", "RenderingControl", 2, &g_rcs_service_handle))
    {
        umr_rcs_service_created = FALSE;
        UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_RCS_Initialize", \
                                                    "SSM_UPNP_Device_CreateServiceEx() RCS failed"));
    }
    else if(SSM_STATUS_OK != SSM_UPNP_Device_ServiceAction_AddAsyncCallback(g_rcs_service_handle,
                                                                                 NULL,
                                                                                 UMR_RCS_ActionCB))
    {
        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UMR_RCS_Initialize",\
                                                    "Failed to register listener for remote UI actions."));
    }
    else if(SSM_STATUS_OK != SSM_UPNP_Device_Service_SetStateVariablesFromStrings(g_rcs_service_handle,
	                            NUM_OF_RCS_STATE_VARS,
	                 (const char **)f_rcs_state_var_names,
	                 (const char **)value_exp))
		{
        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"UMR_RCS_Initialize",\
                                                    "SSM_UPNP_Device_Service_SetStateVariablesFromStrings.Failed"));
    }
    else
    {
        l_status = SYSTEM_STATUS_OK;
        
        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_RCS_Initialize", \
                                                    "RCS Module initialised successfully !!"));
    }

    if(SYSTEM_STATUS_OK != l_status)
    {
        UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "UMR_RCS_Initialize", \
                                                    "RCS Module initialisation failed !!"));
        /* Destroying Service */
        if(umr_rcs_device_created && umr_rcs_service_created)
        {
            if(SSM_STATUS_OK != SSM_UPNP_Device_DestroyService(g_rcs_service_handle))
            {
                UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_RCS_Initialize", \
                                                                "SSM_UPNP_Device_DestroyService() failed !"));
            }
        }

        /* Destroying Device */
        if(umr_rcs_device_created)
        {
            if(SSM_STATUS_OK != SSM_UPNP_Device_Destroy(f_rcs_device_handle))
		{
                UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_RCS_Initialize", \
                                                                "SSM_UPNP_CMC_Device_Destroy() failed ! "));
            }
		}
		}
    
		g_rcs_comm_accp_alarm_handle = SYSTEMALARM_INVALID_HANDLE;
		g_rcs_lastchange_alarm_handle = SYSTEMALARM_INVALID_HANDLE;
        
    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"UMR_RCS_Initialize", "Exit l_status %d", l_status));
    return l_status;
}

/*******************************************************************************
 *
 *  Function Name : UMR_RCS_Terminate
 *  Description   : This function terminates RCS service of the renderer.
 *
 *  Parameters    : none
 *
 *  Returns       : SYSTEM_STATUS_OK/SSM_STATUS_NOT_OK
 *
 ******************************************************************************/
SYSTEM_STATUS UMR_RCS_Terminate(void)
{
    SYSTEM_STATUS l_status = SYSTEM_STATUS_NOT_OK;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMR_RCS_Terminate", "ENTRY"));
    /* Destroy RCS Service, Destroy Device */

    /* Destroy RCS Service */
    if(SSM_STATUS_OK != SSM_UPNP_Device_DestroyService(g_rcs_service_handle))
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_RCS_Terminate", \
                                                    "SSM_UPNP_Device_DestroyService() failed !"));
    }
    /* Destroy UMR_RCS Device */
    else if(SSM_STATUS_OK != SSM_UPNP_Device_Destroy(f_rcs_device_handle))
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_RCS_Terminate", \
                                                    "SSM_UPNP_CMC_Device_Destroy() failed ! "));
	}
	else
	{
         l_status = SYSTEM_STATUS_OK;
         UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_RCS_Terminate", \
                                                    "RCS Service Terminated succefully !!"));
	}
    
    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_RCS_Terminate", "Status = 0x%X", l_status));

    return l_status;
}


/*******************************************************************************
 *
 *  Function Name : API_UMR_RCS_UpdateStatus
 *  Description   : Application calls RCS to update status with different desciptors either in reponse to a SET command from us,
 				OR on any change in volumeDB/ mute values due to user action on STB using remote..
 *
 *  Parameters    : [in] desc
 *
 *  Changes       :
 *
 *  Returns       : void
 *
 ******************************************************************************/
STATUS API_UMR_RCS_UpdateStatus(UBYTE *desc)
{
	STATUS status = 0;
	UMR_MESSAGE               msg;
	UMR_RCS_PL_STATUS_UPDATE  *payload;
	UBYTE comm_id ;
	UBYTE desc_length = 0;
	UBYTE * rcs_desc_copy = NULL;

	UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "API_UMR_RCS_UpdateStatus", "ENtry Called by task %03lu", CORE_GET_TASK_ID));
	if (desc == NULL)
	{
		status = ILLEGAL_PARAMETER;
	}
	else
	{
		if (g_rcs_service_handle != UMR_RCS_SERVICE_HDL_INVALID) /*If invalid that means RCS not yet initialized*/
		{
		/* collecting command identifier. */
			comm_id = desc[RCS_INDEX_SET_RESPONSE_DESC];

			if(RCS_STATUS_SET_RESPONSE == comm_id)
			{
				desc_length = GET_USHORT(&desc[RCS_INDEX_STATUS_UPDATE_DESC_LENGTH]);
				desc_length += sizeof(UBYTE) + sizeof(USHORT); /* action_id(1) + desc_length(2) */
			}
			else
			{
			/* All other status updates from engine Ex. Mute, VolumeDB */
				desc_length = GET_USHORT(&desc[RCS_INDEX_STATUS_UPDATE_DESC_LENGTH]);
				desc_length += sizeof(UBYTE) + sizeof(USHORT); /* action_id(1) + desc_length(2) */
			}

			rcs_desc_copy = (UBYTE *)UMR_MEM_POOL_AllocateMemory(desc_length);
			if (rcs_desc_copy == NULL)
			{
				status = ERROR;
				UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "API_UMR_RCS_UpdateStatus", "Cannot allocate memory for copy of descriptor"));
			}
			else
			{
				/* Making a copy of the desc to handle in ou context*/
				memcpy((void*)rcs_desc_copy, (void*)desc, desc_length);

				/* allocate memory for the payload and then populate valuese */
				/*This is freed from the action handler*/
				payload = (UMR_RCS_PL_STATUS_UPDATE *)UMR_MEM_POOL_AllocateMemory(
												sizeof(UMR_RCS_PL_STATUS_UPDATE));

				if (payload != NULL)
				{
					payload->desc = rcs_desc_copy;
					msg.payload = payload;
					msg.handler = UMR_RCS_UpdateStatusHandler;
					msg.umr_msg_size = sizeof(UMR_MESSAGE);
					msg.event = UMR_EV_RCS_UPDATE_STATUS;

					if (!SYSTEM_STATUS_IS_OK(UMR_PostEvent(&msg)))
					{
						UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "API_UMR_RCS_UpdateStatus", "Failed to osted event  = 0x%X", msg.event));
						status = ERROR;
						/*Do nothing. If it is a SET command, our response timer will time out and error will be sent to SSM_UPNP to unblock it*/
					}
					else
					{
						UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "API_UMR_RCS_UpdateStatus", "Posted event  = 0x%X", msg.event));
					}
				}
				else
				{
					status = ERROR;
					UMR_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "API_UMR_RCS_UpdateStatus", "Cannot allocate memory for payload"));
				}

			}
			/* NOTE: Intentionally not freeing desc_copy. */
			/*It is freed  in UMR_RCS_UpdateStatusHandler */
		}
		else
		{
			UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "API_UMR_RCS_UpdateStatus", "RCS not ready for update. Wait for next update", CORE_GET_TASK_ID));
		}

		UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "API_UMR_RCS_UpdateStatus", "Status = 0x%X", status));
	}
	UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "API_UMR_RCS_UpdateStatus", "Exit status %d",status));
	return status;
}


