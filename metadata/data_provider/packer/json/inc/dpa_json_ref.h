/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : DataProvider
*  Task/Module Name    :
*  File Name           : dpa_json_ref.h
*  Author              : Vamsi Uppu
*
*  Description         : This file provides the common interfaces required
*                        to the external module
*
******************************************************************************/
#ifndef DPA_JSON_REF_H_
#define DPA_JSON_REF_H_

/******************************************************************************
###############################################################################
#                             Defines                                         #
###############################################################################
******************************************************************************/
#define CONTENT_INSTANCES_PATH                     "/contentInstances/%s"
#define CONTENT_INSTANCES_DVB_HEX_PATH             "dvb://%hx.%hx.%hx;%hx%s"
#define CONTENT_INSTANCES_DVB_DEC_PATH             "dvb://%hu.%hu.%hu;%hu"
#define CHANNEL_ID_DVB_HEX_PATH                    "dvb://%hx.%hx.%hx%s"
#define REF_DVB_PREFIX                             "dvb://"
#define REF_DVB_PREFIX_LEN                         (6)
#define REF_PEL_PREFIX                             "PEL:"
#define REF_PED_PREFIX                             "PED:"
#define REF_PEL_PREFIX_LEN                         (4)
#define MAX_NUM_OF_DVB_TRIPLET_FIELDS              (3)
#define MAX_NUM_OF_DVB_QUADRUPLICATE_FIELDS        (4)
#define CHANNEL_INSTANCE_PATH                      "/channels/%s"
#define PLANNER_TABLE_NAME              " PLANNER"
#define TRANS_TABLE_NAME                " TRANSCODE"
#define SIGNUP_TABLE_NAME               " SIGNUP"
#define REF_PVR_PREFIX								"pvr://"
#define MAX_EPG_INFO_BITS_LENGTH            (4)

#define LEFT_JOIN_DB                  " LEFT JOIN "
#define SQL_ON                        " ON "
#define SQL_IN                        " IN "
#define SIGNUP_HANDLE_EQUAL_AUTO_ID   "(%s = %s)",\
            ( const char*)PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_SIGNUP_HDL_ID), \
            ( const char*)PVRDB_SIGNUP_PROPERTY_NAME(EMD_SIGNUP_PROP_AUTO_ID)

/******************************************************************************
###############################################################################
#                               Enumerations Section.                         #
###############################################################################
******************************************************************************/
typedef enum _PPM_PLANNER_DB_FIELD_INDEX_
{
    DB_FIELD_INDEX_BOOKING_TYPE, /* Don't change the order here, as this is required to identify whether it is event or season booking */
    DB_FIELD_INDEX_SERIES_ID,
    DB_FIELD_INDEX_SIGNUP_HDL_ID,
    DB_FIELD_INDEX_PRG_ID,
    DB_FIELD_INDEX_EVF_REF,
    DB_FIELD_INDEX_INSTANCE_ID,
    DB_FIELD_INDEX_TITLE,
    DB_FIELD_INDEX_IS_FAILED,
    DB_FIELD_INDEX_RECORD_REASON,
    DB_FIELD_INDEX_RECORD_BOOKING_START_TIME,
    DB_FIELD_INDEX_IS_DOWNLOAD_EVENT,
    DB_FIELD_INDEX_DOWNLOAD_BOOKING_STATUS,
    DB_FIELD_INDEX_RECORD_BOOKING_STATUS,
    DB_FIELD_INDEX_CONTENT_STATUS,
    DB_FIELD_INDEX_STRATEGY_REMIND,
    DB_FIELD_INDEX_STRATEGY_RECORD,
    DB_FIELD_INDEX_REMINDER_SHOWN,
    DB_FIELD_INDEX_IS_MANUAL_RECORD,
    DB_FIELD_INDEX_DURATION,
    DB_FIELD_INDEX_EVENT_START_TIME,

    DB_FIELD_INDEX_LAST_VALUE
} PPM_PLANNER_DB_FIELD_INDEX;

