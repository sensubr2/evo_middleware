/******************************************************************************
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Cloud sync
*  Task/Module Name    : cloud sync
*  File Name           : linear_booking_lps.c
*  Author              : Megha G
*  Originated          : 16th dec 2018
*
*  Description         : This file provides the implementation of functions related to
*                       interaction with LPS microservice running in cloud.
******************************************************************************/

/* standard library includes */
#include <stdint.h>
#include <time.h>

#include "diag_log.h"
#include "threadpool_api.h"
#include "systemutil_json.h"
#include "systemutil_ctx.h"
#include "apicagen.h"
#include "apitype.h"
#include "apirtc.h"

#include "ucos.h"
#include "rtc.h"

#include "safe_lib.h"

#include "dp_db_planner.h"

#include "dpp_service_api.h"
#include "locator.h"
#include "content_util.h"
#include "common_utils.h"

#include "vwss_util.h"
#include "vws_json.h"
#include "dp_db_planner.h"
#include "cloudsync.h"
#include "http_api.h"
#include "http_api_async.h"
#include "httpclient.h"
#include "nwm.h"
#include "cloud_sync.h"
#include "xtv1_037.h"
#include "lpsapi_common.h"
#include "dpp_pvr_api.h"
#include "linear_booking_lps.h"

#define LPS_BOOKING_PREFIX "lps/v1/dthBookings/"

#define MAX_DEVICE_ID_LENGTH    128
#define HEX_BYTE_STRING_LEN     2


/******************************STATIC FUNCTIONS***********************************************/

static SYSTEM_STATUS MapBookingStatusToString (ULONG booking_status, ULONG content_status, char *status_string);
static SYSTEMUTIL_JSON_Item FormLPSBookingStatus(LINEAR_BOOKING_DB_PROPS_VALUES* db_props, SYSTEMUTIL_CTX_Context ctx);
static STATUS ConvertDurationtoISO8601(ULONG dur,UBYTE *isotime);
static STATUS ConvertTimetoISO8601(NDS_TIME *nds_time,UBYTE *isotime);
static SYSTEMUTIL_JSON_Item FormLPSEventStartTime(LINEAR_BOOKING_DB_PROPS_VALUES* db_props, SYSTEMUTIL_CTX_Context ctx);
static SYSTEMUTIL_JSON_Item FormLPSEventDuration(LINEAR_BOOKING_DB_PROPS_VALUES* db_props, SYSTEMUTIL_CTX_Context ctx);
static SYSTEMUTIL_JSON_Item FormLPSRecordReason(LINEAR_BOOKING_DB_PROPS_VALUES* db_props, SYSTEMUTIL_CTX_Context ctx);
static SYSTEMUTIL_JSON_Item FormLPSLastModifiedTime(LINEAR_BOOKING_DB_PROPS_VALUES* db_props, SYSTEMUTIL_CTX_Context ctx);
static SYSTEMUTIL_JSON_Item FormLPSRecordDuration(LINEAR_BOOKING_DB_PROPS_VALUES* db_props, SYSTEMUTIL_CTX_Context ctx);
static SYSTEMUTIL_JSON_Item FormLPSRecordStartTime(LINEAR_BOOKING_DB_PROPS_VALUES* db_props, SYSTEMUTIL_CTX_Context ctx);
static SYSTEMUTIL_JSON_Item FormLPSGroupType(LINEAR_BOOKING_DB_PROPS_VALUES* db_props, SYSTEMUTIL_CTX_Context ctx);
static SYSTEMUTIL_JSON_Item FormLPSSignUpID(LINEAR_BOOKING_DB_PROPS_VALUES* db_props, SYSTEMUTIL_CTX_Context ctx);
static SYSTEM_STATUS MapBookingTypeToGroupTypeString (uint32_t booking_type, char *group_type_string);
static BOOLEAN IsSeriesBookingRequest(uint32_t booking_type);
static STATUS GetCaChipId(char *ca_chip_id, UBYTE *ca_chip_id_length, char *check_digit);
static SYSTEMUTIL_JSON_Item CreateBulkDeletePayloadForPrograms(
                                                SYSTEMUTIL_CTX_Context   ctx,
                                                DP_PVR_PLANNER_DELETE_TABLE_PROPS *planner_pgm_list,
                                                ULONG del_pgm_count);

static SYSTEMUTIL_JSON_Item CreateBulkDeletePayloadForSeries(
                                            SYSTEMUTIL_CTX_Context   ctx,
                                            DP_PVR_SIGNUP_DELETE_TABLE_PROPS *signup_list, ULONG del_signup_count);

