/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Startup Process
*  Task/Module Name    :
*  File Name           :  processhndl.h
*  Author              :
*  Originated          :
*
*  Description         :
*
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:     $$Date:   Jan 29 2012 16:26:10  $
*
******************************************************************************/

#ifndef _PROCESS_HNDL_H__
#define _PROCESS_HNDL_H__

/*****************************************************************************
 defines
 ****************************************************************************/
#define MAX_NUM_PROCESSES               10

#define STARTUP_DBG_DECLARE(x)   DIAG_DECLARE_FUNCTION(x)                               /**<  Macro for diagnostics declaration */
#define STARTUP_DBG_PARAM(x)     do {DIAG_LOG_PARAMS(g_STARTUP_segment,x);} while (0)   /**<  Macro for Param logging */
#define STARTUP_DBG_INFO(x)      do {DIAG_LOG_INFO(g_STARTUP_segment,x);} while (0)     /**<  Macro for Info logging */
#define STARTUP_DBG_WARN(x)      do {DIAG_LOG_WARN(g_STARTUP_segment,x);} while (0)     /**<  Macro for warning logging */
#define STARTUP_DBG_ERROR(x)     do {DIAG_LOG_ERROR(g_STARTUP_segment,x);} while (0)    /**<  Macro for error logging */
#define STARTUP_DBG_FATAL(x)     do {DIAG_LOG_FATAL(g_STARTUP_segment,x);} while (0)    /**<  Macro for fatal error logging */
#define STARTUP_DBG_FN_ENTRY(x)  DIAG_DECLARE_FUNCTION(x); DIAG_LOG_FN_ENTRY(g_STARTUP_segment) /**< Macro for function entry logging */
#define STARTUP_DBG_RETURN(x)    do {DIAG_LOG_RETURN(g_STARTUP_segment,x);} while (0)   /**<  Macro for return value logging */
#define STARTUP_DBG_FN_EXIT(x)   do {DIAG_LOG_FN_EXIT(g_STARTUP_segment,x);} while (0)  /**< Macro for function exit logging */

/*****************************************************************************
 Enumeration
 ****************************************************************************/

#define STARTUP_IPC_REQUEST             0x01
#define STARTUP_IPC_RESPONSE            0x02
#define STARTUP_IPC_NOTIFICATION        0x04

typedef enum
{
    PROCESS_SPAWN_EVENT,
    PROCESS_STOP_EVENT,
    PROCESS_CONNECTION_ESTABLISTED_EVENT,
    PROCESS_CONNECTION_DESTROYED_EVENT,
    PROCESS_HANGED_EVENT,
    PROCESS_DESTROYED_EVENT,
    PROCESS_KILL_EVENT,
} PROCESS_HNDL_EVENT;

typedef enum
{
    KILL_PROCESS_ON_HANG,
    RESTART_PROCESS_ON_HANG,
    REBOOT_PROCESS_ON_HANG,
} PROCESS_RESTART_ACTION;

typedef enum
{
    PROCESS_INIT_STATE,
    PROCESS_CONNECTED_STATE,
    PROCESS_RUNNING_STATE,
    PROCESS_PAUSE_STATE,
    PROCESS_STOPPED_STATE,
    PROCESS_DISCONNECTED_STATE,
    PROCESS_TERMINATED_STATE,
    PROCESS_HANGED_STATE,
} PROCESS_HNDL_STATUS;

typedef enum
{
    PROCESS_SPAWN_ON_BOOTUP,
    PROCESS_SPAWN_ON_REQUEST,
} PROCESS_SPAWN_TYPE;

typedef enum
{
    PROCESS_SOC_CONEECTION_EVENT,
    PROCESS_STOP_MONITOR_EVENT,
    PROCESS_CRASHED_EVENT,
    PROCESS_MONITOR_ALARM_EVENT
} PROCESS_MONITOR_EVENT;

typedef enum _tag_IPC_STARTUP_PROCESS_COMM
{
   VERIFIER_PROC_EVENT_INIT_SUCCESS,
   VERIFIER_PROC_EVENT_RUN_SUCCESS
}IPC_STARTUP_PROC_COMM;


/*****************************************************************************
 Structure
 ****************************************************************************/
typedef struct ST_SPAWNED_PROCESS_INFO_
{
    ST_PROCESS_INFO         *proc_info;
    uint8_t                 app_id;
    uint8_t                 *app_url;
    pid_t                   proc_pid;
    uint8_t                 proc_state;
    IPC_CONNECTED_CLIENT    client;
    uint8_t                 is_valid;

    struct ST_SPAWNED_PROCESS_INFO_ *next;
} ST_SPAWNED_PROCESS_INFO;

typedef struct
{
    SYSTEMITC_API_QUEUE         msgqhndl;
    IPCUTIL_SERVER_HANDLE       server_handler;
    uint8_t                     spawnedproc_count;
    ST_SPAWNED_PROCESS_INFO     *spawned_procinfo;
    uint8_t                     bootup_proccount;
} ST_PROC_HANDLE;

typedef struct ST_PROC_MON_LIST_
{
    uint8_t                     proc_name[MAX_IPC_NAME_LENGTH];
    pid_t                       proc_pid;
    int                         clientsocket;
    bool                        IsWaitingForSignal;
    bool                        IsAlive;
    uint8_t                     poolcount;
    uint32_t                    timeout;
    SYSTEMALARM_ALARM_HANDLE    alarm_id;
    struct ST_PROC_MON_LIST_    *next;
}ST_PROC_MON_LIST;

typedef struct
{
    OS_EVENT                   *sem;
    SYSTEMITC_API_QUEUE         monitor_msgqhndl;
    ST_PROC_MON_LIST            *monitor_proclist;
    uint8_t                     monitor_proccount;
} ST_PROC_MON_HANDLE;

