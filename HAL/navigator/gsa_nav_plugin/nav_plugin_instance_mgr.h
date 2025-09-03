/*****************************************************************************
*  Copyright (c) 2011  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name              : GSA Navigator Plugin
*  Task/Module Name          : Instance manager prototypes
*  File Name                 :
*  Author                    : Megha Gupta
*  Originated                :
*
*  Description               :
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifndef _NAV_PLUGIN_INSTANCE_MGR_H_
#define _NAV_PLUGIN_INSTANCE_MGR_H_

#define NAV_OP_INVALID_HANDLE       (NAV_ULONG)0x00
#define NAV_PLUGIN_INVALID_HANDLE   (uint32_t)0x00


#define NAV_SRH_PLUGIN_MEMORY_POOL_SIZE    (50*1024)
#define NAV_SRH_PGN_CONFIG_FILE          "nav_plugin.cfg"
#define NAV_SRH_PLUGIN_MEMPOOL_SECTION_NAME        "MEMORY_CONFIGURATION"

typedef void* NAV_SRH_SESSION_HANDLE;

#define NAV_ULONG_ZERO                 ((ULONG)0x0)
#define NAV_ULONG_ALLONES               (~NAV_ULONG_ZERO)


#define NAV_SRH_PGN_SSN_INDX_SHIFT     0
#define NAV_SRH_PGN_SSN_INDX_NUM_BITS  8
#define NAV_SRH_PGN_SSN_INDX_MASK       (~((ULONG)0xFF))

#define NAV_SRH_PGN_QUERY_TYPE_SHIFT     8
#define NAV_SRH_PGN_QUERY_TYPE_NUM_BITS  8
#define NAV_SRH_PGN_QUERY_TYPE_MASK      (~((ULONG)0xFF00))

#define NAV_SRH_PGN_SSN_USER_COOKIE_SHIFT     16

#ifndef NAV_PROJ_SRH_PGN_MAX_INSTANCES
#define NAV_SRH_PGN_MAX_INSTANCES             20
#endif

#define NSP_MAX_SEARCH_SESSIONS_PER_PLUGIN       GSA_MAX_SEARCH_SESSIONS
#define NAV_PGN_MAX_SEARCH_SESSIONS             (NSP_MAX_SEARCH_SESSIONS_PER_PLUGIN * NAV_SRH_PGN_MAX_INSTANCES)



/*********SEARCH SESSION STATES START****************/

#define NAV_SRH_SSN_STATE_UNDEF            0x00   /*!< @brief Undefined. */
#define NAV_SRH_SSN_STATE_INITIALISED      0x01   /*Plugin is registered with GSA*/
#define NAV_SRH_SSN_STATE_ACTIVE           0x10   /*Search session active on plugin*/
#define NAV_SRH_SSN_STATE_CLOSE_PENDING    0x20   /*Associated Server has gone down but some search session is active*/
#define NAV_SRH_SSN_STATE_DESTROY_PENDING  0x40

/*********SEARCH SESSION STATES END****************/


/*********PLUGIN INSTANCE STATES START****************/

#define NAV_SRH_PGN_INSTANCE_STATE_INITIALISED    0x01   /*Plugin is registered with GSA*/
/*CQ1477913 : RootContainerBrowse*/
#define NAV_SRH_PGN_INSTANCE_STATE_BROWSE_IN_PROGRESS    0x20
#define NAV_SRH_PGN_INSTANCE_STATE_DEINIT_PENDING 0x40   /*Associated Server has gone down but some search session is active*/

/*********PLUGIN INSTANCE STATES END****************/


typedef enum NAV_VAL_TYPE_
{
    VAL_INVALID,
    VAL_INT,
    VAL_STR_PLAIN,
    VAL_STR_SYS,
    VAL_AGGR
}NAV_VAL_TYPE;

typedef struct NAV_PGN_MGR_HANDLE_NEW_DEVICE_PAYLOAD_
{
    NAV_ULONG device_id;
    NAV_PARTIAL_DEVICE_INFO* pPartial_dev_info;
}NAV_PGN_MGR_HANDLE_NEW_DEVICE_PAYLOAD;

typedef struct NAV_SRH_PGN_LIST_INFO_
{
    NAV_UINT32   start_indx;
    NAV_ULONG   num_results_rcvd;
    void*      mem_handle;
}NAV_SRH_PGN_LIST_INFO;

