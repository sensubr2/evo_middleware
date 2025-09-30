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
*  File Name        : cal_cmdc_inband_response.c
*  Author           : Divya V
*  Originated       : 28/6/2011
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

/* ANSI includes */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
/* General includes */
#include "type.h"
#include "ucos.h"
#include "xtvtypes.h"
#include "device.h"

/*API Includes*/
#include "apitype.h"
#include "api_cmm.h"
#include "apixdbg.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apirtc.h"
#include "xtv1_037.h"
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


#include "locator.h"
#include "service_common.h"
#include "content_util.h"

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

/*Intermodule Includes*/
#include "cmi_cmm.h"
#include "coredbg.h"
#include "database.h"
#include "systemlocator.h"
#include "systemstring.h"
#include "systemtime.h"
#include "cmdc_property.h"
#include "cmdc_api_common.h"
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#include "system_common.h"
#include "rtc.h"
#include "sienq.h"
#include "si_nq.h"
#include "oob.h"
#include "cal_sienq.h"
#include "coretask.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "xconn.h"
#include "mem_obj.h"
#include "crcommon.h"
#include "cal_common.h"
#include "dp_common.h"
#include "db_client_api.h"
#include "dp_internal.h"
#include "service_api.h"
#include "service_db_cfg.h"
#include "service_cfg.h"
#include "service_internal.h"
#include "service_db.h"
#include "event_internal.h"

#include "blocked.h"
#include "biss.h"
#include "profile.h"

#include "lpsapi_common.h"

#include "servicequery.h"



/*Intramodule Includes*/
#include "cal_cmdc_common_pb.h"
#include "cal.h"
#include "oob.h"
#include "sysutils.h"
#include "sqlite3.h"

#ifdef IP_CMDC_SI_CLIENT

#define MAX_MEDIA_OBJECTS       (10)

#ifdef FEATURE_VWS_SUPPORT
#define DISPLAY_POSTER_VALUE 0
#define DISPLAY_POSTER_IMG "urn:nnds:Metro:metadata:MediaTypeCS:2007:2.1.2.1"
#define NON_DISPLAY_POSTER_IMG "urn:nnds:Metro:metadata:MediaTypeCS:2007:2.1"
#endif

typedef struct _CAL_EVENT_MEDIA_
{
    ULONG   classification;
    BOOLEAN adult;
    ULONG   uri_length;
    char *  uri;
    ULONG   mimetype_length;
    char *  mimetype;
    ULONG   height;
    ULONG   width;
} CAL_EVENT_MEDIA;

typedef void (*CMDC_Inband_RESPONSE_Handlers)(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse) ;

typedef STATUS (*Event_MEDIA_Handlers)(
                        CAL_EVENT_MEDIA *         media_object,
                        CMDC_API_Object_Handle    object_handle);

static void CAL_Inband_RESPONSE_StartDayTime(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse) ;
static void CAL_Inband_RESPONSE_Duration(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse) ;
static void CAL_Inband_RESPONSE_EventId(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse) ;
static void CAL_Inband_RESPONSE_Genre(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse) ;
static void CAL_Inband_RESPONSE_ParentalRating(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse) ;
static void CAL_Inband_RESPONSE_Title(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse) ;
static void CAL_Inband_RESPONSE_Synopsis(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse) ;
#ifdef ENABLE_CACHE_LONGSYNOPSIS
static void CAL_Inband_RESPONSE_LongSynopsis(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse) ;
#endif /* ENABLE_CACHE_LONGSYNOPSIS */
static void CAL_Inband_RESPONSE_Material(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse);
static void CAL_Inband_OtherIdentifier_Upid(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse);
static void CAL_Inband_RESPONSE_UpidExpiry(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse);

static void CAL_Inband_RESPONSE_SeriesID (CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse);
static void CAL_Inband_RESPONSE_SeriesIDExpiry(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse);

static void CAL_Inband_RESPONSE_PushID(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse);
static void CAL_Inband_RESPONSE_PushIDExpiry(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse);
static void CAL_Inband_RESPONSE_UserNibble(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse);
static void CAL_Inband_RESPONSE_GroupType(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse);
static void CAL_Inband_RESPONSE_FreeCAMode(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse);
static void CAL_Inband_RESPONSE_RestartAvailable(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse);
static void CAL_Inband_RESPONSE_MediaObject(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse);
static void CAL_Inband_RESPONSE_ContentID(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse);
static void CAL_Inband_RESPONSE_InstanceID(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse);
static STATUS CAL_Inband_RESPONSE_Media_classification(CAL_EVENT_MEDIA *event_media,CMDC_API_Object_Handle cmdc_object_handle);
static STATUS CAL_Inband_RESPONSE_Media_adult(CAL_EVENT_MEDIA *event_media,CMDC_API_Object_Handle cmdc_object_handle);
static STATUS CAL_Inband_RESPONSE_Media_uri(CAL_EVENT_MEDIA *event_media,CMDC_API_Object_Handle cmdc_object_handle);
static STATUS CAL_Inband_RESPONSE_Media_mimeyype(CAL_EVENT_MEDIA *event_media,CMDC_API_Object_Handle cmdc_object_handle);
static STATUS CAL_Inband_RESPONSE_Media_height(CAL_EVENT_MEDIA *event_media,CMDC_API_Object_Handle cmdc_object_handle);
static STATUS CAL_Inband_RESPONSE_Media_width(CAL_EVENT_MEDIA *event_media,CMDC_API_Object_Handle cmdc_object_handle);
static STATUS CheckBufferSize(uint32_t input_length,uint32_t max_length);
static void CAL_Inband_RESPONSE_CatchupAvailable(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse);



static CMDC_Inband_RESPONSE_Handlers f_cmdc_inband_response[] ={CAL_Inband_RESPONSE_StartDayTime,
                                                                CAL_Inband_RESPONSE_Duration,
                                                                CAL_Inband_RESPONSE_EventId,
                                                                CAL_Inband_RESPONSE_Genre,
                                                                CAL_Inband_RESPONSE_ParentalRating,
                                                                CAL_Inband_RESPONSE_Title,
                                                                CAL_Inband_RESPONSE_Synopsis,
#ifdef ENABLE_CACHE_LONGSYNOPSIS
                                                                CAL_Inband_RESPONSE_LongSynopsis,
#endif /* ENABLE_CACHE_LONGSYNOPSIS */
                                                                CAL_Inband_RESPONSE_Material,
                                                                CAL_Inband_RESPONSE_UpidExpiry,
                                                                CAL_Inband_RESPONSE_SeriesID,
                                                                CAL_Inband_RESPONSE_SeriesIDExpiry,
                                                                CAL_Inband_RESPONSE_PushID,
                                                                CAL_Inband_RESPONSE_PushIDExpiry,
                                                                CAL_Inband_RESPONSE_UserNibble,
                                                                CAL_Inband_RESPONSE_GroupType,
                                                                CAL_Inband_RESPONSE_FreeCAMode,
                                                                CAL_Inband_RESPONSE_RestartAvailable,
                                                                CAL_Inband_RESPONSE_MediaObject,
                                                                CAL_Inband_RESPONSE_ContentID,
                                                                CAL_Inband_RESPONSE_InstanceID,
                                                                CAL_Inband_RESPONSE_CatchupAvailable,
                                                                NULL
                                                               };

static USHORT RetrieveServiceInbandSchedule(CAL_CMDC_RESPONSE_OBJECT *current_response, UBYTE numServices, CAL_EITSC_SERVICE *p_service_list);
static STATUS RetrieveInbandScheduleResp(CAL_CMDC_RESPONSE_OBJECT * responseObject, CAL_EITSC_SERVICE *service_list);
static ULONG RetrieveInbandSchedule(CAL_CMDC_RESPONSE_OBJECT * current_response, SERVICE_REF service_ref, ULONG numEvents);

