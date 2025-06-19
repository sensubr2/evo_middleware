/**********************************************************************
*
* Copyright Synamedia, All rights reserved.
*
***********************************************************************
*
* Project Name     : middle_ware
* Task/Module Name :
* File Name        : crash_handler.c
* Author           : Uvaraja Pandian
* Description      : Helps in recovering the mw process after the process crash.
*
***********************************************************************/
#include <sys/types.h>
#include <sys/stat.h>
#include <ucontext.h>
#include <signal.h>
#include <unistd.h>
#include <errno.h>
#include <time.h>
#include <fcntl.h>
#include <string.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/*General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"
#include "apitype.h"
/* HDI includes */
#include "device.h"
#include "hditype.h"
#include "xtv1_037.h"
#include "systemutil_common.h"
#include "system_common.h"
#include "systemconfig.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apigui.h"
#include "api_cmm.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apiipc.h"
#include "apiinit.h"
#include "apicontext.h"
#include "apiprov.h"
#include "apierror.h"
#include "apiplay.h"

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif /* SAFEC_LIB_SUPPORT */

#include "systemui_if.h"
#include "appengrpc.h"
#include "appengrpcserver.h"
#include "mediaplayer.h"
#include "mw_crash_helper.h"
#include "dv_multiclient_services.h"

#ifdef FEATURE_ANALYTICS_LOGGER
#include "appbase.h"
#include "apirtc.h"
#include "rtc.h"
#include "crashlogger.h"
#include "http_api.h"
#include "http_api_async.h"
#include "httpclient.h"
#include "vwsc_common.h"
#include "vwsc_uhe_api.h"
#endif /* FEATURE_ANALYTICS_LOGGER */

#ifdef FEATURE_NONTS_PLAYBACK
#include "avcu_api.h"
#endif /* FEATURE_NONTS_PLAYBACK */

#ifdef CRASH_HANDLER_DEBUG
    #define CRASHTASK_ERR(params)  printf("[CRASHTASK]:<ERR:%d>", __LINE__); printf params; printf("\n"); fflush(0)
    #define CRASHTASK_INFO(params)  printf("[CRASHTASK]:<INFO:%d>", __LINE__); printf params; printf("\n"); fflush(0)
#else
    #define CRASHTASK_ERR(params)
    #define CRASHTASK_INFO(params)
#endif

#define CRASH_HANDLER_STACK_SIZE 2048
#define MEDIAPLAYER_STOP_WAIT_TIME 500                  /* 5 Seconds wait time */

#ifdef FEATURE_ANALYTICS_LOGGER
#define CLIENT_CFG_FILE_NAME                                "client.cfg"
#define CRASH_HANDLER_SECTION                               "CRASH_HANDLER"

#define MAX_NUMBER_OF_RESTARTS_TO_NOTIFY                    "MAX_NUMBER_OF_RESTARTS_TO_NOTIFY"
#define MAX_DURATION_TO_AVOID_LOGGING                       "MAX_DURATION_TO_AVOID_LOGGING"
#define DCTAP_UI_MAX_FAILED_REQUESTS                        "DCTAP_UI_MAX_FAILED_REQUESTS"
#define DCTAP_PROCESS_MAX_RESTARTS                          "DCTAP_PROCESS_MAX_RESTARTS"
#define ENABLE_STB_REBOOT_ON_CRASH_CNTR_IN_STNDBY_MODE      "ENABLE_STB_REBOOT_ON_CRASH_CNTR_IN_STNDBY_MODE"
#define ENABLE_STB_REBOOT_ON_CRASH_CNTR_ON_STANDBY_KEY      "ENABLE_STB_REBOOT_ON_CRASH_CNTR_ON_STANDBY_KEY"
#define ENABLE_STB_REBOOT_ON_DCTAP_ABOUT_FAILURE            "ENABLE_STB_REBOOT_ON_DCTAP_ABOUT_FAILURE"
#define MAXIMUM_DURATION_BETWEEN_RESTARTS                   "MAXIMUM_DURATION_BETWEEN_RESTARTS_IN_SECS"
#define STANDBY_TIMER_IN_MS                                 "STANDBY_TIMER_IN_MS"

#define DCTAP_DEFAULT_CRASH_MSG                             "DCTAP RESTARTED! COULD NOT ABLE TO ADD STACK TRACE"
#define REQ_FAILURE_CRASH_MESSAGE                           "DCTAP NOT RESPONDING FOR %d REQUESTS! REBOOTING STB ON STANDBY KEY"
#define RESTART_CRASH_MSG_ON_STANDBY                        "DCTAP RESTARTED FOR %d TIMES! REBOOTING STB ON STANDBY"
#define RESTART_CRASH_MSG_ON_CRASH_COUNTER_STANDBY_KEY      "DCTAP RESTARTED FOR %d TIMES! REBOOTING STB ON STANDBY KEY"
#define RESTART_CRASH_MSG_ON_DCTAP_ABOUT_FAILURE            "DCTAP ABOUT FAILED ON STANDBY IN! REBOOTING STB"

typedef enum _REBOOT_REASON_
{
    HTTP_REQUEST_FAILURE,
    PROCESS_RESTART_ON_STANDBY_KEY,
    PROCESS_RESTART_ON_CRASH_COUNTER_IN_STANDBY,
    PROCESS_RESTART_ON_DCTAP_ABOUT_FAILURE,
    PROCESS_RESTART_LOG_EVENT,

    /* last value */
    REBOOT_REASON_LAST_VALUE
} REBOOT_REASON;

