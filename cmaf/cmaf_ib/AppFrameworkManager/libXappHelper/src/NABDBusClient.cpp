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
 * NABDBusClient.cpp
 * ============================
 */
#include <pthread.h>
#include <syslog.h>
#include <unistd.h>
#include <cstring>
#include <errno.h>
#include <semaphore.h>
#include "xapp_helper_properties.h"
#include "xapp_helper.h"
#include "xAppHelperDebug.h"
#include "NABDBusClient.h"
#include "xAppHelperApi.h"
#ifdef __cplusplus
extern "C" {
#endif
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#include "safe_lib.h"
#ifdef __cplusplus
}
#endif
/*
 ******************************************************************************
 * List of Namespaces Used
 ******************************************************************************
 */
using namespace std;

/*
 ******************************************************************************
 * List of Static and Global Variables
 ******************************************************************************
 */
NABDBusClient* NABDBusClient::m_pDbusClientInstance = NULL;
static DBus::BusDispatcher  f_proxyDispatcher;
extern sem_t                fpxAppHelperSem;
extern bool                 fxAppNABInitStatus;

static const char* DBUS_CLIENT_PATH = "/synamedia/NAB/xAppService";
static const char* DBUS_CLIENT_NAME = "synamedia.NAB.xAppService";

/*
 ******************************************************************************
 * Function Definitions
 ******************************************************************************
 */

/**
 * @brief NABDBusClientThread - DBus Client thread function. Creates Dbus and waits for Api call and signal
 * @param param - param received from thread creation
 * @return NULL.
 */
void* NABDBusClientThread(void* param)
{
    DBus::_init_threading();

    DBus::default_dispatcher            = &f_proxyDispatcher;
    DBus::Connection    bus             = DBus::Connection::SessionBus();
    NABDBusClient*      f_NABDbusClient = NULL;
    XAPP_HELPER_API_STATUS    apiStatus = XAPPHELPER_STATUS_FAILED;
    int *pPriority = (int *)param;


    f_NABDbusClient = NABDBusClient::getInstance(bus,DBUS_CLIENT_PATH ,DBUS_CLIENT_NAME);
    if (f_NABDbusClient != NULL)
    {
        if (NULL == pPriority)
        {
            XAPPHELPER_LOG_ERROR("NABDBusClientThread() Invalid Thread Priority");
        }
        else
        {
            apiStatus = f_NABDbusClient->initialise(*pPriority);

            if (XAPPHELPER_STATUS_SUCCESS == apiStatus)
            {
                XAPPHELPER_LOG_INFO("Successfully Initialised NABDBusClient");
                fxAppNABInitStatus = true;
            }
            else
            {
                XAPPHELPER_LOG_ERROR("Failed to Initialise NABDBusClient, Status:0x%x", apiStatus);
                fxAppNABInitStatus = false;
            }
        }

        if (sem_post(&fpxAppHelperSem) != 0)
        {
            XAPPHELPER_LOG_ERROR("NABDBusClientThread() semaphore post/release failed, errno:%d",errno);
        }

        XAPPHELPER_LOG_INFO("NAB DBus Client Thread Entering in Loop for DBus Msgs \n");

        /* Wait for DBUS messages */
        f_proxyDispatcher.enter();

        /* Destroy Instance before exiting the DBUS communication also
         * it donest send/recive to XAPPHELPDBusTask.So safly deleting the Instance
         */
        delete f_NABDbusClient;
        f_NABDbusClient = NULL;
    }
    return NULL;
}

/**
 * @brief NABDBusClient - constructor function of NAB Dbus Client
 * @param connection      dbus connection
 * @param clientpath      dbus path
 * @param clientName      dbus Name
 * @return None.
 */
NABDBusClient::NABDBusClient(DBus::Connection &connection, const string& clientPath,const char* clientName)
    : DBus::ObjectProxy(connection, clientPath, clientName)
{
    XAPPHELPER_LOG_INFO( "NABDBusClient: Constructor with params: ");
}

/**
 * @brief ~NABDBusClinet is the default destructor for NABDBusClinet
 */
NABDBusClient::~NABDBusClient()
{
    XAPPHELPER_LOG_INFO("NABDBusClient Destructor: Object destroyed");
    m_pDbusClientInstance = NULL;
}

/**
 * @brief initialise    Initialise NAB Client Interface & also sets the NAB Client thread priorities.
 * @param priority      Thread priority to be used for NAB Client threads.
 * @return XAPPHELPER_STATUS_SUCCESS on Success & XAPPHELPER_STATUS_FAILED on failure.
 */
int32_t NABDBusClient::initialise(const int32_t& priority)
{
    XAPP_HELPER_API_STATUS  retStatus = XAPPHELPER_STATUS_FAILED;

    XAPPHELPER_LOG_DEBUG(" Request to initialise NAB DBUS Server with priority :%d", priority);
    retStatus = ((xAppService_proxy*)this)->initialise(priority);
    if (XAPPHELPER_STATUS_SUCCESS != retStatus)
    {
        XAPPHELPER_LOG_ERROR("Failed to initialise NAB DBUS Server with retStatus :%d", retStatus);
    }
    else
    {
        XAPPHELPER_LOG_INFO("Successfully initialised NAB DBUS Server with retStatus :%d", retStatus);
    }
    return retStatus;
}

/**
 * @brief terminate - Terminates NAB Client Interface .
 * @param  None.
 * @return XAPPHELPER_STATUS_SUCCESS on Success & XAPPHELPER_STATUS_FAILED on failure.
 */
int32_t NABDBusClient::terminate(void)
{
    XAPP_HELPER_API_STATUS  retStatus = XAPPHELPER_STATUS_FAILED;
    XAPPHELPER_LOG_DEBUG(" Request to terminate NAB DBUS Server");
    retStatus = ((xAppService_proxy*)this)->terminate();
    if (XAPPHELPER_STATUS_SUCCESS != retStatus)
    {
        XAPPHELPER_LOG_ERROR("Failed to terminate NAB DBUS Server with retStatus :%d", retStatus);
    }
    else
    {
        XAPPHELPER_LOG_INFO("Successfully terminate NAB DBUS Server with retStatus :%d", retStatus);
    }
    return retStatus;
}

/**
 * @brief  getInstance gets Singleton instance of NABDBusClient.
 * @param  connection            Object to DBus Connection.
 * @param  clientPath            DBus Client Path.
 * @param  clientName            DBus Client Name.
 * @return Returns NABDBusClient object.
 *         Returns Instance if already exists or creates new instance.
 */
