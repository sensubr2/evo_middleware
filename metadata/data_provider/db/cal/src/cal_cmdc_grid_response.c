/*****************************************************************************
*  Copyright (c) 1997-99  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : CAL
*  File Name        : cal_cmdc_grid_response.c
*  Author           : Divya V
*  Originated       : 18/9/2012
*
*  Description      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:     $$Date:     $
*
******************************************************************************/

/* General includes */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "device.h"

/* API includes */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "xtvtypes.h"
#include "ucos.h"
#include "apitype.h"
#include "apirtc.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisvm.h"
#include "apievent.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apimodem.h"
#include "apidld.h"
#include "api_ffs.h"
#include "apicontext.h"
#include "apixdbg.h"
#include "api_cmm.h"
#include "locator.h"
#include "service_common.h"
#include "content_util.h"

/* Intermodule includes */
#include "cmi_cmm.h"
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#include "coretask.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "coredbg.h"
#include "rtc.h"
#include "database.h"
#include "sienq.h"
#include "si_nq.h"
#include "oob.h"
#include "cal_sienq.h"
#include "coreid.h"
#include "enqutils.h"
#include "nwplbsi.h"
#ifdef ENABLE_DRMSAC_SUPPORT
#include "dvb.h"
#endif /* ENABLE_DRMSAC_SUPPORT */
#include "mem_obj.h"
#include "crcommon.h"
#include "svmdiags.h"

#include "dp_common.h"
#include "db_client_api.h"
#include "event_internal.h"

/* Nvram Includes */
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
/* AppEngine includes */
#include "cfg.h"
#include "appbase.h"
#include "appevent.h"
#include "transportstream.h"
#include "istorage.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "xtvsim.h"
#include "stream.h"
#include "corestubs.h"
#include "parental.h"
#include "videoguard.h"
#include "states.h"
#include "onsim.h"
#include "system.h"
#include "favourites.h"
#include "cablescan.h"
#include "xtvcontrol.h"
#include "xtvappinit.h"
#include "girgitmanageradapter.h"
#include "remotebook.h"
#include "streamstate.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "blocked.h"
#include "biss.h"
#include "profile.h"
#include "lpsapi_common.h"
#include "servicequery.h"
/* Intramodule includes */
#include "cal_cmdc_common_pb.h"
#include "cal.h"
#include "cal_common.h"
#include "system_common.h"
#include "dp_api.h"
#include "service_api.h"
#include "service_db_cfg.h"
#include "service_cfg.h"
#include "service_internal.h"
#include "service_db.h"
#include "dp_internal.h"
#include "sqlite3.h"
#include "sysutils.h"

#ifdef IP_CMDC_SI_CLIENT

typedef STATUS (*CMDC_Grid_RESPONSE_Handlers)(CAL_CMDC_RESPONSE_OBJECT *currentResponse, CAL_GRID_WINDOW_EV *ev_list) ;

static STATUS CAL_Grid_RESPONSE_StartDayTime(CAL_CMDC_RESPONSE_OBJECT *currentResponse, CAL_GRID_WINDOW_EV *ev_list) ;
static STATUS CAL_Grid_RESPONSE_Duration(CAL_CMDC_RESPONSE_OBJECT *currentResponse, CAL_GRID_WINDOW_EV *ev_list) ;
static STATUS CAL_Grid_RESPONSE_EventId(CAL_CMDC_RESPONSE_OBJECT *currentResponse, CAL_GRID_WINDOW_EV *ev_list) ;
static STATUS CAL_Grid_RESPONSE_Genre(CAL_CMDC_RESPONSE_OBJECT *currentResponse, CAL_GRID_WINDOW_EV *ev_list) ;
static STATUS CAL_Grid_RESPONSE_ParentalRating(CAL_CMDC_RESPONSE_OBJECT *currentResponse, CAL_GRID_WINDOW_EV *ev_list) ;
static STATUS CAL_Grid_RESPONSE_Title(CAL_CMDC_RESPONSE_OBJECT *currentResponse, CAL_GRID_WINDOW_EV *ev_list) ;
static STATUS CAL_Grid_RESPONSE_Synopsis(CAL_CMDC_RESPONSE_OBJECT *currentResponse, CAL_GRID_WINDOW_EV *ev_list) ;
static STATUS CAL_Grid_RESPONSE_Material(CAL_CMDC_RESPONSE_OBJECT *currentResponse, CAL_GRID_WINDOW_EV *ev_list);
static STATUS CAL_Grid_OtherIdentifier_Upid(CAL_CMDC_RESPONSE_OBJECT *currentResponse, CAL_GRID_WINDOW_EV *ev_list);
static STATUS CAL_Grid_RESPONSE_UpidExpiry (CAL_CMDC_RESPONSE_OBJECT *currentResponse, CAL_GRID_WINDOW_EV *ev_list);
static STATUS CAL_Grid_RESPONSE_SeriesID(CAL_CMDC_RESPONSE_OBJECT *currentResponse, CAL_GRID_WINDOW_EV *ev_list);
static STATUS CAL_Grid_RESPONSE_SeriesIDExpiry(CAL_CMDC_RESPONSE_OBJECT *currentResponse, CAL_GRID_WINDOW_EV *ev_list);
static STATUS CAL_Grid_RESPONSE_UserNibble(CAL_CMDC_RESPONSE_OBJECT * currentResponse,CAL_GRID_WINDOW_EV * ev_list);

