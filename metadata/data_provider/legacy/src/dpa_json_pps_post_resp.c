/*****************************************************************************
*  Copyright (c) 2013       : NDS/CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS/CISCO Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             : Data Provider PPS Query
*  Task/Module Name         : DP PPS query
*  File Name                  : dpa_json_pps_post_resp.c
*  Author                      : N Prasad
*  Originated                 : 12-April-2016
*
*  Description               : This file provides the interfaces required by the
*                              clients to interact with the data provider for planner
*
******************************************************************************/


/* ANSI Includes */
#include <stdio.h>
#include <time.h>

/* System Includes */
#include "type.h"
#include "apitype.h"
#include "apirtc.h"

/* CMCF Includes */
#include "system_common.h"

/* Threadpool Includes */
#include "threadpool_api.h"

/* PCDB Includes*/
#include "pcdbif.h"
#include "pcdbif_ext.h"
#include "xtvtypes.h"
#include "type.h"
#include "apitype.h"
/*#include "videoguard.h" */

#include"apisienq.h"
#include "locator.h"
#include "system_common.h"


#include "apiinit.h"

#include "apigui.h"
#include"apiprov.h"
/* Nvram */
#include "device.h"
#include "apisvm.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "service_common.h"
#include"api_ffs.h"


#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"

#include"apiofs.h"

#include "client_cfg.h"

#include "lpsapi_common.h"
#include "lpsapi_init.h"
#include "lpsapi_book.h"
#include "lpsapi_list.h"
#include "lpsapi_series.h"
#include "lpsapi_signup.h"
#include "lpsapi_manrec.h"
#include "lpsapi_util.h"
#include "lps_service.h"
#include "lps_book.h"


#include "lpsapi_common.h"
#include "lpsapi_book.h"
#include "remotebookhelper.h"


/* DP Includes */
#include "dp_api.h"
#include "dp_log.h"
#include "dp_cfg.h"
#include "dpa_json.h"
#include "vws_json.h"
#include "dpa_json_util.h"
#include "dpa_json_pps_set.h"

/* MH.SI Includes */
#include "apimhsi_event.h"


SYSTEM_STATUS DPA_JSON_PPSBookSheduleEvent(LOCATOR *evt_locator,ULONG *xtv_prog_id,XTV_BOOKING_TYPE booking_type)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    REMOTE_BOOKING_INFO rem_book_info = {0};
    REMOTE_BOOKING_CONFIG_PARAMS rem_book_config_params = {0};
    XTV_BOOKABLE_EVENT bookable_event = {{0}};
    XTV_EVENT_BOOKING_OPTION booking_option = {0};
    LOCATOR booked_xtv_event_loc = {0};
    REMOTE_BOOKING_STATUS remote_booking_status = REMOTE_BOOKING_STATUS_OK;
    UBYTE event_title[EPGE_NV_MAX_EVENT_NAME_SIZE + 1] = {0};
    XSTATUS xstatus =XSTATUS_ERROR;
    DP_DECLARE_FUNCTION("DPA_JSON_PPSBookSheduleEvent");
    DP_LOG_FN_ENTRY();

    rem_book_config_params.ppv_event_allowed = FALSE;
    rem_book_config_params.xtv_commit_option = (USHORT) XTV_EVENT_BOOKING_COMMIT_OPTION_CHECK_ALL_CONFLICT;
    bookable_event.event_loc = *evt_locator;
    bookable_event.event_info.evt_grid.event_title = event_title;

    booking_option.event_booking_priority =CLIENT_GetUserExplicitEventBookingPriority();

    booking_option.event_booking_type = booking_type;
    booking_option.event_disk_partition_type = XQUOTA_ID_USER;
    booking_option.event_disk_store_type = XTV_EVENT_DISK_STORING_TYPE_NONE;

    rem_book_info.bookable_event = &bookable_event;
    rem_book_info.booking_option = &booking_option;
    rem_book_info.config_params = &rem_book_config_params;
    rem_book_info.series_id = ILLEGAL_SERIES_ID;

    xstatus = REMOTEBOOKHELPER_EventBooking(&rem_book_info,
        &remote_booking_status, &booked_xtv_event_loc);
    if (XSTATUS_OK == xstatus)
    {
        *xtv_prog_id = booked_xtv_event_loc.loc.xtv_prog_id;
        DP_LOG_INFO1((" DPA_JSON_PPSBookSheduleEvent xtv_prog_id %lu remote_booking_status %d \n", *xtv_prog_id,remote_booking_status));
    }
    else
    {
        if (remote_booking_status == REMOTE_BOOKING_STATUS_EVENT_ALREADY_BOOKED)
        {
            LPS_API_GetXtvLocatorFromDvbLocator(evt_locator,
                XTV_EVENT_FILTER_TYPE_CURRENT_FUTURE_RECORD, &booked_xtv_event_loc);
            *xtv_prog_id = booked_xtv_event_loc.loc.xtv_prog_id;
        }
        else
        {
           status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
           DP_LOG_INFO1((" DPA_JSON_PPSBookSheduleEvent failed remote_booking_status %d\n",remote_booking_status));
        }
    }

    DP_LOG_FN_EXIT(status);
    return status;
}

