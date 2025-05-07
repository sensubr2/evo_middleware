/******************************************************************************
 * Copyright (c) Synamedia Limited 2023
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 ******************************************************************************
 *
 * Project Name             : Cloud Logger Process
 * Task/Module Name         : CloudloggerClient
 * File Name                : cloud_logger_client.c
 * Author                   : Niraj Sinha
 * Description              : This Class provides Functionalities related to
 *                            controlling/managing the logging system of the STB.
 *****************************************************************************/

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <ucontext.h>
#include <unistd.h>
#include <errno.h>
#include <time.h>
#include <fcntl.h>
#include <limits.h>
#include <stdint.h>
#include <sys/inotify.h>

#include "type.h"

/* Middleware specific headers */
#include "apitype.h"
#include "api_cmm.h"
#include "apitype.h"
#include "apicagen.h"
#include "xtvtypes.h"
#include "tv_core.h"
#include "locator.h"
#include "appbase.h"
#include "data2ird.h"
#include "system_common.h"
#include "systemtime.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemutil_json.h"
#include "memman_api.h"
#include "memman.h"
#include "vwss_api_types.h"
#include "vwss_util.h"
#include "nwm.h"

#include "cloud_logger_client_internal.h"
#include "cloud_logger_client.h"
#include "cloud_logger_common.h"
#include "LoggerUtil.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

#ifdef CSDS_SUPPORT_ENABLED
#include "system_common.h"
#include "csdsc.h"
#include "vws_common.h"
#endif /* CSDS_SUPPORT_ENABLED */

/*
 **************************************************************************
 * List of Macros
 **************************************************************************
 */
#define PROCESS_NAME_LENGTH     (128)
#define CL_DUMP(params) printf("\n"); printf params; printf("\n"); fflush(0)

/* Maintain a macro for payload_copy which also increments offset along with */
#define CL_PAYLOAD_COPY(dest,destsize,src,numbytes, payload_offset)  \
        memcpy_s(dest, (rsize_t)destsize,src, (rsize_t)numbytes);            \
        payload_offset+=numbytes;

/* truncate device id to be 10 (most significant) bytes */
#define DEVICE_ID_MAX_LEN 10

#define INOTIFY_EVENT_SIZE (sizeof(struct inotify_event))
#define INOTIFY_BUF_LEN (16 * (INOTIFY_EVENT_SIZE + 16))

#define CLOUDLOGGER_CONFIG_FILE_PATH ("/NDS/config/cloudlogger.json")

/* cloud logger control config file monitor thread params */
#define CLOUDLOGGER_FILE_PATH_MAX (128)
#define CLOUDLOGGER_CLIENT_THREAD_PRIORITY (253)

/* To display in settings screen about last received EMM - log control config details*/
typedef struct _CLOUD_LOGGER_LAST_EMM_DETAILS
{
    unsigned long int time_stamp;
    bool is_valid;
}CLOUD_LOGGER_LAST_EMM_DETAILS;

/*
 **************************************************************************
 * Global variables
 **************************************************************************
 */
static int g_cmdfifoFD = CLOUD_LOGGER_CLIENT_INVALID_FD;
static int g_respfifoFD = CLOUD_LOGGER_CLIENT_INVALID_FD;

/* Memory pool */
static MEMMAN_API_MemoryPoolHandle *f_cloud_logging_sys_pool_handle = NULL;
/* Context for JSON handling */
static SYSTEMUTIL_CTX_Context f_cloud_logging_ctx = NULL;
static BOOLEAN f_cloud_logging_enabled = false;
/* Contains last EMM details about log control config */
static CLOUD_LOGGER_LAST_EMM_DETAILS f_cloud_logger_last_emm_details = {0, false};

static char f_cloud_logger_ctrl_cfg_path[CLOUDLOGGER_FILE_PATH_MAX]={0};
/* path refering to last emm details persisted in flash */
static char f_cloud_logger_emm_diag_path[CLOUDLOGGER_FILE_PATH_MAX]={0};
static SYSTEMUTIL_THR_Thread_t f_cloud_logger_client_thread;


/*
 **************************************************************************
 * Static functions prototypes
 **************************************************************************
 */
static void Log_uptime_and_meminfo(void);
static void Map_logController_process_name(char* process_name, char* cl_process_name);

#ifdef CSDS_SUPPORT_ENABLED
static SYSTEM_STATUS CloudLoggingCsdsCallback(CSDSC_SERVICE_TYPE service_type, CSDS_SERVICE_JSON_DATA *cloud_logging_data);
#endif /* CSDS_SUPPORT_ENABLED */

static void CloudLoggingParseLogControlEMMPayload(CLOUD_LOGGING_EMM_LOG_CONTROL_PARAMS  *log_ctrl_params,
                                                  UBYTE *payload, UBYTE payload_len,
                                                  size_t *offset);
static CL_Client_Status CloudLoggingLogControlEMMFormJson(CLOUD_LOGGING_EMM_LOG_CONTROL_PARAMS *log_ctrl_params,
                                                          SYSTEMUTIL_JSON_Item* object_payload);
static void CloudLoggingCheckAndLogDeviceId(void);
static void CloudLoggingConnectivityStatusCallback(VWS_NWM_CONN_STATUS status, VWS_NWM_CONN_ERROR_INFO * error_code);

/* Initialize by creating a thread & setting priority and stack size */
static CL_Client_Status CloudLoggerClient_ControlConfigFDMonitorInit(void);
/* Thread which monitors the control config file using inotify */
static void* CloudloggerClient_FDMonitorTask(void* param);
/* parse the inotify event data & looks for specific file events */
static void CloudloggerClient_parse_inotify_data(const char* buf, ssize_t sz);
/* parse the control config file on receiving specific inotify events */
static void CloudloggerClient_parse_ctrl_cfg(void);
/* Reads the cloudlogger.json config file to derive the control config file path for inotify watch*/
static void CloudloggerClient_read_cfg(void);
static void CloudloggerClient_SetLastEMMDetails(bool is_valid);
static void CloudloggerClient_parse_emm_diag_file(void);
static void CloudloggerClient_write_emm_diag_file(void);

/******************************************************************************
*  Function Name : CloudloggerClient_CtxInfo
*****************************************************************************/
/*!
*  @brief    This function is registered as callback function for SYSTEMUTIL_CTX_ContextCreate
*  @param:   [OUT] msg, the Info message
*  @return    int
******************************************************************************/
int CloudloggerClient_CtxInfo(char *msg)
{
    msg = msg;
    return 0;
}

/******************************************************************************
*  Function Name : CloudloggerClient_CtxError
*****************************************************************************/
/*!
*  @brief    This function is registered as callback function for SYSTEMUTIL_CTX_ContextCreate
*  @param:   [OUT] msg, the error message
*  @return    int
******************************************************************************/
int CloudloggerClient_CtxError(char *msg)
{
    msg = msg;
    return 0;
}

/******************************************************************************
*  Function Name : ClougloggerClient_Malloc
*****************************************************************************/
/*!
*  @brief    This function is registered as callback function for SYSTEMUTIL_CTX_ContextCreate
*  @param:   [IN] size, the size of memory to be allocated
*  @return   void * pointer to the Memory allocated
******************************************************************************/
void *ClougloggerClient_Malloc(uint32_t size)
{
    void* ptr = NULL;

    if (NULL != f_cloud_logging_sys_pool_handle)
    {
        ptr = (void*)MEMMAN_API_AllocStaticP(f_cloud_logging_sys_pool_handle, size);
    }
    CL_LOG_DBG_MSG("f_cloud_logging_sys_pool_handle = %p, ptr = %p and size= %u",
                    f_cloud_logging_sys_pool_handle, ptr, size);
    return ptr;
}

/******************************************************************************
*  Function Name : CloudloggerClient_Free
*****************************************************************************/
/*!
*  @brief    This function is registered as callback function for SYSTEMUTIL_CTX_ContextCreate
*  @param:   [IN] ptr, the pointer of memory to be freed
*  @return    SYSTEM_STATUS
******************************************************************************/
SYSTEM_STATUS CloudloggerClient_Free(void *ptr)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    CL_LOG_DBG_MSG("ptr = %p", ptr);

    if (NULL != ptr)
    {
        status = MEMMAN_API_FreeStaticP(f_cloud_logging_sys_pool_handle, ptr);
    }
    CL_LOG_DBG_MSG("status = 0x%x", status);
    return status;
}

/******************************************************************************
*  Function Name : CloudloggerClient_setup
*****************************************************************************/
/*!
*  @brief    This function initializes the cloud logger client
*  @param:   None
*  @return    STATUS
******************************************************************************/
int CloudloggerClient_setup(void)
{
    CL_Client_Status status = CLOUD_LOGGER_CLIENT_STATUS_FAILED;
    int fifoFD = CLOUD_LOGGER_CLIENT_INVALID_FD;
#ifdef CSDS_SUPPORT_ENABLED
    SYSTEM_STATUS           csds_status = CSDSC_STATUS_ERROR;
    ULONG cb_handle = 0; /* CB handle for CSDS callback */
#endif /* CSDS_SUPPORT_ENABLED */
    SYSTEM_STATUS system_status = SYSTEM_STATUS_NOT_OK;
    NWM_CONNECTION_STATUS_CLIENT nwm_handler;
    errno_t safec_status = EOK;

   /*
    During bootup cloudlogger process is expected to be created before MW process.
    Cloudlogger process is expected to create command FIFO and opens it in blocking read mode.
    Cloudlogger process will get blocked in read call untill MW cloudlogger client opens it in write mode.
    Command FIFO is used to send cmds like initiating log upload, persisting the logs to Cloudlogger.
    Command FIFO will be created @ reader end (i,e cloudloogger)
    This is mainly required because reader has to open FIFO before writer can open it.

    During MW process crash, Response FIFO is used to get the acknowledgement from cloudlogger process
    that log persistence operation is completed.
    Response FIFO will be created by MW cloudlogger client and opens it in blocking read mode,
    MW cloudlogger client read call will get blocked untill cloudlogger process opens it in write mode.
    */
    do {
        CL_LOG_DBG_MSG("Create response FIFO :%s", RESPONSE_FIFO_PATH);

        if (CLOUD_LOGGER_CLIENT_STATUS_SUCCESS != CloudloggerClient_fifoCreate(RESPONSE_FIFO_PATH))
        {
            CL_LOG_ERR_MSG("Failed to create response FIFO");
            status = CLOUD_LOGGER_CLIENT_STATUS_FAILED;
            break;
        }

        CL_LOG_DBG_MSG("Open FIFO for Path:%s in write only mode", COMMAND_FIFO_PATH);

        status = CloudloggerClient_openFifo(COMMAND_FIFO_PATH, CLOUD_LOGGER_CLIENT_FILE_MODE_WRITE_ONLY, &fifoFD);
        if ((CLOUD_LOGGER_CLIENT_STATUS_SUCCESS != status) || (CLOUD_LOGGER_CLIENT_INVALID_FD == fifoFD))
        {
            CL_LOG_ERR_MSG("Failed to Open command FIFO, continue further as it will be retried later - while writing any data into fifo ");
            fifoFD = CLOUD_LOGGER_CLIENT_INVALID_FD;
        }
        g_cmdfifoFD = fifoFD;

        /* After the FIFO is opened the first activity is to send deviceID */
        CloudLoggingCheckAndLogDeviceId();

#ifdef CSDS_SUPPORT_ENABLED
        csds_status = CSDSC_RegisterUrl_Callback_Ex(CSDSC_SERVICE_TYPE_CLOUD_LOGGING,
                CloudLoggingCsdsCallback, (uint32_t *)&cb_handle);
        if (!SYSTEM_STATUS_IS_OK(csds_status))
        {
            CL_LOG_ERR_MSG("Failed in CSDSC_RegisterUrl_Callback_Ex CLOUD_LOGGING with csds_status:%X ",csds_status);
            status = CLOUD_LOGGER_CLIENT_STATUS_FAILED;
            break;
        }

        csds_status = CSDSC_RegisterUrl_Callback_Ex(CSDSC_SERVICE_TYPE_SESSION_GUARD,
                CloudLoggingCsdsCallback, (uint32_t *)&cb_handle);
        if (!SYSTEM_STATUS_IS_OK(csds_status))
        {
            CL_LOG_ERR_MSG("Failed in CSDSC_RegisterUrl_Callback_Ex SESSION_GUARD with csds_status:%X ",csds_status);
            status = CLOUD_LOGGER_CLIENT_STATUS_FAILED;
            break;
        }
#endif /* CSDS_SUPPORT_ENABLED */

        /* Init the MemMan Module. If already initialized, MEMMan init() will still return OK */
        system_status = MEMMAN_API_Init();
        if (!SYSTEM_STATUS_IS_OK( system_status))
        {
            CL_LOG_ERR_MSG("Failed in MEMMAN_API_Init with status:0x%x",system_status);
            status = CLOUD_LOGGER_CLIENT_STATUS_FAILED;
            break;
        }

        /* Create Memory Pool */
        system_status = MEMMAN_API_MemoryPoolCreateP(&f_cloud_logging_sys_pool_handle,
                                                CLOUD_LOGGING_MEM_POOL_NAME,
                                                CLOUD_LOGGING_MEM_POOL_FLAG,
                                                NULL,
                                                (size_t) CLOUD_LOGGING_MEM_POOL_SIZE,
                                                MEMMAN_API_MEMORY_POOL_NO_CHUNK,
                                                0U);
        if (!SYSTEM_STATUS_IS_OK( system_status))
        {
            f_cloud_logging_sys_pool_handle = NULL;
            CL_LOG_ERR_MSG("Failed in MEMMAN_API_MemoryPoolCreateP with status:0x%x",system_status);
            status = CLOUD_LOGGER_CLIENT_STATUS_FAILED;
            break;
        }

        /* Create a Context for JSON handling */
        system_status = SYSTEMUTIL_CTX_ContextCreate(&f_cloud_logging_ctx,
                                                    ClougloggerClient_Malloc,
                                                    CloudloggerClient_Free,
                                                    CloudloggerClient_CtxInfo,
                                                    CloudloggerClient_CtxError);
        if (!SYSTEM_STATUS_IS_OK( system_status))
        {
            f_cloud_logging_ctx = NULL;
            CL_LOG_ERR_MSG("Failed in SYSTEMUTIL_CTX_ContextCreate with status:0x%x",system_status);
            status = CLOUD_LOGGER_CLIENT_STATUS_FAILED;
            break;
        }

        /* Register with NWM to get the connection status updates */
        nwm_handler.callback = CloudLoggingConnectivityStatusCallback;
        nwm_handler.notify_retry_status = FALSE;
        memset_s(nwm_handler.client_name, sizeof(nwm_handler.client_name),
                '\0', sizeof(nwm_handler.client_name));
        safec_status = strncpy_s(nwm_handler.client_name, sizeof(nwm_handler.client_name),
                                  CLOUD_LOGGING_CLIENT_NAME,
                                  strnlen_s(CLOUD_LOGGING_CLIENT_NAME,
                                   (size_t)(VWS_NWM_CLIENT_NAME_MAX_SIZE - 1)));
        if(safec_status != EOK)
        {
            /* Just Log error that we are not able to copy the client name to handler */
            CL_LOG_ERR_MSG(" strncpy_s failed for client_name with safec_error: 0x%x",
                            safec_status);
        }
        system_status = VWS_NWM_RegisterConnectionStatusHandler(nwm_handler);
        if (!SYSTEM_STATUS_IS_OK( system_status))
        {
            CL_LOG_ERR_MSG("Failed in VWS_NWM_RegisterConnectionStatusHandler with system_status:0x%x",system_status);
            status = CLOUD_LOGGER_CLIENT_STATUS_FAILED;
            break;
        }

        status = CloudLoggerClient_ControlConfigFDMonitorInit();
        if (status == CLOUD_LOGGER_CLIENT_STATUS_FAILED)
        {
            CL_LOG_ERR_MSG("Failed in CloudLoggerClient_ControlConfigFDMonitorInit with status:0x%x",status);
            break;
        }

        status = CLOUD_LOGGER_CLIENT_STATUS_SUCCESS;
   }while (0);
    CL_LOG_DBG_MSG("Exit status %d ",status);
    return status;
}