static ULONG    f_dctap_last_notified_counter = 0;
static ULONG    f_dctap_last_notified_time = 0;
static ULONG    f_max_duration_to_avoid_logging = 86400;
static ULONG    f_max_number_of_restarts_to_notify = 2;

static USHORT   f_dctap_ui_max_failed_requests = 0;
static ULONG    f_dctap_process_max_restarts = 0;
static BOOLEAN  f_enable_stb_reboot_on_crash_counter_in_standby_mode = false;
static BOOLEAN  f_enable_stb_reboot_on_crash_counter_on_standby_key = false;
static BOOLEAN  f_enable_stb_reboot_on_dctap_about_failure = false;
static USHORT   f_maximum_duration_between_restarts = 0;
static ULONG    f_standby_timer_in_ms = 0;

static ULONG    f_dctap_restart_counter = 0;
static ULONG    f_dctap_last_restart_time = 0;

static ULONG f_dctap_about_count = 0;
static BOOLEAN f_dctap_req_inprogress = FALSE;
static ULONG f_standby_key_timer_id = API_TIMER_ID_INVALID;

#endif /* FEATURE_ANALYTICS_LOGGER */

static UBYTE f_priority = 226;
static USHORT f_stack_size = CRASH_HANDLER_STACK_SIZE;
static ULONG f_crash_handle_stack[CRASH_HANDLER_STACK_SIZE / 4];
static MEDIAPLAYER_SESSION_HANDLE f_session_handle;
static OS_EVENT *f_media_stop_sem = NULL;

static void CrashHandlerTask(void *pdata);
static void OnMediaPlayerCallback(MEDIAPLAYER_CLIENT_HANDLE clientHandle,
                                            MEDIAPLAYER_NOTIFY_PAYLOAD* payload);
#ifdef FEATURE_ANALYTICS_LOGGER
static void LogData(REBOOT_REASON reboot_reason);
static STATUS ReadConfig(void);
static void LogCrashEventOnRestartCounter(void);
static void RebootSTBOnRestartCounter(void);
static void SendDctapAboutRequest(void);
static STATUS StandbyTimerCallback(TAG param);
static size_t HttpHeaderCB(void *ptr, size_t size, size_t nitems, void *prv_data);
static size_t HttpWriteCB(char *buffer, size_t size, size_t nitems, void *userdata);
static void HttpAPIAsyncNotificationCB( HTTP_API_Handle_t *session_handle,
                                        HTTP_API_ASYNC_Event_t event,
                                        SYSTEM_STATUS status, void *user_data);
#endif /* FEATURE_ANALYTICS_LOGGER */

static void OnMediaPlayerCallback(MEDIAPLAYER_CLIENT_HANDLE clientHandle,
                                  MEDIAPLAYER_NOTIFY_PAYLOAD *payload)
{
    CRASHTASK_INFO(("OnMediaPlayerCallback clientHandle[0x%X] payload[0x%X] f_session_handle[0x%X]",
                    clientHandle, payload, f_session_handle));

    if ((payload != NULL)
            && (payload->event_type == MEDIAPLAYER_NOTIFY_EVENT_STATE_CHANGE)
            && (payload->event_payload.state_change_data.play_state == MEDIAPLAYER_STATE_PLAY_STOPPED)
            && (f_session_handle == payload->session_handle))
    {
        if (OS_NO_ERR != OSSemPost(f_media_stop_sem))
        {
            CRASHTASK_ERR(("OnMediaPlayerCallback() OSSemPost() f_media_stop_sem Failed "));
        }

        f_session_handle = INVALID_CRASH_HANDLE;
    }
}

