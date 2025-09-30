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
*  Project Name        :  Process information
*  Task/Module Name    :
*  File Name           :  processmonitor.c
*  Author              :
*  Originated          :
*
*  Description         : Populate the configured process information from
*                        process .cfg file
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
#include <errno.h>
#include <unistd.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>


/* General includes */
#include "type.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "system_common.h"
#include "systemitc_api.h"
#include "systemutil_thread.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "diag_log.h"
#include "ucos.h"
#include "ucos_ii.h"

#include "process.h"
#include "processmonitor.h"

/*****************************************************************************
 Defines
 ****************************************************************************/

#define PROC_MONITOR_DBG_DECLARE(x)   DIAG_DECLARE_FUNCTION(x)                               /**<  Macro for diagnostics declaration */
#define PROC_MONITOR_DBG_PARAM(x)     do {DIAG_LOG_PARAMS(g_ProcMonitor_segment,x);} while (0)   /**<  Macro for Param logging */
#define PROC_MONITOR_DBG_INFO(x)      do {DIAG_LOG_INFO(g_ProcMonitor_segment,x);} while (0)     /**<  Macro for Info logging */
#define PROC_MONITOR_DBG_WARN(x)      do {DIAG_LOG_WARN(g_ProcMonitor_segment,x);} while (0)     /**<  Macro for warning logging */
#define PROC_MONITOR_DBG_ERROR(x)     do {DIAG_LOG_ERROR(g_ProcMonitor_segment,x);} while (0)    /**<  Macro for error logging */
#define PROC_MONITOR_DBG_FATAL(x)     do {DIAG_LOG_FATAL(g_ProcMonitor_segment,x);} while (0)    /**<  Macro for fatal error logging */
#define PROC_MONITOR_DBG_FN_ENTRY(x)  DIAG_DECLARE_FUNCTION(x); DIAG_LOG_FN_ENTRY(g_ProcMonitor_segment) /**< Macro for function entry logging */
#define PROC_MONITOR_DBG_RETURN(x)    do {DIAG_LOG_RETURN(g_ProcMonitor_segment,x);} while (0)   /**<  Macro for return value logging */
#define PROC_MONITOR_DBG_FN_EXIT(x)   do {DIAG_LOG_FN_EXIT(g_ProcMonitor_segment,x);} while (0)  /**< Macro for function exit logging */

#define PROC_MONITOR_DIAG_SEGMENT_NAME              (const char*)"PROC_MONITOR"

#define PROC_MONITOR_THREAD_NAME                    (const char*)"PROC_MONITOR_THREAD"

#define BIT_POSITION_INVALID    (0xFF)
#define NUM_OF_BITS_IN_BYTE     (8)

#if 0
#define PROC_MONITOR_DBG_INFO(params)    printf("[PROC_MONITOR] : "); printf params; printf("\n")//TODO :: correct me
#define PROC_MONITOR_DBG_ERROR(params)    printf("[PROC_MONITOR] : "); printf params; printf("\n")//TODO :: correct me
#endif /* 0 */

#define PROC_MONITOR_SETBIT(__WORD__, __BIT_POS__) (__WORD__ |= (1U << __BIT_POS__))
#define PROC_MONITOR_SET_ALL_BITS(__WORD__, __BIT_ID_COUNT) (__WORD__=(1 << __BIT_ID_COUNT) - 1)

/*****************************************************************************
 Structure & Enums
 ****************************************************************************/
typedef enum
{
    PROCESS_IS_ALIVE_EVENT = 0,
} client_proc_monitor_t;

typedef struct _PROC_MONITOR_THREAD_LIST_
{
    pthread_t                           tid;
    UBYTE                               threadname[MAX_IPC_NAME_LENGTH];
    uint8_t                             ui8TaskBitIdPosition;
    PROCMONITOR_SendMsgToSelf           IsAlivecallback;
    struct _PROC_MONITOR_THREAD_LIST_   *next;
}PROC_MONITOR_THREAD_LIST;

/*****************************************************************************
 Function prototype
 ****************************************************************************/

/*****************************************************************************
 Global variables
 ****************************************************************************/
DIAG_LOG_uiSegmentId_t g_ProcMonitor_segment;

static SYSTEMITC_API_QUEUE     proc_monitor_event_queue;
int socket_fd;

static ULONG ui32TaskAliveSetBit[8];
static ULONG ui32RefAliveSetBit[8];