/* Initialize by creating a thread & setting priority and stack size */
static CL_Client_Status CloudLoggerClient_ControlConfigFDMonitorInit(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    CL_Client_Status retStatus = CLOUD_LOGGER_CLIENT_STATUS_FAILED;

    do {
        /*Assign default stack size, as OSTaskCreate internally sets minimum stack size PTHREAD_STACK_MIN as 128 KB*/
        status = SYSTEMUTIL_THR_InitThreadParam(&f_cloud_logger_client_thread);

        if (status != SYSTEMUTIL_STATUS_OK)
        {
            CL_LOG_ERR_MSG("SYSTEMUTIL_THR_InitThreadParam failed status 0x%X", status);
            break;
        }

        status = SYSTEMUTIL_THR_SetPriority(&f_cloud_logger_client_thread, CLOUDLOGGER_CLIENT_THREAD_PRIORITY);
        if (status != SYSTEMUTIL_STATUS_OK)
        {
            CL_LOG_ERR_MSG("SYSTEMUTIL_THR_InitThreadParam failed status 0x%X", status);
            break;
        }
        /* Create the Thread */
        status = SYSTEMUTIL_THR_Create(&f_cloud_logger_client_thread,
                                        ("CLOUDLOGGER_CLIENT"),
                                        CloudloggerClient_FDMonitorTask,
                                        NULL,
                                        f_cloud_logging_ctx);
        if (status != SYSTEMUTIL_STATUS_OK)
        {
            CL_LOG_ERR_MSG("SYSTEMUTIL_THR_Create failed status 0x%X", status);
            break;
        }

        CL_LOG_DBG_MSG("CloudloggerClient_FDMonitorTask Thread created");
        retStatus = CLOUD_LOGGER_CLIENT_STATUS_SUCCESS;

    }while (0);

    return retStatus;
}

/* Thread which monitors the control config file using inotify */
static void* CloudloggerClient_FDMonitorTask(void* param)
{
    int fd = -1, wd = -1;
    char buffer[INOTIFY_BUF_LEN] = {0};
    ssize_t  sz = 0;

    CL_LOG_DBG_MSG("Inside CloudloggerClient_FDMonitorTask");
    CloudloggerClient_read_cfg();
    /* During bootup, read the contents of files if its available */
    CloudloggerClient_parse_ctrl_cfg();

    /* During bootup, read the persisted emm details and cache it */
    CloudloggerClient_parse_emm_diag_file();

    /* Create an inotify instance */
    fd = inotify_init();
    if (fd < 0)
    {
        CL_LOG_ERR_MSG("inotify_init failed with fd:%d", fd);
        return NULL;
    }

    do
    {
        /* Add file to be monitored, try in delayed loop until the file gets created.by cloudlogger process */
        wd = inotify_add_watch(fd, (const char*)f_cloud_logger_ctrl_cfg_path, IN_CLOSE_WRITE |IN_CREATE);
        if (wd < 0)
        {
            CL_LOG_ERR_MSG("inotify_add_watch failed with wd:%d", wd);
            sleep(5);
            continue;
        }
        CL_LOG_DBG_MSG("success creating fds %d %d\n", fd, wd);
        break;
    } while (true);

    /* In an infinite loop, block and read data from fd which gets the inotify events */
    while(true)
    {
        sz = read(fd, &buffer, (size_t)INOTIFY_BUF_LEN);
        if (sz < 0)
        {
            CL_LOG_ERR_MSG("read from inotify fd:%d failed with size:%ld", fd, sz);
            continue;
        }
        CL_LOG_DBG_MSG("read from fd of data size:%ld",sz);

        CloudloggerClient_parse_inotify_data(buffer, sz);
    }
}

/* parse the inotify event data & looks for specific file events */
static void CloudloggerClient_parse_inotify_data(const char* buf, ssize_t sz)
{
    uint32_t i = 0;
    BOOLEAN                 is_ctrl_cfg_modified = false;


    while (i < sz) {
        struct inotify_event* event = (struct inotify_event*)(buf + i);
        CL_LOG_DBG_MSG("0x%04x %02d %s\n", event->mask, event->len, event->name);

        if (event->mask & IN_CREATE) {
            CL_LOG_DBG_MSG("IN_CREATE event received");
            is_ctrl_cfg_modified = true;
        } else if (event->mask & IN_CLOSE_WRITE) {
            CL_LOG_DBG_MSG("IN_CLOSE_WRITE event received");
            is_ctrl_cfg_modified = true;
        }
        i += (uint32_t)INOTIFY_EVENT_SIZE + event->len;
    }

    if (is_ctrl_cfg_modified )
    {
        CloudloggerClient_parse_ctrl_cfg();
    }
}

/* Reads the cloudlogger.json config file to derive the control config file path for inotify watch */
static void CloudloggerClient_read_cfg(void)
{
    int32_t filedes = -1;
    ssize_t bytes = 0;
    char *file_data = NULL;
    struct stat file_stat = {0};
    SYSTEMUTIL_JSON_Item    cloud_cfg_params = NULL;
    SYSTEMUTIL_JSON_Item    json_obj = NULL;
    const char *log_root = NULL;

    do
    {
        /* By Default assign this path, if cloudlogger.json file has some problem. */
        snprintf((char*)f_cloud_logger_ctrl_cfg_path, (size_t)CLOUDLOGGER_FILE_PATH_MAX, "/tmp/cloudlogger/config/control.json");

        snprintf((char*)f_cloud_logger_emm_diag_path, (size_t)CLOUDLOGGER_FILE_PATH_MAX, "/mnt/flash/cloudlogger/emm_diag.json");

        filedes = open(CLOUDLOGGER_CONFIG_FILE_PATH, O_RDONLY);
        if (filedes < 0)
        {
            CL_LOG_ERR_MSG("failed to open cloudlogger config file filedes:%d", filedes);
            break;
        }

        if (fstat(filedes, &file_stat) != 0)
        {
            CL_LOG_ERR_MSG("failed to stat cloudlogger config file");
            break;
        }

        CL_LOG_DBG_MSG("cloudlogger config file size is :%ld", file_stat.st_size);
        file_data = ClougloggerClient_Malloc((uint32_t)file_stat.st_size);

        if (file_data == NULL)
        {
            CL_LOG_ERR_MSG("failed to allocate memory of size:%ld for cloudlogger config file", file_stat.st_size);
            break;
        }

        bytes = read(filedes, file_data, (size_t)file_stat.st_size);
        CL_LOG_DBG_MSG("cloudlogger config file bytes read:%ld", bytes);
        if (bytes <= 0)
        {
            CL_LOG_ERR_MSG("failed to read cloudlogger config file");
            break;
        }

        cloud_cfg_params = SYSTEMUTIL_JSON_Parse(
                                    (const char *)file_data,
                                    f_cloud_logging_ctx);
        if (cloud_cfg_params == NULL)
        {
            CL_LOG_ERR_MSG("failed in SYSTEMUTIL_JSON_Parse for cloudlogger config file");
            break;
        }

        if (NULL == (json_obj = SYSTEMUTIL_JSON_Object_GetItem(cloud_cfg_params, KEY_CL_LOG_ROOT)))
        {
            CL_LOG_ERR_MSG("failed in SYSTEMUTIL_JSON_Object_GetItem LogRoot from cloudlogger config file");
            break;
        }

        log_root = SYSTEMUTIL_JSON_Item_GetString(json_obj);
        if (log_root == NULL)
        {
            CL_LOG_ERR_MSG("failed in SYSTEMUTIL_JSON_Item_GetString LogRoot from cloudlogger config file");
            break;
        }

        CL_LOG_DBG_MSG("cloudlogger config json parsed LogRoot:%s", log_root);
        snprintf((char*)f_cloud_logger_ctrl_cfg_path, (size_t)CLOUDLOGGER_FILE_PATH_MAX, "%s/config/control.json", log_root);

        if (NULL == (json_obj = SYSTEMUTIL_JSON_Object_GetItem(cloud_cfg_params, KEY_CL_FLASH_ROOT)))
        {
            CL_LOG_ERR_MSG("failed in SYSTEMUTIL_JSON_Object_GetItem LogRoot from cloudlogger config file");
            break;
        }

        log_root = SYSTEMUTIL_JSON_Item_GetString(json_obj);
        if (log_root == NULL)
        {
            CL_LOG_ERR_MSG("failed in SYSTEMUTIL_JSON_Item_GetString FlashRoot from cloudlogger config file");
            break;
        }

        CL_LOG_DBG_MSG("cloudlogger config json parsed FlashRoot:%s", log_root);
        snprintf((char*)f_cloud_logger_emm_diag_path, (size_t)CLOUDLOGGER_FILE_PATH_MAX, "%s/emm_diag.json", log_root);
    } while (0);

    if (file_data != NULL)
    {
        CloudloggerClient_Free(file_data);
        file_data = NULL;
    }

    if (cloud_cfg_params != NULL)
    {
        SYSTEMUTIL_JSON_Item_Delete(cloud_cfg_params);
        cloud_cfg_params = NULL;
    }
    CL_LOG_DBG_MSG("exit with cloud_logger_ctrl_cfg_path:%s", f_cloud_logger_ctrl_cfg_path);
    CL_LOG_DBG_MSG("exit with cloud_logger_emm_diag_path:%s", f_cloud_logger_emm_diag_path);
}

