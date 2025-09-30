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
*  Project Name        :  Cobalt Application Process
*  Task/Module Name    :  Main
*  File Name           :  main.c
*  Author              :  Senthil Madhavan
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
*  $Revision:   1.0  $$Author: Senthil Madhavan       $$Date:   Nov 02 2016 10:00:00  $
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
#include <sys/wait.h>

/* General includes */
#include "type.h"
#include "systemconfig_common.h"
#include "system_common.h"
#include "systemalarm.h"
#include "systemitc_api.h"
#include "systemutil_thread.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "diag_log.h"
#include "ucos.h"
#ifdef FEATURE_PROCESS_PRIVILEGE
#include "xprivs.h"
#endif /* FEATURE_PROCESS_PRIVILEGE */

#include "apiipc.h"
#include "process.h"


/*****************************************************************************
 Defines
 ****************************************************************************/

#define COBALT_DIAG_SEGMENT_NAME           (const char*)"COBALT"

#define COBALT_DBG_DECLARE(x)   DIAG_DECLARE_FUNCTION(x)                               /**<  Macro for diagnostics declaration */
#define COBALT_DBG_PARAM(x)     do {DIAG_LOG_PARAMS(g_COBALT_segment,x);} while (0)   /**<  Macro for Param logging */
#define COBALT_DBG_INFO(x)      do {DIAG_LOG_INFO(g_COBALT_segment,x);} while (0)     /**<  Macro for Info logging */
#define COBALT_DBG_WARN(x)      do {DIAG_LOG_WARN(g_COBALT_segment,x);} while (0)     /**<  Macro for warning logging */
#define COBALT_DBG_ERROR(x)     do {DIAG_LOG_ERROR(g_COBALT_segment,x);} while (0)    /**<  Macro for error logging */
#define COBALT_DBG_FATAL(x)     do {DIAG_LOG_FATAL(g_COBALT_segment,x);} while (0)    /**<  Macro for fatal error logging */
#define COBALT_DBG_FN_ENTRY(x)  DIAG_DECLARE_FUNCTION(x); DIAG_LOG_FN_ENTRY(g_COBALT_segment) /**< Macro for function entry logging */
#define COBALT_DBG_RETURN(x)    do {DIAG_LOG_RETURN(g_COBALT_segment,x);} while (0)   /**<  Macro for return value logging */
#define COBALT_DBG_FN_EXIT(x)   do {DIAG_LOG_FN_EXIT(g_COBALT_segment,x);} while (0)  /**< Macro for function exit logging */


/*****************************************************************************
 Global Variables
 ****************************************************************************/
volatile sig_atomic_t fatal_error_in_progress = 0;

/** @brief DIAG_LOG segment handle */
DIAG_LOG_uiSegmentId_t g_COBALT_segment;

/*****************************************************************************
 Static Variables
 ****************************************************************************/
static IPCUTIL_CLIENT_HANDLE    f_cobalt_app_st_handle;


extern STATUS AppMgr_RPC_Client_Init(UBYTE *proc_name);
extern STATUS APPENGRPCCLIENT_Init(UBYTE *proc_name);
extern STATUS CBENG_Init();
extern STATUS AppMgr_RPC_Client_Exit();
extern STATUS APPENGRPCCLIENT_Exit(void);


/*****************************************************************************
 Function definition
 ****************************************************************************/

/*******************************************************************************
 *  Function Name : CobaltProc_Run
 *  Description   : Init & Run the cobalt application. This will call once the RUN
 *                  event got from STARTUP process. The IPC clients to communicate
 *                  with MW process are created at this stage
 *  Parameters    : none
 *  Changes       :
 *  Returns       : @ SYSTEMUTIL_STATUS_OK
 ******************************************************************************/
