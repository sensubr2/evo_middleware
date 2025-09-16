/******************************************************************************
 *  Copyright (c) 2014  : CISCO VIDEO TECHNOLOGIES
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO VIDEO TECHNOLOGIES Limited
 *  without whose prior written permission its contents must not be published,
 *  adapted or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *       Project Name : PPM
 *       File Name    : ppm_la_cancel.c
 *       Author       : SilambarasanM,
 *       Created      : 06/11/2014 12:24:20 PM
 *       Originated   :
 *       Description  : PPM Local Agent Cancel Booking with EMD support
 *
 *******************************************************************************/
#include <stddef.h>
#include <stdint.h>

#include "type.h"
#include "device.h"
#include "xtv1_037.h"

/* cmcf includes */
#include "diag_log.h"

/* API includes */
#include "apitype.h"
#include "locator.h"
#include "apippm.h"

/*DP*/
#include "dp_db_planner.h"
#include "dp_api.h"

/* PPM Internal includes */
#include "ppm_internal.h"
#include "ppm_util.h"
#include "ppm_dp.h"
#include "ppm_dp_param_map.h"
#include "ppm_la_reminder.h"
#include "ppm_la_cancel.h"
#include "ppm_mem.h"
#include "ppm_log.h"
#if ((defined FEATURE_IP_PDL) || (defined ENABLE_SYNC_AND_GO))
#include "mspif.h"
#endif


#define DELETE_STATUS_SUCCESS           (TRUE)
#define DELETE_STATUS_FAILED            (FALSE)


/* @brief : Delete content from local catalog and set the planner show */
static PPM_INT_STATUS PPM_LA_DeleteContent(
                                DBP_DEL_PROGRAM                *del_program,
                                uint32_t                        count);

/* @brief : Filter content element by delete status */
static void PPM_LA_FetchContentByDeleteStatus(
                                DBP_DEL_PROGRAM                *del_program,
                                uint32_t                        count,
                                uint32_t                        delete_status,
                                DBP_CONTENT_ELEMENT            *content_element);

/* @brief : Validate the cancel paramters and get the prog ID */
static PPM_INT_STATUS PPM_LA_ValidateCancelReqParams(
                                PPM_INT_PARAMS_ARR           *int_params_arr,
                                uint32_t                      request_count,
                                PPM_API_CANCELLATION_TYPE    *cancellation_type,
                                DBP_DEL_PROGRAM              *del_program);

static void CheckAndUpdateRemindersList(DBP_DEL_PROGRAM *del_program,
    PPM_API_BOOKING_TYPE *ppm_booking_type, uint32_t count);

static void PPM_LA_DeletePrograms(DBP_DEL_PROGRAM *program_content,
                                     USHORT num_of_contents);

/******************************************************************************
*  Function Name : PPM_LocalAgent_CancelBooking
******************************************************************************/
/*!
*  \brief         Cancel / Delete a planner item.
*
*  \param[in]     request_handle - request handle from PPM_API_CreateRequest().
*  \param[in]     request_count  - Number of sub requests, this is greater
*                                  than 1, if its a multple planner item mark
*                                  and delete, count is 1 for single event
*                                  deletion.
*  \param[in]     param_node_arr - Array of param list pointer, each array
*                                  subscript pointing to params related to
*                                  planner item deletion.
*
*  \return        PPM_INT_STATUS_OK     - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_LA_CancelBooking(
                                PPM_API_REQUEST_HANDLE        request_handle,
                                uint32_t                      request_count,
                                PPM_INT_PARAMS_ARR           *int_params_arr)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    DBP_DEL_PROGRAM *del_program = NULL;
    PPM_API_CANCELLATION_TYPE cancellation_type = PPM_API_CANCELLATION_TYPE_START;

    PPM_DECLARE_FUNCTION(("PPM_LA_AddBooking"));
    PPM_LOG_FN_ENTRY();

    do
    {
        del_program = PPM_Malloc(request_count * sizeof(DBP_DEL_PROGRAM));

        if (NULL == del_program)
        {
            PPM_LOG_ERROR(("Malloc failed"));
        }
        else
        {
            int_status =
                PPM_LA_ValidateCancelReqParams(int_params_arr, request_count,
                                               &cancellation_type, del_program);

            if(int_status != PPM_INT_STATUS_OK)
            {
                PPM_LOG_ERROR(("Error while getting PROGID"));
                break;
            }

            if(del_program != NULL)
            {
                switch (cancellation_type)
                {
                    case PPM_API_CANCELLATION_TYPE_DELETE_ITEM:
                        int_status = PPM_LA_DeleteContent(del_program, request_count);
                    break;

                    case PPM_API_CANCELLATION_TYPE_STOP_ITEM:
                    case PPM_API_CANCELLATION_TYPE_DELETE_SERIES:
                    case PPM_API_CANCELLATION_TYPE_DELETE_SERIES_RETAIN_ALL_RECORDINGS:
                    case PPM_API_CANCELLATION_TYPE_DELETE_PLANNER:
                    default:
                        int_status = PPM_INT_STATUS_NOT_OK;
                    break;
                }
              }
        }
    }while(FALSE);

    /* clean up */
    PPM_FREE(del_program);

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