/* parse the control config file on receiving specific inotify events */
static void CloudloggerClient_parse_ctrl_cfg(void)
{
    int32_t filedes = -1;
    ssize_t bytes = 0;
    char *file_data = NULL;
    struct stat file_stat = {0};
    SYSTEMUTIL_JSON_Item    ctrl_cfg_params = NULL;
    SYSTEMUTIL_JSON_Item    json_obj = NULL;

    CL_LOG_DBG_MSG("entry with logging_enabled:%d", f_cloud_logging_enabled);

    do
    {
        filedes = open((const char*)f_cloud_logger_ctrl_cfg_path, O_RDONLY);
        if (filedes <= 0)
        {
            CL_LOG_ERR_MSG("failed to open control config file filedes:%d", filedes);
            break;
        }

        if (fstat(filedes, &file_stat) != 0)
        {
            CL_LOG_ERR_MSG("failed to stat control config file");
            break;
        }

        CL_LOG_DBG_MSG("control config file size is :%ld", file_stat.st_size);
        file_data = ClougloggerClient_Malloc((uint32_t)file_stat.st_size);

        if (file_data == NULL)
        {
            CL_LOG_ERR_MSG("failed to allocate memory of size:%ld for control config file", file_stat.st_size);
            break;
        }

        bytes = read(filedes, file_data, (size_t)file_stat.st_size);
        CL_LOG_DBG_MSG("control config file bytes read:%ld", bytes);
        if (bytes <= 0)
        {
            CL_LOG_ERR_MSG("failed to read control config file");
            break;
        }

        ctrl_cfg_params = SYSTEMUTIL_JSON_Parse(
                                    (const char *)file_data,
                                    f_cloud_logging_ctx);
        if (ctrl_cfg_params == NULL)
        {
            CL_LOG_ERR_MSG("failed in SYSTEMUTIL_JSON_Parse for control config file");
            break;
        }

        if (NULL == (json_obj = SYSTEMUTIL_JSON_Object_GetItem(ctrl_cfg_params, KEY_CL_EMM_LOGGING_ENABLED)))
        {
            CL_LOG_ERR_MSG("failed in SYSTEMUTIL_JSON_Object_GetItem LoggingEnabled from control config file");
            break;
        }
        f_cloud_logging_enabled = SYSTEMUTIL_JSON_Item_GetBool(json_obj);
        CL_LOG_DBG_MSG("control config file json parsed logging_enabled:%d", f_cloud_logging_enabled);
    } while (0);

    if (file_data != NULL)
    {
        CloudloggerClient_Free(file_data);
        file_data = NULL;
    }

    if (ctrl_cfg_params != NULL)
    {
        SYSTEMUTIL_JSON_Item_Delete(ctrl_cfg_params);
        ctrl_cfg_params = NULL;
    }
    CL_LOG_DBG_MSG("exit with logging_enabled:%d", f_cloud_logging_enabled);
    CL_LOG_DBG_MSG("last emm diag is_valid:%d time_stamp:%ld ", f_cloud_logger_last_emm_details.is_valid, f_cloud_logger_last_emm_details.time_stamp);

}

/******************************************************************************
*  Function Name : CloudloggerClient_destroy
*****************************************************************************/
/*!
*  @brief    This function destroy all the resources created by client module
*  @param:   None
*  @return   None
******************************************************************************/
void CloudloggerClient_destroy(void)
{

    if(CLOUD_LOGGER_CLIENT_STATUS_FAILED == CloudloggerClient_fifoDestroy(COMMAND_FIFO_PATH))
    {
        CL_LOG_ERR_MSG("Failed to destroy FIFO for Path:%s:",COMMAND_FIFO_PATH);
    }

}

/******************************************************************************
*  Function Name : CloudloggerClient_get_system_info
*****************************************************************************/
/*!
*  @brief    This utility funtion is invoked by the callback function of
*            process crash handlers. This function  shall log the memory info,
*            box uptime and last set of keys pressed.
*  @param[_in_] char* serviceName : Name of the UI process
*               meminfo : true- if meminfo needs to be dumped
*               last_key_pressed:: true- if last set of keys pressed by user
*                                  needs to be dumped
*               notify_CL_logController:true- if logs controller needs to be notified
*                                      for pushing logs to cloud
*  @return    None
******************************************************************************/
void CloudloggerClient_get_system_info(char* process_name,bool meminfo,bool last_key_pressed, bool notify_CL_logController)
{
    char logController_process_name[PROCESS_NAME_LENGTH]= "";

    /* Report the deviceID */
    CloudLoggingCheckAndLogDeviceId();

    if(process_name != NULL)
    {
        CL_LOG_DBG_MSG(" PlatformGetCrashInfo service stopped [%s] \n",process_name);
    }
    if(true == meminfo)
    {
        Log_uptime_and_meminfo();
    }
    if(true == notify_CL_logController)
    {
        Map_logController_process_name(process_name,logController_process_name);
        CloudloggerClient_notify_logController(logController_process_name,TRIGGER_REASON_CRASH,
                                               NULL, (size_t)0);
    }
}

static void CloudLoggingCheckAndLogDeviceId()
{
    SYSTEM_STATUS system_status = SYSTEM_STATUS_NOT_OK;
    CL_Client_Status status = CLOUD_LOGGER_CLIENT_STATUS_FAILED;
    UBYTE device_id[CA_STB_MAX_DATA_LENGTH] = {0};
    UBYTE fifo_buffer[CA_STB_MAX_DATA_LENGTH] = {0};
    int fifoFD = CLOUD_LOGGER_CLIENT_INVALID_FD;

    /* Keep track of if deviceid has been reported to cloud logger server */
    static bool s_is_device_id_reported = false;

    do {
        if (true == s_is_device_id_reported)
        {
           /* DeviceId is already reported. So no need to report again */
            CL_LOG_DBG_MSG("f_is_deviceid_reported is true and hence no need to report again");
            break;
        }
        /* Check if FIFO exists */
        if (CLOUD_LOGGER_CLIENT_INVALID_FD == g_cmdfifoFD)
        {
            /*Retry opening the COMMAND_FIFO_PATH FD again, whenever there is some data to be written to cloud logger */
            status = CloudloggerClient_openFifo(COMMAND_FIFO_PATH, CLOUD_LOGGER_CLIENT_FILE_MODE_WRITE_ONLY, &fifoFD);
            if ((CLOUD_LOGGER_CLIENT_STATUS_SUCCESS != status) || (CLOUD_LOGGER_CLIENT_INVALID_FD == fifoFD))
            {
                CL_LOG_ERR_MSG("Failed to Open Command FIFO during retry");
                break;
            }
            g_cmdfifoFD = fifoFD;

            CL_LOG_ERR_MSG("command fifo FD opened successfully during retry");
        }
        /* Get the Device ID */
        system_status = VWSS_UTIL_GetDeviceId(device_id);
        if (!SYSTEM_STATUS_IS_OK( system_status))
        {
            CL_LOG_ERR_MSG("Failed to get VWSS_UTIL_GetDeviceId status:0x%x",system_status);
            break;
        }
        /* Check if we got empty device Id
            There is chance to get empty device-id in mw/casm init scenarios */
        if ('\0' == device_id[0])
        {
            CL_LOG_ERR_MSG(" Got empty device Id from VWSS_UTIL_GetDeviceId");
            break;
        }
        CL_LOG_DBG_MSG(" device_id= %s\n", device_id);

        /* Form the command message [ACTION=DEVICE_ID;DATA=12345678]  */
        sprintf((char *)fifo_buffer, "%s%c%s%c%s%c%.*s\n",
                 KEY_CL_ACTION,KEY_VALUE_DELIMITTER, ACTION_VALUE_DEVICE_ID,
                 KEY_VALUE_PAIR_DELIMITTER,KEY_CL_DATA,KEY_VALUE_DELIMITTER,DEVICE_ID_MAX_LEN,device_id);

        CL_LOG_DBG_MSG("command fifobuffer_size[%d] message:[%s] fifo fd:%d\n", CA_STB_MAX_DATA_LENGTH, fifo_buffer, g_cmdfifoFD);

        /*Send message to FIFO*/
        status = CloudloggerClient_writeFifoData((char *)fifo_buffer, g_cmdfifoFD);
        if (CLOUD_LOGGER_CLIENT_STATUS_SUCCESS == status)
        {
            s_is_device_id_reported = true;
            CL_LOG_DBG_MSG(" s_is_device_id_reported is set to true");
        }
        else
        {
            CL_LOG_ERR_MSG("CloudloggerClient_writeFifoData Failed with status: 0x%x",status);
        }
    }while(0);
    return;
}


#ifdef CSDS_SUPPORT_ENABLED
static SYSTEM_STATUS CloudLoggingCsdsCallback(CSDSC_SERVICE_TYPE service_type, CSDS_SERVICE_JSON_DATA *cloud_logging_data)
{
    SYSTEM_STATUS  csds_status = CSDSC_STATUS_ERROR;
    CL_Client_Status cl_status = CLOUD_LOGGER_CLIENT_STATUS_FAILED;
    char *fifobuffer = NULL;
    size_t fifobuffer_size = 0;

    do {
        /* Report the deviceID */
        CloudLoggingCheckAndLogDeviceId();

        if (g_cmdfifoFD == CLOUD_LOGGER_CLIENT_INVALID_FD)
        {
            CL_LOG_ERR_MSG("Failed to Write Data to FIFO!!! Invalid FIFO FD");
            break;
        }

        if ((service_type != CSDSC_SERVICE_TYPE_SESSION_GUARD) &&
            (service_type != CSDSC_SERVICE_TYPE_CLOUD_LOGGING))
        {
            CL_LOG_ERR_MSG("Unexpected service type: %d , skip processing further",service_type);
            break;
        }

        if ((cloud_logging_data == NULL) ||
            (cloud_logging_data->service_json_data_size == 0) ||
            (cloud_logging_data->service_json_data == NULL))
        {
            CL_LOG_ERR_MSG("No valid data received from csds");
            break;
        }

        CL_LOG_DBG_MSG(" with service_type %d json_data_size %zd",service_type, cloud_logging_data->service_json_data_size);
        CL_LOG_DBG_MSG(" with json_data:%s ", cloud_logging_data->service_json_data);

        fifobuffer_size = (CSDS_CMD_ACTION_LENGTH + cloud_logging_data->service_json_data_size +1);
        fifobuffer = (char*) APIMalloc(fifobuffer_size);

        if (fifobuffer == NULL)
        {
            CL_LOG_ERR_MSG("memory allocation failed for size[%zd]",fifobuffer_size);
            break;
        }

        memset_s(fifobuffer, fifobuffer_size, '\0', fifobuffer_size);

        if (service_type == CSDSC_SERVICE_TYPE_CLOUD_LOGGING)
        {
            /* Form the command message for e.g. [ACTION=CSDS_CLOUDLOGGING;DATA={"LogPushToS3RetryInterval":600,"AwsRegion":"ap-south-1","AwsS3Bucket":"beinstblogs","LogControlConfig":"1,1,1,1,255,600","LogPushToS3RandomizationValue":0,"LogPushToS3Enabled":1,"AwsCognitoIdentityProviderId":"sg.narmada.ivpdth.in/oauth2","AwsCognitoIdentityPoolId":"ap-south-1:56a51c43-2434-4f44-bc12-de3b484783f8","endpoints":{"5":[""]}}]*/
            sprintf(fifobuffer, "%s%c%s%c%s%c%s\n", KEY_CL_ACTION,KEY_VALUE_DELIMITTER, ACTION_VALUE_CSDS_CLOUDLOGGING,
                            KEY_VALUE_PAIR_DELIMITTER,KEY_CL_DATA,KEY_VALUE_DELIMITTER,cloud_logging_data->service_json_data);
        }
        else if (service_type == CSDSC_SERVICE_TYPE_SESSION_GUARD)
        {
            /* Form the command message for e.g. [ACTION=CSDS_SESSIONGUARD;DATA={"requestTimeout":1000,"owmRetryTimeout":8000,"offlineMaxBackoffTime":20000,"holddownTime":12000,"owmTimeout":12000,"maximumHeadendConnectionDelay":1200,"endpoints":{"5":["https://sg.narmada.ivpdth.in:9443"]}}]*/
            sprintf(fifobuffer, "%s%c%s%c%s%c%s\n", KEY_CL_ACTION,KEY_VALUE_DELIMITTER, ACTION_VALUE_CSDS_SESSIONGUARD,
                            KEY_VALUE_PAIR_DELIMITTER,KEY_CL_DATA,KEY_VALUE_DELIMITTER,cloud_logging_data->service_json_data);
        }

        CL_LOG_DBG_MSG("fifobuffer command fifobuffer_size[%zd] message = [%s] fifo fd = %d\n", fifobuffer_size, fifobuffer, g_cmdfifoFD);

        /*Send message to FIFO*/
        cl_status = CloudloggerClient_writeFifoData(fifobuffer, g_cmdfifoFD);

        APIFree(fifobuffer);
        fifobuffer = NULL;

        if (CLOUD_LOGGER_CLIENT_STATUS_SUCCESS != cl_status)
        {
            CL_LOG_ERR_MSG("Failed to write csds info into FIFO");
            break;
        }

        csds_status = CSDSC_STATUS_OK;
    } while (0);
    return csds_status;
}
#endif /* CSDS_SUPPORT_ENABLED */
/******************************************************************************
*  Function Name : Map_logController_process_name
*****************************************************************************/
/*!
*  @brief    Internal mapper to map process name to cloud logger process names
*  @param:   [IN]process_name: process name
*            [OUT]cl_process_name: process name to be used for logging
*  @return    None
******************************************************************************/
static void Map_logController_process_name(char* process_name, char* cl_process_name)
{
    char *sub_string = NULL;

    if((NULL == process_name) || (NULL == cl_process_name))
    {
        CL_LOG_ERR_MSG(" Error Process name invalid \n");
        return;
    }
    if(EOK == strstr_s(
            process_name,
            strnlen_s(process_name, (size_t)PROCESS_NAME_LENGTH),
            "dctap",
            strnlen_s(DCTAP_PROCESS, (size_t)PROCESS_NAME_LENGTH),
            &sub_string) && (NULL != sub_string))
    {
        strcpy_s(cl_process_name, (rsize_t)PROCESS_NAME_LENGTH, DCTAP_PROCESS);
    }
    else if(EOK == strstr_s(
        process_name,
        strnlen_s(process_name,(size_t)PROCESS_NAME_LENGTH),
        "epgapp",
        strnlen_s(EPGAPP_PROCESS,(size_t)PROCESS_NAME_LENGTH),
        &sub_string) && (NULL != sub_string))
    {
        strcpy_s(cl_process_name, (rsize_t)PROCESS_NAME_LENGTH, EPGAPP_PROCESS);
    }
    else if(EOK == strstr_s(
        process_name,
        strnlen_s(process_name,(size_t)PROCESS_NAME_LENGTH),
        "MW",
        strnlen_s(MW_PROCESS,(size_t)PROCESS_NAME_LENGTH),
        &sub_string) && (NULL != sub_string))
    {
        strcpy_s(cl_process_name, (rsize_t)PROCESS_NAME_LENGTH, MW_PROCESS);
    }
    CL_LOG_DBG_MSG(" Process name %s: \n",cl_process_name);
}