static STATUS SetCmdcServiceID(MEMORY_OBJECT *cmdc_service_id, CAL_CMDC_RESPONSE_OBJECT *current_response);
static void CopySynopsis(CAL_SYNOPSIS_PARAMS *cal_synopsis_params);
static void RetrieveEventProperties(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse);

static Event_MEDIA_Handlers f_cmdc_event_object_media[] = {
                                CAL_Inband_RESPONSE_Media_classification,
                                CAL_Inband_RESPONSE_Media_adult,
                                CAL_Inband_RESPONSE_Media_uri,
                                CAL_Inband_RESPONSE_Media_mimeyype,
                                CAL_Inband_RESPONSE_Media_height,
                                CAL_Inband_RESPONSE_Media_width,
                                NULL
                                };

/****************************************************************************
*
*  Function Name    :   CAL_Inband_RESPONSE_StartDayTime
*  Description      :   Retrieves StartDayTime from CMDC events object
*  Parameters       :   [OUT] CAL_EVENT_INFO *serviceEventsInfo
*                   [IN]     CAL_CMDC_RESPONSE_OBJECT *currentResponse
*  Returns          :
*
*****************************************************************************/
static void CAL_Inband_RESPONSE_StartDayTime(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse)
{
    SYSTEMTIME_TIMEDATE systime_startDateTime = 0;
    STATUS retStatus = NOT_OK;
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;
    NDS_TIME ndsTime = {0};

    cmdcApiStatus = CAL_Get_PropertyTime(currentResponse->object_handle,
                                            CMDC_API_PROPERTY_CONTENT_SYSTIME_BROADCAST_DATETIME,
                                            &systime_startDateTime) ;

    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE) ;
    if( OK == retStatus)
    {
        ConvertTimeStampToNdsTime(systime_startDateTime, &ndsTime) ;
        serviceEventsInfo->event_start_day = ndsTime.mjd ;
        serviceEventsInfo->event_start_time = ndsTime.mutc ;

        PrintDateTime(&ndsTime);
    }
}


/****************************************************************************
*
*  Function Name    :   CAL_Inband_RESPONSE_Duration
*  Description      :   Retrieves  event duration from CMDC events object
*  Parameters       :   [OUT] CAL_EVENT_INFO *serviceEventsInfo
*                   [IN]     CAL_CMDC_RESPONSE_OBJECT *currentResponse
*  Returns          :
*
*****************************************************************************/
static void CAL_Inband_RESPONSE_Duration(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse)
{
    ULONG int_propData = 0;
    STATUS retStatus = NOT_OK;
    SYSTEM_STATUS cmdcApiStatus= CMDC_API_STATUS_FAILED;

    cmdcApiStatus = Get_PropertyInt(currentResponse->object_handle,
                                        CMDC_API_PROPERTY_CONTENT_I_DURATION,
                                        (ULONG *)&int_propData) ;

    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE) ;
    if( OK == retStatus)
    {
        serviceEventsInfo->event_duration = (int_propData / 1000) ;

        if(500 <= (int_propData % 1000))
        {
            serviceEventsInfo->event_duration = (serviceEventsInfo->event_duration + 1);
        }

        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_Inband_RESPONSE_Duration", "event_duration %u", serviceEventsInfo->event_duration));
    }
}


/****************************************************************************
*
*  Function Name    :   CAL_Inband_RESPONSE_EventId
*  Description      :   Retrieves event Id from CMDC events object
*  Parameters       :   [OUT] CAL_EVENT_INFO *serviceEventsInfo
*                   [IN]     CAL_CMDC_RESPONSE_OBJECT *currentResponse
*  Returns          :
*
*****************************************************************************/
static void CAL_Inband_RESPONSE_EventId(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse)
{
    ULONG int_propData = 0;
    STATUS retStatus = NOT_OK;
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;


#if 1
        cmdcApiStatus = Get_PropertyInt(currentResponse->object_handle,
                                            CMDC_API_PROPERTY_CONTENT_I_DVB_EVENT_ID,
                                            (ULONG *)&int_propData) ;

        GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE) ;

#else
    SYSTEMLOCATOR_Handle loc_ev_ref = SYSTEMLOCATOR_NULL_HANDLE;
    DVB_EVENT_REF event_ref;
    uint32_t num_result_elems = 1;
    cmdcApiStatus = CMDC_API_Create_PropertyLocator(currentResponse->object_handle,
                                                        CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER,
                                                        0,
                                                        &num_result_elems,
                                                        &loc_ev_ref);

    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE) ;

    if( OK == retStatus)
    {
        Cal_SystemLocatorGetDvbQuadraplet(loc_ev_ref, &event_ref);

        CAL_MSG_L2((CORE_SEVERITY_NONE,INS_FILE_LINE,"CAL_Inband_RESPONSE_EventId","event_ref 0x%x 0x%x 0x%x 0x%x",
                   event_ref.event_id,
                   event_ref.service_id,
                   event_ref.transport_stream_id,
                   event_ref.original_network_id));

        int_propData = event_ref.event_id;

        Cal_SystemLocatorDelete(loc_ev_ref);
    }
#endif

    if( OK == retStatus)
    {
        serviceEventsInfo->event_id = (USHORT)int_propData ;
         CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_Inband_RESPONSE_EventId", "Event id is %d", serviceEventsInfo->event_id ));
    }
}


/****************************************************************************
*
*  Function Name    :   CAL_Inband_RESPONSE_Genre
*  Description      :   Retrieves event genre from CMDC events object
*  Parameters       :   [OUT] CAL_EVENT_INFO *serviceEventsInfo
*                   [IN]     CAL_CMDC_RESPONSE_OBJECT *currentResponse
*  Returns          :
*
*****************************************************************************/
static void CAL_Inband_RESPONSE_Genre(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse)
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
        serviceEventsInfo->event_genre = Cal_SystemStringGetEventGenre(strHandleGenre) ;

        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_Inband_RESPONSE_Genre", "Genre %x", serviceEventsInfo->event_genre));

        Cal_SystemStringDestroy(strHandleGenre) ;
    }
}

/****************************************************************************
*
*  Function Name    :   CAL_Inband_RESPONSE_GroupType
*  Description      :   Retrieves event group type from CMDC events object
*  Parameters       :   [OUT] CAL_EVENT_INFO *serviceEventsInfo
*                       [IN]  CAL_CMDC_RESPONSE_OBJECT *currentResponse
*  Returns          :
*
*****************************************************************************/
static void CAL_Inband_RESPONSE_GroupType(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse)
{
    uint32_t int_prop_data = CMDC_API_PB_CONTENT_GROUP_TYPE_UNDEF;
    uint32_t numResultElems = 1;
    STATUS retStatus = NOT_OK;
    SYSTEM_STATUS cmdcApiStatus= NOT_OK;

    cmdcApiStatus = CMDC_API_Get_PropertyInt(currentResponse->object_handle,
                                              CMDC_API_PROPERTY_CONTENT_I_GROUP_TYPE,
                                              0,
                                              &numResultElems,
                                              &int_prop_data);

    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE);
    if( OK == retStatus)
    {
        switch(int_prop_data)
        {
            case CMDC_API_PB_CONTENT_GROUP_TYPE_SERIES:
                serviceEventsInfo->group_type = SERIES_MASK;
            break;

            case CMDC_API_PB_CONTENT_GROUP_TYPE_PUSH:
                serviceEventsInfo->group_type = PUSH_MASK;
            break;

            default:
                serviceEventsInfo->group_type = 0;
            break;
        }

        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_Inband_RESPONSE_GroupType", "group_type is %u", serviceEventsInfo->group_type ));
    }
}

