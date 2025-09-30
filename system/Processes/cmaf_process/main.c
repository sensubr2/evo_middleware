/*****************************************************************************
*  Copyright (c) 2014 : Cisco Video Technologies India Pvt Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name            :  Cisco CMAF IB Process
*  Task/Module Name    :
*  File Name                  :   main.c
*  Author                       :
*  Originated                  :
*
*  Description                 :
*
*
******************************************************************************/

/*****************************************************************************
 Includes
 ****************************************************************************/
#include <dirent.h>
#include <semaphore.h>
#include <stdint.h>
#include <unistd.h>
#include <signal.h>
#include <sys/stat.h>
#include <errno.h>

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

#include "apiipc.h"
#include "process.h"

#ifdef ENABLE_LP64_SUPPORT
#include <errno.h>
#endif /* ENABLE_LP64_SUPPORT */

/*****************************************************************************
 Defines
 ****************************************************************************/
#define CMAF_DIAG_SEGMENT_NAME           (const char*)"CMAF"

#define CMAF_DBG_DECLARE(x)   DIAG_DECLARE_FUNCTION(x)                               /**<  Macro for diagnostics declaration */
#define CMAF_DBG_PARAM(x)     do {DIAG_LOG_PARAMS(g_cmaf_segment,x);} while (0)   /**<  Macro for Param logging */
#define CMAF_DBG_INFO(x)      do {DIAG_LOG_INFO(g_cmaf_segment,x);} while (0)     /**<  Macro for Info logging */
#define CMAF_DBG_WARN(x)      do {DIAG_LOG_WARN(g_cmaf_segment,x);} while (0)     /**<  Macro for warning logging */
#define CMAF_DBG_ERROR(x)     do {DIAG_LOG_ERROR(g_cmaf_segment,x);} while (0)    /**<  Macro for error logging */
#define CMAF_DBG_FATAL(x)     do {DIAG_LOG_FATAL(g_cmaf_segment,x);} while (0)    /**<  Macro for fatal error logging */
#define CMAF_DBG_FN_ENTRY(x)  DIAG_DECLARE_FUNCTION(x); DIAG_LOG_FN_ENTRY(g_cmaf_segment) /**< Macro for function entry logging */
#define CMAF_DBG_RETURN(x)    do {DIAG_LOG_RETURN(g_cmaf_segment,x);} while (0)   /**<  Macro for return value logging */
#define CMAF_DBG_FN_EXIT(x)   do {DIAG_LOG_FN_EXIT(g_cmaf_segment,x);} while (0)  /**< Macro for function exit logging */

#define CMAF_PATH         "/NDS/cmaf/"
/*****************************************************************************
 Global Variables
 ****************************************************************************/

/** @brief DIAG_LOG segment handle */
DIAG_LOG_uiSegmentId_t g_cmaf_segment;

/*****************************************************************************
 Static Variables
 ****************************************************************************/
static IPCUTIL_CLIENT_HANDLE    f_cmaf_app_st_handle;
static pid_t    g_cmaf_pid;

/*****************************************************************************
 Local Function prototype
 ****************************************************************************/
static SYSTEM_STATUS CMAFProc_Run(void);
static SYSTEM_STATUS CMAFProc_Stop(void);
static SYSTEM_STATUS CMAFProc_IPCCLientRequestHandler(uint32_t req_id, uint8_t *pl,
                                                            uint32_t pl_sz, IPCUtil_Message *msg);
static SYSTEM_STATUS CMAFProc_IPCCLientEventListener(uint32_t event_id, uint8_t *pl,
                                                                                uint32_t pl_sz);
static void CMAFProc_IPCClientInit(void);

/*****************************************************************************
 Externs
 ****************************************************************************/
extern void OSInit(void);

/*****************************************************************************
 Function definition
 ****************************************************************************/


/*******************************************************************************
 *  Function Name : CMAFProc_Run
 *  Description      : Init & Run the CMAF  application. This will be called once the RUN
 *                  	        event got from STARTUP process. The IPC clients to communicate
 *                          with MW process are created at this stage
 *  Parameters      : none
 *  Changes          :
 *  Returns            : @ SYSTEMUTIL_STATUS_OK
 ******************************************************************************/
