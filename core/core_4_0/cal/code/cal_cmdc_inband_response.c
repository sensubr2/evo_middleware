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

/*Intramodule Includes*/
#include "cal_cmdc_common_pb.h"
#include "cal.h"
#include "oob.h"
#include "sysutils.h"

typedef void (*CMDC_Inband_RESPONSE_Handlers)(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse) ;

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
static void CAL_Inband_RESPONSE_RestartAvailable(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse);
static void CAL_Inband_RESPONSE_CatchupAvailable(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse);



static CMDC_Inband_RESPONSE_Handlers f_cmdc_inband_response[] = { CAL_Inband_RESPONSE_StartDayTime,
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
                                                                CAL_Inband_RESPONSE_RestartAvailable,
                                                                CAL_Inband_RESPONSE_CatchupAvailable,
                                                                NULL
                                                               };

static USHORT RetrieveServiceInbandSchedule(CAL_CMDC_RESPONSE_OBJECT *current_response, UBYTE numServices, CAL_EITSC_SERVICE *p_service_list);
static STATUS RetrieveInbandScheduleResp(CAL_CMDC_RESPONSE_OBJECT * responseObject, CAL_EITSC_SERVICE *service_list);
static ULONG RetrieveInbandSchedule(CAL_CMDC_RESPONSE_OBJECT * responseObject, ULONG numEvents, CAL_EVENT_INFO *p_service_events_info ) ;
static STATUS SetCmdcServiceID(MEMORY_OBJECT *cmdc_service_id, CAL_CMDC_RESPONSE_OBJECT *current_response);
static void CopySynopsis(CAL_SYNOPSIS_PARAMS *cal_synopsis_params);
static STATUS CopyEventsToServiceList(ULONG numEventsCopied, UBYTE *eventsBuffer, CAL_EITSC_SERVICE *service_list);
static void RetrieveEventProperties(CAL_EVENT_INFO *serviceEventsInfo, CAL_CMDC_RESPONSE_OBJECT *currentResponse);
static void UpdateInbandAcqFailureStatus(CAL_EIT_STATUS eit_status);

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
        (void)Cal_SystemStringGetBytesPrefEncoding(strHandle_title,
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
        (void)Cal_SystemStringGetBytesPrefEncoding(strHandle_synopsis,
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
        (void)Cal_SystemStringGetBytesPrefEncoding(strHandle_longSynopsis,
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
    CAL_EITSC_SERVICE service_list[CAL_MAX_EITSC_SERVICE_REQUESTS] = {{0}};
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
        numServicesCopied = RetrieveServiceInbandSchedule(current_response, numResultElems, &service_list[0]) ;
    }

    ProcessInbandSchResp(&service_list[0], numServicesCopied);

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
void HandleInbandAcquisitionFailure(CAL_EIT_STATUS eit_status)
{
    UpdateInbandAcqFailureStatus(eit_status);

    CheckAndScheduleServiceEitsc();
}

/****************************************************************************
*
*  Function Name    :   HandleRecoverableInbandAcquisitionFailure
*  Description      :   Retries to schedule EITSC for service in case of 
*                       server busy error
*  Parameters       :   CAL_EIT_STATUS eit_status
*  Returns          :   None
*
*****************************************************************************/
void HandleRecoverableInbandAcquisitionFailure(CAL_EIT_STATUS eit_status)
{   
    UpdateInbandAcqFailureStatus(eit_status);

    RetryScheduleServiceEitscOnFailure();
}

/********************************************************************************
*
*  Function Name    :   UpdateInbandAcqFailureStatus
*  Description      :   Updates the state of the existing Service whose EIT acquisition is in Progress
*  Parameters       :
*  Returns          :   void
*
********************************************************************************/
/*ULive01715122*/
static void UpdateInbandAcqFailureStatus(CAL_EIT_STATUS eit_status)
{
    ULONG num_services = 0;
    ULONG serv_indx =0;
    UBYTE err = OS_TIMEOUT;

    /*ULive01728230*/
    EVENT_LIST_SEM_PEND(err);

    if (OS_NO_ERR == err)
    {
        num_services = Eitsc_GetNumServices();

        for(serv_indx = 0; serv_indx < num_services; serv_indx++)
        {
            if (IsEitscScheduleInProgress(serv_indx))
            {
                UpdateFailureStatus(serv_indx, eit_status);
                break;
            }
        }

        EVENT_LIST_SEM_POST();
    }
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
            retStatus |= SetCmdcServiceID(&cmdc_service_id, current_response) ;

            /* Get service reference from cmdc service id */
            retStatus |= MapCmdcServiceIdToServiceRef(&cmdc_service_id, &p_service_list->service_ref);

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
    CAL_EVENT_INFO service_events_info[OOB_MAX_GRID_EVENTS];
    ULONG events_copied = 0;

    memset(service_events_info,0,sizeof(CAL_EVENT_INFO));
    cmdcApiStatus = CMDC_API_Get_PropertyCount( current_response->object_handle,
                                                CMDC_API_PROPERTY_SERVICE_OBJECT_CONTENT,
                                                &numResultElems);

    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE);

    if(retStatus == OK && numResultElems > 0)
    {
        service_list->num_of_events = LimitEventCount(OOB_MAX_GRID_EVENTS, numResultElems) ;

        (void)memset((void*)&service_events_info[0], 0, OOB_MAX_GRID_EVENTS * sizeof(CAL_EVENT_INFO));

        events_copied = RetrieveInbandSchedule(current_response, service_list->num_of_events, &service_events_info[0]) ;

        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"RetrieveInbandScheduleResp","Num Of Events Retrieved %d",events_copied));

        retStatus = CopyEventsToServiceList(events_copied,
                                                (UBYTE*)&service_events_info[0],
                                                service_list) ;
    }

    return retStatus ;
}


