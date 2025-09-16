/*****************************************************************************
*  Copyright (c) 2013  : CISCO Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : PPSC
*  File Name         : ppsc_encoder.c
*  Author            : Dilip Kumar
*  Originated        : 13/09/2013
*
*  Description       : Implementation of PPSC encoder interfaces.
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

/* Standard includes */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* General includes */
#include "system_common.h"
#include "memman.h"
#include "diag_log.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "systemutil_thread.h"
#include "systemitc_common.h"
#include "systemutil_json.h"
#include "systemutil_dlist.h"
#include "http_api.h"

/* API includes */
#include "ppsc_api.h"
#include "ppsc_int.h"

/* Internal includes */
#include "ppsc_encoder.h"

#define PPSC_MAX_TIME_DATE_STRING_SIZE                  (128)
#define PPSC_INT_MAX_DVB_EVENT_STRING                   (64U)
#define PPSC_INT_MAX_DVB_SERVICE_STRING                 (64U)
#define PPSC_INT_MAX_GENERIC_STRING_LEN                 (64U)
#define PPSC_INT_MAX_TITLE_STRING_LEN                   (64U)
#define PPSC_INT_MAX_UPDATE_REQUEST_DATA_LEN (64U)
#define PPSC_INT_MAX_POSITION_STR_LEN   (64U)
#define PPSC_INT_SECONDS_IN_MIN         (60U)
#define PPSC_INT_MINUTES_IN_HOUR        (60U)

#define PPSC_INT_RECURENCE_JSON_ITEM_NAME               "recurrence"
#define PPSC_INT_CHANNEL_JSON_ITEM_NAME                 "channel"
#define PPSC_INT_DVB_CHANNEL_JSON_ITEM_NAME             "dvbChannel"
#define PPSC_INT_DVB_EVENT_JSON_ITEM_NAME               "dvbEvent"
#define PPSC_INT_SCHEDULE_INSTANCEID_JSON_ITEM_NAME     "scheduleInstanceId"
#define PPSC_INT_RECURENCE_ONCE_STRING                  "NONE"
#define PPSC_INT_RECURENCE_SERIES_STRING                "SERIES"
#define PPSC_INT_RECURENCE_SHOW_STRING                  "SHOW"
#define PPSC_INT_RECURENCE_DAILY_STRING                 "DAILY"
#define PPSC_INT_RECURENCE_WEEKLY_STRING                "WEEKLY"
#define PPSC_INT_RECURENCE_WEEKDAY_STRING               "WEEKDAY"
#define PPSC_INT_RECURENCE_WEEKEND_STRING               "WEEKEND"
#define PPSC_INT_BOOLEAN_TRUE_STRING        "true"
#define PPSC_INT_BOOLEAN_FALSE_STRING        "false"


/* Offset to acesss 'PPSC_LinkEpisodeType_Strings' from 'PPSC_API_LINK_EPISODE_TYPE' values */
#define PPSC_INT_LINK_EPISODE_TYPE_STRING_START_OFFSET (PPSC_API_LINK_EPISODE_TYPE_START + 1)
/* Offset to acesss 'PPSC_LinkChannelType_Strings' from 'PPSC_API_LINK_CHANNEL_TYPE' values */
#define PPSC_INT_LINK_CHANNEL_TYPE_STRING_START_OFFSET (PPSC_API_LINK_CHANNEL_TYPE_START + 1)

typedef enum PPSC_JSON_FIELD_TYPE_
{
    PPSC_JSON_FIELD_TYPE_BOOLEAN,
    PPSC_JSON_FIELD_TYPE_NULL = 2,
    PPSC_JSON_FIELD_TYPE_NUMBER,
    PPSC_JSON_FIELD_TYPE_STRING,
    PPSC_JSON_FIELD_TYPE_ARRAY,
    PPSC_JSON_FIELD_TYPE_OBJECT
}PPSC_JSON_FIELD_TYPE;

typedef PPSC_INT_STATUS (*PPSC_JSON_FIELD_HANDLER)(SYSTEMUTIL_JSON_Item booking_object,
                                PPSC_API_REQUEST_PARAM *p_booking_request, void *p_json_field);

typedef struct _ppsc_json_field_
{
    char* field_name;
    PPSC_API_REQUEST_PARAM_TYPE param_type;
    PPSC_JSON_FIELD_TYPE json_field_type;
    PPSC_JSON_FIELD_HANDLER field_hdlr;
}PPSC_JSON_FIELD;

/*
********************************************************
                    FUNCTION DECLARATIONS
********************************************************
*/

static PPSC_INT_STATUS PPSC_Encoder_CreateStringAndAppend(void *root_object, char* item_name, char* item_val);
static PPSC_INT_STATUS PPSC_Encoder_CreateBoolAndAppend(void *root_object, char* item_name, bool  item_val);
static PPSC_INT_STATUS PPSC_Encoder_CreateUnsignedIntegerAndAppend(void *root_object, char* item_name, uint32_t item_val);

static PPSC_INT_STATUS PPSC_Encoder_JsonPrint(void    *root_object, uint8_t **body);
static PPSC_INT_STATUS PPSC_Encoder_FreeObject(SYSTEMUTIL_JSON_Item object);

static PPSC_INT_STATUS PPSC_EncodePPSContentIdentifier(SYSTEMUTIL_JSON_Item booking_object,
                                                     PPSC_API_REQUEST_PARAM *p_booking_param,
                                                     void *p_json_field);

static PPSC_INT_STATUS PPSC_EncodeDVBEvent(SYSTEMUTIL_JSON_Item booking_object,
                                                  PPSC_API_CONTENT_IDENTIFIER *evnt_content_identifier);

static PPSC_INT_STATUS PPSC_EncodeCheckConflictFlag(SYSTEMUTIL_JSON_Item booking_object,
                                                    PPSC_API_REQUEST_PARAM *p_booking_param,
                                                    void *p_json_field);

static PPSC_INT_STATUS PPSC_EncodeSysTime(SYSTEMUTIL_JSON_Item booking_object,
                                          PPSC_API_REQUEST_PARAM *p_booking_param,
                                          void *p_json_field);

static PPSC_INT_STATUS PPSC_EncodeSysString(SYSTEMUTIL_JSON_Item booking_object,
                                            PPSC_API_REQUEST_PARAM *p_booking_param,
                                            void *p_json_field);

static PPSC_INT_STATUS PPSC_EncodeNumberProperties(SYSTEMUTIL_JSON_Item booking_object, 
                                            PPSC_API_REQUEST_PARAM *p_booking_param,
                                            void *p_json_field);

static PPSC_INT_STATUS PPSC_EncodeBoolean(SYSTEMUTIL_JSON_Item booking_object, 
                                            PPSC_API_REQUEST_PARAM *p_booking_param,
                                            void *p_json_field);

static PPSC_INT_STATUS PPSC_EncodeRecurrenceValue(SYSTEMUTIL_JSON_Item booking_object, 
                                            PPSC_API_REQUEST_PARAM *p_booking_param, 
                                            void *p_json_field);

static PPSC_INT_STATUS PPSC_EncodeLinkEpisodeTypeField(SYSTEMUTIL_JSON_Item booking_object, 
                                            PPSC_API_REQUEST_PARAM *p_booking_param,
                                            void *p_json_field);

static PPSC_INT_STATUS PPSC_EncodeLinkChannelTypeField(SYSTEMUTIL_JSON_Item booking_object, 
                                            PPSC_API_REQUEST_PARAM *p_booking_param,
                                            void *p_json_field);