NABDBusClient* NABDBusClient::getInstance(DBus::Connection &connection,
                                                const string& clientPath,
                                                const char* clientName)
{
    XAPPHELPER_LOG_INFO("Creating NAB DBus Server Instance for path %s", clientName);

    if (NULL == m_pDbusClientInstance)
    {
        XAPPHELPER_LOG_INFO("Creating new Instance of NABDBusClient");

        /* Check if DBus Connection Path is Valid */
        if ((false == clientPath.empty()) && (NULL != clientName))
        {
            m_pDbusClientInstance = new NABDBusClient(connection, clientPath, clientName);

            if (NULL != m_pDbusClientInstance)
            {
                XAPPHELPER_LOG_INFO("Successfully Created NABDBusClient Instance");
            }
            else
            {
                XAPPHELPER_LOG_ERROR("Failed to Create NABDBusClient Instance");
            }
        }
        else
        {
            XAPPHELPER_LOG_ERROR("Invalid DBUS client Path");
        }
    }
    else
    {
        XAPPHELPER_LOG_INFO("Return Existing Instance of NABDBusClient");
    }

    return(m_pDbusClientInstance);
}

/**
 * @brief  getNABDBusClientInstance  NABDBusClient instance
 * @return Returns NABDBusClient object.Returns Instance if already exists
 */
NABDBusClient* NABDBusClient::getNABDBusClientInstance()
{
    return m_pDbusClientInstance;
}

/**
 * @brief getInterfaceVersions   get interface supported version from NAB server.
 * @param  versions              INTERFACE version is returned.
 * @param  status                success and failure status..
 * @return None
 */
void NABDBusClient::getInterfaceVersions(uint32_t &versions, int32_t &status)
{
    XAPPHELPER_LOG_DEBUG(" Request NAB Server to get getInterfaceVersions");
    ((xAppService_proxy*)this)->getInterfaceVersions(versions, status);
    if (XAPPHELPER_STATUS_SUCCESS != status)
    {
        XAPPHELPER_LOG_ERROR(" Failed to Get Interface Ver: 0x%x status:%d",versions,status);
    }
    else
    {
        XAPPHELPER_LOG_INFO(" Successfully Got Interface Ver: 0x%x status:%d",versions,status);
    }
}

/**
 * @brief getInterfaceFeature    get features supported for the requested interface version supported by NAB.
 * @param  interfaceVersion      interface version for which supported feature list is returned.
 * @param  features              supported features
 * @param  status                success and failure status.
 * @return None.
 */
void NABDBusClient::getInterfaceFeature(uint32_t interfaceVersion, uint32_t &features, int32_t &status)
{
    XAPPHELPER_LOG_DEBUG(" Request NAB Server to get Interface feature for Ver: 0x%x",interfaceVersion);
    ((xAppService_proxy*)this)->getInterfaceFeature(interfaceVersion,features,status);
    if (XAPPHELPER_STATUS_SUCCESS != status)
    {
        XAPPHELPER_LOG_ERROR(" Failed to Get feature for Interface Ver: 0x%x with status:%d",interfaceVersion,status);
    }
    else
    {
        XAPPHELPER_LOG_INFO(" Successfully got the feature %d for Interface Ver: 0x%x status:%d",
                                        features,interfaceVersion,status);
    }
}

/**
 * @brief getNumberOfApps()      get Number of supported apps.
 * @param nrApps                 no of supported Apps.
 * @param  status                success and failure status..
 * @return None
 */
void NABDBusClient::getNumberOfApps(uint8_t& nrApps, int32_t& status)
{
    XAPPHELPER_LOG_DEBUG(" Request NAB Server to get getNumberOfApps");
    ((xAppService_proxy*)this)->getNumberOfApps(nrApps, status);
    if (XAPPHELPER_STATUS_SUCCESS != status)
    {
        XAPPHELPER_LOG_ERROR(" Failed to get no of Apps with status:%d",status);
    }
    else
    {
        XAPPHELPER_LOG_INFO(" Successfully got no of Apps %d and status:%d",nrApps,status);
    }
}

/**
 * @brief  getAppInfo            get Application's name, version and metadata for the given no of Apps.
 * @param  pAppInfoList          populates App info like AppName, AppVer, AppMetaData etc.,.
 * @param  nrApps                No of supported Apps
 * @param  status                Success and failure status..
 * @return                       None
 */
void NABDBusClient::getAppInfo(Xapp_info *pAppInfoList, uint8_t nrApps, int32_t& status)
{
    std::vector<string>     vAppNames        = std::vector<string>();
    std::vector<string>     vAppVersions     = std::vector<string>();
    std::vector<string>     vAppMetadatas    = std::vector<string>();
    size_t                  strLength        = 0;
    errno_t                 safeCStatus      = EOK;

    XAPPHELPER_LOG_DEBUG(" Request NAB Server to get App Info for %d no of apps", nrApps);

    ((xAppService_proxy*)this)->getAppInfo(nrApps, vAppNames,vAppVersions,vAppMetadatas,status);
    if(XAPPHELPER_STATUS_FAILED != status)
    {
        for(int index=0; index < nrApps; index++)
        {
            if (true !=vAppNames[index].empty())
            {
                strLength = vAppNames[index].length();
                safeCStatus = strncpy_s((char*)pAppInfoList->appName,XAPP_MAX_APP_NAME_SIZE,vAppNames[index].c_str(),strLength);
                if (safeCStatus != EOK)
                {
                    XAPPHELPER_LOG_ERROR( "Failed to copy the AppName using SafeC strncpy_s status: %d", safeCStatus);
                    break;
                }
                XAPPHELPER_LOG_DEBUG(" Got AppName from NAB Server AppName:%s", pAppInfoList->appName);
            }
            if (true !=vAppVersions[index].empty())
            {
                strLength = vAppVersions[index].length();
                safeCStatus = strncpy_s((char*)pAppInfoList->appVersion,(strLength + 1),vAppVersions[index].c_str(),strLength);
                if (safeCStatus != EOK)
                {
                    XAPPHELPER_LOG_ERROR( "Failed to copy the AppName ver using SafeC strncpy_s status: %d", safeCStatus);
                    break;
                }
                XAPPHELPER_LOG_DEBUG(" Got App Version from NAB Server vAppVersions:%s", pAppInfoList->appVersion);
            }
            if (true !=vAppMetadatas[index].empty())
            {
                strLength = vAppMetadatas[index].length();
                strncpy_s((char*)pAppInfoList->appMetadata,(strLength + 1),vAppMetadatas[index].c_str(),strLength);
                if (safeCStatus != EOK)
                {
                    XAPPHELPER_LOG_ERROR( "Failed to copy the AppName metadata using SafeC strncpy_s status: %d", safeCStatus);
                    break;
                }
                XAPPHELPER_LOG_DEBUG(" Got App Metadata from NAB Server Ap pMetadata:%s", pAppInfoList->appMetadata);
            }
            pAppInfoList++;
        }
    }
    else
    {
        XAPPHELPER_LOG_ERROR(" Failed to get no of Apps From NAB server and status:%d",status);
    }
}

