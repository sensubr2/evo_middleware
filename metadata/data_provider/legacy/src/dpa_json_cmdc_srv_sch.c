
/*****************************************************************************
*  Copyright (c) 2015       : NDS/CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS/CISCO Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name              : Data Provider Service Query
*  Task/Module Name     : DP service query
*  File Name                   : dpa_json_cmdc_schedule.c
*  Author                       : Sourav Dutta
*  Originated                   : 25-April-2015
*
*  Description         : This file handles cmdc/services/schedule request and provide
*                                response in JSON format.
*
******************************************************************************/
#include "type.h"
#include "apitype.h"
#include "system_common.h"

#include "device.h"
#include "locator.h"
#include "xtvtypes.h"
#include "apisienq.h"
#include "apisvm.h"
#include "service_common.h"
#include "sdbm_ex.h"

/* Threadpool Includes */
#include "threadpool_api.h"

#include "vws_json.h"
#include "dp_log.h"
#include "dp_api.h"
#include "dp_cfg.h"
#include "dpa_json.h"
#include "dpa_json_cmdc.h"
#include "dpa_json_common.h"

SYSTEM_STATUS CMDC_SCH_GetContent(DPA_SERVICE_CONTEXT *ctx,SERVICE_REF srv_ref)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    CMDC_EVENT_TIME_PERIOD window_time = {0};
    uint32_t res_count = dp_legacy_generic_config.default_service_res_count;

    DP_DECLARE_FUNCTION("CMDCSchedule_GetContent");
    DP_LOG_FN_ENTRY()
    DP_LOG_INFO1(("For Service [%d | %d | %d]", srv_ref.original_network_id, srv_ref.transport_stream_id,srv_ref.service_id))

    if(ctx)
    {
        if(ctx->request_params->path)
        {
            status = CMDC_SCH_GetWindow(ctx->request_params->path,&window_time);
            DP_LOG_INFO1(("Schedule window [%ld | %ld]", window_time.window_start_time, window_time.window_end_time))
        }
        else
        {
            ctx->status = status = DP_API_STATUS_NOT_OK;
        }

        if (status == DP_API_STATUS_OK)
        {
            uint32_t skip_index = 0U;

            status |= CMDC_SRV_CheckJSONError(VWS_JSON_AddItem(&ctx->json_resp, JSON_FIELD_CONTENTS));

            status |= CMDC_SRV_CheckJSONError(VWS_JSON_StartArray(&ctx->json_resp));

            status |= CMDC_CNT_GetContentListForGridWindow(&ctx->json_resp,
                                                          &srv_ref,
                                                          window_time.window_start_time,
                                                          window_time.window_end_time,
                                                          &res_count,
                                                          &skip_index);

            status |= CMDC_SRV_CheckJSONError(VWS_JSON_EndArray(&ctx->json_resp));
            status |= CMDC_SRV_CheckJSONError(VWS_JSON_EndObject(&ctx->json_resp));
        }
    }
    else
    {
        DP_LOG_ERROR(("Inalid Argument : Failed"))
        status = DP_API_STATUS_NOT_OK;
    }

    DP_LOG_FN_EXIT(status)
    return status;
}

SYSTEM_STATUS CMDC_SCH_GetWindow(UBYTE *path,CMDC_EVENT_TIME_PERIOD *window_time)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    const UBYTE *window_parameters = NULL;
    ul64_t event_window_start = 0;
    ul64_t event_window_end = 0;

    DP_DECLARE_FUNCTION("CMDCSchedule_GetWindow");
    DP_LOG_FN_ENTRY()

    if(path == NULL || window_time == NULL)
    {
        DP_LOG_ERROR(("Inalid Argument : Failed"))
        status = DP_API_STATUS_NOT_OK;
    }
    else
    {

        window_parameters = path + DPA_JSON_REQUEST_PATH_EVENT_LEN;

        if(sscanf((char *)window_parameters, "%llu~%llu", &event_window_start, &event_window_end) == 2) {
            window_time->window_start_time = (ULONG)(event_window_start/1000U);
            window_time->window_end_time = (ULONG)(event_window_end/1000U);
            DP_LOG_INFO1(("Schedule window [%ld | %ld]", window_time->window_start_time, window_time->window_end_time))
        }
        else
        {
           DP_LOG_ERROR(("Unknow Schedule window [%ld | %ld]", event_window_start, event_window_end))
           status = DP_API_STATUS_NOT_OK;
        }
    }


    DP_LOG_FN_EXIT(status)
    return status;
}

