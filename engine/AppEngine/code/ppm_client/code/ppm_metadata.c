/******************************************************************************
*           Copyright (c) 2013       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Unified Planner                                     *
*  Task/Module Name    :  Meatadata part for PPM Module                       *
*  File Name           :  ppm_metadata.c                                      *
*  Author              :  Ashwin Nagaraja                                     *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This module deals with fetching metadata from       *
*                      :  AppEngine.                                          *
******************************************************************************/
#include <stdint.h>
#include <string.h>
#include <stdbool.h>        // For bool data type in apippm.h

/* System common headers */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"

/* Middleware specific headers includes */
#include "apitype.h"
#include "apirtc.h"
#include "apisvm.h"
#include "apiprov.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apievent.h"
#include "apisienq.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apimodem.h"
#include "apidld.h"
#include "api_ffs.h"
#include "api_eve.h"
#include "apidbm.h"
#include "apicontext.h"
#include "apippm.h"
#include "locator.h"
#include "service_common.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "lpsapi_common.h"
#include "lpsapi_util.h"
#include "lpsapi_book.h"

/* AppEngine includes */
#include "appbase.h"
#include "transportstream.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "onsim.h"
#include "storage.h"
#include "favourites.h"
#include "autofav.h"
#include "blocked.h"
#include "profile.h"
#include "servicequery.h"
#include "azlisting.h"
#include "extevtsearch.h"
#include "stream.h"

#include "ppm.h"
#include "ppm_metadata.h"
#include "appenglog.h"

#if ((defined FEATURE_UNIFIED_PLANNER_SUPPORT) && !(defined FETCH_METADATA_FROM_MDM))

#if (defined _DEBUG  || defined WIN32)
#define EPGE_DBG(params)        EPGE_PPM_DBG(params)
#else
#define EPGE_DBG(params)
#endif

/* Below structure has the data required locally */
typedef struct _PPM_PRIVATE_META_DATA
{
    PPM_API_TARGET_TYPE target_type;
    PPM_API_BOOKING_TYPE booking_type;
    PPM_API_BOOKING_UPDATE_TYPE update_type;
    PPM_API_BOOKING_STRATEGY booking_strategy;
    PPM_API_DVB_EVENT_INFO *dvb_event_info;
    LOCATOR locator;
} PPM_PRIVATE_META_DATA;

/* Create the data required for local usage */
static PPM_STATUS CreatePPM_Private_Metadata(_in_ PPM_REQUEST_INFO *req_info,
    _out_ PPM_PRIVATE_META_DATA *private_data);

/* Get the locator from content identifier */
static PPM_STATUS GetLocatorFromContentIdentifier(_in_ unsigned char *content_identifier,
    _out_ LOCATOR *locator);

/* Get the dvb event /service locator from xtv locator */
static PPM_STATUS GetDVBLocatorFromXTVLocator(_in_ LOCATOR *event_locator,
    _out_ LOCATOR *scheduler_locator);

/* Configure metadata for booking */
static PPM_STATUS ConfigureMetadata(_in_ PPM_API_REQUEST_HANDLE req_handle,
    _in_ PPM_REQUEST_INFO *req_info, _out_ PPM_PRIVATE_META_DATA *private_data);

/* Configure metadata for manual recording */
static PPM_STATUS ConfigureManualRecordingMetadata(_in_ PPM_API_REQUEST_HANDLE req_handle,
    _out_ PPM_PRIVATE_META_DATA *private_data);

/* Configure metadata for Scheduled booking */
static PPM_STATUS ConfigureScheduleRecordingMetadata(_in_ PPM_API_REQUEST_HANDLE req_handle,
    _out_ PPM_PRIVATE_META_DATA *private_data);

/* Set event metadata for booking */
static PPM_STATUS SetEventMetadataForBooking(_in_ PPM_API_REQUEST_HANDLE req_handle,
    _in_ PPM_PRIVATE_META_DATA *private_data);

/* Update event metadata for booking*/
static PPM_STATUS UpdateEventMetadataForBooking(_out_ PPM_PRIVATE_META_DATA *private_data);

/* Get the basic event info */
static PPM_STATUS GetBasicEventInfoForBooking(
    _out_ PPM_PRIVATE_META_DATA *private_data);

