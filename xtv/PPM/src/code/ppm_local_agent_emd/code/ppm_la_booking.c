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
 *       File Name    : ppm_la_booking.c
 *       Author       : Shrinivas Kamath M
 *       Created      : 10/10/2014 12:25:40 PM
 *       Originated   :
 *       Description  : EMD Local agent
 *
 **************************************************************************************/

#include <stddef.h>
#include <stdint.h>

#include "type.h"
#include "device.h"

/* cmcf includes */
#include "diag_log.h"

/* API includes */
#include "apitype.h"
#include "locator.h"
#include "content_util.h"
#include "apippm.h"
#include "db_client_api.h"
#include "dp_db_planner.h"
#include "ppm_internal.h"
#include "ppm_agents.h"
#include "ppm_param.h"
#include "ppm_task.h"
#include "ppm_util.h"
#include "ppm_mem.h"
#include "ppm_dp_param_map.h"
#include "ppm_local_agent.h"
#include "ppm_la_metadata.h"
#include "ppm_la_validate.h"
#include "ppm_dp.h"
#include "ppm_la_reminder.h"
#include "ppm_la_booking.h"

/* Maximum properties can be set with EvoDB during booking time */
#define MAX_BOOKING_PROPERTY                                (60)
#define PPM_VALID_BOOKING_REQUEST_COUNT                     (1)

typedef PPM_INT_STATUS (*PPM_LOCAL_BOOKING_FN)(PPM_API_REQUEST_HANDLE,
                                               PPM_INT_PARAMS*,
                                               UBYTE*);

typedef struct _PPM_LA_BOOKING_MAP
{
    PPM_API_BOOKING_TYPE                    booking_type;
    PPM_API_BOOKING_RECURRENCE              booking_recurrence;
    PPM_API_BOOKING_STRATEGY                booking_strategy;
    PPM_LOCAL_BOOKING_FN                    booking_fn;
} PPM_LA_BOOKING_MAP;

/*******************************************************************************
*                        Local Function Prototypes                             *
*******************************************************************************/
static PPM_INT_STATUS PPM_LA_AddSeriesBooking(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params,
                                UBYTE                          *content_identifier);

static PPM_INT_STATUS PPM_LA_AddOnceManualBooking(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params,
                                UBYTE                          *content_identifier);

static PPM_INT_STATUS PPM_LA_AddRecurringManualBooking(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params,
                                UBYTE                          *content_identifier);

#ifdef FEATURE_IP_PDL
static PPM_INT_STATUS PPM_LA_AddIPEventBooking(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params,
                                UBYTE                          *content_identifier);
#endif

static void SetChangeStrategy(ULONG prog_id,
    PPM_INT_STATUS booking_status, PPM_API_BOOKING_TYPE new_booking_type,
    DBP_CONTENT_ELEMENT *update_content);

static const PPM_LA_BOOKING_MAP ppm_la_booking_map[] = {
    /* Reminder booking */
    {PPM_API_BOOKING_TYPE_REMIND, PPM_API_BOOKING_RECURRENCE_SINGLE, PPM_API_BOOKING_STRATEGY_SCHEDULE,
                                                                PPM_LA_AddEventBooking},
    /* Schedule record */
    {PPM_API_BOOKING_TYPE_RECORD, PPM_API_BOOKING_RECURRENCE_SINGLE, PPM_API_BOOKING_STRATEGY_SCHEDULE,
                                                                PPM_LA_AddEventBooking},
    /* Series record */
    {PPM_API_BOOKING_TYPE_RECORD, PPM_API_BOOKING_RECURRENCE_MULTIPLE, PPM_API_BOOKING_STRATEGY_SCHEDULE,
                                                                PPM_LA_AddEventBooking},
    /* TBR Record - Once*/
    {PPM_API_BOOKING_TYPE_RECORD, PPM_API_BOOKING_RECURRENCE_SINGLE, PPM_API_BOOKING_STRATEGY_TIMEBASE,
                                                                PPM_LA_AddOnceManualBooking},
    /* TBR record - Multiple */
    {PPM_API_BOOKING_TYPE_RECORD, PPM_API_BOOKING_RECURRENCE_MULTIPLE, PPM_API_BOOKING_STRATEGY_TIMEBASE,
                                                                PPM_LA_AddRecurringManualBooking},
#ifdef FEATURE_IP_PDL
    /* IPEvent Booking */
    {PPM_API_BOOKING_TYPE_DOWNLOAD, PPM_API_BOOKING_RECURRENCE_SINGLE, PPM_API_BOOKING_STRATEGY_ON_DEMAND,
                                                                PPM_LA_AddIPEventBooking}
#endif
};