static void CrashHandlerTask(void *pdata)
{
    USHORT delay = 10;
    int fd = INVALID_CRASH_HANDLE;
    ssize_t bytes_read = INVALID_CRASH_HANDLE;
    int32_t id = INVALID_CRASH_HANDLE;
    char *fifo = MW_SERVER_CRASH_HANDLER_FIFO_PATH;
    char read_data[MAX_FIFO_BUFFER_SIZE + 1] = { 0 };
    void *plane_handle = NULL;
    char *resource_str[MW_RES_MAX]=  MW_RESOURCE_STRINGS_USED_BY_OTHER_PROCESS;
    char *string_separator = MW_RESOURCE_STRINGYFY_SEPARATOR;
    char *key_value_separator = MW_RESOURCE_KEY_VALUE_SEPARATOR;
    char *string_token = NULL;
    char *key_value_token = NULL;
    char *end_token = NULL;
    char *end_str = NULL;
    char *ret_ptr = NULL;
    int str_cmp_result = 0;
    STATUS ret_status = OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_OK;
    UBYTE err = OS_NO_ERR;
    MEDIAPLAYER_CLIENT_HANDLE media_client_handle = INVALID_CRASH_HANDLE;
#ifdef SAFEC_LIB_SUPPORT
    errno_t safec_return = EOK;
#endif /* SAFEC_LIB_SUPPORT */

#ifdef FEATURE_ANALYTICS_LOGGER
    if (OK != ReadConfig())
    {
        CRASHTASK_ERR(("Failed to read config!!"));
    }
#endif

    if (mkfifo(fifo, S_IRWXU | S_IRWXG | S_IRWXO) != 0)
    {
        CRASHTASK_ERR(("CrashHandlerTask not able to mkfifo fifo[%s]", fifo));
        /*TODO: In case of failure, try after sometime or permission needs to be validated*/
        return;
    }

    /*Remove warnings as parameter pdata is only required for uniform signature*/
    pdata = pdata;

    fd = open(fifo, O_RDONLY);
    if (fd == INVALID_CRASH_HANDLE)
    {
        CRASHTASK_ERR(("CrashHandlerTask not able to open fifo[%s]", fifo));
        /*TODO: In case of failure, try after sometime or permission needs to be validated*/
        return;
    }

    f_media_stop_sem = OSSemCreate(0);
    if (f_media_stop_sem == NULL)
    {
        if (0 != close(fd))
        {
            CRASHTASK_ERR(("CrashHandlerTask not able to close fd[0x%X] err[%d]", fd, errno));
        }
        CRASHTASK_ERR(("CrashHandlerTask not able to create sem"));
        return;
    }

    for (;;)
    {
#ifdef SAFEC_LIB_SUPPORT
        memset_s(&read_data[0], sizeof(read_data), 0, sizeof(read_data));
#else
        memset(&read_data[0], 0, sizeof(read_data));
#endif /* SAFEC_LIB_SUPPORT */
        bytes_read = read(fd, read_data, MAX_FIFO_BUFFER_SIZE);
        if (bytes_read > 0)
        {
            /* Null terminating the data read since read() doesn't append null bytes */
            read_data[bytes_read] = '\0';
            string_token = strtok_r(read_data, string_separator, &end_str);

            while (string_token != NULL)
            {
                key_value_token = strtok_r(string_token, key_value_separator, &end_token);
                while (key_value_token != NULL)
                {
#ifdef SAFEC_LIB_SUPPORT
                    safec_return = strcmp_s((const char*)resource_str[MW_RES_MEDIA_SESSION_ID],
                                    (rsize_t)MAX_RESOURCE_STRING, key_value_token, &str_cmp_result);
                    CRASHTASK_INFO(("CrashHandlerTask key_value_token[%s]", key_value_token));
                    if (safec_return == EOK &&  str_cmp_result == 0)  /*"MEDIA_SESSION_ID"*/
#else
                    if (0 == strcmp(resource_str[MW_RES_MEDIA_SESSION_ID], key_value_token)) /*"MEDIA_SESSION_ID"*/
#endif /* SAFEC_LIB_SUPPORT */
                    {
                        key_value_token = strtok_r(NULL, key_value_separator, &end_token);
                        id = (int32_t) strtoul(key_value_token, &ret_ptr, 16);

#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
                        CRASHTASK_INFO(("CrashHandlerTask calling ENGAPIMEDIAPLAYERRegisterClient CRASH_HANDLER id[0x%X]", id));
                        if (id != INVALID_CRASH_HANDLE)
                        {
                            ret_status = ENGAPIMEDIAPLAYERRegisterClient(
                                    "CRASH_HANDLER", OnMediaPlayerCallback,
                                    &media_client_handle);
                            if (ret_status != OK)
                            {
                                CRASHTASK_ERR(("CrashHandlerTask ENGAPIMEDIAPLAYERRegisterClient failed"));
                            }

                            CRASHTASK_INFO(("CrashHandlerTask calling ENGAPIMEDIAPLAYERStopPlay"));
                            f_session_handle = (MEDIAPLAYER_SESSION_HANDLE)id;

                            ret_status = ENGAPIMEDIAPLAYERStopPlay(f_session_handle);
                            if (ret_status != OK)
                            {
                                CRASHTASK_ERR(("CrashHandlerTask ENGAPIMEDIAPLAYERStopPlay id[%d] ret_status[0x%X]", id, ret_status));
                            }
                            else
                            {
                                CRASHTASK_INFO(("CrashHandlerTask Semwait-Stop Start"));

                                OSSemPend(f_media_stop_sem, MEDIAPLAYER_STOP_WAIT_TIME, &err);
                                if (err)
                                {
                                    CRASHTASK_INFO(("CrashHandlerTask Semwait-Stop Failed Status err[0x%X]", err));
                                }
                                CRASHTASK_INFO(("CrashHandlerTask Semwait-Stop End"));
                            }

                            ret_status = ENGAPIMEDIAPLAYERDeRegisterClient(media_client_handle);
                            if (ret_status != OK)
                            {
                                CRASHTASK_ERR(("CrashHandlerTask ENGAPIMEDIAPLAYERDeRegisterClient media_client_handle[%d] ret_status[0x%X]", media_client_handle, ret_status));
                            }
                            f_session_handle = INVALID_CRASH_HANDLE;
                            media_client_handle = INVALID_CRASH_HANDLE;
                        }
#endif /* ENGINE_ENABLE_MEDIAPLAYER_SUPPORT */
                    }

#ifdef SAFEC_LIB_SUPPORT
                    safec_return = strcmp_s((const char*)resource_str[MW_RES_MEDIA_CLIENT_ID],
                                    (rsize_t)MAX_RESOURCE_STRING, key_value_token, &str_cmp_result); /*"MEDIA_CLIENT_ID"*/
                    if (safec_return == EOK &&  str_cmp_result == 0) /*"MEDIA_CLIENT_ID"*/
#else
                    if (0 == strcmp(resource_str[MW_RES_MEDIA_CLIENT_ID], key_value_token)) /*"MEDIA_CLIENT_ID"*/
#endif /* SAFEC_LIB_SUPPORT */
                    {
                        key_value_token = strtok_r(NULL, key_value_separator, &end_token);
                        id = (int32_t) strtoul(key_value_token, &ret_ptr, 16);
                        CRASHTASK_INFO(("CrashHandlerTask calling ENGAPIMEDIAPLAYERDeRegisterClient id[%d]", id));

#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
                        ret_status = ENGAPIMEDIAPLAYERDeRegisterClient((MEDIAPLAYER_SESSION_HANDLE)id);
                        if (ret_status != OK)
                        {
                            CRASHTASK_ERR(("CrashHandlerTask ENGAPIMEDIAPLAYERDeRegisterClient id[%d] ret_status[0x%X]", id, ret_status));
                        }
#endif /* ENGINE_ENABLE_MEDIAPLAYER_SUPPORT */
                    }

#ifdef SAFEC_LIB_SUPPORT
                    safec_return = strcmp_s((const char*)resource_str[MW_RES_MEDIA_AVCU_SESSION_ID],
                                    (rsize_t)MAX_RESOURCE_STRING, key_value_token, &str_cmp_result);
                    if (safec_return == EOK &&  str_cmp_result == 0) /*"MW_RES_MEDIA_AVCU_SESSION_ID"*/
#else
                    if (0 == strcmp(resource_str[MW_RES_MEDIA_AVCU_SESSION_ID], key_value_token)) /*"MW_RES_MEDIA_AVCU_SESSION_ID"*/
#endif /* SAFEC_LIB_SUPPORT */
                    {
                        key_value_token = strtok_r(NULL, key_value_separator, &end_token);
                        id = (int32_t) strtoul(key_value_token, &ret_ptr, 16);
                        CRASHTASK_INFO(("CrashHandlerTask calling AVCU_API_CleanUp_OnCrash id[%d]", id));
#ifdef FEATURE_NONTS_PLAYBACK
                        sys_status = AVCU_API_SessionCleanUp((uint32_t) id);
                        if (!SYSTEM_STATUS_IS_OK(sys_status))
                        {
                            CRASHTASK_ERR(("CrashHandlerTask AVCU_API_SessionCleanUp sys_status[0x%X]", sys_status));
                        }
#endif /* FEATURE_NONTS_PLAYBACK */
                    }

#ifdef SAFEC_LIB_SUPPORT
                    safec_return = strcmp_s((const char*)resource_str[MW_RES_GFX_SYSTEMUI],
                                    (rsize_t)MAX_RESOURCE_STRING, key_value_token, &str_cmp_result);
                    if (safec_return == EOK &&  str_cmp_result == 0) /*"GFX_SYSTEMUI"*/
#else
                    if (0 == strcmp(resource_str[MW_RES_GFX_SYSTEMUI], key_value_token)) /*"GFX_SYSTEMUI"*/
#endif /* SAFEC_LIB_SUPPORT */
                    {
                        key_value_token = strtok_r(NULL, key_value_separator, &end_token);

                        CRASHTASK_INFO(("CrashHandlerTask calling ENGAPISystemUISetVisible"));

                        ret_status = ENGAPISystemUISetVisible(FALSE);
                        if (ret_status != OK)
                        {
                            CRASHTASK_ERR(("CrashHandlerTask ENGAPISystemUISetVisible id[%d] ret_status[0x%X]", id, ret_status));
                        }

                        ret_status = ENGAPISystemUIStop();
                        if (ret_status != OK)
                        {
                            CRASHTASK_ERR(("CrashHandlerTask ENGAPISystemUIStop id[%d] ret_status[0x%X]", id, ret_status));
                        }
                    }

#ifdef SAFEC_LIB_SUPPORT
                    safec_return = strcmp_s((const char*)resource_str[MW_RES_GFX_CLIENT_HANDLE],
                                    (rsize_t)MAX_RESOURCE_STRING, key_value_token, &str_cmp_result); /*"GFX_CLIENT_HANDLE"*/
                    if (safec_return == EOK &&  str_cmp_result == 0) /*"GFX_CLIENT_HANDLE"*/
#else
                    if (0 == strcmp(resource_str[MW_RES_GFX_CLIENT_HANDLE], key_value_token)) /*"GFX_CLIENT_HANDLE"*/
#endif /* SAFEC_LIB_SUPPORT */
                    {
                        key_value_token = strtok_r(NULL, key_value_separator, &end_token);
                        id = (int32_t) strtoul(key_value_token, &ret_ptr, 16);

                        CRASHTASK_INFO(("CrashHandlerTask MW_RES_GFX_CLIENT_HANDLE id[%d]", id));

                    }

#ifdef SAFEC_LIB_SUPPORT
                    safec_return = strcmp_s((const char*)resource_str[MW_RES_GFX_PLANE_HANDLE],
                                    (rsize_t)MAX_RESOURCE_STRING, key_value_token, &str_cmp_result); /*"GFX_PLANE_HANDLE"*/
                    if (safec_return == EOK &&  str_cmp_result == 0)
#else
                    if (0 == strcmp(resource_str[MW_RES_GFX_PLANE_HANDLE], key_value_token)) /*"GFX_PLANE_HANDLE"*/
#endif /* SAFEC_LIB_SUPPORT */
                    {
                        key_value_token = strtok_r(NULL, key_value_separator, &end_token);
                        plane_handle = (void *)strtoul(key_value_token, &ret_ptr, 16);

                        CRASHTASK_INFO(("CrashHandlerTask MW_RES_GFX_CLIENT_HANDLE plane_handle[0x%X] id[%d]", plane_handle, id));

                        if (id != INVALID_CRASH_HANDLE && plane_handle != (void *)INVALID_CRASH_HANDLE)
                        {
                            ret_status = DavinciService_cleanUpOnCrash(id, plane_handle);
                            if (ret_status != OK)
                            {
                                CRASHTASK_ERR(("CrashHandlerTask DavinciService_cleanUpOnCrash id[%d] plane_handle[0x%X] ret_status[0x%X]", id, plane_handle, ret_status));
                            }
                            id = INVALID_CRASH_HANDLE;
                            plane_handle = (void*)INVALID_CRASH_HANDLE;
                        }

                        APPENGRPCSERVER_SelfDestroyClient();
                    }
                    key_value_token = strtok_r(NULL, key_value_separator, &end_token);
                }
                string_token = strtok_r(NULL, string_separator, &end_str);
            }
        }
        else
        {
            delay = 100; /*1 sec*/
            OSTimeDly(delay); /* sleep as long as possible */
        }
    }

    if (0 != close(fd))
    {
        CRASHTASK_ERR(("CrashHandlerTask not able to close fd[0x%X] err[%d]", fd, errno));
    }

    if (OSSemDestroy(f_media_stop_sem) != OS_NO_ERR)
    {
        CRASHTASK_ERR(("CrashHandlerTask OSSemDestroy f_media_stop_sem Failed"));
    }
    f_media_stop_sem = NULL;
}


