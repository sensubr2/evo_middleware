/*****************************************************************************
*  Copyright (c) 2001       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : MH Core
*  Task/Module Name    : MHC Internal header file
*  File Name           : mhc_internal.h
*  Author              : Ramesh Babu P
*  Originated          : 05/11/2008
*
*  Description         : All MHC Internal defines, enums, structures and
*                        function prototype
*
******************************************************************************/
#ifdef __cplusplus

extern "C" {

#endif

#ifndef __INC_MHC_INTERNAL__
#define __INC_MHC_INTERNAL__

/* For fixing Warning Type - [-Wpointer-to-int-cast] */
#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif

#include "memman_api.h"
#include "mhc_port.h"
#include "systemalarm.h"
#include "apimhc.h"

/*****************************************************************************
*                               Defines Area                             *
*****************************************************************************/

/* Mutex lock and unlock for interface */
#define MHC_IF_LOCK()   SYSTEMUTIL_THR_MutexLock(&g_mhc_mutex_if)
#define MHC_IF_UNLOCK() SYSTEMUTIL_THR_MutexUnlock(&g_mhc_mutex_if)

/*! \brief Max array index */
#define MHC_SECTION_BIT_ARRAY_INDEX (8)

/*! Used for IF init and term */
#define MAX_VALUE_OF_USHORT 65535

/* decimal - 255 - maximum value for 8bit data for last_section_number  */
#define MHC_MAX_LAST_SECTION_NUMBER (0xFF)

/* This update state using a common mutext */
#if DIAG_DEBUG_LEVEL >= 2

#define MHC_UPDATE_STATE(element, new_state, handle_type, handle) \
    MHC_DEBUG_UpdateState((handle_type), (handle), (element), (new_state)); \
    (element) = (new_state);

#else /* ! (DIAG_DEBUG_LEVEL >= 2) */

#define MHC_UPDATE_STATE(element, new_state, handle_type, handle) \
    (element) = (new_state);

#endif /* DIAG_DEBUG_LEVEL >= 2 */

#define MHC_COMP_ID_NONE        (0u)
#define MHC_ID_NONE             (0u)

/* Return type used for internal status. */
typedef uint32_t    MHC_INT_STATUS;

/* MHC Internal error status */
#define MHC_INT_STATUS_OK               (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID_NONE, MHC_ID_NONE, MHC_SEVERITY_NONE, 0u))   /* Success */

#define MHC_INT_STATUS_NOT_OK           (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID_NONE, MHC_ID_NONE, MHC_SEVERITY_SEVERE, 1u)) /* Failure for unspecified reason */
#define MHC_INT_STATUS_INVALID_PARAM    (MHC_MAKE_COMPONENT_STATUS(MHC_COMP_ID_NONE, MHC_ID_NONE, MHC_SEVERITY_SEVERE, 2u)) /* Invalid parameter passed */

/*********************************************************
*            MHC Diagnostics Configuration Area          *
*********************************************************/
    /* Macro to get file name */
#define MHC_FILE_NAME __FILE__

    /* Macro to get line number */
#define MHC_LINE_NUMBER __LINE__

/*! \brief Internal macros to increase readability. */
#define MHC_TRACE_INFO       g_mhc_logging_id

/*******************************************************************************
*   MHC DIAG helpers                                                           *
*******************************************************************************/

/* Function entry/exit */
#define MHC_LOG_FN    __DIAG_FUNCTION
#define MHC_LOG_FN_ENTRY(f) DIAG_DECLARE_FUNCTION(f); DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO)

#define MHC_LOG_FN_EXIT(m)  DIAG_LOG_FN_EXIT(MHC_DIAG_ID, (m));
#define MHC_LOG_FN_EXITD(v) DIAG_LOG_RETURN(MHC_DIAG_ID, ("%d", (v))); DIAG_LOG_FN_EXIT(MHC_TRACE_INFO, (v));
#define MHC_LOG_FN_EXITI(v) DIAG_LOG_RETURN(MHC_DIAG_ID, ("%i", (v))); DIAG_LOG_FN_EXIT(MHC_TRACE_INFO, (v));
#define MHC_LOG_FN_EXITU(v) DIAG_LOG_RETURN(MHC_DIAG_ID, ("%u", (v))); DIAG_LOG_FN_EXIT(MHC_TRACE_INFO, (v));
#define MHC_LOG_FN_EXITP(v) DIAG_LOG_RETURN(MHC_DIAG_ID, ("0x%p", (v))); DIAG_LOG_FN_EXIT(MHC_TRACE_INFO, 0u);
#define MHC_LOG_FN_EXITS(v) DIAG_LOG_RETURN(MHC_DIAG_ID, ("%s", (v))); DIAG_LOG_FN_EXIT(MHC_TRACE_INFO, (v));
#define MHC_LOG_FN_EXITX(v) DIAG_LOG_RETURN(MHC_DIAG_ID, ("0x%08X", (v))); DIAG_LOG_FN_EXIT(MHC_TRACE_INFO, (v));
#define MHC_LOG_FN_EXITB(v) DIAG_LOG_RETURN(MHC_DIAG_ID, ("%d", (v))); DIAG_LOG_FN_EXIT(MHC_TRACE_INFO, ((true == (v))?1u:0u));
#define MHC_LOG_FN_EXITV()  DIAG_LOG_RETURN(MHC_DIAG_ID, ("void")); DIAG_LOG_FN_EXIT(MHC_TRACE_INFO, 0u);

/* DIAG debug messages */
#ifdef IVP_MHC_DEBUG_WITH_PRINTF
#define MHC_LOG_ERROR(m)    printf("[MHC]: :: %s:%s():%d: ERR: ",__FILE__,__FUNCTION__,__LINE__); printf m; printf("\n");
#define MHC_LOG_WARN(m)     printf("[MHC]: :: %s:%s():%d: WRN: ",__FILE__,__FUNCTION__,__LINE__); printf m; printf("\n");
#define MHC_LOG_FATAL(m)    printf("[MHC]: :: %s:%s():%d: FTL: ",__FILE__,__FUNCTION__,__LINE__); printf m; printf("\n");
#define MHC_LOG_INFO(m)     printf("[MHC]: :: %s:%s():%d: ",__FILE__,__FUNCTION__,__LINE__); printf m; printf("\n");
#define MHC_LOG_PARAMS(m)   printf("[MHC]: :: %s:%s():%d: PRMS: ",__FILE__,__FUNCTION__,__LINE__); printf m; printf("\n");
#else
#define MHC_LOG_ERROR(m)    DIAG_LOG_ERROR(MHC_DIAG_ID, m)
#define MHC_LOG_WARN(m)     DIAG_LOG_WARN(MHC_DIAG_ID, m)
#define MHC_LOG_FATAL(m)    DIAG_LOG_FATAL(MHC_DIAG_ID, m)
#define MHC_LOG_INFO(m)     DIAG_LOG_INFO(MHC_DIAG_ID, m)
#define MHC_LOG_PARAMS(m)   DIAG_LOG_PARAMS(MHC_DIAG_ID, m)
#endif

/*****************************************************************************
*                               Enumaration Area                             *
*****************************************************************************/

/*
 * Enumeration is to hold the various states of a client.
 * Each clinet has its own state.
 */
typedef enum _MHC_CLIENT_STATE_
{
    MHC_CLIENT_STATE_INVALID = 0 ,   /* 0. Invalid state of client*/
    MHC_CLIENT_STATE_IDLE = 1,      /* 1. Client is not enabled, it free slot
                                      that can be used */
    MHC_CLIENT_STATE_CREATED = 2,   /* 2. Client is created and all the required
                                      resources are allocated. Ready to use or
                                      running state of a Clinet. */
    MHC_CLIENT_STATE_DELETE_REQUEST_IN_PROGRESS = 3
                                    /* 3. Client enters this state due to explicit
                                      Clinet destroy request from client.
                                      Client is deleted, shall not be used any
                                      time. Here MHC is trying to free all the
                                      resources held by a Clinet. Once Clinet is
                                      deleted respective client will be informed
                                      about the status via listener. */
} MHC_CLIENT_STATE;

/*
 * Enumeration is to hold the various states of a session.
 * Each session has its own state.
 */
typedef enum _MHC_SESSION_STATE_
{
    MHC_SESSION_STATE_INVALID = 0,   /* 0. Invalid state of session*/
    MHC_SESSION_STATE_IDLE = 1,      /* 1. Session is not enabled, it free slot that
                                       can be used */
    MHC_SESSION_STATE_CREATED = 2,   /* 2. Session is created and all the required
                                       resources are allocated. Ready to use or
                                       running state of a session. */
    MHC_SESSION_STATE_SUSPEND_REQUEST_IN_PROGRESS = 3,/* 3.Suspend request is in
                                                       progress */
    MHC_SESSION_STATE_SUSPENDED= 4,                  /* 4. Session is suspended */
    MHC_SESSION_STATE_RESUME_REQUEST_IN_PROGRESS = 5, /* 5. Resume request is in
                                                        progress */
    MHC_SESSION_STATE_DESTROY_REQUEST_IN_PROGRESS = 6,/* 6. Session enters this state
                                    due to explicit session destroy request from
                                    client.Session is deleted, shall not be used
                                    any time.Here MHC is trying to free all the
                                    resources held by a session. Once session is
                                    deleted respective client will be informed
                                    about the status via listener. */
    MHC_SESSION_STATE_SUSPEND_ON_RESUME = 7 /* 7.Session enters this state when resume
                                    is just posted internally and yet not processed
                                    and suspend is immediately called*/
} MHC_SESSION_STATE;

/*
 * Enumeration is to hold the various states of a module.
 * Each module has its own state.
 */
typedef enum _MHC_MODULE_STATE_
{
    MHC_MODULE_STATE_INVALID = 0,  /* 0. Invalid state*/
    MHC_MODULE_STATE_IDLE = 1,     /* 1. Module is not configured and is free for usage */
    MHC_MODULE_STATE_REQUESTED = 2,/* 2. Module is configured, but not scheduled yet */
    MHC_MODULE_STATE_PENDING = 3,  /* 3. Pending file request as it exceeds the
                                     maximum number of concurrent open files*/
    MHC_MODULE_STATE_SCHEDULED = 4,/* 4. Module's section request is scheduled */
    MHC_MODULE_STATE_UPDATING = 5, /* 5. Module has acquired 1 or more sections and
                                     its in the process of storage */
    MHC_MODULE_STATE_OPENED = 6,   /* 6. Module is acquired and stored, its ready for use */
    MHC_MODULE_STATE_CLOSED = 7,   /* 7. Modlue is in closed state*/
    MHC_MODULE_STATE_DELETE_REQUEST_IN_PROGRESS = 8,
                                   /* 8. Module is in process of deletion, MHC is
                                     trying to free all resources. Once all
                                     delete operation is complete, the status
                                     would be informed to client via listener */
    MHC_MODULE_STATE_SUSPENDED = 10 /* 10. This suspend state */

} MHC_MODULE_STATE;


typedef enum _MHC_CLIENT_NOTIFICATION_STATE_
{
    MHC_CLIENT_NOTIFICATION_STATE_INVALID   = 0,    /* 0. Invalid state */
    MHC_CLIENT_NOTIFICATION_STATE_FOUND     = 1,    /* 1. Found state */
    MHC_CLIENT_NOTIFICATION_STATE_NOT_FOUND = 2     /* 2. Not found state */
} MHC_CLIENT_NOTIFICATION_STATE;

/*****************************************************************************
*                               Structure Area                               *
*****************************************************************************/

/*
 * Notification node of mhc, it stores state and media connection to process the
 * notification state.
 */
typedef struct _MHC_CLIENT_NOTIFICATION_INFO_
{
    struct _MHC_CLIENT_NOTIFICATION_INFO_ *     next;       /* next notification info. */

    MHC_API_MEDIA_CONNECTION                    mc;         /* media connection. */

    MHC_CLIENT_NOTIFICATION_STATE               state;      /* notification state */
} MHC_CLIENT_NOTIFICATION_INFO;

/* MHC Internal client structure to hold all the details of the client */
typedef struct _MHC_INT_CLIENT_INFO_
{
    MHC_API_CLIENT_INFO             info;    /* client info received via API */
    MHC_API_HANDLE                  handle;  /* unique number given to caller as
                                        client handle */
    MHC_CLIENT_STATE                state;   /* client state */
    MHC_CLIENT_NOTIFICATION_INFO *  client_notification_info; /* notification info */
} MHC_INT_CLIENT_INFO;

/* MHC Internal session structure to hold all the details of the session */
typedef struct _MHC_INT_SESSION_INFO_
{
    MHC_API_SESSION_INFO    info;   /* session info received via API */
    MHC_API_HANDLE          handle; /* unique number given to caller as
                                       session handle */
    MHC_SESSION_STATE       state;  /* session state */
    MHC_API_HANDLE          appln_container_handle;
    uint16_t                num_open_file_requests; /* Currently opened files
                                                       for a session */
    uint16_t                block_size;   /* as found in RC for that Application */
    uint32_t                flag;   /* Internal flag for session */
    MHC_API_TAG      request_handle;  /* Session level request handle for open_Filter_acquisition */
} MHC_INT_SESSION_INFO;

/* MHC internal cache structure will be used to store the new module data,once all the sections
 * are acquired this data will be copied to the Module info structure*/
typedef struct _MHC_INT_CACHE_MODULE_INFO_
{
    void *                  module_storage_ptr;      /* module Storage pointer to store the new module data*/
    MHC_API_MODULE_SIZE     module_size;             /* module size of the new module*/
    uint8_t                 version;                 /* version */
} MHC_INT_CACHE_MODULE_INFO;

/* MHC Internal module structure to hold all the details of the module */
typedef struct _MHC_INT_MODULE_INFO_
{
    MHC_API_MODULE_INFO     info;               /* module info received via API */
    MHC_API_HANDLE          handle;             /* unique number given to caller
                                                     as module handle */
    MHC_MODULE_STATE        state;              /* Module state */
    MHC_API_MODULE_SIZE     module_size;
    MHC_API_TAG             request_handle;     /* unique request_handle given
                                                   by DBM on each module section
                                                   request.*/
    SYSTEMALARM_ALARM_HANDLE alarm_handle;            /* alarm handle for timeout
                                                        purpose */
    void *                  module_storage_ptr;       /* Storage pointer */

    uint32_t                acquire_bits[MHC_SECTION_BIT_ARRAY_INDEX];
                                                     /* To check the status of
                                                        acquisition of 256 sections*/
    uint32_t                flag;                    /* flag which says acquired,
                                                        opened,monitoring*/
    uint32_t                num_of_sections;         /* No: of sections in the module */

    uint32_t                num_of_downloaded_sections;
                                                     /*total downloaded sections*/
    void *                  collection_status_ptr;   /* Pointer to keep track of
                                                        the collection of >256
                                                        sections*/
    uint16_t                actual_block_size;       /* Calculated Block size
                                                        from section recieved */
    union
    {
        uint8_t *               monitor_file_path;   /* Each bit in flag says
                                                        module acquired,opened,
                                                        monitoring */
        MHC_API_CLIENT_MEMORY * monitor_client_memory;/* Monitoring using client
                                                           memory */
    } monitor_info;
    uint8_t                 *module_name;
    uint8_t                  version;                 /* version */
    uint8_t                  ac_version;              /* ac version of the Application Container */
    bool                     enable_cache;
    MHC_INT_CACHE_MODULE_INFO cache_mod_info;

} MHC_INT_MODULE_INFO;

/* subcontainer header */
typedef struct _MHC_SUBCONTAINER_HEADER_
{
    uint16_t                  subcontainer_id;     /* SC ID */
    uint16_t                  subcontainer_offset; /* SC offset */
    uint16_t                  subcontainer_length; /* SC length */
    uint8_t                   subcontainer_type;   /* SC type */
} MHC_SUBCONTAINER_HEADER;

/* compressed sc inner loop descriptor info */
typedef struct _MHC_COMPRESSED_SC_INFO_
{
    uint16_t            module_id;          /* module id */
    uint8_t             module_compression; /* module compression type */
    MHC_API_MODULE_SIZE uncompressed_size;  /* uncompressed size */
} MHC_COMPRESSED_SC_INFO;

/*!
  *  \brief  This structure holds the information for the section acquired for the session
 */

/* For fixing Warning Type - [-Wpointer-to-int-cast] */
#ifdef ENABLE_LP64_SUPPORT
typedef struct MHC_INT_OPEN_FILTER_SECTION_INFO
{
    void * section_handle;
    uintptr_t user_tag;
} MHC_INT_OPEN_FILTER_SECTION_INFO;
#else
typedef struct MHC_INT_OPEN_FILTER_SECTION_INFO
{
    uint32_t section_handle;
    uint32_t user_tag;
} MHC_INT_OPEN_FILTER_SECTION_INFO;
#endif

/*****************************************************************************
*                               MHC Internal Events                          *
*****************************************************************************/
/* Add MHC internal events here */

#define MHC_INT_EVENT_BASE                       (0x0)
#define MHC_INT_EVENT_MASK                       (0x0)
#define MHC_INT_SUB_MASK                         (0xFFFFFF00)

#define MHC_INT_EV_GENERAL_BASE                  (MHC_INT_EVENT_BASE + 0x100)

#define MHC_INT_EV_SYNC_RETURN                   (MHC_INT_EV_GENERAL_BASE + 1)

typedef union _MHC_INT_PL_SYNC_RETURN_
{
    MHC_API_STATUS status;
    void * handle;
} MHC_INT_PL_SYNC_RETURN;

#define MHC_INT_EV_SHUTDOWN_TASK                 (MHC_INT_EV_GENERAL_BASE + 2)
typedef struct _MHC_PL_SHUTDOWN_TASK_
{
    uint8_t dummy;
} MHC_PL_SHUTDOWN_TASK;

#define MHC_INT_EV_CLIENT_BASE                   (MHC_INT_EVENT_BASE + 0x200)
#define MHC_INT_EV_CLIENT_DESTROY_ALL_CLIENT     (MHC_INT_EV_CLIENT_BASE + 1)
typedef struct _MHC_PL_CLIENT_DESTROY_ALL_CLIENT_
{
    uint8_t dummy;
} MHC_PL_CLIENT_DESTROY_ALL_CLIENT;


#define MHC_INT_EV_CLIENT_DESTROY_CLIENT         (MHC_INT_EV_CLIENT_BASE + 2)
typedef struct _MHC_PL_CLIENT_DESTROY_CLIENT_
{
    MHC_API_HANDLE  client_handle;
    bool            notify_client;
} MHC_PL_CLIENT_DESTROY_CLIENT;

#define MHC_INT_EV_CLIENT_PMT_UPDATE             (MHC_INT_EV_CLIENT_BASE + 3)
typedef struct _MHC_PL_CLIENT_PMT_UPDATE_
{
    MHC_API_MEDIA_CONNECTION    media_connection;
    MHC_MEDIA_CONN_TYPE         media_connection_type;
    uint16_t                    pmt_data_length;
    void *                      pmt_data_ptr;
    uint8_t                     pmt_version;
} MHC_PL_CLIENT_PMT_UPDATE;


#define MHC_INT_EV_SESSION_BASE                   (MHC_INT_EVENT_BASE + 0x300)
#define MHC_INT_EV_SESSION_SUSPEND_SESSION        (MHC_INT_EV_SESSION_BASE + 1)
typedef struct _MHC_PL_SESSION_SUSPEND_SESSION_
{
    MHC_INT_SESSION_INFO * session_info;
    bool                   notify_client;
} MHC_PL_SESSION_SUSPEND_SESSION;

#define MHC_INT_EV_SESSION_RESUME_SESSION         (MHC_INT_EV_SESSION_BASE + 2)
typedef struct _MHC_PL_SESSION_RESUME_SESSION_
{
    MHC_INT_SESSION_INFO * session_info;
} MHC_PL_SESSION_RESUME_SESSION;

#define MHC_INT_EV_SESSION_DESTROY_SESSION        (MHC_INT_EV_SESSION_BASE + 3)
typedef struct _MHC_PL_SESSION_DESTROY_SESSION_
{
    MHC_API_HANDLE  session_handle;
    bool            notify_client;
} MHC_PL_SESSION_DESTROY_SESSION;

#define MHC_INT_EV_SESSION_MEDIA_CONN_CHANGED      (MHC_INT_EV_SESSION_BASE + 4)
typedef struct _MHC_PL_SESSION_MEDIA_CONN_CHANGED_
{
    MHC_API_MEDIA_CONNECTION media_connection;
    MHC_MEDIA_CONN_TYPE      media_connection_type;
    MHC_MEDIA_CONN_STATE     new_state;
} MHC_PL_SESSION_MEDIA_CONN_CHANGED;

#define MHC_INT_EV_SESSION_SFM_DESTROY_SUCCESS      (MHC_INT_EV_SESSION_BASE + 5)
typedef struct _MHC_PL_SESSION_SFM_SUSPENDED_
{
    uint32_t sfm_session_handle;
} MHC_PL_SESSION_SFM_DESTROYED;


#define MHC_INT_EV_MODULE_BASE                    (MHC_INT_EVENT_BASE + 0x400)
#define MHC_INT_EV_MODULE_SUSPEND_MODULE          (MHC_INT_EV_MODULE_BASE + 1)
typedef struct _MHC_PL_MODULE_SUSPEND_MODULE_
{
    MHC_INT_MODULE_INFO * module_info;
} MHC_PL_MODULE_SUSPEND_MODULE;

#define MHC_INT_EV_MODULE_RESUME_MODULE           (MHC_INT_EV_MODULE_BASE + 2)
typedef struct _MHC_PL_MODULE_RESUME_MODULE_
{
    MHC_INT_MODULE_INFO * module_info;
} MHC_PL_MODULE_RESUME_MODULE;

#define MHC_INT_EV_MODULE_CLOSE_MODULE            (MHC_INT_EV_MODULE_BASE + 3)
typedef struct _MHC_PL_MODULE_CLOSE_MODULE_
{
    MHC_API_HANDLE module_handle;
} MHC_PL_MODULE_CLOSE_MODULE;

#define MHC_INT_EV_MODULE_REQUEST_SECTIONS        (MHC_INT_EV_MODULE_BASE + 4)
typedef struct _MHC_PL_REQUEST_MODULE_SECTIONS_
{
    MHC_API_HANDLE module_handle;
} MHC_PL_REQUEST_MODULE_SECTIONS;

#define MHC_INT_EV_MODULE_ENABLE_MONITORING       (MHC_INT_EV_MODULE_BASE + 5)
#define MHC_INT_EV_MODULE_DISABLE_MONITORING      (MHC_INT_EV_MODULE_BASE + 6)
typedef struct _MHC_PL_MODULE_MONITOR_MODULE_
{
    MHC_INT_MODULE_INFO *       module_info;
    MHC_API_MODULE_MONITOR_MODE monitor_mode;            /*Type of monitoring for a module*/
    bool                        using_app_container;
} MHC_PL_MODULE_MONITOR_MODULE;


#define MHC_INT_EV_MODULE_DELETE_MODULE           (MHC_INT_EV_MODULE_BASE + 7)
typedef struct _MHC_PL_MODULE_DELETE_MODULE_
{
    MHC_API_HANDLE  module_handle;
    bool            notify_client;
} MHC_PL_MODULE_DELETE_MODULE;

#define MHC_INT_EV_MODULE_REQUEST_ACQUIRED_MODULE (MHC_INT_EV_MODULE_BASE + 8)
typedef struct _MHC_PL_MODULE_REQUEST_ACQUIRED_MODULE_
{
    MHC_INT_MODULE_INFO * module_info;
} MHC_PL_MODULE_REQUEST_ACQUIRED_MODULE;

#define MHC_INT_EV_MODULE_SECTION_ACQUIRED        (MHC_INT_EV_MODULE_BASE + 9)
typedef struct _MHC_PL_MODULE_SECTION_ACQUIRED_
{
    MHC_API_HANDLE      module_handle;
    uint8_t *           section_data;
    MHC_API_TAG         section_handle;
    uint16_t            section_length;
    uint8_t             total_dupl_mod_req_count;
} MHC_PL_MODULE_SECTION_ACQUIRED;

#define MHC_INT_EV_MODULE_SECTION_TIMED_OUT       (MHC_INT_EV_MODULE_BASE + 10)
typedef struct _MHC_PL_MODULE_SECTION_TIMED_OUT_
{
    SYSTEMALARM_ALARM_HANDLE    alarm_handle;
    MHC_API_HANDLE              mhc_sfm_req_handle;
} MHC_PL_MODULE_SECTION_TIMED_OUT;

#define MHC_INT_EV_SECTION_ACQUIRE               (MHC_INT_EV_MODULE_BASE + 11)
#ifdef ENABLE_LP64_SUPPORT
typedef struct _MHC_PL_SECTION_ACQUIRE_
{
    void * section_handle;
    uintptr_t user_tag;
} MHC_PL_SECTION_ACQUIRE;
#else
typedef struct _MHC_PL_SECTION_ACQUIRE_
{
    uint32_t section_handle;
    uint32_t user_tag;
} MHC_PL_SECTION_ACQUIRE;
#endif

#define MHC_INT_EV_MODULE_ENABLE_NOTIFY_MONITORING (MHC_INT_EV_MODULE_BASE + 12)
#define MHC_INT_EV_MODULE_DISABLE_NOTIFY_MONITORING (MHC_INT_EV_MODULE_BASE + 13)
typedef struct _MHC_PL_MODULE_NOTIFY_MONITORING_
{
    MHC_API_HANDLE  session_handle;
    uint8_t *       module_name;
} MHC_PL_MODULE_NOTIFY_MONITORING;

typedef struct _MHC_INT_MODULE_MONITOR_NOTIFY_INFO_
{
    MHC_API_HANDLE  session_handle;
    uint8_t *       module_name;
    uint16_t        module_nmsc_version;
} MHC_INT_MODULE_MONITOR_NOTIFY_INFO;

/* CQ 1005497 */
#define MHC_INT_EV_SECTION_REQ_CANCEL_SUCCESS       (MHC_INT_EV_MODULE_BASE + 14)

typedef struct _MHC_PL_SECTION_REQ_CANCEL_SUCCESS_
{
    /* pointer will be casted back to required structure pointer
     * in respective port layer (say MHCP_SFM_REQUEST* in fusion)
     */
    void *  sfm_req;
} MHC_PL_SECTION_REQ_CANCEL_SUCCESS;


#define MHC_INT_EV_MODULE_REQUEST_ALL_MODULES        (MHC_INT_EV_MODULE_BASE + 15)
typedef struct _MHC_PL_REQUEST_ALL_MODULES_
{
    MHC_API_HANDLE session_handle;
} MHC_PL_REQUEST_ALL_MODULES;

/*****************************************************************************
*                               Extern variable                              *
*****************************************************************************/
/* Add MHC internal variables to be externed accross the files */

/* Varible to know whether MHC is initialised or not and its run level */
extern MHC_RUN_LEVEL    g_mhc_run_level;
extern uint16_t         g_mhc_init_cnt;

/* MHC globals requried by all mhc code file. */
extern uint32_t                 g_mhc_logging_id;
extern SYSTEMUTIL_THR_Mutex_t   g_mhc_mutex_if;

/*****************************************************************************
*                               MACROS                                       *
*****************************************************************************/
#define MHC_CONFIG_FILE "mhc.cfg"

/* Macro for MHC table-id */
#define MHC_TABLE_ID            (0x9E)
/* Root Container APP_ID:0 Module_id:0
   Application container  APP_ID!=0 Module_id:0*/
#define MHC_ROOT_APPLICATION_ID (0)
#define MHC_ROOT_APPL_MODULE_ID (0)

/* Macro to check if given app id and module id is ROOT */
#define MHC_MODULE_IS_ROOT_CONTAINER(application_id, module_id) \
            ((0 == (application_id)) && (0 == (module_id)))

/* Macro to check if given app id and module id is AC */
#define MHC_MODULE_IS_APPLICATION_CONTAINER(application_id, module_id) \
            ((0 != (application_id)) && (0 == (module_id)))

/* Check if app id and pid is set for session */
#define MHC_SESSION_IS_APP_ID_AND_PID_SET(session_info) \
            (!( (((session_info)->info.app_id == MHC_API_INVALID_APPLICATION_ID) && \
                  ((session_info)->info.flags & (uint32_t)MHC_API_SESSION_FLAG_APP_ID_INVALID)) || \
                 (((session_info)->info.app_pid == MHC_API_INVALID_PID) && \
                  ((session_info)->info.flags & (uint32_t)MHC_API_SESSION_FLAG_APP_PID_INVALID))) )

#define MHC_MAX_CONTAINER_LIMIT               (256)
#define MHC_MAX_BUFFER_LENGTH                 (4096)
#define MHC_SECTION_INVALID_VERSION           (0xFF)
#define MHC_PID_NOT_PRESENT                   (0xFFFF)
#define MHC_DESC_TAG_DATA_BROADCAST_ID        (0x66)
#define MHC_DESC_TAG_STREAM_IDENTIFIER        (0x52)
#define MHC_PRIVATE_SECTIONS                  (0x05)
#define MHC_DEFAULT_TIME_OUT                  (MHC_API_DEFAULT_MODULE_TIMEOUT * 5)
/*ToDo:MHC_DELTA_TIME to be moved to port latter */
#define MHC_DELTA_TIME                        (3000) /* 3 sec */

#ifndef MHC_NDS_DATA_BROADCASTER_ID
#define MHC_NDS_DATA_BROADCASTER_ID           (0x010B)
#endif

#define MHC_DATA_BROADCASTER_ID_SECTION_TYPE  (0x02)

#define MHC_INVALID_INDEX                     (0xFF)

/* Macro to check whether MHC is initialised or not */
#define MHC_IS_MHC_INITIATED  ( (g_mhc_init_cnt) && \
                                (g_mhc_run_level == MHC_RUN_LEVEL_ACTIVE || g_mhc_run_level == MHC_RUN_LEVEL_PVR) )

