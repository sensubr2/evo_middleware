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
 * xAppHelper.cpp
 * ============================
 * @brief  This class is a singleton class responsible for set and get instance of callacks for
 * init, terminate, launch, get App state, process keys, reset third party pre-integrated apps.
 */
#include "xapp_helper.h"
#include "xapp_helper_properties.h"
#include "xAppHelperDebug.h"
#include "xAppHelper.h"
#include "xAppHelperApi.h"
/*
 ******************************************************************************
 * List of Global and static Variables
 ******************************************************************************
 */
xAppHelper* xAppHelper::m_pxAppHelperInstance  = NULL;

/*
 **************************************************************************
   Function Definitions
 **************************************************************************
 */

/**
 * @brief  xAppHelper is the constructor for xAppHelper
 * @param None.
 * @return None.
 */
xAppHelper::xAppHelper()
{
    XAPPHELPER_LOG_DEBUG("Default Constructor Called for xAppHelper Class");
    m_pAppInterface         = NULL;
    m_pAppInfo              = NULL;
    m_pxAppHelperInstance   = NULL;
    m_pAppResponseCBList    = map<string, txAppResponseCBList>();
    m_isInitialized         = false;
}

/**
 * @brief  ~xAppHelper is the destructor for xAppHelper.
 * @param None.
 * @return None.
 */
xAppHelper::~xAppHelper()
{
    XAPPHELPER_LOG_DEBUG("Default Destructor Called for xAppHelper Class");
    m_pAppInterface         = NULL;
    m_pAppInfo              = NULL;
    m_pxAppHelperInstance   = NULL;
    m_pAppResponseCBList.clear();
}

/**
 * @brief  getInstance gets Singleton instance of xAppHelper.
 * @param  None.
 * @return Returns xAppHelper object.
 *         Returns Instance if already exists or creates new instance.
 */
xAppHelper* xAppHelper::getInstance(void)
{
    XAPPHELPER_LOG_DEBUG("get xAppHelper Instance without Param");
    if (NULL == m_pxAppHelperInstance)
    {
        XAPPHELPER_LOG_DEBUG("Creating new Instance of xAppHelper");
        m_pxAppHelperInstance = new xAppHelper();
        if (NULL != m_pxAppHelperInstance)
        {
            XAPPHELPER_LOG_INFO("Successfully Created NABInterface Instance");
        }
        else
        {
            XAPPHELPER_LOG_ERROR("Failed to Create xAppHelper Instance");
        }
    }
    else
    {
        XAPPHELPER_LOG_INFO("Return Existing Instance of xAppHelper");
    }
    return(m_pxAppHelperInstance);
}

/**
 * @brief  setInterfaceReqCB     xAppHelper Sets the calbacks for AFM to get no of Apps and App info.
 * @param  ptrInterface[out]     Structure of XappInterfaceV0 which hold the Callbacks
 * @return XAPPHELPER_STATUS_SUCCESS  on Success & XAPPHELPER_STATUS_FAILED  on failure.
 */
int32_t xAppHelper::setInterfaceReqCB(XAppInterfaceV0          *ptrInterface)
{
    XAPP_HELPER_API_STATUS retStatus = XAPPHELPER_STATUS_FAILED;

    do
    {
        if (false == isxAppHelperInitialised())
        {
            XAPPHELPER_LOG_INFO("xAppHelper is not yet initialized");
            break;
        }
        if (NULL == ptrInterface)
        {
            XAPPHELPER_LOG_ERROR("Input param is invalid");
            break;
        }
        ptrInterface->getNrApps    = xapp_get_number_of_apps;
        ptrInterface->getAppInfo   = xapp_get_app_info;

        /* Caching the feature, callbacks in class member for future reference */
        m_pAppInterface            = (XAppInterfaceV0*)ptrInterface;

        XAPPHELPER_LOG_DEBUG("Sucessfully set the callback for getNrApps %p and getAppInfo %p"
            ,m_pAppInterface->getNrApps,m_pAppInterface->getAppInfo);
        XAPPHELPER_LOG_INFO("Sucessfully set the Interface request callback");
        retStatus = XAPPHELPER_STATUS_SUCCESS;
    }while(false);

    if(XAPPHELPER_STATUS_SUCCESS != retStatus)
    {
        XAPPHELPER_LOG_ERROR("Failed to set the Callback for getNrApps and getAppInfo");
    }
    return retStatus;
}