static SYSTEM_STATUS CMAFProc_Run(void)
{
    int   ret = 0;
    char  *args[5]; /* args[0] = Process File Path, args[1], args[2],args[3] - arguments, args[last] = NULL */

    CMAF_DBG_FN_ENTRY("CMAFProc_Init");
   args[0] = "cmaf_app";
   args[1] =  NULL;
    args[2] = NULL;
    args[3] = NULL;
    args[4] = NULL;
    
    g_cmaf_pid = fork();
    if (g_cmaf_pid < 0)
    {
        CMAF_DBG_ERROR(("CMAFProc_Run::fork failed"));
    }
    else if (g_cmaf_pid == 0)
    {
        if (chdir(CMAF_PATH) == -1)
        {
            CMAF_DBG_ERROR(("chdir(%s) failed - %s", CMAF_PATH, strerror (errno)));
        }
        else
        {
            CMAF_DBG_INFO(("CMAFProc_Run: change directory is done. DIR:%s", CMAF_PATH));
            ret = execvp(args[0], args);
            CMAF_DBG_INFO(("After execvp Ret:%d, errno:%d", ret, errno));
        }
    }
    else
    {
        CMAF_DBG_INFO(("CMAFProc_Run: Parent CMAF Proc. Child Process PID:%d", g_cmaf_pid));
    }

    return SYSTEMUTIL_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : CMAFProc_Stop
 *  Description      :  Close the STARTUP process client connection
 *
 *  Parameters      : none
 *  Changes          :
 *  Returns            : @ SYSTEMUTIL_STATUS_OK
 ******************************************************************************/
static SYSTEM_STATUS CMAFProc_Stop(void)
{
    CMAF_DBG_FN_ENTRY("CMAFProc_Stop");

    IPCClient_Term(f_cmaf_app_st_handle);

    /* Kill Node process forked from CMAF PROCESS */
    kill(g_cmaf_pid, SIGTERM);

    return SYSTEMUTIL_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : CMAFProc_IPCClientRequestHandler
 *  Description      : Request handler to serve a request from startup process.
 *
 *  Parameters      : [in] req_id    - Request ID
 *                           [in] pl          - Message buffer
 *                           [in] pl_sz     - Message buffer size
 *                           [out] msg    - Sync message reply buffer
 *  Changes          :
 *  Returns            : @ SYSTEMUTIL_STATUS_OK
 ******************************************************************************/
static SYSTEM_STATUS CMAFProc_IPCCLientRequestHandler(uint32_t req_id, uint8_t *pl,
    uint32_t pl_sz, IPCUtil_Message *msg)
{
    CMAF_DBG_FN_ENTRY("CMAFProc_IPCCLientRequestHandler");

    CMAF_DBG_INFO(("***** CMAFProc_IPCCLientRequestHandler Req_ID:0x%x******", req_id));

    switch (req_id)
    {
        case IPC_PROC_EVENT_INIT:
            CMAF_DBG_INFO(("CMAFProc_IPCCLientRequestHandler: Got IPC_PROC_EVENT_INIT from STARTUP Process"));
            break;

        case IPC_PROC_EVENT_RUN:
            CMAF_DBG_INFO(("CMAFProc_IPCCLientRequestHandler: Got IPC_PROC_EVENT_RUN from STARTUP Process"));
            CMAFProc_Run();
            break;

        default:
            break;
    }

    /* Allocate the serialized message object */
    IPCUtil_AllocateMessage(msg, 0, 0);
    *(msg->msg_id) = 0xFF;
    IPCUtil_SerializeInt32(msg, 0);

    return SYSTEMUTIL_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : CMAFProc_IPCCLientEventListener
 *  Description      : Event listner register for startup server startup interface
 *                          it will handle the event received from startup process
 *  Parameters      : [in] event_id   - Event ID
 *                           [in] pl         - Message buffer
 *                           [in] pl_sz      - Message buffer size
 *  Changes          :
 *  Returns            : @ SYSTEMUTIL_STATUS_OK
 ******************************************************************************/
static SYSTEM_STATUS CMAFProc_IPCCLientEventListener(uint32_t event_id, uint8_t *pl, uint32_t pl_sz)
{
    CMAF_DBG_FN_ENTRY("CMAFProc_IPCCLientEventListener");

    CMAF_DBG_INFO(("***** CMAFProc_IPCCLientEventListener Event_ID:0x%x******", event_id));

    switch (event_id)
    {
        case IPC_PROC_EVENT_STOP:
            CMAFProc_Stop();
            CMAF_DBG_INFO(("***** CMAFProc_IPCCLientEventListener Exiting from CMAF Proc %d******", event_id));
            _exit(0);
            break;
    }
    return SYSTEMUTIL_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : CMAFProc_IPCClientInit
 *  Description      : Create a IPC client for startup process startup interface
 *                          read the process config and connect with startup process
 *  Parameters     : none
 *  Changes         :
 *  Returns          : none
 ******************************************************************************/
static void CMAFProc_IPCClientInit(void)
{
    static IPC_CLIENT_INFO ipc_client_info;

    SYSTEM_STATUS       status = SYSTEMUTIL_STATUS_FAILED;
    SYSTEMCONFIG_HANDLE cfg_file;
    uint32_t            bufferlen;

    CMAF_DBG_FN_ENTRY("CMAFProc_IPCClientInit");

    memset((void *)&ipc_client_info, 0, sizeof(IPC_CLIENT_INFO));

    do
    {
        status = SYSTEMCONFIG_OpenFile(PROCESS_CONFIG_FILE_NAME, &cfg_file);
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            CMAF_DBG_ERROR(("Can't Open %s process configuration file \n", PROCESS_CONFIG_FILE_NAME));
            break;
        }

        bufferlen = MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)CMAF_PROCESS_CONFIG_SECTION_ID,
            (const char *)CMAF_PROCESS_NAME_KEY_ID, &bufferlen, (char *)ipc_client_info.process_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            CMAF_DBG_ERROR(("Can't Read CMAF_PROCESS_NAME process name \n"));
            break;
        }

        bufferlen = MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)STARTUP_PROCESS_CONFIG_SECTION_ID,
            (const char *)STARTUP_PROCESS_NAME_KEY_ID, &bufferlen, (char *)ipc_client_info.server_process_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            CMAF_DBG_ERROR(("Can't Read STARTUP_PROCESS_NAME process name \n"));
            break;
        }

        bufferlen = MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)STARTUP_PROCESS_CONFIG_SECTION_ID,
            (const char *)STARTUP_PROCESS_INTF_KEY_ID, &bufferlen, (char *)ipc_client_info.interface_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            CMAF_DBG_ERROR(("Can't Read STARTUP PROCESS INTERFACE interface name \n"));
            break;
        }

        /* Read server index configured in process.cfg */
        status = SYSTEMCONFIG_GetIntegerValue(cfg_file,
                                              STARTUP_PROCESS_CONFIG_SECTION_ID,
                                              "STARTUP_SERVER_COMP_NAME_INDEX",
                                              &ipc_client_info.server_comp_name_index);
        if (SYSTEMCONFIG_STATUS_OK != status)
        {
            CMAF_DBG_ERROR(("Can't Read STARTUP_SERVER_COMP_NAME_INDEX configured in process.cfg file \n"));
            break;
        }
        ipc_client_info.version      = (uint32_t)getpid();
        ipc_client_info.req_handler  = CMAFProc_IPCCLientRequestHandler;
        ipc_client_info.event_handle = CMAFProc_IPCCLientEventListener;

        f_cmaf_app_st_handle = IPCClient_Create(&ipc_client_info);
        if (f_cmaf_app_st_handle  != -1)
        {
            CMAF_DBG_INFO(("IPCClient_Init: CMAFProc_IPCClientInit: Initialized"));
        }
        else
        {
            CMAF_DBG_ERROR(("IPCClient_Init: CMAFProc_IPCClientInit: Failed"));
        }
    } while(FALSE);

    (void)SYSTEMCONFIG_CloseFile(cfg_file);

    return;
}

