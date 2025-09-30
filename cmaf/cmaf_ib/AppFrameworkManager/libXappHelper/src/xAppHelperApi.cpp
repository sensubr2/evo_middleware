/*
 * Copyright (c) Synamedia Limited 2021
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
 * ============================
 * xAppHelperApi.cpp
 * ============================
 * @brief  This class is a singleton class responsible for init, terminate, launch, get App state, process keys,
 * reset third party pre-integrated apps.
 */

#include <stdbool.h>
#include <pthread.h>
#include <errno.h>
#include <time.h>
#include <semaphore.h>
#include "xAppHelperDebug.h"
#include "xAppHelperThread.h"
#include "NABDBusClient.h"
#include "xAppHelper.h"
#include "xAppHelperApi.h"

/*
 ******************************************************************************
 * List of Static and Global Variables
 ******************************************************************************
 */
sem_t                   fpxAppHelperSem;
pthread_t               xAppDBusProxyTaskInfo; //task id
bool                    fxAppNABInitStatus = false;

/*
 ******************************************************************************
 * Extern function and variable
 ******************************************************************************
 */

/**
  * @brief NABDBusClientThread       Internal Task of XAPPHELPER module.
  *                                  Interacts with application managers & DBus.
  *                                  Receives commands and Notifies to Apps,
  *                                  Receives App Keys, settings & Sends to Apps,
  * @param param - None
  * @return NULL.
  */
  extern void* NABDBusClientThread(void* param);

/*
 **************************************************************************
   Function Definitions
 **************************************************************************
 */

/**
 * @brief xapp_initialize       initializes XAppHelper and create thread for DBus communication.
 * @param priority              priority value for DBUS communication thread.
 * @return XAPPHELPER_STATUS_SUCCESS  on Success & XAPPHELPER_STATUS_FAILED  on failure.
 */
int32_t xapp_initialize(const int priority)
{
    bool                    isxAppInitialized       = false;
    XAPP_HELPER_API_STATUS  retStatus               = XAPPHELPER_STATUS_FAILED;
    XAPP_HELPER_API_STATUS  apiStatus               = XAPPHELPER_STATUS_FAILED;
    xAppHelper*             pxAppHelperInst         = NULL;

    XAPPHELPER_LOG_INFO(" Entry isxAppInitialized %d",isxAppInitialized);
    do
    {
        pxAppHelperInst = xAppHelper::getInstance();
        if (NULL== pxAppHelperInst)
        {
            XAPPHELPER_LOG_ERROR("Failed to Create xAppHelper Instance");
            break;
        }

        isxAppInitialized = pxAppHelperInst->isxAppHelperInitialised();
        if (isxAppInitialized)
        {
            XAPPHELPER_LOG_ERROR("xAppHelper is already initialized %d ",isxAppInitialized);
            break;
        }

        if(sem_init(&fpxAppHelperSem, 0, 0) < 0)
        {
            XAPPHELPER_LOG_ERROR("sem_init failed, errno: %d",errno);
            break;
        }

        /* Create DBUS Client Task */
        apiStatus = xapp_helperThreadCreate ( priority,
                                                XAPPHELPER_DBUS_PROXY_TASK_NAME,
                                                NABDBusClientThread,
                                                (void *)&priority,
                                                &xAppDBusProxyTaskInfo);

        if (XAPPHELPER_STATUS_SUCCESS != apiStatus)
        {
            XAPPHELPER_LOG_ERROR("Failed to Create NAB DBus Client Thread");
            break;
        }

        if (sem_wait(&fpxAppHelperSem) != 0)
        {
            XAPPHELPER_LOG_ERROR("xapp_initialize() Failed to wait on sempahore from NABDBusClient Thread. Errno[%d]",
                                 errno);
            break;
        }

        if (true == fxAppNABInitStatus)
        {
            XAPPHELPER_LOG_INFO("Successfully Initalized xAppHelper.");
            pxAppHelperInst->setxAppHelperInitialised(true);
            retStatus = XAPPHELPER_STATUS_SUCCESS;
        }
    }while(false);

    if (retStatus != XAPPHELPER_STATUS_SUCCESS)
    {
        XAPPHELPER_LOG_ERROR("Failed to Initialize xAppHelper");
        xapp_terminate();
    }
    return retStatus;
}

/**
 * @brief xapp_terminate       terminate XAppHelper instance and Destroy DBus communication thread .
 * @param None
 * @return XAPPHELPER_STATUS_SUCCESS  on Success & XAPPHELPER_STATUS_FAILED  on failure.
 */
int32_t xapp_terminate(void)
{
    XAPP_HELPER_API_STATUS  retStatus               = XAPPHELPER_STATUS_FAILED;
    XAPP_HELPER_API_STATUS  apiStatus               = XAPPHELPER_STATUS_FAILED;
    xAppHelper*             pxAppHelperInst         = NULL;
    NABDBusClient*          m_pDbusclinetInstance   = NULL;

    do
    {
        pxAppHelperInst = xAppHelper::getInstance();
        if (NULL== pxAppHelperInst)
        {
            XAPPHELPER_LOG_ERROR("Failed to Create xAppHelper Instance");
            break;
        }
        pxAppHelperInst->setxAppHelperInitialised(false);
        if(sem_destroy(&fpxAppHelperSem) < 0)
        {
            XAPPHELPER_LOG_ERROR(" semaphore destroy failed, errno:%d",errno);
        }
        m_pDbusclinetInstance = NABDBusClient::getNABDBusClientInstance();
        if (NULL != m_pDbusclinetInstance)
        {
            apiStatus = m_pDbusclinetInstance->terminate();
            if(XAPPHELPER_STATUS_SUCCESS == apiStatus)
            {
                XAPPHELPER_LOG_INFO("successfully Terminated xApphelper");
                retStatus = XAPPHELPER_STATUS_SUCCESS;
            }
        }
        apiStatus = xapp_helperThreadDestroy(&xAppDBusProxyTaskInfo, XAPPHELPER_DBUS_PROXY_TASK_NAME);
        if (XAPPHELPER_STATUS_SUCCESS != apiStatus)
        {
            XAPPHELPER_LOG_ERROR("Falied to destroy NAB DBUS Client Thread");
        }
        pxAppHelperInst->setxAppHelperInitialised(false);
    } while(false);
    if (NULL != m_pDbusclinetInstance)
    {
        delete (m_pDbusclinetInstance);
    }
    if (NULL != pxAppHelperInst)
    {
        delete (pxAppHelperInst);
    }
    if (XAPPHELPER_STATUS_SUCCESS != retStatus)
    {
        XAPPHELPER_LOG_ERROR("Failed to terminate xAppHelper");
    }
    return retStatus;
}

/**
 * @brief xapp_get_interface_versions       Get App version
 * @param pVersions[OUT]                    app version.
 * @return XAPPHELPER_STATUS_SUCCESS  on Success & XAPPHELPER_STATUS_FAILED  on failure.
 */
