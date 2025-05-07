/*
    Copyright (c) CISCO Limited 2014

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    CISCO Limited and may not be used except in accordance with the terms
    of the license that you have entered into with CISCO Limited.
    Use of this material without an express license from CISCO Limited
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
#include "apiofs.h"
#include "apimodem.h"
#include "apisvm.h"
#include "apirtc.h"
#include "apixdbg.h"
#include "apicontext.h"



/*cmcf include */
#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_xml.h"
#include "systemalarm.h"
#include "systemconfig.h"

/*ssm upnp  include */
#include "system_common.h"
#include "ssm_common.h"
#include "ssm_upnp.h"
#include "ssm_upnp_device.h"


#include "svm_remote_device.h"
#include "svm_client.h"
#include "coredbg.h"

/* Component Includes */
#include "hnsm_api.h"
#include "hnsm_common.h"
#include "hnsm_internal.h"
#include "hnsm_mem.h"
#include "hnsm_xml.h"
#include "hnsm_xml_util.h"
#include "hnsm_srv_list.h"
#include "hnsm_srv.h"
#include "hnsm_srv_util.h"
#include "hnsm_srv_player.h"
#include "hnsm_log.h"
#include "hnsm_srv_session.h"
#include "hnsm_srv_avt.h"
#include "hnsm_srv_cm.h"
#include "hnsm_srv_svm.h"
#include "hnsm_srv_bms.h"

ULONG f_unique_bms_session_handle, indx = 0u;
static HNSM_SERVICE_LIST_UPDATE_INFO service_list_update_data = { HNSM_SL_SOURCE_HOME_NETWORK,HNSM_SL_STATUS_NOT_AVAILABLE,0x0000 };

/****************************************************************************
*
*  Function Name : HNSM_GetBMSInstanceID
*  Description   : This function is used to generate the BMS specific instance id.
*  Parameters    : IN: void
*  Returns       : LONG instance id
*
*****************************************************************************/
LONG HNSM_GetBMSInstanceID( void )
{
    LONG instanceID;

     f_unique_bms_session_handle++;

    if (f_unique_bms_session_handle > 0xffffffu)
    {
        f_unique_bms_session_handle = 1u;
    }

    instanceID = (LONG)((f_unique_bms_session_handle << 4) | (indx & (unsigned int)0xf));

    indx++;

    if (indx > 0xffffffu)
    {
        indx = 0u;
    }

    return instanceID;
}

/****************************************************************************
*
*  Function Name : HNSMS_HandleSVMEventServiceListUpdate
*  Description   : This function is used to send Service List Update.
*  Parameters    : IN: payload data with the MGW device status
*  Returns       : void
*
*****************************************************************************/
void HNSMS_BMS_HandleSVMEventServiceListUpdate( _HNSM_IN_ HNSMS_SVM_SERVICE_LIST_UPDATE_PAYLOAD *payload)
{
    HNSM_XML_VariableState state_variable;

    HNSM_DECLARE_FUNCTION(("HNSMS_HandleBMSStatusUpdate"));

    if(payload != NULL)
    {
        state_variable.variable_type = E_HNSM_XML_VariableType_BMS_ServiceListUpdate;
        state_variable.InstanceID = HNSM_GetBMSInstanceID();

        state_variable.specific.serviceListUpdate = payload->list_update_info;

        HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, "BMSInstanceID %d source [%d] status [%d] table_mask [%d]",
             state_variable.InstanceID ,
             payload->list_update_info.source,
             payload->list_update_info.status,
             payload->list_update_info.table_mask));

        service_list_update_data.source = payload->list_update_info.source;
        service_list_update_data.status = payload->list_update_info.status;
        service_list_update_data.table_mask = payload->list_update_info.table_mask;

        HNSMS_NotifyStateVariable(&state_variable, 1U);
     }
    else
    {
        HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, "HNSMS_HandleSVMEventSystemStatusInfoUpdate:: payload is null."));
    }
}

HNSM_INT_STATUS HNSMS_BMS_GetServiceListUpdate(_HNSM_IN_   const HNSM_XML_Action *action_request,
                                _HNSM_OUT_  HNSM_XML_Results *action_response,
                                _HNSM_OUT_  LONG *error_code,
                                _HNSM_OUT_  BYTE **error_text)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    HNSM_DECLARE_FUNCTION(("HNSMS_BMS_GetServiceListUpdate"));

    do
    {
        action_response->params.serviceListUpdate.source   = service_list_update_data.source;
        action_response->params.serviceListUpdate.status   = service_list_update_data.status ;
        action_response->params.serviceListUpdate.table_mask   = service_list_update_data.table_mask ;
        HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, "HNSMS_BMS_GetServiceListUpdate : source [%d] status [%d] table_mask [%d]",
             action_response->params.serviceListUpdate.source,
             action_response->params.serviceListUpdate.status,
             action_response->params.serviceListUpdate.table_mask));
        hnsm_status = HNSM_INT_STATUS_OK;

    }while(0);

    return hnsm_status;
}