/**
 * @brief  launchApp             trigger to launch application in specified state
 * @param  pAppName              name of the app.
 * @param  appState              application to be started in appState
 * @param  pLocation             location of the application image
 * @param  pLaunchParams         launch parameters provided to application
 * @return XAPPHELPER_STATUS_SUCCESS on Success & XAPPHELPER_STATUS_FAILED on failure.
 */
int32_t NABDBusClient::launchApp(const unsigned char *pAppName,
                                     uint32_t appState,
                                     const unsigned char *pLocation,
                                     const unsigned char *pLaunchParams)
{
    XAPP_HELPER_API_STATUS  retStatus       = XAPPHELPER_STATUS_FAILED;
    std::string             appName         = std::string();
    std::string             location        = std::string();
    std::string             launchParams    = std::string();

    if ( (NULL != pAppName) && (NULL != pLocation) )
    {
        appName         = std::string((const char*)pAppName);
        location        = std::string((const char*)pLocation);
        launchParams    = std::string((const char*)pLaunchParams);
        XAPPHELPER_LOG_INFO("launchApp appState:%d pAppName:%s pLocation:%s pLaunchParams:%s",
                                        appState, appName.c_str(), location.c_str(), launchParams.c_str());
        retStatus = ((xAppService_proxy*)this)->launchApp(appName, appState, location, launchParams);

        if (XAPPHELPER_STATUS_SUCCESS != retStatus)
        {
            XAPPHELPER_LOG_ERROR("Failed to launch %s App with retStatus :%d",appName.c_str(),retStatus);
        }
        else
        {
            XAPPHELPER_LOG_INFO("Successfully launched %s App with retStatus :%d",appName.c_str(),retStatus);
        }
    }
    return retStatus;
}

/**
 * @brief requestApplicationState - Move application to specified state, invoke.
 * @param  pAppName              application name
 * @param  pAppParams            application specific parameters
 * @param  appState              application to be moved to appState
 * @param  reason                reason for change in state
 * @return XAPPHELPER_STATUS_SUCCESS on Success & XAPPHELPER_STATUS_FAILED on failure.
 */
int32_t NABDBusClient::requestApplicationState(const unsigned char *pAppName,
                                                        const unsigned char *pAppParams,
                                                        const uint32_t& appState,
                                                        const uint32_t& reason)
{
    XAPP_HELPER_API_STATUS  retStatus   = XAPPHELPER_STATUS_FAILED;
    std::string             appName     = std::string();
    std::string             appParams   = std::string();
    if ((NULL != pAppName) && (NULL != pAppParams))
    {
        appName     = std::string((const char*)pAppName);
        appParams   = std::string((const char*)pAppParams);
        XAPPHELPER_LOG_INFO("Request App State with param appState:%d reason:%d pAppName:%s pAppParams:%s",
                                        appState, reason, appName.c_str(), appParams.c_str());
        retStatus   = ((xAppService_proxy*)this)->requestApplicationState(appName, appParams, appState, reason);

        if (XAPPHELPER_STATUS_SUCCESS != retStatus)
        {
            XAPPHELPER_LOG_ERROR("Failed to move Request Appstate for %s App with retStatus :%d",
                                    appName.c_str(),retStatus);
        }
        else
        {
            XAPPHELPER_LOG_INFO("Successfully moved to Request Appstate for %s App with retStatus :%d",
                                        appName.c_str(),retStatus);
        }
    }
    return retStatus;
}
/**
 * @brief  processKey            keys passed to NAB server application.
 * @param  pAppName              application name
 * @param  key                   key code sent to application
 * @param  downFlag              key up or down notification
 * @return XAPPHELPER_STATUS_SUCCESS on Success & XAPPHELPER_STATUS_FAILED on failure.
 */
int32_t NABDBusClient::processKey(const unsigned char *pAppName,
                                        const uint32_t& key,
                                        const uint8_t& downFlag)
{
    XAPP_HELPER_API_STATUS  retStatus   = XAPPHELPER_STATUS_FAILED;
    std::string             appName     = std::string();

    if (NULL != pAppName)
    {
        appName = std::string((const char *)pAppName);
        XAPPHELPER_LOG_DEBUG("Post the Key to NAB server for pAppName:%s with key value :%d and repeat flag:%d ",
                                        appName.c_str(), key, downFlag);
        retStatus = ((xAppService_proxy*)this)->processKey(appName, key, downFlag);
        if (XAPPHELPER_STATUS_SUCCESS != retStatus)
        {
            XAPPHELPER_LOG_ERROR("Failed to post the key to NAB server for %s App with status :%d",
                                            pAppName,retStatus);
        }
        else
        {
            XAPPHELPER_LOG_INFO("Successfully moved to Request Appstate for %s App with Status :%d",
                                        appName.c_str(),retStatus);
        }
    }
    return retStatus;
}

/**
 * @brief settingsChanged        setting changes to be passed to NAB application.
 * @param  pAppName              application name
 * @param  psettingName          setting name changed
 * @param  psettingValue         setting value changed
 * @return XAPPHELPER_STATUS_SUCCESS on Success & XAPPHELPER_STATUS_FAILED on failure.
 */
int32_t NABDBusClient::settingsChanged(const unsigned char *pAppName,
                                                const unsigned char *psettingName,
                                                const unsigned char *psettingValue)
{
    XAPP_HELPER_API_STATUS  retStatus       = XAPPHELPER_STATUS_FAILED;
    std::string             appName         = std::string();
    std::string             settingName     = std::string();
    std::string             settingValue    = std::string();

    if ((NULL != pAppName) && (NULL != psettingName) && (NULL != psettingValue))
    {
        appName         = std::string((const char *)pAppName);
        settingName     = std::string((const char *)psettingName);
        settingValue    = std::string((const char *)psettingValue);
        XAPPHELPER_LOG_DEBUG("settingsChanged pAppName:%s psettingName:%s psettingValue:%s ",
                                        appName.c_str(), settingName.c_str(), settingValue.c_str());
        retStatus = ((xAppService_proxy*)this)->settingsChanged(appName, settingName,settingValue);

        if (XAPPHELPER_STATUS_SUCCESS != retStatus)
        {
                XAPPHELPER_LOG_ERROR("Failed to change the settings by NAB Server for %s App with status: %d",
                                        appName.c_str(),retStatus);
        }
        else
        {
                XAPPHELPER_LOG_INFO("Successfully changed settings by NAB Server for %s App with status: %d",
                                        appName.c_str(),retStatus);
        }
    }
    return retStatus;
}

