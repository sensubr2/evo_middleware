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
 *  File Name           : ppm_local_agent_booking.c
 *  Author              : ShrinivasK
 *  Originated          :
 *
 *  Description         : PPM Local Agent Booking (ADD) implementation
 *
 ******************************************************************************/

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "xsignup.h"
#include "xpush_types.h"

/* cmcf includes */
#include "diag_log.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apiinit.h"
#include "apigui.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "apidbm.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apiprov.h"
#include "apicontext.h"
#include "apidld.h"
#include "locator.h"

#include "content_util.h"

#include "mspif.h"
#include "service_common.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* LPS */
#include "lpsapi_common.h"
#include "lpsapi_book.h"
#include "lpsapi_signup.h"
#include "lpsapi_series.h"
#include "lpsapi_manrec.h"

/* PPM */
#include "apippm.h"
#include "ppm_internal.h"
#include "ppm_param.h"
#include "ppm_util.h"
#include "ppm_mem.h"
#include "ppm_local_agent_booking.h"
#include "ppm_local_agent_param_util.h"
#include "ppm_local_agent_param_map.h"
#include "ppm_la_cfg.h"
#include "ppm_local_agent_msp.h"
#include "ppm_log.h"

#include "dp_db_planner.h"


#define PPM_VALID_BOOKING_REQUEST_COUNT (1)

#define PPM_MAX_SYNOPSIS_SZ             (SYNOPSIS_MAX_SIZE + PREFIX_AND_TER_LEN)

typedef PPM_INT_STATUS (*PPM_LOCAL_BOOKING_FUN)(PPM_API_REQUEST_HANDLE,
                                               PPM_INT_PARAMS*,
                                               XTV_BOOKING_TYPE,
                                               UBYTE*);

typedef struct _PPM_LOCAL_BOOKING_SELECTOR
{
    PPM_API_BOOKING_TYPE                  booking_type;
    PPM_API_BOOKING_RECURRENCE            booking_recurrence;
    PPM_API_BOOKING_STRATEGY              booking_strategy;
    PPM_LOCAL_BOOKING_FUN                 booking_fun;
} PPM_LOCAL_BOOKING_SELECTOR;

typedef struct _PPM_LOCAL_AGENT_IP_EVENT_BOOKING_INFO
{
    IP_EVENT                              bookable_event;
    XTV_EVENT_BOOKING_OPTION              xtv_booking_option;
    LOCATOR                               xtv_booked_event_loc;
} PPM_LOCAL_AGENT_IP_EVENT_BOOKING_INFO;

/*-----------------------------S T A T I C-----------------------------------*/

static PPM_INT_STATUS PPM_LocalAgent_AddOnceManualBooking(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params,
                                XTV_BOOKING_TYPE                xtv_booking_type,
                                UBYTE                          *content_identifier);

static PPM_INT_STATUS PPM_LocalAgent_AddRecurringManualBooking(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params,
                                XTV_BOOKING_TYPE                xtv_booking_type,
                                UBYTE                          *content_identifier);

#ifdef FEATURE_IP_PDL
static PPM_INT_STATUS PPM_LocalAgent_AddIPEventBooking(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params,
                                XTV_BOOKING_TYPE                xtv_booking_type,
                                UBYTE                          *content_identifier);

static PPM_INT_STATUS GetNumberOfSessionListItems(ULONG *no_of_items);
#endif

#ifdef ENABLE_SYNC_AND_GO
static PPM_INT_STATUS PPM_LocalAgent_AddTranscodeBooking(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params,
                                XTV_BOOKING_TYPE                xtv_booking_type,
                                UBYTE                          *content_identifier);

static PPM_INT_STATUS AddTranscodeEventBooking( LPS_TRANSCODE_BOOKING_OPTIONS  *booking_options,
                                                PPM_INT_PARAMS                 *int_params,
                                                UBYTE                          *content_identifier);

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
static PPM_INT_STATUS AddTranscodeSeriesBooking( LPS_TRANSCODE_BOOKING_OPTIONS  *booking_options,
                                                 UBYTE                          *content_identifier);

#endif
#endif

static const PPM_LOCAL_BOOKING_SELECTOR booking_selector[] = {
    /* Reminder booking */
    {PPM_API_BOOKING_TYPE_REMIND, PPM_API_BOOKING_RECURRENCE_SINGLE, PPM_API_BOOKING_STRATEGY_SCHEDULE, PPM_LocalAgent_AddEventBooking},
    /* Schedule record */
    {PPM_API_BOOKING_TYPE_RECORD, PPM_API_BOOKING_RECURRENCE_SINGLE, PPM_API_BOOKING_STRATEGY_SCHEDULE, PPM_LocalAgent_AddEventBooking},
    /* Series record */
    {PPM_API_BOOKING_TYPE_RECORD, PPM_API_BOOKING_RECURRENCE_MULTIPLE, PPM_API_BOOKING_STRATEGY_SCHEDULE, PPM_LocalAgent_AddSeriesBooking},
    /* TBR Record - Once*/
    {PPM_API_BOOKING_TYPE_RECORD, PPM_API_BOOKING_RECURRENCE_SINGLE, PPM_API_BOOKING_STRATEGY_TIMEBASE, PPM_LocalAgent_AddOnceManualBooking},
    /* TBR record - Multiple */
    {PPM_API_BOOKING_TYPE_RECORD, PPM_API_BOOKING_RECURRENCE_MULTIPLE, PPM_API_BOOKING_STRATEGY_TIMEBASE, PPM_LocalAgent_AddRecurringManualBooking},
#ifdef FEATURE_IP_PDL
    /* IPEvent Booking */
    {PPM_API_BOOKING_TYPE_DOWNLOAD, PPM_API_BOOKING_RECURRENCE_SINGLE, PPM_API_BOOKING_STRATEGY_ON_DEMAND, PPM_LocalAgent_AddIPEventBooking},
#endif
#ifdef ENABLE_SYNC_AND_GO
    /* Transcode Event Booking */
    {PPM_API_BOOKING_TYPE_TRANSCODE, PPM_API_BOOKING_RECURRENCE_SINGLE, PPM_API_BOOKING_STRATEGY_ON_DEMAND, PPM_LocalAgent_AddTranscodeBooking},
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
    {PPM_API_BOOKING_TYPE_TRANSCODE, PPM_API_BOOKING_RECURRENCE_MULTIPLE, PPM_API_BOOKING_STRATEGY_SCHEDULE, PPM_LocalAgent_AddTranscodeBooking},
#endif
#endif
};