int32_t xapp_get_interface_versions(uint32_t *pVersions)
{
    bool                    isxAppInitialized       = false;
    uint32_t                locVersion              = 0;
    int32_t                 retStatus               = XAPPHELPER_STATUS_FAILED;
    xAppHelper*             pxAppHelperInst         = NULL;
    NABDBusClient*          m_pDbusclinetInstance   = NULL;

    do
    {
        pxAppHelperInst = xAppHelper::getInstance();
        if (NULL== pxAppHelperInst)
        {
            XAPPHELPER_LOG_ERROR("Failed to Create xAppHelper Instance");
            break;
        }
        isxAppInitialized = pxAppHelperInst->isxAppHelperInitialised();
        if (!isxAppInitialized)
        {
            XAPPHELPER_LOG_ERROR("xAppHelper is not yet initialized");
            break;
        }
        if(NULL == pVersions)
        {
            XAPPHELPER_LOG_ERROR("Input Param is invlaid");
        }

        m_pDbusclinetInstance = NABDBusClient::getNABDBusClientInstance();
        if (NULL== m_pDbusclinetInstance)
        {
            XAPPHELPER_LOG_ERROR("Failed to get NABDBusClient Instance");
            break;
        }
        XAPPHELPER_LOG_DEBUG("Trigger getInterfaceVersions to NAB server version: %u locVersion: %d",
                                                                                *pVersions,locVersion);
        m_pDbusclinetInstance->getInterfaceVersions(locVersion,retStatus);
        if (XAPPHELPER_STATUS_SUCCESS == retStatus)
        {
            *pVersions = locVersion;
            XAPPHELPER_LOG_INFO("Successfully Got Interface version: %u", *pVersions);
        }
    }while(false);

    if (XAPPHELPER_STATUS_SUCCESS != retStatus)
    {
        XAPPHELPER_LOG_ERROR("Failed to get Inteface Version with status %d",retStatus);
    }
    return retStatus;
}

/**
 * @brief xapp_get_interface()      Get App feature and metadata for Requested version.
 * @param interfaceVersion          Pre-integrated OTT App version.
 * @param pXappInterface [OUT]      returns XappInterfaceV0.
 * @return XAPPHELPER_STATUS_SUCCESS  on Success & XAPPHELPER_STATUS_FAILED  on failure.
 */
int32_t xapp_get_interface(const uint32_t interfaceVersion, void *pXappInterface)
{
    bool                    isxAppInitialized       = false;
    uint32_t                features                = 0;
    int32_t                 retStatus               = XAPPHELPER_STATUS_FAILED;
    xAppHelper*             pxAppHelperInst         = NULL;
    NABDBusClient*          m_pDbusclinetInstance   = NULL;

    XAPPHELPER_LOG_INFO("Called with interfaceVersion: %d", interfaceVersion);
    do
    {
        pxAppHelperInst = xAppHelper::getInstance();
        if (NULL == pxAppHelperInst)
        {
            XAPPHELPER_LOG_ERROR("Failed to Create xAppHelper Instance");
            break;
        }
        isxAppInitialized = pxAppHelperInst->isxAppHelperInitialised();
        if (!isxAppInitialized)
        {
            XAPPHELPER_LOG_ERROR("xAppHelper is not yet initialized");
            break;
        }
        if (NULL == pXappInterface)
        {
            XAPPHELPER_LOG_ERROR("Input param is invalid");
            break;
        }
        m_pDbusclinetInstance = NABDBusClient::getNABDBusClientInstance();
        if (NULL== m_pDbusclinetInstance)
        {
            XAPPHELPER_LOG_ERROR("Failed to get NABDBusClient Instance");
            break;
        }
        if (XAPP_INTERFACE_V0 == interfaceVersion)
        {
            m_pDbusclinetInstance->getInterfaceFeature(interfaceVersion,
                                                         features,
                                                         retStatus);
            if (XAPPHELPER_STATUS_SUCCESS == retStatus)
            {
                ((XAppInterfaceV0*)pXappInterface)->features= features;
                retStatus = pxAppHelperInst->setInterfaceReqCB((XAppInterfaceV0*)pXappInterface);
                XAPPHELPER_LOG_INFO("Got features: %u and set Callbacks with Status: %d",
                                                                           features,retStatus);
            }
        }
        else
        {
            XAPPHELPER_LOG_ERROR("Failed due to Not Supported version");
        }
    }while(false);
    if (XAPPHELPER_STATUS_SUCCESS != retStatus)
    {
        XAPPHELPER_LOG_ERROR("Failed to get Feature and MetaData for version: %d",interfaceVersion);
    }
    return retStatus;
}

/**
 * @brief xapp_get_number_of_apps()    Get Number of supported apps from NAB.
 * @param pNrApps                      no of supported Apps.
 * @return XAPPHELPER_STATUS_SUCCESS  on Success & XAPPHELPER_STATUS_FAILED  on failure.
 */
int32_t xapp_get_number_of_apps(uint8_t *pNrApps)
{
    bool                    isxAppInitialized       = false;
    uint8_t                 noOfApps                = 0;
    int32_t                 retStatus               = XAPPHELPER_STATUS_FAILED;
    xAppHelper*             pxAppHelperInst         = NULL;
    NABDBusClient*          m_pDbusclinetInstance   = NULL;

    do
    {
        pxAppHelperInst = xAppHelper::getInstance();
        if (NULL == pxAppHelperInst)
        {
            XAPPHELPER_LOG_ERROR("Failed to Create xAppHelper Instance");
            break;
        }
        isxAppInitialized = pxAppHelperInst->isxAppHelperInitialised();
        if (!isxAppInitialized)
        {
            XAPPHELPER_LOG_ERROR("xAppHelper is not yet initialized");
            break;
        }
        if (NULL == pNrApps)
        {
            XAPPHELPER_LOG_ERROR("Input param is invalid");
            break;
        }
        m_pDbusclinetInstance = NABDBusClient::getNABDBusClientInstance();
        if (NULL== m_pDbusclinetInstance)
        {
            XAPPHELPER_LOG_ERROR("Failed to get NABDBusClient Instance");
            break;
        }
        m_pDbusclinetInstance->getNumberOfApps(noOfApps, retStatus);
        if (XAPPHELPER_STATUS_SUCCESS == retStatus)
        {
            *pNrApps     = noOfApps;
            XAPPHELPER_LOG_INFO("Successfully Got App Count = %u", *pNrApps);
        }
    }while(false);
    if (XAPPHELPER_STATUS_SUCCESS != retStatus)
    {
        XAPPHELPER_LOG_ERROR("Failed to get App Count with status:%d ", retStatus);
    }
    return retStatus;
}


/**
 * @brief xapp_get_app_info()        send app payload (updated dial Launch Param) to Application.
 * @param pAppInfoList               list of Id of Info required from the Application.
 * @param nrApps                     no of supported Apps.
 * @return XAPPHELPER_STATUS_SUCCESS  on Success & XAPPHELPER_STATUS_FAILED  on failure.
 */
int32_t xapp_get_app_info(Xapp_info *pAppInfoList, uint8_t nrApps)
{
    bool                    isxAppInitialized       = false;
    XAPP_HELPER_API_STATUS  retStatus               = XAPPHELPER_STATUS_FAILED;
    XAPP_HELPER_API_STATUS  apiStatus               = XAPPHELPER_STATUS_FAILED;
    xAppHelper*             pxAppHelperInst         = NULL;
    NABDBusClient*          m_pDbusclinetInstance   = NULL;

    XAPPHELPER_LOG_INFO(" Called with No of Apps: %d",nrApps);
    do
    {
        pxAppHelperInst = xAppHelper::getInstance();
        if (NULL == pxAppHelperInst)
        {
            XAPPHELPER_LOG_ERROR("Failed to Create xAppHelper Instance");
            break;
        }
        isxAppInitialized = pxAppHelperInst->isxAppHelperInitialised();
        if (!isxAppInitialized)
        {
            XAPPHELPER_LOG_ERROR("xAppHelper is not yet initialized");
            break;
        }
        if (NULL == pAppInfoList)
        {
            XAPPHELPER_LOG_ERROR("Input param is invalid");
            break;
        }
        m_pDbusclinetInstance = NABDBusClient::getNABDBusClientInstance();
        if (NULL== m_pDbusclinetInstance)
        {
            XAPPHELPER_LOG_ERROR("Failed to get NABDBusClient Instance");
            break;
        }
        if (0 >= nrApps)
        {
            XAPPHELPER_LOG_ERROR("No of Supported is not valid nrApps:%d",nrApps);
            break;
        }
        XAPPHELPER_LOG_DEBUG("Request getAppInfo to NAB server for nrApps: %d",nrApps);
        m_pDbusclinetInstance->getAppInfo(pAppInfoList, nrApps, apiStatus);
        if (XAPPHELPER_STATUS_SUCCESS == apiStatus)
        {
            apiStatus = pxAppHelperInst->setAppInfoReqCB(pAppInfoList, nrApps);
            if (XAPPHELPER_STATUS_SUCCESS == apiStatus)
            {
                XAPPHELPER_LOG_INFO("Successfully set the Response callbacks for no of Apps:%d",nrApps);
                retStatus = XAPPHELPER_STATUS_SUCCESS;
            }
        }
    }while(false);
    if (XAPPHELPER_STATUS_SUCCESS != retStatus)
    {
        XAPPHELPER_LOG_ERROR("Failed to get App info with status:%d ", retStatus);
    }
    return retStatus;
}