PPM_INT_STATUS PPM_LA_AddBooking(
                                PPM_API_REQUEST_HANDLE        request_handle,
                                uint32_t                      request_count,
                                PPM_INT_PARAMS_ARR           *int_params_arr,
                                PPM_API_RESPONSE_EXTRA_INFO  *extra_info)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_API_BOOKING_TYPE booking_type = PPM_API_BOOKING_TYPE_START;
    PPM_API_BOOKING_STRATEGY booking_strategy = PPM_API_BOOKING_STRATEGY_START;
    PPM_API_BOOKING_RECURRENCE booking_recurrence = PPM_API_BOOKING_RECURRENCE_START;
    bool is_auto_tune = FALSE;
    bool found = false;
    USHORT l_index = 0;

    PPM_DECLARE_FUNCTION(("PPM_LA_AddBooking"));
    PPM_LOG_FN_ENTRY();

    do
    {
        /* Add booking can have only one param set */
        if ((PPM_VALID_BOOKING_REQUEST_COUNT != request_count)
            || (NULL == int_params_arr) || (NULL == extra_info))
        {
            int_status = PPM_INT_STATUS_INVALID_PARAMETER;
            break;
        }

        int_status =
            PPM_PARAM_GetBookingProperties(int_params_arr[0], &booking_type,
                                           &booking_strategy, &booking_recurrence,
                                           &is_auto_tune);

        /* Unable to get booking params */
        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("Unable to get booking params"));
            break;
        }

        int_status = PPM_LA_MD_SetMetaDataParams(int_params_arr[0]);

        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("Unable to set metadata params"));
            break;
        }

        for (l_index = 0; l_index < NELEMENTS(ppm_la_booking_map); l_index++)
        {
            if ((booking_type == ppm_la_booking_map[l_index].booking_type) &&
                (booking_strategy == ppm_la_booking_map[l_index].booking_strategy) &&
                (booking_recurrence == ppm_la_booking_map[l_index].booking_recurrence))
            {
                int_status =
                    ppm_la_booking_map[l_index].booking_fn(request_handle,
                                                           int_params_arr[0],
                                                           extra_info->info.dest_identifier);
                found = true;
                break;
            }
        }

        if (found == false)
        {
            PPM_LOG_ERROR(("PPM LA AddBooking : Booking interface not found"));
            int_status = PPM_INT_STATUS_NOT_OK;
        }

        if (PPM_INT_STATUS_OK == int_status)
        {
            extra_info->type =
                PPM_API_RESPONSE_EXTRA_INFO_TYPE_DESTINATION_IDENTIFIER;
        }
    } while (0);

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

