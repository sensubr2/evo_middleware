/*******************************************************************************
 *            Copyright (c) 2013       : NDS - NDS is now CISCO                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file lps_dvbeim.c
 *  \brief DVB Event information module
 *
 *  This module is responsible for providing dvb eit informaions to internal lps
 *  modules
 *
 *  \see lps_dvbeim.h
 *
 *  $$Author: $
 */

/*******************************************************************************
 *                            File Header includes                             *
 ******************************************************************************/
#include <time.h>
#include "string.h"

/* API includes */
#include "type.h"
#include "device.h"

/* XTV specific headers */
#include "xtv1_037.h"
#include "xt_t048.h"
#include "xsignup.h"

/* Middle ware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apicdb.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apicontext.h"
#include "apiofs.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apigui.h"
#include "apirtc.h"
#include "api_ffs.h"
#include "coredbg.h"
#include "apixdbg.h"
#include "locator.h"
#include "service_common.h"

/* NVRAM */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* LPS */
#include "lpsapi_common.h"
#include "lpsapi_book.h"
#include "lpsapi_util.h"

#include "lps_util.h"
#include "lps_dvbeim.h"
#include "lps_service.h"
#include "lps_config.h"
#include "lps_debug.h"

/******************************************************************************
 *                               Defines                                      *
 ******************************************************************************/

#define SYNOPSIS_MAX_SIZE   (255)

/*******************************************************************************
 *                            Strutures Definiions                             *
 *******************************************************************************/

/*******************************************************************************
 *                            Static Variables                                 *
 *******************************************************************************/

/*******************************************************************************
 *                        Local Function Prototypes                            *
 *******************************************************************************/

#ifdef FEATURE_EIT_CACHE_IN_FLASH
static BOOLEAN IsEITShceduleFlashDBAccessAllowed(void);
#endif

static STATUS getExtendedEventInfo(_in_ LOCATOR *evt_loc,
    _in_out_ EXTENDED_EVENT_INFO *evt_ext_info);

#ifndef FEATURE_EITPF_OTHERS
static BOOLEAN IsTunedService(_in_ LOCATOR *evt_loc);
#endif /*FEATURE_EITPF_OTHERS*/

static STATUS getDVBExtendedEitPFInfo(_in_ LOCATOR *evt_loc,
    _in_out_ EXTENDED_EVENT_INFO *evt_ext_info);

static USHORT getServiceType(_in_ LOCATOR *evt_loc);

static STATUS getDVBEventInfo(_in_ LOCATOR *evt_loc, _in_out_ LPS_BOOKABLE_EVENT_INFO *evt_info, _in_ UBYTE max_size);

static STATUS getDVBEitPFInfo(_in_ LOCATOR *evt_loc,
    _in_out_ LPS_BOOKABLE_EVENT_INFO *evt_info);

#ifdef FEATURE_NVOD
static STATUS GetExtendedRefEventInfo(SERVICE_REF *service_reference, USHORT event_id,
    EXTENDED_EVENT_INFO *event_info);

static STATUS GetRefEventInfoByEventId(DVB_EVENT_REF *nvod_ref_event,
    NVOD_GENRE_REF_EVENT *nvod_grid);
#endif

#ifdef FEATURE_EXT_EVENT_INFO
static STATUS getExtendedEventDescription(_in_ LOCATOR *evt_loc, _in_ UBYTE *event_ext_descr,
    _in_out_ USHORT *size,_in_ ULONG evt_start_time);
#endif

/*******************************************************************************
 *                  Public Function Definitions                                *
 *******************************************************************************/

/* Retrieve the Event information from core */
STATUS LPSDVBEIM_GetEPGInfoBits(_in_ LOCATOR *event_locator, _in_ UBYTE num_bytes,
    _out_ UBYTE* epg_info)
{
    SERVICE_REF service_ref = {0};
    DVB_EVENT_REF event_ref = {0};
    STATUS status = ERROR;
    BOOLEAN is_eit_access_allowed = TRUE;

    event_ref = event_locator->loc.evt_ref;

    service_ref.service_id          = event_ref.service_id;
    service_ref.original_network_id = event_ref.original_network_id;
    service_ref.transport_stream_id = event_ref.transport_stream_id;

#ifdef FEATURE_EIT_CACHE_IN_FLASH
    is_eit_access_allowed = IsEITShceduleFlashDBAccessAllowed();
#endif
    if (is_eit_access_allowed == TRUE)
    {
        status = APIGetSchEpgInformation(service_ref, event_ref.event_id, epg_info, num_bytes);
    }

    return status;
}

