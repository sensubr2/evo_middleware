/*****************************************************************************
 *  Copyright (c) 2013  : CISCO
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        : PPM
 *  Task/Module Name    : PPM NPVR Agent
 *  File Name           : ppm_npvr_agent_booking.c
 *  Author              : Dilip Kumar
 *  Originated          :
 *
 *  Description         : PPM nPVR Agent Booking (ADD) implementation
 *
 ******************************************************************************/

/* Standard Includes */
#include <stdint.h>
#include <nds/xstd.h>

/* HDI Includes */
#include "type.h"
#include "device.h"

/* General Includes */
#include "system_common.h"
#include "diag_log.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "systemutil_thread.h"
#include "systemitc_common.h"

/* API Includes */
#include "apippm.h"
#include "ppsc_api.h"
#include "content_util.h"
#include "dp_db_planner.h"

/* Internal Includes */
#include "ppm_internal.h"
#include "ppm_param.h"
#include "ppm_util.h"
#include "ppm_mem.h"
#include "ppm_npvr_agent.h"
#include "ppm_npvr_agent_int.h"
#include "ppm_npvr_agent_booking.h"

#include "json_parser_util_api.h"
#include "pvr_parse_catalog_item_util.h"

#include "ppm_npvr_agent_util.h"
#include "ppm_npvr_agent_db.h"

#define PPM_PPS_NUM_REMINDER_BOOKING_PARAMS         (3U)    /* Maximum Number of Reminder booking params to be set with PPSC.
                                                               The content id, PVR source, recurrence type(currently 'once' only supported) are required for reminder booking. */

#define PPM_PPS_NUM_REC_EVENT_BASED_BOOKING_PARAMS  (40U)    /* Maximum Number of Event based recording booking params to be set with PPSC.
                                                               The parameters required are content id, pvr source, lock, keep, ignore conflicts, recurrence type. */

#define PPM_PPS_NUM_REC_TIME_BASED_BOOKING_PARAMS   (20U)    /* Maximum Number of Time based recording booking params to be set with PPSC.
                                                               The parameters required are content id, pvr source, lock, keep, ignore conflicts, recurrence type and
                                                               Tbr information */

#define PPM_PPS_NUM_MANDATORY_BOOKING_PARAMS        (1U)    /* Number of Manadatory booking params to be set with PPSC.
                                                               The content id is only mandatory param required for addition. */

#define PPM_NPVR_PPSC_PVR_SOURCE_STR                "nPVR"  /* PPS PVR Source string to be set with PPSC. */

static PPM_INT_STATUS PPM_nPVRAgent_AddEventBooking(
                                PPSC_API_REQUEST_HANDLE         ppsc_req_hdl,
                                PPM_INT_PARAMS                 *int_params,
                                PPM_API_BOOKING_TYPE            booking_type,
                                PPM_API_BOOKING_STRATEGY        booking_strategy,
                                uint32_t                        prog_id);

static PPM_INT_STATUS PPM_nPVRAgent_SetPVRSource(PPSC_API_REQUEST_PARAM *p_booking_param);

static PPM_INT_STATUS PPM_nPVRAgent_UpdateRecordParams(PPM_API_BOOKING_STRATEGY booking_strategy,
                                                       PPM_INT_PARAMS                 *int_params,
                                                       PPSC_API_REQUEST_PARAMETERS *ppsc_req_params);

static PPM_INT_STATUS PPM_nPVRAgent_UpdateReminderParams(PPM_API_BOOKING_STRATEGY booking_strategy,
                                                       PPM_INT_PARAMS                 *int_params,
                                                       PPSC_API_REQUEST_PARAMETERS *ppsc_req_params);

static PPM_INT_STATUS PPM_nPVRAgent_UpdateEventBasedRecordParams(PPM_INT_PARAMS                 *int_params,
                                                                 PPSC_API_REQUEST_PARAMETERS *ppsc_req_params);

static PPM_INT_STATUS PPM_nPVRAgent_UpdateTimeBasedRecordParams(PPM_INT_PARAMS                 *int_params,
                                                                PPSC_API_REQUEST_PARAMETERS *ppsc_req_params);

