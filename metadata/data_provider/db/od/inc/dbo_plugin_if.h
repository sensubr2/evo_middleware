/*******************************************************************************
 *           Copyright (c) 2010       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file dbo_plugin_if.h
 *  \brief On Demand Database Manager module.
 *
 *  Interfaces to the Database ONDEMAND Manager Module to cater ondemand metadata
 *  requests.
 *  \author Nagarjuna Emani
 *  \see gs_common.h, gsa_common.h
 *
 */

#ifndef _DBO_PLUGIN_IF_H_
#define _DBO_PLUGIN_IF_H_


#include "pcdbif.h"
#include "pcdbif_ext.h"
#include "pcdbif_rmd.h"
#include "cmdc_api_pb.h"
#ifdef ENABLE_NPVR_SUPPORT
#include "ppsc_api.h"
#endif
#ifdef FEATURE_GSA_PURCHASE_HISTORY
#include "cmdc_hep_api_common.h"
#endif


/**
 * define variables
 */
#define DBO_DB_NAME_LENGTH                      (64)
#define DBO_DB_INVALID_HANDLE                   (0U)
#define DBO_CMDC_MAX_NUM_OF_CACHE_BLOCKS        (2U)
#define DBO_PPS_MAX_NUM_OF_CACHE_BLOCKS         (2U)
#define DBO_HEP_MAX_NUM_OF_CACHE_BLOCKS         (2U)
/*47 property is for event media which wil  store Thumbnail URL.*/
#define BASIC_METADATA_INFO_FILTER_PROPS        (47)
/*added to accomodate virtual property(ies) required for the series-first filter*/
#define BASIC_METADATA_AND_VIRTUAL_INFO_FILTER_PROPS        (45)

#define NUM_BASIC_METADATA_GROUP_QUERY_PROPS    (5)

#define PLUGIN_ROW_INDEX_MASK           (0x0FFFFFFF)
/* The maximum results that can be inserted to search DB from each plugin. */
#define PLUGIN_MAX_RESULTS                  PLUGIN_ROW_INDEX_MASK

#define IS_PLUGIN_TYPE_VALID(plugin_type)   (\
                    ((plugin_type > DBO_PLUGIN_TYPE_UNDEF) && \
                     (plugin_type < DBO_PLUGIN_TYPE_LAST)) \
                    )

/**
 * typedefs
 */
typedef ULONG DBO_DB_BIND_VALUE;
typedef ULONG DP_PrepStmt;
typedef ULONG DP_DBContext;

typedef enum _DBO_SEARCH_STATUS_
{
    DBO_SEARCH_STATUS_UNDEF         = 0,
    DBO_SEARCH_STATUS_IN_PROGRESS   = 1,
    DBO_SEARCH_STATUS_SUCCESS       = 2,
    DBO_SEARCH_STATUS_PARTIAL       = 3,
    DBO_SEARCH_STATUS_TIMEDOUT      = 4,
    DBO_SEARCH_STATUS_FAILED        = 5,
    DBO_SEARCH_STATUS_STOPPED       = 6,
    DBO_SEARCH_STATUS_LAST          = 7
}DBO_SEARCH_STATUS;

typedef enum _DBO_SEARCH_RETRIEVAL_STATUS_
{
    DBO_SEARCH_RETRIEVAL_STATUS_UNDEF       = 0,
    DBO_SEARCH_RETRIEVAL_STATUS_IN_PROGRESS = 1,
    DBO_SEARCH_RETRIEVAL_STATUS_SUCCESS     = 2,
    DBO_SEARCH_RETRIEVAL_STATUS_PARTIAL     = 3,
    DBO_SEARCH_RETRIEVAL_STATUS_TIMEDOUT    = 4,
    DBO_SEARCH_RETRIEVAL_STATUS_FAILED      = 5,
    DBO_SEARCH_RETRIEVAL_STATUS_LAST        = 6
}DBO_SEARCH_RETRIEVAL_STATUS;

typedef enum _DBO_SEARCH_DESTROY_STATUS_
{
    DBO_SEARCH_DESTROY_STATUS_UNDEF         = 0,
    DBO_SEARCH_DESTROY_STATUS_IN_PROGRESS   = 1,
    DBO_SEARCH_DESTROY_STATUS_SUCCESS       = 2,
    DBO_SEARCH_DESTROY_STATUS_FAILED        = 3,
    DBO_SEARCH_DESTROY_STATUS_LAST          = 4
}DBO_SEARCH_DESTROY_STATUS;