/******************************************************************************
*  Function Name : Log_uptime_and_meminfo
*****************************************************************************/
/*!
*  @brief    To dump memory details and duration for which the STB is running
*            since last boot.
*  @param:   None
*  @return   None
******************************************************************************/
static void Log_uptime_and_meminfo(void)
{
    char filename[MEM_INFO_BUF_SIZE] = "";
    FILE *fp;
    size_t bytes_read = 0;
    char buffer[BACKTRACE_FRAMES_MAX_STRING_SIZE] = "";
    double uptime_seconds = 0;
    double idle_seconds = 0;
    int days = 0;
    int hours = 0;
    int minutes = 0;
    int cnt =0;

    /* Open the /proc/uptime file for reading */
    fp = fopen(PROC_BOX_UPTIME_PATH, "r");
    if (fp == NULL) {
        perror("fopen proc uptime");
    }
    /* Read the uptime and idle time from the file */
    fscanf(fp, "%lf %lf", &uptime_seconds, &idle_seconds);
    fclose(fp);

    /* Calculate the uptime in days, hours, and minutes */
    days = (int) uptime_seconds / (SECONDS_IN_A_DAY);
    hours = ((int) uptime_seconds % (SECONDS_IN_A_DAY)) / (SECONDS_IN_AN_HOUR);
    minutes = ((int) uptime_seconds % (SECONDS_IN_AN_HOUR)) / SECONDS_IN_A_MIN;

    bytes_read += (size_t)sprintf(buffer, "\nSystem has been up for %d day(s), %d hour(s), and %d minute(s)\n", days, hours, minutes);

    /* Memory details */
    fp = fopen(PROC_MEMINFO_PATH, "r");
    if (fp == NULL) {
        perror("fopen meminfo");
    }

    /* Read the first 5 lines of /proc/meminfo into buf */
    for (cnt = 0; cnt < 5; cnt++) {
        if(fgets(filename, MEM_INFO_BUF_SIZE, fp) != NULL) {
           bytes_read += (size_t) sprintf(buffer + bytes_read, "%s", filename);
        }
     }
    filename[0]= '\0';
    fclose(fp);

    CL_DUMP(("***cloud_logger_client.c  start***"));
    CL_DUMP(("%s",buffer));
    CL_DUMP(("***cloud_logger_client.c  end***"));

}

/******************************************************************************
*  Function Name : CloudloggerClient_notify_logController
*****************************************************************************/
/*!
*  @brief    This function is to notify log controller module to upload the logs
*            to cloud and the reson for upload.
*  @param:   [IN]:process name
*            [IN]:trigger reason
*  @return   None
******************************************************************************/
int CloudloggerClient_notify_logController(char* process_name,char* trigger_reason,
                                           char *payload, size_t payload_len)
{
    CL_Client_Status retStatus = CLOUD_LOGGER_CLIENT_STATUS_SUCCESS;
    char fifobuffer[FIFO_BUFF_SIZE] = "";
    int str_operation_ret_status = EOK;
    bool is_epg_process = false;
    bool is_trigger_reason_err_detect = false;

    /* Report the deviceID */
    CloudLoggingCheckAndLogDeviceId();

    is_epg_process = ERR_IS_OK(strcmp_s((const char *)process_name, (rsize_t)PROCESS_NAME_LENGTH,
                    EPGAPP_PROCESS, &str_operation_ret_status)) && (!str_operation_ret_status);

    is_trigger_reason_err_detect = ERR_IS_OK(strcmp_s((const char *)trigger_reason, (rsize_t)TRIGGER_REASON_NAME_LENGTH,
                        TRIGGER_REASON_ERROR_DETECTION, &str_operation_ret_status)) && (!str_operation_ret_status);

    if (is_epg_process && is_trigger_reason_err_detect && (payload_len > 0) && (payload != NULL))
    {
         CL_LOG_DBG_MSG("payload_len:%zu payload:%s", payload_len, payload);

        /* Form the command message like[ACTION=UPLOAD_LOG;PROCESS=epgapp;REASON=ERROR_DETECTION]; DATA="typicalscenario"]*/
        sprintf(fifobuffer, "%s%c%s%c%s%c%s%c%s%c%s%c%s%c%s\n", KEY_CL_ACTION,KEY_VALUE_DELIMITTER, ACTION_VALUE_UPLOAD_LOG,
                KEY_VALUE_PAIR_DELIMITTER,KEY_CL_PROCESS,KEY_VALUE_DELIMITTER,process_name,
                KEY_VALUE_PAIR_DELIMITTER,KEY_CL_REASON,KEY_VALUE_DELIMITTER,trigger_reason,
                KEY_VALUE_PAIR_DELIMITTER,KEY_CL_DATA,KEY_VALUE_DELIMITTER,payload);
    }
    else
    {
        /* Form the command message for e.g. [ACTION=UPLOAD_LOG;PROCESS=epgapp;REASON=CRASH]*/
        sprintf(fifobuffer, "%s%c%s%c%s%c%s%c%s%c%s\n", KEY_CL_ACTION,KEY_VALUE_DELIMITTER, ACTION_VALUE_UPLOAD_LOG,
                    KEY_VALUE_PAIR_DELIMITTER,KEY_CL_PROCESS,KEY_VALUE_DELIMITTER,process_name,
                    KEY_VALUE_PAIR_DELIMITTER,KEY_CL_REASON,KEY_VALUE_DELIMITTER,trigger_reason);
    }
    CL_LOG_DBG_MSG("fifobuffercommand message:[%s] fifo fd:%d\n", fifobuffer,g_cmdfifoFD);
    /*Send message to FIFO*/
    retStatus = CloudloggerClient_writeFifoData(fifobuffer, g_cmdfifoFD);
    if (CLOUD_LOGGER_CLIENT_STATUS_SUCCESS != retStatus)
    {
        CL_LOG_ERR_MSG("Failed to write to FIFO for process %s \n",process_name);
        retStatus = CLOUD_LOGGER_CLIENT_STATUS_FAILED;
    }

    return retStatus;
}

/*******************************************************************************
*  Function Name : CloudloggerClient_fifoCreate
*  @brief        : creates Named FIFOs for Cloud logger client Module
*
*  @param:       : IN: fifo name
*  @return       : CL_Client_Status
*
******************************************************************************/
CL_Client_Status CloudloggerClient_fifoCreate (char* fifoPath)
{
    CL_Client_Status retStatus = CLOUD_LOGGER_CLIENT_STATUS_FAILED;  // Return Status of FIFO Create
    int apiStatus = 0; //Status of Linux System API

    /* Check if path is valid */
    if (fifoPath == NULL)
    {
        CL_LOG_ERR_MSG("Failed to Create FIFO!!! Empty FIFO Path");
    }
    else
    {
        /* Create FIFO with permissions allowed only for users & its group for read & write */
        apiStatus = mkfifo(fifoPath, (S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP));
        if (0 != apiStatus)
        {
            CL_LOG_ERR_MSG("Failed to Create FIFO for Path:%s. Error=[%d]:%s",
                          fifoPath, errno, strerror(errno));
        }
        else
        {
            CL_LOG_DBG_MSG("Successfully Created FIFO for Path:%s", fifoPath);
            retStatus = CLOUD_LOGGER_CLIENT_STATUS_SUCCESS;
        }
    }

    return retStatus;
}

/******************************************************************************
*  Function Name : CloudloggerClient_fifoDestroy
*****************************************************************************/
/*!
*  @brief    destroys the FIFO associated with the given Path.
*  @param:   [IN]:fifoPath: fifo name
*  @return   CL_Client_Status
*             CLOUD_LOGGER_CLIENT_STATUS_SUCCESS on Success
*             CLOUD_LOGGER_CLIENT_STATUS_FAILED on Failure
 ******************************************************************************/
CL_Client_Status CloudloggerClient_fifoDestroy (char* fifoPath)
{
    CL_Client_Status retStatus = CLOUD_LOGGER_CLIENT_STATUS_FAILED;  // Return Status of FIFO Destroy
    int apiStatus = 0; //Status of Linux System API

    /* Check if path is valid */
    if (fifoPath == NULL)
    {
        CL_LOG_ERR_MSG("Failed to Destroy FIFO!!! Empty FIFO Path");
    }
    else
    {
        apiStatus = unlink(fifoPath);
        if (0 != apiStatus)
        {
            CL_LOG_ERR_MSG("Failed to Destroy FIFO for Path:%s. Error=[%d]:%s",
                          fifoPath, errno, strerror(errno));
        }
        else
        {
            CL_LOG_DBG_MSG("Successfully Destroyed FIFO for Path:%s.", fifoPath);
            retStatus = CLOUD_LOGGER_CLIENT_STATUS_SUCCESS;
        }
    }
    return retStatus;
}

/******************************************************************************
 * @brief openFifo - Opens FIFO for the given Named Path.
 * @param path - FIFO Named Path
 * @param mode - Mode for opening Named FIFO
 * @param fifoFD - FD of FIFO, If FIFO Open is Success
 * @return CLOUD_LOGGER_CLIENT_STATUS_SUCCESS - If FIFO Open is Success,
 *         CLOUD_LOGGER_CLIENT_STATUS_FAILED - If FIFO Open Fails.
 ******************************************************************************/
CL_Client_Status CloudloggerClient_openFifo(char* fifoPath,
                                            CL_Client_FileMode mode, int *fifoFD)
{
    CL_Client_Status retStatus = CLOUD_LOGGER_CLIENT_STATUS_FAILED;  // Return Status of FIFO Open
    int flags = 0;

    /* Check if fifoPath is valid */
    if ((fifoPath == NULL) || (fifoFD == NULL))
    {
        CL_LOG_ERR_MSG("Failed to open FIFO!!! Invalid FIFO Path/fifoFD");
    }
    else
    {
        if(CLOUD_LOGGER_CLIENT_FILE_MODE_WRITE_ONLY == mode)
        {
            flags = O_WRONLY | O_NONBLOCK;
        }
        else if (CLOUD_LOGGER_CLIENT_FILE_MODE_READ_ONLY == mode)
        {
            flags = O_RDONLY | O_NONBLOCK;
        }

        *fifoFD = open(fifoPath, flags);
        /* Check if FIFO Open is Success */
        if (CLOUD_LOGGER_CLIENT_INVALID_FD == *fifoFD)
        {
            CL_LOG_ERR_MSG("Failed to Open FiFo:%s in Mode:%d, ErrorNo:%d[%s]",
                            fifoPath, mode, errno, strerror(errno));
        }
        else
        {
            retStatus = CLOUD_LOGGER_CLIENT_STATUS_SUCCESS;
            CL_LOG_DBG_MSG("Successfully Opened FiFo:%s in Mode:%d.", fifoPath, mode);
        }
    }
    return retStatus;
}

/**************************************************************************
* Function name:CloudloggerClient_closeFifo
* @brief closeFifo - Closes FIFO for the given Named Path.
* @param fifoFD - FD of FIFO to be closed
* @return CLOUD_LOGGER_CLIENT_STATUS_SUCCESS - If FIFO Close is Success,
*         CLOUD_LOGGER_CLIENT_STATUS_FAILED - If FIFO Close Fails.
 **************************************************************************/
CL_Client_Status CloudloggerClient_closeFifo(int fifoFD)
{
    CL_Client_Status retStatus = CLOUD_LOGGER_CLIENT_STATUS_FAILED;  // Return Status of FIFO Close
    int apiStatus = 0; // Status of Linux System API

    /* Check if Fifo FD is valid */
    if (CLOUD_LOGGER_CLIENT_INVALID_FD == fifoFD)
    {
        CL_LOG_ERR_MSG("Failed to Close FIFO!!! Invalid FIFO");
    }
    else
    {
        apiStatus = close(fifoFD);
        /* Check if FIFO Close is Success */
        if (0 != apiStatus)
        {
            CL_LOG_ERR_MSG("Failed to Close FiFo:%d, ErrorNo:%d[%s]",
                            fifoFD, errno, strerror(errno));
        }
        else
        {
            fifoFD = CLOUD_LOGGER_CLIENT_INVALID_FD;
            retStatus = CLOUD_LOGGER_CLIENT_STATUS_SUCCESS;
            CL_LOG_DBG_MSG("Successfully Closed FiFo:%d.", fifoFD);
        }
    }

    return retStatus;
}

/*****************************************************************************
 * @brief writeFifoData - Writes Data to Named FIFO.
 * @param fifoFD - FD of FIFO File
 * @param data - Data to be written to FIFO File
 * @return CLOUD_LOGGER_CLIENT_STATUS_SUCCESS - If FIFO Data Write is Success,
 *         CLOUD_LOGGER_CLIENT_STATUS_FAILED - If FIFO Data Write Fails.
 *****************************************************************************/
