/******************************************************************************
*
* Copyright (c) Cisco Systems Inc. 2018
*
* P R O P R I E T A R Y  &  C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with any other
* associated intellectual property rights are vested in Cisco Systems and may
* not be used except in accordance with the terms of the license that you have
* entered into with Cisco Systems Inc.. Use of this material without an express
* license from Cisco Systems Inc. shall be an infringement of copyright and any
* other intellectual property rights that may be incorporated with this
* material.
*
********************************************************************************
*
* Project Name     : IVP
* Task/Module Name : IVP Analytics Logging Client
* File Name        : misc_event_logger.c
* Author           : Rajath Pai
* Description      : This file is for logging the following events:
*                    - Tuner Status (LOCKED/NOT LOCKED)
*                    - Standby ON/OFF
*                    - Power ON
*
*******************************************************************************/
/* System specific headers */
#include <time.h>
#include <stdio.h>
#include <string.h>

#include "middleware_headers.h"

#include "logger_dbus_init.h"
#include "event_logger.h"

#include "logger_debug.h"

#define TUNER_MSG_INFO_LENGTH 35

#define EMPTY_URL_BUF '\0'
#define WAITING_ROOM_TIMEOUT_INTERVAL_IN_MS (5*1000)

/* Gets the SERVICE_REF structure data from service triplet value */
#define DP_GET_SERVICE_REF(triplet, serv_ref) \
    serv_ref->original_network_id = (triplet & 0x000000000000FFFFLL);\
    serv_ref->transport_stream_id = ((triplet & 0x00000000FFFF0000LL)>>16);\
    serv_ref->service_id = ((triplet & 0x0000FFFF00000000LL)>>32);

typedef struct _WAITING_ROOM_LOG_INFO_
{
    BOOLEAN inWaitingRoom;
    USHORT waitingTime;
    USHORT retryCount;
    BOOLEAN isDisplayedToUser;
} WAITING_ROOM_LOG_INFO;

static NWM_CONNECTION_STATUS_CLIENT handler;
static BOOLEAN isStbInStandby = FALSE;
static WAITING_ROOM_LOG_INFO f_waiting_room_log_info = {};
static uintptr_t f_waiting_room_timer_id = API_TIMER_ID_INVALID;

static void WaitingRoomTimerCallback(ULONG timer_id, TAG param);
/* this timer is required to synchronise the data which needs
   to be passed for logging. isDisplayedTouser(yes/no) needs to be passed
   for logging if popup is diplayed to user. so this field comes from QML
   and update the variable to true. if popup display's to user */
static void StartWaitingRoomTimer(void);

/********** Tuner related logging (SIGNAL status) BEGIN **********/
static void TunerStatusCallback(SIGNAL_LOCK_INFO *signal_lock_info)
{
    char           msg[TUNER_MSG_INFO_LENGTH] = {0};
    static BOOLEAN signalFailed               = FALSE;
    CONTEXT_ID     primary_ctx_id             = CONTEXT_ID_INVALID;

    LOGGER_ENTRY_DBG();

    if ((NULL == signal_lock_info)
            || (OK != ENGAPIContextGetPrimaryContextID(&primary_ctx_id))
            || (primary_ctx_id != signal_lock_info->context_id))
    {
        LOGGER_DBG(("Ignoring secondary context TunerStatus notification"));
        return;
    }

    LOGGER_DBG(("TunerStatusCallback : Tuner ID [0], Locked Status [%d] ", signal_lock_info->tuning_status));

    snprintf((char*)msg, TUNER_MSG_INFO_LENGTH, "#tuner=0");

    // SIGNAL_REGAINED is to be logged only when preceded with SIGNAL_FAILURE.
    if ((signal_lock_info->tuning_status == TUNING_STATUS_LOCKED) && signalFailed)
    {
        LOGGER_DBG(("IVP logger - TunerStatusCallback : Signal Locked "));
        NotifyLoggingEvent("BOOT", "SIGNAL_REGAINED", INFO, msg);
        signalFailed = FALSE;
    }
    else if(signal_lock_info->tuning_status == TUNING_STATUS_NOT_LOCKED)
    {
        LOGGER_DBG(("IVP logger - TunerStatusCallback : No Signal"));
        NotifyLoggingEvent("BOOT", "SIGNAL_FAILURE", INFO, msg);
        signalFailed = TRUE;

        // Notify SWITCH OUT due to signal failure.
        NotifySignalFailure();
    }

    LOGGER_EXIT_DBG();
    return;
}