typedef enum _PPM_PLANNER_EX_DB_FIELD_INDEX_
{
    EX_DB_FIELD_INDEX_RECORD_BOOKING_STATUS, /* Don't change the order here*/
    EX_DB_FIELD_INDEX_STRATEGY_RECORD,
    EX_DB_FIELD_INDEX_MANUAL_RECORD,
    EX_DB_FIELD_INDEX_IS_DOWNLOAD_EVENT,
    EX_DB_FIELD_INDEX_STRATEGY_REMIND,
    EX_DB_FIELD_INDEX_PDL_DOWNLOAD_STATE,
    EX_DB_FIELD_INDEX_EPG_INFO_BITS,
    EX_DB_FIELD_INDEX_SIGNUP_HANDLE,
    EX_DB_FIELD_INDEX_EVENT_START_TIME,
    EX_DB_FIELD_INDEX_EVENT_DURATION,
    EX_DB_FIELD_INDEX_FAILED_STATUS,
    EX_DB_FIELD_INDEX_SERIES_ID,
/* In the planner DB parsing there is no RB field is available in the existing to know whether that event is with RB or not,
  * so we added this as new field in the existing field list.
  */
    EX_DB_FIELD_INDEX_REVIEW_BUFFER,
    EX_DB_FIELD_INDEX_SHOW_ITEM,
    EX_DB_FIELD_INDEX_LAST_VALUE
} PPM_PLANNER_EX_DB_FIELD_INDEX;

typedef enum _PPM_REMINDER_EX_DB_FIELD_INDEX_
{
    REM_DB_FIELD_INDEX_BOOKING_TYPE, /* Don't change the order here*/
	REM_DB_FIELD_INDEX_STRATEGY_REMIND,
    REM_DB_FIELD_INDEX_EVENT_START_TIME,
    REM_DB_FIELD_INDEX_EVENT_DURATION,
    REM_DB_FIELD_INDEX_FAILED_STATUS,
    REM_DB_FIELD_INDEX_INSTANCE_ID,
    REM_DB_FIELD_INDEX_PRG_ID
} PPM_REMINDER_DB_FIELD_INDEX;


typedef enum _REF_BOOK_REQUEST_TYPE_
{
    REF_BOOK_REQUEST_TYPE_INVALID,

    REF_BOOK_REQUEST_TYPE_CONTENT_INSTANCES,

    REF_BOOK_REQUEST_TYPE_LAST_VALUE
} REF_BOOK_REQUEST_TYPE;


/* Type of Content Instance */
typedef enum _REF_CONTENT_INSTANCES_REQ_TYPE_
{
    REF_CONTENT_INSTANCE_REQ_INVALID_VALUE,

    REF_CONTENT_INSTANCE_REQ_TYPE_SINGLE_LINEAR,
    REF_CONTENT_INSTANCE_REQ_TYPE_SINGLE_BOOKED,
    REF_CONTENT_INSTANCE_REQ_TYPE_SINGLE_LINEAR_CURRENT_EVENT,
    REF_CONTENT_INSTANCE_REQ_TYPE_ALL,
    REF_CONTENT_INSTANCE_REQ_TYPE_GRID,

    REF_CONTENT_INSTANCE_LAST_VALUE,
} REF_CONTENT_INSTANCES_REQ_TYPE;

/* Transcode State field index */
typedef enum _JSON_REF_TRANSCODE_DATA_FIELD_INDEX_
{
    JSON_REF_TRANSCODE_DATA_FIELD_INDEX_TRANS_ERR,
    JSON_REF_TRANSCODE_DATA_FIELD_INDEX_TRANSCODE_STATE,
    JSON_REF_TRANSCODE_DATA_FIELD_INDEX_TRANSCODE_PROFILE,
    JSON_REF_TRANSCODE_DATA_FIELD_INDEX_LAST
} JSON_REF_TRANSCODE_DATA_FIELD_INDEX;