static UBYTE ui8TaskBitIdCount;

static PROC_MONITOR_THREAD_LIST *monitor_list;
/*****************************************************************************
 External variables
 ****************************************************************************/

/*****************************************************************************
 Function prototype
 ****************************************************************************/
static STATUS PopulateProcessMonitorThreadList(void);
static STATUS StartProcessMonitorThread(void);
static void *ClientProcessMonitorThread( void *arg );
static void ProcMonitor_SendIsAliveSignal(void);
static bool ProcMonitor_CheckIsThreadsAlive(void);
static void ProcMonitor_SignalHandler(int signum);
static void* ProcMonitorMalloc(size_t size);
static void ProcMonitorFree(void* ptr);

/*****************************************************************************
 Function declaration
 ****************************************************************************/
/*******************************************************************************
 *  Function Name : APIProcessMonitorThreadRegister
 *  Description   : Register by a thread himself to notify monior my thread status
 *  Parameters    : threadname[IN] - Thread Name
 *                  tid - Thread ID
 *                  callback - self msg posting callback function
 *  Changes       :
 *  Returns       : handle - Return a created thread node on SUCCESS
 *                           Return 0 in case of ERROR
 ******************************************************************************/
/* For fixing Warning Type - [-Wpointer-to-int-cast] */
#ifdef ENABLE_LP64_SUPPORT
uintptr_t APIProcessMonitorThreadRegister( UBYTE *threadname, pthread_t tid, PROCMONITOR_SendMsgToSelf callback )
#else
uint32_t APIProcessMonitorThreadRegister( UBYTE *threadname, pthread_t tid, PROCMONITOR_SendMsgToSelf callback )
#endif
{
    PROC_MONITOR_THREAD_LIST *node;
    STATUS      status = OK;
/* For fixing Warning Type - [-Wpointer-to-int-cast] */
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t    handle = 0;
#else
    uint32_t    handle = 0;
#endif
    static bool IsMonitorListPopulated = FALSE;
    static bool IsMonitorThreadStarted = FALSE;

    PROC_MONITOR_DBG_FN_ENTRY("APIProcessMonitorThreadRegister");

    /* Start the monitor task once if any thread register themself */
    if(!IsMonitorListPopulated)
    {
        memset(ui32TaskAliveSetBit,0x00, sizeof(ui32TaskAliveSetBit));
        memset(ui32RefAliveSetBit,0x00, sizeof(ui32RefAliveSetBit));
        PopulateProcessMonitorThreadList( );
        IsMonitorListPopulated = TRUE;
    }

    node = monitor_list;
    while(node)
    {
        if(!(strcmp((char *)node->threadname, (char *)threadname)))
        {
            if(!IsMonitorThreadStarted)
            {
                status = StartProcessMonitorThread( );
                if(status==ERROR)
                {
                    PROC_MONITOR_DBG_ERROR(("APIProcessMonitorThreadRegister: Monitor thread creation is failed"));
                    break;
                }
                IsMonitorThreadStarted = TRUE;
            }

            if( ui8TaskBitIdCount > 255 )
            {
                PROC_MONITOR_DBG_ERROR(("APIProcessMonitorThreadRegister: Maximum thread monitor is reached"));
                break;
            }

            node->ui8TaskBitIdPosition  = ui8TaskBitIdCount++;
            node->IsAlivecallback       = callback;
            node->tid                   = tid;

            PROC_MONITOR_SETBIT(ui32RefAliveSetBit[node->ui8TaskBitIdPosition/(sizeof(ULONG)*NUM_OF_BITS_IN_BYTE)],
                        node->ui8TaskBitIdPosition%(sizeof(ULONG)*NUM_OF_BITS_IN_BYTE));
            PROC_MONITOR_DBG_INFO(("Task Set bit Ref values %d ", ui32RefAliveSetBit[0]));
/* For fixing Warning Type - [-Wpointer-to-int-cast] */
#ifdef ENABLE_LP64_SUPPORT
            handle = (uintptr_t)node;
#else
            handle = (uint32_t)node;
#endif
            break;
        }
        node = node->next;
    }

    return handle;
}