#if 0
static STATUS CAL_Grid_RESPONSE_LongSynopsis(CAL_CMDC_RESPONSE_OBJECT *currentResponse, CAL_GRID_WINDOW_EV *ev_list) ;
#endif

static CMDC_Grid_RESPONSE_Handlers f_cmdc_grid_response[] = {   CAL_Grid_RESPONSE_StartDayTime,
                                                                CAL_Grid_RESPONSE_Duration,
                                                                CAL_Grid_RESPONSE_EventId,
                                                                CAL_Grid_RESPONSE_Genre,
                                                                CAL_Grid_RESPONSE_ParentalRating,
                                                                CAL_Grid_RESPONSE_Title,
                                                                CAL_Grid_RESPONSE_Synopsis,
                                                                CAL_Grid_RESPONSE_Material,
                                                                CAL_Grid_RESPONSE_UpidExpiry,
                                                                CAL_Grid_RESPONSE_SeriesID,
                                                                CAL_Grid_RESPONSE_SeriesIDExpiry,
                                                                CAL_Grid_RESPONSE_UserNibble,
                                                                NULL
                                                            } ;

static ULONG ExtractNumServices(CAL_CMDC_RESPONSE_OBJECT *current_response);
static STATUS ExtractGridWindowServiceSchedule(CAL_CMDC_RESPONSE_OBJECT *current_response, CAL_GRID_WINDOW_RESP *p_dest_grid_resp);
static ULONG ExtractGridWindowDetailedContent(CAL_CMDC_RESPONSE_OBJECT *current_response,
                                                        ULONG numEvents,
                                                        CAL_GRID_WINDOW_EV *ev_list);
static STATUS GetEventObjHandle(ULONG eventIndex,
                                        CAL_CMDC_RESPONSE_OBJECT *current_response,
                                        CAL_CMDC_RESPONSE_OBJECT *subObject);
static ULONG ExtractNumEvents(CAL_CMDC_RESPONSE_OBJECT *current_response);
void ExtractServiceRef(CAL_CMDC_RESPONSE_OBJECT *current_response, SERVICE_REF *service_ref);
static STATUS GetCmdcServiceId(CAL_CMDC_RESPONSE_OBJECT *current_response, MEMORY_OBJECT *cmdc_service_id);
static STATUS GetServiceObjHandle(ULONG servIndex, CAL_CMDC_RESPONSE_OBJECT *current_response);
static STATUS GridResponseChain(CAL_CMDC_RESPONSE_OBJECT *current_response, CAL_GRID_WINDOW_EV *ev_list);


/****************************************************************************
*
*  Function Name:  CAL_RESPONSE_GridWindow
*  Description   : Process grid window responsefrom CMDC
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
STATUS CAL_RESPONSE_GridWindow(CAL_CMDC_RESPONSE_OBJECT *current_response)
{
    STATUS retStatus = NOT_OK;
    ULONG numServices = 0;
    CAL_GRID_WINDOW_RESP *p_dest_grid_resp = NULL;

    numServices = ExtractNumServices(current_response);

    p_dest_grid_resp = (CAL_GRID_WINDOW_RESP *)GetGridWindowBuffer();

    p_dest_grid_resp->num_services = LimitServiceCount(p_dest_grid_resp->num_services,
                                                        numServices);


    retStatus = ExtractGridWindowServiceSchedule(current_response, p_dest_grid_resp) ;

    return retStatus ;
}


/****************************************************************************
*
*  Function Name:  ExtractNumServices
*  Description   : Extract num of services from CMDC service object
*  Parameters    : different parameters of the functions here
*  Returns       : what this function returns and when
*
*****************************************************************************/
static ULONG ExtractNumServices(CAL_CMDC_RESPONSE_OBJECT *current_response)
{
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;
    STATUS retStatus = NOT_OK;
    uint32_t numServices = 0;

    cmdcApiStatus = CMDC_API_Get_PropertyCount( current_response->response_handle,
                                                CMDC_API_PROPERTY_SERVICE_OBJECT,
                                                &numServices);

    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE);

    return numServices ;
}