static void PowerOnStatusCallback(void)
{
    NVRAM_GENERAL_SETTINGS nvramData = {0};
    char uiLang[LANG_CODE_STR_LEN+1] = {0};
    char msg[LANG_LOG_LENGTH] = {0};

    LOGGER_ENTRY_DBG();

    if (OK == STORAGE_API_GetGeneralSettings(&nvramData))
    {
        if (ERR_IS_OK(strncpy_s((char *)uiLang, LANG_CODE_STR_LEN + 1,
                                 (const char *)nvramData.box_language.lang,
                                 sizeof(nvramData.box_language.lang))))
        {
            LOGGER_DBG(("ui language [%s]", (const char *)uiLang));
            snprintf((char *)msg, LANG_LOG_LENGTH, "%s%s", "#lang=", uiLang);
        }
    }
    else
    {
        LOGGER_ERROR_DBG(("STORAGE_API_GetGeneralSettings failed! " \
                                "ui language will be empty!!"));
    }

    LOGGER_DBG(("PowerOnStatusCallback: POWERED ON"));
    NotifyLoggingEvent("BOOT", "STB_POWER_ON", INFO, msg);

    LOGGER_EXIT_DBG();
    return;
}

/********** Notify Device Mode update for logging **********/
static void NotifyDeviceModeCallback(const ULONG devModeType)
{
    char msg[DEV_MODE_LENGTH] = {0};
    size_t sizeN = 0;

    LOGGER_ENTRY_DBG();

    LOGGER_DBG(("NotifyDeviceModeCallback : devModeType [%d]", devModeType));

    switch(devModeType)
    {
        case SATELLITE_FRONTEND:
        {
            sizeN = strnlen_s("dth", DEV_MODE_LENGTH);
            strncpy_s((char*)msg, DEV_MODE_LENGTH, "dth", sizeN);
        }
        break;

        case IP_FRONTEND:
        {
            sizeN = strnlen_s("ipMDU", DEV_MODE_LENGTH);
            strncpy_s((char*)msg, DEV_MODE_LENGTH, "ipMDU", sizeN);
        }
        break;

        case OTT_FRONTEND:
        {
            sizeN = strnlen_s("iptvUnicast", DEV_MODE_LENGTH);
            strncpy_s((char*)msg, DEV_MODE_LENGTH, "iptvUnicast", sizeN);
        }
        break;

        default:
        {
            LOGGER_DBG(("NotifyDeviceModeCallback : Wrong Device Mode Type"));
            goto EXIT;
        }
    }

    NotifyLoggingEvent("BOOT", "STB_DEV_MODE", INFO, msg);

EXIT:
    LOGGER_EXIT_DBG();
    return;
}

STATUS SignalLockStatusLoggerInit()
{
    STATUS status = ERROR;

    LOGGER_ENTRY_DBG();

    status = ENGAPITransportStreamRegSgnlLckHndl_IVPLogger(TunerStatusCallback);

    if (status == OK)
    {
        LOGGER_DBG(("ENGAPITransportStreamRegSgnlLckHndl_IVPLogger SUCCESS"));
    }
    else
    {
        LOGGER_DBG(("ENGAPITransportStreamRegSgnlLckHndl_IVPLogger FAILURE"));
    }

    LOGGER_EXIT_DBG();
    return status;
}

STATUS PowerOnStatusLoggerInit()
{
    STATUS status = ERROR;

    LOGGER_ENTRY_DBG();

    status = ENGAPIAppStateRegisterMWInitHandler(PowerOnStatusCallback);

    if (status == OK)
    {
        LOGGER_DBG(("ENGAPIAppStateRegisterMWInitHandler SUCCESS"));
    }
    else
    {
        LOGGER_DBG(("ENGAPIAppStateRegisterMWInitHandler FAILURE"));
    }

    LOGGER_EXIT_DBG();
    return status;
}

STATUS DepModeLoggerInit()
{
    STATUS status = ERROR;

    LOGGER_ENTRY_DBG();

    status = ENGAPIStorageSettingsRegisterDepModeHandler(NotifyDeviceModeCallback);

    if (status == OK)
    {
        LOGGER_DBG(("ENGAPIStorageSettingsRegisterDepModeHandler SUCCESS"));
    }
    else
    {
        LOGGER_DBG(("ENGAPIStorageSettingsRegisterDepModeHandler FAILURE"));
    }

    LOGGER_EXIT_DBG();
    return status;
}

/* In waiting room, logging service should not report CER events to IVPA,
 * until Waiting room exit event arrives. So making STB disconnected
 * state in waiting room and stores only waiting room events. Once
 * waiting room exit, then moving into STB connected state.*/