/* Set event metadata for booking with PPM */
static PPM_STATUS SetEventMetadataForBookingWithPPM(_in_ PPM_API_REQUEST_HANDLE req_handle,
    _in_ PPM_API_DVB_EVENT_INFO * dvb_event_info);

/* Free the memory allocated for PPM_API_STRING */
static void PPMFreePPMAPIStringParam(_in_ PPM_API_STRING **ppm_string);

/* Free the memory allocated for DVB Event Info */
static void PPMFreeDVBEventInfo(PPM_API_DVB_EVENT_INFO **dvb_event_info);

/* Set service metadata for booking with PPM */
static PPM_STATUS SetServiceInfoWithPPM(_in_ PPM_API_REQUEST_HANDLE req_handle,
    _in_ DVB_SERVICE_INFO *service_info, _in_ EXTENDED_DVB_SERVICE_INFO *ext_service_info);

static void GetExtEventInfoForBooking(_out_ PPM_PRIVATE_META_DATA *private_data);

static void GetEPGInfoBitsForBooking(_out_ PPM_PRIVATE_META_DATA *private_data);

static PPM_STATUS SetServiceMetadataForBooking(_in_ PPM_API_REQUEST_HANDLE req_handle,
    _in_ PPM_PRIVATE_META_DATA *private_data);

static PPM_STATUS GetServiceInfoForBooking(_in_ LOCATOR *event_locator,
    _out_ DVB_SERVICE_INFO *service_info, _out_ EXTENDED_DVB_SERVICE_INFO *ext_service_info);

/*****************************************************************************************/
/* @brief : Set required metadata required to execute request with PPM. */
PPM_STATUS PPM_METADATA_SetRequestMetadata(_in_ PPM_API_REQUEST_HANDLE req_handle,
    _in_ PPM_REQUEST_INFO *req_info)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;
    PPM_PRIVATE_META_DATA private_data = { 0 };

    EPGE_DBG(("PPMGetBookingMetadata"));

    if (NULL != req_info)
    {
        if (PPM_STATUS_OK ==
            CreatePPM_Private_Metadata(req_info, &private_data))
        {
            EPGE_DBG(("PPMGetBookingMetadata : target type : %d",
                      private_data.target_type));

            switch (private_data.target_type)
            {
             case PPM_API_TARGET_TYPE_ANY:
             case PPM_API_TARGET_TYPE_LOCAL_PVR:
                ppm_status =
                    ConfigureMetadata(req_handle, req_info, &private_data);
                break;

            /* NPVR request does not require any metadata */
             case PPM_API_TARGET_TYPE_NPVR:
                ppm_status = PPM_STATUS_OK;
                break;

             default:
                break;
            }
        }
    }

    EPGE_DBG(("PPMGetBookingMetadata : ppm_status : %d", ppm_status));
    return ppm_status;
}

/*****************************************************************************************/
/* @breif : Create a private structure to make param parsing easy */
static PPM_STATUS CreatePPM_Private_Metadata(_in_ PPM_REQUEST_INFO *req_info,
    _out_ PPM_PRIVATE_META_DATA *private_data)
{
    USHORT param_idx = 0;
    PPM_STATUS status = PPM_STATUS_OK;

    EPGE_DBG(("CreatePPM_Private_Metadata"));

    while ((param_idx < req_info->no_of_params) && (status == PPM_STATUS_OK))
    {
        switch (req_info->config_params[param_idx].parameter_type)
        {
        case PPM_API_PARAMETER_TYPE_TARGET_TYPE:
            private_data->target_type =
                req_info->config_params[param_idx].params.target_type;
            EPGE_DBG(("CreatePPM_Private_Metadata target type : %d",
                      private_data->target_type));
            break;

        case PPM_API_PARAMETER_TYPE_BOOKING_TYPE:
            private_data->booking_type =
                req_info->config_params[param_idx].params.booking_type;
            EPGE_DBG(("CreatePPM_Private_Metadata booking type : %d",
                      private_data->booking_type));
            break;

        case PPM_API_PARAMETER_TYPE_BOOKING_UPDATE_TYPE:
            private_data->update_type =
                req_info->config_params[param_idx].params.update_type;
            EPGE_DBG(("CreatePPM_Private_Metadata update type : %d",
                      private_data->update_type));
            break;

        case PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER:
            status = GetLocatorFromContentIdentifier(
                        req_info->config_params[param_idx].params.content_identifier,
                        &(private_data->locator));
            break;

        case PPM_API_PARAMETER_TYPE_BOOKING_STRATEGY:
            private_data->booking_strategy =
                req_info->config_params[param_idx].params.booking_strategy;
            EPGE_DBG(("CreatePPM_Private_Metadata booking_strategy : %d",
                      private_data->booking_strategy));
            break;

        case PPM_API_PARAMETER_TYPE_DVB_EVENT_INFORMATION:
            private_data->dvb_event_info =
                req_info->config_params[param_idx].params.dvb_event_info;
            EPGE_DBG(("CreatePPM_Private_Metadata dvb_event_info ptr : %p",
                      private_data->dvb_event_info));
            break;

        default:
            break;
        }
        param_idx++;
    }
    return status;
}