/**
 * @brief sendPayload              sending application specific data like Launch Param Update/Custom Message.
 * @param  pAppName                application name
 * @param  pPpayloadType           type of payload data
 * @param  payloadSize             size of payload
 * @param  pPayload                payload data
 * @return XAPPHELPER_STATUS_SUCCESS on Success & XAPPHELPER_STATUS_FAILED on failure.
 */
int32_t NABDBusClient::sendPayload(const unsigned char *pAppName, const unsigned char *pPayloadType,
                             uint32_t payloadSize, const unsigned char *pPayload)
{
    XAPP_HELPER_API_STATUS  retStatus       = XAPPHELPER_STATUS_FAILED;
    std::string             payloadType     = std::string();
    std::string             payload         = std::string();
    std::string             appName         = std::string();

    if ((NULL != pAppName) && (NULL != pPayloadType) && (NULL != pPayload) && (0 < payloadSize))
    {
        appName         = std::string((const char *)pAppName);
        payloadType     = std::string((const char *)pPayloadType);
        payload         = std::string((const char *)pPayload);
        XAPPHELPER_LOG_DEBUG("sendPayload pAppName: %s payloadSize: %d \n pPayloadType: %s \n pPayload: %s ",
                                        appName.c_str(), payloadSize, payloadType.c_str(), payload.c_str());
        retStatus = ((xAppService_proxy*)this)->sendPayload(appName, payloadType,payloadSize,payload);

        if (XAPPHELPER_STATUS_SUCCESS != retStatus)
        {
            XAPPHELPER_LOG_ERROR("Failed to change the sendPayload by NAB Server for %s App with status: %d",
                                    appName.c_str(),retStatus);
        }
        else
        {
            XAPPHELPER_LOG_INFO("Successfully updated the payload by NAB Server for %s App with status: %d",
                                    appName.c_str(),retStatus);
        }
    }
    return retStatus;
}

 /**
  * @brief systemResponse    system response for given request reqType.
  * @param pAppName          Pre-integrated Application Identifier.
  * @param pReqType          request type
  * @param pRespInfo         response information
  * @param pRespStatus       error status: success/failure
  * @param  pErrMessage      error string on pRespStatus failure
  * @retuns - XAPPHELPER_STATUS_SUCCESS/XAPPHELPER_STATUS_FAILED
 */
int32_t NABDBusClient::systemResponse(const unsigned char *pAppName,
                                         const unsigned char *pReqType,
                                         const unsigned char *pRespInfo,
                                         const unsigned char *pRespStatus,
                                         const unsigned char *pErrMessage)
{
    XAPP_HELPER_API_STATUS  status= XAPPHELPER_STATUS_FAILED;
    std::string             appName     = std::string();
    std::string             reqType     = std::string();
    std::string             respInfo    = std::string();
    std::string             respStatus  = std::string();
    std::string             errMessage  = std::string();

    if ((NULL != pAppName) || (NULL != pReqType) || (NULL != pRespStatus))
    {
        appName     = std::string((const char *)pAppName);
        reqType     = std::string((const char *)pReqType);
        respInfo    = std::string((const char *)pRespInfo);
        respStatus  = std::string((const char *)pRespStatus);
        errMessage  = std::string((const char *)pErrMessage);

        status = ((xAppService_proxy*)this)->systemResponse(appName, reqType, respInfo, respStatus, errMessage);

        if (XAPPHELPER_STATUS_SUCCESS != status)
        {
            XAPPHELPER_LOG_ERROR("systemResponse by NAB Server failed for %s App and %s request type with Status: %d",
                                    appName.c_str(), reqType.c_str(), status);
        }
        else
        {
            XAPPHELPER_LOG_INFO("Successfully called systemResponse to NAB Server for %s App and %s request typewith pStatus: %d",
                                    appName.c_str(), reqType.c_str(), status);
        }
    }
    return status;
}

/**
 * @brief resetApp               trigger to reset application data.
 * @param  pappName              application name
 * @return XAPPHELPER_STATUS_SUCCESS on Success & XAPPHELPER_STATUS_FAILED on failure.
 */
int32_t NABDBusClient::resetApp (const unsigned char *pAppName)
{
    XAPP_HELPER_API_STATUS  retStatus   = XAPPHELPER_STATUS_FAILED;
    std::string             appName     = std::string();

    if (NULL != pAppName)
    {
        appName = std::string((const char *)pAppName);
        XAPPHELPER_LOG_INFO("Request resetApp for pAppName:%s", appName.c_str());
        retStatus = ((xAppService_proxy*)this)->resetApp(appName);

        if (XAPPHELPER_STATUS_SUCCESS != retStatus)
        {
            XAPPHELPER_LOG_ERROR("Failed to reset the %s app by NAB Server with status:%d", appName.c_str(),retStatus);
        }
        else
        {
            XAPPHELPER_LOG_INFO("Successfully reset the %s app by NAB Server with status:%d", appName.c_str(),retStatus);
        }
    }
    return retStatus;
}

/**
 * @brief systemRequest() - request to retrieve or validate information on system
 * @param appName         - application name
 * @param reqType         - request type.
 * @param reqInfo         - information for request type.
 */
