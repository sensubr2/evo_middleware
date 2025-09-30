/**
 *  Copyright (c) Synamedia Limited 2020
 *
 *  P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 *  The copyright of this code and related documentation together with
 *  any other associated intellectual property rights are vested in
 *  Synamedia Limited and may not be used except in accordance with the terms
 *  of the licence that you have entered into with Synamedia Limited.
 *  Use of this material without an express license from Synamedia Limited
 *  shall be an infringement of copyright and any other intellectual
 *  property rights that may be incorporated with this material.
 */


/**
 *=============
 * AFMTask.cpp
 *=============
 * @brief This File contains Application Framework Manager Task Implementation
 */

#include <unistd.h>
#include <errno.h>

#include "cmaflogger.h"
#include "AFMView.h"
#include "IntentResponse.h"
#include "AFMOsUtils.h"


using namespace cmaf_appframeworkmgr;

/*
 **************************************************************************
 * List of Macros
 **************************************************************************
 */

/* Default Sleep Timeout in Seconds for Application Framework Manager Task */
#define AFM_TASK_DEFAULT_SLEEP_TIMEOUT_IN_SECS          (1)

/*
 **************************************************************************
 * List of Extern Variables
 **************************************************************************
 */
extern int errno;

/*
 **************************************************************************
 * List of Static Variables
 **************************************************************************
 */

/**
 * @brief gMsgBuf, Buffer used receive messages from AFM Task Message Queue.
 */
static char gMsgBuf[AFM_MAX_MSGQ_BUF_SIZE+1];


/*
 **************************************************************************
 * List of Global Function Prototypes
 **************************************************************************
 */

/**
 * @brief TaskAFM - The Main Task of App Framework Mgr. Manages OTT Apps & its states,
 *                  Monitors System Settings & Notifies to OTT Apps,
 *                  Receives App Keys & Sends to OTT Apps,
 *                  Monitors System Notifications & Notifies to Native QML UI App.
 * @param pvData - Contains Instance of App Framework Mgr View.
 * @return NULL.
 */
void *TaskAFM(void *pvData);


/*
 **************************************************************************
 * Global Function Definitions
 **************************************************************************
 */

/**
 * @brief TaskAFM - The Main Task of App Framework Mgr. Manages OTT Apps & its states,
 *                  Monitors System Settings & Notifies to OTT Apps,
 *                  Receives App Keys & Sends to OTT Apps,
 *                  Monitors System Notifications & Notifies to Native QML UI App.
 * @param pvData - Contains Instance of App Framework Mgr View.
 * @return NULL.
 */
