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
*  File Name           :  processhndl.c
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

/*****************************************************************************
 Includes
 ****************************************************************************/
#include <dirent.h>
#include <semaphore.h>
#include <stdint.h>
#include <unistd.h>
#include <sys/stat.h>
#include <stdio.h>
#include <sys/socket.h>
#ifdef ENABLE_LP64_SUPPORT
#include <sys/types.h>
#endif
#include <netinet/in.h>
#include <sys/un.h>
#include <fcntl.h>
#include <signal.h>
#include <netdb.h>
#include <sys/reboot.h>
#include <errno.h>
#include <sys/mman.h>

/* General includes */
#include "type.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemalarm.h"
#include "system_common.h"
#include "systemitc_api.h"
#include "systemutil_thread.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "diag_log.h"
#include "ucos.h"
#ifdef FEATURE_PROCESS_PRIVILEGE
#include "xprivs.h"
#endif /* FEATURE_PROCESS_PRIVILEGE */

#ifdef SYSTEMD_SUPPORT
#include "systemd/sd-daemon.h"
#endif
#include "process.h"
#include "processhndl.h"
#include "st_process_jail.h"
#include "st_process_signal.h"
#include "apiipc.h"

#include "type.h"
#include "xtvtypes.h"
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"

#ifdef ENABLE_ANDROID_SUPPORT
#include "ashmem_wrapper.h"
#endif

/*****************************************************************************
 Defines
 ****************************************************************************/
#define PROCESS_HANDLER_QUEUE_NAME             "PROCESS_Hndl"
#define PROCESS_HANDLER_QUEUE_MAX_MSG_SIZE     sizeof(ST_PROC_HANDLE_MSG_Q)

#define PROC_SIOCKET_MONITOR_THREAD_NAME       (char *)"PROC_SOC_MONITOR_THREAD"

#ifdef ENABLE_ANDROID_SUPPORT
#define ANDROID_PROCESS_PID_START               0xFFFF
#define ANDROID_PROCESS_PID_END                 (ANDROID_PROCESS_PID_START - 50)
#endif

/*****************************************************************************
 static variables
 ****************************************************************************/
static ST_PROC_HANDLE       f_st_proc_hndl;
static ST_PROC_MON_HANDLE   f_st_proc_mon_hndl;
SYSTEMUTIL_CTX_Context      g_startup_context;

static SYSTEMUTIL_THR_Thread_t f_ProcSocMonitorThread = SYSTEMUTIL_THR_INITIALIZER;

OS_EVENT                   *gpClientSyncsem = NULL;

/*****************************************************************************
 External variables
 ****************************************************************************/
extern ST_PROC_STATIC_INFO  f_st_proc_info;
extern DIAG_LOG_uiSegmentId_t g_STARTUP_segment;

/*****************************************************************************
 global functions
 ****************************************************************************/
#if defined(ENABLE_ANDROID_SUPPORT) && defined(ENABLE_BUILD_MW_AS_SO)
extern void CATIS_PostProcessComplete(void);
#endif
/*****************************************************************************
 Extern Function prototype
 ****************************************************************************/
SYSTEM_STATUS ServerListener(IPC_ConnectionHandle connectionHandle,
    IPC_MessageId msgId, uint8_t *message, uint16_t messageLen, SYSTEMUTIL_CTX_Context ctx);

SYSTEM_STATUS  StartupServerListener(IPC_ConnectionHandle connectionHandle,
    IPC_MessageId msgId, uint8_t *message, uint16_t messageLen, SYSTEMUTIL_CTX_Context ctx);

SYSTEM_STATUS IPCServer_RegisterInterface_wrapper(IPCUTIL_SERVER_HANDLE h, IPC_INTERFACE_INFO *intf_info);

static SYSTEM_STATUS Startup_PostSyncEventToClient(IPC_ConnectionHandle conHandle,IPC_MessageId msgId);
SYSTEM_STATUS StartupHandleNotifications(IPC_ConnectionHandle connectionHandle,uint8_t *message, uint16_t messageLen, SYSTEMUTIL_CTX_Context ctx);
SYSTEM_STATUS ServerListener_Wrapper(IPC_ConnectionHandle connectionHandle,
    IPC_MessageId msgId, uint8_t *message, uint16_t messageLen, SYSTEMUTIL_CTX_Context ctx);

/*****************************************************************************
 Local Function prototype
 ****************************************************************************/
static void StartUp_RunBootupProcess(uint8_t bootproc_count);
static void StartUp_CreateBootupProcesses(void);
static void StartUp_CreateRequestedProcesses(ST_PROC_HANDLE_MSG_Q  *msginfo);
static SYSTEM_STATUS StartUp_ServerControlListener(IPC_SERVER_ControlEvent event,
                                        IPC_CONNECTED_CLIENT *client);
static IPC_CONNECTED_CLIENT *Startup_GetClientHandle( uint32_t  notify_procid);
static pid_t StartUp_Spawn(ST_PROCESS_INFO *procinfo, char *tagname);
static SYSTEM_STATUS StartUp_RequestHandler(uint32_t req_id, uint8_t *pl,
    uint32_t pl_sz, IPCUtil_Message *msg);
static SYSTEM_STATUS StartUp_EventListener(uint32_t event_id, uint8_t *pl,
    uint32_t pl_sz);
static SYSTEM_STATUS Startup_PostEventToClient(IPC_CONNECTED_CLIENT *client,
    uint32_t event, IPC_MSG_TYPE msgtype);
static SYSTEM_STATUS Startup_PostEngineStartedEvent(IPC_CONNECTED_CLIENT *client, uint8_t *url );
static void StartUp_StartAppEngine(uint8_t *pl, uint32_t pl_sz);
static void StartUp_StopAppEngine(uint8_t *pl, uint32_t pl_sz, bool force_stop);
static void StartUp_KillAppEngine(uint8_t *pl, uint32_t pl_sz);
  /* For fixing Warning Type - [-Wtraditional-conversion] */
#ifdef ENABLE_LP64_SUPPORT 
static void *StartUp_Malloc(size_t size);
#else
static void *StartUp_Malloc(uint32_t size);
#endif
static SYSTEM_STATUS StartUp_Free(void *ptr);
static int StartUp_PrintMsg(char *msg);
static int StartUp_PrintErr(char *msg);
static void Startup_SignalHandler(int signum);
static void StartUpFreeNodeInMoniorList( pid_t  proc_pid);
static void StartupRebootSystem(void);
static void Startup_KillChildProcess(pid_t proc_pid);
static SYSTEM_STATUS Startup_ProcMonitorTimerStart( ST_PROC_MON_LIST *monitor_procnode );
#ifdef ENABLE_LP64_SUPPORT
static void Startup_ProcMonitorAlarmCB(SYSTEMALARM_ALARM_HANDLE alarm, void *handle);
#else
static void Startup_ProcMonitorAlarmCB(SYSTEMALARM_ALARM_HANDLE alarm, uint32_t handle);
#endif /* ENABLE_LP64_SUPPORT */
static uint8_t* Startup_MapSharedMemory (_in_ uint8_t* key, _in_ uint32_t size);
static void Startup_UnMapSharedMemory (_in_ uint8_t* key, _in_ void* addr, _in_ uint32_t size, bool to_unlink);
static uint8_t* Startup_ExtractUrl (uint8_t **pl, uint16_t url_len, int msg_id, IPC_MSG_TYPE msg_type);
/*****************************************************************************
 Function definition
 ****************************************************************************/

/*******************************************************************************
 *  Function Name : StartUp_CreateIPCServer
 *  Description   : Startup process is a Server to manage all the child process,
 *                  so initalize the IPC server component and get the handler.
 *                  register the startup interface with server handler
 *  Parameters    : none
 *  Changes       :
 *  Returns       : void
 ******************************************************************************/
void StartUp_CreateIPCServer(void)
{
    IPC_SERVER_INFO ipc_svr_info;
    SYSTEM_STATUS  status;

    ST_PROCESS_INFO     *procinfo;
    SYSTEMCONFIG_HANDLE cfg_file;
    uint32_t            bufferlen;
    uint8_t             section[4*MAX_IPC_NAME_LENGTH];
    uint8_t             key[4*MAX_IPC_NAME_LENGTH];
    uint32_t            server_comp_name_index = 0;
    uint8_t             strbuf[MAX_IPC_NAME_LENGTH];

    STARTUP_DBG_FN_ENTRY("StartUp_CreateIPCServer:");

    /* Find the startup process node */
    procinfo = f_st_proc_info.procinfo;
    while (procinfo)
    {
        if(procinfo->proc_type == PROCESS_TYPE_STARTUP)
        {
            break;
        }
        procinfo = procinfo->next;
    }

    memset (&ipc_svr_info, 0x00, sizeof(IPC_SERVER_INFO));

    if (procinfo)
    {
        STARTUP_DBG_INFO(("StartUp_CreateIPCServer: IPC Util initalised"));
        IPCUtil_Init(procinfo->proc_name);

        strcpy((char *)ipc_svr_info.process_name, (char *)procinfo->proc_name);
        strcpy((char *)ipc_svr_info.comp_name, (char *)procinfo->server_comp);
        ipc_svr_info.version   = (IPC_ComponentVersion)procinfo->server_version;
        ipc_svr_info.listener  = StartUp_ServerControlListener;

        status = SYSTEMCONFIG_OpenFile(PROCESS_CONFIG_FILE_NAME, &cfg_file);
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            STARTUP_DBG_ERROR(("StartUp_CreateIPCServer: Can't Open %s file",
                PROCESS_CONFIG_FILE_NAME));
            return;
        }

  /* For fixing Warning Type - [-Wtraditional-conversion] */
#ifdef ENABLE_LP64_SUPPORT 
        /* Form the Section and KEY id */
        snprintf((char *)section, (size_t)4*MAX_IPC_NAME_LENGTH, "%s_PROCESS_CONFIG",
            ipc_svr_info.process_name);

        snprintf((char *)key, (size_t)4*MAX_IPC_NAME_LENGTH, "%s_SERVER_INTERFACE",
            ipc_svr_info.process_name);
#else
        /* Form the Section and KEY id */
        snprintf((char *)section, 4*MAX_IPC_NAME_LENGTH, "%s_PROCESS_CONFIG",
            ipc_svr_info.process_name);

        snprintf((char *)key, 4*MAX_IPC_NAME_LENGTH, "%s_SERVER_INTERFACE",
            ipc_svr_info.process_name);
#endif

        bufferlen = MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)section,
            (const char *)key, &bufferlen, (char *)strbuf );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            (void)SYSTEMCONFIG_CloseFile(cfg_file);
            STARTUP_DBG_ERROR(("StartUp_CreateIPCServer: Can't Read STARTUP_SERVER_INTERFACE name"));
            return;
        }

        status = SYSTEMCONFIG_GetIntegerValue(cfg_file,
                                   (const char *)section,
                                   "STARTUP_SERVER_COMP_NAME_INDEX",
                                   &server_comp_name_index);
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
             (void)SYSTEMCONFIG_CloseFile(cfg_file);
             STARTUP_DBG_ERROR(("StartUp_CreateIPCServer: Can't Read STARTUP_SERVER_COMP_NAME_INDEX"));
             return;
        }
        STARTUP_DBG_INFO(("StartUp_CreateIPCServer: server_comp_name_index:0x%x ",server_comp_name_index));
        ipc_svr_info.server_comp_name_index = server_comp_name_index;
        /*Close the configuration file */
        (void)SYSTEMCONFIG_CloseFile(cfg_file);

        /* Create event queue to post messages to startup process handler */
        status = SYSTEMITC_API_CreateEventQueue(&f_st_proc_hndl.msgqhndl);
        if(status!=SYSTEMITC_OK)
        {
            STARTUP_DBG_ERROR(("StartUp_CreateIPCServer: event queue create Failed"));
            return;
        }

        /* Semaphore to signal monitor task */
        f_st_proc_mon_hndl.sem = OSSemCreate(0);

        /* Create event queue to post messages to monitor process handler */
        status = SYSTEMITC_API_CreateEventQueue(&f_st_proc_mon_hndl.monitor_msgqhndl);
        if(status!=SYSTEMITC_OK)
        {
            STARTUP_DBG_ERROR(("StartUp_CreateIPCServer: event queue create Failed"));
            return;
        }

        if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_CTX_ContextCreate(&g_startup_context, StartUp_Malloc, StartUp_Free,
            StartUp_PrintMsg, StartUp_PrintErr)))
        {
            STARTUP_DBG_ERROR(("StartUp_CreateIPCServer: SYSTEMUTIL_CTX_ContextCreate Failed\n"));
            return;
        }

        /* Initalize the startup server and register startup interface */
        status = IPCServer_Init(&ipc_svr_info, &f_st_proc_hndl.server_handler);

        if (status == IPC_SERVER_STATUS_OK)
        {
            IPC_INTERFACE_INFO  info;

            info.name = strbuf;
            info.req_handler = StartUp_RequestHandler;
            info.event_handle = StartUp_EventListener;

            /* startup interface to manage all the child process */
            status = IPCServer_RegisterInterface_wrapper(f_st_proc_hndl.server_handler, &info);

            if (status != IPC_SERVER_STATUS_OK)
            {
                STARTUP_DBG_ERROR(("StartUp_CreateIPCServer: IPCServer_RegisterInterface Failed\n"));
            }
        }
        else
        {
            STARTUP_DBG_ERROR(("StartUp_CreateIPCServer: IPCServer_Init Failed\n"));
        }
    }
    else
    {
        STARTUP_DBG_ERROR(("StartUp_CreateIPCServer: Process information is not yet populated\n"));
    }

    STARTUP_DBG_FN_EXIT("StartUp_CreateIPCServer");

    return;
}

