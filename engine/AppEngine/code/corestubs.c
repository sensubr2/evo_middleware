/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Core Stub Module                                    *
*  File Name           :  corestub.c                                          *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with core stub                    *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.15.1.2  $$Author:   satisha  $$Date:   Jun 27 2007 20:48:54  $ *
*                                                                             *
******************************************************************************/
#include <stdint.h>
#include <stdbool.h>

#include "type.h"
#include "device.h"

#include "xtv1_037.h"

#include "uplayer.h"

/* Core includes */
#include "apitype.h"
#include "ca_core.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apicagen.h"
#include "xt_t048.h"
#include "xtvtypes.h"
#include "apigui.h"
#include "apicaprv.h"
#include "apirtc.h"
#include "apidld.h"
#include "apihdtv.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"
#if (defined FEATURE_SYNC_AND_GO && defined FEATURE_UNIFIED_PLANNER_SUPPORT)
#include "apippm.h"
#endif

/* MSP Headers */
#include "mspif.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"

/* Appengine Includes */
#include "cfg.h"
#include "appbase.h"
#include "istorage.h"
#include "transportstream.h"
#include "networksearch.h"
#include "nvcfg.h"
#include "system.h"
#include "purchase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "corestubs.h"
#include "favourites.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "xtvcontrol.h"
#include "xtvrcm.h"
#include "stream.h"
#include "remotebook.h"
#include "streamstate.h"
#include "onsim.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "streamstate.h"
#if (defined FEATURE_SYNC_AND_GO && defined FEATURE_UNIFIED_PLANNER_SUPPORT)
#include "ppm.h"
#include "ppm_requestor.h"
#endif

#include "clientdef.h"
#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
        #define EPGE_DBG(params)   EPGE_CORESTUBS_DBG(params)
#else
    #define EPGE_DBG(params)

#endif

/* Note : Core should provide this */

/*******************************************************************************************
                                STATIC FUNCTIONS
 *****************************************************************************************/
static STATUS
    ConvertXMWAPIStatus(XSTATUS xstatus);

static void
    MwEventRefToDvbEventRef(const MW_EVENT_REF      *p_mw_event_ref,
                                              DVB_EVENT_REF     *p_dvb_event_ref);

STATUS
    APISchGetRefEventInfoByEventId(DVB_EVENT_REF *nvod_ref_event, NVOD_GENRE_REF_EVENT *nvod_grid)
    {
        STATUS  status = ERROR;
        USHORT  count = 0;
        BOOLEAN event_found = FALSE;
        BOOLEAN short_info = FALSE;
        USHORT  idx = 0;

        SERVICE_REF service_reference = {0};

        service_reference.service_id = nvod_ref_event->service_id;
        service_reference.transport_stream_id = nvod_ref_event->transport_stream_id;
        service_reference.original_network_id = nvod_ref_event->original_network_id;

        status = APISchNumRefEvent(&service_reference, &count);

        if((status == OK) && (count > 0))
        {
            if ( nvod_grid->event_name == NULL )
            {
                short_info = TRUE;
            }

            while ((idx < count) && (status == OK))
            {
                status = APISchGetEventInfoByRefEventNum(&service_reference, idx, short_info, nvod_grid);
                if(status == OK)
                {
                    idx++;
                    if(nvod_grid->ref_event_id == nvod_ref_event->event_id)
                    {
                        event_found = TRUE;
                        break;
                    }
                }
            }

        }

        if(event_found == TRUE)
        {
            status = OK;
        }
        else
        {
            status = ERROR;
        }

        return status;
    }

STATUS
    APISchGetTsEventInfoByEventId(DVB_EVENT_REF *nvod_ref_event, DVB_EVENT_REF *nvod_ts_event,
                                        NVOD_TIME_SHIFT_EVENT *nvod_ts_grid)
    {
        STATUS status = ERROR;
        USHORT count = 0;
        USHORT idx = 0;
        BOOLEAN event_found = FALSE;

        status = APISchNumTimeShiftEvent(nvod_ref_event, &count);

        if((status == OK) && (count > 0))
        {
            while (idx < count)
            {
                status = APISchTimeShiftEvent(nvod_ref_event, idx, nvod_ts_grid);
                if(status == OK)
                {
                    idx++;
                    if((nvod_ts_grid->ts_event_id == nvod_ts_event->event_id) &&
                        (nvod_ts_grid->ts_service_ref.transport_stream_id == nvod_ts_event->transport_stream_id) &&
                        (nvod_ts_grid->ts_service_ref.service_id == nvod_ts_event->service_id) &&
                        ((nvod_ts_grid->ts_service_ref.original_network_id == nvod_ts_event->original_network_id)))
                    {
                        event_found = TRUE;
                        break;
                    }
                }
            }

            if(event_found == TRUE)
            {
                status = OK;
            }
            else
            {
                status = ERROR;
            }

        }

        return status;
    }