SYSTEMUTIL_JSON_Item LINEAR_BOOKING_LPS_FormRequest(
                            LINEAR_BOOKING_DB_PROPS_VALUES* db_props, SYSTEMUTIL_CTX_Context ctx, bool shadow_flag, bool create_recurrence_flag)
{

    SYSTEMUTIL_JSON_Item     payload = NULL;
    SYSTEMUTIL_JSON_Item     item = NULL;
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;
    uint8_t booking_status[CLOUDSYNC_STRING_LENGTH_32B] = {0};
    int cmp_status = 0;
    CU_DEVICE_CONTENT_REF device_content_ref = {0};
    uint8_t content_identifier[CLOUDSYNC_STRING_LENGTH_128B] = {'\0'};
    char booking_md5_digest[LINEAR_BOOKING_MD5DIGEST_LEN] = {0};

    DIAG_DECLARE_FUNCTION("LINEAR_BOOKING_LPS_FormRequest");

    payload = SYSTEMUTIL_JSON_Item_CreateObject(ctx);

    if(payload != NULL)
    {
        do
        {
            device_content_ref.program_id = db_props->prog_id;
            device_content_ref.device_id = (char *)"me";

            if(OK == (CU_CreateContentIdentifier(CU_CONTENT_SOURCE_DEVICE,
                            CU_CONTENT_TYPE_PVR, &device_content_ref, (UBYTE *)content_identifier,
                            MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN)))
            {
                item = SYSTEMUTIL_JSON_Item_CreateString((char*)content_identifier, ctx);
            }
            if(item == NULL)
            {
                DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Forming LPS DTH booking ID has failed "));
                break;
            }

            if(!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_JSON_Object_AddItem(payload,"dthBookingId",item)))
            {
                SYSTEMUTIL_JSON_Item_Delete(item);
            }

            item = SYSTEMUTIL_JSON_Item_CreateString("EVENT", ctx);

            if(item == NULL)
            {
                DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Forming LPS DTH booking Type has failed "));
                break;
            }

            if(!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_JSON_Object_AddItem(payload,"bookingType",item)))
            {
                SYSTEMUTIL_JSON_Item_Delete(item);
            }


            item = FormLPSBookingStatus(db_props, ctx);

            if(item == NULL)
            {
                DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Forming LPS DTH booking Status has failed "));
                break;
            }
            if(!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_JSON_Object_AddItem(payload,"state", item)))
            {
                SYSTEMUTIL_JSON_Item_Delete(item);
            }


            item = FormLPSEventStartTime(db_props, ctx);

            if(item == NULL)
            {
                DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Forming LPS Event start time has failed "));
                break;
            }
            if(!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_JSON_Object_AddItem(payload, "eventStartTime", item)))
            {
                SYSTEMUTIL_JSON_Item_Delete(item);
            }


            item = FormLPSEventDuration(db_props, ctx);

            if(item == NULL)
            {
                DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Forming LPS Event Duration has failed "));
                break;
            }
            if(!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_JSON_Object_AddItem(payload, "eventDuration", item)))
            {
                SYSTEMUTIL_JSON_Item_Delete(item);
            }


            item = SYSTEMUTIL_JSON_Item_CreateString((const char *)db_props->service_key, ctx);
            if(item == NULL)
            {
                DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Forming LPS Service key has failed "));
                break;
            }
            if(!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_JSON_Object_AddItem(payload, "Channel", item)))
            {
                SYSTEMUTIL_JSON_Item_Delete(item);
            }


            item = FormLPSLastModifiedTime(db_props, ctx);
            if(item == NULL)
            {
                DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Forming LPS last modified time has failed "));
                break;
            }
            if(!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_JSON_Object_AddItem(payload, "lastModified", item)))
            {
                SYSTEMUTIL_JSON_Item_Delete(item);
            }

            item = FormLPSRecordReason(db_props, ctx);
            if(item == NULL)
            {
                DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Forming LPS recording reason has failed "));
                break;
            }

            if(!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_JSON_Object_AddItem(payload, "failureReason", item)))
            {
                SYSTEMUTIL_JSON_Item_Delete(item);
            }


            item = SYSTEMUTIL_JSON_Item_CreateBool((db_props->content_status == DBP_CONTENT_STATUS_ALL)? false : true,
                                                    ctx);

            if(item == NULL)
            {
                DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Forming LPS Partial paramter has failed "));
                break;
            }

            if(!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_JSON_Object_AddItem(payload,"partial",item)))
            {
                SYSTEMUTIL_JSON_Item_Delete(item);
            }


            /*record start time and duration to be filled only when the record has begun*/
            MapBookingStatusToString(db_props->booking_status, db_props->content_status, (char*)booking_status);

            if((EOK == strcmp_s(booking_status, CLOUDSYNC_STRING_LENGTH_32B, "BOOKED", &cmp_status))
                && (cmp_status != 0))
            {

                item = FormLPSRecordStartTime(db_props, ctx);
                if(item == NULL)
                {
                    DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Forming LPS Recording start time has failed "));
                    break;
                }
                if(!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_JSON_Object_AddItem(payload, "recordingStartTime", item)))
                {
                    SYSTEMUTIL_JSON_Item_Delete(item);
                }


                item = FormLPSRecordDuration(db_props, ctx);

                if(item == NULL)
                {
                    DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Forming LPS Record Duration has failed "));
                    break;
                }
                if(!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_JSON_Object_AddItem(payload, "recordingDuration", item)))
                {
                    SYSTEMUTIL_JSON_Item_Delete(item);
                }
            }

            if(IsSeriesBookingRequest((uint32_t)db_props->booking_type))
            {
                item = FormLPSGroupType(db_props, ctx);
                if(item == NULL)
                {
                    DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Forming LPS Group Type has failed "));
                    break;
                }
                if(!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_JSON_Object_AddItem(payload, "groupType", item)))
                {
                    SYSTEMUTIL_JSON_Item_Delete(item);
                }

                item = FormLPSSignUpID(db_props, ctx);
                if(item == NULL)
                {
                    DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Forming LPS SignupID has failed "));
                    break;
                }
                if(!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_JSON_Object_AddItem(payload, "signupId", item)))
                {
                    SYSTEMUTIL_JSON_Item_Delete(item);
                }

                DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("create_recurrence_flag:%u",create_recurrence_flag));

                /* based on "createRecurrence" field, cloud takes decision whether to create recurrence or not */
                item = SYSTEMUTIL_JSON_Item_CreateBool(create_recurrence_flag, ctx);
                if(item == NULL)
                {
                    DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Forming LPS create recurrence flag failed "));
                    break;
                }
                if(!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_JSON_Object_AddItem(payload, "createRecurrence", item)))
                {
                    SYSTEMUTIL_JSON_Item_Delete(item);
                }
            }

            /* calculate md5 before sending LPS request and update into payload */
            if(SYSTEM_STATUS_OK == LINEAR_BOOKING_CalculateMD5(db_props, booking_md5_digest))
            {
                item = SYSTEMUTIL_JSON_Item_CreateString((char*)booking_md5_digest, ctx);
                if(item == NULL)
                {
                    DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Forming LPS md5 failed "));
                    break;
                }

                if(!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_JSON_Object_AddItem(payload, "md5", item)))
                {
                    SYSTEMUTIL_JSON_Item_Delete(item);
                }
                else if(!SYSTEM_STATUS_IS_OK(status = LINEAR_BOOKING_SetLocalPlannerSyncMD5(
                                                        db_props->prog_id,
                                                        (unsigned char*)booking_md5_digest,
                                                        LINEAR_BOOKING_MD5DIGEST_LEN)))
                {
                    DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("setting md5 failed status:0x%x", status));
                    break;
                }
            }

