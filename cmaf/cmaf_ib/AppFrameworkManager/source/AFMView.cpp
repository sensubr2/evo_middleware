/**
* Copyright (c) Synamedia Limited 2019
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
*/

/**
* ==================
* AFMView.cpp
* ==================
* @brief This Class defines the view of AppFrameworkManager UserInterface.
*        This view handles Intents to launch/exit various Pre-Integrated OTT Applications.
*        After processing these intents it provides intent result which includes success/failure
*        of the intent along with other metadata like exit reason, system notifications etc..,
*/


#include "AFMView.h"

#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonValue>

#include "cmaflogger.h"
#include "Intent.h"
#include "IntentResponse.h"
#include "AFMUtils.h"
#include "PreIntOttAppln.h"
#include "PreIntSysAppln.h"
#include "LaunchParameter.h"
#include "SettingsAndSystemStatusUtils.h"


/*
 **************************************************************************
 * List of Macros
 **************************************************************************
 */

/**
 * @brief AFM_TASK_NAME, defines Task Name for App Framework Mgr.
 */
#define AFM_TASK_NAME               "AFMTask"

/* Thread Priority of App Framework Mgr Task */
/* Need to check whether it is in same priority with any other thread */
#define AFM_TASK_PRIORITY           (50)


/*
 **************************************************************************
 * List of External Functions
 **************************************************************************
 */

/**
 * @brief TaskAFM - The Main Task of App Framework Mgr. Manages Apps & its states,
 *                  Monitors System Settings & Notifies to OTT Apps,
 *                  Receives App Keys & Sends to Primary Apps,
 *                  Monitors System Notifications & Notifies to Native QML UI App.
 * @param pvData - Contains Instance of App Framework Mgr View.
 * @return NULL.
 */
extern void *TaskAFM(void *pvData);


namespace cmaf_appframeworkmgr
{

/*
 **************************************************************************
 * Function Definitions
 **************************************************************************
 */

AFMView::AFMView(const QString& canonicalId):
    m_initStatus(AFM_NOT_INITIALIZED),
    m_canonicalId(canonicalId),
    m_intent(),
    m_afmTaskMsgQ((mqd_t) -1),
    m_afmTaskInfo(0),
    m_afmConfigInfo(),
    m_appCount(0),
    m_lastKeySent(0),
    m_isSettingsAcquired(false),
    m_primaryAppExitReason(AFM_APP_EXIT_REASON_MAX),
    m_recentPrimaryLaunchAppId(AFM_APP_ID_INVALID)
{
    qDebug() << "AFMView::AFMView getting constructed here ";
    m_keyController = NULL;
    /* Initialize All App Instances */
    for (int appIdx = 0; appIdx < AFM_APP_ID_MAX; appIdx++)
    {
        m_pApps[appIdx] = NULL;
    }
    m_pCurrentPrimaryApp = NULL;
    m_pXAppHelperInstance = NULL;
    m_pOsUtilInstance = NULL;
    m_pKeyInterface = NULL;
    m_pAFMDBusServer = NULL;
    m_pAppResetInterface = NULL;
    m_pSettingsNSysStatusIntf = NULL;
    m_pRPCClient = NULL;
    m_pDiagInterface = NULL;
    m_exitSysStatusInfo = tAFM_SystemStatusInfo();
    m_sysSettingsInfoList = QList<tAFM_SystemSettingInfo>();
    m_resetAppIdList = QList<eAFM_AppId>();
    m_appStateChangePendList = QList<tAFM_AppStateChangeInfo>();
    m_bootOnSuspendDeferAppList = QList<eAFM_AppId>();
}


AFMView::~AFMView()
{
    qDebug() << "AFMView::~AFMView: terminating ";
}


void AFMView::create()
{
    qDebug() << "AFMView::create";
    eAFM_Status retStatus = AFM_STATUS_FAILED;

    retStatus = init();
    if (AFM_STATUS_SUCCESS == retStatus)
    {
        qDebug() << "Successfully Initialized AFM";
        qPerformanceDebug("Successfully Initialized AFM");

    }
    else
    {
        qWarning() << "Failed to Initialize AFM";
        qPerformanceDebug("Failed to Initialize AFM");
    }
}


void AFMView::destroy()
{
    qDebug()<<"asking AFM Task process  to destroy view for cid:"<< m_canonicalId;
}


void AFMView::show()
{
    qDebug()<<"asking AFM Task process to show view for cid:"<< m_canonicalId;
}


void AFMView::hide()
{
    qDebug()<<"asking AFM Task process to hide view for cid:"<< m_canonicalId;
}


void AFMView::setKeyController(KeyController *controller)
{
    qDebug() << "AFMView::setKeyController"<< m_canonicalId;
    m_keyController = controller;
}


bool AFMView::handleIntent(cmaf::Intent intent)
{
    bool handleIntentStatus = false;
    eAFM_Status status = AFM_STATUS_FAILED;  //Status of the called API's
    QString intentStatus = QString(); //Status of Intent to be sent
    QString exitAction = QString(); //Exit Action of Intent to be sent
    eAFM_AppId appId = AFM_APP_ID_INVALID;
    qDebug() << "AFMView::handleIntent : asking middleware process to handle intent for cid:" << m_canonicalId;

    if(intent.isValid())
    {
        m_intent = intent;
        qDebug() << "intent data:" << m_intent.getIntentData()
                 << " intent action:" << m_intent.getIntentAction()
                 << " intent type:" << m_intent.getIntentType();

        /* Validate Intent Type */
        if(0 != QString::compare(m_intent.getIntentType(),
                                  QString(INTENT_TYPE_TEXT_URI), Qt::CaseSensitive))
        {
            qWarning() << "Invalid Intent Type:" << m_intent.getIntentType();
            intentStatus = AFM_INTENT_STATUS_JSON_VALUE_INVALID_INTENT;
            exitAction = AFM_INTENT_EXIT_ACTION_JSON_VALUE_PIOTT_APP_LAUNCH_FAIL;
        }
        else
        {
            qInfo() << "handle Intent Action: " << m_intent.getIntentAction();
            /* Validate Intent Action & handle each Intent Action */
            if(0 == QString::compare(m_intent.getIntentAction(),
                                      QString(INTENT_ACTION_LAUNCH_AFM), Qt::CaseSensitive))
            {
                handleAFMIntent(m_intent.getIntentData());
                handleIntentStatus = true;
            }

#ifdef ENABLE_NETFLIX_PRE_INTEGRATED_OTT_APP
            else if(0 == QString::compare(m_intent.getIntentAction(),
                                          QString(INTENT_ACTION_LAUNCH_NETFLIX), Qt::CaseSensitive))
            {
                handleOTTAppIntent(m_intent.getIntentData(), AFM_APP_ID_NETFLIX);
                handleIntentStatus = true;
                appId = AFM_APP_ID_NETFLIX;
            }
#endif

#ifdef ENABLE_YOUTUBE_PRE_INTEGRATED_OTT_APP
            else if(0 == QString::compare(m_intent.getIntentAction(),
                                          QString(INTENT_ACTION_LAUNCH_YOUTUBE), Qt::CaseSensitive))
            {
                handleOTTAppIntent(m_intent.getIntentData(), AFM_APP_ID_YOUTUBE);
                handleIntentStatus = true;
                appId = AFM_APP_ID_YOUTUBE;
            }
#endif

#ifdef ENABLE_PRIMEVIDEO_PRE_INTEGRATED_OTT_APP
            else if(0 == QString::compare(m_intent.getIntentAction(),
                                          QString(INTENT_ACTION_LAUNCH_PRIMEVIDEO), Qt::CaseSensitive))
            {
                handleOTTAppIntent(m_intent.getIntentData(), AFM_APP_ID_PRIMEVIDEO);
                handleIntentStatus = true;
                appId = AFM_APP_ID_PRIMEVIDEO;
            }
#endif

#ifdef ENABLE_METRO_PRE_INTEGRATED_OTT_APP
            else if(0 == QString::compare(m_intent.getIntentAction(),
                                          QString(INTENT_ACTION_LAUNCH_WPEBROWSER), Qt::CaseSensitive))
            {
                handleOTTAppIntent(m_intent.getIntentData(), AFM_APP_ID_METRO);
                handleIntentStatus = true;
                appId = AFM_APP_ID_METRO;
            }
#endif

            else
            {
                qWarning() << "Invalid Intent Action:" << m_intent.getIntentAction();
                intentStatus = AFM_INTENT_STATUS_JSON_VALUE_INVALID_INTENT;
                exitAction = AFM_INTENT_EXIT_ACTION_JSON_VALUE_PIOTT_APP_LAUNCH_FAIL;
            }
        }
    }
    else
    {
        intentStatus = AFM_INTENT_STATUS_JSON_VALUE_INVALID_INTENT;
        exitAction = AFM_INTENT_EXIT_ACTION_JSON_VALUE_PIOTT_APP_LAUNCH_FAIL;
    }


    /* Send Intent Reponse in case of Failure */
    if (true != handleIntentStatus)
    {
        /* Form & Send Intent Result */
        status = sendIntentResult(intentStatus, exitAction, handleIntentStatus, appId);
        if (AFM_STATUS_SUCCESS == status)
        {
            qInfo() << "Successfully Sent Intent Response";
        }
        else
        {
            qInfo() << "Failed to Send Intent Response";
        }
    }

    return handleIntentStatus;
}


void AFMView::raiseBackKey()
{
    qDebug() << "AFMView::raiseBackKey" << m_canonicalId;
    QKeyEvent back(QEvent::KeyPress, Qt::Key_Back, Qt::NoModifier);
    if (m_keyController !=NULL)
         m_keyController->keyPressEvent(&back);
}


/**
 * @brief init - Initializes App Helper Library and all other App Framework Mgr Interfaces
 *        and App Framework Mgr Task.
 * @param None.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMView::init()
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;   //Return Status of init
    eAFM_Status status = AFM_STATUS_FAILED;  //Status of the called API's
    QJsonObject configJsonData; //Contains Config Data of App Framework Mgr

    do
    {
        /* Step1: Initialize AFM Configuration */
        /* This will read all configuration related to AFM like xAppHelper Priority, System HotKeys,
           System Settings, System Notifications, Pre Integrated Apps to be Suspended OnBootUp */
        status = m_afmConfigInfo.loadData();
        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to Initialize AFM Configuration";
            break;
        }

        qDebug() << "Successfully Initialized AFM Configuration";
        m_initStatus = m_initStatus | AFM_CONFIG_DATA_INITIALIZED;

        /* Step2: Initialize AFM OS Resources */
        status = initOSResources();
        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to Initialize AFM OS Resources";
            break;
        }

        qDebug() << "Successfully Initialized AFM OS Resources";
        m_initStatus = m_initStatus | AFM_OS_RESOURCE_INITIALIZED;

        /* Step3: Initialize AFM Key Interface */
        status = initAFMKeyInterface();
        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to Initialize AFM Key Interface";
            break;
        }

        qDebug() << "Successfully Initialized AFM Key Interface";
        m_initStatus = m_initStatus | AFM_KEY_INTERFACE_INITIALIZED;

        /* Step4: Initialize App Helper Instance */
        status = initXAppHelperInterface();
        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to Initialize AFM Key Interface";
            break;
        }

        qDebug() << "Successfully Initialized xAppHelper";
        m_initStatus = m_initStatus | AFM_APP_HELPER_INITIALIZED;

        /* Step5: Initialize Applications managed by AFM */
        status = initAllApps();
        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to Initialize Apps";
            break;
        }
        qDebug() << "Successfully Initialized Apps";
        m_initStatus = m_initStatus | AFM_APPS_INITIALIZED;

        /* Step6: Initialize Setting & System Status Interface */
        status = initSettingNSysStatusInterface();
        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to Initialize AFM Setting & System Status Interface";
            break;
        }

        qDebug() << "Successfully Initialized AFM Setting & System Status Interface";
        m_initStatus = m_initStatus | AFM_SYS_STATUS_N_SETTINGS_INTF_INITIALIZED;

        /* Step7: Initialize AFMDBusServer communication - currently for Dial */
        status = initAFMDBusServer();
        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to Initialize AFMDBus Server communication";
            break;
        }

        qDebug() << "Successfully Initialized AFM DBus Server";
        m_initStatus = m_initStatus | AFM_DBUS_ADAPTOR_INITIALIZED;

        /* Step8: Initialize AFM RPC Client */
        status = initAFMRPCClient();
        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to Initialize AFM RPC Client";
            break;
        }

        qDebug() << "Successfully Initialized AFM RPC Client";
        m_initStatus = m_initStatus | AFM_RPC_CLIENT_INITIALIZED;

        /* Step9: Initialize AFM Diagnostics Interface */
        status = initDiagInterface();
        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to Initialize AFM Diagnostics Interface";
            break;
        }

        qDebug() << "Successfully Initialized AFM Diagnostics Interface";
        m_initStatus = m_initStatus | AFM_DIAG_INTERFACE_INITIALIZED;

        /* Step 10: Initialize App Reset Interface */
        status = initAppResetInterface();
        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to Initialize APP Reset Interface";
            break;
        }
        qDebug() << "Successfully Initialized AFM APP Reset Interface";
        m_initStatus = m_initStatus | AFM_APP_RESET_INTERFACE_INITIALIZED;

        status = initAFMVCDBusClient();

        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to Initialize AFM DBUS VC Client";
            break;
        }

        qDebug() << "Successfully Initialized AFM DBUS VC Client";
        m_initStatus = m_initStatus | AFM_VC_DBUS_CLIENT_INITIALIZED;

        /* End of all AFM Init. This will automatically set init status to AFM_INITIALIZED */
        retStatus = AFM_STATUS_SUCCESS;
    } while(0);

    /* If the Initialization Fails, then terminate partial initialization */
    if (AFM_STATUS_SUCCESS != retStatus)
    {
        status = term(m_initStatus);
        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to Clean up. initStatus:" << m_initStatus;
        }
        else
        {
            qDebug() << "Successfully Cleaned up. initStatus:" << m_initStatus;
        }

        /* Set AFM Init Status to Not Initialized, even if terminate fails */
        m_initStatus = AFM_NOT_INITIALIZED;
    }

    return retStatus;
}