/*****************************************************************************************/
/* @brief : Get the locator from content identifier */
static PPM_STATUS GetLocatorFromContentIdentifier(_in_ unsigned char *content_identifier,
    _out_ LOCATOR *locator)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;
    LOCATOR dvb_locator = {0};

    if (OK == APPBASE_GetLocatorFromCU(content_identifier, locator))
    {
        ppm_status = PPM_STATUS_OK;
        if (LOCATOR_TYPE_XTV_EVENT == locator->loc_type)
        {
            if (PPM_STATUS_OK ==
                GetDVBLocatorFromXTVLocator(locator, &dvb_locator))
            {
                *locator = dvb_locator;
            }
            else
            {
                ppm_status = PPM_STATUS_NOT_OK;
            }
        }
    }

    return ppm_status;
}

/*****************************************************************************************/
/* @brief : Get the dvb event /service locator from xtv locator */
static PPM_STATUS GetDVBLocatorFromXTVLocator(_in_ LOCATOR *event_locator,
    _out_ LOCATOR *scheduler_locator)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    EPGE_DBG(("GetDVBLocatorFromXTVLocator: origin_type[%d]", event_locator->origin_type));

    /* For MRDVR content query the event info from local cache
       since XTV catalog wont have the remote content info */
    if (event_locator->origin_type == ORIGIN_TYPE_LOCAL)
    {
        xstatus = LPS_API_GetXTVEventSchedulerEventLocator(event_locator, scheduler_locator);
        scheduler_locator->origin_type = ORIGIN_TYPE_LOCAL;
    }
    else if (event_locator->origin_type == ORIGIN_TYPE_HOME_NETWORK)
    {
        /* Remote playback is happening hence retrieve scheduler locator using
           cached service ref, but it doesnt contain event id. Once event id
           is available, scheduler_locator can be filled with required info*/
    }
    else if (event_locator->origin_type == ORIGIN_TYPE_REMOTE_NETWORK)
    {
        /* We are not handling update scenario in network for now */
        xstatus = XSTATUS_OK;
    }

    EPGE_DBG(("GetDVBLocatorFromXTVLocator : xstatus[%d]", xstatus));

    return (xstatus == XSTATUS_OK) ? PPM_STATUS_OK : PPM_STATUS_NOT_OK;
}

/*****************************************************************************************/
/* @brief : Based on booking / update type set corresponding metadata */
static PPM_STATUS ConfigureMetadata(_in_ PPM_API_REQUEST_HANDLE req_handle,
    _in_ PPM_REQUEST_INFO *req_info, _out_ PPM_PRIVATE_META_DATA *private_data)
{
    PPM_STATUS ppm_status = PPM_STATUS_OK;

    EPGE_DBG(("ConfigureMetadata"));

    /* Below If else case is for booking for Once TBR, remind, record*/
    if (PPM_API_BOOKING_STRATEGY_TIMEBASE == private_data->booking_strategy)
    {
        switch (private_data->booking_type)
        {
         case PPM_API_BOOKING_TYPE_RECORD:
            ppm_status =
                ConfigureManualRecordingMetadata(req_handle, private_data);
            break;

         default:
            break;
        }
    }
    else
    {
        switch (private_data->booking_type)
        {
         case PPM_API_BOOKING_TYPE_RECORD:
         case PPM_API_BOOKING_TYPE_REMIND:
            ppm_status =
                ConfigureScheduleRecordingMetadata(req_handle, private_data);
            break;

         default:
            break;
        }
    }

    /* Below switch case is for strategy change */
    switch (private_data->update_type)
    {
    case PPM_API_BOOKING_UPDATE_TYPE_REMIND_TO_RECORD:
    case PPM_API_BOOKING_UPDATE_TYPE_RECORD_TO_REMIND:
    case PPM_API_BOOKING_UPDATE_TYPE_REMIND_TO_SERIES:
        ppm_status =
            ConfigureScheduleRecordingMetadata(req_handle, private_data);
        break;

    default:
        break;
    }

    EPGE_DBG(("ConfigureMetadata : ppm_status : %d", ppm_status));
    return ppm_status;
}