CL_Client_Status CloudloggerClient_writeFifoData(char* data, int fifoFD)
{
    CL_Client_Status retStatus = CLOUD_LOGGER_CLIENT_STATUS_FAILED;  // Return Status of FIFO Write
    ssize_t bytesWritten = 0; // Number of Bytes Successfully Written
    size_t dataSize = 0; // Add 1 extra for '\0' char

    do {
        /* Validate FIFO FD */
        if (CLOUD_LOGGER_CLIENT_INVALID_FD == fifoFD)
        {
            CL_LOG_ERR_MSG("Failed to Write Data to FIFO!!! Invalid FIFO FD");
            break;
        }

        /* Validate FIFO Data */
        if (data == NULL)
        {
            CL_LOG_ERR_MSG("Failed to Write Data to FIFO!!! Invalid Data !!!");
            break;
        }
        dataSize = strnlen_s(data,(size_t)FIFO_BUFF_SIZE);
        /* Validate Data Size */
        if ((0 == dataSize) || (PIPE_BUF < dataSize))
        {
            CL_LOG_ERR_MSG("Failed to Write Data to FIFO!!! Invalid Data Size:%lu", dataSize);
            break;
        }
        CL_LOG_DBG_MSG("Write Data to FIFO!!! FIFO FD %d \n",fifoFD);
        bytesWritten = write (fifoFD, data, dataSize);
        /* Validate FIFO Write */
        if ((0 > bytesWritten) || (dataSize != (size_t)bytesWritten))
        {
            CL_LOG_ERR_MSG("Failed to Write Data to FIFO!!! BytesWritten=[%zd] ErrorNo:%d[%s]",
                          bytesWritten, errno, strerror(errno));
            break;
        }

        CL_LOG_DBG_MSG("Successfully Written [%lu] Bytes of Data to FIFO=[%d]!!!",
                        dataSize, fifoFD);
        retStatus = CLOUD_LOGGER_CLIENT_STATUS_SUCCESS;
    } while (0);

    return retStatus;
}

/*****************************************************************************
 * @brief CloudloggerClient_readFifoData - CloudloggerClient_readFifoData
 * @param fifoFD - FD of FIFO File
 * @param data - Data buffer FIFO File
 * @param bytes_read - Bytes read
 * @return CLOUD_LOGGER_CLIENT_STATUS_SUCCESS - If FIFO Data Write is Success,
 *         CLOUD_LOGGER_CLIENT_STATUS_FAILED - If FIFO Data Write Fails.
 *****************************************************************************/
bool CloudloggerClient_readFifoData(int fifoFD,char* readBuf,
                                                    int* bytes_read)
{
    ssize_t respEventReadLen = 0; // Number of Bytes Successfully read
    bool isResponseRecvd =  false;
    char character_read;

    /* Validate FIFO FD */
    if (CLOUD_LOGGER_CLIENT_INVALID_FD == fifoFD)
    {
        CL_LOG_ERR_MSG("Failed to Write Data to FIFO!!! Invalid FIFO FD");
        return isResponseRecvd;
    }

    /* Validate FIFO Data */
    if (readBuf == NULL)
    {
        CL_LOG_ERR_MSG("Failed to read Data !!! Invalid mem !!!");
        return isResponseRecvd;;
    }

    do
    {
        respEventReadLen = read(fifoFD, &character_read, sizeof(character_read));
        if ((respEventReadLen == -1) && (errno != EAGAIN))
        {
            CL_LOG_ERR_MSG("Error in reading Response. Errno: %d %s",
                       errno, strerror(errno));
            isResponseRecvd = false;
            break;
        }
        /* If the nonblocking read() found no events to read, then
          it returns -1 with errno set to EAGAIN. In that case,
          we exit the loop. */
        if (respEventReadLen <= 0)
        {
            CL_LOG_DBG_MSG("Error:No data in pipe to read len<= 0");
            isResponseRecvd = false;
            break;
        }
        if (character_read == '\n')
        {
            /*
            ** Found newline character, process the data in buffer
            ** Null-terminate the buffer and
            ** reset respEventReadLen for next line
            */
            readBuf[respEventReadLen] = '\0';
        }
        else
        {
            /* Append the character to the buffer*/
            readBuf[respEventReadLen] = character_read;
            respEventReadLen++;
        }
    }while(character_read != '\n');

    if (respEventReadLen <= 0)
    {
        CL_LOG_DBG_MSG("Error:No data in pipe to read len<= 0");
        isResponseRecvd = false;
    }
    else
    {
        isResponseRecvd = true;
        *(bytes_read) = (int) respEventReadLen;
        CL_LOG_DBG_MSG("Successfully read [%zd] Bytes of Data drom FIFO=[%d]!!!",
                        respEventReadLen, fifoFD);
    }

    CL_LOG_DBG_MSG("Exit response received=[%d]!!!",isResponseRecvd);
    return isResponseRecvd;
}

/*****************************************************************************
 * @brief CloudloggerClient_persist_logs -Send log controller comand to persist log
 * @param None
 * @return CLOUD_LOGGER_CLIENT_STATUS_SUCCESS - if log backup completed
 *         CLOUD_LOGGER_CLIENT_STATUS_FAILED - If backup fails.
 *****************************************************************************/
int CloudloggerClient_persist_logs(void)
{
    int respFD = CLOUD_LOGGER_CLIENT_INVALID_FD;
    CL_Client_Status retStatus = CLOUD_LOGGER_CLIENT_STATUS_SUCCESS;
    char readBuf[PIPE_BUF] = "";
    bool isResponseRecvd = true;
    int respEventReadLen = 0;
    int response_len = 0;
    int str_cmp_result = 0;
    char fifobuffer[FIFO_BUFF_SIZE] = "";

    CL_LOG_DBG_MSG("CloudloggerClient_persist_logs Entry");

    /* Report the deviceID */
    CloudLoggingCheckAndLogDeviceId();

    if(g_cmdfifoFD == CLOUD_LOGGER_CLIENT_INVALID_FD)
    {
        CL_LOG_ERR_MSG("Invalid Command FIFO FD ");
        retStatus = CLOUD_LOGGER_CLIENT_STATUS_FAILED;
        return retStatus;
    }

    /* Form the command message for e.g. [ACTION=BACKUP_LOG;PROCESS=MW;REASON=CRASH]*/
    sprintf(fifobuffer, "%s%c%s%c%s%c%s%c%s%c%s\n", KEY_CL_ACTION,KEY_VALUE_DELIMITTER, ACTION_VALUE_BACKUP_LOG,
                    KEY_VALUE_PAIR_DELIMITTER,KEY_CL_PROCESS,KEY_VALUE_DELIMITTER,MW_PROCESS,
                    KEY_VALUE_PAIR_DELIMITTER,KEY_CL_REASON,KEY_VALUE_DELIMITTER,TRIGGER_REASON_CRASH);
    CL_LOG_DBG_MSG("Successfully Opened FIFO for Sending Command fd %d msg: %s\n",g_cmdfifoFD,fifobuffer);
    retStatus = CloudloggerClient_writeFifoData(fifobuffer, g_cmdfifoFD);
    /* Validate FIFO Write */
    if (CLOUD_LOGGER_CLIENT_STATUS_SUCCESS != retStatus)
    {
        CL_LOG_ERR_MSG("Failed to write command :%s", ACTION_VALUE_BACKUP_LOG);
        return retStatus;
    }
    else
    {
        CL_LOG_DBG_MSG("Successfully Written data [%s] FIFO=[%d]!!!", ACTION_VALUE_BACKUP_LOG, g_cmdfifoFD);
        if(g_respfifoFD == CLOUD_LOGGER_CLIENT_INVALID_FD)
        {
            retStatus = CloudloggerClient_openFifo(RESPONSE_FIFO_PATH, CLOUD_LOGGER_CLIENT_FILE_MODE_READ_ONLY, &respFD);
            if ((CLOUD_LOGGER_CLIENT_STATUS_SUCCESS != retStatus) || (CLOUD_LOGGER_CLIENT_INVALID_FD == respFD))
            {
                CL_LOG_ERR_MSG("Failed to Open Response FIFO ");
                retStatus = CLOUD_LOGGER_CLIENT_STATUS_FAILED;
                return retStatus;
            }
            g_respfifoFD = respFD;
        }
        CL_LOG_DBG_MSG("Successfully Opened FIFO for Reading Response");
        while (isResponseRecvd)
        {
            isResponseRecvd = CloudloggerClient_readFifoData(g_respfifoFD,readBuf,&respEventReadLen);
            if(true == isResponseRecvd)
            {
                CL_LOG_DBG_MSG("Successfully Received Response of Length:%d", respEventReadLen);
                response_len = (int) strnlen_s(BACKUP_RESPONSE, (size_t)FIFO_BUFF_SIZE);
                strcmp_s((const char*)readBuf,(rsize_t)response_len,BACKUP_RESPONSE,&str_cmp_result);
                if (0 != str_cmp_result)
                {
                    CL_LOG_ERR_MSG("Error:Invalid Response Received:%s", readBuf);
                }
                else
                {
                    CL_LOG_DBG_MSG("Valid Response Received:%s", readBuf);
                    isResponseRecvd = false;
                    retStatus = CLOUD_LOGGER_CLIENT_STATUS_SUCCESS;
                    break;
                }
            }
        }
    }
    CL_LOG_DBG_MSG("Successfully Backed up the logs");
    return retStatus;
}

static void CloudLoggingConnectivityStatusCallback(VWS_NWM_CONN_STATUS nwm_status, VWS_NWM_CONN_ERROR_INFO * error_code)
{
    CL_Client_Status status = CLOUD_LOGGER_CLIENT_STATUS_FAILED;
    UBYTE fifo_buffer[NWM_STATUS_MSG_MAX_SIZE] = {0};

    /* Report the deviceID */
    CloudLoggingCheckAndLogDeviceId();

    /* Report the connectivity status after validating the FIFO fd */
    if (CLOUD_LOGGER_CLIENT_INVALID_FD != g_cmdfifoFD)
    {
       /* Report nwm_status. Reporting of error_code is reserved for future */
       /* Form the command message [ACTION=NWM_STATUS;DATA=1]  */
        sprintf((char *)fifo_buffer, "%s%c%s%c%s%c%d\n",
                 KEY_CL_ACTION,KEY_VALUE_DELIMITTER, ACTION_VALUE_NWM_STATUS,
                 KEY_VALUE_PAIR_DELIMITTER,KEY_CL_DATA,KEY_VALUE_DELIMITTER,nwm_status);

        CL_LOG_DBG_MSG("nwm_status:%u command fifobuffer_size:%d message:[%s] fifo_fd:%d\n",
                nwm_status,NWM_STATUS_MSG_MAX_SIZE, fifo_buffer, g_cmdfifoFD);

        /*Send message to FIFO*/
        status = CloudloggerClient_writeFifoData( (char *)fifo_buffer, g_cmdfifoFD);
        if (CLOUD_LOGGER_CLIENT_STATUS_SUCCESS != status)
        {
            CL_LOG_ERR_MSG(" CloudloggerClient_writeFifoData() Failed with status:0x%x", status);
        }
    }
    CL_LOG_DBG_MSG("EXIT with status:0x%x", status);
    return;
}