/**
 * @brief term - Terminates App Helper Library and all other App Framework Mgr Interfaces
 *        and App Framework Mgr Task.
 * @param None.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMView::term()
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;

    qDebug() << "term Request";
    retStatus = term(AFM_INITIALIZED);
    if (AFM_STATUS_SUCCESS != retStatus)
    {
        qWarning() << "Failed to terminate AFM View" << retStatus;
    }
    else
    {
        qInfo() << "Successfully terminated AFM View";
    }

    /* Set AFM Init Status to Not Initialized, even if terminate fails.
       As AFM can no longer function properly after partial termination */

    m_initStatus = AFM_NOT_INITIALIZED;
    return retStatus;
}

/**
 * @brief term - Terminates App Helper Library and all other App Framework Mgr Interfaces
 *        and App Framework Mgr Task based on the init status requested.
 * @param termStatus - End Init Status till which interfaces will be terminated.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMView::term(int endInitStatus)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;
    eAFM_Status status = AFM_STATUS_FAILED;
    int failCount = 0;

    qDebug() << "term Request:" << endInitStatus;

    /* Step1: Terminate AFM Task, so as to stop all the processing of AFM */
    if (endInitStatus & AFM_TASK_INITIALIZED)
    {
        qDebug() << "Destroy App Framework Mgr Task Request";
        status = m_pOsUtilInstance->threadDestroy(&m_afmTaskInfo,
                                                  AFM_TASK_NAME);

        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to Terminate App Framework Mgr Task";
            failCount++;
        }
        else
        {
            qInfo() << "Successfully destroyed App Framework Mgr Task";
        }
    }

    /* Step2: Destroy AFM Task Message Queue */
    if (endInitStatus & AFM_MSG_QUEUE_INITIALIZED)
    {
        qDebug() << "Destroy App Framework Mgr Task Msg Queue Request";
        status = m_pOsUtilInstance->msgQueueDestroy(AFM_TASK_MSQ_INDEX,
                                                    &m_afmTaskMsgQ);

        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to destroy App Framework Mgr Task Msg Queue";
            failCount++;
        }
        else
        {
            qInfo() << "Successfully destroyed App Framework Mgr Task Msg Queue";
        }
    }

#ifdef ENABLE_AVS
    /* Step3: Terminate VC DBUS Client */
    if (endInitStatus & AFM_VC_DBUS_CLIENT_INITIALIZED)
    {
        qDebug() << "Term AFM VC DBus Client Instance";

        if (NULL == m_pAFMVCDBusClient)
        {
            qWarning() << "ERR:Failed to AFM VC DBus Client Instance";
            failCount++;
        }
        else
        {
            /* Terminate AFM DBUS VC Client Instance */
            status = m_pAFMVCDBusClient->term();
            if (AFM_STATUS_SUCCESS != status)
            {
                qWarning() << "ERR: Failed to Terminate AFM VC DBus Client";
                failCount++;
            }
            else
            {
                delete m_pAFMVCDBusClient;
                m_pAFMVCDBusClient = NULL;
                qDebug() << "Successfully Terminated AFM VC DBus Client";
            }
        }
    }
#endif

    /* Step4: Terminate App Reset Interface */
    if (endInitStatus & AFM_APP_RESET_INTERFACE_INITIALIZED)
    {
        qDebug() << "Term AFM AppResetInterface";
        if (NULL == m_pAppResetInterface)
        {
            qWarning() << "Failed to Term AFM AppResetInterface";
            failCount++;
        }
        else
        {
            /* Terminate AppResetInterface */
            status = m_pAppResetInterface->term();

            if (AFM_STATUS_SUCCESS != status)
            {
                qWarning() << "Failed to terminate AFM AppResetInterface";
                failCount++;
            }
            else
            {
                delete m_pAppResetInterface;
                m_pAppResetInterface = NULL;
                m_resetAppIdList.clear();
                qDebug() << "Successfully terminated Instance of AppResetInterface";
            }
        }
    }

    /* Step5: Terminate AFM Diagnostics Interface */
    if (endInitStatus & AFM_DIAG_INTERFACE_INITIALIZED)
    {
        qDebug() << "Term AFM Diagnostics Interface";
        if (NULL == m_pDiagInterface)
        {
            qWarning() << "Failed to Term AFM Diagnostics Interface";
            failCount++;
        }
        else
        {
            /* Terminate AFM Diagnostics Interface */
            status = m_pDiagInterface->term();

            if (AFM_STATUS_SUCCESS != status)
            {
                qWarning() << "Failed to terminate AFM Diagnostics Interface";
                failCount++;
            }
            else
            {
                delete m_pDiagInterface;
                m_pDiagInterface = NULL;
                qDebug() << "Successfully terminated Instance of AFM Diagnostics Interface";
            }
        }
    }

    /* Step6: Terminate AFM RPC Client Interface */
    if (endInitStatus & AFM_RPC_CLIENT_INITIALIZED)
    {
        qDebug() << "Term AFM RPC Client Interface";
        if (NULL == m_pRPCClient)
        {
            qWarning() << "Failed to Term AFM RPC Client Interface";
            failCount++;
        }
        else
        {
            /* Terminate AFM RPC Client Interface */
            status = m_pRPCClient->term();

            if (AFM_STATUS_SUCCESS != status)
            {
                qWarning() << "Failed to terminate AFM RPC Client Interface";
                failCount++;
            }
            else
            {
                delete m_pRPCClient;
                m_pRPCClient = NULL;
                qDebug() << "Successfully terminated Instance of AFM RPC Client Interface";
            }
        }
    }

    /* Step7: Terminate AFM DBUS Server instance */
    if (endInitStatus & AFM_DBUS_ADAPTOR_INITIALIZED)
    {
        qDebug() << "Term AFMDBusServer Instance";
        if (NULL == m_pAFMDBusServer)
        {
            qWarning() << "Failed to AFMDBusServer Instance";
            failCount++;
        }
        else
        {
            /* Terminate AFM DBUS Server Instance */
            status = m_pAFMDBusServer->term();
            if (AFM_STATUS_SUCCESS != status)
            {
                qWarning() << "Failed to Terminate AFMDBusServer";
                failCount++;
            }
            else
            {
                delete m_pAFMDBusServer;
                m_pAFMDBusServer = NULL;
                qDebug() << "Successfully Terminated AFMDBusServer";
            }
        }
    }

    /* Step8: Terminate AFM Settings & System Status Interface */
    if (endInitStatus & AFM_SYS_STATUS_N_SETTINGS_INTF_INITIALIZED)
    {
        qDebug() << "Term AFM Settings & System Status Interface";
        if (NULL == m_pSettingsNSysStatusIntf)
        {
            qWarning() << "Failed to Term AFM Settings & System Status Interface";
            failCount++;
        }
        else
        {
            /* Terminate AFM Settings & System Status Interface */
            status = m_pSettingsNSysStatusIntf->term();

            if (AFM_STATUS_SUCCESS != status)
            {
                qWarning() << "Failed to terminate AFM Settings & System Status Interface";
                failCount++;
            }
            else
            {
                delete m_pSettingsNSysStatusIntf;
                m_pSettingsNSysStatusIntf = NULL;
                m_exitSysStatusInfo.clear();
                m_isSettingsAcquired = false;
                m_sysSettingsInfoList.clear();
                qDebug() << "Successfully terminated Instance of AFM Settings & System Status Interface";
            }
        }
    }

    /* Step9: Terminate all the Apps */
    if (endInitStatus & AFM_APPS_INITIALIZED)
    {
        /* Terminate & Destroy all the Apps */
        qDebug() << "Terminate all the Apps";
        termAllApps();
        qDebug() << "Destroy all the App Instances";
        destroyAllApps();
        m_primaryAppExitReason = AFM_APP_EXIT_REASON_MAX;
        m_recentPrimaryLaunchAppId = AFM_APP_ID_INVALID;
        m_pCurrentPrimaryApp = NULL;
        m_appStateChangePendList.clear();
        m_bootOnSuspendDeferAppList.clear();
    }

    /* Step10: Terminate xAppHelper Interface, which in turn will terminate xAppHelper Library */
    if (endInitStatus & AFM_APP_HELPER_INITIALIZED)
    {
        qDebug() << "term Pre-Integrated Apps Request";
        if (NULL == m_pXAppHelperInstance)
        {
            qWarning() << "Failed to Term xAppHelper Instance";
            failCount++;
        }
        else
        {
            status = m_pXAppHelperInstance->term();
            if (AFM_STATUS_SUCCESS != status)
            {
                qWarning() << "Failed to terminate xAppHelper" << status;
                failCount++;
            }
            else
            {
                delete m_pXAppHelperInstance;
                m_pXAppHelperInstance = NULL;
                qDebug() << "Successfully terminated xAppHelper";
            }
        }
    }

    /* Step11: Terminate AFM Key Interface, which in turn will terminate AFM Key Client */
    if (endInitStatus & AFM_KEY_INTERFACE_INITIALIZED)
    {
        qDebug() << "term AFM Key Interface";
        if (NULL == m_pKeyInterface)
        {
            qWarning() << "Failed to Term AFM Key Interface Instance";
            failCount++;
        }
        else
        {
            /* Terminate AFM Key Client */
            status = m_pKeyInterface->termKeyClient();

            if (AFM_STATUS_SUCCESS != status)
            {
                qWarning() << "Failed to terminate AFM Key Interface";
                failCount++;
            }
            else
            {
                delete m_pKeyInterface;
                m_pKeyInterface = NULL;
                m_lastKeySent = 0;
                qDebug() << "Successfully terminated AFM Key Interface Instance";
            }
        }
    }

    /* Only IPCUtil_Init call is available in Evo MW but there is no api for IPCutil_Terminate */
    /* So IPCUtil_Init configuration and corresponding memory will automatically free while kill the process.*/

    /* Step12: Terminate AFM OS Util Interface */
    if (endInitStatus & AFM_OS_UTILS_INITIALIZED)
    {
        qDebug() << "term OS Utils";
        if (NULL == m_pOsUtilInstance)
        {
            qWarning() << "Failed to Term OS Utils Instance";
            failCount++;
        }
        else
        {
            delete m_pOsUtilInstance;
            m_pOsUtilInstance = NULL;
            qDebug() << "Successfully terminated OS Utils";
        }
    }

    /* Step13: Clear AFM Configuration Data */
    if (endInitStatus & AFM_CONFIG_DATA_INITIALIZED)
    {
        /* Clear All AFM Config data */
        qDebug() << "Request Clean up of AFM Config Data";
        m_afmConfigInfo.resetData();
    }

    /* Check if clean up was success */
    if (0 == failCount)
    {
        retStatus = AFM_STATUS_SUCCESS;
        qDebug() << "Successfully terminated App Framework Mgr";
    }
    return retStatus;
}


