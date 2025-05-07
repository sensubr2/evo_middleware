/*
    Copyright (c) NDS Limited 2013

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the license that you have entered into with NDS Limited.
    Use of this material without an express license from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#include <string.h>
/*xtv include include */
#include "xtvtypes.h"
#include "uplayer.h"

/* ANSI includes */
#include "type.h"
#include "apitype.h"
#include "apicagen.h"
#include "apixdbg.h"


#include "stdint.h"
#include "ssm_upnp.h" /*for hnsm_client.h*/
#include "systemutil_xml.h"
#include "apitype.h"
#include "parambagtypes.h"
#include "parambagapi.h"

#include "navitypes.h"
#include "naviapi.h"
#include "content_util.h"
#include "device.h"
#include "apisvm.h"
#include "coredbg.h"

#include "ssm_upnp_client.h"

#include "systemalarm.h"
#include "hnsm_api.h"
#include "hnsm_common.h"
#include "hnsm_internal.h"
#include "hnsm_xml.h"
#include "hnsm_client.h"
#include "hnsm_log.h"
#include "hnsm_mem.h" 
#include "hnsm_clnt_bms.h"
#include "hnsm_clnt_util.h"


static UBYTE f_device_udn[HNSM_UPNP_DEVICE_UDN_LEN] = {0};
static HNSM_SERVICE_LIST_UPDATE_INFO service_list_update_data = { HNSM_SL_SOURCE_HOME_NETWORK,HNSM_SL_STATUS_UNDEF,0x0000 };


static FP_GATEWAY_STATUS_HANDLER_CB  GatewayStatusHandlerCallback = NULL;

static void HNSMC_ProcessServiceListUpdateUPNPError(
                                _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload );

static void HNSMC_ProcessServiceListUpdateUPNPSuccess(
                                        _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload );


/****************************************************************************
*
*  Function Name:  HNSMC_ProcessServiceListUpdateResults
*  Description   :Process Device Status Results
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
void HNSMC_ProcessServiceListUpdateResults(
                                        _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload )
{

	HNSM_DECLARE_FUNCTION("HNSMC_ProcessPrepareForConnectionResults");

    if((payload->ret_status != SSM_STATUS_OK)
            || (payload->error_code != 0))
    {
        HNSMC_ProcessServiceListUpdateUPNPError(payload);
    }
    else
    {
        HNSMC_ProcessServiceListUpdateUPNPSuccess(payload);
    }
}

/****************************************************************************
*
*  Function Name:  HNSMC_ProcessServiceListUpdateUPNPError
*  Description   :Process Device Status Error
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
static void HNSMC_ProcessServiceListUpdateUPNPError(
                                _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload )
{
    HNSM_DECLARE_FUNCTION("HNSMC_ProcessPrepareForConnectionUPNPError");
    /*Need to handle the error later*/
    //HNSMC_HandleSSMError(payload->error_code, session);

}

static void HNSMC_NotifyServiceListUpdate(_HNSM_IN_ HNSM_SERVICE_LIST_UPDATE_INFO serviceListUpdate)
{
    GATEWAY_STATUS_INFO info = {0};

    HNSM_DECLARE_FUNCTION("HNSMC_NotifyServiceListUpdate");

    
    if(GatewayStatusHandlerCallback != NULL)
    {
        if(service_list_update_data.status != serviceListUpdate.status)
        {
            service_list_update_data = serviceListUpdate;
            
            if(serviceListUpdate.status == HNSM_SL_STATUS_SUCCESS)
            {
                info.status = GATEWAY_STATUS_AVAILABLE;
                info.reason = GATEWAY_REASON_NONE;
            }
            else
            {
                info.status = GATEWAY_STATUS_NOT_AVAILABLE;
                info.reason = GATEWAY_REASON_SERVICE_LIST_TIME_OUT;
            }
            GatewayStatusHandlerCallback(f_device_udn, &info);
        }
        else
        {
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"ServiceListUpdate has been sent already"));
        }
    }
    else
    {
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"GatewayStatusHandlerCallback is not registered"));
    }
}