/**
 * @brief xapp_Launch       launches Pre-integrated OTT App.
 * @param pAppName          name of the Pre-integrated OTT App to be launched.
 * @param appState          state of the Pre-integrated OTT App change into.
 * @param pLocation         location of the Pre-integrated OTT App.
 * @param pLaunchParams     launch parameters required by Pre-Integrated App like Dial Data, launch point info, etc..,
 * @param notifyCb          callback Function - for Launch, Exit , Notify, etc
 * @return XAPPHELPER_STATUS_SUCCESS  on Success & XAPPHELPER_STATUS_FAILED  on failure.
 */
int32_t xapp_Launch(const unsigned char *pAppName,
                            uint32_t appState,
                            const unsigned char *pLocation,
                            const unsigned char *pLaunchParams,
                            xapp_notifyCallbacks notifyCb)
{
    bool                    isxAppInitialized       = false;
    bool                    xAppResCBResetFlag      = false;
    int32_t                 retStatus               = XAPPHELPER_STATUS_FAILED;
    int32_t                 apiStatus               = XAPPHELPER_STATUS_FAILED;
    xAppHelper*             pxAppHelperInst         = NULL;
    txAppResponseCBList     xAppResponseCBList      = {0};
    NABDBusClient*          m_pDbusclinetInstance   = NULL;

    do
    {
        pxAppHelperInst = xAppHelper::getInstance();
        if (NULL == pxAppHelperInst)
        {
            XAPPHELPER_LOG_ERROR("Failed to Create xAppHelper Instance");
            break;
        }
        isxAppInitialized = pxAppHelperInst->isxAppHelperInitialised();
        if (!isxAppInitialized)
        {
            XAPPHELPER_LOG_ERROR("xAppHelper is not yet initialized");
            break;
        }
        if ((NULL == pAppName) || (NULL == pLocation) || (NULL == pLaunchParams))
        {
            XAPPHELPER_LOG_ERROR("Input param is invalid Unable to Launch App");
            break;
        }
        if ((NULL == notifyCb.confirmAppLaunch) || (NULL == notifyCb.exitApp) || \
            (NULL == notifyCb.keyProcessed) || (NULL == notifyCb.settingsChanged) || \
            (NULL == notifyCb.confirmAppState) || (NULL == notifyCb.systemRequest))
        {
            XAPPHELPER_LOG_ERROR("Launch Response callbacck is invlaid");
            break;
        }
        m_pDbusclinetInstance = NABDBusClient::getNABDBusClientInstance();
        if (NULL== m_pDbusclinetInstance)
        {
            XAPPHELPER_LOG_ERROR("Failed to get NABDBusClient Instance");
            break;
        }
        xAppResponseCBList.m_notifyCb = notifyCb;
        apiStatus = pxAppHelperInst->setOrClearAppsResponseCB(pAppName,
                                                                xAppResponseCBList,
                                                                XAPP_HELPER_RESP_TYPE_LAUNCH_CONFIRM,
                                                                xAppResCBResetFlag);
        if (apiStatus == XAPPHELPER_STATUS_SUCCESS)
        {
            XAPPHELPER_LOG_DEBUG("Successfully Set the Response CB for App :%s", pAppName);
            XAPPHELPER_LOG_DEBUG("Launch Requested for AppName: %s with appState: %d location: %s launchParams: %s",
                                                                    pAppName,appState,pLocation,pLaunchParams);
            apiStatus = m_pDbusclinetInstance->launchApp(pAppName,
                                                            appState,
                                                            pLocation,
                                                            pLaunchParams);
            if (apiStatus == XAPPHELPER_STATUS_SUCCESS)
            {
                retStatus = XAPPHELPER_STATUS_SUCCESS;
                XAPPHELPER_LOG_INFO("Successfully send Launch request to NAB Server for %s App and status: %d",
                                                                                                pAppName,apiStatus);
            }
            else
            {
                xAppResCBResetFlag = true;
                XAPPHELPER_LOG_ERROR("Failed to Launch APP, response callback reseted for %s App", pAppName);
                apiStatus = pxAppHelperInst->setOrClearAppsResponseCB(pAppName,
                                                                        xAppResponseCBList,
                                                                        XAPP_HELPER_RESP_TYPE_LAUNCH_CONFIRM,
                                                                        xAppResCBResetFlag);
            }
        }
        else
        {
            XAPPHELPER_LOG_ERROR("Failed to Set the Response CB for App :%s and status: %d",
                                                                         pAppName,apiStatus);
        }
    } while (false);
    if (XAPPHELPER_STATUS_SUCCESS != retStatus)
    {
        XAPPHELPER_LOG_ERROR("Failed to send Launch request for %s App status: %d",
                              ((NULL != pAppName) ? pAppName : (unsigned char *)"NULL"), retStatus);

    }
    return retStatus;
}

/**
 * @brief xapp_requestApplicationState     requests Pre-integrated OTT App to move to particular State.
 * @param pAppName                         name of the Pre-integrated OTT App whose state has to be changed.
 * @param pAppParams                       resume Params for Pre-integrated OTT App to be launched.
 * @param appState                         state of the Pre-integrated OTT App change into.
 * @param reason                           reason for exiting the Pre-integrated OTT Apps.
 * @return XAPPHELPER_STATUS_SUCCESS  on Success & XAPPHELPER_STATUS_FAILED  on failure.
 */
int32_t xapp_requestApplicationState(const unsigned char *pAppName,
                                                    const unsigned char *pAppParams,
                                                    uint32_t appState,
                                                    uint32_t reason)
{
    bool                    isxAppInitialized       = false;
    int32_t                 retStatus               = XAPPHELPER_STATUS_FAILED;
    xAppHelper*             pxAppHelperInst         = NULL;
    NABDBusClient*          m_pDbusclinetInstance   = NULL;

    do
    {
        pxAppHelperInst = xAppHelper::getInstance();
        if (NULL == pxAppHelperInst)
        {
            XAPPHELPER_LOG_ERROR("Failed to Create xAppHelper Instance");
            break;
        }
        isxAppInitialized = pxAppHelperInst->isxAppHelperInitialised();
        if (!isxAppInitialized)
        {
            XAPPHELPER_LOG_ERROR("xAppHelper is not yet initialized");
            break;
        }
        if ((NULL == pAppName) && (NULL == pAppParams))
        {
            XAPPHELPER_LOG_ERROR("Input param is not valid so unable to Launch the %s App",pAppName);
            break;
        }
        m_pDbusclinetInstance = NABDBusClient::getNABDBusClientInstance();
        if (NULL== m_pDbusclinetInstance)
        {
            XAPPHELPER_LOG_ERROR("Failed to get NABDBusClient Instance");
            break;
        }
        XAPPHELPER_LOG_DEBUG("Request App State change for AppName %s with appParams :%s appState:%d reason:%d",
                                                                pAppName,pAppParams,appState,reason);
        retStatus = m_pDbusclinetInstance->requestApplicationState(pAppName,
                                                                    pAppParams,
                                                                    appState,
                                                                    reason);
        if (XAPPHELPER_STATUS_SUCCESS == retStatus)
        {
            XAPPHELPER_LOG_INFO("Sucessfully send request AppState change to NAB Server for %s App", pAppName);
        }
    } while (false);
    if (XAPPHELPER_STATUS_SUCCESS != retStatus)
    {
        XAPPHELPER_LOG_ERROR("Failed to send request AppState change to NAB Server for %s App and status: %d",
                   ((NULL != pAppName) ? pAppName : (unsigned char *)"NULL"), retStatus);
    }
    return retStatus;
}

