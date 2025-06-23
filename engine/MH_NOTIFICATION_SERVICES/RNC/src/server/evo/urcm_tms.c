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
*  Project Name        :  RNC URCM adaptor
*  Task/Module Name    :
*  File Name           :  urcm_adpt.c
*  Author              :
*  Originated          :
*
*  Description         :
*
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:     $$Date:   Nov 27 2013 16:26:10  $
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

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"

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

/* VWS*/
#include "vws_common.h"
#include "vws_json.h"

#include "mw_adpt_task.h"
#include "urcm.h"
#include "urcm_tms.h"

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
    URCM_RESOLVER_ID    resolver_id;
    URCM_TMS_LISTENER   listener;
    uint32_t            prvdata;
}URCM_TMS_CONTEXT;

typedef struct _URCM_TMS_CONFLICT_INFO
{
    URCM_CONFLICTED_ITEM *conflict_items;
    USHORT no_of_items;
    ULONG conflict_mask;
} URCM_TMS_CONFLICT_INFO;

/*****************************************************************************
 Global static variable
 ****************************************************************************/
static URCM_TMS_CONTEXT *this;

/*****************************************************************************
 Local function prototype
 ****************************************************************************/
static URCM_STATUS URCM_TMS_ConflictListener( URCM_CONFLICT_INITIATOR    *initiator,
                                    ULONG conflict_mask, URCM_CONFLICT_NOTIFICATION  conflict_notification );

static URCM_STATUS ConflictItemsCallback(URCM_RESPONSE *response,
                        URCM_CONFLICTED_ITEM *conflict_items, USHORT no_of_items);

static void ProcessURCMEvent(URCM_CONFLICT_INITIATOR *initiator, ULONG conflict_mask);

static void ProcessConflictInfo(URCM_TMS_CONFLICT_INFO *conflict_info);

static void CopyConflictInfo(URCM_TMS_CONFLICT_INFO *conflict_info,
                                            URCM_CONFLICTED_ITEM *conflict_items,
                                            USHORT no_of_items, ULONG conflict_mask);

static void GetConflictItems(URCM_CONFLICT_INITIATOR *initiator);

static void FreeConflictInitiator(URCM_CONFLICT_INITIATOR *conflict_initiator);

static void FreeConflictInfo(URCM_TMS_CONFLICT_INFO *conflict_info);

static void SendConflictInfo(URCM_TMS_CONFLICT_INFO *conflict_info);

static void NotifyDiskConflict(URCM_CONFLICT_INITIATOR *initiator);

/*****************************************************************************
 Function definction
 ****************************************************************************/
/* For fixing Warning Type  */
#ifdef  ENABLE_LP64_SUPPORT
SYSTEM_STATUS URCM_TMS_Init( URCM_TMS_LISTENER listener,
                             uintptr_t user_tag)
#else
SYSTEM_STATUS URCM_TMS_Init( URCM_TMS_LISTENER listener,
                             uint32_t user_tag)
#endif /* ENABLE_LP64_SUPPORT */                             
{
    SYSTEM_STATUS   ret_status = SYSTEM_STATUS_NOT_OK;
    URCM_STATUS     status = URCM_STATUS_ERROR;
    static URCM_TMS_CONTEXT urcm_tms_ctx = {0};
    ULONG notify_mask = 0;

    DIAG_DECLARE_FUNCTION("URCM_TMS_Init");
    DIAG_LOG_FN_ENTRY(g_rnc_diag_handle);

    if (NULL == listener)
    {
        goto Exit;
    }

    DIAG_LOG_INFO(g_rnc_diag_handle,("Calling URCM_Init"));

    status = URCM_Init();
    if (URCM_STATUS_OK != status && URCM_STATUS_ALREADY_INITIALIZED != status)
    {
        goto Exit;
    }

    this = &urcm_tms_ctx;
    notify_mask = URCM_CONFLICT_MASK_END; /* Enable for all confilct events */

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Calling URCM_RegisterImmConflictListener"));

    status = URCM_RegisterImmConflictListener(&(this->resolver_id),
                                notify_mask,
                                URCM_TMS_ConflictListener);
    if (status != URCM_STATUS_OK)
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle,
            ("URCM_RegisterImmConflictListener failed. status = [0x%x]", status));
        goto Exit;
    }

    this->listener = listener;
    this->prvdata  = user_tag;
    ret_status = SYSTEM_STATUS_OK;