/* Delete content from local and set the planner show */
static PPM_INT_STATUS PPM_LA_DeleteContent(DBP_DEL_PROGRAM *del_program, uint32_t count)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    uint32_t l_idx = 0;
    DBP_CONTENT_ELEMENT content_element = { 0 };
    PPM_API_BOOKING_TYPE *booking_type = NULL;
    PPM_API_BOOKING_STRATEGY booking_strategy = PPM_API_BOOKING_STRATEGY_START;
    PPM_API_BOOKING_RECURRENCE recurrence = PPM_API_BOOKING_RECURRENCE_START;
    uint32_t                    num_delete_program_sync = 0U;
    DBP_DEL_PROGRAM             *delete_program_sync = NULL;
#if ((defined FEATURE_IP_PDL) || (defined ENABLE_SYNC_AND_GO))
    MSP_STATUS                  msp_status = MSP_STATUS_ERR;
    MEDIA_SESSION_HANDLE        msp_session_handle = INVALID_HANDLE_VALUE;
    MEDIA_SESSION_QUERY_INFO    msp_query_info = {0};
#endif

    PPM_DECLARE_FUNCTION(("PPM_LA_DeleteContent"));
    PPM_LOG_FN_ENTRY();

    do
    {
        content_element.content_property = PPM_Malloc(count * sizeof(DBP_CONTENT_PROPERTY));
        booking_type = PPM_Malloc(count * sizeof(PPM_API_BOOKING_TYPE));

        if (NULL == content_element.content_property)
        {
            PPM_LOG_ERROR(("Malloc failed"));
            break;
        }

        delete_program_sync = PPM_Malloc(count * sizeof(DBP_DEL_PROGRAM));
        if(NULL == delete_program_sync)
        {
            PPM_LOG_ERROR(("Malloc failed"));
            break;
        }

        for (l_idx = 0; l_idx < count; l_idx++)
        {
            DBP_UPDATE_INT_CONTENT_PROP(content_element.content_property,
                                        EMD_PLANNER_PROP_PROGRAMID,
                                        del_program[l_idx].prog_id,
                                        content_element.num_of_properties);

            PPM_DP_GetBookingTypeByProgID(del_program[l_idx].prog_id, &booking_type[l_idx],
                &booking_strategy, &recurrence);

#if ((defined FEATURE_IP_PDL) || (defined ENABLE_SYNC_AND_GO))
            if((PPM_API_BOOKING_TYPE_DOWNLOAD == booking_type[l_idx]) &&
               (PPM_API_BOOKING_STRATEGY_ON_DEMAND == booking_strategy)
              )
            {
                msp_query_info.query_type = E_QUERY_BY_XPROGRAM_ID;
                msp_query_info.type.prog_id = del_program[l_idx].prog_id;
                msp_status = MSP_STATUS_ERR;

                MSP_FindSession(msp_query_info,
                                &msp_session_handle
                               );
                if(INVALID_HANDLE_VALUE != msp_session_handle)
                {
                    msp_status = MSP_DestroySession(msp_session_handle,
                                                    E_SESSION_DESTROY_REMOVE_HISTORY
                                                   );
                    if((MSP_STATUS_OK == msp_status) ||
                        (MSP_STATUS_ASYNC == msp_status)
                       )
                    {
                        PPM_LOG_INFO(("Valid MSP session is associated for prog_id = 0x%X, "
                                      "MSP_DestroySession is called which takes care of deletion",
                                      del_program[l_idx].prog_id));
                    }
                }

                if((MSP_STATUS_OK != msp_status) &&
                    (MSP_STATUS_ASYNC != msp_status)
                   )
                {
                    delete_program_sync[num_delete_program_sync].prog_id = del_program[l_idx].prog_id;
                    delete_program_sync[num_delete_program_sync].sstatus = del_program[l_idx].sstatus;
                    ++num_delete_program_sync;

                    PPM_LOG_INFO(("No MSP session is associate for prog_id = 0x%X, "
                                  "marking it for deletion by PPM", del_program[l_idx].prog_id));
                }
            }
            else
#endif  /* ((defined FEATURE_IP_PDL) || (defined ENABLE_SYNC_AND_GO)) */
            {
                delete_program_sync[num_delete_program_sync].prog_id = del_program[l_idx].prog_id;
                delete_program_sync[num_delete_program_sync].sstatus = del_program[l_idx].sstatus;
                ++num_delete_program_sync;

                PPM_LOG_INFO(("prog_id = 0x%X booking_type = %d is marked for deletion by PPM",
                              del_program[l_idx].prog_id, booking_type[l_idx]));
            }
        }

        int_status = PPM_DP_SetPlannerShowProp(&content_element, FALSE);

        if(num_delete_program_sync > 0)
        {
            /*Delete from Local XCAT/PCAT and Planner DB */
            PPM_LA_DeletePrograms(delete_program_sync, num_delete_program_sync);

            /* If Delete success, delete the corresponding items from DB */
            memset(content_element.content_property, 0x00, (num_delete_program_sync * sizeof(DBP_CONTENT_PROPERTY)));
            content_element.num_of_properties = 0;

            PPM_LA_FetchContentByDeleteStatus(delete_program_sync, num_delete_program_sync,
                                              DELETE_STATUS_SUCCESS, &content_element);

            if (content_element.num_of_properties > 0)
            {
                CheckAndUpdateRemindersList(delete_program_sync, booking_type, num_delete_program_sync);
            }

            /* IF catalog delete fails for some items update planner_show = TRUE for planner listing */
            memset(content_element.content_property, 0x00, num_delete_program_sync * sizeof(DBP_CONTENT_PROPERTY));
            content_element.num_of_properties = 0;
            PPM_LA_FetchContentByDeleteStatus(delete_program_sync, num_delete_program_sync,
                                              DELETE_STATUS_FAILED, &content_element);

            if (content_element.num_of_properties > 0)
            {
                /* status is not captured */
                PPM_DP_SetPlannerShowProp(&content_element, TRUE);
            }
        }

        int_status = SYSTEM_STATUS_TO_PPM_INT_STATUS(sys_status);

    } while (false);

    PPM_FREE(content_element.content_property);
    PPM_FREE(booking_type);
    PPM_SAFE_FREE(delete_program_sync);

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