#ifdef ENABLE_SYNC_LOCAL_PLANNER_TO_CLOUD_WITH_SHADOW
            DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("Forming LPS Shadow:%u",shadow_flag));

            item = SYSTEMUTIL_JSON_Item_CreateBool(shadow_flag, ctx);
            if(item == NULL)
            {
                DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Forming LPS Shadow paramter has failed "));
                break;
            }
            if(!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_JSON_Object_AddItem(payload, "shadow", item)))
            {
                SYSTEMUTIL_JSON_Item_Delete(item);
            }
#endif
            return payload;

        }while(0);
    }

    if(payload != NULL)
    {
        SYSTEMUTIL_JSON_Item_Delete(payload);
    }

    return NULL;
}



SYSTEM_STATUS LINEAR_BOOKING_LPS_GetSyncPath(ULONG prog_id, uint8_t* path, uint32_t path_size)
{
    uint8_t encoded_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = "";
    CU_DEVICE_CONTENT_REF device_content_ref = {0};
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    uint8_t content_identifier[CLOUDSYNC_STRING_LENGTH_128B] = {'\0'};

    DIAG_DECLARE_FUNCTION("LINEAR_BOOKING_LPS_GetSyncPath");

    if(prog_id != 0)
    {
        device_content_ref.program_id = prog_id;
        device_content_ref.device_id = (char *)"me";

        if(OK == (CU_CreateContentIdentifier(CU_CONTENT_SOURCE_DEVICE,
                            CU_CONTENT_TYPE_PVR, &device_content_ref, (UBYTE *)content_identifier,
                            MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN)))
        {
            if(!SYSTEM_STATUS_IS_OK(VWS_JSON_URI_Encode((char*)content_identifier,
                                                                MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
                                                                (char*)encoded_str)))
            {
                DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("VWS_JSON_URI_Encode failed"));
            }
        }
    }
    /* incase of delete/cancel series, we dont need content identifier as part of path as it has its own payload.
       in this case(delete/cancel, user can send content_identifier as null*/
    if((path != NULL) && (path_size != 0))
    {
        snprintf((char*)path, path_size, "%s%s", LPS_BOOKING_PREFIX, encoded_str);
        status = SYSTEM_STATUS_OK;
    }

    return status;
}

SYSTEM_STATUS LINEAR_BOOKING_ParseAsyncBookingResponse(
                                        uint8_t *http_response_buffer,
                                        SYSTEMUTIL_CTX_Context sysutil_ctx,
                                        LINEAR_BOOKING_LPS_ASYNC_RESPONSE_INFO* lps_resp_data)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    SYSTEMUTIL_JSON_Item json_root = NULL;
    SYSTEMUTIL_JSON_Item item_node = NULL;

    DIAG_DECLARE_FUNCTION("LINEAR_BOOKING_ParseAsyncBookingResponse");
    DIAG_LOG_FN_ENTRY();

    if( (NULL == http_response_buffer) || (NULL == lps_resp_data) ||
        (NULL == sysutil_ctx))
    {
        status = SYSTEM_STATUS_INVALID_PARAMETER;
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id,("Invalid param passed"));
    }
    if(NULL == (json_root = SYSTEMUTIL_JSON_Parse((const char *)http_response_buffer, sysutil_ctx)))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id,("Parsing data failed for DELETE"));
    }
    else if(NULL != (item_node = SYSTEMUTIL_JSON_Object_GetItem(json_root,"estTime")))
    {
        lps_resp_data->time_to_sync_complete = SYSTEMUTIL_JSON_Item_GetUInt32(item_node);
    }
    else
    {
        status = SYSTEM_STATUS_OK;
    }

    /* free all the memory alloacted as part of JSON tree here itself
       as all the required details are stored in given structure */
    if(NULL != json_root)
    {
        SYSTEMUTIL_JSON_Item_Delete(json_root);
    }

    DIAG_LOG_FN_EXIT(cloud_sync_diag_segment_id,status);
    return status;
}