/****************************************************************************
*
*  Function Name:  ExtractGridWindowServiceSchedule
*  Description   : Retrieve schedule information from CMDC service object
*  Parameters    :
*  Returns       : OK/NOT_OK
*
*****************************************************************************/
static STATUS ExtractGridWindowServiceSchedule(CAL_CMDC_RESPONSE_OBJECT *current_response, CAL_GRID_WINDOW_RESP *p_dest_grid_resp)
{
    ULONG servIndex = 0;
    STATUS retStatus = NOT_OK;
    ULONG numEvents = 0 ;

    for( servIndex = 0; servIndex < p_dest_grid_resp->num_services; servIndex++)
    {
        retStatus = GetServiceObjHandle(servIndex, current_response) ;

        if(retStatus == OK)
        {
            /* ExtractServiceRef, LimitServiceCount, ExtractEventInfo */
            ExtractServiceRef(current_response, &p_dest_grid_resp->serv_list[servIndex].service_ref) ;

            numEvents = ExtractNumEvents(current_response) ;
            numEvents = LimitEventCount(p_dest_grid_resp->max_events, numEvents) ;

            CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "ExtractGridWindowServiceSchedule",
                                                        "serv_ref 0x%x 0x%x 0x%x numEvents %d",
                                                        p_dest_grid_resp->serv_list[servIndex].service_ref.service_id,
                                                        p_dest_grid_resp->serv_list[servIndex].service_ref.transport_stream_id,
                                                        p_dest_grid_resp->serv_list[servIndex].service_ref.original_network_id,
                                                        numEvents));

            p_dest_grid_resp->serv_list[servIndex].num_of_events = \
            ExtractGridWindowDetailedContent(current_response,
                                                numEvents,
                                                p_dest_grid_resp->serv_list[servIndex].ev_list);

            CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "ExtractGridWindowServiceSchedule",
                                                        "numEvents Retrieved %d", p_dest_grid_resp->serv_list[servIndex].num_of_events));
        }
    }

    return retStatus ;
}


/****************************************************************************
*
*  Function Name:  ExtractGridWindowDetailedContent
*  Description   : Retrieve event info of numEvents
*  Parameters    :
*  Returns       : number of events for which info successfully retrieved
*
*****************************************************************************/
static ULONG ExtractGridWindowDetailedContent(CAL_CMDC_RESPONSE_OBJECT *current_response,
                                                        ULONG numEvents,
                                                        CAL_GRID_WINDOW_EV *ev_list)
{
    ULONG eventIndex = 0 ;
    STATUS retStatus = NOT_OK;
    CAL_CMDC_RESPONSE_OBJECT subObject ;
    ULONG numEventsCopied = 0;

    for( eventIndex = 0; eventIndex < numEvents; eventIndex++ )
    {
        retStatus = GetEventObjHandle(eventIndex, current_response, &subObject) ;

        if(retStatus == OK)
        {
            GridResponseChain(&subObject, &ev_list[eventIndex]) ;
            numEventsCopied++ ;
        }
    }

    return numEventsCopied;
}


/****************************************************************************
*
*  Function Name:  GetEventObjHandle
*  Description   : Get object handle for event object
*  Parameters    :
*  Returns       : OK/NOT_OK
*
*****************************************************************************/
static STATUS GetEventObjHandle(ULONG eventIndex,
                                        CAL_CMDC_RESPONSE_OBJECT *current_response,
                                        CAL_CMDC_RESPONSE_OBJECT *subObject)
{
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;
    STATUS retStatus = NOT_OK;
    uint32_t numResultElems = 1 ;

    cmdcApiStatus = CMDC_API_Get_PropertyObject(current_response->object_handle,
                                                    CMDC_API_PROPERTY_SERVICE_OBJECT_CONTENT,
                                                    eventIndex,
                                                    &numResultElems,
                                                    &subObject->object_handle); //will hold handle for content object

    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE);

    return retStatus ;
}