typedef enum NAV_PGN_INT_PGNINSTANCE_COMPARE_CRITERIA_
{
    NAV_PGN_PGNINSTANCE_COMPARE_CRITERIA_INVALID = 0,
    NAV_PGN_PGNINSTANCE_COMPARE_CRITERIA_SERVERUDN,
    NAV_PGN_PGNINSTANCE_COMPARE_CRITERIA_DEVICEID,
    NAV_PGN_PGNINSTANCE_COMPARE_CRITERIA_GSA_REGISTRATION_HANDLE,
    NAV_PGN_PGNINSTANCE_COMPARE_CRITERIA_MAX
} NAV_PGN_INT_PGNINSTANCE_COMPARE_CRITERIA;


typedef enum NAV_PGN_INT_PGNINSTANCE_FOUND_STATUS_
{
    NAV_PGN_PGNINSTANCE_FOUND_STATUS_INVALID = 0,
    NAV_PGN_PGNINSTANCE_FOUND_STATUS_FOUND_NEW,
    NAV_PGN_PGNINSTANCE_FOUND_STATUS_FOUND_MATCHING,
    NAV_PGN_PGNINSTANCE_FOUND_STATUS_NOTFOUND,
    NAV_PGN_PGNINSTANCE_FOUND_STATUS_MAX
} NAV_PGN_INT_PGNINSTANCE_FOUND_STATUS;


typedef enum NAV_PGN_INSTANCE_MGR_SERVERTYPE_
{
    NAV_PGN_INSTANCE_MGR_SERVERTYPE_INVALID = 0,
    NAV_PGN_INSTANCE_MGR_SERVERTYPE_MEDIASHARE,
    NAV_PGN_INSTANCE_MGR_SERVERTYPE_MRDVR,
    NAV_PGN_INSTANCE_MGR_SERVERTYPE_MAX,
}NAV_PGN_INSTANCE_MGR_SERVERTYPE;

typedef enum NAV_PGN_INT_HANDLE_STATUS_
{
    NAV_PGN_HANDLE_FREE        = 0,
    NAV_PGN_HANDLE_ALLOCATED   = 1
}NAV_PGN_INT_HANDLE_STATUS;

typedef struct NAV_PGN_UNIQUE_HANDLE_
{
    NAV_PGN_INT_HANDLE_STATUS state;
    uint32_t             unique_handle;     /* Unique handle associated - To help verify */
    void                 *real_handle;         /* Real handle - This will be returned after decoding */
}NAV_PGN_UNIQUE_HANDLE;


typedef enum NAV_SRH_PGN_SSN_LIST_TYPE_
{
    NAV_SRH_PGN_SSN_LIST_TYPE_UNDEF,                /*!< @brief Undefined Search Status. */
    NAV_SRH_PGN_SSN_LIST_TYPE_SEARCH_NAVLIST,
    NAV_SRH_PGN_SSN_LIST_TYPE_RETRIEVE_NAVLIST,
    NAV_SRH_PGN_SSN_LIST_TYPE_DLIST,
    NAV_SRH_PGN_SSN_LIST_TYPE_CACHE_NAVLIST,
    NAV_SRH_PGN_SSN_LIST_TYPE_MAX            /*!< @brief Search Initiated.*/
}NAV_SRH_PGN_SSN_LIST_TYPE;

typedef enum NAV_SRH_PGN_QUERY_TYPE_
{
    NAV_SRH_PGN_QUERY_TYPE_UNDEF,                /*!< @brief Undefined Search Status. */
    NAV_SRH_PGN_QUERY_TYPE_SEARCH,
    NAV_SRH_PGN_QUERY_TYPE_RETRIEVE,
    NAV_SRH_PGN_QUERY_TYPE_MAX            /*!< @brief Search Initiated.*/
}NAV_SRH_PGN_QUERY_TYPE;

typedef enum NAV_PLUGIN_SEARCH_QUERY_STATE_
{
    NAV_PLUGIN_SEARCH_QUERY_STATE_UNDEF,                /*!< @brief Undefined Search Status. */
    NAV_PLUGIN_SEARCH_QUERY_STATE_IN_PROGRESS,            /*!< @brief Search Initiated.*/
    NAV_PLUGIN_SEARCH_QUERY_STATE_STOPPED,
    NAV_PLUGIN_SEARCH_QUERY_STATE_NONE,
    NAV_PLUGIN_SEARCH_QUERY_STATE_LAST_VALUE            /*!< @brief Last value of Search Status. */
}NAV_PLUGIN_SEARCH_QUERY_STATE;

