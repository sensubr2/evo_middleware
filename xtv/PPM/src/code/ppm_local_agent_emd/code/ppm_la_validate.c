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
 *       File Name    : ppm_la_validate.c
 *       Author       : Chinnu R
 *       Created      : 10/10/2014 12:25:40 PM
 *       Originated   :
 *       Description  : EMD Local agent does prevalidation
 *
 **************************************************************************************/

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#include "type.h"
#include "device.h"
#include "tv_core.h"
#include "xtv1_037.h"

/* cmcf includes */
#include "diag_log.h"

#include "apitype.h"
#include "locator.h"
#include "content_util.h"
#include "system_common.h"

/* Nvram */
#include "memcfg.h"

#include "dp_api.h"
#include "dp_db_planner.h"
#include "lpsapi_common.h"
#include "lpsapi_util.h"
//#include "lps_util.h"
#include "lps_xsetup.h"
#include "lps_config.h"

#include "apippm.h"
#include "ppm_internal.h"
#include "ppm_local_agent.h"
#include "ppm_la_validate.h"
#include "ppm_la_cfg.h"

#ifdef FEATURE_IP_PDL
/* MSP Headers */
#include "mspif.h"
#endif

#define NO_OF_PPVR_FILTER_PARAMS_TOGET_TOTAL 2

typedef enum _PPM_LA_EVENT_RECORD_STATUS
{
    PPM_LA_EVENT_RECORD_STATUS_UNKNOWN             = 0,
    PPM_LA_EVENT_RECORD_STATUS_RECORD              = 1,
    PPM_LA_EVENT_RECORD_STATUS_RECORDING           = 2,
    PPM_LA_EVENT_RECORD_STATUS_PARTIAL_RECORDED    = 3,
    PPM_LA_EVENT_RECORD_STATUS_FAILED              = 4,
    PPM_LA_EVENT_RECORD_STATUS_RECORDED            = 5,
    PPM_LA_EVENT_RECORD_STATUS_PARTIAL_RECORDING   = 6,
    PPM_LA_EVENT_RB_RECORDING                      = 7,
    PPM_LA_EVENT_RB_PARTIAL_RECORDING              = 8
} PPM_LA_EVENT_RECORD_STATUS;

static BOOLEAN IsCurrentTunedEvent(_in_ PPM_INT_PARAMS *int_params);

static PPM_INT_STATUS GetScheduleEventBookedState(PPM_INT_PARAMS *int_params);

static PPM_INT_STATUS GetCurrentSystemStatus(void);

static PPM_LA_EVENT_RECORD_STATUS GetXTVEventRecordStatusFromParams(
                            _in_ DBP_CONTENT_STATUS content_status,
                            _in_ DBP_BOOKING_STATUS record_booking_status,
                            _in_ BOOLEAN                is_failed);
#ifdef FEATURE_IP_PDL
static PPM_INT_STATUS GetNumberOfSessionListItems(ULONG *no_of_items);
#endif