/**
 * @brief initOSResources - Initializes App Framework Mgr OS related resources,
 *        which includes OS Utils, AFM Task & AFM Message Queue.
 * @param None.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMView::initOSResources()
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;   //Return Status of this API
    eAFM_Status status = AFM_STATUS_FAILED;   //Return Status of OS Util API's
    int osResourceInitStatus = AFM_NOT_INITIALIZED; // AFM OS Resource Init Status

    do
    {
        /* Initialize OS Utils */
        m_pOsUtilInstance = new AFMOsUtils();
        if (NULL == m_pOsUtilInstance)
        {
            qWarning() << "Failed to Create OS Util Instance";
            break;
        }

        /* Init IPCUtil_init for IPC communication */
        retStatus = m_pOsUtilInstance->initIPCUtil();
        if (AFM_STATUS_SUCCESS != retStatus)
        {
            qWarning() << "Failed to Init IPCUtil_Init";
            break;
        }

        qDebug() << "Successfully Created OS Util Instance";
        osResourceInitStatus = osResourceInitStatus | AFM_OS_UTILS_INITIALIZED;

        /* Initialize Msg Queue */
        m_afmTaskMsgQ = m_pOsUtilInstance->msgQueueCreate(AFM_TASK_MSQ_INDEX);
        if ((mqd_t)-1 == m_afmTaskMsgQ)
        {
            qWarning() << "Failed to create Msg Queue for App Framework Mgr Task";
            break;
        }
        qDebug() << "Successfully Created Msg Queue for App Framework Mgr Task";
        osResourceInitStatus = osResourceInitStatus | AFM_MSG_QUEUE_INITIALIZED;

        /* Create App Framework Mgr Task */
        status = m_pOsUtilInstance->threadCreate(AFM_TASK_PRIORITY,
                                                 AFM_TASK_NAME,
                                                 TaskAFM,
                                                 this,
                                                 &m_afmTaskInfo);
        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to create App Framework Mgr Task";
            break;
        }
        qDebug() << "Successfully Created App Framework Mgr Task";
        osResourceInitStatus = osResourceInitStatus | AFM_TASK_INITIALIZED;

        /* End of all AFM OS Resource initialization */
        /* This will automatically set osResourceInitStatus to AFM_OS_RESOURCE_INITIALIZED */
        retStatus = AFM_STATUS_SUCCESS;
    }while(0);

    /* Check if All AFM OS Resource are Initialized. If not destroy remaining OS Resources */
    if (AFM_OS_RESOURCE_INITIALIZED != osResourceInitStatus)
    {
        status = term(osResourceInitStatus);
        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to Clean up remaining AFM OS Resource";
        }
        else
        {
            qDebug() << "Successfully Cleaned up remaining AFM OS Resource";
        }
    }

    return retStatus;
}


/**
 * @brief initAFMKeyInterface - Initializes App Framework Mgr Key Interface.
 * @param None.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMView::initAFMKeyInterface()
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;   //Return Status of this API
    eAFM_Status status = AFM_STATUS_FAILED;   //Return Status of this AFMKeyInterface API's

    do
    {
        /* Filter App Key List to get Unique HDI Key List */
        /* This is required to Create AFM Key Interface,
           as it needs to filter them before sending it AFM Task */
        QList<uint32_t> appKeyList = getSupportedKeys().uniqueKeys();

        if (true == appKeyList.isEmpty())
        {
            qWarning() << "Invalid App Key List";
            break;
        }

        qTrace() << "Valid Key List:" << appKeyList;

        /* Create AFM Key Interface */
        m_pKeyInterface = AFMKeyInterface::getInstance(appKeyList);
        if (NULL == m_pKeyInterface)
        {
            qWarning() << "Failed to Create AFM Key Interface Instance";
            break;
        }

        qInfo() << "Successfully Created AFM Key Interface Instance";

        /* Initialize AFM Key Client */
        status = m_pKeyInterface->initKeyClient();

        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to Init AFM Key Interface";
            delete m_pKeyInterface;
            m_pKeyInterface = NULL;
            qDebug() << "Terminated AFM Key Interface Instance";
            break;
        }

        qInfo() << "Successfully Inited AFM Key Interface";
        retStatus = AFM_STATUS_SUCCESS;
    }while(0);

    return retStatus;
}


/**
 * @brief initXAppHelperInterface - Initializes App Framework Mgr xAppHelper Interface.
 * @param None.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMView::initXAppHelperInterface()
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;   //Return Status of this API
    eAFM_Status status = AFM_STATUS_FAILED;   //Return Status of this AFMKeyInterface API's
    int appHelperPriority = 0; //Priority of xAppHelper

    do
    {
        /* Get the priority of xAppHelper from configuration */
        /* This will be used while initializing App Helper Library */
        appHelperPriority = m_afmConfigInfo.getAppHelperPriority();
        qInfo() << "Priority for xAppHelper from Config is " << appHelperPriority;

        /* Check if AppHelper Priority is valid */
        /* If it is invalid, then set priority to default priority  */
        if (0 == appHelperPriority)
        {
            qInfo() << "Invalid appHelperPriority Config. So setting Default Priority for xAppHelper";
            appHelperPriority = XAPP_HELPER_THREAD_PRIORITY;
        }

        /* Create an Instance of xAppHelper Interface */
        m_pXAppHelperInstance = XAppHelperInterface::getInstance(appHelperPriority);
        if (NULL == m_pXAppHelperInstance)
        {
            qWarning() << "Failed to Create xAppHelper Instance";
            break;
        }
        qDebug() << "Successfully Created xAppHelper Instance";

        /* Init xAppHelper Interface, which will initialize xAppHelper Library */
        status = m_pXAppHelperInstance->init();

        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to Init xAppHelper";
            delete m_pXAppHelperInstance;
            m_pXAppHelperInstance = NULL;
            qDebug() << "Successfully terminated xAppHelper Instance";
            break;
        }

        qInfo() << "Successfully Inited AFM xAppHelper Interface";
        retStatus = AFM_STATUS_SUCCESS;
    }while(0);

    return retStatus;
}


/**
 * @brief initSettingNSysStatusInterface - Initializes AFM's Settings & System Status Interface.
 * @param None.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMView::initSettingNSysStatusInterface()
{
    eAFM_Status retStatus = AFM_STATUS_FAILED; //Return Status of this API
    eAFM_Status status = AFM_STATUS_FAILED; //Return value of Settings & System Status Interface API's

    do
    {
        /* Get the List of System Status that needs to be Monitored from AFM Configuration */
        /* This can be derived from exitOnSysStatus QMap, by getting only the keys which are
           nothing but the list of Id of System Status */
        QMap <int, QString> exitOnSysStatus = getListOfSystemStatusToExit();
        if (true == exitOnSysStatus.isEmpty())
        {
            qWarning() << "List Of SystemStatus To Exit Primary App is Empty";
            break;
        }

        QList <int> sysStatusList = exitOnSysStatus.uniqueKeys();
        if (true == sysStatusList.isEmpty())
        {
            qWarning() << "Invalid System Status List";
            break;
        }

        qInfo() << "Valid System Status List:" << sysStatusList;

        /* Get the List of Settings that needs to be Monitored from AFM Configuration */
        QStringList sysSettingsList = getSupportedSysSettings();
        if (true == sysSettingsList.isEmpty())
        {
            qWarning() << "List Of Supported System Settings is Empty";
            break;
        }

        qInfo() << "Valid System Settings List:" << sysSettingsList;

        /* Update System Setting List */
        foreach (const QString &sysSetting, sysSettingsList)
        {
            tAFM_SystemSettingInfo systemSettingInfo = tAFM_SystemSettingInfo(sysSetting, QString());
            m_sysSettingsInfoList.append(systemSettingInfo);
        }

        qInfo() << "No of System Settings Supported:" << m_sysSettingsInfoList.count();

        /* Create Instance of AFM Settings & System Status Interface */
        m_pSettingsNSysStatusIntf = new SettingsAndSystemStatusInterface();

        if (NULL == m_pSettingsNSysStatusIntf)
        {
            qWarning() << "Failed to Create Instance of AFM Settings & System Status Interface";
            break;
        }

        qInfo() << "Successfully Created Instance of AFM Settings & System Status Interface";
        bool isProvisionSupported = isAppProvisionSupport();
        /* Initialize AFM AFM Settings & System Status Interface */
        status = m_pSettingsNSysStatusIntf->init(sysStatusList,
                                                    sysSettingsList,
                                                    isProvisionSupported);

        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to Initialize AFM Settings & System Status Interface";
            delete m_pSettingsNSysStatusIntf;
            m_pSettingsNSysStatusIntf = NULL;
            qDebug() << "Terminated Instance of AFM Settings & System Status Interface";
            break;
        }

        /* Set High Priority for Exit System Status Notifications */
        m_pSettingsNSysStatusIntf->updateNotificationSendingPriority(sysStatusList,
                                                                     AFM_MSGQ_PRIO_HIGH);

        qInfo() << "Successfully Inited AFM Settings & System Status Interface";

        retStatus = AFM_STATUS_SUCCESS;
    } while (0);

    return retStatus;
}


/**
 * @brief initAFMRPCClient - Initializes AFM's RPC Client.
 * @param None.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMView::initAFMRPCClient()
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;   //Return Status of this API
    eAFM_Status status = AFM_STATUS_FAILED;   //Return Status of this AFM RPC Client API's

    /* Create an Instance of AFM RPC Client Instance */
    m_pRPCClient = AFMRPCClient::getInstance();
    if (NULL == m_pRPCClient)
    {
        qWarning() << "Failed to Create AFM RPC Client Instance";
    }
    else
    {
        qDebug() << "Successfully Created AFM RPC Client Instance";

        /* Init AFM RPC Client Interface, which will initialize AppEngine RPC Client */
        status = m_pRPCClient->init();

        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to Init AFM RPC Client Interface";
            delete m_pRPCClient;
            m_pRPCClient = NULL;
            qDebug() << "Successfully terminated AFM RPC Client Instance";
        }
        else
        {
            qInfo() << "Successfully Initialized AFM RPC Client Interface";
            retStatus = AFM_STATUS_SUCCESS;
        }
    }

    return retStatus;
}


/**
 * @brief initDiagInterface - Initializes AFM's Diagnostics Interface.
 * @param None.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMView::initDiagInterface()
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;   //Return Status of this API
    eAFM_Status status = AFM_STATUS_FAILED;   //Return Status of this Diag Interface API's

    /* Create an Instance of AFM Diagnostics Interface Instance */
    m_pDiagInterface = DiagnosticsInterface::getInstance();
    if (NULL == m_pDiagInterface)
    {
        qWarning() << "Failed to Create AFM Diagnostics Instance";
    }
    else
    {
        qDebug() << "Successfully Created AFM Diagnostics Instance";

        /* Init AFM Diagnostics Interface */
        status = m_pDiagInterface->init();

        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to Init AFM Diagnostics Interface";
            delete m_pDiagInterface;
            m_pDiagInterface = NULL;
            qDebug() << "Successfully terminated AFM Diagnostics Instance";
        }
        else
        {
            qInfo() << "Successfully Initialzed AFM Diagnostics Client Interface";
            retStatus = AFM_STATUS_SUCCESS;
        }
    }

    return retStatus;
}