typedef enum _JSON_REF_TYPE_REQ_FAV_OR_LCK_
{
    JSON_REF_REQ_TYPE_UNDEFINED,
    JSON_REF_REQ_TYPE_IS_FAVORITE,
    JSON_REF_REQ_TYPE_IS_LOCKED,

    JSON_REF_REQ_TYPE_LAST
} JSON_REF_REQ_TYPE_FAV_OR_LCK;

/* 9. Query to get count from planner table with provided filters */
typedef enum _DPA_JSON_REF_GET_COUNT_QRY_BIND_INDEX_
{
    DPA_JSON_REF_GET_COUNT_QRY_BIND_IDX_SRSID = 1,
    DPA_JSON_REF_GET_COUNT_QRY_BIND_IDX_FAILED,
    DPA_JSON_REF_GET_COUNT_QRY_BIND_IDX_REC_STATUS_1,
    DPA_JSON_REF_GET_COUNT_QRY_BIND_IDX_REC_STATUS_2,
    DPA_JSON_REF_GET_COUNT_QRY_BIND_IDX_REC_STATUS_3,
    DPA_JSON_REF_GET_COUNT_QRY_BIND_IDX_REC_STATUS_4,
    DPA_JSON_REF_GET_COUNT_QRY_BIND_IDX_REC_STATUS_5,
    DPA_JSON_REF_GET_COUNT_QRY_BIND_IDX_REC_STATUS_6,

    /* Add new fields above this line */
    DPA_JSON_REF_GET_COUNT_QRY_BIND_INDEX_INDEX_LAST
} DPA_JSON_REF_GET_COUNT_QRY_BIND_INDEX;

/******************************************************************************
###############################################################################
#                               Structure Section.                            #
###############################################################################
******************************************************************************/
/*!
 *  \brief Request parameters for making the HTTP request with the Data Provider
 */
typedef struct _DPA_JSON_REF_PLANNER_INFO_
{
    VWS_JSON_Context_t *json_resp;      /* Out param */
    UBYTE *content_instance_id;         /* Out Param */
    UBYTE *booking_id;                  /* Out Param */
    UBYTE *instance_id;                 /* in param */
    ULONG prg_id;                       /* in param */
    ULONG signup_handle_id;             /* in param */
    USHORT content_available;           /* in out param */
    USHORT strategy_remind;             /* out param */
    BOOLEAN is_download;                /* out param */
    DBP_BOOKING_STATUS  booking_status; /* out param */
    BOOLEAN is_show_item;                  /*in param */
    BOOLEAN is_not_deleted;             /*in param */
    ULONG signup_handle;                /* out param */
    UBYTE *series_identifier;           /* Out Param */
    REF_BOOK_REQUEST_TYPE req_type;     /*in param */
    ULONG evt_start_time;                /* out param */
    ULONG evt_duration;                /* out param */
    BOOLEAN is_failed;                /* out param */
    uint32_t series_id;                 /* out param */
    BOOLEAN is_rb_event;		/* out param - To check whether that particular event is belongs to RB or not */
    UBYTE epg_info_bits[MAX_EPG_INFO_BITS_LENGTH];             /* out param */
} DPA_JSON_REF_PLANNER_INFO;

/* Struct used for validation & response during bookings */
typedef struct _DPA_JSON_REF_SIGNUP_INFO_
{
    VWS_JSON_Context_t *json_resp;      /* Out param */
    USHORT content_available;           /* in out param */
    ULONG signup_handle;                /* in param */
    ULONG series_id;                    /* in param */
} DPA_JSON_REF_SIGNUP_INFO;

typedef struct _DPA_JSON_REF_GET_COUNT_FILTER_PARAMS_
{
    USHORT              srs_id;
    BOOLEAN             is_failed;
    USHORT              record_status[DBP_BOOKING_STATUS_LAST];
} DPA_JSON_REF_GET_COUNT_FILTER_PARAMS;

