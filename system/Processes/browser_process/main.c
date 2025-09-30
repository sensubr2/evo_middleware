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
*  Project Name        :  NDS Browser Application Process
*  Task/Module Name    :
*  File Name           :  main.c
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
#include <signal.h>
#include <sys/stat.h>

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


/*****************************************************************************
 Defines
 ****************************************************************************/
#define BROWSER_DIAG_SEGMENT_NAME           (const char*)"BROWSER"

#define BROWSER_DBG_DECLARE(x)   DIAG_DECLARE_FUNCTION(x)                               /**<  Macro for diagnostics declaration */
#define BROWSER_DBG_PARAM(x)     do {DIAG_LOG_PARAMS(g_BROWSER_segment,x);} while (0)   /**<  Macro for Param logging */
#define BROWSER_DBG_INFO(x)      do {DIAG_LOG_INFO(g_BROWSER_segment,x);} while (0)     /**<  Macro for Info logging */
#define BROWSER_DBG_WARN(x)      do {DIAG_LOG_WARN(g_BROWSER_segment,x);} while (0)     /**<  Macro for warning logging */
#define BROWSER_DBG_ERROR(x)     do {DIAG_LOG_ERROR(g_BROWSER_segment,x);} while (0)    /**<  Macro for error logging */
#define BROWSER_DBG_FATAL(x)     do {DIAG_LOG_FATAL(g_BROWSER_segment,x);} while (0)    /**<  Macro for fatal error logging */
#define BROWSER_DBG_FN_ENTRY(x)  DIAG_DECLARE_FUNCTION(x); DIAG_LOG_FN_ENTRY(g_BROWSER_segment) /**< Macro for function entry logging */
#define BROWSER_DBG_RETURN(x)    do {DIAG_LOG_RETURN(g_BROWSER_segment,x);} while (0)   /**<  Macro for return value logging */
#define BROWSER_DBG_FN_EXIT(x)   do {DIAG_LOG_FN_EXIT(g_BROWSER_segment,x);} while (0)  /**< Macro for function exit logging */

/*****************************************************************************
 Global Variables
 ****************************************************************************/
volatile sig_atomic_t fatal_error_in_progress = 0;

/** @brief DIAG_LOG segment handle */
DIAG_LOG_uiSegmentId_t g_BROWSER_segment;

/*****************************************************************************
 Static Variables
 ****************************************************************************/
static IPCUTIL_CLIENT_HANDLE    f_browser_app_st_handle;

/*****************************************************************************
 Local Function prototype
 ****************************************************************************/

/*****************************************************************************
 Externals
 ****************************************************************************/
extern STATUS AppMgr_RPC_Client_Init(UBYTE *proc_name);
extern STATUS APPENGRPCCLIENT_Init(UBYTE *proc_name);
extern STATUS AppMgr_WebkitBrowser_Init(void);
extern void IWEInit(void* args);
extern STATUS AppMgr_RPC_Client_Exit();
extern void OSInit(void);
extern STATUS APPENGRPCCLIENT_Exit(void);


/*****************************************************************************
 Function definition
 ****************************************************************************/





/*******************************************************************************
 *  Function Name : Browser_Start
 *  Description   : Start the browser application. This will call once the RUN
 *                  event got from STARTUP process. The IPC clients to communicate
 *                  with MW process are created at this stage
 *  Parameters    : none
 *  Changes       :
 *  Returns       : @ SYSTEMUTIL_STATUS_OK
 ******************************************************************************/
