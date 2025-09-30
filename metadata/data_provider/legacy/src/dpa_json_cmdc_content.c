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
*  Project Name        : Data Provider
*  Task/Module Name    : DP Content Query
*  File Name           : dpa_json_cmdc_content.c
*  Author              : Lokesh B
*  Originated          : 20-May-2015
*
*  Description         : This file provides the functionality to perform content
*                        requests.
*
******************************************************************************/
/* ANSI Includes */
#include <stdio.h>
#include <time.h>

/* System Includes */
#include "type.h"
#include "apitype.h"
#include "apirtc.h"

/* CMCF Includes */
#include "system_common.h"
#include "memman_api.h"
#include "systemconfig.h"
#include "systemutil_json.h"

/* VWS Includes */
#include "vws_json.h"

/* Threadpool Includes */
#include "threadpool_api.h"

/* SDBM Includes */
#include "device.h"
#include "xtvtypes.h"
#include "locator.h"
#include "apisienq.h"
#include "apisvm.h"
#include "sdbm.h"
#include "sdbm_util.h"
#include "sdbm_batdb.h"

/* DP Includes */
#include "dp_api.h"
#include "dp_log.h"
#include "dp_cfg.h"
#include "dpa_json.h"
#include "dpa_json_util.h"
#include "dpa_json_cmdc.h"
#include "dpa_json_common.h"

/* MH.SI Includes */
#include "apimhsi_event.h"

/* content detail query is supported only when contentId list is given in the "path"
   Ex: /cmdc/content/contentId1~contentInstanceId1,contentId2~contentInstanceId2?region=0...
       in this example anything before '?' pertains to "path" and after '?' pertains to "query" */
#define IS_CONTENT_DETAIL_REQUEST(param) (param->path_length > sizeof(DP_GET_CONTENT_REQUEST_CMD_PREFIX))?true:false

static SYSTEM_STATUS InitContentJSONResponse(VWS_JSON_Context_t        *json_resp,
                                             DPA_JSON_REQUEST_PARAMS   *request_params)
{
    SYSTEM_STATUS           status  = DP_API_STATUS_OK;
    char                    error_param[MAX_ERROR_LENGTH] = {0};

    DP_DECLARE_FUNCTION("InitContentJSONResponse");
    DP_LOG_FN_ENTRY();

    do {
        /* create context for JSON response creation */
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Init(json_resp))) {
            DP_LOG_ERROR(("VWS_JSON_Context_Init failed"));
            break;
        }

        /* Initialise the response */
        json_resp->respCb   = request_params->response_callback;
        json_resp->userData = request_params->user_data;

        /* Start the JSON object formation */
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
        {
            DP_LOG_ERROR(("DPA_JSON_GetContentList VWS_JSON_StartObject : %x ", status));
            SET_ERROR_MESSAGE(status, DP_API_STATUS_INTERNAL_SERVER_ERROR, error_param, INTERNAL_ERROR_SOURCE);

            (void) DPA_JSON_CMDC_ComposeJsonError(json_resp, status, (UBYTE *)error_param);

            /* Terminate the JSON response context */
            (void) VWS_JSON_Context_Term(json_resp);
            break;
        }

    } while (0);

    DP_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS EndContentJSONResponse(VWS_JSON_Context_t         *json_resp,
                                            uint32_t                   total_count,
                                            char                       *error_param,
                                            SYSTEM_STATUS              error_status)
{
    SYSTEM_STATUS           status  = DP_API_STATUS_OK;

    DP_DECLARE_FUNCTION("EndContentJSONResponse");
    DP_LOG_FN_ENTRY();

    /* Set the header to include total count */
    if(SYSTEM_STATUS_IS_OK(error_status)) {
        if(total_count) {
            (void) VWS_Format_Common_Header_To_JSON(json_resp, total_count);
            (void) VWS_Format_CMDC_Error_To_JSON(json_resp, NULL, NULL);

            /* End the JSON object */
            (void) VWS_JSON_EndObject(json_resp);

            /* Terminate the JSON response context */
            (void) VWS_JSON_Context_Term(json_resp);

        } else {
            DP_LOG_ERROR(("No Data Available"));
            SET_ERROR_MESSAGE(error_status, DP_API_STATUS_NO_DATA, error_param, INTERNAL_ERROR_SOURCE);
            status = DP_API_STATUS_NO_DATA;
        }
    }

    /* If any ERROR, flush the buffer and set appropriate ERROR MSG */
    if (!SYSTEM_STATUS_IS_OK(error_status)) {
        DP_LOG_ERROR(("Internal Error = 0x%x", error_status));

        if (error_param[0] == '\0')
        {
            /* Fill in the proper error description if error_param is filled */
            if (DP_API_STATUS_NO_DATA == error_status)
            {
                SET_ERROR_MESSAGE(error_status, DP_API_STATUS_NO_DATA, error_param, JSON_ERROR_DESC_DATA_UNAVAILABLE);
            }
            else if (DP_API_STATUS_INVALID_MANDATORY_PARAMETER == error_status)
            {
                SET_ERROR_MESSAGE(error_status, DP_API_STATUS_INVALID_MANDATORY_PARAMETER, error_param, JSON_ERROR_DESC_MANDATORY_FIELD_MISSING);
            }
            else if (DP_API_STATUS_INVALID_PARAMETER == error_status)
            {
                SET_ERROR_MESSAGE(error_status, DP_API_STATUS_INVALID_PARAMETER, error_param, JSON_ERROR_DESC_BAD_REQUEST);
            }
            else
            {
                SET_ERROR_MESSAGE(error_status, DP_API_STATUS_INTERNAL_SERVER_ERROR, error_param, JSON_ERROR_DESC_GENERAL_ERROR);
            }
        }
        (void) DPA_JSON_CMDC_ComposeJsonError(json_resp, error_status, (UBYTE *)error_param);

        /* Terminate the JSON response context */
        (void) VWS_JSON_Context_Term(json_resp);

        status = error_status;
    }

    DP_LOG_FN_EXIT(status);
    return status;
}

static void CMDC_CNT_AddUTF8TextDataToJSON(VWS_JSON_Context_t       *json_resp,
                                           char                     *src_text,
                                           uint16_t                 src_text_length)
{
    uint8_t                 dst_text[MAX_UTF8_STR_LENGTH] = {0U};
    uint16_t                dst_text_length = 0U;
    SYSTEM_STATUS           status = DP_API_STATUS_OK;

    DP_DECLARE_FUNCTION("CMDC_CNT_AddUTF8TextDataToJSON");
    DP_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = DPA_JSON_UTIL_ConvertEncTypeDVBToUTF8(
                                                dst_text, (UBYTE *)src_text,
                                                src_text_length, &dst_text_length)))
    {
        DP_LOG_ERROR(("Error parsing UCS string"));
    }
    else
    {
        DP_LOG_INFO1(("UTF8 of [%d] bytes generated", dst_text_length));

        /* Add string to JSON */
        (void) VWS_JSON_AddString(json_resp, (char *) dst_text);
    }

    DP_LOG_FN_EXIT(status);
}

static void CMDC_CNT_JSONPackNDSAttributes(VWS_JSON_Context_t *json_resp, uint8_t event_content)
{
    /* to identify iPPV event */
    if ((event_content & MHSI_API_EVENT_FLAGS_FECM_AVAILABLE) &&
        (event_content & MHSI_API_EVENT_FLAGS_IS_PPV))
    {
        (void) VWS_JSON_AddItem(json_resp, "isIppv"); (void) VWS_JSON_AddBool(json_resp, true);
    }
    else
    {
        (void) VWS_JSON_AddItem(json_resp, "isIppv"); (void) VWS_JSON_AddBool(json_resp, false);
    }
    /* to identify oPPV event */
    if (!(event_content & MHSI_API_EVENT_FLAGS_FECM_AVAILABLE) &&
        (event_content & MHSI_API_EVENT_FLAGS_IS_PPV))
    {
        (void) VWS_JSON_AddItem(json_resp, "isOppv"); (void) VWS_JSON_AddBool(json_resp, true);
    }
    else
    {
        (void) VWS_JSON_AddItem(json_resp, "isOppv"); (void) VWS_JSON_AddBool(json_resp, false);
    }

    /* is not available as of now for events */
    /*(void) VWS_JSON_AddItem(json_resp, "isSubscription"); (void) VWS_JSON_AddBool(json_resp, true);
    (void) VWS_JSON_AddItem(json_resp, "isDrmFree"); (void) VWS_JSON_AddBool(json_resp, false);*/
}