typedef enum NAV_PLUGIN_RETRIEVE_QUERY_STATE_
{
    NAV_PLUGIN_RETRIEVE_QUERY_STATE_UNDEF,                /*!< @brief Undefined Search Status. */
    NAV_PLUGIN_RETRIEVE_QUERY_STATE_IN_PROGRESS,            /*!< @brief Search Initiated.*/
    NAV_PLUGIN_RETRIEVE_QUERY_STATE_NONE,
    NAV_PLUGIN_RETRIEVE_QUERY_STATE_LAST_VALUE            /*!< @brief Last value of Search Status. */
}NAV_PLUGIN_RETRIEVE_QUERY_STATE;

typedef enum NAV_SRH_PGN_RESULTS_STATE_
{
    NAV_SRH_PGN_RESULTS_STATE_UNDEF,                /*!< @brief Undefined Search Status. */
    NAV_SRH_PGN_RESULTS_STATE_OK,     /*received total count in case of search query; sufficient results in case of retrieval*/
    NAV_SRH_PGN_RESULTS_STATE_STEPPING,
    NAV_SRH_PGN_RESULTS_STATE_NOT_OK,
    NAV_SRH_PGN_RESULTS_STATE_MAX            /*!< @brief Search Initiated.*/
}NAV_SRH_PGN_RESULTS_STATE;

/*CQ1477913 : RootContainerBrowse*/
typedef enum NAV_SRH_PGN_ATTRIBUTE_
{
    NAV_SRH_PGN_ATTRIBUTE_UNDEF,                /*!< @brief Undefined Search Status. */
    NAV_SRH_PGN_ATTRIBUTE_DEVICE_ID,     /*received total count in case of search query; sufficient results in case of retrieval*/
    NAV_SRH_PGN_ATTRIBUTE_PVR_CONTAINER_ID,
    NAV_SRH_PGN_ATTRIBUTE_MAX            /*!< @brief Search Initiated.*/
}NAV_SRH_PGN_ATTRIBUTE;

typedef struct NAV_SRH_PGN_QUERY_STATE_
{
    NAV_SRH_PGN_RESULTS_STATE query_results_state;
    union
    {
        NAV_PLUGIN_SEARCH_QUERY_STATE   searchq_state;
        NAV_PLUGIN_RETRIEVE_QUERY_STATE retrieveq_state;
    }query_state;                              /*!< @brief Data to set. */
}NAV_SRH_PGN_QUERY_STATE;


typedef struct NAV_SRH_PGN_SEARCH_SSN_STATE_
{
    NAV_SRH_PGN_QUERY_STATE search_query_state;
    NAV_SRH_PGN_QUERY_STATE retrieve_query_state;
}NAV_SRH_PGN_SEARCH_SSN_STATE;

typedef struct  NAV_SRH_PGN_PROP_
{
    char* server_udn;
    char* search_capabilities;
    char* sort_capabilities;
}NAV_SRH_PGN_PROP;


typedef struct  NAV_SRH_PGN_INSTANCE_
{
    NAV_ULONG device_id;
    uint8_t  reference_count;
    NAV_PGN_INSTANCE_MGR_SERVERTYPE server_type;
    BOOLEAN is_initialised;
    NAV_UINT32 pgn_state;
    GSA_PLUGIN_HANDLE pgn_reg_handle;
    uint32_t num_active_search_session;
    NAV_SRH_SESSION_HANDLE   search_session;
    NAV_SRH_PGN_PROP pgn_prop;
    NAV_UBYTE pvr_container_id[NAV_MAX_STR_LEN];/*CQ1477913 : RootContainerBrowse*/
}NAV_SRH_PGN_INSTANCE;


typedef struct  NAV_PLUGINTYPE_PROPERTY_
{
    NAV_OPERATION_HANDLE original_disc_handle;

}NAV_PLUGINTYPE_PROPERTY;