PPM_INT_STATUS PPM_LA_AddEventBooking(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params,
                                UBYTE                          *content_identifier)
{
    DBP_CONTENT_PROPERTY content_property[MAX_BOOKING_PROPERTY] = {INITIALIZE_DBP_CONTENT_PROPERTY};

    DBP_CONTENT_ELEMENT content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    LOCATOR locator = {0};
    ULONG program_id = DBP_INVALID_PROGRAM_ID;
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_INT_STATUS booking_status = PPM_INT_STATUS_NOT_OK;
    ULONG start_time = 0;
    CU_PVR_CONTENT_REF content_ref = {0};

    PPM_DECLARE_FUNCTION(("PPM_LA_AddEventBooking"));
    PPM_LOG_FN_ENTRY();

    content_element.content_property = content_property;

    booking_status = PPM_LA_ValidateBooking(int_params);

    /* No errors in validation and fresh booking */
    if (PPM_INT_STATUS_OK == booking_status)
    {
        if (PPM_INT_STATUS_OK !=
                (int_status = PARAMMAP_2DPBookingParams(int_params, &content_element, &locator)))
        {
            PPM_LOG_ERROR(("Failed fetch DBP content from PPM params"));
        }
        /* TODO:: Needs to handle booking states 'CHANGE_STRATEGY' and 'RESUME_RECORDING usecaes' */
        else if (!SYSTEM_STATUS_IS_OK(DBP_InsertDVRContent(&content_element, 1, &program_id)))
        {
            int_status = PPM_INT_STATUS_NOT_OK;
            PPM_LOG_ERROR(("Failed to add content in SQL DB"));
        }
        else if (!SYSTEM_STATUS_IS_OK(DBP_AddItemToLocalCatalog(&content_element, 1, &program_id)))
        {
            PPM_UTIL_DeleteDVRContent(program_id);
            int_status = PPM_INT_STATUS_NOT_OK;
            PPM_LOG_ERROR(("Failed to add content in NVRAM/XTV"));
        }
        else if (!SYSTEM_STATUS_IS_OK(DBP_FinishChangeProcess(program_id, TRUE)))
        {
            DBP_DeleteContent(program_id);
            int_status = PPM_INT_STATUS_NOT_OK;
            PPM_LOG_ERROR(("Booked program commit Failed"));
        }
        else
        {
            int_status = PPM_INT_STATUS_OK;
        }
    }
    /* TODO:: needs to test below usecases */
    else if ((PPM_INT_STATUS_RESUME_RECORDING == booking_status) ||
            (PPM_INT_STATUS_CHANGE_STRATEGY == booking_status))
    {
        if (NULL != int_params->common_params->dvb_event_info)
        {
            start_time = int_params->common_params->dvb_event_info->event_start_time;
        }

        /* To get existing program id */
        PPM_DP_GetProgIDFromReqParams(int_params, (uint32_t *)&program_id);

        SetChangeStrategy(program_id, booking_status, int_params->req_params.add->booking_type,
                &content_element);

        if (PPM_INT_STATUS_OK !=
                (int_status = PARAMMAP_2DPBookingParams(int_params, &content_element, &locator)))
        {
            PPM_LOG_ERROR(("Failed fetch DBP content from PPM params"));
        }
        else
        {
            int_status = PPM_DP_UpdateContentProperties(program_id, content_property, content_element.num_of_properties,
                PPM_API_TARGET_TYPE_LOCAL_PVR);

            if ((PPM_INT_STATUS_CHANGE_STRATEGY == booking_status) && (PPM_INT_STATUS_OK == int_status))
            {
                if ((PPM_API_BOOKING_TYPE_REMIND == int_params->req_params.add->booking_type) ||
                    (PPM_API_BOOKING_TYPE_REMOTE_REMIND == int_params->req_params.add->booking_type))
                {
                     /* There won't be any catalog program added notifcation if the
                        reminder is set during the reminder notification period, so doing
                        the same in PPM */
                    PPM_LA_REMINDER_CheckForReminderNotification(program_id);
                }
                else
                {
                    PPM_LA_REMINDER_ClearAutoTuneInformation(program_id);
                    PPM_LA_REMINDER_ClearReminderInformation(program_id);
                    PPM_LA_REMINDER_UpdateReminders();
                }
            }
            else if (PPM_INT_STATUS_OK != int_status)
            {
                /* TODO:: Needs to rollback strategy change updates */
            }
        }
    }
    else
    {
        int_status = booking_status;
        PPM_LOG_ERROR(("Failed in booking validation"));
    }

    /* if content_identifier is NULL it will not be updated.*/
    if ((PPM_INT_STATUS_OK == int_status) && (NULL != content_identifier))
    {
        content_ref.program_id = (unsigned char *)program_id;
        CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,
                CU_CONTENT_TYPE_PVR, &content_ref,
                content_identifier, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
    }


    PPM_LA_REMINDER_UpdateNextReminderEvent();

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

/*--------------------- TODO Implement in future iterations ------------------*/
static PPM_INT_STATUS PPM_LA_AddSeriesBooking(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params,
                                UBYTE                          *content_identifier)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_DECLARE_FUNCTION(("PPM_LA_AddSeriesBooking"));
    PPM_LOG_FN_ENTRY();

    return (int_status);
}