PPM_INT_STATUS PPM_LA_ValidateBooking(_in_ PPM_INT_PARAMS *int_params)
{
    DBP_CONTENT_ELEMENT filter_content_element[1] = {INITIALIZE_DBP_CONTENT_ELEMENT};
    DBP_CONTENT_PROPERTY ppvr_filter_prop[NO_OF_PPVR_FILTER_PARAMS_TOGET_TOTAL] = {INITIALIZE_DBP_CONTENT_PROPERTY};

    PPM_INT_STATUS ppm_int_status = PPM_INT_STATUS_OK;
    PPM_API_PPV_TYPE ppv_type = PPM_API_PPV_TYPE_UNKNOWN;
    USHORT max_allowed_bookings = 0;
    SYSTEM_STATUS ppvr_stat = DP_API_STATUS_NOT_OK;
    ULONG total_count = 0;

    PPM_DECLARE_FUNCTION(("PPM_LA_ValidateBooking"));
    PPM_LOG_FN_ENTRY();

    /*For Cardless feature, update the booking status if current tuned event is booked for record */
    if ((CLIENT_IsXtvSupportReqInCardlessOp() == TRUE) &&\
        ((int_params->req_params.add->booking_type == PPM_API_BOOKING_TYPE_RECORD) &&
        (int_params->req_params.add->booking_strategy == PPM_API_BOOKING_STRATEGY_SCHEDULE) &&
        (int_params->req_params.add->booking_recurrence == PPM_API_BOOKING_RECURRENCE_SINGLE)))
    {
        if (IsCurrentTunedEvent(int_params) == TRUE)
        {
            ppm_int_status = GetCurrentSystemStatus();
        }
    }

    if (PPM_INT_STATUS_OK == ppm_int_status)
    {
        /** TODO::
         *  The below call 'GetScheduleEventBookedState' can be moved to 'Evo db planner'
         *  as it checks status of 'booking strategy' and 'resume recording', these states required only
         *  in case of committing booking entry with XTV which will be done by 'EVO db planner' module.
         */
        ppm_int_status = GetScheduleEventBookedState(int_params);

        PPM_LOG_INFO(("PPM_LA_ValidateBooking: "
           "Scheduler event booked status = %d ", ppm_int_status));

        if (PPM_INT_STATUS_OK == ppm_int_status)
        {
            LPSXSETUP_GetNumberOfAllowedBookings(&max_allowed_bookings);
            PPM_LOG_INFO(("DoPreCheckForBookEvent: " "max_allowed_bookings = %d", max_allowed_bookings));

            ppvr_filter_prop[0].pvr_property_id = EMD_PLANNER_PROP_CONTENT_DRM_IS_IPPV;
            ppvr_filter_prop[0].property_value.integer_value = FALSE;

            /* Added origin type as one of filter param as maintaining a single planner db for storing
             * 'Cloud DVR'(PPS) catalog items and 'local'(STB) catalog items
             */
            ppvr_filter_prop[1].pvr_property_id = EMD_PLANNER_PROP_CONTENT_ORIGIN_TYPE;
            ppvr_filter_prop[1].property_value.integer_value = CU_CONTENT_SOURCE_LOCAL;

            filter_content_element[0].num_of_properties = NO_OF_PPVR_FILTER_PARAMS_TOGET_TOTAL;
            filter_content_element[0].content_property = &ppvr_filter_prop[0];

            ppvr_stat = DBP_GetContentCount(&(filter_content_element[0]), &total_count);

            PPM_LOG_INFO(("PPM_LA_ValidateBooking: "
                "DBP_GetContentCount status[%ld] total_count[%d]", ppvr_stat, total_count));

            /*
             * TODO : Max signup booking should not exceed the EPGE_MAX_NUM_COLLECTION_SIGNUP Limit]
             * Explicit check to Ensure that PPV booking reservation is available
             * [Non PPV booking should not exceed the booking max allowed Non PPV booking Limit]
             */

            if (PPM_PMASK_CHECK(int_params->pmask,
                            PPM_API_PARAMETER_TYPE_PURCHASE_INFO))
            {
                if ((int_params->common_params != NULL) && (int_params->common_params->purchase_info != NULL))
                {
                    ppv_type = int_params->common_params->purchase_info->ppv_type;
                }
            }

            if ((ppm_int_status == PPM_INT_STATUS_OK) &&
                (ppvr_stat == DP_API_STATUS_OK) &&
                (ppv_type == PPM_API_PPV_TYPE_UNKNOWN))
            {
                if ((total_count >= (max_allowed_bookings - EPGE_NV_NUM_ALLOWED_PPV_BOOKINGS)))
                {
                    PPM_LOG_INFO(("PPM_LA_ValidateBooking: "
                      "XTV Booking State: XTV_BOOKING_STATUS_EXCEEDS_BOOKING_LIMIT"));

                    ppm_int_status = PPM_INT_STATUS_MAXIMUM_BOOKINGS;
                }
            }
        }
    }

    return ppm_int_status;
}

#ifdef FEATURE_IP_PDL