STATUS WaitingRoomLoggerInit()
{
    STATUS status = ERROR;

    LOGGER_ENTRY_DBG();

    status = VWS_NWM_RegisterWaitingRoomStatusHandler(NotifyWaitingRoomStatus);

    if (status == OK)
    {
        LOGGER_DBG(("VWS_NWM_WaitingRoomRegisterHandler SUCCESS"));
    }
    else
    {
        LOGGER_DBG(("VWS_NWM_WaitingRoomRegisterHandler FAILURE"));
    }

    LOGGER_EXIT_DBG();
    return status;
}

STATUS ConnectionStatusLoggerInit()
{
    STATUS status = ERROR;
    size_t sizeN = 0;

    LOGGER_ENTRY_DBG();

    handler.notify_retry_status = FALSE;
    sizeN = strnlen_s("IVPA", VWS_NWM_CLIENT_NAME_MAX_SIZE);
    strncpy_s((char *)handler.client_name, VWS_NWM_CLIENT_NAME_MAX_SIZE,
                      "IVPA", sizeN);
    handler.callback = NotifyConnectionStatusChange;

    status = VWS_NWM_RegisterConnectionStatusHandler(handler);

    if (status == OK)
    {
        LOGGER_DBG(("VWS_NWM_RegisterConnectionStatusHandler SUCCESS"));
    }
    else
    {
        LOGGER_DBG(("VWS_NWM_RegisterConnectionStatusHandler FAILURE"));
    }

    LOGGER_EXIT_DBG();
    return status;
}

void SignalLockStatusLoggerDeInit()
{
    STATUS status = ERROR;

    LOGGER_ENTRY_DBG();

    status = ENGAPITransportStreamDeregSgnlLckHndl_IVPLogger();

    if (status == OK)
    {
        LOGGER_DBG(("ENGAPITransportStreamDeregSgnlLckHndl_IVPLogger SUCCESS"));
    }
    else
    {
        LOGGER_DBG(("ENGAPITransportStreamDeregSgnlLckHndl_IVPLogger FAILURE"));
    }

    LOGGER_EXIT_DBG();
}

void DepModeLoggerDeInit()
{
    STATUS status = ERROR;

    LOGGER_ENTRY_DBG();

    /* Passing NULL for Deregister */
    status = ENGAPIStorageSettingsRegisterDepModeHandler(NULL);

    if (status == OK)
    {
        LOGGER_DBG(("ENGAPIStorageSettingsRegisterDepModeHandler SUCCESS"));
    }
    else
    {
        LOGGER_DBG(("ENGAPIStorageSettingsRegisterDepModeHandler FAILURE"));
    }

    LOGGER_EXIT_DBG();
}

void WaitingRoomLoggerDeInit()
{
    STATUS status = ERROR;

    LOGGER_ENTRY_DBG();

    /* Passing NULL for Deregister */
    status = VWS_NWM_RegisterWaitingRoomStatusHandler(NULL);

    if (status == OK)
    {
        LOGGER_DBG(("VWS_NWM_WaitingRoomRegisterHandler SUCCESS"));
    }
    else
    {
        LOGGER_DBG(("VWS_NWM_WaitingRoomRegisterHandler FAILURE"));
    }

    LOGGER_EXIT_DBG();
}

void ConnectionStatusLoggerDeInit()
{
    STATUS status = ERROR;

    LOGGER_ENTRY_DBG();

    /* Passing NULL for Deregister */
    handler.callback = NULL;
    status = VWS_NWM_RegisterConnectionStatusHandler(handler);

    if (status == OK)
    {
        LOGGER_DBG(("VWS_NWM_RegisterConnectionStatusHandler SUCCESS"));
    }
    else
    {
        LOGGER_DBG(("VWS_NWM_RegisterConnectionStatusHandler FAILURE"));
    }

    LOGGER_EXIT_DBG();
}

/**********  Tuner related logging (SIGNAL status) END  **********/