/**
 * @brief xapp_processKey()        sends key to OTT Application for processing.
 * @param pAppName                 name of the Pre-integrated OTT App to be process key.
 * @param key                      key to be sent to Pre-integrated OTT App for processing.
 * @param downFlag                 repeat key to be sent to Pre-integrated OTT App.
 * @return XAPPHELPER_STATUS_SUCCESS  on Success & XAPPHELPER_STATUS_FAILED  on failure.
 */
int32_t xapp_processKey(const unsigned char *pAppName,
                                uint32_t key,
                                uint8_t downFlag)
{
    bool                    isxAppInitialized       = false;
    int32_t                 retStatus               = XAPPHELPER_STATUS_FAILED;
    xAppHelper*             pxAppHelperInst         = NULL;
    NABDBusClient*          m_pDbusclinetInstance   = NULL;

    do
    {
        pxAppHelperInst = xAppHelper::getInstance();
        if (NULL == pxAppHelperInst)
        {
            XAPPHELPER_LOG_ERROR("Failed to Create xAppHelper Instance");
            break;
        }
        isxAppInitialized = pxAppHelperInst->isxAppHelperInitialised();
        if (!isxAppInitialized)
        {
            XAPPHELPER_LOG_ERROR("xAppHelper is not yet initialized");
            break;
        }
        if (NULL == pAppName)
        {
            XAPPHELPER_LOG_ERROR("Input param is not valid process the key to NAB");
            break;
        }
        m_pDbusclinetInstance = NABDBusClient::getNABDBusClientInstance();
        if (NULL== m_pDbusclinetInstance)
        {
            XAPPHELPER_LOG_ERROR("Failed to get NABDBusClient Instance");
            break;
        }
        XAPPHELPER_LOG_DEBUG("Key post to NAB Server for AppName: %s with key value:%d and RepeatFlag:%d ",
                                                                                    pAppName,key,downFlag);
        retStatus = m_pDbusclinetInstance->processKey(pAppName, key, downFlag);
        if (retStatus == XAPPHELPER_STATUS_SUCCESS)
        {
            XAPPHELPER_LOG_INFO("Sucessfully send Keys to NAB server for %s App and status: %d",
                                                                                pAppName,retStatus );
        }
    } while (false);
    if (retStatus != XAPPHELPER_STATUS_SUCCESS)
    {
        XAPPHELPER_LOG_ERROR("Failed to process the keys for %s App and status: %d",
                       ((NULL != pAppName) ? pAppName : (unsigned char *)"NULL"), retStatus);
    }
    return retStatus;
}

/**
 * @brief xapp_settingsChanged()       requests to change Pre-integrated OTT App setting.
 * @param pAppName                     name of the Pre-integrated OTT App.
 * @param pSettingName                 name of the settings to be changed.
 * @param pSettingValue                value of the settings.
 * @param settingsChangedCB            callback function to change application setting.
 * @return XAPPHELPER_STATUS_SUCCESS  on Success & XAPPHELPER_STATUS_FAILED  on failure.
 */
int32_t xapp_settingsChanged(const unsigned char *pAppName,
                                        const unsigned char *pSettingName,
                                        const unsigned char *pSettingValue,
                                        xapp_notifySettingsChanged settingsChangedCB)
{
    bool                    isxAppInitialized       = false;
    bool                    xAppResCBResetFlag      = false;
    int32_t                 retStatus               = XAPPHELPER_STATUS_FAILED;
    int32_t                 apiStatus               = XAPPHELPER_STATUS_FAILED;
    xAppHelper*             pxAppHelperInst         = NULL;
    NABDBusClient*          m_pDbusclinetInstance   = NULL;
    txAppResponseCBList     xAppResponseCB          = {0};

    do
    {
        pxAppHelperInst = xAppHelper::getInstance();
        if (NULL == pxAppHelperInst)
        {
            XAPPHELPER_LOG_ERROR("Failed to Create xAppHelper Instance");
            break;
        }
        isxAppInitialized = pxAppHelperInst->isxAppHelperInitialised();
        if (!isxAppInitialized)
        {
            XAPPHELPER_LOG_ERROR("xAppHelper is not yet initialized");
            break;
        }
        if (NULL == pAppName)
        {
            XAPPHELPER_LOG_ERROR("Input param is not valid AppName");
            break;
        }
        if ((NULL == pSettingName) && (NULL == pSettingValue))
        {
            XAPPHELPER_LOG_ERROR("Input param is not valid for Settings canged req to NAB");
            break;
        }
        if(NULL == settingsChangedCB.settingsChangeProcessed)
        {
            XAPPHELPER_LOG_ERROR("Input param is not valid for Settings canged req to NAB");
            break;
        }
        m_pDbusclinetInstance = NABDBusClient::getNABDBusClientInstance();
        if (NULL== m_pDbusclinetInstance)
        {
            XAPPHELPER_LOG_ERROR("Failed to get NABDBusClient Instance");
            break;
        }
        xAppResponseCB.m_settingsCb = settingsChangedCB;
        apiStatus = pxAppHelperInst->setOrClearAppsResponseCB(pAppName,
                                                                xAppResponseCB,
                                                                XAPP_HELPER_RESP_TYPE_SETTINGS_CONFIRM,
                                                                xAppResCBResetFlag);
        if (XAPPHELPER_STATUS_SUCCESS == apiStatus)
        {
            XAPPHELPER_LOG_INFO("Successfully set the response callback for settingchange for %s app", pAppName);
            XAPPHELPER_LOG_DEBUG("Request settings change AppName:%s SettingName:%s and SettingValue:%s",
                                                                     pAppName,pSettingName,pSettingValue);
            apiStatus = m_pDbusclinetInstance->settingsChanged(pAppName,
                                                                pSettingName,
                                                                pSettingValue);
            if(XAPPHELPER_STATUS_SUCCESS == apiStatus)
            {
                retStatus = XAPPHELPER_STATUS_SUCCESS;
                XAPPHELPER_LOG_INFO("Successfully send request for settings change to NAB Server for %s App and status: %d",
                                                                                        pAppName,apiStatus);
            }
            else
            {
                XAPPHELPER_LOG_ERROR("Failed to change settings, response callback reseted for %s App", pAppName);
                xAppResCBResetFlag = true;
                apiStatus = pxAppHelperInst->setOrClearAppsResponseCB(pAppName,
                                                                        xAppResponseCB,
                                                                        XAPP_HELPER_RESP_TYPE_SETTINGS_CONFIRM,
                                                                        xAppResCBResetFlag);
            }
        }
        else
        {
            XAPPHELPER_LOG_ERROR("Failed to set the response callback for settingchange for %s app", pAppName);
        }
    } while (false);
    if (XAPPHELPER_STATUS_SUCCESS != retStatus)
    {
        XAPPHELPER_LOG_ERROR("Failed to send request for settings change to NAB Server for %s App and status: %d",
                               ((NULL != pAppName) ? pAppName : (unsigned char *)"NULL"), retStatus);
    }
    return retStatus;
}

/**
 * @brief xapp_reset()      reset Pre-integrated OTT App to Reset.
 * @param pAppName          name of the Pre-integrated OTT App to be reset.
 * @param resetCb           callback function for app reset.
 * @return XAPPHELPER_STATUS_SUCCESS  on Success & XAPPHELPER_STATUS_FAILED  on failure.
 */