/****************************************************************************
*
*  Function Name:  ExtractNumEvents
*  Description   : Retrieve number of events from CMDC events object
*  Parameters    : different parameters of the functions here
*  Returns       : what this function returns and when
*
*****************************************************************************/
static ULONG ExtractNumEvents(CAL_CMDC_RESPONSE_OBJECT *current_response)
{
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;
    uint32_t numEvents = 0;
    STATUS retStatus = NOT_OK;

    cmdcApiStatus = CMDC_API_Get_PropertyCount( current_response->object_handle,
                                                    CMDC_API_PROPERTY_SERVICE_OBJECT_CONTENT,
                                                    &numEvents);

    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE);

    return numEvents ;
}

/****************************************************************************
*
*  Function Name:  ExtractServiceRef
*  Description   : Get CMDC service id from service object,map to service reference
*  Parameters    :
*  Returns       : none
*
*****************************************************************************/
void ExtractServiceRef(CAL_CMDC_RESPONSE_OBJECT *current_response, SERVICE_REF *service_ref)
{
    MEMORY_OBJECT cmdc_service_id = {0};

    if (OK == GetCmdcServiceId(current_response, &cmdc_service_id))
    {
        DBS_DB_GetCMDCServiceRef(service_ref, (UBYTE *)cmdc_service_id.ptr);

        /* CQ 1490697 - Change interpretation of CMDC service id from Int to string */
        ReleaseMemory(&cmdc_service_id);
    }
}


/****************************************************************************
*
*  Function Name:  GetCmdcServiceId
*  Description   : Get CMDC service id from CMDC service object
*  Parameters    :
*  Returns       : OK/NOT_OK
*
*****************************************************************************/
static STATUS GetCmdcServiceId(CAL_CMDC_RESPONSE_OBJECT *current_response, MEMORY_OBJECT *cmdc_service_id)
{
    SYSTEMSTRING_Handle strHandle_cmdcServId = SYSTEMSTRING_NULL_HANDLE;
    uint32_t numResultElems = 1;
    STATUS retStatus = NOT_OK;
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;
    ULONG actual_len = 0;

    cmdcApiStatus = CMDC_API_Create_PropertyString(current_response->object_handle,
                                                     CMDC_API_PROPERTY_SERVICE_S_ID,
                                                     0,
                                                     &numResultElems,
                                                     &strHandle_cmdcServId);

    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE);
    if( OK == retStatus)
    {
        /* CQ 1490697 - Change interpretation of CMDC service id from Int to string */
        cmdc_service_id->size = (GetSystemStringByteLength(strHandle_cmdcServId) + 1);

        if(OK == (retStatus = RequestMemory(cmdc_service_id)))
        {
            Cal_SystemStringGetBytes(strHandle_cmdcServId,
                                     cmdc_service_id->ptr,
                                     cmdc_service_id->size,
                                     &actual_len);
        }

        Cal_SystemStringDestroy(strHandle_cmdcServId) ;
    }

    return retStatus;
}


/****************************************************************************
*
*  Function Name:  GetServiceObjHandle
*  Description   : Get object handle for service object in CMDC grid response
*  Parameters    :
*  Returns       : OK/NOT_OK
*
*****************************************************************************/
static STATUS GetServiceObjHandle(ULONG servIndex, CAL_CMDC_RESPONSE_OBJECT *current_response)
{
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;
    STATUS retStatus = NOT_OK;
    uint32_t numResultElems = 1 ;

    cmdcApiStatus = CMDC_API_Get_PropertyObject(current_response->response_handle,
                                                    CMDC_API_PROPERTY_SERVICE_OBJECT,
                                                    servIndex,
                                                    &numResultElems,
                                                    &current_response->object_handle); //will hold handle for service object
    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE);

    return retStatus ;
}


/****************************************************************************
*
*  Function Name:  GridResponseChain
*  Description   : Call visitor chain for processing CMDC grid response
*  Parameters    :
*  Returns       : OK/NOT_OK
*
*****************************************************************************/
static STATUS GridResponseChain(CAL_CMDC_RESPONSE_OBJECT *current_response, CAL_GRID_WINDOW_EV *ev_list)
{
    CMDC_Grid_RESPONSE_Handlers *gridResponseChain = f_cmdc_grid_response ;
    STATUS retStatus = OK;

    while( *gridResponseChain != NULL )
    {
        retStatus = (*gridResponseChain++)(current_response, ev_list) ;
    }

    return retStatus ;
}