/******* Power mode (STANDBY, POWER) related logging  BEGIN *******/
void NotifyStandbyModeChange(OPERATING_MODES mode)
{
    LOGGER_ENTRY_DBG();

    NVRAM_GENERAL_SETTINGS nvramData = {0};
    char uiLang[LANG_CODE_STR_LEN+1] = {0};
    char msg[LANG_LOG_LENGTH] = {0};

    if (OK  == STORAGE_API_GetGeneralSettings(&nvramData))
    {
        if (ERR_IS_OK(strncpy_s((char *)uiLang, LANG_CODE_STR_LEN + 1,
                                 (const char *)nvramData.box_language.lang,
                                 sizeof(nvramData.box_language.lang))))
        {
            LOGGER_DBG(("ui language [%s]", (const char *)uiLang));
            snprintf((char *)msg, LANG_LOG_LENGTH, "%s%s", "#lang=", uiLang);
        }
    }
    else
    {
        LOGGER_ERROR_DBG(("STORAGE_API_GetGeneralSettings failed! " \
                                "ui language will be empty!!"));
    }

    switch (mode)
    {
        case NORMAL_MODE:
            if(TRUE == isStbInStandby)
            {
                /* Device exited standby. */
                LOGGER_DBG(("NotifyStandbyModeChange: NORMAL mode - " \
                                                 "box is not in STANDBY"));
                NotifyLoggingEvent("BOOT", "STB_STANDBY_OUT", INFO, msg);
                isStbInStandby = FALSE;
            }
            break;

        case STANDBY_MODE:
        case SHUTDOWN_MODE:
        case PASSIVE_STANDBY_MODE:
            /* Device entered standby. */
            LOGGER_DBG(("NotifyStandbyModeChange: STANDBY mode - " \
                                                  "box is in STANDBY"));
            NotifyLoggingEvent("BOOT", "STB_STANDBY_IN", INFO, msg);
            isStbInStandby = TRUE;
            break;

        default:
            LOGGER_DBG(("NotifyStandbyModeChange: Wrong mode - " \
                            "incorrect status"));
            break;
    }

    LOGGER_EXIT_DBG();
}
/*******   Power mode (STANDBY, POWER) related logging  END  *******/

// Logging of UI Language Change Event.
void NotifyUILanguageChange(char *displayLanguage)
{
    LOGGER_ENTRY_DBG();

    char msg[LANG_LOG_LENGTH] = {0};
    char uiLang[LANG_CODE_STR_LEN+1] = {0};

    if (displayLanguage != NULL)
    {
        if (ERR_IS_OK(strncpy_s((char *)uiLang, LANG_CODE_STR_LEN + 1,
                          (const char *)displayLanguage, LANG_CODE_STR_LEN)))
        {
            LOGGER_DBG(("displayLanguage changed to [%s]", uiLang));
            snprintf((char*)msg, LANG_LOG_LENGTH, "#lang=%s", uiLang);
            NotifyLoggingEvent("BOOT", "DEVICE_SYSTEM_LANGUAGE_CHANGED", INFO, msg);
        }
    }

    LOGGER_EXIT_DBG();
}

void SendApplaunchFailureEvent(_in_ char* eventDetails)
{
    NotifyLoggingEvent("APPS", "APP_LAUNCHED", INFO, eventDetails);
}

void SetWaitingRoomIsDisplayedToUser(BOOLEAN isDisplayedToUser)
{
    LOGGER_DBG(("setting f_waiting_room_log_info.isDisplayedToUser:%d", isDisplayedToUser));
    f_waiting_room_log_info.isDisplayedToUser = isDisplayedToUser;
}

static void WaitingRoomTimerCallback(ULONG timer_id, TAG param)
{
    char msg[WAITING_ROOM_LOG_LENGTH] = {0};

    if (f_waiting_room_log_info.inWaitingRoom)
    {
        snprintf((char*)msg, WAITING_ROOM_LOG_LENGTH,
            "#waitingTime=%d#isDisplayedToUser=%s",
            f_waiting_room_log_info.waitingTime,
            (f_waiting_room_log_info.isDisplayedToUser ? "YES" : "NO"));
        NotifyLoggingEvent("BOOT", "WAITINGROOM_ENTRY", INFO, msg);
    }
    else
    {
        LOGGER_DBG(("Not in waiting room.this is not expected!"));
    }
}

static void StartWaitingRoomTimer(void)
{
    STATUS status = ERROR;

    LOGGER_ENTRY_DBG();

    /* stop/clear the timer if exists */
    if (API_TIMER_ID_INVALID != f_waiting_room_timer_id)
    {
        status = APIClearTimerCallback((ULONG)f_waiting_room_timer_id);
        f_waiting_room_timer_id = API_TIMER_ID_INVALID;
        LOGGER_DBG(("timer cleared with status:%x", status));
    }

    if (OK == APISetTimerCallback((ULONG)WAITING_ROOM_TIMEOUT_INTERVAL_IN_MS,
        NULL, WaitingRoomTimerCallback, (ULONG *)&f_waiting_room_timer_id))
    {
        LOGGER_DBG(("f_waiting_room_timer_id [%u] wait_time = %d Milli Seconds", f_waiting_room_timer_id, WAITING_ROOM_TIMEOUT_INTERVAL_IN_MS));
    }
    else
    {
        LOGGER_ERROR_DBG(("setting timer failed!"));
    }
    LOGGER_EXIT_DBG();
}