STATUS LPSDVBEIM_GetExtendedEventInfo(_in_ LOCATOR *evt_loc,
    _out_ EXTENDED_EVENT_INFO *sch_event_extended_info)
{
    STATUS status = ERROR;
    BOOLEAN is_eit_access_allowed = TRUE;

#ifdef FEATURE_EIT_CACHE_IN_FLASH
    is_eit_access_allowed = IsEITShceduleFlashDBAccessAllowed();
#endif
    if ((is_eit_access_allowed == TRUE) && (evt_loc != NULL) &&
        (sch_event_extended_info != NULL))
    {
        status = getExtendedEventInfo(evt_loc, sch_event_extended_info);
    }
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
             "LPSDVBEIM_GetExtendedEventInfo: ", "Return status %d", status));

    return status;
}

/* Retrieve the Event information from core */
STATUS LPSDVBEIM_GetEventInfo(_in_ LOCATOR *evt_loc, _out_ LPS_BOOKABLE_EVENT_INFO *sch_event_info, UBYTE max_size)
{
    STATUS              status              = ERROR         ;
    BOOLEAN             is_eit_access_allowed = TRUE;

#ifdef FEATURE_EIT_CACHE_IN_FLASH
    is_eit_access_allowed = IsEITShceduleFlashDBAccessAllowed();
#endif
    if((sch_event_info != NULL) && (evt_loc != NULL) && (evt_loc->loc_type == LOCATOR_TYPE_DVB_EVENT) && (is_eit_access_allowed == TRUE))
    {
        status = getDVBEventInfo(evt_loc, sch_event_info, max_size);
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSDVBEIM_GetEventInfo: ",
             "Return status %d",status));

    return status;
}

/* Retrieve the Event name */
STATUS LPSDVBEIM_GetEventName(_in_ LOCATOR *evt_loc, _out_ UBYTE *evt_name, _in_out_ USHORT *size)
{
    STATUS              status                  = ERROR;
    EXTENDED_EVENT_INFO evt_ext_info            = {0};
    UBYTE               event_title[EPGE_NV_MAX_EVENT_NAME_SIZE + 1] = {0};
    UBYTE               event_synposis[SYNOPSIS_MAX_SIZE + 1] = {0};

    if ((evt_loc != NULL) && (evt_name != NULL) && (size != NULL))
    {
        evt_ext_info.event_title = event_title;
        evt_ext_info.event_title_length = EPGE_NV_MAX_EVENT_NAME_SIZE + 1;
        evt_ext_info.event_synopsis = event_synposis;
        evt_ext_info.event_synopsis_length = SYNOPSIS_MAX_SIZE;

        status = LPSDVBEIM_GetExtendedEventInfo(evt_loc, &evt_ext_info);

        if (status == OK)
        {
            if (*size > evt_ext_info.event_title_length)
            {
                *size = evt_ext_info.event_title_length;
            }

            APIStrnCpy(evt_name, evt_ext_info.event_title, *size);

            LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSDVBEIM_GetEventName: ",
                     "eventName [%s]", evt_ext_info.event_title));
        }
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "LPSDVBEIM_GetEventName: ",
             "status [%d]", status));

    return status;
}

STATUS LPSDVBEIM_GetCRIDInfoFromEvent(_in_ LOCATOR *evt_loc, _out_ CRID_INFO *crid_info)
{
    STATUS              status                  = ERROR;
    BOOLEAN             is_eit_access_allowed   = TRUE;

#ifdef FEATURE_EIT_CACHE_IN_FLASH
    is_eit_access_allowed = IsEITShceduleFlashDBAccessAllowed();
#endif
    if ((is_eit_access_allowed == TRUE) && (evt_loc != NULL) && (crid_info != NULL))
    {
        status = APISchGetSeriesCridInfo(evt_loc->loc.evt_ref, crid_info);
    }

    return status;
}