static PPM_INT_STATUS PPM_LA_AddOnceManualBooking(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params,
                                UBYTE                          *content_identifier)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_DECLARE_FUNCTION(("PPM_LA_AddOnceManualBooking"));
    PPM_LOG_FN_ENTRY();

    return (int_status);
}

static PPM_INT_STATUS PPM_LA_AddRecurringManualBooking(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params,
                                UBYTE                          *content_identifier)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_DECLARE_FUNCTION(("PPM_LA_AddRecurringManualBooking"));
    PPM_LOG_FN_ENTRY();

    return (int_status);
}
#ifdef FEATURE_IP_PDL
static PPM_INT_STATUS PPM_LA_AddIPEventBooking(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params,
                                UBYTE                          *content_identifier)
{
    DBP_CONTENT_PROPERTY content_property[MAX_BOOKING_PROPERTY] =
                                                    {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_ELEMENT content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    UBYTE ca_service_data[CA_SERV_DATA_LENGTH] = {0};
    PPM_API_BOOKING_TYPE booking_type = PPM_API_BOOKING_TYPE_START;
    LOCATOR locator = {0};
    ULONG program_id = DBP_INVALID_PROGRAM_ID;
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_LA_AddIPEventBooking"));
    PPM_LOG_FN_ENTRY();

    content_element.content_property = content_property;
    do{
        if (PPM_INT_STATUS_OK != (int_status = PPM_LA_ValidateIPBooking(int_params)))
        {
            PPM_LOG_ERROR(("IP Validation Failed"));
            break;
        }
        if (PPM_INT_STATUS_OK !=
                PARAMMAP_2DPBookingParams(int_params, &content_element, &locator))
        {
            PPM_LOG_ERROR(("Failed fetch DBP content from PPM params"));
            break;
        }

        if(NULL != int_params->common_params->purchase_info)
        {
            if(PPM_API_REQUEST_OPERATION_TYPE_ADD == int_params->request_type)
            {
                booking_type = int_params->req_params.add->booking_type;
            }
            MapPurchaseInformation(int_params->common_params->purchase_info,
                                   ca_service_data,
                                   booking_type,
                                   &content_element
                                  );
        }

        /* TODO:: Needs to handle booking states 'CHANGE_STRATEGY' and 'RESUME_RECORDING usecaes' */
        if (!SYSTEM_STATUS_IS_OK(DBP_InsertDVRContent(&content_element, 1, &program_id)))
        {
            PPM_LOG_ERROR(("Failed to add content in SQL DB"));
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(DBP_AddIPItemToLocalCatalog(&content_element, program_id)))
        {
            PPM_UTIL_DeleteDVRContent(program_id);
            PPM_LOG_ERROR(("Failed to add content in NVRAM/XTV"));
            break;
        }

        if (PPM_INT_STATUS_OK !=
                 (int_status = PPM_LocalAgent_MSPCreateSession(int_params,program_id)))
        {
            /* Roll back the booking */
            DBP_DeleteContent(program_id);
            PPM_LOG_ERROR(("PDL Session creation failed"));
            break;
        }
        int_status = PPM_INT_STATUS_OK;
    }while(FALSE);
    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}
#endif
static void SetChangeStrategy(ULONG prog_id,
    PPM_INT_STATUS booking_status, PPM_API_BOOKING_TYPE new_booking_type,
    DBP_CONTENT_ELEMENT *update_content)
{
    BOOLEAN is_rb_recording = FALSE;
    DBP_CONTENT_PROPERTY *update_prop = NULL;
    ULONG *indx = NULL;

    PPM_DECLARE_FUNCTION(("SetChangeStrategy"));

    update_prop = update_content->content_property;
    indx = &update_content->num_of_properties;

    if (PPM_INT_STATUS_RESUME_RECORDING == booking_status)
    {
        PPM_LOG_INFO(("SetChangeStrategy:  RESUMING THE RECORDING"));

        PPM_DP_IsRBEvent(prog_id, &is_rb_recording);
        DBP_UPDATE_INT_CONTENT_PROP(update_prop, EMD_PLANNER_PROP_RECORD_RESUME, TRUE, *indx);
    }
    return;
}

