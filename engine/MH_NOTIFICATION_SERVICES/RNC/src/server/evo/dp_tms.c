/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Data Provider TMS message
*  Task/Module Name    :
*  File Name           : dp_tms.c
*  Author              : Vamsi U
*  Originated          :
*
*  Description         : To get notificaton from data provider module 
*
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  Author:     Date:   Nov 24 2014 16:26:10  $
*
******************************************************************************/
/*****************************************************************************
 Includes
 ****************************************************************************/
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <time.h>

/* Core specefic */
#include "type.h"
#include "hditype.h"
#include "device.h"
#include "xtv1_037.h"

#include "apitype.h"
#include "apigui.h"
#include "apidev.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apicagen.h"
#include "apiofs.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* RNC */
#include "system_common.h"
#include "rnc_msg.h"
#include "asn1_enc_plugin.h"
#include "tms_msg_target_ids.h"

/* MH_VWS */
#include "vws_common.h"
#include "vws_json.h"
#include "vwss_sp.h"
#include "vwss_sp_common.h"
#include "vwss_api_types.h"

/* data provider */
#include "db_client_api.h"
#include "dp_api.h"

#include "dp_tms.h"

/* For Logging */
#include "rnc_utils.h"

/* safec library */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif


/*****************************************************************************
 Defines
 ****************************************************************************/
#define NOTIFY_MSG_JSON_FIELD_CHANNEL_ID      "channel_id"
/*****************************************************************************
 Structure and Union
 ****************************************************************************/
typedef struct
{
    DP_TMS_LISTENER listener;
    uint32_t        prvdata;
}DP_TMS_CONTEXT;

/*****************************************************************************
 Global static variable
 ****************************************************************************/
static DP_TMS_CONTEXT *this;

static DBC_CLIENT_HANDLE f_db_client_handle = DP_API_INVALID_HANDLE;

/*****************************************************************************
 Local function prototype
 ****************************************************************************/
static STATUS SendDPTMSEvent(uint16_t function_id, uint8_t *msg, 
                                 uint32_t msg_size);
static void DBCallBack(DBC_CLIENT_HANDLE client_handle,uint32_t event,
                           void * payload);

/*****************************************************************************
 Function definction
 ****************************************************************************/
/* For fixing Warning Type  */
#ifdef  ENABLE_LP64_SUPPORT
SYSTEM_STATUS DP_TMS_Init(DP_TMS_LISTENER handler, uintptr_t user_tag)
#else
SYSTEM_STATUS DP_TMS_Init(DP_TMS_LISTENER handler, uint32_t user_tag)
#endif /* ENABLE_LP64_SUPPORT */
{
    static DP_TMS_CONTEXT dp_tms_ctx = {0};
    SYSTEM_STATUS   ret_status = SYSTEM_STATUS_OK;    
    STATUS status = NOT_OK;
    ULONG notify_mask = 0;
    DBC_CLIENT_INFO client_info = {{0}}; 

    DIAG_DECLARE_FUNCTION("DP_TMS_Init");
    DIAG_LOG_FN_ENTRY(g_rnc_diag_handle);
    
    this = &dp_tms_ctx;
    this->listener = handler;
    this->prvdata  = user_tag;
    /* For fixing Warning Type - [[-Wpointer-sign]] */
    #ifdef  ENABLE_LP64_SUPPORT
      strcpy((char*)client_info.name, (const char*) RNC_CLIENT_NAME);
    #else
      strcpy(client_info.name, (const UBYTE*) RNC_CLIENT_NAME);
    #endif /* ENABLE_LP64_SUPPORT */
    client_info.callback = (DBC_CallbackFunction)DBCallBack;    
    client_info.db_mask = DBC_DB_IBSI_MASK | DBC_DB_SERVICE_MASK;

    if (!SYSTEM_STATUS_IS_OK(ret_status = DBC_RegisterClient(&client_info, 
                                        &f_db_client_handle)))
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle, ("DBC_Registration failed. status = [0x%x]", status));        
    }
    
    DIAG_LOG_FN_EXIT(g_rnc_diag_handle, ret_status);
    return ret_status;
}

SYSTEM_STATUS DP_TMS_Term(void)
{
    SYSTEM_STATUS   ret_status = SYSTEM_STATUS_OK; 

    DIAG_DECLARE_FUNCTION("DP_TMS_Term");
    DIAG_LOG_FN_ENTRY(g_rnc_diag_handle);

    if (!(OK == (ret_status = DBC_DeRegisterClient(f_db_client_handle))))
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle, 
            ("RegisterDBClient failed. status = [0x%x]", ret_status));
        ret_status = SYSTEM_STATUS_NOT_OK; 
    }    

    DIAG_LOG_FN_EXIT(g_rnc_diag_handle, ret_status);
    return ret_status;
}

