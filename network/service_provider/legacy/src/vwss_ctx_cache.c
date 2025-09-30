/******************************************************************************
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Service Provider Context and Control Services
*  Task/Module Name    : SP CCS
*  File Name           : vwss_ctx_cache.c
*  Author              : Senthil Nathan D
*  Originated          : 07 mar 2106
*
*  Description         : This file provides the interfaces to cache the CCS context for async response

*
******************************************************************************/
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemutil_json.h"

/* General Includes */
#include "type.h"
#include "xtv1_037.h"
#include "device.h"
#include "apitype.h"
#include "apisvm.h"

/* CMCF Includes */
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemutil_thread.h"
#include "systemutil_dlist.h"
#include "systemitc_api.h"
#include "systemtime.h"
#include "systemlang.h"
#include "dbengine_api.h"
#include "systemutil_json.h"

/* VWSS includes */
#include "vwss_common.h"
#include "vws_json.h"
#include "vwss_api.h"
#include "vwss_req_types.h"
#include "vwss_api_types.h"
#include "vwss_diag.h"
#include "vwss_common.h"
#include "vwss_sp.h"
#include "vwss_sp_util.h"
#include "vwss_sp_common.h"
#include "vwss_sp_ccs.h"
#include "vwss_sp_ccs_async_resp.h"
#include "vwss_ctx_cache.h"


/*************************Global static variables*************************/


static SP_CCS_CACHE f_ccs_cache[CCS_MAX_CTX_CACHE];
static LONG f_request_id;


/******************************************************************************/

SYSTEM_STATUS VWSS_SP_InitCtxCache(void)
{
    SYSTEM_STATUS status=VWSS_API_STATUS_OK;
    uint32_t i=0;

    VWSS_LOG_FN_ENTRY();

    f_request_id = 0;

    for(i=0;i<CCS_MAX_CTX_CACHE;i++)
    {
        f_ccs_cache[i].in_use = false;
        f_ccs_cache[i].request_id = 0;
    }

    VWSS_LOG_INFO(("VWSS_SP_InitCtxCache  Exit  STATUS[0x%x]", status));
    return status;
}

SYSTEM_STATUS VWSS_SP_GetCtxCache(SP_CCS_CACHE ** ctx_cache, uint32_t * index)
{
    SYSTEM_STATUS status=VWSS_API_STATUS_OK;
    uint32_t i=0;
    LONG request_id=0;
    BOOLEAN is_cache_slot_avail = false;

    VWSS_LOG_FN_ENTRY();

    if(ctx_cache == NULL)
    {
        status=VWSS_API_STATUS_INVALID_PARAMETER;
        VWSS_LOG_ERROR(("VWSS_SP_GetCtxCache Invalid parameter Exit	STATUS[0x%x]", status));
        return status;
    }

    for(i=0;i<CCS_MAX_CTX_CACHE;i++)
    {
        if(f_ccs_cache[i].in_use == false)
        {
            f_ccs_cache[i].in_use = true;
            ++ f_request_id;
            f_ccs_cache[i].request_id = f_request_id;
            is_cache_slot_avail = true;
            *index = i;
            break;
        }
    }

    if(is_cache_slot_avail == true)
    {
        *ctx_cache = &f_ccs_cache[i];
    }
    else
    {
        status=VWSS_API_STATUS_ERROR;
    }

    VWSS_LOG_INFO(("VWSS_SP_GetCtxCache  Exit	STATUS[0x%x]", status));
    return status;
}

SYSTEM_STATUS VWSS_SP_GetCtxCacheByRequesId(SP_CCS_CACHE ** ctx_cache, LONG request_id)
{
    SYSTEM_STATUS status=VWSS_API_STATUS_OK;
    uint32_t i=0;
    BOOLEAN is_cache_slot_assigned = false;

    VWSS_LOG_FN_ENTRY();

    if(ctx_cache == NULL)
    {
        status=VWSS_API_STATUS_INVALID_PARAMETER;
        VWSS_LOG_ERROR(("VWSS_SP_GetCtxCache Invalid parameter Exit	STATUS[0x%x]", status));
        return status;
    }


    for(i=0;i<CCS_MAX_CTX_CACHE;i++)
    {
        if(f_ccs_cache[i].request_id == request_id)
        {
            *ctx_cache = &f_ccs_cache[i];
            is_cache_slot_assigned = true;
            break;
        }
    }

    if(is_cache_slot_assigned == false)
    {
        status=VWSS_API_STATUS_ERROR;
    }

    VWSS_LOG_INFO(("VWSS_SP_GetCtxCacheByRequesId  Exit	STATUS[0x%x]", status));
    return status;
}

