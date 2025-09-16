/*****************************************************************************
 *  Copyright (c) 2013  : NDS Limited
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        : PPM
 *  Task/Module Name    : PPM Local Agent
 *  File Name           : ppm_la_update.h
 *  Author              : chinnur
 *  Originated          :
 *
 *  Description         : PPS Local Agent update properties with DB planner
 *
 ******************************************************************************/

#include <stdint.h>
#include <stdbool.h>

#include "type.h"
#include "device.h"

/* cmcf includes */
#include "diag_log.h"

#include "apitype.h"
#include "api_cmm.h"
#include "locator.h"
#include "system_common.h"

#include "dp_db_planner.h"
#include "apippm.h"

/* CEB_H */
#ifdef ENABLE_RCE_SUPPORT
#include "ceb_api.h"
#endif

/* PPM Internal includes */
#include "ppm_internal.h"
#include "ppm_util.h"
#include "ppm_dp.h"
#include "ppm_dp_param_map.h"
#include "ppm_la_booking.h"
#include "ppm_la_reminder.h"
#include "ppm_la_update.h"
#include "ppm_la_param_map.h"
#include "ppm_mem.h"

#ifdef ENABLE_RCE_SUPPORT
#define COPY_PPM_STRING_TO_CEB_STRING(ppm_string, ceb_string)                \
        if ((ppm_string.string_len > 0) &&                                   \
            (ppm_string.pString != NULL))                                    \
        {                                                                    \
            ceb_string.p_data = ppm_string.pString;                          \
            ceb_string.length = ppm_string.string_len;                       \
        }
#endif


static USHORT GET_UPDATE_MASKS_COUNT(unsigned char *pmask);
static void HandleReminderAcceptance(ULONG program_id);
static PPM_INT_STATUS PPM_LA_UpdateBookmark(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params,
                                PPM_API_RESPONSE_EXTRA_INFO    *extra_info);

static PPM_INT_STATUS PPM_LA_ChangeBookingStrategy(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params,
                                PPM_API_RESPONSE_EXTRA_INFO    *extra_info);

static void getBookingype(PPM_ADD_REQUEST_PARAMS *add);

