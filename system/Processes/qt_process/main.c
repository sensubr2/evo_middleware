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
*  Project Name        :  NDS QT Process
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
#define QT_DIAG_SEGMENT_NAME           (const char*)"QT"

#define QT_DBG_DECLARE(x)   DIAG_DECLARE_FUNCTION(x)                               /**<  Macro for diagnostics declaration */
#define QT_DBG_PARAM(x)     do {DIAG_LOG_PARAMS(g_QT_segment,x);} while (0)   /**<  Macro for Param logging */
#define QT_DBG_INFO(x)      do {DIAG_LOG_INFO(g_QT_segment,x);} while (0)     /**<  Macro for Info logging */
#define QT_DBG_WARN(x)      do {DIAG_LOG_WARN(g_QT_segment,x);} while (0)     /**<  Macro for warning logging */
#define QT_DBG_ERROR(x)     do {DIAG_LOG_ERROR(g_QT_segment,x);} while (0)    /**<  Macro for error logging */
#define QT_DBG_FATAL(x)     do {DIAG_LOG_FATAL(g_QT_segment,x);} while (0)    /**<  Macro for fatal error logging */
#define QT_DBG_FN_ENTRY(x)  DIAG_DECLARE_FUNCTION(x); DIAG_LOG_FN_ENTRY(g_QT_segment) /**< Macro for function entry logging */
#define QT_DBG_RETURN(x)    do {DIAG_LOG_RETURN(g_QT_segment,x);} while (0)   /**<  Macro for return value logging */
#define QT_DBG_FN_EXIT(x)   do {DIAG_LOG_FN_EXIT(g_QT_segment,x);} while (0)  /**< Macro for function exit logging */


/*****************************************************************************
 Global Variables
 ****************************************************************************/
volatile sig_atomic_t fatal_error_in_progress = 0;

/** @brief DIAG_LOG segment handle */
DIAG_LOG_uiSegmentId_t g_QT_segment;

/*****************************************************************************
 Static Variables
 ****************************************************************************/
static IPCUTIL_CLIENT_HANDLE    f_qt_app_st_handle;

/*****************************************************************************
 Local Function prototype
 ****************************************************************************/

/*****************************************************************************
 Externals
 ****************************************************************************/
extern STATUS AppMgr_RPC_Client_Init(UBYTE *proc_name);
extern STATUS APPENGRPCCLIENT_Init(UBYTE *proc_name);
extern STATUS QtEngine_Init(void);
extern STATUS AppMgr_RPC_Client_Exit();
extern void OSInit(void);
extern STATUS APPENGRPCCLIENT_Exit(void);


/*****************************************************************************
 Function definition
 ****************************************************************************/





/*******************************************************************************
 *  Function Name : QtProc_Run
 *  Description   : Init & Run the qt application. This will call once the RUN
 *                  event got from STARTUP process. The IPC clients to communicate
 *                  with MW process are created at this stage
 *  Parameters    : none
 *  Changes       :
 *  Returns       : @ SYSTEMUTIL_STATUS_OK
 ******************************************************************************/