#ifdef FEATURE_MANUAL_RECORDING
SYSTEM_STATUS DPA_JSON_PPSManualRecordBooking(XTV_EVENT_BOOKING_OPTION *xtv_booking_option,LOCATOR *evt_locator,ULONG *xtv_id)
{
        SYSTEM_STATUS status = DP_API_STATUS_OK;
        XTV_BOOKING_STATUS booking_state = XTV_BOOKING_STATUS_NONE;
        LOCATOR xtv_event_loc;
        XTV_COLLECTION_INFO xtv_collection_info;
        XSTATUS xstatus = XSTATUS_ERROR;
        XBOOL      is_commit_done = XFALSE;
        XTV_BOOKABLE_EVENT bookable_event = {{0}};
        UBYTE srv_title[MAX_DVB_TITLE + 1] = {0};

        DP_DECLARE_FUNCTION("DPA_JSON_PPSManualRecordBooking");
        DP_LOG_FN_ENTRY();

        xtv_booking_option->event_booking_priority =
        CLIENT_GetUserExplicitEventBookingPriority();

        xtv_booking_option->event_disk_partition_type = XQUOTA_ID_USER;
        xtv_booking_option->event_disk_store_type = XTV_EVENT_DISK_STORING_TYPE_NONE;
        if (MANUAL_RECORD_FREQUENCY_ONCE == xtv_booking_option->manual_record_option.manual_record_frequency)
           {
               bookable_event.event_loc = *evt_locator;
               /* record_replay_info will not be assigned in this as it is not required
                * for booking */
               LPSSERVICE_GetDVBServiceInfo(evt_locator, &bookable_event.service_info);
               bookable_event.ext_service_info.title = srv_title;
               bookable_event.ext_service_info.title_length = MAX_DVB_TITLE;
               LPSSERVICE_GetDVBServiceExtendedInfo(evt_locator, &bookable_event.ext_service_info);
               xstatus = LPS_API_ManrecBookOnceManualRecord(&bookable_event,
               xtv_booking_option, &xtv_event_loc, &booking_state);
               DP_LOG_INFO1((" DPA_JSON_PPSManualRecordBooking XTV Once booking status  %d title %s channel %d", xstatus,srv_title,bookable_event.service_info.pseudo_ch));
               if(XSTATUS_OK == xstatus)
               {
                   xstatus = LPS_API_CommitBookedEvent(xtv_booking_option->event_booking_type,
                       booking_state, &xtv_event_loc, XTV_EVENT_BOOKING_COMMIT_OPTION_IGNORE_ALL_CONFLICT,
                       &is_commit_done, XTV_BOOKING_TYPE_UNKNOWN);
                    *xtv_id = xtv_event_loc.loc.xtv_prog_id;
               }
        }
        else
        {
            xstatus = LPS_API_ManrecBookRecurranceManualRecord(
            evt_locator, xtv_booking_option, &booking_state, &xtv_collection_info);
             DP_LOG_INFO1((" DPA_JSON_PPSManualRecordBooking XTV Once booking status %d ", xstatus));
            *xtv_id = xtv_collection_info.signup_id;
        }

        if (XSTATUS_OK != xstatus)
        {
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        DP_LOG_FN_EXIT(status);
        return status;
}
#endif

SYSTEM_STATUS   DPA_JSON_PPSBookSeries(DPA_PPS_BOOKINGS_PARAM *booking_param,XSIGNUP_ID* xsignup_id, XTV_BOOKING_TYPE booking_type)
{
        SYSTEM_STATUS status = DP_API_STATUS_OK;
        LOCATOR xtv_locator = {0};
        LOCATOR event_locator = {0};
        XSTATUS xstatus = XSTATUS_ERROR;
        ULONG xtv_prog_id=0;

        DP_DECLARE_FUNCTION("DPA_JSON_PPSBookSeries");
        DP_LOG_FN_ENTRY();

        if(XSTATUS_OK != LPS_API_IsValidXTVProgramID(booking_param->catalog_id))
        {
            DP_LOG_ERROR(("DPA_JSON_PPSBookSeries input Fails -Not a Valid XTV programme ID "));
            status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
        }
        else
        {
            xtv_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
            xtv_locator.loc.xtv_prog_id = booking_param->catalog_id;
            xstatus = LPSBOOK_GetXTVEventBookingType(&xtv_locator,&booking_type); /*Get booking type if reminder or recorded*/
            if (XSTATUS_OK == xstatus)
            {
                if(XTV_BOOKING_TYPE_SCHEDULE_REMIND == booking_type)     /*If reminder first book this event*/
                {
                    xstatus = LPS_API_GetXTVEventSchedulerEventLocator(&xtv_locator, &event_locator);
                    if(XSTATUS_OK == xstatus)
                    {
                        if(DPA_JSON_PPSBookSheduleEvent(&event_locator,&xtv_prog_id,(XTV_BOOKING_TYPE)XTV_BOOKING_TYPE_SCHEDULE_RECORD) == DP_API_STATUS_OK)
                        {
                            xtv_locator.loc.xtv_prog_id = xtv_prog_id;
                        }
                        else
                        {
                            DP_LOG_ERROR((" DPA_JSON_PPSBookSeries:DPA_JSON_PPSBookSheduleEvent failed \n"));
                            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                        }
                    }
                    else
                    {
                        DP_LOG_ERROR((" DPA_JSON_PPSBookSeries:LPS_API_GetXTVEventSchedulerEventLocator failed \n"));
                        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                    }
                }
                if(status == DP_API_STATUS_OK)
                {
                    xstatus = LPS_API_XSeriesBookSeries(&xtv_locator, xsignup_id);
                    if (XSTATUS_OK == xstatus)
                    {
                        if (booking_param->recordingsToKeep)
                        {
                            LPS_API_XSignupSetPropNumber(*xsignup_id, XTV_COLLECTION_TYPE_SERIES,XTV_PROP_MAX_RECORDED_SERIES_EVENTS_MASK, booking_param->recordingsToKeep);
                        }
                    }
                    else
                    {
                        DP_LOG_ERROR((" DPA_JSON_PPSBookSeries:  -LPS_API_XSeriesBookSeries failed \n"));
                        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                    }
                }
            }
            else
            {
                DP_LOG_ERROR((" DPA_JSON_PPSBookSeries:  LPSBOOK_GetXTVEventBookingType \n"));
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            }
        }
        DP_LOG_FN_EXIT(status);
        return status;
    }