/****************************************************************************
*
*  Function Name    :   CAL_Inband_RESPONSE_FreeCAMode
*  Description      :   Retrieves event free CA mode from CMDC events object
*  Parameters       :   [OUT] CAL_EVENT_INFO *serviceEventsInfo
*                       [IN]  CAL_CMDC_RESPONSE_OBJECT *currentResponse
*  Returns          :
*
*****************************************************************************/
static void CAL_Inband_RESPONSE_FreeCAMode(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse)
{
    CMDC_API_Boolean_Type_t bool_var = CMDC_API_BOOLEAN_UNDEF;
    uint32_t numResultElems = 1;
    STATUS retStatus = NOT_OK;
    SYSTEM_STATUS cmdcApiStatus= NOT_OK;

    cmdcApiStatus = CMDC_API_Get_PropertyBool(
                                             currentResponse->object_handle,
                                             CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_DRM_FREE,
                                             0,
                                             &numResultElems,
                                             &bool_var);

    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE);

    if( OK == retStatus)
    {
        if(CMDC_API_BOOLEAN_TRUE == bool_var)
        {
            serviceEventsInfo->free_ca_mode = 1;
        }
        else
        {
            serviceEventsInfo->free_ca_mode = 0;/* default value */
        }
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_Inband_RESPONSE_FreeCAMode", "free_ca_mode is %u", serviceEventsInfo->free_ca_mode ));
    }
}

/****************************************************************************
*
*  Function Name    :   CAL_Inband_RESPONSE_ContentID
*  Description      :   Retrieves event content id from CMDC events object
*  Parameters       :   [OUT] CAL_EVENT_INFO *serviceEventsInfo
*                       [IN]  CAL_CMDC_RESPONSE_OBJECT *currentResponse
*  Returns          :
*
*****************************************************************************/
static void CAL_Inband_RESPONSE_ContentID(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse)
{
    uint32_t                num_result_elems = 1;
    SYSTEM_STATUS           status = NOT_OK;
    STATUS                  retStatus     = NOT_OK;
    SYSTEMLOCATOR_Handle    content_id_loc = SYSTEMLOCATOR_NULL_HANDLE;

    status = CMDC_API_Create_PropertyLocator(currentResponse->object_handle,
                                    CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER,
                                    0U,
                                    &num_result_elems,
                                    &content_id_loc);

    GetStatusFromCMDCStatus(status, &retStatus, INS_FILE_LINE);
    if (retStatus == OK)
    {
        if (SYSTEMLOCATOR_STATUS_OK != (status = SYSTEMLOCATOR_GetStringProperty(content_id_loc,
                                                        SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                                        MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
                                                        serviceEventsInfo->content_id)))
        {
            CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "CAL_Inband_RESPONSE_ContentID",
                "SYSTEMLOCATOR_GetStringProperty failed, status = 0x%X",
                status));
        }

        SYSTEMLOCATOR_Delete(content_id_loc);
        content_id_loc = SYSTEMLOCATOR_NULL_HANDLE;
    }
}

/****************************************************************************
*
*  Function Name    :   CAL_Inband_RESPONSE_InstanceID
*  Description      :   Retrieves event content instance id from CMDC events object
*  Parameters       :   [OUT] CAL_EVENT_INFO *serviceEventsInfo
*                       [IN]  CAL_CMDC_RESPONSE_OBJECT *currentResponse
*  Returns          :
*
*****************************************************************************/
static void CAL_Inband_RESPONSE_InstanceID(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse)
{
    uint32_t                num_result_elems = 1;
    SYSTEM_STATUS           status = NOT_OK;
    STATUS                  retStatus     = NOT_OK;
    SYSTEMLOCATOR_Handle    instance_id_loc = SYSTEMLOCATOR_NULL_HANDLE;

    status = CMDC_API_Create_PropertyLocator(currentResponse->object_handle,
                                    CMDC_API_PROPERTY_CONTENT_SYSLOC_INSTANCE_IDENTIFIER,
                                    0U,
                                    &num_result_elems,
                                    &instance_id_loc);

    GetStatusFromCMDCStatus(status, &retStatus, INS_FILE_LINE);
    if (retStatus == OK)
    {
        if (SYSTEMLOCATOR_STATUS_OK != (status = SYSTEMLOCATOR_GetStringProperty(instance_id_loc,
                                                        SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                                        MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
                                                        serviceEventsInfo->instance_id)))
        {
            CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "CAL_Inband_RESPONSE_ContentID",
                "SYSTEMLOCATOR_GetStringProperty failed, status = 0x%X",
                status));
        }

        SYSTEMLOCATOR_Delete(instance_id_loc);
        instance_id_loc = SYSTEMLOCATOR_NULL_HANDLE;
    }
}

/******************************************************************************
 *
 *  Function Name : CheckBufferSize
 *  Description   : checks the buffer size to avoid overflow
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS CheckBufferSize(uint32_t input_length,uint32_t max_length)
{
    STATUS          return_status = NOT_OK;

    if (input_length < (max_length - 1))
    {
        return_status = OK;
    }
    else
    {
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"CheckBufferSize",
            "!!! content object is TOO BIG !!!, Can't support objects bigger than %d bytes",
            MAX_TEMP_BUFFER));
    }

    return return_status;
}

/******************************************************************************
 *
 *  Function Name : CAL_Inband_RESPONSE_MediaObject
 *  Description   : Retrieves event media information
 *
 *  Returns       :
 *
 ******************************************************************************/
