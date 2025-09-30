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
 * AFM.cpp
 *=============
 * @brief This File contains Application Framework Manager Functionalities like
 *        handling Launch/Exit/Suspend Request of Applications,
 *        handling of IR/FP Keys and sending them to Primary Applications,
 *        handling of system setting notification and sending them to Pre-Integrated OTT Applications,
 *        handling of system notifications and exiting Primary Application on Critical Notification.
 */

#include <unistd.h>

#include <QList>
#include <QVector>
#include <QJsonObject>

#include "cmaflogger.h"
#include "AFMView.h"
#include "IntentResponse.h"
#include "AFMUtils.h"
#include "LaunchParameter.h"
#include "SettingsAndSystemStatusUtils.h"
#include "safe_lib.h"
#include "AFMConfigDefs.h"

/*
 **************************************************************************
 * List of Macros
 **************************************************************************
 */

namespace cmaf_appframeworkmgr
{

/*
 **************************************************************************
 * List of Private Function Implementation
 **************************************************************************
 */


/**
 * @brief processAppStateRequest - Processes App State Request like Launch/StateChange for given Application.
 * @param appStateChangeInfo - Contains App State Information
 * @return None.
 */
eAFM_Status AFMView::processAppStateRequest(tAFM_AppStateChangeInfo appStateChangeInfo)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;   //Return Status of this API
    eAFM_Status status = AFM_STATUS_FAILED;   //Return Status of Called API
    eAFM_AppId appId = appStateChangeInfo.m_appStateInfo.m_appId;
    eAFM_AppState appStateReq = appStateChangeInfo.m_appStateInfo.m_appStateReq;
    eAFM_AppState currStateOfApp = AFM_APP_STATE_NOT_RUNNING;
    eAFM_AppState nextStateOfApp = AFM_APP_STATE_NOT_RUNNING;

    qInfo() << "appId:" << appId << " appStateReq:" << appStateReq
            << " appLaunchParam:" << appStateChangeInfo.m_appStateChangeMeta;

    do
    {
        /* Invalid App Id. So return as Failed */
        if ((false == isValidAppId(appId)) ||
             (false == isValidAppState(appStateReq)))
        {
            qWarning() << "Failed to request App State Change: Invalid App Info";
            break;
        }

        /* Check App Instance from the App Id */
        Application *pApplication = getApp(appId);
        if (NULL == pApplication)
        {
            qWarning() << "Failed to request App Change: Invalid App Info";
            break;
        }

        /* Get Current State of the App */
        currStateOfApp = pApplication->getAppState();

        /* Set the App State based on App State Change Request */
        if (AFM_APP_STATE_RUNNING == appStateReq)
        {
            nextStateOfApp = AFM_APP_STATE_LAUNCH_IN_PROGRESS;
        }
        else if (AFM_APP_STATE_SUSPENDED == appStateReq)
        {
            nextStateOfApp = AFM_APP_STATE_SUSPEND_IN_PROGESS;
        }
        else if (AFM_APP_STATE_NOT_RUNNING == appStateReq)
        {
            nextStateOfApp = AFM_APP_STATE_KILL_IN_PROGRESS;
        }

        /* If App is already in Same State, then Ignore Duplicate Requests */
        if (nextStateOfApp == currStateOfApp)
        {
            qInfo() << "Already in requested App State: " << nextStateOfApp
                    << ". Ignoring Duplicate Request";
            retStatus = AFM_STATUS_SUCCESS;
            break;
        }

        /* Set the App State */
        status = pApplication->setAppState(nextStateOfApp);
        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to Set App State: " << nextStateOfApp;
            break;
        }

        qInfo() << "Successfully Set App State: " << nextStateOfApp;


        /* Based on Current & Previous State. Send launch/AppStateChange request */
        if ((AFM_APP_STATE_NOT_RUNNING == currStateOfApp) &&
            ((AFM_APP_STATE_RUNNING == appStateReq) || (AFM_APP_STATE_SUSPENDED == appStateReq)))
        {
            QString appLaunchParam = QString(appStateChangeInfo.m_appStateChangeMeta);

            /* Launch the Requested App */
            status = pApplication->launchApp(appStateReq, appLaunchParam);
            if (AFM_STATUS_SUCCESS == status)
            {
                /* Update the Return Status */
                qInfo() << "Successfully Sent Request to Launch App to State:" << appStateReq;
                retStatus = AFM_STATUS_SUCCESS;
            }
            else
            {
                /* Reset App State to Previous State on Failure */
                qWarning() << "Failed to launch the App to Requested State:" << appStateReq;

                status = pApplication->setAppState(currStateOfApp);
                if (AFM_STATUS_SUCCESS == status)
                {
                    qInfo() << "Successfully Reverted App State to Previous State:" << currStateOfApp;
                }
                else
                {
                    qWarning() << "Failed to Revert App State to Previous State:" << currStateOfApp;
                }
            }
        }
        else if (((AFM_APP_STATE_RUNNING == currStateOfApp) &&
                  ((AFM_APP_STATE_NOT_RUNNING == appStateReq) || (AFM_APP_STATE_SUSPENDED == appStateReq))) ||
                  ((AFM_APP_STATE_SUSPENDED == currStateOfApp) &&
                  ((AFM_APP_STATE_NOT_RUNNING == appStateReq) || (AFM_APP_STATE_RUNNING == appStateReq))))
        {
            QString appParams = QString();
            eAFM_ExitReason exitReason = AFM_APP_EXIT_REASON_RESERVED;
            if ((AFM_APP_STATE_NOT_RUNNING == appStateReq) || (AFM_APP_STATE_SUSPENDED == appStateReq))
            {
                exitReason = appStateChangeInfo.m_exitReason;
            }

            if ((AFM_APP_STATE_RUNNING == appStateReq) || (AFM_APP_STATE_SUSPENDED == appStateReq))
            {
                appParams = appStateChangeInfo.m_appStateChangeMeta;
            }

            /* State Change the Requested App */
            status = pApplication->requestAppStateChange(appStateReq, appParams, exitReason);
            if (AFM_STATUS_SUCCESS == status)
            {
                /* Update the Return Status */
                qInfo() << "Successfully Sent Request to Change App State:"
                        << appStateReq << " for App Id:" << appId;
                retStatus = AFM_STATUS_SUCCESS;
            }
            else
            {
                /* Reset App State to Previous State on Failure */
                qWarning() << "Failed to Change the App to Requested State:" << appStateReq;

                status = pApplication->setAppState(currStateOfApp);
                if (AFM_STATUS_SUCCESS == status)
                {
                    qInfo() << "Successfully Reverted App State to Previous State:"
                            << currStateOfApp << " for App Id:" << appId;
                }
                else
                {
                    qWarning() << "Failed to Revert App State to Previous State:"
                               << currStateOfApp << " for App Id:" << appId;
                }
            }
        }

    } while (0);

    return retStatus;
}


/**
 * @brief handleActiveStateAck - Handles Active State Acknowledgement for Application.
 * @param pCurrentPrimaryApp - Contains Current Primary Application Information.
 * @param appId - App Id for which Active State Event was received.
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
 */
eAFM_Status AFMView::handleActiveStateAck(Application *pCurrentPrimaryApp, eAFM_AppId appId)
{
    eAFM_AppState appCurrState = AFM_APP_STATE_NOT_RUNNING; //App's Current State
    eAFM_AppState appStateAck = AFM_APP_STATE_RUNNING; //App's State for which Ack is received
    eAFM_Status retStatus = AFM_STATUS_FAILED;   //Return Status of the API
    eAFM_Status status = AFM_STATUS_FAILED;   //Return Status of Called API
    bool isCurrentPrimaryApp = false; //Flag to Indicate if Active State Update is for Current Primary App
    bool isCurrentDepApp = false; //Flag to Indicate if Active State Update is for Dependent Apps of Current Primary App
    int pendRequestIndex = -1; //Index of Pending Request, If any.
    bool isPendingRequest = false;// Flag to Indicate if Active State Update is for Pending Requests.

    qInfo()  << "App Id:" << appId << " for which State Change Ack is received";

    /* For Active State Transistion, only below State Transistions are valid */
    /* STATE_LAUNCH_IN_PROGRESS -> STATE_RUNNING */

    do
    {
        /* Check if any Current Primary App is Available */
        if (NULL == pCurrentPrimaryApp)
        {
            qInfo() << "No Current Primary App is Available";
        }
        else
        {
            /* Check if the Acknowledgement is for the Current Primary App */
            if (appId == pCurrentPrimaryApp->getAppId())
            {
                isCurrentPrimaryApp = true;
            }
            /* Check if the Acknowledgement is for Depdendent Apps of the Current Primary App */
            else
            {
                QList <int> depAppIds = pCurrentPrimaryApp->getDependentAppIdList();

                if (false == depAppIds.isEmpty())
                {
                    for (int index = 0; index < depAppIds.size(); index++)
                    {
                        if (appId == depAppIds.at(index))
                        {
                            isCurrentDepApp = true;
                            break;
                        }
                    }
                }
            }
        }

        /* Check if the App State Acknowledgement is for Pending App Requests */
        pendRequestIndex = getPendingStateChangeRequestIndex(appId, appStateAck);
        if (-1 != pendRequestIndex)
        {
            const tAFM_AppStateChangeInfo &appStateChangeInfo = m_appStateChangePendList.at(pendRequestIndex);

            /* Check if Pending Request is started. If Started, then its valid, else ignore it */
            if (true == appStateChangeInfo.m_isAppStateChangeStarted)
            {
                /* Update Pending Request Flag as True */
                isPendingRequest = true;
            }
        }

        /* If its Active State Transistion for Current Primary App or Dependent Apps of Primary App,
           or any Pending Request of Dependent App, then update the State Machine, else Ignore */
        if ((false == isCurrentPrimaryApp) && (false == isCurrentDepApp) && (false == isPendingRequest))
        {
            qWarning() << "Invalid State Transistion, Ignoring Active State Ack";
            break;
        }

        /* Get the App Details */
        Application *pApplication = getApp(appId);

        /* Check if Valid Application Instance */
        if (NULL == pApplication)
        {
            qWarning() << "Invalid Application, Ignoring Active State Ack";
            break;
        }

        appCurrState = pApplication->getAppState();
        QString appName = pApplication->getAppName();

        qInfo()  << "App Name:" << appName << " State:" << appCurrState;

        /* If App Current State & App State Acknowledged are Same. Ignore the Acknowledgement */
        if (appStateAck == appCurrState)
        {
            qInfo() << "No Change in State: " << appStateAck << " For App:"
                    << appName << ".So Ignoring State Change Ack..";
            retStatus = AFM_STATUS_SUCCESS;
            break;
        }

        /* Check If the App's Current State is Launch in Progress. If not Ignore */
        if (AFM_APP_STATE_LAUNCH_IN_PROGRESS != appCurrState)
        {
            qWarning() << "Invalid State Transistion from Curr State:" << appCurrState
                       << " to Acknowleged State:" << appStateAck;
            break;
        }

        /* If the App State Acknowleged is Running. Then,
           Step1: Update the State.
           Step2: Start Key & Settings Monitoring.
           Step3: If its a pending request, remove from the list */

        /* Step1: Update App State */
        status = pApplication->setAppState(appStateAck);
        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Couldn't Update State:" <<  appStateAck
                       << " for App:" << appName;
            break;
        }

        qInfo() << "Successfully Updated State:" << appStateAck
                << " for App:" << appName;

        /* Step2: Start Key Monitoring, if its Current Primary App */
        if (true == isCurrentPrimaryApp)
        {
            status = m_pKeyInterface->startKeyClient();
            if (AFM_STATUS_SUCCESS != status)
            {
                qWarning() << "Couldn't Start Key Client for App:" << appName;
                break;
            }

            qInfo() << "Successfully Started Key Client for App:" << appName;

        }

        /* Step3: If it is Pending App Launch Request, then update the state & remove from the list */
        if (-1 != pendRequestIndex)
        {
            /* Remove App Launch Request from the list */
            m_appStateChangePendList.removeAt(pendRequestIndex);
            qInfo() << "Successfully Removed Pending Launch Request from Index:"
                    << pendRequestIndex;
        }
        retStatus = AFM_STATUS_SUCCESS;

    } while(0);

    return retStatus;
}

#ifdef FEATURE_ANALYTICS_LOGGER
/**
 * @brief logAppIVPAInfo - Log App Info for IVPA Logging.
 * @param1 pApplication - App Information.
 * @param2 eventType - IVPA Event Type.
 * @param3 exitReason - Exit Reason for Application.
 * @param4 launchStatus - AFM_ANALYTICS_LAUNCH_SUCCESS/AFM_ANALYTICS_LAUNCH_FAILURE.
 * @return None.
 */
void AFMView::logAppIVPAInfo(Application *pApplication, QString eventType, QString exitReason, bool launchStatus)
{
    eAFM_Status status = AFM_STATUS_FAILED;

    do
    {
        /* If supplementary app IVPA logging is not required. */
        if ((NULL == pApplication) || (AFM_APP_SUB_TYPE_PRIMARY != pApplication->getAppSubType()))
        {
            qWarning() << "Ignoring IVPA logging for supplementary app: "
                       << pApplication->getAppSubType();
            break;
        }

        /* Get the Index of the Language Setting, from the Master Settings Supported List */
        int sysSettingIndex = getIndexOfSupportedSystemSetting(XAPP_SETTINGS_NAME_LANGUAGECODE);
        if (-1 == sysSettingIndex)
        {
            qWarning() << "Not a Supported Settings Name:"
                       << XAPP_SETTINGS_NAME_LANGUAGECODE;
            break;
        }

        QJsonObject appIVPAInfo = pApplication->getAppIVPAInfo();

        /* If no IVPA info from Application(e.g. APP Suspend on Bootup Scenario,
         * AFM generates IVPA APP_EXIT Event without IVPA info from QML),
         * then IVPA logging is not required. */
        if (true == appIVPAInfo.isEmpty())
        {
            qWarning() << "No IVPA Info from Application";
            break;
        }

        /* Prepare List of AppInfo Required */
        QList<int> appInfoRequestList = QList<int>();
        appInfoRequestList.append(AFM_APP_INFO_TYPE_VERSION);
        QMap<int, QVariant> appInfo = pApplication->getAppInfo(appInfoRequestList);

        status =  m_pAFMDBusServer->notifyAppIVPAInfo(eventType,
                                         appIVPAInfo,
                                         exitReason, launchStatus,
                                         appInfo[AFM_APP_INFO_TYPE_VERSION].toString(),
                                         m_sysSettingsInfoList[sysSettingIndex].m_settingValue);
    } while(0);

    if (AFM_STATUS_FAILED == status)
    {
        qWarning() << "IVPA logging failed for EventType = " << eventType;
    }
}
#endif /* FEATURE_ANALYTICS_LOGGER */

/**
 * @brief handleSuspendStateAck - Handles Suspend State Acknowledgement for Application.
 * @param pCurrentPrimaryApp - Contains Current Primary Application Information.
 * @param appId - App Id for which Suspend State Event was received.
 * @param exitReason - App Exit Reason.
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
 */
eAFM_Status AFMView::handleSuspendStateAck(Application *pCurrentPrimaryApp, eAFM_AppId appId, eAFM_ExitReason exitReason)
{
    eAFM_AppState appCurrState = AFM_APP_STATE_NOT_RUNNING; //App's Current State
    eAFM_AppState appStateAck = AFM_APP_STATE_SUSPENDED; //App's State Acknowledged
    eAFM_Status retStatus = AFM_STATUS_FAILED;   //Return Status of the API
    eAFM_Status status = AFM_STATUS_SUCCESS;   //Return Status of Called API
    bool isCurrentPrimaryApp = false; //Flag to Indicate if Suspend State Update is for Current Primary App
    int pendRequestIndex = -1; //Index of Pending Request, If any.
    /* Flag to Indicate if Suspend State Update is for Pending Requests.
       This can happen in case of Dependent App Exit (or) Suspend on Bootup Scenario */
    bool isPendingRequest = false;

    qInfo()  << "App Id:" << appId << " for which State Change Ack is received. Exit Reason:"
             << exitReason;

    do
    {
        /* Check if any Current Primary App is Available */
        if (NULL != pCurrentPrimaryApp)
        {
            /* Step1: Check if the Acknowledgement is for the Current Primary App */
            if (appId == pCurrentPrimaryApp->getAppId())
            {
                isCurrentPrimaryApp = true;
                qInfo() << "Suspend State Notification is for Current Primary App Id:" << appId;
            }
        }

        /* Step2: Check if the App State Acknowledgement is for Pending App Requests */
        /* If it is Pending App Suspend Request, then update the Pending Request Flag as True */
        pendRequestIndex = getPendingStateChangeRequestIndex(appId, appStateAck);
        if (-1 != pendRequestIndex)
        {
            const tAFM_AppStateChangeInfo &appStateChangeInfo = m_appStateChangePendList.at(pendRequestIndex);

            /* Check if Pending Request is started. If Started, then its valid, else ignore it */
            if (true == appStateChangeInfo.m_isAppStateChangeStarted)
            {
                /* Remove App Kill Request from the list */
                qInfo() << "Removed Suspend Change Request Found @" << pendRequestIndex
                        << " for App Id:" << appId;
                /* Update Pending Request Flag as True */
                isPendingRequest = true;
            }
        }

        /* If its Suspend State Transistion for Current Primary App or Pending App Request,
           then update the State Machine, else Ignore */
        if ((false == isCurrentPrimaryApp) && (false == isPendingRequest))
        {
            qWarning() << "Not a Valid Transistion, Ignoring Suspend State Ack";
            break;
        }

        /* Get the App Details */
        Application *pApplication = getApp(appId);

        /* Check if Valid Application Instance */
        if (NULL == pApplication)
        {
            qWarning() << "Suspend State Ack is for Invalid App Instance. Ignoring..";
            break;
        }

        /* Get the Current Primary App Details */
        appCurrState = pApplication->getAppState();
        QString appName = pApplication->getAppName();

        qInfo()  << "App Name:" << appName << " State:" << appCurrState;

        /* If App Current State & App State Acknowledged are Same. Ignore the Acknowledgement */
        if (appStateAck == appCurrState)
        {
            qInfo() << "No Change in State: " << appStateAck << " For App:"
                    << appName << ".So Ignoring State Change Ack..";
            retStatus = AFM_STATUS_SUCCESS;
            break;
        }

        /* If its a Valid State Transistion. Then,
           Step1: Stop Key Monitoring, If Current Primary App's New State is Suspend.
           Step2: Update the State.
           Step3: If it is a Pending Request, then remove it from the Pending List.
           Step4: If its a Current Primary App, then reset Instance to NULL.
           Step5: For Current Primary App, add dependent Apps to Pending List to Suspend */


        /* For Suspend State Transistion, only below State Transistions are valid */
        /* AFM_APP_STATE_SUSPEND_IN_PROGESS -> AFM_APP_STATE_SUSPENDED */
        /* AFM_APP_STATE_RUNNING -> AFM_APP_STATE_SUSPENDED, if exit Reason is AFM_APP_EXIT_REASON_USER_NAV */

        if ((AFM_APP_STATE_SUSPEND_IN_PROGESS == appCurrState) ||
            ((AFM_APP_STATE_RUNNING == appCurrState) && (AFM_APP_EXIT_REASON_USER_NAV == exitReason)))
        {
            qInfo() << "Valid State Transistion from Curr State:" << appCurrState
                    << " to New State:" << appStateAck << " due to exit Reason:" << exitReason;
        }
        else
        {
            qWarning() << "Not a Valid State Transistion from Curr State:" << appCurrState
                       << " to New State:" << appStateAck << " for exit Reason:" << exitReason;
            break;
        }

        /* Check, if its Current Primary App */
        if (true == isCurrentPrimaryApp)
        {
            /* Step1: Stop Key Monitoring */
            status = m_pKeyInterface->stopKeyClient();
            if (AFM_STATUS_SUCCESS != status)
            {
                qWarning() << "Couldn't Stop Key Client for App:" << appName;
                break;
            }

            qInfo() << "Successfully Stopped Key Client for App:" << appName;
        }

        /* Step2: Update App State */
        status = pApplication->setAppState(appStateAck);
        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Couldn't Update State:" <<  appStateAck
                       << " for App:" << appName;
            break;
        }

        qInfo() << "Successfully Updated State:" << appStateAck
                << " for App:" << appName;

        /* Step3: If its Pending Request, then remove it from the List */
        if (true == isPendingRequest)
        {
            m_appStateChangePendList.removeAt(pendRequestIndex);
            qInfo() << "Removed Pending Suspend Request @ Index:" << pendRequestIndex
                    << " for App Id:" << appId;
        }

        /* Step4: Check, if its Current Primary App */
        if (true == isCurrentPrimaryApp)
        {
            /* Check if there are any Deferred Boot on Suspend Request, If So remove them */
            if (true == m_bootOnSuspendDeferAppList.contains(appId))
            {
                m_bootOnSuspendDeferAppList.removeOne(appId);
                qInfo() << "Removed App:" << appName << " from Deferred Boot on Suspend List.";
            }

            /* Update Current Primary App Instance to NULL to indicate no App is Current */
            setCurrentPrimaryApp(NULL);
            m_primaryAppExitReason = exitReason;
            qInfo() << "Successfully Cleared Current Primary App which exited due to exitReason:"
                    << exitReason;

            /* Step5: In the Event of Suspend triggered by the Application.
                      The Dependent Apps wouldn't have been added to Pending List.
                      In this scenario add the Dependent Apps to Pending List to Suspend Apps */
            QList<int> dependentAppIdList = pApplication->getDependentAppIdList();
            if (false == dependentAppIdList.isEmpty())
            {
                /* For Performance Dependent Apps are not killed, only Suspended */
                /* If Suspend is not supported by Dependent App, then it will kill the App */
                status = addDepAppsStateChangeRequestToPendingList(dependentAppIdList,
                                                                   AFM_APP_STATE_SUSPENDED);
                if (AFM_STATUS_SUCCESS != status)
                {
                    qWarning() << "Failed to Add Dependent Apps to Pending State Change List for App:"
                               << appName;
                    break;
                }

                qInfo() << "Successfully Added Dependent Apps to Pending State Change List for App:"
                        << appName;
            }
        }

        retStatus = AFM_STATUS_SUCCESS;

    } while(0);

    return retStatus;
}


/**
 * @brief handleKilledStateAck - Handles Killed State Acknowledgement for Application.
 * @param pCurrentPrimaryApp - Contains Current Primary Application Information.
 * @param appId - App Id for which Killed State Event was received.
 * @param exitReason - App Exit Reason.
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
 */
