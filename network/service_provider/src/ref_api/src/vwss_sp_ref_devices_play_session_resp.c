/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Service Provider Referemce API implementation
*  Task/Module Name    : SP REF DEVICES
*  File Name           : vwss_sp_ref_play_session_req_resp.c
*  Author              : Surendra Singh
*  Originated          : 27-June-2016
*
*  Description         : This file provides the interfaces to interact
*                        with the REF Play Session module
*
******************************************************************************/

#include "time.h"
#include "sqlite3.h"

/* General Includes */
#include "type.h"
#include "xtv1_037.h"
#include "device.h"
#include "apitype.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"
#include "apisvm.h"
#include "apisvm.h"
#include "apicagen.h"
#include "locator.h"
#include "apidev.h"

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

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "istorage.h"

#ifdef FEATURE_BLUETOOTH
#include "bluetooth.h"
#endif

/* VWSS includes */
#include "vws_json.h"
#include "vwss_api.h"
#include "vwss_req_types.h"
#include "vwss_api_types.h"
#include "vwss_diag.h"
#include "vwss_common.h"
#include "vwss_sp.h"
#include "vwss_sp_util.h"
#include "vwss_sp_common.h"
#include "vwss_sp_ref_devices.h"
#include "vwss_sp_ref_devices_play_session.h"
#include "vwsc_api_rest.h"

#include "vwss_transcoder.h"

#include "vws_platform.h"

/* HNSM includes */

#include "hnsm_api.h"
#include "hnsm_srv_play_session.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

static SYSTEM_STATUS GetPlaySessionIDAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx, HNSMS_PLAY_SESSION_RESPONSE *play_session_resp);
static SYSTEM_STATUS GetPlayURLAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx, HNSMS_PLAY_SESSION_RESPONSE *play_session_resp);
static SYSTEM_STATUS GetSubtitleURLAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx, HNSMS_PLAY_SESSION_RESPONSE *play_session_resp);
static SYSTEM_STATUS GetTearDownURLAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx, HNSMS_PLAY_SESSION_RESPONSE *play_session_resp);
static SYSTEM_STATUS GetKeepAliveURLAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx, HNSMS_PLAY_SESSION_RESPONSE *play_session_resp);
static SYSTEM_STATUS GetAudioLanguagesAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx, HNSMS_PLAY_SESSION_RESPONSE *play_session_resp);
static SYSTEM_STATUS GetSubtitleLanguagesAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx,HNSMS_PLAY_SESSION_RESPONSE *play_session_resp);
static SYSTEM_STATUS GetTrickModeAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS FormLinksAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx, HNSMS_PLAY_SESSION_RESPONSE *play_session_resp);

static SYSTEM_STATUS FramePlaySessionsJSONResponse(SP_REF_DEVICES_CONTEXT *ctx,
                                                                    HNSMS_PLAY_SESSION_RESPONSE *play_session_resp);

static void GetPlayID(HNSMS_PLAY_SESSION_RESPONSE *play_session_resp, UBYTE *play_id);
static void AddAudioLanguagesInPlayURL(UBYTE *subtitle_langs, UBYTE *play_url);
static void AddSubtitleLanguagesInPlayURL(UBYTE *subtitle_langs, UBYTE *play_url);
static SYSTEM_STATUS GetPlayURL(HNSMS_PLAY_SESSION_RESPONSE *play_session_resp, UBYTE *play_url);
static SYSTEM_STATUS GetSubtitleURL(HNSMS_PLAY_SESSION_RESPONSE *play_session_resp, UBYTE *subtitle_url);
static SYSTEM_STATUS CreatePlaySession(SP_REF_DEVICES_CONTEXT *ctx,
                                       UBYTE* dstip,
                                       HNSMS_PLAY_SESSION_RESPONSE* play_session_resp);
static SYSTEM_STATUS MapHNSMStatusToSystemStatus(HNSM_STATUS hnsm_status);