SYSTEMUTIL_JSON_Item LINEAR_BOOKING_LPS_CreateBulkDeletePayload(
                                            DP_PVR_PLANNER_DELETE_TABLE_PROPS *planner_pgm_list,
                                            ULONG del_pgm_count,
                                            DP_PVR_SIGNUP_DELETE_TABLE_PROPS *signup_list,
                                            ULONG del_signup_count)
{
    SYSTEMUTIL_JSON_Item     payload = NULL;
    SYSTEMUTIL_JSON_Item     item = NULL;
    SYSTEMUTIL_JSON_Item     action_array = NULL;
    SYSTEMUTIL_JSON_Item     items_array = NULL;
    SYSTEMUTIL_JSON_Item     action_object = NULL;
    SYSTEMUTIL_JSON_Item     signup_array = NULL;
    SYSTEMUTIL_CTX_Context   ctx = NULL;
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("LINEAR_BOOKING_LPS_CreateBulkDeletePayload");
    DIAG_LOG_FN_ENTRY();

    do
    {
        if( ((del_pgm_count == 0) && (del_signup_count == 0)) ||
            ((NULL == planner_pgm_list) && (NULL == signup_list)))
        {
            DIAG_LOG_WARN(cloud_sync_diag_segment_id, ("no content in deleted table for planner & signup"));
            status = SYSTEM_STATUS_INVALID_PARAMETER;
            break;
        }

        ctx = CLOUD_SYNC_GetContext();

        payload = SYSTEMUTIL_JSON_Item_CreateObject(ctx);

        if(payload == NULL)
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("failed to create action_array"));
            break;
        }
        action_array = SYSTEMUTIL_JSON_Item_CreateArray(ctx);
        if(action_array == NULL)
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id,("failed to create action_array"));
            break;
        }

        action_object = SYSTEMUTIL_JSON_Item_CreateObject(ctx);
        if(action_object == NULL)
        {
            SYSTEMUTIL_JSON_Item_Delete(action_array);
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id,("failed to create Object"));
            break;
        }

        item = SYSTEMUTIL_JSON_Item_CreateString("DELETE", ctx);
        if(item == NULL)
        {
            SYSTEMUTIL_JSON_Item_Delete(action_array);
            SYSTEMUTIL_JSON_Item_Delete(action_object);
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id,("failed to create string DELETE "));
            break;
        }

        /* add items into action object */
        if(!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_JSON_Object_AddItem(action_object,"action",item)))
        {
            SYSTEMUTIL_JSON_Item_Delete(action_array);
            SYSTEMUTIL_JSON_Item_Delete(action_object);
            SYSTEMUTIL_JSON_Item_Delete(item);
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("failed to add action item"));
        }

        /* check is any program present or not */
        if(del_pgm_count != 0)
        {
            items_array = CreateBulkDeletePayloadForPrograms(ctx, planner_pgm_list, del_pgm_count);

            if(items_array != NULL)
            {
                if(!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_JSON_Object_AddItem(action_object,"items",items_array)))
                {
                    SYSTEMUTIL_JSON_Item_Delete(action_array);
                    SYSTEMUTIL_JSON_Item_Delete(action_object);
                    SYSTEMUTIL_JSON_Item_Delete(items_array);
                }
            }
        }

        /* check is any signup items are present or not */
        if(del_signup_count != 0)
        {
            /* for signup JSON array */
            signup_array = CreateBulkDeletePayloadForSeries(ctx, signup_list, del_signup_count);

            if(signup_array != NULL)
            {
                /* insert signup JSON array into action object */
                if(!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_JSON_Object_AddItem(action_object,"groups",signup_array)))
                {
                    SYSTEMUTIL_JSON_Item_Delete(action_array);
                    SYSTEMUTIL_JSON_Item_Delete(action_object);
                    SYSTEMUTIL_JSON_Item_Delete(signup_array);
                }
            }
        }

        /* add objects into array */
        SYSTEMUTIL_JSON_Array_AddItem(action_array, action_object);

        if(!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_JSON_Object_AddItem(payload,"actions",action_array)))
        {
            SYSTEMUTIL_JSON_Item_Delete(action_array);
            break;
        }

        return payload;

    }while(0);

    if(payload != NULL)
    {
        SYSTEMUTIL_JSON_Item_Delete(payload);
        payload = NULL;
    }

    return NULL;
}

SYSTEMUTIL_JSON_Item LINEAR_BOOKING_CreateBulkAsyncBookingPayload(
                                            DP_PVR_PLANNER_DELETE_TABLE_PROPS *planner_pgm_list,
                                            ULONG pgm_list_count)
{
    SYSTEMUTIL_JSON_Item     payload = NULL;
    SYSTEMUTIL_JSON_Item     item = NULL;
    SYSTEMUTIL_JSON_Item     action_array = NULL;
    SYSTEMUTIL_JSON_Item     booking_array = NULL;
    SYSTEMUTIL_JSON_Item     action_object = NULL;
    SYSTEMUTIL_CTX_Context   ctx = NULL;
    SYSTEMUTIL_JSON_Item    booking_object = NULL;
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    USHORT loop_index = 0;


    DIAG_DECLARE_FUNCTION("LINEAR_BOOKING_CreateBulkAsyncBookingPayload");
    DIAG_LOG_FN_ENTRY();

    do
    {
        if((planner_pgm_list == NULL) || (pgm_list_count == 0))
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("invalid param passed planner_pgm_list:0x%x pgm_list_count:%u",
                                                                    planner_pgm_list,
                                                                    pgm_list_count));
            status = SYSTEM_STATUS_INVALID_PARAMETER;
            break;
        }

        ctx = CLOUD_SYNC_GetContext();

        payload = SYSTEMUTIL_JSON_Item_CreateObject(ctx);

        if(payload == NULL)
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("failed to create action_array"));
            break;
        }
        action_array = SYSTEMUTIL_JSON_Item_CreateArray(ctx);
        if(action_array == NULL)
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id,("failed to create action_array"));
            break;
        }

        action_object = SYSTEMUTIL_JSON_Item_CreateObject(ctx);
        if(action_object == NULL)
        {
            SYSTEMUTIL_JSON_Item_Delete(action_array);
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id,("failed to create Object"));
            break;
        }

        item = SYSTEMUTIL_JSON_Item_CreateString("PUT", ctx);
        if(item == NULL)
        {
            SYSTEMUTIL_JSON_Item_Delete(action_array);
            SYSTEMUTIL_JSON_Item_Delete(action_object);
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id,("failed to create string DELETE "));
            break;
        }

        /* add items into action object */
        if(!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_JSON_Object_AddItem(action_object, "action", item)))
        {
            SYSTEMUTIL_JSON_Item_Delete(action_array);
            SYSTEMUTIL_JSON_Item_Delete(action_object);
            SYSTEMUTIL_JSON_Item_Delete(item);
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("failed to add action item"));
            break;
        }

        booking_array = SYSTEMUTIL_JSON_Item_CreateArray(ctx);

        for(loop_index = 0; loop_index < pgm_list_count; ++loop_index)
        {
            booking_object = LINEAR_BOOKING_GetBookingPayloadObject(planner_pgm_list[loop_index].program_id);

            if(NULL != booking_object)
            {
                /* add objects into array */
                SYSTEMUTIL_JSON_Array_AddItem(booking_array, booking_object);
            }
            else
            {
                DIAG_LOG_ERROR(cloud_sync_diag_segment_id,
                                    ("booking_object is NULL for program_id:%u", planner_pgm_list[loop_index].program_id));
            }
        }

        if(!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_JSON_Object_AddItem(action_object, "bookings", booking_array)))
        {
            SYSTEMUTIL_JSON_Item_Delete(action_array);
            SYSTEMUTIL_JSON_Item_Delete(action_object);
            SYSTEMUTIL_JSON_Item_Delete(booking_array);
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("failed to add bookings item"));
            break;
        }

        /* add objects into array */
        SYSTEMUTIL_JSON_Array_AddItem(action_array, action_object);

        if(!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_JSON_Object_AddItem(payload, "actions", action_array)))
        {
            SYSTEMUTIL_JSON_Item_Delete(action_array);
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("failed to add actions item"));
            break;
        }

        DIAG_LOG_FN_EXIT(cloud_sync_diag_segment_id, SYSTEM_STATUS_OK);
        return payload;

    }while(0);

    if(payload != NULL)
    {
        SYSTEMUTIL_JSON_Item_Delete(payload);
        payload = NULL;
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("failed to create Bulk Async Booking payload"));
    }

    DIAG_LOG_FN_EXIT(cloud_sync_diag_segment_id, SYSTEM_STATUS_NOT_OK);
    return NULL;
}