eAFM_Status AFMView::handleKilledStateAck(Application *pCurrentPrimaryApp, eAFM_AppId appId, eAFM_ExitReason exitReason)
{
    eAFM_AppState appCurrState = AFM_APP_STATE_NOT_RUNNING; //App's Current State
    eAFM_AppState appStateAck = AFM_APP_STATE_NOT_RUNNING; //App's State Acknowledged
    eAFM_Status retStatus = AFM_STATUS_FAILED;   //Return Status of the API
    eAFM_Status status = AFM_STATUS_FAILED;   //Return Status of Called API
    bool isCurrentPrimaryApp = false; //Flag to Indicate if Killed State Update is for Current Primary App

    qInfo()  << "App Id:" << appId << " for which State Change Ack is received. Exit Reason:"
             << exitReason;

    /* For Killed State Transistion, below State Transistions are valid */
    /* 1. Normal Exit Flow */
    /* AFM_APP_STATE_KILL_IN_PROGRESS -> AFM_APP_STATE_NOT_RUNNING */

    /* 2. Low Memory Exit Flow */
    /* AFM_APP_STATE_SUSPENDED -> AFM_APP_STATE_NOT_RUNNING */

    /* 3. App Crash Exit Flow */
    /* AFM_APP_STATE_LAUNCH_IN_PROGRESS -> AFM_APP_STATE_NOT_RUNNING */
    /* AFM_APP_STATE_RUNNING -> AFM_APP_STATE_NOT_RUNNING */
    /* AFM_APP_STATE_SUSPEND_IN_PROGESS -> AFM_APP_STATE_NOT_RUNNING */
    /* AFM_APP_STATE_SUSPENDED -> AFM_APP_STATE_NOT_RUNNING */
    do
    {
        /* Check if any Current Primary App is Available */
        if (NULL != pCurrentPrimaryApp)
        {
            /* Check if the Acknowledgement is for the Current Primary App */
            if (appId == pCurrentPrimaryApp->getAppId())
            {
                isCurrentPrimaryApp = true;
                qInfo() << "Killed State Notification is for Current Primary App Id:" << appId;
            }
        }

        /* Check if the Acknowledgement is for the Current Primary App */
        if (false == isCurrentPrimaryApp)
        {
            /* Acknowledgement is not for Current Primary App, So Process Ack For Background/Dependent Apps */
            status = handleKilledStateAck(appId, exitReason);
            if (AFM_STATUS_SUCCESS != status)
            {
                qWarning() << "Couldn't Handle State:" <<  appStateAck << " for App:" << appId;
                break;
            }

            qInfo() << "Successfully Handled State:" << appStateAck << " for App:" << appId;
            retStatus = AFM_STATUS_SUCCESS;
            break;
        }

        /* Get the Current Primary App Details for which Killed State Acknowledgement has to be processed */
        appCurrState = pCurrentPrimaryApp->getAppState();
        QString appName = pCurrentPrimaryApp->getAppName();

        qInfo()  << "CurrentApp Name:" << appName << " State:" << appCurrState;

        /* If Current Primary App State & App State Acknowledged are Same. Ignore the Acknowledgement */
        if (appStateAck == appCurrState)
        {
            qInfo() << "No Change in State: " << appStateAck << " For App:"
                    << appName << ".So Ignoring State Change Ack..";
            retStatus = AFM_STATUS_SUCCESS;
            break;
        }

        /* If App Current State is Suspended, then its not a valid scenario. */
        if (AFM_APP_STATE_SUSPENDED == appCurrState)
        {
            qWarning() << "Invalid State Transistion from Curr State:" << appCurrState
                       << " to Acknowledged State:" << appStateAck << " due to reason:" << exitReason;
            break;
        }

        /* During Current Primary App Exit with Kill,
           Step1: Stop Key Monitoring.
           Step2: Update the State.
           Step3: If it is a Pending Request, then remove it from the Pending List.
           Step4: If its a Current Primary App, then reset Instance to NULL.
           Step5: For Current Primary App, If Exit Reason is EX_TEMPFAIL, restart the killed App.
           Step6: For Current Primary App, If Exit Reason is EX_SOTFWARE, restart App in suspend mode.
           Step7: For Current Primary App, add dependent Apps to Pending List to Suspend */

        /* Step1:  Stop Key Monitoring */
        status = m_pKeyInterface->stopKeyClient();
        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Couldn't Stop Key Client for App:" << appName;
            break;
        }
        qInfo() << "Successfully Stopped Key Client for App:" << appName;

        /* Step2: Update App State */
        status = pCurrentPrimaryApp->setAppState(appStateAck);
        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Couldn't Update State:" << appStateAck << " for App:" << appName;
            break;
        }
        else
        {

            qInfo() << "Successfully Updated State:" << appStateAck << " for App:" << appName;

            /* Check if there are any Deferred Boot on Suspend Request, If So remove them */
            if (true == m_bootOnSuspendDeferAppList.contains(appId))
            {
                m_bootOnSuspendDeferAppList.removeOne(appId);
                qInfo() << "Removed App:" << appName << " from Deferred Boot on Suspend List.";
            }

            /* Set exit reason to the application object */
            status = pCurrentPrimaryApp->setAppExitReason(exitReason);
            if (AFM_STATUS_SUCCESS != status)
            {
                qWarning() << "Failed to set app exit reason:" << exitReason
                           << " for App:" << appName;
            }
            else
            {
                qInfo() << "Successfully set app exit reason:" << exitReason
                        << " for App:" << appName;
            }
        }
        /* Step3: Check if the App State Acknowledgement is for Pending App Requests */
        /* If it is Pending App Kill Request, then update the state & remove from the list */
        int pendRequestIndex = getPendingStateChangeRequestIndex(appId, appStateAck);
        if (-1 != pendRequestIndex)
        {
            /* Remove App Kill Request from the list */
            m_appStateChangePendList.removeAt(pendRequestIndex);
            qInfo() << "Successfully Removed Pending Kill Request from Index:"
                    << pendRequestIndex;
        }
        /* In Case of a Crash, remove any recent Pending App State Change Request that's in Progress */
        if (AFM_APP_EXIT_REASON_UNKNOWN_EXIT == exitReason)
        {
            pendRequestIndex = getRecentPendingStateChangeRequestIndex(appId, true);
            if (-1 != pendRequestIndex)
            {
                /* Removing recent Pending App State Change Request that's in Progress from the list */
                m_appStateChangePendList.removeAt(pendRequestIndex);
                qInfo() << "Successfully Removed Pending App State Change Request from Index:"
                        << pendRequestIndex;
            }
        }

        /* Step4: Update Current Primary App Pointer to NULL to indicate no App is Current */
        setCurrentPrimaryApp(NULL);
        m_primaryAppExitReason = exitReason;
        qInfo() << "Successfully Cleared Current Primary App which exited due to exitReason:"
                << exitReason;

        /* Step5: If Exit Reason is EX_TEMPFAIL, restart the Killed App in foreground mode. */
        if (AFM_APP_EXIT_REASON_EX_TEMPFAIL == exitReason)
        {
            status = processAppReStartRequest(appId, AFM_APP_STATE_RUNNING,
                                              AFM_LAUNCH_PARAM_LAUNCH_SOURCE_RESTART_ON_EXIT_JSON_VALUE);
            /* If Re-Start request is successful, return success without exiting dependent Apps */
            if (AFM_STATUS_SUCCESS == status)
            {
                qInfo() << "Successfully requested OTT App Re-Start After Exiting";
                retStatus = AFM_STATUS_SUCCESS;
                break;
            }
            /* If Re-Start request is unsuccessful, then proceed to exit dependent Apps */
            else
            {
                qWarning() << "Failed to request OTT App Re-Start After Exiting";
            }
        }
        /* Step6: If Exit Reason is EX_SOTFWARE, raise a request to restart the Killed App in suspend mode. */
        else if (AFM_APP_EXIT_REASON_EX_SOFTWARE == exitReason)
        {
            /* Send Request to Suspend OTT App After Exiting */
            status = processAppReStartRequest(appId, AFM_APP_STATE_SUSPENDED,
                                              AFM_LAUNCH_PARAM_LAUNCH_SOURCE_SUSPEND_ON_EXIT_JSON_VALUE);
            /* Even in case of Failure to request suspend re-start, proceed to exit */
            if (AFM_STATUS_SUCCESS != status)
            {
                qWarning() << "Failed to request OTT App Suspend After Exiting";
            }
            else
            {
                qInfo() << "Successfully requested OTT App Suspend After Exiting";
            }
        }

        /* Step7: In the Event of Kill triggered by the Application or due to Crash.
                  The Dependent Apps wouldn't have been added to Pending List.
                  So in this case add the Dependent Apps to Pending List to Suspend Apps */
        /*        Crash can happen during any of the below states for the Primary App.
                  During Launch       - AFM_APP_STATE_LAUNCH_IN_PROGRESS -> AFM_APP_STATE_NOT_RUNNING.
                  When App is Running - AFM_APP_STATE_RUNNING -> AFM_APP_STATE_NOT_RUNNING.
                  During Suspend Exit - AFM_APP_STATE_SUSPEND_IN_PROGESS -> AFM_APP_STATE_NOT_RUNNING */
        if ((AFM_APP_STATE_LAUNCH_IN_PROGRESS == appCurrState) || (AFM_APP_STATE_RUNNING == appCurrState) ||
            (AFM_APP_STATE_SUSPEND_IN_PROGESS == appCurrState))
        {
            QList<int> dependentAppIdList = pCurrentPrimaryApp->getDependentAppIdList();
            if (false == dependentAppIdList.isEmpty())
            {
                /* For Performance, Dependent Apps are not killed, only Suspended */
                /* If Suspend is not supported by Dependent App, then it will kill the App */
                status = addDepAppsStateChangeRequestToPendingList(dependentAppIdList,
                                                                   AFM_APP_STATE_SUSPENDED);
                if (AFM_STATUS_SUCCESS != status)
                {
                    qWarning() << "Failed to Add Dependent Apps to Pending State Change List for App:"
                               << appName;
                    break;
                }

                qInfo() << "Successfully Added Dependent Apps to Pending State Change List for App:"
                        << appName;
            }
        }

        retStatus = AFM_STATUS_SUCCESS;

    } while(0);

    return retStatus;
}


/**
 * @brief handleKilledStateAck - Handles Killed State Acknowledgement for Background/Dependent Application.
 * @param appId - App Id of Background/Dependent App for which Killed State Event was received
 * @param exitReason - App Exit Reason
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
 */
eAFM_Status AFMView::handleKilledStateAck(eAFM_AppId appId, eAFM_ExitReason exitReason)

{
    eAFM_AppState appCurrState = AFM_APP_STATE_NOT_RUNNING; //App's Current State
    eAFM_AppState appNewState = AFM_APP_STATE_NOT_RUNNING; //App's New State
    eAFM_Status retStatus = AFM_STATUS_FAILED;   //Return Status of the API
    eAFM_Status status = AFM_STATUS_FAILED;   //Return Status of Called API
    bool isValidStateTransit = false; //Flag to indicate valid State Transistion
    bool removePendingRequest = false; //Flag to indicate remove the pending Request from the Queue

    qInfo()  << "App Id:" << appId << " for which State Change Ack is received. Exit Reason:"
             << exitReason;

    /* For Background App, below Killed State Transistions are valid */
    /* 1. Low Memory Exit Flow */
    /* AFM_APP_STATE_SUSPENDED -> AFM_APP_STATE_NOT_RUNNING */
    /* 2. App Crash Exit Flow */
    /* AFM_APP_STATE_SUSPENDED -> AFM_APP_STATE_NOT_RUNNING */
    /* 3. DIAL Stop Flow for a Background App. */
    /* AFM_APP_STATE_KILL_IN_PROGRESS -> AFM_APP_STATE_NOT_RUNNING */

    /* Get App Instance from the App Id */
    Application *pApplication = getApp(appId);
    if (NULL == pApplication)
    {
        qWarning() << "Failed to handle App State Change Ack: Invalid App Info";
    }
    else
    {
        /* Get the Depdendent/Background App Details */
        appCurrState = pApplication->getAppState();
        QString appName = pApplication->getAppName();

        /* Check if the App State Acknowledgement is for Pending App Requests */
        int pendRequestIndex = getPendingStateChangeRequestIndex(appId, appNewState);

        /* If it is Pending App Kill Request, then we need update the state & remove from the list */
        if (-1 != pendRequestIndex)
        {
            isValidStateTransit = true;
            removePendingRequest = true;
        }

        /* If no Pending State Transistions are found, then Check for other valid State Transistions */
        /* The only valid transistion allowed for background/Dependent App is, Exit due to App Crash/Low Memory/App Self-Termination due to Errors */
        else if ((AFM_APP_EXIT_REASON_UNKNOWN_EXIT == exitReason) ||
                 (AFM_APP_EXIT_REASON_USER_KILL == exitReason) ||
                 (AFM_APP_EXIT_REASON_LOW_RESOURCE == exitReason))
        {
            eAFM_AppSubType appSubType = pApplication->getAppSubType();

            /* For a Dependent App, Remove remove any recent Pending App State Change Request that's in Progress */
            if (AFM_APP_SUB_TYPE_DEPENDENT == appSubType)
            {
                isValidStateTransit = true;
            }
            /* Check if its a background/suspended App, Otherwise its not a valid transistion */
            else if ((AFM_APP_SUB_TYPE_PRIMARY == appSubType) &&
                     ((AFM_APP_STATE_SUSPENDED == appCurrState) || (AFM_APP_STATE_SUSPEND_IN_PROGESS == appCurrState)))
            {
                isValidStateTransit = true;
            }

            if (true == isValidStateTransit)
            {
                /* If Background/Dependent App is crashed/self-terminated during any other state transistion, remove that from pending list */
                if ((AFM_APP_EXIT_REASON_UNKNOWN_EXIT == exitReason) || (AFM_APP_EXIT_REASON_USER_KILL == exitReason))
                {
                    /* Removing recent Pending App State Change Request that's in Progress from the list */
                    pendRequestIndex = getRecentPendingStateChangeRequestIndex(appId, true);
                    if (-1 != pendRequestIndex)
                    {
                        removePendingRequest = true;
                    }
                }
            }
            else
            {
                qWarning() << "Ignore Invalid State Transistion from State:" << appCurrState
                           << " to State:" << appNewState << " for App:" << appName;
            }
        }

        /* If it's a Valid State Transistion, then update App State, Remove Pending Request, If any & App Exit Reason */
        if (true == isValidStateTransit)
        {
            /* On Success, update App State */
            status = pApplication->setAppState(appNewState);
            if (AFM_STATUS_SUCCESS != status)
            {
                qWarning() << "Couldn't Update State:" << appNewState << " for App:" << appName;
            }
            else
            {
                qInfo() << "Successfully Updated State:" << appNewState << " for App:" << appName;
                retStatus = AFM_STATUS_SUCCESS;

                /* Remove App Kill Request from the list, if any */
                if (true == removePendingRequest)
                {
                    m_appStateChangePendList.removeAt(pendRequestIndex);
                    qInfo() << "Successfully Removed Pending Kill Request from Index:" << pendRequestIndex;
                }

                /* Set exit reason to the application object */
                status = pApplication->setAppExitReason(exitReason);
                if (AFM_STATUS_SUCCESS == status)
                {
                    qInfo() << "Successfully set app exit reason: " << exitReason
                            << " for App:" << appName;
                }
                else
                {
                    qWarning() << "Failed to set app exit reason: " << exitReason
                               << " for App:" << appName;
                }
            }
        }
    }

    return retStatus;
}


/**
 * @brief handlePendingStateChangeRequest - Handles Pending State Change Events for Pre-Integrated OTT Application.
 * @param None.
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
 */
eAFM_Status AFMView::handlePendingStateChangeRequest()
{
    eAFM_Status retStatus = AFM_STATUS_SUCCESS;   //Return Status of the API
    eAFM_Status status = AFM_STATUS_FAILED;   //Return Status of Called API
    Application *pApplication = NULL; //Variable holding Application undergoing state Change
    eAFM_AppSubType appSubType = AFM_APP_SUB_TYPE_PRIMARY; //Application Sub Type like Primary/Dependent.
    int pendingStateChangeRequestId = -1; //Index of Pending State Change Request
    int pendListSize = m_appStateChangePendList.size(); //Pending State Change List Size

    qDebug() << "Pending State Change Request List Size:" << pendListSize;

    /* Get the First Non-Started Item in the List */
    for (int index = 0; index < pendListSize; index++)
    {
        const tAFM_AppStateChangeInfo &pendAppStateChngInfo = m_appStateChangePendList.at(index);
        if (false == pendAppStateChngInfo.m_isAppStateChangeStarted)
        {
            /* Check if there any state change requests in progress, for this App */
            /* This can happen if Boot to Suspend/Background App Kill is waiting for completion &
               an App Launch Request for the same App is in the pending list. So Wait till its complete */
            int inProgressStateChangeReqId = getRecentPendingStateChangeRequestIndex
                                                (pendAppStateChngInfo.m_appStateInfo.m_appId, true);
            /* If no requests are in progress, then process that pending request */
            if (-1 == inProgressStateChangeReqId)
            {
                qInfo() << "Found the Pending State Change @" << index;
                pendingStateChangeRequestId = index;
            }
            /* Else, Wait for its completion */
            else
            {
                qInfo() << "Already a State Change Request is Still in Progress for AppId:"
                        << pendAppStateChngInfo.m_appStateInfo.m_appId << ". Waiting till its complete";
            }

            break;
        }
    }

    /* If any Valid Pending Requests are available then request App State Change */
    if ((-1 != pendingStateChangeRequestId) && (pendListSize > pendingStateChangeRequestId))
    {
        tAFM_AppStateChangeInfo &newAppStateChngInfo = m_appStateChangePendList[pendingStateChangeRequestId];

        pApplication = getApp(newAppStateChngInfo.m_appStateInfo.m_appId);
        if (NULL == pApplication)
        {
            qWarning() << "Failed to get App Instance for App Id: "
                       << newAppStateChngInfo.m_appStateInfo.m_appId;
            retStatus = AFM_STATUS_FAILED;
        }
        else
        {
            appSubType = pApplication->getAppSubType();

            /* For a Dependent App, State Change Request to Running is valid, Only if Primary App is available */
            if ((AFM_APP_STATE_RUNNING == newAppStateChngInfo.m_appStateInfo.m_appStateReq) &&
                (AFM_APP_SUB_TYPE_DEPENDENT == appSubType) && (NULL == getCurrentPrimaryApp()))
            {
                tAFM_AppStateChangeInfo dependentAppStateChngInfo = newAppStateChngInfo;
                eAFM_AppId dependentAppId = dependentAppStateChngInfo.m_appStateInfo.m_appId;

                qInfo() << "As Primary App is no longer available, Removing Pending Launch Request from Index:"
                        << pendingStateChangeRequestId << " Dependent App Id:" << dependentAppId;

                /* Remove App Launch Request for the Dependent App from the list */
                m_appStateChangePendList.removeAt(pendingStateChangeRequestId);

                /* Check if there are any Pending State Requests */
                if (0 < m_appStateChangePendList.size())
                {
                    /* Check whether the removed Dependent App is needed by other Primary Apps that are in queue */
                    QList<int> ottAppIdList = m_afmConfigInfo.getXApps(AFM_APP_TYPE_PREINT_OTT_APP);

                    foreach(const int &appId, ottAppIdList)
                    {
                        /* Check if any Primary App Launch Request is pending */
                        int launchRequestId = getPendingStateChangeRequestIndex((eAFM_AppId)appId, AFM_APP_STATE_RUNNING);
                        if (-1 != launchRequestId)
                        {
                            Application *pPrimaryApp = getApp(appId);
                            if (NULL == pPrimaryApp)
                            {
                                qWarning() << "Skipping Dependent App Check.. Invalid Instance of Primary App:" << appId;
                                continue;
                            }

                            /* Check if this Primary App needs this Dependent App */
                            QList<int> dependentAppIdList = pPrimaryApp->getDependentAppIdList();
                            if ((false == dependentAppIdList.empty()) &&
                                (true == dependentAppIdList.contains(dependentAppId)))
                            {
                                /* Add this new Launch Request right after the Primary App Launch Request */
                                m_appStateChangePendList.insert((launchRequestId + 1), dependentAppStateChngInfo);
                                qInfo() << "Added launch Request for Dependent App:" << dependentAppId
                                        << " to the Queue @ Idx:" <<  (launchRequestId + 1)
                                        << ". As it is needed by App:" << appId << " in Queue @ Idx:" << launchRequestId;
                                break;
                            }
                        }
                    }

                    /* Now proceed to handle next pending state change request */
                    retStatus = handlePendingStateChangeRequest();
                }
            }
            else
            {
                do
                {
                    if ((AFM_APP_STATE_RUNNING == newAppStateChngInfo.m_appStateInfo.m_appStateReq) &&
                        (AFM_APP_SUB_TYPE_PRIMARY == appSubType))
                    {
                        bool isMemoryAvailable = false; //Flag to indicate whether memory is available for App Launch

                        /* Check if Memory is available before processing launch request of primary app*/
                        isMemoryAvailable = checkMemoryForAppLaunch(newAppStateChngInfo.m_appStateInfo.m_appId);
                        if (false == isMemoryAvailable)
                        {
                            /* If no memory available then don't handle pending request */
                            qWarning() << "Pending Request for App Launch not handled due to unavailability of Memory";
                            break;
                        }
                    }

                    status = processAppStateRequest(newAppStateChngInfo);
                    /* Check if App State Change Request Fails */
                    if (AFM_STATUS_SUCCESS != status)
                    {
                        qWarning() << "Failed to Process Pending State Change Request for App Id:"
                                   << newAppStateChngInfo.m_appStateInfo.m_appId
                                   << " to State:" << newAppStateChngInfo.m_appStateInfo.m_appStateReq;
                        retStatus = AFM_STATUS_FAILED;
                    }
                    else
                    {
                        qInfo() << "Successfully Processed Pending State Change Request for App Id:"
                                << newAppStateChngInfo.m_appStateInfo.m_appId
                                << " to State:" << newAppStateChngInfo.m_appStateInfo.m_appStateReq;

                        /* Update the Started Flag of App State Change Info to true */
                        newAppStateChngInfo.m_isAppStateChangeStarted = true;

                        /* Update Current Primary App Instance to Launching App, If it's a Primary App */
                        /* Check If it's a Primary App, If so update current Primary App */
                        if ((AFM_APP_STATE_RUNNING == newAppStateChngInfo.m_appStateInfo.m_appStateReq) &&
                            (AFM_APP_SUB_TYPE_PRIMARY == appSubType))
                        {
                            setCurrentPrimaryApp(pApplication);
                            m_recentPrimaryLaunchAppId = (eAFM_AppId)pApplication->getAppId();
                            qInfo() << "Successfully Updated Current Primary App to " << pApplication->getAppName();
                        }
                    }
                }while(0);
            }
        }
    }
    else
    {
        qInfo() << "All the Pending State Change Requests:" << pendListSize << " are already Started";
    }

    return retStatus;
}