typedef struct
{
    PROCESS_SPAWN_TYPE  spawntype;
    uint8_t             *url;
    ST_PROCESS_INFO     *procinfo;
} ST_SPAWN_EVENT;

typedef struct
{
    uint8_t             proc_type;
    uint8_t             *url;
    bool                force_stop;
} ST_STOP_EVENT;

typedef struct
{
    uint8_t             proc_type;
    uint8_t             *url;
} ST_KILL_EVENT;

typedef struct
{
    IPC_ConnectionHandle    connectionHandle;
    IPC_ClientVersion       clientVersion;
    uint8_t                 interfacename[64];
}ST_CONNECTION_EVENT;

typedef struct
{
    IPC_CONNECTED_CLIENT    client;
    pid_t                   proc_pid;
    int                     signal;
}ST_DESTROY_EVENT;

typedef struct
{
    PROCESS_HNDL_EVENT   event;
    union
    {
        ST_SPAWN_EVENT          spawnmsg;
        ST_CONNECTION_EVENT     connmsg;
        ST_STOP_EVENT           stopmsg;
        IPC_CONNECTED_CLIENT    client;
        ST_DESTROY_EVENT        desmsg;
        ST_KILL_EVENT           killmsg;
    } payload;
} ST_PROC_HANDLE_MSG_Q;

typedef struct
{
    int     clientsocket;
    char    proc_name[MAX_IPC_NAME_LENGTH];
}ST_SOC_CONNECT_EVENT;

typedef struct
{
    int                         clientsocket;
    pid_t                       proc_pid;
    int                         signal;
}ST_SOC_DISCONNECT_EVENT;

typedef struct
{
    ST_PROC_MON_LIST             *monitor_procnode;
}ST_PROC_MONITOR_TIMEOUT_EVENT;

typedef struct
{
    PROCESS_MONITOR_EVENT   event;
    union
    {
        ST_SOC_CONNECT_EVENT            sockconmsg;
        ST_SOC_DISCONNECT_EVENT         sockdisconmsg;
        ST_PROC_MONITOR_TIMEOUT_EVENT   timeoutnode;
    } payload;
} ST_PROC_MONITR_HANDLE_MSG_Q;

/*****************************************************************************
 Extern function prototype
 ****************************************************************************/
/** @brief Create a thread using system util.
  * @param  # [in]Thread - System util thread info structure
  *         # [in]thread_name - Thread name
  *         # [in]start_routine - Handler to run independanly
  *         # [in]args          - Argument to be passed to hanlder
  *         # [in]detatch_state -
  * @retval #SYSTEMCONFIG_STATUS_OK
  * @retval #SYSTEMCONFIG_STATUS_NOT_OK
  */
SYSTEM_STATUS StartUp_ThreadCreate(SYSTEMUTIL_THR_Thread_t  *thread,
    const char *thread_name, void *(*start_routine)(void* routine_args),
    void *arg, uint32_t detatch_state);

/** @brief Its a thread to monitor the child process by waitpid
  *  it will get signal if any of the child process terminated
  * @param  # [in] - arg - Not used.
  * @retval #none
  */
void *StartUp_MonitorProcesses( void *arg );

/** @brief Its a thread to monitor the child process by waitpid
  *  it will get signal if any of the child process terminated
  * @param  # [in] - arg - Not used.
  * @retval #none
  */
void *StartUp_SocketMonitor( void *arg );

/** @brief Its a thread to handle statup process functionality
  *  It handles,
  *  PROCESS_SPAWN_EVENT
  *  PROCESS_STOP_EVENT
  *  PROCESS_CONNECTION_ESTABLISTED_EVENT
  *  PROCESS_CONNECTION_DESTROYED_EVENT
  * @param  # [in] - arg - Not used.
  * @retval #none
  */
void *StartUp_ProcessesHandler( void *arg );

/** @brief Create a IPC server for startup process.
  *  Register the STARTUP_Intf interface for that server
  * @param  #none.
  * @retval #none
  */
void StartUp_CreateIPCServer(void);

/** @brief Post a given message to startup process handler
  * @param  # [in] msg - Process handle message structure
  *           [in] msgsize - Size of the message
  * @retval #none
  */
  /* For fixing Warning Type - [-Wtraditional-conversion] */
#ifdef ENABLE_LP64_SUPPORT 
void StartUp_PostMsgToProcessHandler ( ST_PROC_HANDLE_MSG_Q *payload, size_t size);
#else
void StartUp_PostMsgToProcessHandler ( ST_PROC_HANDLE_MSG_Q *payload, int size);
#endif
/** @brief Post a given message to startup process handler
  * @param  # [in] msg - Process handle message structure
  *           [in] msgsize - Size of the message
  * @retval #none
  */
 /* For fixing Warning Type - [-Wtraditional-conversion] */
#ifdef ENABLE_LP64_SUPPORT
void StartUp_PostMsgToProcessMonitorHandler ( ST_PROC_MONITR_HANDLE_MSG_Q *payload, size_t size);
#else
void StartUp_PostMsgToProcessMonitorHandler ( ST_PROC_MONITR_HANDLE_MSG_Q *payload, int size);
#endif
/** @brief Populate the process info list from the process configuration file
  *      this function can included in any process
  * @param  # none
  * @retval # none
  */
void StartUp_PopulateProcessInfo(void);

/** @brief Get the privilege configuration for the application process. The
           privilege configuration is configured from the project compilation defintion
           This function will call before spawning application process, If
           FEATURE_PROCESS_PRIVILEGE is enabled
  * @param  # processid, privilege buffer
  * @retval # none
  */
void StartUp_GetPrivilegeConfiguration( uint32_t proc_id, char **tagname);

#endif /* _PROCESS_HNDL_H__ */