/* Macro to check of the value is in between the min and max */
#define MHC_IS_IN_RANGE(value, min, max) \
    ( ((value) > (min)) && ((value) < (max)) )

/* ULive00960780 */
#define MHC_MODULE_INVALID_AC_VERSION   (0xFF)


/* Flag which is a uint32_t variable of module structure */
#define MHC_MODULE_FLAG_ACQUIRED                        (0x001u)
#define MHC_MODULE_FLAG_OPENED                          (0x002u)
#define MHC_MODULE_FLAG_SUSPENDED                       (0x004u)
#define MHC_MODULE_FLAG_UPDATING                        (0x008u)
#define MHC_MODULE_FLAG_INTERNAL                        (0x010u)
#define MHC_MODULE_FLAG_TIMED_OUT                       (0x020u)
#define MHC_MODULE_FLAG_MONITOR_ALWAYS                  (0x040u) /* flag get set when "monitoring_always" required */
#define MHC_MODULE_FLAG_MONITOR_ONCE                    (0x080u) /* flag get set when "monitoring_once" required */
#define MHC_MODULE_FLAG_MONITOR_BY_AC                   (0x100u) /* flag get set when "monitor_by_AC" type enabled  */
#define MHC_MODULE_FLAG_MONITOR_BY_ACQUIRE              (0x200u) /* flag get set when "monitor_by_acquire" type enabled */
#define MHC_MODULE_FLAG_VER_CHANGE_AWATING_AC           (0x400u) /* CQ 0960780 */
#define MHC_MODULE_FLAG_POSITIVE_VERSION_REQ            (0x800u) /* CQ 1109432 */