static void CAL_Inband_RESPONSE_MediaObject(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse)
{
    Event_MEDIA_Handlers *      event_media_handlers;
    SYSTEM_STATUS               cmdc_api_status = NOT_OK;
    CMDC_API_Object_Handle      object_handle[MAX_MEDIA_OBJECTS];
    uint32_t                    num_result_elems = MAX_MEDIA_OBJECTS;
    STATUS                      return_status = NOT_OK;
    CAL_EVENT_MEDIA             event_media = {0};
    uint32_t                    loop_index = 0;;

    cmdc_api_status = CMDC_API_Get_PropertyObject(
                            currentResponse->object_handle,
                            CMDC_API_PROPERTY_CONTENT_OBJECT_MEDIA,
                            0,
                            &num_result_elems,
                            &object_handle[0]);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if (return_status == OK)
    {
        if(NULL != (serviceEventsInfo->media_obj = DP_Malloc(MAX_TEMP_BUFFER)))
        {
            for (loop_index = 0; loop_index < num_result_elems; loop_index++)
            {
                memset(&event_media, 0x00, sizeof(CAL_EVENT_MEDIA));
                event_media_handlers = f_cmdc_event_object_media;
                while (return_status == OK && *event_media_handlers != NULL)
                {
                    return_status = (*event_media_handlers++)(&event_media, object_handle[loop_index]);
                }

                if ((return_status == OK) && (CheckBufferSize(serviceEventsInfo->media_obj_length, MAX_TEMP_BUFFER) == OK))
                {
                    if (loop_index)
                    {
                        serviceEventsInfo->media_obj_length +=
                            snprintf((char *)(serviceEventsInfo->media_obj + serviceEventsInfo->media_obj_length),
                            (MAX_TEMP_BUFFER - serviceEventsInfo->media_obj_length ),",");
                    }
                    else
                    {
                        serviceEventsInfo->media_obj_length +=
                            snprintf((char *)(serviceEventsInfo->media_obj + serviceEventsInfo->media_obj_length),
                            (MAX_TEMP_BUFFER - serviceEventsInfo->media_obj_length ),"[");
                    }

                    if (CheckBufferSize(serviceEventsInfo->media_obj_length, MAX_TEMP_BUFFER) == OK)
                    {
                    serviceEventsInfo->media_obj_length +=
                        snprintf((char *)(serviceEventsInfo->media_obj + serviceEventsInfo->media_obj_length),
                        (MAX_TEMP_BUFFER - serviceEventsInfo->media_obj_length ),
#ifdef FEATURE_VWS_SUPPORT
                    "{ \"classification\": \"%s\", \"adult\": %s, \"uri\": \"%s\", \"mimeType\": \"%s\" ",
                    ((event_media.classification == DISPLAY_POSTER_VALUE ) ? DISPLAY_POSTER_IMG : NON_DISPLAY_POSTER_IMG),
#else
                    "{ \"classification\": %ld, \"adult\": %s, \"uri\": \"%s\", \"mimeType\": \"%s\" ",
                    event_media.classification,
#endif
                    ((event_media.adult == TRUE) ? "true" : "false"),
                    event_media.uri,
                    event_media.mimetype);
                    }
                    else
                    {
                        break;
                    }

                    if (CheckBufferSize(serviceEventsInfo->media_obj_length, MAX_TEMP_BUFFER) == NOT_OK)
                    {
                        break;
                    }
                    else if (event_media.height > 0)
                    {
                        serviceEventsInfo->media_obj_length +=
                        snprintf((char *)(serviceEventsInfo->media_obj + serviceEventsInfo->media_obj_length),
                        (MAX_TEMP_BUFFER - serviceEventsInfo->media_obj_length ),", \"height\": %ld",event_media.height);
                    }

                    if (CheckBufferSize(serviceEventsInfo->media_obj_length, MAX_TEMP_BUFFER) == NOT_OK)
                    {
                        break;
                    }
                    else if (event_media.width > 0)
                    {
                        serviceEventsInfo->media_obj_length +=
                        snprintf((char *)(serviceEventsInfo->media_obj + serviceEventsInfo->media_obj_length),
                        (MAX_TEMP_BUFFER - serviceEventsInfo->media_obj_length ),", \"width\": %ld",event_media.width);
                    }

                    if (CheckBufferSize(serviceEventsInfo->media_obj_length, MAX_TEMP_BUFFER) == OK)
                    {
                    serviceEventsInfo->media_obj_length +=
                        snprintf((char *)(serviceEventsInfo->media_obj + serviceEventsInfo->media_obj_length),
                        (MAX_TEMP_BUFFER - serviceEventsInfo->media_obj_length ),"}");
                    }
                    else
                    {
                        break;
                    }

                    if (event_media.uri)
                    {
                        DP_Free(event_media.uri);
                        event_media.uri = NULL;
                    }
                    if (event_media.mimetype)
                    {
                        DP_Free(event_media.mimetype);
                        event_media.mimetype = NULL;
                    }
                }
                else
                {
                    if (serviceEventsInfo->media_obj)
                    {
                        DP_Free(serviceEventsInfo->media_obj);
                        serviceEventsInfo->media_obj = NULL;
                    }
                    break;
                }
            }

            /* Memory freeing checked here also, if by chance loop is break and the memory is not freed */
            if (event_media.uri)
            {
                DP_Free(event_media.uri);
                event_media.uri = NULL;
            }
            if (event_media.mimetype)
            {
                DP_Free(event_media.mimetype);
                event_media.mimetype = NULL;
            }

            /*+2 check for media_obj_length is to ensure space is enough to add one character and null terminator */
            if (return_status == OK && 0 <serviceEventsInfo->media_obj_length && (CheckBufferSize(serviceEventsInfo->media_obj_length+2, MAX_TEMP_BUFFER) == OK))
            {
                serviceEventsInfo->media_obj_length +=
                snprintf((char *)(serviceEventsInfo->media_obj + serviceEventsInfo->media_obj_length),
                (MAX_TEMP_BUFFER - serviceEventsInfo->media_obj_length ),"]");
            }
            else
            {
                serviceEventsInfo->media_obj_length = 0;
                if (serviceEventsInfo->media_obj)
                {
                    DP_Free(serviceEventsInfo->media_obj);
                    serviceEventsInfo->media_obj = NULL;
                }
            }
        }
    }
}

/******************************************************************************
 *
 *  Function Name : CAL_Inband_RESPONSE_Media_classification
 *  Description   : Function retrieves the classification property
 *                      in the event media object.
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS CAL_Inband_RESPONSE_Media_classification(
                        CAL_EVENT_MEDIA *         event_media,
                        CMDC_API_Object_Handle    cmdc_object_handle)
{
    ULONG           int_prop_data = 0;
    SYSTEM_STATUS   cmdc_api_status = NOT_OK;
    STATUS          return_status = NOT_OK;

    cmdc_api_status = Get_PropertyInt(
                        cmdc_object_handle,
                        CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE,
                        &int_prop_data);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if (OK == return_status)
    {
        event_media->classification = int_prop_data;
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "Event_RESPONSE_Media_classification",
            "%d",
            event_media->classification));
    }

    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"Event_RESPONSE_Media_classification", "Status = [%d]",return_status));

    return return_status;
}

/******************************************************************************
 *
 *  Function Name : Event_RESPONSE_Media_adult
 *  Description   : Function retrieves the adult property
 *                      in the event media object.
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS CAL_Inband_RESPONSE_Media_adult(
                    CAL_EVENT_MEDIA *         event_media,
                    CMDC_API_Object_Handle    cmdc_object_handle)
{
    CMDC_API_Boolean_Type_t     bool_prop_data;
    SYSTEM_STATUS               cmdc_api_status = NOT_OK;
    STATUS                      return_status = NOT_OK;

    cmdc_api_status = Get_PropertyBool(
                        cmdc_object_handle,
                        CMDC_API_PROPERTY_MEDIA_B_ADULT,
                        &bool_prop_data);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if (OK == return_status)
    {
        event_media->adult = (UBYTE)bool_prop_data;
    }
    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "Event_RESPONSE_Media_adult",
        "Status = [%d]", return_status));

    return return_status;
}

/******************************************************************************
*
*  Function Name : Event_RESPONSE_Media_uri
*  Description   : Function retrieves the URI from the service media object.
*
*  Returns       : OK/NOT_OK
*
******************************************************************************/
static STATUS CAL_Inband_RESPONSE_Media_uri(
                    CAL_EVENT_MEDIA *         event_media,
                    CMDC_API_Object_Handle    cmdc_object_handle)
{
    SYSTEMSTRING_Handle     str_servid = SYSTEMSTRING_NULL_HANDLE;
    uint32_t                num_result_elems = 1;
    STATUS                  return_status = NOT_OK;
    SYSTEM_STATUS           cmdc_api_status = CMDC_API_STATUS_FAILED;

    cmdc_api_status = CMDC_API_Create_PropertyString(
                            cmdc_object_handle,
                            CMDC_API_PROPERTY_MEDIA_S_URI,
                            0,
                            &num_result_elems,
                            &str_servid);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if( OK == return_status)
    {
        /* CQ 1490697 - Change interpretation of CMDC service id from Int to string */
        event_media->uri_length = (GetSystemStringByteLength(str_servid) + 1);
        if(NULL != (event_media->uri = DP_Malloc(event_media->uri_length)))
        {
            /* This memory will be freed only during service list update */
            return_status = Cal_SystemStringGetBytes(
                                str_servid,
                                (UBYTE*)event_media->uri,
                                event_media->uri_length,
                                &event_media->uri_length);
            /*The memory needs to be  freed if the call fails and this needs
            to be taken care if another  parameter is added as mandatory
            paramaeter if called after cmdc_Service_id*/
            if (return_status != OK)
            {
                (void)DP_Free(event_media->uri);
                event_media->uri = NULL;
            }
            else
            {
                CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"Event_RESPONSE_Media_uri",
                    "uri_length %u uri %s",
                    event_media->uri_length, event_media->uri));
            }
        }

        Cal_SystemStringDestroy(str_servid);
    }
    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"Event_RESPONSE_Media_uri",
        "Status = [%d]",return_status));

    return return_status;
}