STATUS
    APISchRefEventServiceGroup(SERVICE_REF *service_reference, UBYTE present_following,
                                      UBYTE max_size, NVOD_GENRE_REF_EVENT *grid_event, UBYTE *num_events,
                                      BOOLEAN use_on_demand_requests)
    {
        STATUS status = ERROR;
        USHORT count = 0;
        USHORT idx = 0;

        status = APISchNumRefEvent(service_reference, &count);

        if((status == OK) && (count > 0))
        {
            if(count > *num_events)
            {
                count = *num_events;
            }

            while ((idx < count) && (status == OK))
            {
                status = APISchGetEventInfoByRefEventNum(service_reference, idx, TRUE, grid_event);
                if(status == OK)
                {
                    idx++;
                    grid_event++;
                }
            }
            *num_events = (UBYTE)idx;

        }
        else
        {
            *num_events = 0;
        }

        return status;
    }

STATUS
    APISchTsEventServiceGroup(DVB_EVENT_REF *dvb_event_ref, UBYTE present_following,
                                        NVOD_TIME_SHIFT_EVENT *grid_event, UBYTE *num_events, BOOLEAN use_on_demand_requests)
    {
        STATUS status = ERROR;
        USHORT count = 0;
        USHORT idx = 0;

        status = APISchNumTimeShiftEvent(dvb_event_ref, &count);

        if((status == OK) && (count > 0))
        {
            if(count > *num_events)
            {
                count = *num_events;
            }

            while ((idx < count) && (status == OK))
            {
                status = APISchTimeShiftEvent(dvb_event_ref, idx, grid_event);
                if(status == OK)
                {
                    idx++;
                    grid_event++;
                }
            }
            *num_events = (UBYTE)idx;
        }

        return status;
    }

STATUS
    APIGetExtendedRefEventInfo(SERVICE_REF *service_reference, USHORT event_id, EXTENDED_EVENT_INFO *event_info)
    {
        STATUS status = ERROR;
        DVB_EVENT_REF event_ref = {0};
        NVOD_GENRE_REF_EVENT grid_event = {0};

        grid_event.event_name = event_info->event_title;
        grid_event.event_name_length = event_info->event_title_length;

        event_ref.event_id = event_id;
        event_ref.service_id = service_reference->service_id;
        event_ref.transport_stream_id = service_reference->transport_stream_id;
        event_ref.original_network_id = service_reference->original_network_id;


        status = APISchGetRefEventInfoByEventId(&event_ref, &grid_event);

        if(status == OK)
        {
            event_info->event_content = grid_event.event_content;
            event_info->event_genre = grid_event.event_genre;
            event_info->event_rating = grid_event.event_rating;

            status = APIRefEventDescription(&event_ref, event_info->event_synopsis, event_info->event_synopsis_length);
        }

        return status;

    }

STATUS
    APIInitSdtMode(TABLE_TYPE mode)
    {
        return InitSdtMode(mode);
    }


STATUS
    APIInitEitServices(ULONG num_services, UBYTE *num_days)
    {
        return InitEitServices(num_services, num_days);
    }




STATUS
    APIXLocatorMakeDecoder(const XULONG    decoder_id,
                                        XLOCATOR *p_decoder_locator)
    {
        XSTATUS xstatus;

        xstatus = XMW_LOCATOR_MakeDecoder(decoder_id, p_decoder_locator);

        return (ConvertXMWAPIStatus(xstatus));
    }

STATUS
    APIXLocatorMakeContext(const CONTEXT_ID context_id,
                                        XLOCATOR *p_decoder_locator)
    {
        XSTATUS xstatus;

        xstatus = XMW_LOCATOR_MakeContext((XULONG)context_id, p_decoder_locator);

        return (ConvertXMWAPIStatus(xstatus));
    }