STATUS LPSDVBEIM_GetSeriesExtendedInfo(GROUP_INFO *group_info)
{
    return ERROR;
}

STATUS LPSDVBEIM_GetSeriesInfo(_in_ LOCATOR *evt_loc,_out_ BOOLEAN *is_series,
                            _out_ USHORT *series_id)
{
    CRID_INFO crid_info = {0};
    BOOLEAN is_eit_access_allowed = TRUE;
    STATUS status = ERROR;

#ifdef FEATURE_EIT_CACHE_IN_FLASH
    is_eit_access_allowed = IsEITShceduleFlashDBAccessAllowed();
#endif
     *is_series = FALSE;
    if ((is_eit_access_allowed == TRUE) && (evt_loc != NULL))
    {
        status = LPSDVBEIM_GetCRIDInfoFromEvent(evt_loc, &crid_info);
        if (status == OK)
        {
            status = ERROR;
            if (is_series != NULL)
            {
                status = OK;
                *is_series = (BOOLEAN)(crid_info.series_id != ILLEGAL_SERIES_ID);
            }
            if (series_id != NULL)
            {
                status = OK;
                *series_id = crid_info.series_id;
            }
        }
        else if (status == ILLEGAL_FEATURE)
        {
            /* CQ#751601: Series property query in Zapper projects results ILLEGAL_FEATURE So
            this is also treated as Success criteria. */
            status = OK;
        }
    }
    return status;
}

/*Function to get DVB Event Refference from DVB Service Refference */
STATUS LPSDVBEIM_GetEventRefFromServiceRef(_in_ SERVICE_REF *service_ref,
    _out_ DVB_EVENT_REF *event_ref )
{
    STATUS              status      =   OK;

    event_ref->service_id               = service_ref->service_id;
    event_ref->original_network_id      = service_ref->original_network_id;
    event_ref->transport_stream_id      = service_ref->transport_stream_id;
    event_ref->event_id                 = 0;
    return status;
}

#ifdef FEATURE_EXT_EVENT_INFO
/* API to Retrieve the Event Extended Information from core. This gives long description
(EPGE_MAX_DVB_EXTENDED_EVENT_INFO_LEN chars, defined in memcfg.h) about the event. */
STATUS LPSDVBEIM_GetExtendedEventDescription(_in_ LOCATOR *evt_loc, _out_ UBYTE **ext_event_desc,
    _in_out_ USHORT *size, _in_ ULONG evt_start_time)
{
    STATUS  status  = ERROR;
    BOOLEAN is_eit_access_allowed = TRUE;

    LPS_FUNC_ENTRY((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "LPSDVBEIM_GetExtendedEventDescription", "Entry"));
#ifdef FEATURE_EIT_CACHE_IN_FLASH
    is_eit_access_allowed = IsEITShceduleFlashDBAccessAllowed();
#endif
    if (is_eit_access_allowed == TRUE)
    {
        if ((ext_event_desc != NULL) && (evt_loc!=NULL) && (size != NULL))
        {
            memset(*ext_event_desc, 0, LPS_MAX_DVB_EXEVENT_INFO_LEN);
            status = getExtendedEventDescription(evt_loc, *ext_event_desc, size, evt_start_time);
            if(status !=OK)
            {
                LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSDVBEIM_GetExtendedEventDescription: ",
                    "Failed to get extended synopsis, status[%d] !",status));
            }
        }
        else
        {
            LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "LPSDVBEIM_GetExtendedEventDescription: ",
                "Invalid parameter passed!"));
        }
    }
    LPS_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "LPSDVBEIM_GetExtendedEventDescription:",
        " status = %d",status));

    return status;
}

/*******************************************************************************
 *                  Static Function Definitions                                *
 *******************************************************************************/