static PPSC_INT_STATUS PPSC_EncodeContentIdInstanceId(SYSTEMUTIL_JSON_Item booking_object);

static PPSC_INT_STATUS PPSC_EncodeAdditionalBookingParams(SYSTEMUTIL_JSON_Item booking_object,
                                                          PPSC_API_BOOKING_REQUEST *p_booking_request);

static PPSC_INT_STATUS PPSC_EncodeBookingParamsToJsonObject(SYSTEMUTIL_JSON_Item booking_object, 
                                                        PPSC_API_BOOKING_REQUEST *p_booking_request);
    
static PPSC_INT_STATUS PPSC_EncodeAddBookingJsonObject(PPSC_API_BOOKING_REQUEST *p_booking_request,
                                                       uint8_t **pp_json_obj_str);

static PPSC_INT_STATUS PPSC_FrameUpdateRequestStr(PPSC_API_UPDATE_REQUEST *p_update_request,
                                                   uint8_t **pp_text_str);

static PPSC_INT_STATUS PPSC_Encoder_CreateTimeStringForSysTime(SYSTEMTIME_TIMEDATE time_date_val,
                                                               char *time_date_str);

static PPSC_INT_STATUS PPSC_EncodeDVBService(SYSTEMUTIL_JSON_Item booking_object,
                                             PPSC_API_CONTENT_IDENTIFIER *serv_content_identifier);

static void PPSC_Encoder_ConvertSecondsToPositionStr(uint8_t *p_position_str,
                                                     uint32_t position_in_sec);

/* 
  * Map table to encode PPSC request params as JSON object items 
  * Rev1. Modified as per API spec. 'VDSCP-API-006+Videoscape+Open+API_Iteration_48.source'
  */
PPSC_JSON_FIELD PPSC_RequestParams_JSON_schema[] = 
{
    {"startTime",                   PPSC_API_REQUEST_PARAM_TYPE_SYSDTIME_START_TIME,            PPSC_JSON_FIELD_TYPE_STRING,            PPSC_EncodeSysTime},
    {"endTime",                     PPSC_API_REQUEST_PARAM_TYPE_SYSDTIME_END_TIME,              PPSC_JSON_FIELD_TYPE_STRING,            PPSC_EncodeSysTime},
    {"title",                       PPSC_API_REQUEST_PARAM_TYPE_S_TITLE,                        PPSC_JSON_FIELD_TYPE_STRING,            PPSC_EncodeSysString},
    {NULL,                          PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID,              PPSC_JSON_FIELD_TYPE_STRING,            PPSC_EncodePPSContentIdentifier},
    {"pvr",                         PPSC_API_REQUEST_PARAM_TYPE_S_PVR_SOURCE,                   PPSC_JSON_FIELD_TYPE_STRING,            PPSC_EncodeSysString},
    {"checkConflicts",              PPSC_API_REQUEST_PARAM_TYPE_B_IGNORE_CONFLICTS,             PPSC_JSON_FIELD_TYPE_BOOLEAN,           PPSC_EncodeCheckConflictFlag},
    {"keep",                        PPSC_API_REQUEST_PARAM_TYPE_B_KEEP,                         PPSC_JSON_FIELD_TYPE_BOOLEAN,           PPSC_EncodeBoolean},
    {"lock",                        PPSC_API_REQUEST_PARAM_TYPE_B_LOCK,                         PPSC_JSON_FIELD_TYPE_BOOLEAN,           PPSC_EncodeBoolean},
    {"recurrence",                  PPSC_API_REQUEST_PARAM_TYPE_I_RECURRENCE,                   PPSC_JSON_FIELD_TYPE_STRING,            PPSC_EncodeRecurrenceValue},    
    {"startGuardTime",              PPSC_API_REQUEST_PARAM_TYPE_SYSDTIME_START_GUARD_TIME,      PPSC_JSON_FIELD_TYPE_STRING,            PPSC_EncodeSysTime},
    {"endGuardTime",                PPSC_API_REQUEST_PARAM_TYPE_SYSDTIME_END_GUARD_TIME,        PPSC_JSON_FIELD_TYPE_STRING,            PPSC_EncodeSysTime},
    {"autoDeleteDays",              PPSC_API_REQUEST_PARAM_TYPE_I_AUTO_DELETE_DAYS,             PPSC_JSON_FIELD_TYPE_NUMBER,            PPSC_EncodeNumberProperties},
    {"recordingsToKeep",            PPSC_API_REQUEST_PARAM_TYPE_I_NUM_RECORDINGS_TO_KEEP,       PPSC_JSON_FIELD_TYPE_NUMBER,            PPSC_EncodeNumberProperties},
    {"linkEpisodeType",             PPSC_API_REQUEST_PARAM_TYPE_I_LINK_EPISODE_TYPE,            PPSC_JSON_FIELD_TYPE_STRING,            PPSC_EncodeLinkEpisodeTypeField},     
    {"linkChannelType",             PPSC_API_REQUEST_PARAM_TYPE_I_LINK_CHANNEL_TYPE,            PPSC_JSON_FIELD_TYPE_STRING,            PPSC_EncodeLinkChannelTypeField},
    {"user",                        PPSC_API_REQUEST_PARAM_TYPE_S_USER_PROFILE_ID,              PPSC_JSON_FIELD_TYPE_STRING,            PPSC_EncodeSysString},
    {"priority",                    PPSC_API_REQUEST_PARAM_TYPE_I_PRIORITY,                     PPSC_JSON_FIELD_TYPE_NUMBER,            PPSC_EncodeNumberProperties},    
    {"eventStartTime",              PPSC_API_REQUEST_PARAM_TYPE_S_USER_PROFILE_ID,              PPSC_JSON_FIELD_TYPE_STRING,            PPSC_EncodeSysTime},
    {"eventChannel",                PPSC_API_REQUEST_PARAM_TYPE_S_USER_PROFILE_ID,              PPSC_JSON_FIELD_TYPE_STRING,            PPSC_EncodeSysString},
    {"channel",                     PPSC_API_REQUEST_PARAM_TYPE_S_USER_PROFILE_ID,              PPSC_JSON_FIELD_TYPE_STRING,            PPSC_EncodeSysString}
};

static char* const PPSC_LinkEpisodeType_Strings [] = {"ANY", "NEW-EPISODES-ONLY"};
static char* const PPSC_LinkChannelType_Strings [] = {"ALL", "ORIGINAL"};

static uint8_t sched_content_id[SYSTEMLOCATOR_MAX_SIZE_GENERIC_ID+1] = {0};
static uint8_t sched_content_inst_id[SYSTEMLOCATOR_MAX_SIZE_GENERIC_ID+1] = {0};

extern SYSTEMUTIL_CTX_Context g_ppsc_sysutil_context;

/*
********************************************************
                    FUNCTION DEFINITIONS
********************************************************
*/