#ifdef FEATURE_ANALYTICS_LOGGER
static STATUS ReadConfig(void)
{
    STATUS              ret_val = ERROR;
    uint32_t            int_val = 0;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_OpenFile(CLIENT_CFG_FILE_NAME, &file_handle))
    {
        CRASHTASK_ERR(("readConfig: #### Error #### OpenClientcfgFile () Failed to open file "CLIENT_CFG_FILE_NAME));
        file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    }
    else
    {
        /* reading max failed request config */
        if (SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetIntegerValue(file_handle,
                CRASH_HANDLER_SECTION, DCTAP_UI_MAX_FAILED_REQUESTS, &int_val))
        {
            f_dctap_ui_max_failed_requests = (USHORT)int_val;
        }

        /* reading max restart config */
        if (SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetIntegerValue(file_handle,
                CRASH_HANDLER_SECTION, DCTAP_PROCESS_MAX_RESTARTS, &int_val))
        {
            f_dctap_process_max_restarts = (USHORT)int_val;
        }

        /* reading config to reboot on crash counter */
        if (SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetIntegerValue(file_handle,
                CRASH_HANDLER_SECTION, ENABLE_STB_REBOOT_ON_CRASH_CNTR_IN_STNDBY_MODE, &int_val))
        {
            f_enable_stb_reboot_on_crash_counter_in_standby_mode = (int_val == 1);
        }

        /* reading maximum duration between crashes */
        if (SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetIntegerValue(file_handle,
                CRASH_HANDLER_SECTION, MAXIMUM_DURATION_BETWEEN_RESTARTS, &int_val))
        {
            f_maximum_duration_between_restarts = (USHORT)int_val;
        }

        /* reading config to reboot on standby */
        if (SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetIntegerValue(file_handle,
                CRASH_HANDLER_SECTION, ENABLE_STB_REBOOT_ON_CRASH_CNTR_ON_STANDBY_KEY, &int_val))
        {
            f_enable_stb_reboot_on_crash_counter_on_standby_key = (int_val == 1);
        }

        /* reading config to reboot on standby */
        if (SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetIntegerValue(file_handle,
                CRASH_HANDLER_SECTION, ENABLE_STB_REBOOT_ON_DCTAP_ABOUT_FAILURE, &int_val))
        {
            f_enable_stb_reboot_on_dctap_about_failure = (int_val == 1);
        }

        /* reading config for standby timer */
        if (SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetIntegerValue(file_handle,
                CRASH_HANDLER_SECTION, STANDBY_TIMER_IN_MS, &int_val))
        {
            f_standby_timer_in_ms = int_val;
        }

        /* reading config max duration to avoid logging */
        if (SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetIntegerValue(file_handle,
                CRASH_HANDLER_SECTION, MAX_DURATION_TO_AVOID_LOGGING, &int_val))
        {
            f_max_duration_to_avoid_logging = (USHORT)int_val;
        }

        /* reading config for max number of dctap restarts to notify */
        if (SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetIntegerValue(file_handle,
                CRASH_HANDLER_SECTION, MAX_NUMBER_OF_RESTARTS_TO_NOTIFY, &int_val))
        {
            f_max_number_of_restarts_to_notify = (USHORT)int_val;
        }
        CRASHTASK_INFO(("config read: \n \
                f_dctap_ui_max_failed_requests:[%d]\n \
                f_dctap_process_max_restarts:[%d]\n \
                f_maximum_duration_between_restarts:[%d]\n \
                f_enable_stb_reboot_on_crash_counter_in_standby_mode:[%d]\n \
                f_enable_stb_reboot_on_crash_counter_on_standby_key:[%d]\n \
                f_enable_stb_reboot_on_dctap_about_failure:[%d]\n \
                f_standby_timer_in_ms:[%d]\n \
                f_max_duration_to_avoid_logging:[%d]\n \
                f_max_number_of_restarts_to_notify:[%d]\n",
                    f_dctap_ui_max_failed_requests,
                    f_dctap_process_max_restarts,
                    f_maximum_duration_between_restarts,
                    f_enable_stb_reboot_on_crash_counter_in_standby_mode,
                    f_enable_stb_reboot_on_crash_counter_on_standby_key,
                    f_enable_stb_reboot_on_dctap_about_failure,
                    f_standby_timer_in_ms,
                    f_max_duration_to_avoid_logging,
                    f_max_number_of_restarts_to_notify));

        (void)SYSTEMCONFIG_CloseFile(file_handle);
        ret_val = OK;

    }
    return ret_val;
}