static SYSTEM_STATUS CMDC_CNT_PopulateBasicInfoByContentId(
                                            VWS_JSON_Context_t *json_resp,
                                            MHSI_API_SERVICE_REF *serv_ref,
                                            uint16_t event_id)
{
    SYSTEM_STATUS                       status = DP_API_STATUS_NOT_OK;
    MHSI_API_EVENT_INPUT_CRITERIA       input_criteria = {MHSI_API_EVENT_REQUEST_TYPE_UNDEF};
    MHSI_API_EVENT_INPUT_BY_EVENT_ID    by_event_id = {{0U}};
    MHSI_API_EVENT_OUTPUT               output_event = {0U};
    MHSI_API_EVENT_INFO                 event_info = {{0U}};

    DP_DECLARE_FUNCTION("CMDC_CNT_PopulateBasicInfoByContentId");
    DP_LOG_FN_ENTRY();

    by_event_id.event_id = event_id;
    by_event_id.service_ref = *serv_ref;
    input_criteria.request_type = MHSI_API_EVENT_REQUEST_BY_EVENT_ID;
    input_criteria.criteria.by_event_id = &by_event_id;
    output_event.elem.event_info = &event_info;

    status = MHSI_API_GetEventInformation(&input_criteria, &output_event);
    if (MHSI_API_STATUS_OK != status)
    {
        DP_LOG_WARN(("Data Not Available from MH.SI"));
        status = DP_API_STATUS_NO_DATA;
    }
    else
    {
        uint32_t nw_id = 0, ts_id = 0, s_id = 0;
        char serv_ref_buf[32] = {0};
        ul64_t start_date_time = 0U;

        nw_id = event_info.sref.network_id;
        ts_id = event_info.sref.ts_id;
        s_id = event_info.sref.service_id;

        /* CONTENTID = event_reference */
        (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_CONTENTID);
        sprintf(serv_ref_buf, "dvb://""%04X.%04X.%04X.%04X", nw_id, ts_id, s_id, event_info.event_id);
        (void) VWS_JSON_AddString(json_resp, serv_ref_buf);

        /* INSTANCE_ID = same as CONTENTID in legacy case */
        (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_INSTANCEID);
        (void) VWS_JSON_AddString(json_resp, serv_ref_buf);

        /* EVENTID */
        (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_EVENTID);
        (void) VWS_JSON_AddUint32(json_resp, event_info.event_id);

        /* DURATION */
        (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_DURATION);
        (void) VWS_JSON_Add64Bits(json_resp, (event_info.duration * MILLI_SECONDS_PER_SECOND));

        /* EVENT START_DATE_TIME */
        start_date_time = event_info.start_date_time;
        start_date_time = start_date_time * 1000U;
        (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_BROADCAST_DATE_TIME);
        (void) VWS_JSON_Add64Bits(json_resp, start_date_time);

        /* EVENT NAME */
        (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_TITLE);
        (void) CMDC_CNT_AddUTF8TextDataToJSON(json_resp,
                                              event_info.event_name,
                                              event_info.event_name_length);

        /* EVENT SOURCE */
        (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_SOURCE);
        (void) VWS_JSON_AddString(json_resp, JSON_RESULT_FIELD_EVENT_SOURCE_VALUE);

        /* EVENT PARENTAL RATING */
        (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_PARENTALRATING);
            (void) VWS_JSON_StartObject(json_resp); {
                (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_PARENTALRATING_SCHEME);
                (void) VWS_JSON_AddString(json_resp, JSON_RESULT_FIELD_EVENT_PARENTALRATING_SCHEME_VALUE);
                (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_PARENTALRATING_RATING);
                (void) VWS_JSON_AddUint32(json_resp, event_info.event_rating);
            }
            (void) VWS_JSON_EndObject(json_resp);

        /* EVENT GENRE */
        (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_GENRE);
            (void) VWS_JSON_StartArray(json_resp); {
                char genre_buf[16] = {0};
                int left_nibble = 0, right_nibble = 0;
                left_nibble = ((event_info.content_nibbles >> 4) & 0x0F);
                right_nibble = (event_info.content_nibbles & 0x0F);
                sprintf(genre_buf, "%01x~%01x", left_nibble, right_nibble);
                (void) VWS_JSON_AddString(json_resp, genre_buf);
            }
            (void) VWS_JSON_EndArray(json_resp);

        /* EVENT ATTRIBUTES  */
        (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_NDSDRMATTRIBUTES);
            (void) VWS_JSON_StartObject(json_resp); {
                (void) CMDC_CNT_JSONPackNDSAttributes(json_resp, event_info.user_nibbles);
            }
            (void) VWS_JSON_EndObject(json_resp);

        /* EVENT SYNOPSIS */
        (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_SYNOPSIS);
        (void) CMDC_CNT_AddUTF8TextDataToJSON(json_resp,
                                              event_info.event_description,
                                              event_info.event_description_length);

        /* EVENT BROADCASTER */
        (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_BROADCASTER);
        (void) VWS_JSON_AddString(json_resp, dp_legacy_generic_config.broadcaster_name);

        status = DP_API_STATUS_OK;
    }

    DP_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS CMDC_CNT_PopulateGroupInfoByContentId(
                                            VWS_JSON_Context_t *json_resp,
                                            MHSI_API_SERVICE_REF *serv_ref,
                                            uint16_t event_id)
{
    SYSTEM_STATUS                       status = DP_API_STATUS_NOT_OK;
    MHSI_API_GROUP_INPUT_CRITERIA       input_criteria = {MHSI_API_GROUP_REQUEST_TYPE_START};
    MHSI_API_GROUP_INPUT_CRID_INFO      crid_info = {{0U}};
    MHSI_API_GROUP_OUTPUT               crid_output = {0U};
    MHSI_API_CRID_INFO                  crid_res = {0U};

    DP_DECLARE_FUNCTION("CMDC_CNT_PopulateGroupInfoByContentId");
    DP_LOG_FN_ENTRY();

    crid_info.service_ref = *serv_ref;
    crid_info.event_id = event_id;
    input_criteria.request_type = MHSI_API_GROUP_REQUEST_GET_CRID_INFO;
    input_criteria.criteria.crid_info = &crid_info;
    crid_output.elem.crid_info = &crid_res;

    status = MHSI_API_GetGroupInformation(&input_criteria, &crid_output);
    if (MHSI_API_STATUS_OK != status)
    {
        (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_CONTENT_GROUP);
        (void) VWS_JSON_StartObject(json_resp);
        (void) VWS_JSON_EndObject(json_resp);
        DP_LOG_WARN(("Data Not Available from MH.SI"));
        status = DP_API_STATUS_NO_DATA;
    }
    else
    {
        (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_CONTENT_GROUP);
        (void) VWS_JSON_StartObject(json_resp); {
            (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_UNIQUE_PROGRAM_ID);
            (void) VWS_JSON_AddUint32(json_resp, crid_res.program_id);
            (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_UNIQUE_PROGRAM_EXPIRATION_DATE);
            (void) VWS_JSON_AddUint32(json_resp, crid_res.program_expiration_time);
            (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_GROUPID);
            (void) VWS_JSON_StartArray(json_resp);
            {
                int indx = 0;
                for (indx = 0; indx < crid_res.num_of_groups; indx++)
                {
                    (void) VWS_JSON_StartObject(json_resp); {
                        (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_G_ID);
                        (void) VWS_JSON_AddUint32(json_resp, crid_res.group_info[indx].group_id);
                        (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_GROUP_EXPIRATION);
                        (void) VWS_JSON_AddUint32(json_resp, crid_res.group_info[indx].group_expiration_time);
                        (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_GROUP_TYPE);
                        switch (crid_res.group_info[indx].group_type)
                        {
                            case MHSI_API_GROUP_TYPE_SERIES:
                                (void) VWS_JSON_AddString(json_resp, JSON_RESULT_FIELD_EVENT_GROUP_TYPE_SERIES);
                                break;
                            case MHSI_API_GROUP_TYPE_PUSH:
                                (void) VWS_JSON_AddString(json_resp, JSON_RESULT_FIELD_EVENT_GROUP_TYPE_PUSH);
                                break;
                            case MHSI_API_GROUP_TYPE_PULL:
                                (void) VWS_JSON_AddString(json_resp, JSON_RESULT_FIELD_EVENT_GROUP_TYPE_PULL);
                                break;
                            case MHSI_API_GROUP_TYPE_SPLITEVENT:
                                (void) VWS_JSON_AddString(json_resp, JSON_RESULT_FIELD_EVENT_GROUP_TYPE_SPLITEVENT);
                                break;
                            case MHSI_API_GROUP_TYPE_SHOW:
                                (void) VWS_JSON_AddString(json_resp, JSON_RESULT_FIELD_EVENT_GROUP_TYPE_SHOW);
                                break;
                            default:
                                (void) VWS_JSON_AddString(json_resp, "unknown");
                                break;
                        }
                    }
                    (void) VWS_JSON_EndObject(json_resp);
                }
            }
            (void) VWS_JSON_EndArray(json_resp);
        }
        (void) VWS_JSON_EndObject(json_resp);
        status = DP_API_STATUS_OK;
    }

    DP_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS CMDC_CNT_PopulateDetailedContentJSON(
                                VWS_JSON_Context_t      *json_resp,
                                CMDC_CONTENT_ID         *content_id,
                                CMDC_CONTENT_ERROR_CTX  *error_ctx)
{
    SYSTEM_STATUS           status = DP_API_STATUS_NOT_OK;
    uint16_t                unesc_cont_id_len = 0U;
    uint8_t                 *unesc_cont_id = NULL;

    DP_DECLARE_FUNCTION("CMDC_CNT_PopulateDetailedContentJSON");
    DP_LOG_FN_ENTRY();

    /* content_id is the combination of contentId~contentInstanceId,
       In legacy case, both will have same value i.e., event_locator */

    /* Need to Unescape the string */
    unesc_cont_id_len = strlen((char *)content_id->content_id);
    /* Unescape the input string by removing special characters
       Ex: convert inputted dvb%3A%2F%2F00AC.000B.1F2D => dvb://00AC.000B.1F2D */
    unesc_cont_id = UnescapeString(content_id->content_id, &unesc_cont_id_len);
    if (NULL == unesc_cont_id)
    {
        DP_LOG_ERROR(("UnescapeString Failed"));
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        snprintf(error_ctx->error_param, MAX_ERROR_LENGTH, "Invalid ContentId [%s]", unesc_cont_id);
    }
    else
    {
        MHSI_API_SERVICE_REF serv_ref = {0U};
        uint16_t event_id = 0U;

        if (sscanf((char *)unesc_cont_id, "dvb://%04hx.%04hx.%04hx.%04hx",
                   &serv_ref.network_id, &serv_ref.ts_id, &serv_ref.service_id,
                   &event_id) != 4)
        {
            DP_LOG_ERROR(("content_id parse error"));
            status = DP_API_STATUS_INVALID_PARAMETER;
            snprintf(error_ctx->error_param, MAX_ERROR_LENGTH, "Invalid ContentId [%s]", unesc_cont_id);
        }
        else
        {
            /* Pack each content as object as part of the content array */
            (void) VWS_JSON_AddDelimiter(json_resp);
            (void) VWS_JSON_StartObject(json_resp);

            if (!SYSTEM_STATUS_IS_OK(status = CMDC_CNT_PopulateBasicInfoByContentId(json_resp, &serv_ref, event_id)))
            {
                DP_LOG_ERROR(("CMDC_CNT_PopulateBasicInfoByContentId failed with 0x%x status", status));
                snprintf(error_ctx->error_param, MAX_ERROR_LENGTH, "Unable to fetch basic data");
            }
            else
            if (!SYSTEM_STATUS_IS_OK(status = CMDC_CNT_PopulateGroupInfoByContentId(json_resp, &serv_ref, event_id)))
            {
                DP_LOG_WARN(("CMDC_CNT_PopulateGroupInfoByContentId returned with 0x%x status", status));
                /* ULive02401393 - Group info for OPPV events */
                /* Earlier if group information is not available, it was thrown as error, not even
                   basic content data was sent, now it is modified not to include group information
                   if group data doesn't exist */
                status = DP_API_STATUS_OK;
            }
            else
            {
                DP_LOG_INFO1(("status from above for information: 0x%x", status));
            }
            /* End the object */
            (void) VWS_JSON_EndObject(json_resp);
        }
    }

    DP_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS CMDC_CNT_PopulateBasicGridContentJSON(
                                VWS_JSON_Context_t      *json_resp,
                                MHSI_API_EVENT_OUTPUT   *output_event)
{
    MHSI_API_GRID_EVENT_INFO    *grid_event = NULL;
    int                         res_indx = 0;
    char                        locator_buf[MAX_LOCATOR_STRING_LENGTH] = {0};

    DP_DECLARE_FUNCTION("CMDC_CNT_PopulateBasicGridContentJSON");
    DP_LOG_FN_ENTRY();

    grid_event = output_event->elem.grid_event_info;

    DP_LOG_INFO1(("no. of results [%d]", output_event->num_of_results));
    /*
       it is assumed that before calling this funtion, the below steps are done.
       (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_CONTENT);
       (void) VWS_JSON_StartArray(json_resp);
     */
    for (res_indx = 0; res_indx < output_event->num_of_results; res_indx++)
    {
        (void) VWS_JSON_AddDelimiter(json_resp);
        (void) VWS_JSON_StartObject(json_resp);
        {
            uint32_t nw_id = 0, ts_id = 0, s_id = 0;
            char serv_ref_buf[32] = {0};
            ul64_t start_date_time = 0U;

            nw_id = grid_event[res_indx].sref.network_id;
            ts_id = grid_event[res_indx].sref.ts_id;
            s_id = grid_event[res_indx].sref.service_id;

            /* CONTENTID = dvb_reference */
            (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_CONTENTID);
            sprintf(serv_ref_buf, "dvb://""%04X.%04X.%04X.%04X", nw_id, ts_id, s_id, grid_event[res_indx].event_id);
            (void) VWS_JSON_AddString(json_resp, serv_ref_buf);

            /* INSTANCE_ID = same as CONTENTID in legacy case */
            (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_INSTANCEID);
            (void) VWS_JSON_AddString(json_resp, serv_ref_buf);

            /* EVENTID */
            (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_EVENTID);
            (void) VWS_JSON_AddUint32(json_resp, grid_event[res_indx].event_id);

            /* DURATION */
            (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_DURATION);
            (void) VWS_JSON_Add64Bits(json_resp, ((ul64_t)grid_event[res_indx].duration * MILLI_SECONDS_PER_SECOND));

            /* EVENT START_DATE_TIME */
            start_date_time = grid_event[res_indx].start_date_time;
            start_date_time = start_date_time * 1000U;
            (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_BROADCAST_DATE_TIME);
            (void) VWS_JSON_Add64Bits(json_resp, start_date_time);

            /* LOCATOR */
            (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_LOCATOR);
            sprintf(locator_buf, "dvb://%04X.%04X.%04X.%04X.%08X",
                                 nw_id, ts_id, s_id, grid_event[res_indx].event_id,
                                 grid_event[res_indx].start_date_time + grid_event[res_indx].duration);
            (void) VWS_JSON_AddString(json_resp, locator_buf);

            /* EVENT NAME */
            (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_TITLE);
            (void) CMDC_CNT_AddUTF8TextDataToJSON(json_resp,
                                                  grid_event[res_indx].event_name,
                                                  grid_event[res_indx].event_name_length);

            /* EVENT SOURCE */
            (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_SOURCE);
            (void) VWS_JSON_AddString(json_resp, JSON_RESULT_FIELD_EVENT_SOURCE_VALUE);

            /* EVENT PARENTAL RATING */
            (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_PARENTALRATING);
                (void) VWS_JSON_StartObject(json_resp); {
                    (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_PARENTALRATING_SCHEME);
                    (void) VWS_JSON_AddString(json_resp, JSON_RESULT_FIELD_EVENT_PARENTALRATING_SCHEME_VALUE);
                    (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_PARENTALRATING_RATING);
                    (void) VWS_JSON_AddUint32(json_resp, grid_event[res_indx].event_rating);
                }
                (void) VWS_JSON_EndObject(json_resp);

            /* EVENT GENRE */
            (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_GENRE);
                (void) VWS_JSON_StartArray(json_resp); {
                    char genre_buf[16] = {0};
                    int left_nibble = 0, right_nibble = 0;
                    left_nibble = ((grid_event[res_indx].content_nibbles >> 4) & 0x0F);
                    right_nibble = (grid_event[res_indx].content_nibbles & 0x0F);
                    sprintf(genre_buf, "%01x~%01x", left_nibble, right_nibble);
                    (void) VWS_JSON_AddString(json_resp, genre_buf);
                }
                (void) VWS_JSON_EndArray(json_resp);

            /* EVENT BROADCASTER */
            (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_BROADCASTER);
            (void) VWS_JSON_AddString(json_resp, dp_legacy_generic_config.broadcaster_name);
        }
        (void) VWS_JSON_EndObject(json_resp);
    }

    DP_LOG_FN_EXIT(DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}

static SYSTEM_STATUS CMDC_CNT_PopulateBasicContentJSON(
                                VWS_JSON_Context_t      *json_resp,
                                MHSI_API_EVENT_OUTPUT   *output_event)
{
    MHSI_API_EVENT_INFO     *event_info = NULL;
    int                     res_indx = 0;

    DP_DECLARE_FUNCTION("CMDC_CNT_PopulateBasicContentJSON");
    DP_LOG_FN_ENTRY();

    DP_LOG_INFO1(("no. of results [%d]", output_event->num_of_results));

    event_info = output_event->elem.event_info;
    for (res_indx = 0; res_indx < output_event->num_of_results; res_indx++)
    {
        (void) VWS_JSON_AddDelimiter(json_resp);
        (void) VWS_JSON_StartObject(json_resp);
        {
            uint32_t nw_id = 0, ts_id = 0, s_id = 0;
            char serv_ref_buf[32] = {0};
            char locator_buf[MAX_LOCATOR_STRING_LENGTH] = {0};
            ul64_t start_date_time = 0U;

            nw_id = event_info[res_indx].sref.network_id;
            ts_id = event_info[res_indx].sref.ts_id;
            s_id = event_info[res_indx].sref.service_id;

            /* CONTENTID = event_reference */
            (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_CONTENTID);
            sprintf(serv_ref_buf, "dvb://""%04X.%04X.%04X.%04X", nw_id, ts_id, s_id, event_info[res_indx].event_id);
            (void) VWS_JSON_AddString(json_resp, serv_ref_buf);

            /* INSTANCE_ID = same as CONTENTID in legacy case */
            (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_INSTANCEID);
            (void) VWS_JSON_AddString(json_resp, serv_ref_buf);

            /* EVENTID */
            (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_EVENTID);
            (void) VWS_JSON_AddUint32(json_resp, event_info[res_indx].event_id);

            /* DURATION */
            (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_DURATION);
            (void) VWS_JSON_Add64Bits(json_resp, (event_info[res_indx].duration * MILLI_SECONDS_PER_SECOND));

            /* EVENT START_DATE_TIME */
            start_date_time = event_info[res_indx].start_date_time;
            start_date_time = start_date_time * 1000U;
            (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_BROADCAST_DATE_TIME);
            (void) VWS_JSON_Add64Bits(json_resp, start_date_time);

            /* LOCATOR */
            (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_LOCATOR);
            sprintf(locator_buf, "dvb://%04X.%04X.%04X.%04X.%08X",
                                 nw_id, ts_id, s_id, event_info[res_indx].event_id,
                                 event_info[res_indx].start_date_time + event_info[res_indx].duration);
            (void) VWS_JSON_AddString(json_resp, locator_buf);

            /* EVENT NAME */
            (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_TITLE);
            (void) CMDC_CNT_AddUTF8TextDataToJSON(json_resp,
                                                  event_info[res_indx].event_name,
                                                  event_info[res_indx].event_name_length);

            /* EVENT SOURCE */
            (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_SOURCE);
            (void) VWS_JSON_AddString(json_resp, JSON_RESULT_FIELD_EVENT_SOURCE_VALUE);

            /* EVENT PARENTAL RATING */
            (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_PARENTALRATING);
                (void) VWS_JSON_StartObject(json_resp); {
                    (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_PARENTALRATING_SCHEME);
                    (void) VWS_JSON_AddString(json_resp, JSON_RESULT_FIELD_EVENT_PARENTALRATING_SCHEME_VALUE);
                    (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_PARENTALRATING_RATING);
                    (void) VWS_JSON_AddUint32(json_resp, event_info[res_indx].event_rating);
                }
                (void) VWS_JSON_EndObject(json_resp);

            /* EVENT GENRE */
            (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_GENRE);
                (void) VWS_JSON_StartArray(json_resp); {
                    char genre_buf[16] = {0};
                    int left_nibble = 0, right_nibble = 0;
                    left_nibble = ((event_info[res_indx].content_nibbles >> 4) & 0x0F);
                    right_nibble = (event_info[res_indx].content_nibbles & 0x0F);
                    sprintf(genre_buf, "%01x~%01x", left_nibble, right_nibble);
                    (void) VWS_JSON_AddString(json_resp, genre_buf);
                }
                (void) VWS_JSON_EndArray(json_resp);

            /* EVENT BROADCASTER */
            (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_EVENT_BROADCASTER);
            (void) VWS_JSON_AddString(json_resp, dp_legacy_generic_config.broadcaster_name);
        }
        (void) VWS_JSON_EndObject(json_resp);
    }

    DP_LOG_FN_EXIT(DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}

static SYSTEM_STATUS CMDC_CNT_GetContentListByDateTime(
                                VWS_JSON_Context_t      *json_resp,
                                SERVICE_REF             *serv_ref,
                                uint32_t                utc_time,
                                uint32_t                *result_count,
                                uint32_t                *skip_index)
{
    SYSTEM_STATUS                   status = DP_API_STATUS_OK;
    MHSI_API_EVENT_INPUT_CRITERIA   input_criteria = {MHSI_API_EVENT_REQUEST_TYPE_UNDEF};
    MHSI_API_EVENT_INPUT_DATE_TIME  by_date_time = {{0U}};
    MHSI_API_EVENT_OUTPUT           output_event = {0U};
    MHSI_API_EVENT_INFO             *event_info = NULL;
    uint16_t                        required_result = 0U;

    DP_DECLARE_FUNCTION("CMDC_CNT_GetContentListByDateTime");
    DP_LOG_FN_ENTRY();

    required_result = (uint16_t) *result_count;
    *result_count = 0U;

    by_date_time.service_ref.service_id = serv_ref->service_id;
    by_date_time.service_ref.ts_id = serv_ref->transport_stream_id;
    by_date_time.service_ref.network_id = serv_ref->original_network_id;

    event_info = (MHSI_API_EVENT_INFO *) DPA_Malloc(required_result * sizeof(MHSI_API_EVENT_INFO));
    if (NULL != event_info)
    {
        do
        {
            by_date_time.num_of_events = required_result;
            by_date_time.start_date_time = utc_time;
            input_criteria.request_type = MHSI_API_EVENT_REQUEST_BY_DATE_TIME;
            input_criteria.criteria.event_date_time = &by_date_time;
            output_event.elem.event_info = event_info;
            memset(event_info, 0, (by_date_time.num_of_events * sizeof(MHSI_API_EVENT_INFO)));
            status = MHSI_API_GetEventInformation(&input_criteria, &output_event);
            if (MHSI_API_STATUS_OK != status)
            {
                DP_LOG_WARN(("Data Not Available"));
                status = DP_API_STATUS_NO_DATA;
                break;
            }
            else
            {
                if (*skip_index >= output_event.num_of_results)
                {
                    DP_LOG_INFO1(("skip_index [%d] greater than the result obtained [%d], skipping all",
                                    *skip_index,
                                    output_event.num_of_results));

                    if (0U == output_event.num_of_results)
                    {
                        /* there are no results for this service */
                        break;
                    }
                    else
                    {
                        *skip_index -= output_event.num_of_results;
                        /* if the no. of results for this specific service is available even after skip,
                           the next results should be obtained after last result value */
                        utc_time = (output_event.elem.event_info[output_event.num_of_results-1].start_date_time +
                                    output_event.elem.event_info[output_event.num_of_results-1].duration + 1U);
                        /* ignore the results and start fresh search from new start_date_time */
                        continue;
                    }
                }
                else
                {
                    DP_LOG_INFO1(("skip_index [%d] lesser than the result obtained [%d]",
                                    *skip_index,
                                    output_event.num_of_results));

                    output_event.elem.event_info += *skip_index;
                    output_event.num_of_results -= *skip_index;
                    *skip_index = 0U;
                }

                if (DP_API_STATUS_OK == (status = CMDC_CNT_PopulateBasicContentJSON(json_resp, &output_event)))
                {
                    *result_count += output_event.num_of_results;

                    if (output_event.num_of_results < required_result)
                    {
                        /* No more data in this service */
                        break;
                    }
                    else
                    {
                        required_result -= output_event.num_of_results;

                        DP_LOG_INFO1(("Number of Results Populated [%d] for Service [%d]",
                                       output_event.num_of_results,
                                       serv_ref->service_id));

                        /* There may be more results for the given service */
                        if (0U != required_result)
                        {
                            /* if the no. of results for this specific service is available,
                               the next results should be obtained after last result value */
                            utc_time = (output_event.elem.event_info[output_event.num_of_results-1].start_date_time +
                                        output_event.elem.event_info[output_event.num_of_results-1].duration + 1U);
                        }
                        else
                        {
                            DP_LOG_INFO1(("Required results for service [%d] obtained", serv_ref->service_id));
                            break;
                        }
                    }
                }
                else
                {
                    *result_count = 0;
                    DP_LOG_ERROR(("JSON Populating Error"));
                    status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                    break;
                }
            }
        } while (1);
        DPA_Free(event_info);
    }
    else
    {
        DP_LOG_FATAL(("Out of Memory"));
        status = DP_API_STATUS_NO_MEMORY;
    }

    DP_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS CMDC_CNT_GetContentListForGridWindow(
                            VWS_JSON_Context_t      *json_resp,
                            SERVICE_REF             *serv_ref,
                            uint32_t                utc_start_time,
                            uint32_t                utc_end_time,
                            uint32_t                *result_count,
                            uint32_t                *skip_index)
{
    SYSTEM_STATUS                   status = DP_API_STATUS_OK;
    MHSI_API_EVENT_INPUT_CRITERIA   input_criteria = {MHSI_API_EVENT_REQUEST_TYPE_UNDEF};
    MHSI_API_SERVICE_REF            service_ref = {0U};
    MHSI_API_EVENT_INPUT_GRID_WINDOW by_grid_window = {NULL};
    MHSI_API_EVENT_OUTPUT           output_event = {0U};
    MHSI_API_GRID_EVENT_INFO        *grid_event = NULL;
    uint16_t                        required_result = 0U;

    DP_DECLARE_FUNCTION("CMDC_CNT_GetContentListForGridWindow");
    DP_LOG_FN_ENTRY();

    required_result = (uint16_t) *result_count;
    *result_count = 0U;

    grid_event = (MHSI_API_GRID_EVENT_INFO *) DPA_Malloc(
                    sizeof(MHSI_API_GRID_EVENT_INFO) * required_result);
    if (NULL != grid_event)
    {
        do
        {
            DP_LOG_INFO1(("Querying for sid[%d] | tsid[%d] | nwid[%d] from time[%d]",
                      serv_ref->service_id, serv_ref->transport_stream_id, serv_ref->original_network_id,
                      utc_start_time));

            by_grid_window.max_no_of_events_per_service = required_result;
            input_criteria.request_type = MHSI_API_EVENT_REQUEST_GET_GRID_WINDOW_EVENTS;
            input_criteria.criteria.grid_window = &by_grid_window;
            service_ref.service_id = serv_ref->service_id;
            service_ref.ts_id = serv_ref->transport_stream_id;
            service_ref.network_id = serv_ref->original_network_id;
            by_grid_window.service_ref = &service_ref;
            by_grid_window.num_of_services = 1U;
            by_grid_window.win_start_time = utc_start_time;
            by_grid_window.win_end_time = utc_end_time;

            output_event.elem.grid_event_info = grid_event;
            memset(grid_event, 0, (by_grid_window.max_no_of_events_per_service * sizeof(MHSI_API_GRID_EVENT_INFO)));
            status = MHSI_API_GetEventInformation(&input_criteria, &output_event);
            if (MHSI_API_STATUS_OK != status)
            {
                DP_LOG_WARN(("Data Not Available"));
                status = DP_API_STATUS_NO_DATA;
                break;
            }
            else
            {
                if (*skip_index >= output_event.num_of_results)
                {
                    DP_LOG_INFO1(("skip_index [%d] greater than the result obtained [%d], skipping all",
                                    *skip_index,
                                    output_event.num_of_results));

                    if (0U == output_event.num_of_results)
                    {
                        /* there are no results for this service */
                        break;
                    }
                    else
                    {
                        *skip_index -= output_event.num_of_results;
                        /* if the no. of results for this specific service is available even after skip,
                           the next results should be obtained after last result value */
                        utc_start_time = (output_event.elem.grid_event_info[output_event.num_of_results-1].start_date_time +
                                         output_event.elem.grid_event_info[output_event.num_of_results-1].duration + 1U);
                        /* ignore the results and start fresh search from new start_date_time */
                        continue;
                    }
                }
                else
                {
                    DP_LOG_INFO1(("skip_index [%d] lesser than the result obtained [%d]",
                                    *skip_index,
                                    output_event.num_of_results));

                    output_event.elem.grid_event_info += *skip_index;
                    output_event.num_of_results -= *skip_index;
                    *skip_index = 0U;
                }

                if (DP_API_STATUS_OK == (status = CMDC_CNT_PopulateBasicGridContentJSON(json_resp, &output_event)))
                {
                    *result_count += output_event.num_of_results;

                    if (output_event.num_of_results < required_result)
                    {
                        /* No more data in this service */
                        break;
                    }
                    else
                    {
                        required_result -= output_event.num_of_results;

                        DP_LOG_INFO1(("Number of Results Populated [%d] for Service [%d]",
                                       output_event.num_of_results,
                                       serv_ref->service_id));

                        /* There may be more results for the given service */
                        if (0U != required_result)
                        {
                            /* if the no. of results for this specific service is available,
                               the next results should be obtained after last result value */
                            utc_start_time = (output_event.elem.grid_event_info[output_event.num_of_results-1].start_date_time +
                                             output_event.elem.grid_event_info[output_event.num_of_results-1].duration + 1U);
                        }
                        else
                        {
                            DP_LOG_INFO1(("Required results for service [%d] obtained", serv_ref->service_id));
                            break;
                        }
                    }
                }
                else
                {
                    *result_count = 0;
                    DP_LOG_ERROR(("JSON Populating Error"));
                    status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                    break;
                }
            }
        } while (1);

        DPA_Free(grid_event);
    }
    else
    {
        DP_LOG_FATAL(("Out of Memory"));
        status = DP_API_STATUS_NO_MEMORY;
    }

    DP_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS CMDC_CNT_GetInfoFromLocator(CMDC_CONTENT_REQ_PARAMS *content_req_params,
                                                 uint32_t                *new_window_s_time,
                                                 uint32_t                *s_indx)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    uint16_t nw_id = 0U, ts_id = 0U, s_id = 0U, e_id = 0U;
    uint32_t e_time = 0U;
    int idx = 0;

    DP_DECLARE_FUNCTION("CMDC_CNT_GetInfoFromLocator");
    DP_LOG_FN_ENTRY();

    *s_indx = 0U;

    if (sscanf(content_req_params->param_list.locator,
               "dvb://%04hx.%04hx.%04hx.%04hx.%08x", &nw_id, &ts_id, &s_id, &e_id, &e_time) != 5)
    {
        DP_LOG_ERROR(("locator parse error"));
        status = DP_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        /* Get next events from this window time, since the [next] output should include
           the previous locator also, the e_time is reduced so that previous last result
           is included */
        *new_window_s_time = e_time - 1U;
        for (idx = 0; idx < content_req_params->param_list.serv_ids.serv_count; idx++)
        {
            if (content_req_params->param_list.serv_ids.serv_list[idx].service_id == s_id)
            {
                *s_indx = idx;
                break;
            }
        }
    }

    DP_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS CMDC_CNT_GetContentList(
                                VWS_JSON_Context_t      *json_resp,
                                CMDC_CONTENT_REQ_PARAMS *content_req_params,
                                CMDC_CONTENT_OUT_PARAMS *output_param,
                                CMDC_CONTENT_ERROR_CTX  *error_ctx)
{
    SYSTEM_STATUS           status = DP_API_STATUS_OK;
    NDS_TIME                nds_time = {0U};
    uint32_t                res_count = 0U;

    DP_DECLARE_FUNCTION("CMDC_CNT_GetContentList");
    DP_LOG_FN_ENTRY();

    /* if count parameter exists, then make sure it is less than default result count */
    if (IS_QUERY_PARAM_SET(content_req_params->param_type, (uint32_t)CMDC_REST_QUERY_PARAM_COUNT))
    {
        DP_LOG_INFO1(("Count param [%u]", content_req_params->param_list.count));

        if (content_req_params->param_list.count > (uint8_t) dp_legacy_generic_config.default_content_res_count)
        {
            content_req_params->param_list.count = (uint8_t) dp_legacy_generic_config.default_content_res_count;
        }
        res_count = content_req_params->param_list.count;
    }
    else
    {
        /* if count param is not given, fetch default */
        res_count = dp_legacy_generic_config.default_content_res_count;
        content_req_params->param_list.count = (uint8_t) dp_legacy_generic_config.default_content_res_count;
    }

    /* query:- [...]/cmdc/content?region=?&serviceList=?&broadcastDateTime=? */
    if (IS_QUERY_PARAM_SET(content_req_params->param_type, (uint32_t)CMDC_REST_QUERY_PARAM_REGION) &&
        IS_QUERY_PARAM_SET(content_req_params->param_type, (uint32_t)CMDC_REST_QUERY_PARAM_BROADCAST_DATETIME) &&
        IS_QUERY_PARAM_SET(content_req_params->param_type, (uint32_t)CMDC_REST_QUERY_PARAM_SERVICE_LIST))
    {
        uint32_t s_indx = 0U;
        uint32_t new_window_s_time = 0U;
        uint32_t skip_index = 0U;

        /* Initiate the formation of JSON root array */
        (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_CONTENT);
        (void) VWS_JSON_StartArray(json_resp);

        /* if locator is present, the results should be obtained from the located event */
        if (IS_QUERY_PARAM_SET(content_req_params->param_type, (uint32_t)CMDC_REST_QUERY_PARAM_LOCATOR))
        {
            status = CMDC_CNT_GetInfoFromLocator(content_req_params, &new_window_s_time, &s_indx);
            if (DP_API_STATUS_OK != status)
            {
                DP_LOG_FATAL(("Locator parse error"));
                goto error_exit;
            }
        }
        else
        {
            /* if Locator is not inputted, the given window_start_time shall be used */
            new_window_s_time = content_req_params->param_list.start_time;
        }

        /* if skipIndex is present, the results should be skipped till the given value */
        if (IS_QUERY_PARAM_SET(content_req_params->param_type, (uint32_t)CMDC_REST_QUERY_PARAM_SKIPINDEX))
        {
            skip_index = content_req_params->param_list.skip_index;
        }
        else
        {
            skip_index = 0U;
        }

        for (s_indx = s_indx; s_indx < content_req_params->param_list.serv_ids.serv_count; s_indx++)
        {
            DP_LOG_INFO1(("serv_count [%d] searching from [%d] for serv_ref [%d | %d | %d]",
                           content_req_params->param_list.serv_ids.serv_count,
                           s_indx,
                           content_req_params->param_list.serv_ids.serv_list[s_indx].original_network_id,
                           content_req_params->param_list.serv_ids.serv_list[s_indx].transport_stream_id,
                           content_req_params->param_list.serv_ids.serv_list[s_indx].service_id));

            status = CMDC_CNT_GetContentListForGridWindow(json_resp,
                                                          &content_req_params->param_list.serv_ids.serv_list[s_indx],
                                                          new_window_s_time,
                                                          content_req_params->param_list.end_time,
                                                          &res_count,
                                                          &skip_index);
            if ((SYSTEM_STATUS_GET_STATUS(DP_API_STATUS_NO_DATA) == SYSTEM_STATUS_GET_STATUS(status)) ||
                (SYSTEM_STATUS_GET_STATUS(DP_API_STATUS_OK) == SYSTEM_STATUS_GET_STATUS(status)))
            {
                output_param->result_count += res_count;

                DP_LOG_INFO1(("Total Requested [%d] | Currently Obtained [%d] | Accumulated [%d]",
                               content_req_params->param_list.count, res_count, output_param->result_count));

                if (output_param->result_count >= content_req_params->param_list.count)
                {
                    status = DP_API_STATUS_OK;
                    break;
                }
                else
                {
                    res_count = content_req_params->param_list.count - output_param->result_count;
                }

                /* Important: the next service/s result shall be obtained from the
                   original window_start_time, skip_index shouldn't be reset at this stage */
                new_window_s_time = content_req_params->param_list.start_time;
            }
            else
            {
                DP_LOG_ERROR(("Failed to fetch events [0x%x]", status));
                break;
            }
        }
        /* End the Json root array */
        (void) VWS_JSON_EndArray(json_resp);
    }
    else
    /* query:- [...]/cmdc/content?region=?&broadcastDateTime=? */
    if (IS_QUERY_PARAM_SET(content_req_params->param_type, (uint32_t)CMDC_REST_QUERY_PARAM_REGION) &&
        IS_QUERY_PARAM_SET(content_req_params->param_type, (uint32_t)CMDC_REST_QUERY_PARAM_BROADCAST_DATETIME))
    {
        USHORT num_of_services = 0U;
        uint32_t skip_index = 0U;
        uint32_t new_window_s_time = 0U;

        /* Since serviceList parameter is empty, we need to get the service list from SDBM */
        status = SDBM_API_GetNumOfServices(DPA_JSON_SDB_GetHandle(), &num_of_services, SDBM_BATDB);
        if (SYSTEM_STATUS_IS_OK(status))
        {
            uint32_t s_indx = 0U;
            DVB_SERVICE_INFO serv_info = {0};

            /* Initiate the formation of JSON root array */
            (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_CONTENT);
            (void) VWS_JSON_StartArray(json_resp);

            /* if locator is present, the results should be obtained from the located event */
            if (IS_QUERY_PARAM_SET(content_req_params->param_type, (uint32_t)CMDC_REST_QUERY_PARAM_LOCATOR))
            {
                status = CMDC_CNT_GetInfoFromLocator(content_req_params, &new_window_s_time, &s_indx);
                if (DP_API_STATUS_OK != status)
                {
                    DP_LOG_FATAL(("Locator parse error"));
                    goto error_exit;
                }
            }
            else
            {
                /* if Locator is not inputted, the given window_start_time shall be used */
                new_window_s_time = content_req_params->param_list.start_time;
            }

            /* if skipIndex is present, the results should be skipped till the given value */
            if (IS_QUERY_PARAM_SET(content_req_params->param_type, (uint32_t)CMDC_REST_QUERY_PARAM_SKIPINDEX))
            {
                skip_index = content_req_params->param_list.skip_index;
            }
            else
            {
                skip_index = 0U;
            }

            DP_LOG_INFO1(("Number of Services returned [%d]", num_of_services));
            for (s_indx = s_indx; s_indx < num_of_services; s_indx++)
            {
                /* For each service, get the event list */
                status = SDBMBATDB_GetDvbServiceInfoByIndex(&serv_info, (USHORT)s_indx);
                if (SYSTEM_STATUS_IS_OK(status))
                {
                    DP_LOG_INFO1(("serv_count [%d] searching for serv_ref [%d | %d | %d]",
                            num_of_services,
                            serv_info.serv_ref.original_network_id,
                            serv_info.serv_ref.transport_stream_id,
                            serv_info.serv_ref.service_id));

                    status = CMDC_CNT_GetContentListForGridWindow(json_resp,
                                                                  &serv_info.serv_ref,
                                                                  new_window_s_time,
                                                                  content_req_params->param_list.end_time,
                                                                  &res_count,
                                                                  &skip_index);
                    if ((SYSTEM_STATUS_GET_STATUS(DP_API_STATUS_NO_DATA) == SYSTEM_STATUS_GET_STATUS(status)) ||
                        (SYSTEM_STATUS_GET_STATUS(DP_API_STATUS_OK) == SYSTEM_STATUS_GET_STATUS(status)))
                    {
                        output_param->result_count += res_count;
                        if (output_param->result_count >= content_req_params->param_list.count)
                        {
                            status = DP_API_STATUS_OK;
                            break;
                        }
                        else
                        {
                            res_count = content_req_params->param_list.count - output_param->result_count;
                        }
                        DP_LOG_INFO1(("no. of results [%d]", output_param->result_count));

                        /* Important: the next service/s result shall be obtained from the
                           original window_start_time, skip_index shouldn't be reset at this stage */
                        new_window_s_time = content_req_params->param_list.start_time;
                    }
                    else
                    {
                        DP_LOG_ERROR(("Failed to fetch events [0x%x]", status));
                        break;
                    }
                }
                else
                {
                    DP_LOG_ERROR(("SDBM GetServiceInfo Failed"));
                    status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                }
            }
            /* End the Json root array */
            (void) VWS_JSON_EndArray(json_resp);
        }
        else
        {
            DP_LOG_ERROR(("SDBM GetNumOfServices Failed"));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        }
    }
    else
    /* query:- [...]/cmdc/content?region=?&serviceList=? */
    if (IS_QUERY_PARAM_SET(content_req_params->param_type, (uint32_t)CMDC_REST_QUERY_PARAM_REGION) &&
        IS_QUERY_PARAM_SET(content_req_params->param_type, (uint32_t)CMDC_REST_QUERY_PARAM_SERVICE_LIST))
    {
        uint32_t utc_time = 0U;
        uint32_t s_indx = 0;
        uint32_t skip_index = 0U;

        /* Initiate the formation of JSON root array */
        (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_CONTENT);
        (void) VWS_JSON_StartArray(json_resp);

        /* if locator is present, the results should be obtained from the located event */
        if (IS_QUERY_PARAM_SET(content_req_params->param_type, (uint32_t)CMDC_REST_QUERY_PARAM_LOCATOR))
        {
            status = CMDC_CNT_GetInfoFromLocator(content_req_params, &utc_time, &s_indx);
            if (DP_API_STATUS_OK != status)
            {
                DP_LOG_FATAL(("Locator parse error"));
                goto error_exit;
            }
        }
        else
        {
            /* if locator is not inputted, the result should be shown from the
               current time. The expired events shouldn't be returned */
            if (SYSTEM_STATUS_IS_OK(APIGetUtcNdsCurrentTime(&nds_time)))
            {
                utc_time = MHSI_CONVERT_TO_EPOCH(nds_time.mjd, nds_time.mutc);
                s_indx = 0;
            }
            else
            {
                DP_LOG_WARN(("System Time is not available yet"));
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                goto error_exit;
            }
        }

        /* if skipIndex is present, the results should be skipped till the given value */
        if (IS_QUERY_PARAM_SET(content_req_params->param_type, (uint32_t)CMDC_REST_QUERY_PARAM_SKIPINDEX))
        {
            skip_index = content_req_params->param_list.skip_index;
            DP_LOG_INFO1(("skip_index [%d] inputted", skip_index));
        }
        else
        {
            skip_index = 0U;
        }

        /* loop from the found service index */
        for (s_indx = s_indx;
             s_indx < content_req_params->param_list.serv_ids.serv_count;
             s_indx++)
        {
            SERVICE_REF *serv_ref = &content_req_params->param_list.serv_ids.serv_list[s_indx];

            status = CMDC_CNT_GetContentListByDateTime(json_resp, serv_ref, utc_time, &res_count, &skip_index);
            if (SYSTEM_STATUS_IS_OK(status))
            {
                output_param->result_count += res_count;
                if (output_param->result_count >= content_req_params->param_list.count)
                {
                    status = DP_API_STATUS_OK;
                    break;
                }
                else
                {
                    res_count = content_req_params->param_list.count - output_param->result_count;
                }
                DP_LOG_INFO1(("no. of results [%d]", output_param->result_count));
            }
            else
            {
                DP_LOG_ERROR(("Unable to retreive results: Status = %d", SYSTEM_STATUS_GET_STATUS(status)));
                break;
            }

            /* For the next service/s the result should be obtained
               from the current system time, skip_index if present, shouldn't be reset at this stage */
            if (SYSTEM_STATUS_IS_OK(APIGetUtcNdsCurrentTime(&nds_time)))
            {
                utc_time = MHSI_CONVERT_TO_EPOCH(nds_time.mjd, nds_time.mutc);
            }
            else
            {
                DP_LOG_WARN(("System Time is not available yet"));
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
        }

        /* End the JSON root array */
        (void) VWS_JSON_EndArray(json_resp);
    }
    else
    /* Only locator/region+locator is not valid use-case */
    if (IS_QUERY_PARAM_SET(content_req_params->param_type, (uint32_t)CMDC_REST_QUERY_PARAM_REGION) &&
        IS_QUERY_PARAM_SET(content_req_params->param_type, (uint32_t)CMDC_REST_QUERY_PARAM_LOCATOR))
    {
        DP_LOG_ERROR(("Invalid Parameter"));
        status = DP_API_STATUS_INVALID_PARAMETER;
    }
    else
    /* Invalid query combination */
    if (IS_QUERY_PARAM_SET(content_req_params->param_type, (uint32_t)CMDC_REST_QUERY_PARAM_REGION))
    {
        output_param->result_count = 0U;
        status = DP_API_STATUS_NO_DATA;
    }
    else
    {
        DP_LOG_ERROR(("Invalid Parameter"));
        status = DP_API_STATUS_INVALID_PARAMETER;
    }

error_exit:
    DP_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS CMDC_CNT_ParseContentIDList(
                                const uint8_t               *src_buf,
                                uint16_t                    src_buf_len,
                                CMDC_CONTENT_ID_LIST        *content_id_list)
{
    SYSTEM_STATUS   status  = DP_API_STATUS_NOT_OK;
    uint16_t        word_len = 0U;
    uint32_t        buf_index = 0U;
    char            *word_buf = NULL;

    DP_DECLARE_FUNCTION("CMDC_CNT_ParseContentIDList");
    DP_LOG_FN_ENTRY();

    content_id_list->content_id_count = 0U;

    /* Note: To avoid possible crash inside DPA_JSON_UTIL_GetWordFromPath, as there is no
       word_buf length validation, the word_buf is allocated with source_buf_len size */

    if (NULL == (word_buf = DPA_Malloc(src_buf_len + 1)))
    {
        DP_LOG_FATAL(("No memory to parse contentIdList"));
        status = DP_API_STATUS_NO_MEMORY;
    }
    else
    {
        memset(word_buf, 0, src_buf_len + 1);
        /* extra 1U is to ignore another front slash, i.e., the content detail query shall look like
         * /cmdc/content/dvb%3A%2F%2F00AC.0003.044F.0B37~dvb%3A%2F%2F00AC.0003.044F.0B37?region=0 */
        buf_index = (uint32_t) strlen(DPA_JSON_REQUEST_PATH_CONTENT) + 1U;
        while ((word_len = DPA_JSON_UTIL_GetWordFromPath(src_buf + buf_index, (UBYTE *)word_buf, (UBYTE)COMMA_DELIMITER)))
        {
            uint16_t w_len = 0U;

            DP_LOG_INFO1(("extracted word: %s", word_buf));

            /* Extract content_id & contentInstanceId */
            w_len = DPA_JSON_UTIL_GetWordFromPath((UBYTE*) word_buf,
                                                  content_id_list->content_ids[content_id_list->content_id_count].content_id,
                                                  (UBYTE)TILT_DELIMITER);
            w_len = DPA_JSON_UTIL_GetWordFromPath((UBYTE*) word_buf + w_len,
                                                  content_id_list->content_ids[content_id_list->content_id_count].content_instance_id,
                                                  (UBYTE)COMMA_DELIMITER);

            DP_LOG_INFO1(("contentIdCombo: %s | contentId: %s | contentInstanceId: %s",
                           word_buf,
                           content_id_list->content_ids[content_id_list->content_id_count].content_id,
                           content_id_list->content_ids[content_id_list->content_id_count].content_instance_id));

            content_id_list->content_id_count += 1U;
            buf_index += word_len;

            /* ULive02401310 - when content_id's are more than one, the path buffer of the rest request
               is insufficient to hold the path of the request uri, the corresponding fix should be done
               in http_server, this is a temporary fix to limit to only one content_id */
            if (content_id_list->content_id_count > 1U)
            {
                status = DP_API_STATUS_MAX_LIMIT_REACHED;
                DP_LOG_INFO1(("content_id for detailed content is limited to 1"));
                break;
            }
            else
            {
                status = DP_API_STATUS_OK;
            }

            /* if contentIdList given is more than the supported,
               process/limit to only max_supported */
            if (content_id_list->content_id_count >= DP_MAX_CONTENT_IDS_SUPPORTED)
            {
                DP_LOG_INFO1(("contentIds is more than MAX_SUPPORTED"));
                content_id_list->content_id_count = DP_MAX_CONTENT_IDS_SUPPORTED;
                break;
            }
        }

        /* Some error in parsing contentIdList */
        if ((0U == word_len) && (0U == content_id_list->content_id_count))
        {
            status = DP_API_STATUS_INVALID_PARAMETER;
        }

        /* Free the allocated word_buf memory */
        DPA_Free(word_buf);
    }

    DP_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS CMDC_CNT_ParseServiceList(
                                const uint8_t         *src_buf,
                                uint16_t              src_buf_len,
                                CMDC_SERVICE_ID_LIST  *serv_ids)
{
    SYSTEM_STATUS   status = DP_API_STATUS_OK;
    uint16_t        word_len = 0U;
    uint32_t        buf_index = 0U;
    char            *word_buf = NULL;

    DP_DECLARE_FUNCTION("CMDC_CNT_ParseServiceList");
    DP_LOG_FN_ENTRY();

    serv_ids->serv_count = 0U;

    /* Note: To avoid possible crash inside DPA_JSON_UTIL_GetWordFromPath, as there is no
       word_buf length validation, the word_buf is allocated with source_buf_len size */

    if (NULL == (word_buf = DPA_Malloc(src_buf_len + 1)))
    {
        DP_LOG_FATAL(("No memory to parse contentIdList"));
        status = DP_API_STATUS_NO_MEMORY;
    }
    else
    {
        memset(word_buf, 0, src_buf_len + 1);
        while ((word_len = DPA_JSON_UTIL_GetWordFromPath(src_buf + buf_index, (UBYTE *)word_buf, (UBYTE)COMMA_DELIMITER)))
        {
            uint32_t nw_id = 0U, ts_id = 0U, s_id = 0U;
            /* ServiceList is given as COMMA separated HEXADECIMAL dvb triplets,
               for ex: serviceList=dvb://00AC.0001.1B21,dvb://00AC.0002.0450 */
            if (sscanf(word_buf, "dvb://%4X.%4X.%4X", &nw_id, &ts_id, &s_id) != 3)
            {
                DP_LOG_ERROR(("Unknown serviceList [sscanf error]"));
                status = DP_API_STATUS_INVALID_PARAMETER;
                break;
            }
            serv_ids->serv_list[serv_ids->serv_count].original_network_id = (uint16_t) nw_id;
            serv_ids->serv_list[serv_ids->serv_count].transport_stream_id = (uint16_t) ts_id;
            serv_ids->serv_list[serv_ids->serv_count].service_id = (uint16_t) s_id;

            DP_LOG_INFO1(("Service Triplet: %d %d %d Given",
                        serv_ids->serv_list[serv_ids->serv_count].service_id,
                        serv_ids->serv_list[serv_ids->serv_count].original_network_id,
                        serv_ids->serv_list[serv_ids->serv_count].transport_stream_id));

            serv_ids->serv_count += 1U;
            buf_index += word_len;

            status = DP_API_STATUS_OK;

            /* if serviceList given is more than the supported,
               process/limit to only max_supported */
            if (serv_ids->serv_count >= DP_MAX_SERVICELIST_PARAM_IN_QUERY)
            {
                DP_LOG_INFO1(("ServiceList is more than MAX_SUPPORTED"));
                serv_ids->serv_count = DP_MAX_SERVICELIST_PARAM_IN_QUERY;
                break;
            }
        }
        /* Some error in parsing serviceList */
        if ((0U == word_len) && (0U == serv_ids->serv_count))
        {
            status = DP_API_STATUS_INVALID_PARAMETER;
        }

        /* Free the allocated word_buf memory */
        DPA_Free(word_buf);
    }

    DP_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS CMDC_CNT_ParseCMDCQuery(
                                DPA_JSON_REQUEST_PARAMS     *request_params,
                                CMDC_CONTENT_REQ_PARAMS     *content_req_params,
                                CMDC_CONTENT_ERROR_CTX      *error_ctx)
{
    SYSTEM_STATUS       status = DP_API_STATUS_NOT_OK;
    uint16_t            query_offset = 0U;
    uint16_t            param_name_len  = 0U;
    uint16_t            param_value_len = 0U;
    const uint8_t       *param_name = NULL;
    const uint8_t       *param_value = NULL;
    uint8_t             *in_param_val = NULL;
    uint16_t            in_param_len = 0U;
    USHORT              count_param_value = 0U;

    DP_DECLARE_FUNCTION("CMDC_CNT_ParseCMDCQuery");
    DP_LOG_FN_ENTRY();

    do
    {
        if (request_params->query == NULL)
        {
            DP_LOG_FATAL(("Input query cannot be NULL"));
            status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
            break;
        }

        /* Parse each parameter & it's value */
        DPA_JSON_UTIL_ParseRestfulQueryString(request_params->query,
                                              request_params->query_length,
                                              &query_offset,
                                              &param_name,
                                              &param_name_len,
                                              &param_value,
                                              &param_value_len);
        DP_LOG_INFO1(("Process parameter :"
                  "len=%u name=\"%s\" \n"
                  "value_len=%u value=\"%s\" \n",
                  param_name_len, param_name, param_value_len, param_value));

        /* keyword=value pair should not be null, if so exit from here */
        if ((!param_name) || (!param_name_len) || (!param_value) || (!param_value_len))
        {
            status = DP_API_STATUS_INVALID_PARAMETER;
            snprintf(error_ctx->error_param, MAX_ERROR_LENGTH, "%s", param_name);
            break;
        }
        else
        {
            in_param_val = (UBYTE *)DPA_Malloc(param_value_len);
            in_param_len = param_value_len;
            strncpy((char*)(in_param_val), (const char*)param_value, param_value_len);

            /* Unescape the input string by removing special characters
               Ex: convert inputted dvb%3A%2F%2F00AC.000B.1F2D => dvb://00AC.000B.1F2D */
            in_param_val = UnescapeString(in_param_val, &in_param_len);
            if (NULL == in_param_val)
            {
                DP_LOG_ERROR(("VWS_UTIL_UnescapeString Failed"));
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }

            /* parameter - region */
            if (IS_PARAM_PRESENT((char *)param_name, CMDC_QUERY_PARAM_REGION, (size_t)param_name_len))
            {
                if (!IS_QUERY_PARAM_SET(content_req_params->param_type, (uint32_t)CMDC_REST_QUERY_PARAM_REGION))
                {
                    if (sscanf((char *)in_param_val, "%u", &content_req_params->param_list.region) != 1)
                    {
                        snprintf(error_ctx->error_param, MAX_ERROR_LENGTH, "Invalid region param [%s]", in_param_val);
                        DP_LOG_ERROR(("%s", error_ctx->error_param));
                        status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
                        break;
                    }
                    SET_QUERY_PARAM(content_req_params->param_type, (uint32_t)CMDC_REST_QUERY_PARAM_REGION);

                    /* Validate the region against Bouquet ID */
                    if (content_req_params->param_list.region != (uint32_t) DBM_GetBouquetId())
                    {
                        snprintf(error_ctx->error_param, MAX_ERROR_LENGTH, "region [%s] not found", in_param_val);
                        DP_LOG_ERROR(("%s", error_ctx->error_param));
                        status = DP_API_STATUS_INVALID_PARAMETER;
                        break;
                    }
                    status = DP_API_STATUS_OK;
                }
                else
                {
                    snprintf(error_ctx->error_param, MAX_ERROR_LENGTH, "region [%s] repeated", in_param_val);
                    DP_LOG_ERROR(("%s", error_ctx->error_param));
                    status = DP_API_STATUS_INVALID_PARAMETER;
                    break;
                }
            }

            /* parameter - broadcastDateTime */
            else if (IS_PARAM_PRESENT((char *)param_name, CMDC_QUERY_PARAM_BROADCAST_DATE_TIME, (size_t)param_name_len))
            {
                if (!IS_QUERY_PARAM_SET(content_req_params->param_type, (uint32_t)CMDC_REST_QUERY_PARAM_BROADCAST_DATETIME))
                {
                    ul64_t event_window_start = 0;
                    ul64_t event_window_end = 0;

                    if(sscanf((char *)in_param_val, "%llu~%llu", &event_window_start, &event_window_end) != 2)
                    {
                        snprintf(error_ctx->error_param, MAX_ERROR_LENGTH, "Invalid broadcastDateTime param [%s]", in_param_val);
                        DP_LOG_ERROR(("%s", error_ctx->error_param));
                        status = DP_API_STATUS_INVALID_PARAMETER;
                        break;
                    }
                    SET_QUERY_PARAM(content_req_params->param_type, (uint32_t)CMDC_REST_QUERY_PARAM_BROADCAST_DATETIME);
                    content_req_params->param_list.start_time = (ULONG)(event_window_start/1000U);
                    content_req_params->param_list.end_time = (ULONG)(event_window_end/1000U);
                    status = DP_API_STATUS_OK;
                }
                else
                {
                    snprintf(error_ctx->error_param, MAX_ERROR_LENGTH, "broadcastDateTime [%s] repeated", in_param_val);
                    DP_LOG_ERROR(("%s", error_ctx->error_param));
                    status = DP_API_STATUS_INVALID_PARAMETER;
                    break;
                }
            }

            /* parameter - serviceList */
            else if (IS_PARAM_PRESENT((char *)param_name, CMDC_QUERY_PARAM_SERVICELIST, (size_t)param_name_len))
            {
                if (!IS_QUERY_PARAM_SET(content_req_params->param_type, (uint32_t)CMDC_REST_QUERY_PARAM_SERVICE_LIST))
                {
                    status = CMDC_CNT_ParseServiceList(in_param_val, in_param_len, &content_req_params->param_list.serv_ids);
                    if (!SYSTEM_STATUS_IS_OK(status))
                    {
                        snprintf(error_ctx->error_param, MAX_ERROR_LENGTH, "serviceList [%s] parse error", in_param_val);
                        DP_LOG_ERROR(("%s", error_ctx->error_param));
                        break;
                    }
                    SET_QUERY_PARAM(content_req_params->param_type, (uint32_t)CMDC_REST_QUERY_PARAM_SERVICE_LIST);
                    status = DP_API_STATUS_OK;
                }
                else
                {
                    snprintf(error_ctx->error_param, MAX_ERROR_LENGTH, "serviceList [%s] repeated", in_param_val);
                    DP_LOG_ERROR(("%s", error_ctx->error_param));
                    status = DP_API_STATUS_INVALID_PARAMETER;
                    break;
                }
            }

            /* parameter - count */
            else if (IS_PARAM_PRESENT((char *)param_name, CMDC_QUERY_PARAM_COUNT, (size_t)param_name_len))
            {
                if (!IS_QUERY_PARAM_SET(content_req_params->param_type, (uint32_t)CMDC_REST_QUERY_PARAM_COUNT))
                {
                    if (DPA_JSON_UTIL_ValidateAndGetRangeIntegerParam(in_param_val,in_param_len,&count_param_value)!= DP_API_STATUS_OK)
                    {
                        snprintf(error_ctx->error_param, MAX_ERROR_LENGTH, "Invalid count param [%s]", in_param_val);
                        DP_LOG_ERROR(("%s", error_ctx->error_param));
                        status = DP_API_STATUS_INVALID_PARAMETER;
                        break;
                    }
                    content_req_params->param_list.count = (uint8_t)count_param_value;
                    SET_QUERY_PARAM(content_req_params->param_type, (uint32_t)CMDC_REST_QUERY_PARAM_COUNT);
                    status = DP_API_STATUS_OK;
                }
                else
                {
                    snprintf(error_ctx->error_param, MAX_ERROR_LENGTH, "count [%s] repeated", in_param_val);
                    DP_LOG_ERROR(("%s", error_ctx->error_param));
                    status = DP_API_STATUS_INVALID_PARAMETER;
                    break;
                }
            }

            /* parameter - skipIndex */
            else if (IS_PARAM_PRESENT((char *)param_name, CMDC_QUERY_PARAM_SKIPINDEX, (size_t)param_name_len))
            {
                if (!IS_QUERY_PARAM_SET(content_req_params->param_type, (uint32_t)CMDC_REST_QUERY_PARAM_SKIPINDEX))
                {
                    if (DPA_JSON_UTIL_ValidateAndGetRangeIntegerParam(in_param_val,in_param_len,&content_req_params->param_list.skip_index)!= DP_API_STATUS_OK)
                    {
                        snprintf(error_ctx->error_param, MAX_ERROR_LENGTH, "Invalid skipIndex param [%s]", in_param_val);
                        DP_LOG_ERROR(("%s", error_ctx->error_param));
                        status = DP_API_STATUS_INVALID_PARAMETER;
                        break;
                    }
                    SET_QUERY_PARAM(content_req_params->param_type, (uint32_t)CMDC_REST_QUERY_PARAM_SKIPINDEX);
                    status = DP_API_STATUS_OK;
                }
                else
                {
                    snprintf(error_ctx->error_param, MAX_ERROR_LENGTH, "skipIndex [%s] repeated", in_param_val);
                    DP_LOG_ERROR(("%s", error_ctx->error_param));
                    status = DP_API_STATUS_INVALID_PARAMETER;
                    break;
                }
            }

            /* parameter - locator */
            else if (IS_PARAM_PRESENT((char *)param_name, CMDC_QUERY_PARAM_LOCATOR, (size_t)param_name_len))
            {
                if (!IS_QUERY_PARAM_SET(content_req_params->param_type, (uint32_t)CMDC_REST_QUERY_PARAM_LOCATOR))
                {
                    /* Have to check for Locator overflow */
                    if (MAX_LOCATOR_STRING_LENGTH <= in_param_len)
                    {
                        DP_LOG_ERROR(("locator [%s] cannot be greater than [%d]", in_param_val, MAX_LOCATOR_STRING_LENGTH));
                        snprintf(error_ctx->error_param, MAX_ERROR_LENGTH, "Invalid locator param [%s]", in_param_val);
                        status = DP_API_STATUS_INVALID_PARAMETER;
                        break;
                    }
                    else
                    {
                        if (sscanf((char *)in_param_val, "%s", content_req_params->param_list.locator) != 1)
                        {
                            snprintf(error_ctx->error_param, MAX_ERROR_LENGTH, "Invalid locator param [%s]", in_param_val);
                            DP_LOG_ERROR(("%s", error_ctx->error_param));
                            status = DP_API_STATUS_INVALID_PARAMETER;
                            break;
                        }
                        SET_QUERY_PARAM(content_req_params->param_type, (uint32_t)CMDC_REST_QUERY_PARAM_LOCATOR);
                        status = DP_API_STATUS_OK;
                    }
                }
                else
                {
                    snprintf(error_ctx->error_param, MAX_ERROR_LENGTH, "locator [%s] repeated", in_param_val);
                    DP_LOG_ERROR(("%s", error_ctx->error_param));
                    status = DP_API_STATUS_INVALID_PARAMETER;
                    break;
                }
            }

            else
            {
                snprintf(error_ctx->error_param, MAX_ERROR_LENGTH, "%s", param_name);
                DP_LOG_ERROR(("%s", error_ctx->error_param));
                status = DP_API_STATUS_INVALID_PARAMETER;
            }

            /* Free the previously allocated escaped string memory */
            DPA_Free(in_param_val);
        }
    } while ((query_offset + 1) < request_params->query_length);

    /* Zero Parameters */
    if (0U == content_req_params->param_type)
    {
        status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
        snprintf(error_ctx->error_param, MAX_ERROR_LENGTH, "no parameters inputted");
    }
    /* Validate whether mandatory REGION parameter is inputted or not */
    else if (!IS_QUERY_PARAM_SET(content_req_params->param_type, CMDC_REST_QUERY_PARAM_REGION))
    {
        DP_LOG_ERROR(("Mandatory param REGION not inputted"));
        snprintf(error_ctx->error_param, MAX_ERROR_LENGTH, "mandatory region parameter missing");
        status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
    }
    /* skipIndex param can only be used with locator */
    else if (IS_QUERY_PARAM_SET(content_req_params->param_type, CMDC_REST_QUERY_PARAM_SKIPINDEX) &&
             !IS_QUERY_PARAM_SET(content_req_params->param_type, CMDC_REST_QUERY_PARAM_LOCATOR))
    {
        DP_LOG_ERROR(("Mandatory param LOCATOR not inputted"));
        snprintf(error_ctx->error_param, MAX_ERROR_LENGTH, "mandatory locator parameter missing");
        status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
    }

    DP_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS CMDC_CNT_ProcessContentDetailList(
                                VWS_JSON_Context_t      *json_resp,
                                CMDC_CONTENT_REQ_PARAMS *content_req_params,
                                CMDC_CONTENT_OUT_PARAMS *output_param,
                                CMDC_CONTENT_ERROR_CTX  *error_ctx)
{
    SYSTEM_STATUS       status = DP_API_STATUS_NOT_OK;
    int                 cont_id_indx = 0;

    DP_DECLARE_FUNCTION("CMDC_CNT_ProcessContentDetailList");
    DP_LOG_FN_ENTRY();

    /* Initiate the formation of JSON root array */
    (void) VWS_JSON_AddItem(json_resp, JSON_RESULT_FIELD_CONTENT);
    (void) VWS_JSON_StartArray(json_resp);

    for (cont_id_indx = 0;
         cont_id_indx < content_req_params->param_list.content_id_list.content_id_count;
         cont_id_indx++)
    {
        status = CMDC_CNT_PopulateDetailedContentJSON(json_resp,
                                                      &content_req_params->param_list.content_id_list.content_ids[cont_id_indx],
                                                      error_ctx);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            output_param->result_count = 0U;
            DP_LOG_ERROR(("CMDC_CNT_PopulateDetailedContentJSON Failed with 0x%x status", status));
        }
        else
        {
            output_param->result_count += 1;
        }
    }

    /* End the JSON root array */
    (void) VWS_JSON_EndArray(json_resp);

    DP_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
 *  Function Name : DPA_JSON_GetContentList
 *****************************************************************************/
 /*!
 *  @brief This function will frame JSON response from Input params
 *
 *  @param[IN] request_params : Which has filter values to get appropriate JSON response
 *
 *  @return SYSTEM_STATUS
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_GetContentList(DPA_JSON_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS           status  = DP_API_STATUS_NOT_OK;
    VWS_JSON_Context_t      json_resp = {0};
    CMDC_CONTENT_ERROR_CTX  error_ctx = {{0}};
    CMDC_CONTENT_REQ_PARAMS content_req_params = {0};
    CMDC_CONTENT_OUT_PARAMS output_param = {0};

    DP_DECLARE_FUNCTION("DPA_JSON_GetContentList");
    DP_LOG_FN_ENTRY();

    do {
        /* Validate the parameters */
        if (!IsValidRequest(request_params))
        {
            DP_LOG_ERROR(("IsValidRequest failed"));
            break;
        }

        DP_LOG_INFO1(("%s | %d | %s | %d", request_params->path, request_params->path_length,
                                           request_params->query, request_params->query_length));

        /* Initialise the JSON response */
        if (!SYSTEM_STATUS_IS_OK(status = InitContentJSONResponse(&json_resp, request_params)))
        {
            DP_LOG_ERROR(("InitJSONResponse failed"));
            break;
        }

        /* Check whether request is for contentDetail */
        if (true == IS_CONTENT_DETAIL_REQUEST(request_params))
        {
            DP_LOG_INFO1(("Fetching data for detailed content"));

            /* ULive02401310 - when content_id's are more than one, the path buffer of the
               rest request is insufficient to hold the data, the corresponding fix should be done
               in http_server, the temporary fix is done inside CMDC_CNT_ParseContentIDList */
            if (!SYSTEM_STATUS_IS_OK(status = CMDC_CNT_ParseContentIDList(request_params->path,
                                                                          request_params->path_length,
                                                                          &content_req_params.param_list.content_id_list)))
            {
                DP_LOG_ERROR(("Error parsing '%s' request", request_params->path));
                if (status == DP_API_STATUS_MAX_LIMIT_REACHED)
                {
                    status = DP_API_STATUS_INVALID_PARAMETER;
                    snprintf(error_ctx.error_param, MAX_ERROR_LENGTH, "'%s' parse error - only one content_id allowed", request_params->path);
                }
                else
                {
                    snprintf(error_ctx.error_param, MAX_ERROR_LENGTH, "Error parsing '%s' request", request_params->path);
                }
            }
            /* Validate for region parameter, any other parameter that is inputted is unnecessary */
            else if (!SYSTEM_STATUS_IS_OK(status = CMDC_CNT_ParseCMDCQuery(request_params, &content_req_params, &error_ctx)))
            {
                DP_LOG_ERROR(("CMDC_CNT_ParseCMDCQuery failed with status : %x ", status));
            }
            /* Fetch detailed content information for each contentId~contentInstanceId */
            else if (!SYSTEM_STATUS_IS_OK(status = CMDC_CNT_ProcessContentDetailList(&json_resp,
                                                                                     &content_req_params,
                                                                                     &output_param,
                                                                                     &error_ctx)))
            {
                DP_LOG_ERROR(("CMDC_CNT_ProcessContentDetailList failed with status : 0x%x | %s", status, error_ctx.error_param));
            }
        }
        else
        {
            DP_LOG_INFO1(("Fetching data for basic content"));

            /* Parse the given CMDC query */
            if (!SYSTEM_STATUS_IS_OK(status = CMDC_CNT_ParseCMDCQuery(request_params, &content_req_params, &error_ctx)))
            {
                DP_LOG_ERROR(("CMDC_CNT_ParseCMDCQuery failed with status : %x ", status));
            }
            /* if parsing is successful, get the results for the given query */
            else if (!SYSTEM_STATUS_IS_OK(status = CMDC_CNT_GetContentList(&json_resp,
                                                                           &content_req_params,
                                                                           &output_param,
                                                                           &error_ctx)))
            {
                DP_LOG_ERROR(("CMDC_CNT_GetContentList failed with status : %x | %s", status, error_ctx.error_param));
            }
        }

        /* Terminate the JSON response */
        if (!SYSTEM_STATUS_IS_OK(status = EndContentJSONResponse(&json_resp,
                                                                 output_param.result_count,
                                                                 error_ctx.error_param,
                                                                 status)))
        {
            DP_LOG_ERROR(("EndJSONResponse failed with %x status", status));
            break;
        }
    } while (0);

    DP_LOG_FN_EXIT(status);
    return status;
}