/**
 * @brief initAllApps - Initializes All the Apps managed by Application Framework Manager.
 * @param None.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMView::initAllApps()

{
    eAFM_Status retStatus = AFM_STATUS_SUCCESS;   //Return Status of this API
    eAFM_Status status = AFM_STATUS_FAILED;   //Return Status of this xAppHelper Interface API's
    uint8_t noOfApps = 0;   //Holds No of Pre-Integrated Apps returned from xAppHelper
    QStringList xAppNameList = QStringList(); //Holds List of Pre-Integrated App Names returned from xAppHelper
    QStringList xAppVerList = QStringList();  //Holds List of Pre-Integrated App Versions returned from xAppHelper
    QStringList xAppMetaList = QStringList(); //Holds List of Pre-Integrated App Meda Infos returned from xAppHelper
    int appId = AFM_APP_ID_INVALID;  //Iterator for Pre Integrated Apps
    int appNameIdx = 0; //Iterator for Pre Integrated App Names
    bool appFound = false; //Flag indicates if AppName is Found in Pre-Integrated Apps

    do
    {
        /* Step1: Initialize Pre-Integrated OTT Apps */
        status = initXApps(AFM_APP_TYPE_PREINT_OTT_APP);
        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to Initialize Pre-Integrated OTT Apps:" << status;
            retStatus = AFM_STATUS_FAILED;
            break;
        }

        /* Step2: Initialize Pre-Integrated System Apps, If needed */
#ifdef ENABLE_SYSTEMUI_PRE_INTEGRATED_SYS_APP
        status = initXApps(AFM_APP_TYPE_PREINT_SYS_APP);
        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to Initialize Pre-Integrated System Apps:" << status;
            retStatus = AFM_STATUS_FAILED;
            break;
        }
#endif

        /* Step3: Get Pre-Integrated App Count details from xAppHelper Library */
        status = m_pXAppHelperInstance->getXAppCount(noOfApps);

        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to get Pre-Integrated Apps Count from xAppHelper";
            retStatus = AFM_STATUS_FAILED;
            break;
        }

        qDebug() << "Successfully got Pre-Integrated App Count";

        /* Verify if Pre-Integrated App Count from AFM Configuration matches with xAppHelper App Count */
        if (noOfApps != m_appCount)
        {
            qWarning() << "Pre-Integrated Apps Count Mismatch between xAppHelper Count:"
                       << noOfApps << " and Config Count:" << m_appCount;
            retStatus = AFM_STATUS_FAILED;
            break;
        }

        /* Step4: Get Pre-Integrated App Information from xAppHelper Library */
        /* Append Empty Strings of size (noOApps) to appName, appVer & appMeta */
        for (appId = 0; appId < noOfApps; appId++)
        {
            xAppNameList << "";
            xAppVerList << "";
            xAppMetaList << "";
        }

        qDebug() << "Pre-Integrated Apps Count match between xAppHelper Count:" << noOfApps;

        /* Get Pre-Integrated App Information from xAppHelper Library */
        status = m_pXAppHelperInstance->getXAppInfo(noOfApps, xAppNameList, xAppVerList, xAppMetaList);
        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to get Pre-Integrated Apps Info from xAppHelper";
            retStatus = AFM_STATUS_FAILED;
            break;
        }

        qDebug() << "Successfully got Pre-Integrated Apps Info. AppName List:" << xAppNameList
                 << "AppVersion List:" << xAppVerList << "AppMetaData List:" << xAppMetaList;
        /* Check if Number of App Data returned is valid */
        if ((noOfApps != xAppNameList.size()) ||
            (noOfApps != xAppVerList.size()) ||
            (noOfApps != xAppMetaList.size()))
        {
            qWarning() << "Invalid Pre-Integrated Apps Info from xAppHelper" << "noOfApps" << noOfApps
                       << " AppName Size:" << xAppNameList.size() << " AppVer Size:" << xAppVerList.size()
                       << " AppMeta Size:" << xAppMetaList.size();
            retStatus = AFM_STATUS_FAILED;
            break;
        }

        /* Step5: Store Pre-Integrated App Info got from xAppHelper Library into Application Instance */
        /* Check if App Data returned is valid */
        for (appId = 0; appId < AFM_APP_ID_MAX; appId++)
        {

            appFound = false;
            for (appNameIdx = 0; appNameIdx < xAppNameList.size(); appNameIdx++)
            {
                if(0 == QString::compare(m_pApps[appId]->getAppName(),
                                         xAppNameList.at(appNameIdx), Qt::CaseSensitive))
                {
                    appFound = true;
                    break;
                }
            }

            /* Check if App Data is found for each of the Pre-Integrated Apps */
            /* As per the requirement all the Pre-Integrated Apps read from configuration must be available
               in the list sent from xAppHelper Library. If anyone is not found, don't proceed further */
            if (true != appFound)
            {
                qWarning() << "Pre-Integrated Apps Info Not found for Pre-Integrated App:"
                           << m_pApps[appId]->getAppName();
                retStatus = AFM_STATUS_FAILED;
                break;
            }

            qInfo() << "Pre-Integrated Apps Info found for Pre-Integrated App:" << xAppNameList.at(appNameIdx)
                    << " App Version:" << xAppVerList.at(appNameIdx)
                    << " App Meta Info:" << xAppMetaList.at(appNameIdx);

            /* Set App Version & Meta Info for Pre-Integrated Apps found */
            status = m_pApps[appId]->setVersion(xAppVerList.at(appNameIdx));
            if (AFM_STATUS_SUCCESS != status)
            {
                qWarning() << "Failed to set Version:" << xAppVerList.at(appNameIdx)
                           << " for Pre-Integrated App:" << m_pApps[appId]->getAppName();
                retStatus = AFM_STATUS_FAILED;
                break;
            }

            qInfo() << "Successfully set Version:" << xAppVerList.at(appNameIdx)
                    << " for Pre-Integrated App:" << m_pApps[appId]->getAppName();
            status = m_pApps[appId]->setMetaInfo(xAppMetaList.at(appNameIdx));
            if (AFM_STATUS_SUCCESS != status)
            {
                qWarning() << "Failed to set MetaInfo:" << xAppMetaList.at(appNameIdx)
                           << " for Pre-Integrated App:" << m_pApps[appId]->getAppName();
                retStatus = AFM_STATUS_FAILED;
                break;
            }


            qWarning() << "Successfully set MetaInfo:" << xAppMetaList.at(appNameIdx)
                       << " for Pre-Integrated App:" << m_pApps[appId]->getAppName();
        }
    } while(0);

    /* Check if All the Apps are Initialized properly.
       If not destroy created the App Instances */
    if (AFM_STATUS_FAILED == retStatus)
    {
        termAllApps();
        destroyAllApps();
    }

    return retStatus;
}


/**
 * @brief initXApps - Fetches the required Pre-Integrated App List based on App Type from
 *         xAppHelper Library and initializes Pre-Integrated Apps based on App Type.
 * @param None.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMView::initXApps(eAFM_AppType appType)

{
    eAFM_Status retStatus = AFM_STATUS_SUCCESS;   //Return Status of this API
    eAFM_Status status = AFM_STATUS_FAILED;   //Return Status of this xAppHelper Interface API's
    QList<int> appIdList = QList<int>();  //Holds List of App Ids returned from AFMConfiguration
    QString appName = QString();  //Holds Pre-Integrated App Name

    qDebug() << "appType:" << appType;

    do
    {
        /* Step1: Validate App Type */
        if (false == isValidAppType(appType))
        {
            qWarning() << "Invalid App Type:" << appType;
            retStatus = AFM_STATUS_FAILED;
            break;
        }

        /* Step2: Get List of Pre-Integrated App Ids returned from AFMConfiguration */
        appIdList = m_afmConfigInfo.getXApps(appType);
        qInfo() << "Pre-Integrated App Ids List Configuration: " << appIdList;

        /* Check if App Id List is Valid */
        if (true == appIdList.isEmpty())
        {
            qWarning() << "Invalid Pre-Integrated App Names List Configuration";
            retStatus = AFM_STATUS_FAILED;
            break;
        }
        /* Set App Count based on Pre-Integrated Apps List from AFM Configuration */
        m_appCount = m_appCount + appIdList.size();

        /* Step3: For each of the Pre Integrated Apps Name returned from AFMConfiguration,
                  create Pre Integrated App Instance based on App Type & Initialize each App */
        foreach (const int &appId, appIdList)
        {
            /* Check whether it is a valid Pre Integrated App Id */
            appName = getMatchingAppName(appId);

            /* If it is an invalid App Name, then exit */
            if (true == appName.isEmpty())
            {
                qWarning() << "Invalid Pre-Integrated App Name for Id:" << appId;
                retStatus = AFM_STATUS_FAILED;
                break;
            }

            /* TODO: Create Factory to automate App Creation */
            /* If Valid App Id is found, create Pre Integrated App Instance based on App Type */
            if (AFM_APP_TYPE_PREINT_OTT_APP == appType)
            {
                m_pApps[appId] = new PreIntOttAppln(appId, appName);
            }
            else if (AFM_APP_TYPE_PREINT_SYS_APP == appType)
            {
                m_pApps[appId] = new PreIntSysAppln(appId, appName);
            }

            if (NULL == m_pApps[appId])
            {
                qWarning() << "Failed to Create Pre-Integrated App:" << appName;
                retStatus = AFM_STATUS_FAILED;
                break;
            }

            /* Initialize the Pre Integrated App created */
            /* This will read the respective App Configuration from config file */
            status = m_pApps[appId]->initApp();
            if (AFM_STATUS_SUCCESS != status)
            {
                qWarning() << "Failed to Initialize Pre-Integrated App:" << appName;
                retStatus = AFM_STATUS_FAILED;
                break;
            }

            qInfo() << "Successfully Created & Inited Pre-Integrated App:" << appName;
        }
    } while(0);

    return retStatus;
}

/**
 * @brief initAFMVCDBusClient - Initialize the DBUS client of Voice controller DBUS server
 * @param None.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMView::initAFMVCDBusClient(void)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;    //Return Status of this API
#ifdef ENABLE_AVS
    eAFM_Status status = AFM_STATUS_SUCCESS;   //Return Status of the instantiating the DBUS client for VC

    do
    {
        /*Create instance for AFM DBUS client for VC (voice controller) Server */
        m_pAFMVCDBusClient = AFMVCDBusClient::getInstance();

        if (NULL == m_pAFMVCDBusClient)
        {
            qWarning() << "initAFMDBusServer::Failed to create AFMVCDBusClient Instance";
            break;
        }

        status = m_pAFMVCDBusClient->init(m_afmConfigInfo.getVCConfig());

        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to Init AFMVCDBusClient";
            break;
        }

        qInfo() << "Successfully Initialised AFMVCDBusClient" ;

        retStatus = AFM_STATUS_SUCCESS;
    }while(0);

    /* Terminate m_pAFMVCDBusClient on Failure */
    if (AFM_STATUS_SUCCESS != retStatus)
    {
        if (NULL != m_pAFMVCDBusClient)
        {
            delete m_pAFMVCDBusClient;
            m_pAFMVCDBusClient = NULL;
            qDebug() << "Terminated AFMVCDBusClient Instance";
        }
    }
#else
    retStatus = AFM_STATUS_SUCCESS;
    qDebug() << "AVS feature not defined. Dummy status returned to proceed with the AFM init";
#endif

    return retStatus;
}