static void LogData(REBOOT_REASON reboot_reason)
{
    int32_t filedes = -1;
    ssize_t bytes = 0;
    crashInfo data = {0};
    struct stat fileStat = {0};
    struct timespec now;
    size_t max_bytes = PLATFORM_ANALYTICS_LOGGER_DEVICE_CONTEXT_MAX_SIZE_IN_BYTES; /* to fix warning */
    size_t max_size = (3 * 1024); /* as there is a limitation in the client event url for 4k. so adding only max of 3k to stackframes */

    if (reboot_reason < HTTP_REQUEST_FAILURE || reboot_reason >= REBOOT_REASON_LAST_VALUE)
    {
        CRASHTASK_ERR(("Invalid reboot reason !!!"));
        return;
    }

    /* read crashinfo.txt file data and add to crash info structure */
    filedes = open(PLATFORM_ANALYTICS_LOGGER_DEVICE_CONTEXT_PATH, O_RDONLY);
    if(filedes >= 0)
    {
        if((fstat(filedes, &fileStat) >= 0) &&
           (fileStat.st_size <= PLATFORM_ANALYTICS_LOGGER_DEVICE_CONTEXT_MAX_SIZE_IN_BYTES))
        {
            bytes = read(filedes, data.deviceContext, max_bytes);
            if(bytes == 0)
            {
                CRASHTASK_ERR(("read[%s] failed",
                                 PLATFORM_ANALYTICS_LOGGER_DEVICE_CONTEXT_PATH));
            }
        }
        close(filedes);
    }
    filedes = -1;
    bytes = 0;
    memset_s(&fileStat, sizeof(fileStat), 0x00, sizeof(fileStat));

    if (reboot_reason == HTTP_REQUEST_FAILURE)
    {
        sprintf(data.stackFrames, REQ_FAILURE_CRASH_MESSAGE, VWSC_UHE_GetDctapReqFailedCounter());
    }
    else if (reboot_reason == PROCESS_RESTART_ON_STANDBY_KEY)
    {
        sprintf(data.stackFrames, RESTART_CRASH_MSG_ON_CRASH_COUNTER_STANDBY_KEY, f_dctap_restart_counter);
    }
    else if (reboot_reason == PROCESS_RESTART_ON_DCTAP_ABOUT_FAILURE)
    {
        sprintf(data.stackFrames, RESTART_CRASH_MSG_ON_DCTAP_ABOUT_FAILURE);
    }
    else if (reboot_reason == PROCESS_RESTART_LOG_EVENT)
    {
        /* read dctap_crash.txt file data and add to crash info structure */
        filedes = open(PLATFORM_ANALYTICS_LOGGER_DCTAP_CRASH_TEXT_PATH, O_RDONLY);
        if(filedes >= 0)
        {
            /* reading the 4k of data. even the file contains more than 4k. */
            bytes = read(filedes, data.stackFrames, max_size);
            close(filedes);
        }
        if(bytes == 0)
        {
            CRASHTASK_ERR(("read[%s] failed", PLATFORM_ANALYTICS_LOGGER_DCTAP_CRASH_TEXT_PATH));
            sprintf(data.stackFrames, "%s", DCTAP_DEFAULT_CRASH_MSG);
        }
        else
        {
            CRASHTASK_INFO(("dctap_crash file before emptying the file with bytes_read:%d",bytes));
            /* empty the file content as data gets reported */
            filedes = open(PLATFORM_ANALYTICS_LOGGER_DCTAP_CRASH_TEXT_PATH, O_RDWR|O_TRUNC);
            if (filedes >= 0)
            {
                CRASHTASK_INFO(("dctap_crash file contents truncated to length 0 "));
                close(filedes);
            }
            else
            {
                CRASHTASK_ERR(("Failed to truncate the file[%s] using open call filedes:%d errno:%d", PLATFORM_ANALYTICS_LOGGER_DCTAP_CRASH_TEXT_PATH, filedes, errno));
            }
        }
        filedes = -1;
        bytes = 0;
    }
    else /* PROCESS_RESTART_ON_CRASH_COUNTER_IN_STANDBY */
    {
        sprintf(data.stackFrames, RESTART_CRASH_MSG_ON_STANDBY, f_dctap_restart_counter);
    }

    filedes = open(PLATFORM_ANALYTICS_LOGGER_CRASH_REPORT_STORAGE_PATH,
             O_RDWR | O_CREAT | O_APPEND, S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP);
    if(filedes < 0)
    {
        CRASHTASK_ERR(("File open failed"));
        return;
    }
    if(fstat(filedes, &fileStat) < 0)
    {
        CRASHTASK_ERR(("fstat failed"));
        close(filedes);
        return;
    }
    if(fileStat.st_size > PLATFORM_ANALYTICS_LOGGER_CRASH_REPORT_MAX_SIZE_IN_BYTES)
    {
        CRASHTASK_ERR(("File Size: %d bytes\n", fileStat.st_size));
        close(filedes);
        return;
    }
    clock_gettime(CLOCK_REALTIME, &now);
    data.timeInSeconds = now.tv_sec;
    data.signal = 0;
    data.pPid = DCTAP;

    CRASHTASK_INFO(("writing %d %d %d %s %s \n", data.pPid, data.signal,
                       data.timeInSeconds, data.stackFrames, data.deviceContext));
    bytes = write(filedes, &data, sizeof(crashInfo));
    if (bytes != sizeof(crashInfo))
    {
        CRASHTASK_ERR(("write failed"));
    }
    close(filedes);
}