static void DBCallBack(DBC_CLIENT_HANDLE   client_handle,
                           uint32_t            event,
                           void *              payload)
{
    RNC_ASN1_ENC_PLUGIN asn1_enc_plugin = {0};
    uint16_t function_id = TMS_MSG_TARGET_ID_NULL;
    uint8_t *msg = NULL;
    uint32_t msg_size =0;
    BOOLEAN is_vws_context_initalized = FALSE;
#ifdef ENABLE_IBSI_SUPPORT
    DBC_IBSI_INFO *ibsi_info  = {0};
    DBC_NOTIFY_PL *l_payload = NULL;
    DBC_INFO dbc_info = {0};
#elif defined(ENABLE_EXTENDED_MHSI_SUPPORT)
    DBC_MHSI_INFO *mhsi_info  = {0};
    DBC_NOTIFY_PL *l_payload = NULL;
#endif

    PL_NEW_EIT_PF_SUB_TABLE *pf_table = NULL;
    SYSTEM_STATUS status = VWS_STATUS_ERROR;
    VWS_JSON_Context_t json_resp = {0};
    UBYTE  temp_str[VWS_TEMP_STRING_LENGTH_32B] = {0};

    DIAG_DECLARE_FUNCTION("DBCallBack");
    DIAG_LOG_FN_ENTRY(g_rnc_diag_handle);

#ifdef ENABLE_IBSI_SUPPORT

    switch (event)
    {
    case EVENT_IBSI_DB_OPENED:
        l_payload = (DBC_NOTIFY_PL *)payload;
        ibsi_info = (DBC_IBSI_INFO *)l_payload->pl;

        DBC_IBSI_DB_OpenAcknowledgement(client_handle, ibsi_info);
    break;
    case EVENT_IBSI_DB_CLOSED:
        l_payload = (DBC_NOTIFY_PL *)payload;
        ibsi_info = (DBC_IBSI_INFO *)l_payload->pl;

        dbc_info.source_db = DBC_SOURCE_DB_EVENT;
#ifdef ENABLE_SAFEC_LIB_SUPPORT
        memcpy_s(&(dbc_info.data),sizeof(DBC_IBSI_INFO),ibsi_info,sizeof(DBC_IBSI_INFO));
#else
        memcpy(&(dbc_info.data),ibsi_info, sizeof(DBC_IBSI_INFO));
#endif
        DBC_CleanUpDBHandles(client_handle, &dbc_info);

    break;
     case EVENT_IBSI_DB_SCHEDULE_COMPLETED:
    {
        l_payload = (DBC_NOTIFY_PL *)payload;
        ibsi_info = (DBC_IBSI_INFO *)l_payload->pl;

        msg = (uint8_t *)l_payload->pl;
        msg_size = sizeof(DBC_IBSI_INFO);

        function_id = TMS_MSG_TARGET_ID_IBSI_DB_SCHEDULE_COMPLETED;
    }
    break;
    case EVENT_IBSI_DB_SCHEDULE_FAILED:
    {
        l_payload = (DBC_NOTIFY_PL *)payload;
        ibsi_info = (DBC_IBSI_INFO *)l_payload->pl;

        msg = (uint8_t *)l_payload->pl;
        msg_size = sizeof(DBC_IBSI_INFO);

        function_id = TMS_MSG_TARGET_ID_IBSI_DB_SCHEDULE_FAILED;
    }
    break;
    default:
    break;
    }
#elif defined(ENABLE_EXTENDED_MHSI_SUPPORT)
    switch (event)
    {
        case EVENT_MHSI_DB_SCHEDULE_COMPLETED:
        {
            l_payload = (DBC_NOTIFY_PL *)payload;
            mhsi_info = (DBC_MHSI_INFO *)l_payload->pl;

            msg = (uint8_t *)l_payload->pl;
            msg_size = sizeof(DBC_MHSI_INFO);

            function_id = TMS_MSG_TARGET_ID_MHSI_DB_SCHEDULE_COMPLETED;
        }
        break;

        case EVENT_MHSI_DB_SCHEDULE_FAILED:
        {
            l_payload = (DBC_NOTIFY_PL *)payload;
            mhsi_info = (DBC_MHSI_INFO *)l_payload->pl;

            msg = (uint8_t *)l_payload->pl;
            msg_size = sizeof(DBC_MHSI_INFO);

            function_id = TMS_MSG_TARGET_ID_MHSI_DB_SCHEDULE_FAILED;
        }
        break;

        default:
        break;
    }
#endif

    if (event == EVENT_DBS_EITSCH_UPDATED)
    {
        DIAG_LOG_INFO(g_rnc_diag_handle,
            ("Got EVENT_DBS_EITSCH_UPDATED event"));
        function_id = TMS_MSG_TARGET_ID_SCHEDULE_UPDATE_LTV_PROGRAMS;
    }
    else if (event == EVENT_DBS_EITPF_UPDATED)
    {
        pf_table = (PL_NEW_EIT_PF_SUB_TABLE*)payload;
        DIAG_LOG_INFO(g_rnc_diag_handle,
            ("Got EVENT_DBS_EITPF_UPDATED event"));
        function_id = TMS_MSG_TARGET_ID_PRESENTATION_STATUS_NEW_PROGRAM;

        if (pf_table != NULL)
        {
            sprintf((char*)temp_str, "dvb://%x.%x.%x", pf_table->service.original_network_id,
               pf_table->service.transport_stream_id,
               pf_table->service.service_id);

            is_vws_context_initalized = TRUE;
            /* Notification JSON object */
            status = VWS_JSON_Context_Init(&json_resp);
            if (status != VWS_STATUS_OK)
            {
               is_vws_context_initalized = FALSE;
               DIAG_LOG_ERROR(g_rnc_diag_handle,
                   ("VWS_JSON_Context_Init -> Failed"));
            }
            else if (( status = VWS_JSON_StartObject(&json_resp)) != VWS_STATUS_OK )
            {
               DIAG_LOG_ERROR(g_rnc_diag_handle,
                   ("VWS_JSON_StartObject -> Failed"));
            }
            else if((status = VWS_Format_String_Property_To_JSON(&json_resp, NOTIFY_MSG_JSON_FIELD_CHANNEL_ID, temp_str)) != VWS_STATUS_OK )
            {
               DIAG_LOG_ERROR(g_rnc_diag_handle,
                   ("VWS_Format_String_Property_To_JSON -> Failed"));
            }
            else
            {
               VWS_JSON_EndObject(&json_resp);
            }

            msg = json_resp.buffer;
            msg_size = json_resp.offset;
        }
    }
    else
    {
        DIAG_LOG_INFO(g_rnc_diag_handle,
            ("Got Notification ID[0x%x]", event));
    }

    if ((function_id != TMS_MSG_TARGET_ID_NULL) &&
            (!(OK == SendDPTMSEvent( function_id, msg, msg_size))))
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle,( "Sending SendDPTMSEvent failed"));
    }

    if (is_vws_context_initalized == TRUE)
    {
        VWS_JSON_Context_Term(&json_resp);
    }

    DIAG_LOG_FN_EXIT(g_rnc_diag_handle, OK);
    return;
}