/******************************************************************************
*  Function Name : PPM_LocalAgent_AddBooking
******************************************************************************/
/*!
*  \brief         PPM Add new booking
*
*  \param[in]     request_handle - request handle from PPM_API_CreateRequest
*  \param[in]     request_count  - number of sub requests, however this is
*                                  not applicable for booking and should be
*                                  always 1.
*  \param[in]     int_params_arr - Array of booking param
*  \param[out]    extra_info     - Response extra info, contains content id
*
*  \return        PPM_INT_STATUS_OK     - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_LocalAgent_AddBooking(
                                PPM_API_REQUEST_HANDLE        request_handle,
                                uint32_t                      request_count,
                                PPM_INT_PARAMS_ARR           *int_params_arr,
                                PPM_API_RESPONSE_EXTRA_INFO  *extra_info)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_API_BOOKING_TYPE booking_type = PPM_API_BOOKING_TYPE_START;
    PPM_API_BOOKING_STRATEGY booking_strategy = PPM_API_BOOKING_STRATEGY_START;
    PPM_API_BOOKING_RECURRENCE booking_recurrence = PPM_API_BOOKING_RECURRENCE_START;
    XTV_BOOKING_TYPE xtv_booking_type = XTV_BOOKING_TYPE_UNKNOWN;
    bool is_auto_tune = FALSE;
    bool found = false;
    USHORT l_index = 0;
    UBYTE *content_identifier = NULL;

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_AddBooking"));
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

        int_status = PPM_LA_GetXTVBookingType(int_params_arr[0], &xtv_booking_type);

        if (PPM_INT_STATUS_OK != int_status)
        {
            /* Invalid XTV booking type */
            PPM_LOG_ERROR(("Unable to get XTV booking type"));
            break;
        }

        PPM_LOG_INFO(("PPM_LocalAgent_AddBooking  xtv_booking_type = [%d]",
                      xtv_booking_type));

/*TODO :: For PPVR enabled builds, metadata should be set from PPVR component, not here. Remove check for
                 FEATURE_OPEN_APP_SUPPORT once code is available in PPVR.
*/

#ifdef ENABLE_EMD_SUPPORT
#if defined(FEATURE_OPEN_APP_SUPPORT) || !defined(ENABLE_PPVR_SUPPORT) || defined(ENABLE_MEDIA_GATEWAY)
        int_status = PPM_LA_MD_SetMetaDataParams(int_params_arr[0]);

        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("Unable to set metadata params"));
            break;
        }
