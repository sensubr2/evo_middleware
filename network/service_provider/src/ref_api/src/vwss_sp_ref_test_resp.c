/*-----------------------------------------------------------------------
*  Copyright (c) 2010       : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
-------------------------------------------------------------------------
*
*  Project Name       : Service Provider REF MEMORY API
*  Task/Module Name   : REF TEST
*  File Name          : vwss_sp_ref_test_resp.c
*  Author             : Sathiyapriya
*  Originated         : 15-Sep-2017
*  Description        : This file provides the interfaces to interact
*                       with the REF TEST API module
*
-------------------------------------------------------------------------*/

/*################################# INCLUDE ##############################*/
/* ANSI Includes */
#include <stdio.h>
#include <stdint.h>
#include <semaphore.h>
#include <string.h>

/* General Includes */
#include "type.h"

/* CMCF Includes */
#include "system_common.h"

#include "vwss_diag.h"
#include "vwss_api_types.h"
#include "vwss_sp.h"
#include "vwss_sp_ref_test.h"
#include "vws_mem.h"
#include "dp_mem.h"

#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif

/*############################ FUNCTION PROTOTYPE #########################*/
static SYSTEM_STATUS GetAllMemoryStatisticsAndFrameJSON(SP_REF_TEST_CONTEXT *ctx);
static SYSTEM_STATUS GetVWSMemoryProfileAndFrameJSON(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetDPMemoryProfileAndFrameJSON(VWS_JSON_Context_t *json_resp);

/*########################### FUNCTION DEFINITION #########################*/

SYSTEM_STATUS VWSS_SP_Ref_Test_ProcessCompTestRequest(SP_REF_TEST_CONTEXT *ctx)
{
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_ERROR;
    int str_operation_ret_status=EOK;
    VWSS_LOG_FN_ENTRY();

    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        ret_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    if((strcmp_s(
                (const char*)ctx->payload_params.test_fw_params.component_name,
                sizeof(ctx->payload_params.test_fw_params.component_name),
                REF_TEST_COMPONENT_CASM,
                &str_operation_ret_status)==EOK)
                && (!str_operation_ret_status))
    {
        ret_status = VWSS_API_STATUS_OK;
        VWSS_LOG_INFO(("testname:%s testdata:%s", ctx->payload_params.test_fw_params.testname, ctx->payload_params.test_fw_params.data));
        CASM_RunTest(ctx->payload_params.test_fw_params.testname,ctx->payload_params.test_fw_params.data);
    }

Exit:
    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS VWSS_SP_Ref_Test_ProcessMemoryProfileRequest(
                                SP_REF_TEST_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();

    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    switch (ctx->profile_type)
    {
        case REF_TEST_ALL_MEMORY_PROFILE:
            status = GetAllMemoryStatisticsAndFrameJSON(ctx);
            break;

        case REF_TEST_VWS_MEMORY_PROFILE:
            status = GetVWSMemoryProfileAndFrameJSON(&ctx->json_resp);
            break;

        case REF_TEST_DP_MEMORY_PROFILE:
            status = GetDPMemoryProfileAndFrameJSON(&ctx->json_resp);
            break;

        default:
            status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
            break;
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetAllMemoryStatisticsAndFrameJSON(SP_REF_TEST_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for memory profile failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status =
            GetVWSMemoryProfileAndFrameJSON(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("GetVWSMemoryProfileAndFrameJSON failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status =
            GetDPMemoryProfileAndFrameJSON(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("GetDPMemoryProfileAndFrameJSON failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject for memory profile failed.."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetVWSMemoryProfileAndFrameJSON(VWS_JSON_Context_t *json_resp)
{
    MEMORY_STATISTICS memory_statistics = {0};
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    VWS_Memory_PrintStats(&memory_statistics);

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp,
                                     JSON_REF_TEST_MEMORY_COMPONENT_VWS)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for VWS mem statistics failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for VWS mem statistics failed.."));
    }
    else
    {
        VWS_Format_Uint32_Property_To_JSON(json_resp,
            JSON_REF_TEST_MEMORY_FREE_SIZE,
            memory_statistics.free_size);

        VWS_Format_Uint32_Property_To_JSON(json_resp,
            JSON_REF_TEST_MEMORY_ALLOCATED_SIZE,
            memory_statistics.allocated_size);

        VWS_Format_Uint32_Property_To_JSON(json_resp,
            JSON_REF_TEST_MEMORY_TOTAL_SIZE,
            memory_statistics.total_size);

        VWS_Format_Uint32_Property_To_JSON(json_resp,
            JSON_REF_TEST_MEMORY_HEADER_SIZE,
            memory_statistics.header_size);

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject for VWS mem statistics failed.."));
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetDPMemoryProfileAndFrameJSON(VWS_JSON_Context_t *json_resp)
{
    MEMORY_STATISTICS memory_statistics = {0};
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    DP_Memory_PrintStats(&memory_statistics);

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp,
                                     JSON_REF_TEST_MEMORY_COMPONENT_DP)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for DP mem statistics failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for DP mem statistics failed.."));
    }
    else
    {
        VWS_Format_Uint32_Property_To_JSON(json_resp,
            JSON_REF_TEST_MEMORY_FREE_SIZE,
            memory_statistics.free_size);

        VWS_Format_Uint32_Property_To_JSON(json_resp,
            JSON_REF_TEST_MEMORY_ALLOCATED_SIZE,
            memory_statistics.allocated_size);

        VWS_Format_Uint32_Property_To_JSON(json_resp,
            JSON_REF_TEST_MEMORY_TOTAL_SIZE,
            memory_statistics.total_size);

        VWS_Format_Uint32_Property_To_JSON(json_resp,
            JSON_REF_TEST_MEMORY_HEADER_SIZE,
            memory_statistics.header_size);

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject for VWS mem statistics failed.."));
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}