static SYSTEM_STATUS MapBookingStatusToString (ULONG booking_status, ULONG content_status, char *status_string)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;

    DIAG_DECLARE_FUNCTION("MapBookingStatusToString");

    switch(booking_status)
    {
        case DBP_BOOKING_STATUS_BOOKED:
            if(content_status == DBP_CONTENT_STATUS_NO_CONTENT)
            {
                strcpy_s(status_string, CLOUDSYNC_STRING_LENGTH_32B, "BOOKED");
            }
            else if((content_status == DBP_CONTENT_STATUS_ALL)
                ||(content_status == DBP_CONTENT_STATUS_PARTIAL))
            {
                strcpy_s(status_string, CLOUDSYNC_STRING_LENGTH_32B, "RECORDED");
            }
            break;

        case DBP_BOOKING_STATUS_STARTING:
        case DBP_BOOKING_STATUS_IN_PROGRESS :
        case DBP_BOOKING_STATUS_ENDING :
            if((content_status == DBP_CONTENT_STATUS_ALL)
                || (content_status == DBP_CONTENT_STATUS_NO_CONTENT)
                ||(content_status == DBP_CONTENT_STATUS_PARTIAL))
            {
                strcpy_s(status_string, CLOUDSYNC_STRING_LENGTH_32B, "RECORDING");
            }
            break;

        case DBP_BOOKING_STATUS_ENDED:
            if((content_status == DBP_CONTENT_STATUS_ALL)
                ||(content_status == DBP_CONTENT_STATUS_PARTIAL))
            {
                strcpy_s(status_string, CLOUDSYNC_STRING_LENGTH_32B, "RECORDED");
            }
            else if(content_status == DBP_CONTENT_STATUS_NO_CONTENT)
            {
                strcpy_s(status_string, CLOUDSYNC_STRING_LENGTH_32B, "FAILED");
            }
            break;

        case DBP_BOOKING_STATUS_SUSPENDED:
            strcpy_s(status_string, CLOUDSYNC_STRING_LENGTH_32B, "FAILED");
            break;

        default:
            status = SYSTEM_STATUS_NOT_OK;
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Unknown Booking Status"));
            break;
    }

    DIAG_LOG_FN_EXIT(cloud_sync_diag_segment_id, status);

    return status;

}

static SYSTEMUTIL_JSON_Item FormLPSBookingStatus(LINEAR_BOOKING_DB_PROPS_VALUES* db_props, SYSTEMUTIL_CTX_Context ctx)
{
    SYSTEMUTIL_JSON_Item     item = NULL;
    uint8_t booking_status[CLOUDSYNC_STRING_LENGTH_32B] = {0};

    DIAG_DECLARE_FUNCTION("FormLPSBookingStatus");

    if((MapBookingStatusToString(db_props->booking_status, db_props->content_status, (char*)booking_status)) != SYSTEM_STATUS_OK)
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("MapBookingStatusToString Failed"));
    }
    else
    {
        item = SYSTEMUTIL_JSON_Item_CreateString((char*)booking_status, ctx);

        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("LPS DTH Booking status is:[%s]", booking_status));
    }

    return item;
}


static BOOLEAN IsSeriesBookingRequest(uint32_t booking_type)
{
    BOOLEAN is_series_booking_req = FALSE;

    if (booking_type & DBP_BOOKING_TYPE_SERIES)
    {
        is_series_booking_req = TRUE;
    }

    return is_series_booking_req;
}

static SYSTEM_STATUS MapBookingTypeToGroupTypeString (uint32_t booking_type, char *group_type_string)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;

    DIAG_DECLARE_FUNCTION("MapBookingTypeToGroupTypeString");

    if (booking_type & DBP_BOOKING_TYPE_SERIES)
    {
        strcpy_s(group_type_string, CLOUDSYNC_STRING_LENGTH_32B, "SHOW");
    }
    else
    {
        status = SYSTEM_STATUS_NOT_OK;
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Mapping Group type failed since booking type should have been series"));
    }

    DIAG_LOG_FN_EXIT(cloud_sync_diag_segment_id, status);

    return status;

}


static SYSTEMUTIL_JSON_Item FormLPSSignUpID(LINEAR_BOOKING_DB_PROPS_VALUES* db_props, SYSTEMUTIL_CTX_Context ctx)
{
    char device_id[MAX_DEVICE_ID_LENGTH] = {0};
    uint8_t signup_id[CLOUDSYNC_STRING_LENGTH_64B] = {0};
    SYSTEMUTIL_JSON_Item     item = NULL;
    UBYTE chip_id_length = MAX_DEVICE_ID_LENGTH;
    char check_digit;

    DIAG_DECLARE_FUNCTION("FormLPSSignUpID");


    if(OK != GetCaChipId(device_id, &chip_id_length, &check_digit))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, (" Getting STB CHIP ID failed"));
    }
    else
    {
        if(db_props->signup_hdl != 0)
        {
            snprintf((char*)signup_id, CLOUDSYNC_STRING_LENGTH_64B,"%lu-%s", db_props->signup_hdl, device_id);
            /* Signup ID will be formed as  - signupid~deviceid */
            item = SYSTEMUTIL_JSON_Item_CreateString((char*)signup_id, ctx);
        }
        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("LPS DTH Booking id is:[%s]", signup_id));
    }

    return item;
}