#endif
#endif

        /* Allocate memory for content identifier. */
        content_identifier = (unsigned char *)PPM_Malloc(MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
        if (NULL == content_identifier)
        {
            PPM_LOG_ERROR(("Malloc failed for %d size!!!!", MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN));
            int_status = PPM_INT_STATUS_NOT_ENOUGH_MEMORY;
            break;
        }

        for (l_index = 0; l_index < NELEMENTS(booking_selector); l_index++)
        {
            if ((booking_type == booking_selector[l_index].booking_type) &&
                (booking_strategy == booking_selector[l_index].booking_strategy) &&
                (booking_recurrence == booking_selector[l_index].booking_recurrence))
            {
                int_status =
                    booking_selector[l_index].booking_fun(request_handle,
                                                          int_params_arr[0],
                                                          xtv_booking_type,
                                                          content_identifier);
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
            extra_info->type = PPM_API_RESPONSE_EXTRA_INFO_TYPE_DESTINATION_IDENTIFIER;
            extra_info->info.dest_identifier = content_identifier;
        }
        else
        {
            PPM_SAFE_FREE(content_identifier);
        }
    } while (0);

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*  Function Name : PPM_LocalAgent_AddEventBooking
******************************************************************************/
/*!
*  \brief         PPM Add new event booking
*
*  \param[in]     request_handle   - PPM request handle.
*  \param[in]     int_params       - PPM internal structure containing all params
*                                    for DVB event booking.
*  \param[in]     xtv_booking_type - xtv booking type,
*                                    XTV_BOOKING_TYPE_SCHEDULE_RECORD or
*                                    XTV_BOOKING_TYPE_SCHEDULE_REMIND or
*                                    XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND.
*
*  \param[out]   content_identifier   - Destination content identifier
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_LocalAgent_AddEventBooking(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params,
                                XTV_BOOKING_TYPE                xtv_booking_type,
                                UBYTE                          *content_identifier)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    XSTATUS xstatus = XSTATUS_ERROR;
    PPM_LOCAL_AGENT_EVENT_BOOKING_INFO *booking_info = NULL;
    LOCATOR xtv_booked_event_loc = {0};
    XTV_BOOKING_STATUS booking_state = 0;
    UBYTE event_title[EPGE_NV_MAX_EVENT_NAME_SIZE + PREFIX_AND_TER_LEN] = {0};
    UBYTE srv_title[MAX_DVB_TITLE + 1] = {0};
    XTV_BOOKING_TYPE old_booking_type = XTV_BOOKING_TYPE_UNKNOWN;
    XBOOL is_commit_done = XFALSE;
    UBYTE *synopsis = NULL;
    CU_PVR_CONTENT_REF content_ref = {0};
#ifdef ENABLE_SYNC_LOCAL_PLANNER_TO_CLOUD
    CU_DEVICE_CONTENT_REF device_content_ref = {0};
#endif
    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_AddEventBooking"));
    PPM_LOG_FN_ENTRY();

    booking_info = (PPM_LOCAL_AGENT_EVENT_BOOKING_INFO *) PPM_Malloc(sizeof(PPM_LOCAL_AGENT_EVENT_BOOKING_INFO));
    if(NULL == booking_info)
    {
        PPM_LOG_ERROR(("Malloc [%ld] bytes for booking_info Falied",
                       sizeof(PPM_LOCAL_AGENT_EVENT_BOOKING_INFO)));
        int_status = PPM_INT_STATUS_NOT_ENOUGH_MEMORY;
    }
    else
    {
        if (NULL == (synopsis = PPM_Malloc(sizeof(UBYTE) * PPM_MAX_SYNOPSIS_SZ)))
        {
            PPM_LOG_ERROR(("Malloc [%ld] bytes for synopsis Falied",
                           (sizeof(UBYTE) * PPM_MAX_SYNOPSIS_SZ)));
            int_status = PPM_INT_STATUS_NOT_ENOUGH_MEMORY;
        }
        else
        {
            booking_info->info.dvb_event_info.event_info.evt_grid.event_title =
                event_title;
            booking_info->info.dvb_event_info.event_info.evt_grid.synopsis = synopsis;
            booking_info->info.dvb_event_info.ext_service_info.title = srv_title;

            do
            {
                booking_info->xtv_booking_option.event_booking_priority =
                    CLIENT_GetUserExplicitEventBookingPriority();
                booking_info->xtv_booking_option.event_disk_partition_type =
                    XQUOTA_ID_USER;
                booking_info->xtv_booking_option.event_booking_type = xtv_booking_type;

                int_status = LocalAgent_GetBookingParams(int_params, booking_info);

                if (PPM_INT_STATUS_OK != int_status)
                {
                    break;
                }

                xstatus =
                    LPS_API_BookEvent(&(booking_info->info.dvb_event_info),
                                      &(booking_info->xtv_booking_option),
                                      &xtv_booked_event_loc,
                                      &booking_state,
                                      &old_booking_type);

                if (XSTATUS_OK != xstatus)
                {
                    int_status =
                        PPM_LA_MAP2_PPMRequestStatus(booking_state);
                }
                else
                {
                    /* Conflict will be checked with URCM even before this call is made */
                    /* Commit booking, ignoring conflicts.                              */
                    if (XSTATUS_OK ==
                        LPS_API_CommitBookedEvent(xtv_booking_type, booking_state,
                                                  &xtv_booked_event_loc,
#ifndef FEATURE_UNIFIED_CONFLICT_HANDLING
                    /*
                        In case PPM is enabled & URCM is not enabled, Conflict check which was supposed to happen in
                        PPM_Agent_ExecuteRequest() would not have happened.
                        Below changes will ensure conflict check happens via RCM in CheckConflictAndCommitStatus().
                        Defect CSCvd36320 ([OSN] Enabling URCM for conflict handling) has been raised.
                        Below changes have to be removed on resolving CSCvd36320.
                    */
                                                  XTV_EVENT_BOOKING_COMMIT_OPTION_CHECK_ALL_CONFLICT,
#else /* FEATURE_UNIFIED_CONFLICT_HANDLING */
                                                  XTV_EVENT_BOOKING_COMMIT_OPTION_IGNORE_ALL_CONFLICT,
#endif /* FEATURE_UNIFIED_CONFLICT_HANDLING */
                                                  &is_commit_done, old_booking_type))
                    {
                        int_status = PPM_INT_STATUS_OK;
                    }

                    PPM_LOG_INFO(("BOOKING COMMIT is_commit_done = [%d]", is_commit_done));
                }
            } while (0);

            PPM_FREE(synopsis);
        }

        PPM_FREE(booking_info);
    }

    /* if content_identifier is NULL it will not be updated.*/
    if ((PPM_INT_STATUS_OK == int_status) && (TRUE == is_commit_done) &&
            (NULL != content_identifier))
    {

#ifdef ENABLE_SYNC_LOCAL_PLANNER_TO_CLOUD
        device_content_ref.program_id = (unsigned char *)xtv_booked_event_loc.loc.xtv_prog_id;
        device_content_ref.device_id = "me";

        CU_CreateContentIdentifier(CU_CONTENT_SOURCE_DEVICE,
                            CU_CONTENT_TYPE_PVR, &device_content_ref, content_identifier,
                            MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
#else
        content_ref.program_id = (unsigned char *)xtv_booked_event_loc.loc.xtv_prog_id;
        CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,
                CU_CONTENT_TYPE_PVR, &content_ref,
                content_identifier, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
#endif
    }

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

/******************************************************************************
*  Function Name : PPM_LocalAgent_AddSeriesBooking
******************************************************************************/
/*!
*  \brief         PPM Add new Series booking
*
*  \param[in]     request_handle   - PPM request handle.
*  \param[in]     int_params       - PPM internal structure containing all params
*                                    for Series booking.
*  \param[in]     xtv_booking_type - xtv booking type for series,
*                                    XTV_BOOKING_TYPE_SERIES.
*
*  \param[out]   content_identifier   - Destination content identifier
*
*  \return        PPM_INT_STATUS_OK     - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_LocalAgent_AddSeriesBooking(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params,
                                XTV_BOOKING_TYPE                xtv_booking_type,
                                UBYTE                          *content_identifier)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    XSTATUS xstatus = XSTATUS_ERROR;
    XSIGNUP_ID signup_id = ILLEGAL_XSIGNUP_ID;
    XTV_BOOKING_STATUS booking_state = 0;
    XTV_BOOKING_TYPE old_booking_type = XTV_BOOKING_TYPE_UNKNOWN;
    XBOOL is_commit_done = XFALSE;
    LOCATOR xtv_booked_event_loc = {0};
    UBYTE event_title[EPGE_NV_MAX_EVENT_NAME_SIZE + PREFIX_AND_TER_LEN] = {0};
    UBYTE srv_title[MAX_DVB_TITLE + 1] = {0};
    PPM_LOCAL_AGENT_EVENT_BOOKING_INFO *booking_info = NULL;
    UBYTE *synopsis = NULL;
    ULONG series_id = 0;
    CU_GROUP_CONTENT_REF content_ref = {0};

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_AddSeriesBooking"));
    PPM_LOG_FN_ENTRY();

    booking_info = (PPM_LOCAL_AGENT_EVENT_BOOKING_INFO *) PPM_Malloc(sizeof(PPM_LOCAL_AGENT_EVENT_BOOKING_INFO));
    if(NULL == booking_info)
    {
        PPM_LOG_ERROR(("Malloc [%ld] bytes for booking_info Falied",
                       sizeof(PPM_LOCAL_AGENT_EVENT_BOOKING_INFO)));
        int_status = PPM_INT_STATUS_NOT_ENOUGH_MEMORY;
    }
    else
    {
        if (NULL == (synopsis = PPM_Malloc(sizeof(UBYTE) * PPM_MAX_SYNOPSIS_SZ)))
        {
            PPM_LOG_ERROR(("Malloc [%ld] bytes for synopsis Falied",
                           (sizeof(UBYTE) * PPM_MAX_SYNOPSIS_SZ)));
            int_status = PPM_INT_STATUS_NOT_ENOUGH_MEMORY;
        }
        else
        {
            booking_info->info.dvb_event_info.event_info.evt_grid.event_title =
                event_title;
            booking_info->info.dvb_event_info.event_info.evt_grid.synopsis = synopsis;
            booking_info->info.dvb_event_info.ext_service_info.title = srv_title;

            do
            {
                booking_info->xtv_booking_option.event_booking_priority =
                    CLIENT_GetUserExplicitEventBookingPriority();
                booking_info->xtv_booking_option.event_disk_partition_type = XQUOTA_ID_USER;
                booking_info->xtv_booking_option.event_booking_type = xtv_booking_type;

                int_status = LocalAgent_GetBookingParams(int_params, booking_info);

                if (PPM_INT_STATUS_OK != int_status)
                {
                    break;
                }

                xstatus =
                    LPS_API_BookEvent(&(booking_info->info.dvb_event_info),
                                      &(booking_info->xtv_booking_option),
                                      &xtv_booked_event_loc, &booking_state,
                                      &old_booking_type);

                PPM_LOG_INFO(("LPS_API_BookEvent xstatus = [%d], booking_state = [%d]",
                              xstatus, booking_state));

                if (XSTATUS_OK != xstatus)
                {
                    int_status = PPM_LA_MAP2_PPMRequestStatus(booking_state);
                    break;
                }

                /* Conflict check is not required for series booking    */
                /* Commit booking ignoring all conflicts                */
                xstatus =
                    LPS_API_CommitBookedEvent(XTV_BOOKING_TYPE_SERIES, booking_state,
                                              &xtv_booked_event_loc,
                                              XTV_EVENT_BOOKING_COMMIT_OPTION_IGNORE_ALL_CONFLICT,
                                              &is_commit_done, old_booking_type);

                PPM_LOG_INFO(("LPS_API_CommitBookedEvent xstatus = [%d], is_commit_done = [%d]",
                              xstatus, is_commit_done));

                if ((XSTATUS_OK == xstatus) && (XTRUE == is_commit_done))
                {
                    xstatus =
                        LPS_API_XSeriesBookSeries(&xtv_booked_event_loc, &signup_id);

                    PPM_LOG_INFO(("LPS_API_XSeriesBookSeries xstatus = [%d], signup_id = [%lu]",
                                  xstatus, signup_id));
                }

                int_status = (xstatus == XSTATUS_OK) ? PPM_INT_STATUS_OK : PPM_INT_STATUS_NOT_OK;
            } while (0);

            PPM_FREE(synopsis);
        }

        PPM_FREE(booking_info);
    }

    /* if content_identifier is NULL it will not be updated.*/
    if ((PPM_INT_STATUS_OK == int_status) && (NULL != content_identifier))
    {
        if (XSTATUS_OK == LPS_API_XSignupGetGroupIdFromSignupId(
                        signup_id, XTV_COLLECTION_TYPE_SERIES, &series_id))
        {
            content_ref.series_id = &series_id;
            content_ref.signup_id = &signup_id;
            CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,
                    CU_CONTENT_TYPE_GROUP, &content_ref,
                    content_identifier, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
        }
        else
        {
            PPM_LOG_ERROR(("LPS_API_XSignupGetGroupIdFromSignupId failed"));
        }
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*  Function Name : PPM_LocalAgent_AddOnceManualBooking
******************************************************************************/
/*!
*  \brief         PPM Add Once Manual / TBR booking.
*
*  \param[in]     request_handle   - PPM request handle.
*  \param[in]     int_params       - PPM internal structure containing all params
*                                    for Manual Once booking.
*  \param[in]     xtv_booking_type - xtv booking type for manual record,
*                                    XTV_BOOKING_TYPE_MANUAL_RECORD.
*
*  \param[out]   content_identifier   - Destination content identifier
*
*  \return        PPM_INT_STATUS_OK     - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_LocalAgent_AddOnceManualBooking(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params,
                                XTV_BOOKING_TYPE                xtv_booking_type,
                                UBYTE                          *content_identifier)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_LOCAL_AGENT_EVENT_BOOKING_INFO *booking_info = NULL;
    UBYTE srv_title[MAX_DVB_TITLE + 1] = {0};
    LOCATOR xtv_event_loc = {0};
    XTV_BOOKING_STATUS booking_state = {0};
    XSTATUS xstatus = XSTATUS_ERROR;
    XBOOL commit = XFALSE;
    CU_PVR_CONTENT_REF content_ref = {0};

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_AddOnceManualBooking"));
    PPM_LOG_FN_ENTRY();

    booking_info = (PPM_LOCAL_AGENT_EVENT_BOOKING_INFO *) PPM_Malloc(sizeof(PPM_LOCAL_AGENT_EVENT_BOOKING_INFO));

    if(NULL == booking_info)
    {
        PPM_LOG_ERROR(("Malloc [%ld] bytes for booking_info Falied",
                       sizeof(PPM_LOCAL_AGENT_EVENT_BOOKING_INFO)));
        int_status = PPM_INT_STATUS_NOT_ENOUGH_MEMORY;
    }
    else
    {
        booking_info->info.dvb_event_info.ext_service_info.title = srv_title;

        booking_info->xtv_booking_option.event_booking_priority =
            CLIENT_GetUserExplicitEventBookingPriority();
        booking_info->xtv_booking_option.event_disk_partition_type = XQUOTA_ID_USER;
        booking_info->xtv_booking_option.event_booking_type =
            XTV_BOOKING_TYPE_MANUAL_RECORD;

        /* 01. Parse PPM request params to get booking info */
        if (PPM_INT_STATUS_OK !=
            (int_status = LocalAgent_GetBookingParams(int_params, booking_info)))
        {
            PPM_LOG_ERROR(("PPM Booking Params, parsing failed"));
        }
        /* 02. Book Once TBR */
        else if (XSTATUS_OK !=
                 LPS_API_ManrecBookOnceManualRecord(&booking_info->info.dvb_event_info,
                                                    &booking_info->xtv_booking_option,
                                                    &xtv_event_loc,
                                                    &booking_state))
        {
            /* TBR Booking failed, return request status */
            int_status =
                    PPM_LA_MAP2_PPMRequestStatus(booking_state);
        }
        else
        {
            /* Conflict will be checked with URCM even before TBR booking is attempted */
            /* Commit booking, ignoring conflicts.                                     */

            /* 03. TBR booking is successfull, commit the booking */
            xstatus =
                LPS_API_CommitBookedEvent(XTV_BOOKING_TYPE_MANUAL_RECORD,
                                          booking_state, &xtv_event_loc,
                                          XTV_EVENT_BOOKING_COMMIT_OPTION_IGNORE_ALL_CONFLICT,
                                          &commit, XTV_BOOKING_TYPE_UNKNOWN);

            PPM_LOG_INFO(("TBR Commit status = [%d], is_commit = [%d]",
                          xstatus, commit));

            int_status = (XSTATUS_OK == xstatus) ? PPM_INT_STATUS_OK : PPM_INT_STATUS_NOT_OK;
        }

        PPM_FREE(booking_info);
    }

    /* if content_identifier is NULL it will not be updated.*/
    if ((PPM_INT_STATUS_OK == int_status) && (TRUE == commit) &&
            (NULL != content_identifier))
    {
        content_ref.program_id = (unsigned char *)xtv_event_loc.loc.xtv_prog_id;
        CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,
                            CU_CONTENT_TYPE_PVR, &content_ref,
                            content_identifier, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*  Function Name : PPM_LocalAgent_AddRecurringManualBooking
******************************************************************************/
/*!
*  \brief         PPM Add recurring Manual / TBR booking.
*
*  \param[in]     request_handle   - PPM request handle.
*  \param[in]     int_params       - PPM internal structure containing all params
*                                    for Manual recurrence booking.
*  \param[in]     xtv_booking_type - xtv booking type for manual record,
*                                    XTV_BOOKING_TYPE_MANUAL_RECORD.
*
*  \param[out]   content_identifier   - Destination content identifier
*
*  \return        PPM_INT_STATUS_OK     - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_LocalAgent_AddRecurringManualBooking(
                                PPM_API_REQUEST_HANDLE        request_handle,
                                PPM_INT_PARAMS                *int_params,
                                XTV_BOOKING_TYPE              xtv_booking_type,
                                UBYTE                        *content_identifier)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_LOCAL_AGENT_EVENT_BOOKING_INFO *booking_info = NULL;
    UBYTE srv_title[MAX_DVB_TITLE + 1] = {0};
    XTV_COLLECTION_INFO xtv_collection_info = {0};
    XTV_BOOKING_STATUS booking_state = {0};
    CU_GROUP_CONTENT_REF content_ref = {0};

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_AddRecurringManualBooking"));
    PPM_LOG_FN_ENTRY();

    booking_info = (PPM_LOCAL_AGENT_EVENT_BOOKING_INFO *) PPM_Malloc(sizeof(PPM_LOCAL_AGENT_EVENT_BOOKING_INFO));

    if(NULL == booking_info)
    {
        PPM_LOG_ERROR(("Malloc [%ld] bytes for booking_info Falied",
                       sizeof(PPM_LOCAL_AGENT_EVENT_BOOKING_INFO)));
        int_status = PPM_INT_STATUS_NOT_ENOUGH_MEMORY;
    }
    else
    {
        booking_info->info.dvb_event_info.ext_service_info.title = srv_title;

        booking_info->xtv_booking_option.event_booking_priority =
            CLIENT_GetDefaultRecurringBookingPriority();

        booking_info->xtv_booking_option.event_disk_partition_type = XQUOTA_ID_USER;
        booking_info->xtv_booking_option.event_booking_type =
            XTV_BOOKING_TYPE_MANUAL_RECORD;

        /* Do status check here */
        int_status = LocalAgent_GetBookingParams(int_params, booking_info);

        if (PPM_INT_STATUS_OK == int_status)
        {

            if (XSTATUS_OK ==
                LPS_API_ManrecBookRecurranceManualRecord(
                                    &(booking_info->info.dvb_event_info.event_loc),
                                    &(booking_info->xtv_booking_option),
                                    &booking_state,
                                    &xtv_collection_info))
            {
                int_status = PPM_INT_STATUS_OK;
                PPM_LOG_INFO(("Recurrence TBR booking Success"));
            }
            else
            {
                int_status = PPM_LA_MAP2_PPMRequestStatus(booking_state);
                PPM_LOG_ERROR(("Recurrence TBR booking Failed, reason = [%d]",
                               int_status));
            }
        }

        PPM_FREE(booking_info);
    }

    /* if content_identifier is NULL it will not be updated.*/
    if ((PPM_INT_STATUS_OK == int_status) && (NULL != content_identifier))
    {
        content_ref.signup_id = &xtv_collection_info.signup_id;
        CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,
                CU_CONTENT_TYPE_GROUP, &content_ref,
                content_identifier, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

#ifdef FEATURE_IP_PDL
/******************************************************************************
*  Function Name : PPM_LocalAgent_AddIPEventBooking
******************************************************************************/
/*!
*  \brief         PPM Add new IP booking (Book for content download)
*
*  \param[in]     request_handle   - PPM request handle.
*  \param[in]     int_params       - PPM internal structure containing all params
*                                    for IP Event booking.
*  \param[in]     xtv_booking_type - xtv booking type for content download,
*                                    XTV_BOOKING_TYPE_CONTENT_DOWNLOAD.
*
*  \return        PPM_INT_STATUS_OK     - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_LocalAgent_AddIPEventBooking(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params,
                                XTV_BOOKING_TYPE                xtv_booking_type,
                                UBYTE                          *content_identifier)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_LOCAL_AGENT_EVENT_BOOKING_INFO *booking_info = NULL;
    LOCATOR booked_xtv_locator = {0};
    XBOOL is_commit_done = XFALSE;
    XTV_BOOKING_STATUS booking_state = {0};
    ULONG no_of_items = 0;
    CU_PVR_CONTENT_REF content_ref = {0};
    CLIENT_PDL_SETTINGS pdl_settings = { 0 };
    PPM_API_IP_EVENT_INFO *ip_event_info = NULL;

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_AddIPEventBooking"));
    PPM_LOG_FN_ENTRY();

    booking_info = (PPM_LOCAL_AGENT_EVENT_BOOKING_INFO *) PPM_Malloc(sizeof(PPM_LOCAL_AGENT_EVENT_BOOKING_INFO));

    if(NULL == booking_info)
    {
        PPM_LOG_ERROR(("Malloc [%ld] bytes for booking_info Falied",
                       sizeof(PPM_LOCAL_AGENT_EVENT_BOOKING_INFO)));
        int_status = PPM_INT_STATUS_NOT_ENOUGH_MEMORY;
    }
    else
    {
        do
        {
            if (OK != CLIENT_GetDefaultPDLSettings(&pdl_settings))
            {
                PPM_LOG_ERROR(("Unable to read PDL settings"));
                int_status = PPM_INT_STATUS_NOT_OK;
                break;
            }

            if ((NULL == int_params) || (NULL == int_params->req_params.add) ||
                (NULL == (ip_event_info = (int_params->common_params)->ip_event_info)))
            {
                PPM_LOG_ERROR(("Invalid parameter"));
                int_status = PPM_INT_STATUS_INVALID_PARAMETER;
                break;
            }

            if ((PPM_API_CONTENT_TYPE_TRAILERS != ip_event_info->event_content_type) &&
                (PPM_API_CONTENT_TYPE_MARKETING_VIDEO != ip_event_info->event_content_type) &&
                (PPM_API_CONTENT_TYPE_HELP_VIDEO != ip_event_info->event_content_type))
            {
                /* Do not check for download list size if the content is trailer,
                   marketing or help videos */
                int_status = GetNumberOfSessionListItems(&no_of_items);

                if ((PPM_INT_STATUS_OK == int_status)
                    && (no_of_items >= pdl_settings.max_download_list_size))
                {
                    PPM_LOG_ERROR(("Exceeding MAX PDL sessions"));
                    int_status = PPM_INT_STATUS_MAXIMUM_SESSIONS;
                    break;
                }
            }

            booking_info->xtv_booking_option.event_booking_priority =
                CLIENT_GetUserExplicitEventBookingPriority();

            booking_info->xtv_booking_option.event_disk_partition_type = XQUOTA_ID_USER;
            booking_info->xtv_booking_option.event_booking_type =
                XTV_BOOKING_TYPE_CONTENT_DOWNLOAD;

            if (PPM_INT_STATUS_OK !=
                (int_status = LocalAgent_GetBookingParams(int_params, booking_info)))
            {
                PPM_LOG_ERROR(("Get booking params failed"));
            }
            else if (XSTATUS_OK !=
                     LPS_API_BookIPEvent(&(booking_info->info.ip_event_info),
                                         &(booking_info->xtv_booking_option),
                                         &booked_xtv_locator,
                                         &booking_state))
            {
                PPM_LOG_ERROR(("IP Event booking failed"));
                int_status =
                    PPM_LA_MAP2_PPMRequestStatus(booking_state);

            }
            /* Conflict will be checked with URCM even before this call is made */
            /* Commit booking, ignoring conflicts.                              */
            else if (XSTATUS_OK !=
                    LPS_API_CommitBookedEvent(XTV_BOOKING_TYPE_CONTENT_DOWNLOAD,
                                              booking_state, &booked_xtv_locator,
                                              XTV_EVENT_BOOKING_COMMIT_OPTION_IGNORE_ALL_CONFLICT,
                                              &is_commit_done, XTV_BOOKING_TYPE_UNKNOWN))
            {
                PPM_LOG_ERROR(("IP Event commit failed"));
                int_status = PPM_INT_STATUS_NOT_OK;
            }
            else if (PPM_INT_STATUS_OK !=
                     (int_status = PPM_LocalAgent_MSPCreateSession(int_params,
                                                                   booked_xtv_locator.loc.xtv_prog_id)))
            {
                PPM_LOG_ERROR(("PDL Session creation failed"));

                /* Roll back the booking */
                LPS_API_CancelXTVEvent(&booked_xtv_locator, XTV_EVENT_CANCEL_OPTION_DELETE);
            }
            else
            {
                PPM_LOG_INFO(("PDL booking success"));
                int_status = PPM_INT_STATUS_OK;

#if defined (FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM) && defined(FEATURE_VOD_DLD_SUPPORT)
                /* Post Event Booked notification to PVR task to initiate image downloading */
                PVR_PostEventToPVRTask(EMD_PLANNER_EVENT_BOOKED_PROGRAM, (void *)&booked_xtv_locator.loc.xtv_prog_id,
                        sizeof(booked_xtv_locator.loc.xtv_prog_id));
#endif
            }

        } while (0);

        PPM_FREE(booking_info);
    }

    /* if content_identifier is NULL it will not be updated.*/
    if ((PPM_INT_STATUS_OK == int_status) && (TRUE == is_commit_done) &&
            (NULL != content_identifier))
    {
        content_ref.program_id = (unsigned char *)booked_xtv_locator.loc.xtv_prog_id;
        CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,
                                   CU_CONTENT_TYPE_PVR, &content_ref,
                                   content_identifier,
                                   MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
    }

    PPM_LOG_FN_EXIT(int_status);

    return (int_status);
}