SYSTEM_STATUS VWS_GetCtxCacheIndexByRequesId(uint32_t * cache_index, LONG request_id)
{
    SYSTEM_STATUS status=VWSS_API_STATUS_OK;
    uint32_t i=0;
    BOOLEAN is_index_assigned = false;

    VWSS_LOG_FN_ENTRY();

    if(cache_index == NULL)
    {
        return VWSS_API_STATUS_INVALID_PARAMETER;
    }


    for(i=0;i<CCS_MAX_CTX_CACHE;i++)
    {
        if(f_ccs_cache[i].request_id == request_id)
        {
            *cache_index = i;
            is_index_assigned = true;
            break;
        }
    }

    if(is_index_assigned == false)
    {
        return VWSS_API_STATUS_ERROR;
    }

    VWSS_LOG_INFO(("VWSS_SP_GetCtxCacheByRequesId  Exit	STATUS[0x%x]", status));
    return status;
}

SYSTEM_STATUS VWSS_SP_CopyUIDiaglogActionData(LONG request_id, UI_DIALOG_ACTION_PAYLOAD * ui_diaglog_payload)
{
    SYSTEM_STATUS status=VWSS_API_STATUS_OK;
    uint32_t cache_index = 0;

    VWSS_LOG_FN_ENTRY();

    if(VWS_GetCtxCacheIndexByRequesId(&cache_index, request_id) != VWSS_API_STATUS_OK)
    {
        VWSS_LOG_ERROR(("VWSS_SP_CopyUIDiaglogActionData Invalid parameter Exit	STATUS[0x%x]", status));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        f_ccs_cache[cache_index].data.ui_diag_payload.is_dialog_shown = ui_diaglog_payload->is_dialog_shown;

        if(ui_diaglog_payload->is_dialog_shown == true)
        {

            if(ui_diaglog_payload->msg_title == NULL)
            {
                VWSS_LOG_ERROR(("VWSS_SP_CopyUIDiaglogActionData Invalid parameter msg title Exit STATUS[0x%x]", status));
                status = VWSS_API_STATUS_INVALID_PARAMETER;
            }
            else
            {
                f_ccs_cache[cache_index].data.ui_diag_payload.msg_title = (char*) VWS_alloc(ui_diaglog_payload->msg_title_len+1);
                memset(f_ccs_cache[cache_index].data.ui_diag_payload.msg_title,0,ui_diaglog_payload->msg_title_len+1);
                memcpy (f_ccs_cache[cache_index].data.ui_diag_payload.msg_title, ui_diaglog_payload->msg_title, ui_diaglog_payload->msg_title_len);
                f_ccs_cache[cache_index].data.ui_diag_payload.msg_title_len = ui_diaglog_payload->msg_title_len;

                f_ccs_cache[cache_index].data.ui_diag_payload.dialog_type = ui_diaglog_payload->dialog_type;

                f_ccs_cache[cache_index].data.ui_diag_payload.no_of_actions = ui_diaglog_payload->no_of_actions;

                if( ui_diaglog_payload->no_of_actions > 0)
                {

                    if(ui_diaglog_payload->action == NULL || ui_diaglog_payload->action_string== NULL)
                    {
                        VWSS_LOG_ERROR(("VWSS_SP_CopyUIDiaglogActionData Invalid parameter actions Exit STATUS[0x%x]", status));
                        status = VWSS_API_STATUS_INVALID_PARAMETER;
                    }
                    else
                    {
                        f_ccs_cache[cache_index].data.ui_diag_payload.action = (int*) VWS_alloc(sizeof(int) * ui_diaglog_payload->no_of_actions);
                        memset(f_ccs_cache[cache_index].data.ui_diag_payload.action,0,sizeof(int) * ui_diaglog_payload->no_of_actions);
                        memcpy (f_ccs_cache[cache_index].data.ui_diag_payload.action, ui_diaglog_payload->action, sizeof(int) * ui_diaglog_payload->no_of_actions);

                        f_ccs_cache[cache_index].data.ui_diag_payload.action_string= (char*) VWS_alloc(ui_diaglog_payload->action_string_total_len + 1);
                        memset(f_ccs_cache[cache_index].data.ui_diag_payload.action_string,0,ui_diaglog_payload->action_string_total_len + 1);
                        memcpy (f_ccs_cache[cache_index].data.ui_diag_payload.action_string, ui_diaglog_payload->action_string, ui_diaglog_payload->action_string_total_len);
                        f_ccs_cache[cache_index].data.ui_diag_payload.action_string_len = ui_diaglog_payload->action_string_len;
                        f_ccs_cache[cache_index].data.ui_diag_payload.action_string_total_len = ui_diaglog_payload->action_string_total_len;
                    }
                }

            }

        }

    }
    VWSS_LOG_INFO(("VWSS_SP_CopyUIDiaglogActionData  Exit	STATUS[0x%x]", status));
    return status;
}