/*******************************************************************************
 *  Function Name : StartUp_ThreadCreate
 *  Description   : Create a thread
 *  Parameters    : [in]Thread - System util thread info structure
 *                  [in]thread_name - Thread name
 *                  [in]start_routine - Handler to run independanly
 *                  [in]args          - Argument to be passed to hanlder
 *                  [in]detatch_state -
 *  Changes       :
 *  Returns       : @retval #SYSTEMCONFIG_STATUS_OK
 *                  @retval #SYSTEMCONFIG_STATUS_NOT_OK
 ******************************************************************************/
SYSTEM_STATUS StartUp_ThreadCreate(SYSTEMUTIL_THR_Thread_t  *thread,
    const char *thread_name, void *(*start_routine)(void* routine_args),
    void *arg, uint32_t detatch_state)
{
    SYSTEM_STATUS status = SYSTEMCONFIG_STATUS_NOT_OK;

    STARTUP_DBG_FN_ENTRY("StartUp_ThreadCreate");

    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_InitThreadParamFromConfigFile(thread,
        IPCUTIL_CONFIG_FILENAME, thread_name)))
    {
        STARTUP_DBG_ERROR(("StartUp_ThreadCreate: Failed to set Thread param config file\n"));
        return status;
    }
    else
    {
        STARTUP_DBG_ERROR(("StartUp_ThreadCreate: Task:%s, Priority:%d, StackSize:%d\n",
            thread_name, thread->prio, thread->stacksize));
    }

    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_SetDetachState(thread, detatch_state)))
    {
        STARTUP_DBG_ERROR(("StartUp_ThreadCreate: Failed to set detach state\n"));
        return status;
    }

    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_Create(thread, thread_name, start_routine,
            arg, g_startup_context)))
    {
        STARTUP_DBG_ERROR(("StartUp_ThreadCreate: System util thread create Failed\n"));
        return status;
    }
    else
    {
        STARTUP_DBG_INFO(("StartUp_ThreadCreate: Task:%s Created\n", thread_name));
    }

    status = SYSTEMCONFIG_STATUS_OK;

    return status;
}

/*******************************************************************************
 *  Function Name : StartUp_PostMsgToProcessHandler
 *  Description   : Post a given message to startup process handler
 *
 *  Parameters    : [in] msg - Process handle message structure
 *                  [in] msgsize - Size of the message
 *  Changes       :
 *  Returns       : void
 ******************************************************************************/
 /* For fixing Warning Type - [-Wtraditional-conversion] */
#ifdef ENABLE_LP64_SUPPORT
void StartUp_PostMsgToProcessHandler ( ST_PROC_HANDLE_MSG_Q *msg, size_t msgsize)
#else
void StartUp_PostMsgToProcessHandler ( ST_PROC_HANDLE_MSG_Q *msg, int msgsize)
#endif
{
    SYSTEM_STATUS status;

    STARTUP_DBG_FN_ENTRY("StartUp_PostMsgToProcessHandler");

 /* For fixing Warning Type - [-Wtraditional-conversion] */
#ifdef ENABLE_LP64_SUPPORT
    status = SYSTEMITC_API_PostEvent(&f_st_proc_hndl.msgqhndl, (uintptr_t)msg->event, msg, msgsize);
#else
    status = SYSTEMITC_API_PostEvent(&f_st_proc_hndl.msgqhndl, msg->event, msg, msgsize);
#endif
    if (status!=SYSTEMITC_OK)
    {
        STARTUP_DBG_ERROR(("StartUp_PostMsgToProcessHandler: Msg posting failed %d", status ));
    }
    else
    {
        STARTUP_DBG_INFO(("StartUp_PostMsgToProcessHandler: Msg posted successfully"));
    }
    return;
}

/*******************************************************************************
 *  Function Name : StartUp_PostMsgToProcessMonitorHandler
 *  Description   : Post a given message to startup montior thread handler
 *
 *  Parameters    : [in] msg - Process handle message structure
 *                  [in] msgsize - Size of the message
 *  Changes       :
 *  Returns       : void
 ******************************************************************************/
 /* For fixing Warning Type - [-Wtraditional-conversion] */
#ifdef ENABLE_LP64_SUPPORT
void StartUp_PostMsgToProcessMonitorHandler ( ST_PROC_MONITR_HANDLE_MSG_Q *msg, size_t msgsize)
#else
void StartUp_PostMsgToProcessMonitorHandler ( ST_PROC_MONITR_HANDLE_MSG_Q *msg, int msgsize)
#endif
{
    SYSTEM_STATUS status;

    STARTUP_DBG_FN_ENTRY("StartUp_PostMsgToProcessMonitorHandler");

 /* For fixing Warning Type - [-Wtraditional-conversion] */
#ifdef ENABLE_LP64_SUPPORT
    status = SYSTEMITC_API_PostEvent(&f_st_proc_mon_hndl.monitor_msgqhndl, (uintptr_t)msg->event, msg, msgsize);
#else
    status = SYSTEMITC_API_PostEvent(&f_st_proc_mon_hndl.monitor_msgqhndl, msg->event, msg, msgsize);
#endif
    if (status!=SYSTEMITC_OK)
    {
        STARTUP_DBG_ERROR(("StartUp_PostMsgToProcessMonitorHandler : Msg posting failed %d", status ));
    }
    else
    {
        STARTUP_DBG_INFO(("StartUp_PostMsgToProcessMonitorHandler : Msg posted successfully"));
    }
    return;
}

/*******************************************************************************
 *  Function Name : StartUp_MonitorProcesses
 *  Description   : Its a thread to monitor the child process
 *                  it will get signal if any of the child process terminated
 *                  or hanged
 *  Parameters    : [in] - arg - Not used
 *  Changes       :
 *  Returns       : void
 ******************************************************************************/
void *StartUp_MonitorProcesses( void *arg )
{
    uint32_t     noofcycle;
    char    continue_monitor = TRUE;  
    uint8_t pl[SYSTEMITC_API_MAX_PAYLOAD_SIZE];   
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t event;
    size_t pl_size;
#else
    uint32_t event;
    uint32_t pl_size;
#endif /*ENABLE_LP64_SUPPORT*/
    UBYTE err = 0;

    ST_SPAWNED_PROCESS_INFO     *spawned_procinfo;
    SYSTEM_STATUS       status = SYSTEMUTIL_STATUS_FAILED;
    SYSTEMCONFIG_HANDLE cfg_file;
    ST_PROC_MONITR_HANDLE_MSG_Q  *msginfo;
    ST_PROC_MON_LIST             *monitor_procnode;
    ST_PROC_HANDLE_MSG_Q         msg;
    ST_PROC_MON_LIST            *tmpmonitor_proclist;

    STARTUP_DBG_FN_ENTRY("StartUp_MonitorProcesses");

    StartUp_ThreadCreate( &f_ProcSocMonitorThread, PROC_SIOCKET_MONITOR_THREAD_NAME,
        StartUp_SocketMonitor, NULL, SYSTEMUTIL_THR_STATE_JOINABLE);

    /* Read Timeout value from process config file for sending alive signal
       to other process */
    status = SYSTEMCONFIG_OpenFile(PROCESS_CONFIG_FILE_NAME, &cfg_file);

    status = SYSTEMCONFIG_GetIntegerValue(cfg_file,PROCESS_INFO_CONFIG_SECTION_ID,
        PROCESS_MONITOR_CONFIG_EXIT_CYCLE_ID, &noofcycle);
    if ((SYSTEMCONFIG_STATUS_OK != status))
    {
        STARTUP_DBG_ERROR(("Can't Read No of cycle to be wait for to decide is the process hanged...Set default cycle count as 3\n"));
        noofcycle = 3; /* 3 cycle */
    }

    (void)SYSTEMCONFIG_CloseFile(cfg_file);

    /* Wait till the bootup process are spawned */
    OSSemPend (f_st_proc_mon_hndl.sem, 0, &err);

    while (continue_monitor)
    {
        status = SYSTEMITC_API_PendEvent(&f_st_proc_mon_hndl.monitor_msgqhndl, SYSTEMITC_API_PEND_FOREVER);

        if (status != SYSTEMITC_OK)
        {
            STARTUP_DBG_ERROR(("StartUp_MonitorProcesses: PendEvent is Failed"));
            continue;
        }
        else
        {
            /* Read the message and do the action based on the msg ype */
            /* Read event*/
            pl_size = (uint32_t)SYSTEMITC_API_MAX_PAYLOAD_SIZE;
            status = SYSTEMITC_API_ReadEvent(&f_st_proc_mon_hndl.monitor_msgqhndl, &event,
                (uint8_t *)pl, &pl_size);

            if (status != SYSTEMITC_OK)
            {
                STARTUP_DBG_ERROR(("StartUp_MonitorProcesses: ReadEvent Failed"));
                continue;
            }

            STARTUP_DBG_INFO(("StartUp_MonitorProcesses: read the message successfully"));
            msginfo = (ST_PROC_MONITR_HANDLE_MSG_Q*)pl;

            switch (msginfo->event)
            {
            case PROCESS_SOC_CONEECTION_EVENT:
                STARTUP_DBG_INFO(("PROCESS_SOC_CONEECTION_EVENT Received"));
                spawned_procinfo = f_st_proc_hndl.spawned_procinfo;

                /* Find the connected socket process info node */
                while(spawned_procinfo)
                {
                    if(!(strcmp((char *)spawned_procinfo->proc_info->proc_name, (char *)msginfo->payload.sockconmsg.proc_name)))
                    {
                        STARTUP_DBG_INFO(("Connected Processname %s", spawned_procinfo->proc_info->proc_name));
                        break;
                    }
                    spawned_procinfo = spawned_procinfo->next;
                }

                if(spawned_procinfo)
                {
                    /* Store this handle in the monitor list */
                    monitor_procnode = StartUp_Malloc(sizeof(ST_PROC_MON_LIST));
                    memset(monitor_procnode, 0x00, sizeof(ST_PROC_MON_LIST));
                    if(monitor_procnode)
                    {
                        strncpy((char *)monitor_procnode->proc_name, (char *)spawned_procinfo->proc_info->proc_name, MAX_IPC_NAME_LENGTH-1);
                        monitor_procnode->proc_pid          = spawned_procinfo->proc_pid;
                        monitor_procnode->clientsocket      = msginfo->payload.sockconmsg.clientsocket;
                        monitor_procnode->IsAlive           = TRUE;
                        monitor_procnode->IsWaitingForSignal= FALSE;
                        monitor_procnode->poolcount         = 0;
                        monitor_procnode->timeout           = spawned_procinfo->proc_info->timeout;
                        monitor_procnode->next              = NULL;

                        if( f_st_proc_mon_hndl.monitor_proclist == NULL )
                        {
                            f_st_proc_mon_hndl.monitor_proclist = monitor_procnode;
                        }
                        else
                        {
                            tmpmonitor_proclist = f_st_proc_mon_hndl.monitor_proclist;
                            while(tmpmonitor_proclist->next)
                            {
                                tmpmonitor_proclist = tmpmonitor_proclist->next;
                            }
                            tmpmonitor_proclist->next = monitor_procnode;

                        }
                        f_st_proc_mon_hndl.monitor_proccount++;

                        Startup_ProcMonitorTimerStart(monitor_procnode);
                    }
                    else
                    {
                        STARTUP_DBG_ERROR(("Memory allocation is failed to store the montor proc info"));
                    }
                }
                break;

            case PROCESS_MONITOR_ALARM_EVENT:
                STARTUP_DBG_INFO(("PROCESS_MONITOR_ALARM_EVENT Received"));

                monitor_procnode = msginfo->payload.timeoutnode.monitor_procnode;
                if(monitor_procnode)
                {
                    if( (monitor_procnode->IsWaitingForSignal == TRUE) &&
                        (monitor_procnode->IsAlive==FALSE) )
                    {
                        if(monitor_procnode->poolcount==noofcycle)
                        {
                            STARTUP_DBG_INFO(("%s process is not ALIVE \n", monitor_procnode->proc_name));
                            STARTUP_DBG_INFO(("%s process is not ALIVE till %d cycle \n", monitor_procnode->proc_name, noofcycle));

                            /* Process may be hanged or terminated, do the needful action */
                            /* Inform to proces handler about process hanged event */
                            msg.event = PROCESS_HANGED_EVENT;
                            msg.payload.desmsg.proc_pid = monitor_procnode->proc_pid;

                            /* Remove the monitor list */
                            StartUpFreeNodeInMoniorList(monitor_procnode->proc_pid);

                            /* Send the client connection handle to monitor process to send */
                            /* signal to check is the process alive or not */
 /* For fixing Warning Type - [-Wtraditional-conversion] */
#ifdef ENABLE_LP64_SUPPORT
                            status = SYSTEMITC_API_PostEvent(&f_st_proc_hndl.msgqhndl,
                                        (uintptr_t)msg.event, &msg, sizeof(msg));
#else
                            status = SYSTEMITC_API_PostEvent(&f_st_proc_hndl.msgqhndl,
                                        msg.event, &msg, sizeof(msg));
#endif
                            if (status!=SYSTEMITC_OK)
                            {
                                STARTUP_DBG_ERROR(("StartUp_MonitorProcesses: Msg posting failed %d", status ));
                            }
                            else
                            {
                                STARTUP_DBG_INFO(("StartUp_MonitorProcesses: Msg posted successfully"));
                            }
                            break;
                        }
                        else
                        {
                            monitor_procnode->poolcount++;
                        }
                    }
                    else
                    {
                        STARTUP_DBG_INFO(("%s process is ALIVE \n", monitor_procnode->proc_name));
                        monitor_procnode->poolcount = 0;
                        monitor_procnode->IsWaitingForSignal = FALSE;

                        STARTUP_DBG_INFO(("Send IS Process Alive Signal to %s process", monitor_procnode->proc_name));
                        monitor_procnode->IsAlive = FALSE;
                        monitor_procnode->IsWaitingForSignal = TRUE;
                        send(monitor_procnode->clientsocket, "?", 1, MSG_OOB);
                    }
                    /* Restart the timer again....Repeat alaram is not working in CMCF sys alaram component */
                    Startup_ProcMonitorTimerStart(monitor_procnode);
                }
                break;

            case PROCESS_STOP_MONITOR_EVENT:
                STARTUP_DBG_INFO(("PROCESS_STOP_MONITOR_EVENT Received"));
                StartUpFreeNodeInMoniorList(msginfo->payload.sockdisconmsg.proc_pid);
                break;

            case PROCESS_CRASHED_EVENT:
                STARTUP_DBG_INFO(("PROCESS_CRASHED_EVENT Received"));

                StartUpFreeNodeInMoniorList(msginfo->payload.sockdisconmsg.proc_pid);

                /* Inform to proces handler about process crashed event */
                msg.event = PROCESS_DESTROYED_EVENT;
                msg.payload.desmsg.proc_pid = msginfo->payload.sockdisconmsg.proc_pid;
                msg.payload.desmsg.signal = msginfo->payload.sockdisconmsg.signal;

                /* Send the client connection handle to monitor process to send */
                /* signal to check is the process alive or not */
 /* For fixing Warning Type - [-Wtraditional-conversion] */
#ifdef ENABLE_LP64_SUPPORT
                status = SYSTEMITC_API_PostEvent(&f_st_proc_hndl.msgqhndl,
                            (uintptr_t)msg.event, &msg, sizeof(msg));
#else
                status = SYSTEMITC_API_PostEvent(&f_st_proc_hndl.msgqhndl,
                            msg.event, &msg, sizeof(msg));
#endif
                if (status!=SYSTEMITC_OK)
                {
                    STARTUP_DBG_ERROR(("StartUp_MonitorProcesses: Msg posting failed %d", status ));
                }
                else
                {
                    STARTUP_DBG_INFO(("StartUp_MonitorProcesses: Msg posted successfully"));
                }

                break;
            }
        }
    }

    return 0;
}