/**
 * @brief getPendingStateChangeRequestIndex - Checks if the App State Change request is already a Pending Request.
 * @param appId - Id of App in State Change Pending List.
 * @param appState - State of App in Pending List
 * @return valid index if it is a pending request is found, else false -1.
 */
int AFMView::getPendingStateChangeRequestIndex(eAFM_AppId appId, eAFM_AppState appState)
{
    int pendingStateChangeRequestId = -1;    //Return Variable of this API

    qInfo() << "No of Pending App State Change Requests:" << m_appStateChangePendList.size();

    /* Check if any pending list is available */
    if (false == m_appStateChangePendList.isEmpty())
    {
        /* Check if the State Change Acknowledgement is for the Pending Action List */
        for (int index = 0; index < m_appStateChangePendList.size(); index++)
        {
            const tAFM_AppStateChangeInfo &pendAppStateChngInfo = m_appStateChangePendList.at(index);
            if ((appId == pendAppStateChngInfo.m_appStateInfo.m_appId) &&
                (appState == pendAppStateChngInfo.m_appStateInfo.m_appStateReq))
            {
                qInfo() << "Found the Pending State Change @" << index << " AppId:" << appId << " State:"
                        << appState << " isStarted:" << pendAppStateChngInfo.m_isAppStateChangeStarted;
                pendingStateChangeRequestId = index;
                break;
            }
        }
    }

    return pendingStateChangeRequestId;
}


/**
 * @brief getRecentPendingStateChangeRequestIndex - Gets the Recent Pending App State Change Request for the given App.
 * @param appId - Id of App in State Change Pending List.
 * @param requestState - State of the Request to be found.
 * @return valid index if it is a pending request is found, else false -1.
 */
int AFMView::getRecentPendingStateChangeRequestIndex(eAFM_AppId appId, bool requestState)
{
    int pendingStateChangeRequestId = -1;    //Return Variable of this API

    qInfo() << "No of Pending App State Change Requests:" << m_appStateChangePendList.size();

    /* Check if any pending list is available */
    if (false == m_appStateChangePendList.isEmpty())
    {
        /* Check if the State Change Acknowledgement is for the Pending Action List */
        for (int index = 0; index < m_appStateChangePendList.size(); index++)
        {
            const tAFM_AppStateChangeInfo &pendAppStateChngInfo = m_appStateChangePendList.at(index);
            if ((appId == pendAppStateChngInfo.m_appStateInfo.m_appId) &&
                (requestState == pendAppStateChngInfo.m_isAppStateChangeStarted))
            {
                qInfo() << "Found the Pending State Change @" << index << " for AppId:" << appId
                        << " App State:" << pendAppStateChngInfo.m_appStateInfo.m_appStateReq
                        << " isStarted:" << pendAppStateChngInfo.m_isAppStateChangeStarted;
                pendingStateChangeRequestId = index;
                break;
            }
        }
    }

    return pendingStateChangeRequestId;
}


/**
 * @brief addDepAppsStateChangeRequestToPendingList - Adds Dependent Apps State Change Request to Pending List.
 * @param appIdList - List of App Ids of Dependent Apps whose State Change Request be added to Pending List.
 * @param depAppStateReq - Requested State of Dependent App in Pending List
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
 */
eAFM_Status AFMView::addDepAppsStateChangeRequestToPendingList(QList<int> appIdList, eAFM_AppState depAppStateReq)
{
    eAFM_Status retStatus = AFM_STATUS_SUCCESS;   //Return Status of the API
    QList<tAFM_AppStateChangeInfo> appStateChangePendingList = QList<tAFM_AppStateChangeInfo>();

    do
    {
        if (true == appIdList.isEmpty())
        {
            qWarning() << "Empty Dependent Apps List";
            retStatus = AFM_STATUS_FAILED;
            break;
        }

        if ((AFM_APP_STATE_RUNNING != depAppStateReq) && (AFM_APP_STATE_NOT_RUNNING != depAppStateReq) &&
            (AFM_APP_STATE_SUSPENDED != depAppStateReq))
        {
            qWarning() << "Invalid Dependent Apps State Requested";
            retStatus = AFM_STATUS_FAILED;
            break;
        }

        /* Iterate through the App Id List add them to Pending List if needed */
        for (int index = 0; index < appIdList.size(); index++)
        {
            int appId = appIdList.at(index);

            Application *pDependentApp = getApp(appId);
            if (NULL == pDependentApp)
            {
                qWarning() << "Invalid App Id:" << appId;
                retStatus = AFM_STATUS_FAILED;
                break;
            }

            if (AFM_APP_SUB_TYPE_DEPENDENT != pDependentApp->getAppSubType())
            {
                qWarning() << "Not a Dependent App:" << appId;
                retStatus = AFM_STATUS_FAILED;
                break;
            }

            /* As there is no exit reason during launch, setting it to AFM_APP_EXIT_REASON_RESERVED */
            tAFM_AppStateChangeInfo appStateChangeInfo
                = {{(eAFM_AppId)appId, depAppStateReq}, QString(), AFM_APP_EXIT_REASON_RESERVED, false};

            /* For Dependent Apps set exit state based on capability of the App */
            if ((AFM_APP_STATE_NOT_RUNNING == depAppStateReq) || (AFM_APP_STATE_SUSPENDED == depAppStateReq))
            {
                eAFM_AppState depAppExitState = depAppStateReq;

                /* In case of Suspend Request, Check if App Supports Suspend State, If not Kill it */
                if ((AFM_APP_STATE_SUSPENDED == depAppStateReq) && (false == pDependentApp->isSuspendSupported()))
                {
                    qInfo() << "Suspend is Not Supported by Dependent App:" << appId << " so Killing it";
                    depAppExitState = AFM_APP_STATE_NOT_RUNNING;
                }

                appStateChangeInfo.m_appStateInfo.m_appStateReq = depAppExitState;
            }

            /* Check if State Change request already exists before adding to the list */
            if (true == isAppStateChangeReqAlreadyExists(appStateChangeInfo.m_appStateInfo))
            {
                qInfo() << "Ignoring to request App State Change: Request Already Exists.";
                continue;
            }
            else
            {
                /* Before adding App Launch Request, Check If any App Kill/Suspend Request is in Pending List */
                /* If so, check if it's already Started. If not Started remove it, to improve Performance */
                /* This is to handle use case, where there is a delay/non-signalling in previous exit,
                   in the mean time we have received a new Launch Request */
                if (AFM_APP_STATE_RUNNING == depAppStateReq)
                {
                    /* Check If any App Kill Request is in Pending List */
                    int pendRequestIndex = getPendingStateChangeRequestIndex((eAFM_AppId)appId, AFM_APP_STATE_NOT_RUNNING);
                    if (-1 != pendRequestIndex)
                    {
                        const tAFM_AppStateChangeInfo &appStateChangeInfo =
                                                      m_appStateChangePendList.at(pendRequestIndex);

                        /* Check if it's already Started. If not Started remove it */
                        if (false == appStateChangeInfo.m_isAppStateChangeStarted)
                        {
                            /* Remove App Kill Request from the list */
                            qInfo() << "Removed Suspend Change Request Found @" << pendRequestIndex
                                    << " for App Id:" << appId;
                            m_appStateChangePendList.removeAt(pendRequestIndex);
                        }
                    }

                    /* Check If any App Suspend Request is in Pending List */
                    pendRequestIndex = getPendingStateChangeRequestIndex((eAFM_AppId)appId, AFM_APP_STATE_SUSPENDED);
                    if (-1 != pendRequestIndex)
                    {
                        const tAFM_AppStateChangeInfo &appStateChangeInfo =
                                                      m_appStateChangePendList.at(pendRequestIndex);

                        /* Check if it's already Started. If not Started remove it */
                        if (false == appStateChangeInfo.m_isAppStateChangeStarted)
                        {
                            /* Remove App Suspend Request from the list */
                            qInfo() << "Removed Suspend Change Request Found @" << pendRequestIndex
                                    << " for App Id:" << appId;
                            m_appStateChangePendList.removeAt(pendRequestIndex);
                        }
                    }
                }

                /* Check the Current State of App before adding New State Change Request */
                eAFM_AppState dependentAppState = pDependentApp->getAppState();
                /* Ignore If Launch is requested & Dependent App is already Running or Launch in progress */
                if ((AFM_APP_STATE_RUNNING == depAppStateReq) &&
                    ((AFM_APP_STATE_RUNNING == dependentAppState) ||
                     (AFM_APP_STATE_LAUNCH_IN_PROGRESS == dependentAppState)))
                {
                    qInfo() << "Already Dependent App:" << appId << " is Running/Launch In Progress";
                    continue;
                }

                /* Ignore If Kill is requested & Dependent App is already Killed or Kill in progress */
                if ((AFM_APP_STATE_NOT_RUNNING == depAppStateReq) &&
                    ((AFM_APP_STATE_NOT_RUNNING == dependentAppState) ||
                     (AFM_APP_STATE_KILL_IN_PROGRESS == dependentAppState)))
                {
                    qInfo() << "Already Dependent App:" << appId << " is Killed/Kill In Progress";
                    continue;
                }

                /* Ignore If Exit is requested & Dependent App is already Exited or Exit in progress */
                if ((AFM_APP_STATE_SUSPENDED == depAppStateReq) &&
                    ((AFM_APP_STATE_SUSPENDED == dependentAppState) ||
                     (AFM_APP_STATE_NOT_RUNNING == dependentAppState) ||
                     (AFM_APP_STATE_KILL_IN_PROGRESS == dependentAppState) ||
                     (AFM_APP_STATE_SUSPEND_IN_PROGESS == dependentAppState)))
                {
                    qInfo() << "Already Dependent App:" << appId << " is Exited/Exit In Progress";
                    continue;
                }

                appStateChangePendingList.append(appStateChangeInfo);
                qInfo() << "Added State Change Request for Dependent App:" << appId << " State:" << depAppStateReq;
            }
        }
    } while (0);

    /* If App State Change Pending List is formed Successfully then add to Actual List */
    if (AFM_STATUS_SUCCESS == retStatus)
    {
        m_appStateChangePendList << appStateChangePendingList;
    }

    return retStatus;
}


/**
 * @brief processAppLaunchRequest - Processes App Launch Request.
 * @param appStartEventInfo - Contains Application Start Event Information.
 * @param launchAppAction - App Launch Action.
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
 */
eAFM_Status AFMView::processAppLaunchRequest(tAFM_AppStateChangeInfo appStartInfo,
                                             eAFM_AppStateSwitchAction launchAppAction)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;   //Return Status of the API
    eAFM_Status status = AFM_STATUS_FAILED;   //Return Status of Called API
    Application* pAppToLaunch = NULL; //Application of App to be Launched
    QList<int> dependentAppIdList = QList<int> (); //Dependent App Id List for the App to be Launched

    do
    {
        /* Get the Launch OTT App */
        pAppToLaunch = getApp(appStartInfo.m_appStateInfo.m_appId);
        if (NULL == pAppToLaunch)
        {
            qWarning() << "App not Found for App Id:" << appStartInfo.m_appStateInfo.m_appId;
            break;
        }

        /* Validate App Switch Action */
        if ((AFM_APP_STATE_SWITCH_PROCEED != launchAppAction) &&
            (AFM_APP_STATE_SWITCH_PEND != launchAppAction))
        {
            qWarning() << "Invalid App Switch Action:" << launchAppAction;
            break;
        }

        /* Check if the App to be Launched has Dependent Apps to be Launched as well */
        dependentAppIdList = pAppToLaunch->getDependentAppIdList();
        if (true == dependentAppIdList.isEmpty())
        {
            qInfo() << "No dependent Apps for App Id:" << appStartInfo.m_appStateInfo.m_appId;
        }

        /* Launch App */
        if (AFM_APP_STATE_SWITCH_PROCEED == launchAppAction)
        {
            /* Add Dependent Apps to Pending State Change List, before Launching the App */
            if (false == dependentAppIdList.isEmpty())
            {
                status = addDepAppsStateChangeRequestToPendingList(dependentAppIdList,
                                                                   AFM_APP_STATE_RUNNING);
                /* If It Fails, Dont block App Launch */
                if (AFM_STATUS_SUCCESS != status)
                {
                    qWarning() << "Failed to Add Dependent Apps to Pending State Change List App Id:"
                               << appStartInfo.m_appStateInfo.m_appId;
                }
            }

            /* Request for Application Launch */
            status = processAppStateRequest(appStartInfo);
            /* If App Launch Fails, Return as Failed */
            if (AFM_STATUS_SUCCESS != status)
            {
                qWarning() << "Failed to Request App launch for App Id:"
                           << appStartInfo.m_appStateInfo.m_appId;
                break;
            }

            qInfo() << "Successfully Requested App launch for App Id:"
                    << appStartInfo.m_appStateInfo.m_appId;

            /* Update Current Primary App Pointer to Launch in Progress App */
            setCurrentPrimaryApp(pAppToLaunch);
            m_recentPrimaryLaunchAppId = (eAFM_AppId)pAppToLaunch->getAppId();
            qInfo() << "Successfully Updated Current Primary App to App:"
                    << pAppToLaunch->getAppName();

            retStatus = AFM_STATUS_SUCCESS;
        }
        /* Pend App launch */
        else
        {
            /* Add to List of Pending App State Change Requests */
            qInfo() << "Num of Pending App State Change List:" << m_appStateChangePendList.size();
            m_appStateChangePendList.append(appStartInfo);
            qInfo() << "Successfully added App Launch Request for App Id:"
                    << pAppToLaunch->getAppId() << " to the Pending List";

            /* Add Dependent Apps to Pending State Change List, After Adding App to Pending List */
            if (false == dependentAppIdList.isEmpty())
            {
                status = addDepAppsStateChangeRequestToPendingList(dependentAppIdList,
                                                                   AFM_APP_STATE_RUNNING);
                /* If It Fails, Dont block App Launch */
                if (AFM_STATUS_SUCCESS != status)
                {
                    qWarning() << "Failed to Add Dependent Apps to Pending State Change List App Id:"
                               << appStartInfo.m_appStateInfo.m_appId;
                }
            }
            retStatus = AFM_STATUS_SUCCESS;
        }
    } while(0);

    return retStatus;
}


/**
 * @brief processDepAppLaunch - Processes Dep App Launch Request.
 * @param exitAppId - primary Launch App Id.
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
 */
eAFM_Status AFMView::processDepAppLaunch(eAFM_AppId primaryLaunchAppId)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;   //Return Status of the API
    eAFM_Status status = AFM_STATUS_FAILED;   //Return Status of Called API
    Application* pAppToLaunch = NULL; //Application of Primary App
    QList<int> dependentAppIdList = QList<int> (); //Dependent App Id List of the Primary App

    do
    {
        /* Get the Launch OTT App */
        pAppToLaunch = getApp(primaryLaunchAppId);
        if (NULL == pAppToLaunch)
        {
            qWarning() << "App not Found for App Id:" << primaryLaunchAppId;
            break;
        }

        /* Fetch the Dependent App to be Launched */
        dependentAppIdList = pAppToLaunch->getDependentAppIdList();
        if (true == dependentAppIdList.isEmpty())
        {
            qInfo() << "No dependent Apps for App Id:" << primaryLaunchAppId;
        }
        else
        {
            /* As there is no exit reason during launch, setting it to AFM_APP_EXIT_REASON_RESERVED */
            eAFM_AppId depAppId = (eAFM_AppId)(pAppToLaunch->getDepAppIdForLoadingScreen());
            if(true == dependentAppIdList.contains(depAppId))
            {
                QString depAppLaunchParam = pAppToLaunch->getDepAppLaunchParamForLoadingScreen();

                tAFM_AppStateChangeInfo depAppStateReq =
                    {{(eAFM_AppId)depAppId, AFM_APP_STATE_RUNNING}, depAppLaunchParam, AFM_APP_EXIT_REASON_RESERVED, false};

                status = processAppStateRequest(depAppStateReq);
                if (AFM_STATUS_SUCCESS != status)
                {
                    qWarning() << "Process App State Request Failed for App Id:" << depAppId;
                    break;
                }
                else
                {
                    /* Adding to Pending State Change List with Started Flag as true */
                    depAppStateReq.m_isAppStateChangeStarted = true;
                    m_appStateChangePendList.append(depAppStateReq);
                }

                retStatus = AFM_STATUS_SUCCESS;
            }
            else
            {
                qWarning() << "depAppId:" << depAppId <<" is not a dependent app of primary app " << primaryLaunchAppId;
            }
        }
    } while(0);

    return retStatus;
}


/**
 * @brief processAppExitRequest - Processes App Exit Request.
 * @param exitAppId - Exit App Id.
 * @param exitState - Exit State of App.
 * @param exitReason - Exit Reason for App.
 * @param exitAppAction - App Exit Action.
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
 */
eAFM_Status AFMView::processAppExitRequest(eAFM_AppId exitAppId,
                                           eAFM_AppState exitStateReq,
                                           eAFM_ExitReason exitReason,
                                           eAFM_AppStateSwitchAction exitAppAction)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;   //Return Status of the API
    eAFM_Status status = AFM_STATUS_FAILED;   //Return Status of Called API
    Application *pAppToStop = NULL; //App to be Stopped.
    bool isBackgroundedAppExit = false; //Flag to indicate whether its a Backgrounded App Exit.
    QList<int> dependentAppIdList = QList<int> (); //Dependent App Id List for the App to be Exited

    do
    {
        /* Validate App Id */
        if (false == isValidAppId(exitAppId))
        {
            qWarning() << "Invalid App Id:" << exitAppId;
            break;
        }

        /* Check if the App Exit is for Primary/Dependent App */
        /* As per Current requirement, only Primary App Can be exited via Request */
        pAppToStop = getApp(exitAppId);
        if ((NULL == pAppToStop) || (AFM_APP_SUB_TYPE_PRIMARY != pAppToStop->getAppSubType()))
        {
            qWarning() << "Failed to request App Exit: Invalid App Exit Request";
            break;
        }

        /* Validate Exit State */
        if ((AFM_APP_STATE_NOT_RUNNING != exitStateReq) && (AFM_APP_STATE_SUSPENDED != exitStateReq))
        {
            qWarning() << "Invalid App Exit State Requested:" << exitStateReq;
            break;
        }

        /* The Suspend State Request can only be requested for Current Primary App */
        /* So if the request is other than current Primary App then return error */
        if ((NULL == m_pCurrentPrimaryApp) || (exitAppId != m_pCurrentPrimaryApp->getAppId()))
        {
            if (AFM_APP_STATE_SUSPENDED == exitStateReq)
            {
                qWarning() << "Invalid Suspend State Request. Since App:"
                           << exitAppId << " is not Current Primary App";
                break;
            }

            /* Set Backgrounded Primary App Exit Flag */
            isBackgroundedAppExit = true;
        }

        /* Validate Exit Reason */
        if (false == isValidAppExitReason(exitReason))
        {
            qWarning() << "Invalid App Exit Reason:" << exitReason;
            break;
        }

        /* Validate App Switch Action */
        if ((AFM_APP_STATE_SWITCH_PROCEED != exitAppAction) &&
            (AFM_APP_STATE_SWITCH_PEND != exitAppAction))
        {
            qWarning() << "Invalid App Switch Action:" << exitAppAction;
            break;
        }

        /* Set Exit Reason as User Kill */
        /* During Exit App State Change Metadata is not used, so Setting Empty String */
        tAFM_AppStateChangeInfo appStateChangeInfo = {{exitAppId, exitStateReq}, QString(), exitReason, false};

        /* Exit App */
        if (AFM_APP_STATE_SWITCH_PROCEED == exitAppAction)
        {
            status = processAppStateRequest(appStateChangeInfo);
            /* If App Exit Fails, Send as Failed */
            if (AFM_STATUS_SUCCESS != status)
            {
                qWarning() << "Failed to Request App Exit for App Id:" << exitAppId;
                break;
            }

            qInfo() << "Successfully Requested App Exit for App Id:" << exitAppId;

            /* If its Backgrounded App Exit, Add the request to pending list, with Started flag as true */
            /* This is needed to track the state changes of Apps, other than Current Primary Application */
            if (true == isBackgroundedAppExit)
            {
                appStateChangeInfo.m_isAppStateChangeStarted = true;
                qInfo() << "Num of Pending App State Change List:" << m_appStateChangePendList.size();
                m_appStateChangePendList.append(appStateChangeInfo);
                qInfo() << "Successfully added App Exit Request for App Id:" << exitAppId
                        << " to the Pending List";
            }
        }
        /* Pend App Exit */
        else
        {
            /* Add to List of Pending App State Change Requests */
            qInfo() << "Num of Pending App State Change List:" << m_appStateChangePendList.size();
            m_appStateChangePendList.append(appStateChangeInfo);
            qInfo() << "Successfully added App Exit Request for App Id:" << exitAppId
                    << " to the Pending List";
        }

        /* Check if its a Backgrounded App Exit */
        /* No need to exit Dependent Apps if its Backgrounded Primary App kill */
        if (false == isBackgroundedAppExit)
        {
            /* Check if the App to be Exited, has Dependent Apps to be Exited as well */
            dependentAppIdList = m_pCurrentPrimaryApp->getDependentAppIdList();
            if (true == dependentAppIdList.isEmpty())
            {
                qInfo() << "No dependent Apps for App Id:" << exitAppId;
            }
            else
            {
                /* Add Dependent Apps to Pending State Change List, After Adding App to Pending List */
                /* For Performance Dependent Apps as not killed, only Suspended */
                /* If Suspend is not supported by Dependent App, then it will kill the App */
                status = addDepAppsStateChangeRequestToPendingList(dependentAppIdList,
                                                                   AFM_APP_STATE_SUSPENDED);
                if (AFM_STATUS_SUCCESS != status)
                {
                    qWarning() << "Failed to Add Dependent Apps to Pending State Change List App Id:"
                               << exitAppId;
                    break;
                }
            }
        }

        retStatus = AFM_STATUS_SUCCESS;

    } while(0);

    return retStatus;
}