/* Flag for holding session info suspend reason */
#define MHC_SESSION_FLAG_SUSPEND_XCONN_LOST             (0x01)
#define MHC_SESSION_FLAG_SUSPEND_APPL_NOT_FOUND         (0x02)
#define MHC_SESSION_FLAG_SUSPEND_XCON_INVALID           (0x04)
#define MHC_SESSION_FLAG_SUSPEND_APP_ID_OR_PID_INVALID  (0x08)

/* Macro to set/reset open filter flag internal to the mhc.
   This flag is going to set for first open filter request/session.
   & Resets when all request/modules are acquired */
#define MHC_SESSION_FLAG_OPEN_FILTER_SCHEDULED          (0x10u)

/* Macro to manipulate flag value */
#define MHC_SET_FLAG(flag, bit_mask)    ((flag) |= (bit_mask))
#define MHC_RESET_FLAG(flag, bit_mask)  ((flag) &= ~(bit_mask))
#define MHC_IS_FLAG_SET(flag, bit_mask) ((flag) & (bit_mask))

/* MHC HANDLE Management */

/*
 * Client Handle 32 bit will be used like below
 * Byte            1                     2&3                   4
 *               < 0 >             <Unique Number>    <client array index>
 *
 * Session Handle 32 bit will be used like below
 * Byte            1                     2&3                   4
 *      < client array index >     <Unique Number>    <session array index>
 *
 * Module Handle 32 bit will be used like below
 * Byte       1                          2&3                   4
 *      < session array index >     <Unique Number>    <module array index>
 *
 * NOTE - MHC can't have more than 256 clients, 256 sessions, 256 modules, 256 containers.
 */