void VWSS_SP_ReleaseCtxCacheByIndex(uint32_t index)
{
    VWSS_LOG_FN_ENTRY();

    f_ccs_cache[index].in_use = false;
    f_ccs_cache[index].request_id = 0;


    if(f_ccs_cache[index].data.ui_diag_payload.msg_title != NULL )
    {
        VWS_free(f_ccs_cache[index].data.ui_diag_payload.msg_title);
        f_ccs_cache[index].data.ui_diag_payload.msg_title = NULL;
    }
    if(f_ccs_cache[index].data.ui_diag_payload.action != NULL )
    {
        VWS_free(f_ccs_cache[index].data.ui_diag_payload.action);
        f_ccs_cache[index].data.ui_diag_payload.action = NULL;
    }
    if(f_ccs_cache[index].data.ui_diag_payload.action_string != NULL )
    {
        VWS_free(f_ccs_cache[index].data.ui_diag_payload.action_string);
        f_ccs_cache[index].data.ui_diag_payload.action_string = NULL;
    }
    f_ccs_cache[index].data.ui_diag_payload.no_of_actions = 0;
    f_ccs_cache[index].data.ui_diag_payload.is_dialog_shown = false;

    VWSS_LOG_INFO(("VWSS_SP_ReleaseCtxCacheByIndex  Exit"));
}

void VWSS_SP_ReleaseCtxCacheByRequestId(LONG request_id)
{
    uint32_t i=0;
    VWSS_LOG_FN_ENTRY();

    for(i=0;i<CCS_MAX_CTX_CACHE;i++)
    {
        if(f_ccs_cache[i].request_id == request_id)
        {
            f_ccs_cache[i].in_use = false;
            f_ccs_cache[i].request_id = 0;

            if(f_ccs_cache[i].data.ui_diag_payload.msg_title != NULL )
            {
                VWS_free(f_ccs_cache[i].data.ui_diag_payload.msg_title);
                f_ccs_cache[i].data.ui_diag_payload.msg_title = NULL;
            }
            if(f_ccs_cache[i].data.ui_diag_payload.action != NULL )
            {
                VWS_free(f_ccs_cache[i].data.ui_diag_payload.action);
                f_ccs_cache[i].data.ui_diag_payload.action = NULL;
            }
            if(f_ccs_cache[i].data.ui_diag_payload.action_string != NULL )
            {
                VWS_free(f_ccs_cache[i].data.ui_diag_payload.action_string);
                f_ccs_cache[i].data.ui_diag_payload.action_string = NULL;
            }
            f_ccs_cache[i].data.ui_diag_payload.no_of_actions = 0;
            f_ccs_cache[i].data.ui_diag_payload.is_dialog_shown = false;
            break;
        }
    }

    VWSS_LOG_INFO(("VWSS_SP_ReleaseCtxCacheByRequestId  Exit"));
}