PPM_INT_STATUS PPM_LA_ValidateIPBooking(_in_ PPM_INT_PARAMS *int_params)
{

    PPM_INT_STATUS ppm_int_status = PPM_INT_STATUS_OK;
#ifdef CLIENT_DEFAULT_PDL_SETTINGS
    CLIENT_PDL_SETTINGS pdl_settings = CLIENT_DEFAULT_PDL_SETTINGS;
#else
    CLIENT_PDL_SETTINGS pdl_settings = {2000, 10000, 0, 10, 0};
#endif

    PPM_API_IP_EVENT_INFO *ip_event_info = NULL;
    ULONG no_of_items = 0;
    PPM_DECLARE_FUNCTION(("PPM_LA_ValidateIPBooking"));
    PPM_LOG_FN_ENTRY();
    do{
        if ((NULL == int_params) || (NULL == int_params->req_params.add) ||
            (NULL == int_params->common_params) ||
            (NULL == (ip_event_info = (int_params->common_params)->ip_event_info)))
        {
            PPM_LOG_ERROR(("Invalid parameter"));
            ppm_int_status = PPM_INT_STATUS_INVALID_PARAMETER;
            break;
        }

        if ((PPM_API_CONTENT_TYPE_TRAILERS != ip_event_info->event_content_type) &&
            (PPM_API_CONTENT_TYPE_MARKETING_VIDEO != ip_event_info->event_content_type) &&
            (PPM_API_CONTENT_TYPE_HELP_VIDEO != ip_event_info->event_content_type))
        {
            /* Do not check for download list size if the content is trailer,
               marketing or help videos */
            ppm_int_status = GetNumberOfSessionListItems(&no_of_items);

            if ((PPM_INT_STATUS_OK == ppm_int_status)
                && (no_of_items >= pdl_settings.max_download_list_size))
            {
                PPM_LOG_ERROR(("Exceeding MAX PDL sessions"));
                ppm_int_status = PPM_INT_STATUS_MAXIMUM_SESSIONS;
                break;
            }
        }
    }while (FALSE);

    PPM_LOG_FN_EXIT(ppm_int_status);
    return ppm_int_status;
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

static PPM_INT_STATUS GetCurrentSystemStatus(void)
{
    PPM_INT_STATUS ppm_status = PPM_INT_STATUS_NOT_OK;
    LPS_CARD_ERR_STATE  card_err_status = LPS_CARD_ERR_STATE_NONE;

    PPM_DECLARE_FUNCTION(("GetCurrentSystemStatus"));
    PPM_LOG_FN_ENTRY();

    card_err_status = LPSCONFIG_GetCardErrorStatus();
    switch(card_err_status)
    {
        case LPS_CARD_ERR_STATE_NOT_INSERTED:
            ppm_status = PPM_INT_STATUS_CARD_NOT_PRESENT;
            break;

        case LPS_CARD_ERR_STATE_NOT_PAIRED:
            ppm_status = PPM_INT_STATUS_CARD_NOT_PAIRED;
            break;

        case LPS_CARD_ERR_STATE_XTV_NOT_SUPPORTED:
            ppm_status = PPM_INT_STATUS_NO_PVR_SUBSCRIPTION;
            break;

        case LPS_CARD_ERR_STATE_NONE:
            ppm_status = PPM_INT_STATUS_OK;
            break;

        default:
            PPM_LOG_ERROR(("GetCurrentEventBookingStatus"
                "Unknown card_err_status = %ul\n", card_err_status));
            break;
    }

    PPM_LOG_INFO(("GetCurrentEventBookingStatus "
        "  ppm_status = %d", ppm_status));

   return ppm_status;
}

/*Function to check whether booking event is current tuned live event */
static BOOLEAN IsCurrentTunedEvent(_in_ PPM_INT_PARAMS *int_params)
{
    LOCATOR loc = {0};
    LOCATOR current_live_locator = {0};
    SERVICE_REF serv_ref = {0};
    ULONG curr_time = 0;
    ULONG evt_start_time = 0;
    ULONG evt_end_time = 0;
    BOOLEAN is_current_event = FALSE;
    CONTEXT_ID *context_id_list = NULL;
    USHORT number_of_contexts = 0;
    STATUS status = ERROR;
    USHORT list_index = 0;

    PPM_DECLARE_FUNCTION(("IsCurrentTunedEvent"));
    PPM_LOG_FN_ENTRY();

    /** Functions
        1. getting event locator from CU
        2. getiing live locators from stream state's cache
        3. Comparision
     */
    do
    {
        if (OK != LPS_API_UTIL_GetLocatorFromCU(int_params->content_identifier, &loc))
        {
            break;
        }

         if (loc.loc_type != LOCATOR_TYPE_DVB_EVENT)
        {
            break;
        }
        else
        {
            serv_ref.original_network_id = loc.loc.evt_ref.original_network_id;
            serv_ref.transport_stream_id = loc.loc.evt_ref.transport_stream_id;
            serv_ref.service_id = loc.loc.evt_ref.service_id;
        }

        if (OK != LPSCONFIG_GetContextIdList(&context_id_list, &number_of_contexts))
        {
            break;
        }
        for (list_index = 0; (list_index < number_of_contexts); list_index++)
        {
            if (OK == (status == LPSCONFIG_GetCurrentDecoderServiceLocator(context_id_list[list_index],
                        &current_live_locator)))
            {
                PPM_LOG_INFO(("IsCurrentTunedEvent: "
                    "CurrentLiveLocator[%d:%d:%d] booking_loc[%d:%d:%d]",
                    current_live_locator.loc.srv_ref.service_id,
                    current_live_locator.loc.srv_ref.transport_stream_id,
                    current_live_locator.loc.srv_ref.original_network_id,
                    serv_ref.service_id,
                    serv_ref.transport_stream_id,
                    serv_ref.original_network_id));

                if(TRUE == LPS_UTIL_CompareDVBServiceRef(&current_live_locator.loc.srv_ref,
                    &serv_ref))
                {
                    LPS_UTIL_GetCurrentUTCTimeAsLong(&curr_time);

                    evt_start_time = int_params->common_params->dvb_event_info->event_start_time;
                    evt_end_time = int_params->common_params->dvb_event_info->event_duration;

                    PPM_LOG_INFO(("IsCurrentTunedEvent: "
                        "curr_time[%d] evt_start[%d] evt_end[%d]", curr_time, evt_start_time,
                        evt_end_time));

                    if (evt_start_time <= curr_time && evt_end_time >= curr_time)
                    {
                        is_current_event = TRUE;
                        break;
                    }
                }
            }
        }

    } while(0);

    return is_current_event;
}

static PPM_INT_STATUS GetScheduleEventBookedState(PPM_INT_PARAMS *int_params)
{
    LOCATOR loc = {0};
    PPM_LA_EVENT_RECORD_STATUS  record_status = PPM_LA_EVENT_RECORD_STATUS_UNKNOWN;
    ULONG xbooking_type = DBP_BOOKING_TYPE_EXPLICIT;
    SYSTEM_STATUS sstatus = DP_API_STATUS_NOT_OK;
    EMD_PLANNER_PROP pvr_prop_list[] = {
                                            EMD_PLANNER_PROP_STRATEGY_RECORD,
                                            EMD_PLANNER_PROP_CONTENT_STATUS,
                                            EMD_PLANNER_PROP_RECORD_BOOKING_STATUS,
                                            EMD_PLANNER_PROP_IS_FAILED,
                                            EMD_PLANNER_PROP_BOOKING_TYPE
                                        };
    ULONG properties[sizeof(pvr_prop_list)/sizeof(EMD_PLANNER_PROP)] = {0};
    PPM_INT_STATUS ppm_int_status = PPM_INT_STATUS_NOT_OK;
    USHORT no_of_properties = sizeof(pvr_prop_list)/sizeof(EMD_PLANNER_PROP);
    PPM_API_BOOKING_TYPE ppm_booking_type = PPM_API_BOOKING_TYPE_START;
    DBP_CONTENT_REQUEST         content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT          content_result  = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_PROPERTY        ppvr_property[2]= {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[sizeof(pvr_prop_list)/sizeof(EMD_PLANNER_PROP)]
                                                = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
    USHORT                      indx, offset = 0;
    BOOLEAN new_booking_rec_strategy = TRUE;
    BOOLEAN old_booking_rec_strategy = TRUE;
    BOOLEAN old_recurrence = FALSE;
    BOOLEAN new_recurrence = FALSE;

    PPM_DECLARE_FUNCTION(("GetScheduleEventBookedState"));
    PPM_LOG_FN_ENTRY();

    do
    {
        if (OK != LPS_API_UTIL_GetLocatorFromCU(int_params->content_identifier, &loc))
        {
            break;
        }

        /* Initialize the request properties */
        content_request.content_req_prop.num_props = no_of_properties;
        content_request.content_req_prop.prop_id_list = (ULONG *)pvr_prop_list;

        /* Assign properties memory */
        for (indx = 0; indx < no_of_properties; indx++)
        {
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,&properties[indx],offset);
        }

        /* Initialize the filter properties */
        content_request.filter_content.content_property = &ppvr_property[0];
        content_request.num_of_req_results = 1;

        if (LOCATOR_TYPE_XTV_EVENT == loc.loc_type)
        {
            DBP_UPDATE_INT_CONTENT_PROP(content_request.filter_content.content_property,
                EMD_PLANNER_PROP_PROGRAMID,
                loc.loc.xtv_prog_id,
                content_request.filter_content.num_of_properties);
        }
        else
        {
            DBP_UPDATE_PRIV_CONTENT_PROP(content_request.filter_content.content_property,
                EMD_PLANNER_PROP_EVENT_REF,
                &loc.loc.evt_ref, sizeof(DVB_EVENT_REF),
                content_request.filter_content.num_of_properties);

            if (int_params->common_params->dvb_event_info->event_start_time)
            {
                DBP_UPDATE_INT_CONTENT_PROP(content_request.filter_content.content_property,
                    EMD_PLANNER_PROP_EVENT_START_TIME,
                    int_params->common_params->dvb_event_info->event_start_time,
                    content_request.filter_content.num_of_properties);
            }
        }

        content_result.content_res_props = &ppvr_result_prop[0];

        sstatus = DBP_GetContent(&content_request, &content_result);

        if (!SYSTEM_STATUS_IS_OK(sstatus))
        {
            /* Considering New booking requested, status returned as OK */
            ppm_int_status = PPM_INT_STATUS_NOT_OK;
            break;
        }
        else if (content_result.num_of_results_filled == 0)
        {
            ppm_int_status = PPM_INT_STATUS_OK;
            break;
        }

        if (PPM_API_REQUEST_OPERATION_TYPE_ADD == int_params->request_type)
        {
            PPM_LOG_INFO(("int_params->req_params.add->booking_type %ld booking_recurrence %ld booking_strategy %ld\n", int_params->req_params.add->booking_type,
                int_params->req_params.add->booking_recurrence, int_params->req_params.add->booking_strategy));

            ppm_booking_type = int_params->req_params.add->booking_type;
            if (IS_PPM_BOOKING_TYPE_REMIND(ppm_booking_type))
            {
                new_booking_rec_strategy = FALSE;
            }

            if (PPM_API_BOOKING_RECURRENCE_MULTIPLE == int_params->req_params.add->booking_recurrence)
            {
                new_recurrence = TRUE;
            }
        }
        else if (PPM_API_REQUEST_OPERATION_TYPE_UPDATE == int_params->request_type)
        {
            switch(int_params->req_params.update->update_type)
            {
                    case PPM_API_BOOKING_UPDATE_TYPE_REMIND_TO_SERIES:
                    case PPM_API_BOOKING_UPDATE_TYPE_RECORD_TO_SERIES:
                        new_recurrence = TRUE;
                        ppm_booking_type = PPM_API_BOOKING_TYPE_RECORD;
                        break;
                    case PPM_API_BOOKING_UPDATE_TYPE_RECORD_TO_REMIND:
                        ppm_booking_type = PPM_API_BOOKING_TYPE_REMIND;
                        new_booking_rec_strategy = FALSE;
                        break;
                    case PPM_API_BOOKING_UPDATE_TYPE_REMIND_TO_RECORD:
                        ppm_booking_type = PPM_API_BOOKING_TYPE_RECORD;
                        break;
                    default:
                        break;
            }
        }

        old_booking_rec_strategy = properties[0];

        xbooking_type = properties[4]; // Taking booking type

        if ((xbooking_type & DBP_BOOKING_TYPE_RECURRING) || (xbooking_type & DBP_BOOKING_TYPE_SERIES))
        {
            old_recurrence = TRUE;
        }

        if ((old_booking_rec_strategy == new_booking_rec_strategy) && (new_recurrence == old_recurrence))
        {
            ppm_int_status = PPM_INT_STATUS_ALREADY_BOOKED;

            if ((ppm_booking_type == PPM_API_BOOKING_TYPE_RECORD) ||
                (ppm_booking_type == PPM_API_BOOKING_TYPE_REMOTE_RECORD))
            {
                record_status = GetXTVEventRecordStatusFromParams(properties[1],
                                    properties[2], properties[3]);

                if (record_status != PPM_LA_EVENT_RECORD_STATUS_RECORD)
                {
                    /* resume record */
                    ppm_int_status = PPM_INT_STATUS_RESUME_RECORDING;
                }
            }
        }
        else
        {
            ppm_int_status = PPM_INT_STATUS_CHANGE_STRATEGY;
        }
    }while(0);

    PPM_LOG_INFO(("GetScheduleEventBookedState: "
        " status: [%d]", ppm_int_status));

    return ppm_int_status;
}

static PPM_LA_EVENT_RECORD_STATUS GetXTVEventRecordStatusFromParams(
                            _in_ DBP_CONTENT_STATUS content_status,
                            _in_ DBP_BOOKING_STATUS record_booking_status,
                            _in_ BOOLEAN                is_failed)
{
    PPM_LA_EVENT_RECORD_STATUS record_status = PPM_LA_EVENT_RECORD_STATUS_UNKNOWN;

    PPM_DECLARE_FUNCTION(("GetXTVEventRecordStatusFromParams"));
    PPM_LOG_FN_ENTRY();

    if (is_failed == FALSE)
    {
        switch(record_booking_status)
        {
            case DBP_BOOKING_STATUS_BOOKED:
            case DBP_BOOKING_STATUS_STARTING:

                if (content_status == DBP_CONTENT_STATUS_NO_CONTENT)
                {
                    record_status = PPM_LA_EVENT_RECORD_STATUS_RECORD;
                }
                else if (content_status == DBP_CONTENT_STATUS_ALL)
                {
                    record_status = PPM_LA_EVENT_RECORD_STATUS_RECORDED;
                }
                else if (content_status == DBP_CONTENT_STATUS_PARTIAL)
                {
                    record_status = PPM_LA_EVENT_RECORD_STATUS_PARTIAL_RECORDED;
                }
                break;

            case DBP_BOOKING_STATUS_IN_PROGRESS:
            case DBP_BOOKING_STATUS_ENDING:

                if (content_status == DBP_CONTENT_STATUS_ALL)
                {
                    record_status = PPM_LA_EVENT_RECORD_STATUS_RECORDING;
                }
                else  if (content_status == DBP_CONTENT_STATUS_PARTIAL)
                {
                    record_status = PPM_LA_EVENT_RECORD_STATUS_PARTIAL_RECORDING;
                }
                break;

            case DBP_BOOKING_STATUS_ENDED:

                if (content_status == DBP_CONTENT_STATUS_ALL)
                {
                    record_status = PPM_LA_EVENT_RECORD_STATUS_RECORDED;
                }
                else  if (content_status == DBP_CONTENT_STATUS_PARTIAL)
                {
                    record_status = PPM_LA_EVENT_RECORD_STATUS_PARTIAL_RECORDED;
                }
                break;

            default:
                PPM_LOG_INFO(("GetXTVEventRecordStatusFromParams"
                    "Unknown Type xrecord_booking_status = %d", record_status));
                break;
        }
    }
    else
    {
        if ((record_booking_status == DBP_BOOKING_STATUS_BOOKED) ||
            (record_booking_status == DBP_BOOKING_STATUS_STARTING) ||
            (record_booking_status == DBP_BOOKING_STATUS_ENDED))
        {
            if (content_status == DBP_CONTENT_STATUS_NO_CONTENT)
            {
                record_status = PPM_LA_EVENT_RECORD_STATUS_FAILED;
            }
        }
    }

    return record_status;
}