/*******************************************************************************
 *  Function Name : APIProcessMonitorIAmAlive
 *  Description   :
 *  Parameters    : none
 *  Changes       :
 *  Returns       : none
 ******************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
STATUS APIProcessMonitorIAmAlive(void *handle)
#else
STATUS APIProcessMonitorIAmAlive(uint32_t handle)
#endif
{
    STATUS status = ERROR;
    PROC_MONITOR_THREAD_LIST *listnode = (PROC_MONITOR_THREAD_LIST *)handle;

    PROC_MONITOR_DBG_FN_ENTRY ("APIProcessMonitorIAmAlive");

    if(handle)
    {
        if( ( OSThreadSelf() ) == listnode->tid )
        {
            PROC_MONITOR_DBG_INFO(("I am Alive Task ID : %d ", listnode->tid));
            PROC_MONITOR_SETBIT(ui32TaskAliveSetBit[listnode->ui8TaskBitIdPosition/(sizeof(ULONG)*NUM_OF_BITS_IN_BYTE)],
                            listnode->ui8TaskBitIdPosition%(sizeof(ULONG)*NUM_OF_BITS_IN_BYTE));
            PROC_MONITOR_DBG_INFO(("Task Set bit values %d ", ui32TaskAliveSetBit[0]));
            status = OK;
        }
    }

    return status;
}

/*******************************************************************************
 *  Function Name : StartProcessMonitorThread
 *  Description   :
 *  Parameters    : none
 *  Changes       :
 *  Returns       : none
 ******************************************************************************/
static STATUS StartProcessMonitorThread(void)
{
    STATUS  status = OK;
    SYSTEMUTIL_THR_Thread_t   proc_monitor_thread = SYSTEMUTIL_THR_INITIALIZER;
    SYSTEMUTIL_CTX_Context    proc_monitor_context;

    PROC_MONITOR_DBG_FN_ENTRY("StartProcessMonitorThread");

    if (SYSTEMITC_API_CreateEventQueue(&proc_monitor_event_queue) != SYSTEMITC_OK)
    {
        status = ERROR;
        PROC_MONITOR_DBG_ERROR(("SYSTEMITC_API_CreateEventQueue Failed"));
    }
    else
    {
        if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_SetDetachState(&proc_monitor_thread, SYSTEMUTIL_THR_STATE_JOINABLE)))
        {
            status = ERROR;
            SYSTEMITC_API_DeleteEventQueue(&proc_monitor_event_queue);
            PROC_MONITOR_DBG_ERROR(("SYSTEMUTIL_THR_SetDetachState failed !!!!!"));
        }
        else
        {
            if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&proc_monitor_thread,
                IPCUTIL_CONFIG_FILENAME, PROC_MONITOR_THREAD_NAME)))
            {
                PROC_MONITOR_DBG_INFO(("StartProcessMonitorThread: Priority:%d, StackSize:%d\n",
                    proc_monitor_thread.prio, proc_monitor_thread.stacksize));
            }

            if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_Create(&proc_monitor_thread, PROC_MONITOR_THREAD_NAME,
                                            ClientProcessMonitorThread, NULL, proc_monitor_context)))
            {
                SYSTEMITC_API_DeleteEventQueue(&proc_monitor_event_queue);
                status = ERROR;
                PROC_MONITOR_DBG_ERROR(("SYSTEMUTIL_THR_Create failed !!!!!"));
            }
            else
            {
                PROC_MONITOR_DBG_INFO(("Proc_Monitor_Thread created succesfully !!!!!"));
            }
        }
    }
    return status;
}

/*******************************************************************************
 *  Function Name : PopulateProcessMonitorThreadList
 *  Description   :
 *  Parameters    : none
 *  Changes       :
 *  Returns       : none
 ******************************************************************************/