static void CloudLoggingParseLogControlEMMPayload(CLOUD_LOGGING_EMM_LOG_CONTROL_PARAMS  *log_ctrl_params,
                                                  UBYTE *payload, UBYTE payload_len,
                                                  size_t *offset)
{
    size_t payload_offset = *(offset);
    UBYTE actual_payload_len = (UBYTE)(payload_len + 2); /* Add the action type and payload length fields also as payload ptr points from begining */
    do
    {
        CL_LOG_INFO_MSG(" entry with payload_offset:%d payload_len:%d",payload_offset, payload_len);
        log_ctrl_params->fields_updated |= CLOUD_LOGGING_CONTROL_TIME_TO_LIVE;
        /* Next Four Bytes of Data are time to Live  */
        CL_PAYLOAD_COPY(&(log_ctrl_params->time_to_live), sizeof(log_ctrl_params->time_to_live),
                   (payload + payload_offset),sizeof(uint32_t),
                    payload_offset);
        APPBASE_ChangeEndianLong(&(log_ctrl_params->time_to_live), sizeof (uint32_t));

        log_ctrl_params->fields_updated |= CLOUD_LOGGING_CONTROL_LOGGING_ENABLED;
        /* Next Byte is logging enabled */
        CL_PAYLOAD_COPY(&(log_ctrl_params->logging_enabled), sizeof (log_ctrl_params->logging_enabled),
                   (payload + payload_offset),sizeof(UBYTE),
                   payload_offset);

        /* Fields below are optional, parse only if its available */

        if((payload_offset + sizeof(UBYTE)) > actual_payload_len)
        {
            CL_LOG_WRN_MSG("Failed in payload_len check for periodic_log_push_enabled payload_offset:%d payload_len:%d",payload_offset, actual_payload_len);
            break;
        }
        log_ctrl_params->fields_updated |= CLOUD_LOGGING_CONTROL_PERIODIC_LOG_PUSH_ENABLED;

        /* Next Byte is periodic log push enabled */
        CL_PAYLOAD_COPY(&(log_ctrl_params->periodic_log_push_enabled), sizeof (log_ctrl_params->periodic_log_push_enabled),
                   (payload + payload_offset),sizeof(UBYTE),
                   payload_offset);

        if((payload_offset + sizeof(uint32_t)) > actual_payload_len)
        {
            CL_LOG_WRN_MSG("Failed in payload_len check for periodic_log_push_interval payload_offset:%d payload_len:%d",payload_offset, actual_payload_len);
            break;
        }
        log_ctrl_params->fields_updated |= CLOUD_LOGGING_CONTROL_PERIODIC_LOG_PUSH_INTERVAL;

        /* Next Four Bytes of Data are periodic log push interval  */
        CL_PAYLOAD_COPY(&(log_ctrl_params->periodic_log_push_interval), sizeof(log_ctrl_params->periodic_log_push_interval),
                   (payload + payload_offset),sizeof(uint32_t),
                    payload_offset);
        APPBASE_ChangeEndianLong(&(log_ctrl_params->periodic_log_push_interval), sizeof (uint32_t));


        if((payload_offset + sizeof(UBYTE)) > actual_payload_len)
        {
            CL_LOG_WRN_MSG("Failed in payload_len check for persistence_enabled payload_offset:%d payload_len:%d",payload_offset, actual_payload_len);
            break;
        }
        log_ctrl_params->fields_updated |= CLOUD_LOGGING_CONTROL_PERSISTENCE_ENABLED;

        /* Next Byte is persistence enabled */
        CL_PAYLOAD_COPY(&(log_ctrl_params->persistence_enabled), sizeof (log_ctrl_params->persistence_enabled),
                   (payload + payload_offset),sizeof(UBYTE),
                   payload_offset);


        if((payload_offset + sizeof(UBYTE)) > actual_payload_len)
        {
            CL_LOG_WRN_MSG("Failed in payload_len check for crash_reporting_enabled payload_offset:%d payload_len:%d",payload_offset, actual_payload_len);
            break;
        }
        log_ctrl_params->fields_updated |= CLOUD_LOGGING_CONTROL_CRASH_REPORTING_ENABLED;

        /* Next Byte is crash reporting */
        CL_PAYLOAD_COPY(&(log_ctrl_params->crash_reporting_enabled),sizeof (log_ctrl_params->crash_reporting_enabled),
                   (payload + payload_offset),sizeof(UBYTE),
                   payload_offset);

        if((payload_offset + sizeof(UBYTE)) > actual_payload_len)
        {
            CL_LOG_WRN_MSG("Failed in payload_len check for hang_reporting_enabled payload_offset:%d payload_len:%d",payload_offset, actual_payload_len);
            break;
        }
        log_ctrl_params->fields_updated |= CLOUD_LOGGING_CONTROL_HANG_REPORTING_ENABLED;
        /* Next Byte is hang reporting */
        CL_PAYLOAD_COPY(&(log_ctrl_params->hang_reporting_enabled), sizeof (log_ctrl_params->hang_reporting_enabled),
                   (payload + payload_offset),sizeof(UBYTE),
                   payload_offset);

        if((payload_offset + sizeof(UBYTE)) > actual_payload_len)
        {
            CL_LOG_WRN_MSG("Failed in payload_len check for scenario_failure_reporting_enabled payload_offset:%d payload_len:%d",payload_offset, actual_payload_len);
            break;
        }
        log_ctrl_params->fields_updated |= CLOUD_LOGGING_CONTROL_SCENARIO_FAILURE_REPORTING_ENABLED;

        /* Next Byte is scenario failure reporting */
        CL_PAYLOAD_COPY(&(log_ctrl_params->scenario_failure_reporting_enabled), sizeof (log_ctrl_params->scenario_failure_reporting_enabled),
                   (payload + payload_offset),sizeof(UBYTE),
                   payload_offset);

        if((payload_offset + sizeof(uint32_t)) > actual_payload_len)
        {
            CL_LOG_WRN_MSG("Failed in payload_len check for scenario_flags payload_offset:%d payload_len:%d",payload_offset, actual_payload_len);
            break;
        }
        log_ctrl_params->fields_updated |= CLOUD_LOGGING_CONTROL_SCENARIO_FLAGS;

        /* Next Four Bytes of Data are scenario flags  */
        CL_PAYLOAD_COPY(&(log_ctrl_params->scenario_flags),
                   sizeof (log_ctrl_params->scenario_flags),
                   (payload + payload_offset),sizeof(uint32_t),
                    payload_offset);
        APPBASE_ChangeEndianLong(&(log_ctrl_params->scenario_flags), sizeof (uint32_t));

        if((payload_offset + sizeof(uint32_t)) > actual_payload_len)
        {
            CL_LOG_WRN_MSG("Failed in payload_len check for auto_failure_detection_interval payload_offset:%d payload_len:%d",payload_offset, actual_payload_len);
            break;
        }
        log_ctrl_params->fields_updated |= CLOUD_LOGGING_CONTROL_AUTO_FAILURE_DETECTION_INTERVAL;

        /* Next Four Bytes of Data are auto failure detection interval  */
        CL_PAYLOAD_COPY(&(log_ctrl_params->auto_failure_detection_interval),
                   sizeof (log_ctrl_params->auto_failure_detection_interval),
                   (payload + payload_offset),sizeof(uint32_t),
                    payload_offset);
        APPBASE_ChangeEndianLong(&(log_ctrl_params->auto_failure_detection_interval),
                                sizeof (uint32_t));
        *(offset) = payload_offset;
    }while(0);

    return;
}

static CL_Client_Status CloudLoggingLogControlEMMFormJson(CLOUD_LOGGING_EMM_LOG_CONTROL_PARAMS *log_ctrl_params,
                                                          SYSTEMUTIL_JSON_Item* object_payload)
{

    SYSTEM_STATUS system_status = SYSTEMUTIL_STATUS_OK;
    CL_Client_Status cl_status = CLOUD_LOGGER_CLIENT_STATUS_FAILED;
    SYSTEMUTIL_JSON_Item req_payload = NULL;
    SYSTEMUTIL_JSON_Item uint32_payload = NULL;

    do {
        req_payload = SYSTEMUTIL_JSON_Item_CreateObject(f_cloud_logging_ctx);
        if (req_payload == NULL)
        {
            CL_LOG_ERR_MSG("Failed in SYSTEMUTIL_JSON_Item_CreateObject");
            break;
        }

        if(log_ctrl_params->fields_updated & CLOUD_LOGGING_CONTROL_TIME_TO_LIVE)
        {
            uint32_payload = SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)log_ctrl_params->time_to_live,
                                                               f_cloud_logging_ctx);
            if (uint32_payload == NULL)
            {
                CL_LOG_ERR_MSG("Failed in SYSTEMUTIL_JSON_Item_CreateUInt32 for log_ctrl_params->time_to_live ");
                break;
            }
            system_status = SYSTEMUTIL_JSON_Object_AddItem(req_payload,
                                                        KEY_CL_EMM_TIME_TO_LIVE,
                                                        uint32_payload);
            if (!SYSTEM_STATUS_IS_OK( system_status))
            {
                CL_LOG_ERR_MSG("Failed in SYSTEMUTIL_JSON_Object_AddItem for log_ctrl_params->time_to_live with system_status:0x%x",
                               system_status);
                break;
            }
        }

        if(log_ctrl_params->fields_updated & CLOUD_LOGGING_CONTROL_LOGGING_ENABLED)
        {
            uint32_payload = SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)log_ctrl_params->logging_enabled,
                                                                f_cloud_logging_ctx);
            if (uint32_payload == NULL)
            {
                CL_LOG_ERR_MSG("Failed in SYSTEMUTIL_JSON_Item_CreateUInt32 for log_ctrl_params->logging_enabled ");
                break;
            }
            system_status = SYSTEMUTIL_JSON_Object_AddItem(req_payload,
                                                        KEY_CL_EMM_LOGGING_ENABLED,
                                                        uint32_payload);
            if (!SYSTEM_STATUS_IS_OK( system_status))
            {
                CL_LOG_ERR_MSG("Failed in SYSTEMUTIL_JSON_Object_AddItem for log_ctrl_params->logging_enabled with system_status:0x%x",
                           system_status);
                break;
            }
        }

        if(log_ctrl_params->fields_updated & CLOUD_LOGGING_CONTROL_PERIODIC_LOG_PUSH_ENABLED)
        {
            uint32_payload = SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)log_ctrl_params->periodic_log_push_enabled,
                                                                f_cloud_logging_ctx);
            if (uint32_payload == NULL)
            {
                CL_LOG_ERR_MSG("Failed in SYSTEMUTIL_JSON_Item_CreateUInt32 for log_ctrl_params->periodic_log_push_enabled ");
                break;
            }
            system_status = SYSTEMUTIL_JSON_Object_AddItem(req_payload,
                                                        KEY_CL_EMM_PERIODIC_LOG_PUSH_ENABLED,
                                                        uint32_payload);
            if (!SYSTEM_STATUS_IS_OK( system_status))
            {
                CL_LOG_ERR_MSG("Failed in SYSTEMUTIL_JSON_Object_AddItem for log_ctrl_params->periodic_log_push_enabled with system_status:0x%x",
                           system_status);
                break;
            }
        }

        if(log_ctrl_params->fields_updated & CLOUD_LOGGING_CONTROL_PERIODIC_LOG_PUSH_INTERVAL)
        {
            uint32_payload = SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)log_ctrl_params->periodic_log_push_interval,
                                                                f_cloud_logging_ctx);
            if (uint32_payload == NULL)
            {
                CL_LOG_ERR_MSG("Failed in SYSTEMUTIL_JSON_Item_CreateUInt32 for log_ctrl_params->periodic_log_push_interval ");
                break;
            }
            system_status = SYSTEMUTIL_JSON_Object_AddItem(req_payload,
                                                        KEY_CL_EMM_PERIODIC_LOG_PUSH_INTERVAL,
                                                        uint32_payload);
            if (!SYSTEM_STATUS_IS_OK( system_status))
            {
                CL_LOG_ERR_MSG("Failed in SYSTEMUTIL_JSON_Object_AddItem for log_ctrl_params->periodic_log_push_interval with system_status:0x%x",
                           system_status);
                break;
            }
        }

        if(log_ctrl_params->fields_updated & CLOUD_LOGGING_CONTROL_PERSISTENCE_ENABLED)
        {
            uint32_payload = SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)log_ctrl_params->persistence_enabled,
                                                                f_cloud_logging_ctx);
            if (uint32_payload == NULL)
            {
                CL_LOG_ERR_MSG("Failed in SYSTEMUTIL_JSON_Item_CreateUInt32 for log_ctrl_params->persistence_enabled ");
                break;
            }
            system_status = SYSTEMUTIL_JSON_Object_AddItem(req_payload,
                                                        KEY_CL_EMM_PERSISTENCE_ENABLED,
                                                        uint32_payload);
            if (!SYSTEM_STATUS_IS_OK( system_status))
            {
                CL_LOG_ERR_MSG("Failed in SYSTEMUTIL_JSON_Object_AddItem for log_ctrl_params->persistence_enabled with system_status:0x%x",
                           system_status);
                break;
            }
        }

        if(log_ctrl_params->fields_updated & CLOUD_LOGGING_CONTROL_CRASH_REPORTING_ENABLED)
        {
            uint32_payload = SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)log_ctrl_params->crash_reporting_enabled,
                                                           f_cloud_logging_ctx);
            if (uint32_payload == NULL)
            {
                CL_LOG_ERR_MSG("Failed in SYSTEMUTIL_JSON_Item_CreateUInt32 for log_ctrl_params->crash_reporting_enabled ");
                break;
            }
            system_status = SYSTEMUTIL_JSON_Object_AddItem(req_payload,
                                                        KEY_CL_EMM_CRASH_REPORT_ENABLED,
                                                        uint32_payload);
            if (!SYSTEM_STATUS_IS_OK( system_status))
            {
                CL_LOG_ERR_MSG("Failed in SYSTEMUTIL_JSON_Object_AddItem for log_ctrl_params->crash_reporting_enabled with system_status:0x%x",
                           system_status);
                break;
            }
        }

        if(log_ctrl_params->fields_updated & CLOUD_LOGGING_CONTROL_HANG_REPORTING_ENABLED)
        {
            uint32_payload = SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)log_ctrl_params->hang_reporting_enabled,
                                                           f_cloud_logging_ctx);
            if (uint32_payload == NULL)
            {
                CL_LOG_ERR_MSG("Failed in SYSTEMUTIL_JSON_Item_CreateUInt32 for log_ctrl_params->hang_reporting_enabled ");
                break;
            }
            system_status = SYSTEMUTIL_JSON_Object_AddItem(req_payload,
                                                       KEY_CL_EMM_HANG_REPORT_ENABLED,
                                                       uint32_payload);
            if (!SYSTEM_STATUS_IS_OK( system_status))
            {
                CL_LOG_ERR_MSG("Failed in SYSTEMUTIL_JSON_Object_AddItem for log_ctrl_params->hang_reporting_enabled with system_status:0x%x",
                           system_status);
                break;
            }
        }

        if(log_ctrl_params->fields_updated & CLOUD_LOGGING_CONTROL_SCENARIO_FAILURE_REPORTING_ENABLED)
        {
            uint32_payload = SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)log_ctrl_params->scenario_failure_reporting_enabled,
                                                           f_cloud_logging_ctx);
            if (uint32_payload == NULL)
            {
                CL_LOG_ERR_MSG("Failed in SYSTEMUTIL_JSON_Item_CreateUInt32 for log_ctrl_params->scenario_failure_reporting_enabled ");
                break;
            }
            system_status = SYSTEMUTIL_JSON_Object_AddItem(req_payload,
                                                       KEY_CL_EMM_SCENARIO_REPORT_ENABLED,
                                                       uint32_payload);
            if (!SYSTEM_STATUS_IS_OK( system_status))
            {
                CL_LOG_ERR_MSG("Failed in SYSTEMUTIL_JSON_Object_AddItem for log_ctrl_params->scenario_failure_reporting_enabled with system_status:0x%x",
                           system_status);
                break;
            }
        }

        if(log_ctrl_params->fields_updated & CLOUD_LOGGING_CONTROL_SCENARIO_FLAGS)
        {
            uint32_payload = SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)log_ctrl_params->scenario_flags,
                                                           f_cloud_logging_ctx);
            if (uint32_payload == NULL)
            {
                CL_LOG_ERR_MSG("Failed in SYSTEMUTIL_JSON_Item_CreateUInt32 for log_ctrl_params->scenario_flags ");
                break;
            }
            system_status = SYSTEMUTIL_JSON_Object_AddItem(req_payload,
                                                       KEY_CL_EMM_SCENARIO_FLAGS,
                                                       uint32_payload);
            if (!SYSTEM_STATUS_IS_OK( system_status))
            {
                CL_LOG_ERR_MSG("Failed in SYSTEMUTIL_JSON_Object_AddItem for log_ctrl_params->scenario_flags with system_status:0x%x",
                           system_status);
                break;
            }
        }

        if(log_ctrl_params->fields_updated & CLOUD_LOGGING_CONTROL_AUTO_FAILURE_DETECTION_INTERVAL)
        {
            uint32_payload = SYSTEMUTIL_JSON_Item_CreateUInt32((uint32_t)log_ctrl_params->auto_failure_detection_interval,
                                                           f_cloud_logging_ctx);
            if (uint32_payload == NULL)
            {
                CL_LOG_ERR_MSG("Failed in SYSTEMUTIL_JSON_Item_CreateUInt32 for log_ctrl_params->auto_failure_detection_interval ");
                break;
            }
            system_status = SYSTEMUTIL_JSON_Object_AddItem(req_payload,
                                                       KEY_CL_EMM_AUTO_FAIL_DETECT_INTERVAL,
                                                       uint32_payload);
            if (!SYSTEM_STATUS_IS_OK( system_status))
            {
                CL_LOG_ERR_MSG("Failed in SYSTEMUTIL_JSON_Object_AddItem for log_ctrl_params->auto_failure_detection_interval with system_status:0x%x",
                           system_status);
                break;
            }
        }

        /* If control has reached this point, then everything went well, so mark the status
        as success */
        *(object_payload) = req_payload;
        cl_status = CLOUD_LOGGER_CLIENT_STATUS_SUCCESS;
    }while (0);
    return cl_status;
}