typedef enum _DBO_SEARCH_STOP_STATUS_
{
    DBO_SEARCH_STOP_STATUS_UNDEF         = 0,
    DBO_SEARCH_STOP_STATUS_IN_PROGRESS   = 1,
    DBO_SEARCH_STOP_STATUS_SUCCESS       = 2,
    DBO_SEARCH_STOP_STATUS_FAILED        = 3,
    DBO_SEARCH_STOP_STATUS_LAST          = 4
}DBO_SEARCH_STOP_STATUS;

typedef enum _DBO_PLUGIN_REQUEST_TYPE_
{
    DBO_PLUGIN_REQUEST_TYPE_UNDEF           = 0,
    DBO_PLUGIN_REQUEST_TYPE_SEARCH          = 1,
    DBO_PLUGIN_REQUEST_TYPE_AUTO_COMPLETE   = 2,
    DBO_PLUGIN_REQUEST_TYPE_END
}DBO_PLUGIN_REQUEST_TYPE;

typedef enum _DBO_SEARCH_PLUGIN_ASYNC_EVENT_
{
    DBO_SEARCH_PLUGIN_ASYNC_EVENT_UNDEF             = 0,
    DBO_SEARCH_PLUGIN_ASYNC_EVENT_SEARCH_STATUS     = 1,
    DBO_SEARCH_PLUGIN_ASYNC_EVENT_STOP_STATUS       = 2,
    DBO_SEARCH_PLUGIN_ASYNC_EVENT_RETRIEVAL_STATUS  = 3,
    DBO_SEARCH_PLUGIN_ASYNC_EVENT_DESTROY_STATUS    = 4,
    DBO_SEARCH_PLUGIN_ASYNC_EVENT_LAST              = 5
}DBO_SEARCH_PLUGIN_ASYNC_EVENT;

typedef enum _DBO_PLUGIN_TYPE_
{
    DBO_PLUGIN_TYPE_UNDEF   = 0,
    /* To make the local DVR results come first from aggregated results */
#ifdef FEATURE_PPVR_SUPPORT
    DBO_PLUGIN_TYPE_PPVR,
#endif
    DBO_PLUGIN_TYPE_CMDC,
#ifdef ENABLE_NPVR_SUPPORT
    DBO_PLUGIN_TYPE_PPS,
#endif
#ifdef FEATURE_GSA_PURCHASE_HISTORY
    DBO_PLUGIN_TYPE_HEP,
#endif
    DBO_PLUGIN_TYPE_LAST
}DBO_PLUGIN_TYPE;

typedef enum _DBO_CONTENT_TYPE_
{
    DBO_CONTENT_TYPE_UNDEF      = 0x0,
    DBO_CONTENT_TYPE_CMDC_VOD   = 0x1,
    DBO_CONTENT_TYPE_CMDC_LTV   = 0x2,
    DBO_CONTENT_TYPE_CMDC_GROUP = 0x4,
    DBO_CONTENT_TYPE_PVR_LOCAL  = 0x8,
    DBO_CONTENT_TYPE_PVR_GROUP  = 0x10,
    DBO_CONTENT_TYPE_PPS_PVR    = 0x20,
    DBO_CONTENT_TYPE_HEP_PURCHASE_HISTORY = 0x40,
    DBO_CONTENT_TYPE_LAST       = 0xFF
}DBO_CONTENT_TYPE;

typedef enum _DBO_PLUGIN_CACHE_ATTRIB_
{
    DBO_PLUGIN_CACHE_ATTRIB_FREE      = 0x0,
    DBO_PLUGIN_CACHE_ATTRIB_ALLOCATED = 0x1,
    DBO_PLUGIN_CACHE_ATTRIB_LOCKED    = 0x2,
    DBO_PLUGIN_CACHE_ATTRIB_LAST      = 0x4
}DBO_PLUGIN_CACHE_ATTRIB;

typedef struct _DBO_CMDC_CACHE_BLOCK_
{
    uint32_t                  start_indx;
    uint32_t                  end_indx;
    SYSTEMSTRING_Handle       start_indx_locator;
    SYSTEMSTRING_Handle       end_indx_locator;
    DBO_PLUGIN_CACHE_ATTRIB   attribute;
}DBO_CMDC_CACHE_BLOCK;

/* OD CMDC Internal Data Structure */
typedef struct _DBO_CMDC_SEARCH_INFO_
{
    CMDC_API_Request_Handle     cmdc_request_handle;
    CMDC_API_Retrieval_Type_t   retrieval_type;
    uint32_t                    request_direction;
    uint32_t                    request_indx;
    DBO_CMDC_CACHE_BLOCK        cache_block[DBO_CMDC_MAX_NUM_OF_CACHE_BLOCKS];
    SYSTEMALARM_ALARM_HANDLE    alarm_hdl;
}DBO_CMDC_SEARCH_INFO;