static STATUS getExtendedEventDescription(_in_ LOCATOR *evt_loc, _in_ UBYTE *event_ext_descr,
    _in_out_ USHORT *size,_in_ ULONG evt_start_time)
{
    DVB_EVENT_REF dvb_event_ref = {0};
    NDS_TIME evt_time={0};
    BOOLEAN time_search=FALSE;
    STATUS status = ERROR;

    dvb_event_ref= evt_loc->loc.evt_ref;
    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "getExtendedEventDescription: ",
        "Get info for event id[%d]service id[%d]",dvb_event_ref.event_id,dvb_event_ref.service_id));
    *size = EPGE_MAX_DVB_EXTENDED_EVENT_INFO_LEN;
    if(evt_start_time!= 0)
    {
        status = APIAnsiTimeTypeToNdsTime(&evt_start_time,&evt_time);
        if(status == OK)
        {
            time_search=TRUE;
        }
    }
    status = APIRetrieveExtendedEventInfo((const DVB_EVENT_REF*)&dvb_event_ref,&evt_time,event_ext_descr,size,time_search);
    if(status != OK)
    {
        LPS_ERR((CORE_SEVERITY_FATAL, INS_FILE_LINE, "getExtendedEventDescription: ",
            "Failed to get extended info from core, status[%d]",status));
    }
    return status;
}
#endif /*FEATURE_EXT_EVENT_INFO*/

#ifdef FEATURE_EIT_CACHE_IN_FLASH
static BOOLEAN IsEITShceduleFlashDBAccessAllowed(void)
{
    STATUS status = ERROR;
    BOOLEAN access_allowed = TRUE;
    EITSC_FLASH_COMMAND flash_command = {0};

    flash_command.eitsc_command = GET_EITSC_FLASH_DB_ACCESS_STATUS;
    status = APIEitscStorageControl(&flash_command);

    if (status == OK)
    {
        if (flash_command.flash_data.flash_access_status == FLASH_ACCESSING)
        {
            access_allowed = FALSE;
        }
    }
    else
    {
        LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "IsEITShceduleFlashDBAccessAllowed ",
                "APIEitscStorageControl return status %d", status));
    }

    LPS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "IsEITShceduleFlashDBAccessAllowed ", "access_allowed %d", access_allowed));

    return access_allowed;
}
#endif /* FEATURE_EIT_CACHE_IN_FLASH */

static STATUS getExtendedEventInfo(_in_ LOCATOR *evt_loc,
    _in_out_ EXTENDED_EVENT_INFO *evt_ext_info)
{
    STATUS status = ERROR;
    SERVICE_REF serv_ref = {0};

    if ((NULL != evt_ext_info->event_title) && (NULL != evt_ext_info->event_synopsis))
    {
        /* prepare it for the core query */
        serv_ref.original_network_id = evt_loc->loc.evt_ref.original_network_id;
        serv_ref.transport_stream_id = evt_loc->loc.evt_ref.transport_stream_id;
        serv_ref.service_id = evt_loc->loc.evt_ref.service_id;

        /* get the extended event info from the core */
        if(evt_loc->loc_type == LOCATOR_TYPE_DVB_EVENT)
        {
#ifndef FEATURE_EITPF_OTHERS
            /*Currently tuned service*/
            if(TRUE == IsTunedService(evt_loc))
#endif  /*FEATURE_EITPF_OTHERS*/
            {
                status = getDVBExtendedEitPFInfo(evt_loc, evt_ext_info);
            }

            if(status != OK)
            {
                status = APIGetExtendedEventInfo(&serv_ref, evt_loc->loc.evt_ref.event_id,
                            evt_ext_info);
            }
        }
#ifdef FEATURE_NVOD
        else if(evt_loc->loc_type == LOCATOR_TYPE_DVB_REF_EVENT)
        {
            status = GetExtendedRefEventInfo(&serv_ref, evt_loc->loc.evt_ref.event_id,
                        evt_ext_info);
        }
#endif /* FEATURE_NVOD */
    }

    return status;
}

#ifndef FEATURE_EITPF_OTHERS
/* It is not required to check for currently tuned service if EITPF Others is scheduled.
 * If EITPF Others support is not there, we need check for currently tuned service.
 */