/**
 * @brief processAppReStartRequest - Processes App Re-Start Request.
 * @param appId - Id of Application to be Re-Started.
 * @param appStateReq - State of Application on Re-Start.
 * @param launchSource - App Launch Source.
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
 */
eAFM_Status AFMView::processAppReStartRequest(eAFM_AppId appId, eAFM_AppState appStateReq,
                                              QString launchSource)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;   //Return Status of the API
    Application* pAppToReStart = NULL; //Instance of App to be Re-Started
    QString launchArgs = QString(); //Launch Arguments for the App
    QString appLaunchParam = QString(); //Formatted App Launch Param
    eAFM_ExitReason exitReason = AFM_APP_EXIT_REASON_RESERVED;

    do
    {
        /* Get the OTT App Instance for the given App Id */
        pAppToReStart = getApp(appId);
        if (NULL == pAppToReStart)
        {
            qWarning() << "App not Found for App Id:" << appId;
            break;
        }

        /* Validate App State to be Re-Started along with launch Source */
        if (AFM_APP_STATE_RUNNING == appStateReq)
        {
            if (0 != QString::compare(launchSource,
                                      AFM_LAUNCH_PARAM_LAUNCH_SOURCE_RESTART_ON_EXIT_JSON_VALUE,
                                      Qt::CaseSensitive))
            {
                qWarning() << "Invalid Launch Source:" << launchSource
                           << " for Re-Start to Active State Request:" << appStateReq;
                break;
            }

            qInfo() << "Valid Launch Source:" << launchSource
                    << " for Re-Start to Active State Request:" << appStateReq;
        }
        else if (AFM_APP_STATE_SUSPENDED == appStateReq)
        {
            if (0 != QString::compare(launchSource,
                                      AFM_LAUNCH_PARAM_LAUNCH_SOURCE_SUSPEND_ON_EXIT_JSON_VALUE,
                                      Qt::CaseSensitive))
            {
                qWarning() << "Invalid Launch Source:" << launchSource
                           << " for Re-Start to Suspend State Request:" << appStateReq;
                break;
            }

            qInfo() << "Valid Launch Source:" << launchSource
                    << " for Re-Start to Suspend State Request:" << appStateReq;
        }
        else
        {
            qWarning() << "Invalid Re-Start State:" << appStateReq
                       << " or Re-Start Launch Source:" << launchSource;
            break;
        }

        /* Create Formatted Launch Parameter for the OTT App */
        LaunchParameter* launchParam = LaunchParameter::createLaunchParameter((eAFM_AppId)appId);
        if (NULL != launchParam)
        {
            QJsonObject launchArgsJSON = QJsonObject();
            launchArgsJSON.insert(AFM_LAUNCH_PARAM_LAUNCH_SOURCE_JSON_HEADER,
                                  launchSource);

            bool dialSupport = pAppToReStart->isDialSupported();
            QMap <QString, QString> launchSrcValMaps = pAppToReStart->getLaunchSrcValueMapList();

            retStatus = launchParam->buildFormattedLaunchArgs(launchArgsJSON, dialSupport,
                                                              launchSrcValMaps, appLaunchParam);
            if (AFM_STATUS_SUCCESS == retStatus)
            {
                /* Get the length of Launch Parameter */
                int launchArgsLength = launchArgs.length() + 1; //Adding 1 for Null Character
                if (launchArgsLength > AFM_MAX_APP_LAUNCH_PARAM_SIZE)
                {
                    qWarning() << "Can't Restart App:" << appId << " as Launch Parameter exceeds its Limit:"
                               << AFM_MAX_APP_LAUNCH_PARAM_SIZE;
                    break;
                }
            }
            else
            {
                qWarning() << "Failed to Create Launch Param for Re-Start Request for App Id:" << appId;
                break;
            }
        }

        /* As there is no exit reason for this case, setting it to AFM_APP_EXIT_REASON_RESERVED */
        tAFM_AppStateChangeInfo appReStartInfo
                        = {{(eAFM_AppId)appId, appStateReq}, appLaunchParam, exitReason, true};

        /* Request for Application Re-Start */
        retStatus = processAppStateRequest(appReStartInfo);
        /* If App Re-Start Fails, Return as Failed */
        if (AFM_STATUS_SUCCESS != retStatus)
        {
            qWarning() << "Failed to Request App ReStart for App Id:" << appId;
            break;
        }

        qInfo() << "Successfully Requested App ReStart for App Id:" << appId;

        if (AFM_APP_STATE_RUNNING == appStateReq)
        {
            /* Update Current Primary App Pointer to Launch in Progress App */
            setCurrentPrimaryApp(pAppToReStart);
            qInfo() << "Successfully Updated Current Primary App to App:" << pAppToReStart->getAppName();
        }
        else
        {
            /* Add to Pending State Change List with Started Flag as true */
            m_appStateChangePendList.append(appReStartInfo);
        }

        retStatus = AFM_STATUS_SUCCESS;
    } while(0);

    return retStatus;
}


/**
 * @brief checkMemoryForAppLaunch - Checks Memory Availability for App Launch of given App Id.
 * @param appId - Id of App for which memory is needed for App Launch
 * @return true if memory available or false is memory is unavailable.
 */
bool AFMView::checkMemoryForAppLaunch(int appId)
{
    bool isMemoryAvailable = false; //Return Status of API
    QList<eAFM_AppState> appStates = QList<eAFM_AppState>();

    /* Inserting the States to check the Max Number of Primary Alive Apps.
    Since initialization of appStates on declaration with {} is failed for Airtel target with the below error , hence we are using insert method.  Error : C++98 'appStates' must be initialized by constructor, not by '{...}' */
    appStates.insert(0,AFM_APP_STATE_RUNNING);
    appStates.insert(1,AFM_APP_STATE_SUSPENDED);
    appStates.insert(2,AFM_APP_STATE_SUSPEND_IN_PROGESS);
    appStates.insert(3,AFM_APP_STATE_KILL_IN_PROGRESS);

    /* Get List of Apps in Running,Suspend and Suspend inProgress State */
    QList<int> primaryAppsAlive = getListOfAppsInState(AFM_APP_SUB_TYPE_PRIMARY,appStates);

    /* If No Primary Apps are Alive, then set memory available */
    if (true == primaryAppsAlive.isEmpty())
    {
        isMemoryAvailable = true;
    }
    else
    {
        /* More than One Primary App is allowed to be in Alive State */
        if(primaryAppsAlive.size() == getMaxNumOfOttXAppsAlive())
        {
            /* Check if Current Primary App is suspended, then Memory is available */
            if(true == primaryAppsAlive.contains(appId))
            {
                /* Set Memory Availability to true */
                isMemoryAvailable = true;
            }
        }
        else
        {
            isMemoryAvailable = true;
        }
    }

    return isMemoryAvailable;
}


/*
 **************************************************************************
 * List of Public Function Implementation
 **************************************************************************
 */

/**
 * @brief handleAppStartRequest - Handles Start Request for given Application.
 *        Below are various steps involved in handling App Start Request
 *           Step1: Check if Launch Request is already a Pending Request. If so Ignore.
 *           Step2: When No App is Running - Check if Memory is Available for App launch.
 *                    If Available - Launch App, else Exit Background Apps.
 *           Step3: When Current Primary App is available - Check if App Launch is for same App.
 *                    If so, Ignore if App is Launching/Running. Else wait for App Exit & Re-launch.
 *           Step4: When Launch is for Different App - Check the State of Current App.
 *                  If Current Primary App is Running - Kill Current App & Pend New App Launch
 *                  If Current Primary App is Launching - Pend Current App Kill & Pend New App Launch
 *                  If Current Primary App is Suspending - Pend Current App Kill & Pend New App Launch
 *                  If Current Primary App is Exiting - Pend New App Launch
 *           Step5: Process Exit Requests.
 *           Step6: Process Launch Requests.
 *           Step7: Send Intent Response in case of failure.
 * @param appStartEventInfo - Contains Application Start Event Information.
 * @return None.
 */
void AFMView::handleAppStartRequest(const tAFM_AppStartEventInfo &appStartEventInfo)
{
    eAFM_Status status = AFM_STATUS_FAILED;   //Return Status of Called API
    eAFM_AppId launchAppId = appStartEventInfo.m_appId;
    int exitAppId = AFM_APP_ID_INVALID;
    QString appLaunchParam = QString(appStartEventInfo.m_launchParam);
    eAFM_RequestType requestType = appStartEventInfo.m_requestType;
    Application *pCurrentPrimaryApp = NULL; //Current Primary App
    Application *pAppToStart = NULL; //App To be Started
    eAFM_AppStateSwitchAction launchAppAction = AFM_APP_STATE_SWITCH_INVALID; //State Switch Action for launch App request
    eAFM_AppStateSwitchAction exitAppAction = AFM_APP_STATE_SWITCH_INVALID; //State Switch Action for exit App request
    eAFM_ExitReason exitReason = AFM_APP_EXIT_REASON_USER_KILL; //Exit Reason for Backgrounded/Running App
    bool launchReqIgnore = false; // To Ignore DBUS launch request if no primary app in launch in progress or running state

    qInfo() << "launchAppId:" << launchAppId
            << " launchParams:" << appLaunchParam << " RequestType:" << requestType;

    Intent afmIntent = getIntent(); //AFM Intent
    IntentResponse afmIntentResp = IntentResponse(); //Intent Response to be sent
    QString intentStatus = QString(); //Status of Intent to be sent
    QString intentExitAction = QString(); //Exit Action of Intent to be sent
    bool sendIntentResp = false; //Intent Handle Status
    bool isIntentHandled = false; //Intent Handle Status
    bool isMemoryAvailable = false; //Flag to indicate whether memory is available for App Launch

    do
    {
        /* Check if AFM Intent is Valid */
        if (false == afmIntent.isValid())
        {
            qWarning() << "Invalid App Framework Mgr Intent.";
            break;
        }

        /* Check if Request Type sent to AFM is Valid */
        if (false == isValidRequestType(requestType))
        {
            qWarning() << "Invalid AFM Request Type:" << requestType;
            break;
        }

        pCurrentPrimaryApp = getCurrentPrimaryApp();

        /* Check if Request Type is DBUS[DIAL based request] and ignore it if any app launch in progress */
        if (requestType == AFM_REQUEST_TYPE_DBUS)
        {
            if (NULL == pCurrentPrimaryApp)
            {
                launchReqIgnore = true;
            }
            else
            {
                eAFM_AppState primaryAppState = pCurrentPrimaryApp->getAppState();
                /* If primary app is in running or suspend/kill in progress state then only handle Dbus Launch request else ignore */
                if ((AFM_APP_STATE_RUNNING != primaryAppState)
                    && (AFM_APP_STATE_SUSPEND_IN_PROGESS!= primaryAppState)
                    && (AFM_APP_STATE_KILL_IN_PROGRESS!= primaryAppState))
                {
                    launchReqIgnore = true;
                }
            }

            if(launchReqIgnore == true)
            {
                qWarning() << "Ignoring this DBUS[DIAL based request] Since no primary app is running/launch in progress state" << requestType;
                break;
            }
        }

        /* Check if the App Launch is for Primary/Dependent App */
        /* As per Current requirement, only Primary App Can be launched via Request */
        pAppToStart = getApp(launchAppId);
        if ((NULL == pAppToStart) || (AFM_APP_SUB_TYPE_PRIMARY != pAppToStart->getAppSubType()))
        {
            qWarning() << "Failed to request App Launch: Invalid App Launch Request";

            /* Update response status as Failed & error code as Launch App Failed */
            intentStatus = AFM_INTENT_STATUS_JSON_VALUE_FAILED;
            intentExitAction = AFM_INTENT_STATUS_JSON_VALUE_INVALID_INTENT;
            sendIntentResp = true;
            isIntentHandled = false;
            break;
        }

        /* Get the State of the App to be Launched */
        eAFM_AppState stateOfAppToBeLaunched = pAppToStart->getAppState();

        /* As there is no exit reason during launch, setting it to AFM_APP_EXIT_REASON_RESERVED */
        tAFM_AppStateChangeInfo newAppStateReq
            = {{launchAppId, AFM_APP_STATE_RUNNING}, appLaunchParam, AFM_APP_EXIT_REASON_RESERVED, false};

        /* Step1: Check if there is already App Launch in the Pending List. If so Ignore the request */
        if (true == isAppStateChangeReqAlreadyExists(newAppStateReq.m_appStateInfo))
        {
            qWarning() << "Failed to request App Launch: Request Already Exists.";

            /* Update response status as Failed & error code as Launch App Failed */
            intentStatus = AFM_INTENT_STATUS_JSON_VALUE_FAILED;
            intentExitAction = AFM_INTENT_EXIT_ACTION_JSON_VALUE_PIOTT_APP_LAUNCH_FAIL;
            sendIntentResp = true;
            isIntentHandled = false;
            break;
        }

        /* Step2: When No Primary App is Running - Check if Memory is Available for App launch.
                  If Available - Launch App, else Exit Backgrounded Primary Apps. */

        /* Check if Memory is available for App Launch. If no memory is available,
        then kill background App & add New App Launch to Pending List */
        isMemoryAvailable = checkMemoryForAppLaunch(launchAppId);

        if (NULL == pCurrentPrimaryApp)
        {
            if (true == isMemoryAvailable)
            {
                /* Check the State of the App to be Launched. If any Background App Kill Request (Or)
                   Boot to Suspend is in progress, Add to Pending List */
                if ((AFM_APP_STATE_KILL_IN_PROGRESS == stateOfAppToBeLaunched) ||
                    (AFM_APP_STATE_SUSPEND_IN_PROGESS == stateOfAppToBeLaunched))
                {
                    launchAppAction = AFM_APP_STATE_SWITCH_PEND;
                }
                else
                {
                    launchAppAction = AFM_APP_STATE_SWITCH_PROCEED;
                }
            }
            else
            {
                launchAppAction = AFM_APP_STATE_SWITCH_PEND;
                QList<eAFM_AppState> appStates = QList<eAFM_AppState>();

                /* To check the Max Number of Primary Alive Apps with Suspended State .
                Since initialization of appStates on declaration with {} is failed for Airtel target with the below error , hence we are using insert method.  Error : C++98 'appStates' must be initialized by constructor, not by '{...}' */
                appStates.insert(0,AFM_APP_STATE_SUSPENDED);

                /*If Multiple Apps are suspended then the first app in the list will be exited*/
                QList<int> exitAppIds = getListOfAppsInState(AFM_APP_SUB_TYPE_PRIMARY,appStates);
                if(false == exitAppIds.isEmpty())
                {
                    exitAppId = exitAppIds.first();
                    if(AFM_APP_ID_INVALID != exitAppId)
                    {
                        exitAppAction = AFM_APP_STATE_SWITCH_PROCEED;
                    }
                    else
                    {
                        qWarning() << "Invalid AppId in List of Apps in Suspended State" << exitAppId;
                    }
                }
                else
                {
                    /* Since initialization of appStates on declaration with {} is failed for Airtel target with the below error , hence we are using insert method. Error : C++98 'appStates' must be initialized by constructor, not by '{...}' */
                    appStates.replace(0,AFM_APP_STATE_SUSPEND_IN_PROGESS);
                    appStates.insert(1,AFM_APP_STATE_KILL_IN_PROGRESS);
                    exitAppIds = getListOfAppsInState(AFM_APP_SUB_TYPE_PRIMARY,appStates);
                    if(false == exitAppIds.isEmpty())
                    {
                        exitAppId = exitAppIds.first();
                        if(AFM_APP_ID_INVALID != exitAppId)
                        {
                            /*Exit will pend if Suspend is in progress.*/
                            exitAppAction = AFM_APP_STATE_SWITCH_PEND;
                        }
                        else
                        {
                            qWarning() << "Invalid AppId in List of Apps in Suspend and Kill ,In Progress State" << exitAppId;
                        }
                    }
                }
                exitReason = AFM_APP_EXIT_REASON_LOW_RESOURCE;
            }
        }
        /* Step3: Handle When Requested App is same as Current Primary App */
        else if (launchAppId == pCurrentPrimaryApp->getAppId())
        {
            eAFM_AppState currPrimaryAppState = pCurrentPrimaryApp->getAppState();
            /* If App is already Launched or launch in Progress & send Intent as Failure */
            if ((AFM_APP_STATE_LAUNCH_IN_PROGRESS == currPrimaryAppState) ||
                (AFM_APP_STATE_RUNNING == currPrimaryAppState))
            {
                /* Send Intent Response as Failed & Error Code as App is already running */
                qInfo() << pCurrentPrimaryApp->getAppName() << ":App Alreading in Running or Launch in Progress";
                intentStatus = AFM_INTENT_STATUS_JSON_VALUE_FAILED;
                intentExitAction = AFM_INTENT_EXIT_ACTION_JSON_VALUE_PIOTT_APP_LAUNCH_FAIL;
                sendIntentResp = true;
                isIntentHandled = false;
                break;
            }
            /* If App Exit/Suspend in Progress then Put App Launch to Pending State */
            else if ((AFM_APP_STATE_SUSPEND_IN_PROGESS == currPrimaryAppState) ||
                     (AFM_APP_STATE_KILL_IN_PROGRESS == currPrimaryAppState))
            {
                launchAppAction = AFM_APP_STATE_SWITCH_PEND;
            }
        }
        /* Step4: Handle When Request App is different from Current Primary App */
        else
        {
            int currPrimaryAppId = pCurrentPrimaryApp->getAppId();
            eAFM_AppState currPrimaryAppState = pCurrentPrimaryApp->getAppState();

            /* Set Exit App Id to Current Primary App Id as we need to exit Current Primary App */
            exitAppId = currPrimaryAppId;
            /* If the app supports suspend-on-bootup, set appropriate reason */
            QList<int> suspendOnBootUpAppList = m_afmConfigInfo.getListOfAppsToSuspendOnBootup();
            if (false == suspendOnBootUpAppList.isEmpty()
                && true == suspendOnBootUpAppList.contains(currPrimaryAppId))
            {
                exitReason = AFM_APP_EXIT_REASON_LOW_RESOURCE;
            }
            else
            {
                /* Set Exit Reason as User Navigated out of Primary App */
                exitReason = AFM_APP_EXIT_REASON_USER_NAV;
            }

            updateIVPAInfo(requestType, pAppToStart);

            /* If a Different App is Running, then Kill that App & Pend New App Launch */
            if (AFM_APP_STATE_RUNNING == currPrimaryAppState)
            {
                launchAppAction = AFM_APP_STATE_SWITCH_PEND;
                exitAppAction = AFM_APP_STATE_SWITCH_PROCEED;
            }
            /* If Exit is in Progress for a Different App, then Pend New App Launch */
            else if (AFM_APP_STATE_KILL_IN_PROGRESS == currPrimaryAppState)
            {
                launchAppAction = AFM_APP_STATE_SWITCH_PEND;
                exitAppAction = AFM_APP_STATE_SWITCH_INVALID;
            }
            /* If Suspend is in Progress for a Different App,
               then Pend Exit of the Different App & then Pend Launch of New App as well */
            else if (AFM_APP_STATE_SUSPEND_IN_PROGESS == currPrimaryAppState)
            {
                launchAppAction = AFM_APP_STATE_SWITCH_PEND;
                exitAppAction = AFM_APP_STATE_SWITCH_PEND;
            }
            /* If Launch is in Progress for a Different App,
               then Pend Exit of the Different App & then Pend Launch of New App as well */
            else if (AFM_APP_STATE_LAUNCH_IN_PROGRESS == currPrimaryAppState)
            {
                launchAppAction = AFM_APP_STATE_SWITCH_PEND;
                exitAppAction = AFM_APP_STATE_SWITCH_PEND;
            }
        }

        qInfo() << "launchAppAction:" << launchAppAction << " launchAppId:" << launchAppId
                << " exitAppAction:" << exitAppAction << " exitAppId:" << exitAppId;

        /* Step5: Process Depedent App in case of delay in Launch of Primary App.
            With SystemUI launch , we can display Ex: Loading Message until primary App Launches */
        bool isLoadingScreenReqArg = pAppToStart->isLoadingScreenRequired();
        qInfo() << " isLoadingScreenReqArg : " << isLoadingScreenReqArg;
        if(isLoadingScreenReqArg == true)
        {
            status = processDepAppLaunch((eAFM_AppId)launchAppId);
            /* If Dependent App(SystemUI) Fails, then ignore it*/
            if (AFM_STATUS_SUCCESS != status)
            {
                qWarning() << "Process Dependent App Launch Failed for Primary AppId:" << launchAppId;
            }
        }

        /* Step6: Process Exit App Requests, if needed */
        if (AFM_APP_STATE_SWITCH_INVALID != exitAppAction)
        {
            eAFM_AppState exitAppStateReq = AFM_APP_STATE_NOT_RUNNING;

            /* Check Memory availability.
            If memory is available , then check if suspend supported(if yes then suspend the app , else kill)
            If no memory is available,then kill background App */

            if(true == isMemoryAvailable)
            {
                bool suspendSupport = pCurrentPrimaryApp->isSuspendSupported();

                if (true == suspendSupport)
                {
                    exitAppStateReq = AFM_APP_STATE_SUSPENDED;
                }
            }
            status = processAppExitRequest((eAFM_AppId)exitAppId, exitAppStateReq,
                                           exitReason, exitAppAction);
            /* If App Exit Fails, Send App Intent as Failed */
            if (AFM_STATUS_SUCCESS != status)
            {
                qWarning() << "Process App Exit Failed for AppId:" << exitAppId;
                sendIntentResp = true;
                isIntentHandled = false;
                intentStatus = AFM_INTENT_STATUS_JSON_VALUE_FAILED;
                intentExitAction = AFM_INTENT_EXIT_ACTION_JSON_VALUE_PIOTT_APP_EXIT_FAIL;
                break;
            }
            qInfo() << "Process App Exit Success for AppId:" << exitAppId;
        }

        /* Step7: Process Launch App Requests. */
        status = processAppLaunchRequest(newAppStateReq, launchAppAction);
        /* If App Launch Fails, Send App Intent as Failed */
        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Process App Launch Failed for AppId:" << launchAppId;
            sendIntentResp = true;
            isIntentHandled = false;
            intentStatus = AFM_INTENT_STATUS_JSON_VALUE_FAILED;
            intentExitAction = AFM_INTENT_EXIT_ACTION_JSON_VALUE_PIOTT_APP_LAUNCH_FAIL;
        }
        qInfo() << "Process App Launch Success for AppId:" << launchAppId;
    } while(0);

    /* Send Intent Response, if Needed */
    if ((true == sendIntentResp) && (requestType == AFM_REQUEST_TYPE_INTENT))
    {
        /* Form Intent Result */
        status = sendIntentResult(intentStatus, intentExitAction, isIntentHandled, launchAppId);
        if (AFM_STATUS_SUCCESS == status)
        {
            qInfo() << "Successfully Posted Intent Response";
        }
        else
        {
            qInfo() << "Failed to Post Intent Response";
        }
    }

    return;
}