typedef struct _basic_metadata_info_
{
    DBP_CONTENT_REQUEST content_request;
    DBP_CONTENT_RESULT  content_result;
    EMD_PLANNER_PROP    pvr_prop_id[BASIC_METADATA_INFO_FILTER_PROPS];
    EMD_PLANNER_PROP    pvr_prop_id_grp[NUM_BASIC_METADATA_GROUP_QUERY_PROPS];
    DBP_CONTENT_PROPERTY        ppvr_property[1];
    DBP_CONTENT_RES_PROP_VALUE  *ppvr_result_prop;
    DBP_CONTENT_RES_PROP_VALUE  *ppvr_result_prop_grp;
    ULONG                       num_of_elements;
    DBP_CONTENT_ELEMENT         filter_content_element;
} BASIC_METADATA_INFO;


typedef struct _DBO_PVR_PPVR_SEARCH_INFO_{
    ULONG                   filter_str_len;
    UBYTE                   *filter_str;
    UBYTE                   *sql_str;       /* Either sql_str or filter str is valid; not both */
    ULONG                   uncollapsed_filter_str_len;
    UBYTE                   *uncollapsed_filter_str; /* To preserve the query string for group content*/
    ULONG                   num_of_search_results;
    ULONG                   num_of_objects_written;
    ULONG                   num_of_request_result;
    int                     search_req_type;   /* SEARCH_REQ_TYPES */
    BASIC_METADATA_INFO     basic_metadata_info;
    GSA_GROUP_TYPE_FLAG     collapsing_group_mask;
    BOOLEAN is_utf8_conv_reqd;
}DBO_PPVR_SEARCH_INFO;

/* OD PPS Internal Data Structure */
#ifdef ENABLE_NPVR_SUPPORT
typedef struct _DBO_PPS_CACHE_BLOCK_
{
    uint32_t                  start_indx;
    uint32_t                  end_indx;
    SYSTEMSTRING_Handle       next_page_url;
    SYSTEMSTRING_Handle       prev_page_url;
    DBO_PLUGIN_CACHE_ATTRIB   attribute;
}DBO_PPS_CACHE_BLOCK;

typedef struct _DBO_PPS_SEARCH_INFO_
{
    PPSC_API_REQUEST_HANDLE     pps_request_handle;
    PPSC_API_REQUEST_TYPE       request_type;
    SYSTEMALARM_ALARM_HANDLE    alarm_hdl;
    PPSC_TAG                    user_tag;
    uint32_t                    request_indx;
    uint32_t                    resp_count;
    DBO_PPS_CACHE_BLOCK         cache_block[DBO_PPS_MAX_NUM_OF_CACHE_BLOCKS];
}DBO_PPS_SEARCH_INFO;
#endif

#ifdef FEATURE_GSA_PURCHASE_HISTORY
typedef struct _DBO_HEP_CACHE_BLOCK_
{
    uint32_t                  start_indx;
    uint32_t                  end_indx;
    uint32_t                  prev_page_num;
    uint32_t                  next_page_num;
    DBO_PLUGIN_CACHE_ATTRIB   attribute;
}DBO_HEP_CACHE_BLOCK;

typedef struct _DBO_HEP_SEARCH_INFO_
{
    CMDC_HEP_API_RequestHandle_t hep_request_handle;
    CMDC_HEP_API_RetrievalType_t hep_request_type;
    CMDC_HEP_API_UserTag_t       user_tag;
    SYSTEMALARM_ALARM_HANDLE     alarm_hdl;
    uint32_t                     request_indx;
    uint32_t                     resp_count;
    DBO_HEP_CACHE_BLOCK          cache_block[DBO_HEP_MAX_NUM_OF_CACHE_BLOCKS];
}DBO_HEP_SEARCH_INFO;
#endif


