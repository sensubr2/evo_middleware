/*****************************************************************************
*  Copyright (c) 2009  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : GSE
*  Task/Module Name    :
*  File Name           : gse.h
*  Author              : Felix J/Chethan R
*  Originated          :
*
*  Description         : Interface of the GSE Engine
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#ifndef _GSA_INT_H_
#define _GSA_INT_H_


#define GSA_TASK_ID                                          (0xFC)
#define GSA_EV_NEW_WORK                                      (1U)
#define GSA_EV_STOP_THREAD                                   (2U)

#define GSA_AC_DEFAULT_MAX_SOURCE_RESULT                     (5U)

#define TRUE     ((unsigned char)1)
#define FALSE    ((unsigned char)0)

#define GSA_SINGLE_PLUGIN_VALUE               (1U)
#define GSA_NO_PLUGIN_VALUE                   (0U)

#define GSA_ZERO_NUMBER_OF_RESULTS            (0U)
#define GSA_ZERO_START_INDEX                  (0U)
#define GSA_ZERO_SKIP_VALUE                   (0)

#define GSA_INS_FILE_LINE __FILE__,__LINE__

#define __OUT__
#define __IN__
#define __INOUT__


/* Instances */
typedef uint32_t GSA_COLLATOR_INSTANCE;
typedef uint32_t GSA_PLUGINMGR_INSTANCE;
#ifdef ENABLE_LP64_SUPPORT
typedef uintptr_t GSA_LISTMGR_INSTANCE;
#else
typedef uint32_t GSA_LISTMGR_INSTANCE;
#endif
typedef uint32_t GSA_SESSIONMGR_SEARCH_INSTANCE;
typedef uint32_t GSA_SESSIONMGR_QUERY_INSTANCE;
typedef uint32_t GSA_SESSIONMGR_AUTOCOMPLETE_INSTANCE;


typedef enum _gsa_payload_type_
{
    GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_INVALID,
    GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_START_SEARCH,
    GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_STOP_SEARCH,
    GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_CLOSE_SEARCH,
    GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_RETRIEVE_RESULTS,
    GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_RETRIEVE_TIMEOUT,
    GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_PMGR_STOP_SEARCH,
    GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_PMGR_NOTIFY_RESULTS,
    GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_PMGR_RETRIEVE_RESULTS,
    GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_AC_CREATE_SESSION,
    GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_AC_START_SEARCH,
    GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_AC_NOTIFY_RESULTS,
    GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_AC_COLLATE,
    GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_AC_STOP,
    GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_AC_TIMEOUT,
    GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_AC_RESET_RESULT_INDEX,
    GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_AC_DESTROY_SESSION,
    GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_START_PARAM_QUERY,
    GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_PARAM_QUERY_SUCCESS,
    GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_PARAM_QUERY_FAILED,
    GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_START_PARAM_QUERY_NOTIFY,
    GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_RETRIEVE_QUERY_VALUES,
    GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_CLOSE_PARAM_QUERY,
    GSA_INT_WORKER_THREAD_PAYLOAD_TYPE_AC_RESET_RESULT_INDEX_TO_END
}GSA_INT_WORKER_THREAD_PAYLOAD_TYPE;

typedef uint32_t GSA_INTERNAL_STATUS;

typedef enum _gsa_int_availability
{
    GSA_FREE        = 0,
    GSA_ALLOCATED   = 1
}GSA_INT_AVAILABILITY;

typedef enum _gsa_unique_handle_module_id
{
    GSA_INT_MODULE_PLUGIN_MNGR  = 0x00
}GSA_UNIQUE_HANDLE_MODULE_ID;


typedef enum _gsa_boolean
{
    GSA_FALSE,
    GSA_TRUE
}GSA_BOOLEAN;

typedef enum _gsa_search_plugin_retrieval_behaviour
{
    GSA_SEARCH_PLUGIN_RETRIEVAL_BEHAVIOUR_UNDEF = 0x0U,
    GSA_SEARCH_PLUGIN_RETRIEVAL_BEHAVIOUR_SYNC,
    GSA_SEARCH_PLUGIN_RETRIEVAL_BEHAVIOUR_ASYNC,
    GSA_SEARCH_PLUGIN_RETRIEVAL_BEHAVIOUR_LAST_VALUE
}GSA_SEARCH_PLUGIN_RETRIEVAL_BEHAVIOUR;

typedef enum _plugin_retrieval_behaviour
{
    PLUGIN_RETRIEVAL_BEHAVIOUR_UNDEF = 0x0U,
    PLUGIN_RETRIEVAL_BEHAVIOUR_SYNC,
    PLUGIN_RETRIEVAL_BEHAVIOUR_ASYNC,
    PLUGIN_RETRIEVAL_BEHAVIOUR_LAST_VALUE
}PLUGIN_RETRIEVAL_BEHAVIOUR;

typedef void (*GSA_INT_WorkHandler) (GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                     void* pHandler_param);


/* Definitions of the payload structures */
typedef struct _gsa_int_worker_thread_payload_
{
    GSA_INT_WORKER_THREAD_PAYLOAD_TYPE type;
    void* pHandler_param;
    GSA_INT_WorkHandler handler;
}GSA_INT_WORKER_THREAD_PAYLOAD;

 typedef struct _gsa_config_file_values
{
    GSA_SEARCH_PLUGIN_RETRIEVAL_BEHAVIOUR plugin_retrieval_behaviour;
    /* Add New parameters at the end */
}GSA_CONFIG_FILE_VALUES;

#ifdef _GSA_ENABLE_TIME_TRACES_

typedef struct _startsearchtiming
{
    struct timespec time_apiStart;
    struct timespec time_apiEnd;
    struct timespec time_searchFinalCB;
}STARTSEARCH_TIMING;


typedef struct _RetriveTiming
{
    struct timespec time_retrieve_start;
    struct timespec time_retrieve_end;

    struct timespec time_plugin_start_rte;
    struct timespec time_plugin_end_rte;

    int num_plugin_call;

    int    avg_plugin_time_nsec;
    int    avg_gsa_time_nsec;
}RETRIVE_TIMING;


typedef struct _stopsearchtiming
{
    struct timespec time_apiStart;
    struct timespec time_FinalCB;
}STOPSEARCH_TIMING;


typedef struct _close_timing
{
    struct timespec time_apiStart;
    struct timespec time_FinalCB;
}CLOSE_TIMING;

#endif


void* GSA_Task (void *pdata);

SYSTEMUTIL_CTX_Context GSA_INT_Get_Context( void );

#endif