SYSTEM_STATUS VWSS_SP_Ref_Play_Session_ProcessSpecificPlaySessionKeepAlivePostRequest(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE dstip[MAX_IP_ADDR_LEN] = {0};

    VWSS_LOG_FN_ENTRY();

    if(ctx == NULL)
    {
        status = VWSS_API_STATUS_INVALID_PARAMETER;
        VWSS_LOG_ERROR(("Input Parameter is NULL"));
    }
    else if(VWS_STATUS_OK != VWSC_HTTPSERVER_GetClientIPFromConnection(
                    ctx->request_params->user_data,
                    (char *)dstip,
                    MAX_IP_ADDR_LEN))
    {
        VWSS_LOG_ERROR(("Not able to fetch the client IP address"));
    }
    else if (HNSMS_KeepAlivePlaySession(ctx->play_session_handle, dstip) == HNSM_STATUS_SUCCESS)
    {
         status = VWSS_API_STATUS_OK;
    }
    else
    {
        status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
    }

    VWSS_LOG_FN_EXIT(status);

    return status;
}

SYSTEM_STATUS VWSS_SP_Ref_Play_Session_ProcessPlaySessionsPostRequest(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    HNSMS_PLAY_SESSION_RESPONSE play_session_resp;
    UBYTE dstip[MAX_IP_ADDR_LEN] = {0};

    VWSS_LOG_FN_ENTRY();

    memset_s((void *)&play_session_resp, sizeof(HNSMS_PLAY_SESSION_RESPONSE), 0, sizeof(HNSMS_PLAY_SESSION_RESPONSE));

    if(ctx == NULL)
    {
        status = VWSS_API_STATUS_INVALID_PARAMETER;
        VWSS_LOG_ERROR(("Input Parameter is NULL"));
    }
    else if(VWS_STATUS_OK != VWSC_HTTPSERVER_GetClientIPFromConnection(
                    ctx->request_params->user_data,
                    (char *)dstip,
                    MAX_IP_ADDR_LEN))
    {
        VWSS_LOG_ERROR(("Not able to fetch the client IP address"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = CreatePlaySession(ctx, dstip, &play_session_resp)))
    {
        VWSS_LOG_ERROR(("CreatePlaySession Failed..."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject failed.."));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = FramePlaySessionsJSONResponse(ctx, &play_session_resp)))
    {
        VWSS_LOG_ERROR(("FramePlaySessionsJSONResponse Failed..."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject failed.."));
    }
    else
    {
        VWS_JSON_Set_Http_Status(&ctx->json_resp, VWSS_SP_HTTP_CODE_201);
    }
    VWSS_LOG_FN_EXIT(status);

    return status;
}

SYSTEM_STATUS VWSS_SP_Ref_Play_Session_ProcessSpecificPlaySessionGetRequest(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    HNSMS_PLAY_SESSION_RESPONSE play_session_resp;
    UBYTE dstip[MAX_IP_ADDR_LEN] = {0};

    VWSS_LOG_FN_ENTRY();

    if(ctx == NULL)
    {
        status = VWSS_API_STATUS_INVALID_PARAMETER;
        VWSS_LOG_ERROR(("Input Parameter is NULL"));
    }
    else if(VWS_STATUS_OK != VWSC_HTTPSERVER_GetClientIPFromConnection(
                    ctx->request_params->user_data,
                    (char *)dstip,
                    MAX_IP_ADDR_LEN))
    {
        VWSS_LOG_ERROR(("Not able to fetch the client IP address"));
    }
    else if (HNSM_STATUS_SUCCESS != (HNSMS_GetPlaySessionBySessionHandle(ctx->play_session_handle, dstip, &play_session_resp)))
    {
         VWSS_LOG_ERROR(("HNSMS_GetPlaySessionBySessionHandle Failed..."));
         status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
    }
    else if(!SYSTEM_STATUS_IS_OK(status = FramePlaySessionsJSONResponse(ctx, &play_session_resp)))
    {
        VWSS_LOG_ERROR(("FramePlaySessionsJSONResponse Failed..."));
    }

    VWSS_LOG_FN_EXIT(status);

    return status;
}

SYSTEM_STATUS VWSS_SP_Ref_Play_Session_ProcessSpecificPlaySessionDeleteRequest(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE dstip[MAX_IP_ADDR_LEN] = {0};

    VWSS_LOG_FN_ENTRY();

    if(ctx == NULL)
    {
        status = VWSS_API_STATUS_INVALID_PARAMETER;
        VWSS_LOG_ERROR(("Input Parameter is NULL"));
    }
    else if(VWS_STATUS_OK != VWSC_HTTPSERVER_GetClientIPFromConnection(
                    ctx->request_params->user_data,
                    (char *)dstip,
                    MAX_IP_ADDR_LEN))
    {
        VWSS_LOG_ERROR(("Not able to fetch the client IP address"));
    }
    else if (HNSMS_DeletePlaySession(ctx, dstip)== HNSM_STATUS_SUCCESS)
    {
         status = VWSS_API_STATUS_OK;
    }
    else
    {
        status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
    }

    VWSS_LOG_FN_EXIT(status);

    return status;
}

static SYSTEM_STATUS FramePlaySessionsJSONResponse(SP_REF_DEVICES_CONTEXT *ctx,
                                                                HNSMS_PLAY_SESSION_RESPONSE *play_session_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;

    VWSS_LOG_FN_ENTRY();

    if(!SYSTEM_STATUS_IS_OK(status = GetPlaySessionIDAndFrameJson(ctx, play_session_resp)))
    {
        VWSS_LOG_ERROR(("VWS_Format_Int32_Property_To_JSON for id failed.."));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Int32_Property_To_JSON(&ctx->json_resp,
                                 JSON_REF_PLAY_SESSION_KEEP_ALIVE_RATE,play_session_resp->keep_alive_rate)))
    {
        VWSS_LOG_ERROR(("VWS_Format_Int32_Property_To_JSON for Keep Alive Rate failed.."));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Int32_Property_To_JSON(&ctx->json_resp,
                                 JSON_REF_PLAY_SESSION_START_PLAY_POSITION,
                                 play_session_resp->start_play_position)))
    {
        VWSS_LOG_ERROR(("VWS_Format_Int32_Property_To_JSON for Keep Alive Rate failed.."));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = GetAudioLanguagesAndFrameJson(ctx, play_session_resp)))
    {
        VWSS_LOG_ERROR(("GetAudioLanguagesAndFrameJson failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = GetSubtitleLanguagesAndFrameJson(ctx, play_session_resp)))
    {
         VWSS_LOG_ERROR(("GetSubtitleLanguagesAndFrameJson failed.."));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = GetTrickModeAndFrameJson(ctx)))
    {
        VWSS_LOG_ERROR(("GetTrickModeAndFrameJson failed.."));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = FormLinksAndFrameJson(ctx, play_session_resp)))
    {
        VWSS_LOG_ERROR(("FormLinksAndFrameJson failed.."));
    }

    VWSS_LOG_FN_EXIT(status);

    return status;
}

static SYSTEM_STATUS FormLinksAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx, HNSMS_PLAY_SESSION_RESPONSE *play_session_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp, JSON_FIELD_LINKS)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for links failed.."));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for links failed.."));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = GetPlayURLAndFrameJson(ctx, play_session_resp)))
    {
        VWSS_LOG_ERROR(("GetPlayURLAndFrameJson for links failed.."));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = GetSubtitleURLAndFrameJson(ctx, play_session_resp)))
    {
        VWSS_LOG_ERROR(("GetPlayURLAndFrameJson for links failed.."));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = GetTearDownURLAndFrameJson(ctx, play_session_resp)))
    {
        VWSS_LOG_ERROR(("GetPlayURLAndFrameJson for links failed.."));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = GetKeepAliveURLAndFrameJson(ctx, play_session_resp)))
    {
        VWSS_LOG_ERROR(("GetKeepAliveURLAndFrameJson for links failed.."));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject for links failed.."));
    }
    else
    {
    /* Do Nothing */
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetAudioLanguagesAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx,HNSMS_PLAY_SESSION_RESPONSE *play_session_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    char aud[MAX_LANG_LEN+1] = {0};
    int count = 0,str_operation_ret_status = EOK;
    char *ptr = NULL;

    VWSS_LOG_FN_ENTRY();

    if(ERR_IS_OK(strcmp_s((const char*)ctx->request_params->method, sizeof(ctx->request_params->method), HTTP_REQ_GET, &str_operation_ret_status))
        && (!str_operation_ret_status) && (play_session_resp->get_audio_response.no_of_aud_lang > 0) &&
        (play_session_resp->get_audio_response.no_of_aud_lang <= MAX_AUDIO_LANGUAGES))
    {
        VWSS_LOG_INFO(("GetAudioLanguagesAndFrameJson got audio from hnsm as %s",play_session_resp->get_audio_response.audio_langs));
        ptr = (char *)&play_session_resp->get_audio_response.audio_langs;
        if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp, JSON_REF_PLAY_SESSION_AUDIO_LANGUAGES)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem for JSON_REF_PLAY_SESSION_AUDIO_LANGUAGES failed.."));
        }
        else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartArray for audio languages failed.."));
        }
        else
        {
            for(count = 0;count < play_session_resp->get_audio_response.no_of_aud_lang;count++)
            {
                if(count > 0)
                {
                    ctx->json_resp.firstItem = false;
                    if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddDelimiter(&ctx->json_resp)))
                    {
                        VWSS_LOG_ERROR(("VWS_JSON_AddDelimiter failed.."));
                        break;
                    }
                }
                if(ERR_IS_NOTOK(strncpy_s(aud,sizeof(aud),(const char*)ptr,MAX_LANG_LEN)))
                {
                    VWSS_LOG_ERROR(("strncpy_s failed.."));
                    break;
                }
                if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddString(&ctx->json_resp, (const char*)aud)))
                {
                    VWSS_LOG_ERROR(("VWS_JSON_AddString for JSON_REF_PLAY_SESSION_AUDIO_LANGUAGES failed.."));
                    break;
                }
                ptr+=MAX_LANG_LEN;
                memset_s((void *)&aud,sizeof(aud),0,sizeof(aud));
            }
            if((!SYSTEM_STATUS_IS_OK(status)) || (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndArray(&ctx->json_resp))))
            {
                VWSS_LOG_ERROR(("VWS_JSON_EndArray for aud lang failed.."));
            }
        }
    }
    VWSS_LOG_FN_EXIT(status);

    return status;
}

