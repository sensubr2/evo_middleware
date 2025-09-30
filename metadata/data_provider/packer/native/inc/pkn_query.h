/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : Evolution Metadata (EMD)
*  Task/Module Name     : Event Queries for Native Packer
*  File Name            : pkn_query.h
*  Author               : D. G. Patel
*  Originated           : 13-Dec-2013
*
*  Description          : Provides DB queries for event.
*
*******************************************************************************/
#ifndef _PKN_QUERY_H_
#define _PKN_QUERY_H_

#include "dp_internal.h"
#include "dpa_native.h"
#include "event_db.h"

/* Enum to list column index for various fields in event table */
typedef enum _PKN_EVENT_COL_INDEX_
{
    PKN_EVENT_COL_INDEX_ROW_ID              = 0,
    PKN_EVENT_COL_INDEX_EVENT_ID,
    PKN_EVENT_COL_INDEX_EVENT_NAME,
    PKN_EVENT_COL_INDEX_GENRE,
    PKN_EVENT_COL_INDEX_SUB_GENRE,
    PKN_EVENT_COL_INDEX_USER_NIBBLES,
    PKN_EVENT_COL_INDEX_START_DAY,
    PKN_EVENT_COL_INDEX_DURATION,
    PKN_EVENT_COL_INDEX_SYNOPSIS,
    PKN_EVENT_COL_INDEX_FLAGS,
    PKN_EVENT_COL_INDEX_PARENTAL_RATING,
    PKN_EVENT_COL_INDEX_EPG_INFO_BITS,
    PKN_EVENT_COL_INDEX_CONTENT_ID,
    PKN_EVENT_COL_INDEX_INSTANCE_ID,
    PKN_EVENT_COL_INDEX_MEDIA,
    PKN_EVENT_COL_INDEX_UCRID,
    PKN_EVENT_COL_INDEX_CONTENT_IDENTIFIER,
#ifdef OPPV_IDENTIFIER
    PKN_EVENT_COL_INDEX_OPPV,
#endif
#ifdef SERIES_LINK
    PKN_EVENT_COL_INDEX_GROUP_TYPE,
    PKN_EVENT_COL_INDEX_UPID,
    PKN_EVENT_COL_INDEX_UPID_EXPIRY_DATE,
    PKN_EVENT_COL_INDEX_GROUP_ID,
    PKN_EVENT_COL_INDEX_GROUP_EXPIRY_DATE,
#endif
#ifdef DVB_EXTENDED_INFO_SUPPORT
    PKN_EVENT_COL_INDEX_EXT_SYNOPSIS,
#endif
#ifdef PROGRAM_ID_LINKED_TO_DVBEVENT
    PKN_EVENT_COL_INDEX_PROGRAM_ID_LINKED_TO_DVBEVENT,
#endif
    PKN_EVENT_COL_INDEX_SERV_TRIPLET,
    PKN_EVENT_COL_INDEX_START_TIME,

    PKN_EVENT_COL_INDEX_LAST
} PKN_EVENT_COL_INDEX;

