/*******************************************************************************
 *           Copyright (c) 2010       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file dbo_search.h
 *  \brief On Demand Database Manager module.
 *
 *  Interfaces to the Database ONDEMAND Manager Module to cater ondemand metadata
 *  requests.
 *  \author Nagarjuna Emani
 *  \see gs_common.h, gsa_common.h
 *
 */

#ifndef _DBO_SEARCH_H_
#define _DBO_SEARCH_H_

typedef enum _DBO_SEARCH_ASYNC_EVENT_
{
    DBO_SEARCH_ASYNC_EVENT_UNDEF            = 0,
    DBO_SEARCH_ASYNC_EVENT_SEARCH_STATUS    = 1,
    DBO_SEARCH_ASYNC_EVENT_STOP_STATUS      = 2,
    DBO_SEARCH_ASYNC_EVENT_RETRIEVAL_STATUS = 3,
    DBO_SEARCH_ASYNC_EVENT_DESTROY_STATUS   = 4,
    DBO_SEARCH_ASYNC_EVENT_LAST             = 5
}DBO_SEARCH_ASYNC_EVENT;

typedef enum _DBO_SEARCH_RETRIEVAL_EXTN_ERROR_
{
    DBO_SEARCH_RETRIEVAL_EXTN_ERROR_UNDEF,
    DBO_SEARCH_RETRIEVAL_EXTN_ERROR_DB_ERROR,
    DBO_SEARCH_RETRIEVAL_EXTN_ERROR_NETWORK_ERROR,
    DBO_SEARCH_RETRIEVAL_EXTN_ERROR_LAST
}DBO_SEARCH_RETRIEVAL_EXTN_ERROR;

typedef enum _DBO_SEARCH_STATUS_EXTN_ERROR_
{
    DBO_SEARCH_STATUS_EXTN_ERROR_UNDEF,
    DBO_SEARCH_STATUS_EXTN_ERROR_DB_ERROR,
    DBO_SEARCH_STATUS_EXTN_ERROR_NETWORK_ERROR,
    DBO_SEARCH_STATUS_EXTN_ERROR_LAST
}DBO_SEARCH_STATUS_EXTN_ERROR;

/* Enumeration for retrieval directions. */
typedef enum _DBO_RETRIEVAL_DIRECTION
{
    DBO_FIRST_PAGE = 0,
    DBO_NEXT_PAGE,
    DBO_PREVIOUS_PAGE,
    DBO_JUMP_LOCATOR_PAGE
} DBO_RETRIEVAL_DIRECTION;

typedef struct _DBO_SEARCH_RETRIEVAL_SUCCESS_INFO_
{
    ULONG retrieved_count;
}DBO_SEARCH_RETRIEVAL_SUCCESS_INFO;


typedef struct _DBO_SEARCH_STATUS_SUCCESS_INFO_
{
    ULONG total_num_results;
}DBO_SEARCH_STATUS_SUCCESS_INFO;

typedef struct _DBO_SEARCH_STATUS_FAILURE_INFO_
{
    DBO_SEARCH_STATUS_EXTN_ERROR extended_status;
    union {
        /* this union can be enhanced to have more detailed error information */
        /* E.g. if it is DB_ERROR, we can provide internal error details like DB_MISUSE */
    }extn_error;
}DBO_SEARCH_STATUS_FAILURE_INFO;

typedef struct _DBO_SEARCH_RETRIEVAL_FAILURE_INFO_
{
    DBO_SEARCH_RETRIEVAL_EXTN_ERROR extended_status;
    union {
        /* this union can be enhanced to have more detailed error information */
        /* E.g. if it is DB_ERROR, we can provide internal error details like DB_MISUSE */
    }extn_error;
}DBO_SEARCH_RETRIEVAL_FAILURE_INFO;

