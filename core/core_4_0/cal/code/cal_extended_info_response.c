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
*  File Name        :
*  Author           :  Deepika Kini
*  Originated       : 12/10/2012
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

#include <stdio.h>
#include <string.h>
#include <stdint.h>
/* General includes */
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
#include "coredbg.h"
#include "database.h"
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#include "rtc.h"
#include "sienq.h"
#include "si_nq.h"
#include "oob.h"
#include "cal_sienq.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "mem_obj.h"
#include "crcommon.h"
#include "cal_common.h"
#include "sysutils.h"
/*Intramodule Includes*/
#include "cal_cmdc_common_pb.h"
#include "cal.h"

/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */

typedef void (*cal_extended_info_handler)(CAL_EXTENDED_EVENT_INFO *cal_extended_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object);

static void Extended_Info_Event_synopsis(CAL_EXTENDED_EVENT_INFO *cal_extended_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object);
static void Extended_Info_Event_title(CAL_EXTENDED_EVENT_INFO *cal_extended_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object);
static void Extended_Info_Event_Genre(CAL_EXTENDED_EVENT_INFO *cal_extended_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object);
static void Extended_Info_Event_ParentalRating(CAL_EXTENDED_EVENT_INFO *cal_extended_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object);
static void Extended_Info_Event_Duration(CAL_EXTENDED_EVENT_INFO *cal_extended_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object);
static void RetrieveExtendedInfo(CAL_EXTENDED_EVENT_INFO *cal_extended_event_info, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_resposne_object);
static void Extended_Info_Event_EventId(CAL_EXTENDED_EVENT_INFO *cal_extended_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object);
static void Extended_Info_Event_StartDayTime (CAL_EXTENDED_EVENT_INFO *cal_extended_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object);
static void Extended_Info_Event_UserNibble(CAL_EXTENDED_EVENT_INFO *cal_extended_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object);
static void Extended_Info_Event_SeriesId(CAL_EXTENDED_EVENT_INFO *cal_extended_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object);
static void Extended_Info_Event_SeriesIDExpiry(CAL_EXTENDED_EVENT_INFO *cal_extended_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object);
static void Extended_Info_Event_Material(CAL_EXTENDED_EVENT_INFO *cal_extended_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object);
static void Extended_info_Event_Upid_Material(CAL_EXTENDED_EVENT_INFO *cal_extended_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object);
static void Extended_Info_Event_Upid_Expiry(CAL_EXTENDED_EVENT_INFO *cal_extended_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object);


static cal_extended_info_handler cal_extended_info_response[] ={Extended_Info_Event_synopsis,
                                                                Extended_Info_Event_title,
                                                                Extended_Info_Event_Genre,
                                                                Extended_Info_Event_ParentalRating,
                                                                Extended_Info_Event_Duration,
                                                                Extended_Info_Event_EventId,
                                                                Extended_Info_Event_StartDayTime,
                                                                Extended_Info_Event_UserNibble,
                                                                Extended_Info_Event_SeriesId,
                                                                Extended_Info_Event_SeriesIDExpiry,
                                                                Extended_Info_Event_Material,
                                                                Extended_Info_Event_Upid_Expiry,
                                                                NULL};

/****************************************************************************
*
*  Function Name    :   Extended_Info_Event_synopsis
*  Description      :   Extracts Event Synopsis
*  Parameters       :
*  Returns          :  NONE
*
*****************************************************************************/
static void Extended_Info_Event_synopsis(CAL_EXTENDED_EVENT_INFO *cal_extended_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object)
{
    SYSTEMSTRING_Handle sys_handle = SYSTEMSTRING_NULL_HANDLE;
    uint32_t num_elem = 1;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;


    cmdc_api_status = CMDC_API_Create_PropertyString(cal_cmdc_response_object->object_handle,
                                                     CMDC_API_PROPERTY_CONTENT_S_SYNOPSIS,
                                                     0,
                                                     &num_elem,
                                                     &sys_handle);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if (OK == ret_status)
    {
        (void)memset((void*)cal_extended_event_data->event_synopsis, 0, MAX_SYNOPSIS_LEN);
        /*ULive01908164*/  
        ret_status = Cal_SystemStringGetBytesPrefEncoding(sys_handle, cal_extended_event_data->event_synopsis, MAX_SYNOPSIS_LEN, &cal_extended_event_data->event_synopsis_length);

        if (OK == ret_status)
        {
            CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "Extended_Info_Event_synopsis", "Event Synopsis is [%s]", cal_extended_event_data->event_synopsis));
        }

        Cal_SystemStringDestroy(sys_handle);
    }
}

