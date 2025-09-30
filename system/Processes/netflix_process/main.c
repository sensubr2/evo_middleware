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
*  Project Name        :  NDS Netflix Application Process
*  Task/Module Name    :  Main
*  File Name           :  main.c
*  Author              :  Akshay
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
*  $Revision:   1.0  $$Author: Akshay       $$Date:   Oct 10 2016 16:26:10  $
*  $Revision:   1.1  $$Author: Mohan        $$Date:   Oct 20 2016 16:26:10  $
*  $Revision:   1.2  $$Author: Sasikumar    $$Date:   Nov 11 2016 16:26:10  $
*  $Revision:   1.3  $$Author: Kotresh      $$Date:   Mar 10 2017 16:26:10  $
*  $Revision:   1.4  $$Author: Akshay       $$Date:   Mar 17 2017 16:26:10  $
*  $Revision:   1.5  $$Author: Sasikumar    $$Date:   Apr 19 2017 16:26:10  $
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
#if API >= 40
#include "xtvtypes.h"
#endif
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
#include "apigui.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "NfxAppManagerInterface.h"

/*****************************************************************************
 Defines
 ****************************************************************************/
#define NETFLIX_DIAG_SEGMENT_NAME           (const char*)"NTFX"

#define NETFLIX_DBG_DECLARE(x)   DIAG_DECLARE_FUNCTION(x)                               /**<  Macro for diagnostics declaration */
#define NETFLIX_DBG_PARAM(x)     do {DIAG_LOG_PARAMS(g_NetflixProcessDiagSegId,x);} while (0)   /**<  Macro for Param logging */
#define NETFLIX_DBG_INFO(x)      do {DIAG_LOG_INFO(g_NetflixProcessDiagSegId,x);} while (0)     /**<  Macro for Info logging */
#define NETFLIX_DBG_WARN(x)      do {DIAG_LOG_WARN(g_NetflixProcessDiagSegId,x);} while (0)     /**<  Macro for warning logging */
#define NETFLIX_DBG_ERROR(x)     do {DIAG_LOG_ERROR(g_NetflixProcessDiagSegId,x);} while (0)    /**<  Macro for error logging */
#define NETFLIX_DBG_FATAL(x)     do {DIAG_LOG_FATAL(g_NetflixProcessDiagSegId,x);} while (0)    /**<  Macro for fatal error logging */
#define NETFLIX_DBG_FN_ENTRY(x)  DIAG_DECLARE_FUNCTION(x); DIAG_LOG_FN_ENTRY(g_NetflixProcessDiagSegId) /**< Macro for function entry logging */
#define NETFLIX_DBG_RETURN(x)    do {DIAG_LOG_RETURN(g_NetflixProcessDiagSegId,x);} while (0)   /**<  Macro for return value logging */
#define NETFLIX_DBG_FN_EXIT(x)   do {DIAG_LOG_FN_EXIT(g_NetflixProcessDiagSegId,x);} while (0)  /**< Macro for function exit logging */

/*****************************************************************************
 Global Variables
 ****************************************************************************/
volatile sig_atomic_t fatal_error_in_progress = 0;

/** @brief DIAG_LOG segment handle */
DIAG_LOG_uiSegmentId_t g_NetflixProcessDiagSegId = 0U;

/*****************************************************************************
 Static Variables
 ****************************************************************************/
static IPCUTIL_CLIENT_HANDLE    f_netflix_app_st_handle;

/*****************************************************************************
 Local Function prototype
 ****************************************************************************/
static SYSTEM_STATUS NFX_PROCESS_DEBUG_Init(void);
static void Netflix_ErrorSignalHandler (int sig);

/*****************************************************************************
 Externals
 ****************************************************************************/
extern STATUS AppMgr_RPC_Client_Init(UBYTE *proc_name);
extern STATUS APPENGRPCCLIENT_Init(UBYTE *proc_name);
extern STATUS AppMgr_RPC_Client_Exit();
extern void OSInit(void);
extern STATUS APPENGRPCCLIENT_Exit(void);

/*****************************************************************************
 Function definition
 ****************************************************************************/

/*******************************************************************************
 *  Function Name : NFX_PROCESS_DEBUG_Init
 *  Description   : This function initializes diag for Netflix Process Component
 *  Parameters    : none
 *  Changes       :
 *  Returns       :
 *    SYSTEM_STATUS_OK     - If diag initialization is success.
 *    SYSTEM_STATUS_NOT_OK - If diag initialization fails.
 ******************************************************************************/