int32_t xapp_reset(const unsigned char *pAppName, xapp_notifyReset resetCb)
{
    bool                    isxAppInitialized       = false;
    bool                    xAppResCBResetFlag      = false;
    int32_t                 retStatus               = XAPPHELPER_STATUS_FAILED;
    int32_t                 apiStatus               = XAPPHELPER_STATUS_FAILED;
    xAppHelper*             pxAppHelperInst         = NULL;
    NABDBusClient*          m_pDbusclinetInstance   = NULL;
    txAppResponseCBList     xAppResponseCB          = {0};

    do
    {
        pxAppHelperInst = xAppHelper::getInstance();
        if (NULL == pxAppHelperInst)
        {
            XAPPHELPER_LOG_ERROR("Failed to Create xAppHelper Instance");
            break;
        }
        isxAppInitialized = pxAppHelperInst->isxAppHelperInitialised();
        if (!isxAppInitialized)
        {
            XAPPHELPER_LOG_ERROR("xAppHelper is not yet initialized");
            break;
        }
        if ((NULL == pAppName) && (NULL == resetCb.confirmAppReset))
        {
            XAPPHELPER_LOG_ERROR("Input param is not valid to Reset the App");
            break;
        }
        m_pDbusclinetInstance = NABDBusClient::getNABDBusClientInstance();
        if (NULL== m_pDbusclinetInstance)
        {
            XAPPHELPER_LOG_ERROR("Failed to get NABDBusClient Instance");
            break;
        }
        xAppResponseCB.m_resetCb = resetCb;
        apiStatus = pxAppHelperInst->setOrClearAppsResponseCB(pAppName,
                                                                xAppResponseCB,
                                                                XAPP_HELPER_RESP_TYPE_RESET_CONFIRM,
                                                                xAppResCBResetFlag);
        if(XAPPHELPER_STATUS_SUCCESS == apiStatus)
        {
            XAPPHELPER_LOG_INFO("Successfully set the response callback for App Reset AppName:%s", pAppName);
            apiStatus = m_pDbusclinetInstance->resetApp(pAppName);
            if(XAPPHELPER_STATUS_SUCCESS == apiStatus)
            {
                retStatus = XAPPHELPER_STATUS_SUCCESS;
                XAPPHELPER_LOG_INFO("Successfully send request for App Reset to NAB server for %s App", pAppName);
            }
            else
            {
                XAPPHELPER_LOG_ERROR("Failed to do App Reset, response callback reseted for %s App", pAppName);
                xAppResCBResetFlag = true;
                apiStatus = pxAppHelperInst->setOrClearAppsResponseCB(pAppName,
                                                                        xAppResponseCB,
                                                                        XAPP_HELPER_RESP_TYPE_RESET_CONFIRM,
                                                                        xAppResCBResetFlag);
            }
        }
        else
        {
            XAPPHELPER_LOG_INFO("Failed to send request for App Reset to NAB server for AppName:%s and status :%d",
                                                                pAppName,apiStatus);
        }
    } while (false);
    if (retStatus != XAPPHELPER_STATUS_SUCCESS)
    {
        XAPPHELPER_LOG_ERROR("Failed to do App Reset for %s App and status: %d",
                               ((NULL != pAppName) ? pAppName : (unsigned char *)"NULL"), retStatus);
    }
    return retStatus;
}

/**
 * @brief xapp_systemResponse()  system response for given request reqType.
 * @param appName                Pre-integrated Application Identifier.
 * @param reqType                request type
 * @param respInfo               response information
 * @param respStatus             error status: success/failure
 * @param errMessage             error string on respStatus failure
 * @returns XAPPHELPER_STATUS_SUCCESS/XAPPHELPER_STATUS_FAILED
 */
int32_t xapp_systemResponse(const unsigned char *pAppName,
                                 const unsigned char *pReqType,
                                 const unsigned char *pRespInfo,
                                 const unsigned char *pRespStatus,
                                 const unsigned char *pErrMessage)
{
    bool                    isxAppInitialized       = false;
    int32_t                 retStatus               = XAPPHELPER_STATUS_FAILED;
    xAppHelper*             pxAppHelperInst         = NULL;
    NABDBusClient*          pDbusclinetInstance   = NULL;

    do
    {
        pxAppHelperInst = xAppHelper::getInstance();
        if (NULL == pxAppHelperInst)
        {
            XAPPHELPER_LOG_ERROR("Failed to Create xAppHelper Instance");
            break;
        }
        isxAppInitialized = pxAppHelperInst->isxAppHelperInitialised();
        if (!isxAppInitialized)
        {
            XAPPHELPER_LOG_ERROR("xAppHelper is not yet initialized");
            break;
        }
        if ((NULL == pAppName) || (NULL == pReqType) || (NULL == pRespStatus))
        {
            XAPPHELPER_LOG_ERROR("Input param is not valid for system response to NAB");
            break;
        }
        pDbusclinetInstance = NABDBusClient::getNABDBusClientInstance();
        if (NULL== pDbusclinetInstance)
        {
            XAPPHELPER_LOG_ERROR("Failed to get NABDBusClient Instance");
            break;
        }

        retStatus = pDbusclinetInstance->systemResponse(pAppName, pReqType, pRespInfo, pRespStatus, pErrMessage);
        if(XAPPHELPER_STATUS_SUCCESS == retStatus)
        {
            XAPPHELPER_LOG_INFO("Successfully send systemResponse for %s App", pAppName);
        }
        else
        {
            XAPPHELPER_LOG_ERROR("Failed to send systemResponse for %s App", pAppName);
        }
    } while (false);

    return retStatus;
}

/**
  * @brief xapp_sendPayload()     send app payload (updated dial Launch Param) to Pre-integrated OTT App.
  * @param pAppName               name of the Pre-integrated OTT App.
  * @param pPayloadType           type of Pre-integrated OTT App.
  * @param payloadSize            size of payload data.
  * @param pPayload               app payload sent to Pre-integrated OTT App.
  * @param payloadHandledCb       callback function to send app payload.
  * @return XAPPHELPER_STATUS_SUCCESS  on Success & XAPPHELPER_STATUS_FAILED  on failure.
  */