/* Handle value 0 and 0xFFFF are reserved */
#define MHC_UNIQUE_HANDLE_COUNT_MIN_VALUE     (0x1)
#define MHC_UNIQUE_HANDLE_COUNT_MAX_VALUE     (0xFFE)

#define MHC_GET_NEXT_UNIQUE_HANDLE(current_handle) \
            if ((current_handle) == MHC_UNIQUE_HANDLE_COUNT_MAX_VALUE) \
            { \
                (current_handle) = MHC_UNIQUE_HANDLE_COUNT_MIN_VALUE; \
            } \
            else \
            { \
                (current_handle) += 1; \
            }

#define MHC_CLIENT_CREATE_HANDLE(array_index, unique_number) \
            ( 0xC0000000 | (((unique_number) & 0xFFF) << 16) | (array_index))

#define MHC_CLIENT_GET_ARRAY_INDEX(client_handle) \
            ((client_handle) & 0xFF)

#define MHC_SESSION_CREATE_HANDLE(client_array_index, session_array_index, unique_number) \
            ( 0xE0000000 | (((unique_number) & 0xFFF) << 16) | \
              ((client_array_index) << 8) | (session_array_index))

#define MHC_SESSION_GET_ARRAY_INDEX(session_handle) \
            ( (session_handle) & 0xFF )