/* Compares sent service locator & current decoder service locator */
static BOOLEAN IsTunedService(_in_ LOCATOR *evt_loc)
{
    BOOLEAN         is_tuned_service = FALSE;
    LOCATOR         decoder_loc = {0};
    LOCATOR         locator1 = {0};
    LOCATOR         locator2 = {0};
    LPS_STREAM_TYPE stream_type = LPS_STREAM_TYPE_NONE;
    STATUS status = ERROR;

    /* ULive00677442  if stream type is STREAM_TYPE_LIVE or STREAM_TYPE_REVIEWBUFFER_PLAYBACK
       then only we need to query for the current decoder service locator, this is the
       appropreate API to get current decoding service locator. */
    status = LPSCONFIG_GetCurrentDecoderLocator(LPSCONFIG_GetPrimaryContextId(), &decoder_loc);
    stream_type = LPSCONFIG_GetCurrentDecoderStreamType(LPSCONFIG_GetPrimaryContextId());

    if (OK == status)
    {
		if ((LPS_STREAM_TYPE_LIVE == stream_type) || (LPS_STREAM_TYPE_REVIEWBUFFER_PLAYBACK == stream_type))
        {
            locator1 = decoder_loc;
            locator2.loc_type = LOCATOR_TYPE_DVB_SERVICE;
            locator2.loc.srv_ref.original_network_id = evt_loc->loc.evt_ref.original_network_id;
            locator2.loc.srv_ref.transport_stream_id = evt_loc->loc.evt_ref.transport_stream_id;
            locator2.loc.srv_ref.service_id = evt_loc->loc.evt_ref.service_id;
        }
        LPS_UTIL_EqualLocator(&locator1, &locator2, &is_tuned_service);
    }

    return is_tuned_service;
}
#endif /* FEATURE_EITPF_OTHERS */

static STATUS getDVBExtendedEitPFInfo(_in_ LOCATOR *evt_loc,
    _in_out_ EXTENDED_EVENT_INFO *evt_ext_info)
{
    BOOLEAN             is_pfsch                = FALSE;
    STATUS              status                  = ERROR;
    STATUS              Pfret                   = ERROR;
    NDS_TIME            Pftime                  = {0};
    ULONG               Pfdur                   = 0;
    USHORT              Pfev_id                 = 0;
    UBYTE               Pfuser_nibbles          = 0;
    UBYTE               Pfevent_content         = 0;
    UBYTE               Pfevent_rating          = 0;
    USHORT              str_len                 = 0;
    SERVICE_REF         ser_ref                 = {0};
    UBYTE               evt_name[EPGE_NV_MAX_EVENT_NAME_SIZE +1] = {0};
    UBYTE               evt_synopsis[SYNOPSIS_MAX_SIZE] = {0};

    ser_ref.service_id          = evt_loc->loc.evt_ref.service_id;
    ser_ref.transport_stream_id = evt_loc->loc.evt_ref.transport_stream_id;
    ser_ref.original_network_id = evt_loc->loc.evt_ref.original_network_id;

    status = APIPfCommenceEventPFEnquiry();
    if(status == OK)
    {
        /* Present Event */
        status = APIPfEvent(&ser_ref, 0, &Pftime, &Pfdur, &Pfev_id);

        if(Pfev_id == evt_loc->loc.evt_ref.event_id)
        {
            is_pfsch = TRUE;
        }
        else
        {
            /* Following Event */
            Pftime.mjd = 0;
            Pftime.mutc = 0;
            Pfdur = 0;
            Pfev_id = 0;

            status = APIPfEvent(&ser_ref,1,&Pftime,&Pfdur,&Pfev_id);

            if(Pfev_id == evt_loc->loc.evt_ref.event_id)
            {
                is_pfsch = TRUE;
            }
            else
            {
                is_pfsch = FALSE;
            }
        }
        if(is_pfsch)
        {
            evt_ext_info->event_duration = Pfdur;

            /* get event name */
            Pfret = APIPfEventName(&(evt_loc->loc.evt_ref), evt_name,
                            EPGE_NV_MAX_EVENT_NAME_SIZE + 1);

            if(Pfret == OK)
            {
                APIStrCpy( evt_ext_info->event_title, (const UBYTE*)evt_name);
            }

            APIStrLen(evt_ext_info->event_title, &(str_len));
            evt_ext_info->event_title_length = (UBYTE)str_len;

            /* get event rating */
            status = APIPfEventRating(&(evt_loc->loc.evt_ref), &Pfevent_rating);

            evt_ext_info->event_rating = Pfevent_rating;

            /*  get event content */
            status = APIPfEventContent(&(evt_loc->loc.evt_ref), &Pfevent_content, &Pfuser_nibbles);

            evt_ext_info->event_content = Pfuser_nibbles;
            evt_ext_info->event_genre = Pfevent_content;

            /*get event description*/
            Pfret = APIPfEventDescription(&(evt_loc->loc.evt_ref), evt_synopsis, SYNOPSIS_MAX_SIZE);

            if(Pfret == OK)
            {
                APIStrCpy( evt_ext_info->event_synopsis, (const UBYTE*)evt_synopsis);
            }

            APIStrLen(evt_ext_info->event_synopsis, &(str_len));
            evt_ext_info->event_synopsis_length = (UBYTE)str_len;
            if(Pfret == OK)
            {
                status = OK;
            }
            if (getServiceType(evt_loc) == SRVC_TYPE_DIGITAL_RADIO)
            {
                status = OK;
                /* Although event name is present the Core returns 0xDB15 = SECTION_UNAVAILABLE
                   for enquiries into APIEventRating or content. Music channels have no rating.
                   To get round this, for radio services (music or radio) so long as the event name
                   has been obtained set the status to OK so that the banner is drawn.
                 */
            }
        }
        else
        {
            status = ERROR;
        }
        APIPfFinishEventPFEnquiry();
    }

    return status;

}