typedef struct _DBO_SEARCH_STATUS_INFO_
{
    DBO_SEARCH_STATUS   status;
    ULONG                jump_index;
    union {
        DBO_SEARCH_STATUS_SUCCESS_INFO success;
        DBO_SEARCH_STATUS_FAILURE_INFO failure;
    }info;
}DBO_SEARCH_STATUS_INFO;

typedef struct _DBO_SEARCH_RETRIEVAL_INFO_
{
    DBO_SEARCH_RETRIEVAL_STATUS     retrieval_status;
    ULONG                           start_index;
    ULONG                           requested_count;
    DBO_RETRIEVAL_DIRECTION retrieval_direction;
    union {
        DBO_SEARCH_RETRIEVAL_SUCCESS_INFO success;
        DBO_SEARCH_RETRIEVAL_FAILURE_INFO failed;
    }info;
}DBO_SEARCH_RETRIEVAL_INFO;

typedef SYSTEM_STATUS (*DBO_SEARCH_ASYNC_NOTIFY_CALLBACK)(void *session_info,
                                                          DBO_SEARCH_ASYNC_EVENT event);

typedef struct _DBO_AUTOCOMPLETE_START_FILTER_
{
    UBYTE    input_string[GSA_MAX_AUTOCOMPLETE_STRING_LENGTH];
    ULONG    max_no_results;
}DBO_AUTOCOMPLETE_START_FILTER;

typedef struct _DBO_SEARCH_REQ_SESSION_PRIVATE_
{
    DBO_AUTOCOMPLETE_START_FILTER   as_start_filter;
}DBO_SEARCH_REQ_SESSION_PRIVATE;

typedef struct _DBO_AUTOCOMPLETE_FILTER_
{
    AUTOCOMPLETE_SEARCH_FILTER  ac_filter;
    UBYTE                       input_string[GSA_MAX_AUTOCOMPLETE_STRING_LENGTH];
}DBO_AUTOCOMPLETE_FILTER;

typedef union _DBO_SEARCH_FILTER
{
    GLOBAL_SEARCH_FILTER       gs_filter;
    DBO_AUTOCOMPLETE_FILTER    as_filter;
}DBO_SEARCH_FILTER;

typedef struct _DBO_SEARCH_REQ_SESSION_
{
    DBO_SEARCH_FILTER                   filter;                                 /* caller fills the search filter */
    GSA_SORT_CRITERIA_LIST              sort_criteria;                          /* caller fills the sort filter */
    DBO_SEARCH_ASYNC_NOTIFY_CALLBACK    async_callback;                         /* Callback function for DBO Response notifcations */
    DBO_SEARCH_PLUGIN_INFO              plugin_info[GSA_MAX_NUM_OF_PLUGINS];    /* caller to fill the plugin info */
    DBO_SEARCH_STATUS_INFO              search_status_info;                     /* DBO Response data for search status */
    DBO_SEARCH_RETRIEVAL_INFO           retrieval_info;                         /* DBO Response data for retrival status */
    DBO_SEARCH_STOP_STATUS              stop_status;                            /* DBO status for search stop */
    DBO_SEARCH_DESTROY_STATUS           destroy_status;                         /* DBO status for search destroy */
    DBO_SEARCH_REQ_SESSION_PRIVATE      dbo_internal;                           /* DBO Internal data (DBO state data) */
    SEARCH_TYPE                         search_type;                            /* caller fills the search type */
    void                                *caller_data;                           /* Token from the caller for caller specific information */
    ULONG                               db_connmgr_hndl;                        /* Handle given by database connection manager */
}DBO_SEARCH_REQ_SESSION;

/*******************************************************************************
 *                          Public Function Prototypes                         *
 ******************************************************************************/