int32_t xapp_sendPayload(const unsigned char *pAppName,
                                const unsigned char *pPayloadType,
                                const uint32_t payloadSize,
                                const unsigned char *pPayload,
                                xapp_notifyPayloadHandled payloadHandledCb)
{
    bool                    isxAppInitialized       = false;
    bool                    xAppResCBResetFlag      = false;
    int32_t                 retStatus               = XAPPHELPER_STATUS_FAILED;
    int32_t                 apiStatus               = XAPPHELPER_STATUS_FAILED;
    xAppHelper*             pxAppHelperInst         = NULL;
    NABDBusClient*          m_pDbusclinetInstance   = NULL;
    txAppResponseCBList     xAppResponseCB          = {0};

    do
    {
        pxAppHelperInst = xAppHelper::getInstance();
        if (NULL == pxAppHelperInst)
        {
            XAPPHELPER_LOG_ERROR("Failed to Create xAppHelper Instance");
            break;
        }
        isxAppInitialized = pxAppHelperInst->isxAppHelperInitialised();
        if (!isxAppInitialized)
        {
            XAPPHELPER_LOG_ERROR("xAppHelper is not yet initialized");
            break;
        }
        if ((NULL == pAppName) || (NULL == payloadHandledCb.payloadHandled) ||\
            (NULL == pPayloadType) || (NULL== pPayload) ||(0 == payloadSize))
        {
            XAPPHELPER_LOG_ERROR("Input param is not valid for Send update Payload to NAB");
            break;
        }
        m_pDbusclinetInstance = NABDBusClient::getNABDBusClientInstance();
        if (NULL== m_pDbusclinetInstance)
        {
            XAPPHELPER_LOG_ERROR("Failed to get NABDBusClient Instance");
            break;
        }
        xAppResponseCB.m_payloadCb = payloadHandledCb;
        apiStatus = pxAppHelperInst->setOrClearAppsResponseCB(pAppName,
                                                                xAppResponseCB,
                                                                XAPP_HELPER_RESP_TYPE_PAYLOAD_CONFIRM,
                                                                xAppResCBResetFlag);
        if(XAPPHELPER_STATUS_SUCCESS == apiStatus)
        {

            XAPPHELPER_LOG_INFO("Successfully set the response callback for Send Payload AppName:%s", pAppName);
            apiStatus = m_pDbusclinetInstance->sendPayload(pAppName,pPayloadType,payloadSize,pPayload);
            if(XAPPHELPER_STATUS_SUCCESS == apiStatus)
            {
                retStatus = XAPPHELPER_STATUS_SUCCESS;
                XAPPHELPER_LOG_INFO("Successfully send request to update Payload for %s App and status: %d", pAppName,apiStatus);
            }
            else
            {
                XAPPHELPER_LOG_ERROR("Failed to update payload, response callback reseted for %s App", pAppName);
                xAppResCBResetFlag = NULL;
                pxAppHelperInst->setOrClearAppsResponseCB(pAppName,
                                                            xAppResponseCB,
                                                            XAPP_HELPER_RESP_TYPE_PAYLOAD_CONFIRM,
                                                            xAppResCBResetFlag);
            }
        }
        else
        {
            XAPPHELPER_LOG_INFO("Failed to set the response callback for Send Payload AppName:%s", pAppName);
        }
    } while (false);

    if (XAPPHELPER_STATUS_SUCCESS != retStatus)
    {
        XAPPHELPER_LOG_ERROR("Failed to send request to update Payload for %s App and status: %d",
                             ((NULL != pAppName) ? pAppName : (unsigned char *)"NULL"), retStatus);
    }
    return retStatus;
}

  /**
    * @brief xapp_systemRequest  request to retrieve or validate information on system
    * @param pAppName - Name of the application.
    * @param pReqType - request type.
    * @param reqInfo  - request info for request type.
    * @return XAPPHELPER_STATUS_SUCCESS/XAPPHELPER_STATUS_FAILED.
    */
int32_t xapp_systemRequest(const unsigned char *pAppName,
                                const unsigned char *pReqType,
                                const unsigned char *pReqInfo)
{
    bool                    isxAppInitialized   = false;
    int32_t                 retStatus           = XAPPHELPER_STATUS_FAILED;
    xAppHelper*             pxAppHelperInst     = NULL;
    txAppResponseCBList     xAppResponseCBList  = {0};

    do
    {
        pxAppHelperInst = xAppHelper::getInstance();
        if (NULL == pxAppHelperInst)
        {
            XAPPHELPER_LOG_ERROR("Failed to Create xAppHelper Instance");
            break;
        }
        isxAppInitialized = pxAppHelperInst->isxAppHelperInitialised();
        if (!isxAppInitialized)
        {
            XAPPHELPER_LOG_ERROR("xAppHelper is not yet initialized");
            break;
        }

        if (NULL == pAppName || NULL == pReqType || NULL == pReqInfo)
        {
            XAPPHELPER_LOG_ERROR("Input params pAppName/pReqType/pReqInfo is NULL.");
            break;
        }

        retStatus = pxAppHelperInst->getAppsResponseCB(pAppName, xAppResponseCBList);
        if (XAPPHELPER_STATUS_SUCCESS != retStatus)
        {
            XAPPHELPER_LOG_ERROR("Failed to get response callback for getAppsResponseCB \
                        of AppName:%s and status: %d", pAppName, retStatus);
            break;
        }

        retStatus = xAppResponseCBList.m_notifyCb.systemRequest(pAppName, pReqType, pReqInfo);
        XAPPHELPER_LOG_INFO("notified systemRequest to AFM for \
                                AppName: %s with status: %d", pAppName, retStatus);

    } while (false);

    if (XAPPHELPER_STATUS_SUCCESS != retStatus)
    {
        XAPPHELPER_LOG_ERROR("Failed to notify systemRequest to AFM for AppName: %s and status: %d",
                                   ((NULL != pAppName) ? pAppName : (unsigned char *)"NULL"), retStatus);
    }
    return retStatus;
}

/**
 * @brief xapp_confirmAppLaunch      confirms successful launch of Pre-integrated OTT App.
 * @param  pAppName                  name of the Pre-integrated OTT App.
 * @param  appState                  current state of the Pre-integrated OTT App.
 * @return None.
 */
void xapp_confirmAppLaunch(const unsigned char *pAppName, uint32_t appState)
{
    bool                    isxAppInitialized   = false;
    int32_t                 retStatus           = XAPPHELPER_STATUS_FAILED;
    xAppHelper*             pxAppHelperInst     = NULL;
    txAppResponseCBList     xAppResponseCB      = {0};

    do
    {
        pxAppHelperInst = xAppHelper::getInstance();
        if (NULL == pxAppHelperInst)
        {
            XAPPHELPER_LOG_ERROR("Failed to Create xAppHelper Instance");
            break;
        }
        isxAppInitialized = pxAppHelperInst->isxAppHelperInitialised();
        if (!isxAppInitialized)
        {
            XAPPHELPER_LOG_ERROR("xAppHelper is not yet initialized");
            break;
        }
        if (NULL == pAppName)
        {
            XAPPHELPER_LOG_ERROR("Input param is not valid while confirm Launch app to AFM");
            break;
        }
        retStatus = pxAppHelperInst->getAppsResponseCB(pAppName, xAppResponseCB);
        if (XAPPHELPER_STATUS_SUCCESS == retStatus)
        {
            XAPPHELPER_LOG_DEBUG("Notify confirm Launch to AFM for AppName: %s and AppState: %d",
                                                            pAppName,appState);
            xAppResponseCB.m_notifyCb.confirmAppLaunch(pAppName,appState);
            XAPPHELPER_LOG_INFO("Succesfully notified confirm Launch to AFM for AppName: %s", pAppName);
        }
        else
        {
            XAPPHELPER_LOG_ERROR("Failed to get response callback for confirm Launch of AppName:%s and status: %d",
                                                                                        pAppName, retStatus);
        }
    } while (false);

    if (XAPPHELPER_STATUS_SUCCESS != retStatus)
    {
        XAPPHELPER_LOG_ERROR("Failed to notify confirm Launch to AFM for AppName: %s and status: %d",
                                   ((NULL != pAppName) ? pAppName : (unsigned char *)"NULL"), retStatus);
    }
    return;
}

/**
 * @brief confirmApplicationState   confirms Pre-integrated OTT App state.
 * @param  pAppName                 name of the Pre-integrated OTT App.
 * @param  appState                 current state of the Pre-integrated OTT App.
 * @param  reason                   exit reason, in case of Pre-integrated OTT App exit.
 * @return None.
 */