void *TaskAFM(void *pvData)
{
    qDebug() << "AFMTask Started";
    AFMView *pAFMViewInstance = static_cast<AFMView *>(pvData); // Instance of AFMView
    AFMOsUtils *pAFMOsUtilInstance = NULL; // Instance of AFM Os Util
    bool isAFMUnInitialized = true; // Flag indicates AFM is uninitialized
    bool isTaskActive = true; // Flag indicates whether task should be active
    bool appResetFlag = false; //Reset app inprogress flag
    eAFM_Status status = AFM_STATUS_FAILED;   //Return Status of Called API

    if (NULL == pAFMViewInstance)
    {
        qWarning() << "Invalid AFM View Instance";
    }
    else
    {
        qTrace() << "AFM Instance" << pAFMViewInstance;
        mqd_t afmMsgQ = (mqd_t)-1; //App Framework Mgr task Msg Queue
        tAFM_EventInfo *eventInfo;  //Event Information
        uint32_t eventSize = 0;     //Expected Event Size
        ssize_t eventRcvSize = 0;   //Received Event Size

        /* Wait till AFM is Initialized */
        while (isAFMUnInitialized)
        {
            /* Check if App Framework Mgr is Initialized */
            if (AFM_INITIALIZED != pAFMViewInstance->getInitStatus())
            {
                qInfo() << "App Framework Mgr Not Initialized. Sleep for "
                        << AFM_TASK_DEFAULT_SLEEP_TIMEOUT_IN_SECS << "Secs";
                sleep(AFM_TASK_DEFAULT_SLEEP_TIMEOUT_IN_SECS);
                continue;
            }

            /* Update AFM UnInitialized Flag */
            isAFMUnInitialized = false;
        }

        /* Create Instance of Os Utils. This is required to Open AFMTask MsgQ */
        if (NULL == pAFMOsUtilInstance)
        {
            pAFMOsUtilInstance = new AFMOsUtils();
            if (NULL == pAFMOsUtilInstance)
            {
                qWarning() << "Invalid AFM OsUtil Instance. Exiting..";

                /* Set Task Active to false, so that it will exit */
                isTaskActive = false;
            }
            else
            {
                qInfo() << "Valid AFM Os Util Instance";

                /* Open AFM Task Message Queue */
                afmMsgQ = pAFMOsUtilInstance->msgQueueOpen(AFM_TASK_MSQ_INDEX);
                if((mqd_t)-1 == afmMsgQ)
                {
                    qWarning() << "Invalid AFM Message Queue. Exiting..";

                    /* Set Task Active to false, so that it will exit */
                    isTaskActive = false;
                }
                else
                {
                    qInfo() << "Valid AFM Message Queue:" << afmMsgQ;
                }
            }
        }

        /* Set Pre-Integrated OTT App Info required for App Diagnostics via AFM RPC Client */
        status = pAFMViewInstance->setOttAppsDiagInfo();
        if(AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to Set Pre-Integrated OTT App Info. Exiting..";

            /* Set Task Active to false, so that it will exit */
            isTaskActive = false;
        }
        else
        {
            qInfo() << "Successfully Set Pre-Integrated OTT App Info required for App Diagnostics.";

            /* AFM ready to handle settings notification.Inform middleware to initiate the same */
            status = pAFMViewInstance->enableBootupSettingsNotification();
            if(AFM_STATUS_SUCCESS != status)
            {
                qWarning() << "Failed to enable settings notification with middleware.. Exiting";
                /* Set Task Active to false, so that it will exit */
                isTaskActive = false;
            }
            else
            {
                qInfo() << "Successfully enabled settings notification";
            }
        }

        /* Run till AFMTask is Active */
        while (isTaskActive)
        {
             /* App Start Request Event Info */
            tAFM_AppStartEventInfo appStartEventInfo
                = {AFM_APP_ID_INVALID, {0}, AFM_REQUEST_TYPE_INTENT};
            /* App Payload Request Event Info */
            tAFM_AppPayloadEventInfo appPayloadEventInfo
                = {AFM_APP_ID_INVALID, AFM_APP_PAYLOAD_TYPE_INVALID,{0}};
            /* App Stop Request Event Info */
            tAFM_AppStopEventInfo appStopEventInfo
                = {AFM_APP_ID_INVALID, AFM_APP_STATE_NOT_RUNNING, AFM_APP_EXIT_REASON_RESERVED, AFM_REQUEST_TYPE_DBUS};
            /* App State Change Ack Info */
            tAFM_AppStateChangeAckInfo appStateChangeAckInfo
                = {AFM_APP_ID_INVALID, AFM_APP_STATE_NOT_RUNNING, AFM_APP_EXIT_REASON_RESERVED};
            tAFM_KeyEventInfo keyEventInfo = {0, AFM_KEY_INVALID}; //Key Event Information
            tAFM_SysStateNotifyInfo sysStatusEventInfo; //System Status Event Information
            tAFM_STBSettingChangeEventInfo stbSettingChangeInfo = {{0}, {0}}; //STB Settings Information
            /* App Settings Changed Event Information */
            tAFM_AppSettingChangeEventInfo appSettingChangeInfo = {AFM_APP_ID_INVALID, {0}, {0}};
            tAFM_AppResetInfo appResetEventInfo = {AFM_APP_RESET_MODE_INVALID, AFM_APP_ID_INVALID};
            tAFM_SystemRequestInfo sysReqInfo = {{0}, {0}, {0}};

            /* Clear System Status Notification Event Information */
            memset(&sysStatusEventInfo, 0, sizeof(sysStatusEventInfo));

            /* Clear Event Info before receiving New Event */
            eventSize = AFM_MAX_MSGQ_BUF_SIZE + 1;
            eventRcvSize = 0;

            /* Receiving New Event */
            eventRcvSize = pAFMOsUtilInstance->msgQueueReceive(afmMsgQ, gMsgBuf, eventSize);
            if (0 >= eventRcvSize)
            {
                qWarning() << "Invalid AFM Message Received. Error Details "
                           << errno << ":" << strerror(errno);
                continue;
            }

            eventInfo = (tAFM_EventInfo *)gMsgBuf;
            qTrace() << "Received Event Id:" << eventInfo->m_eventId << " App Reset Flag: " << appResetFlag;

            if ((appResetFlag) && (eventInfo->m_eventId != AFM_EVENT_RESET_APP_ACK))
            {
                qWarning() << "APPs Reset is in progress not able to handle this event id" << eventInfo->m_eventId;
                continue;
            }

            /* Perform action based on the event id */
            switch(eventInfo->m_eventId)
            {
                /* Handle AFM_EVENT_START_APP Event */
                case AFM_EVENT_START_APP:
                {
                    /* Update AppStart Request Event Info */
                    appStartEventInfo = eventInfo->m_eventPayload.m_appStartEventData;
                    /* handle App Start Request */
                    pAFMViewInstance->handleAppStartRequest(appStartEventInfo);
                }
                break;

                /* Handle AFM_EVENT_SEND_APP_PAYLOAD  Event */
                case AFM_EVENT_SEND_APP_PAYLOAD:
                {
                    /* Updated App Payload Request Event Info */
                    appPayloadEventInfo = eventInfo->m_eventPayload.m_appPayloadEventData;
                    /* handle App Payload Request (Updated Dial Launch Param) */
                    pAFMViewInstance->handleAppPayloadRequest(appPayloadEventInfo);
                }
                break;

                /* Handle AFM_EVENT_STOP_APP Event */
                case AFM_EVENT_STOP_APP:
                {
                    /* Update AppStop Request Event Info */
                    appStopEventInfo = eventInfo->m_eventPayload.m_appStopEventData;
                    /* handle App Stop Request */
                    pAFMViewInstance->handleAppStopRequest(appStopEventInfo);
                }
                break;

                /* Handle AFM_EVENT_LOW_RESOURCE_RESOLVED Event */
                case AFM_EVENT_LOW_RESOURCE_RESOLVED:
                {
                    pAFMViewInstance->handleLowResourceResolved();
                }
                break;

                /* Handle AFM_EVENT_SUSPEND_APPS_ON_BOOTUP Event */
                case AFM_EVENT_SUSPEND_APPS_ON_BOOTUP:
                {
                    /* handle Suspend Apps Request on BootUp */
                    pAFMViewInstance->handleSuspendAppsOnBootUpRequest();
                }
                break;

                /* Handle AFM_EVENT_APP_STATE_CHANGE_ACK Event */
                case AFM_EVENT_APP_STATE_CHANGE_ACK:
                {
                    /* Update AppState Change Ack Info */
                    appStateChangeAckInfo = eventInfo->m_eventPayload.m_appStateChngAckData;
                    /* handle App State Change Request */
                    pAFMViewInstance->handleAppStateAck(appStateChangeAckInfo);
                }
                break;

                /* Handle AFM_EVENT_HANDLE_RCU_KEY Event */
                case AFM_EVENT_HANDLE_RCU_KEY:
                {
                    /* Update Key Event Info */
                    keyEventInfo = eventInfo->m_eventPayload.m_keyEventData;
                    /* handle Key Event */
                    pAFMViewInstance->handleKeyEvent(keyEventInfo);
                }
                break;

                /* Handle AFM_EVENT_REPORT_STB_SETTINGS_CHANGE Event */
                case AFM_EVENT_REPORT_STB_SETTINGS_CHANGE:
                {
                    /* Update Reported STB Settings Changed Event Info */
                    stbSettingChangeInfo = eventInfo->m_eventPayload.m_stbSettingChngEventData;
                    /* Handle Reported STB Settings Change Event */
                    pAFMViewInstance->handleReportedSTBSettingsChange(stbSettingChangeInfo);
                }
                break;

                /* Handle AFM_EVENT_REPORT_APP_SETTINGS_CHANGE Event */
                case AFM_EVENT_REPORT_APP_SETTINGS_CHANGE:
                {
                    /* Update Reported App Settings Changed Event Info */
                    appSettingChangeInfo = eventInfo->m_eventPayload.m_appSettingChngEventData;
                    /* Handle Reported App Settings Change Event */
                    pAFMViewInstance->handleReportedAppSettingsChange(appSettingChangeInfo);
                }
                break;

                /* Handle AFM_EVENT_BOOTUP_STB_SETTINGS_ACQUIRE_COMPLETE Event */
                case AFM_EVENT_BOOTUP_STB_SETTINGS_ACQUIRE_COMPLETE:
                {
                    /* There is no Event Data for this Event. So Ignore Event Data */
                    /* Handle BootUp STB Settings Acquire Completed Event */
                    pAFMViewInstance->handleBootUpSTBSettingsAcquireCompletedEvent();
                }
                break;

                /* Handle AFM_EVENT_HANDLE_SYSTEM_STATUS_NOTIFICATION Event */
                case AFM_EVENT_HANDLE_SYSTEM_STATUS_NOTIFICATION:
                {
                    /* Update System Status Notification Event Info */
                    sysStatusEventInfo = eventInfo->m_eventPayload.m_sysStatusNotifyInfo;
                    /* handle System Status Event */
                    pAFMViewInstance->handleSystemStatusEvent(sysStatusEventInfo);
                }
                break;

                /* Handles AFM_EVENT_SYSTEM_REQUEST event */
                case AFM_EVENT_SYSTEM_REQUEST:
                {
                    eAFM_Status status = AFM_STATUS_FAILED;   //Return Status of Called API
                    /* Update system request event info */
                    sysReqInfo = eventInfo->m_eventPayload.m_systemRequestInfo;
                    /* Handle System Request Event */
                    status = pAFMViewInstance->handleSystemRequest(sysReqInfo);
                    if (AFM_STATUS_SUCCESS != status)
                    {
                        qWarning() << "handleSystemRequest Failed with error status: " << status;
                    }
                }
                break;


                /* Handle AFM_EVENT_RESET_APPS Event */
                case AFM_EVENT_RESET_APPS:
                {
                    eAFM_Status status = AFM_STATUS_FAILED;   //Return Status of Called API
                    /* Handled Reset for All supported APPs. Future use - Need to support for single apps*/
                    appResetEventInfo = eventInfo->m_eventPayload.m_appResetEventInfo;
                    status = pAFMViewInstance->handleAppResetEvent(appResetEventInfo, appResetFlag);
                    if (AFM_STATUS_SUCCESS != status)
                    {
                        qWarning() << "Failed to Reset all APPs status: " << status;
                    }
                }
                break;

                /* Handle AFM_EVENT_RESET_APP_ACK Event */
                case AFM_EVENT_RESET_APP_ACK:
                {
                    eAFM_Status status = AFM_STATUS_FAILED;   //Return Status of Called API
                    appResetEventInfo = eventInfo->m_eventPayload.m_appResetEventInfo;
                    status = pAFMViewInstance->handleAppResetEventAck(appResetEventInfo, appResetFlag);
                    if (AFM_STATUS_SUCCESS != status)
                    {
                        qWarning() << "Failed to acknowledge APPs Reset status: " << status;
                    }
                }
                break;

                case AFM_EVENT_HANDLE_PROVISION_STATUS_NOTIFICATION:
                {
                    /* handle Provision Status Event */
                    pAFMViewInstance->handleProvisionStatusEvent(eventInfo->m_eventPayload.m_provisionStatusInfo);
                }
                break;
#ifdef ENABLE_AVS
                case AFM_EVENT_HANDLE_VC_NOTIFICATION:
                {
                    /* handle Voice Controller notfications */
                    pAFMViewInstance->handleVCNotification(eventInfo->m_eventPayload.m_VCNotificationInfo.m_VCData);
                }
                break;
#endif
                default:
                {
                    qDebug() << "UnHandled Event Id:" << eventInfo->m_eventId;
                }
                break;
            } /* End of switch (Event ID) */

        }

        status = pAFMOsUtilInstance->msgQueueClose(&afmMsgQ);
        if(AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to Close AFM Message Queue.";
        }
    }


    if (NULL != pAFMOsUtilInstance)
    {
        delete pAFMOsUtilInstance;
    }

    qInfo() << "AFM Task Exited";
    return NULL;
}