static SYSTEM_STATUS NFX_PROCESS_DEBUG_Init(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;

    if (DIAG_LOG_Init() != DIAG_LOG_STATUS_SUCCESS)
    {
        status = SYSTEM_STATUS_NOT_OK;
    }
    else
    {
        status = DIAG_LOG_RegisterTraceSegment(NETFLIX_DIAG_SEGMENT_NAME,
                (uint32_t)strlen(NETFLIX_DIAG_SEGMENT_NAME),
                NULL,
                &g_NetflixProcessDiagSegId);

        if((status == DIAG_LOG_STATUS_AEXIST_FAILURE) ||
                (status == DIAG_LOG_STATUS_VERSION_FAILURE) ||
                (status == DIAG_LOG_STATUS_ADONE_FAILURE) ||
                (status == DIAG_LOG_STATUS_SUCCESS))

        {
            status = SYSTEM_STATUS_OK;
        }
        else
        {
            status = SYSTEM_STATUS_NOT_OK;
        }
    }

    return status;
}

/*******************************************************************************
 *  Function Name : Netflix_Start
 *  Description   : Start the Netflix application. This will call once the RUN
 *                  event got from STARTUP process. The IPC clients to communicate
 *                  with MW process are created at this stage
 *  Parameters    : none
 *  Changes       :
 *  Returns       : @ SYSTEMUTIL_STATUS_OK
 ******************************************************************************/
static SYSTEM_STATUS Netflix_Start ( void )
{
    STATUS status = OK;
    SYSTEM_STATUS ret_status = SYSTEMUTIL_STATUS_OK;
    NETFLIX_DBG_FN_ENTRY("Netflix_Start");

    AppMgr_RPC_Client_Init((UBYTE *)"NETFLIX");
    APPENGRPCCLIENT_Init((UBYTE *)"NETFLIX");
#ifdef FEATURE_NETFLIX_APP
    status = AppMgr_NetflixApp_Init();
    if (OK != status)
    {
        ret_status = SYSTEMUTIL_STATUS_FAILED;
    }
    NETFLIX_DBG_INFO(("[%s:%d:%s] - AppMgr_NetflixApp_Init Status=%d",
                        __FILE__, __LINE__, __FUNCTION__, status));
#endif /* FEATURE_NETFLIX_APP */

    NETFLIX_DBG_INFO(("[%s:%d:%s] - NETFLIX is Started",
                        __FILE__, __LINE__, __FUNCTION__));

    NETFLIX_DBG_FN_EXIT(ret_status);

    return ret_status;
}

/*******************************************************************************
 *  Function Name : Netflix_Stop
 *  Description   : Close the all the client connection in netflix process
 *                  First close all the Middleware client connection and at the
 *                  end close the STARTUP process client connection
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : @ SYSTEMUTIL_STATUS_OK
 ******************************************************************************/
static SYSTEM_STATUS Netflix_Stop(void)
{
    STATUS status = OK;
    SYSTEM_STATUS ret_status = SYSTEMUTIL_STATUS_OK;
    NETFLIX_DBG_FN_ENTRY("Netflix_Stop");

    AppMgr_RPC_Client_Exit();
    APPENGRPCCLIENT_Exit();

    status = AppMgr_NetflixApp_DeInit(NFX_APPMGR_INIT_STATUS_INITIALIZED);
    if (OK != status)
    {
        ret_status = SYSTEMUTIL_STATUS_FAILED;
    }
    NETFLIX_DBG_INFO(("[%s:%d:%s] - AppMgr_NetflixApp_DeInit Status=%d",
                        __FILE__, __LINE__, __FUNCTION__, status));

    IPCClient_Term(f_netflix_app_st_handle);

    NETFLIX_DBG_INFO(("[%s:%d:%s] - NETFLIX is Exiting",
                        __FILE__, __LINE__, __FUNCTION__));

    NETFLIX_DBG_FN_EXIT(ret_status);

    return ret_status;
}

/*******************************************************************************
 *  Function Name : NetflixClient_RequestHandler
 *  Description   : Request handler to serve a request from startup process.
 *
 *  Parameters    : [in] req_id     - Request ID
 *                  [in] pl         - Message buffer
 *                  [in] pl_sz      - Message buffer size
 *                  [out] msg       - Sync message reply buffer
 *  Changes       :
 *  Returns       : @ SYSTEMUTIL_STATUS_OK
 ******************************************************************************/