XLOCATOR*
    APIXLocatorMakeFromLocatorEvent(const XLOCATOR_EVENT *p_xloc_event,
                                                    XLOCATOR       *p_xlocator)
    {
        XLOCATOR *xloc = NULL;

        if((p_xloc_event != NULL) && (p_xlocator != NULL))
        {
            xloc = XMW_LOCATOR_MakeFromLocatorEvent(p_xloc_event, p_xlocator);

        }

        return xloc;
    }

STATUS
    APIXLocatorReadEvent(const XLOCATOR       *p_xlocator,
                                      XBOOL          *p_valid_event_id,
                                      DVB_EVENT_REF  *p_dvb_event_ref)
    {
        XSTATUS xstatus = XSTATUS_PARAM_ERROR;
        MW_EVENT_REF mw_event_ref;

        if (p_dvb_event_ref != NULL)
        {
            xstatus = XMW_LOCATOR_ReadEvent(p_xlocator,
                                            p_valid_event_id,
                                            &mw_event_ref);

            if (xstatus == XSTATUS_OK)
            {
                MwEventRefToDvbEventRef(&mw_event_ref, p_dvb_event_ref);
            }
        }

        return (ConvertXMWAPIStatus(xstatus));

    }


 STATUS
    App_StopPlayback()
    {
        STATUS              status              = NOT_OK;
        XULONG  diskSize    = 0;
        XSTATUS xstatus = XSTATUS_ERROR;

        if (XUTIL_DiskSizeInKB(&diskSize) == XSTATUS_NOT_AVAILABLE)
        {
                status = OK;
        }
        else
        {
            xstatus = ENGAPIStreamStateStopAllDecoders();

#ifdef FEATURE_CONTENT_STREAMING
            STREAMSTATE_DisableAllContentStreaming(PLAYER_ERROR_REASON_DEVICE_STOPPED_FOR_SOFTWARE_UPDATE);
#endif /* FEATURE_CONTENT_STREAMING */

#ifdef FEATURE_SYNC_AND_GO
    #ifdef FEATURE_UNIFIED_PLANNER_SUPPORT
            /* In case of PPM, destroy all sessions will go through PPM */
            PPM_REQUESTOR_Execute_SessionDestroy(PPM_API_SESSION_STOP_OPTION_SOFTWARE_UPDATE);
    #else
            SESSION_DestroyAllSession(E_TRANSFER_MEDIA_SESSION, E_SESSION_DESTROY_ON_SOFTWARE_UPDATE);
    #endif /* FEATURE_UNIFIED_PLANNER_SUPPORT */
#endif /* FEATURE_SYNC_AND_GO */

            if (XSTATUS_OK == xstatus)
            {
                status = OK;
            }

        }
        return status;
    }

/*********************************************************************
* Function: App_InDownloadWindow
*
* Description: This will in practice only be called by the Core when
*              the application is in standby mode only in case of s/w
*              download trigger is handle by core.
*              In case, if s/w download trigger is handle by engine,
*              Engine will call this API from swdwld.c.
*
* Parameters:  available (OUT)
*                - Set to TRUE if there is no current
*                  background record taking place and nothing scheduled
*                  to be recorded for a period of time deemed sufficient
*                  by the application to complete a download. (Typically
*                  30 minutes).
*                - Set to FALSE if a download cannot start now.
*
* Returns :    - OK if the "available" parameter could be determined or
*              - ERROR otherwise..
*
*********************************************************************/
STATUS
    App_InDownloadWindow(BOOLEAN * ava)
    {
        BOOLEAN is_recording_scheduled = FALSE;
        STATUS              status              = NOT_OK;
        USHORT seconds = 0;

        EPGE_DBG((" Entering  App_InDownloadWindow "));
        seconds = CLIENT_GetSoftwareDownloadDuration();
        status = ENGAPIXtvEimIsUserRecordingScheduled(seconds, &is_recording_scheduled);
        *ava = ( is_recording_scheduled == TRUE )?FALSE:TRUE;

        EPGE_DBG((" App_InDownloadWindow ava = %d ",*ava));

        return status;
    }