#define MHC_SESSION_GET_CLIENT_ARRAY_INDEX(session_handle) \
            ( ((session_handle) >> 8) & 0xFF )

#define MHC_MODULE_CREATE_HANDLE(session_array_index, module_array_index, unique_number) \
            ( 0xD0000000 | (((unique_number) & 0xFFF) << 16) | \
              ((session_array_index) << 8) | (module_array_index & 0xFF) )

#define MHC_MODULE_GET_ARRAY_INDEX(module_handle) \
            ( (module_handle) & 0xFF )

#define MHC_MODULE_GET_SESSION_ARRAY_INDEX(module_handle) \
            ( ((module_handle) >> 8) & 0xFF )

#define MHC_SFM_CREATE_MODULE_HANDLE(sfm_module_array_index) \
            ( (0x5F << 24) | (sfm_module_array_index) )

#define MHC_SFM_GET_MODULE_ARRAY_INDEX(sfm_module_handle) \
            ( (sfm_module_handle) & 0xFF )

/*
 * ROOT node of mhc, it store session and module information required to get
 * the root data.
 */
typedef struct _MHC_ROOT_INFO_
{
    struct _MHC_ROOT_INFO_ *   next;           /* next ROOT info. */

    uint16_t            root_pid;       /* ROOT PID as described in PMT. */

    MHC_API_HANDLE      session_handle; /* Session handle created for the
        media connection. */

    MHC_API_HANDLE      module_handle;  /* Handle to the module which
        acquired ROOT data. */

} MHC_ROOT_INFO;