/**
 * @brief  setAppInfoReqCB       Sets the request calbacks for AFM to
 *                               launch, exit, reset and settings change.
 * @param  ptrAppInfo[out]       Xapp_info which filled with callback function of Launch, Exit , reset, etc .
 * @param  nrApps                Number of supported Apps
 * @return XAPPHELPER_STATUS_SUCCESS  on Success & XAPPHELPER_STATUS_FAILED  on failure.
 */
int32_t xAppHelper::setAppInfoReqCB(Xapp_info *ptrAppInfo, uint8_t nrApps)
{
    XAPP_HELPER_API_STATUS retStatus = XAPPHELPER_STATUS_FAILED;
    do
    {
        if (false == isxAppHelperInitialised())
        {
            XAPPHELPER_LOG_INFO("xAppHelper is not yet initialized");
            break;
        }
        if ((NULL == ptrAppInfo) && (nrApps <= 0))
        {
            XAPPHELPER_LOG_ERROR("setAppInfoCB() Input param is invalid Unable to Launch App");
            break;
        }
        for (int index = 0; index < nrApps; index++)
        {
            ptrAppInfo[index].api.launchApp             = xapp_Launch;
            ptrAppInfo[index].api.requestAppState       = xapp_requestApplicationState;
            ptrAppInfo[index].api.resetApp              = xapp_reset;
            ptrAppInfo[index].api.keyEvent              = xapp_processKey;
            ptrAppInfo[index].api.settingsChanged       = xapp_settingsChanged;
            ptrAppInfo[index].api.sendPayload           = xapp_sendPayload;
            ptrAppInfo[index].api.systemResponse        = xapp_systemResponse;
            XAPPHELPER_LOG_DEBUG("Sucessfully set callback for launch,keyevent,reqAppStatesetting and sendpayload");
        }
        /* Caching the appname, version and callbacks in class member for future reference */
        m_pAppInfo  = ptrAppInfo;
        retStatus   = XAPPHELPER_STATUS_SUCCESS;
        XAPPHELPER_LOG_INFO("Sucessfully set the App Info callbacks for %d Apps with status:%d",nrApps,retStatus);
    }while(false);

    if(XAPPHELPER_STATUS_SUCCESS != retStatus)
    {
        XAPPHELPER_LOG_ERROR("Failed set the App Info callbacks for %d Apps with status:%d",nrApps,retStatus);
    }
    return retStatus;
}

/**
 * @brief  setOrClearAppsResponseCB     Sets the response calbacks which to notify AFM
 *                               of confirm launch, confirm exit, confirm reset and confirm settings change.
 * @param  pappName              name of the App.
 * @param  xAppResponseCB        Response callback function - for Launch, Exit , Notify, etc
 * @param  xAppRespType          Response type to indentify the callbacks
 * @param  xAppResCBReset        true Set the callback with NULL.
 * @return XAPPHELPER_STATUS_SUCCESS  on Success & XAPPHELPER_STATUS_FAILED  on failure.
 */