static SYSTEM_STATUS NetflixClient_RequestHandler(uint32_t req_id, uint8_t *pl,
    uint32_t pl_sz, IPCUtil_Message *msg)
{
    NETFLIX_DBG_FN_ENTRY("NetflixClient_RequestHandler");

    NETFLIX_DBG_INFO(("***** NetflixClient_RequestHandler Req_ID:0x%x******", req_id));

    switch (req_id)
    {
    case IPC_PROC_EVENT_INIT:
        NETFLIX_DBG_INFO(("NetflixClient_RequestHandler: Got IPC_PROC_EVENT_INIT from STARTUP Process"));
        break;

    case IPC_PROC_EVENT_RUN:
        NETFLIX_DBG_INFO(("NetflixClient_RequestHandler: Got IPC_PROC_EVENT_RUN from STARTUP Process"));
        Netflix_Start();
        break;

    default:
        break;
    }

    /* Allocate the serialized message object */
    IPCUtil_AllocateMessage(msg, 0, 0);
    *(msg->msg_id) = 0xFF;
    IPCUtil_SerializeInt32(msg, 0);

    NETFLIX_DBG_FN_EXIT(SYSTEMUTIL_STATUS_OK);

    return SYSTEMUTIL_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : NetflixClient_EventListener
 *  Description   : Event listener register for startup server startup interface
 *                  it will handle the event received from startup process
 *  Parameters    : [in] event_id   - Event ID
 *                  [in] pl         - Message buffer
 *                  [in] pl_sz      - Message buffer size
 *  Changes       :
 *  Returns       : @ SYSTEMUTIL_STATUS_OK
 ******************************************************************************/
static SYSTEM_STATUS NetflixClient_EventListener(uint32_t event_id, uint8_t *pl, uint32_t pl_sz)
{
    NETFLIX_DBG_FN_ENTRY("NetflixClient_EventListener");

    NETFLIX_DBG_INFO(("***** NetflixClient_EventListener Event_ID:0x%x******", event_id));

    switch (event_id)
    {
    case IPC_PROC_EVENT_STOP:
        Netflix_Stop();
        NETFLIX_DBG_INFO(("***** NetflixClient_EventListener Exiting from Netflix Proc %d******", event_id));
        _exit(0);
        break;
    }

    NETFLIX_DBG_FN_EXIT(SYSTEMUTIL_STATUS_OK);

    return SYSTEMUTIL_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : NetflixClient_Init
 *  Description   : Create a IPC client for startup process startup interface
 *                  read the process config and connect with startup process
 *  Parameters    : none
 *  Changes       :
 *  Returns       : none
 ******************************************************************************/
static void NetflixClient_Init(void)
{
    static IPC_CLIENT_INFO ipc_client_info;

    SYSTEM_STATUS       status = SYSTEMUTIL_STATUS_FAILED;
    SYSTEMCONFIG_HANDLE cfg_file;
    uint32_t            bufferlen;

    NETFLIX_DBG_FN_ENTRY("NetflixClient_Init");

    memset((void *)&ipc_client_info, 0, sizeof(IPC_CLIENT_INFO));

    do
    {
        status = SYSTEMCONFIG_OpenFile(PROCESS_CONFIG_FILE_NAME, &cfg_file);
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            NETFLIX_DBG_ERROR(("Can't Open %s process configuration file \n", PROCESS_CONFIG_FILE_NAME));
            break;
        }

        bufferlen = MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)NETFLIX_PROCESS_CONFIG_SECTION_ID,
            (const char *)NETFLIX_PROCESS_NAME_KEY_ID, &bufferlen, (char *)ipc_client_info.process_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            NETFLIX_DBG_ERROR(("Can't Read NETFLIX_PROCESS_NAME process name \n"));
            break;
        }

        bufferlen = MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)STARTUP_PROCESS_CONFIG_SECTION_ID,
            (const char *)STARTUP_PROCESS_NAME_KEY_ID, &bufferlen, (char *)ipc_client_info.server_process_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            NETFLIX_DBG_ERROR(("Can't Read MW_PROCESS_NAME process name \n"));
            break;
        }

        bufferlen = MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)STARTUP_PROCESS_CONFIG_SECTION_ID,
            (const char *)STARTUP_PROCESS_INTF_KEY_ID, &bufferlen, (char *)ipc_client_info.interface_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            NETFLIX_DBG_ERROR(("Can't Read MW_SERVER_APP_MGR_INTERFACE interface name \n"));
            break;
        }

        /* Read server index configured in process.cfg */
        status = SYSTEMCONFIG_GetIntegerValue(cfg_file,
                                              STARTUP_PROCESS_CONFIG_SECTION_ID,
                                              "STARTUP_SERVER_COMP_NAME_INDEX",
                                              &ipc_client_info.server_comp_name_index);
        if (SYSTEMCONFIG_STATUS_OK != status)
        {
            NETFLIX_DBG_INFO(("Can't Read STARTUP_SERVER_COMP_NAME_INDEX configured in process.cfg file \n"));
            break;
        }

        NETFLIX_DBG_INFO(("ipc_client_info.process_name = %s \n", ipc_client_info.process_name));
        NETFLIX_DBG_INFO(("ipc_client_info.server_process_name = %s \n", ipc_client_info.server_process_name));
        NETFLIX_DBG_INFO(("ipc_client_info.interface_name = %s \n", ipc_client_info.interface_name));
        NETFLIX_DBG_INFO(("ipc_client_info.server_comp_name_index = %d \n", ipc_client_info.server_comp_name_index));

        ipc_client_info.version      = (uint32_t)getpid();
        ipc_client_info.req_handler  = NetflixClient_RequestHandler;
        ipc_client_info.event_handle = NetflixClient_EventListener;

        f_netflix_app_st_handle = IPCClient_Create(&ipc_client_info);

        if (f_netflix_app_st_handle  != -1)
        {
            NETFLIX_DBG_INFO(("IPCClient_Init: NetflixClient_Init: Initialized Handle[%u]",
                              f_netflix_app_st_handle));
        }
        else
        {
            NETFLIX_DBG_ERROR(("IPCClient_Init: NetflixClient_Init: Failed"));
        }
    }while(FALSE);

    (void)SYSTEMCONFIG_CloseFile(cfg_file);

    return;
}