/* Service Info node. */
typedef struct _MHC_SERVICE_INFO_
{
    struct _MHC_SERVICE_INFO_ * next;          /* next service info node. */

    uint16_t             service_id;    /* Service ID / program number
        extracted from given PMT. This will distinguish between multiple PMTs
        on same media connection. */

    uint8_t *            pmt_data_ptr;  /* Memory pointer holding complete
        PMT section data. */

    MHC_ROOT_INFO *      root_info;     /* Pointing to the
        head of the ROOT info linked nodes. This cannot be null. */

} MHC_SERVICE_INFO;

/* MHC Slot to hold media connection details. */
typedef struct _MHC_MC_INFO_
{
    struct _MHC_MC_INFO_ *      next;           /* Next slot info. */

    MHC_API_MEDIA_CONNECTION    media_conn;     /* Media connection handle. */

    MHC_SERVICE_INFO *          service_info;   /* Pointing to the
        linked list of Service Info. It cannot be null. */

} MHC_MC_INFO;

/* For storing duplicate requested module in a single list*/
typedef struct _MHC_SFM_MODULE_HANDLE_LIST_
{
    struct _MHC_SFM_MODULE_HANDLE_LIST_ *  next;           /* next module info */
    uint16_t                               module_id;      /* module id: used only when
                                                              open filter sets for perticular session*/
    uint32_t                               module_handle;  /* Actual module handle */
}MHC_SFM_MODULE_HANDLE_LIST;


/*****************************************************************************
*                               Function Prototypes                          *
*****************************************************************************/
char * MHC_GetVersion(void);


MHC_API_STATUS MHC_INIT_CMC_Intialise(void);

MHC_API_STATUS MHC_INIT_CMC_Terminate(void);

MHC_API_STATUS MHC_INIT_Get_Session_Size(uint32_t* section_size);

MHC_API_STATUS MHC_INIT_Get_Module_Priority(uint32_t* module_priority);

MHC_API_STATUS MHC_CONTAINER_GetSCDataByType (
                    uint8_t *             container_data,
                    MHC_API_SC_TYPE       sc_type,
                    uint16_t              sc_buffer_length,
                    uint8_t *             sc_buffer,
                    uint16_t *            actual_sc_length );

MHC_API_STATUS MHC_CONTAINER_GetSCDataPtrByType (
                            uint8_t *             container_data,
                            MHC_API_SC_TYPE       sc_type,
                            uint16_t *            sc_length,
                            uint8_t**             sc_data );

MHC_INT_CLIENT_INFO * MHC_CLIENT_GetClientInfo (
                            MHC_API_HANDLE    client_handle,
                            MHC_CLIENT_STATE  client_state );

MHC_API_STATUS MHC_CLIENT_RootContainerAcquired (
                            const MHC_INT_MODULE_INFO *module_info,
                            MHC_INT_SESSION_INFO      *session_info);

MHC_API_STATUS MHC_CLIENT_NotifyAppFoundNotFound (
                            MHC_API_HANDLE_TYPE             handle_type,
                            uint16_t                        client_index,
                            MHC_CLIENT_NOTIFICATION_STATE   event,
                            MHC_API_APPLICATION_INFO *      app_info,
                            bool                            valid_handle,
                            bool                            app_not_found);

MHC_API_STATUS MHC_CLIENT_NotifyAppFoundNotFoundForAllClients (
                            MHC_API_HANDLE_TYPE             handle_type,
                            MHC_CLIENT_NOTIFICATION_STATE   event,
                            MHC_API_APPLICATION_INFO *      app_info,
                            bool                            valid_handle);

MHC_API_STATUS MHC_CLIENT_RemoveClientNotificationInfo(
                            MHC_API_MEDIA_CONNECTION    media_connection,
                            MHC_INT_CLIENT_INFO *       rem_client_info);