Exit:
    DIAG_LOG_FN_EXIT(g_rnc_diag_handle, ret_status);
    return ret_status;
}

SYSTEM_STATUS URCM_TMS_Term(void)
{
    SYSTEM_STATUS   ret_status = SYSTEM_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("URCM_TMS_Term");
    DIAG_LOG_FN_ENTRY(g_rnc_diag_handle);

    if (URCM_STATUS_OK == URCM_RegisterImmConflictListener(&(this->resolver_id),
                                                        URCM_CONFLICT_MASK_END, NULL))
    {
        ret_status = SYSTEM_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(g_rnc_diag_handle, ret_status);
    return ret_status;
}

static URCM_STATUS URCM_TMS_ConflictListener(URCM_CONFLICT_INITIATOR *initiator,
                            ULONG conflict_mask, URCM_CONFLICT_NOTIFICATION  conflict_notification)
{
    URCM_STATUS status = URCM_STATUS_OK;

    DIAG_DECLARE_FUNCTION("URCM_TMS_ConflictListener");
    DIAG_LOG_FN_ENTRY(g_rnc_diag_handle);

    /* parse the confilct info and form the TMS message */
    switch (conflict_notification)
    {
    case URCM_CONFLICT_NOTIFICATION_OPENED:
        if (conflict_mask & URCM_CONFLICT_MASK_TUNER_IMMEDIATE ||
            conflict_mask & URCM_CONFLICT_MASK_DISK_IMMEDIATE)
        {
            ProcessURCMEvent(initiator, conflict_mask);
        }
        break;

    default:
        DIAG_LOG_ERROR(g_rnc_diag_handle, ("Events Not processed by TMS URCM", status));
        break;
    }

    DIAG_LOG_FN_EXIT(g_rnc_diag_handle, status);
    return status;
}

SYSTEM_STATUS URCM_TMS_Handle_Conflict_Event(RNC_MW_ADPT_EVENT event,
                                             void* payload, uint32_t pl_size)
{
    DIAG_DECLARE_FUNCTION("URCM_TMS_Handle_Conflict_Event");
    DIAG_LOG_FN_ENTRY(g_rnc_diag_handle);

    switch (event)
    {
    case CONFLICT_IMMINENT_DISK:
        NotifyDiskConflict((URCM_CONFLICT_INITIATOR *)payload);
        break;
    case CONFLICT_IMMINENT_TUNER:
        GetConflictItems((URCM_CONFLICT_INITIATOR *)payload);
        break;
    case CONFLICT_NOTIFY:
        ProcessConflictInfo((URCM_TMS_CONFLICT_INFO *)payload);
        break;
    }

    DIAG_LOG_FN_EXIT(g_rnc_diag_handle, SYSTEM_STATUS_OK);
    return SYSTEM_STATUS_OK;
}

static void NotifyDiskConflict(URCM_CONFLICT_INITIATOR *initiator)
{
    URCM_STATUS status = URCM_STATUS_ERROR;


    RNC_MSG_STAT        rnc_status = RNC_MSG_STATUS_FAILURE;
    VWS_JSON_Context_t  json_resp = {0};
    RNC_ASN1_ENC_PLUGIN asn1_enc_plugin = {0};


    DIAG_DECLARE_FUNCTION("NotifyDiskConflict");
    DIAG_LOG_FN_ENTRY(g_rnc_diag_handle);

    status= status;

    if (VWS_STATUS_OK != VWS_JSON_Context_Init(&json_resp))
        goto Exit;

    if (VWS_STATUS_OK != VWS_JSON_StartObject(&json_resp))
        goto Exit;

    if (VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(&json_resp, "initiator",
                                                (const char *)initiator))
        goto Exit;

    if (VWS_STATUS_OK != VWS_JSON_EndObject(&json_resp))
        goto Exit;

#ifdef ENABLE_FP_LED_MULTIBLINK
    APISetMultiBlinkFPIndicator(INDICATOR_COMMAND,2);
#endif

    rnc_status = RNC_ASN1_PLUGIN_Encode(&asn1_enc_plugin, TMS_MSG_TARGET_ID_CONFLICT_IMMINENT_DISK, 0,
                                        (uint8_t *)json_resp.buffer, json_resp.offset);

    if (rnc_status != RNC_MSG_STATUS_OK)
    {
        goto Exit;
    }

    this->listener(asn1_enc_plugin.buffer,asn1_enc_plugin.size, this->prvdata);
    RNC_ASN1_PLUGIN_Encode_Free(&asn1_enc_plugin);

Exit:
    VWS_JSON_Context_Term(&json_resp);

    FreeConflictInitiator(initiator);

    DIAG_LOG_FN_EXIT(g_rnc_diag_handle, status);
}

static void GetConflictItems(URCM_CONFLICT_INITIATOR *initiator)
{
    URCM_STATUS status = URCM_STATUS_ERROR;

    DIAG_DECLARE_FUNCTION("GetConflictItems");
    DIAG_LOG_FN_ENTRY(g_rnc_diag_handle);
    status= status;

    status = URCM_GetConflictItems(initiator, URCM_CONFLICT_MASK_TUNER_IMMEDIATE,
                ConflictItemsCallback, (URCM_USER_TAG)URCM_CONFLICT_MASK_TUNER_IMMEDIATE);

    FreeConflictInitiator(initiator);

    DIAG_LOG_FN_EXIT(g_rnc_diag_handle, status);
}

static void ProcessConflictInfo(URCM_TMS_CONFLICT_INFO *conflict_info)
{
    SendConflictInfo(conflict_info);
    FreeConflictInfo(conflict_info);
}

static void ProcessURCMEvent(URCM_CONFLICT_INITIATOR *initiator, ULONG conflict_mask)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    URCM_CONFLICT_INITIATOR conflict_initiator = {0};

    DIAG_DECLARE_FUNCTION("ProcessURCMEvent");
    DIAG_LOG_FN_ENTRY(g_rnc_diag_handle);

    if (NULL == initiator || NULL == initiator->content_identifier || NULL == initiator->target)
        goto Exit;

    if (NULL == (conflict_initiator.content_identifier = RNC_UTILS_Alloc(initiator->content_identifier_len + 1)))
    {
        goto Exit;
    }

#ifdef ENABLE_LP64_SUPPORT
    memset(conflict_initiator.content_identifier, 0, (size_t)(initiator->content_identifier_len + 2));
#else
    memset(conflict_initiator.content_identifier, 0, sizeof(initiator->content_identifier_len + 2));
#endif

    if (EOK != strcpy_s((char *)conflict_initiator.content_identifier,
                    initiator->content_identifier_len + 1,
                    (const char*)initiator->content_identifier))
    {
        goto Exit;
    }
    conflict_initiator.content_identifier_len = initiator->content_identifier_len;

    if (NULL == (conflict_initiator.target = RNC_UTILS_Alloc(sizeof(URCM_TARGET))))
    {
        FreeConflictInitiator(&conflict_initiator);
        goto Exit;
    }
    memset(conflict_initiator.target, 0, sizeof(URCM_TARGET));
    (conflict_initiator.target)->target_type = initiator->target->target_type;
    conflict_initiator.request_type = initiator->request_type;
    (conflict_initiator.request_info).context_id = (initiator->request_info).context_id;

    if (conflict_mask & URCM_CONFLICT_MASK_TUNER_IMMEDIATE) 
    {
        status = RNC_MW_ADPTR_Send_Event(CONFLICT_IMMINENT_TUNER,
                    (const void*) &conflict_initiator, sizeof(URCM_CONFLICT_INITIATOR));
    } 
    else if (conflict_mask & URCM_CONFLICT_MASK_DISK_IMMEDIATE)
    {
        status = RNC_MW_ADPTR_Send_Event(CONFLICT_IMMINENT_DISK,
                    (const void*) &conflict_initiator, sizeof(URCM_CONFLICT_INITIATOR));
    }
    /* Memory allocated for members which are pointers are freed
       when the event is processed */


    if (SYSTEM_STATUS_OK != status)
        FreeConflictInitiator(&conflict_initiator);

Exit:
    DIAG_LOG_FN_EXIT(g_rnc_diag_handle, status);
}

