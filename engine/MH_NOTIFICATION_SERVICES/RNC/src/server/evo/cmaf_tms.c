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
*  Project Name        : CMAF TMS message
*  Task/Module Name    :
*  File Name           : cmaf_tms.c
*  Author              : Prabahar Karnamaharajan
*  Originated          :
*
*  Description         : To get notificatons from CMAF module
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

/*Interactive Headers*/
#include "appmgrintent.h"

/* RNC */
#include "system_common.h"
#include "rnc_msg.h"
#include "asn1_enc_plugin.h"
#include "tms_msg_target_ids.h"
#include "cmaf_tms.h"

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
    CMAF_TMS_LISTENER listener;
    uint32_t          prv_data;
}CMAF_TMS_CONTEXT;


/*****************************************************************************
  Static variables
 ****************************************************************************/
static CMAF_TMS_CONTEXT *f_this;


/*****************************************************************************
 Local function prototype
 ****************************************************************************/
static STATUS SendCMAFTMSEvent(uint16_t function_id, uint8_t *msg,
                                      uint32_t msg_size);
static STATUS CMAFEventNotificationHandler(uint8_t *json_string,
                                                 uint32_t length);



/*****************************************************************************
 Function definction
 ****************************************************************************/
SYSTEM_STATUS CMAF_TMS_Init(CMAF_TMS_LISTENER handler, uint32_t user_tag)
{
    static CMAF_TMS_CONTEXT cmaf_tms_ctx  = {0};
    SYSTEM_STATUS           ret_status    = SYSTEM_STATUS_OK;
    STATUS                  appmgr_status = OK;

    DIAG_DECLARE_FUNCTION("CMAF_TMS_Init");
    DIAG_LOG_FN_ENTRY(g_rnc_diag_handle);

    f_this = &cmaf_tms_ctx;
    f_this->listener = handler;
    f_this->prv_data  = user_tag;
    appmgr_status = APPMGRRegisterWebIntentListener(&CMAFEventNotificationHandler);

    if (appmgr_status != OK )
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle,
            ("APPMGRRegisterWebIntentListener failed. status = [0x%x]",
            appmgr_status));
        ret_status = SYSTEM_STATUS_NOT_OK;
    }

    DIAG_LOG_FN_EXIT(g_rnc_diag_handle, ret_status);
    return ret_status;
}

SYSTEM_STATUS CMAF_TMS_Term(void)
{
    SYSTEM_STATUS           ret_status    = SYSTEM_STATUS_OK;
    STATUS                  appmgr_status = OK;

    DIAG_DECLARE_FUNCTION("CMAF_TMS_Term");
    DIAG_LOG_FN_ENTRY(g_rnc_diag_handle);

    appmgr_status = APPMGRRemoveWebIntentListener();

    if (appmgr_status != OK )
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle,
            ("APPMGRRemoveWebIntentListener failed. status = [0x%x]",
            appmgr_status));
        ret_status = SYSTEM_STATUS_NOT_OK;
    }

    DIAG_LOG_FN_EXIT(g_rnc_diag_handle, ret_status);
    return ret_status;
}

static STATUS CMAFEventNotificationHandler(uint8_t *json_string,
                uint32_t length)
{
    STATUS ret_status = OK;

    DIAG_DECLARE_FUNCTION("CMAFEventNotificationHandler");
    DIAG_LOG_FN_ENTRY(g_rnc_diag_handle);

    if (json_string != NULL)
    {
        DIAG_LOG_INFO(g_rnc_diag_handle,
         ("Got msg with length[%d] Str[%s]",
         length, json_string));
        ret_status = SendCMAFTMSEvent(TMS_MSG_TARGET_ID_CMAF_ONINTENT,
                                      json_string, length);
    }
    else
    {
       ret_status = ERROR;
       DIAG_LOG_INFO(g_rnc_diag_handle,
        ("Not propgating the event as got null msg, failed"));
    }
    DIAG_LOG_FN_EXIT(g_rnc_diag_handle, ret_status);
    return ret_status;
}

static STATUS SendCMAFTMSEvent(uint16_t function_id, uint8_t *msg,
                uint32_t msg_size)
{
    STATUS              ret_status       = OK;
    RNC_MSG_STAT        rnc_status       = RNC_MSG_STATUS_OK;
    RNC_ASN1_ENC_PLUGIN asn1_enc_plugin  = {0};

    DIAG_DECLARE_FUNCTION("SendCMAFTMSEvent");
    DIAG_LOG_FN_ENTRY(g_rnc_diag_handle);

    DIAG_LOG_INFO(g_rnc_diag_handle,
     ("SendCMAFTMSEvent : Encode the given Payload and get TMS message"));

    rnc_status = RNC_ASN1_PLUGIN_Encode( &asn1_enc_plugin,
                        function_id, 0, msg, msg_size );

    if (rnc_status == RNC_MSG_STATUS_OK)
    {
        DIAG_LOG_INFO(g_rnc_diag_handle,
          ("SendCMAFTMSEvent : Msg Encoding Success...Send the event to RNC"));

        if ((f_this) && (f_this->listener))
        {
            f_this->listener(asn1_enc_plugin.buffer,asn1_enc_plugin.size,
                f_this->prv_data);
        }
        RNC_ASN1_PLUGIN_Encode_Free(&asn1_enc_plugin);
    }
    else
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle,
            ("SendCMAFTMSEvent : Msg Encoding Failed"));
        ret_status = ERROR;
    }

    DIAG_LOG_FN_EXIT(g_rnc_diag_handle, ret_status);
    return ret_status;
}