/****************************************************************************
*
*  Function Name:  CAL_Grid_RESPONSE_StartDayTime
*  Description   : Get event start day time from CMDC event object
*  Parameters    :
*  Returns       : OK/NOT_OK
*
*****************************************************************************/
static STATUS CAL_Grid_RESPONSE_StartDayTime(CAL_CMDC_RESPONSE_OBJECT *currentResponse, CAL_GRID_WINDOW_EV *ev_list)
{
    SYSTEMTIME_TIMEDATE systime_startDateTime;
    STATUS retStatus = NOT_OK;
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;

    cmdcApiStatus = CAL_Get_PropertyTime(currentResponse->object_handle,
                                            CMDC_API_PROPERTY_CONTENT_SYSTIME_BROADCAST_DATETIME,
                                            &systime_startDateTime) ;

    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE) ;
    if( OK == retStatus)
    {
        ConvertTimeStampToNdsTime(systime_startDateTime, &ev_list->start_date_time);

        PrintDateTime(&ev_list->start_date_time);
    }

    return retStatus ;
}


/****************************************************************************
*
*  Function Name:  CAL_Grid_RESPONSE_Duration
*  Description   : Get event duration from CMDC event object
*  Parameters    :
*  Returns       : OK/NOT_OK
*
*****************************************************************************/
static STATUS CAL_Grid_RESPONSE_Duration(CAL_CMDC_RESPONSE_OBJECT *currentResponse, CAL_GRID_WINDOW_EV *ev_list)
{
    uint32_t int_propData = 0;
    STATUS retStatus = NOT_OK;
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;

    cmdcApiStatus =Get_PropertyInt(currentResponse->object_handle,
                                            CMDC_API_PROPERTY_CONTENT_I_DURATION,
                                            (ULONG *)&int_propData) ;

    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE) ;

    if( OK == retStatus)
    {
        ev_list->event_duration = (int_propData / 1000);

        if(500 <= (int_propData % 1000))
        {
            ev_list->event_duration = (ev_list->event_duration + 1);
        }

        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_Grid_RESPONSE_Duration", "event_duration %u", ev_list->event_duration));
    }

    return retStatus ;
}


/****************************************************************************
*
*  Function Name:  CAL_Grid_RESPONSE_EventId
*  Description   : Get event id from CMDC event object
*  Parameters    :
*  Returns       : OK/NOT_OK
*
*****************************************************************************/
static STATUS CAL_Grid_RESPONSE_EventId(CAL_CMDC_RESPONSE_OBJECT *currentResponse, CAL_GRID_WINDOW_EV *ev_list)
{
    uint32_t int_propData = 0;
    STATUS retStatus = NOT_OK;
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;


    cmdcApiStatus = Get_PropertyInt(currentResponse->object_handle,
                                            CMDC_API_PROPERTY_CONTENT_I_DVB_EVENT_ID,
                                            (ULONG *)&int_propData) ;

    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE) ;

    if( OK == retStatus)
    {
        ev_list->event_id = (USHORT)int_propData ;
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_Grid_RESPONSE_EventId", "Event id is %d", ev_list->event_id));
    }

    return retStatus ;
}


/****************************************************************************
*
*  Function Name:  CAL_Grid_RESPONSE_Genre
*  Description   : Get event genre from CMDC event object
*  Parameters    :
*  Returns       : OK/NOT_OK
*
*****************************************************************************/
static STATUS CAL_Grid_RESPONSE_Genre(CAL_CMDC_RESPONSE_OBJECT *currentResponse, CAL_GRID_WINDOW_EV *ev_list)
{
    SYSTEMSTRING_Handle strHandleGenre = SYSTEMSTRING_NULL_HANDLE;
    uint32_t numResultElems = 1;
    STATUS retStatus = NOT_OK;
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;

    cmdcApiStatus = CMDC_API_Create_PropertyString(currentResponse->object_handle,
                                                     CMDC_API_PROPERTY_CONTENT_S_GENRE,
                                                     0,
                                                     &numResultElems,
                                                     &strHandleGenre);

    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE);
    if( OK == retStatus)
    {
        ev_list->event_genre = Cal_SystemStringGetEventGenre(strHandleGenre) ;
        Cal_SystemStringDestroy(strHandleGenre) ;
    }

    return retStatus;
}

