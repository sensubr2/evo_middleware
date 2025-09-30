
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
*  Project Name             : Data Provider PPS Query for planner
*  Task/Module Name     : DP PPS query
*  File Name                  : dpa_json_planner.h
*  Author                      : Sourav Dutta
*  Originated                 : 07-MAR-2016
*
*  Description               : This file provides the interfaces required by the
*                                    clients to interact with the data provider for planner
*
******************************************************************************/


#ifndef _DPA_JSON_PPS_PLANNER_H_
#define _DPA_JSON_PPS_PLANNER_H_

#ifdef __cplusplus
extern  "C"
{
#endif

/*default search param values*/
#define DP_PPS_PCDB_MAX_SEARCH_RESULT                   (0xFFFFFFFFU)
#define DP_PPS_PCDB_PARTIAL_SEARCH_THRESHOLD            (0U)
#define DP_PPS_PCDB_SEARCH_TIME_OUT_LIMIT               (6000U)
#define DP_PPS_PCDB_MAX_PARAM_BAGS                      (40U)

/*PPS planner get request string token*/
#define DP_PPS_BACKSLASH_DELIMETER                      '/'
#define DP_PPS_TILDE_DELIMITER                           '~'
#define DP_PPS_MAX_LONG_PARAM_VALUE_LENGTH              (10U)
#define DP_PPS_GENRE_BUFFER_LENGTH                      (16U)


#define DP_PPS_PLANNER_BOOKING_TYPE_STR_REMINDER            "reminders"
#define DP_PPS_PLANNER_BOOKING_TYPE_STR_BOOKING             "bookings"
#define DP_PPS_PLANNER_BOOKING_TYPE_STR_RECORDING           "recordings"
#define DP_PPS_PLANNER_BOOKING_TYPE_STR_PDL                 "pdl"
#define DP_PPS_PLANNER_BOOKING_TYPE_STR_ALL                 "catalog"
#define DP_PPS_PLANNER_STR_RECURRENCE                       "recurrence"
#define DP_PPS_PLANNER_STR_GENRE                            "genres"

#define DP_PPS_PLANNER_FILTER_TYPE_STR_METADATA             "metadata"
#define DP_PPS_PLANNER_FILTER_BOOLEAN_TRUE                  "true"
#define DP_PPS_PLANNER_FILTER_BOOLEAN_FALSE                 "false"
#define DP_PPS_PLANNER_STR_SORT                             "sort"
#define DP_PPS_PLANNER_SORT_BY_TITLE                        "title"
#define DP_PPS_PLANNER_SORT_BY_TITLE_REVERSE                "-title"
#define DP_PPS_PLANNER_SORT_BY_START_TIME                   "startTime"
#define DP_PPS_PLANNER_SORT_BY_START_TIME_REVERSE           "-startTime"
#define DP_PPS_PLANNER_FILTER_TYPE_STR_TYPE                 "filter:type"
#define DP_PPS_PLANNER_FILTER_TYPE_STR_STATE                "filter:state"
#define DP_PPS_PLANNER_FILTER_TYPE_STR_RECURRENCE           "filter:recurrence"
#define DP_PPS_PLANNER_FILTER_TYPE_STR_SERIES               "filter:series"
#define DP_PPS_PLANNER_FILTER_TYPE_STR_GENRE                "filter:genre"

typedef enum _DP_PPS_PLANNER_SORT_ORDER_
{
    DP_PPS_PLANNER_SORT_ORDER_UNDEF                     = 0x00,
    DP_PPS_PLANNER_SORT_ORDER_START_TIME_DESCENDING     = 0x01,
    DP_PPS_PLANNER_SORT_ORDER_START_TIME_ASCENDING      = 0x02,
    DP_PPS_PLANNER_SORT_ORDER_TITLE_DESCENDING          = 0x04,
    DP_PPS_PLANNER_SORT_ORDER_TITLE_ASCENDING           = 0x08,
    DP_PPS_PLANNER_SORT_ORDER_LAST                      = 0xFF
}DP_PPS_PLANNER_SORT_ORDER;

typedef enum _DP_PPS_PLANNER_BOOKING_TYPE_
{
    DP_PPS_PLANNER_BOOKING_TYPE_UNDEF           = 0x00,
    DP_PPS_PLANNER_BOOKING_TYPE_REMIND          = 0x01,
    DP_PPS_PLANNER_BOOKING_TYPE_RECORDING       = 0x02,
    DP_PPS_PLANNER_BOOKING_TYPE_DOWNLOAD        = 0x04,
    DP_PPS_PLANNER_BOOKING_TYPE_PUSH            = 0x08,
    DP_PPS_PLANNER_BOOKING_TYPE_ALL             = 0x0F,
    DP_PPS_PLANNER_BOOKING_TYPE_LAST            = 0xFF
}DP_PPS_PLANNER_BOOKING_TYPE;

typedef enum _DP_PPS_PLANNER_REMINDER_STATUS_
{
    DP_PPS_PLANNER_REMINDER_STATUS_UNDEF            = 0x00,
    DP_PPS_PLANNER_REMINDER_STATUS_ACTIVE           = 0x01,
    DP_PPS_PLANNER_REMINDER_STATUS_EXPIRED          = 0x02,
    DP_PPS_PLANNER_REMINDER_STATUS_FAILED           = 0x04,
    DP_PPS_PLANNER_REMINDER_STATUS_LAST             = 0xFF
}DP_PPS_PLANNER_REMINDER_STATUS;

typedef enum _DP_PPS_PLANNER_RECORDING_STATUS_
{
    DP_PPS_PLANNER_RECORDING_STATUS_UNDEF           = 0x00,
    DP_PPS_PLANNER_RECORDING_STATUS_BOOKED          = 0x01,
    DP_PPS_PLANNER_RECORDING_STATUS_RECORDING       = 0x02,
    DP_PPS_PLANNER_RECORDING_STATUS_RECORDED        = 0x04,
    DP_PPS_PLANNER_RECORDING_STATUS_FAILED          = 0x08,
    DP_PPS_PLANNER_RECORDING_STATUS_LAST            = 0xFF
}DP_PPS_PLANNER_RECORDING_STATUS;

typedef enum _DP_PPS_PLANNER_DOWNLOAD_STATUS_
{
    DP_PPS_PLANNER_DOWNLOAD_STATUS_UNDEF            = 0x00,
    DP_PPS_PLANNER_DOWNLOAD_STATUS_BOOKED           = 0x01,
    DP_PPS_PLANNER_DOWNLOAD_STATUS_DOWNLOADING      = 0x02,
    DP_PPS_PLANNER_DOWNLOAD_STATUS_DOWNLOADED       = 0x04,
    DP_PPS_PLANNER_DOWNLOAD_STATUS_SUSPENDED        = 0x08,
    DP_PPS_PLANNER_DOWNLOAD_STATUS_FAILED           = 0x10,
    DP_PPS_PLANNER_DOWNLOAD_STATUS_LAST             = 0xFF
}DP_PPS_PLANNER_DOWNLOAD_STATUS;

typedef enum _DP_PPS_PLANNER_RECURRENCE_
{
    DP_PPS_PLANNER_RECURRENCE_UNDEF             = 0x00,
    DP_PPS_PLANNER_RECURRENCE_NONE              = 0x01,
    DP_PPS_PLANNER_RECURRENCE_SERIES            = 0x02,
    DP_PPS_PLANNER_RECURRENCE_DAILY             = 0x04,
    DP_PPS_PLANNER_RECURRENCE_WEEKLY            = 0x08,
    DP_PPS_PLANNER_RECURRENCE_WEEKDAY           = 0x10,
    DP_PPS_PLANNER_RECURRENCE_WEEKEND           = 0x20,
    DP_PPS_PLANNER_RECURRENCE_LAST              = 0xFF
}DP_PPS_PLANNER_RECURRENCE;


/*PPS planner internal structure for search filtering*/
typedef struct _DP_PPS_PLANNER_GET_REQ_PARAM_
{
    DP_PPS_PLANNER_SORT_ORDER   sort_order;
    ULONG                       id;                 /*prog id - for prog id based search, default value 0*/
    ULONG                       prog_id;            /*required for paged response, default value 0*/
    ULONG                       start_index;        /*required for paged response, default value 0*/
    ULONG                       total;              /*required for paged response, default value 0*/
    ULONG                       series_id;          /*series id based search, default value 0*/
    USHORT                      genre;
    USHORT                      sub_genre;
    UBYTE                       booking_type;
    UBYTE                       reminder_status;
    UBYTE                       recording_status;
    UBYTE                       download_status;
    UBYTE                       recurrence;
    BOOLEAN                     metadata;
    BOOLEAN                     recurrence_res;
    /*will be extended for filter,sort ...*/
}DP_PPS_PLANNER_GET_REQ_PARAM;

#ifdef __cplusplus
}
#endif

#endif /* _DPA_JSON_PPS_PLANNER_H_ */