static void FreeConflictInitiator(URCM_CONFLICT_INITIATOR *conflict_initiator)
{
    if (NULL == conflict_initiator)
        goto Exit;

    RNC_UTILS_CheckFreeSetNull((void **)&(conflict_initiator->content_identifier));
    RNC_UTILS_CheckFreeSetNull((void **)&(conflict_initiator->target));

Exit:
    return;
}

static URCM_STATUS ConflictItemsCallback(URCM_RESPONSE *response,
                        URCM_CONFLICTED_ITEM *conflict_items, USHORT no_of_items)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    URCM_STATUS ret_status = URCM_STATUS_ERROR;
    URCM_TMS_CONFLICT_INFO conflict_info = {0};

    DIAG_DECLARE_FUNCTION("ConflictItemsCallback");
    DIAG_LOG_FN_ENTRY(g_rnc_diag_handle);

    if (NULL == response || URCM_STATUS_OK != response->req_status)
        goto Exit;

    CopyConflictInfo(&conflict_info, conflict_items, no_of_items, (ULONG)response->user_tag);

    if (NULL == conflict_info.conflict_items)
        goto Exit;

    /* Memory allocated for members which are pointers are freed
       when the event is processed */
    status = RNC_MW_ADPTR_Send_Event(CONFLICT_NOTIFY, (const void*) &conflict_info,
                                                    sizeof(URCM_TMS_CONFLICT_INFO));

    if (SYSTEM_STATUS_OK != status)
        FreeConflictInfo(&conflict_info);

    ret_status = URCM_STATUS_OK;