/****************************************************************************
*
*  Function Name:  HNSMC_ProcessDeviceStatusUPNPSuccess
*  Description   :Process Device Status Success
*  Parameters    :
*  Returns       : None
*
*****************************************************************************/
static void HNSMC_ProcessServiceListUpdateUPNPSuccess(
                                        _HNSM_IN_ HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD *payload )
{
    HNSM_XML_Results action_result;

    HNSM_DECLARE_FUNCTION("HNSMC_ProcessServiceListUpdateUPNPSuccess");
    HNSM_LOG_FN_ENTRY();

    IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSLS START 3", "Received ServiceList update response from MGW"));

   if(HNSM_INT_STATUS_OK != HNSM_XML_ActionRes_ParseDoc(
                                                    HNSM_XML_ActionType_BMS_GetServiceListUpdate,
                                                    payload->action_result,
                                                    &action_result))
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"Parsing the ServiceList update document failure"));
    }
    else
    {
        HNSMC_NotifyServiceListUpdate(action_result.params.serviceListUpdate);
    }
    HNSM_LOG_FN_EXIT();
}
/****************************************************************************
*
*  Function Name:  HNSMC_PerformServiceListUpdateAction
*  Description   :Perform Service List Update Status Action
*  Parameters    :
*  Returns       : HNSM_INT_STATUS
*
*****************************************************************************/
HNSM_INT_STATUS  BMS_RegisterForServiceListUpdateAction(
                                            _HNSM_IN_ BMS_EVENT *event)
{
    HNSM_XML_Action action;
    USHORT device_id_len = HNSM_DEVICE_ID_LEN;
    UBYTE device_id[HNSM_DEVICE_ID_LEN] = {0};
    HNSM_INT_STATUS  hnsm_status = HNSM_INT_STATUS_NOT_OK;

    HNSM_DECLARE_FUNCTION("HNSMC_PerformDeviceStatusAction");
    memset(&action, 0x00, sizeof(HNSM_XML_Action));

    do
    {
        GatewayStatusHandlerCallback = event->payload.reg_serv_list_update.callback;
       
        memcpy(f_device_udn, event->payload.reg_serv_list_update.device_udn, HNSM_UPNP_DEVICE_UDN_LEN);
            
        /* Invoke Action: BMS-ServiceListUpdate */
        action.action_type = HNSM_XML_ActionType_BMS_GetServiceListUpdate;

        /*Setting the default values for service_list_update_data*/
        service_list_update_data.source = HNSM_SL_SOURCE_HOME_NETWORK;
        service_list_update_data.status = HNSM_SL_STATUS_UNDEF;
        service_list_update_data.table_mask = 0x0000;
        
        /*No need of keeping cookie and instance ID*/
        /*Paramters corresponding to action*/

        /*TODO: check what should be the format for protocol info*/
     //   action.params.cm_prepare.remoteProtocolInfo = (UBYTE *)HNSM_CLNT_REMOTE_PROTOCOL_INFO;

        /*Fill device id from verifer */        
        if (GCA_OK != APIDRMGetDRMDeviceId(device_id, &device_id_len))
             {
                 HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"APIDRMGetDRMDeviceId FAILURE"));
                 break;
             }
        
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"BMS:Service List update action for device id %s", device_id));
        
        action.params.service_list_update.service_list_update_id = strtol((const BYTE *)device_id, NULL, 10);

        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"BMS:Service List update action for service_list_update_id %ld", action.params.service_list_update.service_list_update_id));
       
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"BMS:Service List update action for event->payload.reg_serv_list_update.device_udn = %s, f_device_udn = %s, HNSM_UPNP_DEVICE_UDN_LEN = %d", event->payload.reg_serv_list_update.device_udn,f_device_udn,HNSM_UPNP_DEVICE_UDN_LEN));

        hnsm_status = HNSMC_Util_BMSInvokeAction(event->payload.reg_serv_list_update.device_udn, &action);
        
    }while(0);

    if (hnsm_status != HNSM_INT_STATUS_OK)
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"BMS:Prepare for device aciton FAILURE"));

        //HNSMC_HandlePerformActionFailure(HNSM_XML_ActionType_CM_PrepareForConnection, hnsmc_session);
    }
    else
    {
        IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSLS START 2", "Sent DeviceResults request to MGW"));
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"BMS:Prepare for device status aciton invoked successfully"));
    }

    if(event->payload.reg_serv_list_update.device_udn != NULL)
    {
        HNSM_Mem_Free((void*)event->payload.reg_serv_list_update.device_udn);
    }
    
    return hnsm_status;
}

HNSM_INT_STATUS HNSMC_ProcessServiceListUpdateData(
                                                        _HNSM_IN_ HNSM_SERVICE_LIST_UPDATE_INFO serviceListUpdate)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_OK;

    HNSM_DECLARE_FUNCTION("HNSMC_ProcessServiceListUpdateData");

    HNSMC_NotifyServiceListUpdate(serviceListUpdate);

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"status=%d", hnsm_status));
    return hnsm_status;
}

STATUS BMS_RegisterForServiceListUpdate(_HNSM_IN_ BMS_EVENT *event)
{

    HNSM_STATUS status = HNSM_STATUS_SUCCESS;
    STATUS ret_status = NOT_OK;
    BMS_EVENT evt = {0};

    HNSM_DECLARE_FUNCTION("BMS_RegisterForServiceListUpdate");
    HNSM_LOG_FN_ENTRY() ;

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "event->type [%d]", event->type));
    
    switch (event->type)
    {
        case BMS_EVENT_TYPE_REGISTER_FOR_SERVICE_LIST_UPDATE:
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "BMS_EVENT_TYPE_REGISTER_FOR_SERVICE_LIST_UPDATE"));

            evt.payload.reg_serv_list_update.device_udn = (UBYTE*)HNSM_Mem_Alloc(HNSM_UPNP_DEVICE_UDN_LEN);
            
            if(evt.payload.reg_serv_list_update.device_udn != NULL)
            {
                memcpy(evt.payload.reg_serv_list_update.device_udn, event->payload.reg_serv_list_update.device_udn, HNSM_UPNP_DEVICE_UDN_LEN);
                evt.payload.reg_serv_list_update.callback = event->payload.reg_serv_list_update.callback;
                status = HNSM_STATUS_SUCCESS;
            }   
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "BMS_EVENT_TYPE_REGISTER_FOR_SERVICE_LIST_UPDATED"));

        break;

        default :
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "Unsupported Event"));
            status = HNSM_STATUS_PARAMETER_ERROR;
        break;
    }

    if (status == HNSM_STATUS_SUCCESS)
    {
        HNSM_SendMessage((HNSM_EVENT)HNSMC_EV_BMS_REGISTER_FOR_SERVICE_LIST_UPDATE, &evt, sizeof(BMS_EVENT));
        ret_status = OK;
    }

    HNSM_LOG_RETURN((HNSM_TRACE_INFO_INFO, "status [%d]", ret_status));
    HNSM_LOG_FN_EXIT();
    return ret_status;
}