/*******************************************************************************
 *  Function Name : StartUp_SocketMonitor
 *  Description   :
 *  Parameters    : none
 *  Changes       :
 *  Returns       : void
 ******************************************************************************/
void *StartUp_SocketMonitor( void *arg )
{
    int sd;
    int client;
    struct sockaddr_in addr;
    struct sigaction act;
 /* For fixing Warning Type - [-Wconversion] */
#ifdef ENABLE_LP64_SUPPORT
    ssize_t     bytes;
#else
    int     bytes;
#endif
    char    proc_name[MAX_IPC_NAME_LENGTH] = {0};
    ST_PROC_MONITR_HANDLE_MSG_Q stmsg={0};

    SYSTEM_STATUS       status = SYSTEMUTIL_STATUS_FAILED;
    SYSTEMCONFIG_HANDLE cfg_file;
    uint32_t port_num;

    STARTUP_DBG_FN_ENTRY("StartUp_SocketMonitor");

    /* Read Timeout value from process config file for sending alive signal
       to other process */
    status = SYSTEMCONFIG_OpenFile(PROCESS_CONFIG_FILE_NAME, &cfg_file);

    /* Read number of process info configured in process.cfg */
    status = SYSTEMCONFIG_GetIntegerValue(cfg_file, (const char *)PROCESS_INFO_CONFIG_SECTION_ID,
        (const char *)PROCESS_MONITOR_SOCKET_ADDR_KEY_ID, &port_num);
    if ((SYSTEMCONFIG_STATUS_OK != status))
    {
        /* If user's priority is valid */
        STARTUP_DBG_ERROR(("Can't Read socket address configured \n"));
        port_num = PROCESS_MONITOR_SOCKET_ADDR_DEFAULT_VALUE;
    }
    (void)SYSTEMCONFIG_CloseFile(cfg_file);

    memset(&act, 0x00, sizeof(act));
    act.sa_handler = Startup_SignalHandler;
    act.sa_flags   = SA_RESTART;
    sigaction(SIGURG, &act, 0);     /* connect SIGURG signal */

    sd = socket(PF_INET, SOCK_STREAM, 0);

    memset(&addr, 0x00, sizeof(addr));
    addr.sin_family         = AF_INET;
    addr.sin_port           = htons(port_num);
    inet_aton(PROCESS_MONITOR_SOCKET_ADDRESS, &addr.sin_addr);

    if ( bind(sd, (struct sockaddr*)&addr, sizeof(addr)) != 0 )
    {
        STARTUP_DBG_ERROR(("Bind is failed"));
        return 0;
    }

    if ( ( listen(sd, 5) ) != 0 )
    {
        STARTUP_DBG_ERROR(("Listen is failed : errno %d \n\n", errno ));
        return 0;
    }

    for (;;)
    {
        STARTUP_DBG_INFO(("Waiting for client accept \n"));
        client = accept(sd, 0, 0);
        if( client > 0 )
        {
            STARTUP_DBG_INFO(("One client connection is established"));

            /* Read the data from client and check the which process client is */
            /* connected currently */
            bytes = recv(client, proc_name, sizeof(proc_name), 0);
            if( bytes > 0 )
            {
                if ( fcntl(client, F_SETFL, O_NONBLOCK) != 0 )
                {
                    STARTUP_DBG_ERROR(("Client Socket set as noblock is failed"));
                }

                if ( fcntl(client, F_SETOWN, getpid()) != 0 )
                {
                    STARTUP_DBG_ERROR(("Client thread Set owner is failed"));
                }
                STARTUP_DBG_INFO(("Connected Socket procee name %s", proc_name ));

                stmsg.event = PROCESS_SOC_CONEECTION_EVENT;
                stmsg.payload.sockconmsg.clientsocket = client;
                strncpy(stmsg.payload.sockconmsg.proc_name, proc_name, MAX_IPC_NAME_LENGTH-1);

                /* Send the client connection handle to monitor process to send */
                /* signal to check is the process alive or not */
 /* For fixing Warning Type - [-Wtraditional-conversion] */
#ifdef ENABLE_LP64_SUPPORT
                status = SYSTEMITC_API_PostEvent(&f_st_proc_mon_hndl.monitor_msgqhndl,
                            (uintptr_t)stmsg.event, &stmsg, sizeof(stmsg));
#else
                status = SYSTEMITC_API_PostEvent(&f_st_proc_mon_hndl.monitor_msgqhndl,
                            stmsg.event, &stmsg, sizeof(stmsg));

#endif
                if (status!=SYSTEMITC_OK)
                {
                    STARTUP_DBG_ERROR(("StartUp_SocketMonitor: Msg posting failed %d", status ));
                }
                else
                {
                    STARTUP_DBG_INFO(("StartUp_SocketMonitor: Msg posted successfully"));
                }
            }
        }
    }

    return 0;
}

/*******************************************************************************
 *  Function Name : StartUp_ProcessesHandler
 *  Description   : Its a thread to handle statup process functionality
 *                  It handles the below events,
 *                  PROCESS_SPAWN_EVENT
 *                  PROCESS_STOP_EVENT
 *                  PROCESS_CONNECTION_ESTABLISTED_EVENT
 *                  PROCESS_CONNECTION_DESTROYED_EVENT
 *  Parameters    : none
 *  Changes       :
 *  Returns       : void
 ******************************************************************************/
