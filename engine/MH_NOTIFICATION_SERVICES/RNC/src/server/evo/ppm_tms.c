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
*  Project Name        : PPM TMS message
*  Task/Module Name    :
*  File Name           : ppm_tms.c
*  Author              : Shruthi Muralidhar
*  Originated          :
*
*  Description         : To get notificatons from PPM module 
*
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  Author:     Date:   Jan 15 2015 16:26:10  $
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
#include "ppm_tms.h"

/* VWS*/
#include "vws_common.h"
#include "vws_json.h"


/* PPM */
#include "apippm.h"


/* For Logging */
#include "rnc_utils.h"


/*****************************************************************************
 Defines
 ****************************************************************************/

/*****************************************************************************
 Structure and Union
 ****************************************************************************/
typedef struct
{
    PPM_TMS_LISTENER listener;
    uint32_t        prvdata;
}PPM_TMS_CONTEXT;


/*****************************************************************************
  Static variables
 ****************************************************************************/
static PPM_TMS_CONTEXT *this;
static PPM_API_CLIENT_HANDLE f_ppm_client_handle = PPM_API_INVALID_HANDLE;


/*****************************************************************************
 Local function prototype
 ****************************************************************************/
static STATUS SendPPMTMSEvent(uint16_t functionID, uint8_t *msg, uint32_t msg_size);
static PPM_API_STATUS PPMEventNotificationHandler(_in_ PPM_API_NOTIFICATION_PAYLOAD *payload);


/*****************************************************************************
 Function definction
 ****************************************************************************/
/* For fixing Warning Type  */
#ifdef  ENABLE_LP64_SUPPORT
SYSTEM_STATUS PPM_TMS_Init(PPM_TMS_LISTENER handler, uintptr_t user_tag)
#else
SYSTEM_STATUS PPM_TMS_Init(PPM_TMS_LISTENER handler, uint32_t user_tag)
#endif /* ENABLE_LP64_SUPPORT */
{
    static PPM_TMS_CONTEXT ppm_tms_ctx = {0};
    SYSTEM_STATUS ret_status = SYSTEM_STATUS_OK;
    PPM_API_STATUS ppm_api_status = PPM_API_STATUS_NOT_OK;


    DIAG_DECLARE_FUNCTION("PPM_TMS_Init");
    DIAG_LOG_FN_ENTRY(g_rnc_diag_handle);

    this = &ppm_tms_ctx;
    this->listener = handler;
    this->prvdata  = user_tag;

    ppm_api_status =
        PPM_API_RegisterClient((char *) PPM_RNC_CLIENT_NAME, &f_ppm_client_handle);

    /* Register th PPM for PPM events*/
    if (PPM_API_STATUS_OK == ppm_api_status)
    {
        ppm_api_status |=
            PPM_API_RegisterNotificationListener(f_ppm_client_handle,
                                                 PPMEventNotificationHandler);
    }

    if (PPM_API_STATUS_OK != ppm_api_status)
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle,
            ("PPM_API_RegisterNotificationListener failed. status = [0x%x]", ppm_api_status));
        ret_status = SYSTEM_STATUS_NOT_OK;
    }

    DIAG_LOG_FN_EXIT(g_rnc_diag_handle, ret_status);
    return ret_status;
}

SYSTEM_STATUS PPM_TMS_Term(void)
{
    SYSTEM_STATUS ret_status = SYSTEM_STATUS_OK;
    PPM_API_STATUS ppm_api_status = PPM_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("PPM_TMS_Term");
    DIAG_LOG_FN_ENTRY(g_rnc_diag_handle);


    ppm_api_status = PPM_API_UnRegisterClient(f_ppm_client_handle);
    if (PPM_API_STATUS_OK != ppm_api_status)
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle,
            ("PPM_API_UnRegisterClient failed. status = [0x%x]", ppm_api_status));
        ret_status = SYSTEM_STATUS_NOT_OK; 
    }

    DIAG_LOG_FN_EXIT(g_rnc_diag_handle, ret_status);
    return ret_status;
}