/****************************************************************************
*
*  Function Name    :   Extended_Info_Event_title
*  Description      :   Extracts Title
*  Parameters       :
*  Returns          :  NONE
*
*****************************************************************************/
static void Extended_Info_Event_title(CAL_EXTENDED_EVENT_INFO *cal_extended_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    uint32_t num_elem = 1;
    SYSTEMSTRING_Handle sys_handle = SYSTEMSTRING_NULL_HANDLE;


    cmdc_api_status = CMDC_API_Create_PropertyString(cal_cmdc_response_object->object_handle,
                                                    CMDC_API_PROPERTY_CONTENT_S_TITLE,
                                                    0,
                                                    &num_elem,
                                                    &sys_handle);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if (OK == ret_status)
    {
        (void)memset((void*)cal_extended_event_data->event_title, 0, MAX_TITLE_LEN);
        /*ULive01908164*/   
        ret_status = Cal_SystemStringGetBytesPrefEncoding(sys_handle, cal_extended_event_data->event_title, MAX_TITLE_LEN, &cal_extended_event_data->event_title_length);

        if (OK == ret_status)
        {
            CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "Extended_Info_Event_title", "Event Title is [%s]", cal_extended_event_data->event_title));
        }
        Cal_SystemStringDestroy(sys_handle);
    }
}

/****************************************************************************
*
*  Function Name    :   Extended_Info_Event_Genre
*  Description      :   Extract Genre
*  Parameters       :
*  Returns          :  NONE
*
*****************************************************************************/
static void Extended_Info_Event_Genre(CAL_EXTENDED_EVENT_INFO *cal_extended_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    uint32_t num_elem = 1;
    SYSTEMSTRING_Handle sys_handle = SYSTEMSTRING_NULL_HANDLE;

    cmdc_api_status = CMDC_API_Create_PropertyString(cal_cmdc_response_object->object_handle,
                                                    CMDC_API_PROPERTY_CONTENT_S_GENRE,
                                                    0,
                                                    &num_elem,
                                                    &sys_handle);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if (OK == ret_status)
    {
        cal_extended_event_data->event_genre = Cal_SystemStringGetEventGenre(sys_handle);

        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "Extended_Info_Event_Genre", "Event Genre is [%x]", cal_extended_event_data->event_genre));

        Cal_SystemStringDestroy(sys_handle);
    }
}

#if 0
/*This code is not required as of now. Retaining this for future use*/
/****************************************************************************
*
*  Function Name    :   Extended_Info_Event_StarRating
*  Description      :   Extracts Star Rating
*  Parameters       :
*  Returns          :  NONE
*
*****************************************************************************/
static void Extended_Info_Event_StarRating(CAL_EXTENDED_EVENT_INFO *cal_extended_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    uint32_t num_elem = 1;
    uint32_t value;

    cmdc_api_status = CMDC_API_Get_PropertyInt(cal_cmdc_response_object->object_handle,
                                                CMDC_API_PROPERTY_CONTENT_I_STAR_RATING,
                                                0,
                                                &num_elem,
                                                &value);

    GetStatusFromCMDCStatus(cmdc_api_status,&ret_status, INS_FILE_LINE);

    if (OK == ret_status)
    {
        cal_extended_event_data->event_rating = (UBYTE)value;
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "Extended_Info_Event_StarRating", "Star Rating value is [%d]", cal_extended_event_data->event_rating));
    }
}
#endif

/****************************************************************************
*
*  Function Name    :   Extended_Info_Event_ParentalRating
*  Description      :   Extracts Parental rating Object
*  Parameters       :
*  Returns          :  NONE
*
*****************************************************************************/
/*ULive01720135*/
static void Extended_Info_Event_ParentalRating(CAL_EXTENDED_EVENT_INFO *cal_extended_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object)
{
    STATUS retStatus = NOT_OK;
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;
    uint32_t num_elem = 1;
    CAL_CMDC_RESPONSE_OBJECT parental_rating_object = {0};

    cmdcApiStatus = CMDC_API_Get_PropertyObject(cal_cmdc_response_object->object_handle,
                                                CMDC_API_PROPERTY_CONTENT_OBJECT_EXTENDED_PARENTAL_RATING,
                                                0,
                                                &num_elem,
                                                &parental_rating_object.object_handle);

    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE);

    if (OK == retStatus)
    {
         GetParentalRating(&parental_rating_object.object_handle, &cal_extended_event_data->event_rating);

         CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "Extended_Info_Event_ParentalRating", "Rating is [%u]", cal_extended_event_data->event_rating));
    }

}