void xapp_confirmApplicationState(const unsigned char *pAppName,
                                                uint32_t appState,
                                                uint32_t reason)
{
    bool                    isxAppInitialized   = false;
    int32_t                 retStatus           = XAPPHELPER_STATUS_FAILED;
    xAppHelper*             pxAppHelperInst     = NULL;
    txAppResponseCBList     xAppResponseCB      = {0};

    XAPPHELPER_LOG_INFO(" called with pAppName:%s and appState: %d ",pAppName,appState);
    do
    {
        pxAppHelperInst = xAppHelper::getInstance();
        if (NULL == pxAppHelperInst)
        {
            XAPPHELPER_LOG_ERROR("Failed to Create xAppHelper Instance");
            break;
        }
        isxAppInitialized = pxAppHelperInst->isxAppHelperInitialised();
        if (!isxAppInitialized)
        {
            XAPPHELPER_LOG_ERROR("xAppHelper is not yet initialized");
            break;
        }
        if (NULL == pAppName)
        {
            XAPPHELPER_LOG_ERROR("Input param is not valid to confirm App State to AFM");
            break;
        }
        retStatus = pxAppHelperInst->getAppsResponseCB(pAppName, xAppResponseCB);
        if (XAPPHELPER_STATUS_SUCCESS == retStatus)
        {
            XAPPHELPER_LOG_DEBUG("Notify App state change to AFM for AppName: %s and AppState: %d reason: %d",
                                                            pAppName,appState,reason);
            xAppResponseCB.m_notifyCb.confirmAppState(pAppName,appState,reason);
            XAPPHELPER_LOG_INFO("Succesfully Notified the App state change to AFM for AppName: %s", pAppName);
        }
        else
        {
            XAPPHELPER_LOG_ERROR("Failed to get response callback for App State change AppName:%s and status: %d",
                                                                                        pAppName, retStatus);
        }
    } while (false);

    if (XAPPHELPER_STATUS_SUCCESS != retStatus)
    {
        XAPPHELPER_LOG_ERROR("Failed to notify App state change to AFM for AppName: %s and status: %d",
                             ((NULL != pAppName) ? pAppName : (unsigned char *)"NULL"), retStatus);
    }
    return;
}

/**
 * @brief confirmAppExit        confirmation of Pre-integrated OTT App exit.
 * @param  pAppName             name of the Pre-integrated OTT App.
 * @param  appState             state of Pre-integrated OTT App
 * @param  reason               reason for exit
 * @param  pDescription         description of  Pre-integrated OTT App exit reason
 * @return None.
 */
void xapp_confirmAppExit(const unsigned char *pAppName,
                                    uint32_t appState,
                                    uint32_t reason,
                                    const unsigned char *pDescription)
{
    bool                    isxAppInitialized   = false;
    int32_t                 retStatus           = XAPPHELPER_STATUS_FAILED;
    xAppHelper*             pxAppHelperInst     = NULL;
    txAppResponseCBList     xAppResponseCB      = {0};

    do
    {
        pxAppHelperInst = xAppHelper::getInstance();
        if (NULL == pxAppHelperInst)
        {
            XAPPHELPER_LOG_ERROR("Failed to Create xAppHelper Instance");
            break;
        }
        isxAppInitialized = pxAppHelperInst->isxAppHelperInitialised();
        if (!isxAppInitialized)
        {
            XAPPHELPER_LOG_ERROR("xAppHelper is not yet initialized");
            break;
        }
        if ((NULL == pAppName) && (NULL == pDescription))
        {
            XAPPHELPER_LOG_ERROR("Input param is not valid to confirm App Exit to AFM");
            break;
        }
        retStatus = pxAppHelperInst->getAppsResponseCB(pAppName, xAppResponseCB);
        if (XAPPHELPER_STATUS_SUCCESS == retStatus)
        {
            XAPPHELPER_LOG_DEBUG("Notify App Exit confirmation to AFM for AppName: %s \n pDescription:%s",
                                                            pAppName,pDescription);
            XAPPHELPER_LOG_DEBUG("Notify App Exit confirmation to AFM for appState: %d reason:%d",
                                                            appState,reason);

            xAppResponseCB.m_notifyCb.exitApp(pAppName,appState,reason,pDescription);
            XAPPHELPER_LOG_INFO("Succesfully Notified App Exit confirmation to AFM for AppName: %s", pAppName);
        }
        else
        {
            XAPPHELPER_LOG_ERROR("Failed to get response callback for confirm App Exit post AppName:%s and status: %d",
                                                                                        pAppName, retStatus);
        }
    } while (false);
    if (XAPPHELPER_STATUS_SUCCESS != retStatus)
    {
        XAPPHELPER_LOG_ERROR("Failed to notify App Exit confirmation to AFM for AppName: %s and status: %d",
                           ((NULL != pAppName) ? pAppName : (unsigned char *)"NULL"), retStatus);
    }
}

/**
 * @brief confirmKeyProcessed   confirmation on Key's sent being processed.
 * @param  pAppName             name of the Pre-integrated OTT App.
 * @param  key                  key value
 * @return None.
 */
void xapp_confirmKeyProcessed(const unsigned char *pAppName, const uint32_t key)
{
    bool                    isxAppInitialized   = false;
    int32_t                 retStatus           = XAPPHELPER_STATUS_FAILED;
    xAppHelper*             pxAppHelperInst     = NULL;
    txAppResponseCBList     xAppResponseCB      = {0};

    do
    {
        pxAppHelperInst = xAppHelper::getInstance();
        if (NULL == pxAppHelperInst)
        {
            XAPPHELPER_LOG_ERROR("Failed to Create xAppHelper Instance");
            break;
        }
        isxAppInitialized = pxAppHelperInst->isxAppHelperInitialised();
        if (!isxAppInitialized)
        {
            XAPPHELPER_LOG_ERROR("xAppHelper is not yet initialized");
            break;
        }
        if (NULL == pAppName)
        {
            XAPPHELPER_LOG_ERROR("Input param is not valid process the key to NAB");
            break;
        }
        retStatus = pxAppHelperInst->getAppsResponseCB(pAppName, xAppResponseCB);
        if (XAPPHELPER_STATUS_SUCCESS == retStatus)
        {
            XAPPHELPER_LOG_DEBUG("Notify Key Post confirmation to AFM for AppName: %s and key value: %d",
                                                            pAppName,key);
            xAppResponseCB.m_notifyCb.keyProcessed(pAppName,key);
            XAPPHELPER_LOG_INFO("Succesfully Notified Key Post confirmation to AFM for AppName: %s", pAppName);
        }
        else
        {
            XAPPHELPER_LOG_ERROR("Failed to get response callback for confirm Key post AppName:%s and status: %d",
                                                                                        pAppName, retStatus);
        }
    } while (false);
    if (XAPPHELPER_STATUS_SUCCESS != retStatus)
    {
        XAPPHELPER_LOG_ERROR("Failed to notify Key Post confirmation to AFM for AppName: %s and status: %d",
                               ((NULL != pAppName) ? pAppName : (unsigned char *)"NULL"), retStatus);
    }
    return;
}

/**
  * @brief confirmSettingsChanged        confirmation on settings being changed.
  * @param  pAppName                     name of the Pre-integrated OTT App.
  * @param  pSettingName                 settings name of Pre-integrated OTT App.
  * @param  pSettingValue                settings value name of Pre-integrated OTT App
  * @return None.
  */
void xapp_confirmSettingsChanged(const unsigned char *pAppName,
                                            const unsigned char *pSettingName,
                                            const unsigned char *pSettingValue)
{
    bool                    isxAppInitialized   = false;
    int32_t                 retStatus           = XAPPHELPER_STATUS_FAILED;
    xAppHelper*             pxAppHelperInst     = NULL;
    txAppResponseCBList     xAppResponseCB      = {0};

    do
    {
        pxAppHelperInst = xAppHelper::getInstance();
        if (NULL == pxAppHelperInst)
        {
            XAPPHELPER_LOG_ERROR("Failed to Create xAppHelper Instance");
            break;
        }
        isxAppInitialized = pxAppHelperInst->isxAppHelperInitialised();
        if (!isxAppInitialized)
        {
            XAPPHELPER_LOG_ERROR("xAppHelper is not yet initialized");
            break;
        }
        if ((NULL == pAppName) && (NULL == pSettingName) && (NULL == pSettingValue))
        {
            XAPPHELPER_LOG_ERROR("Input param is not valid to confirm Settings Change to AFM");
            break;
        }
        retStatus = pxAppHelperInst->getAppsResponseCB(pAppName, xAppResponseCB);
        if (XAPPHELPER_STATUS_SUCCESS == retStatus)
        {
            XAPPHELPER_LOG_DEBUG("Notify setting changed AppName: %s \n SettingName:%s \n SettingValue: %s",
                                                            pAppName,pSettingName,pSettingValue);
            xAppResponseCB.m_settingsCb.settingsChangeProcessed(pAppName,pSettingName,pSettingValue);
            XAPPHELPER_LOG_INFO("Succesfully Notified setting changed confirmation to AFM for AppName: %s", pAppName);
        }
        else
        {
            XAPPHELPER_LOG_ERROR("Failed to get response callback for setting changed AppName:%s and status: %d",
                                                                                        pAppName, retStatus);
        }
    } while (false);
    if (XAPPHELPER_STATUS_SUCCESS != retStatus)
    {
        XAPPHELPER_LOG_ERROR("Failed to notify Settings changed confirmation  Post to AFM for AppName: %s and status: %d",
                                                   ((NULL != pAppName) ? pAppName : (unsigned char *)"NULL"), retStatus);
    }
    return;
}