/******************************************************************************
*  Function Name : PPM_LA_UpdateBookingProp
******************************************************************************/
/*!
*  \brief         Update booking properties or booking type of already booked
*                 events or group events.
*
*  \param[in]     request_handle   - PPM request handle.
*  \param[in]     int_params_arr   - PPM internal structure array containing
*                                    params for update request.
*  \param[in]     request_count    - count of request int_params_arr items
*  \param[out]    extra_info       - Extra info that is neded to be returned as
*                                    part of response.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_LA_UpdateBookingProp(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                uint32_t                        request_count,
                                PPM_INT_PARAMS_ARR             *int_params_arr,
                                PPM_API_RESPONSE_EXTRA_INFO    *extra_info)
{
    DBP_CONTENT_PROPERTY *update_prop = NULL;
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;
    PPM_UPDATE_MASK update_mask = PPM_UPDATE_MASK_NONE;
    uint32_t l_indx = 0;
    uint32_t req_indx = 0;
    ULONG prog_id = DBP_INVALID_PROGRAM_ID;
    USHORT no_of_update_mask = 0;
    USHORT indx = 0;

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_UpdateBookingProp"));
    PPM_LOG_FN_ENTRY();

    if (NULL == extra_info)
    {
        return PPM_INT_STATUS_INVALID_PARAMETER;
    }

    for ( ;req_indx < request_count; req_indx++)
    {
        /* Get all update operations of the request as mask */
        int_status = PPM_UTIL_GetUpdateMask(int_params_arr[req_indx], &update_mask);

        if (PPM_INT_STATUS_OK != int_status)
        {
            continue;
        }

        no_of_update_mask = GET_UPDATE_MASKS_COUNT(int_params_arr[req_indx]->pmask);
        update_prop = (DBP_CONTENT_PROPERTY *)APIMalloc(no_of_update_mask * sizeof(DBP_CONTENT_PROPERTY));

        if (NULL == update_prop)
        {
            break;
        }

        /* Perfrom update operation one at a time */
        for (l_indx = PPM_UPDATE_MASK_BOOKING, indx = 0;
             ((l_indx < PPM_UPDATE_MASK_LAST_VALUE) && (indx < no_of_update_mask));
             l_indx <<= 1)
        {
            if (!(update_mask & l_indx))
            {
                /* This mask is not set, so continue */
                continue;
            }

            switch (update_mask & l_indx)
            {
                case PPM_UPDATE_MASK_BOOKING:
                int_status |=
                    PPM_LA_ChangeBookingStrategy(request_handle,
                                                         int_params_arr[req_indx],
                                                         extra_info);
                    break;
                    
                case PPM_UPDATE_MASK_AUTOTUNE_OPTION:
                    if ((NULL != int_params_arr[req_indx]->common_params)
                        && (PPM_PMASK_CHECK(int_params_arr[req_indx]->pmask,
                                        PPM_API_PARAMETER_TYPE_AUTOTUNE_OPTION)))
                    {
                        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_IS_AUTO_TUNE,
                             int_params_arr[req_indx]->common_params->is_autotune, indx);
                    }
                    break;

                case PPM_UPDATE_MASK_REMINDER_ACCEPTED:
                    if ((NULL != int_params_arr[req_indx]->req_params.update)
                        && (PPM_PMASK_CHECK(int_params_arr[req_indx]->pmask,
                                        PPM_API_PARAMETER_TYPE_REMINDER_ACCEPTED)))
                    {
                        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_IS_REMINDER_SHOWN,
                             int_params_arr[req_indx]->req_params.update->is_reminder_accepted, indx);
                    }
                    break;

                case PPM_UPDATE_MASK_BOOKMARK_INFO:
                    int_status |=
                         PPM_LA_UpdateBookmark(request_handle,
                                               int_params_arr[req_indx],
                                               extra_info);
                break;

                default:
                    PPM_LOG_ERROR(("UPDATE type [%x], is not supported for LOCAL",
                                    (update_mask & l_indx)));
                    break;
            }
        }

        if (index > 0)
        {
        int_status = PARAMMAP_2DPGetProgIdFromContentIdentifier(
                        int_params_arr[req_indx]->content_identifier, &prog_id);
        }

        if ((PPM_INT_STATUS_OK == int_status) && (index > 0))
        {
            PPM_DP_UpdateContentProperties(prog_id, update_prop, indx, PPM_API_TARGET_TYPE_LOCAL_PVR);
        }

        /* To update the reminder cache in PPM in case of reminder accepted */
        if ((NULL != int_params_arr[req_indx]->req_params.update)
            && (PPM_PMASK_CHECK(int_params_arr[req_indx]->pmask,
                            PPM_API_PARAMETER_TYPE_REMINDER_ACCEPTED)))
        {
            HandleReminderAcceptance(prog_id);
        }

        /* To update the auto tune reminder cache in PPM in case of reminder accepted */
        if ((NULL != int_params_arr[req_indx]->req_params.update)
            && (PPM_PMASK_CHECK(int_params_arr[req_indx]->pmask,
                            PPM_API_PARAMETER_TYPE_AUTOTUNE_OPTION)))
        {
            PPM_LA_REMINER_SetXTVEventReminderInfo(prog_id);
        }

        if (NULL != update_prop)
        {
            APIFree(update_prop);
        }
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

static USHORT GET_UPDATE_MASKS_COUNT(unsigned char *pmask)
{
    USHORT size = (((PPM_API_PARAMETER_TYPE_END - 1)/BITS_IN_BYTE) + 1);
    USHORT count = 0;
    USHORT indx = 0;
    char temp = 0;

    for (indx = 0; indx < size; indx++)
    {
        temp = pmask[indx];
        for (; temp; count++)
        {
          temp &= temp - 1; // To clear least significant bit set
        }
    }

    return count;
}