/*****************************************************************************************/
/* @brief : Set metadata for manual record booking */
static PPM_STATUS ConfigureManualRecordingMetadata(_in_ PPM_API_REQUEST_HANDLE req_handle,
    _out_ PPM_PRIVATE_META_DATA *private_data)
{
    EPGE_DBG(("ConfigureManualRecordingMetadata"));

    return SetServiceMetadataForBooking(req_handle, private_data);
}

/*****************************************************************************************/
/* @brief : Set metadata for schedule record / schedule remind booking */
static PPM_STATUS ConfigureScheduleRecordingMetadata(_in_ PPM_API_REQUEST_HANDLE req_handle,
    _out_ PPM_PRIVATE_META_DATA *private_data)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;

    if (NULL == private_data->dvb_event_info)
    {
        ppm_status = SetEventMetadataForBooking(req_handle, private_data);
    }
    else
    {
        /* PPM_API_DVB_EVENT_INFO is already set in request params, just update
           missing values */
        ppm_status = UpdateEventMetadataForBooking(private_data);
    }

    if (PPM_STATUS_OK == ppm_status)
    {
        ppm_status = SetServiceMetadataForBooking(req_handle, private_data);
    }

    return ppm_status;
}

/*****************************************************************************************/
/* @brief : Set metadata for booking with PPM */
static PPM_STATUS SetEventMetadataForBooking(_in_ PPM_API_REQUEST_HANDLE req_handle,
    _in_ PPM_PRIVATE_META_DATA *private_data)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;
    SCHEDULE_EVENT sch_event_info = { {0} };
    GENRE_SCH_GRID_EVENT *general_grid = NULL;
    NDS_TIME nds_time = { 0 };
    STATUS status = ERROR;
    ULONG start_time = 0;

    private_data->dvb_event_info = APIMalloc(sizeof(PPM_API_DVB_EVENT_INFO));
    memset(private_data->dvb_event_info, 0, sizeof(PPM_API_DVB_EVENT_INFO));
    ppm_status = UpdateEventMetadataForBooking(private_data);

    if (PPM_STATUS_OK == ppm_status)
    {
        /* Get schedule event info */
        if (private_data->locator.extra_info.cache_info.cache_type ==
            LOCATOR_CACHE_TYPE_DVB_EVENT_SEARCHED_OOB)
        {
            status =
                ENGAPIExtEvtSearchGetEventInfo(&(private_data->locator),
                                               &sch_event_info);
        }
        else
        {
            status =
                ENGAPIDvbEimGetEventInfo(&(private_data->locator),
                                         &sch_event_info);
        }

        if (OK == status)
        {
            private_data->dvb_event_info->content =
                (uint32_t) sch_event_info.evt_grid_item.event_content;
            private_data->dvb_event_info->genre =
                (uint32_t) sch_event_info.evt_grid_item.event_genre;
            private_data->dvb_event_info->rating =
                (uint32_t) sch_event_info.evt_grid_item.event_rating;

            nds_time.mjd = sch_event_info.evt_grid_item.event_start_day;
            nds_time.mutc = sch_event_info.evt_grid_item.event_start_time;

            general_grid = &(sch_event_info.evt_grid_item);


            /*In case of some of the ISDBT events, start time and duration can be undecided. In that
               case we should not do conversion */
            if (nds_time.mutc != UNDECIDED_TIME)
            {
                APINdsTimeToAnsiTimeType(&nds_time, &start_time);
                private_data->dvb_event_info->event_start_time = (PPM_API_TIMEDATE)start_time;
            }
            else
            {
                private_data->dvb_event_info->event_start_time = UNDECIDED_TIME;
            }

            if (general_grid->event_duration != UNDECIDED_TIME)
            {
                private_data->dvb_event_info->event_duration =
                    general_grid->event_duration;
            }
            else
            {
                private_data->dvb_event_info->event_duration = UNDECIDED_TIME;
            }
        }

        ppm_status =
            SetEventMetadataForBookingWithPPM(req_handle,
                                              private_data->dvb_event_info);
    }

    PPMFreeDVBEventInfo(&(private_data->dvb_event_info));

    return ppm_status;
}