static SYSTEM_STATUS Browser_Start ( void )
{
    BROWSER_DBG_FN_ENTRY("Browser_Start");

    AppMgr_RPC_Client_Init("BROWSER");
    APPENGRPCCLIENT_Init("BROWSER");
#if defined FEATURE_WEBKIT_BROWSER && !defined FEATURE_CMAF_2_0
    AppMgr_WebkitBrowser_Init();
#endif /* FEATURE_WEBKIT_BROWSER */

    BROWSER_DBG_INFO(("[%s:%d:%s] - WK: QTBrowser is Started", __FILE__, __LINE__, __FUNCTION__));

    return SYSTEMUTIL_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : Browser_Stop
 *  Description   : Close the all the client connection in browser process
 *                  First close all the Middleware client connection and at the
 *                  end close the STARTUP process client connection
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : @ SYSTEMUTIL_STATUS_OK
 ******************************************************************************/
static SYSTEM_STATUS Browser_Stop(void)
{
    BROWSER_DBG_FN_ENTRY("Browser_Stop");

    AppMgr_RPC_Client_Exit();
    APPENGRPCCLIENT_Exit();

    IPCClient_Term(f_browser_app_st_handle);

    return SYSTEMUTIL_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : BrowserClient_RequestHandler
 *  Description   : Request handler to serve a request from startup process.
 *
 *  Parameters    : [in] req_id     - Request ID
 *                  [in] pl         - Message buffer
 *                  [in] pl_sz      - Message buffer size
 *                  [out] msg       - Sync message reply buffer
 *  Changes       :
 *  Returns       : @ SYSTEMUTIL_STATUS_OK
 ******************************************************************************/
static SYSTEM_STATUS BrowserClient_RequestHandler(uint32_t req_id, uint8_t *pl,
    uint32_t pl_sz, IPCUtil_Message *msg)
{
    BROWSER_DBG_FN_ENTRY("BrowserClient_RequestHandler");

    BROWSER_DBG_INFO(("***** BrowserClient_RequestHandler Req_ID:0x%x******", req_id));

    switch (req_id)
    {
    case IPC_PROC_EVENT_INIT:
        BROWSER_DBG_INFO(("BrowserClient_RequestHandler: Got IPC_PROC_EVENT_INIT from STARTUP Process"));
        break;

    case IPC_PROC_EVENT_RUN:
        BROWSER_DBG_INFO(("BrowserClient_RequestHandler: Got IPC_PROC_EVENT_RUN from STARTUP Process"));
        Browser_Start();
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
 *  Function Name : BrowserClient_EventListener
 *  Description   : Event listner register for startup server startup interface
 *                  it will handle the event received from startup process
 *  Parameters    : [in] event_id   - Event ID
 *                  [in] pl         - Message buffer
 *                  [in] pl_sz      - Message buffer size
 *  Changes       :
 *  Returns       : @ SYSTEMUTIL_STATUS_OK
 ******************************************************************************/
static SYSTEM_STATUS BrowserClient_EventListener(uint32_t event_id, uint8_t *pl, uint32_t pl_sz)
{
    BROWSER_DBG_FN_ENTRY("BrowserClient_EventListener");

    BROWSER_DBG_INFO(("***** BrowserClient_EventListener Event_ID:0x%x******", event_id));

    switch (event_id)
    {
    case IPC_PROC_EVENT_STOP:
        Browser_Stop();
        BROWSER_DBG_INFO(("***** BrowserClient_EventListener Exiting from Browser Proc %d******", event_id));
        _exit(0);
        break;
    }
    return SYSTEMUTIL_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : BrowserClient_Init
 *  Description   : Create a IPC client for startup process startup interface
 *                  read the process config and connect with startup process
 *  Parameters    : none
 *  Changes       :
 *  Returns       : none
 ******************************************************************************/
static void BrowserClient_Init(void)
{
    static IPC_CLIENT_INFO ipc_client_info;

    SYSTEM_STATUS       status = SYSTEMUTIL_STATUS_FAILED;
    SYSTEMCONFIG_HANDLE cfg_file;
    uint32_t            bufferlen;

    BROWSER_DBG_FN_ENTRY("BrowserClient_Init");

    memset((void *)&ipc_client_info, 0, sizeof(IPC_CLIENT_INFO));

    do
    {
        status = SYSTEMCONFIG_OpenFile(PROCESS_CONFIG_FILE_NAME, &cfg_file);
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            BROWSER_DBG_ERROR(("Can't Open %s process configuration file \n", PROCESS_CONFIG_FILE_NAME));
            break;
        }

        bufferlen = MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)BROWSER_PROCESS_CONFIG_SECTION_ID,
            (const char *)BROWSER_PROCESS_NAME_KEY_ID, &bufferlen, (char *)ipc_client_info.process_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            BROWSER_DBG_ERROR(("Can't Read BROWSER_PROCESS_NAME process name \n"));
            break;
        }

        bufferlen = MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)STARTUP_PROCESS_CONFIG_SECTION_ID,
            (const char *)STARTUP_PROCESS_NAME_KEY_ID, &bufferlen, (char *)ipc_client_info.server_process_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            BROWSER_DBG_ERROR(("Can't Read MW_PROCESS_NAME process name \n"));
            break;
        }

        bufferlen = MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)STARTUP_PROCESS_CONFIG_SECTION_ID,
            (const char *)STARTUP_PROCESS_INTF_KEY_ID, &bufferlen, (char *)ipc_client_info.interface_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            BROWSER_DBG_ERROR(("Can't Read MW_SERVER_APP_MGR_INTERFACE interface name \n"));
            break;
        }

        /* Read server index configured in process.cfg */
        status = SYSTEMCONFIG_GetIntegerValue(cfg_file,
                                              STARTUP_PROCESS_CONFIG_SECTION_ID,
                                              "STARTUP_SERVER_COMP_NAME_INDEX",
                                              &ipc_client_info.server_comp_name_index);
        if (SYSTEMCONFIG_STATUS_OK != status)
        {
            BROWSER_DBG_INFO(("Can't Read STARTUP_SERVER_COMP_NAME_INDEX configured in process.cfg file \n"));
            break;
        }

        BROWSER_DBG_INFO(("ipc_client_info.process_name = %s \n", ipc_client_info.process_name));
        BROWSER_DBG_INFO(("ipc_client_info.server_process_name = %s \n", ipc_client_info.server_process_name));
        BROWSER_DBG_INFO(("ipc_client_info.interface_name = %s \n", ipc_client_info.interface_name));
        BROWSER_DBG_INFO(("ipc_client_info.server_comp_name_index = %d \n", ipc_client_info.server_comp_name_index));

        ipc_client_info.version      = (uint32_t)getpid();
        ipc_client_info.req_handler  = BrowserClient_RequestHandler;
        ipc_client_info.event_handle = BrowserClient_EventListener;

        f_browser_app_st_handle = IPCClient_Create(&ipc_client_info);
        if (f_browser_app_st_handle  != -1)
        {
            BROWSER_DBG_INFO(("IPCClient_Init: BrowserClient_Init: Initialized"));
        }
        else
        {
            BROWSER_DBG_ERROR(("IPCClient_Init: BrowserClient_Init: Failed"));
        }
    }while(FALSE);

    (void)SYSTEMCONFIG_CloseFile(cfg_file);

    return;
}