static SYSTEM_STATUS CobaltProc_Run(void)
{
    STATUS status = ERROR;
    SYSTEM_STATUS systemTimeStatus = SYSTEMTIME_STATUS_FAILED;

    COBALT_DBG_FN_ENTRY("CobaltProc_Init");

    AppMgr_RPC_Client_Init("COBALT");
    APPENGRPCCLIENT_Init("COBALT");
   
    systemTimeStatus = SYSTEMTIME_Init();
    if (systemTimeStatus != SYSTEMTIME_STATUS_OK) {
        COBALT_DBG_ERROR(("SYSTEMTIME_Init failed - status [%d]", systemTimeStatus));
    } else {
        COBALT_DBG_INFO(("SYSTEMTIME_Init success - status [%d]", systemTimeStatus));
    }
    status=CBENG_Init();

    COBALT_DBG_INFO(("[%s:%d:%s] - COBALT: Process is Started %d", __FILE__, __LINE__, __FUNCTION__, status));
    COBALT_DBG_FN_EXIT("CobaltProc_Init");
    return SYSTEMUTIL_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : CobaltProc_Stop
 *  Description   : Close the all the client connection in cb process
 *                  First close all the Middleware client connection and at the
 *                  end close the STARTUP process client connection
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : @ SYSTEMUTIL_STATUS_OK
 ******************************************************************************/
static SYSTEM_STATUS CobaltProc_Stop(void)
{
    COBALT_DBG_FN_ENTRY("CobaltProc_Stop");

    AppMgr_RPC_Client_Exit();
    APPENGRPCCLIENT_Exit();

    IPCClient_Term(f_cobalt_app_st_handle);
    COBALT_DBG_FN_EXIT("CobaltProc_Stop");

    return SYSTEMUTIL_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : COBALTProc_IPCClientRequestHandler
 *  Description   : Request handler to serve a request from startup process.
 *
 *  Parameters    : [in] req_id     - Request ID
 *                  [in] pl         - Message buffer
 *                  [in] pl_sz      - Message buffer size
 *                  [out] msg       - Sync message reply buffer
 *  Changes       :
 *  Returns       : @ SYSTEMUTIL_STATUS_OK
 ******************************************************************************/
static SYSTEM_STATUS COBALTProc_IPCCLientRequestHandler(uint32_t req_id, uint8_t *pl,
    uint32_t pl_sz, IPCUtil_Message *msg)
{
    COBALT_DBG_FN_ENTRY("COBALTProc_IPCCLientRequestHandler");
    COBALT_DBG_INFO(("***** COBALTProc_IPCCLientRequestHandler Req_ID:0x%x******", req_id));

    switch (req_id)
    {
    case IPC_PROC_EVENT_INIT:
        COBALT_DBG_INFO(("COBALTProc_IPCCLientRequestHandler: Got IPC_PROC_EVENT_INIT from STARTUP Process"));
        break;

    case IPC_PROC_EVENT_RUN:
        COBALT_DBG_INFO(("COBALTProc_IPCCLientRequestHandler: Got IPC_PROC_EVENT_RUN from STARTUP Process"));
        CobaltProc_Run();
        break;

    default:
        break;
    }

    /* Allocate the serialized message object */
    IPCUtil_AllocateMessage(msg, 0, 0);
    *(msg->msg_id) = 0xFF;
    IPCUtil_SerializeInt32(msg, 0);
    COBALT_DBG_FN_EXIT("COBALTProc_IPCCLientRequestHandler");
    return SYSTEMUTIL_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : COBALTProc_IPCCLientEventListener
 *  Description   : Event listner register for startup server startup interface
 *                  it will handle the event received from startup process
 *  Parameters    : [in] event_id   - Event ID
 *                  [in] pl         - Message buffer
 *                  [in] pl_sz      - Message buffer size
 *  Changes       :
 *  Returns       : @ SYSTEMUTIL_STATUS_OK
 ******************************************************************************/
static SYSTEM_STATUS COBALTProc_IPCCLientEventListener(uint32_t event_id, uint8_t *pl, uint32_t pl_sz)
{
    COBALT_DBG_FN_ENTRY("COBALTProc_IPCCLientEventListener");
    COBALT_DBG_INFO(("***** COBALTProc_IPCCLientEventListener Event_ID:0x%x******", event_id));

    switch (event_id)
    {
    case IPC_PROC_EVENT_STOP:
        CobaltProc_Stop();
        COBALT_DBG_INFO(("***** COBALTProc_IPCCLientEventListener Exiting from Browser Proc %d******", event_id));
        _exit(0);
        break;
    }
    COBALT_DBG_FN_EXIT("COBALTProc_IPCCLientEventListener");
    return SYSTEMUTIL_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : CobaltProc_IPCClientInit
 *  Description   : Create a IPC client for startup process startup interface
 *                  read the process config and connect with startup process
 *  Parameters    : none
 *  Changes       :
 *  Returns       : none
 ******************************************************************************/
static void CobaltProc_IPCClientInit(void)
{
    static IPC_CLIENT_INFO ipc_client_info;
    SYSTEM_STATUS       status = SYSTEMUTIL_STATUS_FAILED;
    SYSTEMCONFIG_HANDLE cfg_file;
    uint32_t            bufferlen;

    COBALT_DBG_FN_ENTRY("CobaltProc_IPCClientInit");

    memset((void *)&ipc_client_info, 0, sizeof(IPC_CLIENT_INFO));

    do
    {
        status = SYSTEMCONFIG_OpenFile(PROCESS_CONFIG_FILE_NAME, &cfg_file);
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            COBALT_DBG_ERROR(("Can't Open %s process configuration file \n", PROCESS_CONFIG_FILE_NAME));
            break;
        }

        bufferlen = MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)COBALT_PROCESS_CONFIG_SECTION_ID,
            (const char *)COBALT_PROCESS_NAME_KEY_ID, &bufferlen, (char *)ipc_client_info.process_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            COBALT_DBG_ERROR(("Can't Read COBALT_PROCESS_NAME process name \n"));
            break;
        }

        bufferlen = MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)STARTUP_PROCESS_CONFIG_SECTION_ID,
            (const char *)STARTUP_PROCESS_NAME_KEY_ID, &bufferlen, (char *)ipc_client_info.server_process_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            COBALT_DBG_ERROR(("Can't Read MW_PROCESS_NAME process name \n"));
            break;
        }

        bufferlen = MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)STARTUP_PROCESS_CONFIG_SECTION_ID,
            (const char *)STARTUP_PROCESS_INTF_KEY_ID, &bufferlen, (char *)ipc_client_info.interface_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            COBALT_DBG_ERROR(("Can't Read MW_SERVER_APP_MGR_INTERFACE interface name \n"));
            break;
        }

        /* Read server index configured in process.cfg */
        status = SYSTEMCONFIG_GetIntegerValue(cfg_file,
                                              STARTUP_PROCESS_CONFIG_SECTION_ID,
                                              "STARTUP_SERVER_COMP_NAME_INDEX",
                                              &ipc_client_info.server_comp_name_index);
        if (SYSTEMCONFIG_STATUS_OK != status)
        {
            COBALT_DBG_ERROR(("Can't Read STARTUP_SERVER_COMP_NAME_INDEX configured in process.cfg file \n"));
            break;
        }

        COBALT_DBG_INFO(("ipc_client_info.process_name = %s \n", ipc_client_info.process_name));
        COBALT_DBG_INFO(("ipc_client_info.server_process_name = %s \n", ipc_client_info.server_process_name));
        COBALT_DBG_INFO(("ipc_client_info.interface_name = %s \n", ipc_client_info.interface_name));
        COBALT_DBG_INFO(("ipc_client_info.server_comp_name_index = %d \n", ipc_client_info.server_comp_name_index));

        ipc_client_info.version      = (uint32_t)getpid();
        ipc_client_info.req_handler  = COBALTProc_IPCCLientRequestHandler;
        ipc_client_info.event_handle = COBALTProc_IPCCLientEventListener;

        f_cobalt_app_st_handle = IPCClient_Create(&ipc_client_info);
        if (f_cobalt_app_st_handle  != -1)
        {
            COBALT_DBG_INFO(("IPCClient_Init: CobaltProc_IPCClientInit: Initialized"));
        }
        else
        {
            COBALT_DBG_ERROR(("IPCClient_Init: CobaltProc_IPCClientInit: Failed"));
        }
    } while(FALSE);

    (void)SYSTEMCONFIG_CloseFile(cfg_file);
    COBALT_DBG_FN_EXIT("CobaltProc_IPCClientInit");
    return;
}