static void LogCrashEventOnRestartCounter(void)
{
    ULONG current_crash_time_stamp = 0;

    CRASHTASK_INFO(("LogCrashEventOnRestartCounter()"));

    current_crash_time_stamp = OSTimeGet() / NUMBER_OF_OS_TICKS_PER_SECOND;
    if (f_dctap_last_notified_counter >= 0 && f_dctap_last_notified_counter < f_max_number_of_restarts_to_notify)
    {
        LogData(PROCESS_RESTART_LOG_EVENT);
        f_dctap_last_notified_counter++;
        if (f_dctap_last_notified_counter)
        {
            f_dctap_last_notified_time = current_crash_time_stamp;
        }
    }
    else if (current_crash_time_stamp >= (f_dctap_last_notified_time + f_max_duration_to_avoid_logging))
    {
        LogData(PROCESS_RESTART_LOG_EVENT);
        f_dctap_last_notified_counter = 1;
        f_dctap_last_notified_time = current_crash_time_stamp;
    }
    else
    {
        f_dctap_last_notified_counter++;
        CRASHTASK_INFO(("CRASH WITH IN CONFIGURED TIME. SO NOT LOGGING !!!"));
    }
}

static void RebootSTBOnRestartCounter(void)
{
    ULONG current_crash_time_stamp = 0;
    OPERATING_MODES mode = NORMAL_MODE;

    CRASHTASK_INFO(("RebootSTBOnRestartCounter"));
    /*
        Increment restart counter if current and previous restarts are with in configured duration.
        Reset restart counter if current and previous restarts are not with in configured duration.
    */
    current_crash_time_stamp = OSTimeGet() / NUMBER_OF_OS_TICKS_PER_SECOND;
    if (f_dctap_restart_counter == 0 && f_dctap_last_restart_time == 0) /* first restart store the current time stamp */
    {
        f_dctap_restart_counter++;
    }
    else if ((current_crash_time_stamp - f_dctap_last_restart_time) <= f_maximum_duration_between_restarts)
    {
        f_dctap_restart_counter++;
    }
    else
    {
        f_dctap_restart_counter = 0;
    }

    CRASHTASK_INFO(("INFO: restart counter:[%d] last restart time:[%d] current restart time:[%d]", f_dctap_restart_counter, f_dctap_last_restart_time, current_crash_time_stamp));

    f_dctap_last_restart_time = current_crash_time_stamp;
    APIGetSTBOperatingMode(&mode);

    /* restart STB on configured number of DCTAP restarts. if restart on counter is enabled */
    if (f_enable_stb_reboot_on_crash_counter_in_standby_mode && mode == STANDBY_MODE)
    {
        if ((f_dctap_process_max_restarts > 0) && (f_dctap_restart_counter > f_dctap_process_max_restarts))
        {
            LogData(PROCESS_RESTART_ON_CRASH_COUNTER_IN_STANDBY);
            CRASHTASK_ERR(("\n\nFATAL!!!!! DCTAP IS RESTARTED FOR %d TIMES !! REBOOTING STB !!\n\n", f_dctap_restart_counter));
            APIResetSTB();
        }
    }
}