/******************************************************************************
*
*  Function Name : Event_RESPONSE_Media_mimeyype
*  Description   : Function retrieves the media mimetype from the service media object.
*
*  Returns       : STATUS
*
******************************************************************************/
static STATUS CAL_Inband_RESPONSE_Media_mimeyype(
                    CAL_EVENT_MEDIA *         event_media,
                    CMDC_API_Object_Handle      cmdc_object_handle)
{
    SYSTEMSTRING_Handle     str_servid = SYSTEMSTRING_NULL_HANDLE;
    uint32_t                num_result_elems = 1;
    STATUS                  return_status = NOT_OK;
    SYSTEM_STATUS           cmdc_api_status = CMDC_API_STATUS_FAILED;

    cmdc_api_status = CMDC_API_Create_PropertyString(
                            cmdc_object_handle,
                            CMDC_API_PROPERTY_MEDIA_S_MIME_TYPE,
                            0,
                            &num_result_elems,
                            &str_servid);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if( OK == return_status)
    {
        /* CQ 1490697 - Change interpretation of CMDC service id from Int to string */
        event_media->mimetype_length = (GetSystemStringByteLength(str_servid) + 1);
        if(NULL != (event_media->mimetype = DP_Malloc(event_media->mimetype_length)))
        {
            /* This memory will be freed only during service list update */
            return_status = Cal_SystemStringGetBytes(
                                str_servid,
                                (UBYTE*)event_media->mimetype,
                                event_media->mimetype_length,
                                &event_media->mimetype_length);
            /*The memory needs to be  freed if the call fails and this needs
            to be taken care if another  parameter is added as mandatory
            paramaeter if called after cmdc_Service_id*/
            if (return_status != OK)
            {
                (void)DP_Free(event_media->mimetype);
                event_media->mimetype = NULL;
            }
            else
            {
                CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"Event_RESPONSE_Media_mimeyype",
                    "mimetype_length %u mimetype %s",
                    event_media->mimetype_length, event_media->mimetype));
            }
        }

        Cal_SystemStringDestroy(str_servid);
    }
    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"Event_RESPONSE_Media_mimeyype",
        "Status = [%d]",return_status));

    return return_status;
}

/******************************************************************************
*
*  Function Name : CAL_Inband_RESPONSE_Media_height
*  Description   : Function retrieves the media height from the service media object.
*
*  Returns       : STATUS
*
******************************************************************************/
static STATUS CAL_Inband_RESPONSE_Media_height(CAL_EVENT_MEDIA *event_media,CMDC_API_Object_Handle cmdc_object_handle)
{
    ULONG           int_prop_data = 0;
    SYSTEM_STATUS   cmdc_api_status = NOT_OK;
    STATUS          return_status = NOT_OK;

    cmdc_api_status = Get_PropertyInt(
                        cmdc_object_handle,
                        CMDC_API_PROPERTY_MEDIA_I_HEIGHT,
                        &int_prop_data);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if (OK == return_status)
    {
        event_media->height= int_prop_data;
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "CAL_Inband_RESPONSE_Media_height",
            "%d",
            event_media->height));
    }

    return OK;

}

/******************************************************************************
*
*  Function Name : Event_RESPONSE_Media_mimeyype
*  Description   : Function retrieves the media width from the service media object.
*
*  Returns       : STATUS
*
******************************************************************************/
static STATUS CAL_Inband_RESPONSE_Media_width(CAL_EVENT_MEDIA *event_media,CMDC_API_Object_Handle cmdc_object_handle)
{
    ULONG           int_prop_data = 0;
    SYSTEM_STATUS   cmdc_api_status = NOT_OK;
    STATUS          return_status = NOT_OK;

    cmdc_api_status = Get_PropertyInt(
                        cmdc_object_handle,
                        CMDC_API_PROPERTY_MEDIA_I_WIDTH,
                        &int_prop_data);

    GetStatusFromCMDCStatus(cmdc_api_status, &return_status, INS_FILE_LINE);
    if (OK == return_status)
    {
        event_media->width= int_prop_data;
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "CAL_Inband_RESPONSE_Media_width",
            "%d",
            event_media->width));
    }

    return OK;

}

#if 0
/*This code is not required as of now. Retaining this for future use*/
/****************************************************************************
*
*  Function Name    :   CAL_Inband_RESPONSE_StarRating
*  Description      :   Retrieves event's star rating from CMDC events object
*  Parameters       :   [OUT] CAL_EVENT_INFO *serviceEventsInfo
*                   [IN]     CAL_CMDC_RESPONSE_OBJECT *currentResponse
*  Returns          :
*
*****************************************************************************/
static void CAL_Inband_RESPONSE_StarRating(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse)
{
    ULONG int_propData = 0;
    STATUS retStatus = NOT_OK;
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;

    cmdcApiStatus = Get_PropertyInt(currentResponse->object_handle,
                                        CMDC_API_PROPERTY_CONTENT_I_STAR_RATING,
                                        (ULONG *)&int_propData) ;

    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE) ;
    if( OK == retStatus)
    {
        serviceEventsInfo->event_rating = (UBYTE)int_propData ;
    }
}
#endif


/****************************************************************************
*
*  Function Name    :   CAL_Inband_RESPONSE_ParentalRating
*  Description      :   Retrieves Parental rating Object from CMDC events object
*  Parameters       :   [OUT] CAL_EVENT_INFO *serviceEventsInfo
*                   [IN]     CAL_CMDC_RESPONSE_OBJECT *currentResponse
*  Returns          :
*
*****************************************************************************/
/*ULive01720135*/
static void CAL_Inband_RESPONSE_ParentalRating(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse)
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
        GetParentalRating(&parental_rating_object.object_handle, &serviceEventsInfo->event_rating);

        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_Inband_RESPONSE_ParentalRating", "rating %u", serviceEventsInfo->event_rating));
    }
}


/****************************************************************************
*
*  Function Name    :   CAL_Inband_RESPONSE_Title
*  Description      :   Retrieves event title from CMDC event object
*  Parameters       :   [OUT] CAL_EVENT_INFO *serviceEventsInfo
*                   [IN]     CAL_CMDC_RESPONSE_OBJECT *currentResponse
*  Returns          :
*
*****************************************************************************/
static void CAL_Inband_RESPONSE_Title(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse)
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
                                            &serviceEventsInfo->event_name[0],
                                            MAX_TITLE_LEN,
                                            &serviceEventsInfo->event_title_length);
        Cal_SystemStringDestroy(strHandle_title) ;

        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_Inband_RESPONSE_Title", "event_name %s", serviceEventsInfo->event_name));
    }
}


/****************************************************************************
*
*  Function Name    :   CAL_Inband_RESPONSE_Synopsis
*  Description      :   Retrieves event synopsis from CMDC event object
*  Parameters       :   [OUT] CAL_EVENT_INFO *serviceEventsInfo
*                   [IN]     CAL_CMDC_RESPONSE_OBJECT *currentResponse
*  Returns          :
*
*****************************************************************************/
static void CAL_Inband_RESPONSE_Synopsis(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse)
{
    UBYTE synopsisBuffer[MAX_SYNOPSIS_LEN];
    ULONG actualSynopsisLength = 0;
    SYSTEMSTRING_Handle strHandle_synopsis= SYSTEMSTRING_NULL_HANDLE;
    uint32_t numResultElems = 1;
    STATUS retStatus = NOT_OK;
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;
    CAL_SYNOPSIS_PARAMS calSynopsisParams = {0};

    cmdcApiStatus = CMDC_API_Create_PropertyString(currentResponse->object_handle,
                                                         CMDC_API_PROPERTY_CONTENT_S_SYNOPSIS,
                                                         0,
                                                         &numResultElems,
                                                         &strHandle_synopsis);

    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE);
    if(OK == retStatus)
    {
        (void)memset((void*)synopsisBuffer, 0, sizeof(synopsisBuffer));
        /*ULive01908164*/
        (void)DPUTIL_SystemStringGetBytes(strHandle_synopsis,
                                        synopsisBuffer,
                                        sizeof(synopsisBuffer),
                                        &actualSynopsisLength);
        Cal_SystemStringDestroy(strHandle_synopsis) ;

        calSynopsisParams.buffer = &synopsisBuffer[0] ;
        calSynopsisParams.bufferLength = actualSynopsisLength ;
        calSynopsisParams.synopsisMemBlock = &serviceEventsInfo->synopsis_mem_block ;
        calSynopsisParams.actualSynopsisLength = &serviceEventsInfo->synopsis_length ;
        CopySynopsis(&calSynopsisParams) ;
        CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE ,"CAL_Inband_RESPONSE_Synopsis","calSynopsisParams.actualSynopsisLength is %d", *(calSynopsisParams.actualSynopsisLength)));
        CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE ,"CAL_Inband_RESPONSE_Synopsis","actualSynopsisLength is %d", actualSynopsisLength));
    }
}