/*******************************************************************************
 *  Function Name : main
 *  Description   : The entry function of the cmaf process
 *
 *  Parameters    : command line arguments -
 *                         argc    - Number of argument list
 *                         argv[0] - have the executable name
 *                         argv[1] - have the process name
 *  Changes        :
 *  Returns          : Will run till the execution terminate by MW process
 ******************************************************************************/
int main(int argc, char **argv)
{

#ifdef MIGRATE_OWNER
    APIProcessMigrateOwner(argv[2]);
#endif

#ifdef FEATURE_PROCESS_PRIVILEGE
    APIProcessSetPrivilege(argv[2]);
#endif /* FEATURE_PROCESS_PRIVILEGE */

    if (DIAG_LOG_Init() == DIAG_LOG_STATUS_SUCCESS)
    {
        if (DIAG_LOG_RegisterTraceSegment(CMAF_DIAG_SEGMENT_NAME, (uint32_t)strlen(CMAF_DIAG_SEGMENT_NAME)+1U,
            NULL, &g_cmaf_segment) == DIAG_LOG_STATUS_SUCCESS)
        {
            (void)DIAG_LOG_FormatTraceSegment(g_cmaf_segment, "", "", "%p %t %f@%l");
        }
    }

    OSInit();

    IPCUtil_Init((uint8_t *)argv[1]);

    OSEnterCritical();
    CMAFProc_IPCClientInit();
    OSExitCritical();

    for (;;)
    {
        sleep(5000);
    }

    return 0;
}