int32_t xAppHelper::setOrClearAppsResponseCB(const unsigned char *pappName,
                                                        txAppResponseCBList xAppResponseCB,
                                                        exAppResponseCBType xAppRespType,
                                                        bool xAppResCBReset)
{
    XAPP_HELPER_API_STATUS  retStatus       = XAPPHELPER_STATUS_FAILED;
    bool                    bResCBSetFlag   = false;
    std::string             appName         = std::string();

    XAPPHELPER_LOG_INFO("Entry bResCBSetFlag:%d",bResCBSetFlag);
    do
    {
        if (false == isxAppHelperInitialised())
        {
            XAPPHELPER_LOG_INFO("xAppHelper is not yet initialized");
            break;
        }
        if (NULL == pappName)
        {
            XAPPHELPER_LOG_INFO("AppName is NULL InValid Input Param");
            break;
        }
        appName = std::string((const char *)pappName);
        if (true == appName.empty())
        {
            XAPPHELPER_LOG_ERROR("AppName is empty unable to set Callbacks");
            break;
        }
        if ((XAPP_HELPER_RESP_TYPE_INVALID == xAppRespType) && \
                (XAPP_HELPER_RESP_TYPE_MAX > xAppRespType))
        {
            XAPPHELPER_LOG_ERROR("XApp Response type is not Valid");
            break;
        }
            /* Perform action based on the event id */
        switch(xAppRespType)
        {
            case XAPP_HELPER_RESP_TYPE_LAUNCH_CONFIRM:
            {
                if (true == xAppResCBReset)
                {
                    m_pAppResponseCBList[appName].m_notifyCb.confirmAppLaunch = NULL;
                    m_pAppResponseCBList[appName].m_notifyCb.exitApp          = NULL;
                    m_pAppResponseCBList[appName].m_notifyCb.keyProcessed     = NULL;
                    m_pAppResponseCBList[appName].m_notifyCb.settingsChanged  = NULL;
                    m_pAppResponseCBList[appName].m_notifyCb.confirmAppState  = NULL;
                    m_pAppResponseCBList[appName].m_notifyCb.systemRequest    = NULL;
                }
                else if ((NULL != xAppResponseCB.m_notifyCb.confirmAppLaunch) || \
                    (NULL != xAppResponseCB.m_notifyCb.exitApp) || \
                    (NULL != xAppResponseCB.m_notifyCb.keyProcessed) || \
                    (NULL != xAppResponseCB.m_notifyCb.settingsChanged) || \
                    (NULL != xAppResponseCB.m_notifyCb.confirmAppState) || \
                    (NULL != xAppResponseCB.m_notifyCb.systemRequest))
                {
                    m_pAppResponseCBList[appName].m_notifyCb.confirmAppLaunch = xAppResponseCB.m_notifyCb.confirmAppLaunch;
                    m_pAppResponseCBList[appName].m_notifyCb.exitApp          = xAppResponseCB.m_notifyCb.exitApp;
                    m_pAppResponseCBList[appName].m_notifyCb.keyProcessed     = xAppResponseCB.m_notifyCb.keyProcessed;
                    m_pAppResponseCBList[appName].m_notifyCb.settingsChanged  = xAppResponseCB.m_notifyCb.settingsChanged;
                    m_pAppResponseCBList[appName].m_notifyCb.confirmAppState  = xAppResponseCB.m_notifyCb.confirmAppState;
                    m_pAppResponseCBList[appName].m_notifyCb.systemRequest    = xAppResponseCB.m_notifyCb.systemRequest;
                    bResCBSetFlag = true;
                    XAPPHELPER_LOG_DEBUG("Set the callbacks for AppName: %s launch: %p,exit: %p Key: %p appstate: %p Setting: %p systemRequest: %p",
                                            appName.c_str(),
                                            m_pAppResponseCBList[appName].m_notifyCb.confirmAppLaunch,
                                            m_pAppResponseCBList[appName].m_notifyCb.exitApp,
                                            m_pAppResponseCBList[appName].m_notifyCb.keyProcessed,
                                            m_pAppResponseCBList[appName].m_notifyCb.confirmAppState,
                                            m_pAppResponseCBList[appName].m_notifyCb.settingsChanged,
                                            m_pAppResponseCBList[appName].m_notifyCb.systemRequest);
                }
            }
            break;

            case XAPP_HELPER_RESP_TYPE_SETTINGS_CONFIRM:
            {
                if (true == xAppResCBReset)
                {
                    m_pAppResponseCBList[appName].m_settingsCb.settingsChangeProcessed = NULL;
                }
                else if (NULL != xAppResponseCB.m_settingsCb.settingsChangeProcessed)
                {
                    m_pAppResponseCBList[appName].m_settingsCb.settingsChangeProcessed = \
                                        xAppResponseCB.m_settingsCb.settingsChangeProcessed;
                    XAPPHELPER_LOG_DEBUG("Set the callbacks for AppName:%s Settings CB : %p", appName.c_str(),
                                            m_pAppResponseCBList[appName].m_settingsCb.settingsChangeProcessed);
                    bResCBSetFlag = true;
                }
            }
            break;

            case XAPP_HELPER_RESP_TYPE_RESET_CONFIRM:
            {
                if (true == xAppResCBReset)
                {
                    m_pAppResponseCBList[appName].m_settingsCb.settingsChangeProcessed = NULL;
                }
                else if (NULL != xAppResponseCB.m_resetCb.confirmAppReset)
                {
                    m_pAppResponseCBList[appName].m_resetCb.confirmAppReset = xAppResponseCB.m_resetCb.confirmAppReset;
                    XAPPHELPER_LOG_DEBUG("Set the callbacks for AppName:%s Reset CB : %p", appName.c_str(),
                                            m_pAppResponseCBList[appName].m_resetCb.confirmAppReset);
                    bResCBSetFlag = true;
                }
            }
            break;

            case XAPP_HELPER_RESP_TYPE_PAYLOAD_CONFIRM:
            {
                if (true == xAppResCBReset)
                {
                    m_pAppResponseCBList[appName].m_settingsCb.settingsChangeProcessed = NULL;
                }
                else if (NULL != xAppResponseCB.m_payloadCb.payloadHandled)
                {
                    m_pAppResponseCBList[appName].m_payloadCb.payloadHandled = xAppResponseCB.m_payloadCb.payloadHandled;
                    XAPPHELPER_LOG_DEBUG("Set the callbacks for AppName:%s PayLoad CB : %p", appName.c_str(),
                                            m_pAppResponseCBList[appName].m_payloadCb.payloadHandled);
                    bResCBSetFlag = true;
                }
            }
            break;

            default:
            {
                XAPPHELPER_LOG_ERROR("Respose type is invlaid :%d",xAppRespType);
            }
            break;
        }
    }while(false);
    if ((bResCBSetFlag) || (xAppResCBReset))
    {
        retStatus       = XAPPHELPER_STATUS_SUCCESS;
        bResCBSetFlag   = false;
        XAPPHELPER_LOG_INFO("Sucessfully set the Response callbacck for %s App and CB type %d ",
                                 appName.c_str(),xAppRespType);
    }
    else if (XAPPHELPER_STATUS_SUCCESS != retStatus)
    {
        XAPPHELPER_LOG_ERROR("Failed to callbacck for %s App and CB type %d ", appName.c_str(),xAppRespType);
    }
    return retStatus;
}