/**
 * @brief initAFMDBusServer - Initializes AFMDBusServer communication for DIAL component and set AppInfo(AppName and Suspend State).
 * @param None.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMView::initAFMDBusServer()
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;    //Return Status of this API
    eAFM_Status status = AFM_STATUS_SUCCESS;   //Return Status of this xAppHelper Interface API's
    PreIntOttApplnInfo preIntOttAppInfo = PreIntOttApplnInfo();

    QList<PreIntOttApplnInfo> ottAppsListInfo = QList<PreIntOttApplnInfo>();
    QList<int> ottAppIdList = QList<int>();  //Holds List of OTT App Names returned from AFMConfiguration

    /* TODO :: Check if AFM DBus Server Init can be avoided based on DIAL Supported Flag */
    /*         Currently DIAL is the only client AFM DBus Server, so we can think of avoiding this */

    do
    {
        /* Step1: Get List of Pre-Integrated OTT Apps Name returned from AFMConfiguration */
        ottAppIdList = m_afmConfigInfo.getXApps(AFM_APP_TYPE_PREINT_OTT_APP);
        qInfo() << "initAFMDBusServer OTT App Names List Configuration: " << ottAppIdList;

        /* Check if App Id List is Valid */
        if (true == ottAppIdList.isEmpty())
        {
            qWarning() << "initAFMDBusServer Invalid Pre-Integrated OTT Id List Configuration";
            break;
        }

        /* Step2: Create instance for AFM DBUS Server */
        m_pAFMDBusServer = AFMDBusServer::getInstance();
        if (NULL == m_pAFMDBusServer)
        {
            qWarning() << "initAFMDBusServer::Failed to create AFMDBusServer Instance";
            break;
        }

        /* Step3: get supported appnames and their suspend state */
        foreach(const int &ottAppId, ottAppIdList)
        {
            Application *pOttApp = getApp(ottAppId);
            if (NULL == pOttApp)
            {
                qWarning() << "Failed to get OTT App Instance";
                status = AFM_STATUS_FAILED;
                break;
            }
            preIntOttAppInfo.m_name          = pOttApp->getAppName();
            qInfo() << "initAFMDBusServer parse data AppName: " << preIntOttAppInfo.m_name << " AppId:" << ottAppId;
            preIntOttAppInfo.m_suspendSupport = pOttApp->isSuspendSupported();
            qInfo() << "initAFMDBusServer Input data SuspendSupport: " << preIntOttAppInfo.m_suspendSupport << " AppId:" << ottAppId;
            /* append the AppInfo to  QList<PreIntOttApplnInfo> */
            ottAppsListInfo.append(preIntOttAppInfo);
        }

        /* Check if OTT App Info is obtained */
        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to get OTT App Info List";
            break;
        }

        status = m_pAFMDBusServer->init(ottAppsListInfo);
        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to Init AFMDBusServer Instance";
            break;
        }
        qInfo() << "Successfully Inited AFMDBusServer";
        retStatus = AFM_STATUS_SUCCESS;
    }while(0);

    /* Terminate m_pAFMDBusServer on Failure */
    if (AFM_STATUS_SUCCESS != retStatus)
    {
        if (NULL != m_pAFMDBusServer)
        {
            delete m_pAFMDBusServer;
            m_pAFMDBusServer = NULL;
            qDebug() << "Terminated AFMDBusServer Instance";
        }
    }
    return retStatus;
}


/**
 * @brief initAppResetInterface - Initializes App Reset Interface.
 * @param None.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMView::initAppResetInterface()
{
    eAFM_Status status = AFM_STATUS_FAILED; //Return Status of this AppReset Interface API's
    eAFM_Status retStatus = AFM_STATUS_FAILED; //Return Status of this API

    do
    {
        m_pAppResetInterface = AppResetInterface::getInstance();
        if (NULL == m_pAppResetInterface)
        {
            qWarning() << "initAppResetInterface::Failed to create AppResetInterface Instance";
            break;
        }
        status = m_pAppResetInterface->init();
        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to Init AppResetInterface Instance";
            delete m_pAppResetInterface;
            m_pAppResetInterface = NULL;
            qDebug() << "Terminated AppResetInterface Instance";
            break;
        }
        qInfo() << "Successfully Inited AppResetInterface";
        retStatus = AFM_STATUS_SUCCESS;
    } while(0);

    return retStatus;
}


/**
 * @brief termAllApps - Terminates all the Application managed by AppFramework Manager.
 * @param None.
 * @return None.
 */
void AFMView::termAllApps()
{
    int appIdx = 0;

    for (appIdx = 0; appIdx < AFM_APP_ID_MAX; appIdx++)
    {
        if(NULL != m_pApps[appIdx])
        {
            /* Terminating App found */
            qInfo() << "Terminating App:"
                    << m_pApps[appIdx]->getAppName();
            m_pApps[appIdx]->termApp();
        }
    }
}


/**
 * @brief destroyAllApps - Destroys all the App Instances.
 * @param None.
 * @return None.
 */
void AFMView::destroyAllApps()
{
    int appIdx = 0;

    qDebug() << "Destroying all the Pre-Integrated App Instances";

    /* Delete All the App Instances */
    for (appIdx = 0; appIdx < AFM_APP_ID_MAX; appIdx++)
    {
        if(NULL != m_pApps[appIdx])
        {
            /* Destroy the App Instance */
            qInfo() << "Destroy the Instance for App:"
                    << m_pApps[appIdx]->getAppName();
            delete m_pApps[appIdx];
            m_pApps[appIdx] = NULL;
        }
    }

    /* Reset the Apps Counter */
    m_appCount = 0;

    return;
}


/**
 * @brief enableBootupSettingsNotification - Inform middleware to notify the settings.
 * @param None.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMView::enableBootupSettingsNotification(void)
{
    eAFM_Status status = AFM_STATUS_FAILED;

    status = m_pSettingsNSysStatusIntf->enableBootupSettingsNotification();

    return status;
}


/**
 * @brief notifySTBSettingsToApps - Notifies all the Apps with given STB Setting.
 * @param settingName - Name of System Setting.
 * @param settingValue - Value of System Setting.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMView::notifySTBSettingsToApps(QString settingName, QString settingValue)
{
    eAFM_Status retStatus = AFM_STATUS_SUCCESS; // Return Value of this API
    eAFM_Status status = AFM_STATUS_FAILED; // Return Value of Called API

    qInfo() << "Name of the Setting:" << settingName << " & Value:" << settingValue;

    if (true == settingName.isEmpty())
    {
        qWarning() << "Invalid SettingName.";
        retStatus = AFM_STATUS_FAILED;
    }
    else if (true == settingValue.isEmpty())
    {
        qWarning() << "Invalid SettingValue.";
        retStatus = AFM_STATUS_FAILED;
    }
    else
    {
        /* Notify the given Setting to each of the Apps */
        for (int appId = 0; appId < AFM_APP_ID_MAX; appId++)
        {
            bool settingSupportedFlag = false;
            Application *pApplication = getApp(appId);

            /* Check if the App is Valid */
            /* If it is not valid, continue for Other Apps */
            if (NULL == pApplication)
            {
                qWarning() << "Invalid App Instance for Id:" << appId;
                retStatus = AFM_STATUS_FAILED;
                continue;
            }

            settingSupportedFlag = pApplication->isAppSupportedSetting(settingName);

            /* Only if a particular App Supports the given Setting, request to change Setting */
            if (true == settingSupportedFlag)
            {
                status = pApplication->changeAppSetting(settingName, settingValue);
                /* If it Fails to request for any of the App, it will continue to request for other Apps
                   and return the status as Failure */
                if (AFM_STATUS_SUCCESS != status)
                {
                    qWarning() << "Failed to change App Setting:" << settingName << " with Value:"
                               << settingValue << " to App Id:" << appId;
                    retStatus = AFM_STATUS_FAILED;
                }
                else
                {
                    qInfo() << "Successfully sent request to change App Setting:" << settingName
                            << " with Value:" << settingValue << " to App Id:" << appId;
                }
            }
        }
    }

    return retStatus;
}


/**
 * @brief setOttAppsDiagInfo - sets OTT App Info required for App Diagnostics.
 * @param None.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status AFMView::setOttAppsDiagInfo()
{
    eAFM_Status retStatus = AFM_STATUS_FAILED; // Return Value of this API
    int ottAppCount = 0; //OTT App Count

    /* Get List of Pre-Integrated OTT Apps Name returned from AFMConfiguration */
    QList<int> ottAppIdList = m_afmConfigInfo.getXApps(AFM_APP_TYPE_PREINT_OTT_APP);

    /* Check if OTT App List is valid */
    if (false == ottAppIdList.isEmpty())
    {
        ottAppCount = ottAppIdList.size();

        /* Set OTT App Count required for App Diagnostics */
        retStatus = m_pDiagInterface->setOttAppCount(ottAppCount);

        if (AFM_STATUS_SUCCESS == retStatus)
        {
            qInfo() << "Successfully Set OTT App Count as " << ottAppCount;

            /* Get App Information required for Diagnostics from each of the Apps */
            foreach(const int &ottAppId, ottAppIdList)
            {
                Application *ottApp = m_pApps[ottAppId];

                /* Check if the OTT App is Valid */
                /* If it is not valid, continue for Other Apps */
                if (NULL == ottApp)
                {
                    qWarning() << "Invalid OTT App for Id:" << ottAppId;
                    retStatus = AFM_STATUS_FAILED;
                    break;
                }

                /* Prepare List of AppInfo Required */
                QList<int> appInfoRequestList = QList<int>();
                appInfoRequestList.append(AFM_APP_INFO_TYPE_NAME);
                appInfoRequestList.append(AFM_APP_INFO_TYPE_VERSION);
                appInfoRequestList.append(AFM_APP_INFO_TYPE_METAINFO);

                QMap<int, QVariant> appInfo = ottApp->getAppInfo(appInfoRequestList);

                /* Check if App Info is acquired properly */
                /* Only if App Information is valid append to the List */
                /* Right Now App Meta Info is not mandatory, so ignoring if its Empty */
                if ((true == appInfo.isEmpty()) || (false == appInfo.contains(AFM_APP_INFO_TYPE_NAME)) ||
                    (false == appInfo.contains(AFM_APP_INFO_TYPE_VERSION)) ||
                    (false == appInfo.contains(AFM_APP_INFO_TYPE_METAINFO)) ||
                    (true == appInfo[AFM_APP_INFO_TYPE_NAME].toString().isEmpty()) ||
                    (true == appInfo[AFM_APP_INFO_TYPE_VERSION].toString().isEmpty()))
                {
                    qWarning() << "Invalid OTT App Information received for Id:" << ottAppId;
                    retStatus = AFM_STATUS_FAILED;
                    break;
                }

                PreIntOttApplnInfo ottAppInfo(appInfo[AFM_APP_INFO_TYPE_NAME].toString(),
                                              appInfo[AFM_APP_INFO_TYPE_VERSION].toString(),
                                              appInfo[AFM_APP_INFO_TYPE_METAINFO].toString());

                qInfo() << "OTT App Info for App Id:" << ottAppId << " is Name:" << ottAppInfo.m_name
                        << " Version:" << ottAppInfo.m_version << " Metadata:" << ottAppInfo.m_metaInfo
                        << " suspend Support:" << ottAppInfo.m_suspendSupport;

                /* Set OTT App Info required for App Diagnostics for all the OTT Apps */
                retStatus = m_pDiagInterface->setOttAppInfo(ottAppId, ottAppInfo);

                if (AFM_STATUS_SUCCESS == retStatus)
                {
                    qInfo() << "Successfully Set OTT App Diag Info for " << ottAppInfo.m_name;
                }
                else
                {
                    qWarning() << "Failed to Set OTT App  Diag Info for " << ottAppInfo.m_name;
                    retStatus = AFM_STATUS_FAILED;
                    break;
                }
            }
        }
        else
        {
            qWarning() << "Failed to Set OTT App Count as " << ottAppCount;
            retStatus = AFM_STATUS_FAILED;
        }
    }
    else
    {
        qWarning() << "Empty OTT App List.";
        retStatus = AFM_STATUS_FAILED;
    }

    return retStatus;
}