/**
 * @brief reportAppSettingsChanged   settings changed by application is passed onto AFM.
 * @param  pAppName                  Pre-integrated OTT App name
 * @param  pSettingName              settings name of Pre-integrated OTT App name
 * @param  pSettingValue             settings value name of Pre-integrated OTT App name
 * @return None.
 */
void xapp_reportAppSettingsChanged(const unsigned char *pAppName,
                                                const unsigned char *pSettingName,
                                                const unsigned char *pSettingValue)
{
    bool                    isxAppInitialized   = false;
    int32_t                 retStatus           = XAPPHELPER_STATUS_FAILED;
    xAppHelper*             pxAppHelperInst     = NULL;
    txAppResponseCBList     xAppResponseCB      = {0};

    do
    {
        pxAppHelperInst = xAppHelper::getInstance();
        if (NULL == pxAppHelperInst)
        {
            XAPPHELPER_LOG_ERROR("Failed to Create xAppHelper Instance");
            break;
        }
        isxAppInitialized = pxAppHelperInst->isxAppHelperInitialised();
        if (!isxAppInitialized)
        {
            XAPPHELPER_LOG_ERROR("xAppHelper is not yet initialized");
            break;
        }
        if ((NULL == pAppName) || (NULL == pSettingName) || (NULL == pSettingValue))
        {
            XAPPHELPER_LOG_ERROR("Input param is not valid to report App setting changed to NAB");
            break;
        }
        retStatus = pxAppHelperInst->getAppsResponseCB(pAppName, xAppResponseCB);
        if (XAPPHELPER_STATUS_SUCCESS == retStatus)
        {
            XAPPHELPER_LOG_DEBUG("Notify Report settings AppName: %s \n SettingName:%s \n SettingValue: %s",
                                                            pAppName,pSettingName,pSettingValue);
            xAppResponseCB.m_notifyCb.settingsChanged(pAppName,pSettingName,pSettingValue);
            XAPPHELPER_LOG_INFO("Succesfully Reported setting changed confirmation to AFM for AppName: %s",pAppName);
        }
        else
        {
            XAPPHELPER_LOG_ERROR("Failed to get response callback for report setting changed AppName:%s and status: %d",
                                                                                        pAppName, retStatus);
        }
    } while (false);
    if (XAPPHELPER_STATUS_SUCCESS != retStatus)
    {
        XAPPHELPER_LOG_ERROR("Failed to Report setting changed confirmation to AFM for AppName: %s and status: %d",
                                             ((NULL != pAppName) ? pAppName : (unsigned char *)"NULL"), retStatus);
    }
    return;
}

/**
 * @brief confirmAppReset       callback confirming App reset.
 * @param  pAppName             Pre-integrated OTT App name for which reset is done.
 * @return None.
 */
void xapp_confirmAppReset(const unsigned char *pAppName)
{
    bool                    isxAppInitialized   = false;
    int32_t                 retStatus           = XAPPHELPER_STATUS_FAILED;
    xAppHelper*             pxAppHelperInst     = NULL;
    txAppResponseCBList     xAppResponseCB      = {0};

    do
    {
        pxAppHelperInst = xAppHelper::getInstance();
        if (NULL == pxAppHelperInst)
        {
            XAPPHELPER_LOG_ERROR("Failed to Create xAppHelper Instance");
            break;
        }
        isxAppInitialized = pxAppHelperInst->isxAppHelperInitialised();
        if (!isxAppInitialized)
        {
            XAPPHELPER_LOG_ERROR("xAppHelper is not yet initialized");
            break;
        }
        if (NULL == pAppName)
        {
            XAPPHELPER_LOG_ERROR("Failed to confirm App Reset to AFM due App NAME is NULL ");
            break;
        }
        retStatus = pxAppHelperInst->getAppsResponseCB(pAppName, xAppResponseCB);
        if (XAPPHELPER_STATUS_SUCCESS == retStatus)
        {
            XAPPHELPER_LOG_DEBUG("notify App Reset confirmation to AFM for AppName: %s",pAppName );
            xAppResponseCB.m_resetCb.confirmAppReset(pAppName);
            XAPPHELPER_LOG_INFO("Succesfully notify App Reset confirmation to AFM for AppName: %s", pAppName);
        }
        else
        {
            XAPPHELPER_LOG_ERROR("Failed to get response callback for App Reset confirmation AppName:%s and status: %d",
                                                                                        pAppName, retStatus);
        }
    } while (false);
    if (XAPPHELPER_STATUS_SUCCESS != retStatus)
    {
        XAPPHELPER_LOG_ERROR("Failed to notifyApp Reset confirmation to AFM for AppName: %s and status: %d",
                      ((NULL != pAppName) ? pAppName : (unsigned char *)"NULL"), retStatus);
    }
    return;
}

/**
  * @brief confirmPayloadHandled     confirmation on payload being handled by application.
  * @param  pAppName                 application name of Pre-integrated OTT App name
  * @param  pPayloadType             type of payload name of Pre-integrated OTT App name
  * @param  status                   status of payload
  * @param  pFailureReason           reason on failure
  * @return None.
  */
void xapp_confirmPayloadHandled(const unsigned char *pAppName,
                                            const unsigned char *pPayloadType,
                                            uint32_t status,
                                            const unsigned char *pFailureReason)
{
    bool                    isxAppInitialized   = false;
    int32_t                 retStatus           = XAPPHELPER_STATUS_FAILED;
    xAppHelper*             pxAppHelperInst     = NULL;
    txAppResponseCBList     xAppResponseCB      = {0};

    do
    {
        pxAppHelperInst = xAppHelper::getInstance();
        if (NULL == pxAppHelperInst)
        {
            XAPPHELPER_LOG_ERROR("Failed to Create xAppHelper Instance");
            break;
        }
        isxAppInitialized = pxAppHelperInst->isxAppHelperInitialised();
        if (!isxAppInitialized)
        {
            XAPPHELPER_LOG_ERROR("xAppHelper is not yet initialized");
            break;
        }
        if ((NULL == pAppName) || (NULL == pPayloadType) || (NULL == pFailureReason))
        {
            XAPPHELPER_LOG_ERROR("Input param is not valid to confirm App Payload to AFM");
            break;
        }
        retStatus = pxAppHelperInst->getAppsResponseCB(pAppName, xAppResponseCB);
        if (XAPPHELPER_STATUS_SUCCESS == retStatus)
        {
            XAPPHELPER_LOG_DEBUG("xAppHelper Notify payloadHandled to AFM for AppName: %s ",pAppName);
            xAppResponseCB.m_payloadCb.payloadHandled(pAppName,pPayloadType,status,pFailureReason);
            XAPPHELPER_LOG_INFO("Sucessfully Notify payloadHandled to AFM for %s app",pAppName);
        }
        else
        {
            XAPPHELPER_LOG_ERROR("Failed to Notify payloadHandled to AFM for AppName: %s and status: %d",
                                   ((NULL != pAppName) ? pAppName : (unsigned char *)"NULL"), retStatus);
        }
    } while (false);
    return;
}