static STATUS PopulateProcessMonitorThreadList(void)
{
    uint32_t    buffer_len;
    char        key[2*MAX_IPC_NAME_LENGTH];
    char        section[2*MAX_IPC_NAME_LENGTH];
    char        proc_name[MAX_IPC_NAME_LENGTH];
    uint32_t    NoOfThreadTobeMonitor;
    uint32_t    count;

    SYSTEM_STATUS  sys_status;
    SYSTEMCONFIG_HANDLE cfg_file;
    STATUS  status = OK;

    PROC_MONITOR_THREAD_LIST *node;

    PROC_MONITOR_DBG_FN_ENTRY("PopulateProcessMonitorThreadList");

    if (DIAG_LOG_Init() == DIAG_LOG_STATUS_SUCCESS)
    {
        if (DIAG_LOG_RegisterTraceSegment(PROC_MONITOR_DIAG_SEGMENT_NAME, (uint32_t)strlen(PROC_MONITOR_DIAG_SEGMENT_NAME)+1U,
            NULL, &g_ProcMonitor_segment) == DIAG_LOG_STATUS_SUCCESS)
        {
            (void)DIAG_LOG_FormatTraceSegment(g_ProcMonitor_segment, "", "", "%p %t %f@%l");
        }
    }

    buffer_len = MAX_IPC_NAME_LENGTH;
    SYSTEMUTIL_THR_GetProcessName( proc_name, &buffer_len );

    sys_status = SYSTEMCONFIG_OpenFile(PROCESS_CONFIG_FILE_NAME, &cfg_file);
    if( SYSTEMCONFIG_STATUS_OK != sys_status)
    {
        status = ERROR;
        PROC_MONITOR_DBG_ERROR(("Can't Open %s process configuration file \n", PROCESS_CONFIG_FILE_NAME));
    }
    else
    {

 /* For fixing Warning Type - [-Wtraditional-conversion] */
#ifdef ENABLE_LP64_SUPPORT
        /* Read the current process threads to be monitored from config file */
        snprintf((char *)section, (size_t)2*MAX_IPC_NAME_LENGTH, "%s_PROCESS_CONFIG", proc_name);

        /* Read the current process threads to be monitored from config file */
        snprintf((char *)key, (size_t)2*MAX_IPC_NAME_LENGTH, "%s_NO_OF_THREAD_TO_MONITOR", proc_name);
#else
        /* Read the current process threads to be monitored from config file */
        snprintf((char *)section, 2*MAX_IPC_NAME_LENGTH, "%s_PROCESS_CONFIG", proc_name);

        /* Read the current process threads to be monitored from config file */
        snprintf((char *)key, 2*MAX_IPC_NAME_LENGTH, "%s_NO_OF_THREAD_TO_MONITOR", proc_name);
#endif
        sys_status = SYSTEMCONFIG_GetIntegerValue( cfg_file, (const char *)section,
            (const char *)key, &NoOfThreadTobeMonitor);

        if( SYSTEMCONFIG_STATUS_OK != sys_status)
        {
            status = ERROR;
            PROC_MONITOR_DBG_ERROR(("StartProcessMonitorThread: Can't Get No Of thread to be monitor"));
        }
        else
        {
            for(count=0;count<NoOfThreadTobeMonitor;count++)
            {
                node = (PROC_MONITOR_THREAD_LIST *)ProcMonitorMalloc(sizeof(PROC_MONITOR_THREAD_LIST) );

                if(node)
                {
                    memset(node, 0x00,sizeof(PROC_MONITOR_THREAD_LIST));

                    /* Read the current process threads to be monitored from config file */
 /* For fixing Warning Type - [-Wtraditional-conversion] */
#ifdef ENABLE_LP64_SUPPORT
                    snprintf((char *)key, (size_t)2*MAX_IPC_NAME_LENGTH, "%s_MONITOR_THREAD_NAME_%d", proc_name, count);
#else
                    snprintf((char *)key, 2*MAX_IPC_NAME_LENGTH, "%s_MONITOR_THREAD_NAME_%d", proc_name, count);
#endif
                    buffer_len = MAX_IPC_NAME_LENGTH;
                    sys_status = SYSTEMCONFIG_GetStringValue( cfg_file,
                                (const char *)section,(const char *)key, &buffer_len, (char *)node->threadname);

                    if( SYSTEMCONFIG_STATUS_OK != sys_status)
                    {
                        status = ERROR;
                        ProcMonitorFree(node);
                        PROC_MONITOR_DBG_ERROR(("StartProcessMonitorThread: Can't Read process name Key %s", key ));
                    }
                    else
                    {
                        if(monitor_list == NULL)
                        {
                            monitor_list = node;
                        }
                        else
                        {
                            node->next = monitor_list;
                            monitor_list = node;
                        }
                    }
                }
            }
        }
        (void)SYSTEMCONFIG_CloseFile(cfg_file);
    }

    return status;
}

/*******************************************************************************
 *  Function Name : ClientProcessMonitorThread
 *  Description   :
 *  Parameters    : none
 *  Changes       :
 *  Returns       : none
 ******************************************************************************/