/**
 * @brief handleAFMIntent() - handles default intent related to App Framework Mgr
 * @param intentData - Intent Data
 * @return None.
 */
void AFMView::handleAFMIntent(QString intentData)
{
    eAFM_Status status = AFM_STATUS_FAILED;   //Return Status of Called API
    qDebug() << "intentData:" << intentData;

    /* For AFM default intent, there is no intent defined to be processed.
       So ignoring the intent data */
    if (intentData.isEmpty())
    {
        qDebug() << "Null Intent Data";
    }

    /* if App Framework Manager was initialized, then AFM Intent has been handled successfully */
    /* No need to send response as it is triggered by AppSequencer Service during Bootup Sequence */
    if (AFM_INITIALIZED == m_initStatus)
    {
        /* Send Request to Suspend Apps on Bootup */
        tAFM_EventInfo suspendOnBootUpEvtInfo; //All the members are assigned one-by-one below
        suspendOnBootUpEvtInfo.m_eventId = AFM_EVENT_SUSPEND_APPS_ON_BOOTUP;
        suspendOnBootUpEvtInfo.m_eventPayload.m_dummyEventInfo = 0; // No Payload Needed

        status = m_pOsUtilInstance->msgQueueSend(m_afmTaskMsgQ,
                                                 &suspendOnBootUpEvtInfo,
                                                 sizeof(suspendOnBootUpEvtInfo),
                                                 AFM_MSGQ_PRIO_HIGH);
        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to request Boot to Suspend for the Apps.";
        }
        else
        {
            qInfo() << "Successfully requested to Suspend Apps on Bootup. AFM Intent has been handled.";
        }
    }
    /* If App Framework Manager Initialization has failed, then AFM Intent handling has failed */
    /* No need to send response as it is triggered by AppSequencer Service during Bootup Sequence */
    else
    {
        qWarning() << "AFM Initialization has failed. Failed to handle AFM Intent.";
    }

    return;
}


/**
 * @brief handleOTTAppIntent() - handles intents related to OTT App Launch
 * @param intentData - Intent Data
 * @param appId - App Id of OTT Application
 * @return None.
 */
void AFMView::handleOTTAppIntent(QString intentData, eAFM_AppId appId)
{
    eAFM_Status status = AFM_STATUS_FAILED;   //Return Status of Called API
    QString intentStatus = QString(); //Intent Status to be sent
    QString exitAction = QString(); //Intent exit Action to be sent
    bool isIntentHandled = false; //Intent Handle Status
    QJsonParseError jsonParseErr;
    jsonParseErr.error = QJsonParseError::NoError;
    QString launchParamArgs = ""; //Launch Parameter Arguments
    int launchParamArgLength = 0; //Length of the Launch Parameter
    eAFM_AppType appType = AFM_APP_TYPE_PREINT_OTT_APP; // Variable Holding App Type

    do
    {
        /* If App Framework Mgr is initialized, update response status as success */
        if (AFM_INITIALIZED != m_initStatus)
        {
            /* Update response status as Failed & error code as AFM is un-initialized */
            intentStatus = AFM_INTENT_STATUS_JSON_VALUE_FAILED;
            exitAction = AFM_INTENT_EXIT_ACTION_JSON_VALUE_AFM_UNINIT;
            qWarning() << "App Framework Mgr UnInitialized";
            break;
        }

        /* Validate Pre-Integrated OTT Application Id */
        bool isAppIdValid = isValidAppId(appType, appId);
        if (false == isAppIdValid)
        {
            /* Update response status as Failed & error code as Invalid Intent Data */
            intentStatus = AFM_INTENT_STATUS_JSON_VALUE_FAILED;
            exitAction = AFM_INTENT_STATUS_JSON_VALUE_INVALID_INTENT;
            qWarning() << "Invalid Ott App Id:" << appId;
            break;
        }

        /* Validate if Intent data is Empty */
        if(intentData.isEmpty())
        {
            /* Update response status as Failed & error code as Invalid Intent Data */
            intentStatus = AFM_INTENT_STATUS_JSON_VALUE_FAILED;
            exitAction = AFM_INTENT_STATUS_JSON_VALUE_INVALID_INTENT;
            qWarning() << "Intent Data:is Empty";
            break;
        }

        qInfo() << "intentData = " << intentData;

        Application *ottApp = m_pApps[appId];
        /* Check if the OTT App is Valid */
        if (NULL == ottApp)
        {
            /* Update response status as Failed & error code as Invalid Intent Data */
            intentStatus = AFM_INTENT_STATUS_JSON_VALUE_FAILED;
            exitAction = AFM_INTENT_STATUS_JSON_VALUE_INVALID_INTENT;
            qWarning() << "Intent Data: Failed to get OTT Application Instance";
            break;
        }

        bool formatLaunchArg = ottApp->isFormatLaunchArgRequired();
        qWarning() << "handleOTTAppIntent :formatLaunchArg : " << formatLaunchArg;

        /* Parse the Intent data */
        QJsonDocument jsonDocIntentData = QJsonDocument::fromJson(intentData.toUtf8(), &jsonParseErr);
        if ((QJsonParseError::NoError != jsonParseErr.error) ||
            (true == jsonDocIntentData.isNull()) ||
            (false == jsonDocIntentData.isObject()))
        {
            /* Update response status as Failed & error code as Invalid Intent Data */
            intentStatus = AFM_INTENT_STATUS_JSON_VALUE_FAILED;
            exitAction = AFM_INTENT_STATUS_JSON_VALUE_INVALID_INTENT;
            qWarning() << "Intent Data: Json Parse Error:" << jsonParseErr.error;
            break;
        }

        /* Check if Intent data is of Json Object Format */
        QJsonObject jsonObjIntentData = jsonDocIntentData.object();
        if (true == jsonObjIntentData.isEmpty())
        {
            /* Update response status as Failed & error code as Invalid Intent Data */
            intentStatus = AFM_INTENT_STATUS_JSON_VALUE_FAILED;
            exitAction = AFM_INTENT_STATUS_JSON_VALUE_INVALID_INTENT;
            qWarning() << "Intent Data: Json Parse Error:" << jsonParseErr.error;
            break;
        }

        if(formatLaunchArg == false)
        {
#ifdef FEATURE_ANALYTICS_LOGGER
            /* Removing IVPA Object & launchSource for metro APP */
            QJsonObject jsonObjLaunchArgs = jsonObjIntentData;

            if (jsonObjLaunchArgs.contains(AFM_ANALYTICS_IVPA))
            {
                jsonObjLaunchArgs.remove(AFM_ANALYTICS_IVPA);
            }
            if (jsonObjLaunchArgs.contains(AFM_LAUNCH_PARAM_LAUNCH_SOURCE_JSON_HEADER))
            {
                jsonObjLaunchArgs.remove(AFM_LAUNCH_PARAM_LAUNCH_SOURCE_JSON_HEADER);
            }

            QJsonDocument launchArgs(jsonObjLaunchArgs);
            intentData = QString(launchArgs.toJson(QJsonDocument::Compact));
#endif /* FEATURE_ANALYTICS_LOGGER */

            launchParamArgs = intentData;
        }
        else
        {
            /* First get Launch Param Instance based on OTT App Id */
            LaunchParameter* launchParam = LaunchParameter::createLaunchParameter(appId);
            if (NULL == launchParam)
            {
                /* Update response status as Failed & error code as Invalid Intent Data */
                intentStatus = AFM_INTENT_STATUS_JSON_VALUE_FAILED;
                exitAction = AFM_INTENT_STATUS_JSON_VALUE_INVALID_INTENT;
                qWarning() << "Intent Data: Failed to Create Launch Param";
                break;
            }

            bool isDialSupported = ottApp->isDialSupported();
            QMap <QString, QString> launchSrcValMaps = ottApp->getLaunchSrcValueMapList();

            status = launchParam->buildFormattedLaunchArgs(jsonObjIntentData, isDialSupported,
                                                       launchSrcValMaps, launchParamArgs);
            if (AFM_STATUS_SUCCESS != status)
            {
                /* Update response status as Failed & error code as Invalid Intent Data */
                intentStatus = AFM_INTENT_STATUS_JSON_VALUE_FAILED;
                exitAction = AFM_INTENT_STATUS_JSON_VALUE_INVALID_INTENT;
                /* Cleanup Launch Param Instance */
                delete launchParam;
                qWarning() << "Intent Data: Failed to build Formatted Launch Parameters";
                break;
            }
            /* Cleanup Launch Param Instance */
            delete launchParam;
        }
#ifdef FEATURE_ANALYTICS_LOGGER
        /* Storing Application info for IVPA */
        if (AFM_STATUS_FAILED == ottApp->setAppIVPAInfo(jsonObjIntentData))
        {
            qWarning() << "Parsing of IVPA Info is failed";
        }
#endif /* FEATURE_ANALYTICS_LOGGER */
        qInfo() << "Launch Parameters: " << launchParamArgs;

        /* Right Now Launch Param Requirements for all OTT Apps are not known.
           So ignore if Launch Param is Empty */
        if (launchParamArgs.isEmpty())
        {
            qInfo() << "Launch Param is Empty";
        }

        /* Get the length of Launch Parameter */
        launchParamArgLength = launchParamArgs.length() + 1; //Adding 1 for Null Character

        qInfo() << "Launch Param Length:" << launchParamArgLength << " Max Launch Param Size:"
                << AFM_MAX_APP_LAUNCH_PARAM_SIZE;

        if (launchParamArgLength > AFM_MAX_APP_LAUNCH_PARAM_SIZE)
        {
            /* Update response status as Failed & error code as Invalid Intent Data */
            intentStatus = AFM_INTENT_STATUS_JSON_VALUE_FAILED;
            exitAction = AFM_INTENT_STATUS_JSON_VALUE_INVALID_INTENT;
            qWarning() << "Can't Launch App:" << appId << ". Launch Param Length exceeds size limit:"
                       << AFM_MAX_APP_LAUNCH_PARAM_SIZE;
            break;
        }

        /* Send Request to launch OTT App */
        tAFM_EventInfo launchEvtInfo; //All the members are assigned one-by-one below
        launchEvtInfo.m_eventId = AFM_EVENT_START_APP;
        launchEvtInfo.m_eventPayload.m_appStartEventData.m_appId = appId;
        launchEvtInfo.m_eventPayload.m_appStartEventData.m_requestType = AFM_REQUEST_TYPE_INTENT;

        /* Copy String as per the length of the Launch Parameter */
        strncpy(launchEvtInfo.m_eventPayload.m_appStartEventData.m_launchParam,
                launchParamArgs.toUtf8(), launchParamArgLength);
        launchEvtInfo.m_eventPayload.m_appStartEventData.m_launchParam[launchParamArgLength - 1] = '\0';


        qPerformanceDebug("Launch request AppName:%s launchParamArgs:%s",
               ottApp->getAppName().toUtf8().constData(),launchParamArgs.toUtf8().constData());

        status = m_pOsUtilInstance->msgQueueSend(m_afmTaskMsgQ,
                                                    &launchEvtInfo,
                                                    sizeof(launchEvtInfo),
                                                    AFM_MSGQ_PRIO_HIGH);
        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to request OTT App Launch";
            /* Update response status as Failed & error code as Launch App Failed */
            intentStatus = AFM_INTENT_STATUS_JSON_VALUE_FAILED;
            exitAction = AFM_INTENT_EXIT_ACTION_JSON_VALUE_PIOTT_APP_LAUNCH_FAIL;
            break;
        }

        qInfo() << "Successfully requested to start OTT App";
        isIntentHandled = true;
    } while(0);

    /* On Failure to handle Intent, Send Response */
    if (false == isIntentHandled)
    {
        /* Form & Send Intent Result */
        status = sendIntentResult(intentStatus, exitAction, isIntentHandled, appId);
        if (AFM_STATUS_SUCCESS == status)
        {
            qInfo() << "Successfully Sent Intent Response";
        }
        else
        {
            qInfo() << "Failed to Send Intent Response";
        }
    }

    return;
}