Exit:
    DIAG_LOG_FN_EXIT(g_rnc_diag_handle, ret_status);
    return ret_status;
}

static void CopyConflictInfo(URCM_TMS_CONFLICT_INFO *conflict_info,
                                            URCM_CONFLICTED_ITEM *conflict_items,
                                            USHORT no_of_items, ULONG conflict_mask)
{
    USHORT idx = 0;
    URCM_CONFLICTED_ITEM *conflict_list = NULL;

    conflict_info->no_of_items = no_of_items;
    conflict_info->conflict_mask = conflict_mask;

    if (NULL == (conflict_list = RNC_UTILS_Alloc(sizeof(URCM_CONFLICTED_ITEM) * no_of_items)))
    {
        goto Exit;
    }

    memset(conflict_list, 0, sizeof(URCM_CONFLICTED_ITEM) * no_of_items);
    conflict_info->conflict_items = conflict_list;

    for (idx = 0; idx < no_of_items; idx++)
    {
        conflict_list[idx].content_identifier =
            RNC_UTILS_Alloc(conflict_items[idx].content_identifier_len + 1);
        if (NULL == conflict_list[idx].content_identifier)
        {
            FreeConflictInfo(conflict_info);
            goto Exit;
        }
        memset(conflict_list[idx].content_identifier, 0, conflict_items[idx].content_identifier_len + 1);
        if (EOK != strcpy_s((char *)conflict_list[idx].content_identifier,
                    conflict_items[idx].content_identifier_len + 1,
                    (const char*)conflict_items[idx].content_identifier))
        {
            FreeConflictInfo(conflict_info);
            goto Exit;
        }
        conflict_list[idx].content_identifier_len = conflict_items[idx].content_identifier_len;
        conflict_list[idx].conflicting_type = conflict_items[idx].conflicting_type;
        conflict_list[idx].item_type = conflict_items[idx].item_type;
    }

Exit:
    return;
}