/******************************************************************************
*  Function Name : GetNumberOfSessionListItems
******************************************************************************/
/*!
*  \brief         Get session list items count.
*
*  \param[out]    no_of_items   - session list items count.
*
*  \return        PPM_INT_STATUS_OK     - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS GetNumberOfSessionListItems(ULONG *no_of_items)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    MSP_VIEW_HANDLE view_handle = 0;
    MSP_VIEW_CREATE_PARAMS view_params = {0};
    MSP_STATUS msp_status = MSP_STATUS_ERR;
    BOOL recording_allowed = FALSE;
    List session_handle_list = NULL;

    PPM_DECLARE_FUNCTION(("GetNumberOfSessionListItems"));
    PPM_LOG_FN_ENTRY();

    session_handle_list = List_New();
    if (NULL != session_handle_list)
    {
        view_params.client_id = MSP_CLIENT_ID_ALL;
        view_params.sess_filter = E_FILTER_CLIENT_ALL_SESSIONS;
        view_params.sess_sort_order = E_SORT_NONE;

        msp_status =
            MSP_CreateSessionViewHandle(view_params, &view_handle,
                                        &recording_allowed);

        PPM_LOG_INFO(("MSP_CreateSessionViewHandle msp_status : %ld", msp_status));

        if (MSP_STATUS_OK == msp_status)
        {
            msp_status = MSP_GetSessionList(view_handle, session_handle_list);
        }

        PPM_LOG_INFO(("MSP_GetSessionList msp_status : %ld", msp_status));

        if (MSP_STATUS_OK == msp_status)
        {
            *no_of_items = List_GetNumberOfItems(session_handle_list);
            int_status = PPM_INT_STATUS_OK;
        }

        MSP_DestroySessionViewHandle(view_handle);
        List_Delete(session_handle_list);
    }

    PPM_LOG_RETURN(("status = [%d], no_of_items = [%lu]", int_status,*no_of_items));
    return int_status;
}
#endif

#ifdef ENABLE_SYNC_AND_GO
static PPM_INT_STATUS PPM_LocalAgent_AddTranscodeBooking(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params,
                                XTV_BOOKING_TYPE                xtv_booking_type,
                                UBYTE                          *content_identifier)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    uint32_t xtv_program_id = 0 ;
    LPS_TRANSCODE_BOOKING_OPTIONS booking_options = {0};
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
    uint32_t series_id = 0 ;
    uint32_t signup_hdl = 0;
#endif
    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_AddTranscodeBooking"));
    PPM_LOG_FN_ENTRY();

    do
    {
        if ((NULL == int_params) || (NULL == int_params->req_params.add) || (NULL == content_identifier))
        {
            PPM_LOG_ERROR(("Invalid parameter"));
            int_status = PPM_INT_STATUS_INVALID_PARAMETER;
            break;
        }

        if (XTV_BOOKING_TYPE_TRANSCODE == xtv_booking_type)
        {
            if (OK == CU_GetContentReference(int_params->content_identifier,
                                               CU_GET_REF_TYPE_PROGRAM_ID,
                                               (void*)&xtv_program_id,
                                               sizeof(xtv_program_id)))
            {
                booking_options.transcode_event_property.source_id = xtv_program_id;
                booking_options.xtv_book_type = XTV_BOOKING_TYPE_TRANSCODE;
                booking_options.option = XTV_SERIES_TRANSCODE_BOOK_OPTION_NONE;
            }
            else
            {
                PPM_LOG_ERROR(("Invalid parameter"));
                int_status = PPM_INT_STATUS_INVALID_PARAMETER;
                break;
            }

        }
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
        else if (XTV_BOOKING_TYPE_SERIES_TRANSCODE == xtv_booking_type)
        {
            if ((OK == CU_GetContentReference(int_params->content_identifier,
                                               CU_GET_REF_TYPE_SERIES_ID, (void*)&series_id,sizeof(series_id))) &&
                 (OK == CU_GetContentReference(int_params->content_identifier,
                                               CU_GET_REF_TYPE_SIGNUP_ID, (void*)&signup_hdl,sizeof(signup_hdl))))
            {
                booking_options.transcode_event_property.series_id = series_id;
                booking_options.transcode_event_property.source_id = signup_hdl;
                booking_options.xtv_book_type = XTV_BOOKING_TYPE_SERIES_TRANSCODE;
                booking_options.option = XTV_SERIES_TRANSCODE_BOOK_OPTION_TO_BE_REC_N_EXT_SERIES_REC;
            }
            else
            {
                PPM_LOG_ERROR(("Invalid parameter"));
                int_status = PPM_INT_STATUS_INVALID_PARAMETER;
                break;
            }
        }
#endif
        else
        {
            PPM_LOG_ERROR(("Invalid parameter"));
            int_status = PPM_INT_STATUS_INVALID_PARAMETER;
            break;
        }

        booking_options.transcode_event_property.profile_id = (int_params->common_params)->session_config->cfg.transcode.profile_id;

        memcpy(&booking_options.transcode_event_property.audio_lang[0],
               (int_params->common_params)->audio_lang.pString,
               (sizeof (booking_options.transcode_event_property.audio_lang) > (int_params->common_params)->audio_lang.string_len) ?
               (int_params->common_params)->audio_lang.string_len : sizeof(booking_options.transcode_event_property.audio_lang));
        memcpy(&booking_options.transcode_event_property.subt_lang[0],
              (int_params->common_params)->subt_lang.pString,
              (sizeof (booking_options.transcode_event_property.subt_lang) > (int_params->common_params)->subt_lang.string_len) ?
              (int_params->common_params)->subt_lang.string_len : sizeof(booking_options.transcode_event_property.subt_lang));

        PPM_LOG_INFO(("profile_id [%lu], Audio Lang selected [%s], Subtitle Lang Selected [%s]",\
                            booking_options.transcode_event_property.profile_id,\
                            booking_options.transcode_event_property.audio_lang[0],\
                            booking_options.transcode_event_property.subt_lang[0]));

        if (XTV_BOOKING_TYPE_TRANSCODE == xtv_booking_type)
        {
            int_status = AddTranscodeEventBooking(&booking_options,int_params,content_identifier);
        }
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
        else if (XTV_BOOKING_TYPE_SERIES_TRANSCODE == xtv_booking_type)
        {
            int_status = AddTranscodeSeriesBooking(&booking_options,content_identifier);
        }
#endif
    } while (0);

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

static PPM_INT_STATUS AddTranscodeEventBooking( LPS_TRANSCODE_BOOKING_OPTIONS  *booking_options,
                                                PPM_INT_PARAMS                 *int_params,
                                                UBYTE                          *content_identifier)
{
    PPM_DECLARE_FUNCTION(("AddTranscodeEventBooking"));
    PPM_LOG_FN_ENTRY();

    uint32_t xtv_status = XSTATUS_OK;
    ULONG transcode_id = 0;
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    CU_PVR_CONTENT_REF content_ref = {0};

    xtv_status = LPS_API_BookTranscodeEx(booking_options, &transcode_id);

    if (XSTATUS_OK != xtv_status)
    {
        if (XCATALOG_WARN_PROGRAM_ALREADY_EXIST == xtv_status)
        {
            PPM_LOG_ERROR(("Booking Transcode event already exist"));
            int_status = PPM_INT_STATUS_ALREADY_BOOKED;
        }
        else if (XCATALOG_WARN_DIDNT_FIND_BY_ID == xtv_status)
        {
            PPM_LOG_ERROR(("Booking Transcode event failed because source content not found"));
            int_status = PPM_INT_STATUS_RESOURCE_DOES_NOT_EXIST;
        }
        else if (XCATALOG_ERR_DB_FULL == xtv_status)
        {
            PPM_LOG_ERROR(("Booking Transcode event failed because transcode db is full"));
            int_status = PPM_INT_STATUS_MAXIMUM_BOOKINGS;
        }
        else
        {
            PPM_LOG_ERROR(("Booking Transcode event failed"));
            int_status = PPM_INT_STATUS_NOT_OK;
        }
    }
    else if (PPM_INT_STATUS_OK !=
             (int_status = PPM_LocalAgent_MSPCreateSession(int_params,transcode_id)))
    {
        PPM_LOG_ERROR(("Transcode MSP Session creation failed"));
    }
    else
    {
        PPM_LOG_INFO(("Transcode booking success -- Transcode ID[%lu]",
            transcode_id));
        int_status = PPM_INT_STATUS_OK;
    }

    if (PPM_INT_STATUS_OK == int_status)
    {
        content_ref.program_id = (unsigned char *)transcode_id;
        CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,
                                   CU_CONTENT_TYPE_PVR, &content_ref,
                                   content_identifier,
                                   MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
    }

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}


#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT

static PPM_INT_STATUS AddTranscodeSeriesBooking( LPS_TRANSCODE_BOOKING_OPTIONS *booking_options,
                                                 UBYTE                          *content_identifier)

{
    PPM_DECLARE_FUNCTION(("AddTranscodeSeriesBooking"));
    PPM_LOG_FN_ENTRY();

    uint32_t xtv_status = XSTATUS_OK;
    ULONG trans_signup_id = 0;
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    CU_GROUP_CONTENT_REF grp_cont_ref = {0};

    xtv_status = LPS_API_BookTranscodeEx(booking_options,&trans_signup_id);

    if (XSTATUS_OK != xtv_status)
    {
        if (XCATALOG_WARN_PROGRAM_ALREADY_EXIST == xtv_status)
        {
            PPM_LOG_ERROR(("Transcode series already exist"));
            int_status = PPM_INT_STATUS_ALREADY_BOOKED;
        }
        else if (XCATALOG_WARN_DIDNT_FIND_BY_ID == xtv_status)
        {
            PPM_LOG_ERROR(("Series transcode booking failed because source content not found"));
            int_status = PPM_INT_STATUS_RESOURCE_DOES_NOT_EXIST;
        }
        else if (XCATALOG_ERR_DB_FULL == xtv_status)
        {
            PPM_LOG_ERROR(("Series transcode booking failed because transcode db is full"));
            int_status = PPM_INT_STATUS_MAXIMUM_BOOKINGS;
        }
        else
        {
            PPM_LOG_ERROR(("Series transcode booking failed"));
            int_status = PPM_INT_STATUS_NOT_OK;
        }
    }
    else
    {
        PPM_LOG_INFO(("Series transcode booking success -- Transcode signup ID[%lu]",
            trans_signup_id));
        int_status = PPM_INT_STATUS_OK;
    }
    if (PPM_INT_STATUS_OK == int_status)
    {
        grp_cont_ref.series_id = &(booking_options->transcode_event_property.series_id);
        grp_cont_ref.signup_id = &trans_signup_id;
        CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,
                 CU_CONTENT_TYPE_GROUP, &grp_cont_ref,content_identifier,
                 MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
    }
    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}
#endif
#endif