typedef struct _DPA_JSON_REF_PLANNER_REC_STATE_
{
    ULONG                   prg_id;             /* in param */
    DBP_BOOKING_STATUS      booking_status;     /* Out Param */
} DPA_JSON_REF_PLANNER_REC_STATE;

/*!
 *  \brief Request parameters for making the Transcode data with the Data Provider
 */
typedef struct _DPA_JSON_REF_TRANSCODE_DATA_FIELD_
{
    ULONG trans_err;
    ULONG trans_state;
    ULONG trans_profile;
} DPA_JSON_REF_TRANSCODE_DATA_FIELD;

#ifdef ENABLE_SYNC_AND_GO
/*!
 *  \brief Request parameters for making the HTTP request with the Data Provider
 */
typedef struct _DPA_JSON_REF_TRANSCODE_PLANNER_INFO_
{
    VWS_JSON_Context_t *json_resp;  /* Out param */
    ULONG transcode_id;                   /* in param */
} DPA_JSON_REF_TRANSCODE_PLANNER_INFO;

#endif

typedef struct _REF_CONTENT_INSTANCE_REQ_PARAMS_
{
    VWS_JSON_Context_t *json_resp;
    UBYTE *content_instance_identifier;
    UBYTE *path;
    USHORT path_length;
    ULONG  start_date_time;
    ULONG  duration;
    void   *stmt_handle;
    USHORT event_seg_num;
} REF_CONTENT_INSTANCE_REQ_PARAMS;

typedef struct _REF_CONTENT_INSTANCE_REQ_INFO_
{
    UBYTE content_instance[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];
    UBYTE booking_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];
    UBYTE channel_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];
    REF_CONTENT_INSTANCES_REQ_TYPE req_type;
    USHORT content_available;
    REF_CONTENT_INSTANCE_REQ_PARAMS *params;
} REF_CONTENT_INSTANCE_REQ_INFO;

typedef struct _DPA_JSON_REF_SERVICE_INFO_
{
    unsigned long long triplet;     /* In param */
    VWS_JSON_Context_t *json_resp;  /* Out param */
} DPA_JSON_REF_SERVICE_INFO;

/******************************************************************************
###############################################################################
#                               Function prototypes.                          #
###############################################################################
******************************************************************************/

/*****************************************************************************
* Function Name : DPA_JSON_REF_Planner_GetInfo()
* Description   :  Gets the PPS Info as a JSON response
* Returns       : success/failure
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_Planner_GetInfo(
                                DPA_JSON_REF_PLANNER_INFO *planner_info);
/*****************************************************************************
* Function Name : DPA_JSON_REF_GetDBTypeFromInstanceID()
* Description   : Gets the DB type based on instance id requested and also
*                 validates it by checking if its present in DB or not
* Returns       : success/failure
*****************************************************************************/

SYSTEM_STATUS DPA_JSON_REF_GetDBTypeFromInstanceID(
                                ULONG instance_id, SHORT *db_type);
#ifdef ENABLE_SYNC_AND_GO
/*****************************************************************************
* Function Name : DPA_JSON_REF_Transcode_Planner_GetInfo()
* Description   :  Gets the transcodebooking schema values and list as a JSON response
* Returns       : success/failure
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_Transcode_Planner_GetInfo(DPA_JSON_REF_TRANSCODE_PLANNER_INFO *planner_info);

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT

/*****************************************************************************
* Function Name : DPA_JSON_REF_GetSeriesTranscodeInfo()
* Description   :  Gets the series transcodebooking schema values and list as a JSON response
* Returns       : success/failure
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_GetSeriesTranscodeInfo(
                            DPA_JSON_REF_TRANSCODE_PLANNER_INFO *planner_info);
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */

/*****************************************************************************
* Function Name : DPA_JSON_REF_GetTranscodeStateFromTranscodeID()
* Description   :  Gets the transcodebooking status for a transcode booking
* Returns       : success/failure
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_GetTranscodeStateFromTranscodeID(ULONG transcode_id, ULONG *transcode_status);

/*****************************************************************************
* Function Name : DPA_JSON_REF_GetTranscodeProfileFromInstanceID()
* Description   :  Gets the transcodebooking Pofile if from program id
* Returns       : success/failure
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_GetTranscodeProfileFromInstanceID(ULONG instance_id, ULONG *profile_id);
#endif

/*****************************************************************************
* Function Name : DPA_JSON_REF_GetContentInstancesEx
* Description   : forms an {instance_base.schema} payload based on the instance
*                 id.
*                ex: 1> dvb://00AB.0001.0002;0003
*                    2> PEL:PVR://64
*
* Parameters    : ci_request_params : content instance path and json context
*                 are mandatory params. path = 'CONTENT_INSTANCES_PATH'
* Returns       : DP_API_STATUS_OK for a successful call.
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_GetContentInstancesEx(
                        REF_CONTENT_INSTANCE_REQ_PARAMS *ci_request_params);

/*****************************************************************************
* Function Name     : DPA_JSON_REF_Planner_GetRecordState()
* Description          : Get record state of a programme
* Returns               : success/failure
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_Planner_GetRecordState(DPA_JSON_REF_PLANNER_REC_STATE *rec_state);

/*****************************************************************************
* Function Name : DPA_JSON_REF_ServiceGetInfo()
* Description   : Get service information
* Returns       : SYSTEM_STATUS
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_ServiceGetInfo(DPA_JSON_REF_SERVICE_INFO *service_info);

/*****************************************************************************
* Function Name : DPA_JSON_REF_Planner_GetInfoForValidation()
* Description   : Get planner information
* Returns       : SYSTEM_STATUS
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_Planner_GetInfoForValidation(
                                      DPA_JSON_REF_PLANNER_INFO *planner_info);

/*****************************************************************************
* Function Name : DPA_JSON_REF_Signup_GetInfoForValidation()
* Description   : Get signup information
* Returns       : SYSTEM_STATUS
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_Signup_GetInfoForValidation(
                                      DPA_JSON_REF_SIGNUP_INFO *signup_info);

#ifdef ENABLE_IBSI_SUPPORT

/*****************************************************************************
* Function Name : DPA_JSON_REF_IBSI_IsFavORLck()
* Description   : Get favorite status
* Returns       : SYSTEM_STATUS
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_IBSI_IsFavORLck(JSON_REF_REQ_TYPE_FAV_OR_LCK req_type,
    ULONG lcn);

#else

/*****************************************************************************
* Function Name : DPA_JSON_REF_IsFavORLck()
* Description   : Get favorite status
* Returns       : SYSTEM_STATUS
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_IsFavORLck(JSON_REF_REQ_TYPE_FAV_OR_LCK req_type,
    ULONG lcn);

#endif /* ENABLE_IBSI_SUPPORT */

/*****************************************************************************
* Function Name : DPA_JSON_REF_Reminder_GetInfo()
* Description   :  Gets the PPS Info as a JSON response
* Returns       : success/failure
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_Reminder_GetInfo(
                                DPA_JSON_REF_PLANNER_INFO *planner_info);

/*****************************************************************************
* Function Name : DPA_JSON_REF_Reminder_GetInfoForValidation()
* Description   : Get reminder information
* Returns       : SYSTEM_STATUS
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_Reminder_GetInfoForValidation(
                                      DPA_JSON_REF_PLANNER_INFO *planner_info);


/*****************************************************************************
* Function Name : DPA_JSON_REF_Planner_GetEventCount()
* Description   : Gets the episode count from planner with different input
*                 filter params
* Returns       : success/failure
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_Planner_GetEventCount(
                            DPA_JSON_REF_GET_COUNT_FILTER_PARAMS *filter_params,
                            USHORT *episode_count);
#endif /* !DPA_JSON_REF_H_ */