typedef struct _DBO_SEARCH_PLUGIN_INTERNAL_
{
    void                            *session_info;
    /* create search information */
    DBO_SEARCH_STATUS               search_status;
    ULONG                           total_available_results;
    /* stop status */
    DBO_SEARCH_STOP_STATUS          stop_status;
    /* perform search information */
    DBO_SEARCH_RETRIEVAL_STATUS     retrieval_status;
    ULONG                           retrieved_count;
    ULONG                           start_index;
    ULONG                           nb_elem;
    /* destroy status */
    DBO_SEARCH_DESTROY_STATUS       destroy_status;
    sqlite3_stmt                    *insert_prep_stmt_handle;
    sqlite3                         *db_context;
    UBYTE                           is_data_from_main_db;
    union
    {
        DBO_CMDC_SEARCH_INFO        cmdc_search_info;
        DBO_PPVR_SEARCH_INFO        ppvr_search_info;
#ifdef ENABLE_NPVR_SUPPORT
        DBO_PPS_SEARCH_INFO         pps_search_info;
#endif
#ifdef FEATURE_GSA_PURCHASE_HISTORY
        DBO_HEP_SEARCH_INFO         hep_search_info;
#endif
    } plugin;
    ULONG                           jump_index;
}DBO_SEARCH_PLUGIN_INTERNAL;

typedef struct _DBO_SEARCH_PLUGIN_INFO_
{
    DBO_PLUGIN_TYPE             plugin_type;
    DBO_CONTENT_TYPE            content_type;
    ULONG                       retrieval_offset;
    ULONG                           retrieved_searchdb_results_count;   /*Count of plugin specific results retrieved on previous search from global_search_db. */
    DBO_SEARCH_PLUGIN_INTERNAL  dbo_plugin_internal;
}DBO_SEARCH_PLUGIN_INFO;

typedef void (*DBO_ThreadHandler)(void *handler_param);

typedef struct _DBO_PLUGIN_PL_CREATE_SEARCH_REQ_
{
    DBO_SEARCH_PLUGIN_INFO  *plugin_info;
}DBO_PLUGIN_PL_CREATE_SEARCH_REQ;

typedef struct _DBO_PLUGIN_PL_PERFORM_SEARCH_REQ_
{
    DBO_SEARCH_PLUGIN_INFO  *plugin_info;
}DBO_PLUGIN_PL_PERFORM_SEARCH_REQ;

typedef struct _DBO_PLUGIN_PL_DESTROY_SEARCH_REQ_
{
    DBO_SEARCH_PLUGIN_INFO  *plugin_info;
}DBO_PLUGIN_PL_DESTROY_SEARCH_REQ;

typedef struct _DBO_PLUGIN_PL_START_AUTOCOMPLETE_REQ_
{
    DBO_SEARCH_PLUGIN_INFO  *plugin_info;
}DBO_PLUGIN_PL_START_AUTOCOMPLETE_REQ;

typedef struct _DBO_PLUGIN_PL_STOP_AUTOCOMPLETE_REQ_
{
    DBO_SEARCH_PLUGIN_INFO  *plugin_info;
}DBO_PLUGIN_PL_STOP_AUTOCOMPLETE_REQ;

typedef struct _DBO_PLUGIN_PL_DESTROY_AUTOCOMPLETE_REQ_
{
    DBO_SEARCH_PLUGIN_INFO  *plugin_info;
}DBO_PLUGIN_PL_DESTROY_AUTOCOMPLETE_REQ;

typedef struct _DBO_PLUGIN_CLASS_
{
    SYSTEMITC_API_QUEUE *queue_handle;
    DBO_ThreadHandler   create_search_handler;
    DBO_ThreadHandler   perform_search_handler;
    DBO_ThreadHandler   destroy_search_handler;
    DBO_ThreadHandler   start_autocomplete_handler;
    DBO_ThreadHandler   stop_autocomplete_handler;
    DBO_ThreadHandler   destroy_autocomplete_handler;
}DBO_PLUGIN_CLASS;

/*******************************************************************************
 *
 *  Function Name : DBO_SearchPluginAsyncNotifyCallback
 *  Description   : This is the callback that is invoked by all plugins for
 *                  notifying search related events asynchronously to DBO Task.
 *                  This function takes the events from respective plugins and
 *                  posts them to DBO Task for further processing.
 *  Parameters    : [in]event - asynchrnous search event from plugin.
 *                  Refer DBO_SEARCH_PLUGIN_ASYNC_EVENT for list of events.
 *                  [in]plugin_info - data structures related to plugin, which
 *                  invoked this callback.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if plugin asynchronous event successfully
 *                  posted to DBO Task.
 *                  DP_API_STATUS_NOT_OK - if failed to post asynchronous event
 *                  to DBO Task.
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_SearchPluginAsyncNotifyCallback(
                                    DBO_SEARCH_PLUGIN_ASYNC_EVENT   event,
                                    DBO_SEARCH_PLUGIN_INFO          *plugin_info
                                    );

#endif /* _DBO_PLUGIN_IF_H_ */