#ifdef ENABLE_AVS
/**
 * @brief notifyAppFocusChangeToVc - Notify the change in focus to VC server
 * @param appName - Name of the application for which the focus changed
 * @param focus - If app got focus or lost focus
 * @return None.
 */
void AFMView::notifyAppFocusChangeToVc(QString appName, int focus)
{
    if (NULL != m_pAFMVCDBusClient)
    {
        m_pAFMVCDBusClient->setAppFocusToVC(appName, focus);
    }
    else
    {
        qWarning() << "VC DBUS client is not created";
    }
}
#endif

#ifdef FEATURE_ANALYTICS_LOGGER
/**
 * @brief getIVPAExitReason - Get Exit Reason String for IVPA.
 * @param exitReason - Exit Reason for Application.
 * @return Exit Reason String for IVPA.
 */
QString AFMView::getIVPAExitReason(eAFM_ExitReason exitReason)
{
    QString appExitReason;

    switch(exitReason)
    {
        /* Empty string for AFM_APP_EXIT_REASON_RESERVED */
        case AFM_APP_EXIT_REASON_RESERVED:
            appExitReason = AFM_ANALYTICS_RESERVED;
        break;
        case AFM_APP_EXIT_REASON_USER_KILL:
            appExitReason = AFM_ANALYTICS_USER_KILL;
        break;
        case AFM_APP_EXIT_REASON_USER_NAV:
            appExitReason = AFM_ANALYTICS_USER_NAV;
        break;
        case AFM_APP_EXIT_REASON_DIAL_STOP:
            appExitReason = AFM_ANALYTICS_DIAL_STOP;
        break;
        case AFM_APP_EXIT_REASON_LOW_RESOURCE:
            appExitReason = AFM_ANALYTICS_LOW_MEMORY;
        break;
        case AFM_APP_EXIT_REASON_LOW_POWER_STANDBY:
            appExitReason = AFM_ANALYTICS_LOW_POWER_STANDBY;
        break;
        case AFM_APP_EXIT_REASON_SCREENSAVER:
            appExitReason = AFM_ANALYTICS_SCREENSAVER;
        break;
        case AFM_APP_EXIT_REASON_SHUTDOWN:
            appExitReason = AFM_ANALYTICS_SHUTDOWN;
        break;
        case AFM_APP_EXIT_REASON_CRITICAL_SYSTEM_EXIT:
            appExitReason = AFM_ANALYTICS_CA_ERROR;
        break;
        case AFM_APP_EXIT_REASON_EX_SOFTWARE:
            appExitReason = AFM_ANALYTICS_SOFTWARE_ERROR;
        break;
        case AFM_APP_EXIT_REASON_EX_TEMPFAIL:
            appExitReason = AFM_ANALYTICS_INTERNAL_ERROR;
        break;
        case AFM_APP_EXIT_REASON_UNKNOWN_EXIT:
            appExitReason = AFM_ANALYTICS_APP_CRASHED;
        break;
        case AFM_APP_EXIT_REASON_VOICE_ASSISTANCE_REQUEST:
            appExitReason = AFM_ANALYTICS_VOICE_ASSISTANCE_REQUEST;
        break;

        default:
            appExitReason = AFM_ANALYTICS_UNKNOWN_EXIT;
   }
   return appExitReason;
}
#endif /* FEATURE_ANALYTICS_LOGGER */

/**
 * @brief sendIntentResult - Sends Intent Result back to CMAF.
 * @param intentStatus - Status of Intent to be sent.
 * @param exitAction - Exit Action of Intent to be sent.
 * @param isIntentPassed - Flag indicates intent is passed or failed.
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
 */
eAFM_Status AFMView::sendIntentResult(QString intentStatus,
                                            QString exitAction,
                                            bool isIntentPassed,
                                            eAFM_AppId launchAppId)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;   //Return Status of the API
    eAFM_Status status = AFM_STATUS_FAILED;   //Return Status of Called API

    do
    {
        Intent afmIntent = getIntent(); //App Framework Mgr Intent
        QString intentAction = QString();

        /* Check if AFM Intent is Valid */
        if (false == afmIntent.isValid())
        {
            qWarning() << "Invalid App Framework Mgr Intent.";
            break;
        }
        qInfo() << "Valid Intent..., launchAppId = " << launchAppId;
        /* Form Intent Result */
        /* Step1: Set Intent Status & Exit Action of Intent */
        IntentResponse afmIntentResp = IntentResponse(intentStatus, exitAction);

        qInfo() << "Successfully set Intent Status:" << intentStatus
                << " Exit Action:" << exitAction;

        intentAction = getIntentActionOfApp(launchAppId);
        status = afmIntentResp.setIntentAction(intentAction);
        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to Set Intent Action: " << intentAction;
            break;
        }

        /* Step2: Post Intent Result */
        status = afmIntentResp.sendResponse(afmIntent, isIntentPassed);

        if (AFM_STATUS_SUCCESS != status)
        {
            qInfo() << "Failed to Post Intent Response";
            break;
        }
        else
        {
            qInfo() << "Successfully Posted Intent Response";
        }

        retStatus = AFM_STATUS_SUCCESS;
    } while(0);

#ifdef FEATURE_ANALYTICS_LOGGER
    QString failReason = exitAction;
    if (AFM_INTENT_EXIT_ACTION_JSON_VALUE_PIOTT_APP_LAUNCH_FAIL == exitAction && \
        AFM_INTENT_STATUS_JSON_VALUE_FAILED == intentStatus)
    {
        failReason = AFM_ANALYTICS_REQUEST_FAIL;
    }
    logAppIVPAInfo(getApp(launchAppId), AFM_ANALYTICS_EVENT_LAUNCH, \
                         failReason, AFM_ANALYTICS_LAUNCH_FAILURE);
#endif /* FEATURE_ANALYTICS_LOGGER */

    return retStatus;
}


/**
 * @brief sendIntentResult - Sends Intent Result back to CMAF.
 * @param exitReason - App Exit Reason.
 * @param isIntentPassed - Flag indicates intent is passed or failed.
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
 */
eAFM_Status AFMView::sendIntentResult(eAFM_ExitReason exitReason, bool isIntentPassed)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;   //Return Status of the API
    eAFM_Status status = AFM_STATUS_FAILED;   //Return Status of Called API
    QString intentStatus = QString(); //Intent Status to be sent
    QString exitAction = QString(); //Exit Action of Intent to be sent
    int exitKeyNumber = -1; //Key Index in case action is triggered by Keys 0-9

    do
    {
        Intent afmIntent = getIntent(); //App Framework Mgr Intent
        IntentResponse afmIntentResp = IntentResponse(); //Intent Response to be sent
        QString intentAction = QString();

        /* Check if AFM Intent is Valid */
        if (false == afmIntent.isValid())
        {
            qWarning() << "Invalid App Framework Mgr Intent.";
            break;
        }

        qInfo() << "Valid Intent..";

        /* Form Intent Result */
        /* Step1: Form Intent Status */
        if (true == isIntentPassed)
        {
            intentStatus = QString(AFM_INTENT_STATUS_JSON_VALUE_SUCCESS);
        }
        else
        {
            intentStatus = QString(AFM_INTENT_STATUS_JSON_VALUE_FAILED);
        }

        qInfo() << "Intent Status:" << intentStatus;

        status = afmIntentResp.setIntentStatus(intentStatus);
        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to Set Intent Status: " << intentStatus;
            break;
        }

        /* Step2: Form Exit Action for the Intent */
        exitAction = afmIntentResp.getMatchingExitAction(exitReason);

        if (true == exitAction.isEmpty())
        {
            qWarning() << "Can't Send Intent Response. Invalid Exit Reason:" << exitReason;
            break;
        }

        /* Check if the Exit is triggered due to User Navigation */
        /* If its due to Key Action, then update exit Action with Key Action */
        if (AFM_APP_EXIT_REASON_USER_NAV == exitReason)
        {
            /* Get Key Action for the Last Sent Key Id */
            QString keyAction = m_afmConfigInfo.getListOfKeyActionMap().value(m_lastKeySent);

            /* If Key Action is valid, then update exitAction with keyAction */
            if (false == keyAction.isEmpty())
            {
                exitAction = keyAction;

                /* In case, exit Action is due to NUMBER_KEY, then update number as well */
                if(0 == QString::compare(exitAction, AFM_INTENT_EXIT_ACTION_JSON_VALUE_NUMBER_KEY,
                                         Qt::CaseSensitive))
                {
                    status = getIndexOfNumberKey(m_lastKeySent, exitKeyNumber);
                    if (AFM_STATUS_FAILED == status)
                    {
                        qWarning() << "Failed to get Index of Number Key:" << m_lastKeySent;
                        break;
                    }

                    status = afmIntentResp.setExitActionDetails(exitKeyNumber);
                    if (AFM_STATUS_FAILED == status)
                    {
                        qWarning() << "Failed to set the action details Number Key:" << exitKeyNumber;
                        break;
                    }

                    qInfo() << "Successfully formed Intent Exit Action Details."
                            << " Exit KeyNumber:" << exitKeyNumber;
                }
            }
            /* Reset the last Sent Key Id */
            m_lastKeySent = 0;
        }
        /* Check if the Exit is triggered due to Critical System Status Notification */
        /* If so, then update exit Action with Notification Exit Action */
        else if (AFM_APP_EXIT_REASON_CRITICAL_SYSTEM_EXIT == exitReason)
        {
            SettingsAndSystemStatusUtils settingNSysStatusUtil = SettingsAndSystemStatusUtils();
            /* Get Exit Action for the given System Status */
            QString sysStatusExitAction
                    = settingNSysStatusUtil.getMatchingSysStatusExitAction(m_exitSysStatusInfo);

            /* If System Status Exit Action is valid, then update exitAction with it */
            if (false == sysStatusExitAction.isEmpty())
            {
                exitAction = sysStatusExitAction;
            }

            /* Reset the Exit System Status Info */
            m_exitSysStatusInfo.clear();
        }
        else if (AFM_APP_EXIT_REASON_VOICE_ASSISTANCE_REQUEST == exitReason)
        {
            status = afmIntentResp.setExitActionDetails(m_VCExitEventInfo);
            if (AFM_STATUS_FAILED == status)
            {
                qWarning() << "Failed to set the action info for VC event:" << m_VCExitEventInfo;
                break;
            }
            qInfo() << "Successfully formed Intent Exit Action Details."
                    << " VC Exit Event Info:" << m_VCExitEventInfo;
            m_VCExitEventInfo.clear();
        }

        status = afmIntentResp.setExitAction(exitAction);
        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to Set Intent Exit Action." << " ExitAction:" << exitAction;
            break;
        }

        /* Reset the Exit Reason */
        m_primaryAppExitReason = AFM_APP_EXIT_REASON_MAX;

        intentAction = getIntentActionOfApp(m_recentPrimaryLaunchAppId);
        status = afmIntentResp.setIntentAction(intentAction);
        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to Set Intent Action: " << intentAction;
            break;
        }
        m_recentPrimaryLaunchAppId = AFM_APP_ID_INVALID;

        /* Step3: Post Intent Result */
        status = afmIntentResp.sendResponse(afmIntent, isIntentPassed);

        if (AFM_STATUS_SUCCESS == status)
        {
            qInfo() << "Successfully Posted Intent Response";
        }
        else
        {
            qInfo() << "Failed to Post Intent Response";
        }

        retStatus = AFM_STATUS_SUCCESS;
    } while(0);

    return retStatus;
}


/**
 * @brief getApp() - returns Application having requested App Id
 * @param appId - Id of the Application
 * @return - On Success returns Application having requested App Id or NULL on failure.
 */
Application* AFMView::getApp(int appId)
{
    Application *pApplication = NULL;
    if ((AFM_APP_ID_INVALID < appId) && (AFM_APP_ID_MAX > appId))
    {
        pApplication = m_pApps[appId];
    }
    return pApplication;
}