static void Netflix_ErrorSignalHandler (int sig)
{
    NETFLIX_DBG_FN_ENTRY("Netflix_ErrorSignalHandler");

    NETFLIX_DBG_INFO(("Received Error signal %d\n",sig));

    (void) AppMgr_NetflixApp_Cleanup ();

    /* Set Default handling for the signal and raise it again. */
    signal(sig, SIG_DFL);
    raise(sig);
}


/*******************************************************************************
 *  Function Name : main
 *  Description   : The entry function of the netflix process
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
    struct sigaction sig_action;
    int status = 0;

    NETFLIX_DBG_DECLARE("main");

#ifdef MIGRATE_OWNER
    APIProcessMigrateOwner(argv[2]);
#endif

#ifdef FEATURE_PROCESS_PRIVILEGE
    APIProcessSetPrivilege(argv[2]);
#endif /* FEATURE_PROCESS_PRIVILEGE */

    (void)NFX_PROCESS_DEBUG_Init();

    OSInit();

    status = IPCUtil_Init((uint8_t *)argv[1]);
    NETFLIX_DBG_INFO(("IPC Util Init Status for %s is %d\n", argv[1], status));

    /* Register signal handler for program-error signals:
       1. Floating Point Exception (SIGFPE)
       2. Bus Error (SIGBUS)
       3. Abort (SIGABRT)
       4. Illegal instruction (SIGILL)
       5. Bad System call (SIGSYS) 
       6. Emulator trap (SIGEMT) 
       7. Segmentation fault (SIGSEGV) */
    memset(&sig_action, 0, sizeof(sig_action));

    sig_action.sa_handler = Netflix_ErrorSignalHandler;
    sigemptyset(&sig_action.sa_mask);
    sig_action.sa_flags = 0;

    sigaction(SIGSEGV, &sig_action, NULL);
    sigaction(SIGBUS, &sig_action, NULL);
    sigaction(SIGABRT, &sig_action, NULL);
    sigaction(SIGILL, &sig_action, NULL);
    sigaction(SIGFPE, &sig_action, NULL);
    sigaction(SIGSYS, &sig_action, NULL);
    sigaction(SIGEMT, &sig_action, NULL);

    OSEnterCritical();
    NetflixClient_Init();
    OSExitCritical();

    for (;;)
    {
        sleep(100);
    }


    NETFLIX_DBG_INFO(("[%s:%d:%s] - NETFLIX Process Exited",
                        __FILE__, __LINE__, __FUNCTION__));

    NETFLIX_DBG_FN_EXIT(0);

    return 0;
}