/****************************************************************************
*
*  Function Name    :   Extended_Info_Event_Duration
*  Description      :   Extracts Duration
*  Parameters       :
*  Returns          :  NONE
*
*****************************************************************************/
static void Extended_Info_Event_Duration(CAL_EXTENDED_EVENT_INFO *cal_extended_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    ULONG duration = 0;


    cmdc_api_status = Get_PropertyInt(cal_cmdc_response_object->object_handle,
                        CMDC_API_PROPERTY_CONTENT_I_DURATION,
                        &duration);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if (OK == ret_status)
    {
        cal_extended_event_data->event_duration = duration/1000;

        if (500 <= duration%1000)
        {
            cal_extended_event_data->event_duration += 1;
        }
        /*ULive01507296*/
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "Extended_Info_Event_Duration", "Duration is [%d]", cal_extended_event_data->event_duration));
    }
}

/****************************************************************************
*
*  Function Name    :   Extended_Info_Event_EventId
*  Description      :   Extracts Event ID
*  Parameters       :
*  Returns          :  NONE
*
*****************************************************************************/
static void Extended_Info_Event_EventId(CAL_EXTENDED_EVENT_INFO *cal_extended_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    ULONG value=0;

    cmdc_api_status = Get_PropertyInt(cal_cmdc_response_object->object_handle,
                                    CMDC_API_PROPERTY_CONTENT_I_DVB_EVENT_ID,
                                    &value);

     GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE) ;

     if (OK == ret_status)
     {
        cal_extended_event_data->event_id = (USHORT)value;
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "Extended_Info_Event_EventId", "Event id is %d", cal_extended_event_data->event_id ));
     }
}

/****************************************************************************
*
*  Function Name    :   Extended_Info_Event_StartDayTime
*  Description      :   Extracts Broadcast Time
*  Parameters       :
*  Returns          :  NONE
*
*****************************************************************************/
static void Extended_Info_Event_StartDayTime (CAL_EXTENDED_EVENT_INFO *cal_extended_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object)
{
    SYSTEMTIME_TIMEDATE systime_startDateTime = 0;
    STATUS retStatus = NOT_OK;
    SYSTEM_STATUS cmdcApiStatus = CMDC_API_STATUS_FAILED;
    NDS_TIME ndsTime = {0};

    cmdcApiStatus = CAL_Get_PropertyTime(cal_cmdc_response_object->object_handle,
                                            CMDC_API_PROPERTY_CONTENT_SYSTIME_BROADCAST_DATETIME,
                                            &systime_startDateTime) ;

    GetStatusFromCMDCStatus(cmdcApiStatus, &retStatus, INS_FILE_LINE) ;
    if( OK == retStatus)
    {
        ConvertTimeStampToNdsTime(systime_startDateTime, &ndsTime) ;
        cal_extended_event_data->event_start_day = ndsTime.mjd ;
        cal_extended_event_data->event_start_time = ndsTime.mutc ;

        PrintDateTime(&ndsTime);
    }
}

static void Extended_Info_Event_SeriesId(CAL_EXTENDED_EVENT_INFO *cal_extended_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    ULONG series_id = 0;

    cmdc_api_status = Get_PropertyInt(cal_cmdc_response_object->object_handle,
                                    CMDC_API_PROPERTY_CONTENT_I_SERIES_ID,
                                    &series_id);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if (ret_status == OK)
    {
        cal_extended_event_data->crid_info.series_id = series_id;

        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "Extended_Info_Event_SeriesId", "Series id [%d]", cal_extended_event_data->crid_info.series_id));
    }
}

static void Extended_Info_Event_SeriesIDExpiry(CAL_EXTENDED_EVENT_INFO *cal_extended_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    SYSTEMTIME_TIMEDATE sys_time = 0;
    uint32_t num_elements = 1;
    NDS_TIME nds_time = {0};

    cmdc_api_status = CMDC_API_Create_PropertyTime(cal_cmdc_response_object->object_handle,
                                                    CMDC_API_PROPERTY_CONTENT_SYSTIME_SERIES_ID_EXPIRY_TIME,
                                                    0,
                                                    &num_elements,
                                                    &sys_time);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if (OK == ret_status)
    {
        ConvertTimeStampToNdsTime((TIME_STAMP) sys_time, &nds_time);

        cal_extended_event_data->crid_info.series_exp_date = nds_time.mjd;

        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,"Extended_Info_Event_SeriesIDExpiry",
                "series_exp_date %u",cal_extended_event_data->crid_info.series_exp_date));

    }
}

static void Extended_Info_Event_Material(CAL_EXTENDED_EVENT_INFO *cal_extended_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    CAL_CMDC_RESPONSE_OBJECT sub_object = {0};
    uint32_t num_elements = 1;

    cmdc_api_status = CMDC_API_Get_PropertyObject(cal_cmdc_response_object->object_handle,
                                                  CMDC_API_PROPERTY_CONTENT_OBJECT_MATERIAL,
                                                  0,
                                                  &num_elements,
                                                  &sub_object.object_handle);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if (OK == ret_status)
    {
        Extended_info_Event_Upid_Material(cal_extended_event_data, &sub_object);
    }
}