/******************************************************************************
*
*  Function Name : PPSC_Encoder_CreateStringAndAppend
*
******************************************************************************/
/*!
*  \brief         This function will create JSON string item value and add
*                 string item to JSON Object.
*
*  \param[in]     root_object - JSON object item handle.
*  \param[in]     item_name - Reference to JSON string item name.
*  \param[in]     item_val - Reference to JSON string item value.
*
*  \return        PPSC_INT_STATUS_OK
*
******************************************************************************/
PPSC_INT_STATUS PPSC_Encoder_CreateStringAndAppend(
                                                  void *root_object,
                                                  char* item_name,
                                                  char* item_val)
{
    SYSTEMUTIL_JSON_Item jsonItem = NULL;
    PPSC_INT_STATUS int_status = PPSC_INT_STATUS_OK;

    PPSC_FN_ENTRY("PPSC_Encoder_CreateStringAndAppend");

    jsonItem = SYSTEMUTIL_JSON_Item_CreateString(item_val, g_ppsc_sysutil_context);

    (void)SYSTEMUTIL_JSON_Object_AddItem((SYSTEMUTIL_JSON_Item)root_object,item_name,jsonItem);

    PPSC_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*
*  Function Name : PPSC_Encoder_CreateBoolAndAppend
*
******************************************************************************/
/*!
*  \brief         This function will create JSON bool item value and add
*                 string item to JSON Object.
*
*  \param[in]     root_object - JSON object item handle.
*  \param[in]     item_name - Reference to JSON string item name.
*  \param[in]     item_val - Reference to JSON string item value.
*
*  \return        PPSC_INT_STATUS_OK
*
******************************************************************************/
static PPSC_INT_STATUS PPSC_Encoder_CreateBoolAndAppend(
                                                void  *root_object,
                                                char* item_name,
                                                bool  item_val)
{
    SYSTEMUTIL_JSON_Item    jsonItem = NULL;
    PPSC_INT_STATUS int_status = PPSC_INT_STATUS_OK;

    PPSC_FN_ENTRY("PPSC_Encoder_CreateBoolAndAppend");

    jsonItem = SYSTEMUTIL_JSON_Item_CreateBool(item_val, g_ppsc_sysutil_context);

    (void)SYSTEMUTIL_JSON_Object_AddItem((SYSTEMUTIL_JSON_Item)root_object,item_name,jsonItem);

    PPSC_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*
*  Function Name : PPSC_Encoder_CreateUnsignedIntegerAndAppend
*
******************************************************************************/
/*!
*  \brief         This function will create JSON integer item value and add
*                 number item to JSON Object.
*
*  \param[in]     root_object - JSON object item handle.
*  \param[in]     item_name - Reference to JSON string item name.
*  \param[in]     item_val - Reference to JSON integer item value.
*
*  \return        PPSC_INT_STATUS_OK
*
******************************************************************************/
static PPSC_INT_STATUS PPSC_Encoder_CreateUnsignedIntegerAndAppend(
                                                  void *root_object,
                                                  char* item_name,
                                                  uint32_t item_val)
{
    SYSTEMUTIL_JSON_Item jsonItem = NULL;
    PPSC_INT_STATUS int_status = PPSC_INT_STATUS_OK;

    PPSC_FN_ENTRY("PPSC_Encoder_CreateUnsignedIntegerAndAppend");

    jsonItem = SYSTEMUTIL_JSON_Item_CreateUInt32(item_val, g_ppsc_sysutil_context);

    (void)SYSTEMUTIL_JSON_Object_AddItem((SYSTEMUTIL_JSON_Item)root_object,item_name,jsonItem);

    PPSC_FN_EXIT(int_status);
    return int_status;
}
/******************************************************************************
*
*  Function Name : PPSC_Encoder_JsonPrint
*
******************************************************************************/
/*!
*  \brief         This function will transform JSON object body as string.
*
*  \param[in]     root_object - JSON object item handle.
*  \param[out]    body - Reference to pointer of JSON body string.
*
*  \return        PPSC_INT_STATUS_OK - successful
*                 PPSC_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPSC_INT_STATUS PPSC_Encoder_JsonPrint(
                                      void    *root_object,
                                      uint8_t **body)
{
    PPSC_INT_STATUS int_status = PPSC_INT_STATUS_NOT_OK;

    PPSC_FN_ENTRY("PPSC_Encoder_JsonPrint");

    *body = (uint8_t *)SYSTEMUTIL_JSON_Print((SYSTEMUTIL_JSON_Item)root_object, g_ppsc_sysutil_context);

    if (NULL != *body)
    {
        int_status = PPSC_INT_STATUS_OK;
    }
    else
    {
    }

    PPSC_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*
*  Function Name : PPSC_Encoder_FreeObject
*
******************************************************************************/
/*!
*  \brief         This function will delete JSON object.
*
*  \param[in]     object - JSON object item handle.
*
*  \return        PPSC_INT_STATUS_OK - successful
*                 PPSC_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPSC_INT_STATUS PPSC_Encoder_FreeObject(SYSTEMUTIL_JSON_Item object)
{
    PPSC_INT_STATUS int_status = PPSC_INT_STATUS_NOT_OK;

    PPSC_FN_ENTRY("PPSC_Encoder_FreeObject");

    if (NULL == object)
    {
    }
    else if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_JSON_Item_Delete(object))
    {
    }
    else
    {
        int_status = PPSC_INT_STATUS_OK;
    }

    PPSC_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*
*  Function Name : PPSC_EncodeContentIdInstanceId
*
******************************************************************************/
/*!
*  \brief         This function will create content id and instance id strings.
*                 as schdule instance id string item.
*
*  \param[in]     booking_object - JSON object item handle.
*
*  \return        PPSC_INT_STATUS_OK -successful
*                 PPSC_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPSC_INT_STATUS PPSC_EncodeContentIdInstanceId(SYSTEMUTIL_JSON_Item booking_object)
{
    PPSC_INT_STATUS int_status = PPSC_INT_STATUS_NOT_OK;
    char *sched_instance_id = NULL;

    PPSC_FN_ENTRY("PPSC_EncodeContentIdInstanceId");

    if ((0U != sched_content_id[0]) &&
        (0U != sched_content_inst_id[0]))
    {
        sched_instance_id = (char *)PPSC_MALLOC(2*(SYSTEMLOCATOR_MAX_SIZE_GENERIC_ID+1));

        if (NULL != sched_instance_id)
        {
            sprintf(sched_instance_id, "%s~%s", sched_content_id, sched_content_inst_id);

            int_status = PPSC_Encoder_CreateStringAndAppend(booking_object, PPSC_INT_SCHEDULE_INSTANCEID_JSON_ITEM_NAME, sched_instance_id);

            PPSC_FREE(sched_instance_id);
            sched_instance_id = NULL;
        }
    }

    PPSC_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*
*  Function Name : PPSC_EncodeAdditionalBookingParams
*
******************************************************************************/
/*!
*  \brief         This function will encode additional booking params like
*                 Recurrence.
*
*  \param[in]     booking_object - JSON object item handle.
*  \param[in]     p_booking_request - Reference to Booking request.
*
*  \return        PPSC_INT_STATUS_OK -successful
*                 PPSC_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPSC_INT_STATUS PPSC_EncodeAdditionalBookingParams(SYSTEMUTIL_JSON_Item booking_object, 
    PPSC_API_BOOKING_REQUEST *p_booking_request)
{
    PPSC_INT_STATUS int_status = PPSC_INT_STATUS_OK;

    PPSC_FN_ENTRY("PPSC_EncodeAdditionalBookingParams");

    PPSC_EncodeContentIdInstanceId(booking_object);

    PPSC_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*
*  Function Name : PPSC_EncodeBookingParamsToJsonObject
*
******************************************************************************/
/*!
*  \brief         This function will encode booking params to JSON object.
*
*  \param[in]     booking_object - JSON object item handle.
*  \param[in]     p_booking_request - Reference to Booking request.
*
*  \return        PPSC_INT_STATUS_OK -successful
*                 PPSC_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPSC_INT_STATUS PPSC_EncodeBookingParamsToJsonObject(SYSTEMUTIL_JSON_Item booking_object, 
    PPSC_API_BOOKING_REQUEST *p_booking_request)
{
    PPSC_INT_STATUS int_status = PPSC_INT_STATUS_NOT_OK;
    PPSC_JSON_FIELD *booking_fields = NULL;
    uint32_t l_indx = 0U;
    uint32_t field_indx = 0U;
    uint32_t field_count = 0U;

    PPSC_FN_ENTRY("PPSC_EncodeBookingParamsToJsonObject");

    booking_fields = PPSC_RequestParams_JSON_schema;
    field_count = sizeof(PPSC_RequestParams_JSON_schema)/sizeof(PPSC_JSON_FIELD);

    memset(sched_content_id, 0x0U, SYSTEMLOCATOR_MAX_SIZE_GENERIC_ID+1U);
    memset(sched_content_inst_id, 0x0U, SYSTEMLOCATOR_MAX_SIZE_GENERIC_ID+1U);

    for (l_indx = 0U; l_indx < p_booking_request->no_of_params; l_indx++)
    {
        for (field_indx = 0U; field_indx < field_count;field_indx++)
        {
            if (booking_fields[field_indx].param_type == p_booking_request->booking_params[l_indx].param_type)
            {
                int_status = (booking_fields[field_indx].field_hdlr)(booking_object, &(p_booking_request->booking_params[l_indx]),
                                                                               &booking_fields[field_indx]);
                break;
            }
        }

        if (PPSC_INT_STATUS_OK != int_status)
        {
            break;
        }
    }

    if (PPSC_INT_STATUS_OK == int_status)
    {
        int_status = PPSC_EncodeAdditionalBookingParams(booking_object, p_booking_request);
    }

    PPSC_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*
*  Function Name : PPSC_EncodeAddBookingJsonObject
*
******************************************************************************/
/*!
*  \brief         This function will encode booking request as JSON object.
*
*  \param[in]     p_booking_request - Reference to Booking request.
*  \param[out]    pp_json_obj_str -   Reference to pointer of json object string.
*
*  \return        PPSC_INT_STATUS_OK -successful
*                 PPSC_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPSC_INT_STATUS PPSC_EncodeAddBookingJsonObject(PPSC_API_BOOKING_REQUEST *p_booking_request, uint8_t **pp_json_obj_str)
{
    PPSC_INT_STATUS int_status = PPSC_INT_STATUS_NOT_OK;
    SYSTEMUTIL_JSON_Item json_object = 0;

    PPSC_FN_ENTRY("PPSC_EncodeAddBookingJsonObject");

    /* Create a bare root object (also called top level object) */
    json_object = SYSTEMUTIL_JSON_Item_CreateObject(g_ppsc_sysutil_context);

    int_status = PPSC_EncodeBookingParamsToJsonObject(json_object, p_booking_request);

    if (PPSC_INT_STATUS_OK == int_status)
    {
        int_status = PPSC_Encoder_JsonPrint(json_object, pp_json_obj_str);
    }

    (void)PPSC_Encoder_FreeObject(json_object);

    PPSC_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*
*  Function Name : PPSC_Encoder_CreateTimeStringForSysTime
*
******************************************************************************/
/*!
*  \brief         This function will Convert System time to Time String and
*                 format for the string is defined in PPSC v2 spec.
*
*  \param[in]     booking_object - JSON object item handle.
*  \param[in]     p_booking_request - Reference to Booking request.
*
*  \return        PPSC_INT_STATUS_OK -successful
*                 PPSC_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPSC_INT_STATUS PPSC_Encoder_CreateTimeStringForSysTime(SYSTEMTIME_TIMEDATE time_date_val,
                                                               char *time_date_str)
{
    PPSC_INT_STATUS int_status = PPSC_INT_STATUS_NOT_OK;
    SYSTEM_STATUS systime_status = SYSTEMTIME_STATUS_FAILED;
    SYSTEMTIME_CLOCK_CALENDAR clock_calendar;

    PPSC_FN_ENTRY("PPSC_Encoder_CreateTimeStringForSysTime");

    if ((SYSTEMTIME_TIMEDATE_INVALID != time_date_val)&&(NULL != time_date_str))
    {
        /* Assuming Time provided is in terms of UTC */
        if (SYSTEMTIME_STATUS_OK == (systime_status = SYSTEMTIME_ConvertTimeDateToClockCalendar(time_date_val, &clock_calendar)))
        {
            /* Form string of the format YYYY-MM-DD'T'hh:mm:ss'Z' (e.g. 2012-05-28T14:47:39Z) */
            (void)snprintf(time_date_str, PPSC_MAX_TIME_DATE_STRING_SIZE, "%04u-%02u-%02uT%02u:%02u:%02uZ",
                                                            clock_calendar.year, clock_calendar.month,
                                                            clock_calendar.day, clock_calendar.hour,
                                                            clock_calendar.minute, clock_calendar.second);
            int_status = PPSC_INT_STATUS_OK;
        }
        else
        {
            PPSC_DBG_ERROR(("Failed to convert to Time date -status - 0x%x", systime_status));
        }
    }

    PPSC_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*
*  Function Name : PPSC_EncodeSysTime
*
******************************************************************************/
/*!
*  \brief         This function will encode system time to JSON object after
*                 converting to defined p_booking_param format.
*
*  \param[in]     booking_object - JSON object item handle.
*  \param[in]     p_booking_param - Reference to Booking Param.
*  \param[in]     p_json_field - Reference to JSON field Param.
*
*  \return        PPSC_INT_STATUS_OK - successful
*                 PPSC_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPSC_INT_STATUS PPSC_EncodeSysTime(SYSTEMUTIL_JSON_Item booking_object, PPSC_API_REQUEST_PARAM *p_booking_param,
                                              void *p_json_field)
{
    PPSC_INT_STATUS int_status = PPSC_INT_STATUS_NOT_OK;
    char *time_date_str = NULL;
    SYSTEMTIME_TIMEDATE time_date_val = SYSTEMTIME_TIMEDATE_INVALID;

    PPSC_FN_ENTRY("PPSC_EncodeSysTime");

    if ((NULL != p_booking_param) && (NULL != p_json_field))
    {
        if (PPSC_API_REQUEST_PARAM_TYPE_SYSDTIME_START_TIME == p_booking_param->param_type)
        {
            time_date_val = p_booking_param->param.start_time;
        }
        else if (PPSC_API_REQUEST_PARAM_TYPE_SYSDTIME_END_TIME == p_booking_param->param_type)
        {
            time_date_val = p_booking_param->param.end_time;
        }
        else if (PPSC_API_REQUEST_PARAM_TYPE_SYSDTIME_START_GUARD_TIME == p_booking_param->param_type)
        {
            time_date_val = p_booking_param->param.start_guard_time;
        }
        else if (PPSC_API_REQUEST_PARAM_TYPE_SYSDTIME_END_GUARD_TIME == p_booking_param->param_type)
        {
            time_date_val = p_booking_param->param.end_guard_time;
        }
        
        if (SYSTEMTIME_TIMEDATE_INVALID == time_date_val)
        {
            PPSC_DBG_ERROR(("Invalid Time data value"));
        }
        else if (NULL == (time_date_str = (char *)PPSC_MALLOC(PPSC_MAX_TIME_DATE_STRING_SIZE)))
        {
            PPSC_DBG_ERROR(("Failed to Alloc memory for time date string"));
        }
        else if (PPSC_INT_STATUS_OK != (int_status = PPSC_Encoder_CreateTimeStringForSysTime(time_date_val,
                                                                                             time_date_str)))
        {
            PPSC_DBG_ERROR(("Failed to create Time string"));
        }
        else
        {
            int_status = PPSC_Encoder_CreateStringAndAppend(booking_object, ((PPSC_JSON_FIELD *)p_json_field)->field_name,
                                                            time_date_str);
        }
    }

    if (NULL != time_date_str)
    {
        PPSC_FREE(time_date_str);
    }

    PPSC_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*
*  Function Name : PPSC_EncodeDVBService
*
******************************************************************************/
/*!
*  \brief         This function will encode DVB service reference as Channel
*                 JSON string item.
*
*  \param[in]     booking_object - JSON object item handle.
*  \param[in]     serv_content_identifier - Reference to PPSC content identifier.
*
*  \return        PPSC_INT_STATUS_OK - successful
*                 PPSC_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPSC_INT_STATUS PPSC_EncodeDVBService(SYSTEMUTIL_JSON_Item booking_object, PPSC_API_CONTENT_IDENTIFIER *serv_content_identifier)
{
    PPSC_INT_STATUS int_status = PPSC_INT_STATUS_NOT_OK;
    uint32_t locator_prop[3] = {0};
    char *dvb_service_str = NULL;

    PPSC_FN_ENTRY("PPSC_EncodeDVBService");

    if (NULL != serv_content_identifier)
    {
        if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_GetIntegerProperty(
                                                        serv_content_identifier->identifier.locator,
                                                        SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID, &locator_prop[0]))
        {
        }
        else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_GetIntegerProperty(
                                                        serv_content_identifier->identifier.locator,
                                                        SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID, &locator_prop[1]))
        {
        }
        else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_GetIntegerProperty(
                                                        serv_content_identifier->identifier.locator,
                                                        SYSTEMLOCATOR_PROPID_I_SERVICE_ID, &locator_prop[2]))
        {
        }
        else
        {
            dvb_service_str = (char  *)PPSC_MALLOC(PPSC_INT_MAX_DVB_SERVICE_STRING);
            if (NULL != dvb_service_str)
            {
                sprintf(dvb_service_str,"dvb://%hu.%hu.%hu", locator_prop[0], locator_prop[1], locator_prop[2]);

                int_status = PPSC_Encoder_CreateStringAndAppend(booking_object, PPSC_INT_DVB_CHANNEL_JSON_ITEM_NAME, dvb_service_str);

                PPSC_FREE(dvb_service_str);
                dvb_service_str = NULL;
            }
        }
    }

    PPSC_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*
*  Function Name : PPSC_EncodePPSContentIdentifier
*
******************************************************************************/
/*!
*  \brief         This function will encode PPS Content Identifier JSON string item
*                 to JSON object.
*
*  \param[in]     booking_object - JSON object item handle.
*  \param[in]     p_booking_param - Reference to Booking Param.
*  \param[in]     p_json_field - Reference to JSON field Param.
*
*  \return        PPSC_INT_STATUS_OK - successful
*                 PPSC_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPSC_INT_STATUS PPSC_EncodePPSContentIdentifier(SYSTEMUTIL_JSON_Item booking_object, PPSC_API_REQUEST_PARAM *p_booking_param,
                                              void *p_json_field)
{
    PPSC_INT_STATUS int_status = PPSC_INT_STATUS_NOT_OK;
    uint32_t l_indx = 0U;

    PPSC_FN_ENTRY("PPSC_EncodePPSContentIdentifier");

    if ((NULL != p_booking_param) &&
        (NULL != p_booking_param->param.content_id_list))
    {
        for (l_indx = 0U; l_indx < p_booking_param->param.content_id_list->num_identifiers; l_indx++)
        {
            PPSC_DBG_INFO(("Identifier[%lu] type 0x%x", l_indx, p_booking_param->param.content_id_list->identifier_list[l_indx].identifier_type));

            switch (p_booking_param->param.content_id_list->identifier_list[l_indx].identifier_type)
            {
                case PPSC_API_CONTENT_IDENTIFIER_TYPE_S_CONTENT_ID:
                {
                    if (SYSTEMLOCATOR_STATUS_OK == SYSTEMLOCATOR_GetStringProperty(p_booking_param->param.content_id_list->identifier_list[l_indx].identifier.locator,
                                                                                  SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                                                                  SYSTEMLOCATOR_MAX_SIZE_GENERIC_ID,
                                                                                  sched_content_id))
                    {
                        int_status = PPSC_INT_STATUS_OK;
                    }
                    else
                    {
                        PPSC_DBG_ERROR(("Failed to get content id"));
                    }
                }
                break;

                case PPSC_API_CONTENT_IDENTIFIER_TYPE_S_INSTANCE_ID:
                {
                    if (SYSTEMLOCATOR_STATUS_OK == SYSTEMLOCATOR_GetStringProperty(p_booking_param->param.content_id_list->identifier_list[l_indx].identifier.locator,
                                                                                  SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                                                                  SYSTEMLOCATOR_MAX_SIZE_GENERIC_ID,
                                                                                  sched_content_inst_id))
                    {
                        int_status = PPSC_INT_STATUS_OK;
                    }
                    else
                    {
                        PPSC_DBG_ERROR(("Failed to get content instance id"));
                    }
                }
                break;

                case PPSC_API_CONTENT_IDENTIFIER_TYPE_S_SERVICE_REF:
                {
                    int_status = PPSC_EncodeDVBService(booking_object,
                                                       &(p_booking_param->param.content_id_list->identifier_list[l_indx]));
                }
                break;

                case PPSC_API_CONTENT_IDENTIFIER_TYPE_S_EVENT_REF:
                {
                    int_status = PPSC_EncodeDVBEvent(booking_object,
                                                     &(p_booking_param->param.content_id_list->identifier_list[l_indx]));
                }
                break;

                default:
                    int_status = PPSC_INT_STATUS_NOT_OK;
                break;
            }

            if (PPSC_INT_STATUS_OK != int_status)
            {
                break;
            }
        }
    }

    PPSC_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*
*  Function Name : PPSC_EncodeDVBEvent
*
******************************************************************************/
/*!
*  \brief         This function will encode DVB event reference as DVB Event
*                 JSON string item to JSON object.
*
*  \param[in]     booking_object - JSON object item handle.
*  \param[in]     evnt_content_identifier - Reference to PPSC content identifier.
*
*  \return        PPSC_INT_STATUS_OK - successful
*                 PPSC_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPSC_INT_STATUS PPSC_EncodeDVBEvent(SYSTEMUTIL_JSON_Item booking_object, PPSC_API_CONTENT_IDENTIFIER *evnt_content_identifier)
{
    PPSC_INT_STATUS int_status = PPSC_INT_STATUS_NOT_OK;
    uint32_t locator_prop[4] = {0};
    char *dvb_event_str = NULL;

    PPSC_FN_ENTRY("PPSC_EncodeDVBEvent");

    if (NULL != evnt_content_identifier)
    {
        if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_GetIntegerProperty(
                                                        evnt_content_identifier->identifier.locator,
                                                        SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID, &locator_prop[0]))
        {
            PPSC_DBG_ERROR(("Failed to get Nw id"));
        }
        else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_GetIntegerProperty(
                                                        evnt_content_identifier->identifier.locator,
                                                        SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID, &locator_prop[1]))
        {
            PPSC_DBG_ERROR(("Failed to get TS id"));
        }
        else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_GetIntegerProperty(
                                                        evnt_content_identifier->identifier.locator,
                                                        SYSTEMLOCATOR_PROPID_I_SERVICE_ID, &locator_prop[2]))
        {
            PPSC_DBG_ERROR(("Failed to get Serv id"));
        }
        else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_GetIntegerProperty(
                                                        evnt_content_identifier->identifier.locator,
                                                        SYSTEMLOCATOR_PROPID_I_EVENT_ID, &locator_prop[3]))
        {
            PPSC_DBG_ERROR(("Failed to get Event id"));
        }
        else
        {
            dvb_event_str = (char *)PPSC_MALLOC(PPSC_INT_MAX_DVB_EVENT_STRING);
            if (NULL != dvb_event_str)
            {
            /* Query got changed in PPS server simulator to fetch the data from CMDC server,
               so quadraplet changed to Hex format */
                sprintf(dvb_event_str,"dvb://%04X.%04X.%04X;%04X", locator_prop[0], locator_prop[1],
                                                                    locator_prop[2], locator_prop[3]);

                int_status = PPSC_Encoder_CreateStringAndAppend(booking_object, PPSC_INT_DVB_EVENT_JSON_ITEM_NAME, dvb_event_str);
                PPSC_FREE(dvb_event_str);
                dvb_event_str = NULL;
            }
            else
            {
                PPSC_DBG_ERROR(("Failed to allocate memory"));
            }
        }
    }

    PPSC_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*