void *StartUp_ProcessesHandler( void *arg )
{
	int ret=0;
#ifdef ENABLE_L64_SUPPORT
    uintptr_t event;
    size_t pl_size;
#else
    uint32_t event;
    uint32_t pl_size;
#endif /*ENABLE_LP64_SUPPORT*/
    uint8_t pl[SYSTEMITC_API_MAX_PAYLOAD_SIZE];
    uint8_t bootproc_count = 0;

    SYSTEM_STATUS status = SYSTEMITC_OK;
    ST_PROC_HANDLE_MSG_Q  *msginfo;

    ST_SPAWNED_PROCESS_INFO *spawned_procinfo;
    ST_SPAWNED_PROCESS_INFO *tmpspawned_procinfo;
    IPC_CONNECTED_CLIENT    *client;
    ST_PROC_MONITR_HANDLE_MSG_Q msg;

    STARTUP_DBG_FN_ENTRY("StartUp_SocketMonitor");

    STARTUP_DBG_INFO(("StartUp_ProcessesHandler: Started"));

    while (TRUE)
    {
        STARTUP_DBG_INFO(("StartUp_ProcessesHandler: Waiting for message."));
        status = SYSTEMITC_API_PendEvent(&f_st_proc_hndl.msgqhndl, SYSTEMITC_API_PEND_FOREVER);

        if (status != SYSTEMITC_OK)
        {
            STARTUP_DBG_ERROR(("StartUp_ProcessesHandler: Invalid Msg received"));
            continue;
        }

        STARTUP_DBG_INFO(("StartUp_ProcessesHandler: Got message to read"));

        /* Read event*/
        pl_size = (uint32_t)SYSTEMITC_API_MAX_PAYLOAD_SIZE;
        status = SYSTEMITC_API_ReadEvent(&f_st_proc_hndl.msgqhndl, &event,
            (uint8_t *)pl, &pl_size);

        if (status != SYSTEMITC_OK)
        {
            STARTUP_DBG_ERROR(("StartUp_ProcessesHandler: ReadEvent Failed"));
            continue;
        }

        STARTUP_DBG_INFO(("StartUp_ProcessesHandler: read the message successfully"));
        msginfo = (ST_PROC_HANDLE_MSG_Q*)pl;

        switch (msginfo->event)
        {
        case PROCESS_SPAWN_EVENT:
            STARTUP_DBG_INFO(("StartUp_ProcessesHandler: PROCESS_SPAWN_EVENT"));
            switch (msginfo->payload.spawnmsg.spawntype)
            {
            case PROCESS_SPAWN_ON_BOOTUP:
                bootproc_count = 0;
                StartUp_CreateBootupProcesses();
                break;

            case PROCESS_SPAWN_ON_REQUEST:
                spawned_procinfo = NULL;
                /* If process on single instance, Check the requested engine already spawned or not */
                if(msginfo->payload.spawnmsg.procinfo->proc_instance == PROCESS_ON_SINGLE_INSTANCE)
                {
                    spawned_procinfo = f_st_proc_hndl.spawned_procinfo;
                    /* Find the connected proc node from the spawned proc list */
                    while (spawned_procinfo)
                    {
                        if (spawned_procinfo->proc_info == msginfo->payload.spawnmsg.procinfo)
                        {
                            STARTUP_DBG_INFO((" %s process engine is already spwned",
                                                spawned_procinfo->proc_info->proc_name));
                            break;
                        }
                        spawned_procinfo = spawned_procinfo->next;
                    }
                }

                if(spawned_procinfo)
                {
                    if (spawned_procinfo->proc_info->proc_type == PROCESS_TYPE_APPLICATION)
                    {
                        if(spawned_procinfo->app_url)
                        {
                            StartUp_Free(spawned_procinfo->app_url);
                            spawned_procinfo->app_url = NULL;
                        }

                        spawned_procinfo->app_url = msginfo->payload.spawnmsg.url;
                        /* Send the STARTED notification only if the process in RUNNING state */
                        if(spawned_procinfo->proc_state == PROCESS_RUNNING_STATE)
                        {
                            /* ON_REQUEST process connection established mesns, the MW */
                            /* requested engine process is spawned and connected successfully */
                            /* Send ENGINE started notification to MW */
                            client = Startup_GetClientHandle(spawned_procinfo->proc_info->notify_procid);
                            if(client)
                                Startup_PostEngineStartedEvent( client, spawned_procinfo->app_url );
                        }
                    }
                    else
                    {
                        STARTUP_DBG_INFO(("%s is not an application process. No need to send notification.",
                                            spawned_procinfo->proc_info->proc_name));
                    }
                }
                else
                {
                    StartUp_CreateRequestedProcesses(msginfo);
                }
                break;

            default:
                STARTUP_DBG_ERROR(("StartUp_ProcessesHandler: Invalid Spawn Type"));
                break;
            }
            break;

        case PROCESS_CONNECTION_ESTABLISTED_EVENT:
            STARTUP_DBG_INFO(("StartUp_ProcessesHandler: PROCESS_CONNECTION_ESTABLISTED_EVENT"));
            spawned_procinfo = f_st_proc_hndl.spawned_procinfo;

#ifdef ENABLE_ANDROID_SUPPORT
            while (spawned_procinfo)
            {
                STARTUP_DBG_INFO(("spawned_proc_pid[%d] client_version[%d]",
                    spawned_procinfo->proc_pid, msginfo->payload.client.version));

                if ((ANDROID_PROCESS_PID_START > spawned_procinfo->proc_pid) && (ANDROID_PROCESS_PID_END < spawned_procinfo->proc_pid))
                {
                    spawned_procinfo->proc_pid = msginfo->payload.client.version;
                    break;
                }
                spawned_procinfo = spawned_procinfo->next;
            }
            spawned_procinfo = f_st_proc_hndl.spawned_procinfo;
#endif

            /* Find the connected proc node from the spawned proc list */
            while (spawned_procinfo)
            {
                /* Version field filled with the process PID value */
                if (spawned_procinfo->proc_pid == msginfo->payload.client.version)
                {
                    break;
                }
                spawned_procinfo = spawned_procinfo->next;
            }

            if (spawned_procinfo)
            {
                /* Store the client connection handle */
                spawned_procinfo->client = msginfo->payload.client;

                STARTUP_DBG_INFO(("StartUp_ProcessesHandler: PROCESS_CONNECTION_ESTABLISTED_EVENT "
                    "from the %s process", spawned_procinfo->proc_info->proc_name));
/* TODO : This systemd notification needs to be done from mws.c for MW, once startup process is removed */
#ifdef SYSTEMD_SUPPORT
/* For fixing Warning Type - [-Wpointer-sign] */
#ifdef ENABLE_LP64_SUPPORT
                if(!strcmp((const char *)spawned_procinfo->proc_info->proc_name,"MW"))
#else
                if(!strcmp(spawned_procinfo->proc_info->proc_name,"MW"))
#endif
                {
                        ret = sd_notify(0, "READY=1");
                        STARTUP_DBG_INFO(("**** PROCESS_CONNECTION_ESTABLISTED_EVENT :: Return value of sd_notify = %d **** \n", ret));
                }
#endif

                /* Send the INIT_PROCESS command */
                if ((spawned_procinfo->proc_info->start_time == ON_BOOTUP) &&
                    (spawned_procinfo->proc_info->proc_type != PROCESS_TYPE_APPLICATION))
                {
                    bootproc_count++;
                    if (bootproc_count == f_st_proc_hndl.bootup_proccount)
                    {
                        STARTUP_DBG_INFO(("StartUp_ProcessesHandler: Total No "
                            "of Bootup Process Running %d ", bootproc_count ));
                        StartUp_RunBootupProcess(bootproc_count);
                    }
                }
                else
                {
                    /* Handling for ON_REQUEST process connection established response from client */
                    Startup_PostEventToClient(&spawned_procinfo->client,
                        IPC_PROC_EVENT_INIT, IPC_MSG_TYPE_SYNC);
                    Startup_PostEventToClient(&spawned_procinfo->client,
                        IPC_PROC_EVENT_RUN, IPC_MSG_TYPE_SYNC);
                    spawned_procinfo->proc_state = PROCESS_RUNNING_STATE;

                    /* ON_REQUEST process connection established mesns, the MW */
                    /* requested engine process is spawned and connected successfully */
                    /* Send ENGINE started notification to MW */
                    client = Startup_GetClientHandle(spawned_procinfo->proc_info->notify_procid);
                    if(client)
                        Startup_PostEngineStartedEvent( client, spawned_procinfo->app_url );
                }
            }
            else
            {
                STARTUP_DBG_ERROR(("StartUp_ProcessesHandler: Connection establised"
                    "process info is not present in the spawned process list"));
            }
#if defined(ENABLE_ANDROID_SUPPORT) && defined(ENABLE_BUILD_MW_AS_SO)
            CATIS_PostProcessComplete();
#endif
            break;

        case PROCESS_STOP_EVENT:
            STARTUP_DBG_INFO(("StartUp_ProcessesHandler: PROCESS_STOP_EVENT"));
            spawned_procinfo = f_st_proc_hndl.spawned_procinfo;

            while(spawned_procinfo)
            {
                if(spawned_procinfo->app_url)
                {
                    if(!(strcmp((char *)spawned_procinfo->app_url, (char *)msginfo->payload.stopmsg.url)))
                    {
                        STARTUP_DBG_INFO(("StartUp_ProcessesHandler: Stopped Process Name %s", spawned_procinfo->proc_info->proc_name));

                        if((spawned_procinfo->proc_info->start_time == ON_REQUEST) || (msginfo->payload.stopmsg.force_stop))
                        {
                            Startup_PostEventToClient( &(spawned_procinfo->client), IPC_PROC_EVENT_STOP, IPC_MSG_TYPE_ASYNC );
                        }
                        else
                        {
                            client = Startup_GetClientHandle(spawned_procinfo->proc_info->notify_procid);
                            if(client)
                                Startup_PostEventToClient(client,
                                    APPMGR_RPC_MSG_ID_ENGINE_STOPPED, IPC_MSG_TYPE_ASYNC);

                            #ifndef FEATURE_NETFLIX_APP_SUSPEND
                            /* Free the allocated resource */
                            if(spawned_procinfo->app_url)
                            {
                                StartUp_Free(spawned_procinfo->app_url);
                                spawned_procinfo->app_url = NULL;
                            }
                            #endif
                        }
                        break;
                    }
                }
                spawned_procinfo = spawned_procinfo->next;
            }

            if(msginfo->payload.stopmsg.url)
                StartUp_Free(msginfo->payload.stopmsg.url);
            break;

        case PROCESS_CONNECTION_DESTROYED_EVENT:
        case PROCESS_KILL_EVENT:

            STARTUP_DBG_INFO(("StartUp_ProcessesHandler: process connectionions are terminated Event ID %d ",
                msginfo->event));
            spawned_procinfo = f_st_proc_hndl.spawned_procinfo;
            tmpspawned_procinfo = NULL;
            while (spawned_procinfo)
            {
                if ((msginfo->event == PROCESS_CONNECTION_DESTROYED_EVENT) &&
                    (spawned_procinfo->client.client_handle == msginfo->payload.desmsg.client.client_handle))
                {
                    break;
                }

                if ((msginfo->event == PROCESS_KILL_EVENT) && (spawned_procinfo->app_url) &&
                    (!(strcmp((char *)spawned_procinfo->app_url, (char *)msginfo->payload.killmsg.url))) )
                {
                    break;
                }
                tmpspawned_procinfo = spawned_procinfo;
                spawned_procinfo = spawned_procinfo->next;
            }

            if (spawned_procinfo)
            {
                STARTUP_DBG_INFO(("StartUp_ProcessesHandler: %s process connectionions are terminated Event ID %d ",
                    spawned_procinfo->proc_info->proc_name, msginfo->event));
                if ((spawned_procinfo->proc_state == PROCESS_RUNNING_STATE) && ( msginfo->event == PROCESS_CONNECTION_DESTROYED_EVENT))
                {
                    /* Stop monitoring thread */
                    msg.event = PROCESS_STOP_MONITOR_EVENT;
                    msg.payload.sockdisconmsg.proc_pid = spawned_procinfo->proc_pid;

                    /* Send the client connection handle to monitor process to send */
                    /* signal to check is the process alive or not */
 /* For fixing Warning Type - [-Wtraditional-conversion] */
#ifdef ENABLE_LP64_SUPPORT
                    status = SYSTEMITC_API_PostEvent(&f_st_proc_mon_hndl.monitor_msgqhndl,
                                (uintptr_t)msg.event, &msg, sizeof(msg));
#else
                    status = SYSTEMITC_API_PostEvent(&f_st_proc_mon_hndl.monitor_msgqhndl,
                                msg.event, &msg, sizeof(msg));
#endif
                    if (status!=SYSTEMITC_OK)
                    {
                        STARTUP_DBG_ERROR(("StartUp_ProcessesHandler: Msg posting failed %d", status ));
                    }
                    else
                    {
                        STARTUP_DBG_INFO(("StartUp_ProcessesHandler: Msg posted successfully"));
                    }

                    client = Startup_GetClientHandle(spawned_procinfo->proc_info->notify_procid);
                    if(client)
                        Startup_PostEventToClient(client,
                            APPMGR_RPC_MSG_ID_ENGINE_STOPPED, IPC_MSG_TYPE_ASYNC);

                    /* free the current proc info node */
                    if (tmpspawned_procinfo)
                    {
                        tmpspawned_procinfo->next = spawned_procinfo->next;
                    }
                    else
                    {
                        f_st_proc_hndl.spawned_procinfo = spawned_procinfo->next;
                    }

                    /* Free the allocated resource */
                    if(spawned_procinfo->app_url)
                        StartUp_Free(spawned_procinfo->app_url);
                    StartUp_Free(spawned_procinfo);
                }
                else if (msginfo->event == PROCESS_KILL_EVENT)
                {
                    STARTUP_DBG_INFO(("StartUp_ProcessesHandler: %s Process to be Killed",
                    spawned_procinfo->proc_info->proc_name));

                    /* Kill the process */
                    Startup_KillChildProcess(spawned_procinfo->proc_pid);

                    /* Free the Startup IPC server client connected resource */
                    IPCServer_SelfClientConnectionClose(&(spawned_procinfo->client));

                    /* free the current proc info node */
                    if (tmpspawned_procinfo)
                    {
                        tmpspawned_procinfo->next = spawned_procinfo->next;
                    }
                    else
                    {
                        f_st_proc_hndl.spawned_procinfo = spawned_procinfo->next;
                    }
                    /* Free the allocated resource */
                    if(spawned_procinfo->app_url)
                        StartUp_Free(spawned_procinfo->app_url);
                    StartUp_Free(spawned_procinfo);

                    if(msginfo->payload.killmsg.url)
                        StartUp_Free(msginfo->payload.killmsg.url);
                }
            }
            break;

        case PROCESS_HANGED_EVENT:
        case PROCESS_DESTROYED_EVENT:
            STARTUP_DBG_INFO(("StartUp_ProcessesHandler: %s Event Received",
                    ( msginfo->event == PROCESS_HANGED_EVENT )?"HANGED":"CRASHED"));

            spawned_procinfo = f_st_proc_hndl.spawned_procinfo;

            tmpspawned_procinfo = NULL;

            while (spawned_procinfo)
            {
                if (spawned_procinfo->proc_pid == msginfo->payload.desmsg.proc_pid)
                {
                    break;
                }
                tmpspawned_procinfo = spawned_procinfo;
                spawned_procinfo = spawned_procinfo->next;
            }

            if (spawned_procinfo)
            {
                if ((msginfo->event == PROCESS_DESTROYED_EVENT) && (msginfo->payload.desmsg.signal == SIGKILL))
                {
                    StartUp_HandleSigKill(spawned_procinfo);
                }

                spawned_procinfo->proc_state = PROCESS_HANGED_STATE;
                STARTUP_DBG_INFO(("StartUp_ProcessesHandler: %s process is %s",
                    spawned_procinfo->proc_info->proc_name, ( msginfo->event == PROCESS_HANGED_EVENT )?"HANGED":"CRASHED"));

                /* Notify to APPMGR if process type is application */
                switch(spawned_procinfo->proc_info->procexit_action)
                {
                case PROCESS_EXIT_SIGNAL_ACTION_REBOOT:
                    STARTUP_DBG_INFO(("StartUp_ProcessesHandler: Process Exit action as REBOOT"));
                    /* Reboot the box */
                    StartupRebootSystem();
                    break;

                case PROCESS_EXIT_SIGNAL_ACTION_NOTIFY:
                    STARTUP_DBG_INFO(("StartUp_ProcessesHandler: Process Exit action as NOTIFY"));
                    /* Notify to configured process id */
                    client = Startup_GetClientHandle(spawned_procinfo->proc_info->notify_procid);
                    if(client)
                    {
                        if( msginfo->event == PROCESS_HANGED_EVENT )
                        {
                            Startup_PostEventToClient(client,
                                APPMGR_RPC_MSG_ID_ENGINE_HANGED, IPC_MSG_TYPE_ASYNC);
                        }
                        else
                        {
                            /* Free the Startup IPC server client connected resource */
                            IPCServer_SelfClientConnectionClose(&(spawned_procinfo->client));

                            Startup_PostEventToClient(client,
                                APPMGR_RPC_MSG_ID_ENGINE_DESTROYED, IPC_MSG_TYPE_ASYNC);

                            /* free the current proc info node */
                            if (tmpspawned_procinfo)
                            {
                                tmpspawned_procinfo->next = spawned_procinfo->next;
                            }
                            else
                            {
                                f_st_proc_hndl.spawned_procinfo = spawned_procinfo->next;
                            }
                            /* Free the allocated resource */
                            if(spawned_procinfo->app_url)
                                StartUp_Free(spawned_procinfo->app_url);
                            StartUp_Free(spawned_procinfo);
                        }
                    }
                    break;

                case PROCESS_EXIT_SIGNAL_ACTION_IGNORE:
                default:
                    STARTUP_DBG_INFO(("StartUp_ProcessesHandler: Process Exit action as IGNORE"));
                    break;
                }
            }
            break;

        default:
            STARTUP_DBG_ERROR(("StartUp_ProcessesHandler: Invalid Event"));
            break;
        }
    }
    return 0;
}