/****************************************************************************
*
*  Function Name    :   CopySynopsis
*  Description      :   Copy synopsis into a MEM object
*  Parameters       :   CAL_SYNOPSIS_PARAMS *cal_synopsis_params
*  Returns          :
*
*****************************************************************************/
static void CopySynopsis(CAL_SYNOPSIS_PARAMS *cal_synopsis_params)
{
    if( 0 < cal_synopsis_params->bufferLength )
    {
        *cal_synopsis_params->actualSynopsisLength = cal_synopsis_params->bufferLength ;
        CopyDataToBuffer(cal_synopsis_params->synopsisMemBlock,
                            cal_synopsis_params->buffer,
                            cal_synopsis_params->bufferLength) ;
    }
    else
    {
        *cal_synopsis_params->actualSynopsisLength = 0 ;
        ResetMemoryObject(cal_synopsis_params->synopsisMemBlock) ;
    }
}

#ifdef ENABLE_CACHE_LONGSYNOPSIS
/****************************************************************************
*
*  Function Name    :   CAL_Inband_RESPONSE_LongSynopsis
*  Description      :   Retrieve long synopsis from CMDC event object
*  Parameters       :
*  Returns          :   none
*
*****************************************************************************/
static void CAL_Inband_RESPONSE_LongSynopsis(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse)
{
    UBYTE longSynopsisBuffer[MAX_LONG_SYNOPSIS_LEN];
    ULONG actualLongSynopsisLen = 0;
    SYSTEMSTRING_Handle strHandle_longSynopsis= SYSTEMSTRING_NULL_HANDLE;
    uint32_t numResultElems = 1;
    STATUS retStatus = NOT_OK;
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;
    CAL_SYNOPSIS_PARAMS calSynopsisParams = {0};

    cmdcApiStatus = CMDC_API_Create_PropertyString(currentResponse->object_handle,
                                                         CMDC_API_PROPERTY_CONTENT_S_LONG_SYNOPSIS,
                                                         0,
                                                         &numResultElems,
                                                         &strHandle_longSynopsis);

    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE);
    if(OK == retStatus)
    {
        (void)memset((void*)longSynopsisBuffer, 0, sizeof(longSynopsisBuffer));
        (void)DPUTIL_SystemStringGetBytes(strHandle_longSynopsis,
                                            longSynopsisBuffer,
                                            sizeof(longSynopsisBuffer),
                                            &actualLongSynopsisLen);
        Cal_SystemStringDestroy(strHandle_longSynopsis) ;

        calSynopsisParams.buffer = &longSynopsisBuffer[0] ;
        calSynopsisParams.bufferLength = actualLongSynopsisLen ;
        calSynopsisParams.synopsisMemBlock = &serviceEventsInfo->long_synopsis_mem_block;
        calSynopsisParams.actualSynopsisLength = &serviceEventsInfo->long_synopsis_length ;
        CopySynopsis(&calSynopsisParams) ;
    }
}
#endif /* ENABLE_CACHE_LONGSYNOPSIS */

/****************************************************************************
*
*  Function Name    :   CAL_Inband_RESPONSE_SeriesID
*  Description      :   Retrieve Series Id
*  Parameters       :
*  Returns          :   none
*
*****************************************************************************/
/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
static void CAL_Inband_RESPONSE_SeriesID (CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    uint32_t numResultElems = 1;
    uint32_t value = 0;
    STATUS ret_status = NOT_OK;

    cmdc_api_status = CMDC_API_Get_PropertyInt(currentResponse->object_handle,
                            CMDC_API_PROPERTY_CONTENT_I_SERIES_ID ,
                            0,
                            &numResultElems,
                            &value);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if (OK == ret_status)
    {
        serviceEventsInfo->crid_info.series_id = (USHORT)value;

        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"CAL_Inband_RESPONSE_SeriesID",
                             "Series ID is %u \n", serviceEventsInfo->crid_info.series_id));
    }
}

/****************************************************************************
*
*  Function Name    :   CAL_Inband_RESPONSE_SeriesIDExpiry
*  Description      :   Retrieve Series Id Expiry
*  Parameters       :
*  Returns          :   none
*
*****************************************************************************/
/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
static void CAL_Inband_RESPONSE_SeriesIDExpiry(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    uint32_t num_elem = 1;
    SYSTEMTIME_TIMEDATE systime = 0;
    NDS_TIME nds_time = {0};

    cmdc_api_status = CMDC_API_Create_PropertyTime(currentResponse->object_handle,
                                        CMDC_API_PROPERTY_CONTENT_SYSTIME_SERIES_ID_EXPIRY_TIME,
                                                  0 ,
                                                  &num_elem,
                                                  &systime);
    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if (OK == ret_status)
    {
        ConvertTimeStampToNdsTime((TIME_STAMP) systime, &nds_time);

        serviceEventsInfo->crid_info.series_exp_date = nds_time.mjd;

        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"CAL_Inband_RESPONSE_SeriesIDExpiry",
                "series_exp_date %u",serviceEventsInfo->crid_info.series_exp_date));
    }
}

/****************************************************************************
*
*  Function Name    :   CAL_Inband_RESPONSE_PushID
*  Description      :   Retrieve Push Id
*  Parameters       :
*  Returns          :   none
*
*****************************************************************************/
/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
static void CAL_Inband_RESPONSE_PushID(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    uint32_t num_elem = 1;
    uint32_t value = 0;
    STATUS ret_status = NOT_OK;

    cmdc_api_status = CMDC_API_Get_PropertyInt(currentResponse->object_handle,
                                CMDC_API_PROPERTY_CONTENT_I_PUSH_ID,
                                0,
                                &num_elem,
                                &value);

    GetStatusFromCMDCStatus(cmdc_api_status , &ret_status, INS_FILE_LINE);

    if (OK == ret_status)
    {
        serviceEventsInfo->push_info.push_id = value;

        CAL_MSG_L2((CORE_SEVERITY_NONE,INS_FILE_LINE,"CAL_Inband_RESPONSE_PushID","PUSH ID is %d",serviceEventsInfo->push_info.push_id));
    }
}

/****************************************************************************
*
*  Function Name    :   CAL_Inband_RESPONSE_PushIDExpiry
*  Description      :   Retrieve Push Id Expiry
*  Parameters       :
*  Returns          :   none
*
*****************************************************************************/
/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
static void CAL_Inband_RESPONSE_PushIDExpiry(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    uint32_t num_elem = 1;
    SYSTEMTIME_TIMEDATE systime = 0;
    NDS_TIME nds_time = {0};

    cmdc_api_status = CMDC_API_Create_PropertyTime(currentResponse->object_handle,
                                     CMDC_API_PROPERTY_CONTENT_SYSTIME_PUSH_ID_EXPIRY_TIME,
                                     0,
                                     &num_elem,
                                     &systime);

    GetStatusFromCMDCStatus(cmdc_api_status,&ret_status,INS_FILE_LINE);

    if (OK == ret_status)
    {
        ConvertTimeStampToNdsTime((TIME_STAMP)systime,&nds_time);

        serviceEventsInfo->push_info.push_exp_date = (ULONG)nds_time.mjd;
    }
}