*  Function Name : PPSC_EncodeCheckConflictFlag
*
******************************************************************************/
/*!
*  \brief         This function will encode Check conflict flag as JSON bool item
*                 for booking.
*
*  \param[in]     booking_object - JSON object item handle.
*  \param[in]     p_booking_param - Reference to Booking Param.
*  \param[in]     p_json_field - Reference to JSON field Param.
*
*  \return        PPSC_INT_STATUS_OK - successful
*                 PPSC_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPSC_INT_STATUS PPSC_EncodeCheckConflictFlag(SYSTEMUTIL_JSON_Item booking_object, PPSC_API_REQUEST_PARAM *p_booking_param,
                                              void *p_json_field)
{
    PPSC_INT_STATUS int_status = PPSC_INT_STATUS_NOT_OK;
    bool check_conflict_flag = false;

    PPSC_FN_ENTRY("PPSC_EncodeCheckConflictFlag");

    if (NULL != p_booking_param)
    {
         check_conflict_flag = !(p_booking_param->param.ignore_conflicts);
         int_status = PPSC_Encoder_CreateBoolAndAppend(booking_object,((PPSC_JSON_FIELD *)p_json_field)->field_name,
                                                       check_conflict_flag);
    }

    PPSC_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*
*  Function Name : PPSC_EncodeSysString
*
******************************************************************************/
/*!
*  \brief         This function will encode system string as JSON string item
*                 by converting system string to plain string and creating the item
*                 for the string.
*
*  \param[in]     booking_object - JSON object item handle.
*  \param[in]     p_booking_param - Reference to Booking Param.
*  \param[in]     p_json_field - Reference to JSON field Param.
*
*  \return        PPSC_INT_STATUS_OK - successful
*                 PPSC_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPSC_INT_STATUS PPSC_EncodeSysString(SYSTEMUTIL_JSON_Item booking_object, PPSC_API_REQUEST_PARAM *p_booking_param,
                                              void *p_json_field)
{
    uint8_t                 sys_str[PPSC_INT_MAX_GENERIC_STRING_LEN+1] = {0};
    PPSC_INT_STATUS         int_status = PPSC_INT_STATUS_NOT_OK;
    uint32_t                sys_str_len = PPSC_INT_MAX_GENERIC_STRING_LEN;
    SYSTEMSTRING_Handle     sys_str_hdl = SYSTEMSTRING_NULL_HANDLE;

    PPSC_FN_ENTRY("PPSC_EncodeSysString");

    if (NULL != p_booking_param)
    {
        switch (p_booking_param->param_type)
        {
            case PPSC_API_REQUEST_PARAM_TYPE_S_PVR_SOURCE:
                sys_str_hdl = p_booking_param->param.pvr_source;                
                break;

            case PPSC_API_REQUEST_PARAM_TYPE_S_TITLE:
                sys_str_hdl = p_booking_param->param.title;
                break;

            case PPSC_API_REQUEST_PARAM_TYPE_S_EVENTCHANNEL:
                sys_str_hdl = p_booking_param->param.event_channel;
                break;

            case PPSC_API_REQUEST_PARAM_TYPE_S_CHANNEL:
                sys_str_hdl = p_booking_param->param.channel;
                break;

            case PPSC_API_REQUEST_PARAM_TYPE_S_USER_PROFILE_ID:
                sys_str_hdl = p_booking_param->param.user_id;
                break;

            default:
                break;
        }
        
        if (SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_GetByteLength(sys_str_hdl,
                                                                SYSTEMSTRING_ENCODING_UNCHANGED,
                                                                &sys_str_len))
        {
            PPSC_DBG_ERROR(("Failed to get string length"));
        }
        else if (SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_GetBytes(sys_str_hdl,
                                                                SYSTEMSTRING_ENCODING_UNCHANGED,
                                                                sys_str_len,
                                                                &sys_str_len,
                                                                sys_str))
        {
            PPSC_DBG_ERROR(("Failed to get string bytes"));
        }
        else
        {
            sys_str[sys_str_len] = 0;
            int_status = PPSC_Encoder_CreateStringAndAppend(booking_object,
                                                            ((PPSC_JSON_FIELD *)p_json_field)->field_name,
                                                            (char *)sys_str);
        }
    }

    PPSC_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*
*  Function Name : PPSC_EncodeNumberProperties
*
******************************************************************************/
/*!
*  \brief         This function will encode integer values as JSON item
*
*  \param[in]     booking_object - JSON object item handle.
*  \param[in]     p_booking_param - Reference to Booking Param.
*  \param[in]     p_json_field - Reference to JSON field Param.
*
*  \return        PPSC_INT_STATUS_OK - successful
*                 PPSC_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPSC_INT_STATUS PPSC_EncodeNumberProperties(SYSTEMUTIL_JSON_Item booking_object, PPSC_API_REQUEST_PARAM *p_booking_param,
                                              void *p_json_field)
{
    PPSC_INT_STATUS int_status = PPSC_INT_STATUS_NOT_OK;
    uint32_t item_val = 0;

    PPSC_FN_ENTRY("PPSC_EncodeNumberProperties");

    if (NULL != p_booking_param)
    {
        switch (p_booking_param->param_type)
        {
            case PPSC_API_REQUEST_PARAM_TYPE_I_AUTO_DELETE_DAYS:
                item_val = p_booking_param->param.auto_delete_days;                
                break;

            case PPSC_API_REQUEST_PARAM_TYPE_I_NUM_RECORDINGS_TO_KEEP:
                item_val = p_booking_param->param.recordings_to_keep;
                break;

            case PPSC_API_REQUEST_PARAM_TYPE_I_PRIORITY:
                item_val = p_booking_param->param.booking_priority;
                break;

            default:
                break;
        }

        int_status = PPSC_Encoder_CreateUnsignedIntegerAndAppend(booking_object, ((PPSC_JSON_FIELD *)p_json_field)->field_name, 
                                                      item_val);        
    }

    PPSC_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*
*  Function Name : PPSC_EncodeBoolean
*
******************************************************************************/
/*!
*  \brief         This function will encode boolean values as JSON item
*
*  \param[in]     booking_object - JSON object item handle.
*  \param[in]     p_booking_param - Reference to Booking Param.
*  \param[in]     p_json_field - Reference to JSON field Param.
*
*  \return        PPSC_INT_STATUS_OK - successful
*                 PPSC_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPSC_INT_STATUS PPSC_EncodeBoolean(SYSTEMUTIL_JSON_Item booking_object, PPSC_API_REQUEST_PARAM *p_booking_param,
                                              void *p_json_field)
{
    PPSC_INT_STATUS int_status = PPSC_INT_STATUS_NOT_OK;
    bool item_val = 0;

    PPSC_FN_ENTRY("PPSC_EncodeBoolean");
    
    if (NULL != p_booking_param)
    {
        switch (p_booking_param->param_type)
        {
            case PPSC_API_REQUEST_PARAM_TYPE_B_KEEP:
                item_val = p_booking_param->param.keep;
                break;

            case PPSC_API_REQUEST_PARAM_TYPE_B_LOCK:
                item_val = p_booking_param->param.lock;
                break;

            default:
                break;
        }

        int_status = PPSC_Encoder_CreateBoolAndAppend(booking_object,((PPSC_JSON_FIELD *)p_json_field)->field_name,
                                                      item_val);
    }

    PPSC_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*
*  Function Name : PPSC_Encoder_ConvertSecondsToPositionStr
*
******************************************************************************/
/*!
*  \brief         This function will frame Request body for PPS HTTP request.
*
*  \param[in/out] p_position_str - Reference to position string.
*  \param[in]     position_in_sec - Position wrt 0 in seconds.
*
*  \return        None
*
******************************************************************************/
static void PPSC_Encoder_ConvertSecondsToPositionStr(uint8_t *p_position_str, uint32_t position_in_sec)
{
    uint8_t pos_hour = 0;
    uint8_t pos_min = 0;
    uint8_t pos_second = 0;

    if (position_in_sec > 0)
    {
        pos_second = position_in_sec%PPSC_INT_SECONDS_IN_MIN;
        position_in_sec = position_in_sec/PPSC_INT_SECONDS_IN_MIN;

        pos_min = position_in_sec%PPSC_INT_MINUTES_IN_HOUR;

        pos_hour = position_in_sec/PPSC_INT_MINUTES_IN_HOUR;
    }

    snprintf((char *)p_position_str, PPSC_INT_MAX_POSITION_STR_LEN, "%02d:%02d:%02d", pos_hour, pos_min, pos_second);
}