static SYSTEM_STATUS GetSubtitleLanguagesAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx, HNSMS_PLAY_SESSION_RESPONSE *play_session_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    char subt[MAX_LANG_LEN+1] = {0};
    int count = 0,str_operation_ret_status = EOK;
    char *ptr = NULL;

    VWSS_LOG_FN_ENTRY();

    if(ERR_IS_OK(strcmp_s((const char*)ctx->request_params->method, sizeof(ctx->request_params->method), HTTP_REQ_GET, &str_operation_ret_status))
        && (!str_operation_ret_status) && (play_session_resp->get_subt_response.no_of_subt_lang > 0) &&
        (play_session_resp->get_subt_response.no_of_subt_lang <= MAX_SUBTITLE_LANGUAGES))
    {
        VWSS_LOG_INFO(("GetSubtitleLanguagesAndFrameJson got subtitles from PMT as %s",play_session_resp->get_subt_response.subt_langs));
        ptr = (char*)&play_session_resp->get_subt_response.subt_langs;
        if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp, JSON_REF_PLAY_SESSION_SUBTITLE_LANGUAGES)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem for JSON_REF_PLAY_SESSION_SUBTITLE_LANGUAGES failed.."));
        }
        else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartArray for subtitle languages failed.."));
        }
        else
        {
            for(count = 0;count < play_session_resp->get_subt_response.no_of_subt_lang;count++)
            {
                if(count > 0)
                {
                    ctx->json_resp.firstItem = false;
                    if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddDelimiter(&ctx->json_resp)))
                    {
                        VWSS_LOG_ERROR(("VWS_JSON_AddDelimiter failed.."));
                        break;
                    }
                }
                if(ERR_IS_NOTOK(strncpy_s(subt, sizeof(subt), (const char*)ptr,MAX_LANG_LEN)))
                {
                    VWSS_LOG_ERROR(("strncpy_s failed.."));
                    break;
                }
                if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddString(&ctx->json_resp, (const char*)subt)))
                {
                    VWSS_LOG_ERROR(("VWS_JSON_AddString for JSON_REF_PLAY_SESSION_SUBTITLE_LANGUAGES failed.."));
                    break;
                }
                ptr+=MAX_LANG_LEN;
                memset_s((void *)&subt,sizeof(subt),0,sizeof(subt));
            }
            if((!SYSTEM_STATUS_IS_OK(status)) || (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndArray(&ctx->json_resp))))
            {
                VWSS_LOG_ERROR(("VWS_JSON_EndArray for subt lang failed.."));
            }
        }
    }
    VWSS_LOG_FN_EXIT(status);

    return status;
}