static SYSTEMUTIL_JSON_Item FormLPSGroupType(LINEAR_BOOKING_DB_PROPS_VALUES* db_props, SYSTEMUTIL_CTX_Context ctx)
{
    SYSTEMUTIL_JSON_Item     item = NULL;
    uint8_t group_type[CLOUDSYNC_STRING_LENGTH_32B] = {0};

    DIAG_DECLARE_FUNCTION("FormLPSGroupType");

    if((MapBookingTypeToGroupTypeString((uint32_t)db_props->booking_type, (char*)group_type)) != SYSTEM_STATUS_OK)
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("MapBookingTypeToGroupTypeString Failed"));
    }
    else
    {
        item = SYSTEMUTIL_JSON_Item_CreateString((char*)group_type, ctx);

        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("LPS DTH group type is:[%s]", group_type));
    }

    return item;
}


static STATUS ConvertDurationtoISO8601(ULONG dur,UBYTE *isotime)
{
    STATUS status = NOT_OK;
    ULONG min = 0;
    ULONG sec = 0;
    ULONG hour = 0;
    ULONG days = 0;

    dur = dur / 1000; /*convert milisec to seconds*/
    sec = dur % SECONDS_PER_MINUTE;
    min = dur / SECONDS_PER_MINUTE;
    min = min % MINUTES_PER_HOUR;
    hour = dur / SECONDS_PER_HOUR;
    days = hour / HOURS_PER_DAY;
    hour = hour % HOURS_PER_DAY;

    if(isotime)
    {
        if(days)
        {
            snprintf((char *)isotime, CLOUDSYNC_STRING_LENGTH_32B, "P%uDT%uH%uM%uS",days,hour,min,sec);
        }
        else
        {
            snprintf((char *)isotime, CLOUDSYNC_STRING_LENGTH_32B, "PT%uH%uM%uS",hour,min,sec);
        }
        status = OK;
    }
    return status;
}

static STATUS ConvertTimetoISO8601(NDS_TIME *nds_time,UBYTE *isotime)
{
    /*ISO 8601 time format "YYYY-MM-DDThh:mm:ssZ". 'Z' denotes time mentioned in UTC*/
    STATUS status = NOT_OK;
    USHORT year = 0;
    USHORT seconds = 0;
    USHORT milisec = 0;
    UBYTE month = 0;
    UBYTE day = 0;
    UBYTE hour = 0;
    UBYTE minute = 0;

    if((nds_time != NULL) && (isotime != NULL))
    {
        MjdToYMD(nds_time->mjd,&year,&month,&day);
        month++;
        year+=(USHORT)1900;
        hour = nds_time->mutc/SECONDS_PER_HOUR;
        seconds = nds_time->mutc % SECONDS_PER_HOUR;
        minute = seconds/SECONDS_PER_MINUTE;
        seconds =  seconds%SECONDS_PER_MINUTE;
        sprintf((char *)isotime,"%u-%02u-%02uT%02u:%02u:%02u.%03uZ",year,month,day,hour,minute,seconds,milisec);
        status = OK;
    }
    return status;
}



static STATUS ConvertMsTimetoISO8601(NDS_TIME *nds_time,UBYTE *isotime)
{
    /*ISO 8601 time format "YYYY-MM-DDThh:mm:ssZ". 'Z' denotes time mentioned in UTC*/
    STATUS status = NOT_OK;
    USHORT year = 0;
    ULONG seconds = 0;
    ULONG milisec = 0;
    UBYTE month = 0;
    UBYTE day = 0;
    ULONG hour = 0;
    ULONG minute = 0;

    if((nds_time != NULL) && (isotime != NULL))
    {
        MjdToYMD(nds_time->mjd,&year,&month,&day);
        month++;
        year+=(USHORT)1900;
        hour = nds_time->mutc/(SECONDS_PER_HOUR*1000);
        milisec = nds_time->mutc % (SECONDS_PER_HOUR*1000);
        minute = milisec/(SECONDS_PER_MINUTE*1000);
        milisec =  milisec%(SECONDS_PER_MINUTE*1000);
        seconds = milisec/1000;
        milisec = milisec%1000;
        sprintf((char *)isotime,"%u-%02u-%02uT%02u:%02u:%02u.%03uZ",year,month,day,hour,minute,seconds,milisec);
        status = OK;
    }
    return status;
}


static SYSTEMUTIL_JSON_Item FormLPSEventStartTime(LINEAR_BOOKING_DB_PROPS_VALUES* db_props, SYSTEMUTIL_CTX_Context ctx)
{
    SYSTEMUTIL_JSON_Item     item = NULL;
    uint8_t event_start_time[CLOUDSYNC_STRING_LENGTH_32B] = {0};
    NDS_TIME nds_start_time = {0};

    DIAG_DECLARE_FUNCTION("FormLPSEventStartTime");

    ConvertTimeStampToNdsTime(db_props->event_start_time, &nds_start_time);

    if((ConvertTimetoISO8601(&nds_start_time, event_start_time)) != OK)
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Converion of start time to ISO Format Failed"));
    }
    else
    {
        item = SYSTEMUTIL_JSON_Item_CreateString((char*)event_start_time, ctx);

        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("LPS DTH Event start time is:[%s]", event_start_time));
    }

    return item;
}


static SYSTEMUTIL_JSON_Item FormLPSEventDuration(LINEAR_BOOKING_DB_PROPS_VALUES* db_props, SYSTEMUTIL_CTX_Context ctx)
{
    SYSTEMUTIL_JSON_Item     item = NULL;
    uint8_t event_duration[CLOUDSYNC_STRING_LENGTH_32B] = {0};

    DIAG_DECLARE_FUNCTION("FormLPSEventDuration");


    if((ConvertDurationtoISO8601(db_props->event_duration, event_duration)) != OK)
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("ConvertDurationtoISO8601 Failed"));
    }
    else
    {
        item = SYSTEMUTIL_JSON_Item_CreateString((char*)event_duration, ctx);

        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("LPS DTH Event durationb is:[%s]", event_duration));
    }

    return item;
}