/*******************************************************************************
 *  Function Name : StartUp_RunBootupProcess
 *  Description   : Send the handshaking events to all the OB BOOTUP type process
 *                  once all the bootup process are connected with startup process
 *  Parameters    : [in] bootproc_count - Number of process created on bootup
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void StartUp_RunBootupProcess(uint8_t bootproc_count)
{
    int count=0;
    ST_SPAWNED_PROCESS_INFO *spawned_procinfo;

    STARTUP_DBG_FN_ENTRY("StartUp_RunBootupProcess:");

    /* All the Bootup process server is created and
     * connection established with startup server.
     * So Post the init event to all the bootup process now.
     * The init event send it as SYNC message, so after init event,
     * send the RUN command also */
    count = 0;

    /* send INIT to all process first and than RUN to all process */
    spawned_procinfo = f_st_proc_hndl.spawned_procinfo;

    while ((count < bootproc_count) && (spawned_procinfo))
    {
        /* If its third party bootup process, don't send the INIT event to it, as it doesn't make any sense for them */
        if ((spawned_procinfo->proc_info->start_time == ON_BOOTUP ) && (spawned_procinfo->proc_info->proc_type != PROCESS_TYPE_THIRDPARTY))
        {
            STARTUP_DBG_INFO(("StartUp_RunBootupProcess: Send Init Event to Connected client %s %d",
                spawned_procinfo->proc_info->proc_name, &spawned_procinfo->client));
            {
                /* Handling for ON_REQUEST process connection established response from client */
                Startup_PostEventToClient(&spawned_procinfo->client,
                    IPC_PROC_EVENT_INIT, IPC_MSG_TYPE_SYNC);
            }
        }

        spawned_procinfo = spawned_procinfo->next;
        /* If its third party bootup process, don't increment the bootup count as we are not sending any event to them */
        if((spawned_procinfo) && (spawned_procinfo->proc_info->proc_type != PROCESS_TYPE_THIRDPARTY))
           count++;
    }

    /* Now Send run event to all the bootup process */
    count = 0;
    spawned_procinfo = f_st_proc_hndl.spawned_procinfo;
    while ((count < bootproc_count) && (spawned_procinfo))
    {
        /* If its third party bootup process, don't send the RUN event to it, as it doesn't make any sense for them */
        if ((spawned_procinfo->proc_info->start_time == ON_BOOTUP ) && (spawned_procinfo->proc_info->proc_type != PROCESS_TYPE_THIRDPARTY))
        {
            STARTUP_DBG_INFO(("StartUp_RunBootupProcess: Send Run Event to Connected client %s %d",
                spawned_procinfo->proc_info->proc_name, &spawned_procinfo->client));
            {
                Startup_PostEventToClient(&spawned_procinfo->client,
                    IPC_PROC_EVENT_RUN, IPC_MSG_TYPE_SYNC);
                spawned_procinfo->proc_state = PROCESS_RUNNING_STATE;
            }
        }

        spawned_procinfo = spawned_procinfo->next;
        /* If its third party bootup process, don't increment the bootup count as we are not sending any event to them */
        if((spawned_procinfo) && (spawned_procinfo->proc_info->proc_type != PROCESS_TYPE_THIRDPARTY))
           count++;
    }

    STARTUP_DBG_FN_EXIT("StartUp_RunBootupProcess");

    return;
}

/*******************************************************************************
 *  Function Name : StartUp_CreateBootupProcesses
 *  Description   : It refer the process info list and spawn the process if
 *                  process type is ON_BOOTUP
 *                  Populate the spawned process info and stored it in startup
 *                  process handle
 *  Parameters    : none
 *  Changes       :
 *  Returns       : none
 ******************************************************************************/
static void StartUp_CreateBootupProcesses(void)
{
    ST_PROCESS_INFO         *procinfo;
    ST_SPAWNED_PROCESS_INFO *spawned_procinfo;
    ST_SPAWNED_PROCESS_INFO *tmpspawned_procinfo;
    char *tagname = NULL;

    STARTUP_DBG_FN_ENTRY("StartUp_CreateBootupProcesses:");

    f_st_proc_hndl.bootup_proccount = 0;

    for (procinfo = f_st_proc_info.procinfo; procinfo;
        procinfo = procinfo->next)
    {
        if ((procinfo->start_time != ON_BOOTUP) || (procinfo->proc_type == PROCESS_TYPE_APPLICATION))
            continue;

        STARTUP_DBG_INFO(("StartUp_CreateBootupProcesses: Creating :%s Process.",
            procinfo->proc_name));

        /* For IB Target: We see a race condition with PVR build, wher DCTAP fails to get db files when it inits.
                  Hence delaying it, so that core has time to create the db files, before DCTAP is up. This affects targets using DCTAP process.
                  This delay should be removed when proper notification system implemented to start processes one after the other */
/* For fixing Warning Type - [-Wpointer-sign] */
#ifdef ENABLE_LP64_SUPPORT
        if(strcmp((const char *)procinfo->proc_name,"DCTAP") == 0)
#else
        if(strcmp(procinfo->proc_name,"DCTAP") == 0)
#endif
        {
            sleep(10);
        }

#ifdef FEATURE_PROCESS_PRIVILEGE
        StartUp_GetPrivilegeConfiguration(procinfo->process_id, &tagname);
#endif /* FEATURE_PROCESS_PRIVILEGE */

        spawned_procinfo = StartUp_Malloc(sizeof(ST_SPAWNED_PROCESS_INFO));
        if (!spawned_procinfo)
        {
            STARTUP_DBG_ERROR(("StartUp_CreateBootupProcesses: StartUp_Malloc Failed"));
            continue;
        }

        spawned_procinfo->proc_pid = StartUp_Spawn(procinfo, tagname);
        if (spawned_procinfo->proc_pid < 0)
        {
            STARTUP_DBG_ERROR(("StartUp_CreateBootupProcesses: Failed to create:%s Process.",
                procinfo->proc_name));
            continue;
        }

        /* Store the static process info reference in the spawned process handle */
        spawned_procinfo->proc_info = procinfo;
        spawned_procinfo->app_url   = NULL;
        spawned_procinfo->next      = NULL;

        STARTUP_DBG_INFO(("StartUp_CreateBootupProcesses: Spawned :%s Process. cpid:%d",
            spawned_procinfo->proc_info->proc_name, spawned_procinfo->proc_pid));

        f_st_proc_hndl.spawnedproc_count++;
        /* If its third party bootup process, don't increment the bootup count as we will not get the ESTABLISH event from them */
        if(procinfo->proc_type != PROCESS_TYPE_THIRDPARTY)
            f_st_proc_hndl.bootup_proccount++;

        if (f_st_proc_hndl.spawned_procinfo == NULL)
        {
            f_st_proc_hndl.spawned_procinfo = spawned_procinfo;
        }
        else
        {
            tmpspawned_procinfo = f_st_proc_hndl.spawned_procinfo;

            while (tmpspawned_procinfo->next)
            {
                tmpspawned_procinfo = tmpspawned_procinfo->next;
            }
            tmpspawned_procinfo->next = spawned_procinfo;
        }
    }

    /* Start Monitor task */
    OSSemPost(f_st_proc_mon_hndl.sem);

    STARTUP_DBG_FN_EXIT("StartUp_CreateBootupProcesses:");
}

/*******************************************************************************
 *  Function Name : StartUp_CreateRequestedProcesses
 *  Description   : Spawn the requested process from the process info list for the
 *                  requested process type.
 *                  Apply the privilige for the on request type process
 *  Parameters    : [in] proctype - Process type [MW, BROWSER]
 *  Changes       :
 *  Returns       : void
 ******************************************************************************/
static void StartUp_CreateRequestedProcesses(ST_PROC_HANDLE_MSG_Q  *msginfo)
{
    char *tagname = NULL;
    ST_PROCESS_INFO  *procinfo;
    ST_SPAWNED_PROCESS_INFO     *spawned_procinfo;
    ST_SPAWNED_PROCESS_INFO     *tmpspawned_procinfo;

    STARTUP_DBG_FN_ENTRY("StartUp_CreateRequestedProcesses");

    procinfo = msginfo->payload.spawnmsg.procinfo;

    if (procinfo)
    {
        STARTUP_DBG_INFO(("StartUp_CreateRequestedProcesses: Creating :%s Process.\n"
            "proc_info->start_time:%d, ",
            procinfo->proc_name,
            procinfo->start_time ));

#ifdef FEATURE_PROCESS_PRIVILEGE
        StartUp_GetPrivilegeConfiguration (procinfo->process_id, &tagname);
#endif /* FEATURE_PROCESS_PRIVILEGE */

        spawned_procinfo = StartUp_Malloc(sizeof(ST_SPAWNED_PROCESS_INFO));

        if (spawned_procinfo)
        {
            spawned_procinfo->proc_pid = StartUp_Spawn(procinfo, tagname);
            if (spawned_procinfo->proc_pid > 0 )
            {
                /* Store the static process info reference in the spawned process handle */
                spawned_procinfo->proc_info = procinfo;
                spawned_procinfo->app_url   = msginfo->payload.spawnmsg.url;
                spawned_procinfo->next      = NULL;

                STARTUP_DBG_INFO(("StartUp_CreateRequestedProcesses: Spawned :%s Process. cpid:%d",
                    spawned_procinfo->proc_info->proc_name, spawned_procinfo->proc_pid));

                f_st_proc_hndl.spawnedproc_count++;

                if( f_st_proc_hndl.spawned_procinfo == NULL )
                {
                    f_st_proc_hndl.spawned_procinfo = spawned_procinfo;
                }
                else
                {
                    tmpspawned_procinfo = f_st_proc_hndl.spawned_procinfo;
                    while(tmpspawned_procinfo->next)
                    {
                        tmpspawned_procinfo = tmpspawned_procinfo->next;
                    }
                    tmpspawned_procinfo->next = spawned_procinfo;
                }
            }
            else
            {
                STARTUP_DBG_ERROR(("StartUp_CreateRequestedProcesses: Failed to create:%s Process.",
                    procinfo->proc_name));
            }
        }
        else
        {
            STARTUP_DBG_ERROR(("Memory allocation failed to store the spawnd process info"));
        }
    }

    STARTUP_DBG_FN_EXIT("StartUp_CreateRequestedProcesses");
    return;
}

/*******************************************************************************
 *  Function Name : StartUp_ServerControlListener
 *  Description   : It will get server control events. This call back is registered
 *                  with IPCUTIL server during server create.
 *  Parameters    : [in] event
 *                          IPC_SERVER_ControlEventConnectionCreated
 *                          IPC_SERVER_ControlEventConnectionDestroyed
 *                          IPC_SERVER_ControlEventUNDEF
 *  Changes       :
 *  Returns       : @ SYSTEM_STATUS_OK
 ******************************************************************************/