/* Deleting events in XTV/PSC & Planner DB together */
static void PPM_LA_DeletePrograms(DBP_DEL_PROGRAM *program_content,
                                     USHORT num_of_contents)
{
    uint32_t l_idx = 0;

    PPM_DECLARE_FUNCTION(("DeletePrograms"));
    PPM_LOG_FN_ENTRY();

    for (l_idx = 0; l_idx < num_of_contents; l_idx++)
    {
        program_content[l_idx].sstatus = DBP_DeleteContent(program_content[l_idx].prog_id);
    }

    PPM_LOG_FN_EXIT(PPM_INT_STATUS_OK);
    return;
}

/* Validate the cancel paramters and get the prog ID */
static PPM_INT_STATUS PPM_LA_ValidateCancelReqParams(
                                PPM_INT_PARAMS_ARR           *int_params_arr,
                                uint32_t                      request_count,
                                PPM_API_CANCELLATION_TYPE    *cancellation_type,
                                DBP_DEL_PROGRAM              *del_program)
{
    uint32_t l_idx = 0;
    PPM_INT_PARAMS *int_params = NULL;
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_LA_ValidateCancelReqParams"));
    PPM_LOG_FN_ENTRY();

    int_params = int_params_arr[0];

    do
    {
        /* Cache cancellation type */
        if (int_params->req_params.cancel == NULL)
        {
            PPM_LOG_ERROR(("Cant have multple types of PPM_API_CANCELLATION_TYPE in single request"));
            int_status = PPM_INT_STATUS_INVALID_REQUEST_PARAMETER;
            break;
        }
        else
            *cancellation_type = int_params->req_params.cancel->cancellation_type;

        for (l_idx = 0; l_idx < request_count; l_idx++)
        {
            int_params = int_params_arr[l_idx];

            if ((int_params->req_params.cancel == NULL)
            && (*cancellation_type != int_params->req_params.cancel->cancellation_type))
            {
                PPM_LOG_ERROR(("Cant have multple types of PPM_API_CANCELLATION_TYPE in single request"));
                int_status = PPM_INT_STATUS_INVALID_REQUEST_PARAMETER;
                break;
            }

            *cancellation_type = int_params->req_params.cancel->cancellation_type;
            int_status = PPM_DP_GetProgIDFromReqParams(int_params,
                (uint32_t *)&del_program[l_idx].prog_id);

            if(int_status != PPM_INT_STATUS_OK)
            {
                PPM_LOG_ERROR(("Error while getting PROGID"));
            }
        }
    }while(false);
    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/* @brief : Filter content element by delete status */
static void PPM_LA_FetchContentByDeleteStatus(
                                DBP_DEL_PROGRAM                *del_program,
                                uint32_t                        count,
                                uint32_t                        delete_status,
                                DBP_CONTENT_ELEMENT            *content_element)
{
    uint32_t l_idx = 0;

    PPM_DECLARE_FUNCTION(("PPM_LA_FetchContentByDeleteStatus"));
    PPM_LOG_FN_ENTRY();

    for (l_idx = 0; l_idx < count; l_idx++)
    {
        if (SYSTEM_STATUS_IS_OK(del_program[l_idx].sstatus) == delete_status)
        {
            DBP_UPDATE_INT_CONTENT_PROP(content_element->content_property,
                                        EMD_PLANNER_PROP_PROGRAMID,
                                        del_program[l_idx].prog_id,
                                        content_element->num_of_properties);
        }
    }

    PPM_LOG_INFO(("Events with status [%lu]", content_element->num_of_properties));

    PPM_LOG_FN_EXIT(PPM_INT_STATUS_OK);
}

static void CheckAndUpdateRemindersList(DBP_DEL_PROGRAM *del_program,
    PPM_API_BOOKING_TYPE *ppm_booking_type, uint32_t count)
{
    uint32_t l_index = 0;

    for (l_index = 0; l_index < count; l_index++)
    {
        if ((DELETE_STATUS_SUCCESS == SYSTEM_STATUS_IS_OK(del_program[l_index].sstatus))
            && ((PPM_API_BOOKING_TYPE_REMIND == ppm_booking_type[l_index])||
                (PPM_API_BOOKING_TYPE_REMOTE_REMIND == ppm_booking_type[l_index])))
        {
            PPM_LA_REMINDER_ClearAutoTuneInformation(del_program[l_index].prog_id);
            PPM_LA_REMINDER_ClearReminderInformation(del_program[l_index].prog_id);
            PPM_LA_REMINDER_UpdateReminders();
            PPM_LA_REMINDER_UpdateNextReminderEvent();
        }
    }
}


#ifdef MSP_DOESNOT_DO_DELETION_FROM_DP_XCATALOG
#if (defined FEATURE_IP_PDL || defined ENABLE_SYNC_AND_GO)
void PPM_MSPSessionDestroyedHandler(void        *payload,
                                    uint32_t    payload_length
                                   )
{
    ULONG                               is_show = TRUE;
    SYSTEM_STATUS                       int_status;
    PPM_INT_STATUS                      ppm_int_status = PPM_INT_STATUS_NOT_OK;
    PPM_MSP_SESSION_DESTROYED_PAYLOAD   *destroy_payload = payload;
    DP_DEL_CONTENT delete_content;
    DBP_CONTENT_PROPERTY    content_property;
    DBP_CONTENT_ELEMENT content_element = { 0 };

    PPM_DECLARE_FUNCTION(("PPM_MSPSessionDestroyedHandler"));
    PPM_LOG_FN_ENTRY();

    ppm_int_status = PPM_DP_GetPlannerShowProp(destroy_payload->prog_id,
                                               &is_show
                                              );
    if((PPM_INT_STATUS_OK == ppm_int_status) &&
       (FALSE == is_show)
      )
    {
        content_property.pvr_property_id = EMD_PLANNER_PROP_PROGRAMID;
        content_property.property_value.integer_value = destroy_payload->prog_id;
        content_element.num_of_properties = 1U;
        content_element.content_property = &content_property;

        delete_content.content.prog_id = destroy_payload->prog_id;
        delete_content.db_type = PVRDB_DB_TYPE_PLANNER;
        int_status = DBP_DeleteLocalCatalog(&delete_content,
                                            1U
                                           );
        if(SYSTEM_STATUS_IS_OK(int_status))
        {
            int_status = DBP_DeleteDVRContent(&content_element,
                                              NULL
                                             );
        }
        else
        {
            PPM_DP_SetPlannerShowProp(&content_element,
                                      TRUE
                                     );
        }
    }

    PPM_LOG_FN_EXIT(PPM_INT_STATUS_OK);
    return;
}
#endif
#endif