MHC_API_STATUS MHC_CLIENT_ActionHandler (
                    uint32_t    event,
                    void *      event_payload,
                    uint32_t    payload_size );

MHC_API_STATUS MHC_CLIENT_NotifyListener (
                    MHC_API_HANDLE_TYPE handle_type,
                    MHC_API_HANDLE      handle,
                    MHC_API_EVENT       event,
                    MHC_API_TAG         payload );

MHC_API_STATUS MHC_CLIENT_NotifyListenerEx (
                    const MHC_INT_CLIENT_INFO *client_info,
                    MHC_API_HANDLE_TYPE       handle_type,
                    MHC_API_HANDLE            handle,
                    MHC_API_EVENT             event,
                    MHC_API_TAG               payload);

MHC_API_STATUS MHC_CLIENT_MaxClientSetAndAllocate (uint16_t max_client );

MHC_INT_CLIENT_INFO * MHC_CLIENT_GetClientInfoByIndex (
                            uint8_t client_array_index );

MHC_API_STATUS MHC_CLIENT_ClientNotificationMaxSetAndAllocate (
                        uint32_t max_notification );

MHC_API_STATUS MHC_Client_NotifyNotFoundAndSuspendSession(
                            MHC_API_MEDIA_CONNECTION    media_connection);

MHC_INT_SESSION_INFO * MHC_SESSION_GetSessionInfo (
                            MHC_API_HANDLE     session_handle,
                            MHC_SESSION_STATE  session_state );

MHC_INT_SESSION_INFO * MHC_SESSION_GetSessionInfoFromModuleHandle (
                                MHC_API_HANDLE module_handle);

MHC_API_STATUS MHC_SESSION_SuspendSession (
                      MHC_INT_SESSION_INFO * session_info,
                      bool                   is_sync,
                      bool                   notify_client);

MHC_API_STATUS MHC_SESSION_SuspendSessionsForClientAndMC (
                      MHC_API_HANDLE            client_handle,
                      MHC_API_MEDIA_CONNECTION  media_connection,
                      uint32_t                  suspend_reason);

MHC_API_STATUS MHC_SESSION_HandleApplicationIDAndPidUpdated(
                      MHC_API_HANDLE            client_handle,
                      MHC_API_MEDIA_CONNECTION  media_connection,
                      uint8_t                   new_app_id,
                      uint16_t                  new_app_pid,
                      uint16_t                  app_block_size);

MHC_API_STATUS MHC_SESSION_DestroySession (
                          MHC_API_HANDLE    session_handle,
                          bool              is_sync,
                          bool              notify_client);

MHC_API_STATUS MHC_SESSION_DestroyAllSessions (
                      MHC_API_HANDLE    client_handle,
                      bool              notify_client );

MHC_API_STATUS MHC_SESSION_GetAppContainerModuleInfo (
                            MHC_API_HANDLE          session_handle,
                            MHC_INT_MODULE_INFO **  module_info);

MHC_API_STATUS MHC_SESSION_ActionHandler (
                    uint32_t    event,
                    const void *event_payload,
                    uint32_t    payload_size );

MHC_API_STATUS MHC_SESSION_MaxSessionSetAndAllocate (
                    uint16_t max_session);

MHC_INT_CLIENT_INFO * MHC_SESSION_GetClientInfoByIndex (
                            uint8_t session_array_index );

MHC_INT_MODULE_INFO * MHC_MODULE_GetModuleInfo (
                            MHC_API_HANDLE      module_handle );

MHC_API_STATUS MHC_MODULE_SuspendAllModules (
                        MHC_API_HANDLE session_handle );

MHC_API_STATUS MHC_MODULE_ResumeAllModules (
                        MHC_API_HANDLE session_handle );

MHC_API_STATUS MHC_MODULE_ReRequestAllModules (
                      MHC_INT_SESSION_INFO *session_info );

MHC_API_STATUS MHC_MODULE_DeleteAllModules (
                        MHC_API_HANDLE  session_handle,
                        bool            is_sync,
                        bool            notify_client );

MHC_API_STATUS MHC_MODULE_ActionHandler (
                    uint32_t    event,
                    void *      event_payload,
                    uint32_t    payload_size );

MHC_API_STATUS MHC_MODULE_OpenModule (
                        MHC_API_HANDLE          session_handle,
                        MHC_API_HANDLE *        module_handle,
                        MHC_API_MODULE_INFO *   module_info,
                        uint32_t                initial_flag,
                        uint8_t                 ac_version);

MHC_API_STATUS MHC_MODULE_OpenModuleByName (
                        MHC_API_HANDLE          session_handle,
                        MHC_API_HANDLE *        module_handle,
                        const uint8_t *         module_name,
                        MHC_API_MODULE_INFO *   module_info,
                        uint32_t                initial_flag,
                        uint8_t                 ac_version);

MHC_API_STATUS MHC_MODULE_CloseModule (
                        const MHC_INT_MODULE_INFO * module_info );

/* ULive00582658 */
MHC_API_STATUS MHC_MODULE_FreeModuleNotifySlot (
                        MHC_API_HANDLE      session_handle,
                        const uint8_t *     module_name,
                        bool                session_del_flag);

MHC_API_STATUS MHC_MODULE_MaxModuleSetAndAllocate (
                    uint16_t max_module );

MHC_API_STATUS MHC_MODULE_MaxModuleNotifyNodeSetAndAllocate(
                    uint16_t max_module_notify_node);

uint16_t MHC_MODULE_MaxModuleGet (void);

MHC_API_STATUS MHC_MODULE_SectionTimedOut(
                    const MHC_PL_MODULE_SECTION_TIMED_OUT * payload );


MHC_API_STATUS MHC_MODULE_OpenAllModules (MHC_API_HANDLE          session_handle);

MHC_API_STATUS MHC_MODULE_ActionOpenAllModules (
                        const MHC_PL_REQUEST_ALL_MODULES * payload );

MHC_API_STATUS MHC_MODULE_SuspendModuleRequest (
                        MHC_INT_SESSION_INFO * session_info);

void MHCL_FreeSectionMemory (void* section_data);

MHC_API_STATUS MHC_TRIGGER_FindApplication(
                    const MHC_INT_CLIENT_INFO * client_info,
                    MHC_API_MEDIA_CONNECTION    media_connection,
                    bool *                      app_found );

MHC_API_STATUS MHC_TRIGGER_GetApplicationInfo (
                    MHC_API_HANDLE              client_handle,
                    uint16_t                    index_offset,
                    MHC_API_APPLICATION_INFO *  app_info,
                    uint8_t                     num_of_app_info,
                    uint8_t *                   total_app_info,
                    bool                        notify_client,
                    MHC_API_MEDIA_CONNECTION    media_connection);