void NABDBusClient::systemRequest(const std::string& appName,
                                        const std::string& reqType,
                                        const std::string& reqInfo)
{
    unsigned char locAppName[XAPP_MAX_APP_NAME_SIZE];
    unsigned char locReqType[XAPPHELPER_SYSTEM_REQUEST_MAX_REQ_TYPE_SIZE];
    unsigned char locReqInfo[XAPPHELPER_SYSTEM_REQUEST_MAX_REQ_INFO_SIZE];
    size_t          strLength = 0;
    errno_t         safeCStatus = EOK;
    XAPP_HELPER_API_STATUS status   = XAPPHELPER_STATUS_FAILED;

    do
    {
        if (true == appName.empty() || true == reqType.empty() || true == reqInfo.empty())
        {
            XAPPHELPER_LOG_ERROR( "Failed to trigger systemRequest due to invalid input (appName/reqType/reqInfo)");
            break;
        }

        safeCStatus = memset_s(locAppName, XAPP_MAX_APP_NAME_SIZE, 0, XAPP_MAX_APP_NAME_SIZE );
        if (safeCStatus != EOK)
        {
            XAPPHELPER_LOG_ERROR( "Safec memset_s Call got failed status: %d", safeCStatus);
            break;
        }

        strLength = appName.length();
        safeCStatus = strncpy_s((char*)locAppName,XAPP_MAX_APP_NAME_SIZE,appName.c_str(),strLength);
        if (safeCStatus != EOK)
        {
            XAPPHELPER_LOG_ERROR( "Failed to copy the AppName using SafeC strncpy_s status: %d", safeCStatus);
            break;
        }

        safeCStatus = memset_s(locReqType, XAPPHELPER_SYSTEM_REQUEST_MAX_REQ_TYPE_SIZE, 0,
                                                    XAPPHELPER_SYSTEM_REQUEST_MAX_REQ_TYPE_SIZE);
        if (safeCStatus != EOK)
        {
            XAPPHELPER_LOG_ERROR( "Safec memset_s Call got failed status: %d", safeCStatus);
            break;
        }

        strLength = reqType.length();
        safeCStatus = strncpy_s((char*)locReqType, XAPPHELPER_SYSTEM_REQUEST_MAX_REQ_TYPE_SIZE,
                                                    reqType.c_str(),strLength);
        if (safeCStatus != EOK)
        {
            XAPPHELPER_LOG_ERROR( "Failed to copy the reqType using SafeC strncpy_s status: %d", safeCStatus);
            break;
        }

        safeCStatus = memset_s(locReqInfo, XAPPHELPER_SYSTEM_REQUEST_MAX_REQ_INFO_SIZE, 0,
                                                    XAPPHELPER_SYSTEM_REQUEST_MAX_REQ_INFO_SIZE);
        if (safeCStatus != EOK)
        {
            XAPPHELPER_LOG_ERROR( "Safec memset_s Call got failed status: %d", safeCStatus);
            break;
        }

        strLength = reqInfo.length();
        safeCStatus = strncpy_s((char*)locReqInfo, XAPPHELPER_SYSTEM_REQUEST_MAX_REQ_INFO_SIZE,
                                                                    reqInfo.c_str(),strLength);
        if (safeCStatus != EOK)
        {
            XAPPHELPER_LOG_ERROR( "Failed to copy the reqInfo using SafeC strncpy_s status: %d", safeCStatus);
            break;
        }

        status = xapp_systemRequest(locAppName,locReqType, locReqInfo);
        XAPPHELPER_LOG_INFO("xapp_systemRequests returned status: %d for appname: %s for ReqType:%s for ReqInfo:%s",
                                                            status, locAppName, locReqType, locReqInfo);
    } while(false);
    return;
}

/**
 * @brief confirmAppLaunch       Callback that confirms Pre-integrated OTT App Launched
 * @param appName                Name of the App
 * @param appState               State of the App
 * return                        None
 */
void NABDBusClient::confirmAppLaunch(const std::string& appName,
                                            const uint32_t& appState)
{
    unsigned char   locAppName[XAPP_MAX_APP_NAME_SIZE];
    size_t          strLength = 0;
    errno_t         safeCStatus = EOK;

    do
    {
        if (true == appName.empty())
        {
            XAPPHELPER_LOG_ERROR( "Failed to trigger confirm launch due to AppName is Empty" );
            break;
        }
        strLength = appName.length();
        if (XAPP_MAX_APP_NAME_SIZE < strLength)
        {
            XAPPHELPER_LOG_ERROR("Failed to trigger Confirm launch due to String Length: %lu exceeds", strLength);
            break;
        }
        safeCStatus = memset_s(locAppName, XAPP_MAX_APP_NAME_SIZE, 0, XAPP_MAX_APP_NAME_SIZE );
        if (safeCStatus != EOK)
        {
            XAPPHELPER_LOG_ERROR( "Safec memset_s call got failed status: %d", safeCStatus);
            break;
        }
        safeCStatus = strncpy_s((char*)locAppName,XAPP_MAX_APP_NAME_SIZE,appName.c_str(),strLength);
        if (safeCStatus != EOK)
        {
            XAPPHELPER_LOG_ERROR( "Failed to copy the AppName using SafeC strncpy_s status: %d", safeCStatus);
            break;
        }
        XAPPHELPER_LOG_INFO( "Successfully Triggered confirm App Launch for %s App with state: %d", locAppName,appState);
        xapp_confirmAppLaunch(locAppName,appState);
    } while (false);
    return;
}

/**
 * @brief confirmApplicationState Callback that confirms Pre-integrated OTT App State
 * @param appName                Name of the App
 * @param appState               State of the Pre-integrated OTT App moved.
 * @param reason                 Reason for Pre-integrated OTT App Exit.
 * return                        None
 */
void NABDBusClient::confirmApplicationState(const std::string& appName,
                                                        const uint32_t& appState,
                                                        const uint32_t& reason)
{
    unsigned char   locAppName[XAPP_MAX_APP_NAME_SIZE];
    size_t          strLength = 0;
    errno_t         safeCStatus = EOK;

    do
    {
        if (true == appName.empty())
        {
            XAPPHELPER_LOG_ERROR( "Failed to trigger confirm app state chg due to AppName is Empty" );
            break;
        }
        strLength = appName.length();
        if (XAPP_MAX_APP_NAME_SIZE < strLength)
        {
            XAPPHELPER_LOG_ERROR("Failed to trigger Confirm app state chg due to String Length: %lu exceeds", strLength);
            break;
        }
        safeCStatus = memset_s(locAppName, XAPP_MAX_APP_NAME_SIZE, 0, XAPP_MAX_APP_NAME_SIZE );
        if (safeCStatus != EOK)
        {
            XAPPHELPER_LOG_ERROR( "Safec memset_s Call got failed status: %d", safeCStatus);
            break;
        }
        safeCStatus = strncpy_s((char*)locAppName,XAPP_MAX_APP_NAME_SIZE,appName.c_str(),strLength);
        if (safeCStatus != EOK)
        {
            XAPPHELPER_LOG_ERROR( "Failed to copy the AppName using SafeC strncpy_s status: %d", safeCStatus);
            break;
        }
        XAPPHELPER_LOG_DEBUG("confirm app state chg trigger with AppName: %s, State: %d Reason: %d",
                                                                        locAppName,appState,reason);
        XAPPHELPER_LOG_INFO( "Successfully Triggered confirm App app state chg  for %s App", locAppName);
        xapp_confirmApplicationState(locAppName,appState,reason);
    } while (false);
    return;
}

/**
 * @brief confirmAppExit Callback that confirms Pre-integrated OTT App Exit
 * @param appName                Name of the Pre-integrated OTT App.
 * @param appState               State of the Pre-integrated OTT App to be moved into while launching.
 * @param reason                 Reason for Pre-integrated OTT App Exit.
 * @param description            Exit reason description.
 * return                        None
 */