#if 0
/*This code is not required as of now. Retaining this for future use*/
/****************************************************************************
*
*  Function Name:  CAL_Grid_RESPONSE_StarRating
*  Description   : Get event star rating from CMDC event object
*  Parameters    :
*  Returns       : OK/NOT_OK
*
*****************************************************************************/
static STATUS CAL_Grid_RESPONSE_StarRating(CAL_CMDC_RESPONSE_OBJECT *currentResponse, CAL_GRID_WINDOW_EV *ev_list)
{
    uint32_t int_propData = 0;
    STATUS retStatus = NOT_OK;
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;

    cmdcApiStatus = Get_PropertyInt(currentResponse->object_handle,
                                            CMDC_API_PROPERTY_CONTENT_I_STAR_RATING,
                                            (ULONG *)&int_propData) ;

    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE) ;
    if( OK == retStatus)
    {
        ev_list->event_rating = (UBYTE)int_propData ;
    }

    return retStatus ;
}
#endif

/****************************************************************************
*
*  Function Name:  CAL_Grid_RESPONSE_ParentalRating
*  Description   : Get event Parental rating Object from CMDC event object
*  Parameters    :
*  Returns       : OK/NOT_OK
*
*****************************************************************************/
/*ULive01720135*/
static STATUS CAL_Grid_RESPONSE_ParentalRating(CAL_CMDC_RESPONSE_OBJECT *currentResponse, CAL_GRID_WINDOW_EV *ev_list)
{
    STATUS retStatus = NOT_OK;
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;
    uint32_t num_elem = 1;
    CAL_CMDC_RESPONSE_OBJECT parental_rating_object = {0};

    cmdcApiStatus = CMDC_API_Get_PropertyObject(currentResponse->object_handle,
                                                CMDC_API_PROPERTY_CONTENT_OBJECT_EXTENDED_PARENTAL_RATING,
                                                0,
                                                &num_elem,
                                                &parental_rating_object.object_handle);

    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE);

    if (OK == retStatus)
    {
        GetParentalRating(&parental_rating_object.object_handle, &ev_list->event_rating);

        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_Grid_RESPONSE_ParentalRating", "rating %u", ev_list->event_rating));
    }

    return retStatus;
}

/****************************************************************************
*
*  Function Name:  CAL_Grid_RESPONSE_Title
*  Description   : Get event title from CMDC event object
*  Parameters    :
*  Returns       : OK/NOT_OK
*
*****************************************************************************/
static STATUS CAL_Grid_RESPONSE_Title(CAL_CMDC_RESPONSE_OBJECT *currentResponse, CAL_GRID_WINDOW_EV *ev_list)
{
    SYSTEMSTRING_Handle strHandle_title = SYSTEMSTRING_NULL_HANDLE;
    uint32_t numResultElems = 1;
    STATUS retStatus = NOT_OK;
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;

    cmdcApiStatus = CMDC_API_Create_PropertyString(currentResponse->object_handle,
                                                     CMDC_API_PROPERTY_CONTENT_S_TITLE,
                                                     0,
                                                     &numResultElems,
                                                     &strHandle_title);

    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE);
    if( OK == retStatus)
    {
        /*ULive01908164*/
       (void)DPUTIL_SystemStringGetBytes(strHandle_title,
                                         &ev_list->event_title[0],
                                         sizeof(ev_list->event_title),
                                         &ev_list->event_title_length);

        Cal_SystemStringDestroy(strHandle_title) ;

        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_Grid_RESPONSE_Title", "event_title %s", ev_list->event_title));
    }

    return retStatus;
}


/****************************************************************************
*
*  Function Name:  CAL_Grid_RESPONSE_Synopsis
*  Description   : Get event synopsis from CMDC event object
*  Parameters    :
*  Returns       : OK/NOT_OK
*
*****************************************************************************/
static STATUS CAL_Grid_RESPONSE_Synopsis(CAL_CMDC_RESPONSE_OBJECT *currentResponse, CAL_GRID_WINDOW_EV *ev_list)
{
    SYSTEMSTRING_Handle strHandle_synopsis= SYSTEMSTRING_NULL_HANDLE;
    uint32_t numResultElems = 1;
    STATUS retStatus = NOT_OK;
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;
    /*1485254*/
    cmdcApiStatus = CMDC_API_Create_PropertyString(currentResponse->object_handle,
                                                     CMDC_API_PROPERTY_CONTENT_S_SYNOPSIS,
                                                     0,
                                                     &numResultElems,
                                                     &strHandle_synopsis);

    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE);
    if(OK == retStatus)
    {
        /*ULive01908164*/
       (void)DPUTIL_SystemStringGetBytes(strHandle_synopsis,
                                                  &ev_list->synopsis[0],
                                                  sizeof(ev_list->synopsis),
                                                  &ev_list->synopsis_len);
        CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_Grid_RESPONSE_Synopsis","Synopsis length is %d \n",ev_list->synopsis_len));
        Cal_SystemStringDestroy(strHandle_synopsis) ;
    }

    return retStatus ;
}