static size_t HttpHeaderCB(void *ptr, size_t size, size_t nitems, void *prv_data)
{
    CRASHTASK_INFO(("HttpHeaderCB"));
    return (size * nitems);
}

static size_t HttpWriteCB(char *buffer, size_t size, size_t nitems, void *userdata)
{
    CRASHTASK_INFO(("HttpWriteCB ignoring the response data."));
    return (size * nitems);
}

static void HttpAPIAsyncNotificationCB( HTTP_API_Handle_t *session_handle,
                                                    HTTP_API_ASYNC_Event_t event,
                                                    SYSTEM_STATUS status, void *user_data )
{
    ULONG http_code = 0U;
    ULONG dctap_cnt = (ULONG)user_data;

    CRASHTASK_INFO(("DeviceActivationHttpAsyncCB session_handle %p, status 0x%x, event %d, dctap_cnt %d ",
        session_handle, status, event, dctap_cnt));
    f_dctap_req_inprogress = FALSE;

    if (session_handle!= NULL)
    {
        HTTP_API_GetInfo(session_handle, HTTP_API_INFO_RESPONSE_CODE, &http_code);
        CRASHTASK_INFO(("Destroyed session handle %p with http_code %d",session_handle, http_code));

        /*No more info is required from the session, destroying it.*/
        HTTP_API_SessionDestroy(session_handle);

        if (http_code != 200)
        {
            LogData(PROCESS_RESTART_ON_DCTAP_ABOUT_FAILURE);
            CRASHTASK_INFO(("dCTAP about request failed with http_code %d, Trigger STB reboot ", http_code));
            /*
                while going to standby validating the status of dCTAP by querying
                /ctap/about. if there is no response. box will be rebooted.
            */
            APIResetSTB();
        }
    }
}