CL_Client_Status CloudloggerClient_notifyEMM_toLogController(unsigned char *payload)
{
    SYSTEM_STATUS system_status = SYSTEMUTIL_STATUS_OK;
    CL_Client_Status cl_status = CLOUD_LOGGER_CLIENT_STATUS_FAILED;
    UBYTE action_type = 0;
    UBYTE payload_len = 0;
    size_t payload_offset = 0 ;
    CLOUD_LOGGING_EMM_SUB_ACTION_TYPE sub_action_type = 0;
    CLOUD_LOGGING_EMM_PAYLOAD  emm_payload = {0};
    CLOUD_LOGGING_EMM_LOG_TO_CLOUD_PARAMS  *send_log_params = NULL;
    CLOUD_LOGGING_EMM_LOG_CONTROL_PARAMS  *log_ctrl_params = NULL;
    CLOUD_LOGGING_EMM_LOG_LEVEL_CONTROL_PARAMS  *log_level_ctrl_params = NULL;
    SYSTEMUTIL_JSON_Item req_payload = NULL;
    SYSTEMUTIL_JSON_Item uint32_payload = NULL;
    char *json_payload = NULL;
    char *fifobuffer = NULL;
    size_t fifobuffer_size = 0;

    /* Report the deviceID */
    CloudLoggingCheckAndLogDeviceId();

    do {
        /* Start Byte is action type */
        CL_PAYLOAD_COPY(&(action_type),sizeof(action_type),
                (payload + payload_offset), sizeof(UBYTE),
                payload_offset);

        /* confirm that we got the correct action type */
        if (CLOUD_LOGGING_ACTION_TYPE != action_type)
        {
            CL_LOG_ERR_MSG("Incorrect action_type:%u ", action_type);
            break;
        }
        /* Next one Byte is Payload length */
        CL_PAYLOAD_COPY(&(payload_len), sizeof (payload_len),
                (payload + payload_offset),sizeof(UBYTE),
                payload_offset);
        CL_LOG_INFO_MSG(" got payload_len:%d", payload_len);

        /* Next one Byte is sub_action_type */
        CL_PAYLOAD_COPY(&(sub_action_type), sizeof(sub_action_type),
                (payload + payload_offset),sizeof(UBYTE),
                payload_offset);

        /* Validate the sub action value */
        if ((CLOUD_LOGGING_EMM_SUB_ACTION_TYPE_SEND_LOG_TO_CLOUD != sub_action_type)
                && (CLOUD_LOGGING_EMM_SUB_ACTION_TYPE_LOG_CONTROL != sub_action_type)
                && (CLOUD_LOGGING_EMM_SUB_ACTION_TYPE_LOG_LEVEL_CONTROL != sub_action_type))
        {
             CL_LOG_ERR_MSG("Incorrect sub_action_type:%u", sub_action_type);
             /* Update Invalid EMM received */
             CloudloggerClient_SetLastEMMDetails(false);
             break;
        }

        /* Validate the payload Lengths */
        if (0 ==  payload_len)
        {
            CL_LOG_ERR_MSG("error: payload length of EMM is 0 ");
            /* Update Invalid EMM received */
            CloudloggerClient_SetLastEMMDetails(false);
            break;
        }
        else if ((sub_action_type == CLOUD_LOGGING_EMM_SUB_ACTION_TYPE_SEND_LOG_TO_CLOUD)
                && (payload_len != EMM_SENDLOG_PAYLOAD_SIZE))
        {
            CL_LOG_ERR_MSG("Incorrect payload Length: Expected len:%u Actual Len%u ",
                                EMM_SENDLOG_PAYLOAD_SIZE, payload_len);
            break;
        }
        else if ((sub_action_type == CLOUD_LOGGING_EMM_SUB_ACTION_TYPE_LOG_CONTROL)
                && ((payload_len < EMM_LOG_CTRL_PAYLOD_MIN_SIZE)
                || (payload_len > EMM_LOG_CTRL_PAYLOD_MAX_SIZE)))
        {
            CL_LOG_ERR_MSG("Incorrect payload Length: Expected len between Min:%u Max:%u Actual Len%u ",
                EMM_LOG_CTRL_PAYLOD_MIN_SIZE, EMM_LOG_CTRL_PAYLOD_MAX_SIZE, payload_len);
            /* Update Invalid EMM received */
            CloudloggerClient_SetLastEMMDetails(false);
            break;
        }
        else if ((sub_action_type == CLOUD_LOGGING_EMM_SUB_ACTION_TYPE_LOG_LEVEL_CONTROL)
                && (payload_len != EMM_LOG_LEVEL_CTRL_PAYLOD_SIZE))
        {
             CL_LOG_ERR_MSG("Incorrect payload Length: Expected len:%u Actual Len%u ",
                                EMM_LOG_LEVEL_CTRL_PAYLOD_SIZE, payload_len);
             break;
         }
         else
         {
            /* Things are good to continue further....Nothing to do here */
         }
        /* Copy the sub action type into data structure from payload*/
        emm_payload.sub_action_type = sub_action_type;

        switch (sub_action_type)
        {
            case CLOUD_LOGGING_EMM_SUB_ACTION_TYPE_SEND_LOG_TO_CLOUD:

            send_log_params = &(emm_payload.cloud_logging_emm_data.log_to_cloud_params);

            /* Next Four Bytes of Data are seconds for logging */
            CL_PAYLOAD_COPY(&(send_log_params->report_before_time),
                        sizeof(send_log_params->report_before_time),
                        (payload + payload_offset),sizeof(uint32_t),
                         payload_offset);
            APPBASE_ChangeEndianLong(&(send_log_params->report_before_time), sizeof (uint32_t));
            CL_LOG_DBG_MSG("send_log_params->report_before_time:%lu", send_log_params->report_before_time);

            /* The payload needs to be put in JSON format */
            req_payload = SYSTEMUTIL_JSON_Item_CreateObject(f_cloud_logging_ctx);
            if (req_payload == NULL)
            {
                CL_LOG_ERR_MSG("Failed in SYSTEMUTIL_JSON_Item_CreateObject");
                break;
            }
            uint32_payload = SYSTEMUTIL_JSON_Item_CreateUInt32( (uint32_t)send_log_params->report_before_time,
                                                               f_cloud_logging_ctx);
            if (uint32_payload == NULL)
            {
                CL_LOG_ERR_MSG("Failed in SYSTEMUTIL_JSON_Item_CreateUInt32 forsend_log_params->report_before_time ");
                break;
            }
            system_status = SYSTEMUTIL_JSON_Object_AddItem(req_payload,
                                                           KEY_CL_EMM_SECS_TO_SEND_LOG,
                                                           uint32_payload);
            if (!SYSTEM_STATUS_IS_OK( system_status))
            {
                CL_LOG_ERR_MSG("Failed in SYSTEMUTIL_JSON_Object_AddItem for send_log_params->report_before_time with system_status=0x%x",
                            system_status);
                break;
            }

            /* Get the JSON payload */
            json_payload = SYSTEMUTIL_JSON_PrintUnformatted(req_payload, f_cloud_logging_ctx);
            if (json_payload == NULL)
            {
                CL_LOG_ERR_MSG("Failed in SYSTEMUTIL_JSON_PrintUnformatted");
                break;
            }

            /* Need to send Data to Fifo  */
            fifobuffer_size = EMM_SENDLOG_MSG_MAX_SIZE;
            fifobuffer = (char*) APIMalloc(fifobuffer_size);
            if (fifobuffer == NULL)
            {
                CL_LOG_ERR_MSG("APIMalloc failed for size= %zu",fifobuffer_size );
                break;
            }
            memset_s(fifobuffer, fifobuffer_size, '\0', fifobuffer_size);

            /* data should be in format of::
            ACTION=EMM_SENDLOG ;DATA={"SecondsToSendLog":600}   */
            sprintf(fifobuffer, "%s%c%s%c%s%c%s\n",
                                KEY_CL_ACTION,
                                KEY_VALUE_DELIMITTER,
                                ACTION_VALUE_EMM_SENDLOG,
                                KEY_VALUE_PAIR_DELIMITTER,
                                KEY_CL_DATA,
                                KEY_VALUE_DELIMITTER,
                                json_payload);

            CL_LOG_DBG_MSG(" Fifobuffer:[ %s ]", fifobuffer);

            if (g_cmdfifoFD == CLOUD_LOGGER_CLIENT_INVALID_FD)
            {
                CL_LOG_ERR_MSG("Invalid Command FIFO FD ");
                cl_status = CLOUD_LOGGER_CLIENT_STATUS_FAILED;
                break;
            }

            cl_status = CloudloggerClient_writeFifoData(fifobuffer, g_cmdfifoFD);
            CL_LOG_DBG_MSG(" CloudloggerClient_writeFifoData status:0x%x", cl_status);
            break;

        case CLOUD_LOGGING_EMM_SUB_ACTION_TYPE_LOG_CONTROL:
            /* Update Valid EMM received */
            CloudloggerClient_SetLastEMMDetails(true);
            log_ctrl_params = &(emm_payload.cloud_logging_emm_data.log_control_params);
            log_ctrl_params->fields_updated = 0; /* reset all before parse */
            CloudLoggingParseLogControlEMMPayload(log_ctrl_params, payload, payload_len, &payload_offset);
            CL_LOG_DBG_MSG("log_ctrl_params->time_to_live:%lu ", log_ctrl_params->time_to_live);
            CL_LOG_DBG_MSG("log_ctrl_params->logging_enabled:0x%x ", log_ctrl_params->logging_enabled);
            CL_LOG_DBG_MSG("log_ctrl_params->periodic_log_push_enabled:0x%x ", log_ctrl_params->periodic_log_push_enabled);
            CL_LOG_DBG_MSG("log_ctrl_params->periodic_log_push_interval:%lu ", log_ctrl_params->periodic_log_push_interval);
            CL_LOG_DBG_MSG("log_ctrl_params->persistence_enabled:0x%x ", log_ctrl_params->persistence_enabled);
            CL_LOG_DBG_MSG("log_ctrl_params->crash_reporting_enabled:0x%x ", log_ctrl_params->crash_reporting_enabled);
            CL_LOG_DBG_MSG("log_ctrl_params->hang_reporting_enabled:0x%x ", log_ctrl_params->hang_reporting_enabled);
            CL_LOG_DBG_MSG("log_ctrl_params->scenario_failure_reporting_enabled:0x%x ", log_ctrl_params->scenario_failure_reporting_enabled);
            CL_LOG_DBG_MSG("log_ctrl_params->scenario_flags:%lu ", log_ctrl_params->scenario_flags);
            CL_LOG_DBG_MSG("log_ctrl_params->auto_failure_detection_interval:%lu ", log_ctrl_params->auto_failure_detection_interval);
            CL_LOG_DBG_MSG("log_ctrl_params->fields_updated:0x%x ", log_ctrl_params->fields_updated);

            cl_status = CloudLoggingLogControlEMMFormJson(log_ctrl_params,
                                                    &(req_payload));

            if (cl_status != CLOUD_LOGGER_CLIENT_STATUS_SUCCESS)
            {
                CL_LOG_ERR_MSG("CloudLoggingLogControlEMMFormJson failed with cl_status= 0x%x",
                                cl_status);
                break;
            }

            /* Get the JSON payload */
            json_payload = SYSTEMUTIL_JSON_PrintUnformatted(req_payload, f_cloud_logging_ctx);
            if (json_payload == NULL)
            {
                cl_status = CLOUD_LOGGER_CLIENT_STATUS_FAILED;
                CL_LOG_ERR_MSG("Failed in SYSTEMUTIL_JSON_PrintUnformatted");
                break;
            }

            /* Need to send Data to Fifo  */
            fifobuffer_size = EMM_LOG_CTRL_MSG_MAX_SIZE;
            fifobuffer = (char*) APIMalloc(fifobuffer_size);
            if (fifobuffer == NULL)
            {
                cl_status = CLOUD_LOGGER_CLIENT_STATUS_FAILED;
                CL_LOG_ERR_MSG("APIMalloc failed for size= %zu",fifobuffer_size );
                break;
            }
            memset_s(fifobuffer, fifobuffer_size, '\0', fifobuffer_size);

            /* data should be in format  */
            sprintf(fifobuffer, "%s%c%s%c%s%c%s\n",
                                KEY_CL_ACTION,
                                KEY_VALUE_DELIMITTER,
                                ACTION_VALUE_EMM_LOG_CTRL,
                                KEY_VALUE_PAIR_DELIMITTER,
                                KEY_CL_DATA,
                                KEY_VALUE_DELIMITTER,
                                json_payload);

            CL_LOG_DBG_MSG(" Fifobuffer:[ %s ]", fifobuffer);

            if (g_cmdfifoFD == CLOUD_LOGGER_CLIENT_INVALID_FD)
            {
                CL_LOG_ERR_MSG("Invalid Command FIFO FD ");
                cl_status = CLOUD_LOGGER_CLIENT_STATUS_FAILED;
                break;
            }

            cl_status = CloudloggerClient_writeFifoData(fifobuffer, g_cmdfifoFD);
            CL_LOG_DBG_MSG(" CloudloggerClient_writeFifoData status:0x%x", cl_status);
            break;

        case CLOUD_LOGGING_EMM_SUB_ACTION_TYPE_LOG_LEVEL_CONTROL:
            log_level_ctrl_params = &(emm_payload.cloud_logging_emm_data.log_level_control_params);
            /* Next Four Bytes of Data are reserved data  */
            CL_PAYLOAD_COPY(&(log_level_ctrl_params->reserved),
                        sizeof (log_level_ctrl_params->reserved),
                        (payload + payload_offset),sizeof(uint32_t),
                         payload_offset);
            APPBASE_ChangeEndianLong(&(log_level_ctrl_params->reserved), sizeof(uint32_t));
            CL_LOG_DBG_MSG("log_level_ctrl_params->reserved:%lu ", log_level_ctrl_params->reserved);

            /* Mark the operation as success */
            cl_status = CLOUD_LOGGER_CLIENT_STATUS_SUCCESS;
            CL_LOG_DBG_MSG("CLOUD_LOGGING_EMM_SUB_ACTION_TYPE_LOG_LEVEL_CONTROL is resrved for future");
            break;

        default:
            CL_LOG_ERR_MSG("Invalid Parameter for sub_action_type = %u \n", sub_action_type);
            break;
        }
    } while (0);

    if (req_payload != NULL)
    {
        CL_LOG_DBG_MSG(" Delete the JSON Object");
        SYSTEMUTIL_JSON_Item_Delete(req_payload);
        req_payload = NULL;
    }
    if (fifobuffer != NULL)
    {
        CL_LOG_DBG_MSG(" Free the FIFO Buffer");
        APIFree(fifobuffer);
        fifobuffer = NULL;
    }
    if (json_payload != NULL) {
        CL_LOG_DBG_MSG(" Free the JSON Buffer");
        f_cloud_logging_ctx->freeFn(json_payload);
        json_payload = NULL;
    }
    CL_LOG_DBG_MSG("EXIT with status:0x%x ", cl_status);

    return cl_status;
}