/****************************************************************************
*
*  Function Name    :   CAL_Grid_RESPONSE_Material
*  Description      :   Retrieves Material
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
static STATUS CAL_Grid_RESPONSE_Material(CAL_CMDC_RESPONSE_OBJECT *currentResponse, CAL_GRID_WINDOW_EV *ev_list)
{
	SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    CAL_CMDC_RESPONSE_OBJECT sub_object = {0};
    uint32_t num_elem = 1;

    cmdc_api_status = CMDC_API_Get_PropertyObject(currentResponse->object_handle,
                                                  CMDC_API_PROPERTY_CONTENT_OBJECT_MATERIAL,
                                                  0,
                                                  &num_elem,
                                                  &sub_object.object_handle);

    GetStatusFromCMDCStatus(cmdc_api_status,&ret_status,INS_FILE_LINE);

    if (OK == ret_status)
    {
        ret_status = CAL_Grid_OtherIdentifier_Upid(&sub_object,ev_list);
    }

    return ret_status;
}

/****************************************************************************
*
*  Function Name    :   CAL_Grid_OtherIdentifier_Upid
*  Description      :   Retrieve upid
*  Parameters       :
*  Returns          :   none
*
*****************************************************************************/
/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
static STATUS CAL_Grid_OtherIdentifier_Upid(CAL_CMDC_RESPONSE_OBJECT *currentResponse, CAL_GRID_WINDOW_EV *ev_list)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    SYSTEMSTRING_Handle systring_handle = SYSTEMSTRING_NULL_HANDLE;
    uint32_t num_elem = 1;
    UBYTE upid_buffer[CAL_MAX_UPID_LEN];
    ULONG actual_len = 0;
    UBYTE *sub_str = NULL;

    cmdc_api_status = CMDC_API_Create_PropertyString(currentResponse->object_handle,
                                                     CMDC_API_PROPERTY_MATERIAL_S_OTHER_IDENTIFIER,
                                                     0,
                                                     &num_elem,
                                                     &systring_handle);

    GetStatusFromCMDCStatus(cmdc_api_status,&ret_status,INS_FILE_LINE);

    if (OK == ret_status)
    {
        (void)memset(upid_buffer, 0, CAL_MAX_UPID_LEN);

        (void)Cal_SystemStringGetBytes(systring_handle,upid_buffer,CAL_MAX_UPID_LEN,&actual_len);

        sub_str = (UBYTE*)(strstr((const char *)upid_buffer, "~"));
        if (NULL != sub_str)
        {
            ev_list->crid_info.upid = ConvertAsciiToUnsignedint(sub_str + 1);
        }

        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_Grid_OtherIdentifier_Upid", "UPID is [%d]",ev_list->crid_info.upid));
        /* ULive01498847: Cloned system string should be destroyed */
        Cal_SystemStringDestroy(systring_handle);
    }

    return ret_status;
}

/****************************************************************************
*
*  Function Name    :   CAL_Grid_RESPONSE_UpidExpiry
*  Description      :   Retrieve upid Expiry
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
static STATUS CAL_Grid_RESPONSE_UpidExpiry(CAL_CMDC_RESPONSE_OBJECT *currentResponse,CAL_GRID_WINDOW_EV *ev_list)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    SYSTEMTIME_TIMEDATE sys_time = 0;
    uint32_t num_elem = 1;
    NDS_TIME nds_time = {0};

    cmdc_api_status = CMDC_API_Create_PropertyTime(currentResponse->object_handle,
                                                   CMDC_API_PROPERTY_CONTENT_SYSTIME_ID_EXPIRY_TIME,
                                                   0,
                                                   &num_elem,
                                                   &sys_time);

    GetStatusFromCMDCStatus(cmdc_api_status,&ret_status,INS_FILE_LINE);

    if (OK == ret_status)
    {
        ConvertTimeStampToNdsTime((TIME_STAMP)sys_time,&nds_time);

        ev_list->crid_info.upid_exp_date = nds_time.mjd;

        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"CAL_Grid_RESPONSE_UpidExpiry","Upid Expiry is [%d]",ev_list->crid_info.upid_exp_date));
    }

    return ret_status;
}

/****************************************************************************
*
*  Function Name    :   CAL_Grid_RESPONSE_SeriesID
*  Description      :   Retrieve Series Id
*  Parameters       :
*  Returns          :   Ok/NOT_OK
*
*****************************************************************************/
/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
static STATUS CAL_Grid_RESPONSE_SeriesID(CAL_CMDC_RESPONSE_OBJECT * currentResponse,CAL_GRID_WINDOW_EV * ev_list)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    uint32_t num_elem = 1;
    uint32_t value = 0;

    cmdc_api_status = CMDC_API_Get_PropertyInt(currentResponse->object_handle,
                                               CMDC_API_PROPERTY_CONTENT_I_SERIES_ID,
                                               0,
                                               &num_elem,
                                               &value);

    GetStatusFromCMDCStatus(cmdc_api_status,&ret_status,INS_FILE_LINE);

    if (OK == ret_status)
    {
        ev_list->crid_info.series_id = (USHORT)value;

        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_Grid_RESPONSE_SeriesID", "Series Id is [%d]",ev_list->crid_info.series_id));
    }

    return ret_status;
}