/**
 * @brief updateIVPAInfo - Update the IVPA info incase of Hot key or
 *                         DBUS based app launch handled with in AFM
 * @param requestType - Type of app launch request.
 * @param *pAppToStart - Application to be started
 * @return None.
 */
void AFMView:: updateIVPAInfo(eAFM_RequestType requestType, Application *pAppToStart)
{
#ifdef FEATURE_ANALYTICS_LOGGER
    QJsonObject ivpaObj = QJsonObject();
    QJsonObject appIVPAInfo = QJsonObject();

    if((requestType != AFM_REQUEST_TYPE_INTENT) && (pAppToStart != NULL))
    {
        appIVPAInfo.insert(AFM_ANALYTICS_APPID, pAppToStart->getAppName());
        appIVPAInfo.insert(AFM_ANALYTICS_APPTYPE, AFM_ANALYTICS_APPTYPE_NATIVE);
        appIVPAInfo.insert(AFM_ANALYTICS_APPNAME, pAppToStart->getAppName());

        if (requestType == AFM_REQUEST_TYPE_DBUS)
        {
            ivpaObj.insert(AFM_ANALYTICS_IVPA, appIVPAInfo);
            ivpaObj.insert(AFM_LAUNCH_PARAM_LAUNCH_SOURCE_JSON_HEADER, AFM_LAUNCH_PARAM_LAUNCH_SOURCE_DIAL_JSON_VALUE);
        }
        else if (requestType == AFM_REQUEST_TYPE_HOTKEY)
        {
            appIVPAInfo.insert(AFM_ANALYTICS_REMOTE_KEY_CODE, QString::number(getLastSentKeyId(), 16).toUpper());
            ivpaObj.insert(AFM_ANALYTICS_IVPA, appIVPAInfo);
            ivpaObj.insert(AFM_LAUNCH_PARAM_LAUNCH_SOURCE_JSON_HEADER, AFM_LAUNCH_PARAM_LAUNCH_SOURCE_REMOTE_HOTKEY_JSON_VALUE);
        }
        else
        {
            qWarning() << "Unknown requestType:" <<requestType;
        }

        pAppToStart->setAppIVPAInfo(ivpaObj);
    }
#else
    Q_UNUSED(requestType);
    Q_UNUSED(pAppToStart);
    qWarning() << "FEATURE_ANALYTICS_LOGGER not defined";
#endif /* FEATURE_ANALYTICS_LOGGER */
}

/**
 * @brief handleAppPayloadRequest - Handle App Paylaoad data and send to Application.
 * @param appPayloadData - Contains App id, App Payload type and Payload.
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
 */
eAFM_Status AFMView::handleAppPayloadRequest(const tAFM_AppPayloadEventInfo &appPayloadData)
{
    eAFM_AppPayloadType appPayloadType = appPayloadData.m_appPayloadType;
    QString appPayload = QString(appPayloadData.m_appPayload);
    eAFM_Status retStatus = AFM_STATUS_FAILED; //Return Status of Called API
    eAFM_AppId appId = appPayloadData.m_appId;
    Application *pCurrentPrimaryApp = NULL;
    Application *pApp = NULL;

    qInfo() << "AppId:" << appId << "PayloadType:" << appPayloadType
            << "AppPayload:" << appPayload;

    do
    {
        /* Fetch the app instance */
        pApp = getApp(appId);
        if (NULL == pApp)
        {
            qWarning() << "Could not get the instance of the given app id " << appId;
            break;
        }

        /* Check if App Payload Type sent to AFM is Valid */
        if (false == isValidAppPayloadType(appPayloadType))
        {
            qWarning() << "Invalid App Payload Type:" << appPayloadType;
            break;
        }

        /* Check if Current Primary App is available */
        pCurrentPrimaryApp = getCurrentPrimaryApp();
        if (NULL == pCurrentPrimaryApp)
        {
            qWarning() << "Failed to handle App Payload due to current Primary App not available.";
            break;
        }
        else
        {
            eAFM_AppState appState = pApp->getAppState();
            if (AFM_APP_STATE_RUNNING == appState)
            {
                retStatus = pApp->sendPayload(appPayloadType, appPayload);
            }
        }
    } while(0);

    if (retStatus != AFM_STATUS_SUCCESS)
    {
        qWarning() << "Send Payload request failed";
    }
    else
    {
        qDebug() << "Send Payload request succeeded";
    }
    return retStatus;
}

/**
 * @brief handleSystemRequest - request to retrieve or validate information on system.
 * @param appPayloadData - Contains App name and information for request type.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMView::handleSystemRequest(const tAFM_SystemRequestInfo &appPayloadData)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED; //Return Status of Called API
    QString appName = QString(appPayloadData.m_appName);
    QString reqType = QString(appPayloadData.m_reqType);
    QString reqInfo = QString(appPayloadData.m_reqInfo);
    QString respInfo = QString();
    QString respStatus = QString(AFM_VERIFY_PIN_NOT_OK);
    QString errMessage = QString(AFM_VERIFY_PIN_UNKNOWN_ERROR);
    Application *pCurrentPrimaryApp = NULL;

    qInfo() << "appName:" << appName << "reqType:" << reqType << " reqInfo: " << reqInfo;

    do
    {
        /* Check if Current Primary App is available to send request */
        pCurrentPrimaryApp = getCurrentPrimaryApp();
        if (NULL == pCurrentPrimaryApp)
        {
            qWarning() << "Failed to handle App Payload due to current Primary App not available.";
            break;
        }

        eAFM_AppState currPrimaryAppState = pCurrentPrimaryApp->getAppState();
        if (AFM_APP_STATE_RUNNING != currPrimaryAppState)
        {
            qWarning() << "handleSystemRequest app is not in running state";
            break;
        }

        if (reqType == XAPP_REQUEST_TYPE_VALIDATE_PIN)
        {
            retStatus = verifyPin(reqInfo, respStatus, errMessage);
            qInfo() << "verifyPin returned with status: " << retStatus << "respStatus: " << respStatus;

            if(appName == pCurrentPrimaryApp->getAppName())
            {
                retStatus = pCurrentPrimaryApp->systemResponse(reqType, respInfo, respStatus, errMessage);
                qInfo() << "systemResponse returned with retStatus: " << retStatus;
            }
            else
            {
                /* response wont be sent if app requested is not current primary app */
                qWarning() << "requested appname and current primary appname are not matching!.";
            }
        }
        else
        {
            qWarning() << "handleSystemRequest invalid request type";
        }

    } while(0);

    return retStatus;
}

/**
 * @brief handleAppStopRequest - Handles Stop Request for given Application.
 *        Below are various steps involved in handling App Stop Request
 *           Step1: Check if Stop Request is already a Pending Request. If so Ignore.
 *           Step2: When Current Primary App is not available,
 *                  - Only allowed Stop Request is to Kill a background App.
 *                  - Else Return as the request cannot be processed.
 *           Step3: When Stop Request is not for Current Primary App,
 *                  - Only allowed Stop Request is to Kill a background App.
 *                  - Else Return as the request cannot be processed.
 *           Step4: When Stop Request is for Current Primary App - Check if Suspend is supported.
 *                       If Request is to Suspend and Suspend is not supported, then request is invalid.
 *           Step5: When Stop Request is for Current Primary App - Check the State of the App.
 *                       If Current Primary App is Running - Process Kill/Suspend Request.
 *                       If Current Primary App is Launching - Pend Kill/Suspend Request till App is Launched.
 *                       If Current Primary App is Suspending - If Kill Request Pend till App is Suspended.
 *                                                    - If Suspend Request then Ignore.
 *                       If Current Primary App is Exiting - If Suspend Request, return as the request is Invalid.
 *                                                 - If Kill Request then Ignore.
 *                       If Current Primary App is Killed - then Ignore the request.
 * @param appStopEventInfo - Contains Application Stop Event Information.
 * @return None.
 */
void AFMView::handleAppStopRequest(const tAFM_AppStopEventInfo &appStopEventInfo)
{
    eAFM_Status status = AFM_STATUS_FAILED;   //Return Status of Called API
    eAFM_AppId exitAppId = appStopEventInfo.m_appId;
    eAFM_AppState appExitStateReq = appStopEventInfo.m_appStateReq;
    eAFM_ExitReason exitReason = appStopEventInfo.m_exitReason;
    eAFM_RequestType requestType = appStopEventInfo.m_requestType;
    Application *pCurrentPrimaryApp = NULL; //Current Primary App
    Application *pAppToStop = NULL; //App to be Stopped
    eAFM_AppStateSwitchAction exitAppAction = AFM_APP_STATE_SWITCH_INVALID; //State Switch Action for exit App request

    qInfo() << "ExitAppId:" << exitAppId << " AppExitStateReq:" << appExitStateReq
            << "ExitReason" << exitReason << " RequestType:" << requestType;

    do
    {
        /* Check if Request Type sent to AFM is Valid */
        if (false == isValidRequestType(requestType))
        {
            qWarning() << "Invalid AFM Request Type:" << requestType;
            break;
        }

        /* Check if App Id sent to AFM is Valid */
        if (false == isValidAppId(exitAppId))
        {
            qWarning() << "Failed to request App Exit: Invalid App Id";
            break;
        }

        /* Check if the App Exit is for Primary/Dependent App */
        /* As per Current requirement, only Primary App Can be exited via Request */
        pAppToStop = getApp(exitAppId);
        if ((NULL == pAppToStop) || (AFM_APP_SUB_TYPE_PRIMARY != pAppToStop->getAppSubType()))
        {
            qWarning() << "Failed to request App Exit: Invalid App Exit Request";
            break;
        }

        /* Check if App Exit State sent to AFM is Valid */
        if ((AFM_APP_STATE_NOT_RUNNING != appExitStateReq) && (AFM_APP_STATE_SUSPENDED != appExitStateReq))
        {
            qWarning() << "Failed to request App Exit: Invalid App Exit State";
            break;
        }

        /* Check if App Exit Reason sent to AFM is Valid */
        if (false == isValidAppExitReason(exitReason))
        {
            qWarning() << "Failed to request App Exit: Invalid App Exit Reason";
            break;
        }

        /* As there is no App Metadata during Exit, setting it to Empty String */
        tAFM_AppStateChangeInfo newAppStateReq = {{exitAppId, appExitStateReq}, QString(), exitReason, false};

        /* Step1: Check if there is already App Exit in the Pending List. If so Ignore the request */
        if (true == isAppStateChangeReqAlreadyExists(newAppStateReq.m_appStateInfo))
        {
            qWarning() << "Failed to request OTT App Exit: Request Already Exists.";
            break;
        }

        /* Get the State of the App to be Exited */
        eAFM_AppState stateOfAppToBeExited = pAppToStop->getAppState();

        /* Step2 & 3: Check if Current Primary App is available.
                      If Not Available Or If Requested App is different from Current Primary App,
                      Only allowed Stop Request is to Kill a background App. */
        pCurrentPrimaryApp = getCurrentPrimaryApp();

        if ((NULL == pCurrentPrimaryApp) || (exitAppId != pCurrentPrimaryApp->getAppId()))
        {
            if (AFM_APP_STATE_NOT_RUNNING == appExitStateReq)
            {
                if (AFM_APP_STATE_SUSPENDED == stateOfAppToBeExited)
                {
                    exitAppAction = AFM_APP_STATE_SWITCH_PROCEED;
                }
                else if (AFM_APP_STATE_KILL_IN_PROGRESS == stateOfAppToBeExited)
                {
                    qWarning() << "Already another Kill Request is in progress. Ignoring App Stop Request";
                    break;
                }
                else if (AFM_APP_STATE_NOT_RUNNING == stateOfAppToBeExited)
                {
                    qWarning() << "Already App is Killed. Ignoring App Stop Request";
                    break;
                }
                else
                {
                    qWarning() << "Invalid App Stop Request. Requested App is not in desired State:"
                               << stateOfAppToBeExited;
                    break;
                }
            }
            else
            {
                qWarning() << "Invalid App Stop Request. Cannot Stop App:" << exitAppId;
                break;
            }
        }
        /* Handle When Requested App is same as Current Primary App */
        else
        {
            /* Step4: Get Suspend Support Flag for Current Primary App */
            bool isSuspendSupported = pCurrentPrimaryApp->isSuspendSupported();

            if ((false == isSuspendSupported) && (appExitStateReq == AFM_APP_STATE_SUSPENDED))
            {
                qWarning() << "Failed to request OTT App Suspend: Suspend not Supported by App:"
                           << exitAppId;
                break;
            }

            /* Step5: Process Stop Request based on Current State of the App. */
            eAFM_AppState currAppState = stateOfAppToBeExited;

            /* If App is Running, then allow the Exit Request */
            if (AFM_APP_STATE_RUNNING == currAppState)
            {
                exitAppAction = AFM_APP_STATE_SWITCH_PROCEED;
            }
            /* If App launch is in Progress, then pend the Exit Request */
            else if (AFM_APP_STATE_LAUNCH_IN_PROGRESS == currAppState)
            {
                exitAppAction = AFM_APP_STATE_SWITCH_PEND;
            }
            else if (AFM_APP_STATE_SUSPEND_IN_PROGESS == currAppState)
            {
                /* If Exit State Requested is to Suspend, then Ignore the request */
                if (AFM_APP_STATE_SUSPENDED == appExitStateReq)
                {
                    qInfo() << "Already another Suspend Request in Progress. So Ignoring..";
                    break;
                }
                /* If App Suspend in Progress, then Put App Kill Request to Pending State */
                else
                {
                    exitAppAction = AFM_APP_STATE_SWITCH_PEND;
                }
            }
            else if (AFM_APP_STATE_KILL_IN_PROGRESS == currAppState)
            {
                /* If Exit State Requested is to Kill, then Ignore the request */
                if (AFM_APP_STATE_NOT_RUNNING == appExitStateReq)
                {
                    qInfo() << "Already another Kill Request is in Progress. So Ignoring..";
                    break;
                }
                /* If App Kill in Progress, then Suspend Request Cannot be Processed */
                else
                {
                    qWarning() << "Kill Request is in Progress. So Cannot Process Suspend Request";
                    break;
                }
            }
            else
            {
                qInfo() << "Failed to request App Exit State: " << appExitStateReq
                        << ".As App:" << exitAppId << " is already Killed";
                break;
            }
        }

        qInfo() << " exitAppAction:" << exitAppAction << " exitAppId:" << exitAppId;

        /* Process Exit App Requests, if needed */
        if (AFM_APP_STATE_SWITCH_INVALID != exitAppAction)
        {
            status = processAppExitRequest(exitAppId, appExitStateReq, exitReason, exitAppAction);
            /* Check the Status of App Stop Request */
            if (AFM_STATUS_SUCCESS != status)
            {
                qWarning() << "App Stop Request Failed for AppId:" << exitAppId;
                break;
            }
            qInfo() << "App Stop Request Success for AppId:" << exitAppId;
        }
    } while(0);

    return;
}

void AFMView::handleLowResourceResolved(void)
{
    eAFM_Status status = AFM_STATUS_FAILED;   //Return Status of Called API
    /* Get List of the Apps to be Suspended on BootUp */
    QList<int> suspendOnBootUpAppList = m_afmConfigInfo.getListOfAppsToSuspendOnBootup();

    for (int index = 0; index < suspendOnBootUpAppList.size(); index++)
    {
        Application* pApplication = getApp(suspendOnBootUpAppList[index]);
        if (pApplication == NULL)
        {
            qWarning() << "No application found at index:" << index;
        }
        else
        {
            eAFM_AppId appId = (eAFM_AppId)pApplication->getAppId();
            eAFM_AppState appState = (eAFM_AppState)pApplication->getAppState();
            eAFM_ExitReason exitReason = (eAFM_ExitReason)pApplication->getAppExitReason();
            /* Skip
             * if Not Killed
             * OR Killed but not due to low resource */
            if ((AFM_APP_STATE_NOT_RUNNING != appState)
                || (AFM_APP_STATE_NOT_RUNNING == appState && AFM_APP_EXIT_REASON_LOW_RESOURCE != exitReason))
            {
                qDebug() << "Application did not exit due to low resource. Skipping appId:"
                         << appId;
                continue;
            }
            status = processAppReStartRequest(appId, AFM_APP_STATE_SUSPENDED,
                                              AFM_LAUNCH_PARAM_LAUNCH_SOURCE_SUSPEND_ON_EXIT_JSON_VALUE);
            /* If App Suspends Fails, then Return */
            if (AFM_STATUS_SUCCESS != status)
            {
                qWarning() << "Failed to Request Suspend State for App:" << appId;
                break;
            }

            qInfo() << "Successfully Requested Suspend State for App:" << appId;
        }
    }
}

/**
 * @brief handleSuspendAppsOnBootUpRequest - Handles Suspend Apps Request on Bootup.
 * @param None.
 * @return None.
 */
void AFMView::handleSuspendAppsOnBootUpRequest(void)
{
    eAFM_Status status = AFM_STATUS_FAILED;   //Return Status of Called API

    do
    {
        /* Get List of the Apps to be Suspended on BootUp */
        QList<int> suspendOnBootUpAppList = m_afmConfigInfo.getListOfAppsToSuspendOnBootup();

        /* Check if AppList is Empty */
        if (true == suspendOnBootUpAppList.isEmpty())
        {
            qInfo() << "No Apps to be Suspended on Bootup. Ignoring Boot To Suspend Request..";
            break;
        }

        /* For Each of the Valid App Id, Request & add the Suspend Request to Pending List */
        foreach(const int &appId, suspendOnBootUpAppList)
        {
            status = processAppBootOnSuspendRequest((eAFM_AppId) appId);
            if (AFM_STATUS_SUCCESS != status)
            {
                qWarning() << "Failed to request to Suspend App:" << appId
                           << " on Bootup. Continue Boot on Suspend Request for other Apps.";
                continue;
            }
            else
            {
                qInfo() << "Successfully requested to Suspend App:" << appId << " on Bootup";
            }
        }
    } while(0);

    return;
}


/**
 * @brief processAppBootOnSuspendRequest - Processes App Boot on Suspend Request.
 * @param appId - Id of Application to be Suspended on Bootup.
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
 */
eAFM_Status AFMView::processAppBootOnSuspendRequest(eAFM_AppId appId)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;   //Return Status of the API
    eAFM_Status status = AFM_STATUS_FAILED;   //Return Status of the Called API
    eAFM_AppState appStateReq = AFM_APP_STATE_SUSPENDED;
    eAFM_ExitReason exitReason = AFM_APP_EXIT_REASON_RESERVED;
    QString appName = QString(); //App Name
    QString appLaunchParam = QString(); //App Launch Param
    Application *pApplication = NULL; //Application Instance

    do
    {
        pApplication = getApp(appId);
        if (NULL == pApplication)
        {
            qWarning() << "Ignoring Boot To Suspend Request.. Invalid Instance for App:" << appId;
            break;
        }

        appName = pApplication->getAppName();

        bool suspendSupport = pApplication->isSuspendSupported();
        /* Check if Suspend is supported before adding the Suspend Request to Pending List */
        if (false == suspendSupport)
        {
            qWarning() << "Ignoring Boot To Suspend Request.. Suspend Not Supported for App:"
                       << appName;
            break;
        }

        /* Check If it's a Primary App, If so check launch is allowed or not */
        if (AFM_APP_SUB_TYPE_PRIMARY == pApplication->getAppSubType())
        {
            bool isLaunchAllowed = false; //return value launch allowed or not
            bool isBootOnSuspendLaunch = true; //For boot on supend launch. Default value is true
            int launchFailureReason = 0; // App launch failure reson

            /* Request app launch is alowed or not on Boot on Suspend.Last agurment true for bootonsuspend */
            isLaunchAllowed = isAppLaunchAllowed (appName, launchFailureReason, isBootOnSuspendLaunch);
            if (false == isLaunchAllowed)
            {
                qWarning() << "Ignoring Boot To Suspend Request.. App Launch is Not allowed for App:"
                           << appName << " due to failure reason:"<< launchFailureReason;

                /* Incase Boot on Suspend was not allowed due to Provisioning Update,
                   then once the App is provisioned, then we need to suspend the App.
                   So to achieve this add those Apps to the deferred Boot on Suspend App List */
                if ((AFM_APP_LAUNCH_DENIAL_REASON_PROV_UPDATE_NOT_READY == launchFailureReason) ||
                    (AFM_APP_LAUNCH_DENIAL_REASON_PROV_UPDATE_IN_PROGRESS == launchFailureReason) ||
                    (AFM_APP_LAUNCH_DENIAL_REASON_PROV_UPDATE_ABOUT_TO_START == launchFailureReason))
                {
                    if (false == m_bootOnSuspendDeferAppList.contains(appId))
                    {
                        m_bootOnSuspendDeferAppList.append(appId);
                        qInfo() << "Boot on Suspend for App:" << appName
                                << " has been deferred due to Provisioning Update...";
                    }
                }

                break;
            }

            /* If Max Num of apps alive reached then skip the app moving to suspend state */
            /* Get List of Apps in Suspend State and Suspend in progress State*/
            QList<eAFM_AppState> appStates = QList<eAFM_AppState>();

            /* To check the Max Number of Primary Alive Apps with Suspended and Suspend In Progress States
            Since initialization of appStates on declaration with {} is failed for Airtel target with the below error ,
            hence we are using insert method.  Error : C++98 'appStates' must be initialized by constructor, not by '{...}' */
            appStates.insert(0,AFM_APP_STATE_SUSPENDED);
            appStates.insert(1,AFM_APP_STATE_SUSPEND_IN_PROGESS);

            /* Get List of Apps in Running,Suspend and Suspend inProgress State */
            QList<int> primaryAppsAlive = getListOfAppsInState(AFM_APP_SUB_TYPE_PRIMARY,appStates);
            if (primaryAppsAlive.size() == getMaxNumOfOttXAppsAlive())
            {
                /* App is not suspended during bootup as the no of apps alive has crossed max limit.
                   Reconfigure the apps to be suspended on bootup accordingly.*/
                qWarning() << "Ignoring Boot To Suspend Request.. As Max Num Of Ott XApps Alive Reached for App:"<< appName;
                break;
            }
        }
        /* Get Launch Parameters for Boot to Suspend Scenario */
        QString launchArgs = pApplication->getBootToSuspendLaunchArgs();

        /* Create Launch Parameter if Available. Launch Parameter configuration is currently available only to OTT Apps */
        LaunchParameter* launchParam = LaunchParameter::createLaunchParameter((eAFM_AppId)appId);
        if (NULL != launchParam)
        {
            /* Convert the Bootup Launch Args to Json Object */
            QJsonObject launchArgsJSON = QJsonObject();
            launchArgsJSON.insert(AFM_LAUNCH_PARAM_LAUNCH_SOURCE_JSON_HEADER,
                                 AFM_LAUNCH_PARAM_LAUNCH_SOURCE_SUSPEND_ON_BOOTUP_JSON_VALUE);
            launchArgsJSON.insert(AFM_LAUNCH_PARAM_BOOTUP_ARGS_JSON_HEADER, launchArgs);
            qInfo() << "Successfully Converted the Bootup Launch Args to Json Object";

            bool dialSupport = pApplication->isDialSupported();
            QMap <QString, QString> launchSrcValMaps = pApplication->getLaunchSrcValueMapList();

            status = launchParam->buildFormattedLaunchArgs(launchArgsJSON, dialSupport, launchSrcValMaps, appLaunchParam);
            if (AFM_STATUS_SUCCESS == status)
            {
                /* Get the length of Launch Parameter */
                int launchArgsLength = launchArgs.length() + 1; //Adding 1 for Null Character
                if (launchArgsLength > AFM_MAX_APP_LAUNCH_PARAM_SIZE)
                {
                    qWarning() << "Can't Boot in Suspended Mode for App:" << appName
                               << " as Launch Parameter exceeds its Limit:" << AFM_MAX_APP_LAUNCH_PARAM_SIZE;
                    break;
                }
            }
        }
        else
        {
            appLaunchParam = launchArgs;
        }

        /* As there is no exit reason for this case, setting it to AFM_APP_EXIT_REASON_RESERVED */
        tAFM_AppStateChangeInfo appStateChangeInfo
                        = {{(eAFM_AppId)appId, appStateReq}, appLaunchParam, exitReason, true};

        /* Check if Duplicates are there */
        if (true == isAppStateChangeReqAlreadyExists(appStateChangeInfo.m_appStateInfo))
        {
            qInfo() << "Ignoring to request App State Change: Request Already Exists.";
            retStatus = AFM_STATUS_SUCCESS;
            break;
        }

        /* Request for Application Suspend */
        retStatus = processAppStateRequest(appStateChangeInfo);
        /* If App Suspends Fails, then Return */
        if (AFM_STATUS_SUCCESS != retStatus)
        {
            qWarning() << "Failed to Request Suspend State for App:" << appName;
            break;
        }

        qInfo() << "Successfully Requested Suspend State for App:" << appName;

        /* Update App State to Suspend in Progress */
        retStatus = pApplication->setAppState(AFM_APP_STATE_SUSPEND_IN_PROGESS);
        if (AFM_STATUS_SUCCESS != retStatus)
        {
            qWarning() << "Failed to Set Suspend State for App:" << appName;
            break;
        }

        qInfo() << "Successfully Set App State to " << AFM_APP_STATE_SUSPEND_IN_PROGESS;

        /* Add to Pending State Change List with Started Flag as true */
        /* TODO - Revisit to check if adding to pending List can be avoided */
        m_appStateChangePendList.append(appStateChangeInfo);
        qInfo() << "Successfully requested to Suspend App:" << appName << " on Bootup";
    }while (0);

    return retStatus;
}