/*******************************************************************************
 *  Function Name : main
 *  Description   : The entry function of the browser process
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
    void *args = NULL;
#ifdef MIGRATE_OWNER
    APIProcessMigrateOwner(argv[2]);
#endif

#ifdef FEATURE_PROCESS_PRIVILEGE
    APIProcessSetPrivilege(argv[2]);
#endif /* FEATURE_PROCESS_PRIVILEGE */

    if (DIAG_LOG_Init() == DIAG_LOG_STATUS_SUCCESS)
    {
        if (DIAG_LOG_RegisterTraceSegment(BROWSER_DIAG_SEGMENT_NAME, (uint32_t)strlen(BROWSER_DIAG_SEGMENT_NAME)+1U,
            NULL, &g_BROWSER_segment) == DIAG_LOG_STATUS_SUCCESS)
        {
            (void)DIAG_LOG_FormatTraceSegment(g_BROWSER_segment, "", "", "%p %t %f@%l");
        }
    }

    OSInit();

    IPCUtil_Init((uint8_t *)argv[1]);

    OSEnterCritical();
#ifdef FEATURE_CMAF_2_0
    APPENGRPCCLIENT_Init("BROWSER");
    //Standalone version of IWE needs arguments to be paased however with middleware
    //it is not required so passing NULL.
    IWEInit(args);
#else
    BrowserClient_Init();
#endif

    OSExitCritical();

    for (;;)
    {
        sleep(100);
    }

    return 0;
}