/* Enum to list column index for various fields in search table */
typedef enum _PKN_SEARCH_COL_INDEX_
{
    PKN_SEARCH_COL_INDEX_CONTENT_TYPE              = 0,
    PKN_SEARCH_COL_INDEX_ROW_INDX,
    PKN_SEARCH_COL_INDEX_TITLE,
    PKN_SEARCH_COL_INDEX_GENRE,
    PKN_SEARCH_COL_INDEX_SUB_GENRE,
    PKN_SEARCH_COL_INDEX_PARENTAL_RATING,
    PKN_SEARCH_COL_INDEX_BROADCAST_DATE_TIME,
    PKN_SEARCH_COL_INDEX_EXHIBITION_DATE_TIME,
    PKN_SEARCH_COL_INDEX_PARENT_GROUP_IDENTIFER,
    PKN_SEARCH_COL_INDEX_CONTENT_IDENTIFIER,
    PKN_SEARCH_COL_INDEX_PRODUCTION_YEAR,
    PKN_SEARCH_COL_INDEX_DURATION,
    PKN_SEARCH_COL_INDEX_USER_NIBBLES,
    PKN_SEARCH_COL_INDEX_MEDIA_URI,
    PKN_SEARCH_COL_INDEX_COLLAPSING_LOCATOR,
    PKN_SEARCH_COL_INDEX_RESULT_ATTRIB,
    PKN_SEARCH_COL_INDEX_GROUP_TYPE,
    PKN_SEARCH_COL_INDEX_CONTENT_BITS,
    PKN_SEARCH_COL_INDEX_EXPIRATION_DATE_TIME,
    PKN_SEARCH_COL_INDEX_SERIES_ID,
    PKN_SEARCH_COL_INDEX_STAR_RATING,
    PKN_SEARCH_COL_INDEX_EPISODE_TITLE,
    PKN_SEARCH_COL_INDEX_EVENT_SYNOPSIS,
#ifdef FEATURE_PPVR_SUPPORT
    PKN_SEARCH_COL_INDEX_EPG_BITS,
    PKN_SEARCH_COL_INDEX_CHANNEL_NAME,
    PKN_SEARCH_COL_INDEX_RECORD_TIME,
    PKN_SEARCH_COL_INDEX_CHANNEL_NO,
    PKN_SEARCH_COL_INDEX_SERVICE_TYPE,
    PKN_SEARCH_COL_INDEX_BOOKING_PRIORITY,
    PKN_SEARCH_COL_INDEX_BOOKING_TIME,
    PKN_SEARCH_COL_INDEX_BOOKING_TYPE,
    PKN_SEARCH_COL_INDEX_CONTENT_CLS_TYPE,
    PKN_SEARCH_COL_INDEX_CONTENT_STATUS,
    PKN_SEARCH_COL_INDEX_REMIND_STATUS,
    PKN_SEARCH_COL_INDEX_RECORD_STATUS,
    PKN_SEARCH_COL_INDEX_DOWNLOAD_BOOKING_STATUS,
    PKN_SEARCH_COL_INDEX_IS_VIEWED,
    PKN_SEARCH_COL_INDEX_IS_RESIDENT,
    PKN_SEARCH_COL_INDEX_EVENT_LOCATOR,
    PKN_SEARCH_COL_INDEX_IS_DOWNLOAD_EVENT,
    PKN_SEARCH_COL_INDEX_RESULT_JUSTIFICATION,
    PKN_SEARCH_COL_INDEX_ACTUAL_SIZE,
    PKN_SEARCH_COL_INDEX_SUSPEND_REASON,
    PKN_SEARCH_COL_INDEX_RECORD_DURATION,
    PKN_SEARCH_COL_INDEX_RECORD_REASON_CODE,
    PKN_SEARCH_COL_INDEX_NUM_GROUP_MEMBERS,
    PKN_SEARCH_COL_INDEX_OFFER_TYPE,
#endif
    PKN_SEARCH_COL_INDEX_PURCHASE_DATE,
    PKN_SEARCH_COL_INDEX_PRICE,
    PKN_SEARCH_COL_INDEX_LOCK_STATUS,
    PKN_SEARCH_COL_INDEX_LAST
} PKN_SEARCH_COL_INDEX;

/* Enum to list column index for various fields in Autocomplete table */
typedef enum _PKN_AUTOCOMPLETE_COL_INDEX_
{
    PKN_AUTOCOMPLETE_COL_INDEX_ROW_INDX              = 0,
    PKN_AUTOCOMPLETE_COL_INDEX_RESULT_STRING,
    PKN_AUTOCOMPLETE_COL_INDEX_CONTENT_TYPE,
    PKN_AUTOCOMPLETE_COL_INDEX_NUM_INSTANCES,
    PKN_AUTOCOMPLETE_COL_INDEX_STRING_FIELD,
    PKN_AUTOCOMPLETE_COL_INDEX_RESULT_ATTRIBUTES,
    PKN_AUTOCOMPLETE_COL_INDEX_LAST
} PKN_AUTOCOMPLETE_COL_INDEX;