/*********************************************************************
* Function: App_NextDownloadWindow
*
* Description: This will in practice only be called by the Core when
*              the application is in standby mode only in case of s/w
*              download trigger is handle by core.
*              In case, if s/w download trigger is handle by engine,
*              Engine will call this API from swdwld.c.
*
* Parameters: nds_time (OUT)
*               -  The nearest time from now suitable for attempting a
*                  foreground download such that no background recordings
*                  will take place for the estimated duration of the
*                  download. The Core will call App_InDownloadWindow at
*                  this time to confirm the download window is still open.
* Returns: OK or
*          ERROR if there was a problem trying to determine the information.
*********************************************************************/
STATUS
    App_NextDownloadWindow (NDS_TIME *nds_time)
    {
        NDS_TIME                    proposed_window_time= {0};
        XTV_EVENT_FILTER            xtv_event_filter    = {0};
        XTV_EVENT_LIST              xtv_event_list      = {0};
        STATUS                      status              = NOT_OK;
        XSTATUS                 xstatus             = XSTATUS_ERROR;
        LOCATOR                     xtv_event_locator   = {0};
        XULONG                      event_index             = 0;
        SCHEDULE_EVENT              evt_info            = {{0}};
        NDS_TIME            ndsformat_event_start_time  = {0};
        LONG                        time_diff           = 0;
        XLONG                   guard_durartion =       0;
        XULONG              diskSize                    = 0;
        LONG seconds = 0;

        if (XUTIL_DiskSizeInKB(&diskSize) == XSTATUS_NOT_AVAILABLE)
        {
            /*The call is made for Zapper*/
            return XSTATUS_OK;
        }

        if (NULL != nds_time)
        {
            seconds = CLIENT_GetSoftwareDownloadDuration();
            APIGetUtcNdsCurrentTime(&proposed_window_time);
            xtv_event_filter.xtv_evt_filter_mask = XTV_EVENT_FILTER_XFILTER_MASK | XTV_EVENT_FILTER_XSORT_MASK;
            xtv_event_filter.xtv_evt_filter_xfilter_type = XTV_EVENT_FILTER_TYPE_CURRENT_FUTURE_RECORD;
            xtv_event_filter.xtv_evt_filter_xsort_type = XTV_EVENT_XSORT_TYPE_START_TIME;
            status = ENGAPIXtvEimGetEventList(&xtv_event_filter, &xtv_event_list);
            if(status == OK)
            {
                for(event_index = 0; event_index < xtv_event_list.xtv_event_id_list_size; event_index++)
                {
                    xtv_event_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
                    xtv_event_locator.loc.xtv_prog_id = xtv_event_list.xtv_event_id_list[event_index];
                    status = ENGAPIXtvEimGetXTVEventSchedulerEventInfo(&xtv_event_locator, &evt_info);
                    if(status == OK)
                    {
                        ndsformat_event_start_time.mjd = evt_info.evt_grid_item.event_start_day;
                        ndsformat_event_start_time.mutc = evt_info.evt_grid_item.event_start_time;


                        EPGE_DBG(("App_NextDownloadWindow start time of the event proposed_window_time.mjd = %d proposed_window_time.mutc = %d\n",
                            proposed_window_time.mjd, proposed_window_time.mutc));

                        time_diff = FindTimeDifference(ndsformat_event_start_time, proposed_window_time);
                        if (time_diff >= seconds)
                        {
                            break;
                        }
                        else
                        {

                            EPGE_DBG(("App_NextDownloadWindow event duration = %d\n", evt_info.evt_grid_item.event_duration));

                            APIAddSecondsToNdsTime(&ndsformat_event_start_time, (LONG)(evt_info.evt_grid_item.event_duration/1000));
                            proposed_window_time = ndsformat_event_start_time;
                        }
                    }
                }

                /* Destroy the XTV Event List*/
                status = ENGAPIXtvEimDestoryEventList(&xtv_event_filter);
            }
            xstatus = XTVCONTROL_GetRecordGuardTime(END_EXTENSION, &guard_durartion);
            if(xstatus == XSTATUS_OK)
            {
                *nds_time = proposed_window_time ;
                APIAddSecondsToNdsTime(nds_time, (LONG)(guard_durartion/1000));
            }
            else
            {
                status = NOT_OK;
            }
        }

        EPGE_DBG(("App_NextDownloadWindow proposed_window_time.mutc = %ld proposed_window_time.mjd = %d status = %d \n", status, proposed_window_time.mutc, proposed_window_time.mjd));

        return status;
    }


STATUS
    App_StopAllPvrOperations()
    {
        XSTATUS xstatus = XSTATUS_ERROR;
        STATUS  status  = NOT_OK;
        XPVR_ENABLED_INFO enable_info;
        enable_info.enabled_type = XPVR_ENABLED_TYPE_ALL;
        enable_info.enable_reason = E_XREC_WARN_REASON_DEVICE_STOPPED_FOR_SOFTWARE_UPDATE;

        xstatus=XPVR_SetEnabled ( XFALSE, &enable_info );
        if(xstatus == XSTATUS_OK)
        {
            status=OK;
        }
        return status;
    }