/****************************************************************************
*
*  Function Name    :   CAL_Inband_RESPONSE_Material
*  Description      :   Retrieve Material Object
*  Parameters       :
*  Returns          :   none
*
*****************************************************************************/
/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
static void CAL_Inband_RESPONSE_Material(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse)
{
    uint32_t num_elem = 1;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    CAL_CMDC_RESPONSE_OBJECT sub_object = {0};

    cmdc_api_status = CMDC_API_Get_PropertyObject(currentResponse->object_handle,
                                  CMDC_API_PROPERTY_CONTENT_OBJECT_MATERIAL,
                                  0,
                                  &num_elem,
                                  &sub_object.object_handle);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if (OK == ret_status)
    {
        CAL_Inband_OtherIdentifier_Upid(serviceEventsInfo, &sub_object);
    }
}

/****************************************************************************
*
*  Function Name    :   CAL_Inband_OtherIdentifier_Upid
*  Description      :   Retrieves Upid from other identifier field
*  Parameters      :
*  Returns          :   none
*
*****************************************************************************/
/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
static void CAL_Inband_OtherIdentifier_Upid(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse)
{
    uint32_t num_elem = 1;
    SYSTEMSTRING_Handle systring_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    UBYTE upid_buffer[CAL_MAX_UPID_LEN] = {0};
    ULONG actual_len =0;
    UBYTE *sub_str = NULL;

    cmdc_api_status = CMDC_API_Create_PropertyString(currentResponse->object_handle,
                                                     CMDC_API_PROPERTY_MATERIAL_S_OTHER_IDENTIFIER,
                                                     0,
                                                     &num_elem,
                                                     &systring_handle);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if (OK == ret_status)
    {
        (void)memset(upid_buffer, 0, CAL_MAX_UPID_LEN);
        (void)Cal_SystemStringGetBytes(systring_handle,
                                       upid_buffer,
                                       CAL_MAX_UPID_LEN,
                                       &actual_len);

        sub_str = (UBYTE*)strstr((const char *)upid_buffer, "~");
        if (NULL != sub_str)
        {
            serviceEventsInfo->crid_info.upid = ConvertAsciiToUnsignedint(sub_str + 1);
        }

        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "CAL_Inband_OtherIdentifier_Upid ","Upid is [%d]", serviceEventsInfo->crid_info.upid ));

        /* ULive01498847: Cloned system string should be destroyed */
        Cal_SystemStringDestroy(systring_handle);
    }
}


/****************************************************************************
*
*  Function Name    :   CAL_Inband_RESPONSE_UpidExpiry
*  Description      :   Retrieves Upid Expiry time
*  Parameters      :
*  Returns          :   none
*
*****************************************************************************/
/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
static void CAL_Inband_RESPONSE_UpidExpiry(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    uint32_t num_elem = 1;
    SYSTEMTIME_TIMEDATE sys_time = 0 ;
    NDS_TIME nds_time = {0};

    cmdc_api_status = CMDC_API_Create_PropertyTime(currentResponse->object_handle,
                                                     CMDC_API_PROPERTY_CONTENT_SYSTIME_ID_EXPIRY_TIME,
                                                     0,
                                                     &num_elem,
                                                     &sys_time);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if(OK == ret_status)
    {
        ConvertTimeStampToNdsTime((TIME_STAMP)sys_time, &nds_time);

        serviceEventsInfo->crid_info.upid_exp_date = nds_time.mjd;

        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"CAL_Inband_RESPONSE_UpidExpiry",
                "Upid Expiry date [%u]",serviceEventsInfo->crid_info.upid_exp_date));
    }
}
/****************************************************************************
*
*  Function Name    :   RetrieveEventProperties
*  Description      :   Call visitor chain for retrieving properties from CMDC event object
*  Parameters       :
*  Returns          :   none
*
*****************************************************************************/
static void RetrieveEventProperties(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse)
{
    CMDC_Inband_RESPONSE_Handlers *inbandResponseChain = f_cmdc_inband_response ;

    while( *inbandResponseChain != NULL )
    {
        (*inbandResponseChain++)(serviceEventsInfo, currentResponse) ;
    }
}


/****************************************************************************
*
*  Function Name    :   CAL_RESPONSE_InbandSchedule
*  Description      :   Process inband response from CMDC
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
STATUS CAL_RESPONSE_InbandSchedule(CAL_CMDC_RESPONSE_OBJECT *current_response)
{
    CAL_EITSC_SERVICE service_list = {{0}};
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;
    STATUS retStatus = NOT_OK;
    uint32_t numResultElems = 0;
    UBYTE numServicesCopied = 0;

    cmdcApiStatus = CMDC_API_Get_PropertyCount( current_response->response_handle,
                                                CMDC_API_PROPERTY_SERVICE_OBJECT,
                                                &numResultElems);

    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE);
    if(retStatus == OK && numResultElems > 0)
    {
        numServicesCopied = RetrieveServiceInbandSchedule(current_response, numResultElems, &service_list) ;
    }

    ProcessInbandSchResp(&service_list);

    return retStatus ;
}

/****************************************************************************
*
*  Function Name    :   HandleInbandAcquisitionFailure
*  Description      :   Continues with the acquisition of Inband for subsequent Services
*  Parameters       :
*  Returns          :   None
*
*****************************************************************************/
/*ULive01715122*/
void HandleInbandAcquisitionFailure(SERVICE_REF service_ref,ULONG eit_status)
{
    UpdateFailureStatus(service_ref, eit_status);

    CheckAndScheduleServiceEitsc();
}

/****************************************************************************
*
*  Function Name    :   RetrieveServiceInbandSchedule
*  Description      :   Get event information of numServices
*  Parameters       :
*  Returns          :   number of services copied
*
*****************************************************************************/
static USHORT RetrieveServiceInbandSchedule(CAL_CMDC_RESPONSE_OBJECT *current_response, UBYTE numServices, CAL_EITSC_SERVICE *p_service_list)
{
    uint32_t numResultElems = 1;
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;
    SYSTEM_STATUS int_status = DP_API_STATUS_NOT_OK;
    STATUS retStatus = NOT_OK;
    USHORT numServicesCopied = 0;
    USHORT i = 0;
    MEMORY_OBJECT cmdc_service_id = {0};

    for(i=0; i<numServices; i++)
    {
        cmdcApiStatus = CMDC_API_Get_PropertyObject(current_response->response_handle,
                                                    CMDC_API_PROPERTY_SERVICE_OBJECT,
                                                    i,
                                                    &numResultElems,
                                                    &current_response->object_handle);

        GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE);

        if(retStatus == OK && numResultElems > 0)
        {
            /* cmdc service id is different from actual service id */
            retStatus |= SetCmdcServiceID(&cmdc_service_id, current_response);

            /* Get service reference from cmdc service id */
            int_status = DBS_DB_GetCMDCServiceRef(&p_service_list->service_ref,(UBYTE *)cmdc_service_id.ptr);
            retStatus |= (DP_API_STATUS_OK == int_status) ? OK : NOT_OK;

            /* CQ 1490697 - Change interpretation of CMDC service id from Int to string */
            ReleaseMemory(&cmdc_service_id);

            PRINT_SERVICE_REF((p_service_list->service_ref));

            if(OK == retStatus)
            {
                /* For each service retrieve schedule information */
                if(OK == RetrieveInbandScheduleResp(current_response, p_service_list))
                {
                    numServicesCopied++ ;
                    p_service_list++ ;
                }
            }
        }

        numResultElems = 1;
    }

    return numServicesCopied ;
}