/**
 * @brief handleDefferedSuspendMode - Checks and puts the app in suspend mode if due to some reason it was deferred
 * @param provisionAppId - Id of Application to be Suspended on Bootup.
 * @param appName:OTT app name
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
 */
eAFM_Status AFMView::handleDefferedSuspendMode(eAFM_AppId provisionAppId,QString appName)
{
    eAFM_Status retStatus = AFM_STATUS_SUCCESS;   //Return Status of the API

    /* Check if Boot on Suspend for any App is deferred */
    if (true == m_bootOnSuspendDeferAppList.isEmpty())
    {
        qDebug() << "handleDefferedSuspendMode Boot on Supend was not deferred for any App. No Action Needed.";
    }
    /* Check if the App Id of the Provisioned App and Deferred App are same */
    /* If not, ignore, else Suspend the App whose Boot on Suspend was deferred */
    /* TODO: Currently we dont have Multiple Apps with same provisioning which needs to be suspended on bootup
             So in future we need details of list of Apps associated with same provisioning to support this */
    else if (false == m_bootOnSuspendDeferAppList.contains(provisionAppId))
    {
        qDebug() << "Boot on Supend was not deferred for App:"
                 << appName << ". No Action Needed.";
    }
    else
    {
        /* Request for Application for Boot on Suspend */
        retStatus = processAppBootOnSuspendRequest(provisionAppId);
        /* If Boot on Suspend Request Fails, then Return */
        if (AFM_STATUS_SUCCESS != retStatus)
        {
            qWarning() << "Failed to Request Boot on Suspend for App:"<< appName;
            retStatus = AFM_STATUS_FAILED;
        }
        else
        {
            m_bootOnSuspendDeferAppList.removeOne(provisionAppId);
            qInfo() << "handleDefferedSuspendMode Successfully Requested Boot on Suspend for App:"<< appName;
        }
    }
    return retStatus;
}


/**
 * @brief handleAppStateAck - Handles State Acknowledgement for the Application.
 * @param pAFMViewInstance - Contains Instance of AFM View.
 * @param appStateChngAckInfo - Contains  Application State Change Acknowledgement Information.
 * @return None.
 */
void AFMView::handleAppStateAck(const tAFM_AppStateChangeAckInfo &appStateChngAckInfo)
{
    eAFM_Status status = AFM_STATUS_FAILED;   //Return Status of Called API
    eAFM_AppId appId = appStateChngAckInfo.m_appId;
    eAFM_AppState appStateAck = appStateChngAckInfo.m_appStateAck;
    eAFM_ExitReason exitReason = appStateChngAckInfo.m_exitReason;
    QString appName = QString(); //App Name
    Application *pCurrentPrimaryApp = NULL; //Current Primary App

    qInfo() << "AppId:" << appId << " AppState:" << appStateAck << " exitReason:" << exitReason;

    do
    {
        /* Invalid App Id. So return as Intent Failed */
        if (false == isValidAppId(appId))
        {
            qWarning() << "Failed to Handle App State Change Ack: Invalid App Id";
            break;
        }

        pCurrentPrimaryApp = getCurrentPrimaryApp();
        qInfo() << "Current Primary App :" << pCurrentPrimaryApp;

#if (defined FEATURE_ANALYTICS_LOGGER || ENABLE_AVS)
        Application *pApplication = getApp(appId);
        eAFM_AppState appState = AFM_APP_STATE_NOT_RUNNING;

        if (NULL != pApplication)
        {
            appState = pApplication->getAppState();
        }
#endif /* FEATURE_ANALYTICS_LOGGER */

        /* Handle the New App State based on State returned from Acknowledgement */
        if (AFM_APP_STATE_RUNNING == appStateAck)
        {
            status = handleActiveStateAck(pCurrentPrimaryApp, appId);
        }
        else if (AFM_APP_STATE_SUSPENDED == appStateAck)
        {
            status = handleSuspendStateAck(pCurrentPrimaryApp, appId, exitReason);
        }
        else if (AFM_APP_STATE_NOT_RUNNING == appStateAck)
        {
            status = handleKilledStateAck(pCurrentPrimaryApp, appId, exitReason);
        }
        else
        {
            qWarning() << "Failed to Handle App State Change Ack: Invalid App State" << appStateAck;
            break;
        }

        /* Validate App State Change Ack Handling Status */
        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to Handle App State Change Ack. Status:" << status;
            break;
        }

#ifdef FEATURE_ANALYTICS_LOGGER
        QString eventType = AFM_ANALYTICS_EVENT_EXIT;
        bool launchStatus = AFM_ANALYTICS_LAUNCH_SUCCESS;

        if (AFM_APP_STATE_RUNNING == appStateAck)
        {
            eventType = AFM_ANALYTICS_EVENT_LAUNCH;
        }
        else
        {
            /* When EXIT called during APP Launch in progress state, then it a Launch Fail. */
            if (AFM_APP_STATE_LAUNCH_IN_PROGRESS == appState)
            {
                qWarning() << "LAUNCH FAIL:: exitReason = " << exitReason;
                eventType = AFM_ANALYTICS_EVENT_LAUNCH;
                launchStatus = AFM_ANALYTICS_LAUNCH_FAILURE;
            }
        }
        logAppIVPAInfo(pApplication, eventType, getIVPAExitReason(exitReason), launchStatus);

        if ((eventType == AFM_ANALYTICS_EVENT_EXIT) && (pApplication != NULL))
        {
            /*Reset IVPA info, so that background events (Netflix kill during WPE app launch) will not reported*/
            pApplication->setAppIVPAInfo(QJsonObject());
        }
#endif /* FEATURE_ANALYTICS_LOGGER */

#ifdef ENABLE_AVS
        QString appName = QString();

        if (pApplication != NULL)
        {
            if ((pCurrentPrimaryApp != NULL) && (pApplication == pCurrentPrimaryApp))
            {
                appName = pApplication->getAppName();

                if (false == appName.isEmpty())
                {
                    if (AFM_APP_STATE_RUNNING == appStateAck)
                    {
                        notifyAppFocusChangeToVc(appName, true);
                    }
                    else if ((AFM_APP_STATE_NOT_RUNNING == appStateAck) ||
                             (AFM_APP_STATE_SUSPENDED == appStateAck))
                    {
                        /*  In progress notification in app ack need not be provided to VC */
                        notifyAppFocusChangeToVc(appName, false);
                    }
                }
                else
                {
                    qWarning() << "Failed to notify the focus change since app name is not available ";
                }
            }
            else
            {
                qWarning() << "State notification is not for primary app";
            }
        }
        else
        {
            qWarning() << "Failed to notify the change in app focus";
        }
#endif

        qInfo() << "Successfully Handled App State Change Ack for App:" << appId;

        /* Check if any pending requests are available */
        if (false == m_appStateChangePendList.isEmpty())
        {
            /* Process Pending App State Change Requests */
            status = handlePendingStateChangeRequest();
            if (AFM_STATUS_SUCCESS != status)
            {
                qWarning() << "Failed to Process Pending State Change Events. Status:" << status;
                break;
            }
            qInfo() << "Successfully Processed Pending State Change Events.";
        }

        /* If there are no pending requests available, then send Intent Response, if required */
        /* In Few Scenarios the Pending List Updation will happen inside handlePendingStateChangeRequest() */
        if (true == m_appStateChangePendList.isEmpty())
        {
            /* Send Intent Result if its an App Exit Acknowledgement & If Primary App is Exited */
            if (((AFM_APP_STATE_NOT_RUNNING == appStateAck) || (AFM_APP_STATE_SUSPENDED == appStateAck)) &&
                (NULL == getCurrentPrimaryApp()))
            {
                /* Send Intent Response */
                status = sendIntentResult(m_primaryAppExitReason, true);
                if (AFM_STATUS_SUCCESS != status)
                {
                    qWarning() << "Couldn't Send Intent Result Status:" << status;
                }
                else
                {
                    qInfo() << "Successfully Sent Intent Result";
                    /* Send Request to Suspend Apps on Low Resource Resolved */
                    tAFM_EventInfo suspendOnLowResourceResolvedEvtInfo; //All the members are assigned one-by-one below
                    suspendOnLowResourceResolvedEvtInfo.m_eventId = AFM_EVENT_LOW_RESOURCE_RESOLVED;
                    suspendOnLowResourceResolvedEvtInfo.m_eventPayload.m_dummyEventInfo = 0; // No Payload Needed

                    status = m_pOsUtilInstance->msgQueueSend(m_afmTaskMsgQ,
                            &suspendOnLowResourceResolvedEvtInfo,
                            sizeof(suspendOnLowResourceResolvedEvtInfo),
                            AFM_MSGQ_PRIO_LOW);
                    if (AFM_STATUS_SUCCESS != status)
                    {
                        qWarning() << "Failed to request Suspend for the Apps.";
                    }
                    else
                    {
                        qInfo() << "Successfully requested to Suspend Apps on Low Resource resolved.";
                    }
                }
            }
        }
    } while(0);

    return;
}


/**
 * @brief handleKeyEvent - Handles Key Event for Primary Application.
 * @param keyEventInfo - Contains Key Event Information.
 * @return None.
 */
void AFMView::handleKeyEvent(const tAFM_KeyEventInfo &keyEventInfo)
{
    eAFM_Status status = AFM_STATUS_FAILED;   //Return Status of Called API
    uint32_t hdiKeyId = keyEventInfo.m_keyId;
    eAFM_KeyState keyState = keyEventInfo.m_keyState;
    Application *pCurrentPrimaryApp = NULL;
    Application *pDependentApp = NULL;

    qInfo() << "hdiKeyId:" << hex << hdiKeyId << " keyState:" << keyState;

    do
    {
        /* Check if given keyId is valid */
        bool validHdiKeyId = isValidHDIKeyId(hdiKeyId);
        if (false == validHdiKeyId)
        {
            qWarning() << "Invalid key Id:" << hdiKeyId;
            break;
        }

        /* Check if given key State is valid */
        bool validKeyState = isValidKeyState(keyState);
        if (false == validKeyState)
        {
            qWarning() << "Invalid key state:" << keyState;
            break;
        }

        /* if there is no Current Primary App, then no need to process the key */
        pCurrentPrimaryApp = getCurrentPrimaryApp();
        if (NULL == pCurrentPrimaryApp)
        {
            qInfo() << "Current Primary App is not available. Ignoring Key:" << hex << hdiKeyId;
            break;
        }

        /* Check if Current Primary App is Running. If not ignore the key */
        if (AFM_APP_STATE_RUNNING != pCurrentPrimaryApp->getAppState())
        {
            qInfo() << "Current Primary App is not running. Ignoring Key:" << hex << hdiKeyId;
            break;
        }

        /* Get the App Id of the Current Primary App */
        eAFM_AppId appId = (eAFM_AppId)pCurrentPrimaryApp->getAppId();

        /* Check if given key is System Hot Key or App Exit Key.
           If so Exit/Suspend the App */
        QList <uint32_t> sysHotKeys = getSysHotKeys();
        if ((-1 != sysHotKeys.indexOf(hdiKeyId)) ||
            (true == pCurrentPrimaryApp->isAppExitKey(hdiKeyId)))
        {
            /* Process only UP Key State. As DOWN/REPEAT needs to Ignored */
            if (AFM_KEY_UP == keyState)
            {
                eAFM_AppState appStateReq = AFM_APP_STATE_NOT_RUNNING;
                eAFM_AppStateSwitchAction appExitAction = AFM_APP_STATE_SWITCH_PROCEED;
                /* Set Exit Reason as user navigation */
                eAFM_ExitReason exitReason = AFM_APP_EXIT_REASON_USER_NAV;
                bool suspendSupport = pCurrentPrimaryApp->isSuspendSupported();

                qInfo() << "Key:" << hex << hdiKeyId << " is a App Exit Key.";

                /* Check if the App supports Suspend State.
                   Then set App Request State as Suspended, else killed */
                if (true == suspendSupport)
                {
                    appStateReq = AFM_APP_STATE_SUSPENDED;
                }

                /* Process App State Exit/Suspend */
                status = processAppExitRequest(appId, appStateReq, exitReason, appExitAction);

                /* Check if App Exit/Suspend Fails */
                if (AFM_STATUS_SUCCESS != status)
                {
                    qWarning() << "Cannot Handle Key:" << hex << hdiKeyId;
                }
                else
                {
                    /* Update lastSentKeyId */
                    setLastSentKeyId(hdiKeyId);
                    qInfo() << "Sent Request to Exit App:" << appId;
                }
            }
            else
            {
                qInfo() << "Ignoring DOWN/REPEAT Key Event for Sys Hot Key/App Exit Key:"
                        << hex << hdiKeyId;
            }
        }
        /* Check if given key is App Supported Key. If so send key to the App */
        else if (true == pCurrentPrimaryApp->isAppSupportedKey(hdiKeyId))
        {
            if (AFM_STATUS_SUCCESS == processAppSupportedKey(pCurrentPrimaryApp,
                                                                hdiKeyId,
                                                                keyState))
            {
                qInfo() << "Sent Process Key Request for Key:"
                        << hex << hdiKeyId << " to App:" << appId;
                /* Update lastSentKeyId */
                setLastSentKeyId(hdiKeyId);
            }
            else
            {
                qWarning() << "Cannot Send Process Key Request for Key:"
                           << hex << hdiKeyId;
            }
        }
        /* check 1.any dependent Apps like SystemUI app present and
                 2. if given key is Dependent App Supported Key,
             if so, send the key to the App*/
        else if(true == isDependentAppSupportedKey(pCurrentPrimaryApp,
                                                    hdiKeyId,
                                                    &pDependentApp))
        {
            if (AFM_STATUS_SUCCESS == processAppSupportedKey(pDependentApp,
                                                                hdiKeyId,
                                                                keyState))
            {
                qInfo() << "Sent Process Key Request to Dependent App for Key:"
                        << hex << hdiKeyId ;
            }
            else
            {
                qWarning() << "Cannot Send Process Key Request to Dependent App for Key:"
                           << hex << hdiKeyId;
            }
        }
        /* If Hot Key is received for Launching a New App, process the same */
        else
        {
            int appId = AFM_APP_ID_INVALID; //Application Id
            Application* pApplication = NULL; //Application Instance
            bool appLaunchNeeded = false; //Flag indicating whether App Launch is needed

            /*ToDo : currently Astro-Metro App scope doesnt include launching app using Hot key . If it comes in future , it will be handled as part of CR.*/
            for (appId = 0; appId < AFM_APP_ID_MAX; appId++)
            {
                pApplication = getApp(appId);
                if (NULL != pApplication)
                {
                    /* Check if given is a valid App Hot Key */
                    if (true == pApplication->isAppHotKey(hdiKeyId))
                    {
                        /* Check if App Hot Key is for Current Primary App */
                        if (appId != pCurrentPrimaryApp->getAppId())
                        {
                            appLaunchNeeded = true;
                            /* Update lastSentKeyId */
                            setLastSentKeyId(hdiKeyId);
                            qInfo() << "Received Hot Key:" << hex << hdiKeyId
                                    << " to launch App:" << appId;
                        }
                        else
                        {
                            qWarning() << "Ignoring Hot Key:" << hex << hdiKeyId
                                       << " as App:" << appId << " already running";
                        }
                        break;
                    }
                }
            }

            /* If it is valid request to launch App via hot key,
               Send a request for the same */
            if (true == appLaunchNeeded)
            {
                /* Form Launch Paramter Arguments */
                QJsonObject argumentsJSON = QJsonObject();
                QString launchArgs = QString();
                bool isDialSupported = pApplication->isDialSupported();
                QMap <QString, QString> launchSrcValMaps = pApplication->getLaunchSrcValueMapList();

                /* Set Launch Source as Remote */
                argumentsJSON.insert(AFM_LAUNCH_PARAM_LAUNCH_SOURCE_JSON_HEADER, AFM_LAUNCH_PARAM_LAUNCH_SOURCE_REMOTE_HOTKEY_JSON_VALUE);

                LaunchParameter* launchParam = LaunchParameter::createLaunchParameter((eAFM_AppId)appId);
                if (NULL != launchParam)
                {
                    status = launchParam->buildFormattedLaunchArgs(argumentsJSON, isDialSupported, launchSrcValMaps, launchArgs);

                    if (AFM_STATUS_SUCCESS == status)
                    {
                        /* Get the length of Launch Parameter */
                        int launchArgsLength = launchArgs.length() + 1; //Adding 1 for Null Character
                        if (launchArgsLength > AFM_MAX_APP_LAUNCH_PARAM_SIZE)
                        {
                            qWarning() << "Couldn't Process Hot Key:" << hex << hdiKeyId
                                       << " as Launch Parameter exceeds its Limit" << AFM_MAX_APP_LAUNCH_PARAM_SIZE;
                        }
                        else
                        {
                            tAFM_AppStartEventInfo appStartEventInfo;
                            appStartEventInfo.m_appId = (eAFM_AppId)appId;
                            appStartEventInfo.m_requestType = AFM_REQUEST_TYPE_HOTKEY;

                            /* Copy String as per the length of the Launch Parameter */
                            strncpy(appStartEventInfo.m_launchParam, launchArgs.toUtf8(), launchArgsLength);
                            appStartEventInfo.m_launchParam[launchArgsLength - 1] = '\0';

                            qInfo() << "Sending Request to Launch App:" << appId
                                    << " into State:" << AFM_APP_STATE_RUNNING
                                    << " with LaunchParams:" << "";

                            qPerformanceDebug("AppName:%s, launchParam:%s keyID:0x%X",
                                                getMatchingAppName(appId).toUtf8().constData(),
                                                appStartEventInfo.m_launchParam,hdiKeyId);

                            /* Exiting Current Running App will be handled inside Start request and
                               this New App launch Request will be moved to Pending Request.
                               Once Acknowledgement is received for Exiting Current Primary App,
                               Launch for this App will be processed. */
                            handleAppStartRequest(appStartEventInfo);
                        }
                    }
                    else
                    {
                        qWarning() << "Couldn't Process Hot Key:" << hex << hdiKeyId
                                   << " as Launch Parameter Couldn't be Formed";
                    }

                    /* Cleanup Launch Param Instance */
                    delete launchParam;
                }
                else
                {
                    qWarning() << "Couldn't Process Hot Key:" << hex << hdiKeyId
                               << " as Launch Parameter Couldn't be Created";
                }
            }
            else
            {
                qWarning() << "Ignoring Key:" << hex << hdiKeyId
                           << " as it is not a Supported Key for App:" << appId;
            }
        }

    } while(0);

    return;
}


/**
 * @brief handleSystemStatusEvent - Handles System Status Event for Primary Application.
 * @param sysStatusEventInfo - Contains System Status Event Information.
 * @return None.
 */