/*****************************************************************************************/
/* @brief : Update PPM_API_DVB_EVENT_INFO for booking */
static PPM_STATUS UpdateEventMetadataForBooking(_out_ PPM_PRIVATE_META_DATA *private_data)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;

    ppm_status = GetBasicEventInfoForBooking(private_data);

    if (PPM_STATUS_OK == ppm_status)
    {
        GetExtEventInfoForBooking(private_data);
        GetEPGInfoBitsForBooking(private_data);
    }

    EPGE_DBG(("UpdateEventMetadataForBooking : ppm_status : %d", ppm_status));
    return ppm_status;
}

/*****************************************************************************************/
/* @brief : Get basic event info for booking eventname, event description */
static PPM_STATUS GetBasicEventInfoForBooking(_out_ PPM_PRIVATE_META_DATA *private_data)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;
    STATUS status = ERROR;
    EXTENDED_EVENT_INFO ext_event_info = { 0 };

    status =
        DVBEIM_GetExtendedEventInfo(&(private_data->locator), &ext_event_info);

    EPGE_DBG(("DVBEIM_GetExtendedEventInfo:status:%d", status));

    if (NULL != private_data->dvb_event_info->event_name)
    {
        if (private_data->dvb_event_info->event_name->string_len > 1)
        {
            ppm_status = PPM_STATUS_OK;
        }
    }
    else if ((OK == status) && (ext_event_info.event_title_length > 0))
    {
        ppm_status =
            ENGAPIPPMCreateStringParameter(&private_data->dvb_event_info->event_name,
                                           ext_event_info.event_title,
                                           ext_event_info.event_title_length);
    }
    else
    {
        /* do nothing */
    }

    /* IF ext_event_desc is not filled up in request params */
    if ((NULL == private_data->dvb_event_info->ext_event_desc)
        && (PPM_STATUS_OK == ppm_status) && (OK == status)
        && (ext_event_info.event_synopsis_length > 0))
    {
        ENGAPIPPMCreateStringParameter(&private_data->dvb_event_info->ext_event_desc,
                                       ext_event_info.event_synopsis,
                                       ext_event_info.event_synopsis_length);
    }

    EPGE_DBG(("GetBasicEventInfoForBooking ppm_status : %d", ppm_status));
    return ppm_status;
}

/*****************************************************************************************/
/* @brief : Get ext_event_infob and set to private_data */
static void GetExtEventInfoForBooking(_out_ PPM_PRIVATE_META_DATA *private_data)
{
#ifdef FEATURE_EXT_EVENT_INFO
    EXTENDED_EVENT_DESCRIPTION extended_event_descr = { 0 };
    ULONG evt_start_time = 0;
    STATUS status = ERROR;

    if (NULL == private_data->dvb_event_info->ext_event_info)
    {
        extended_event_descr.len = EPGE_MAX_DVB_EXTENDED_EVENT_INFO_LEN;
        evt_start_time = (ULONG) private_data->dvb_event_info->event_start_time;

        status =
            ENGAPIDvbEimGetExtendedEventDescription(&(private_data->locator),
                                                    &extended_event_descr.descr,
                                                    &extended_event_descr.len,
                                                    evt_start_time);

        if ((OK == status) && (NULL != extended_event_descr.descr) &&
            (extended_event_descr.len > 0))
        {
            ENGAPIPPMCreateStringParameter(&private_data->dvb_event_info->ext_event_info,
                                           extended_event_descr.descr,
                                           extended_event_descr.len);
        }
    }
#endif /*FEATURE_EXT_EVENT_INFO*/
}