static USHORT getServiceType(_in_ LOCATOR *evt_loc)
{
    LOCATOR srv_loc = {0};
    EPG_SERVICE_INFO serv_info = {{0}};

    switch(evt_loc->loc_type)
    {
    case LOCATOR_TYPE_DVB_EVENT:
        srv_loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
        break;
    case LOCATOR_TYPE_DVB_REF_EVENT:
        srv_loc.loc_type = LOCATOR_TYPE_DVB_REF_SERVICE;
        break;
    case LOCATOR_TYPE_DVB_TS_EVENT:
        srv_loc.loc_type = LOCATOR_TYPE_DVB_TS_SERVICE;
        break;
    }
    srv_loc.loc.srv_ref.service_id          = evt_loc->loc.evt_ref.service_id;
    srv_loc.loc.srv_ref.transport_stream_id = evt_loc->loc.evt_ref.transport_stream_id;
    srv_loc.loc.srv_ref.original_network_id = evt_loc->loc.evt_ref.original_network_id;

    LPSSERVICE_GetEPGServiceInfoFromServiceLocator(&srv_loc, &serv_info);

    return serv_info.serv_type;
}

/* Reterive and cache the event information from the core */
static STATUS getDVBEventInfo(_in_ LOCATOR *evt_loc, _in_out_ LPS_BOOKABLE_EVENT_INFO *evt_info, UBYTE max_size)
{
    STATUS status = ERROR;

    if(evt_loc->loc_type == LOCATOR_TYPE_DVB_EVENT)
    {
#ifndef FEATURE_EITPF_OTHERS
        /*Currently tuned service*/
        if(TRUE == IsTunedService(evt_loc))
#endif  /*FEATURE_EITPF_OTHERS*/
        {
            status = getDVBEitPFInfo(evt_loc, evt_info);
        }
        if(status != OK)
        {
            /* get the event info from core */
            status = APISchGetEventInfoByEventId(&(evt_loc->loc.evt_ref), &evt_info->evt_grid_item, max_size);
        }
    }

    return status;
}