static void FreeConflictInfo(URCM_TMS_CONFLICT_INFO *conflict_info)
{
    USHORT idx = 0;
    URCM_CONFLICTED_ITEM *conflict_items = NULL;

    if (NULL == conflict_info)
        goto Exit;

    conflict_items = conflict_info->conflict_items;

    if (NULL != conflict_items)
    {
        for (idx = 0; idx < conflict_info->no_of_items; idx++)
        {
            RNC_UTILS_CheckFreeSetNull((void **)&(conflict_items[idx].content_identifier));
        }
    RNC_UTILS_CheckFreeSetNull((void **)&(conflict_info->conflict_items));
    }

Exit:
    return;
}

static void SendConflictInfo(URCM_TMS_CONFLICT_INFO *conflict_info)
{
    RNC_MSG_STAT        rnc_status = RNC_MSG_STATUS_FAILURE;
    VWS_JSON_Context_t  json_resp = {0};
    RNC_ASN1_ENC_PLUGIN asn1_enc_plugin = {0};
    USHORT idx = 0;
    UBYTE* initiator = NULL;
    URCM_CONFLICTED_ITEM *conflict_items = conflict_info->conflict_items;

    for (idx = 0; idx < conflict_info->no_of_items; idx++)
    {
        if (conflict_items[idx].conflicting_type == URCM_CONFLICT_ITEM_TYPE_INITIATING)
        {
            initiator = conflict_items[idx].content_identifier;
            break;
        }
    }

    if (VWS_STATUS_OK != VWS_JSON_Context_Init(&json_resp))
        goto Exit;

    if (VWS_STATUS_OK != VWS_JSON_StartObject(&json_resp))
        goto Exit;

    if (VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(&json_resp, "initiator",
                                                (const char *)initiator))
        goto Exit;

    if (VWS_STATUS_OK != VWS_JSON_AddItem(&json_resp, "conflictItems"))
        goto Exit;

    if (VWS_STATUS_OK != VWS_JSON_StartArray(&json_resp))
        goto Exit;

    for (idx = 0; idx < conflict_info->no_of_items; idx++)
    {
        if (conflict_items[idx].conflicting_type == URCM_CONFLICT_ITEM_TYPE_INITIATING)
            continue;

        if (VWS_STATUS_OK != VWS_JSON_AddItem(&json_resp, NULL))
            goto Exit;

        if (VWS_STATUS_OK != VWS_JSON_AddString(&json_resp, 
                                                    (const char *)conflict_items[idx].content_identifier))
            goto Exit;
    }

    if (VWS_STATUS_OK != VWS_JSON_EndArray(&json_resp))
        goto Exit;

    if (VWS_STATUS_OK != VWS_JSON_EndObject(&json_resp))
        goto Exit;

#ifdef ENABLE_FP_LED_MULTIBLINK
    APISetMultiBlinkFPIndicator(INDICATOR_COMMAND,2);
#endif

    rnc_status = RNC_ASN1_PLUGIN_Encode(&asn1_enc_plugin, TMS_MSG_TARGET_ID_CONFLICT_IMMINENT_TUNER, 0,
                                        (uint8_t *)json_resp.buffer, json_resp.offset);

    if (rnc_status != RNC_MSG_STATUS_OK)
    {
        goto Exit;
    }

    this->listener(asn1_enc_plugin.buffer,asn1_enc_plugin.size, this->prvdata);
    RNC_ASN1_PLUGIN_Encode_Free(&asn1_enc_plugin);

Exit:
    VWS_JSON_Context_Term(&json_resp);
}