static void Extended_info_Event_Upid_Material(CAL_EXTENDED_EVENT_INFO *cal_extended_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    uint32_t num_elem = 1;
    SYSTEMSTRING_Handle sys_string_handle = SYSTEMSTRING_NULL_HANDLE;
    UBYTE upid_buffer[CAL_MAX_UPID_LEN] = {0};
    ULONG actual_len = 0;
    UBYTE *sub_string = NULL;

    cmdc_api_status = CMDC_API_Create_PropertyString(cal_cmdc_response_object->object_handle,
                                                    CMDC_API_PROPERTY_MATERIAL_S_OTHER_IDENTIFIER,
                                                    0,
                                                    &num_elem,
                                                    &sys_string_handle);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if (OK == ret_status)
    {
        Cal_SystemStringGetBytes(sys_string_handle, upid_buffer, CAL_MAX_UPID_LEN, &actual_len);

        sub_string =  (UBYTE*)strstr((const char *)upid_buffer, "~");

        if (sub_string != NULL)
        {
            cal_extended_event_data->crid_info.upid = ConvertAsciiToUnsignedint( sub_string + 1);
        }

        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "Extended_info_Event_Upid_Material ","Upid is [%d]", cal_extended_event_data->crid_info.upid ));

        Cal_SystemStringDestroy(sys_string_handle);
    }
}

static void Extended_Info_Event_Upid_Expiry(CAL_EXTENDED_EVENT_INFO *cal_extended_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    uint32_t num_elem = 1;
    SYSTEMTIME_TIMEDATE sys_time = 0;
    NDS_TIME nds_time = {0};

    cmdc_api_status = CMDC_API_Create_PropertyTime(cal_cmdc_response_object->object_handle,
                                                    CMDC_API_PROPERTY_CONTENT_SYSTIME_ID_EXPIRY_TIME,
                                                    0,
                                                    &num_elem,
                                                    &sys_time);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if (OK == ret_status)
    {
        ConvertTimeStampToNdsTime((TIME_STAMP)sys_time, &nds_time);

        cal_extended_event_data->crid_info.upid_exp_date = nds_time.mjd;

        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "Extended_Info_Event_Upid_Expiry ","Upid Expiry is [%u]", cal_extended_event_data->crid_info.upid_exp_date));

    }

}

/****************************************************************************
*
*  Function Name    :   Extended_Info_Process
*  Description      :   Extracts Content Object
*  Parameters       :
*  Returns          :  NONE
*
*****************************************************************************/
STATUS Extended_Info_Process(CAL_SESSION *cal_session, CAL_CMDC_RESPONSE_OBJECT *response_object)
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
        RetrieveExtendedInfo((CAL_EXTENDED_EVENT_INFO *)(cal_session->cal_info_request.info_req.cmdc_req.get_extended_event_info.memory_obj->ptr),
                               response_object);
    }
    return ret_status;
}

/****************************************************************************
*
*  Function Name    :   RetrieveExtendedInfo
*  Description      :   Visitor chain for retrieving Extended Info
*  Parameters       :
*  Returns          :  NONE
*
*****************************************************************************/
static void RetrieveExtendedInfo(CAL_EXTENDED_EVENT_INFO *cal_extended_event_info, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_resposne_object)
{
    cal_extended_info_handler *info_handler = cal_extended_info_response;

    while (NULL != *info_handler)
    {
        (*info_handler++)(cal_extended_event_info, cal_cmdc_resposne_object);
    }
}

/****************************************************************************
*
*  Function Name : Extended_Info_Event_UserNibble
*  Description   : Extract user nibble
*
*****************************************************************************/
static void Extended_Info_Event_UserNibble(CAL_EXTENDED_EVENT_INFO *cal_extended_event_data, CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    uint32_t num_of_elements = 1;
    SYSTEMSTRING_Handle handle = SYSTEMSTRING_NULL_HANDLE;

    cmdc_api_status = CMDC_API_Create_PropertyString(cal_cmdc_response_object->object_handle,
                                                     CMDC_API_PROPERTY_CONTENT_S_USER_NIBBLES,
                                                     0,
                                                     &num_of_elements,
                                                     &handle);

    GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

    if(OK == ret_status)
    {
        /* cmdc-v2 spec: String (2 characters). Hexadecimal encoding of the user nibbles */
        cal_extended_event_data->event_content = Cal_SystemStringToHex(handle);

        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "Extended_Info_Event_UserNibble", "user_nibble 0x%x", cal_extended_event_data->event_content));

        Cal_SystemStringDestroy(handle);
    }
}