void AFMView::handleSystemStatusEvent(const tAFM_SysStateNotifyInfo &sysStatusEventInfo)
{
    eAFM_Status status = AFM_STATUS_FAILED; //Status of called API's
    Application *pCurrentPrimaryApp = NULL;  //Current Primary Application
    eAFM_AppState currentPrimaryAppState = AFM_APP_STATE_NOT_RUNNING; //Current Primary Application State
    SettingsAndSystemStatusUtils settingNSysStatusUtil = SettingsAndSystemStatusUtils(); //System Status Util
    eAFM_SysStatusNotifyId sysStatusNotifyId = AFM_MAX_NOTIFICATION_ID;  //Id of System Status received
    QString sysStatusInfo = QString(); // System Status Info
    bool isExitCriteria = false; //Flag to indicate if received System Status is a valid Exit Criteria
    QStringList sysStatusInfoList = QStringList();

    tAFM_CAStatusInfo caStatusInfo                = {{0}, 0, {0}};
    tAFM_AutoStandbyInfo autoStandbyInfo          = {{0}};
    tAFM_DevThermalStateInfo devThermalStateInfo  = {{0}, {0}};
    tAFM_ReminderInfo reminderInfo                = {0, {0}};
    tAFM_CASysStatusInfo caSystemStatusInfo       = {{0},{0},{{{0},{0},{0}}}};
    tAFM_CustomerInfo customerInfo                = {{0}, {0}, {0}};

    sysStatusNotifyId = sysStatusEventInfo.m_sysStatusNotifyId;
    qInfo() << "Received System Status Event Id:" << sysStatusNotifyId;

    do
    {
        /* If there is no Current Primary App, then no need to process the System Status Notification */
        pCurrentPrimaryApp = getCurrentPrimaryApp();
        if (NULL == pCurrentPrimaryApp)
        {
            qInfo() << "Current Primary App is not present. Ignoring System Status Notification with Id:"
                    << sysStatusNotifyId;
            break;
        }

        /* Check if Current Primary App is about to Exit. If so ignore the System Status Notification */
        currentPrimaryAppState = pCurrentPrimaryApp->getAppState();
        if ((AFM_APP_STATE_SUSPEND_IN_PROGESS == currentPrimaryAppState) ||
            (AFM_APP_STATE_KILL_IN_PROGRESS == currentPrimaryAppState))
        {
            qInfo() << "Current Primary App is about to Exit. Ignoring System Status Notification with Id:"
                    << sysStatusNotifyId;
            break;
        }

        /* Get List of System Status Info on receiving which Primary Apps has to Exit */
        QMap <int, QString> exitOnSysStatusList = getListOfSystemStatusToExit();
        if (true == exitOnSysStatusList.isEmpty())
        {
            qWarning() << "exitOnSysStatusList is Empty. Ignoring System Status Notification with Id:"
                       << sysStatusNotifyId;
            break;
        }

        /* Perform action based on the System Status Event id */
        switch(sysStatusNotifyId)
        {
            /* Currently for below System Status Notification, there is no requirement to Exit OTT Apps */
            /* So Ignoring below System Status Notifications */
            case AFM_PRESENTATION_NOTIFICATION_ID:
            case AFM_BROADCASTDATA_NOTIFICATION_ID:
            case AFM_TDT_NOTIFICATION_ID:
            case AFM_TOT_NOTIFICATION_ID:
            case AFM_RECORD_NOTIFICATION_ID:
            case AFM_DEV_INFO_NOTIFICATION_ID:
            case AFM_PING_NOTIFICATION_ID:
            case AFM_CONFLICT_NOTIFICATION_ID:
            case AFM_INTERACTIVE_NOTIFICATION_ID:
            case AFM_MGW_NOTIFICATION_ID:
            case AFM_WIFI_NOTIFICATION_ID:
            case AFM_NETWORK_NOTIFICATION_ID:
            case AFM_NWM_NOTIFICATION_ID:
            case AFM_BLUETOOTH_NOTIFICATION_ID:
            case AFM_SIGNAL_QUALITY_NOTIFICATION_ID:
            case AFM_SIGNAL_STATUS_NOTIFICATION_ID:
            case AFM_MGW_SYS_STATE_NOTIFICATION_ID:
            case AFM_SYS_STATE_NOTIFICATION_ID:
            case AFM_DEVICE_CONNECTION_STATUS_NOTIFICATION_ID:
            case AFM_DISK_STATUS_NOTIFICATION_ID:
            {
                qInfo() << "Ignoring the System Status Notification with Id:"
                        << sysStatusNotifyId;
            }
            break;

            case AFM_CA_STATUS_NOTIFICATION_ID:
            {
                /* Update CA Status Event Info */
                caStatusInfo = sysStatusEventInfo.m_sysStatusNotifyPayload.m_caStatusData;

                /* Get System Status Info for CA Status */
                sysStatusInfoList = settingNSysStatusUtil.formSysStatusInfo(caStatusInfo);

                qInfo() << "CA Status Info Formed is " << sysStatusInfoList;
            }
            break;

            case AFM_AUTOSTANDBY_NOTIFICATION_ID:
            {
                /* Update AutoStandby Status Event Info */
                autoStandbyInfo = sysStatusEventInfo.m_sysStatusNotifyPayload.m_autoStandbyData;

                /* Get System Status Info for AutoStandby Status */
                sysStatusInfoList = settingNSysStatusUtil.formSysStatusInfo(autoStandbyInfo);

                qInfo() << "AutoStandby Status Info Formed is " << sysStatusInfoList;
            }
            break;

            case AFM_DEV_THERMAL_STATE_NOTIFICATION_ID:
            {
                /* Update Device Thermal Status Event Info */
                devThermalStateInfo = sysStatusEventInfo.m_sysStatusNotifyPayload.m_devThermalStateData;

                /* Get System Status Info for Device Thermal Status */
                sysStatusInfoList = settingNSysStatusUtil.formSysStatusInfo(devThermalStateInfo);

                qInfo() << "Device Thermal Status Info Formed is " << sysStatusInfoList;
            }
            break;

            case AFM_REMINDER_NOTIFICATION_ID:
            {
                /* Update Reminder Status Event Info */
                reminderInfo = sysStatusEventInfo.m_sysStatusNotifyPayload.m_reminderData;

                qInfo() << "handleSystemStatusEvent m_reminderType = " << sysStatusEventInfo.m_sysStatusNotifyPayload.m_reminderData.m_reminderType;
                qInfo() << "handleSystemStatusEvent m_reminderContentId = " << sysStatusEventInfo.m_sysStatusNotifyPayload.m_reminderData.m_reminderContentId;

                /* Get System Status Info for Reminder Status */
                sysStatusInfoList = settingNSysStatusUtil.formSysStatusInfo(reminderInfo);

                qInfo() << "Reminder event Info Formed is " << sysStatusInfoList;
            }
            break;

            case AFM_CA_SYS_STATUS_NOTIFICATION_ID:
            {
                /* Update CA Syatem Status Event Info */
                caSystemStatusInfo = sysStatusEventInfo.m_sysStatusNotifyPayload.m_caSysStatusData;

                /* Get System Status Info for CA System Status */
                sysStatusInfoList = settingNSysStatusUtil.formSysStatusInfo(caSystemStatusInfo);

                qInfo() << "CA Status Info Formed is " << sysStatusInfoList;
            }
            break;

            case AFM_CUSTOMER_INFO_NOTIFICATION_ID:
            {
                /* Update Customer Info changed */
                customerInfo = sysStatusEventInfo.m_sysStatusNotifyPayload.m_customerData;

                qInfo() << "handleSystemStatusEvent m_regTelNumber = " << sysStatusEventInfo.m_sysStatusNotifyPayload.m_customerData.m_regTelNumber;
                qInfo() << "handleSystemStatusEvent m_customerId = " << sysStatusEventInfo.m_sysStatusNotifyPayload.m_customerData.m_customerId;
                qInfo() << "handleSystemStatusEvent m_rtnStatus = " << sysStatusEventInfo.m_sysStatusNotifyPayload.m_customerData.m_rtnStatus;

                /* Get System Status Info for Reminder Status */
                sysStatusInfoList = settingNSysStatusUtil.formSysStatusInfo(customerInfo);

                qInfo() << "Customer Info Formed is " << sysStatusInfoList;
            }
            break;

            default:
            {
                qWarning() << "Invalid System Status Notification with Id:"
                           << sysStatusNotifyId;
            }
            break;
        }

        if (true == sysStatusInfoList.isEmpty())
        {
            qWarning() << "No System Status Info to handle."
                       << "Ignoring the System Status Notification with Id:"
                       << sysStatusNotifyId;
            break;
        }

        /* Check if received System Status is a valid App Exit Criteria */
        foreach (const QString &systemStatusInfo, sysStatusInfoList)
        {
            isExitCriteria = settingNSysStatusUtil.isValidSysStatusExitCriteria(sysStatusNotifyId,
                                                systemStatusInfo, exitOnSysStatusList);
            sysStatusInfo = systemStatusInfo;
            if(true == isExitCriteria)
            {
                qInfo() << "exit criteria is ture for => " << sysStatusInfo;
                break;
            }
        }

        if (false == isExitCriteria)
        {
            foreach (const QString &systemStatusInfo, sysStatusInfoList)
            {
                qInfo() << "System Status Info:" << systemStatusInfo << " is not a Exit Criteria.";
            }
            qInfo() << "Ignoring the System Status Notification with Id:" << sysStatusNotifyId;
            break;
        }

        eAFM_AppId exitAppId = (eAFM_AppId)pCurrentPrimaryApp->getAppId();
        eAFM_AppState exitState = AFM_APP_STATE_NOT_RUNNING;
        /* Set Exit Reason as Critical System Event */
        eAFM_ExitReason exitReason = AFM_APP_EXIT_REASON_CRITICAL_SYSTEM_EXIT;
        eAFM_AppStateSwitchAction exitAppAction = AFM_APP_STATE_SWITCH_PROCEED;
        bool suspendSupport = pCurrentPrimaryApp->isSuspendSupported();

        /* Check if the App supports Suspend State.
           Then set App Request State as Suspended, else killed */
        if (true == suspendSupport)
        {
            exitState = AFM_APP_STATE_SUSPENDED;
        }

        /* Check if the App Launch is in Progress. Then Pend the Exit Request of the Primary App */
        if (AFM_APP_STATE_LAUNCH_IN_PROGRESS == currentPrimaryAppState)
        {
            qInfo() << "Pend the Exit Request of the Primary App:" << exitAppId;
            exitAppAction = AFM_APP_STATE_SWITCH_PEND;
        }

        /* Raise a request to Exit the Primary Application */
        status = processAppExitRequest(exitAppId, exitState, exitReason, exitAppAction);
        if (AFM_STATUS_SUCCESS == status)
        {
            qInfo() << "Successfully sent Exit Request of the Primary App:" << exitAppId;

            /* Update Exit System Status Info */
            setExitSysStatusInfo(sysStatusNotifyId, sysStatusInfo);
        }
        else
        {
            qWarning() << "Failed to send Exit Request of the Primary App:" << exitAppId;
        }
    } while(0);

    return;
}


/**
 * @brief handleReportedSTBSettingsChange - Handles STB Settings Change Event reported by MW.
 * @param stbSettingChangeInfo - Contains reported STB Settings Changed Event Information.
 * @return None.
 */
void AFMView::handleReportedSTBSettingsChange(const tAFM_STBSettingChangeEventInfo &stbSettingChangeInfo)
{
    eAFM_Status status = AFM_STATUS_FAILED; //Status of called API's
    QString settingName = QString(stbSettingChangeInfo.m_settingsName);
    QString settingValue = QString(stbSettingChangeInfo.m_settingsValue);
    SettingsAndSystemStatusUtils settingNSysStatusUtil = SettingsAndSystemStatusUtils(); //Settings Util

    qInfo() << "Received System Settings Changed Event for setting:" << settingName;

    do
    {
        /* Check if Received Setting Name is Valid */
        if (false == settingNSysStatusUtil.isValidSettingName(settingName))
        {
            qWarning() << "Ignoring Settings Changed Event!!! InValid Settings Name:" << settingName;
            break;
        }

        /* Get the Index of the given Setting, from the Master Settings Supported List */
        int sysSettingIndex = getIndexOfSupportedSystemSetting(settingName);
        if (-1 == sysSettingIndex)
        {
            qWarning() << "Ignoring Settings Changed Event!!! Not a Supported Settings Name:"
                       << settingName;
            break;
        }

        /* Check if the Received Setting Value is valid */
        if (false == settingNSysStatusUtil.isValidSysSettingValue(settingName, settingValue))
        {
            qWarning() << "Ignoring Settings Changed Event!!! Not a Supported Settings Value:"
                       << settingValue << " for the given Setting:" << settingName;
            break;
        }

        /* Get the currently cached Setting Details. */
        tAFM_SystemSettingInfo &systemSettingInfo = m_sysSettingsInfoList[sysSettingIndex];

        /* Check if there is change in the setting, only if there is a change, then proceed further */
        if (0 == QString::compare(systemSettingInfo.m_settingValue, settingValue, Qt::CaseSensitive))
        {
            qWarning() << "No Change in Setting Value:" << settingValue
                       << ".Ignoring Setting:" << settingName;
            break;
        }

        /* Store the Setting Value into the List */
        systemSettingInfo.m_settingValue = settingValue;
        qInfo() << systemSettingInfo.m_settingName << " Setting is updated with Value:"
                << systemSettingInfo.m_settingValue;

        /* Check if All the Settings are acquired */
        /* Only If all Settings are acquired, send the settings to required Apps */
        if (false == m_isSettingsAcquired)
        {
            qInfo() << "All the Supported Settings are not acquired yet. " << settingName
                    << " Setting will be notified later.";
            break;
        }

        status = notifySTBSettingsToApps(systemSettingInfo.m_settingName,
                                         systemSettingInfo.m_settingValue);
        if (AFM_STATUS_SUCCESS == status)
        {
            qInfo() << settingName << " Setting is successfully Notified to required Apps";
        }
        else
        {
            qWarning() << settingName << " Setting couldn't be Notified to required Apps";
        }
    } while(0);
}


/**
 * @brief handleBootUpSTBSettingsAcquireCompletedEvent - Handles Bootup STB Settings Acquire Completed Event.
 * @param None.
 * @return None.
 */
void AFMView::handleBootUpSTBSettingsAcquireCompletedEvent(void)
{
    eAFM_Status status = AFM_STATUS_FAILED; //Status of called API's
    int sysSettingIndex = 0; // Index of the System Setting.
    int sysSettingListSize = m_sysSettingsInfoList.size();

    qInfo() << "Received System Settings Update Completed Event Id:";

    do
    {
        /* Update Settings acquired Flag */
        m_isSettingsAcquired = true;

        /* Now all Settings are acquired, send each of the settings from the List to required Apps */
        for (sysSettingIndex = 0; sysSettingIndex < sysSettingListSize; sysSettingIndex++)
        {
            /* Notify the Setting Info like Name & Value to required Apps */
            status = notifySTBSettingsToApps(m_sysSettingsInfoList[sysSettingIndex].m_settingName,
                                             m_sysSettingsInfoList[sysSettingIndex].m_settingValue);

            if (AFM_STATUS_SUCCESS == status)
            {
                qInfo() << m_sysSettingsInfoList[sysSettingIndex].m_settingName << " Setting @ Index:"
                        << sysSettingIndex << " is successfully Notified to required Apps";
            }
            else
            {
                qWarning() << m_sysSettingsInfoList[sysSettingIndex].m_settingName << " Setting @ Index:"
                           << sysSettingIndex << " couldn't be Notified to required Apps";
            }
        }
    } while(0);
}


/**
 * @brief handleReportedAppSettingsChange - Handles Settings Changed Event reported from the Application.
 * @param appSettingChangeInfo - Contains Reported Application Settings Change Event Information.
 * @return None.
 */
void AFMView::handleReportedAppSettingsChange(const tAFM_AppSettingChangeEventInfo &appSettingChangeInfo)
{
    eAFM_Status status = AFM_STATUS_FAILED; //Status of called API's
    eAFM_AppId appId = appSettingChangeInfo.m_appId; //Application Id
    QString settingName = QString(appSettingChangeInfo.m_settingsName);
    QString settingValue = QString(appSettingChangeInfo.m_settingsValue);

    qInfo() << "Received App Settings Changed Event for setting:" << settingName;

    do
    {
        /* Check if the Setting Changed Event is received from Valid App. If not Ignore */
        Application *pApplication = getApp(appId);
        if (NULL == pApplication)
        {
            qWarning() << "Ignoring App Settings Changed Event!!! Received from an Invalid App.";
            break;
        }

        /* Check if Received Setting Name is Supported by App */
        if (false == pApplication->isAppSupportedSetting(settingName))
        {
            qWarning() << "Ignoring App Settings Changed Event!!! Not a Supported Settings:"
                       << settingName;
            break;
        }

        /* Check if the Received Setting Value is valid */
        if (true == settingValue.isEmpty())
        {
            qWarning() << "Ignoring App Settings Changed Event!!! Empty Settings Value:"
                       << settingValue << " for the given Setting:" << settingName;
            break;
        }

        /* Get the Index of the given Setting, from the Master Settings Supported List */
        int sysSettingIndex = getIndexOfSupportedSystemSetting(settingName);
        if (-1 == sysSettingIndex)
        {
            qWarning() << "Ignoring App Settings Changed Event!!! Invalid Settings:"
                       << settingName;
            break;
        }

        /* Check the Application State. If the Acknowlegement is received when App is Exited, Ignore */
        eAFM_AppState appState = pApplication->getAppState();
        if ((AFM_APP_STATE_NOT_RUNNING == appState) || (AFM_APP_STATE_SUSPENDED == appState))
        {
            qWarning() << "Ignoring App Settings Changed Event!!! App is Already Exited";
            break;
        }

        /* Get the currently cached Setting Details. */
        tAFM_SystemSettingInfo &systemSettingInfo = m_sysSettingsInfoList[sysSettingIndex];

        /* Right now on every App Exit, the settings change is notified, even when there is no change in values */
        /* So Check if there is change in the setting, only if there is a change, then proceed further */
        if (0 == QString::compare(systemSettingInfo.m_settingValue, settingValue, Qt::CaseSensitive))
        {
            qWarning() << "No Change in the Setting Value:"<< settingValue
                       << ".Ignoring Setting:" << settingName;
            break;
        }

        /* Set the New Settings Value back to STB */
        if (NULL == m_pSettingsNSysStatusIntf)
        {
            qInfo() << "Ignoring Settings Changed Event!!! Invalid Settings Interface";
            break;
        }

        status = m_pSettingsNSysStatusIntf->notifyAppSettingsToSTB(settingName, settingValue);
        if (AFM_STATUS_SUCCESS == status)
        {
            /* Store the New Setting Value into the List */
            systemSettingInfo.m_settingValue = settingValue;
            qInfo() << systemSettingInfo.m_settingName << " Setting is updated in STB with Value:"
                    << systemSettingInfo.m_settingValue;
        }
        else
        {
            qWarning() << settingName << " Setting couldn't be to Updated in STB";
        }
    } while(0);
}


/**
 * @brief handleAppResetEvent - Handles App Reset for all supported APPs.
 * @param tAFM_AppResetInfo - Contains Reset mode and AppId Information.
 * @param pAppsResetFlag [OUT] - bool variable set to TRUE once App Reset is requested.
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
 */
eAFM_Status AFMView::handleAppResetEvent(const tAFM_AppResetInfo &appResetEventInfo, bool &pAppsResetFlag)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED; // Return Value of this API
    Application* pottApp = NULL;  //OTT Application

    /* Currently Factory Reset requirement is only for Pre-Integrated OTT Apps */
    /* So Requesting only for Pre-Integrated OTT Applications */

    do
    {
        /* Get List of Pre-Integrated OTT Apps Name returned from AFMConfiguration */
        QList<int> ottAppIdList = m_afmConfigInfo.getXApps(AFM_APP_TYPE_PREINT_OTT_APP);

        switch (appResetEventInfo.m_appResetMode)
        {
            case AFM_APP_RESET_MODE_FULL:
            {
                eAFM_Status status = AFM_STATUS_FAILED; // Return Value of this API
                foreach(const int &ottAppId, ottAppIdList)
                {
                    pottApp = getApp(ottAppId);
                    if (NULL != pottApp)
                    {
                        status = pottApp->resetApp();
                        if (AFM_STATUS_SUCCESS == status)
                        {
                            qDebug() << "Reset initiated for appname" << getMatchingAppName(ottAppId);
                            m_resetAppIdList.append((eAFM_AppId)ottAppId);
                            pAppsResetFlag = true;
                            retStatus = AFM_STATUS_SUCCESS;
                        }
                        else
                        {
                            qWarning() << "Reset got failed for AppName " << getMatchingAppName(ottAppId);
                        }
                    }
                }
            }
            break;
            case AFM_APP_RESET_MODE_PARTIALLY:
            {
                /* Future use  Need to support for single app Reset */
                qWarning() << "APPRESET AFM_APP_RESET_MODE_PARTIALLY";
            }
            break;

            case AFM_APP_RESET_MODE_INVALID:
            {
                qWarning() << "Reset mode is INVALID";
            }
            break;

            default:
            {
                qWarning() << "APPRESET DEFAULT.";
            }
        }
        if ((m_resetAppIdList.empty()) &&(m_pAppResetInterface != NULL))
        {
            qWarning() << "All Apps Reset got failed";
            /* If all the reset request is failed then acknowledge  to AFMRPC Client. */
            m_pAppResetInterface->notifyOttAppsResetStatus();
        }
    } while(0);
    return retStatus;
}


/**
 * @brief handleAppResetEventAck - Handle acknowledgement of Apps RESET status.
 * @param tAFM_AppResetInfo - Contains Reset status and appid Information.
 * @param pAppsResetFlag [OUT] - bool variable set to FALSE once all App reset is done.
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
 */
eAFM_Status AFMView::handleAppResetEventAck(const tAFM_AppResetInfo &appResetEventInfo, bool &pAppsResetFlag)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED; // Return Value of Called API
    eAFM_AppId appId = appResetEventInfo.m_appId; //Id of Application

    do
    {
        /* Reset done for each appid based on that removed the appid from the list */
        if (m_resetAppIdList.removeOne(appId))
        {
            qDebug() << "Sucessfully removed App Id" << appId;
        }
        else
        {
            qDebug() << "Fail to remove App Id" << appId;
        }

        /* If all the apps got reset then m_resetAppIdList will be empty so acknowledge to AFMRPC Client. */
        if ((m_resetAppIdList.empty()) &&(m_pAppResetInterface != NULL))
        {
            pAppsResetFlag = false;

            /* Reset done with all Apps. so acknowledge to  AFMRPC Client. */
            m_pAppResetInterface->notifyOttAppsResetStatus();
            retStatus = AFM_STATUS_SUCCESS;
        }
    } while(0);

    return retStatus;
}