/*******************************************************************************
 *
 *  Function Name : DBO_CreateSearchRequest
 *  Description   : This function posts create search request event to DBO Task.
 *  Parameters    : [in]session_info - session containing all search related
 *                  parameters. Please note that this parameter also acts as
 *                  unique session handle. So it is the responsibility of the
 *                  caller to provide unique session_info for each search request.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if create search request event succesfully
 *                  posted to DBO Task.
 *                  DP_API_STATUS_NOT_OK - if failed to post create search request
 *                  event to DBO Task.
 *                  DP_API_STATUS_INVALID_PARAMETER - when session_info passed as
 *                  NULL.
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_CreateSearchRequest(DBO_SEARCH_REQ_SESSION *session_info);

/*******************************************************************************
 *
 *  Function Name : DBO_StopSearchRequest
 *  Description   : This function posts stop search request event to DBO Task.
 *  Parameters    : [in]session_info - session containing all search related
 *                  parameters. Please note that this parameter also acts as
 *                  unique session handle. So it is the responsibility of the
 *                  caller to provide unique session_info for each search request.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if stop search request event succesfully
 *                  posted to DBO Task.
 *                  DP_API_STATUS_NOT_OK - if failed to post stop search request
 *                  event to DBO Task.
 *                  DP_API_STATUS_INVALID_PARAMETER - when session_info passed as
 *                  NULL.
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_StopSearchRequest(DBO_SEARCH_REQ_SESSION *session_info);

/*******************************************************************************
 *
 *  Function Name : DBO_PerformSearchRequest
 *  Description   : This function posts perform search request event to DBO Task.
 *  Parameters    : [in]session_info - session containing all search related
 *                  parameters. It is the responsibility of the caller to provide
 *                  valid session_info for which DBO_CreateSearchRequest() called
 *                  and ODMgr replied with valid total search results in
 *                  DBO_SEARCH_ASYNC_EVENT_SEARCH_STATUS asynchronous event.
 *                  [in]start_index - index from which results should be retrieved.
 *                  [in]count - number of results needed from start_index.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if perform search request event succesfully
 *                  posted to DBO Task.
 *                  DP_API_STATUS_NOT_OK - if failed to post perform search request
 *                  event to DBO Task.
 *                  DP_API_STATUS_INVALID_PARAMETER - in either of the following
 *                      session_info passed as NULL.
 *                      count passed as 0.
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_PerformSearchRequest(DBO_SEARCH_REQ_SESSION   *session_info,
                                       ULONG                    start_index,
                                       ULONG                    count
                                       );

/*******************************************************************************
 *
 *  Function Name : DBO_DestroySearchRequest
 *  Description   : This function posts destroy search request event to DBO Task.
 *  Parameters    : [in]session_info - session containing all search related
 *                  parameters. It is the responsibility of the caller to provide
 *                  valid session_info for destroying, ODMgr doesn't have any
 *                  mechanism to check the validity of the session_info. Please
 *                  note that caller should re-use the session_info only after
 *                  receiving succesful DBO_SEARCH_ASYNC_EVENT_DESTROY_STATUS
 *                  asynchronous event from ODMgr.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if destroy search request event succesfully
 *                  posted to DBO Task.
 *                  DP_API_STATUS_NOT_OK - if failed to post destroy search request
 *                  event to DBO Task.
 *                  DP_API_STATUS_INVALID_PARAMETER - when session_info passed as
 *                  NULL.
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_DestroySearchRequest(DBO_SEARCH_REQ_SESSION *session_info);

/*******************************************************************************
 *
 *  Function Name : DBO_GetAggregationPluginCount
 *  Description   : This util function counts the number of plugins involved in search query
 *  Parameters    : [in]session_info - session containing all search related
 *                  parameters. It is the responsibility of the caller to provide
 *                  valid session_info for getting proper info, ODMgr doesn't have any
 *                  mechanism to check the validity of the session_info.
 *  Changes       :
 *  Returns       :plug_in_count - involved in search request
 *
 ******************************************************************************/
ULONG DBO_GetAggregationPluginCount(DBO_SEARCH_REQ_SESSION *session_info);
#endif  /* _DBO_SEARCH_H_ */