/*Retrieve and cache the EITPF Info from the core if it has/is PF*/
static STATUS getDVBEitPFInfo(_in_ LOCATOR *evt_loc,
    _in_out_ LPS_BOOKABLE_EVENT_INFO *evt_info)
{
    BOOLEAN             is_pfsch                = FALSE;
    STATUS              status                  = ERROR;
    STATUS              Pfret                   = ERROR;
    NDS_TIME            Pftime                  = {0};
    ULONG               Pfdur                   = 0;
    USHORT              Pfev_id                 = 0;
    UBYTE               Pfuser_nibbles          = 0;
    UBYTE               Pfevent_content         = 0;
    UBYTE               Pfevent_rating          = 0;
    SERVICE_REF         ser_ref                 = {0};

    ser_ref.service_id          = evt_loc->loc.evt_ref.service_id;
    ser_ref.transport_stream_id = evt_loc->loc.evt_ref.transport_stream_id;
    ser_ref.original_network_id = evt_loc->loc.evt_ref.original_network_id;

    status = APIPfCommenceEventPFEnquiry();
    if(status == OK)
    {
        /* Present Event */
        APIPfEvent(&ser_ref, (UBYTE)0, &Pftime, &Pfdur, &Pfev_id);
        if(Pfev_id == evt_loc->loc.evt_ref.event_id)
        {
            is_pfsch = TRUE;
        }
        else
        {
            /* Following Event */
            Pftime.mjd = 0;
            Pftime.mutc = 0;
            Pfdur = 0;
            Pfev_id = 0;
            APIPfEvent(&ser_ref, (UBYTE)1, &Pftime, &Pfdur, &Pfev_id);

            if(Pfev_id == evt_loc->loc.evt_ref.event_id)
            {
                is_pfsch = TRUE;
            }
            else
            {
                is_pfsch = FALSE;
            }
        }

        if(is_pfsch)
        {
            evt_info->evt_grid_item.event_duration = Pfdur;
            evt_info->evt_grid_item.event_start_time = Pftime.mutc;
            evt_info->evt_grid_item.event_start_day = Pftime.mjd;
            evt_info->evt_grid_item.event_id = Pfev_id;

            /* get event name */
                Pfret = APIPfEventName(&(evt_loc->loc.evt_ref), evt_info->evt_grid_item.event_name,
                            EPGE_NV_MAX_EVENT_NAME_SIZE + 1);

            /* get event rating */
            status = APIPfEventRating(&(evt_loc->loc.evt_ref), &Pfevent_rating);

            evt_info->evt_grid_item.event_rating = Pfevent_rating;

            /*  get event content */
            status = APIPfEventContent(&(evt_loc->loc.evt_ref), &Pfevent_content, &Pfuser_nibbles);

            evt_info->evt_grid_item.event_content = Pfuser_nibbles;
            evt_info->evt_grid_item.event_genre = Pfevent_content;

            if(Pfret == OK)
            {
                status = OK;
            }

            /* Service Reference */
            if (getServiceType(evt_loc) == SRVC_TYPE_DIGITAL_RADIO)
            {
                status = OK;
                /* Although event name is present the Core returns 0xDB15 = SECTION_UNAVAILABLE
                   for enquiries into APIEventRating or content. Music channels have no rating.
                   To get round this, for radio services (music or radio) so long as the event name
                   has been obtained set the status to OK so that the banner is drawn.
                 */
            }
        }
        else
        {
            status = ERROR;
        }
        APIPfFinishEventPFEnquiry();
    }
    return status;
}

#ifdef FEATURE_NVOD
static STATUS GetExtendedRefEventInfo(SERVICE_REF *service_reference, USHORT event_id,
    EXTENDED_EVENT_INFO *event_info)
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

    status = GetRefEventInfoByEventId(&event_ref, &grid_event);
    if(status == OK)
    {
        event_info->event_content = grid_event.event_content;
        event_info->event_genre = grid_event.event_genre;
        event_info->event_rating = grid_event.event_rating;

        status = APIRefEventDescription(&event_ref, event_info->event_synopsis, event_info->event_synopsis_length);
    }
    return status;
}

static STATUS GetRefEventInfoByEventId(DVB_EVENT_REF *nvod_ref_event, NVOD_GENRE_REF_EVENT *nvod_grid)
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
#endif