void NABDBusClient::confirmAppExit(const std::string& appName,
                                            const uint32_t& appState,
                                            const uint32_t& reason,
                                            const std::string& description)
{
    unsigned char   locAppName[XAPP_MAX_APP_NAME_SIZE];
    unsigned char   locDescription[XAPP_MAX_DESCRIPTION_SIZE];
    size_t          strLength = 0;
    errno_t         safeCStatus = EOK;

    XAPPHELPER_LOG_DEBUG( "confirm App Exit called for appName: %s \n description: %s ",
                                        appName.c_str(),description.c_str());
    do
    {
        if (true == appName.empty())
        {
            XAPPHELPER_LOG_ERROR( "Failed to trigger confirm app exit due to Input Param is invalid" );
            break;
        }
        if (XAPP_MAX_APP_NAME_SIZE < appName.length())
        {
            XAPPHELPER_LOG_ERROR("Failed to trigger confirm app exit due to String Length: %lu exceeds", strLength);
            break;
        }
        safeCStatus = memset_s(locAppName, XAPP_MAX_APP_NAME_SIZE, 0, XAPP_MAX_APP_NAME_SIZE);
        if (safeCStatus != EOK)
        {
            XAPPHELPER_LOG_ERROR( "Safec memset_s Call got failed for AppName: %s and status: %d",
                                                                        appName.c_str(), safeCStatus);
            break;
        }
        strLength = appName.length();
        safeCStatus = strncpy_s((char*)locAppName,XAPP_MAX_APP_NAME_SIZE,appName.c_str(),strLength);
        if (safeCStatus != EOK)
        {
            XAPPHELPER_LOG_ERROR( "Failed to copy the AppName using SafeC strncpy_s status: %d", safeCStatus);
            break;
        }
        safeCStatus = memset_s(locDescription, XAPP_MAX_DESCRIPTION_SIZE, 0, XAPP_MAX_DESCRIPTION_SIZE);
        if (safeCStatus != EOK)
        {
            XAPPHELPER_LOG_ERROR( "Safec memset_s Call got failed for Description and status: %d", safeCStatus);
            break;
        }
        /* description is optional even empty data can receive from NAB */
        if (true != description.empty())
        {
            if (XAPP_MAX_DESCRIPTION_SIZE < description.length())
            {
                XAPPHELPER_LOG_ERROR("Failed to trigger confirm app exit due to String Length: %lu exceeds", strLength);
                break;
            }
            strLength = description.length();
            safeCStatus = strncpy_s((char*)locDescription,XAPP_MAX_DESCRIPTION_SIZE,description.c_str(),strLength);
            if (safeCStatus != EOK)
            {
                XAPPHELPER_LOG_ERROR( "Failed to copy the description using SafeC strncpy_s status: %d", safeCStatus);
                break;
            }
        }
        XAPPHELPER_LOG_DEBUG("confirm confirm app exit trigger with AppName: %s description: %s state:%d reason:%d",
                                                                        locAppName,locDescription,appState,reason);
        XAPPHELPER_LOG_INFO( "Successfully Triggered confirm app exit for %s App", locAppName);
        xapp_confirmAppExit(locAppName,appState,reason,locDescription);
    } while (false);
    return;
}

/**
 * @brief confirmAppReset Callback that confirms Pre-integrated OTT App was reset.
 * @param appName                Name of the Pre-integrated OTT App.
 * return                        None
 */
void NABDBusClient::confirmAppReset(const std::string& appName)
{
    unsigned char   locAppName[XAPP_MAX_APP_NAME_SIZE];
    size_t          strLength = 0;
    errno_t         safeCStatus = EOK;

    XAPPHELPER_LOG_DEBUG( "confirm App Reset called for appName: %s ",appName.c_str());
    do
    {
        if (true == appName.empty())
        {
            XAPPHELPER_LOG_ERROR( "Failed to trigger confirm app reset due to AppName is Empty");
            break;
        }
        strLength = appName.length();
        if (XAPP_MAX_APP_NAME_SIZE < strLength)
        {
            XAPPHELPER_LOG_ERROR("Failed to confirm app reset due to AppName Length: %lu exceeds", strLength);
            break;
        }
        safeCStatus = memset_s(locAppName, XAPP_MAX_APP_NAME_SIZE, 0, XAPP_MAX_APP_NAME_SIZE );
        if (safeCStatus != EOK)
        {
            XAPPHELPER_LOG_ERROR( "Safec memset_s for appname Call got failed status: %d", safeCStatus);
            break;
        }
        safeCStatus = strncpy_s((char*)locAppName,XAPP_MAX_APP_NAME_SIZE,appName.c_str(),strLength);
        if (safeCStatus != EOK)
        {
            XAPPHELPER_LOG_ERROR( "Failed to copy the AppName using SafeC strncpy_s status: %d", safeCStatus);
            break;
        }
        XAPPHELPER_LOG_INFO( "Successfully Triggered confirm app reset for %s App", locAppName);
        xapp_confirmAppReset(locAppName);
    } while (false);
    return;
}

/**
 * @brief confirmKeyProcessed Callback that confirms key is processed by Pre-integrated OTT App State.
 * @param appName                Name of the Pre-integrated OTT App.
 * @param key                    Value of the key processed.
 * return                        None
 */
void NABDBusClient::confirmKeyProcessed(const std::string& appName,
                                                const uint32_t& key)
{
    unsigned char   locAppName[XAPP_MAX_APP_NAME_SIZE];
    size_t          strLength = 0;
    errno_t         safeCStatus = EOK;

    do
    {
        if (true == appName.empty())
        {
            XAPPHELPER_LOG_ERROR( "Failed to trigger confirm  Key processed due to AppName is Empty" );
            break;
        }
        strLength = appName.length();
        if (XAPP_MAX_APP_NAME_SIZE < strLength)
        {
            XAPPHELPER_LOG_ERROR("Failed to confirm  Key processed due to appName Length: %lu exceeds", strLength);
            break;
        }
        safeCStatus = memset_s(locAppName, XAPP_MAX_APP_NAME_SIZE, 0, XAPP_MAX_APP_NAME_SIZE );
        if (safeCStatus != EOK)
        {
            XAPPHELPER_LOG_ERROR( "Safec memset_s Call got failed status: %d", safeCStatus);
            break;
        }
        safeCStatus = strncpy_s((char*)locAppName,XAPP_MAX_APP_NAME_SIZE,appName.c_str(),strLength);
        if (safeCStatus != EOK)
        {
            XAPPHELPER_LOG_ERROR( "Failed to copy the AppName using SafeC strncpy_s status: %d", safeCStatus);
            break;
        }
        XAPPHELPER_LOG_INFO( "Successfully Triggered confirm Key processed for %s App with key: %d", locAppName,key);
        xapp_confirmKeyProcessed(locAppName,key);
    } while (false);
    return;
}