/*****************************************************************************************/
/* @brief : Get epg_info_data and set to private_data */
static void GetEPGInfoBitsForBooking(_out_ PPM_PRIVATE_META_DATA * private_data)
{
    UBYTE epg_info_data[EPGE_MAX_EPG_BIT_INFO_LENGTH + 1] = { 0 };

    if (EPGE_MAX_EPG_BIT_INFO_LENGTH > 0)
    {
        if (OK == ENGAPIDvbEimGetEPGInfoBits(&(private_data->locator),
                                             EPGE_MAX_EPG_BIT_INFO_LENGTH,
                                             epg_info_data))
        {
            ENGAPIPPMCreateStringParameter(&(private_data->dvb_event_info->epg_info_data),
                                           epg_info_data,
                                           EPGE_MAX_EPG_BIT_INFO_LENGTH);
        }
    }
}

/*****************************************************************************************/
/* @brief : Set PPM_API_DVB_EVENT_INFO with PPM, for given request handle */
static PPM_STATUS SetEventMetadataForBookingWithPPM(_in_ PPM_API_REQUEST_HANDLE req_handle,
    _in_ PPM_API_DVB_EVENT_INFO *dvb_event_info)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;
    PPM_API_PARAMETER ppm_api_param = { 0 };

    EPGE_DBG(("SetEventMetadataForBookingWithPPM"));

    ppm_api_param.item_indx = 0;
    ppm_api_param.parameter_type = PPM_API_PARAMETER_TYPE_DVB_EVENT_INFORMATION;
    ppm_api_param.params.dvb_event_info = dvb_event_info;

    if (PPM_API_STATUS_OK == PPM_API_SetParameters(req_handle, 1, &ppm_api_param))
    {
        ppm_status = PPM_STATUS_OK;
    }

    EPGE_DBG(("SetEventMetadataForBookingWithPPM : ppm_status : %d",
              ppm_status));
    return ppm_status;
}

/*****************************************************************************************/
/* @brief : free memory allocated for PPM_API_DVB_EVENT_INFO */
static void PPMFreeDVBEventInfo(PPM_API_DVB_EVENT_INFO ** dvb_event_info)
{
    if ((NULL != dvb_event_info) && (NULL != *dvb_event_info))
    {
        PPMFreePPMAPIStringParam(&((*dvb_event_info)->event_name));
        PPMFreePPMAPIStringParam(&((*dvb_event_info)->ext_event_desc));
        PPMFreePPMAPIStringParam(&((*dvb_event_info)->ext_event_info));
        PPMFreePPMAPIStringParam(&((*dvb_event_info)->epg_info_data));

        APIFree(*dvb_event_info);
        *dvb_event_info = NULL;
    }
}

/*****************************************************************************************/
/* @brief : free memory allocated for PPM_API_STRING */
static void PPMFreePPMAPIStringParam(_in_ PPM_API_STRING **ppm_string)
{
    if ((NULL != ppm_string) && (NULL != *ppm_string))
    {
        if (NULL != (*ppm_string)->pString)
        {
            APIFree((*ppm_string)->pString);
            (*ppm_string)->pString = NULL;
        }

        APIFree(*ppm_string);
        *ppm_string = NULL;
    }
}

/*****************************************************************************************/
/* @brief : Set service metadata for request with PPM */
static PPM_STATUS SetServiceMetadataForBooking(_in_ PPM_API_REQUEST_HANDLE req_handle,
    _in_ PPM_PRIVATE_META_DATA *private_data)
{
    DVB_SERVICE_INFO service_info = { 0 };
    EXTENDED_DVB_SERVICE_INFO ext_service_info = { 0 };
    UBYTE srv_title[MAX_DVB_TITLE + 1] = { 0 };
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;

    ext_service_info.title = srv_title;
    ext_service_info.title_length = MAX_DVB_TITLE;

    if (PPM_STATUS_OK ==
        GetServiceInfoForBooking(&(private_data->locator),
                                 &service_info,
                                 &ext_service_info))
    {
        ppm_status =
            SetServiceInfoWithPPM(req_handle, &service_info, &ext_service_info);
    }

    EPGE_DBG(("SetServiceMetadataForBooking status : [%d]", ppm_status));

    return ppm_status;
}