/* Enum to list column index for various fields in Next Char table */
typedef enum _PKN_NEXT_CHAR_COL_INDEX_
{
    PKN_NEXT_CHAR_COL_INDEX_ROW_INDX              = 0,
    PKN_NEXT_CHAR_COL_INDEX_NEXT_CHAR,
} PKN_NEXT_CHAR_COL_INDEX;

#define PKN_MAX_NUMBER_OF_EVENTS    (0x7FFFFFFF)

#define PKN_QUERY_EVENT_START_TIME "(((e_StartDay - 40587) * 86400) + (((MY_ROWID & 65535)%%1440)*60))"   /* %% is used as this define is used in sprintf */

/* All event tables field and join statement, this is used further all event query */
#define PKN_QUERY_EVENT_SELECT_FIELDS \
        "SELECT "DBE_EVENT_SELECT_FIELDS", (MY_ROWID >> 16) AS se_ServiceTriplet" \
        ", " PKN_QUERY_EVENT_START_TIME " AS startTime FROM %s%d "

#define PKN_QUERY_GET_ALTERNATE_LOCATOR \
        "SELECT s_ServiceTriplet From Service WHERE s_LCN="\
            "(SELECT s_LCN From Service WHERE s_ServiceTriplet=:A) "\
            "AND s_ServiceTriplet!=:A;"

#define PKN_QUERY_GET_ALTERNATE_LOCATOR_BASED_ON_SERV_EQU_KEY \
        "SELECT s_ServiceTriplet, s_ServEquivalenceKey From Service WHERE s_ServiceTriplet!=:A"\
        " AND s_ServEquivalenceKey=(SELECT s_ServEquivalenceKey From Service WHERE s_ServiceTriplet=:A);"

/* Query to fetch all event details */
#define PKN_QUERY_GET_EVENT_BY_LOCATOR \
        PKN_QUERY_EVENT_SELECT_FIELDS \
        " WHERE MY_ROWID >= :A AND MY_ROWID <= :B AND e_event_id = :C"

/* Query to fetch current event details */
#define PKN_QUERY_GET_SERVICE_EVENTS \
        PKN_QUERY_EVENT_SELECT_FIELDS \
        " WHERE (MY_ROWID >= :A OR :A < (MY_ROWID + (e_duration / 60)) ) AND MY_ROWID <= :B"

#ifdef PPVR_SERIES_SUPPORTED
/* count of e_group_id 's used in PKN_QUERY_GET_CRID_EVENTS
 *
 * note: As of now fixed '5' hence it is being used by crid resolver with the
 * maximum of group ids to search in single query is 'MAX_CRIDS_IN_ONE_SLICE'.
 *
 */
#define PKN_QUERY_MAX_GROUP_IDS_TOGET_CRID_EVENTS (5)

/* Query to fetch CRID events for a CRID ID.
 * IMP:: e_group_id ORed with PKN_QUERY_MAX_GROUP_IDS_TOGET_CRID_EVENTS of values
 */
#define PKN_QUERY_GET_CRID_EVENTS \
            PKN_QUERY_EVENT_SELECT_FIELDS \
                " WHERE (e_group_id IN (:A,:B,:C,:D,:E)) AND ((MY_ROWID & 65535) >= :F OR :F < ((MY_ROWID & 65535) + (e_duration / 60)) ) AND (MY_ROWID & 65535) <= :G"

/* Query to get XPush Events Info */
#define PKN_QUERY_GET_PUSH_EVENTS \
            PKN_QUERY_EVENT_SELECT_FIELDS \
                " WHERE (e_group_type & :A) AND ((MY_ROWID & 65535) >= :B OR :B < ((MY_ROWID & 65535) + (e_duration / 60)) ) AND (MY_ROWID & 65535) <= :C"

#endif