/**
 * @brief confirmSettingsChanged callback that reports change in Pre-integrated OTT App setting
 * @param appName                name of the Pre-integrated OTT App.
 * @param settingName            name of the Pre-integrated OTT App setting.
 * @param settingValue           value of the Pre-integrated OTT App setting.
 * return                        None
 */
void NABDBusClient::confirmSettingsChanged(const std::string& appName,
                                                     const std::string& settingName,
                                                     const std::string& settingValue)
{
    unsigned char   locAppName[XAPP_MAX_APP_NAME_SIZE];
    unsigned char   locSettingName[XAPP_MAX_SETTING_NAME_SIZE];
    unsigned char   locSettingValue[XAPP_MAX_SETTING_VALUE_SIZE];
    size_t          strLength = 0;
    errno_t         safeCStatus = EOK;

    XAPPHELPER_LOG_DEBUG( "confirm setting chg called for appName: %s settingName:%s settingValue:%s \n ",
                        appName.c_str(),settingName.c_str(),settingValue.c_str());
    do
    {
        if ((true == appName.empty()) || (true == settingName.empty()) || (true == settingValue.empty()))
        {
            XAPPHELPER_LOG_ERROR( "Failed to trigger confirm setting chg due to Input Param is empty" );
            break;
        }
        if ((XAPP_MAX_APP_NAME_SIZE < appName.length()) || \
            (XAPP_MAX_SETTING_NAME_SIZE < settingName.length()) || \
            (XAPP_MAX_SETTING_VALUE_SIZE < settingValue.length()))
        {
            XAPPHELPER_LOG_ERROR("Failed to trigger confirm setting chg due to Input string length exceeds");
            break;
        }
        safeCStatus = memset_s(locAppName, XAPP_MAX_APP_NAME_SIZE, 0, XAPP_MAX_APP_NAME_SIZE );
        if (safeCStatus != EOK)
        {
            XAPPHELPER_LOG_ERROR( "Safec memset_s Call for Appname got failed status: %d", safeCStatus);
            break;
        }
        safeCStatus = memset_s(locSettingName, XAPP_MAX_SETTING_NAME_SIZE, 0, XAPP_MAX_SETTING_NAME_SIZE );
        if (safeCStatus != EOK)
        {
            XAPPHELPER_LOG_ERROR( "Safec memset_s Call for Setting name got failed status: %d", safeCStatus);
            break;
        }
        safeCStatus = memset_s(locSettingValue, XAPP_MAX_SETTING_VALUE_SIZE, 0, XAPP_MAX_SETTING_VALUE_SIZE );
        if (safeCStatus != EOK)
        {
            XAPPHELPER_LOG_ERROR( "Safec memset_s Call for setting value got failed status: %d", safeCStatus);
            break;
        }
        strLength = appName.length();
        safeCStatus = strncpy_s((char*)locAppName,XAPP_MAX_APP_NAME_SIZE,appName.c_str(),strLength);
        if (safeCStatus != EOK)
        {
            XAPPHELPER_LOG_ERROR( "Failed to copy the AppName using SafeC strncpy_s status: %d", safeCStatus);
            break;
        }
        XAPPHELPER_LOG_DEBUG( "confirm setting chg appName: %s", locAppName);
        strLength = settingName.length();
        safeCStatus = strncpy_s((char*)locSettingName,XAPP_MAX_SETTING_NAME_SIZE,settingName.c_str(),strLength);
        if (safeCStatus != EOK)
        {
            XAPPHELPER_LOG_ERROR( "Failed to copy the Setting name using SafeC strncpy_s status: %d", safeCStatus);
            break;
        }
        XAPPHELPER_LOG_DEBUG( "confirm setting chg SettingName: %s", locSettingName);

        strLength = settingValue.length();
        safeCStatus = strncpy_s((char*)locSettingValue,XAPP_MAX_SETTING_VALUE_SIZE,settingValue.c_str(),strLength);
        if (safeCStatus != EOK)
        {
            XAPPHELPER_LOG_ERROR( "Failed to copy the Setting name using SafeC strncpy_s status: %d", safeCStatus);
            break;
        }
        XAPPHELPER_LOG_DEBUG( "confirm setting chg SettingValue: %s", locSettingValue);
        XAPPHELPER_LOG_INFO( "Successfully Triggered confirm setting chg for %s App", locAppName);
        xapp_confirmSettingsChanged(locAppName,locSettingName,locSettingValue);
    }while (false);
    return;
}

/**
  * @brief reportAppSettingsChanged - Callback to report the App Setting Change.
  * @param appName      Name of the Pre-Integrated App.
  * @param settingName  Name of the Pre-Integrated App setting.
  * @param settingValue Value of the Pre-Integrated App setting.
 * return               None
  */
void NABDBusClient::reportAppSettingsChanged(const std::string& appName,
                                                        const std::string& settingName,
                                                        const std::string& settingValue)
{
    unsigned char   locAppName[XAPP_MAX_APP_NAME_SIZE];
    unsigned char   locSettingName[XAPP_MAX_SETTING_NAME_SIZE];
    unsigned char   locSettingValue[XAPP_MAX_SETTING_VALUE_SIZE];
    size_t          strLength = 0;
    errno_t         safeCStatus = EOK;

    XAPPHELPER_LOG_DEBUG( "confirm report app setting chg called for appName: %s settingName:%s settingValue:%s \n ",
                        appName.c_str(),settingName.c_str(),settingValue.c_str());
    do
    {
        if ((true == appName.empty()) || (true == settingName.empty()) || (true == settingValue.empty()))
        {
            XAPPHELPER_LOG_ERROR( "Failed to trigger report App settings due to Input Param is epmty" );
            break;
        }
        if ((XAPP_MAX_APP_NAME_SIZE < appName.length()) || \
            (XAPP_MAX_SETTING_NAME_SIZE < settingName.length()) || \
            (XAPP_MAX_SETTING_VALUE_SIZE < settingValue.length()))
        {
            XAPPHELPER_LOG_ERROR("Failed to trigger report App settings due to Input string length exceeds");
            break;
        }
        safeCStatus = memset_s(locAppName, XAPP_MAX_APP_NAME_SIZE, 0, XAPP_MAX_APP_NAME_SIZE );
        if (safeCStatus != EOK)
        {
            XAPPHELPER_LOG_ERROR( "Safec memset_s Call for Appname got failed status: %d", safeCStatus);
            break;
        }
        safeCStatus = memset_s(locSettingName, XAPP_MAX_SETTING_NAME_SIZE, 0, XAPP_MAX_SETTING_NAME_SIZE );
        if (safeCStatus != EOK)
        {
            XAPPHELPER_LOG_ERROR( "Safec memset_s Call for Setting name got failed status: %d", safeCStatus);
            break;
        }
        safeCStatus = memset_s(locSettingValue, XAPP_MAX_SETTING_VALUE_SIZE, 0, XAPP_MAX_SETTING_VALUE_SIZE );
        if (safeCStatus != EOK)
        {
            XAPPHELPER_LOG_ERROR( "Safec memset_s Call for setting value got failed status: %d", safeCStatus);
            break;
        }
        strLength = appName.length();
        safeCStatus = strncpy_s((char*)locAppName,XAPP_MAX_APP_NAME_SIZE,appName.c_str(),strLength);
        if (safeCStatus != EOK)
        {
            XAPPHELPER_LOG_ERROR( "Failed to copy the AppName using SafeC strncpy_s status: %d", safeCStatus);
            break;
        }
        XAPPHELPER_LOG_DEBUG( "report App settings appName: %s", locAppName);
        strLength = settingName.length();
        safeCStatus = strncpy_s((char*)locSettingName,XAPP_MAX_APP_NAME_SIZE,settingName.c_str(),strLength);
        if (safeCStatus != EOK)
        {
            XAPPHELPER_LOG_ERROR( "Failed to copy the Setting name using SafeC strncpy_s status: %d", safeCStatus);
            break;
        }
        XAPPHELPER_LOG_DEBUG( "report App settings SettingName: %s", locSettingName);
        strLength = settingValue.length();
        safeCStatus = strncpy_s((char*)locSettingValue,XAPP_MAX_SETTING_VALUE_SIZE,settingValue.c_str(),strLength);
        if (safeCStatus != EOK)
        {
            XAPPHELPER_LOG_ERROR( "Failed to copy the Setting value using SafeC strncpy_s status: %d", safeCStatus);
            break;
        }
        XAPPHELPER_LOG_DEBUG( "report App settings SettingValue: %s", locSettingValue);
        XAPPHELPER_LOG_INFO( "Successfully Triggered report App settings for %s App", locAppName);
        xapp_reportAppSettingsChanged(locAppName,locSettingName,locSettingValue);
    }while (false);
    return;
}