/*****************************************************************************************/
/* @brief : Fetch service metadata for request, given the locator */
static PPM_STATUS GetServiceInfoForBooking(_in_ LOCATOR *locator,
    _out_ DVB_SERVICE_INFO *service_info, _out_ EXTENDED_DVB_SERVICE_INFO *ext_service_info)
{
    STATUS status = ERROR;
    LOCATOR srv_loc = { 0 };

    EPGE_DBG(("GetServiceInfoForBooking"));

    if ((LOCATOR_TYPE_DVB_SERVICE == locator->loc_type) ||
        (LOCATOR_TYPE_DVB_REF_SERVICE == locator->loc_type) ||
        (LOCATOR_TYPE_DVB_TS_SERVICE == locator->loc_type))
    {
        srv_loc = *locator;
    }
    else
    {
        APPBASE_GetServiceLocatorFromEventLocator(locator, &srv_loc);
    }

    if (OK ==
        ENGAPIServiceQueryGetDVBServiceInfoFromServiceLocator(&srv_loc,
                                                              service_info))
    {
        switch (srv_loc.extra_info.cache_info.cache_type)
        {
        case LOCATOR_CACHE_TYPE_DVB_SI:
            status =
                ENGAPIDvbSimGetExtendedServiceInfo(&srv_loc, ext_service_info);
            break;

        case LOCATOR_CACHE_TYPE_DVB_FTA_STORED:
            status =
                ENGAPIOnSimGetExtendedServiceInfo(&srv_loc, ext_service_info);
            break;

        default:
            EPGE_ERROR_DBG(("Unknown cache type"));
            break;
        }
    }

    EPGE_DBG(("GetServiceInfoForBooking : status : %d", status));
    return (OK == status) ? PPM_STATUS_OK : PPM_STATUS_NOT_OK;
}

/*****************************************************************************************/
/* @brief : Set service metadata for given request with PPM */
static PPM_STATUS SetServiceInfoWithPPM(_in_ PPM_API_REQUEST_HANDLE req_handle,
    _in_ DVB_SERVICE_INFO *service_info, _in_ EXTENDED_DVB_SERVICE_INFO *ext_service_info)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;
    PPM_API_PARAMETER ppm_api_param = { 0 };
    PPM_API_SERVICE_INFO ppm_api_service_info = { 0 };
    PPM_API_STRING ppm_api_string = { 0 };

    EPGE_DBG(("SetServiceInfoWithPPM"));

    ppm_api_param.item_indx = 0;
    ppm_api_param.parameter_type = PPM_API_PARAMETER_TYPE_SERVICE_INFORMATION;

    ppm_api_service_info.channel_number = (uint16_t) service_info->pseudo_ch;
    ppm_api_service_info.service_type = (uint8_t) service_info->serv_type;

    ppm_api_service_info.is_radio_service = false;

    if ((service_info->serv_type == SRVC_TYPE_DIGITAL_RADIO) ||
        (service_info->serv_type == SRVC_TYPE_FM_RADIO))
    {
        ppm_api_service_info.is_radio_service = true;
    }

    switch (service_info->serv_type)
    {
    case SRVC_TYPE_AVC_HD_DIGITAL_TV:
        ppm_api_service_info.resolution_type =
            PPM_API_STREAM_DEFINITION_TYPE_HD_VIDEO;
        break;

    case SRVC_TYPE_3D_HD_DIGITAL_TV:
        ppm_api_service_info.resolution_type =
            PPM_API_STREAM_DEFINITION_TYPE_3D_VIDEO;
        break;

    default:
        ppm_api_service_info.resolution_type =
            PPM_API_STREAM_DEFINITION_TYPE_SD_VIDEO;
        break;
    }

    ppm_api_string.pString = ext_service_info->title;
    ppm_api_string.string_len = (uint32_t) ext_service_info->title_length;
    ppm_api_service_info.service_name = &ppm_api_string;

    ppm_api_param.params.service_info = &ppm_api_service_info;

    /* Set service info param with PPM */
    if (PPM_API_STATUS_OK ==
        PPM_API_SetParameters(req_handle, 1, &ppm_api_param))
    {
        ppm_status = PPM_STATUS_OK;
    }

    EPGE_DBG(("SetServiceInfoWithPPM ppm_status : [%d]", ppm_status));
    return ppm_status;
}

#endif                          /* FEATURE_UNIFIED_PLANNER_SUPPORT */