static SYSTEM_STATUS QtProc_Run(void)
{
    QT_DBG_FN_ENTRY("QtProc_Init");
#ifndef FEATURE_CMAF_2_0
    AppMgr_RPC_Client_Init("QT");
    APPENGRPCCLIENT_Init("QT");
    QtEngine_Init();
#endif /* FEATURE_CMAF_2_0 */

    QT_DBG_INFO(("[%s:%d:%s] - QT: QtProc is Started", __FILE__, __LINE__, __FUNCTION__));
    return SYSTEMUTIL_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : QtProc_Stop
 *  Description   : Close the all the client connection in qt process
 *                  First close all the Middleware client connection and at the
 *                  end close the STARTUP process client connection
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : @ SYSTEMUTIL_STATUS_OK
 ******************************************************************************/
static SYSTEM_STATUS QtProc_Stop(void)
{
    QT_DBG_FN_ENTRY("QtProc_Stop");
#ifndef FEATURE_CMAF_2_0
    AppMgr_RPC_Client_Exit();
    APPENGRPCCLIENT_Exit();

    IPCClient_Term(f_qt_app_st_handle);
#endif /* FEATURE_CMAF_2_0 */
    return SYSTEMUTIL_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : QTProc_IPCClientRequestHandler
 *  Description   : Request handler to serve a request from startup process.
 *
 *  Parameters    : [in] req_id     - Request ID
 *                  [in] pl         - Message buffer
 *                  [in] pl_sz      - Message buffer size
 *                  [out] msg       - Sync message reply buffer
 *  Changes       :
 *  Returns       : @ SYSTEMUTIL_STATUS_OK
 ******************************************************************************/
static SYSTEM_STATUS QTProc_IPCCLientRequestHandler(uint32_t req_id, uint8_t *pl,
    uint32_t pl_sz, IPCUtil_Message *msg)
{
    QT_DBG_FN_ENTRY("QTProc_IPCCLientRequestHandler");

    QT_DBG_INFO(("***** QTProc_IPCCLientRequestHandler Req_ID:0x%x******", req_id));

    switch (req_id)
    {
    case IPC_PROC_EVENT_INIT:
        QT_DBG_INFO(("QTProc_IPCCLientRequestHandler: Got IPC_PROC_EVENT_INIT from STARTUP Process"));
        break;

    case IPC_PROC_EVENT_RUN:
        QT_DBG_INFO(("QTProc_IPCCLientRequestHandler: Got IPC_PROC_EVENT_RUN from STARTUP Process"));
        QtProc_Run();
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
 *  Function Name : QTProc_IPCCLientEventListener
 *  Description   : Event listner register for startup server startup interface
 *                  it will handle the event received from startup process
 *  Parameters    : [in] event_id   - Event ID
 *                  [in] pl         - Message buffer
 *                  [in] pl_sz      - Message buffer size
 *  Changes       :
 *  Returns       : @ SYSTEMUTIL_STATUS_OK
 ******************************************************************************/
static SYSTEM_STATUS QTProc_IPCCLientEventListener(uint32_t event_id, uint8_t *pl, uint32_t pl_sz)
{
    QT_DBG_FN_ENTRY("QTProc_IPCCLientEventListener");

    QT_DBG_INFO(("***** QTProc_IPCCLientEventListener Event_ID:0x%x******", event_id));

    switch (event_id)
    {
    case IPC_PROC_EVENT_STOP:
        QtProc_Stop();
        QT_DBG_INFO(("***** QTProc_IPCCLientEventListener Exiting from Browser Proc %d******", event_id));
        _exit(0);
        break;
    }
    return SYSTEMUTIL_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : QtProc_IPCClientInit
 *  Description   : Create a IPC client for startup process startup interface
 *                  read the process config and connect with startup process
 *  Parameters    : none
 *  Changes       :
 *  Returns       : none
 ******************************************************************************/
static void QtProc_IPCClientInit(void)
{
    static IPC_CLIENT_INFO ipc_client_info;

    SYSTEM_STATUS       status = SYSTEMUTIL_STATUS_FAILED;
    SYSTEMCONFIG_HANDLE cfg_file;
    uint32_t            bufferlen;

    QT_DBG_FN_ENTRY("QtProc_IPCClientInit");

    memset((void *)&ipc_client_info, 0, sizeof(IPC_CLIENT_INFO));

    do
    {
        status = SYSTEMCONFIG_OpenFile(PROCESS_CONFIG_FILE_NAME, &cfg_file);
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            QT_DBG_ERROR(("Can't Open %s process configuration file \n", PROCESS_CONFIG_FILE_NAME));
            break;
        }

        bufferlen = MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)QT_PROCESS_CONFIG_SECTION_ID,
            (const char *)QT_PROCESS_NAME_KEY_ID, &bufferlen, (char *)ipc_client_info.process_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            QT_DBG_ERROR(("Can't Read QT_PROCESS_NAME process name \n"));
            break;
        }

        bufferlen = MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)STARTUP_PROCESS_CONFIG_SECTION_ID,
            (const char *)STARTUP_PROCESS_NAME_KEY_ID, &bufferlen, (char *)ipc_client_info.server_process_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            QT_DBG_ERROR(("Can't Read MW_PROCESS_NAME process name \n"));
            break;
        }

        bufferlen = MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)STARTUP_PROCESS_CONFIG_SECTION_ID,
            (const char *)STARTUP_PROCESS_INTF_KEY_ID, &bufferlen, (char *)ipc_client_info.interface_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            QT_DBG_ERROR(("Can't Read MW_SERVER_APP_MGR_INTERFACE interface name \n"));
            break;
        }

        /* Read server index configured in process.cfg */
        status = SYSTEMCONFIG_GetIntegerValue(cfg_file,
                                              STARTUP_PROCESS_CONFIG_SECTION_ID,
                                              "STARTUP_SERVER_COMP_NAME_INDEX",
                                              &ipc_client_info.server_comp_name_index);
        if (SYSTEMCONFIG_STATUS_OK != status)
        {
            QT_DBG_ERROR(("Can't Read STARTUP_SERVER_COMP_NAME_INDEX configured in process.cfg file \n"));
            break;
        }

        QT_DBG_INFO(("ipc_client_info.process_name = %s \n", ipc_client_info.process_name));
        QT_DBG_INFO(("ipc_client_info.server_process_name = %s \n", ipc_client_info.server_process_name));
        QT_DBG_INFO(("ipc_client_info.interface_name = %s \n", ipc_client_info.interface_name));
        QT_DBG_INFO(("ipc_client_info.server_comp_name_index = %d \n", ipc_client_info.server_comp_name_index));

        ipc_client_info.version      = (uint32_t)getpid();
        ipc_client_info.req_handler  = QTProc_IPCCLientRequestHandler;
        ipc_client_info.event_handle = QTProc_IPCCLientEventListener;

        f_qt_app_st_handle = IPCClient_Create(&ipc_client_info);
        if (f_qt_app_st_handle  != -1)
        {
            QT_DBG_INFO(("IPCClient_Init: QtProc_IPCClientInit: Initialized"));
        }
        else
        {
            QT_DBG_ERROR(("IPCClient_Init: QtProc_IPCClientInit: Failed"));
        }
    } while(FALSE);

    (void)SYSTEMCONFIG_CloseFile(cfg_file);

    return;
}

/*******************************************************************************
 *  Function Name : main
 *  Description   : The entry function of the qt process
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

#ifdef MIGRATE_OWNER
    APIProcessMigrateOwner(argv[2]);
#endif

#ifdef FEATURE_PROCESS_PRIVILEGE
    APIProcessSetPrivilege(argv[2]);
#endif /* FEATURE_PROCESS_PRIVILEGE */
#ifndef FEATURE_CMAF_2_0
    if (DIAG_LOG_Init() == DIAG_LOG_STATUS_SUCCESS)
    {
        if (DIAG_LOG_RegisterTraceSegment(QT_DIAG_SEGMENT_NAME, (uint32_t)strlen(QT_DIAG_SEGMENT_NAME)+1U,
            NULL, &g_QT_segment) == DIAG_LOG_STATUS_SUCCESS)
        {
            (void)DIAG_LOG_FormatTraceSegment(g_QT_segment, "", "", "%p %t %f@%l");
        }
    }

    OSInit();

    IPCUtil_Init((uint8_t *)argv[1]);

    OSEnterCritical();
    QtProc_IPCClientInit();
    OSExitCritical();
#endif /* FEATURE_CMAF_2_0 */

    for (;;)
    {
        sleep(100);
    }

    return 0;
}