static SYSTEM_STATUS GetTrickModeAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp, JSON_REF_TRICK_MODES)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for JSON_REF_LINK_TRICK_MODES failed.."));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for links failed.."));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Bool_Property_To_JSON(&ctx->json_resp,
                                            JSON_REF_TRICK_MODES_IS_RESTRICTIONED, true)))
    {
        VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON for links failed.."));
    }
    if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp, JSON_REF_TRICK_MODES_DISABLED)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for JSON_REF_TRICK_MODES_DISABLED failed.."));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartArray for Settings failed.."));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddString(&ctx->json_resp, JSON_REF_TRICK_MODE_REWIND)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddString for JSON_REF_TRICK_MODE_REWIND failed.."));
    }
    else
    {
        ctx->json_resp.firstItem = false;

        if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddDelimiter(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddDelimiter failed.."));
        }
        else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddString(&ctx->json_resp, JSON_REF_TRICK_MODE_FAST_FORWARD)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddString for JSON_REF_TRICK_MODE_FAST_FORWARD failed.."));
        }
        else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndArray(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndArray for devices failed.."));
        }
        else if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject for links failed.."));
        }
        else
        {
            /* Do Nothing */
        }
    }

    VWSS_LOG_FN_EXIT(status);

    return status;
}