/****************************************************************************
*
*  Function Name    :   SetCmdcServiceID
*  Description      :   Set CMDC service id from response
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
static STATUS SetCmdcServiceID(MEMORY_OBJECT *cmdc_service_id, CAL_CMDC_RESPONSE_OBJECT *current_response)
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

            CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetCmdcServiceID","actual_len %u cmdc_service_id %s",
                        actual_len,cmdc_service_id->ptr));
        }

        Cal_SystemStringDestroy(strHandle_cmdcServId) ;
    }

    return retStatus;
}


/****************************************************************************
*
*  Function Name    :   RetrieveInbandScheduleResp
*  Description      :   Retrieve event details of single service
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
static STATUS RetrieveInbandScheduleResp(CAL_CMDC_RESPONSE_OBJECT * current_response, CAL_EITSC_SERVICE *service_list)
{
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;
    STATUS retStatus = NOT_OK;
    uint32_t numResultElems = 0;
    ULONG events_copied = 0;

    cmdcApiStatus = CMDC_API_Get_PropertyCount( current_response->object_handle,
                                                CMDC_API_PROPERTY_SERVICE_OBJECT_CONTENT,
                                                &numResultElems);

    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE);

    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"RetrieveInbandScheduleResp",
                " numResultElems %d cmdcApiStatus %d retStatus %d",
                numResultElems, cmdcApiStatus, retStatus));

    if(retStatus == OK && numResultElems > 0)
    {
        service_list->num_of_events = LimitEventCount(OOB_MAX_GRID_EVENTS, numResultElems) ;


        events_copied = RetrieveInbandSchedule(current_response, service_list->service_ref, service_list->num_of_events) ;

        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"RetrieveInbandScheduleResp","Num Of Events Retrieved %d",events_copied));

    }

    return retStatus ;
}

/****************************************************************************
*
*  Function Name    :   RetrieveInbandSchedule
*  Description      :   Retrieve properties of numEvents
*  Parameters       :
*  Returns          :   number of events copied
*
*****************************************************************************/
static ULONG RetrieveInbandSchedule(CAL_CMDC_RESPONSE_OBJECT * current_response, SERVICE_REF service_ref, ULONG numEvents)
{
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;
    STATUS retStatus = NOT_OK;
    uint32_t numResultElems = 1;
    ULONG eventIndex = 0;
    ULONG eventsCopied = 0;
    CAL_CMDC_RESPONSE_OBJECT subObject = {0};
    USHORT subtable_start_date = 0;
    CAL_EVENT_INFO service_events_info;

    CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
        "RetrieveInbandSchedule",
        "serv ref 0x%x 0x%x 0x%x numEvents %d\n",
        service_ref.original_network_id, service_ref.transport_stream_id, service_ref.service_id, numEvents));

    /* Delete the previous event data for this serv ref before we update the datta in DB */
    CalNotifyEventsToCDB(&service_ref, FALSE, subtable_start_date);

    for(eventIndex = 0; eventIndex < numEvents; eventIndex++)
    {
        cmdcApiStatus = CMDC_API_Get_PropertyObject(current_response->object_handle,
                                                        CMDC_API_PROPERTY_SERVICE_OBJECT_CONTENT,
                                                        eventIndex,
                                                        &numResultElems,
                                                        &subObject.object_handle); //will hold handle for content object

        GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE);
        if(OK == retStatus && numResultElems > 0)
        {
            memset(&service_events_info,0,sizeof(CAL_EVENT_INFO));
            RetrieveEventProperties(&service_events_info, &subObject) ;

            CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "RetrieveInbandSchedule",
                "Storing the events in DB, event index %d ",eventIndex));

            retStatus = CalStoreEventInCDB(service_ref, &service_events_info);

            eventsCopied++ ;
        }

        numResultElems = 1;
    }

    CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
        "RetrieveInbandSchedule",
        "eventsCopied", eventsCopied));

    return eventsCopied;
}

/****************************************************************************
*
*  Function Name : CAL_Inband_RESPONSE_UserNibble
*  Description   : Extract user nibble
*
*****************************************************************************/
static void CAL_Inband_RESPONSE_UserNibble(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    uint32_t num_of_elements = 1;
    SYSTEMSTRING_Handle handle = SYSTEMSTRING_NULL_HANDLE;

    cmdc_api_status = CMDC_API_Create_PropertyString(currentResponse->object_handle,
                                                     CMDC_API_PROPERTY_CONTENT_S_USER_NIBBLES,
                                                     0,
                                                     &num_of_elements,
                                                     &handle);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if(OK == ret_status)
    {
        /* cmdc-v2 spec: String (2 characters). Hexadecimal encoding of the user nibbles */

        serviceEventsInfo->event_content = Cal_SystemStringToHex(handle);

        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_Inband_RESPONSE_UserNibble", "user_nibble 0x%x", serviceEventsInfo->event_content));

        Cal_SystemStringDestroy(handle);
    }
}

/****************************************************************************
*
*  Function Name : CAL_Inband_RESPONSE_RestartAvailable
*  Description   : Extract Restartavailable response
*
*****************************************************************************/

static void CAL_Inband_RESPONSE_RestartAvailable(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse)
{
	SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
	STATUS ret_status = NOT_OK;
	uint32_t num_of_elements = 1;
	CMDC_API_Boolean_Type_t value = 0;


	cmdc_api_status = CMDC_API_Get_PropertyBool(currentResponse->object_handle,
                                        CMDC_API_PROPERTY_CONTENT_B_RESTART_AVAILABLE,
                                        0,
                                        &num_of_elements,
                                        &value);
		GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);


		if(OK == ret_status)
		{
			/* The restart nibble is the 7th bit .. set it if true */
			if(value)
			serviceEventsInfo->record_replay_access_info|=DP_BIT_MASK_RESTARTABLE;

			CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_Inband_RESPONSE_RestartAvailable", "restart avail 0x%x", value));


		}


}


/****************************************************************************
*
*  Function Name : CAL_Inband_RESPONSE_CatchupAvailable
*  Description   : Extract catchupavailable response
*
*****************************************************************************/
static void CAL_Inband_RESPONSE_CatchupAvailable(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    uint32_t num_of_elements = 1;
    CMDC_API_Boolean_Type_t value = 0;

    cmdc_api_status = CMDC_API_Get_PropertyBool(currentResponse->object_handle,
                                        CMDC_API_PROPERTY_CONTENT_B_CATCH_UP_AVAILABLE,
                                        0,
                                        &num_of_elements,
                                        &value);
        GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

        if(OK == ret_status)
        {
            /* The catchup  nibble is the 5th bit .. set it if true */
            if(value)
            {
                serviceEventsInfo->record_replay_access_info|=0x10;
            }

            CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_Inband_RESPONSE_CatchupAvailable", "catchup avail 0x%x", value));
        }
    }


/****************************************************************************
*
*  Function Name    :   OOB_Event_Info_Process
*  Description      :   Extracts Content Object
*  Parameters       :
*  Returns          :  NONE
*
*****************************************************************************/
STATUS OOB_Event_Info_Process(CAL_SESSION *cal_session, CAL_CMDC_RESPONSE_OBJECT *response_object)
{
    uint32_t num_elem = 1;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;

    cmdc_api_status = CMDC_API_Get_PropertyObject(response_object->response_handle,
                                       CMDC_API_PROPERTY_CONTENT_OBJECT,
                                       0,
                                       &num_elem,
                                       &response_object->object_handle);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if (OK == ret_status)
    {
        RetrieveEventProperties((CAL_EVENT_INFO *)(cal_session->cal_info_request.info_req.cmdc_req.get_extended_event_info.memory_obj->ptr),
                               response_object);
    }
    return ret_status;
}

#endif /* IP_CMDC_SI_CLIENT */