MHC_API_STATUS MHC_TRIGGER_ServiceGetInfoByModuleHandle (
                    MHC_API_MEDIA_CONNECTION    media_conn,
                    MHC_API_HANDLE              module_handle,
                    MHC_SERVICE_INFO**          service_info);

MHC_API_STATUS MHC_TRIGGER_FindAppPID (
                    uint8_t                     component_tag,
                    MHC_SERVICE_INFO *          service_info,
                    uint16_t *                  app_pid );

MHC_API_STATUS MHC_TRIGGER_Init (void);

MHC_API_STATUS MHC_TRIGGER_PmtUpdate (MHC_PL_CLIENT_PMT_UPDATE *  payload);

MHC_API_STATUS MHC_TRIGGER_MediaConnectionUpdate (
                    const MHC_PL_SESSION_MEDIA_CONN_CHANGED * event_payload );

MHC_API_STATUS MHC_TRIGGER_MaxMediaConnSetAndAllocate (
                        uint8_t max_media_conn );

MHC_API_STATUS MHC_TRIGGER_MaxServiceSetAndAllocate (
                        uint8_t max_service );

MHC_API_STATUS MHC_TRIGGER_MaxRootSetAndAllocate (
                        uint8_t max_root );

void MHC_TRIGGER_GetRootClientName (
                    uint8_t *   root_client_name);

MHC_API_STATUS MHC_TRIGGER_McGetInfo (
                            MHC_API_MEDIA_CONNECTION    media_conn,
                            MHC_MC_INFO **              mc_info );

MHC_API_STATUS MHCX_AlarmCallback (
                    SYSTEMALARM_ALARM_HANDLE    handle,
                    uint32_t                    user_data_handle );

MHC_API_STATUS MHCX_PmtUpdate (
                    MHC_API_MEDIA_CONNECTION    media_connection,
                    MHC_MEDIA_CONN_TYPE         media_connection_type,
                    uint16_t                    pmt_data_length,
                    uint8_t *                   pmt_data,
                    uint8_t                     pmt_version );

MHC_API_STATUS MHCX_MediaConnectionUpdate (
                    MHC_API_MEDIA_CONNECTION media_connection,
                    MHC_MEDIA_CONN_TYPE      media_connection_type,
                    MHC_MEDIA_CONN_STATE     new_state );

MHC_API_STATUS MHCX_Section_Callback (
                    MHC_API_TAG         request_handle,
                    MHC_API_HANDLE      module_handle,
                    MHC_SECTION_STATE   section_state,
                    MHC_API_TAG         section_handle,
                    uint8_t *           section_data,
                    uint16_t            section_length );

MHC_API_STATUS MHC_Task_Create (void);

MHC_API_STATUS MHC_Task_Delete (void);

MHC_API_STATUS MHC_PostEventToMHC (
                    uint32_t    event,
                    const void *payload,
                    uint16_t    payload_size );

MHC_API_STATUS MHC_MEM_POOL_Create (void);

MHC_API_STATUS MHC_MEM_POOL_Destroy (void);

MHC_API_STATUS MHC_MEM_POOL_AllocateMemory(
                                uint32_t  size_to_allocate,
                                void **   mhc_alloc_ptr);

MHC_API_STATUS MHC_MEM_POOL_FreeMemory (void * mhc_alloc_ptr);

MHC_API_STATUS MHC_MEM_CONFIG_SetAndAllocate (void);

MHC_API_STATUS MHC_ACNM_GetModuleInfoByName(
                        uint8_t *                   container_data,
                        const uint8_t *             module_name,
                        MHC_API_NM_MODULE_INFO *    nm_module_info);

MHC_API_STATUS MHC_ACNM_GetModuleInfoById(
                        uint8_t *                   container_data,
                        const uint16_t           module_id,
                        MHC_API_NM_MODULE_INFO *    module_info );

MHC_API_STATUS MHC_SFM_Init(void);

MHC_API_STATUS MHC_SFM_Term(void);

MHC_API_STATUS MHC_SFM_MaxModuleRequestSetAndAllocate(
                    uint16_t max_module);

MHC_API_STATUS  MHC_SFM_Section_RequestAcquisition(
                   MHC_API_TAG *               request_handle,
                   MHC_INT_SESSION_INFO *      session_info,
                   MHC_INT_MODULE_INFO *       module_info,
                   uint8_t                     version_number);

MHC_API_STATUS MHC_SFM_Section_CancelAquisition (
                          MHC_INT_MODULE_INFO *     module_info,
                          MHC_API_MEDIA_CONNECTION  media_connection );

MHC_API_STATUS MHC_SFM_FreeSectionMemory (
                    MHC_PL_MODULE_SECTION_ACQUIRED * section_info );

MHC_API_STATUS MHC_SFM_SYSTEMALARM_set(
                            MHC_INT_MODULE_INFO*  module_info,
                            uint32_t              timeout);

MHC_API_STATUS MHC_SFM_AlarmCancel(
                    MHC_INT_MODULE_INFO *   module_info);

MHC_API_STATUS MHC_SFM_MaxSFMSessionInfoSetAndAllocate(
                                                uint16_t mhc_max_media_conn);

MHC_API_STATUS MHC_SFM_GetSFMSessionHandle(
                        uint32_t    media_connection,
                        uint32_t *  session_handle);

MHC_API_STATUS MHC_SFM_SetSFMSessionHandle(
                        uint32_t    media_connection,
                        uint32_t    session_handle);

MHC_API_STATUS MHC_SFM_GetMediaConnectionHandle(
                        uint32_t    session_handle,
                        uint32_t *  media_connection);

MHC_API_STATUS MHC_SFM_GetReqModuleInfobyRequestHandle(
                    uint32_t                       sfm_module_handle,
                    uint8_t *                      duplicate_mod_count,
                    MHC_SFM_MODULE_HANDLE_LIST **  module_handle_list);

MHC_API_STATUS MHC_SFM_SessionDestroy( uint32_t media_connection);

MHC_API_STATUS MHC_SFM_SessionDestroyedSuccess(
                     const MHC_PL_SESSION_SFM_DESTROYED*  payload);


void MHC_NotifyMiddlewareSystemEvents (
                        MHC_API_MEDIA_CONNECTION media_connection,
                        MHC_API_SYSTEM_EVENT     system_event,
                        void *                   event_payload,
                        uint16_t                 payload_length );


#if DIAG_DEBUG_LEVEL >= 2
void MHC_DEBUG_UpdateState (
            MHC_API_HANDLE_TYPE     handle_type,
            MHC_API_HANDLE          handle,
            uint32_t                prev_state,
            uint32_t                new_state );
#endif /* DIAG_DEBUG_LEVEL >= 2 */

#endif /* __INC_MHC_INTERNAL__ */

#ifdef __cplusplus

}

#endif