/*******************************************************************************
 *  Function Name : main
 *  Description   : The entry function of the cobalt process
 *
 *  Parameters    : command line arguments -
 *                      argc    - Number of argument list
 *                      argv[0] - have the executable name
 *                      argv[1] - have the process name
 *  Changes       :
 *  Returns       : Will run till the execution terminate by MW process
 ******************************************************************************/
int main(int argc, char **argv)
{

    int iStatus = 0;

    COBALT_DBG_FN_ENTRY("Main()");

#ifdef MIGRATE_OWNER
    APIProcessMigrateOwner(argv[2]);
#endif

#ifdef FEATURE_PROCESS_PRIVILEGE
    APIProcessSetPrivilege(argv[2]);
#endif /* FEATURE_PROCESS_PRIVILEGE */

    if (DIAG_LOG_Init() == DIAG_LOG_STATUS_SUCCESS)
    {
        if (DIAG_LOG_RegisterTraceSegment(COBALT_DIAG_SEGMENT_NAME, (uint32_t)strlen(COBALT_DIAG_SEGMENT_NAME)+1U,
            NULL, &g_COBALT_segment) == DIAG_LOG_STATUS_SUCCESS)
        {
            (void)DIAG_LOG_FormatTraceSegment(g_COBALT_segment, "", "", "%p %t %f@%l");
        }
    }

    OSInit();

    iStatus = IPCUtil_Init((uint8_t *)argv[1]);
    COBALT_DBG_INFO(("IPC Util Init Status for %s is %d\n", argv[1], iStatus));

    OSEnterCritical();
#ifdef FEATURE_CMAF_2_0
    CBENG_Init();
#else
    CobaltProc_IPCClientInit();
#endif /* FEATURE_CMAF_2_0 */
    OSExitCritical();

    for (;;)
    {
        sleep(100);
    }

    COBALT_DBG_FN_EXIT("Main() exited");
    return 0;
}