static SYSTEM_STATUS StartUp_ServerControlListener( IPC_SERVER_ControlEvent event,
    IPC_CONNECTED_CLIENT *client)
{
    ST_PROC_HANDLE_MSG_Q  msg;

    STARTUP_DBG_FN_ENTRY("StartUp_ServerControlListener");

    STARTUP_DBG_INFO(("****************** StartUp_ServerControlListener: *********************" ));

    switch (event)
    {
    case IPC_SERVER_ControlEventUNDEF:
        STARTUP_DBG_INFO(("StartUp_ServerControlListener: IPC_SERVER_ControlEventUNDEF"));
        break;

    case IPC_SERVER_ControlEventConnectionCreated:
    case IPC_SERVER_ControlEventConnectionDestroyed:
        msg.payload.desmsg.client = *client;
        msg.event = (event == IPC_SERVER_ControlEventConnectionCreated) ?
            PROCESS_CONNECTION_ESTABLISTED_EVENT : PROCESS_CONNECTION_DESTROYED_EVENT;
        StartUp_PostMsgToProcessHandler(&msg, sizeof(msg));
        break;

    default:
        STARTUP_DBG_INFO(("StartUp_ServerControlListener: default"));
        break;
    }

    STARTUP_DBG_FN_EXIT("StartUp_ServerControlListener");
    return SYSTEM_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : StartUp_RequestHandler
 *  Description   : Its a startup process interface[STARTUP_Intf] request handler
 *                  It will receive a SYNC request from child process client
 *                  request to startup process. So all the event should update
 *                  the out msg properly
 *  Parameters    : [in] req_id - Request ID
 *                  [in] pl     - Message Buffer
 *                  [in] pl_sz  - Message Size
 *                  [out]ipcmsg - SYN request response update message
 *  Changes       :
 *  Returns       : @ SYSTEMUTIL_STATUS_OK
 ******************************************************************************/
static SYSTEM_STATUS StartUp_RequestHandler(uint32_t req_id, uint8_t *pl,
    uint32_t pl_sz, IPCUtil_Message *ipcmsg)
{
    uint16_t url_len = 0;
    uint8_t *url = NULL;
    uint16_t contentType = 0;
    uint16_t engineType = 0;
    int32_t value = 0;

    STARTUP_DBG_FN_ENTRY("StartUp_RequestHandler:");

    switch (req_id)
    {
    case APPMGR_RPC_MSG_ID_IS_ENGINE_AVAILABLE:
        STARTUP_DBG_INFO(("StartUp_RequestHandler: APPMGR_RPC_MSG_ID_IS_ENGINE_AVAILABLE"));

        /* Get the process name from the IPC util message */
        pl =  (uint8_t *)IPCUtil_DeserializeUint16(pl, &url_len);
        if (url_len)
        {
            /* Msg-Id is used as APPMGR_RPC_MSG_ID_ENGINE_STARTUP because App-Mgr uses common IPC payload
               for both APPMGR_RPC_MSG_ID_ENGINE_STARTUP and APPMGR_RPC_MSG_ID_IS_ENGINE_AVAILABLE calls */
            url = Startup_ExtractUrl(&pl, url_len, APPMGR_RPC_MSG_ID_ENGINE_STARTUP, IPC_MSG_TYPE_SYNC);
            STARTUP_DBG_INFO(("URL: %s ", url));
        }

        pl =  (uint8_t *)IPCUtil_DeserializeUint16(pl, &contentType);
        pl =  (uint8_t *)IPCUtil_DeserializeUint16(pl, &engineType);

        /* Allocate the serialized message object */
        IPCUtil_AllocateMessage(ipcmsg, sizeof(uint32_t), 0);
        *(ipcmsg->msg_id) = APPMGR_RPC_MSG_ID_IS_ENGINE_AVAILABLE;

        /* NF browser doesnot support multi process and runs in MW process,
           hence return default value(0) if content type is html */
        if (contentType == APPMGR_CONTENT_TYPE_HTML)
        {
#ifndef FEATURE_NETFRONT_BROWSER
#if ( !defined FEATURE_WEBKIT_BROWSER && !defined FEATURE_NETFLIX_APP )
        if(APPMGR_ENGINE_TYPE_LEGACY == engineType)
        {
            value = 0;
        }
        else
#endif
        {
            value = 1;
        }
#endif /* FEATURE_NETFRONT_BROWSER */
        }
        else if(contentType == APPMGR_CONTENT_TYPE_QML)
        {
            value = 1;
        }

        /* Update the value in the ipcmsg response */
        IPCUtil_SerializeInt32(ipcmsg, value);

        StartUp_Free(url);
        break;

    case APPMGR_RPC_MSG_ID_KILL_ENGINE:
        StartUp_KillAppEngine(pl, pl_sz);
        IPCUtil_AllocateMessage(ipcmsg, sizeof(uint32_t), 0);
        *(ipcmsg->msg_id) = APPMGR_RPC_MSG_ID_KILL_ENGINE;
        IPCUtil_SerializeInt32(ipcmsg, (uint32_t)0);
        break;

    default:
        STARTUP_DBG_ERROR(("StartUp_RequestHandler: Invalid Req_id:%d", req_id ));
        break;
    }

    STARTUP_DBG_FN_EXIT("StartUp_RequestHandler:");

    return SYSTEMUTIL_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : StartUp_EventListener
 *  Description   : Its a startup process interface[STARTUP_Intf] event handler
 *                  It will collect a child process client ASYNC request
 *                  to startup process.
 *  Parameters    : [in] event_id - Event ID
 *                  [in] pl     - Message Buffer
 *                  [in] pl_sz  - Message Size
 *  Changes       :
 *  Returns       : void
 ******************************************************************************/
static SYSTEM_STATUS StartUp_EventListener(uint32_t event_id, uint8_t *pl,
    uint32_t pl_sz)
{
    switch (event_id)
    {
    case APPMGR_RPC_MSG_ID_ENGINE_STARTUP:
        StartUp_StartAppEngine(pl, pl_sz);
        break;

    case APPMGR_RPC_MSG_ID_ENGINE_STOP:
        StartUp_StopAppEngine(pl, pl_sz, FALSE);
        break;

    case APPMGR_RPC_MSG_ID_ENGINE_FORCE_STOP:
        StartUp_StopAppEngine(pl, pl_sz, TRUE);
        break;
    }
    return 0;
}

#ifdef ENABLE_ANDROID_SUPPORT
static pid_t StartUp_Spawn(ST_PROCESS_INFO *procinfo, char *tagname)
{
    ST_SPAWNED_PROCESS_INFO *spawned_procinfo = NULL;
    int loop_count = 0;
    static pid_t cpid = ANDROID_PROCESS_PID_START;

    STARTUP_DBG_FN_ENTRY("StartUp_Spawn");

    if (ANDROID_PROCESS_PID_END > --cpid)
    {
        spawned_procinfo = f_st_proc_hndl.spawned_procinfo;

        while (spawned_procinfo)
        {
            if ((ANDROID_PROCESS_PID_START > spawned_procinfo->proc_pid) && (ANDROID_PROCESS_PID_END < spawned_procinfo->proc_pid))
            {
                ++loop_count;
                spawned_procinfo = spawned_procinfo->next;
            }
            else
            {
                cpid = (ANDROID_PROCESS_PID_START - 1) - loop_count;
                break;
            }
        }

        if (NULL == spawned_procinfo)
        {
            /* Error scenario, maximum process is launched */
            cpid = ANDROID_PROCESS_PID_END;

            STARTUP_DBG_ERROR(("Error scenario, maximum process is launched"));
        }
    }

    STARTUP_DBG_FN_EXIT(cpid);
    return cpid;
}
#else
/*******************************************************************************
 *  Function Name : StartUp_Spawn
 *  Description   : It create a duplicate of the current application by vfork
 *                  and start eexcute the given application in the args
 *  Parameters    : [in] args
                            args[0] - Have the executable name
                            args[1] - Have the process name
                            args[2] - Have the prvilege string value in case of
                                      ON REQUEST process
 *  Changes       :
 *  Returns       : @cpid - Return child process PID in parent process
 ******************************************************************************/
static pid_t StartUp_Spawn(ST_PROCESS_INFO *procinfo, char *tagname)
{
    char *args[6]; /* args[0] = process name, args[1] = friendly name,
                      args[2] = tagname(prvilege config), args[3] = Executable path, args[last] = NULL
                      For Used defined arguments
                      args[0] = process name args[1], args[2], args[3] = PROCESS_SPECIFIC,
                      args[4] = tagname(UID,GID, privilege), args[5] = NULL */
    int ret;
    pid_t cpid;

    STARTUP_DBG_FN_ENTRY("StartUp_Spawn");

    if(procinfo->no_of_args == 0)
    {
      args[0] = (char *)procinfo->exec_name;
      args[1] = (char *)procinfo->proc_name;
      args[2] = tagname;
      args[3] = (char *)procinfo->proc_path;
      args[4] = NULL;

    }
    else
    {
      /* Currently only four args is allowed, if any change is done, then we need to change here too */
      args[0] = (char *)procinfo->proc_args[0];
      args[1] = (char *)procinfo->proc_args[1];
      args[2] = (char *)procinfo->proc_args[2];
      args[3] = (char *)procinfo->proc_args[3];
      args[4] = tagname;
      args[5] = NULL;
    }


#ifndef DISABLE_JAILING_FEATURE
    if ('\0' != procinfo->proc_jail_root[0])
    {
        STARTUP_DBG_INFO(("Calling StartUp_SpawnInJail for BROWSER prcess"));
        cpid = StartUp_SpawnInJail(procinfo, args);
    }
    else
#endif /* DISABLE_JAILING_FEATURE */
    {
        cpid = fork();

        if (cpid < 0)
        {
            STARTUP_DBG_ERROR(("vfork failed."));
        }

        if (cpid == 0)
        {
#ifndef DISABLE_SET_PROCESS_CPU_AFFINITY_FEATURE
            StartUp_SetCpuAffinity();
#endif /* DISABLE_SET_PROCESS_CPU_AFFINITY_FEATURE */
            ret = chdir(args[3]);
            STARTUP_DBG_INFO(("**** Changing directory. %s **** Return Status %d", args[3], ret));
            STARTUP_DBG_INFO(("**** Spawing Process. %s ****", args[0]));

            ret = execvp(args[0], args);
            STARTUP_DBG_INFO(("After execvp Ret:%d, errno:%d", ret, errno));
        }
    }

    STARTUP_DBG_FN_EXIT(cpid);
    return cpid;
}
#endif

/*******************************************************************************
 *  Function Name : Startup_GetClientHandle
 *  Description   : get the connected client handle for the given process type
 *  Parameters    : [in] proc_type - Process type
 *  Changes       :
 *  Returns       : @IPC_CONNECTED_CLIENT * - Connected client hanlde
 ******************************************************************************/
static IPC_CONNECTED_CLIENT *Startup_GetClientHandle( uint32_t  notify_procid)
{
    IPC_CONNECTED_CLIENT *client = NULL;
    ST_SPAWNED_PROCESS_INFO     *spawned_procinfo;

    STARTUP_DBG_FN_ENTRY("Startup_GetClientHandle");

    spawned_procinfo = f_st_proc_hndl.spawned_procinfo;

    while(spawned_procinfo)
    {
        if ( spawned_procinfo->proc_info->process_id == notify_procid )
        {
            client = &spawned_procinfo->client;
            break;
        }
        spawned_procinfo = spawned_procinfo->next;
    }

    return client;
}

/*******************************************************************************
 *  Function Name : Startup_PostEventToClient
 *  Description   : Post a event to given client handle. the client version
 *                  is filled in the msg payload
 *  Parameters    : [in] client - Client handle
 *                  [in] event  - Event
 *                  [in] msgtype - SYNC or ASYNC type
 *  Changes       :
 *  Returns       : Return 0 for SUCCESS
 *                  Return -1 in case of error
 ******************************************************************************/
static SYSTEM_STATUS Startup_PostEventToClient(IPC_CONNECTED_CLIENT *client,
    uint32_t event, IPC_MSG_TYPE msgtype)
{
    SYSTEM_STATUS   status = SERIALIZE_FAILURE;
    IPCUtil_Message msg;
    uint32_t        msg_len = 0;

    STARTUP_DBG_FN_ENTRY("Startup_PostEventToClient");
    STARTUP_DBG_PARAM(("Startup_PostEventToClient: Event:%d, 0x%x", event, event));

    /* Calculate the size of the serialized message */
    msg_len = sizeof(uint32_t);

    /* Allocate the serialized message object */
    IPCUtil_AllocateMessage(&msg, msg_len, 0);
    if (!msg.msg_id)
    {
        STARTUP_DBG_ERROR(("Failed to allocate memory for IPC Message."));
        goto Exit;
    }

    *(msg.msg_id) = event;

    STARTUP_DBG_INFO(("StartUp_PostEventToClient: Posting Event:%d, App Version:%d",
        event, client->version));
    IPCUtil_SerializeUint32(&msg, client->version);

    if(msgtype == IPC_MSG_TYPE_ASYNC)
    {
        status = IPCServer_SendMsg(client, &msg);
    }
    else
    {
        status = IPCServer_SendSyncMsg(client, &msg);
    }

Exit:
    IPCUtil_FreeMessage(&msg);

    STARTUP_DBG_FN_EXIT("StartUp_PostEventToClient");
    return status;
}





/*******************************************************************************
 *  Function Name : Startup_PostSyncEventToClient
 *  Description   : Post a event to given client handle. the client version. This api is independent of IPC Util so don't use
 *                         any IPC Util datastructures here.
 *  Parameters    : [in] client - Client handle
 *                  [in] event  - Event
 *  Changes       :
 *  Returns       : Return 0 for SUCCESS
 *                  Return -1 in case of error
 * Note: This api is not specific to verifier process communication so remove the above macro when needed
 ******************************************************************************/
static SYSTEM_STATUS Startup_PostSyncEventToClient(IPC_ConnectionHandle conHandle,IPC_MessageId msgId)
{
    SYSTEM_STATUS status = IPC_SERVER_STATUS_OK;
    UBYTE err = 0;
    uint8_t temp_buffer;

    STARTUP_DBG_FN_ENTRY("Startup_PostSyncEventToClient");

    /*Semaphore is not yet created created it here*/
    if (gpClientSyncsem ==  NULL)
    {
        gpClientSyncsem = OSSemCreate( 0 );
    }

    status = IPC_SERVER_Send(conHandle, msgId, &temp_buffer, 1);

    /*Wait till the client respond, for this event*/
    OSSemPend(gpClientSyncsem, 0, &err);
    STARTUP_DBG_INFO(("Startup_PostSyncEventToClient: Got reponse from client for msgId:0x%x",msgId));
    STARTUP_DBG_FN_EXIT("Startup_PostSyncEventToClient");

    return status;
}


SYSTEM_STATUS StartupHandleNotifications(IPC_ConnectionHandle connectionHandle,uint8_t *message, uint16_t messageLen, SYSTEMUTIL_CTX_Context ctx)
{
    uint8_t mesg;
    SYSTEM_STATUS  status = SYSTEM_STATUS_OK;

    STARTUP_DBG_FN_ENTRY("StartupHandleNotifications");

    mesg = *message;
    STARTUP_DBG_INFO(("StartupHandleNotifications mesg:%x",mesg));

    switch(mesg)
    {
    case VERIFIER_PROC_EVENT_INIT_SUCCESS:
        STARTUP_DBG_INFO(("StartupHandleNotifications Posting gpClientSyncsem"));
        if (gpClientSyncsem != NULL)
        {
           OSSemPost(gpClientSyncsem);
        }
        break;

    case VERIFIER_PROC_EVENT_RUN_SUCCESS:
        STARTUP_DBG_INFO(("StartupHandleNotifications Posting gpClientSyncsem"));
        if (gpClientSyncsem != NULL)
        {
            OSSemPost(gpClientSyncsem);
        }
        else
        {
            STARTUP_DBG_INFO(("StartupHandleNotifications Seems post notification came before server could pend on semaphore\n"));
        }
        break;

    default:
        STARTUP_DBG_WARN(("StartupHandleNotifications invalid mesg"));
        status = SYSTEM_STATUS_NOT_OK;
        break;
    }

    return status;
}

/*******************************************************************************
 *  Function Name : StartupServerListener
 *  Description   : This api is handle the request/response from client
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       : Return 0 for SUCCESS
 *                  Return -1 in case of error
 * Note: This api is not specific to verifier process communication so remove the above macro when needed
 ******************************************************************************/
SYSTEM_STATUS  StartupServerListener(IPC_ConnectionHandle connectionHandle,
    IPC_MessageId msgId, uint8_t *message, uint16_t messageLen, SYSTEMUTIL_CTX_Context ctx)
{
    STARTUP_DBG_FN_ENTRY("StartupServerListener entered");

   switch(msgId)
   {
           case PROCESS_NOTIFICATION:
           {
               STARTUP_DBG_INFO(("StartupServerListener PROCESS_NOTIFICATION recieved"));
               StartupHandleNotifications(connectionHandle, message, messageLen, ctx);
           }
            break;
          default:
          {
             STARTUP_DBG_WARN(("StartupServerListener msgid not handled/invalid"));
          }
            break;
   }
    STARTUP_DBG_FN_EXIT("StartupServerListener exited");

/* For fixing Warning Type - [-Wreturn-type] */
#ifdef ENABLE_LP64_SUPPORT
	return SYSTEM_STATUS_OK;
#endif
	
}


/*******************************************************************************
 *  Function Name : ServerListener_Wrapper
 *  Description   : This api is a wrapper to both the ServerListener from IPC Util and other Listeners without IPC Util
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       : Return 0 for SUCCESS
 *                  Return -1 in case of error
 * Note: This api is not specific to verifier process communication so remove the above macro when needed
 ******************************************************************************/
SYSTEM_STATUS ServerListener_Wrapper(IPC_ConnectionHandle connectionHandle,
    IPC_MessageId msgId, uint8_t *message, uint16_t messageLen, SYSTEMUTIL_CTX_Context ctx)
{
  /*This api separates out the IPCUtil serverlistener and normal serverlistener based on the msgids*/
 //printf("ServerListener_Wrapper: called\n");
  switch(msgId)
  {
      /*Try to add diffent values for IPC Util in future which does not overlap with the normal listener msgids*/
      /*IPC Util Server listner*/
      case STARTUP_IPC_REQUEST:
      case STARTUP_IPC_NOTIFICATION:
      case STARTUP_IPC_RESPONSE:
      {
           ServerListener(connectionHandle, msgId, message, messageLen, ctx);
      }
         break;
      /*Normal Server Listener*/
     case PROCESS_REQUEST:
     case PROCESS_RESPONSE:
     case PROCESS_NOTIFICATION:
     {
         StartupServerListener(connectionHandle, msgId, message, messageLen, ctx);
     }
       break;
  }

/* For fixing Warning Type - [-Wreturn-type] */
#ifdef ENABLE_LP64_SUPPORT
	return SYSTEM_STATUS_OK;
#endif

}


SYSTEM_STATUS IPCServer_RegisterInterface_wrapper(IPCUTIL_SERVER_HANDLE h, IPC_INTERFACE_INFO *intf_info)
{
    SYSTEM_STATUS   status = IPC_SERVER_STATUS_ERROR;
    INTERNAL_SERVER_INFO *srv_info = (INTERNAL_SERVER_INFO *)h;

    STARTUP_DBG_DECLARE("IPCServer_RegisterInterface_wrapper");

    if (!srv_info || !intf_info->name || !intf_info->req_handler || !intf_info->event_handle)
        goto Exit;

    if (srv_info->intf_count >= MAX_IPC_INTERFACE_SUPPORTED)
        goto Exit;

    if (IPC_SERVER_AddInterface(srv_info->ipc_handle, (const uint8_t*)intf_info->name,
        ServerListener_Wrapper) != IPC_SERVER_STATUS_OK)
    {
        STARTUP_DBG_ERROR(("IPCServer_RegisterInterface_wrapper IPC_SERVER_AddInterface() Failed"));
    }
    else
    {
        status = IPC_SERVER_STATUS_OK;
        /*TODO: Allocate memory for interface_name and copy */
        strcpy((char *)srv_info->srv_intf[srv_info->intf_count].interface_name, (const char *)intf_info->name);
        srv_info->srv_intf[srv_info->intf_count].req_handler = intf_info->req_handler;
        srv_info->srv_intf[srv_info->intf_count].event_handler = intf_info->event_handle;

        srv_info->intf_count++;
        STARTUP_DBG_INFO(("IPCServer_RegisterInterface_wrapper: successful: intf_count:%d",
            srv_info->intf_count));
    }

Exit:
    return status;
}


/*******************************************************************************
 *  Function Name : Startup_PostEngineStartedEvent
 *  Description   : Post a event to given client handle. the client version
 *                  is filled in the msg payload
 *  Parameters    : [in] client - Client handle
 *                  [in] event  - Event
 *                  [in] msgtype - SYNC or ASYNC type
 *  Changes       :
 *  Returns       : Return 0 for SUCCESS
 *                  Return -1 in case of error
 ******************************************************************************/
static SYSTEM_STATUS Startup_PostEngineStartedEvent(IPC_CONNECTED_CLIENT *client, uint8_t *url )
{
    SYSTEM_STATUS   status = SERIALIZE_FAILURE;
    IPCUtil_Message msg;
    uint32_t        msg_len = 0;

    STARTUP_DBG_FN_ENTRY("Startup_PostEngineStartedEvent");
    STARTUP_DBG_PARAM(("Startup_PostEngineStartedEvent: Url 0x%s", url));

    /* Calculate the size of the serialized message */
    msg_len = sizeof(uint32_t); /* url length */

    if(url!=NULL)
    {
        msg_len += strlen((char *)url);
    }

    /* Allocate the serialized message object */
    IPCUtil_AllocateMessage(&msg, msg_len, 0);
    if (!msg.msg_id)
    {
        STARTUP_DBG_ERROR(("Failed to allocate memory for IPC Message."));
        goto Exit;
    }

    *(msg.msg_id) = APPMGR_RPC_MSG_ID_ENGINE_STARTED;

    STARTUP_DBG_INFO(("Startup_PostEngineStartedEvent: Posting Engine Started Event"));
    if(url!=NULL)
    {
        IPCUtil_SerializeUint32(&msg, strlen((char *)url));
        IPCUtil_SerializeString(&msg, url);
    }
    else
    {
        IPCUtil_SerializeUint32(&msg, 0);
    }
    status = IPCServer_SendMsg(client, &msg);

Exit:
    IPCUtil_FreeMessage(&msg);

    STARTUP_DBG_FN_EXIT("Startup_PostEngineStartedEvent");
    return status;
}


/*******************************************************************************
 *  Function Name : StartUp_StartAppEngine
 *  Description   : Send the PROCESS_SPAWN_EVENT to process handler to spawn
 *                  the requested process.
 *  Parameters    : [pl] - IPC Message buffer
 *                  [pl_sz] - IPC message buffer size
 *  Changes       :
 *  Returns       : none
 ******************************************************************************/
static void StartUp_StartAppEngine(uint8_t *pl, uint32_t pl_sz)
{
    ST_PROC_HANDLE_MSG_Q  msg = {0};
    uint16_t url_len = 0;
    uint8_t *url = NULL;
    uint8_t  noofdep_services = 0;
    uint8_t  dep_service_index = 0;
    uint16_t contentType = 0;
    uint16_t engineType = 0;

    ST_PROCESS_INFO *dep_procinfo;
    ST_PROCESS_INFO *tmpprocinfo;

    STARTUP_DBG_FN_ENTRY("StartUp_StartAppEngine");

    /* Get the process name from the IPC util message */
    pl =  (uint8_t *)IPCUtil_DeserializeUint16(pl, &url_len);
    if(url_len)
    {
        url = Startup_ExtractUrl(&pl, url_len, APPMGR_RPC_MSG_ID_ENGINE_STARTUP, IPC_MSG_TYPE_ASYNC);
        STARTUP_DBG_INFO((" URL: %s ", url));
    }

    pl =  (uint8_t *)IPCUtil_DeserializeUint16(pl, &contentType);
    pl =  (uint8_t *)IPCUtil_DeserializeUint16(pl, &engineType);

    tmpprocinfo = f_st_proc_info.procinfo;
    while(tmpprocinfo)
    {
        if ((tmpprocinfo->proc_type == PROCESS_TYPE_APPLICATION) &&
            (tmpprocinfo->content_type == contentType) &&
            (tmpprocinfo->engine_type == engineType))
        {
            STARTUP_DBG_INFO((" %s process engine is Requested to create", tmpprocinfo->proc_name));
            break;
        }
        tmpprocinfo = tmpprocinfo->next;
    }

    if(tmpprocinfo)
    {
        /* If the process has any dependent service listed, post request to spawn them first.*/
        if (tmpprocinfo->dep_services)
        {
            noofdep_services = tmpprocinfo->no_of_dep_services;
            for (dep_service_index=0; dep_service_index < noofdep_services; dep_service_index++)
            {
                STARTUP_DBG_INFO((" %s process has requested to create %s service",
                            tmpprocinfo->proc_name, tmpprocinfo->dep_services[dep_service_index]));
                dep_procinfo = f_st_proc_info.procinfo;
                while(dep_procinfo)
                {
                    if (!(strcmp((char *)tmpprocinfo->dep_services[dep_service_index], (char *)dep_procinfo->proc_name)))
                    {
                        STARTUP_DBG_INFO((" %s procinfo found", tmpprocinfo->dep_services[dep_service_index]));
                        break;
                    }
                    dep_procinfo = dep_procinfo->next;
                }

                if(dep_procinfo)
                {
                    msg.event                       = PROCESS_SPAWN_EVENT;
                    msg.payload.spawnmsg.url        = NULL;
                    msg.payload.spawnmsg.spawntype  = PROCESS_SPAWN_ON_REQUEST;
                    msg.payload.spawnmsg.procinfo   = dep_procinfo;
                    StartUp_PostMsgToProcessHandler(&msg, sizeof(msg));
                }
                else
                {
                    STARTUP_DBG_ERROR(("Could not find proc info for %s",
                                tmpprocinfo->dep_services[dep_service_index]));
                }
            }
        }

        /* Post request to spawn the requested application process */
        msg.event                       = PROCESS_SPAWN_EVENT;
        msg.payload.spawnmsg.url        = url;
        msg.payload.spawnmsg.spawntype  = PROCESS_SPAWN_ON_REQUEST;
        msg.payload.spawnmsg.procinfo   = tmpprocinfo;
        StartUp_PostMsgToProcessHandler(&msg, sizeof(msg));
    }
    else
    {
        STARTUP_DBG_ERROR(("Request Application engine is not present in the process config file"));
    }

    return;
}

/*******************************************************************************
 *  Function Name : StartUp_StopAppEngine
 *  Description   : Send the PROCESS_STOP_EVENT to process handler to stop
 *                  process whic already spawned.
 *  Parameters    : [pl] - IPC Message buffer
 *                  [pl_sz] - IPC message buffer size
 *                  [force_stop] - kill process or not
 *  Changes       :
 *  Returns       : none
 ******************************************************************************/
static void StartUp_StopAppEngine(uint8_t *pl, uint32_t pl_sz, bool force_stop)
{
    ST_PROC_HANDLE_MSG_Q  msg = {0};
    uint16_t url_len = 0;
    uint8_t *url = NULL;

    STARTUP_DBG_FN_ENTRY("StartUp_StopAppEngine");

    pl =  (uint8_t *)IPCUtil_DeserializeUint8(pl, &msg.payload.stopmsg.proc_type);
    pl =  (uint8_t *)IPCUtil_DeserializeUint16(pl, &url_len);
    if(url_len)
    {
        url = Startup_ExtractUrl(&pl, url_len, APPMGR_RPC_MSG_ID_ENGINE_STOP, IPC_MSG_TYPE_ASYNC);
        STARTUP_DBG_INFO((" URL: %s ", url));
    }

    msg.event = PROCESS_STOP_EVENT;
    msg.payload.stopmsg.url = url;
    msg.payload.stopmsg.force_stop = force_stop;

    STARTUP_DBG_INFO(("Process to be Stopped %d ", msg.payload.stopmsg.proc_type));
    STARTUP_DBG_INFO(("Process URL to be Stopped %s ", msg.payload.stopmsg.url));
    StartUp_PostMsgToProcessHandler(&msg, sizeof(msg));

    return;
}

/*******************************************************************************
 *  Function Name : StartUp_KillAppEngine
 *  Description   : Send the PROCESS_STOP_EVENT to process handler to stop
 *                  process whic already spawned.
 *  Parameters    : [pl] - IPC Message buffer
 *                  [pl_sz] - IPC message buffer size
 *  Changes       :
 *  Returns       : none
 ******************************************************************************/
static void StartUp_KillAppEngine(uint8_t *pl, uint32_t pl_sz)
{
    ST_PROC_HANDLE_MSG_Q  msg = {0};
    uint16_t url_len = 0;
    uint8_t *url = NULL;

    STARTUP_DBG_FN_ENTRY("StartUp_KillAppEngine");

    pl =  (uint8_t *)IPCUtil_DeserializeUint8(pl, &msg.payload.killmsg.proc_type);
    pl =  (uint8_t *)IPCUtil_DeserializeUint16(pl, &url_len);
    if(url_len)
    {
        url = StartUp_Malloc(url_len+1);
        pl =  (uint8_t *)IPCUtil_DeSerializeString(pl, url);
    }

    msg.event = PROCESS_KILL_EVENT;
    msg.payload.killmsg.url = url;

    STARTUP_DBG_INFO(("Process to be killed %d ", msg.payload.killmsg.proc_type));
    StartUp_PostMsgToProcessHandler(&msg, sizeof(msg));

    return;
}

/*******************************************************************************
 *  Function Name : StartUp_Malloc
 *  Description   : Allocate memory from heap. This function is export to SYSTEMUTIL
 *                  to allocate memory
 *  Parameters    : [in] size - Size to be allocated
 *  Changes       :
 *  Returns       : @ void * - Allocated Buffer pointer
 ******************************************************************************/
  /* For fixing Warning Type - [-Wtraditional-conversion] */
#ifdef ENABLE_LP64_SUPPORT 
static void *StartUp_Malloc(size_t size)
#else
static void *StartUp_Malloc(uint32_t size)
#endif
{
    STARTUP_DBG_FN_ENTRY("StartUp_Malloc");
    STARTUP_DBG_PARAM(("StartUp_Malloc:%d\n", size));
    return malloc(size);
}

/*******************************************************************************
 *  Function Name : StartUp_Free
 *  Description   : Free the allocated buffer by StartUp_Malloc
 *  Parameters    : [in] ptr - Buffer to be freed
 *  Changes       :
 *  Returns       : @ 0 - On Success
 ******************************************************************************/
static SYSTEM_STATUS StartUp_Free(void *ptr)
{
    STARTUP_DBG_FN_ENTRY("StartUp_Free");

    if (ptr)
        free(ptr);

    return 0;
}

/*******************************************************************************
 *  Function Name : StartUp_PrintMsg
 *  Description   : Print the given message. This function is exposed to SYSTEMUTIL
 *
 *  Parameters    : [in] msg - string to be printed on output
 *  Changes       :
 *  Returns       : @ 0 - On Success
 ******************************************************************************/
static int StartUp_PrintMsg(char *msg)
{
    STARTUP_DBG_FN_ENTRY("StartUp_PrintMsg");
    msg = msg;
    STARTUP_DBG_INFO(("[STARTUP] %s\n", msg));
    return 0;
}

/*******************************************************************************
 *  Function Name : StartUp_PrintErr
 *  Description   : Print the given error message.
 *                  This function is exposed to SYSTEMUTIL
 *  Parameters    : [in] msg - string to be printed on output
 *  Changes       :
 *  Returns       : @ 0 - On Success
 ******************************************************************************/
static int StartUp_PrintErr(char *msg)
{
    STARTUP_DBG_FN_ENTRY("StartUp_PrintErr");
    msg = msg;
    STARTUP_DBG_INFO(("[STARTUP ERROR] %s\n", msg));
    return 0;
}

/*******************************************************************************
 *  Function Name : Startup_SignalHandler
 *  Description   : Receive the SUGRG signal, if the socket have the data
 *  Parameters    : signum - signal number, SIGURG is registerted
 *  Changes       :
 *  Returns       : @ None
 ******************************************************************************/
static void Startup_SignalHandler(int signum)
{
    char    c;
 /* For fixing Warning Type - [-Wconversion] */
#ifdef ENABLE_LP64_SUPPORT
    ssize_t     bytes;
#else
    int     bytes;
#endif
    ST_PROC_MON_LIST   *monitor_procnode;

    if (signum == SIGURG)
    {
        monitor_procnode = f_st_proc_mon_hndl.monitor_proclist;
        /* Send the IS Process ALIVE signal to all the soc connected spwned process */
        while(monitor_procnode)
        {
            bytes = recv(monitor_procnode->clientsocket, &c, sizeof(c), MSG_OOB);
            if(bytes > 0)
            {
                if(c == 'Y') /* Is Alive */
                {
                    monitor_procnode->IsAlive = TRUE;
                }
            }
            monitor_procnode = monitor_procnode->next;
        }
    }
}

/*******************************************************************************
 *  Function Name : StartUpFreeNodeInMoniorList
 *  Description   : Free the monitor list node have the given PID
 *  Parameters    : none
 *  Changes       :
 *  Returns       : void
 ******************************************************************************/
static void StartUpFreeNodeInMoniorList( pid_t  proc_pid)
{
    ST_PROC_MON_LIST             *monitor_procnode;
    ST_PROC_MON_LIST             *tmpmonitor_procnode;

    STARTUP_DBG_FN_ENTRY("StartUpFreeNodeInMoniorList");

    /* Remove the monitor proc node from the monitor list */
    monitor_procnode = f_st_proc_mon_hndl.monitor_proclist;
    tmpmonitor_procnode = NULL;
    /* Find the connected socket process info node */
    while(monitor_procnode)
    {
        if( monitor_procnode->proc_pid == proc_pid )
        {
            STARTUP_DBG_INFO(("DisConnected Processname %s", monitor_procnode->proc_name));
            break;
        }
        tmpmonitor_procnode = monitor_procnode;
        monitor_procnode = monitor_procnode->next;
    }

    if( monitor_procnode )
    {
        /* CANCEL THE ALARM */
        SYSTEMALARM_Cancel(monitor_procnode->alarm_id);

        /* free the stopped monitor list info node */
        if (tmpmonitor_procnode)
        {
            tmpmonitor_procnode->next = monitor_procnode->next;
        }
        else
        {
            f_st_proc_mon_hndl.monitor_proclist = monitor_procnode->next;
        }
        StartUp_Free(monitor_procnode);
    }
    return;
}

/*******************************************************************************
 *  Function Name : StartupRebootSystem
 *  Description   : Reboot the system
 *  Parameters    : none
 *  Changes       :
 *  Returns       : void
 ******************************************************************************/
static void StartupRebootSystem(void)
{
    /* do sync before restart the system to avoid data lost */
    sync();

    /* do Auto reboot */
    reboot(RB_AUTOBOOT);
    sleep(1);
    return;
}

/*******************************************************************************
 *  Function Name : Startup_KillChildProcess
 *  Description   : Kill the given process ID
 *  Parameters    : none
 *  Changes       :
 *  Returns       : void
 ******************************************************************************/
static void Startup_KillChildProcess(pid_t proc_pid)
{
    int ret;

    STARTUP_DBG_FN_ENTRY("Startup_KillChildProcess");

    ret = kill(proc_pid, 15);

    if(ret<0)
    {
        STARTUP_DBG_ERROR(("The Process pid %d killed failed reason %d", proc_pid, errno ));
    }
    else
    {
        STARTUP_DBG_INFO(("The Process pid %d killed successfully Return value %d", proc_pid, ret ));
    }

    return;
}

/*******************************************************************************
 *  Function Name : Startup_ProcMonitorTimerStart
 *  Description   : Set timer for the given monitor list node
 *  Parameters    : ST_PROC_MON_LIST * - Monitor process info node
 *  Changes       :
 *  Returns       : SYSTEMALARM_STATUS_OK for SUCCESS
 *                  SYSTEMALARM_STATUS_FAILED for failure
 ******************************************************************************/
static SYSTEM_STATUS Startup_ProcMonitorTimerStart( ST_PROC_MON_LIST *monitor_procnode )
{

    SYSTEMALARM_ALARM_INFO alarm_info;
    SYSTEM_STATUS status;

    STARTUP_DBG_FN_ENTRY("Startup_ProcMonitorTimerStart");

    alarm_info.is_absolute = false;
    alarm_info.alarm_data.rel_info.timeout = monitor_procnode->timeout;
    alarm_info.alarm_data.rel_info.is_repeating = true;
/* For fixing Warning Type - [-Wpointer-to-int-cast] 
    user_data is already changed to uintptr_t for 64 bit migration in systemalarm.h */
#ifdef ENABLE_LP64_SUPPORT
    alarm_info.alarm_data.rel_info.user_data = (uintptr_t)monitor_procnode;
#else
    alarm_info.alarm_data.rel_info.user_data = (uint32_t)monitor_procnode;
#endif
    alarm_info.alarm_data.rel_info.callback =
                               (SYSTEMALARM_Callback)Startup_ProcMonitorAlarmCB;

    status = SYSTEMALARM_Set( &alarm_info,
                              &monitor_procnode->alarm_id);
    if (status!=SYSTEMALARM_STATUS_OK)
    {
        STARTUP_DBG_ERROR(("SYSTEMALARM_Set: Alarm set failed %d", status ));
    }
    else
    {
        STARTUP_DBG_INFO(("SYSTEMALARM_Set: Alarm set Successfully"));
    }

    return status;
}

/*******************************************************************************
 *  Function Name : Startup_ProcMonitorAlarmCB
 *  Description   : Alarm timer callback
 *  Parameters    : SYSTEMALARM_ALARM_HANDLE - Alarm handle
 *                  uint32_t alarmhandle - userdata passed during timer set
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
static void Startup_ProcMonitorAlarmCB(SYSTEMALARM_ALARM_HANDLE alarmhandle, void *userdata)
#else
static void Startup_ProcMonitorAlarmCB(SYSTEMALARM_ALARM_HANDLE alarmhandle, uint32_t userdata)
#endif /* ENABLE_LP64_SUPPORT */
{
    ST_PROC_MONITR_HANDLE_MSG_Q stmsg;
    SYSTEM_STATUS status;
    ST_PROC_MON_LIST  *monitor_procnode = (ST_PROC_MON_LIST  *)userdata;

    STARTUP_DBG_FN_ENTRY("Startup_ProcMonitorAlarmCB");

    /* Once the timer is elasped notify to process monitor task with
     user data as a process monitor info node */
    stmsg.event = PROCESS_MONITOR_ALARM_EVENT;
    stmsg.payload.timeoutnode.monitor_procnode = monitor_procnode;

 /* For fixing Warning Type - [-Wtraditional-conversion] */
#ifdef ENABLE_LP64_SUPPORT
    status = SYSTEMITC_API_PostEvent(&f_st_proc_mon_hndl.monitor_msgqhndl,
                (uintptr_t)stmsg.event, &stmsg, sizeof(stmsg));
#else
    status = SYSTEMITC_API_PostEvent(&f_st_proc_mon_hndl.monitor_msgqhndl,
                stmsg.event, &stmsg, sizeof(stmsg));
#endif
    if (status!=SYSTEMITC_OK)
    {
        STARTUP_DBG_ERROR(("Startup_ProcMonitorAlarmCB: Msg posting failed %d", status ));

    }
    else
    {
        STARTUP_DBG_INFO(("Startup_ProcMonitorAlarmCB: Msg posted successfully"));
    }
    return;
}

static uint8_t* Startup_ExtractUrl (uint8_t **pl, uint16_t url_len, int msg_id, IPC_MSG_TYPE msg_type)
{
    uint8_t *url = NULL;
    uint8_t* shm_data             = NULL;
    uint8_t shm_key [APPMGR_SHARED_MEM_KEY_SIZE] = {0};
    uint32_t unique_key = 0;
    STARTUP_DBG_FN_ENTRY("Startup_ExtractUrl");

    url = StartUp_Malloc(url_len+1);
    if (url != NULL)
    {
        if (url_len > APPMGR_MAX_URL_LENGTH_FOR_IPC)
        {
            STARTUP_DBG_INFO((" URL Length: %d is big; URL sent using shared memory ", url_len));

            (*pl) =  (uint8_t *)IPCUtil_DeserializeUint32((*pl), &unique_key);
            APPMGR_SHARED_MEM_KEY_CREATE(shm_key, msg_id, (unsigned int)unique_key);
            shm_data = (UBYTE*)Startup_MapSharedMemory(shm_key, (uint32_t)(url_len+1));
            if (shm_data != NULL)
            {
                strcpy((char*)url, (char*)shm_data);
                if (msg_type == IPC_MSG_TYPE_ASYNC)
                {
                    /* This is async call; Unmap memory and unlink key */
                    Startup_UnMapSharedMemory(shm_key, shm_data, (url_len+1), TRUE);
                }
                else
                {
                    /* This is sync call; only unmap memory */
                    Startup_UnMapSharedMemory(shm_key, shm_data, (url_len+1), FALSE);
                }
            }
        }
        else
        {
            (*pl) =  (uint8_t *)IPCUtil_DeSerializeString((*pl), url);
        }
    }
    else
    {
        STARTUP_DBG_FATAL((" Failed to allocate memory for url of size: %d!! ", url_len));
    }
    STARTUP_DBG_FN_EXIT(SYSTEM_STATUS_OK);

    return url;
}

static uint8_t* Startup_MapSharedMemory (_in_ uint8_t* key, _in_ uint32_t size)
{
    int fd = -1;
    void *addr = NULL;
    STARTUP_DBG_FN_ENTRY("Startup_MapSharedMemory");

#ifdef ENABLE_ANDROID_SUPPORT
    fd = android_shm_open((const char*)key, 0, false);
#else
    fd = shm_open((const char*)key, O_RDONLY, 0777);
#endif
    if (fd == -1)
    {
#ifdef ENABLE_ANDROID_SUPPORT
        STARTUP_DBG_ERROR(("MapSharedMemory: shm_open failed"));
#else
        STARTUP_DBG_ERROR(("MapSharedMemory: shm_open failed [%s]",strerror(errno)));
#endif
    }
    else
    {
        /* Map memory object */
        addr = mmap(0, size, PROT_READ,
                   MAP_SHARED, fd, 0);
        if (addr == (void*) -1)
        {
            STARTUP_DBG_ERROR(("MapSharedMemory: mmap failed [%s]",strerror(errno)));
            addr = NULL;
        }

        if (addr == NULL)
        {
#ifdef ENABLE_ANDROID_SUPPORT
            android_shm_unlink((const char*)key, false);
#else
            shm_unlink((const char*)key);
#endif
        }

#ifndef ENABLE_ANDROID_SUPPORT
        /* close the descriptor, because mmap having a reference already. Descritor removed
        when doing unmap*/
        close(fd);
#endif
    }

    STARTUP_DBG_FN_EXIT(SYSTEM_STATUS_OK);
    return addr;
}

static void Startup_UnMapSharedMemory (_in_ uint8_t* key, _in_ void* addr, _in_ uint32_t size, bool to_unlink)
{
    int ret_val = 0;
    STARTUP_DBG_FN_ENTRY("Startup_UnMapSharedMemory");

    if (addr != NULL)
    {
        ret_val = munmap(addr, size);
        if (ret_val != 0)
        {
            STARTUP_DBG_ERROR(("munmap failed for key: %s",key));
        }
    }
    if (to_unlink == true)
    {
#ifdef ENABLE_ANDROID_SUPPORT
        ret_val = 0;
        android_shm_unlink((const char*)key, false);
#else
        ret_val = shm_unlink((const char*)key);
#endif
        if (ret_val != 0)
        {
            STARTUP_DBG_ERROR(("shm_unlink failed for key: %s",key));
        }
    }
    STARTUP_DBG_FN_EXIT(SYSTEM_STATUS_OK);
}

