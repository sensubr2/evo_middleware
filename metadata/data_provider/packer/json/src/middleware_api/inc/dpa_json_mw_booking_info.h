/*****************************************************************************
*  Copyright(c) 2021  : Synamedia Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Synamedia Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Data Provider
*  Task/Module Name    : mhc booking info
*  File Name           : dpa_json_mw_booking_info.h
*  Author              : REF team
*  Description         : getting the booking info from planner database
*
******************************************************************************/

#ifndef _DPA_JSON_MW_BOOKING_INFO_H_
#define _DPA_JSON_MW_BOOKING_INFO_H_

#define JSON_STRING_SERVICE_ID              "serviceId"
#define JSON_STRING_LCN                     "lcn"
#define JSON_STRING_START_TIME              "startTime"

#define JSON_STRING_ID                      "id"
#define JSON_STRING_BOOK_TYPE               "bookingType"
#define JSON_STRING_REC_STATE               "recordingState"
#define JSON_STRING_REC_CONT_STATE          "recordingContentState"

#define JSON_STRING_IS_REMINDER             "isReminder"
#define JSON_STRING_FAILED                  "failed"
#define JSON_STRING_NOT_STARTED             "notStarted"
#define JSON_STRING_IN_PROGRESS             "inProgress"
#define JSON_STRING_ENDED                   "ended"
#define JSON_STRING_SUSPENDED               "suspended"

#define JSON_STRING_EMPTY                   "empty"
#define JSON_STRING_PARTIAL                 "partial"
#define JSON_STRING_COMPLETE                "complete"

#define JSON_STRING_EVENT                   "event"
#define JSON_STRING_SEASON                  "season"
#define JSON_STRING_VOD                     "vod"

#define JSON_STRING_IS_SERIES_BOOKING       "isSeriesBookingExist"

typedef enum _MHC_REQUEST_PARAM_TYPE_
{
    MHC_REQUEST_PARAM_TYPE_SERVICE_ID = 0,
    MHC_REQUEST_PARAM_TYPE_LCN = 1,
    MHC_REQUEST_PARAM_TYPE_INVALID = 255,
} MHC_REQUEST_PARAM_TYPE;

typedef struct _MHC_REQ_PARAMS_
{
    DVB_EVENT_REF event_ref;
    unsigned long long start_time;
    DPA_JSON_REQUEST_PARAMS *request_params;
    VWS_JSON_Context_t *json_resp;
    UBYTE *sql_stmt;
    USHORT channel_id;
    USHORT lcn;
    MHC_REQUEST_PARAM_TYPE param_type;
    BOOLEAN data_available;
    ULONG series_id;
} MHC_REQ_PARAMS;

typedef struct _MW_BOOKINGS_INFO_LIST_
{
    unsigned long long event_start_time;
    unsigned long long service_triplet;
    USHORT service_key;
    USHORT lcn;
    USHORT channel_seq;
    BOOLEAN is_service_data_available;
} MW_BOOKINGS_INFO_LIST;

typedef struct _MW_REQ_BOOKINGS_INFO_LIST_REQ_PARAMS_
{
    DPA_JSON_REQUEST_PARAMS *request_params;
    VWS_JSON_Context_t *json_resp;
    UBYTE *sql_stmt;
    MW_BOOKINGS_INFO_LIST *bookings_info_list;
    MHC_REQUEST_PARAM_TYPE param_type;
    USHORT bookings_list_count;
    BOOLEAN is_data_available;
} MW_REQ_BOOKINGS_INFO_LIST_REQ_PARAMS;

/*****************************************************************************
* Function Name : DPA_JSON_GetBookingInfo()
* Description   : get booking info from planner data base
* Returns       : DP_API_STATUS_NOT_OK/DP_API_STATUS_OK
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_GetBookingInfo(DPA_JSON_REQUEST_PARAMS *request_params);

SYSTEM_STATUS DPA_JSON_MiddlewareApi_GetBookingsInfoList(DPA_JSON_REQUEST_PARAMS *request_params);

void DPA_JSON_FillRecordingState(USHORT rec_state, VWS_JSON_Context_t *json_resp);

void DPA_JSON_AddEventBookingTypeToJSON(USHORT booking_type, USHORT sgn_hdl, MHC_REQ_PARAMS *params);

BOOLEAN DPA_JSON_IsSeriesExists(ULONG series_id);

#endif /* _DPA_JSON_MW_BOOKING_INFO_H_ */
