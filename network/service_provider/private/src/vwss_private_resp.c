/**********************************************************************
*
* Copyright (c) Cisco Systems Inc. 2016
*
* P R O P R I E T A R Y  &  C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with any other
* associated intellectual property rights are vested in Cisco Systems and may
* not be used except in accordance with the terms of the license that you have
* entered into with Cisco Systems Inc.. Use of this material without an express
* license from Cisco Systems Inc. shall be an infringement of copyright and any
* other intellectual property rights that may be incorporated with this
* material.
*
***********************************************************************
*
*  Project Name                     : Service Provider private interface APIs implementation for IPC specific
*  Task/Module Name                 : SP REF
*  File Name                        : vwss_private_resp.c
*  Author                           : Senthil Madhavan
*  Originated                       : 20-Feb-2018
*
*  Description                      : This file provides the interfaces to interact with the REF IPC specific apis
*
******************************************************************************/


/*################################# INCLUDE ##############################*/
/* General Includes */
#include "type.h"

/* CMCF Includes */
#include "system_common.h"

#include "vwss_diag.h"
#include "vwss_api_types.h"
#include "vwss_sp.h"
#include "vwss_private_api.h"

#include "systemutil_thread.h"

#include "apimhsi.h"
#include "mhsi_internal.h"

/*################################# MACROS ##############################*/
#define MJD_01JAN1970           (40587)  /* Modified Julian Date representation */

/*############################ FUNCTION PROTOTYPE #########################*/
static SYSTEM_STATUS GetCurrentDateAndTimeAndFrameJSON(SP_REF_PRIVATE_CONTEXT *ctx);
static SYSTEM_STATUS GetDateAndTimeAndFrameJSON(VWS_JSON_Context_t *json_resp);
static SYSTEM_STATUS GetDirectoryNamesAndFrameJSON(SP_REF_PRIVATE_CONTEXT *ctx);
static SYSTEM_STATUS GetDirNamesAndFrameJSON(VWS_JSON_Context_t *json_resp);

/*########################### FUNCTION DEFINITION #########################*/

SYSTEM_STATUS VWSS_SP_Ref_Private_ProcessDateAndTimeRequest(SP_REF_PRIVATE_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();

    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    status = GetCurrentDateAndTimeAndFrameJSON(ctx);

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_SP_Ref_Private_ProcessDirectoryNames(SP_REF_PRIVATE_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();

    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    status = GetDirectoryNamesAndFrameJSON(ctx);

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS GetCurrentDateAndTimeAndFrameJSON(SP_REF_PRIVATE_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for date and time fetch failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status =
            GetDateAndTimeAndFrameJSON(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("GetDateAndTimeAndFrameJSON failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject for date and time fetch failed.."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetDateAndTimeAndFrameJSON(VWS_JSON_Context_t *json_resp)
{
    USHORT rtcStatus;
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    NDS_TIME nds_time = {0};
    LONG localOffset = 0;

    VWSS_LOG_FN_ENTRY();

    rtcStatus = APIGetUtcNdsCurrentTime(&nds_time);
    if (rtcStatus == ERROR)
    {
        VWSS_LOG_ERROR(("Invalid APIGetUtcNdsCurrentTime"));
        /* Set default time to avoid error scenarios */
        nds_time.mjd = MJD_01JAN1970;
        nds_time.mutc = 0;
        localOffset = 0;
    }
    else
    {
        VWSS_LOG_INFO(("APIGetUtcNdsCurrentTime Success MJD<%d> seconds<%u> "
                    , nds_time.mjd, nds_time.mutc));

        rtcStatus = APIGetLocalTimeOffsetSeconds(&localOffset);
        if (rtcStatus == ERROR)
        {
            localOffset = 0;
            VWSS_LOG_ERROR(("Invalid APIGetUtcNdsCurrentTime"));
        }
        else
        {
            VWSS_LOG_INFO(("APIGetLocalTimeOffsetSeconds Success local Offset seconds<%u>"
                                , localOffset));
        }
    }

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp,
                                     JSON_REF_PRIVATE_TIME_COMPONENT)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for date and time fetch failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for date and time fetch failed.."));
    }
    else
    {
        VWS_Format_Uint32_Property_To_JSON(json_resp,
            JSON_REF_PRIVATE_TIME_MJD,
            nds_time.mjd);

        VWS_Format_Uint32_Property_To_JSON(json_resp,
            JSON_REF_PRIVATE_TIME_SECONDS,
             nds_time.mutc);

        VWS_Format_Uint32_Property_To_JSON(json_resp,
            JSON_REF_PRIVATE_TIME_LOCAL_OFFSET,
            localOffset);

        VWSS_LOG_ERROR(("VWS_JSON_StartObject Success MJD<%d> seconds<%u> Offset<%u>"
                    , nds_time.mjd, nds_time.mutc, localOffset ));

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject for date and time fetch failed.."));
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetDirectoryNamesAndFrameJSON(SP_REF_PRIVATE_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for directory names fetch failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status =
            GetDirNamesAndFrameJSON(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("GetDirNamesAndFrameJSON failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject for directory names fetch failed.."));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetDirNamesAndFrameJSON(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    char dir_db_name[MHSI_MAX_FILE_NAME_LENGTH] = {0};
    char rmd_dir_db[MHSI_MAX_FILE_NAME_LENGTH] = {0};

    VWSS_LOG_FN_ENTRY();

    MHSI_API_GetActiveDirectoryName(dir_db_name);
    RMD_GetActiveDirectory (rmd_dir_db);

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp,
                                     JSON_REF_PRIVATE_DIR_NAMES_COMPONENT)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem for directory names fetch failed.."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject for directory names fetch failed.."));
    }
    else
    {
        VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_PRIVATE_DIR_DB,
            dir_db_name);

        VWS_Format_String_Property_To_JSON(json_resp,
            JSON_REF_PRIVATE_RMD_ENC_DIR_DB,
             rmd_dir_db);

        VWSS_LOG_INFO(("VWS_JSON_StartObject Success dir_db_name<%s> rmd_dir_db<%s>",
                    dir_db_name, rmd_dir_db));

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject for directory names fetch failed.."));
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