/**
 * @brief confirmPayloadHandled  Callback that confirms that Pre-Integrated OTT App has handled the Payload.
 * @param appName                Name of the Pre-Integrated OTT App.
 * @param payloadType            Type of the Payload sent to Pre-Integrated OTT App.
 * @param status                 Status of Payload Handling by Pre-Integrated OTT App.
 * @param failureReason          Reason incase of Failure in Handling Payload by Pre-Integrated OTT App.
 * return                        None
 */
void NABDBusClient::confirmPayloadHandled(const std::string& appName,
                                                    const std::string& payloadType,
                                                    const uint32_t& status,
                                                    const std::string& failureReason)
{
    unsigned char   locAppName[XAPP_MAX_APP_NAME_SIZE];
    unsigned char   locPayloadType[XAPP_MAX_APP_PAYLOAD_TYPE_SIZE];
    unsigned char   locfailureReason[XAPP_MAX_FAILURE_REASON_SIZE];
    size_t          strLength = 0;
    errno_t         safeCStatus = EOK;

    XAPPHELPER_LOG_DEBUG( "confirm setting chg called for appName: %s payloadType:%s failureReason:%s \n ",
                        appName.c_str(),payloadType.c_str(),failureReason.c_str());
    do
    {
        if ((true == appName.empty()) || (true == payloadType.empty()) || (true == failureReason.empty()))
        {
            XAPPHELPER_LOG_ERROR( "Failed to trigger confirm payload due to Input Param is invalid" );
            break;
        }
        if ((XAPP_MAX_APP_NAME_SIZE < appName.length()) || \
            (XAPP_MAX_APP_PAYLOAD_TYPE_SIZE < payloadType.length()) || \
            (XAPP_MAX_FAILURE_REASON_SIZE < failureReason.length()))
        {
            XAPPHELPER_LOG_ERROR("Failed to trigger confirm payload due to Input string length exceeds");
            break;
        }
        safeCStatus = memset_s(locAppName, XAPP_MAX_SETTING_NAME_SIZE, 0, XAPP_MAX_APP_NAME_SIZE);
        if (safeCStatus != EOK)
        {
            XAPPHELPER_LOG_ERROR( "Safec memset_s Call for Appname got failed status: %d", safeCStatus);
            break;
        }
        safeCStatus = memset_s(locPayloadType, XAPP_MAX_APP_PAYLOAD_TYPE_SIZE, 0, XAPP_MAX_APP_PAYLOAD_TYPE_SIZE);
        if (safeCStatus != EOK)
        {
            XAPPHELPER_LOG_ERROR( "Safec memset_s Call for Setting name got failed status: %d", safeCStatus);
            break;
        }
        safeCStatus = memset_s(locfailureReason, XAPP_MAX_FAILURE_REASON_SIZE, 0, XAPP_MAX_FAILURE_REASON_SIZE);
        if (safeCStatus != EOK)
        {
            XAPPHELPER_LOG_ERROR( "Safec memset_s Call for setting value got failed status: %d", safeCStatus);
            break;
        }
        strLength = appName.length();
        safeCStatus = strncpy_s((char*)locAppName,XAPP_MAX_APP_NAME_SIZE,appName.c_str(),strLength);
        if (safeCStatus != EOK)
        {
            XAPPHELPER_LOG_ERROR( "Failed to copy the AppName using SafeC strncpy_s status: %d", safeCStatus);
            break;
        }
        XAPPHELPER_LOG_DEBUG( "confirm payload appName: %s", locAppName);
        strLength = payloadType.length();
        strncpy_s((char*)locPayloadType,XAPP_MAX_APP_PAYLOAD_TYPE_SIZE,payloadType.c_str(),strLength);
        if (safeCStatus != EOK)
        {
            XAPPHELPER_LOG_ERROR( "Failed to copy the Setting name using SafeC strncpy_s status: %d", safeCStatus);
            break;
        }
        XAPPHELPER_LOG_DEBUG( "confirm payload payloadType: %s", locPayloadType);
        strLength = failureReason.length();
        strncpy_s((char*)locfailureReason,XAPP_MAX_FAILURE_REASON_SIZE,failureReason.c_str(),strLength);
        if (safeCStatus != EOK)
        {
            XAPPHELPER_LOG_ERROR( "Failed to copy the Setting value using SafeC strncpy_s status: %d", safeCStatus);
            break;
        }
        XAPPHELPER_LOG_DEBUG( "confirm payload failureReason: %s", locfailureReason);
        XAPPHELPER_LOG_INFO( "Successfully Triggered confirm payload for %s App", locAppName);
        xapp_confirmPayloadHandled(locAppName, locPayloadType, status, locfailureReason);
    }while (false);
    return;
}