/****************************************************************************
*
*  Function Name    :   CopyEventsToServiceList
*  Description      :   Copy events to service list
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
static STATUS CopyEventsToServiceList(ULONG numEventsCopied, UBYTE *eventsBuffer, CAL_EITSC_SERVICE *service_list)
{
    STATUS retStatus = NOT_OK;

    if(0 < numEventsCopied)
    {
        /* Copy eit service to buffer */
        ResetMemoryObject(&service_list->mem_block_log);

        CopyDataToBuffer(&service_list->mem_block_log, eventsBuffer, (numEventsCopied * sizeof(CAL_EVENT_INFO)));

        if( service_list->mem_block_log.ptr != NULL)
        {
            retStatus = OK ;
        }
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
static ULONG RetrieveInbandSchedule(CAL_CMDC_RESPONSE_OBJECT * current_response, ULONG numEvents, CAL_EVENT_INFO *p_service_events_info )
{
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;
    STATUS retStatus = NOT_OK;
    uint32_t numResultElems = 1;
    ULONG eventIndex = 0;
    ULONG eventsCopied = 0;
    CAL_CMDC_RESPONSE_OBJECT subObject = {0};

    for(eventIndex = 0; eventIndex < numEvents; eventIndex++)
    {
        cmdcApiStatus = CMDC_API_Get_PropertyObject(current_response->object_handle,
                                                        CMDC_API_PROPERTY_SERVICE_OBJECT_CONTENT,
                                                        eventIndex,
                                                        &numResultElems,
                                                        &subObject.object_handle); //will hold handle for content object

        GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE);
        if(retStatus == OK && numResultElems > 0)
        {
            RetrieveEventProperties(p_service_events_info, &subObject) ;
            eventsCopied++ ;
            p_service_events_info++ ;
        }

        numResultElems = 1;
    }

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
			serviceEventsInfo->record_replay_access_info|=0x40;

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
			serviceEventsInfo->record_replay_access_info|=0x10;

			CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "CAL_Inband_RESPONSE_CatchupAvailable", "catchup avail 0x%x", value));


		}


}