static SYSTEMUTIL_JSON_Item FormLPSRecordStartTime(LINEAR_BOOKING_DB_PROPS_VALUES* db_props, SYSTEMUTIL_CTX_Context ctx)
{
    SYSTEMUTIL_JSON_Item     item = NULL;
    uint8_t rec_start_time[CLOUDSYNC_STRING_LENGTH_32B] = {0};
    NDS_TIME nds_start_time = {0};

    DIAG_DECLARE_FUNCTION("FormLPSRecordStartTime");

    ConvertTimeStampToNdsTime(db_props->rec_start_time, &nds_start_time);

    if((ConvertTimetoISO8601(&nds_start_time, rec_start_time)) != OK)
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Converion of start time to ISO Format Failed"));
    }
    else
    {
        item = SYSTEMUTIL_JSON_Item_CreateString((char*)rec_start_time, ctx);

        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("LPS DTH Record start time is:[%s]", rec_start_time));
    }

    return item;
}


static SYSTEMUTIL_JSON_Item FormLPSRecordDuration(LINEAR_BOOKING_DB_PROPS_VALUES* db_props, SYSTEMUTIL_CTX_Context ctx)
{
    SYSTEMUTIL_JSON_Item     item = NULL;
    uint8_t rec_duration[CLOUDSYNC_STRING_LENGTH_32B] = {0};

    DIAG_DECLARE_FUNCTION("FormLPSRecordDuration");


    if((ConvertDurationtoISO8601(db_props->rec_duration, rec_duration)) != OK)
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("ConvertDurationtoISO8601 Failed"));
    }
    else
    {
        item = SYSTEMUTIL_JSON_Item_CreateString((char*)rec_duration, ctx);

        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("LPS DTH Event durationb is:[%s]", rec_duration));
    }

    return item;
}






static SYSTEMUTIL_JSON_Item FormLPSLastModifiedTime(LINEAR_BOOKING_DB_PROPS_VALUES* db_props, SYSTEMUTIL_CTX_Context ctx)
{
    SYSTEMUTIL_JSON_Item     item = NULL;
    uint8_t last_modified_time[CLOUDSYNC_STRING_LENGTH_32B] = {0};
    NDS_TIME nds_curr_time = {0};

    DIAG_DECLARE_FUNCTION("FormLPSLastModifiedTime");

    APIGetUtcNdsCurrentTimeInMs(&nds_curr_time.mjd, &nds_curr_time.mutc);

    if((ConvertMsTimetoISO8601(&nds_curr_time, last_modified_time)) != OK)
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Converion of current time to ISO Format Failed"));
    }
    else
    {
        item = SYSTEMUTIL_JSON_Item_CreateString((char*)last_modified_time, ctx);

        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("[TIMEDBG]LPS Last modfied time is:[%s]", last_modified_time));
    }

    return item;
}


static SYSTEMUTIL_JSON_Item FormLPSRecordReason(LINEAR_BOOKING_DB_PROPS_VALUES* db_props, SYSTEMUTIL_CTX_Context ctx)
{
    SYSTEMUTIL_JSON_Item     item = NULL;
    uint8_t rec_reason[CLOUDSYNC_STRING_LENGTH_32B] = {0};

    DIAG_DECLARE_FUNCTION("FormLPSRecordReason");

    sprintf((char *)rec_reason, "%u", db_props->rec_reason);

    item = SYSTEMUTIL_JSON_Item_CreateString((char*)rec_reason, ctx);

    DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("LPS Record Reason is:[%s]", rec_reason));

    return item;
}


static STATUS GetCaChipId(char *ca_chip_id, UBYTE *ca_chip_id_length, char *check_digit)
{
    STATUS status = ERROR;
    CA_STB_IDENTITY_EX ca_stb_identity_ex = {{0}};
    UBYTE nibble_str[HEX_BYTE_STRING_LEN] = {0};
    USHORT idx = 0, nibble_val = 0;

    DIAG_DECLARE_FUNCTION("GetCaChipId");

    if( (NULL == ca_chip_id) || (NULL ==check_digit))
    {
        status = ILLEGAL_PARAMETER;
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Illegal parameter passed"));
    }
    else
    {
        if (APICaGetCaSTBIDEx(&ca_stb_identity_ex) != GCA_OK)
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("APICaGetCaSTBIDEx() failed"));
        }
        else
        {
            if(*ca_chip_id_length <= ca_stb_identity_ex.num_chip_digits - 1)
            {
                DIAG_LOG_ERROR(cloud_sync_diag_segment_id,
                            ("number of valid chipId bytes exceeds the expected length number_of_valid_digits: %d  *ca_chip_id_len: %d",
                        ca_stb_identity_ex.num_chip_digits - 1, *ca_chip_id_length));
            }
            else
            {
                /* Extracting the ca chip id */
                for (idx = 0; idx < ca_stb_identity_ex.num_chip_digits - 1; idx++)
                {
                    nibble_val = ((idx % 2) != 0) ? (ca_stb_identity_ex.ca_chip_id[idx/2] & 0x0F) : ((ca_stb_identity_ex.ca_chip_id[idx/2] & 0xF0) >> 4);
                    sprintf((char *)nibble_str, "%x", nibble_val);
#ifdef ENABLE_SAFEC_LIB_SUPPORT
                    if(OK != strcat_s(ca_chip_id, ca_stb_identity_ex.num_chip_digits, nibble_str))
                    {
                        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("strcat_s() failed GetCaChipId"));
                    }
#else
                    strcat(ca_chip_id, nibble_str);
#endif
                }
                *ca_chip_id_length = ca_stb_identity_ex.num_chip_digits - 1;
                ca_chip_id[*ca_chip_id_length] = '\0';

                /* Extracting the check digit */
                idx = ca_stb_identity_ex.num_chip_digits - 1;
                nibble_val = ((idx % 2) != 0) ? (ca_stb_identity_ex.ca_chip_id[idx/2] & 0x0F) : ((ca_stb_identity_ex.ca_chip_id[idx/2] & 0xF0) >> 4);
                *check_digit = nibble_val + 0x30; /* 0x30 is the ASCII value of 0 */
                status = OK;
            }
        }
    }

    DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("GetCaChipId EXIT status:[0x%x]", status));

    return status;
}