/******************************************************************************
*
*  Function Name : PPSC_EncodeRecurrenceValue
*
******************************************************************************/
/*!
*  \brief         This function will encode recurrence value as JSON string item.
*
*  \param[in]     booking_object - JSON object item handle.
*  \param[in]     p_booking_param - Reference to Booking Param.
*  \param[in]     p_json_field - Reference to JSON field Param.
*
*  \return        PPSC_INT_STATUS_OK - successful
*                 PPSC_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPSC_INT_STATUS PPSC_EncodeRecurrenceValue(SYSTEMUTIL_JSON_Item booking_object, PPSC_API_REQUEST_PARAM *p_booking_param,
                                              void *p_json_field)
{
    PPSC_INT_STATUS int_status = PPSC_INT_STATUS_NOT_OK;
    char *p_recurr_str = NULL;
    PPSC_API_BOOKING_RECURRENCE_TYPE recurrence_type = PPSC_API_BOOKING_RECURRENCE_TYPE_START;
    
    PPSC_FN_ENTRY("PPSC_EncodeRecurrenceValue");

    if (NULL == p_booking_param)
    {
        PPSC_DBG_ERROR(("NULL for recurrence field "));
    }
    else 
    {
        recurrence_type = p_booking_param->param.recurrence_type;
        
        if ((recurrence_type > PPSC_API_BOOKING_RECURRENCE_TYPE_START) &&
            (recurrence_type < PPSC_API_BOOKING_RECURRENCE_TYPE_END))
        {
            switch (recurrence_type)
            {
                case PPSC_API_BOOKING_RECURRENCE_TYPE_ONCE:
                    p_recurr_str = PPSC_INT_RECURENCE_ONCE_STRING;                    
                    break;

                case PPSC_API_BOOKING_RECURRENCE_TYPE_SERIES:
                    p_recurr_str = PPSC_INT_RECURENCE_SERIES_STRING;                    
                    break;

                case PPSC_API_BOOKING_RECURRENCE_TYPE_SHOW:
                    p_recurr_str = PPSC_INT_RECURENCE_SHOW_STRING;                    
                    break;

                case PPSC_API_BOOKING_RECURRENCE_TYPE_WEEKDAY:
                    p_recurr_str = PPSC_INT_RECURENCE_WEEKDAY_STRING;
                    break;
                    
                case PPSC_API_BOOKING_RECURRENCE_TYPE_WEEKEND:
                    p_recurr_str = PPSC_INT_RECURENCE_WEEKEND_STRING;                    
                    break;

                case PPSC_API_BOOKING_RECURRENCE_TYPE_DAILY:
                    p_recurr_str = PPSC_INT_RECURENCE_DAILY_STRING;
                    break;
                    
                case PPSC_API_BOOKING_RECURRENCE_TYPE_WEEKLY:
                    p_recurr_str = PPSC_INT_RECURENCE_WEEKLY_STRING;                    
                    break;
                    
                default:
                    PPSC_DBG_ERROR(("Recurrence type Unhandled "));
                    break;
            }

            if (NULL != p_recurr_str)
            {
                int_status = PPSC_Encoder_CreateStringAndAppend(booking_object, ((PPSC_JSON_FIELD *)p_json_field)->field_name, p_recurr_str);
            }
        }
        else
        {
            PPSC_DBG_ERROR(("Undefined recurrence value "));            
        }        
    }

    PPSC_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*
*  Function Name : PPSC_EncodeLinkEpisodeTypeField
*
******************************************************************************/
/*!
*  \brief         This function will encode 'LinkEpisodeType' value as JSON string item.
*
*  \param[in]     booking_object - JSON object item handle.
*  \param[in]     p_booking_param - Reference to Booking Param.
*  \param[in]     p_json_field - Reference to JSON field Param.
*
*  \return        PPSC_INT_STATUS_OK - successful
*                 PPSC_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPSC_INT_STATUS PPSC_EncodeLinkEpisodeTypeField(SYSTEMUTIL_JSON_Item booking_object, PPSC_API_REQUEST_PARAM *p_booking_param,
                                              void *p_json_field)
{
    PPSC_INT_STATUS int_status = PPSC_INT_STATUS_NOT_OK;
    char *p_link_episode_str = NULL;
    PPSC_API_LINK_EPISODE_TYPE link_episode_type = PPSC_API_LINK_EPISODE_TYPE_START;

    PPSC_FN_ENTRY("PPSC_EncodeLinkEpisodeTypeField");
        
    if (NULL == p_booking_param)
    {
        PPSC_DBG_ERROR(("NULL for Link episode type field "));
    }
    else
    {
        link_episode_type = p_booking_param->param.link_episode_type;

        if ((PPSC_API_LINK_EPISODE_TYPE_START < link_episode_type) &&
            (PPSC_API_LINK_EPISODE_TYPE_END > link_episode_type))
        {
            p_link_episode_str = PPSC_LinkEpisodeType_Strings [(link_episode_type - PPSC_INT_LINK_EPISODE_TYPE_STRING_START_OFFSET)];
                
            if (NULL != p_link_episode_str)
            {
                int_status = PPSC_Encoder_CreateStringAndAppend(booking_object, ((PPSC_JSON_FIELD *)p_json_field)->field_name, p_link_episode_str);
            }                
        }
        else
        {
            PPSC_DBG_ERROR(("Undefined link episode value "));            
        }        
    }

    PPSC_FN_EXIT(int_status);    
    return int_status;
}

/******************************************************************************
*
*  Function Name : PPSC_EncodeLinkChannelTypeField
*
******************************************************************************/
/*!
*  \brief         This function will encode 'LinkChannelType' value as JSON string item.
*
*  \param[in]     booking_object - JSON object item handle.
*  \param[in]     p_booking_param - Reference to Booking Param.
*  \param[in]     p_json_field - Reference to JSON field Param.
*
*  \return        PPSC_INT_STATUS_OK - successful
*                 PPSC_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPSC_INT_STATUS PPSC_EncodeLinkChannelTypeField(SYSTEMUTIL_JSON_Item booking_object, PPSC_API_REQUEST_PARAM *p_booking_param,
                                              void *p_json_field)
{
    PPSC_INT_STATUS int_status = PPSC_INT_STATUS_NOT_OK;
    char *p_link_channel_str = NULL;
    PPSC_API_LINK_CHANNEL_TYPE link_channel_type = PPSC_API_LINK_CHANNEL_TYPE_START;

    PPSC_FN_ENTRY("PPSC_EncodeLinkChannelTypeField");

    if (NULL == p_booking_param)
    {
        PPSC_DBG_ERROR(("NULL for Link episode type field "));
    }
    else
    {
        link_channel_type = p_booking_param->param.link_channel_type;

        if ((PPSC_API_LINK_CHANNEL_TYPE_START < link_channel_type) &&
            (PPSC_API_LINK_CHANNEL_TYPE_END > link_channel_type))
        {
            p_link_channel_str = PPSC_LinkChannelType_Strings [(link_channel_type - PPSC_INT_LINK_CHANNEL_TYPE_STRING_START_OFFSET)];

            if (NULL != p_link_channel_str)
            {
                int_status = PPSC_Encoder_CreateStringAndAppend(booking_object, ((PPSC_JSON_FIELD *)p_json_field)->field_name, p_link_channel_str);
            }
        }
        else
        {
            PPSC_DBG_ERROR(("Undefined link channel value "));
        }
    }

    PPSC_FN_EXIT(int_status);    
    return int_status;
}

/******************************************************************************
*
*  Function Name : PPSC_FrameHTTPRequestBody
*
******************************************************************************/
/*!
*  \brief         This function will frame Request body for PPS HTTP request.
*
*  \param[in]     p_params - Reference to Request parameter.
*  \param[out]    pp_req_obj_str - Reference to pointer of request body string.
*
*  \return        PPSC_INT_STATUS_OK - successful
*                 PPSC_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPSC_INT_STATUS PPSC_FrameHTTPRequestBody(PPSC_INT_REQUEST_PARAMETERS *p_params,
                                          uint8_t **pp_req_obj_str)
{
    PPSC_INT_STATUS int_status = PPSC_INT_STATUS_NOT_OK;

    PPSC_FN_ENTRY("PPSC_FrameHTTPRequestBody");

    if ((NULL != pp_req_obj_str) &&
        (NULL != p_params))
    {
        *pp_req_obj_str = NULL;

        switch (p_params->request_type)
        {
            case PPSC_API_REQUEST_TYPE_ADD_BOOKING:
                int_status = PPSC_EncodeAddBookingJsonObject(p_params->request.booking_request, pp_req_obj_str);
            break;

            case PPSC_API_REQUEST_TYPE_UPDATE_PLANNER_ITEM:
                int_status = PPSC_FrameUpdateRequestStr(p_params->request.update_request, pp_req_obj_str);
            break;

            case PPSC_API_REQUEST_TYPE_DELETE_PLANNER_ITEM:
            case PPSC_API_REQUEST_TYPE_QUERY_PLANNER_ITEMS:
            case PPSC_API_REQUEST_TYPE_GET_PERSONAL_CATALOG_ITEM:
            case PPSC_API_REQUEST_TYPE_GET_PVRS:
                /* Request body not required for delete & Query operations */
                int_status = PPSC_INT_STATUS_OK;
            break;

            default:
            break;
        }

        if ((PPSC_INT_STATUS_OK == int_status) && (NULL != (*pp_req_obj_str)))
        {
            PPSC_DBG_INFO(("req body is [%s]", (*pp_req_obj_str)));
        }
    }

    PPSC_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*