typedef struct NAV_SRH_PGN_SEARCH_SESSION_
{
    NAV_SRH_PGN_INSTANCE*           pgn_instance_handle;
    NAV_OPERATION_HANDLE           pgn_srh_session_handle;

    uint8_t reference_count;

    /*GSA handles maintained by searchs ession*/
    GSA_PARAMETER_BAG                       input_params;
    GSA_SEARCH_CONFIGURATIONS*      nsp_nav_gsa_srhconfig;
    GSA_PLUGIN_CB_SEARCH_STATUS_NOTIFY_FN   nsp_nav_search_status_notify_cb;
    GSA_PLUGIN_USER_CTX                     search_user_ctxt;

    NAV_SRH_PGN_SEARCH_SSN_STATE         search_ssn_state;
    NAV_UINT32                    ssn_state;

    PARAMBAG_PARAMETER_BAG          nsp_nav_search_parambag;

    NAV_UINT32  indx_in_searchserver_info_list;
    NAV_USHORT time_out_limit;
    NAV_UINT32 partial_threshold;
    NAV_ULONG max_results_reqd;

    /*For the search query*/
    NAV_UINT32 current_search_index;
    NAV_ULONG total_num_of_matches; /*OUT */

    /*Set during retrieve results call*/
    NAV_ULONG asked_num_results;
    NAV_UINT32 current_retrieval_index;

    /*Parambag handles to be freed only when search session is closed*/
    NAV_SEARCH_SEARCH_CRITERIA* pNav_srh_crit;
    NAV_SEARCH_SORT_CRITERIA*   pNav_sort_crit;
    NAV_SEARCH_REQD_ASSET_TYPE* pNav_srh_assettypes;
    NAV_SEARCH_REQD_FILTERS* pNav_srh_filters;

    NAV_SRH_PGN_LIST_INFO   nsp_dlist_result_info;
    NAV_SRH_PGN_LIST_INFO   nsp_search_navlist;
    NAV_SRH_PGN_LIST_INFO   nsp_retrieve_navlist;
    NAV_BOOL                cache_scope;
    NAV_SRH_PGN_LIST_INFO   nsp_cache_navlist; /*To cache first set opf resutls*/

    NAV_SRH_SESSION_HANDLE   srh_ssn_next;
}NAV_SRH_PGN_SEARCH_SESSION;

/*ULive01461654*/
typedef struct _discovery_status_update_cb
{
    NAV_OPERATION_HANDLE  session_handle;
    NAV_ULONG device_number;
}NAV_PGN_DISCOVERY_STATUS_UPDATE;


#ifdef ENABLE_SERIES_COLLAPSE_SUPPORT
/*CQ1477913 : RootContainerBrowse*/
#define NAV_PGN_MAX_STREAM_OBJECTS      1

#define NAV_PGN_INVALID_USER_COOKIE    ((NAV_ULONG)~0)

#define NAV_BROWSE_PARAM_VALUE_ZERO  ("0")

#define NAV_BROWSE_PARAM_VALUE_ONE   ("1")

/*Below is the type of stream object that can be craeted; As of now only
browse straem object implementation is in opleace; L:ater on search stream object
can also be created*/
typedef enum NAV_PGN_STREAM_OBJECT_TYPE_
{
    NAV_PGN_STREAM_OBJECT_TYPE_UNDEF,
    NAV_PGN_STREAM_OBJECT_TYPE_BROWSE_ROOT_CONTAINER,
    NAV_PGN_STREAM_OBJECT_TYPE_MAX
}NAV_PGN_STREAM_OBJECT_TYPE;


/*This holds the inforamtion associated with the stream object whenever one is craeted*/
typedef struct NAV_PGN_STREAM_OBJECT_INFO_
{
    NAV_BOOL  in_use;                       /*Whether thje slot is in use*/
    NAV_PGN_STREAM_OBJECT_TYPE strobj_type; /*Type: search / browse*/
    NAV_ULONG       h_str_obj;                /*Handle of the stream object as returned by NAV API*/
}NAV_PGN_STREAM_OBJECT_INFO;


/*This holds the invoke information of the straem object;
One straem object can be invoked for several devices at a time*/
typedef struct NAV_PGN_BROWSE_REQUEST_INFO_
{
    NAV_ULONG                   h_str_obj;                    /*handle if straem object which is invoked.*/
    NAV_ULONG                   device_id;                   /*Device ID on which stream object is invoked*/
    NAV_UBYTE                   device_udn[NAV_MAX_STR_LEN]; /*Device UDN on which stream object is invoked*/
    NAV_ULONG                   user_cookie;                 /*Index in the simultaneous browse request array*/
}NAV_PGN_STREAM_OBJECT_REQUEST_INFO;


#endif