static SYSTEMUTIL_JSON_Item CreateBulkDeletePayloadForPrograms(
                                                SYSTEMUTIL_CTX_Context   ctx,
                                                DP_PVR_PLANNER_DELETE_TABLE_PROPS *planner_pgm_list,
                                                ULONG del_pgm_count)
{
    SYSTEMUTIL_JSON_Item     item = NULL;
    SYSTEMUTIL_JSON_Item     items_array = NULL;
    SYSTEMUTIL_JSON_Item     object_item = NULL;
    CU_DEVICE_CONTENT_REF    device_content_ref = {0};
    uint16_t                 loop_index = 0;
    uint8_t content_identifier[CLOUDSYNC_STRING_LENGTH_128B] = {'\0'};
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("CreateBulkDeletePayloadForPrograms");
    DIAG_LOG_FN_ENTRY();

    do
    {
        items_array = SYSTEMUTIL_JSON_Item_CreateArray(ctx);
        if(items_array == NULL)
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id,("failed to create items_array"));
            break;
        }

        for(loop_index = 0; loop_index < del_pgm_count; loop_index ++)
        {
            /* create object */
            object_item = SYSTEMUTIL_JSON_Item_CreateObject(ctx);
            if(object_item == NULL)
            {
                DIAG_LOG_ERROR(cloud_sync_diag_segment_id,("failed to create Object loop_index:%u", loop_index));
                break;
            }

            device_content_ref.program_id = planner_pgm_list[loop_index].program_id;
            device_content_ref.device_id = (char *)"me";

            if(OK == (CU_CreateContentIdentifier(
                                        CU_CONTENT_SOURCE_DEVICE,
                                        CU_CONTENT_TYPE_PVR, &device_content_ref, (UBYTE *)content_identifier,
                                        MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN)))
            {
                item = SYSTEMUTIL_JSON_Item_CreateString((char*)content_identifier, ctx);
            }
            if(item == NULL)
            {
                SYSTEMUTIL_JSON_Item_Delete(object_item);
                DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("create DTH booking ID failed loop_index:%u", loop_index));
                break;
            }

            /* add items into object */
            if(!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_JSON_Object_AddItem(object_item,"itemId",item)))
            {
                SYSTEMUTIL_JSON_Item_Delete(object_item);
                SYSTEMUTIL_JSON_Item_Delete(item);
                DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("failed to add item loop_index:%u", loop_index));
                break;
            }

            /* add objects into array */
            SYSTEMUTIL_JSON_Array_AddItem(items_array, object_item);
        }

        /* if anything failed in loop, then clear so far added items in array */
        if((loop_index != del_pgm_count) && (NULL != items_array))
        {
            SYSTEMUTIL_JSON_Item_Delete(items_array);
            items_array = NULL;
        }

    }while(0);
    return items_array;
}

static SYSTEMUTIL_JSON_Item CreateBulkDeletePayloadForSeries(
                                            SYSTEMUTIL_CTX_Context   ctx,
                                            DP_PVR_SIGNUP_DELETE_TABLE_PROPS *signup_list,
                                            ULONG del_signup_count)
{
    SYSTEMUTIL_JSON_Item     item = NULL;
    SYSTEMUTIL_JSON_Item     signup_array = NULL;
    uint16_t                 loop_index = 0;
    SYSTEMUTIL_JSON_Item     object_item = NULL;
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("CreateBulkDeletePayloadForSeries");
    DIAG_LOG_FN_ENTRY();

    do
    {
        signup_array = SYSTEMUTIL_JSON_Item_CreateArray(ctx);
        if(signup_array == NULL)
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id,("failed to create action_array"));
            break;
        }

        for(loop_index = 0; loop_index < del_signup_count; loop_index ++)
        {
            /* create object */
            object_item = SYSTEMUTIL_JSON_Item_CreateObject(ctx);
            if(object_item == NULL)
            {
                DIAG_LOG_ERROR(cloud_sync_diag_segment_id,("failed to create Object loop_index:%u", loop_index));
                break;
            }

            item = SYSTEMUTIL_JSON_Item_CreateString((char*)"SHOW", ctx);
            if(item == NULL)
            {
                DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("create show failed loop_index:%u", loop_index));
                break;
            }

            /* add groupId items into object */
            if(!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_JSON_Object_AddItem(object_item,"groupType",item)))
            {
                SYSTEMUTIL_JSON_Item_Delete(object_item);
                SYSTEMUTIL_JSON_Item_Delete(item);
                DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("failed to add groupId loop_index:%u", loop_index));
                break;
            }

            item = SYSTEMUTIL_JSON_Item_CreateString((char*)signup_list[loop_index].show_id, ctx);
            if(item == NULL)
            {
                SYSTEMUTIL_JSON_Item_Delete(object_item);
                DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("create show_id failed loop_index:%u", loop_index));
                break;
            }

            /* add groupType items into object */
            if(!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_JSON_Object_AddItem(object_item,"groupId",item)))
            {
                SYSTEMUTIL_JSON_Item_Delete(object_item);
                SYSTEMUTIL_JSON_Item_Delete(item);
                DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("failed to add groupType loop_index:%u", loop_index));
                break;
            }

            /* add objects into array */
            SYSTEMUTIL_JSON_Array_AddItem(signup_array, object_item);
        }

        /* if anything failed in loop, then clear so far added items in array */
        if((loop_index != del_signup_count) && (NULL != signup_array))
        {
            SYSTEMUTIL_JSON_Item_Delete(signup_array);
            signup_array = NULL;
        }

    }while(0);
    return signup_array;
}