#ifdef ENABLE_AVS
/**
 * @brief handlePrimayAppVCAction - Handles action to be taken on primary App
 * @param afmActionInfo - action to be taken for the notiifed data from VC
 * @param vcNotificationData - Data notified from voice controller
 * @return eAFM_Status. AFM_STATUS_SUCCESS if all ok AFM_STATUS_FAILED otherwise
 */
eAFM_Status AFMView::handlePrimayAppVCAction(QJsonObject afmActionInfo, QJsonObject vcNotificationData)
{
    QString afmAction = afmActionInfo[AFM_CONFIG_AFM_ACTION_TOKEN].toString();
    eAFM_AppId  ottAppId = AFM_APP_ID_INVALID;
    eAFM_Status status = AFM_STATUS_FAILED;
    tAFM_AppStopEventInfo m_appStopEventData = {(eAFM_AppId)0} ;
    QJsonObject obj = QJsonObject();
    QString exitAction = "";

    if (afmAction == AFM_CONFIG_VC_APP_ACTION_EXIT_OTT_APP_TOKEN)
    {
        Application* app = getCurrentPrimaryApp();
        if (app != NULL)
        {
            ottAppId = (eAFM_AppId)app->getAppId();
        }

        /* Check if it is a Valid Pre-Integrated OTT Application Id */
        bool ottAppIdValidFlag = isValidAppId(AFM_APP_TYPE_PREINT_OTT_APP, ottAppId);
        if(false == ottAppIdValidFlag)
        {
            qWarning() << "ERR : handlePrimayAppVCAction: ottAppId is INVALID";
        }
        else
        {
            m_appStopEventData.m_appId     = ottAppId;
            m_appStopEventData.m_appStateReq = AFM_APP_STATE_NOT_RUNNING;
            m_appStopEventData.m_exitReason  = AFM_APP_EXIT_REASON_VOICE_ASSISTANCE_REQUEST;
            m_appStopEventData.m_requestType = AFM_REQUEST_TYPE_DBUS;

            /* Extract command and params from the notified data and cache it,
               so that the same shall be passed to Application as intent result
               after App exit is confirmed */

            if (vcNotificationData.contains(AFM_CONFIG_VC_NOTIFICATION_KEY_COMMAND_TOKEN) == true)
            {
                obj.insert(AFM_CONFIG_VC_NOTIFICATION_KEY_COMMAND_TOKEN, vcNotificationData[AFM_CONFIG_VC_NOTIFICATION_KEY_COMMAND_TOKEN]);
                if (vcNotificationData.contains(AFM_CONFIG_VC_NOTIFICATION_KEY_PARAMS_TOKEN) == true)
                {
                    obj.insert(AFM_CONFIG_VC_NOTIFICATION_KEY_PARAMS_TOKEN, vcNotificationData[AFM_CONFIG_VC_NOTIFICATION_KEY_PARAMS_TOKEN]);
                }
            }

            if (obj.isEmpty() == false)
            {
                QJsonDocument doc(obj);
                QString intentResForVCEvent(doc.toJson(QJsonDocument::Compact));

                /**** Required action to be done by Application is
                cached to be used while sending intent response  ****/

                qDebug() << "Intent response for the VC event : " << intentResForVCEvent;

                m_VCExitEventInfo = intentResForVCEvent;
            }
            else
            {
                qWarning() << "ERR : handlePrimayAppVCAction: Could not form the intent result, Incomplete Data notified from VC";
            }

            /* Initiate the request to exit the App */
            handleAppStopRequest(m_appStopEventData);

            eAFM_Status status = AFM_STATUS_SUCCESS;
            qInfo() << "Successfully requested to STOP OTT App";
        }
    }
    else
    {
        qWarning() << "ERR : handlePrimayAppVCAction: Action given not supported" << afmAction;
    }

    return status;
}

/**
 * @brief handleVCNotification - Handles data notified from voice controller
 * @param vcNotificationData - Data notified from voice controller
 * @return None.
 */
void AFMView::handleVCNotification(char* pVCNotificationData)
{
    QJsonParseError err = QJsonParseError();
    QString vcNotificationDataString = QString(pVCNotificationData);
    QByteArray jsonBytes = vcNotificationDataString.toLocal8Bit();
    QJsonDocument jsonDoc = QJsonDocument::fromJson(jsonBytes, &err);
    QJsonObject vcNotificationData = QJsonObject();
    eAFM_Status status  = AFM_STATUS_FAILED;

    do
    {
        if(QJsonParseError::NoError != err.error)
        {
            qWarning() << "Error parsing config file: " << err.errorString();
            break;
        }

        if(jsonDoc.isNull() || jsonDoc.isEmpty() || !jsonDoc.isObject())
        {
            qWarning() << "Invalid Jsoc content" ;
            break;
        }

        vcNotificationData = jsonDoc.object();

        if(vcNotificationData.isEmpty())
        {
            qWarning() << "Data notified from VC is empty" ;
            break;
        }

        QJsonArray vcConfigJsonArray = m_afmConfigInfo.getVCConfig();
        QJsonObject configLine = QJsonObject();
        QJsonObject vcInputConfig = QJsonObject();
        QJsonObject afmActionInfo = QJsonObject();
        QString compositeData = QString();
        bool isValidNotificationToHandle = false;

        qDebug() << "AFMView::handleVCNotification: VC Notification Data json = " << vcNotificationData;

        foreach(const QJsonValue &configValue, vcConfigJsonArray)
        {
            /******************************************
                Fetch a line in VC config list
            ******************************************/
            if (configValue.isObject() == true)
            {
                configLine = configValue.toObject();
                qDebug() << "AFMView::handleVCNotification: configLine = " << configLine ;

                if ((configLine[AFM_CONFIG_VC_INPUT_INFO_TOKEN].isObject() == true) &&
                    (configLine[AFM_CONFIG_AFM_ACTION_REQUIRED_TOKEN].isObject() == true))
                {
                    vcInputConfig = configLine[AFM_CONFIG_VC_INPUT_INFO_TOKEN].toObject();
                    afmActionInfo = configLine[AFM_CONFIG_AFM_ACTION_REQUIRED_TOKEN].toObject();

                    /************************************************
                        Loop through the VC inputconfig json objects
                    ************************************************/
                    foreach(const QString& key, vcInputConfig.keys())
                    {
                        isValidNotificationToHandle = true;

                        QJsonValue value = vcInputConfig.value(key);
                        qDebug() << "AFMView::handleVCNotification: Key = " << key << ", Value = " << value.toString();

                        QString keyToMatch =  value.toString();

                        if (vcNotificationData.contains(key) == true)
                        {
                            /******************************************
                               Compare the notified object value with
                               VC config object value
                            ******************************************/
                            if (vcNotificationData[key].toString() != keyToMatch)
                            {
                                qWarning() << "AFMView::handleVCNotification: Value of input for the given key in config is not mathcing with the value in the config" ;
                                isValidNotificationToHandle = false;
                                break;
                            }
                            else
                            {
                                qInfo() << "AFMView::handleVCNotification: Input key value pair matching with the given config key value pair" ;
                            }
                        }
                        else
                        {
                            isValidNotificationToHandle = false;
                            qWarning() << "AFMView::handleVCNotification: This Notified field not present in this config line" << key ;
                        }
                    }
                }
            }
            /**********************************************
                Check if the notified data matches with all
                the input config data of this config line
            **********************************************/
            if (true == isValidNotificationToHandle)
            {
                qDebug() << "AFMView::handleVCNotification: Notified data meeting all criteria to be handled further" ;
                break;
            }
        }

        /**** Do corresponding action if the notified data is valid ***/
        if (isValidNotificationToHandle == true)
        {
            QString notificationTarget = afmActionInfo[AFM_CONFIG_VC_NOTIFICATION_KEY_TARGET_TYPE_TOKEN].toString();
            QString afmAction = afmActionInfo[AFM_CONFIG_AFM_ACTION_TOKEN].toString();

            if (notificationTarget == AFM_CONFIG_VC_NOTIFICATION_VALUE_TARGET_TYPE_DEPENDENT_APP_TOKEN)
            {
                status = handleDependentAppVCAction(afmActionInfo);
            }
            else if (notificationTarget == AFM_CONFIG_VC_NOTIFICATION_VALUE_ACTION_TARGET_TYPE_PRIMARY_APP_TOKEN)
            {
                status = handlePrimayAppVCAction(afmActionInfo, vcNotificationData);
            }
            else
            {
                qWarning() << "AFMView::handleVCNotification:Invalid notification target" ;
            }
        }
        else
        {
            qWarning() << "AFMView::handleVCNotification:Could not initiate send payload due to invalid notification data" ;
        }
    }while(0);

    if (status == AFM_STATUS_FAILED)
    {
        qWarning() << "AFMView::Failed to handle the Data notified from VC" ;
    }
}

/**
 * @brief handleDependentAppVCAction - Handles action to be taken on dependant App
 * @param afmActionInfo - action to be taken for the notiifed data from VC
 * @return eAFM_Status. AFM_STATUS_SUCCESS if all ok AFM_STATUS_FAILED otherwise
 */
eAFM_Status AFMView::handleDependentAppVCAction(QJsonObject afmActionInfo)
{
    QString targetParams = afmActionInfo[AFM_CONFIG_VC_NOTIFICATION_KEY_PARAMS_TOKEN].toString();
    QString afmAction = afmActionInfo[AFM_CONFIG_AFM_ACTION_TOKEN].toString();
    eAFM_AppPayloadType appPayloadType = AFM_APP_PAYLOAD_TYPE_INVALID;
    QString dependantAppName = afmActionInfo[AFM_CONFIG_VC_NOTIFICATION_KEY_DEPENDENT_APP_NAME_TOKEN].toString();
    eAFM_Status status = AFM_STATUS_FAILED;

    if (afmAction == AFM_CONFIG_VC_APP_ACTION_DISPLAY_MESSAGE_TIMEOUT_TOKEN)
    {
        appPayloadType = AFM_APP_PAYLOAD_TYPE_DISPLAY_MSG_TIMEOUT ;
    }
    else if (afmAction == AFM_CONFIG_VC_APP_ACTION_DISPLAY_MESSAGE_TOKEN)
    {
        appPayloadType = AFM_APP_PAYLOAD_TYPE_DISPLAY_MSG;
    }

    /**********************************************
        Get the corresponding appId for the
        appname in this config line
    **********************************************/
    eAFM_AppId  ottAppId = (eAFM_AppId) getMatchingAppId(dependantAppName);;

    if ((ottAppId != AFM_APP_ID_INVALID) && (appPayloadType != AFM_APP_PAYLOAD_TYPE_INVALID))
    {
        tAFM_AppPayloadEventInfo appPayloadEventData = {(eAFM_AppId)0};

        qDebug() << "AFMView::handleDependentAppVCAction:  appPayloadType" << appPayloadType
                                                        << "targetParams" << targetParams
                                                        << "ottAppId"   << ottAppId;

        int targetParamsLength = targetParams.length() + 1;

        if (targetParams.length() != 0)
        {
            strncpy(appPayloadEventData.m_appPayload, targetParams.toUtf8(), targetParamsLength);

            appPayloadEventData.m_appPayload[targetParamsLength - 1] = '\0';
            appPayloadEventData.m_appId = ottAppId;
            appPayloadEventData.m_appPayloadType = appPayloadType;

            qDebug() << "AFMView::handleDependentAppVCAction: payload passed to appId : " << ottAppId << appPayloadEventData.m_appPayload;

            status = handleAppPayloadRequest(appPayloadEventData);
        }
        else
        {
            qWarning() << "AFMView::handleDependentAppVCAction:Payload to be sent is empty";
        }

        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "AFMView::handleDependentAppVCAction: Could not initiate send payload" ;
        }
    }
    else
    {
        qWarning() << "AFMView::handleDependentAppVCAction:Could not initiate send payload due to invalid params" ;
    }
    return status;
}
#endif

/**
 * @brief handleProvisionStatusEvent - Handles Provision Status Event(ok/notOk).
 * @param provisionStatusInfo - Contains App's Provision info Event Information.
 * @return None.
 */
void AFMView::handleProvisionStatusEvent( tAFM_ProvisionStatusInfo &provisionStatusInfo)
{
    eAFM_Status status = AFM_STATUS_FAILED;   //Return Status of this xAppHelper Interface API's
    QStringList xAppNameList = QStringList(); //Holds List of Pre-Integrated App Names returned from xAppHelper
    QStringList xAppVerList = QStringList();  //Holds List of Pre-Integrated App Versions returned from xAppHelper
    QStringList xAppMetaList = QStringList(); //Holds List of Pre-Integrated App Meda Infos returned from xAppHelper
    int appId = AFM_APP_ID_INVALID;  //Iterator for Pre Integrated Apps
    int appNameIdx = 0; //Iterator for Pre Integrated App Names
    bool appFound = false; //Flag indicates if AppName is Found in Pre-Integrated Apps
    int provisionAppId = getMatchingAppId(QString(provisionStatusInfo.m_appName));
    Application* provisionApp = getApp(provisionAppId);
    QString appName = QString(); //App Name
    QString prov_error_code = QString(); //App Launch Param
    QString prov_status = QString(); //App Launch Param

    do
    {
        if (provisionApp == NULL)
        {
            qWarning() << "Ignore Provision Status = " << provisionStatusInfo.m_status
                       << ".No App exist with name "<< provisionStatusInfo.m_appName;
            break;
        }
        appName = QString(provisionStatusInfo.m_appName);
        if ((0 != QString::compare(QString(provisionStatusInfo.m_status), QString(AFM_PROVISION_STATUS_OK), Qt::CaseSensitive)) &&
            (0 != QString::compare(QString(provisionStatusInfo.m_status), QString(AFM_PROVISION_STATUS_NOT_OK), Qt::CaseSensitive)) &&
            (0 != QString::compare(QString(provisionStatusInfo.m_status), QString(AFM_PROVISION_STATUS_STARTING), Qt::CaseSensitive)))
        {
            qWarning() << "Ignore Provision Status = "<< provisionStatusInfo.m_status
                       << ".Since provStatus either \"ok\" or \"notOk\" or \"inProgress\" are only handled.";
            break;
        }

        /* If Provisioning is about to start, then we need kill the Suspended App for which provisioning update is going to happen */
        if (0 == QString::compare(QString(provisionStatusInfo.m_status), QString(AFM_PROVISION_STATUS_STARTING), Qt::CaseSensitive))
        {
            /* If there is any Current Primary App, then no need to process the Provisioning Request, as it not valid */
            if (NULL != getCurrentPrimaryApp())
            {
                qWarning() << "Current Primary App is available. Ignoring Provision Status = " << provisionStatusInfo.m_status;
            }
            else
            {
                /* Request the App to be Killed. Right now only User kill/Crash/DIAL Stop is allowed on background App */
                /* Hence using Exit Reason as User Kill */

                /* As there is no App Metadata during Exit, setting it to Empty String */
                tAFM_AppStateChangeInfo newAppStateReq = {{(eAFM_AppId)provisionAppId, AFM_APP_STATE_NOT_RUNNING},
                                                            QString(), AFM_APP_EXIT_REASON_USER_KILL, false};
                eAFM_AppStateSwitchAction exitAppAction = AFM_APP_STATE_SWITCH_INVALID; //State Switch Action for App Kill

                /* Step1: Check if there is already App Kill in the Pending List. If so Ignore the request */
                if (true == isAppStateChangeReqAlreadyExists(newAppStateReq.m_appStateInfo))
                {
                    qWarning() << "Failed to request OTT App Kill: Request Already Exists.";
                    break;
                }

                /* Check the State of the App to be Killed */
                eAFM_AppState stateOfAppToBeExited = provisionApp->getAppState();

                if (AFM_APP_STATE_SUSPENDED == stateOfAppToBeExited)
                {
                    exitAppAction = AFM_APP_STATE_SWITCH_PROCEED;
                }
                else if (AFM_APP_STATE_SUSPEND_IN_PROGESS == stateOfAppToBeExited)
                {
                    qWarning() << "Already Suspend Request is in progress. Pend App Kill Request";
                    exitAppAction = AFM_APP_STATE_SWITCH_PEND;
                }
                else if (AFM_APP_STATE_KILL_IN_PROGRESS == stateOfAppToBeExited)
                {
                    qWarning() << "Already another Kill Request is in progress. Ignore.";
                    break;
                }
                else if (AFM_APP_STATE_NOT_RUNNING == stateOfAppToBeExited)
                {
                    qWarning() << "Already App is Killed. Ignoring App Kill Request.";
                    break;
                }
                else
                {
                    qWarning() << "Invalid Request as App is Either Launched/Going to Launch. Ignore.";
                    break;
                }

                status = processAppExitRequest((eAFM_AppId)provisionAppId, AFM_APP_STATE_NOT_RUNNING,
                                                AFM_APP_EXIT_REASON_USER_KILL, exitAppAction);
                /* Check the Status of App Kill Request */
                if (AFM_STATUS_SUCCESS != status)
                {
                    qWarning() << "App Kill Request Failed for AppId:" << provisionAppId;
                    break;
                }
                qInfo() << "App Kill Request Success for AppId:" << provisionAppId;

                /* Add the App to Boot on Suspend Deferred List so that once Provisioning is done it will be Suspended */
                m_bootOnSuspendDeferAppList.append((eAFM_AppId)provisionAppId);
            }
            break;
        }

        /* If Provisioning is successful, then Suspend the Apps which were deferred earlier due to provisioning update */
        if (0 == QString::compare(QString(provisionStatusInfo.m_status), QString(AFM_PROVISION_STATUS_OK), Qt::CaseSensitive))
        {
            status = handleDefferedSuspendMode((eAFM_AppId)provisionAppId, QString(provisionStatusInfo.m_appName));
            if (AFM_STATUS_SUCCESS != status)
            {
                qWarning() << "Failed to put app to suspend mode for deffered app:"
                           << QString(provisionStatusInfo.m_appName);
            }
        }
        if (0 == QString::compare(QString(provisionStatusInfo.m_status), QString(AFM_PROVISION_STATUS_NOT_OK), Qt::CaseSensitive))
        {
             qInfo() << "GOt prov status notified as AFM_PROVISION_STATUS_NOT_OK:"
                            << QString(provisionStatusInfo.m_appName);
            status = getProvisionStatus(appName, prov_status, prov_error_code);
            if (0 == QString::compare(prov_status, QString(AFM_PROVISION_STATUS_OK), Qt::CaseSensitive))
            {
                qInfo() << "OLD prov is proper  calling handleDefferedSuspendMode";
                status = handleDefferedSuspendMode((eAFM_AppId)provisionAppId, QString(provisionStatusInfo.m_appName));
                if (AFM_STATUS_SUCCESS != status)
                {
                    qWarning() << "Failed to put app to suspend mode for deffered app:"
                               << QString(provisionStatusInfo.m_appName);
                }
            }
        }

        /* Get Pre-Integrated App Information from xAppHelper Library */
        /* Append Empty Strings of size (noOApps) to appName, appVer & appMeta */
        for (appId = 0; appId < m_appCount; appId++)
        {
            xAppNameList << "";
            xAppVerList << "";
            xAppMetaList << "";
        }
        /* Get Pre-Integrated App Information from xAppHelper Library */
        status = m_pXAppHelperInstance->getXAppInfo(m_appCount,
                                                    xAppNameList,
                                                    xAppVerList,
                                                    xAppMetaList);
        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to get Pre-Integrated Apps Info from xAppHelper";
            break;
        }
        qDebug() << "Successfully got Pre-Integrated Apps Info. AppName List:" << xAppNameList
                 << "AppVersion List:" << xAppVerList << "AppMetaData List:" << xAppMetaList;
        /* Check if Number of App Data returned is valid */
        if ((m_appCount != xAppNameList.size()) ||
            (m_appCount != xAppVerList.size()) ||
            (m_appCount != xAppMetaList.size()))
        {
            qWarning() << "Invalid Pre-Integrated Apps Info from xAppHelper" << "m_appCount" << m_appCount
                       << " AppName Size:" << xAppNameList.size() << " AppVer Size:" << xAppVerList.size()
                       << " AppMeta Size:" << xAppMetaList.size();
            break;
        }
        appFound = false;
        /*get appNameIdx of given provisioned App*/
        for (appNameIdx = 0; appNameIdx < xAppNameList.size(); appNameIdx++)
        {
            if(0 == QString::compare(QString(provisionStatusInfo.m_appName),
                                     xAppNameList.at(appNameIdx), Qt::CaseSensitive))
            {
                appFound = true;
                break;
            }
        }

        if(appFound == false)
        {
            qWarning() << "ignore Provision Status = "<< provisionStatusInfo.m_status
                        <<"given App "<< provisionStatusInfo.m_appName << "is not present in Xapp list";
            break;
        }
        status = provisionApp->setVersion(xAppVerList.at(appNameIdx));
        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to set Version:" << xAppVerList.at(appNameIdx)
                       << " for Pre-Integrated App:" << provisionApp->getAppName();
            break;
        }

        qInfo() << "Successfully set Version:" << xAppVerList.at(appNameIdx)
                << " for Pre-Integrated App:" << provisionApp->getAppName();
        status = provisionApp->setMetaInfo(xAppMetaList.at(appNameIdx));
        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to set MetaInfo:" << xAppMetaList.at(appNameIdx)
                       << " for Pre-Integrated App:" << provisionApp->getAppName();
            break;
        }
        qInfo() << "Successfully set MetaInfo:" << xAppMetaList.at(appNameIdx)
                   << " for Pre-Integrated App:" << provisionApp->getAppName();
        PreIntOttApplnInfo ottAppInfo(xAppNameList.at(appNameIdx),
                                      xAppVerList.at(appNameIdx),
                                      xAppMetaList.at(appNameIdx));
        status = m_pDiagInterface->setOttAppInfo(provisionAppId, ottAppInfo);
        if (AFM_STATUS_SUCCESS == status)
        {
            qInfo() << "Successfully Set OTT App Diag Info for " << ottAppInfo.m_name;
        }
        else
        {
            qWarning() << "Failed to Set OTT App  Diag Info for " << ottAppInfo.m_name;
            break;
        }
    }while(0);
}

}