bool CloudloggerClient_isLoggingEnabled(void)
{
    return f_cloud_logging_enabled;
}

/* This function is to get the details about last cloud logger control config EMM details received in STB.*/
CL_Client_Status CloudloggerClient_GetLastEMMDetails(bool *is_valid, unsigned long int *time_stamp)
{
    CL_Client_Status cl_status = CLOUD_LOGGER_CLIENT_STATUS_FAILED;

    do {
        if (is_valid == NULL || time_stamp == NULL)
        {
            CL_LOG_ERR_MSG("Invalid Parameter is_valid: %p time_stamp:%p\n", is_valid, time_stamp);
            break;
        }

        if (f_cloud_logger_last_emm_details.time_stamp == 0)
        {
            CL_LOG_ERR_MSG("Last EMM Details not available");
            break;
        }

        *is_valid = f_cloud_logger_last_emm_details.is_valid;
        *time_stamp = f_cloud_logger_last_emm_details.time_stamp;
        cl_status = CLOUD_LOGGER_CLIENT_STATUS_SUCCESS;
    }while (0);

    return cl_status;

}

/* update the last emm details in cache & write into persisted emm_diag.json file*/
static void CloudloggerClient_SetLastEMMDetails(bool is_valid)
{
    SYSTEM_STATUS status;
    SYSTEMTIME_TIMEDATE current_time;

    CL_LOG_DBG_MSG("entry with is_valid:%d", is_valid);

    status = SYSTEMTIME_GetTime(&current_time);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        CL_LOG_DBG_MSG("updating is_valid:%d current_time:%ld ", is_valid, current_time);
        f_cloud_logger_last_emm_details.is_valid = is_valid;
        f_cloud_logger_last_emm_details.time_stamp = current_time;
        CloudloggerClient_write_emm_diag_file();
    }
    else
    {
        CL_LOG_ERR_MSG("Failed in SYSTEMTIME_GetTime with status:%x", status);
    }
}

/* used to parse the emm_diag.json file & cache it */
static void CloudloggerClient_parse_emm_diag_file(void)
{
    int32_t filedes = -1;
    ssize_t bytes = 0;
    char *file_data = NULL;
    struct stat file_stat = {0};
    SYSTEMUTIL_JSON_Item    ctrl_cfg_params = NULL;
    SYSTEMUTIL_JSON_Item    json_obj = NULL;

    CL_LOG_DBG_MSG("entry with emm time stamp:%ld, emm is valid:%d", f_cloud_logger_last_emm_details.time_stamp, f_cloud_logger_last_emm_details.is_valid);

    do
    {
        filedes = open((const char*)f_cloud_logger_emm_diag_path, O_RDONLY);
        if (filedes <= 0)
        {
            CL_LOG_ERR_MSG("failed to open emm diag file filedes:%d", filedes);
            break;
        }

        if (fstat(filedes, &file_stat) != 0)
        {
            CL_LOG_ERR_MSG("failed to stat emm diag file");
            break;
        }

        CL_LOG_DBG_MSG("emm diag file size is :%ld", file_stat.st_size);
        file_data = ClougloggerClient_Malloc((uint32_t)file_stat.st_size);

        if (file_data == NULL)
        {
            CL_LOG_ERR_MSG("failed to allocate memory of size:%ld for emm diag file", file_stat.st_size);
            break;
        }

        bytes = read(filedes, file_data, (size_t)file_stat.st_size);
        CL_LOG_DBG_MSG("emm diag file bytes read:%ld", bytes);
        if (bytes <= 0)
        {
            CL_LOG_ERR_MSG("failed to read emm diag file");
            break;
        }

        ctrl_cfg_params = SYSTEMUTIL_JSON_Parse(
                                    (const char *)file_data,
                                    f_cloud_logging_ctx);
        if (ctrl_cfg_params == NULL)
        {
            CL_LOG_ERR_MSG("failed in SYSTEMUTIL_JSON_Parse for emm diag file");
            break;
        }

        if (NULL == (json_obj = SYSTEMUTIL_JSON_Object_GetItem(ctrl_cfg_params, KEY_CL_EMM_IS_VALID)))
        {
            CL_LOG_ERR_MSG("failed in SYSTEMUTIL_JSON_Object_GetItem LoggingEnabled from emm diag file");
            break;
        }
        f_cloud_logger_last_emm_details.is_valid = SYSTEMUTIL_JSON_Item_GetBool(json_obj);
        CL_LOG_DBG_MSG("emm diag json parsed emm is valid:%d", f_cloud_logger_last_emm_details.is_valid);

        if (NULL == (json_obj = SYSTEMUTIL_JSON_Object_GetItem(ctrl_cfg_params, KEY_CL_EMM_TIME_STAMP)))
        {
            CL_LOG_ERR_MSG("failed in SYSTEMUTIL_JSON_Object_GetItem LoggingEnabled from emm diag file");
            break;
        }
        f_cloud_logger_last_emm_details.time_stamp = SYSTEMUTIL_JSON_Item_GetUInt64(json_obj);
        CL_LOG_DBG_MSG("emm diag json parsed emm time stamp:%ld", f_cloud_logger_last_emm_details.time_stamp);

    } while (0);

    if (file_data != NULL)
    {
        CloudloggerClient_Free(file_data);
        file_data = NULL;
    }

    if (ctrl_cfg_params != NULL)
    {
        SYSTEMUTIL_JSON_Item_Delete(ctrl_cfg_params);
        ctrl_cfg_params = NULL;
    }
    CL_LOG_DBG_MSG("exit with emm time stamp:%ld, emm is valid:%d", f_cloud_logger_last_emm_details.time_stamp, f_cloud_logger_last_emm_details.is_valid);

}

/*write into emm_diag.json file in flash, so that on reboot we have the EMM details.*/
static void CloudloggerClient_write_emm_diag_file(void)
{
    int32_t filedes = -1;
    ssize_t bytes = 0;
    SYSTEMUTIL_JSON_Item req_payload = NULL;
    SYSTEMUTIL_JSON_Item payload = NULL;
    char *json_payload = NULL;
    size_t json_payload_size = 0U;
    SYSTEM_STATUS system_status = SYSTEMUTIL_STATUS_FAILED;

    CL_LOG_DBG_MSG("entry with emm time stamp:%ld, emm is valid:%d", f_cloud_logger_last_emm_details.time_stamp, f_cloud_logger_last_emm_details.is_valid);

    do
    {
        req_payload = SYSTEMUTIL_JSON_Item_CreateObject(f_cloud_logging_ctx);
        if (req_payload == NULL)
        {
            CL_LOG_ERR_MSG("Failed in SYSTEMUTIL_JSON_Item_CreateObject");
            break;
        }

        payload = SYSTEMUTIL_JSON_Item_CreateBool((bool)f_cloud_logger_last_emm_details.is_valid,
                                                           f_cloud_logging_ctx);
        if (payload == NULL)
        {
            CL_LOG_ERR_MSG("Failed in SYSTEMUTIL_JSON_Item_CreateBool for cloud_logger_last_emm_details.is_valid ");
            break;
        }
        system_status = SYSTEMUTIL_JSON_Object_AddItem(req_payload,
                                                    KEY_CL_EMM_IS_VALID,
                                                    payload);
        if (!SYSTEM_STATUS_IS_OK( system_status))
        {
            CL_LOG_ERR_MSG("Failed in SYSTEMUTIL_JSON_Object_AddItem for cloud_logger_last_emm_details.is_valid with system_status:0x%x",
                           system_status);
            break;
        }

        payload = SYSTEMUTIL_JSON_Item_CreateUInt64((xuint64_t)f_cloud_logger_last_emm_details.time_stamp,
                                                            f_cloud_logging_ctx);
        if (payload == NULL)
        {
            CL_LOG_ERR_MSG("Failed in SYSTEMUTIL_JSON_Item_CreateUInt64 for cloud_logger_last_emm_details.time_stamp");
            break;
        }

        system_status = SYSTEMUTIL_JSON_Object_AddItem(req_payload,
                                                    KEY_CL_EMM_TIME_STAMP,
                                                    payload);
        if (!SYSTEM_STATUS_IS_OK( system_status))
        {
            CL_LOG_ERR_MSG("Failed in SYSTEMUTIL_JSON_Object_AddItem for cloud_logger_last_emm_details.time_stamp with system_status:0x%x",
                       system_status);
            break;
        }

        /* Get the JSON payload */
        json_payload = SYSTEMUTIL_JSON_PrintUnformatted(req_payload, f_cloud_logging_ctx);
        if (json_payload == NULL)
        {
            CL_LOG_ERR_MSG("Failed in SYSTEMUTIL_JSON_PrintUnformatted");
            break;
        }

        json_payload_size = strnlen_s(json_payload, LAST_EMM_DIAG_DETAILS_MAX_SIZE);

        CL_LOG_DBG_MSG(" cloud_logger_last_emm_details of size[%d] file write:[%s]", json_payload_size, json_payload);

        filedes = open((const char*)f_cloud_logger_emm_diag_path, (O_WRONLY|O_CREAT|O_TRUNC), (S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP));
        if (filedes < 0)
        {
            CL_LOG_ERR_MSG("failed to open emm diag file filedes:%d, error:%s", filedes, strerror(errno));
            break;
        }
        bytes = write(filedes, json_payload, json_payload_size);

        if(bytes != json_payload_size)
        {
            CL_LOG_ERR_MSG("failed to write into emm diag file bytes written:%d input size:%d", bytes, json_payload_size);
        }

        close(filedes);
    } while (0);

    if (req_payload != NULL)
    {
        SYSTEMUTIL_JSON_Item_Delete(req_payload);
        req_payload = NULL;
    }

    if (json_payload != NULL)
    {
        f_cloud_logging_ctx->freeFn(json_payload);
        json_payload = NULL;
    }
}

