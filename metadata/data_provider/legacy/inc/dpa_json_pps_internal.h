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
*  Task/Module Name     : DP PPS query
*  File Name                  : dpa_json_pps_internal.h
*  Author                      : Sourav Dutta
*  Originated                 : 12-Jan-2016
*
*  Description               : This file provides the interfaces required by the
*                                    clients to interact with the data provider for planner
*
******************************************************************************/

#ifndef _DPA_JSON_PPS_INTERNAL_H_
#define _DPA_JSON_PPS_INTERNAL_H_

#ifdef __cplusplus
extern  "C"
{
#endif

#include "dp_log.h"
#include "pcdbif.h"
#include "dpp_pvr_api.h"


#define DP_PPS_PCDB_CLIENT_NAME             (DP_COMP_NAME)

#define DP_PPS_MAX_PCDB_UPDATE_SESSIONS     (1U) /*Only one update session is required*/
#define DP_PPS_MAX_PCDB_RETRIEVE_SESSIONS   (1U)

#ifdef MW_SERVICES_CD_MAX_SERVER_SESSIONS   /*MW_SERVICES_CD_MAX_SERVER_SESSIONS >=3*/
#if (MW_SERVICES_CD_MAX_SERVER_SESSIONS<3)
#error - MW_SERVICES_CD_MAX_SERVER_SESSIONS should be >=3
#else
#define DP_PPS_MAX_PCDB_SEARCH_SESSIONS     (MW_SERVICES_CD_MAX_SERVER_SESSIONS - DP_PPS_MAX_PCDB_UPDATE_SESSIONS - DP_PPS_MAX_PCDB_RETRIEVE_SESSIONS)
#endif
#else
#define DP_PPS_MAX_PCDB_SEARCH_SESSIONS     (1U)
#endif

#define MAX_UTF8_STR_LENGTH                 (1024)


#define DP_PPS_COMP_NAME                       "pps"
#define DP_PPS_APPLICABLE_FOR                  "PVR"
/*content type*/
#define DP_PPS_CONTENT_TYPE_REMINDER           "REMINDER"
#define DP_PPS_CONTENT_TYPE_RECORDING          "LINEAR-RECORDING"
#define DP_PPS_CONTENT_TYPE_PDL                "PDL"
#define DP_PPS_CONTENT_TYPE_PUSH               "PUSH"
#define DP_PPS_CONTENT_TYPE_RECURRENCE         "RECURRENCE"
/*content status*/
#define DP_PPS_CONTENT_STATE_BOOKED            "BOOKED"
#define DP_PPS_CONTENT_STATE_RECORDING         "RECORDING"
#define DP_PPS_CONTENT_STATE_RECORDED          "RECORDED"
#define DP_PPS_CONTENT_STATE_DOWNLOADING       "DOWNLOADING"
#define DP_PPS_CONTENT_STATE_DOWNLOADED        "DOWNLOADED"
#define DP_PPS_CONTENT_STATE_FAILED            "FAILED"
#define DP_PPS_CONTENT_STATE_DELETED           "DELETED"
#define DP_PPS_CONTENT_STATE_EXPIRED           "EXPIRED"
#define DP_PPS_CONTENT_STATE_ACTIVE            "ACTIVE"
#define DP_PPS_CONTENT_STATE_SUSPENDED         "SUSPENDED"
/*type of recurrence*/
#define DP_PPS_CONTENT_RECURRENCE_ONCE         "ONCE"
#define DP_PPS_CONTENT_RECURRENCE_NONE         "NONE"
#define DP_PPS_CONTENT_RECURRENCE_SERIES       "SERIES"
#define DP_PPS_CONTENT_RECURRENCE_DAILY        "DAILY"
#define DP_PPS_CONTENT_RECURRENCE_WEEKLY       "WEEKLY"

#define DP_PPS_CONTENT_RECURRENCE_WEEKDAY      "WEEKDAY"
#define DP_PPS_CONTENT_RECURRENCE_WEEKEND      "WEEKEND"
/*type of booking*/
#define DP_PPS_CONTENT_BOOKING_TYPE_TIME       "TIME"
#define DP_PPS_CONTENT_BOOKING_TYPE_EVENT      "EVENT"

/*paged response fields*/
#define DP_PPS_CONTENT_RESULT_FIELD_PREVIOUS_PAGE               "previousPage"
#define DP_PPS_CONTENT_RESULT_FIELD_NEXT_PAGE                   "nextPage"
#define DP_PPS_CONTENT_RESULT_FIELD_START                       "start"
#define DP_PPS_CONTENT_RESULT_FIELD_PAGE_URI_START              "~start="
#define DP_PPS_CONTENT_RESULT_GET_START_VALUE                   "start=%lu"
#define DP_PPS_CONTENT_RESULT_FIELD_TOTAL                       "total"
#define DP_PPS_CONTENT_RESULT_FIELD_PAGE_URI_TOTAL              "~total="
#define DP_PPS_CONTENT_RESULT_GET_TOTAL_VALUE                   "total=%lu"
#define DP_PPS_CONTENT_RESULT_FIELD_LOCATOR                     "locator"
#define DP_PPS_CONTENT_RESULT_FIELD_PAGE_URI_LOCATOR            "~locator="
#define DP_PPS_CONTENT_RESULT_GET_LOCATOR_VALUE                 "locator=%lu"
#define DP_PPS_CONTENT_RESULT_GET_PATH_VALUE                    "/pps/households%s"

#define DP_PPS_CONTENT_RESULT_FIELD_COUNT                       "count"
#define DP_PPS_CONTENT_RESULT_FIELD_BODY                        "body"

#define DP_PPS_CONTENT_RESULT_FIELD_URI                         "uri"

#define DP_PPS_CONTENT_RESULT_FIELD_CREATED                     "created"
#define DP_PPS_CONTENT_RESULT_FIELD_LASTMODIFIED                "lastModified"
#define DP_PPS_CONTENT_RESULT_FIELD_START_TIME                  "startTime"
#define DP_PPS_CONTENT_RESULT_FIELD_BOOKING_START_TIME          "bookingStartTime"
#define DP_PPS_CONTENT_RESULT_FIELD_DURATION                    "duration"
#define DP_PPS_CONTENT_RESULT_FIELD_BOOKING_DURATION            "bookingDuration"

#define DP_PPS_CONTENT_RESULT_FIELD_STATE                       "state"
#define DP_PPS_CONTENT_RESULT_FIELD_TYPE                        "type"
#define DP_PPS_CONTENT_RESULT_FIELD_BOOKING_TYPE                "bookingType"
#define DP_PPS_CONTENT_RESULT_FIELD_RECURRENCE                  "recurrence"

#define DP_PPS_CONTENT_RESULT_FIELD_CHANNELID                   "channelId"
#define DP_PPS_CONTENT_RESULT_FIELD_SCHEDULEINSTANCE            "scheduleInstance"
#define DP_PPS_CONTENT_RESULT_FIELD_SERIESID                    "seriesId"

#define DP_PPS_CONTENT_RESULT_FIELD_KEEP                        "keep"
#define DP_PPS_CONTENT_RESULT_FIELD_PLAYABLE                    "playable"
#define DP_PPS_CONTENT_RESULT_FIELD_SIZE_ON_DISK                "sizeOnDisk"
#define DP_PPS_CONTENT_RESULT_FIELD_VIEWED                      "viewed"
#define DP_PPS_CONTENT_RESULT_FIELD_LAST_POSITION               "lastPosition"

#define DP_PPS_CONTENT_RESULT_FIELD_TITLE                       "title"
#define DP_PPS_CONTENT_RESULT_FIELD_DETAILS                     "content"
#define DP_PPS_CONTENT_RESULT_FIELD_SYNOPSIS                    "synopsis"
#define DP_PPS_CONTENT_RESULT_FIELD_PARENTALRATING              "parentalRating"
#define DP_PPS_CONTENT_RESULT_FIELD_PARENTALRATING_SCHEME       "scheme"
#define DP_PPS_CONTENT_RESULT_FIELD_PARENTALRATING_SCHEME_VALUE "dvb"
#define DP_PPS_CONTENT_RESULT_FIELD_PARENTALRATING_RATING       "rating"
#define DP_PPS_CONTENT_RESULT_FIELD_CHANNEL_NUMBER              "logicalChannelNumber"
#define DP_PPS_CONTENT_RESULT_FIELD_CHANNEL_NAME                "name"
#define DP_PPS_CONTENT_RESULT_FIELD_CHANNEL                     "channel"

#define DP_PPS_CONTENT_RESULT_FIELD_ERROR                       "error"


#define DP_PPS_MAX_ERROR_DESC_LENGTH                    (128U)
/*PPS JSON Rersponse Error Description */
#define DP_PPS_ERROR_DESC_BAD_REQUEST                   "Invalid Parameter"
#define DP_PPS_ERROR_DESC_GENERAL_ERROR                 "Internal Server Error"
#define DP_PPS_ERROR_DESC_MANDATORY_FIELD_MISSING       "Mandatory Parameter Missing"
#define DP_PPS_ERROR_DESC_NOT_SUPPORTED                 "Not Implemented"
#define DP_PPS_ERROR_RESOURCE_DOES_NOT_EXIST            "Resource Does Not Exist"

#define DP_PPS_SUB_ERROR_CODE_STR                       "subErrorCode"
/*PPS error code*/
#define DP_PPS_MAX_ERROR_CODE_LENGTH                    (4U)
#define DP_PPS_ERROR_CODE_00                            "000"
#define DP_PPS_ERROR_CODE_01                            "001"
#define DP_PPS_ERROR_CODE_02                            "002"
#define DP_PPS_ERROR_CODE_03                            "003"
#define DP_PPS_ERROR_CODE_04                            "004"
#define DP_PPS_ERROR_CODE_05                            "005"
#define DP_PPS_ERROR_CODE_06                            "006"

typedef enum _DP_PPS_BOX_MODE_
{
    DP_PPS_BOX_MODE_UNDEF       = 0x00,
    DP_PPS_BOX_MODE_LIVE        = 0x01,
    DP_PPS_BOX_MODE_PVR         = 0x02,
    DP_PPS_BOX_MODE_LAST        = 0xFF
}DP_PPS_BOX_MODE;

typedef struct
{
    PCDB_SESSION_HANDLE update_session_handle;  /*PCDB update session handle*/
}DP_PPS_UPDATE_SESSION_INFO;

typedef struct
{
    PCDB_SESSION_HANDLE retrieve_session_handle;    /*PCDB retrieve session handle*/
}DP_PPS_RETRIEVE_SESSION_INFO;

typedef struct
{
    PCDB_SESSION_HANDLE search_session_handle;  /*PCDB search session handle*/
}DP_PPS_SEARCH_SESSION_INFO;



typedef struct
{
    DP_PPS_UPDATE_SESSION_INFO update_session_info; /*Only one update session is required*/
    DP_PPS_RETRIEVE_SESSION_INFO retrieve_session_info[DP_PPS_MAX_PCDB_RETRIEVE_SESSIONS];
    DP_PPS_SEARCH_SESSION_INFO search_session_info[DP_PPS_MAX_PCDB_SEARCH_SESSIONS];
}DP_PPS_SESSION_INFO;


typedef struct
{
    PCDB_SESSION_HANDLE     ssn_handle;
    DPA_JSON_REQUEST_PARAMS *request_params;
    XPROGRAM_ID             prog_id;
    ULONG                   start_index;
    ULONG                   total;
    UBYTE                   recurrence;
    UBYTE                   download_status;
    UBYTE                   booking_type;
    BOOLEAN                 metadata;
    BOOLEAN                 recurrence_res;
}DP_PPS_USER_DATA_FOR_SEARCH;


/*****************************************************************************
 *  Function Name : GetLocatedCatalogItemInfo
 *****************************************************************************/
 /*!
 *  \brief              get prog info based on prog id
 *
 *  \param[IN]      XPROGRAM_ID prog_id, PCDB_SESSION_HANDLE session_handle
 *
 *  \param[OUT]   DP_PVR_CATALOG_ITEM_DETAILS *catalog_item
 *
 *  \return          DP_API_STATUS_OK - Upon success,
 *                      DP_API_STATUS_NO_DATA - no data for located prog.
 *                      DP_API_STATUS_INTERNAL_SERVER_ERROR - otherwise.
 *
 *****************************************************************************/

SYSTEM_STATUS GetLocatedCatalogItemInfo(
                                            XPROGRAM_ID prog_id,
                                            DP_PVR_CATALOG_ITEM_DETAILS *catalog_item,
                                            PCDB_SESSION_HANDLE session_handle
                                            );

/*****************************************************************************
 *  Function Name : ParseAndExecutePPSGetReq
 *****************************************************************************/
 /*!
 *  \brief              parse and execute planner get request
 *
 *  \param[IN]      DPA_JSON_REQUEST_PARAMS *request_params, PCDB_SESSION_HANDLE session_handle
 *
 *  \param[OUT]   NA
 *
 *  \return          DP_API_STATUS_OK - Upon success,
 *                      DP_API_STATUS_NO_MEMORY - no memory
 *                      DP_API_STATUS_INVALID_PARAMETER - invalid req param
 *                      DP_API_STATUS_INTERNAL_SERVER_ERROR - otherwise.
 *
 *****************************************************************************/


SYSTEM_STATUS ParseAndExecutePPSGetReq(
                                            DPA_JSON_REQUEST_PARAMS *request_params,
                                            PCDB_SESSION_HANDLE session_handle
                                            );

/*****************************************************************************
 *  Function Name : SendPPSPlannerJSONResponse
 *****************************************************************************/
 /*!
 *  \brief              send JSON response of pps planner query
 *
 *  \param[IN]      DP_PPS_USER_DATA_FOR_SEARCH *user_data,ULONG num_results
 *
 *  \param[OUT]   NA
 *
 *  \return          success/fail.
 *
 *****************************************************************************/

SYSTEM_STATUS SendPPSPlannerJSONResponse(
                                            DP_PPS_USER_DATA_FOR_SEARCH *user_data,
                                            ULONG num_results
                                            );
/*****************************************************************************
 *  Function Name : DP_PPS_Session_Release
*******************************************************************************
 *  Release PCDB sessions for PPS
 *
 *  param[in] ssn_handle - session handle for session release
 *
 *  Returns void
 *
 ******************************************************************************/

void DP_PPS_Session_Release(PCDB_SESSION_HANDLE ssn_handle);

/*****************************************************************************
 *  Function Name : DP_PPS_IsZapperMode
*******************************************************************************
 *  To check if Box in Zapper/PVR mode
 *
 *  param[in] void
 *
 *  Returns BOOLEAN
 *
 ******************************************************************************/

BOOLEAN DP_PPS_IsZapperMode(void);



#ifdef __cplusplus
}
#endif

#endif /* _DPA_JSON_PPS_INTERNAL_H_ */