/**
 * @brief getSupportedKeys() - returns List of Supported Keys
 * @param None
 * @return - On Success returns List of Supported Keys.
 */
QMap<uint32_t, uint32_t> AFMView::getSupportedKeys()
{
    return m_afmConfigInfo.getSupportedKeys();
}


/**
 * @brief getSysHotKeys() - returns List of System Hot Keys
 * @param None
 * @return - On Success returns List of System Hot Keys.
 */
QList<uint32_t> AFMView::getSysHotKeys()
{
    return m_afmConfigInfo.getSysHotKeys();
}

/**
 * @brief getMaxNumOfOttXAppsAlive() - returns Max Num of OTT XApps for Alive.
 * @param None
 * @return - On Success returns Max Num of OTT XApps for Alive.
 */
uint32_t AFMView::getMaxNumOfOttXAppsAlive()
{
    return m_afmConfigInfo.getMaxNumOfOttXAppsAlive();
}


/**
 * @brief getSupportedSysSettings() - returns List of Supported System Settings
 * @param None
 * @return - On Success returns List of Supported System Settings.
 */
QStringList AFMView::getSupportedSysSettings()
{
    return m_afmConfigInfo.getSupportedSysSettings();
}


/**
 * @brief getListOfSystemStatusToExit - provides List of System Status for which
 *                                      Primary Apps should Exit.
 * @param None.
 * @return List of System Status for which Primary OTT Apps should Exit on Success
 *         and Empty List on Failure.
 */
QMap<int, QString> AFMView::getListOfSystemStatusToExit()
{
    return m_afmConfigInfo.getListOfSystemStatusToExit();
}


/**
 * @brief getListOfAppsInState - provides List of Apps based on Application Sub Type and requested States.
 * @param appSubType - Sub Type of App .
 * @param appStates -  App State/s.
 * @return List of App in Requested States on Success and Empty List on failure.
 */
QList<int> AFMView::getListOfAppsInState(int appSubType,QList<eAFM_AppState>inputAppStates)
{
    int appId = AFM_APP_ID_INVALID; //Index of Apps
    QList<int> listofApps = QList<int>();  //Return Value containing List of requested states of Apps
    eAFM_AppState appState = AFM_APP_STATE_NOT_RUNNING; //App State
    int subTypeofApp = AFM_APP_SUB_TYPE_BACKGROUND; //Sub Type of App

    qInfo() << "Application Sub Type:" << appSubType;

    for (appId = 0; appId < AFM_APP_ID_MAX; appId++)
    {
        if (NULL == m_pApps[appId])
        {
            listofApps.clear();
            qWarning() << "Invalid App Found in Index:" << appId;
        }
        else
        {
            appState = m_pApps[appId]->getAppState();
            if (true == inputAppStates.contains(appState))
            {
                subTypeofApp = m_pApps[appId]->getAppSubType();

                /* Only if the Sub Type matches add to the list */
                if (appSubType & subTypeofApp)
                {
                    listofApps.append(appId);
                }
            }
        }
    }

    qInfo() << "No of Apps for the requested states are :" << listofApps.size();
    return listofApps;
}


/**
 * @brief isAppStateChangeReqAlreadyExists - Checks if the given App State Change Request Already exists.
 * @param appStateChangeInfo - App State Change Info.
 * @return true if given App State Change Request already exists and false otherwise.
 */
bool AFMView::isAppStateChangeReqAlreadyExists(tAFM_AppStateInfo appStateChangeInfo)
{
    bool appStateChgFound = false;

    qInfo() << "No of Pending App State Change Requests:" << m_appStateChangePendList.size();

    for (int appStateChgIdx = 0; appStateChgIdx < m_appStateChangePendList.size(); appStateChgIdx++)
    {
        tAFM_AppStateChangeInfo sAppStateChangePendInfo = m_appStateChangePendList[appStateChgIdx];
        if (appStateChangeInfo == sAppStateChangePendInfo.m_appStateInfo)
        {
            appStateChgFound = true;
            break;
        }
    }

    return appStateChgFound;
}


/**
 * @brief getIndexOfSupportedSystemSetting - Gets Index of the setting if it is found in the master supported setting List.
 * @param settingName - Name of the System Setting.
 * @return Index if it is a setting is found in master supported setting List, else false -1.
 */
int AFMView::getIndexOfSupportedSystemSetting(QString settingName)
{
    int sysSettingIndex = -1;    //Return Variable of this API
    int sysSettingListSize = m_sysSettingsInfoList.size();

    qInfo() << "No of Settings Supported:" << sysSettingListSize;

    /* Check if given setting is found in master supported setting List */
    if (false == settingName.isEmpty())
    {
        for (int index = 0; index < sysSettingListSize; index++)
        {
            const tAFM_SystemSettingInfo &systemSettingInfo = m_sysSettingsInfoList.at(index);
            if (0 == QString::compare(systemSettingInfo.m_settingName, settingName, Qt::CaseSensitive))
            {
                qInfo() << "Found the System Setting @" << index;
                sysSettingIndex = index;
                break;
            }
        }
    }
    else
    {
        qDebug() << "Invalid Setting:" << settingName;
    }

    return sysSettingIndex;
}

/**
 * @brief processAppSupportedKey - sends key to Application for processing.
 * @param pApp - app instance.
 * @param hdiKeyId - hdi key id.
 * @param keyState - key state like AFM_KEY_DOWN/AFM_KEY_UP
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
 */
eAFM_Status AFMView::processAppSupportedKey(Application *pApp,
                                                    uint32_t hdiKeyId,
                                                    eAFM_KeyState keyState)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;   //Return Status of this API

    if (pApp != NULL)
    {
        QMap<uint32_t, uint32_t> sysKeys = getSupportedKeys();

        /* Check if CDI key Mapping is available for given HDI Key */
        if (true == sysKeys.contains(hdiKeyId))
        {
            uint32_t cdiKeyId = sysKeys.value(hdiKeyId);
            /*Send key to the App*/
            retStatus = pApp->processKey(cdiKeyId, keyState);
            /* Check if Send key Request Fails */
            if (AFM_STATUS_SUCCESS != retStatus)
            {
                qWarning() << "Ignoring Key:" << hex << hdiKeyId
                            << "Cannot Send Process Key Request";
            }
            else
            {
                qInfo() << "Sent Process Key Request for Key:"
                        << hex << hdiKeyId ;
            }
        }
        else
        {
            qWarning() << "Ignoring Key:" << hex << hdiKeyId
                       << " as no CDI Key Mapping is found";
        }
    }
    else
    {
        qWarning() << "Ignoring Key:" << hex << hdiKeyId
                    <<"pApp = NULL";
    }

    return retStatus;
}

/**
 * @brief isDependentAppSupportedKey - check and get dependent app
 *                                      for the given key
 * @param *pPrimaryApp - Pre integrated primary App instance.
 * @param hdiKeyId - input key.
 * @param **pDependentApp - output is Dependent App that supports
 *                          given key.
 * @return true Success & false on Failure.
 */
bool AFMView::isDependentAppSupportedKey(Application *pPrimaryApp,
                                                uint32_t hdiKeyId,
                                                Application **pDependentApp)
{
    bool retStatus = false;

    if(pPrimaryApp != NULL && pDependentApp != NULL)
    {
        QList <int> depAppIds = pPrimaryApp->getDependentAppIdList();

        if (false == depAppIds.isEmpty())
        {
            for (int index = 0; index < depAppIds.size(); index++)
            {
                int appId = depAppIds.at(index);
                Application *pApp = getApp(appId);
                /* Check if Valid Dependent Application Instance */
                if (NULL != pApp)
                {
                    /*for debugging*/
                    eAFM_AppState appCurrState = pApp->getAppState(); /*App's Current State*/
                    QString appName = pApp->getAppName();
                    qInfo()  << "Dependent App Name:" << appName << " State:" << appCurrState;
                    if(appCurrState == AFM_APP_STATE_RUNNING &&
                        pApp->isAppSupportedKey(hdiKeyId))
                    {
                        qInfo() << "found Dependent Application";
                        retStatus = true;
                        *pDependentApp = pApp;
                        break;
                    }
                }
                else
                {
                    qWarning() << "dependent app is NULL,  at index " << index;
                }
            }
        }
        else
        {
            qWarning() << "Ignoring Key:" << hex << hdiKeyId
                << " depAppIds is empty";
        }
    }
    else
    {
        qWarning() << "Ignoring Key:" << hex << hdiKeyId
            << " Invalid input param (NULL)";
    }

    return retStatus;
}

/**
 * @brief isAppProvisionSupport() - returns Whether Provision Supported or not.
 * @param None
 * @return - a bool whether App provision support is enabled or not.
 */
bool AFMView::isAppProvisionSupport(void)
{
    return m_afmConfigInfo.isAppProvisionSupport();
}

/**
 * @brief isAppLaunchAllowed() - API to check whether App Launch is Allowed in both
 *                               Normal & Boot on Suspend Scenarios.
 * @param appName - Name of the application to launch.
 * @param launchFailureReason - Launch failure reason.
 * @param isBootOnSuspendLaunch - bool value of boot on suspend launch and normal launch.
 * @return true for Launch allowed  & false for Launch not allowed
 */
bool AFMView::isAppLaunchAllowed(QString appName, int &launchFailureReason, bool isBootOnSuspendLaunch)
{
    bool retLaunchStatus = false; // Variable holding launch is allowed or not
    eAFM_AppId appId = AFM_APP_ID_INVALID;// Variable Holding App ID

    do
    {
        /* check AFM RPC Client Instance is NULL */
        if (NULL == m_pRPCClient)
        {
            qWarning() << "ERR: AFM RPC Client Instance is NULL";
            break;
        }

        /* Validate Pre-Integrated OTT APP NAME */
        appId = (eAFM_AppId)getMatchingAppId(appName);
        if (AFM_APP_ID_INVALID == appId)
        {
            qWarning() << "ERR: AppNAME is INVALID";
            break;
        }

        /* Checking Launch allowed status */
        retLaunchStatus = m_pRPCClient->isAppLaunchAllowed(appName,launchFailureReason,isBootOnSuspendLaunch);
        if (true != retLaunchStatus)
        {
            qWarning() << "App Launch is Not Allowed for AppName: " << appName
                       << " due to Failure Reason: " << launchFailureReason;
            break;
        }
        qInfo() << "App Launch is Allowed for AppName: " << appName;
    } while(0);
    return retLaunchStatus;
}

/**
 * @brief verifyPin()   - request to verify pin
 * @param pin           - pin to validate.
 * @param respStatus    - validation status in string.
 * @param errMessage    - error string if respStatus is not OK
 */
eAFM_Status AFMView::verifyPin(QString pin, QString &respStatus, QString &errMessage)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;

    /* check AFM RPC Client Instance is NULL */
    if (NULL == m_pRPCClient)
    {
        qWarning() << "ERR: AFM RPC Client Instance is NULL";
    }
    else
    {
        retStatus = m_pRPCClient->verifyPin(pin, respStatus, errMessage);
        qInfo() << "verifyPin returned status:" << retStatus;
    }

    return retStatus;
}

/**
 * @brief getProvisionStatus() - Gets the current provision status from core
 * @param ottAppName - Name of the OTT App.
 * @return QString : Provision status string
 * @return QString : Provision error code string
 */
eAFM_Status AFMView::getProvisionStatus(QString ottAppName, QString &provStatus, QString &provErrorCode)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;

    /* check AFM RPC Client Instance is NULL */
    if (NULL == m_pRPCClient)
    {
        qWarning() << "ERR: AFM RPC Client Instance is NULL";
    }
    else
    {
        retStatus = m_pRPCClient->getProvisionStatus(ottAppName, provStatus, provErrorCode);
        qInfo() << "getProvisionStatus returned status:" << retStatus << "prov status :"<<provStatus<< " provErrorCode :"<<provErrorCode;
    }

    return retStatus;

}

} // namespace cmaf_appframeworkmgr