static void SendDctapAboutRequest(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    HTTP_API_Handle_t *dctap_session_handle = NULL;
    char url[255]={0};
    const USHORT req_header_options_len = 0;

    if(f_dctap_req_inprogress == TRUE)
    {
        CRASHTASK_ERR(("Already dctap about request inprogress, ignore duplicate"));
        return;
    }

    f_dctap_req_inprogress = TRUE;

    sprintf((char*)url,"http://localhost:8000/ctap/about/");
    f_dctap_about_count++;
    CRASHTASK_INFO(("SendDctapAboutRequest with dctap_about_count:%d",f_dctap_about_count));

    if(OK != (status = HTTPCLIENT_API_SendAsyncRequest(
                                    (UBYTE*)url,
                                    HttpAPIAsyncNotificationCB,
                                    HttpWriteCB,
                                    HttpHeaderCB,
                                    HTTP_REQUEST_METHOD_GET,
                                    (ULONG) f_dctap_about_count,
                                    NULL,
                                    req_header_options_len,
                                    &dctap_session_handle)))
    {
        CRASHTASK_ERR(("Sending http request failed. %d",status));
    }
    CRASHTASK_INFO(("SendDctapAboutRequest with session_handle:%p",dctap_session_handle));
}

static STATUS StandbyTimerCallback(TAG param)
{
    OPERATING_MODES mode = NORMAL_MODE;
    f_standby_key_timer_id = API_TIMER_ID_INVALID; /* callback is one time only, need to start timer again when ever needed */

    CRASHTASK_INFO(("StandbyTimerCallback "));
    CRASHTASK_INFO(("DCTAP HTTP failed request counter:[%hu]", VWSC_UHE_GetDctapReqFailedCounter()));
    CRASHTASK_INFO(("DCTAP restart counter:[%lu]", f_dctap_restart_counter));

    APIGetSTBOperatingMode(&mode);
    if (mode != STANDBY_MODE)
    {
        CRASHTASK_INFO(("StandbyTimerCallback STB Operating mode:[%d] So returning", mode));
        return OK;
    }

    /* restart STB, when DCTAP requests fails for configured number of times. */
    if ((f_dctap_ui_max_failed_requests > 0) && (VWSC_UHE_GetDctapReqFailedCounter() > f_dctap_ui_max_failed_requests))
    {
        LogData(HTTP_REQUEST_FAILURE);
        CRASHTASK_ERR(("\n\nFATAL!!!!! DCTAP IS NOT STABLE !! REBOOTING STB !!\n\n"));
        APIResetSTB();
    }

    /* restart STB, when DCTAP restarts for configured number of times. when reboot on standby key is enabled */
    if (f_enable_stb_reboot_on_crash_counter_on_standby_key)
    {
        if ((f_dctap_process_max_restarts > 0) && (f_dctap_restart_counter > f_dctap_process_max_restarts))
        {
            LogData(PROCESS_RESTART_ON_STANDBY_KEY);
            CRASHTASK_ERR(("\n\nFATAL!!!!! DCTAP IS RESTARTED FOR %d TIMES !! REBOOTING STB !!\n\n", f_dctap_restart_counter));
            APIResetSTB();
        }
    }

    /* While going to standby, trigger dctap about check */
    /* Note: This use case(/ctap/about) should be atlast as the reset will happen in http async callback */
    if (f_enable_stb_reboot_on_dctap_about_failure == true)
    {
        SendDctapAboutRequest();
    }

    return OK;
}

void CRASH_HANDLER_HandleErrorOnStandbyKey(void)
{
    OPERATING_MODES mode;

    CRASHTASK_INFO(("CRASH_HANDLER_HandleErrorOnStandbyKey"));

    APIGetSTBOperatingMode(&mode);

    /*  Rebooting of STB should happen only when user is entering to stanby mode.
        at this point of time. mode will not be changed to STANDBY.
        So, returning if the mode is other than NORMAL_MODE.
    */
    if (mode != NORMAL_MODE)
    {
        CRASHTASK_INFO(("CRASH_HANDLER_HandleErrorOnStandbyKey STB Operating mode:[%d] So returning", mode));
        return;
    }

    if (API_TIMER_ID_INVALID != f_standby_key_timer_id)
    {
        CRASHTASK_ERR(("CRASH_HANDLER_HandleErrorOnStandbyKey :: timer already running, id [0x%x]", f_standby_key_timer_id));
    }
    else if(0 >= f_standby_timer_in_ms)
    {
        CRASHTASK_ERR(("CRASH_HANDLER_HandleErrorOnStandbyKey :: Invalid delay [%d], not starting timer.",f_standby_timer_in_ms));
    }
    else
    {
        TIMERUTIL_StartTimer(&f_standby_key_timer_id, f_standby_timer_in_ms, StandbyTimerCallback, NULL);
        CRASHTASK_INFO(("TIMERUTIL_StartTimer will ellapse in :: delay [%d] milliseconds, f_standby_key_timer_id [0x%x]",f_standby_timer_in_ms, f_standby_key_timer_id));
    }
}

void CRASH_HANDLER_SetDctapRestartCounter(void)
{
    CRASHTASK_INFO(("CRASH_HANDLER_SetDctapRestartCounter"));
    LogCrashEventOnRestartCounter();
    RebootSTBOnRestartCounter();
}
#endif /* FEATURE_ANALYTICS_LOGGER */

void InitCrashHandler(void)
{
    if (OSAddTask (CrashHandlerTask, f_priority,
                    f_crash_handle_stack, f_stack_size) != OK)
    {
        CRASHTASK_ERR(("InitCrashHandler creation Failed"));
    }
}