STATUS
    APIGetPurchaseOptionFromIndexByType(const DVB_EVENT_REF *event_ref,
                                        USHORT idx,
                                        TAG *option_tag,
                                        UBYTE *entitlement_type,
                                        UBYTE *entitlement_status,
                                        CA_DATA *price,
                                        UBYTE extra_info_type,
                                        void *extra_info)
    {
        STATUS          status          = ERROR;
        GCA_STATUS      gca_status      = GCA_NOT_SUPPORTED;
        USHORT          count           = 0;

         gca_status = APICaEventGetFirstPurchaseOptionByTypeEx (event_ref, option_tag,
                                                             entitlement_type, entitlement_status,
                                                             price, extra_info_type,
                                                             extra_info);

        if (GCA_OK_MORE_OPTIONS_AVAILABLE == gca_status)
        {
            while((gca_status == GCA_OK_MORE_OPTIONS_AVAILABLE) ||
                  (gca_status ==  GCA_OK_NO_MORE_OPTIONS_AVAILABLE ))
            {
                if (idx == count)
                {
                    status = OK;
                    break;
                }

                  gca_status = APICaEventGetNextPurchaseOptionByTypeEx (event_ref, option_tag,
                                                                      entitlement_type, entitlement_status,
                                                                      price, extra_info_type,
                                                                      extra_info);
                count++;
            }
        }

        /* CQ#539759: return status GCA_ACTION_FAILED, indicating that the API call has failed to return the
        purchase option information for the reason or reasons specified in the problem 'purchase_option->extra_info'
        return parameter. Thus Engine should handle this as success inorder to return the 'purchase option object'
        with the problems returned by CASM. It is always guaranteed that there will be atleast one show stopper problem
        like CA_PROBLEM_CURRENCY_INFO_UNAVAILABLE, CA_PROBLEM_INVALID_CA_PACKET_MASK, CA_PROBLEM_CARD_NOT_AUTHORISED_MASK,
        CA_PROBLEM_CARD_ALREADY_CHAINED_MASK. */
        if (GCA_ACTION_FAILED == gca_status)
        {
            status = OK;
        }

        if((GCA_OK_NO_MORE_OPTIONS_AVAILABLE == gca_status) && ((idx == 0)))
        {
            status = OK;
        }

        return status;
    }

STATUS
    GetDolbyDigitalSupport(BOOLEAN *dd_decoder_present, IEC958_SUPPORT *iec_958_support, OPMODE_SUPPORT *op_mode_switching)
    {
        STATUS  status = ERROR;

        status = APIGetDolbyDigitalSupport(dd_decoder_present, iec_958_support, op_mode_switching);

        return status;
    }

LONG FindTimeDifference(NDS_TIME time1, NDS_TIME time2)
{
    LONG difference;

    /*  calculation of difference done in two steps to force conversion from */
    /*  unsigned to signed */

    difference = (LONG)time1.mjd - (LONG)time2.mjd;

    if (difference > 1000)
    {
        difference = 1000;
    }
    else if (difference < -1000)
    {
        difference = -1000;
    }

    difference =(LONG) ((difference * NUM_SECONDS_IN_A_DAY) + (time1.mutc - time2.mutc));

    return(difference);

}

/****************************Static Functions *************************************/

static STATUS
    ConvertXMWAPIStatus(XSTATUS xstatus)
    {
        STATUS api_status = ERROR;

        switch (xstatus)
        {
            case XSTATUS_OK:
                api_status = OK;
            break;

            case XSTATUS_PARAM_ERROR:
                api_status = ILLEGAL_PARAMETER;
            break;

            case XSTATUS_ERROR:
            default:
            break;
        }

        return (api_status);
    }

static void
    MwEventRefToDvbEventRef(const MW_EVENT_REF      *p_mw_event_ref,
                                              DVB_EVENT_REF     *p_dvb_event_ref)
    {
        p_dvb_event_ref->service_id             = p_mw_event_ref->service_id;
        p_dvb_event_ref->transport_stream_id    = p_mw_event_ref->transport_stream_id;
        p_dvb_event_ref->original_network_id    = p_mw_event_ref->original_network_id;
        p_dvb_event_ref->event_id               = p_mw_event_ref->event_id;
    }