static void *ClientProcessMonitorThread( void *arg )
{
    uint32_t           bufferlen;
    struct sockaddr_in addr;
    char                proc_name[MAX_IPC_NAME_LENGTH];
    struct sigaction    act;
    uint8_t pl[SYSTEMITC_API_MAX_PAYLOAD_SIZE];
#ifdef ENABLE_LP64_SUPPORT
    size_t pl_size;
    uintptr_t event;
#else
    uint32_t pl_size;
    uint32_t event;
#endif /*ENABLE_LP64_SUPPORT*/
    int32_t  bytes_send;
    bool    continue_monitor;
    SYSTEM_STATUS       status = SYSTEMUTIL_STATUS_FAILED;
    SYSTEMCONFIG_HANDLE cfg_file;
    uint32_t port_num;
    uint32_t ret_val = 0;
    int32_t  timeout = 1000; /* 1 secs */

    PROC_MONITOR_DBG_FN_ENTRY("ClientProcessMonitorThread");

    status = SYSTEMCONFIG_OpenFile(PROCESS_CONFIG_FILE_NAME, &cfg_file);

    status = SYSTEMCONFIG_GetIntegerValue(cfg_file, (const char *)PROCESS_INFO_CONFIG_SECTION_ID,
        (const char *)PROCESS_MONITOR_SOCKET_ADDR_KEY_ID, &port_num);
    if ((SYSTEMCONFIG_STATUS_OK != status))
    {
        PROC_MONITOR_DBG_ERROR(("Can't Read socket address configured"));
        port_num = PROCESS_MONITOR_SOCKET_ADDR_DEFAULT_VALUE;
    }

    (void)SYSTEMCONFIG_CloseFile(cfg_file);

    socket_fd = socket(PF_INET, SOCK_STREAM, 0);
    if ( fcntl(socket_fd, F_SETOWN, getpid()) != 0 )
    {
        PROC_MONITOR_DBG_ERROR(("Client thread Set owner is failed"));
    }

    memset(&act, 0x00, sizeof(act));
    act.sa_handler = ProcMonitor_SignalHandler;
    act.sa_flags   = SA_RESTART;
    sigaction(SIGURG, &act, 0);     /* connect SIGURG signal */

    memset(&addr, 0x00, sizeof(addr));
    addr.sin_family  = AF_INET;
    addr.sin_port    = htons(port_num);
    /* Assign local host address to client */
    inet_aton(PROCESS_MONITOR_SOCKET_ADDRESS, &addr.sin_addr);

 /* For fixing Warning Type - [-Wtraditional-conversion] */
#ifdef ENABLE_LP64_SUPPORT
    if((connect(socket_fd, (struct sockaddr*)&addr, (socklen_t)sizeof(addr))) == 0 )
#else
    if((connect(socket_fd, (struct sockaddr*)&addr, sizeof(addr))) == 0 )
#endif
    {
        PROC_MONITOR_DBG_INFO(("Successfully connected with the server %d", OSGetTaskID( )));

        PROC_MONITOR_DBG_INFO(("Send Process name to Startup process socket"));
        bufferlen = MAX_IPC_NAME_LENGTH;
        SYSTEMUTIL_THR_GetProcessName( proc_name, &bufferlen );

        PROC_MONITOR_DBG_INFO(("Send Process name %s Length %d to Startup process socket", proc_name, bufferlen));

 /* For fixing Warning Type - [-Wtraditional-conversion] */
#ifdef ENABLE_LP64_SUPPORT
        send(socket_fd, proc_name, (size_t)bufferlen, 0);
#else
        send(socket_fd, proc_name, bufferlen, 0);
#endif
        continue_monitor = TRUE;

        while(continue_monitor)
        {
            PROC_MONITOR_DBG_INFO(("ClientProcessMonitorThread: Waiting for message."));
            status = SYSTEMITC_API_PendEvent(&proc_monitor_event_queue, timeout);

            if (status == SYSTEMITC_TIMEOUT)
            {
                if(ProcMonitor_CheckIsThreadsAlive())
                {
                    PROC_MONITOR_DBG_INFO(("Send I am ALIVE signal to startup Process"));
 /* For fixing Warning Type - [-Wtraditional-conversion] */
#ifdef ENABLE_LP64_SUPPORT
                    bytes_send = send(socket_fd, "Y", (size_t)1, MSG_OOB);
#else
                    bytes_send = send(socket_fd, "Y", 1, MSG_OOB);
#endif
                    if(bytes_send==-1)
                    {
                        PROC_MONITOR_DBG_ERROR(("ClientProcessMonitorThread: Data send failed %d", errno ));
                    }
                    else
                    {
                        PROC_MONITOR_DBG_INFO(("ClientProcessMonitorThread: Succesfully send %d byte(s) data", bytes_send ));
                    }
                }
            }
            else if (status != SYSTEMITC_OK)
            {
                PROC_MONITOR_DBG_ERROR(("ClientProcessMonitorThread: Invalid Msg received"));
                continue;
            }
            else
            {
                /* Read event*/
                pl_size = (uint32_t)SYSTEMITC_API_MAX_PAYLOAD_SIZE;
                status = SYSTEMITC_API_ReadEvent(&proc_monitor_event_queue, &event,
                    (uint8_t *)pl, &pl_size);

                PROC_MONITOR_DBG_INFO(("ClientProcessMonitorThread: %s read the message successfully", proc_name));

                switch (event)
                {
                case PROCESS_IS_ALIVE_EVENT:
                    PROC_MONITOR_DBG_INFO(("ClientProcessMonitorThread: Is Alive %c", pl[0]));
                    /***************************************************************/
                    /* Send Is all thread alive signal to register threads         */
                    /***************************************************************/
                    ProcMonitor_SendIsAliveSignal( );
                    break;

                default:
                    PROC_MONITOR_DBG_ERROR(("ClientProcessMonitorThread: Event is not handled"));
                }
            }
        }

        SYSTEMUTIL_THR_Exit((void *)&ret_val);
    }
    else
    {
        PROC_MONITOR_DBG_ERROR(("Client Socket connection with server is failed errno : %d", errno ));
    }

    PROC_MONITOR_DBG_FN_EXIT("ClientProcessMonitorThread");

    return 0;
}