/****************************************************************************
*
*  Function Name    :   CAL_Grid_RESPONSE_SeriesIDExpiry
*  Description      :   Retrieve Series Id Expiry
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
static STATUS CAL_Grid_RESPONSE_SeriesIDExpiry(CAL_CMDC_RESPONSE_OBJECT * currentResponse,CAL_GRID_WINDOW_EV * ev_list)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    SYSTEMTIME_TIMEDATE sys_time;
    uint32_t num_elem = 1;
    NDS_TIME nds_time = {0};

    cmdc_api_status = CMDC_API_Create_PropertyTime(currentResponse->object_handle,
                                                   CMDC_API_PROPERTY_CONTENT_SYSTIME_SERIES_ID_EXPIRY_TIME,
                                                   0,
                                                   &num_elem,
                                                   &sys_time);

    GetStatusFromCMDCStatus(cmdc_api_status,&ret_status,INS_FILE_LINE);

    if (OK == ret_status)
    {
        ConvertTimeStampToNdsTime((TIME_STAMP)sys_time, &nds_time);

        ev_list->crid_info.series_exp_date = nds_time.mjd;

        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_Grid_RESPONSE_SeriesIDExpiry","Series id exp [%d]", ev_list->crid_info.series_exp_date));
    }

    return ret_status;
}

#if 0
static STATUS CAL_Grid_RESPONSE_LongSynopsis(CAL_CMDC_RESPONSE_OBJECT *currentResponse, CAL_GRID_WINDOW_EV *ev_list)
{
    SYSTEMSTRING_Handle strHandle_longSynopsis= SYSTEMSTRING_NULL_HANDLE;
    uint32_t numResultElems = 1;
    STATUS retStatus = NOT_OK;
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;

    cmdcApiStatus = CMDC_API_Create_PropertyString(currentResponse->object_handle,
                                                         CMDC_API_PROPERTY_CONTENT_S_LONG_SYNOPSIS,
                                                         0,
                                                         &numResultElems,
                                                         &strHandle_longSynopsis);

    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE);
    if(OK == retStatus)
    {
        (void)Cal_UTF_SystemStringGetBytes(strHandle_longSynopsis,
                                            &ev_list->long_synopsis[0],
                                            MAX_LONG_SYNOPSIS_LEN,
                                            &ev_list->long_synopsis_len);

        Cal_SystemStringDestroy(strHandle_longSynopsis) ;
    }

    return retStatus ;
}
#endif

/****************************************************************************
*
*  Function Name : CAL_Grid_RESPONSE_UserNibble
*  Description   : Extract user nibble
*  Parameters    :
*  Returns       : OK/NOT_OK
*
*****************************************************************************/
static STATUS CAL_Grid_RESPONSE_UserNibble(CAL_CMDC_RESPONSE_OBJECT * currentResponse,CAL_GRID_WINDOW_EV * ev_list)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    uint32_t num_elem = 1;
    SYSTEMSTRING_Handle handle = SYSTEMSTRING_NULL_HANDLE;

    cmdc_api_status = CMDC_API_Create_PropertyString(currentResponse->object_handle,
                                                     CMDC_API_PROPERTY_CONTENT_S_USER_NIBBLES,
                                                     0,
                                                     &num_elem,
                                                     &handle);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if(OK == ret_status)
    {
        /* cmdc-v2 spec: String (2 characters). Hexadecimal encoding of the user nibbles */

        ev_list->event_content = Cal_SystemStringToHex(handle);

        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_Grid_RESPONSE_UserNibble", "user_nibble 0x%x", ev_list->event_content));

        Cal_SystemStringDestroy(handle);
    }

    return ret_status;
}

#endif /* IP_CMDC_SI_CLIENT */