*  Function Name : PPSC_FrameUpdateRequestStr
*
******************************************************************************/
/*!
*  \brief         This function will frame request data string for update request.
*
*  \param[in]     p_update_request - Reference to update request.
*  \param[out]    pp_text_str -   Reference to pointer of text string.
*
*  \return        PPSC_INT_STATUS_OK -successful
*                 PPSC_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPSC_INT_STATUS PPSC_FrameUpdateRequestStr(PPSC_API_UPDATE_REQUEST *p_update_request, uint8_t **pp_text_str)
{
    PPSC_INT_STATUS int_status = PPSC_INT_STATUS_NOT_OK;
    uint8_t *p_req_text_data_str = NULL;
    PPSC_API_REQUEST_PARAM *p_temp_updt_params = NULL;
    uint32_t l_indx = 0U;
    bool is_required_param = true;

    PPSC_FN_ENTRY("PPSC_FrameUpdateRequestStr");

    if ((NULL != p_update_request) &&
        (PPSC_API_UPDATION_TYPE_UPDATE_PROPERTY == p_update_request->update_type) &&
        (NULL != p_update_request->update.update_prop))
    {
        p_req_text_data_str = (uint8_t *)PPSC_MALLOC(PPSC_INT_MAX_UPDATE_REQUEST_DATA_LEN);

        memset(p_req_text_data_str, 0x0, PPSC_INT_MAX_UPDATE_REQUEST_DATA_LEN);

        if (NULL != p_req_text_data_str)
        {
            p_temp_updt_params = p_update_request->update.update_prop->update_param;

            for (l_indx = 0U; l_indx < p_update_request->update.update_prop->num_params; l_indx++)
            {
                is_required_param = true;

                switch (p_temp_updt_params[l_indx].param_type)
                {
                    case PPSC_API_REQUEST_PARAM_TYPE_B_KEEP:
                    case PPSC_API_REQUEST_PARAM_TYPE_B_LOCK:
                    {
                        /* Lock/viewed status flag has same reference to keep flag */
                        if (p_temp_updt_params[l_indx].param.keep)
                        {
                            memcpy(p_req_text_data_str, PPSC_INT_BOOLEAN_TRUE_STRING, strlen(PPSC_INT_BOOLEAN_TRUE_STRING));
                        }
                        else
                        {
                            memcpy(p_req_text_data_str, PPSC_INT_BOOLEAN_FALSE_STRING, strlen(PPSC_INT_BOOLEAN_FALSE_STRING));
                        }
                        int_status = PPSC_INT_STATUS_OK;
                    }
                    break;

                    case PPSC_API_REQUEST_PARAM_TYPE_I_LAST_VIEWED_POSITION:
                    {
                        PPSC_Encoder_ConvertSecondsToPositionStr(p_req_text_data_str,
                                                                 (p_temp_updt_params[l_indx].param.last_viewed_position)/1000);
                        int_status = PPSC_INT_STATUS_OK;
                    }
                    break;

                    default:
                        is_required_param = false;
                    break;
                }

                if (is_required_param)
                {
                    break;
                }
            }

            if (PPSC_INT_STATUS_OK == int_status)
            {
                *pp_text_str = p_req_text_data_str;
            }
            else
            {
                PPSC_FREE(p_req_text_data_str);
            }
        }
    }

    PPSC_FN_EXIT(int_status);
    return(int_status);
}