/* Updates the reminder cache in PPM in case of reminder accepted */
static void HandleReminderAcceptance(ULONG program_id)
{
    PPM_DECLARE_FUNCTION(("HandleReminderAcceptance"));
    PPM_LOG_FN_ENTRY();

    if(DBP_INVALID_PROGRAM_ID != program_id)
    {
        PPM_LA_REMINDER_ClearReminderInformation(program_id);
        PPM_LA_REMINDER_UpdateNextReminderEvent();
        PPM_LA_REMINDER_UpdateReminders();
    }

    PPM_LOG_INFO(("HandleReminderAcceptance: proghandle[%ld]",
        program_id));
}


/******************************************************************************
*  Function Name : PPM_LocalAgent_UpdateBookmark
******************************************************************************/
/*!
*  \brief         Update bookmark database i.e. add or delete bookmark for the
*                 given content.
*
*  \param[in]     request_handle   - PPM request handle.
*  \param[in]     int_params       - PPM internal structure containing all params
*                                    for updating bookmark for a content.
*  \param[in]     extra_info       - extra info that is neded to be returned as
*                                    part of response.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_LA_UpdateBookmark(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params,
                                PPM_API_RESPONSE_EXTRA_INFO    *extra_info)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

#ifdef ENABLE_RCE_SUPPORT
    PPM_API_BOOKMARK_OPERATION_INFO bookmark_info = {0};
    PPM_API_ADD_BOOKMARK_INFO *add_bookmark = NULL;
    PPM_API_REMOVE_BOOKMARK_INFO *remove_bookmark = NULL;
    CEB_IN_PARAM ceb_in_params = {0};
    CEB_IN_PARAM_BOOKMARK ceb_bookmark_params = {0};
    CEB_API_STATUS ceb_api_status = CEB_API_STATUS_ERROR;
    UBYTE dest_identifier_len = CEB_MAX_BOOKMARK_ID_LEN;
    UBYTE bookmark_identifier[CEB_MAX_BOOKMARK_ID_LEN] = {0};

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_UpdateBookmark"));
    PPM_LOG_FN_ENTRY();

    int_status =
        PPM_LA_GetBookmarkParams(int_params,&bookmark_info);

    if (PPM_INT_STATUS_OK == int_status)
    {
        int_status = PPM_INT_STATUS_NOT_OK;

        switch (bookmark_info.operation_type)
        {
            case PPM_API_BOOKMARK_OPERATION_TYPE_ADD:
                add_bookmark = bookmark_info.operation_param.add_bookmark;

                COPY_PPM_STRING_TO_CEB_STRING(add_bookmark->annotation,
                    ceb_bookmark_params.annotation);

                COPY_PPM_STRING_TO_CEB_STRING(add_bookmark->snapshot_uri,
                    ceb_bookmark_params.snapshot_uri);

                ceb_bookmark_params.position = add_bookmark->position;

                ceb_in_params.param_type = CEB_IN_PARAM_TYPE_BOOKMARK;
                ceb_in_params.param.p_bookmark = &ceb_bookmark_params;

                ceb_api_status = CEB_API_AddUserBookmark(int_params->content_identifier,
                    &ceb_in_params, 1, bookmark_identifier, &dest_identifier_len);

                if (CEB_API_STATUS_OK == ceb_api_status)
                {
                    /* Allocate memory for response info. */
                    if (0 != dest_identifier_len)
                    {
                        extra_info->info.dest_identifier = (unsigned char *)PPM_Malloc(dest_identifier_len + 1);
                        if (NULL != extra_info->info.dest_identifier)
                        {
                            extra_info->type = PPM_API_RESPONSE_EXTRA_INFO_TYPE_DESTINATION_IDENTIFIER;
                            memcpy(extra_info->info.dest_identifier, bookmark_identifier, dest_identifier_len);
                            int_status = PPM_INT_STATUS_OK;
                        }
                        else
                        {
                            int_status = PPM_INT_STATUS_NOT_ENOUGH_MEMORY;
                        }
                    }
                }
                break;

            case PPM_API_BOOKMARK_OPERATION_TYPE_REMOVE:
                remove_bookmark = bookmark_info.operation_param.remove_bookmark;

                ceb_api_status = CEB_API_RemoveUserBookmark(remove_bookmark->bookmark_identifier.pString);
                if (CEB_API_STATUS_OK == ceb_api_status)
                {
                    int_status = PPM_INT_STATUS_OK;
                }
                break;

            default:
                break;
        }
    }

    PPM_LOG_FN_EXIT(int_status);