static SYSTEM_STATUS GetPlaySessionIDAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx, HNSMS_PLAY_SESSION_RESPONSE *play_session_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE id[PLAY_SESSION_MAX_PLAY_SESSION_ID_LENGTH] = {0};

    VWSS_LOG_FN_ENTRY();

    sprintf((char*)id, (const char*)"%d", (int)play_session_resp->hnsm_ssn_handle);

    if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp,
                                     JSON_REF_PLAY_SESSION_ID,(const char*)id)))
    {
        VWSS_LOG_ERROR(("VWS_Format_Int32_Property_To_JSON for id failed.."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetTearDownURLAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx, HNSMS_PLAY_SESSION_RESPONSE *play_session_resp)
{
    UBYTE tear_down_url[VWS_MAX_URI_LEN] = {0};
    int str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    if(ERR_IS_OK(strcmp_s((const char *)ctx->request_params->method, sizeof(ctx->request_params->method), HTTP_REQ_POST, &str_operation_ret_status))
            && (!str_operation_ret_status))
    {
        sprintf((char*)tear_down_url, (const char*)"%s/%d",(const char*)ctx->request_params->path, (int)play_session_resp->hnsm_ssn_handle);
    }
    else if(ERR_IS_OK(strcmp_s((const char *)ctx->request_params->method, sizeof(ctx->request_params->method), HTTP_REQ_GET, &str_operation_ret_status))
            && (!str_operation_ret_status))
    {
        sprintf((char*)tear_down_url, (const char*)"%s",(const char*)ctx->request_params->path);
    }

    VWS_Format_Link_To_JSON (&ctx->json_resp, (const char *)JSON_REF_LINK_TEAR_DOWN_URL, (const char*) tear_down_url, HTTP_REQ_DELETE, false);

    VWSS_LOG_FN_EXIT(VWSS_API_STATUS_OK);
    return VWSS_API_STATUS_OK;
}


static SYSTEM_STATUS GetKeepAliveURLAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx, HNSMS_PLAY_SESSION_RESPONSE *play_session_resp)
{
    UBYTE keepalive_url[VWS_MAX_URI_LEN] = {0};
    int safec_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();

    if(ERR_IS_OK(strcmp_s((const char*)ctx->request_params->method, sizeof(HTTP_REQ_POST), (const char*)HTTP_REQ_POST, &safec_ret_status))
        &&  (!safec_ret_status))
    {
        sprintf((char*)keepalive_url, (const char*)"%s/%d/%s",(const char*)ctx->request_params->path, (int)play_session_resp->hnsm_ssn_handle, REF_DEVICES_PLAYSESSION_KEEPALIVE);
    }
    else if(ERR_IS_OK(strcmp_s((const char*)ctx->request_params->method, sizeof(HTTP_REQ_GET), (const char*)HTTP_REQ_GET, &safec_ret_status))
        &&  (!safec_ret_status))
    {
        sprintf((char*)keepalive_url, (const char*)"%s/%s",(const char*)ctx->request_params->path, REF_DEVICES_PLAYSESSION_KEEPALIVE);
    }

    VWS_Format_Link_To_JSON (&ctx->json_resp, (const char *)JSON_REF_LINK_KEEPALIVE_URL, (const char*) keepalive_url, HTTP_REQ_POST, false);

    VWSS_LOG_FN_EXIT(VWSS_API_STATUS_OK);

    return VWSS_API_STATUS_OK;
}


static SYSTEM_STATUS GetPlayURLAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx, HNSMS_PLAY_SESSION_RESPONSE *play_session_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE play_url[PLAY_SESSION_PLAY_URL_LENGTH] = {0};

    VWSS_LOG_FN_ENTRY();

    if (VWSS_API_STATUS_OK != (status=GetPlayURL(play_session_resp, play_url)))
    {
        VWSS_LOG_ERROR(("GetPlayURLAndFrameJson  failed.."));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Link_To_JSON(&ctx->json_resp, JSON_FIELD_LINK_PLAY_URL,
                                    (const char *)play_url, HTTP_REQ_GET, false)))
    {
        VWSS_LOG_ERROR(("VWS_Format_Link_To_JSON for links failed.."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetSubtitleURLAndFrameJson(SP_REF_DEVICES_CONTEXT *ctx, HNSMS_PLAY_SESSION_RESPONSE *play_session_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE subtitle_url[PLAY_SESSION_SUBTITLE_URL_LENGTH] = {0};

    VWSS_LOG_FN_ENTRY();

    if (VWSS_API_STATUS_OK != (status=GetSubtitleURL(play_session_resp, subtitle_url)))
    {
        VWSS_LOG_ERROR(("GetPlayURLAndFrameJson  failed.."));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Link_To_JSON(&ctx->json_resp, JSON_REF_LINK_SUBTITLE_URL,
                                    (const char *)subtitle_url, HTTP_REQ_GET, false)))
    {
        VWSS_LOG_ERROR(("VWS_Format_Link_To_JSON for links failed.."));
    }

    VWSS_LOG_FN_EXIT(status);

    return status;
}

static SYSTEM_STATUS GetSubtitleURL(HNSMS_PLAY_SESSION_RESPONSE *play_session_resp, UBYTE *subtitle_url)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    IP_VERSION version = 0;
    char ip_address[MAX_IP_ADDR_LEN]={'\0'};
    UBYTE temp[MAX_IP_ADDR_LEN]  = {0};
    VWSS_TRANSCODER_CONFIG *transcoder_config = NULL;
    UBYTE play_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN]  = {0};

    VWSS_LOG_FN_ENTRY();

    transcoder_config = VWSS_TRANSCODE_GetTranscoderConfig();
    if (transcoder_config != NULL)
    {
        if(ENGAPIStorageGetIPParameter(IP_PARAMETER_ADDRESS, temp, &version)== OK)
        {
            if (version == IP_VERSION_IPV4)
            {
                sprintf((char *)ip_address, "%d.%d.%d.%d", temp[0],temp[1],temp[2],temp[3]);

                GetPlayID(play_session_resp,play_id);
                if (play_session_resp->param.req_type == PLAY_SESSION_REQUEST_TYPE_TRANSFER)
                {
                    sprintf((char *)subtitle_url,
                            PLAY_SESSION_URL_SCHEME"%s:%u/%s/%s?playSessionID=%d",
                            ip_address,
                            (unsigned int)transcoder_config->subtitle_config.transfer_port_no,
                            transcoder_config->subtitle_config.transfer_uri_prefix,
                            (char*)play_id,
                            (int)play_session_resp->hnsm_ssn_handle);
                }
                else
                {
                    sprintf((char *)subtitle_url,
                            PLAY_SESSION_URL_SCHEME"%s:%u/%s/%s?playSessionID=%d",
                            ip_address,
                            (unsigned int)transcoder_config->subtitle_config.transcode_port_no,
                            transcoder_config->subtitle_config.transcode_uri_prefix,
                            (char*)play_id,
                            (int)play_session_resp->hnsm_ssn_handle);
                }
                status = VWSS_API_STATUS_OK;
                VWSS_LOG_INFO(("Subtitle URL is %s",subtitle_url));
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetPlayURL(HNSMS_PLAY_SESSION_RESPONSE *play_session_resp, UBYTE *play_url)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    VWSS_TRANSCODER_CONFIG *transcoder_config = NULL;
    IP_VERSION version = 0;
    char ip_address[MAX_IP_ADDR_LEN]={'\0'};
    UBYTE temp[MAX_IP_ADDR_LEN]  = {0};
    UBYTE play_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN]  = {0};

    VWSS_LOG_FN_ENTRY();

#ifdef ENABLE_SYNC_AND_GO
    transcoder_config = VWSS_TRANSCODE_GetTranscoderConfig();

    if(transcoder_config != NULL)
    {
        if(ENGAPIStorageGetIPParameter(IP_PARAMETER_ADDRESS, temp, &version)== OK)
        {
            if (version == IP_VERSION_IPV4)
            {
                sprintf((char *)ip_address, "%d.%d.%d.%d", temp[0],temp[1],temp[2],temp[3]);

                GetPlayID(play_session_resp,play_id);
                if(play_session_resp->param.req_type == PLAY_SESSION_REQUEST_TYPE_TRANSFER)
                {
                    sprintf((char *)play_url,
                             PLAY_SESSION_URL_SCHEME"%s:%u/%s/%s:%s.ts?playSessionID=%d",
                             ip_address,
                             (unsigned int)transcoder_config->content_transfer.port_no,
                             transcoder_config->content_transfer.uri_prefix,
                             (char*)play_id,
                             play_session_resp->param.transcode_profile,(int)play_session_resp->hnsm_ssn_handle);
                }
                else
                {
                    sprintf((char *)play_url,
                             PLAY_SESSION_URL_SCHEME"%s:%u/%s/%s:%s.ts?playSessionID=%d",
                             ip_address,
                             (unsigned int)transcoder_config->content_live_streaming.port_no,
                             transcoder_config->content_live_streaming.uri_prefix,
                             (char*)play_id,
                             play_session_resp->param.transcode_profile,(int)play_session_resp->hnsm_ssn_handle);
                }
                AddAudioLanguagesInPlayURL(play_session_resp->param.audio_langs, play_url);
                AddSubtitleLanguagesInPlayURL(play_session_resp->param.subtitle_langs, play_url);

                status = VWSS_API_STATUS_OK;
            }
            else
            {
                VWSS_LOG_ERROR(("ENGAPIStorageGetIPParameter IPV6 failed.."));
            }
        }
        else
        {
            VWSS_LOG_ERROR(("ENGAPIStorageGetIPParameter failed.."));
        }
    }
    else
    {
       VWSS_LOG_ERROR(("VWSS_TRANSCODE_GetTranscoderConfig failed.."));
    }
#endif /* ENABLE_SYNC_AND_GO */

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static void AddAudioLanguagesInPlayURL(UBYTE *audio_langs, UBYTE *play_url)
{
    uint32_t play_url_len = 0;

    if (strnlen_s((const char *)audio_langs, PLAY_SESSIONS_POST_PARAMS_MAX_AUDIO_LANGUAGES_LENGTH) > 0)
    {
        play_url_len = strnlen_s((const char *)play_url, PLAY_SESSION_PLAY_URL_LENGTH);
        sprintf((char *)&play_url[play_url_len],"&%s=%s",
                        REF_DEVICES_PLAY_SESSION_QUERY_PARAM_AUDIO_LANGUAGES,
                        audio_langs);
    }
}

static void AddSubtitleLanguagesInPlayURL(UBYTE *subtitle_langs, UBYTE *play_url)
{
    uint32_t play_url_len = 0;

    if (strnlen_s((const char *)subtitle_langs, PLAY_SESSIONS_POST_PARAMS_MAX_SUBTITLE_LANGUAGES_LENGTH) > 0)
    {
        play_url_len = strnlen_s((const char *)play_url, PLAY_SESSION_PLAY_URL_LENGTH);

        sprintf((char *)&play_url[play_url_len],"&%s=%s",
                        REF_DEVICES_PLAY_SESSION_QUERY_PARAM_SUBTITLE_LANGUAGES,
                        subtitle_langs);
    }
}

static void GetPlayID(HNSMS_PLAY_SESSION_RESPONSE* play_session_resp, UBYTE *play_id)
{
    LONG program_id = 0;

    VWSS_LOG_FN_ENTRY();

    if(play_session_resp->param.req_type == PLAY_SESSION_REQUEST_TYPE_LIVE_STREAMING)
    {
        sprintf((char*)play_id,(const char*)"CHAN:%s", &play_session_resp->param.channel_id[PLAY_SESSION_LIVE_STREAMING_PLAY_ID_START_INDEX]);
    }
    else if((play_session_resp->param.req_type == PLAY_SESSION_REQUEST_TYPE_RECORDED_CONTENT_STREAMING) ||(play_session_resp->param.req_type == PLAY_SESSION_REQUEST_TYPE_TRANSFER))
    {
        sscanf((const char *)(&play_session_resp->param.instance_id[PLAY_SESSION_RECORDED_CONTENT_STREAMING_PLAY_ID_START_INDEX]),"%lu",&program_id);
        sprintf((char*)play_id,(const char*)"pvr:%lx",program_id);
    }
    VWSS_LOG_INFO(("GetPlayID:: play_id[%s]",play_id));
}

static SYSTEM_STATUS CreatePlaySession(SP_REF_DEVICES_CONTEXT *ctx,
                                       UBYTE* dstip,
                                       HNSMS_PLAY_SESSION_RESPONSE* play_session_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    HNSM_STATUS hnsm_status = HNSM_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    hnsm_status = HNSMS_CreatePlaySession(ctx, dstip, play_session_resp);
    status = MapHNSMStatusToSystemStatus(hnsm_status);

    VWSS_LOG_INFO(("CreatePlaySession:: hnsm_status[%d] system status [%d]", hnsm_status, status));
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS MapHNSMStatusToSystemStatus(HNSM_STATUS hnsm_status)
{
    SYSTEM_STATUS status;

    VWSS_LOG_FN_ENTRY();

   switch (hnsm_status)
   {
        case HNSM_STATUS_SUCCESS:
            status = VWSS_API_STATUS_OK;
            break;
        case HNSM_STATUS_PARAMETER_ERROR:
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        case HNSM_STATUS_FEATURE_NOT_AUTHORIZED:
            status = VWSS_API_STATUS_FORBIDDEN_NOT_SUPPORTED;
            break;
        case HNSM_STATUS_MAX_STREAMING_SESSIONS_USED:
            status = VWSS_API_STATUS_MAX_STREAMING_SESSIONS_USED;
            break;
        case HNSM_STATUS_MAX_TRANSFER_SESSIONS_USED:
            status = VWSS_API_STATUS_MAX_TRANSFER_SESSIONS_USED;
            break;
        default:
            status = VWSS_API_STATUS_ERROR;
            break;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