/*******************************************************************************
 *  Function Name : ProcMonitor_SendIsAliveSignal
 *  Description   :
 *  Parameters    : none
 *  Changes       :
 *  Returns       : none
 ******************************************************************************/
static void ProcMonitor_SendIsAliveSignal(void)
{
    PROC_MONITOR_THREAD_LIST *node = monitor_list;

    PROC_MONITOR_DBG_FN_ENTRY("ProcMonitor_SendIsAliveSignal");

    while(node)
    {
        if(node->IsAlivecallback)
        {
            PROC_MONITOR_DBG_INFO(("Send Is ALive message to thread"));
            node->IsAlivecallback();
        }
        node = node->next;
    }
    return;
}

/*******************************************************************************
 *  Function Name : ProcMonitor_CheckIsThreadsAlive
 *  Description   :
 *  Parameters    : none
 *  Changes       :
 *  Returns       : none
 ******************************************************************************/
static bool ProcMonitor_CheckIsThreadsAlive(void)
{
    bool    IsAlive = FALSE;
    int ret;

    PROC_MONITOR_DBG_FN_ENTRY("ProcMonitor_CheckIsThreadsAlive");

    if( ui8TaskBitIdCount > 0 )
    {
        PROC_MONITOR_DBG_INFO(("Compare Ref bit with bit set value : Ref %d Actual %d", ui32RefAliveSetBit[0], ui32TaskAliveSetBit[0] ));

        if(!(memcmp(ui32RefAliveSetBit, ui32TaskAliveSetBit, sizeof(ui32RefAliveSetBit))))
        {
            PROC_MONITOR_DBG_INFO(("All threads are alive" ));
            IsAlive = TRUE;
            memset(ui32TaskAliveSetBit,0x00, sizeof(ui32TaskAliveSetBit));
        }
    }
    return IsAlive;
}

/*******************************************************************************
 *  Function Name : ProcMonitor_SignalHandler
 *  Description   :
 *  Parameters    : none
 *  Changes       :
 *  Returns       : none
 ******************************************************************************/
static void ProcMonitor_SignalHandler(int signum)
{
    char c;

    if (signum == SIGURG)
    {
        recv(socket_fd, &c, sizeof(c), MSG_OOB);
        if (c == '?') /* IS Alive command */
            SYSTEMITC_API_PostEvent(&proc_monitor_event_queue,
                PROCESS_IS_ALIVE_EVENT, &c, 1 );
    }
}

static void* ProcMonitorMalloc(size_t size)
{
    return malloc (size);
}

static void ProcMonitorFree(void* ptr)
{
    free(ptr);
}