#endif

    return int_status;
}

/******************************************************************************
*  Function Name : PPM_LA_ChangeBookingStrategy
******************************************************************************/
/*!
*  \brief         Change booking strategy of already booked planner event.
*
*  \param[in]     request_handle   - PPM request handle.
*  \param[in]     int_params       - PPM internal structure containing all params
*                                    for booking strategy change.
*  \param[out]    extra_info       - Extra info, which contains content id after updation,
*                                    currently used for xpush to pdl event conversion
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_LA_ChangeBookingStrategy(
                                PPM_API_REQUEST_HANDLE   request_handle,
                                PPM_INT_PARAMS                 *int_params,
                                PPM_API_RESPONSE_EXTRA_INFO    *extra_info)
{
    PPM_ADD_REQUEST_PARAMS add = {0};
    PPM_UPDATE_REQUEST_PARAMS *update_pointer = NULL;
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_API_BOOKING_UPDATE_TYPE update_type = PPM_API_BOOKING_UPDATE_TYPE_START;
    UBYTE *content_identifier = NULL;

    PPM_DECLARE_FUNCTION(("PPM_LA_ChangeBookingStrategy"));
    PPM_LOG_FN_ENTRY();

    int_status =
        PARAMMAP_GetUpdateBookingStrategyChangeParams(int_params,
                                                        &update_type);

    if (PPM_INT_STATUS_OK == int_status)
    {
        switch (update_type)
        {
            case PPM_API_BOOKING_UPDATE_TYPE_RECORD_TO_SERIES:
            case PPM_API_BOOKING_UPDATE_TYPE_REMIND_TO_SERIES:
            case PPM_API_BOOKING_UPDATE_TYPE_RECORD_TO_REMIND:
            case PPM_API_BOOKING_UPDATE_TYPE_REMIND_TO_RECORD:
            {
                int_status = PPM_LA_AddEventBooking(request_handle, int_params,
                                               NULL);
            }
            break;

#ifdef PPM_PDL_SPRINT            
            case PPM_API_BOOKING_UPDATE_TYPE_XPUSH_TO_PDL:
                /* Allocate memory for content identifier. */
                content_identifier = (unsigned char *)PPM_Malloc(MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
                if (NULL == content_identifier)
                {
                     PPM_LOG_ERROR(("Malloc failed for %d size!!!!", MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN));
                     int_status = PPM_INT_STATUS_NOT_ENOUGH_MEMORY;
                }
                else
                {
                    int_status =
                        PPM_LocalAgent_ConvertXPushToPDLEvent(request_handle, int_params,
                                                              content_identifier);
                    if (PPM_INT_STATUS_OK == int_status)
                    {
                        extra_info->type = PPM_API_RESPONSE_EXTRA_INFO_TYPE_DESTINATION_IDENTIFIER;
                        extra_info->info.dest_identifier = content_identifier;
                    }
                    else
                    {
                        PPM_SAFE_FREE(content_identifier);
                    }
                }
            break;
#endif            
            default:
                int_status = PPM_INT_STATUS_NOT_OK;
            break;
        }
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