/**
 * @brief  getAppsResponseCB     Gets the response calbacks for xapphelper to report back to AFM
 * @param  pappName              name of the App.
 * @param  xAppResponseCB[out]   Contians Response callback function of Launch, Exit , Reset, etc
 * @return XAPPHELPER_STATUS_SUCCESS  on Success & XAPPHELPER_STATUS_FAILED  on failure.
 */
int32_t xAppHelper::getAppsResponseCB(const unsigned char *pappName,
                                            txAppResponseCBList  &xAppResposeCB)
{
    XAPP_HELPER_API_STATUS  retStatus       = XAPPHELPER_STATUS_FAILED;
    std::string             appName         = std::string();

    do
    {
        if (false == isxAppHelperInitialised())
        {
            XAPPHELPER_LOG_INFO("xAppHelper is not yet initialized");
            break;
        }
        if (NULL == pappName)
        {
            XAPPHELPER_LOG_INFO("AppName is NULL InValid Input Param");
            break;
        }
        appName = std::string((const char *)pappName);
        if (true == appName.empty())
        {
            XAPPHELPER_LOG_ERROR("AppName is empty unable to get Callbacks");
            break;
        }

        auto pAppResponseCBIterator = m_pAppResponseCBList.find(appName);
        if (pAppResponseCBIterator != m_pAppResponseCBList.end())
        {
            XAPPHELPER_LOG_INFO("Got App Respose CB for App Name: %s", appName.c_str());
            xAppResposeCB = m_pAppResponseCBList[appName];

            XAPPHELPER_LOG_DEBUG("Got App Respose CB for App Name: %s launch:%p AppState:%p keyProcessed:%p exitApp:%p settingsChanged:%p systemRequest:%p",
                                    appName.c_str(),
                                    xAppResposeCB.m_notifyCb.confirmAppLaunch,
                                    xAppResposeCB.m_notifyCb.confirmAppState,
                                    xAppResposeCB.m_notifyCb.keyProcessed,
                                    xAppResposeCB.m_notifyCb.exitApp,
                                    xAppResposeCB.m_notifyCb.settingsChanged,
                                    xAppResposeCB.m_notifyCb.systemRequest);
            retStatus = XAPPHELPER_STATUS_SUCCESS;
        }
        if(XAPPHELPER_STATUS_SUCCESS != retStatus)
        {
            XAPPHELPER_LOG_ERROR("Failed to Get the App Respose CB for App Name: %s and status:%d ",appName.c_str(),retStatus);
        }
    }while(false);
    return retStatus;
}