/* Query to fetch next event details */
#define PKN_QUERY_GET_NEXT_EVENT \
        PKN_QUERY_EVENT_SELECT_FIELDS \
        " WHERE MY_ROWID >= :A AND MY_ROWID > :B AND (MY_ROWID + (e_duration / 60)) >= :C"

#define PKN_QUERY_GET_GRID_EVENT_SINGLE_DAY\
        PKN_QUERY_EVENT_SELECT_FIELDS\
        " WHERE MY_ROWID<:A AND MY_ROWID>=:B AND(MY_ROWID+(e_duration/60))> :C LIMIT :D"

#define PKN_QUERY_GET_GRID_EVENT_TWO_DAYS\
        PKN_QUERY_EVENT_SELECT_FIELDS\
        " WHERE MY_ROWID<:A AND MY_ROWID>=:B AND (MY_ROWID+(e_duration/60))> :C " \
        " UNION ALL "\
        PKN_QUERY_EVENT_SELECT_FIELDS\
        " WHERE MY_ROWID<:A AND MY_ROWID>=:B AND (MY_ROWID+(e_duration/60))> :C GROUP BY MY_ROWID LIMIT :D"

/* Query to fetch event by grid window */
#define PKN_QUERY_GET_GRID_EVENT_BY_WINDOW\
        "SELECT MY_ROWID FROM %s%d"

/* Query to fetch event by row id */
#define PKN_QUERY_GET_EVENT_BY_ROWID \
        PKN_QUERY_EVENT_SELECT_FIELDS " WHERE MY_ROWID=:A"

/* Query to check LCN is found in BLOCKED */
#define PKN_QUERY_IS_BLOCKED_SERVICE \
        "SELECT s_LCN FROM BLOCKED WHERE s_LCN=:A;"

typedef enum _PKN_STATEMENT_TYPE_
{
/*00*/  PKN_STATEMENT_TYPE_GET_SERVICE_BY_LOCATOR,

    /* NEVER change this enum start value as well as
     * dont change the DAY_ZERO_AND_ONE To DAY_SIX_AND_SEVEN Enum sequence
     * since we are using this sequence for day cross over cacluation */

/*01*/  PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_ZERO_AND_DAY_ONE,
/*02*/  PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_ONE_AND_DAY_TWO,
/*03*/  PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_TWO_AND_DAY_THREE,
/*04*/  PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_THREE_AND_FOUR,
/*05*/  PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_FOUR_AND_FIVE,
/*06*/  PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_FIVE_AND_SIX,
/*07*/  PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_SIX_AND_SEVEN,
/*08*/  PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_SEVEN_AND_EIGHT,

    /* NEVER change this enum start value as well as
     * dont change the DAY_ZERO To DAY_SEVEN Enum sequence
     * since we are using this sequence for day cross over cacluation */

/*09*/  PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_ZERO,
/*10*/  PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_ONE,
/*11*/  PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_TWO,
/*12*/  PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_THREE,
/*13*/  PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_FOUR,
/*14*/  PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_FIVE,
/*15*/  PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_SIX,
/*16*/  PKN_STATEMENT_TYPE_GET_GRID_EVENT_DAY_SEVEN,

/*17*/  PKN_STATEMENT_TYPE_GET_EVENT_BY_LOCATOR,
/*18*/  PKN_STATEMENT_TYPE_GET_CURRENT_EVENT,
/*19*/  PKN_STATEMENT_TYPE_GET_NEXT_EVENT,
/*20*/  PKN_STATEMENT_TYPE_GET_GRID_EVENT_SORT_BY_START_TIME_ASC,
/*21*/  PKN_STATEMENT_TYPE_GET_GRID_EVENT_SORT_BY_START_TIME_DESC,
/*22*/  PKN_STATEMENT_TYPE_GET_GRID_EVENT_BY_WINDOW,
/*23*/  PKN_STATEMENT_TYPE_GET_NUM_GRID_EVENT_BY_WINDOW,
/*24*/  PKN_STATEMENT_TYPE_GET_EVENT_BY_ROWID,
/*25*/  PKN_STATEMENT_TYPE_GET_GRID_NEXT_EVENT,
/*26*/  PKN_STATEMENT_TYPE_GET_CRID_EVENTS,
/*27*/  PKN_STATEMENT_TYPE_GET_PUSH_EVENTS,

/*28*/  PKN_STATEMENT_TYPE_GET_ALTERNATE_SERVICE_LOCATOR_BY_LCN,
/*29*/  PKN_STATEMENT_TYPE_GET_ALTERNATE_SERVICE_LOCATOR_BY_EQUIVALENCE_KEY,
/*30*/  PKN_STATEMENT_TYPE_GET_SERVICE_BY_LOCATOR_CONNECTED,
/*31*/  PKN_STATEMENT_TYPE_MAX_VALUE
} PKN_STATEMENT_TYPE;