NAV_PGN_INT_STATUS NAV_Plugin_Mgr_GetSearchSessionFromHandle(
                                        NAV_IN NAV_OPERATION_HANDLE hSearch_session,
                                        NAV_OUT NAV_SRH_PGN_SEARCH_SESSION** ppSrh_session);


void NAV_Plugin_Mgr_DestroySearchSession(
                                        NAV_IN  NAV_SRH_PGN_INSTANCE *pPgn_instance,
                                        NAV_IN  NAV_SRH_PGN_SEARCH_SESSION *psearch_session);



#ifdef NAV_MEMORY_LEAK_ANALYSIS

extern void* NAV_Plugin_Malloc_Dbg(uint32_t size, char* file_name, NAV_ULONG line_no);
void *NAV_Plugin_SysCtxMalloc(uint32_t size);
SYSTEM_STATUS NAV_Plugin_SysCtxFree(void *ptr);

#define NAV_Plugin_Malloc(X)  NAV_Plugin_Malloc_Dbg((X), __FILE__, __LINE__)



#else

void *NAV_Plugin_Malloc(uint32_t size);

#endif


SYSTEM_STATUS NAV_Plugin_Free(void *ptr);

void NAV_Plugin_ShutDown(void);
NAV_API_STATUS NAV_Plugin_Init(void);

NAV_OPERATION_HANDLE NAV_Plugin_Mgr_GetNAVSessionHandle(void);
SYSTEMUTIL_CTX_Context NAV_Plugin_Mgr_GetPluginContext(void);


void NAV_Plugin_Mgr_RetrieveSyncSemPost (void);
NAV_UINT32 NAV_Plugin_Mgr_RetrieveSyncSemPend(NAV_USHORT timeout);


NAV_PGN_INT_STATUS NAV_Plugin_Mgr_InitSearchSession(
                                        NAV_IN NAV_SRH_PGN_INSTANCE *pPgn_instance,
                                        NAV_IN NAV_SRH_PGN_SEARCH_SESSION  **psearch_session);


NAV_PGN_INT_PGNINSTANCE_FOUND_STATUS NAV_Plugin_Mgr_GetFreeOrMatchingInstance(
                                                    NAV_IN NAV_PGN_INT_PGNINSTANCE_COMPARE_CRITERIA find_criteria,
                                                    NAV_IN void*   reference_data,
                                                    NAV_OUT NAV_SRH_PGN_INSTANCE** pgn_instance);

BOOLEAN NAV_Plugin_Mgr_FetchMatchingInstance(
                                        NAV_IN NAV_PGN_INT_PGNINSTANCE_COMPARE_CRITERIA find_criteria,
                                        NAV_IN void*   reference_data,
                                        NAV_OUT NAV_SRH_PGN_INSTANCE** pgn_instance);

void NAV_Plugin_Mgr_SetSearchSessionState(
                    NAV_SRH_PGN_SEARCH_SESSION*   pSrh_session,
                    NAV_UINT32 ssn_state);

void NAV_Plugin_Mgr_ReSetSearchSessionActiveState(
                        NAV_SRH_PGN_SEARCH_SESSION*   pSrh_session);

void NAV_Plugin_Mgr_LeaveSearchSession(
                        NAV_SRH_PGN_SEARCH_SESSION*   pSrh_session);

void NAV_Plugin_Mgr_LeavePluginInstance(
                        NAV_SRH_PGN_INSTANCE*   pPgn_instance);

NAV_PGN_INT_STATUS NAV_Plugin_Mgr_GetPartialDeviceInfo(
                                        NAV_IN  NAV_OPERATION_HANDLE session_handle,
                                        NAV_IN  NAV_ULONG device_id,
                                        NAV_OUT NAV_PARTIAL_DEVICE_INFO* pPartial_dev_info);



NAV_API_STATUS NAV_Plugin_Mgr_Init(void);

NAV_OPERATION_HANDLE NAV_Plugin_Mgr_GetNAVDiscoveryHandle(void) ;

NAV_OPERATION_HANDLE NAV_Plugin_GetDiscSessionIDByServerType(NAV_PGN_INSTANCE_MGR_SERVERTYPE server_type);

void NAV_Plugin_SetDiscSessionIDByServerType(NAV_PGN_INSTANCE_MGR_SERVERTYPE server_type,
                                             NAV_OPERATION_HANDLE session_handle);
#endif