static STATUS SendDPTMSEvent(uint16_t function_id, uint8_t *msg, uint32_t msg_size)
{
    STATUS ret_status = OK;

    RNC_MSG_STAT rnc_status = RNC_MSG_STATUS_OK;
    RNC_ASN1_ENC_PLUGIN asn1_enc_plugin = {0};

    DIAG_DECLARE_FUNCTION("SendDPTMSEvent");
    DIAG_LOG_FN_ENTRY(g_rnc_diag_handle);

    DIAG_LOG_INFO(g_rnc_diag_handle, 
        ("SendDPTMSEvent : Encode the given Payload and get TMS message buffer"));

    rnc_status = RNC_ASN1_PLUGIN_Encode( &asn1_enc_plugin,
                        function_id, 0, msg, msg_size );

    if( rnc_status == RNC_MSG_STATUS_OK )
    {
        DIAG_LOG_INFO(g_rnc_diag_handle,
            ("SendDPTMSEvent : Msg Encoding Success...Send the event to RNC"));
        if(this && this->listener)
            this->listener(asn1_enc_plugin.buffer,asn1_enc_plugin.size, this->prvdata);
        RNC_ASN1_PLUGIN_Encode_Free(&asn1_enc_plugin);
    }
    else
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle,("SendDPTMSEvent : Msg Encoding Failed"));
        ret_status = NOT_OK;
    }
    
    DIAG_LOG_FN_EXIT(g_rnc_diag_handle, ret_status);
    return ret_status;
}