void NotifyWaitingRoomStatus(BOOLEAN inWaitingRoom, USHORT waitingTime, USHORT retryCount)
{
    LOGGER_ENTRY_DBG();

    char msg[WAITING_ROOM_LOG_LENGTH] = {0};

    switch (inWaitingRoom)
    {
        case TRUE:
            /*
                storing info in global variable and will be read once timer expires.
                before expiry if the waiting room popup is displayed to user the
                isDisplayedToUser flag will be updated to true else "NO" will
                be logged in IVPA/CER
            */
            f_waiting_room_log_info.inWaitingRoom = inWaitingRoom;
            f_waiting_room_log_info.waitingTime = waitingTime;
            f_waiting_room_log_info.retryCount = retryCount;
            f_waiting_room_log_info.isDisplayedToUser = FALSE;
            StartWaitingRoomTimer();
            break;

        case FALSE:
            snprintf((char*)msg, WAITING_ROOM_LOG_LENGTH, "#timeSpentInWaitingRoom=%d#"
                             "waitingRoomExitRetryCount=%d", waitingTime,
                              retryCount);
            NotifyLoggingEvent("BOOT", "WAITINGROOM_EXIT", INFO, msg);
            f_waiting_room_log_info.isDisplayedToUser = FALSE;
            break;
    }

    LOGGER_EXIT_DBG();
}

void NotifyConnectionStatusChange(VWS_NWM_CONN_STATUS connStatus, VWS_NWM_CONN_ERROR_INFO *connInfo)
{
    LOGGER_ENTRY_DBG();

    char msg[CONN_INFO_LOG_LENGTH] = {0};

    switch (connStatus)
    {
        case VWS_NWM_CONN_STATUS_CONNECTED:
            if (NULL != connInfo->conn_reason)
            {
                snprintf((char*)msg, CONN_INFO_LOG_LENGTH, "#connectReason=%s",
                                   connInfo->conn_reason);
            }
            NotifyLoggingEvent("BOOT", "STB_CONNECT", INFO, msg);
            break;

        case VWS_NWM_CONN_STATUS_DISCONNECTED:
            if (EMPTY_URL_BUF == connInfo->urlbuf[0])
            {
                // NWM sends empty URL for IP Address Lost
                snprintf((char*)msg, CONN_INFO_LOG_LENGTH, "#url=IPAddressLost");
            }
            else
            {
                snprintf((char*)msg, CONN_INFO_LOG_LENGTH, "#url=%s", connInfo->urlbuf);
            }
            NotifyLoggingEvent("BOOT", "STB_DISCONNECT", INFO, msg);
            break;

        case VWS_NWM_CONN_STATUS_NONE:
        case VWS_NWM_CONN_STATUS_LAST:
        default:
            LOGGER_DBG(("NotifyConnectionStatusChange: Not Applicable"));
            break;
    }

    LOGGER_EXIT_DBG();
}

void GetServiceKeyUsingServiceId(_out_ char* serviceKey, _in_ const unsigned long long serviceId)
{
    char msg[MAX_TEMP_STRING_LENGTH] = {0U};
    DVB_EVENT_REF srv_ref = {0U};
    SYSTEM_STATUS api_status = DP_API_STATUS_NOT_OK;

    LOGGER_ENTRY_DBG();
    LOGGER_DBG(("serviceId:0x%llx received", serviceId));

    if (serviceId != 0)
    {
        DP_GET_SERVICE_REF(serviceId, (&srv_ref))
        LOGGER_DBG(("serviceId:0x%llx Network:%x Transport:%x Service:%llx",
            serviceId, srv_ref.original_network_id, srv_ref.transport_stream_id,
            srv_ref.service_id));

        api_status = DPPService_API_GetServiceKeyByDVBRef(&srv_ref, msg);
        if(DP_API_STATUS_OK != api_status)
        {
            LOGGER_ERROR_DBG(("failed to convert DVB triplet to service key. status 0x%x serviceId:0x%llx", api_status, serviceId));
            /*send the serviceId itself as output */
            snprintf((char*)serviceKey, MAX_TEMP_STRING_LENGTH, "#serviceId=%lld", serviceId);
        }
        else
        {
            snprintf((char*)serviceKey, MAX_TEMP_STRING_LENGTH, "#serviceId=%s", msg);
        }
        LOGGER_DBG(("Retrieved serviceKey[%s] for serviceId:0x%llx",serviceKey, serviceId));
    }
    else
    {
        LOGGER_ERROR_DBG(("Invalid serviceId:0x%llx received", serviceId));
    }

    LOGGER_EXIT_DBG();
}