static PPM_INT_STATUS PPM_nPVRAgent_ConverttoPPSCBookingParams(PPM_API_BOOKING_TYPE booking_type,
                                                               PPM_API_BOOKING_STRATEGY booking_strategy,
                                                               PPM_INT_PARAMS   *int_params,
                                                               PPSC_API_REQUEST_PARAMETERS *ppsc_req_params);

static PPM_INT_STATUS PPM_nPVRAgent_RequestEventBooking(
                                PPM_INT_PARAMS                 *int_params,
                                PPM_API_BOOKING_TYPE            booking_type,
                                PPM_API_BOOKING_STRATEGY        booking_strategy,
                                PPSC_API_REQUEST_HANDLE        *p_ppsc_req_hdl);

/******************************************************************************
*
*  Function Name : PPM_nPVRAgent_AddBooking
*
******************************************************************************/
/*!
*  \brief         This function will add and perform booking request.
*
*  \param[out]    p_npvr_agent_req_sess - Reference to NPVR Agent Session.
*  \param[in]     request_count - Number of requested items.
*  \param[in]     int_params_arr - Reference to array of internal PPM params.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_nPVRAgent_AddBooking(PPM_NPVR_AGENT_REQUEST_SESSION *p_npvr_agent_req_sess,
                                         uint32_t request_count,
                                         PPM_INT_PARAMS_ARR *int_params_arr)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_API_BOOKING_TYPE booking_type = PPM_API_BOOKING_TYPE_START;
    PPM_API_BOOKING_STRATEGY booking_strategy = PPM_API_BOOKING_STRATEGY_START;
    PPM_API_BOOKING_RECURRENCE booking_recurrence = PPM_API_BOOKING_RECURRENCE_START;
    uint32_t l_indx = 0;
    bool is_auto_tune = false;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_AddBooking"));
    PPM_LOG_FN_ENTRY();

    p_npvr_agent_req_sess->p_ppsc_req_hdl = PPM_Malloc(request_count*sizeof(PPSC_API_REQUEST_HANDLE));

    if(NULL != p_npvr_agent_req_sess->p_ppsc_req_hdl)
    {
        /* Initialise response status to PPM_INT_STATUS_OK. */
        p_npvr_agent_req_sess->resp_status = PPM_INT_STATUS_OK;

        for (l_indx = 0; l_indx < request_count; l_indx++)
        {
            p_npvr_agent_req_sess->p_ppsc_req_hdl[l_indx] = PPSC_API_INVALID_REQUEST_HANDLE;
        }

        for (l_indx = 0; l_indx < request_count; l_indx++)
        {
            int_status =
                PPM_PARAM_GetBookingProperties(int_params_arr[l_indx],
                                                &booking_type,
                                                &booking_strategy,
                                                &booking_recurrence,
                                                &is_auto_tune);
            if (PPM_INT_STATUS_OK != int_status)
            {
                PPM_LOG_ERROR(("Failed to get booking properties int_status - 0x%x", int_status));
                break;
            }

            switch (booking_type)
            {
                /* Event Booking */
                case PPM_API_BOOKING_TYPE_REMIND:
                case PPM_API_BOOKING_TYPE_RECORD:
                    int_status =
                        PPM_nPVRAgent_RequestEventBooking(int_params_arr[l_indx],
                                                          booking_type,
                                                          booking_strategy,
                                                          &(p_npvr_agent_req_sess->p_ppsc_req_hdl[l_indx]));
                break;

                default:
                    PPM_LOG_ERROR(("Invalid booking type - 0x%x", booking_type));
                break;
            }

            if (PPM_INT_STATUS_OK != int_status)
            {
                p_npvr_agent_req_sess->resp_status = int_status;
                PPM_LOG_ERROR(("Failed to add booking for item indx %d", l_indx));
                break;
            }
            p_npvr_agent_req_sess->num_active_ppsc_requests++;
        }

        /* In case of non zero ppsc requests and less than request count, callback
            should be provided only after receiving responses for ppsc requests. */
        if ((p_npvr_agent_req_sess->num_active_ppsc_requests) &&
            (request_count != p_npvr_agent_req_sess->num_active_ppsc_requests))
        {
            int_status = PPM_INT_STATUS_DEFER_EXEC_RESPONSE;
        }
    }
    else
    {
        PPM_LOG_ERROR(("Failed to allocate PPSC hdls memory"));
        int_status = PPM_INT_STATUS_NOT_ENOUGH_MEMORY;
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

static PPM_INT_STATUS PPM_nPVRAgent_RequestEventBooking(
                                PPM_INT_PARAMS                 *int_params,
                                PPM_API_BOOKING_TYPE            booking_type,
                                PPM_API_BOOKING_STRATEGY        booking_strategy,
                                PPSC_API_REQUEST_HANDLE        *p_ppsc_req_hdl)
{
    PPSC_API_STATUS ppsc_status = PPSC_API_STATUS_NOT_OK;
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPSC_API_REQUEST_HANDLE ppsc_req_hndl = 0;
    uint32_t prog_id = 0;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_RequestEventBooking"));
    PPM_LOG_FN_ENTRY();

    do
    {
        int_status = PPM_nPVRAgent_AddDBEntry(int_params, &prog_id);
        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("Failed to add DB entry"));
            break;
        }

        ppsc_status =
            PPSC_API_CreateRequest(PPSC_API_REQUEST_TYPE_ADD_BOOKING,
                                   &ppsc_req_hndl);

        if (PPSC_API_STATUS_OK != ppsc_status)
        {
            PPM_LOG_ERROR(("Failed to create PPSC request - status 0x%x",
                           ppsc_status));
            int_status = PPM_INT_STATUS_NOT_OK;
            break;
        }

        int_status =
            PPM_nPVRAgent_AddEventBooking(ppsc_req_hndl,
                                          int_params, booking_type,
                                          booking_strategy, prog_id);

        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("CDVR booking failed status = [%d]", int_status));
            break;
        }

        *p_ppsc_req_hdl = ppsc_req_hndl;
    } while(false);

    /* Clean up */
    if (PPM_INT_STATUS_OK != int_status)
    {
        PPM_UTIL_DeleteDVRContent(prog_id);

        if (0 != ppsc_req_hndl)
        {
            PPSC_API_DestroyRequest(ppsc_req_hndl);
        }
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgent_ConverttoPPSCBookingParams
*
******************************************************************************/
/*!
*  \brief         This function will convert PPM booking params to PPSC request
*                 parameters.
*
*  \param[in]     booking_type - Type of PPM booking.
*  \param[in]     booking_strategy - Strategy of Booking.
*  \param[in]     int_params - Reference to internal PPM params.
*  \param[out]    ppsc_req_params - Reference to PPSC request parameters.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_nPVRAgent_ConverttoPPSCBookingParams(PPM_API_BOOKING_TYPE booking_type,
                                                               PPM_API_BOOKING_STRATEGY booking_strategy,
                                                               PPM_INT_PARAMS   *int_params,
                                                               PPSC_API_REQUEST_PARAMETERS *ppsc_req_params)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_ConverttoPPSCBookingParams"));
    PPM_LOG_FN_ENTRY();

    switch (booking_type)
    {
        /* Event Booking */
        case PPM_API_BOOKING_TYPE_RECORD:
            int_status =
                PPM_nPVRAgent_UpdateRecordParams(booking_strategy, int_params, ppsc_req_params);
            break;

        case PPM_API_BOOKING_TYPE_REMIND:
            int_status =
                PPM_nPVRAgent_UpdateReminderParams(booking_strategy, int_params, ppsc_req_params);
            break;

        default:
            PPM_LOG_ERROR(("Invalid booking type - 0x%x", booking_type));
            break;
    }

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgent_AddEventBooking
*
******************************************************************************/
/*!
*  \brief          This function will perform addition of event booking for
                   recording or reminder.
*
*  \param[in]      ppsc_req_hdl - Handle of PPSC request.
*  \param[in]      int_params - Reference to Internal params.
*  \param[in]      booking_type - Type of PPM booking.
*  \param[in]      booking_strategy - Strategy of Booking.
*  \param[in]      prog_id - program id / row id of booking in PVR DB.
*
*  \return         PPM_INT_STATUS_OK - successful
*                  PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_nPVRAgent_AddEventBooking(
                                PPSC_API_REQUEST_HANDLE         ppsc_req_hdl,
                                PPM_INT_PARAMS                 *int_params,
                                PPM_API_BOOKING_TYPE            booking_type,
                                PPM_API_BOOKING_STRATEGY        booking_strategy,
                                uint32_t                        prog_id)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPSC_API_STATUS ppsc_status = PPSC_API_STATUS_NOT_OK;
    PPSC_API_REQUEST_PARAMETERS ppsc_req_params;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_AddEventBooking"));
    PPM_LOG_FN_ENTRY();

    memset(&ppsc_req_params, 0x00, sizeof(PPSC_API_REQUEST_PARAMETERS));

    ppsc_req_params.request_type = PPSC_API_REQUEST_TYPE_ADD_BOOKING;

    int_status = PPM_nPVRAgent_ConverttoPPSCBookingParams(booking_type, booking_strategy, int_params,
                                                          &ppsc_req_params);

    if (PPM_INT_STATUS_OK == int_status)
    {
        ppsc_status = PPSC_API_SetRequestParameters (ppsc_req_hdl, &ppsc_req_params);

        if (PPSC_API_STATUS_OK == ppsc_status)
        {
            ppsc_status = PPSC_API_PerformRequest(ppsc_req_hdl,
                                                  (PPSC_TAG)prog_id,
                                                  PPM_nPVRAgentPPSRequestCb);
        }
        else
        {
            PPM_LOG_ERROR(("Failed to set PPSC params ppsc_status - 0x%x", ppsc_status));
        }

        if (PPSC_API_STATUS_OK != ppsc_status)
        {
            PPM_LOG_ERROR(("Failed to add event booking ppsc_status - 0x%x", ppsc_status));
            int_status = PPM_INT_STATUS_NOT_OK;
        }

        (void)PPM_nPVRAgent_DestroyPPSCReqparams(&ppsc_req_params);
    }
    else
    {
        PPM_LOG_ERROR(("Failed to convert to PPSC params ppsc_status - 0x%x", ppsc_status));
    }

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgent_SetPVRSource
*
******************************************************************************/
/*!
*  \brief         This function will set PVR source as NPVR for the booking.
*
*  \param[out]     p_booking_param - Reference to PPSC booking params.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_nPVRAgent_SetPVRSource(PPSC_API_REQUEST_PARAM *p_booking_param)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    uint8_t *pvr_string = (uint8_t *)PPM_NPVR_PPSC_PVR_SOURCE_STR;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_SetPVRSource"));
    PPM_LOG_FN_ENTRY();

    p_booking_param->param.pvr_source = SYSTEMSTRING_NULL_HANDLE;
    if (SYSTEMSTRING_STATUS_OK == SYSTEMSTRING_Create(pvr_string, strlen((char *)pvr_string),
                                                      SYSTEMSTRING_ENCODING_UTF8,
                                                      SYSTEMLANG_ANY,
                                                      true,
                                                      &(p_booking_param->param.pvr_source)))
    {
        p_booking_param->param_type = PPSC_API_REQUEST_PARAM_TYPE_S_PVR_SOURCE;
        int_status = PPM_INT_STATUS_OK;
    }
    else
    {
        PPM_LOG_ERROR(("Failed to create pvr src sys string"));
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgent_UpdateRecordParams
*
******************************************************************************/
/*!
*  \brief         This function will update PPSC request params for recording
*                 booking request.
*
*  \param[in]     booking_strategy - Strategy of Booking.
*  \param[in]      int_params - Reference to Internal params.
*  \param[out]    ppsc_req_params - Reference to PPSC request params.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_nPVRAgent_UpdateRecordParams(PPM_API_BOOKING_STRATEGY booking_strategy,
                                                       PPM_INT_PARAMS                 *int_params,
                                                       PPSC_API_REQUEST_PARAMETERS *ppsc_req_params)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_UpdateRecordParams"));
    PPM_LOG_FN_ENTRY();

    if (PPM_API_BOOKING_STRATEGY_SCHEDULE == booking_strategy)
    {
        int_status = PPM_nPVRAgent_UpdateEventBasedRecordParams(int_params, ppsc_req_params);
    }
    else if (PPM_API_BOOKING_STRATEGY_TIMEBASE == booking_strategy)
    {
        int_status = PPM_nPVRAgent_UpdateTimeBasedRecordParams(int_params, ppsc_req_params);
    }
    else
    {
        PPM_LOG_ERROR(("Invalid booking_strategy 0x%x", booking_strategy));
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgent_UpdateReminderParams
*
******************************************************************************/
/*!
*  \brief         This function will update PPSC request params for reminder
*                 booking request.
*
*  \param[in]     booking_strategy - Strategy of Booking.
*  \param[in]     int_params - Reference to Internal params.
*  \param[out]    ppsc_req_params - Reference to PPSC request params.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_nPVRAgent_UpdateReminderParams(PPM_API_BOOKING_STRATEGY booking_strategy,
                                                       PPM_INT_PARAMS                 *int_params,
                                                       PPSC_API_REQUEST_PARAMETERS *ppsc_req_params)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPSC_API_BOOKING_REQUEST *p_booking_request = NULL;
    PPSC_API_REQUEST_PARAM *p_booking_param = NULL;
    bool loop_out_condition = false;
    uint32_t pps_param_count = 0U;
    uint32_t pps_mandatory_param_count = 0U;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_UpdateReminderParams"));
    PPM_LOG_FN_ENTRY();

    do
    {
        if (NULL == ppsc_req_params)
        {
            PPM_LOG_ERROR(("Invalid PPSC req params"));
            break;
        }
        ppsc_req_params->request.booking_request = NULL;

        if (PPM_API_BOOKING_STRATEGY_SCHEDULE != booking_strategy)
        {
            PPM_LOG_ERROR(("Invalid booking_strategy 0x%x", booking_strategy));
            break;
        }

        p_booking_request = (PPSC_API_BOOKING_REQUEST *)PPM_Malloc(sizeof(PPSC_API_BOOKING_REQUEST));

        if (NULL == p_booking_request)
        {
            PPM_LOG_ERROR(("Failed to alloc memory for booking req"));
            break;
        }

        p_booking_param = (PPSC_API_REQUEST_PARAM *)PPM_Malloc(PPM_PPS_NUM_REMINDER_BOOKING_PARAMS * sizeof(PPSC_API_REQUEST_PARAM));

        if (NULL == p_booking_param)
        {
            PPM_LOG_ERROR(("Failed to alloc memory for booking param"));
            break;
        }

        int_status = PPM_nPVRAgent_SetPVRSource(p_booking_param);

        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("Failed to set PVR source"));
            break;
        }

        pps_param_count++;

        int_status = PPM_nPVRAgent_SetPPSContentIdentifierList(int_params->content_identifier,
                                                               &p_booking_param[pps_param_count]);

        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("Failed to set content identifier list"));
            break;
        }
        pps_mandatory_param_count++;
        pps_param_count++;

        int_status = PPM_nPVRAgent_SetPPSRecurrenceType(int_params,
                            &p_booking_param[pps_param_count]);

        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("Failed to set recurrence type"));
            break;
        }

        pps_param_count++;
    } while (loop_out_condition);

    PPM_LOG_INFO(("PPS mandatory param count %d", pps_mandatory_param_count));

    if ((NULL != p_booking_request) &&
        (PPM_PPS_NUM_MANDATORY_BOOKING_PARAMS <= pps_mandatory_param_count))
    {
        int_status = PPM_INT_STATUS_OK;
        p_booking_request->no_of_params = pps_param_count;
        p_booking_request->booking_params = p_booking_param;
        p_booking_request->booking_info.booking_type = PPSC_API_BOOKING_TYPE_REMINDER;

        p_booking_request->booking_info.booking_strategy = PPSC_API_BOOKING_STRATEGY_TYPE_EVENT;
        ppsc_req_params->request.booking_request = p_booking_request;
    }

    if (PPM_INT_STATUS_OK != int_status)
    {
        PPM_SAFE_FREE(p_booking_request);
        PPM_SAFE_FREE(p_booking_param);
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgent_UpdateTimeBasedRecordParams
*
******************************************************************************/
/*!
*  \brief         This function will update PPSC request params for Time based
*                 recording booking request.
*
*  \param[in]     int_params - Reference to Internal params.
*  \param[out]    ppsc_req_params - Reference to PPSC request params.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_nPVRAgent_UpdateTimeBasedRecordParams(PPM_INT_PARAMS                 *int_params,
                                                                PPSC_API_REQUEST_PARAMETERS *ppsc_req_params)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPSC_API_BOOKING_REQUEST *p_booking_request = NULL;
    PPSC_API_REQUEST_PARAM *p_booking_param = NULL;
    PPM_ADD_REQUEST_PARAMS *add_param = NULL;
    bool loop_out_condition = false;
    uint32_t pps_param_count = 0U;
    uint32_t pps_mandatory_param_count = 0U;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_UpdateTimeBasedRecordParams"));
    PPM_LOG_FN_ENTRY();

    do
    {
        if (NULL == ppsc_req_params)
        {
            PPM_LOG_ERROR(("Invalid PPSC req params"));
            break;
        }
        ppsc_req_params->request.booking_request = NULL;

        p_booking_request = (PPSC_API_BOOKING_REQUEST *)PPM_Malloc(sizeof(PPSC_API_BOOKING_REQUEST));

        if (NULL == p_booking_request)
        {
            PPM_LOG_ERROR(("Failed to alloc booking req"));
            break;
        }

        p_booking_param = (PPSC_API_REQUEST_PARAM *)PPM_Malloc(PPM_PPS_NUM_REC_TIME_BASED_BOOKING_PARAMS * sizeof(PPSC_API_REQUEST_PARAM));

        if (NULL == p_booking_param)
        {
            PPM_LOG_ERROR(("Failed to alloc booking param"));
            break;
        }

        int_status = PPM_nPVRAgent_SetPVRSource(p_booking_param);

        if(PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("Failed to set pvr source"));
            break;
        }

        pps_param_count++;

        int_status = PPM_nPVRAgent_SetPPSContentIdentifierList(int_params->content_identifier,
                                                               &p_booking_param[pps_param_count]);

        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("Failed to set content identifier list"));
            break;
        }

        pps_mandatory_param_count++;
        pps_param_count++;

        int_status = PPM_nPVRAgent_SetPPSRecurrenceType(int_params,
                            &p_booking_param[pps_param_count]);

        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("Failed to set recurrence type"));
            break;
        }

        pps_param_count++;

        int_status = PPM_INT_STATUS_NOT_OK;

        if ((PPM_API_REQUEST_OPERATION_TYPE_ADD == int_params->request_type) &&
            (NULL != (add_param = int_params->req_params.add)))
        {
            pps_param_count += PPM_nPVRAgent_SetPPSCParamsFromCommonParams(int_params,
                                                                           &p_booking_param[pps_param_count]);

            pps_param_count += PPM_nPVRAgent_SetPPSCParamsFromTBRInfo(add_param,
                                                                      &p_booking_param[pps_param_count]);
        }
    } while (loop_out_condition);

    PPM_LOG_INFO(("PPS mandatory param count %d", pps_mandatory_param_count));

    if ((NULL != p_booking_request) &&
        (PPM_PPS_NUM_MANDATORY_BOOKING_PARAMS <= pps_mandatory_param_count))
    {
        int_status = PPM_INT_STATUS_OK;
        p_booking_request->no_of_params = pps_param_count;
        p_booking_request->booking_params = p_booking_param;
        p_booking_request->booking_info.booking_type = PPSC_API_BOOKING_TYPE_RECORDING;

        p_booking_request->booking_info.booking_strategy = PPSC_API_BOOKING_STRATEGY_TYPE_TIME_BASED;
        ppsc_req_params->request.booking_request = p_booking_request;
    }

    if (PPM_INT_STATUS_OK != int_status)
    {
        PPM_SAFE_FREE(p_booking_request);
        PPM_SAFE_FREE(p_booking_param);
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*
*  Function Name : PPM_nPVRAgent_UpdateEventBasedRecordParams
*
******************************************************************************/
/*!
*  \brief         This function will update PPSC request params for Event based
*                 recording booking request.
*
*  \param[in]     int_params - Reference to Internal params.
*  \param[out]    ppsc_req_params - Reference to PPSC request params.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_nPVRAgent_UpdateEventBasedRecordParams(PPM_INT_PARAMS                 *int_params,
                                                                 PPSC_API_REQUEST_PARAMETERS *ppsc_req_params)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPSC_API_BOOKING_REQUEST *p_booking_request = NULL;
    PPSC_API_REQUEST_PARAM *p_booking_param = NULL;
    bool loop_out_condition = false;
    uint32_t pps_param_count = 0U;
    uint32_t pps_mandatory_param_count = 0U;

    PPM_DECLARE_FUNCTION(("PPM_nPVRAgent_UpdateEventBasedRecordParams"));
    PPM_LOG_FN_ENTRY();

    do
    {
        if (NULL == ppsc_req_params)
        {
            PPM_LOG_ERROR(("Invalid PPSC req params"));
            break;
        }
        ppsc_req_params->request.booking_request = NULL;

        p_booking_request = (PPSC_API_BOOKING_REQUEST *)PPM_Malloc(sizeof(PPSC_API_BOOKING_REQUEST));

        if (NULL == p_booking_request)
        {
            PPM_LOG_ERROR(("Failed to alloc booking req"));
            break;
        }

        p_booking_param = (PPSC_API_REQUEST_PARAM *)PPM_Malloc(PPM_PPS_NUM_REC_EVENT_BASED_BOOKING_PARAMS * sizeof(PPSC_API_REQUEST_PARAM));

        if (NULL == p_booking_param)
        {
            PPM_LOG_ERROR(("Failed to alloc booking param"));
            break;
        }

        int_status = PPM_nPVRAgent_SetPVRSource(p_booking_param);

        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("Failed to set PVR source"));
            break;
        }

        pps_param_count++;

        int_status = PPM_nPVRAgent_SetPPSContentIdentifierList(int_params->content_identifier,
                                                               &p_booking_param[pps_param_count]);

        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("Failed to set content identifier list"));
            break;
        }

        pps_mandatory_param_count++;
        pps_param_count++;

        int_status = PPM_nPVRAgent_SetPPSRecurrenceType(int_params,
                                                               &p_booking_param[pps_param_count]);

        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("Failed to set recurrence type"));
            break;
        }

        pps_param_count++;

        int_status = PPM_INT_STATUS_NOT_OK;

        pps_param_count += PPM_nPVRAgent_SetPPSCParamsFromCommonParams(int_params,
                                                                       &p_booking_param[pps_param_count]);
    } while (loop_out_condition);

    PPM_LOG_INFO(("PPS mandatory param count %d", pps_mandatory_param_count));

    if ((NULL != p_booking_request) &&
        (PPM_PPS_NUM_MANDATORY_BOOKING_PARAMS <= pps_mandatory_param_count))
    {
        int_status = PPM_INT_STATUS_OK;
        p_booking_request->no_of_params = pps_param_count;
        p_booking_request->booking_params = p_booking_param;
        p_booking_request->booking_info.booking_type = PPSC_API_BOOKING_TYPE_RECORDING;

        p_booking_request->booking_info.booking_strategy = PPSC_API_BOOKING_STRATEGY_TYPE_EVENT;
        ppsc_req_params->request.booking_request = p_booking_request;
    }

    if (PPM_INT_STATUS_OK != int_status)
    {
        PPM_SAFE_FREE(p_booking_request);
        PPM_SAFE_FREE(p_booking_param);
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