static PPM_API_STATUS PPMEventNotificationHandler(_in_ PPM_API_NOTIFICATION_PAYLOAD *payload)
{
    PPM_API_STATUS ret_status = PPM_API_STATUS_NOT_OK;
    SYSTEM_STATUS status = VWS_STATUS_ERROR;
    VWS_JSON_Context_t json_resp = {0};
    uint16_t tms_msg_target_id = 0;
    UBYTE encoded_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};

    DIAG_DECLARE_FUNCTION("PPMEventNotificationHandler");
    DIAG_LOG_FN_ENTRY(g_rnc_diag_handle);

    memset_s((void*)encoded_str,MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, 0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

    switch (payload->type)
    {
        case PPM_API_NOTIFICATION_TYPE_REMINDER:
            tms_msg_target_id = TMS_MSG_TARGET_ID_REMINDER;

            /* Frame Reminder Notification JSON object */
            status = VWS_JSON_Context_Init(&json_resp);
            if (status != VWS_STATUS_OK)
            {
                DIAG_LOG_ERROR(g_rnc_diag_handle,
                    ("VWS_JSON_Context_Init -> Failed"));
            }
            else if (( status = VWS_JSON_StartObject(&json_resp)) != VWS_STATUS_OK )
            {
                DIAG_LOG_ERROR(g_rnc_diag_handle,
                    ("VWS_JSON_StartObject -> Failed"));
            }
            else if((status = VWS_JSON_URI_Encode((char*)payload->payload.rem_payload.content_identifier,
                                                   MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,(char*)encoded_str)) != VWS_STATUS_OK)
            {
                DIAG_LOG_ERROR(g_rnc_diag_handle,
                    ("VWS_JSON_URI_Encode -> Failed"));
            }
            else
            {
          /* For fixing Warning Type - [[-Wpointer-sign]] */
         #ifdef  ENABLE_LP64_SUPPORT
                VWS_Format_String_Property_To_JSON(&json_resp, "scheduleInstanceId",(char*)encoded_str);
         #else
                VWS_Format_String_Property_To_JSON(&json_resp, "scheduleInstanceId",encoded_str);
         #endif /* ENABLE_LP64_SUPPORT */
          VWS_Format_Uint32_Property_To_JSON(&json_resp, "type", payload->payload.rem_payload.rem_notification_type);
                VWS_JSON_EndObject(&json_resp);
            }
            break;

        case PPM_API_NOTIFICATION_TYPE_RECORD:
            switch(payload->payload.rec_payload.rec_notification_type)
            {
                case PPM_API_RECORD_NOTIFICATION_TYPE_RECORD_STARTED:
                case PPM_API_RECORD_NOTIFICATION_TYPE_RECORD_FAILED:
#ifdef ENABLE_FP_LED_MULTIBLINK
                    APISetMultiBlinkFPIndicator(INDICATOR_COMMAND,2);
#endif
                    break;

                case PPM_API_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED:
#ifdef ENABLE_FP_LED_MULTIBLINK
                    APISetMultiBlinkFPIndicator(INDICATOR_COMMAND,2);
#endif
                    tms_msg_target_id = TMS_MSG_TARGET_ID_RECORD_STOPPED;
                    /* Frame Reminder Notification JSON object */
                    status = VWS_JSON_Context_Init(&json_resp);
                    if (status != VWS_STATUS_OK)
                    {
                        DIAG_LOG_ERROR(g_rnc_diag_handle,
                            ("VWS_JSON_Context_Init -> Failed"));
                    }
                    else if (( status = VWS_JSON_StartObject(&json_resp)) != VWS_STATUS_OK )
                    {
                        DIAG_LOG_ERROR(g_rnc_diag_handle,
                            ("VWS_JSON_StartObject -> Failed"));
                    }
                    else
                    {
                        /* For fixing Warning Type - [[-Wpointer-sign]] */
                        #ifdef  ENABLE_LP64_SUPPORT
                          VWS_Format_String_Property_To_JSON(&json_resp, "ContentId",(char *)payload->payload.rec_payload.content_identifier);
                        #else
                          VWS_Format_String_Property_To_JSON(&json_resp, "ContentId",payload->payload.rec_payload.content_identifier);
                        #endif /* ENABLE_LP64_SUPPORT */
                           VWS_JSON_EndObject(&json_resp);
                    }
                    break;
                default:
                    break;
            }
            break;

        default:
            break;
    }

    if ( status == VWS_STATUS_OK )
    {
        DIAG_LOG_INFO(g_rnc_diag_handle,
            ("PPMEventNotificationHandler : JSON Output : => [%s]", json_resp.buffer));
        /* For fixing Warning Type - [[-Wpointer-sign]] */
        #ifdef  ENABLE_LP64_SUPPORT
             SendPPMTMSEvent( tms_msg_target_id, (uint8_t *)json_resp.buffer, json_resp.offset );
		#else
		     SendPPMTMSEvent( tms_msg_target_id, json_resp.buffer, json_resp.offset );
		#endif /* ENABLE_LP64_SUPPORT */
        ret_status = PPM_API_STATUS_OK;
    }
    else
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle,
            ("PPMEventNotificationHandler -> Failed"));
    }

    VWS_JSON_Context_Term(&json_resp);

    DIAG_LOG_FN_EXIT(g_rnc_diag_handle, ret_status);

    return ret_status;

}


static STATUS SendPPMTMSEvent(uint16_t functionID, uint8_t *msg, uint32_t msg_size)
{
    STATUS ret_status = OK;

    RNC_MSG_STAT rnc_status;
    RNC_ASN1_ENC_PLUGIN asn1_enc_plugin;

    DIAG_DECLARE_FUNCTION("SendPPMTMSEvent");
    DIAG_LOG_FN_ENTRY(g_rnc_diag_handle);


    DIAG_LOG_INFO(g_rnc_diag_handle,
        ("SendPPMTMSEvent : Encode the given Payload and get TMS message buffer"));

    rnc_status = RNC_ASN1_PLUGIN_Encode( &asn1_enc_plugin,
                        functionID, 0, msg, msg_size );

    if (rnc_status == RNC_MSG_STATUS_OK)
    {
        DIAG_LOG_INFO(g_rnc_diag_handle,
            ("SendPPMTMSEvent : Msg Encoding Success...Send the event to RNC"));

        if (this && this->listener)
            this->listener(asn1_enc_plugin.buffer,asn1_enc_plugin.size, this->prvdata);
        RNC_ASN1_PLUGIN_Encode_Free(&asn1_enc_plugin);
    }
    else
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle,
            ("SendPPMTMSEvent : Msg Encoding Failed"));
        ret_status = NOT_OK;
    }

    DIAG_LOG_FN_EXIT(g_rnc_diag_handle, ret_status);
    return ret_status;
}