typedef enum _PKN_SORT_TYPE_
{
    PKN_SORT_TYPE_ASC   = 0,
    PKN_SORT_TYPE_DESC  = 1,
    PKN_SORT_TYPE_LAST  = 2
} PKN_SORT_TYPE;

typedef struct _PKN_PF_EVENT_FILTER_
{
    SERVICE_REF serv_ref;
    ULONG    current_ansi_time;
    uint32_t    number_of_events;
} PKN_PF_EVENT_FILTER;

typedef struct _PKN_CRID_EVENTS_FILTER_
{
    SERVICE_REF serv_ref;
    ULONG       *group_ids;
    ULONG    start_ansi_time;
    uint32_t    number_of_events;
    ULONG    end_ansi_time;
    uint32_t    offset;
    uint32_t    no_of_group_ids;
} PKN_CRID_EVENTS_FILTER;

typedef struct _PKN_GRID_EVENT_FILTER_
{
    SERVICE_REF     serv_ref;   /* 0,0,0 for fetching all services */
    ULONG        start_ansi_time;
    ULONG        end_ansi_time;
    uint32_t        start_index;
    uint32_t        number_of_events;
    PKN_SORT_TYPE   sort_type;
    bool            fetch_all_events;
                        /* TRUE --> fetch all the events */
                        /* FALSE --> fetch only specified events */
    bool            fetch_current_event;
                        /* TRUE --> fetch only current event on start_ansi_time */
                        /* FALSE --> fetch all the events from start_time */
    bool            include_current_event;
                        /* TRUE --> fetch current events and >= start_ansi_time */
                        /* FALSE --> fetch events > start_ansi_time */
    bool            include_end_time;
                        /* TRUE --> fetch events <= end_ansi_time */
                        /* FALSE --> fetch events < end_ansi_time */
} PKN_GRID_EVENT_FILTER;

/*
 * This interface returns below values:
 *  DP_API_STATUS_OK        - Statement executed sucessfully and found one or more results.
 *  DP_API_STATUS_NO_DATA   - Statement executed successfully, but no result found.
 *  DP_API_STATUS_XXX       - All other values means error occured during request process.
 */
SYSTEM_STATUS PKN_CheckAndGetStatement(
        PKN_STATEMENT_TYPE      statement_type,
                                       void *                  filter_and_sort_data,
                                       sqlite3_stmt **         sqlite_statement);

SYSTEM_STATUS PKN_ReleaseStatement(
        PKN_STATEMENT_TYPE      statement_type,
                                   sqlite3_stmt *          sqlite_statement);

SYSTEM_STATUS PKN_FreeAllEventDBStatements(void);

PKN_STATEMENT_TYPE PKN_GetStatementType(int start_db_day, int  end_db_day);

void getDBDayForGrid(
            ULONG start_time_in_utc,
            ULONG end_time_in_utc,
            int *start_db_day,
            int * end_db_day);

SYSTEM_STATUS PKN_ResetServiceStatements(uint32_t   event, void *payload);
#endif /* _PKN_QUERY_H_ */

