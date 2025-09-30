/*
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
  * ============================
  * xAppHelperInterface.cpp
  * ============================
  * @brief  This class is a singleton class responsible for providing the Interface for XAppHelper Library.
  * This class interacts with XAppHelper Library to init, terminate, launch, get App state, process keys,
  * reset third party pre-integrated apps.
  */

#include <fcntl.h>           /* For O_* constants */
#include <sys/stat.h>        /* For mode constants */
#include <errno.h>
#include <string.h>
#include <QDebug>
#include "xAppHelperInterface.h"
#include "AFMDefs.h"
#include "AFMUtils.h"


extern int errno;

using namespace cmaf_appframeworkmgr;

XAppHelperInterface* XAppHelperInterface::m_pInstance = NULL;
AFMOsUtils* XAppHelperInterface::m_pOsUtilInstance = NULL;

namespace cmaf_appframeworkmgr
{

/**
  * @brief  XAppHelperInterface is the constructor for XAppHelperInterface
  */
XAppHelperInterface::XAppHelperInterface()
{
    qDebug() << "XAppHelperInterface constructor ";

    /*Initialize the default values in constructor */
    m_appInterfaceV0.features = 0;
    m_appInterfaceV0.getAppInfo = NULL;
    m_appInterfaceV0.getNrApps = NULL;
    memset(m_appInterfaceInfo, 0 , (sizeof(txApp_InterfaceInfo) * XAPP_HELPER_APP_MAX));
    m_isInitialized = false;
    m_threadPriority = XAPP_HELPER_THREAD_PRIORITY;
    m_appInterfaceVersion = XAPP_INTERFACE_V0;
    m_noOfXApps = 0;
}

/**
  * @brief  XAppHelperInterface is the constructor for XAppHelperInterface, initialized with xappHelperThreadPriority
  * @param  xappHelperThreadPriority provides the thread priority to execute the xapp helper code
  */
XAppHelperInterface::XAppHelperInterface(int xappHelperThreadPriority)
{
    qDebug() << "XAppHelperInterface constructor ";

    /*Initialize the default values in constructor */
    m_appInterfaceV0.features = 0;
    m_appInterfaceV0.getAppInfo = NULL;
    m_appInterfaceV0.getNrApps = NULL;
    memset(m_appInterfaceInfo, 0 , (sizeof(txApp_InterfaceInfo) * XAPP_HELPER_APP_MAX));
    m_isInitialized = false;
    m_threadPriority = xappHelperThreadPriority;
    m_appInterfaceVersion = XAPP_INTERFACE_V0;
    m_noOfXApps = 0;
}

/**
  * @brief  XAppHelperInterface is the destructor for XAppHelperInterface
  */
XAppHelperInterface::~XAppHelperInterface()
{
    qDebug() << "XAppHelperInterface destructor ";

    m_pInstance = NULL;
    destroyOsUtilInstance();
}

/**
  * @brief  getInstance gets Singleton instance of XAppHelperInterface
  * @param  None.
  * @return Returns XAppHelperInterface object.
  *         Returns Instance if already exists or creates new instance.
  */
XAppHelperInterface* XAppHelperInterface::getInstance(void)
{
    if (m_pInstance == NULL)
    {
        qDebug() << "Creating new Instance of XAppHelperInterface ";

        m_pInstance = new XAppHelperInterface();

        if (NULL == m_pInstance)
        {
            qWarning() << "Failed to Create XAppHelperInterface Instance";
        }
    }

    qDebug() << "Return Instance of XAppHelperInterface ";

    return(m_pInstance);
}

/**
  * @brief  getInstance Gets Singleton instance of XAppHelperInterface
  * @param  xappHelperThreadPriority, provides the thread priority to execute the xapp helper code
  * @return Returns XAppHelperInterface object.
  *         Returns Instance if already exists or creates new instance.
  */
XAppHelperInterface* XAppHelperInterface::getInstance(int xappHelperThreadPriority)
{
    if (m_pInstance == NULL)
    {
        qDebug() << "Creating new Instance of XAppHelperInterface ";

        m_pInstance = new XAppHelperInterface(xappHelperThreadPriority);

        if (NULL == m_pInstance)
        {
            qWarning() << "Failed to Create XAppHelperInterface Instance";
        }
    }

    qDebug() << "Return Instance of XAppHelperInterface ";

    return(m_pInstance);
}

/**
  * @brief  getSysUtilInstance Gets instance of getSysUtilInstance
  * @param  None.
  * @return Returns AFMOsUtils object.
  */
AFMOsUtils* XAppHelperInterface::getOsUtilInstance(void)
{
    if (m_pOsUtilInstance == NULL)
    {
        qDebug() << "Create a new Instance of AFMOsUtils ";

        m_pOsUtilInstance = new AFMOsUtils();

        if (NULL == m_pOsUtilInstance)
        {
            qWarning() << "Failed to Create AFMOsUtils Instance";
        }
    }

    qDebug() << "Return Instance of AFMOsUtils ";

    return(m_pOsUtilInstance);
}

/**
  * @brief  destroySysUtilInstance Destroys instance of AFMOsUtils
  * @param  None.
  * @return None
  */
void XAppHelperInterface::destroyOsUtilInstance(void)
{
    qDebug() << "Destroy Instance of AFMOsUtils ";

    delete m_pOsUtilInstance;

    m_pOsUtilInstance = NULL;

    return;
}

/**
  * @brief  getXappInterfaceV0 , Gets XappInterfaceV0, app interface version 0 elements returned by xapp helper library
  * @param  None
  * @return Returns XAppInterfaceV0, Returns XappInterfaceV0
  */
XAppInterfaceV0 XAppHelperInterface::getXappInterfaceV0(void)
{
    qDebug() << "XAppHelperInterface getXappInterfaceV0 called";

    return m_appInterfaceV0;
}

/**
  * @brief  setXappInterfaceV0 , Sets  XappInterfaceV0, app interface version 0 elements returned by xapp helper library
  * @param  None
  * @return None
  */
void XAppHelperInterface::setXappInterfaceV0(XAppInterfaceV0 appV0)
{
    qDebug() << "XAppHelperInterface setXappInterfaceV0 called";

    m_appInterfaceV0 = appV0;

    return;
}

/**
  * @brief  getXappInterfaceInfo, Gets  tXApp_InterfaceInfo,  pointer to Xapps[XAPP_HELPER_APP_MAX]
  * @param  None
  * @return XAppInterfaceV0, Returns pointer to Xapps[XAPP_HELPER_APP_MAX]
  */
txApp_InterfaceInfo* XAppHelperInterface::getXappInterfaceInfo(void)
{
    qDebug() << "XAppHelperInterface getXappInterfaceInfo called";

    return m_appInterfaceInfo;
}

/**
  * @brief  init Initializes App Helper Library and gets interface version details of App Helper Library.
  * @param  None.
  * @return Returns AFM_API_SUCCESS on Success & AFM_API_FAILED on failure.
  */
eAFM_Status XAppHelperInterface::init()
{
    eAFM_Status ret = AFM_STATUS_FAILED;
    int32_t     xreturn = -1;
    uint32_t    version = 0;
    XAppInterfaceV0 appInterfaceV0 = {0, NULL, NULL};

    if (m_isInitialized == false)
    {
        m_pOsUtilInstance = getOsUtilInstance();

        if (NULL == m_pOsUtilInstance)
        {
            qWarning() << "Failed to create OS Util instance";
        }
        else
        {
            qDebug() << "Successfully created OS Util instance";

            xreturn =  xapp_initialize(m_threadPriority);

            if(xreturn != 0)
            {
                qWarning() << "XAppHelperInterface::init() xapp_initialise() failed  with errno=" << errno << ":" << strerror(errno);
            }
            else
            {
                m_isInitialized = true;

                qDebug() << "XAppHelperInterface::init() xapp_initialise() success";

                xreturn =  xapp_get_interface_versions(&version);

                if(xreturn != 0)
                {
                    qWarning() << "XAppHelperInterface::init() xapp_get_interface_versions() failed with errno=" << errno << ":" << strerror(errno) ;
                }
                else
                {
                    qDebug() << "XAppHelperInterface::init() xapp_get_interface_versions() success";

                    if(XAPP_HELPER_COMMON_BITFIELD_HAS_BIT_SET(version,XAPP_INTERFACE_V0))
                    {
                        /*For Interface version V0*/
                        m_appInterfaceVersion = XAPP_INTERFACE_V0;

                        xreturn =  xapp_get_interface(version,(void*)&appInterfaceV0);
                        if(xreturn != 0)
                        {
                            qWarning() << "XAppHelperInterface::init() xapp_get_interface() failed  with errno=" << errno << ":" << strerror(errno);
                        }
                        else
                        {
                            if ((appInterfaceV0.getAppInfo != NULL) && (appInterfaceV0.getNrApps != NULL))
                            {
                                qDebug() << "XAppHelperInterface::init() xapp_get_interface() success";
                                setXappInterfaceV0(appInterfaceV0);
                                ret = AFM_STATUS_SUCCESS;
                            }
                        }
                    }
                }
            }
        }
    }
    else
    {
        qDebug() << " XAppHelperInterface already Initialized , XAppHelperInterface::init() failed ";
    }
    qDebug() << "XAppHelperInterface::init() returned with status " << ret;
    return ret;
}

/**
  * @brief  term Resets interface version details and terminates App Helper Library.
  * @param  None.
  * @return Returns AFM_API_SUCCESS on Success & AFM_API_FAILED on failure.
  */
eAFM_Status XAppHelperInterface::term()
{
    eAFM_Status ret = AFM_STATUS_FAILED;
    int32_t     xreturn = -1;

    if (m_isInitialized == true)
    {
        xreturn = xapp_terminate();
        if (xreturn != 0)
        {
            qWarning() << "XAppHelperInterface::term() xapp_terminate() failed  with errno=" << errno << ":" << strerror(errno);
        }
        else
        {
            qDebug() << "XAppHelperInterface::term() xapp_terminate() success";
            ret = AFM_STATUS_SUCCESS;
        }
    }
    qDebug() << "XAppHelperInterface::term() returned with status " << ret;
    return ret;
}

/**
 * @brief isValidXAppState () Checks if given state is a valid Pre-Integrated XApp State.
 * @param xAppState - value of xapp State.
 * @return Returns true on Success & false on failure.
 */
bool XAppHelperInterface::isValidXAppState(const uint32_t xAppState)
{
    bool isAppStateValid = false;   //Return Status of this API

    qDebug() << "xAppState:" << hex << xAppState;

    /* Check if appState is a valid Pre-Integrated App */
    if ((XAPP_STATE_ACTIVE == xAppState) || (XAPP_STATE_SUSPENDED == xAppState) ||
        (XAPP_STATE_KILLED == xAppState))
    {
        isAppStateValid = true;
        qDebug() << "xAppState:" << hex << xAppState << " is valid";
    }
    else
    {
        qWarning() << "xAppState:" << hex << xAppState << " is invalid";
    }

    return isAppStateValid;
}

/**
 * @brief isValidXAppExitReason () Checks if given exit reason is a valid Pre-Integrated XApp Exit Reason.
 * @param xAppExitReason - value of xapp Exit Reason.
 * @return Returns true on Success & false on failure.
 */
bool XAppHelperInterface::isValidXAppExitReason(const uint32_t xAppExitReason)
{
    bool isExitReasonValid = false;   //Return Status of this API

    qDebug() << "xAppExitReason: " << hex << xAppExitReason;

    /* Check if exit Reason is a valid Pre-Integrated App Exit Reason */
    switch (xAppExitReason)
    {
        case XAPP_REASON_RESERVED:
        case XAPP_REASON_USER_KILLED:
        case XAPP_REASON_USER_NAVIGATED_OUT:
        case XAPP_REASON_USER_LOWPOWER_STANDBY:
        case XAPP_REASON_SCREEN_SAVER_MODE:
        case XAPP_REASON_USER_SHUTDOWN:
        case XAPP_REASON_DIAL_STOP:
        case XAPP_REASON_MEMORY_LOW:
        case XAPP_REASON_UNKNOWN:
        case XAPP_REASON_CRITICAL_SYSTEM_EVENT:
        case XAPP_REASON_VOICE_ASSISTANCE_REQUEST:
        {
            isExitReasonValid = true;
            qDebug() << "xAppExitReason:" << hex << xAppExitReason << " is valid";
        }
        break;
        default:
        {
            qWarning() << "xAppExitReason:" << hex << xAppExitReason << " is invalid";
        }
        break;
    }

    return isExitReasonValid;
}

/**
 * @brief getMatchingXAppState () Returns Matching XApp State for the given App State.
 * @param appState - Application State for which matching xApp State is required.
 * @param xAppState - Matching XApp State for the given App State.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status XAppHelperInterface::getMatchingXAppState(const eAFM_AppState appState, uint32_t &xAppState)
{
    eAFM_Status status = AFM_STATUS_FAILED; //Return Status of this API
    txApp_AppStateMap appStateMap[] = XAPP_HELPER_APP_STATE_MAP;
    uint32_t maxAppStates = sizeof(appStateMap)/sizeof(appStateMap[0]);
    uint32_t appStateIdx = 0;

    qDebug() << "App State:" << appState;

    /* Check if the given App State is Valid */
    for (appStateIdx = 0; appStateIdx < maxAppStates; appStateIdx++)
    {
        if (appState == appStateMap[appStateIdx].m_appState)
        {
            xAppState = appStateMap[appStateIdx].m_xAppState;
            qDebug() << "Found Matching xApp State:" << hex << xAppState
                     << " for App State:" << appState;
            status = AFM_STATUS_SUCCESS;
            break;
        }
    }

    return status;
}

/**
 * @brief getMatchingAppState () Returns Matching App State for the given XApp State.
 * @param xAppState - XApp State for which matching App State is required.
 * @param appState - Matching App State for the given XApp State.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status XAppHelperInterface::getMatchingAppState(const uint32_t xAppState, eAFM_AppState &appState)
{
    eAFM_Status status = AFM_STATUS_FAILED; //Return Status of this API
    txApp_AppStateMap appStateMap[] = XAPP_HELPER_APP_STATE_MAP;
    uint32_t maxAppStates = sizeof(appStateMap)/sizeof(appStateMap[0]);
    uint32_t appStateIdx = 0;

    qDebug() << "xApp State:" << xAppState;

    /* Check if the given XApp State is Valid */
    for (appStateIdx = 0; appStateIdx < maxAppStates; appStateIdx++)
    {
        if (xAppState == appStateMap[appStateIdx].m_xAppState)
        {
            appState = appStateMap[appStateIdx].m_appState;
            qDebug() << "Found Matching App State:" << appState
                     << " for xApp State:" << hex << xAppState;
            status = AFM_STATUS_SUCCESS;
            break;
        }
    }

    return status;
}


/**
 * @brief getMatchingXAppPayloadType () Returns Matching XAppPayload type for the given AppPayload type.
 * @param payloadType - App Payload type sent to Application.
 * @param xPayloadType - Matching AppPayload type for the given XAppPayload type.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status XAppHelperInterface::getMatchingXAppPayloadType(eAFM_AppPayloadType appPayloadType, QString &xAppPayloadType)
{
    eAFM_Status status = AFM_STATUS_FAILED; //Return Status of this API
    txApp_AppPayloadTypeMap appPayloadTypeMap[] = XAPP_HELPER_APP_PAYLOAD_TYPE_MAP;
    uint32_t maxAppPayloadType = sizeof(appPayloadTypeMap)/sizeof(appPayloadTypeMap[0]);
    uint32_t appPayloadTypeIdx = 0;

    qDebug() << "App Payload Type:" << appPayloadType;
    /* Check if the given App payload type is Valid */
    for (appPayloadTypeIdx = 0; appPayloadTypeIdx < maxAppPayloadType; appPayloadTypeIdx++)
    {
        if (appPayloadType == appPayloadTypeMap[appPayloadTypeIdx].m_appPayloadType)
        {
            xAppPayloadType = appPayloadTypeMap[appPayloadTypeIdx].m_xAppPayloadType;
            qDebug() << "Found Matching xApp Payload Type:" << appPayloadType
                     << " for App Payload Type:" << xAppPayloadType;
            status = AFM_STATUS_SUCCESS;
            break;
        }
    }
    return status;
}

/**
 * @brief getMatchingXAppExitReason () Returns Matching XApp Exit Reason for the given App Exit Reason.
 * @param exitReason - Application Exit Reason for which matching xApp Exit Reason is required.
 * @param xAppExitReason - Matching XApp Exit Reason for the given App Exit Reason.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status XAppHelperInterface::getMatchingXAppExitReason(const eAFM_ExitReason exitReason, uint32_t &xAppExitReason)
{
    eAFM_Status status = AFM_STATUS_FAILED; //Return Status of this API
    txApp_AppExitReasonMap appExitReasonMap[] = XAPP_HELPER_APP_EXIT_REASON_MAP;
    uint32_t maxAppExitReasons = sizeof(appExitReasonMap)/sizeof(appExitReasonMap[0]);
    uint32_t exitReasonIdx = 0;

    qDebug() << "App Exit Reason:" << exitReason;

    /* Check if the given App Exit Reason is Valid */
    for (exitReasonIdx = 0; exitReasonIdx < maxAppExitReasons; exitReasonIdx++)
    {
        if (exitReason == appExitReasonMap[exitReasonIdx].m_appExitReason)
        {
            xAppExitReason = appExitReasonMap[exitReasonIdx].m_xAppExitReason;
            qDebug() << "Found Matching xApp Exit Reason:" << hex << xAppExitReason
                     << " for App Exit Reason:" << exitReason;
            status = AFM_STATUS_SUCCESS;
            break;
        }
    }

    return status;
}

/**
 * @brief getMatchingAppExitReason () Returns Matching App Exit Reason for the given XApp Exit Reason.
 * @param xAppExitReason - xApp Exit Reason for which matching App Exit Reason is required.
 * @param exitReason - Matching App Exit Reason for the given xApp Exit Reason.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status XAppHelperInterface::getMatchingAppExitReason(const uint32_t xAppExitReason, eAFM_ExitReason &exitReason)
{
    eAFM_Status status = AFM_STATUS_FAILED; //Return Status of this API
    txApp_AppExitReasonMap appExitReasonMap[] = XAPP_HELPER_APP_EXIT_REASON_MAP;
    uint32_t maxAppExitReasons = sizeof(appExitReasonMap)/sizeof(appExitReasonMap[0]);
    uint32_t exitReasonIdx = 0;

    qDebug() << "xApp Exit Reason:" << hex << xAppExitReason;

    /* Check if the given App Exit Reason is Valid */
    for (exitReasonIdx = 0; exitReasonIdx < maxAppExitReasons; exitReasonIdx++)
    {
        if (xAppExitReason == appExitReasonMap[exitReasonIdx].m_xAppExitReason)
        {
            exitReason = appExitReasonMap[exitReasonIdx].m_appExitReason;
            qDebug() << "Found Matching App Exit Reason:" << exitReason
                     << " for xApp Exit Reason:" << hex << xAppExitReason;
            status = AFM_STATUS_SUCCESS;
            break;
        }
    }

    return status;
}

/**
  * @brief  getXAppCount It populates Pre-Integrated App Count (i.e) no of Apps using App Helper Library API’s.
  * @param  noOfApps     On Success, No of Pre-Integrated Apps is returned.
  * @return Returns AFM_API_SUCCESS on Success & AFM_API_FAILED on failure.
  */
eAFM_Status XAppHelperInterface::getXAppCount(uint8_t &noOfApps)
{
    eAFM_Status ret = AFM_STATUS_FAILED;
    int32_t     xreturn = -1;

    XAppInterfaceV0  appInterfaceV0 = {0, NULL, NULL};

    appInterfaceV0 = getXappInterfaceV0();

    if (appInterfaceV0.getNrApps != NULL)
    {
        xreturn = appInterfaceV0.getNrApps(&noOfApps);
        if (xreturn != 0)
        {
            qWarning() << "XAppHelperInterface::getXAppCount() getNrApps() failed with errno=" << errno << ":" << strerror(errno);
        }
        else
        {
            m_noOfXApps = noOfApps;
            qDebug() << "XAppHelperInterface::getXAppCount() getNrApps() success";
            ret = AFM_STATUS_SUCCESS;
        }
    }
    else
    {
        qWarning() << "XAppHelperInterface::getXappInterfaceV0() getNrApps is a NULL pointer ";
    }
    qDebug() << "XAppHelperInterface::getXAppCount() returned with status " << ret;
    return ret;
}

/**
  * @brief  getXAppInfo It populates App info for each of Pre-Integrated Apps using App Helper Library API’s.
  * @param  noOfApps No of Pre-Integrated Apps for which data needs to be fetched.
  * @param  appNames On Success, Name of the Pre-Integrated Apps fetched in a list.
  * @param  appVers  On Success, Versions of the Pre-Integrated Apps fetched in a list.
  * @param  appMetas On Success, Metadata of the Pre-Integrated Apps fetched in a list..
  * @return Returns  AFM_API_SUCCESS on Success & AFM_API_FAILED on failure.
  */
eAFM_Status XAppHelperInterface::getXAppInfo(uint8_t noOfApps, QStringList &appName, QStringList &appVer, QStringList &appMeta)
{
    txApp_InterfaceInfo* pXapps = NULL;
    XAppInterfaceV0 appInterfaceV0 = {0, NULL, NULL};
    Xapp_info* pAppInfo = NULL;
    eAFM_Status ret = AFM_STATUS_FAILED;
    int32_t     xreturn = -1;
    uint32_t count =0;
    int appID = 0;

    if(noOfApps == 0)
    {
        qWarning() << "XAppHelperInterface::getXAppInfo() Invalid Params ";
    }
    else
    {
        /*Initialize appInfo */
        pAppInfo = (Xapp_info*)calloc(noOfApps,sizeof(Xapp_info));

        pXapps = getXappInterfaceInfo();
        appInterfaceV0 = getXappInterfaceV0();

        if((appInterfaceV0.getAppInfo != NULL) && (pAppInfo != NULL))
        {
            xreturn = appInterfaceV0.getAppInfo(pAppInfo, noOfApps);
            if (xreturn != 0)
            {
                qWarning() << "XAppHelperInterface::getXAppInfo() getAppInfo() failed with errno=" << errno << ":" << strerror(errno);
            }
            else if(pAppInfo != NULL)
            {
                qDebug() << "XAppHelperInterface::getXAppInfo() getAppInfo() success";

                for(count = 0; count < noOfApps; count++)
                {
                    qDebug() << "XAppHelperInterface::getXAppInfo() getAppInfo() - appInfo contains : ";
                    qDebug() << "App: " << count;
                    qDebug() << "appName" << QString((const char *)pAppInfo[count].appName);
                    qDebug() << "appVer" << QString((const char *)pAppInfo[count].appVersion);
                    qDebug() << "appMetadata" << QString((const char *)pAppInfo[count].appMetadata);

                    appID = getMatchingAppId(QString((const char *)pAppInfo[count].appName));

                    switch(appID)
                    {
#ifdef ENABLE_NETFLIX_PRE_INTEGRATED_OTT_APP
                        case AFM_APP_ID_NETFLIX:
                            pXapps[count].m_appId = AFM_APP_ID_NETFLIX;
                            pXapps[count].m_appInfo = pAppInfo[count];

                            /*validate the function pointers returned by the xapp helper library*/
                            ret = validateAppFps(count);
                            if(ret == AFM_STATUS_FAILED)
                            {
                                break;
                            }
                            pXapps[count].m_notifyCb.confirmAppLaunch = netflixAppLaunchConfirm;
                            pXapps[count].m_notifyCb.confirmAppState = netflixAppStateConfirm;
                            pXapps[count].m_notifyCb.keyProcessed = netflixAppKeyProcessConfirm;
                            pXapps[count].m_notifyCb.exitApp = netflixAppExitConfirm;
                            pXapps[count].m_notifyCb.settingsChanged = netflixAppReportSettingsChange;
                            pXapps[count].m_notifyCb.systemRequest = netflixSystemRequest;
                            pXapps[count].m_settingsCb.settingsChangeProcessed = netflixAppSettingsUpdateConfirm;
                            pXapps[count].m_resetCb.confirmAppReset = netflixAppResetConfirm;
                            pXapps[count].m_payloadCb.payloadHandled = netflixAppPayloadHandleConfirm;

                            break;
#endif

#ifdef ENABLE_METRO_PRE_INTEGRATED_OTT_APP
                        case AFM_APP_ID_METRO:
                            pXapps[count].m_appId = AFM_APP_ID_METRO;
                            pXapps[count].m_appInfo = pAppInfo[count];

                            /*validate the function pointers returned by the xapp helper library*/
                            ret = validateAppFps(count);
                            if(ret == AFM_STATUS_FAILED)
                            {
                                break;
                            }
                            pXapps[count].m_notifyCb.confirmAppLaunch = metroAppLaunchConfirm;
                            pXapps[count].m_notifyCb.confirmAppState = metroAppStateConfirm;
                            pXapps[count].m_notifyCb.keyProcessed = metroAppKeyProcessConfirm;
                            pXapps[count].m_notifyCb.exitApp = metroAppExitConfirm;
                            pXapps[count].m_notifyCb.settingsChanged = metroAppReportSettingsChange;
                            pXapps[count].m_notifyCb.systemRequest = metroSystemRequest;
                            pXapps[count].m_settingsCb.settingsChangeProcessed = metroAppSettingsUpdateConfirm;
                            pXapps[count].m_resetCb.confirmAppReset = metroAppResetConfirm;
                            pXapps[count].m_payloadCb.payloadHandled = metroAppPayloadHandleConfirm;
                            break;
#endif

#ifdef ENABLE_YOUTUBE_PRE_INTEGRATED_OTT_APP
                        case AFM_APP_ID_YOUTUBE:
                            pXapps[count].m_appId = AFM_APP_ID_YOUTUBE;
                            pXapps[count].m_appInfo = pAppInfo[count];

                            /*validate the function pointers returned by the xapp helper library*/
                            ret = validateAppFps(count);
                            if(ret == AFM_STATUS_FAILED)
                            {
                                break;
                            }
                            pXapps[count].m_notifyCb.confirmAppLaunch = youtubeAppLaunchConfirm;
                            pXapps[count].m_notifyCb.confirmAppState = youtubeAppStateConfirm;
                            pXapps[count].m_notifyCb.keyProcessed = youtubeAppKeyProcessConfirm;
                            pXapps[count].m_notifyCb.exitApp = youtubeAppExitConfirm;
                            pXapps[count].m_notifyCb.settingsChanged = youtubeAppReportSettingsChange;
                            pXapps[count].m_notifyCb.systemRequest = youtubeSystemRequest;
                            pXapps[count].m_settingsCb.settingsChangeProcessed = youtubeAppSettingsUpdateConfirm;
                            pXapps[count].m_resetCb.confirmAppReset = youtubeAppResetConfirm;
                            pXapps[count].m_payloadCb.payloadHandled = youtubeAppPayloadHandleConfirm;
                            break;
#endif

#ifdef ENABLE_PRIMEVIDEO_PRE_INTEGRATED_OTT_APP
                        case AFM_APP_ID_PRIMEVIDEO:
                            pXapps[count].m_appId = AFM_APP_ID_PRIMEVIDEO;
                            pXapps[count].m_appInfo = pAppInfo[count];

                            /*validate the function pointers returned by the xapp helper library*/
                            ret = validateAppFps(count);
                            if(ret == AFM_STATUS_FAILED)
                            {
                                break;
                            }
                            pXapps[count].m_notifyCb.confirmAppLaunch = primeVideoAppLaunchConfirm;
                            pXapps[count].m_notifyCb.confirmAppState = primeVideoAppStateConfirm;
                            pXapps[count].m_notifyCb.keyProcessed = primeVideoAppKeyProcessConfirm;
                            pXapps[count].m_notifyCb.exitApp = primeVideoAppExitConfirm;
                            pXapps[count].m_notifyCb.settingsChanged = primeVideoAppReportSettingsChange;
                            pXapps[count].m_notifyCb.systemRequest = primeVideoSystemRequest;
                            pXapps[count].m_settingsCb.settingsChangeProcessed = primeVideoAppSettingsUpdateConfirm;
                            pXapps[count].m_resetCb.confirmAppReset = primeVideoAppResetConfirm;
                            pXapps[count].m_payloadCb.payloadHandled = primeVideoAppPayloadHandleConfirm;
                            break;
#endif

#ifdef ENABLE_SYSTEMUI_PRE_INTEGRATED_SYS_APP
                        case AFM_APP_ID_SYSTEMUI:
                            pXapps[count].m_appId = AFM_APP_ID_SYSTEMUI;
                            pXapps[count].m_appInfo = pAppInfo[count];

                            /*validate the function pointers returned by the xapp helper library*/
                            ret = validateAppFps(count);
                            if(ret == AFM_STATUS_FAILED)
                            {
                                break;
                            }
                            pXapps[count].m_notifyCb.confirmAppLaunch = systemUIAppLaunchConfirm;
                            pXapps[count].m_notifyCb.confirmAppState = systemUIAppStateConfirm;
                            /*NA for system UI but still Added due to xappinterface confirm callback
                             *call is common to all APPS ( reset and keyprocess added)
                             */
                            pXapps[count].m_notifyCb.keyProcessed = systemUIAppKeyProcessConfirm;
                            pXapps[count].m_notifyCb.exitApp = systemUIAppExitConfirm;
                            pXapps[count].m_notifyCb.settingsChanged = systemUIAppReportSettingsChange;
                            pXapps[count].m_notifyCb.systemRequest = systemUISystemRequest;
                            pXapps[count].m_settingsCb.settingsChangeProcessed = systemUIAppSettingsUpdateConfirm;
                            pXapps[count].m_resetCb.confirmAppReset = systemUIAppResetConfirm;
                            pXapps[count].m_payloadCb.payloadHandled = systemUIAppPayloadHandleConfirm;
                            break;
#endif

                        default:
                            qWarning() << "XAppHelperInterface::getXAppInfo() getAppInfo() Invalid appName";
                            ret = AFM_STATUS_FAILED;
                            break;
                    }
                }

                if(ret == AFM_STATUS_SUCCESS)
                {
                    /* Prepare the return arrays*/
                    for(count = 0; count < noOfApps; count++)
                    {
                        appID = getMatchingAppId(QString((const char*)pXapps[count].m_appInfo.appName));
                        appName[appID] = QString((const char*)pXapps[count].m_appInfo.appName);
                        appVer[appID]  = QString((const char*)pXapps[count].m_appInfo.appVersion);
                        appMeta[appID] = QString((const char*)pXapps[count].m_appInfo.appMetadata);
                    }
                }
            }
            else
            {
                /*Do nothing*/
            }
        }
        else
        {
            qWarning() << "XAppHelperInterface::getXappInterfaceV0() returned getAppInfo is a NULL pointer ";
        }
        /* Free the memory allocated */
        if (pAppInfo != NULL)
        {
            free(pAppInfo);
        }
    }
    qDebug() << "XAppHelperInterface::getXAppInfo() returned with status " << ret;
    return ret;
}

/**
  * @brief  launchApp       launches Pre-integrated App.
  * @param  appId           Pre-integrated Application Identifier.
  * @param  appState        State of the Pre-integrated App to be launched into.
  * @param  launchParam     launch parameters required by Pre-Integrated App like Dial Data, launch point info, etc..,
  * @return AFM_API_SUCCESS on Success & AFM_API_FAILED on failure.
  */
eAFM_Status XAppHelperInterface::launchApp(int appId , uint32_t appState, QString location, QString launchParam)
{
    eAFM_Status ret = AFM_STATUS_FAILED;
    int32_t     xreturn = -1;

    txApp_InterfaceInfo appInterfaceInfo = {0, {{0},{0},{0}, {NULL, NULL, NULL, NULL, NULL, NULL, NULL}}, \
                                               {NULL, NULL, NULL, NULL, NULL, NULL}, NULL, NULL, NULL};

    qDebug() << "appId:" << appId << " appState:" << appState
             << " location" << location << " launchParam:" << launchParam;

    qPerformanceDebug("AppName:%s appState:0x%X launchParam:%s",
            getMatchingAppName(appId).toUtf8().constData(),appState,launchParam.toUtf8().constData());

    getAppInterfaceInfo(appId,&appInterfaceInfo);

    if (appInterfaceInfo.m_appInfo.api.launchApp != NULL)
    {
        xreturn = appInterfaceInfo.m_appInfo.api.launchApp(appInterfaceInfo.m_appInfo.appName, appState, \
                (const unsigned char *)location.toUtf8().constData(), \
                (const unsigned char *)launchParam.toUtf8().constData(), appInterfaceInfo.m_notifyCb);
    }
    else
    {
        qWarning() << "launchApp Fp is NULL";
    }

    if(xreturn != 0)
    {
        qWarning() << "XAppHelperInterface::launchApp() failed with errno="
                            << errno << ":" << strerror(errno);
        ret= AFM_STATUS_FAILED;
    }
    else
    {
        qDebug() << "XAppHelperInterface::launchApp() success";
        ret = AFM_STATUS_SUCCESS;
    }
    qDebug() << "XAppHelperInterface::launchApp() returned with status " << ret;

    qPerformanceDebug("AppName:%s appState:0x%X launchParam:%s retstatus:0x%X ",
           appInterfaceInfo.m_appInfo.appName,appState,launchParam.toUtf8().constData(),ret);

    return ret;
}

/**
  * @brief requestAppState  Requests Pre-integrated App to move to particular State.
  * @param appId            Pre-integrated Application Identifier.
  * @param appState         State of the Pre-integrated App to be launched into.
  * @param exitReason       Reason for exiting the Pre-integrated App.
  * @return AFM_API_SUCCESS on Success & AFM_API_FAILED on failure.
  */
eAFM_Status XAppHelperInterface::requestAppState(int appId , uint32_t appState, QString appParams, uint32_t exitReason)
{
    eAFM_Status ret = AFM_STATUS_FAILED;
    int32_t     xreturn = -1;

    txApp_InterfaceInfo appInterfaceInfo = {0, {{0},{0},{0}, {NULL, NULL, NULL, NULL, NULL, NULL, NULL}}, \
                                               {NULL, NULL, NULL, NULL, NULL, NULL}, NULL, NULL, NULL};

    qDebug() << "appId:" << appId << " appState:" << appState
             << " appParams:" << appParams << " exitReason:" << exitReason;

    qPerformanceDebug("AppName:%s appState:0x%X appParams:%s exitReason:0x%X",
                          getMatchingAppName(appId).toUtf8().constData(),appState,
                          appParams.toUtf8().constData(),exitReason);

    getAppInterfaceInfo(appId,&appInterfaceInfo);

    if (appInterfaceInfo.m_appInfo.api.requestAppState != NULL)
    {
        if ((((XAPP_STATE_KILLED == appState) || (XAPP_STATE_SUSPENDED == appState)) &&
              (true == isValidXAppExitReason(exitReason))) ||
              (XAPP_STATE_ACTIVE == appState))
        {
            xreturn = appInterfaceInfo.m_appInfo.api.requestAppState(appInterfaceInfo.m_appInfo.appName, \
                        (const unsigned char *)appParams.toUtf8().constData(), appState, exitReason);
        }
        else
        {
            qWarning() << "Invalid App State request";
        }
    }
    else
    {
        qWarning() << "requestAppState Fp is NULL";
    }

    if(xreturn != 0)
    {
        qWarning() << "XAppHelperInterface::requestAppState() failed with errno="
                                << errno << ":" << strerror(errno);
        ret = AFM_STATUS_FAILED;
    }
    else
    {
        qDebug() << "XAppHelperInterface::requestAppState() success";
        ret = AFM_STATUS_SUCCESS;
    }

    qPerformanceDebug("AppName:%s appState:0x%X appParams:%s exitReason:0x%X retstatus:0x%X",
            appInterfaceInfo.m_appInfo.appName,appState,appParams.toUtf8().constData(),exitReason,ret);

    qDebug() << "XAppHelperInterface::requestAppState() returned with status " << ret;
    return ret;
}

/**
  * @brief resetApp  Resets Pre-integrated App.
  * @param appId     Pre-integrated Application Identifier.
  * @return AFM_API_SUCCESS on Success & AFM_API_FAILED on failure.
  */
eAFM_Status XAppHelperInterface::resetApp(int appId)
{
    eAFM_Status ret =AFM_STATUS_FAILED;
    int32_t     xreturn = -1;

    txApp_InterfaceInfo appInterfaceInfo = {0, {{0},{0},{0}, {NULL, NULL, NULL, NULL, NULL, NULL, NULL}}, \
                                               {NULL, NULL, NULL, NULL, NULL, NULL}, NULL, NULL, NULL};

    qPerformanceDebug("AppName:%s ",getMatchingAppName(appId).toUtf8().constData());

    getAppInterfaceInfo(appId,&appInterfaceInfo);

    if ((appInterfaceInfo.m_appInfo.api.resetApp != NULL) &&
        (appInterfaceInfo.m_resetCb.confirmAppReset != NULL))
    {
        xreturn = appInterfaceInfo.m_appInfo.api.resetApp(appInterfaceInfo.m_appInfo.appName, \
                                                          appInterfaceInfo.m_resetCb);
    }
    else
    {
        qWarning() << "resetApp Fp is NULL";
    }

    if(xreturn != 0)
    {
        qWarning() << "XAppHelperInterface::resetApp() failed with errno="
                                << errno << ":" << strerror(errno);
        ret = AFM_STATUS_FAILED;
    }
    else
    {
        qDebug() << "XAppHelperInterface::resetApp() success";
        ret = AFM_STATUS_SUCCESS;
    }

    qPerformanceDebug("AppName:%s retstatus:0x%X",getMatchingAppName(appId).toUtf8().constData(),ret);
    qDebug() << "XAppHelperInterface::resetApp() returned with status " << ret;
    return ret;
}

/**
  * @brief processKey  Sends key to Pre-integrated App for processing.
  * @param appId       Pre-integrated Application Identifier.
  * @param key         Key to be sent to Pre-integrated App for processing.
  * @param keyState    State of key sent for processing.
  * @return AFM_API_SUCCESS on Success & AFM_API_FAILED on failure.
  */
eAFM_Status XAppHelperInterface::processKey(int appId , uint32_t key, eAFM_KeyState keyState)
{
    eAFM_Status ret = AFM_STATUS_FAILED;
    int32_t     xreturn = -1;

    txApp_InterfaceInfo appInterfaceInfo = {0, {{0},{0},{0}, {NULL, NULL, NULL, NULL, NULL, NULL, NULL}}, \
                                               {NULL, NULL, NULL, NULL, NULL, NULL}, NULL, NULL, NULL};

    qDebug() << "appId:" << appId << " key:" << key << " keyState" << keyState;

    getAppInterfaceInfo(appId,&appInterfaceInfo);

    if (appInterfaceInfo.m_appInfo.api.keyEvent != NULL)
    {
        xreturn = appInterfaceInfo.m_appInfo.api.keyEvent(appInterfaceInfo.m_appInfo.appName, \
                                                          key, (uint8_t)keyState);
    }
    else
    {
        qWarning() << "keyEvent Fp is NULL";
    }

    if(xreturn != 0)
    {
        qWarning() << "XAppHelperInterface::processKey()  failed with errno="
                            << errno << ":" << strerror(errno);
        ret = AFM_STATUS_FAILED;
    }
    else
    {
        qDebug() << "XAppHelperInterface::processKey() success";
        ret = AFM_STATUS_SUCCESS;
    }

    qPerformanceDebug("AppName:%s key:0x%X KeyState:%u retstatus:0x%X",
                      getMatchingAppName(appId).toUtf8().constData(), key, keyState,ret);

    qDebug() << "XAppHelperInterface::processKey() returned with status " << ret;
    return ret;
}

/**
  * @brief changeAppSetting   Requests to change Pre-Integrated App setting.
  * @param appId          Pre-integrated Application Identifier.
  * @param settingName    Name of the setting changed.
  * @param settingValue   Value of the setting changed.
  * @return AFM_API_SUCCESS on Success & AFM_API_FAILED on failure.
  */
eAFM_Status XAppHelperInterface::changeAppSetting(int appId , QString settingName, QString settingValue)
{
    eAFM_Status ret = AFM_STATUS_FAILED;
    int32_t     status = 0;

    txApp_InterfaceInfo appInterfaceInfo = {0, {{0},{0},{0}, {NULL, NULL, NULL, NULL, NULL, NULL, NULL}}, \
                                               {NULL, NULL, NULL, NULL, NULL, NULL}, NULL, NULL, NULL};

    qDebug() << "appId:" << appId << " settingName:" << settingName << " settingValue:" << settingValue;

    getAppInterfaceInfo(appId,&appInterfaceInfo);

    if ((appInterfaceInfo.m_appInfo.api.settingsChanged != NULL) &&
        (appInterfaceInfo.m_settingsCb.settingsChangeProcessed != NULL))
    {
        status = appInterfaceInfo.m_appInfo.api.settingsChanged(appInterfaceInfo.m_appInfo.appName, \
                                       (const unsigned char *)settingName.toUtf8().constData(), \
                                       (const unsigned char *)settingValue.toUtf8().constData(), \
                                                              appInterfaceInfo.m_settingsCb);
        if (status != 0)
        {
            qWarning() << "XAppHelperInterface::changeAppSetting() failed with errno="
                       << errno << ":" << strerror(errno);
        }
        else
        {
            qDebug() << "XAppHelperInterface::changeAppSetting() success";
            ret = AFM_STATUS_SUCCESS;
        }
    }
    else
    {
        qWarning() << "XAppHelperInterface::changeAppSetting() xapp settingsChanged Fp is NULL";
    }

    qDebug() << "XAppHelperInterface::changeAppSetting() returned with status " << ret;
    return ret;
}

/**
  * @brief sendPayload    Send Payload to Pre-integrated App to handle.
  * @param appId          Pre-integrated Application Identifier.
  * @param appPayloadType    App Payload type sent to Application.
  * @param appPayload        App Payload sent to Application.
  * @return AFM_API_SUCCESS on Success & AFM_API_FAILED on failure.
  */
eAFM_Status XAppHelperInterface::sendPayload(int appId, eAFM_AppPayloadType appPayloadType, QString appPayload)
{
    eAFM_Status ret = AFM_STATUS_FAILED;
    eAFM_Status apistatus = AFM_STATUS_FAILED;

    int32_t     status = 0;
    QString xAppPayloadType = QString();

    txApp_InterfaceInfo appInterfaceInfo = {0, {{0},{0},{0}, {NULL, NULL, NULL, NULL, NULL, NULL, NULL}}, \
                                               {NULL, NULL, NULL, NULL, NULL, NULL}, NULL, NULL, NULL};

    qDebug() << "appId:" << appId << " App PayloadType:" << appPayloadType << " App Payload:" << appPayload;

    qPerformanceDebug("AppName:%s appPayloadType:0x%X appPayload:%s",
                        getMatchingAppName(appId).toUtf8().constData(),appPayloadType,appPayload.toUtf8().constData());

    getAppInterfaceInfo(appId,&appInterfaceInfo);

    if ((appInterfaceInfo.m_appInfo.api.sendPayload != NULL) &&
        (appInterfaceInfo.m_payloadCb.payloadHandled != NULL))
    {
        apistatus = getMatchingXAppPayloadType(appPayloadType, xAppPayloadType);
        if (AFM_STATUS_SUCCESS == apistatus)
        {
            status = appInterfaceInfo.m_appInfo.api.sendPayload(appInterfaceInfo.m_appInfo.appName, \
                                           (const unsigned char *)xAppPayloadType.toUtf8().constData(), \
                                                   (const uint32_t)appPayload.toUtf8().size(), \
                                                   (const unsigned char *)appPayload.toUtf8().constData(), \
                                                                  appInterfaceInfo.m_payloadCb);
            if (status != 0)
            {
                qWarning() << "XAppHelperInterface::sendPayload() failed with errno="
                           << errno << ":" << strerror(errno);
            }
            else
            {
                qDebug() << "XAppHelperInterface::sendPayload() success";
                ret = AFM_STATUS_SUCCESS;
            }
        }
        else
        {
            qWarning() << "Failed to get the Matching App Payload Type";
        }
    }
    else
    {
        qWarning() << "sendPayload/payloadCb Fp is NULL";
    }

    qPerformanceDebug("AppName:%s appPayloadType:0x%X appPayload:%s status:0x%X",
        appInterfaceInfo.m_appInfo.appName,appPayloadType,appPayload.toUtf8().constData(),ret);

    qDebug() << "XAppHelperInterface::sendPayload() returned with status " << ret;
    return ret;
}

/**
 * @brief systemResponse()  - sending system repsonse to the application.
 * @param appName           - Name of the application.
 * @param reqType           - request type
 * @param respInfo          - respone for rquest type from system
 * @param respStatus         - success/failure
 * @param errMessage        - error message in case of failure
 * @return SUCCESS/FAILURE
 */
eAFM_Status XAppHelperInterface::systemResponse(QString appName, QString reqType,
                                    QString respInfo, QString respStatus, QString errMessage)
{
    eAFM_Status ret = AFM_STATUS_FAILED;
    int32_t apistatus = 0;
    int appId = 0;
    txApp_InterfaceInfo appInterfaceInfo = {0, {{0},{0},{0}, {NULL, NULL, NULL, NULL, NULL, NULL, NULL}}, \
                                               {NULL, NULL, NULL, NULL, NULL, NULL}, NULL, NULL, NULL};

    appId = (eAFM_AppId)getMatchingAppId(appName);
    getAppInterfaceInfo(appId,&appInterfaceInfo);

    if (appInterfaceInfo.m_appInfo.api.systemResponse != NULL)
    {
        apistatus = appInterfaceInfo.m_appInfo.api.systemResponse(
                                appInterfaceInfo.m_appInfo.appName,
                                (const unsigned char *)reqType.toUtf8().constData(),
                                (const unsigned char *)respInfo.toUtf8().constData(),
                                (const unsigned char *)respStatus.toUtf8().constData(),
                                (const unsigned char *)errMessage.toUtf8().constData());
        if (apistatus != 0)
        {
            qWarning() << "XAppHelperInterface::systemResponse() failed with errno="
                       << errno << ":" << strerror(errno);
        }
        else
        {
            qDebug() << "XAppHelperInterface::systemResponse() success";
            ret = AFM_STATUS_SUCCESS;
        }
    }
    else
    {
        qWarning() << "systemResponse Fp is NULL";
    }

    return ret;
}

/**
  * @brief getAppInterfaceInfo Gets the App Interface Info.
  * @param appId               Pre-integrated Application Identifier.
  * @param appInterfaceInfo    Returns appInterfaceInfo
  * @return None
  */
void XAppHelperInterface::getAppInterfaceInfo(int appId, txApp_InterfaceInfo *pAppInterfaceInfo)
{
    int count =0;
    txApp_InterfaceInfo* pXapps = NULL;

    qDebug() << "getAppInterfaceInfo requested for appId:" << appId;

    pXapps = getXappInterfaceInfo();

    if(pXapps != NULL)
    {
        for(count = 0; count < XAPP_HELPER_APP_MAX; count++)
        {
            qDebug() << "count" << count << " appId:" << pXapps[count].m_appId;

            if(pXapps[count].m_appId == (uint32_t)appId)
            {
                *pAppInterfaceInfo = pXapps[count];
                break;
            }
        }

        if (NULL == pAppInterfaceInfo)
        {
            qDebug() << "Error No AppInterfaceInfo for AppId:" << appId;
        }
    }
    return;
}

/**
  * @brief validateAppFps      Validates the Function pointers returned by the Apps.
  * @param count               Index of App
  * @return AFM_API_SUCCESS on Success & AFM_API_FAILED on failure.
  */
eAFM_Status XAppHelperInterface::validateAppFps(int count)
{
    txApp_InterfaceInfo* pXapps = NULL;
    eAFM_Status ret = AFM_STATUS_FAILED;

    pXapps = getXappInterfaceInfo();

    if(pXapps != NULL)
    {
        if (pXapps[count].m_appInfo.api.launchApp == NULL)
        {
            qWarning() << " Error Invalid launchApp Fp for App:" << QString((const char*)pXapps[count].m_appInfo.appName);
        }
        else
        {
            qDebug() << " LaunchApp Fp:" << pXapps[count].m_appInfo.api.launchApp;
            if (pXapps[count].m_appInfo.api.requestAppState == NULL)
            {
                qWarning() << " Error Invalid requestAppState Fp for App:" << QString((const char*)pXapps[count].m_appInfo.appName);
            }
            else
            {
                qDebug() << " requestAppState Fp:" << pXapps[count].m_appInfo.api.requestAppState;

                if (pXapps[count].m_appInfo.api.resetApp == NULL)
                {
                    qWarning() << " Error Invalid resetApp Fp for App:" << QString((const char*)pXapps[count].m_appInfo.appName);
                }
                else
                {
                    qDebug() << " resetApp Fp:" << pXapps[count].m_appInfo.api.resetApp;

                    if (pXapps[count].m_appInfo.api.keyEvent == NULL)
                    {
                        qWarning() << " Error Invalid keyEvent Fp for App:" << QString((const char*)pXapps[count].m_appInfo.appName);
                    }
                    else
                    {
                        qDebug() << " keyEvent Fp:" << pXapps[count].m_appInfo.api.keyEvent;

                        if (pXapps[count].m_appInfo.api.settingsChanged == NULL)
                        {
                            qWarning() << " Error Invalid settingsChanged Fp for App:" << QString((const char*)pXapps[count].m_appInfo.appName);
                        }
                        else
                        {
                            qDebug() << " settingsChanged Fp:" << pXapps[count].m_appInfo.api.settingsChanged;

                            if (pXapps[count].m_appInfo.api.sendPayload == NULL)
                            {
                                qWarning() << " Error Invalid sendPayload Fp for App:" << QString((const char*)pXapps[count].m_appInfo.appName);
                            }
                            else
                            {
                                qDebug() << " sendPayload Fp:" << pXapps[count].m_appInfo.api.sendPayload;
                                if (pXapps[count].m_appInfo.api.systemResponse == NULL)
                                {
                                    qWarning() << " Error Invalid systemResponse Fp for App:" << QString((const char*)pXapps[count].m_appInfo.appName);
                                    //TODO:: need to be reverted once we get the systemResponse from the xapp_library.
                                    ret = AFM_STATUS_SUCCESS;
                                }
                                else
                                {
                                    qDebug() << " systemResponse Fp:" << pXapps[count].m_appInfo.api.systemResponse;
                                    ret = AFM_STATUS_SUCCESS;
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    else
    {
        qWarning() << "NULL pointer returned for pXapps ";
    }
    qDebug() << "XAppHelperInterface::validateAppFps() returned with status " << ret;
    return ret;
}

}

/**
  * @brief xappNotifySystemRequest  Notifying request from application.
  * @param appName - Name of the application.
  * @param reqType - request type.
  * @param reqInfo - request info for request type.
  * @return SUCESS/FAILURE
  */
eAFM_Status xappNotifySystemRequest(const unsigned char *pAppName,
                                        const unsigned char *pReqType,
                                        const unsigned char *pReqInfo)
{
    eAFM_Status status      = AFM_STATUS_FAILED;
    eAFM_Status retStatus   = AFM_STATUS_FAILED;
    tAFM_EventInfo eventInfo;
    XAppHelperInterface *xAppHelperInstance = XAppHelperInterface::getInstance();
    AFMOsUtils *pOsUtilInstance = NULL;
    mqd_t msgQueue = -1;

    do
    {
        if(xAppHelperInstance == NULL)
        {
            qWarning() << "xAppHelper Instance in Unavailable";
            break;
        }

        pOsUtilInstance = xAppHelperInstance->getOsUtilInstance();

        qDebug() << "xappNotifyConfirm OsUtilInstance  " << pOsUtilInstance;

        if (pOsUtilInstance == NULL)
        {
            qWarning() << "OS Util Instance in Unavailable";
            break;
        }

        msgQueue = pOsUtilInstance->msgQueueOpen(AFM_TASK_MSQ_INDEX);

        if (msgQueue == -1)
        {
            qWarning() << "Invalid msg queue";
            break;
        }

        eventInfo.m_eventId = AFM_EVENT_SYSTEM_REQUEST;
        strncpy(eventInfo.m_eventPayload.m_systemRequestInfo.m_appName,
                            (char *)pAppName, strlen((const char*)pAppName) + 1);
        strncpy(eventInfo.m_eventPayload.m_systemRequestInfo.m_reqType,
                            (char *)pReqType, strlen((const char*)pReqType) + 1);
        strncpy(eventInfo.m_eventPayload.m_systemRequestInfo.m_reqInfo,
                            (char *)pReqInfo, strlen((const char*)pReqInfo) + 1);

        uint32_t eventSize = sizeof(eventInfo);

        retStatus = AFM_STATUS_SUCCESS;
        status = pOsUtilInstance->msgQueueSend(msgQueue,
                                                &eventInfo,
                                                eventSize,
                                                AFM_MSGQ_PRIO_HIGH);
        if (status != AFM_STATUS_SUCCESS)
        {
            qWarning() << "Unable to send msg to queue";
            retStatus = AFM_STATUS_FAILED;
        }

        status = pOsUtilInstance->msgQueueClose(&msgQueue);
        if (status != AFM_STATUS_SUCCESS)
        {
            qWarning() << "Message Queue Termination Failed.";
        }

    } while(0);

    return retStatus;
}

/**
  * @brief xappNotifyConfirm  Validates the Function pointers returned by the Apps.
  * @param appName            Name of the App
  * @param xAppState          State of the App
  * @param notifyType         Callback Type - Launch, Exit , Notify, etc
  * @param xAppExitReason     Reason incase of Exit/Suspend
  * @return AFM_API_SUCCESS on Success & AFM_API_FAILED on failure.
  */
eAFM_Status xappNotifyConfirm(const unsigned char *appName, uint32_t xAppState, uint32_t notifyType, uint32_t xAppExitReason)
{
    eAFM_Status status = AFM_STATUS_FAILED;
    tAFM_EventInfo eventInfo;
    XAppHelperInterface *xAppHelperInstance = XAppHelperInterface::getInstance();
    AFMOsUtils *pOsUtilInstance = NULL;
    mqd_t msgQueue = -1;
    eAFM_ExitReason exitReason = AFM_APP_EXIT_REASON_RESERVED;
    eAFM_AppState appState = AFM_APP_STATE_RUNNING;

    qDebug() << "xappNotifyConfirm called ";

    do
    {
        if(xAppHelperInstance == NULL)
        {
            qWarning() << "xAppHelper Instance in Unavailable";
            break;
        }

        status = xAppHelperInstance->getMatchingAppState(xAppState, appState);
        if (AFM_STATUS_SUCCESS != status)
        {
            qWarning() << "Failed to Matching App State";
            break;
        }

        if (XAPP_HELPER_NOTIFY_EXIT_CONFIRM == notifyType)
        {
            status = xAppHelperInstance->getMatchingAppExitReason(xAppExitReason, exitReason);
            if (AFM_STATUS_SUCCESS != status)
            {
                qWarning() << "Failed to Matching App Exit Reason";
                break;
            }
        }

        pOsUtilInstance = xAppHelperInstance->getOsUtilInstance();

        qDebug() << "xappNotifyConfirm OsUtilInstance  " << pOsUtilInstance;

        if (pOsUtilInstance == NULL)
        {
            qWarning() << "OS Util Instance in Unavailable";
            break;
        }

        msgQueue = pOsUtilInstance->msgQueueOpen(AFM_TASK_MSQ_INDEX);

        if (msgQueue == -1)
        {
            qWarning() << "Invalid msg queue";
            break;
        }

        eventInfo.m_eventId = AFM_EVENT_APP_STATE_CHANGE_ACK;
        eventInfo.m_eventPayload.m_appStateChngAckData.m_appId = (eAFM_AppId)getMatchingAppId((const char*)appName);
        eventInfo.m_eventPayload.m_appStateChngAckData.m_appStateAck = appState;
        eventInfo.m_eventPayload.m_appStateChngAckData.m_exitReason = exitReason;

        qDebug() << "appName :" << QString((const char*)appName) << " exit Reason : " << exitReason;

        uint32_t eventSize = sizeof(eventInfo);

        status = pOsUtilInstance->msgQueueSend (msgQueue,
                                                &eventInfo,
                                                eventSize,
                                                AFM_MSGQ_PRIO_HIGH);

        qPerformanceDebug("AppName:%s appState:0x%X reason:0x%X status:0x%X",
                appName,appState,exitReason,status);

        if (status != AFM_STATUS_SUCCESS)
        {
            qWarning() << "Unable to send msg to queue";
        }

        status = pOsUtilInstance->msgQueueClose(&msgQueue);
        if (status == AFM_STATUS_SUCCESS)
        {
            qDebug() << "msgQueueClose";
        }
        else
        {
            qDebug() << "Termination failed";
        }
    } while(0);
    return status;
}

/**
  * @brief xappNotifyAppResetStatus  Callback to notify the Reset Apps status.
  * @param appName - Name of the App
  * @return AFM_API_SUCCESS on Success & AFM_API_FAILED on failure.
  */
eAFM_Status xappNotifyAppResetStatus(const unsigned char *appName)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;
    eAFM_AppId appId = AFM_APP_ID_INVALID;
    mqd_t msgQueue = -1;
    tAFM_EventInfo appResetEventInfo;
    XAppHelperInterface *xAppHelperInstance = XAppHelperInterface::getInstance();
    AFMOsUtils *pOsUtilInstance = NULL;

    qDebug() << "xappNotifyAppResetStatus called";

    if (NULL != xAppHelperInstance)
    {
        pOsUtilInstance = xAppHelperInstance->getOsUtilInstance();
    }
    if (NULL != pOsUtilInstance)
    {
        appId = (eAFM_AppId)getMatchingAppId((const char*)appName);
        msgQueue = pOsUtilInstance->msgQueueOpen(AFM_TASK_MSQ_INDEX);
        if (-1 != msgQueue)
        {
            appResetEventInfo.m_eventId = AFM_EVENT_RESET_APP_ACK;
            appResetEventInfo.m_eventPayload.m_appResetEventInfo.m_appId = appId;
            appResetEventInfo.m_eventPayload.m_appResetEventInfo.m_appResetMode = AFM_APP_RESET_MODE_FULL;
            uint32_t eventSize = sizeof(appResetEventInfo);

            retStatus = pOsUtilInstance->msgQueueSend (msgQueue,
                                                        &appResetEventInfo,
                                                        eventSize,
                                                        AFM_MSGQ_PRIO_HIGH);
            if (retStatus != AFM_STATUS_SUCCESS)
            {
                qWarning() << "Unable to send App Reset Ack to AFM Task for App:" << QString((const char*)appName);
            }
            else
            {
                qDebug() << "Reset Notify success for AppName:" << QString((const char*)appName);
            }
            retStatus = pOsUtilInstance->msgQueueClose(&msgQueue);
            if (AFM_STATUS_SUCCESS != retStatus)
            {
                qWarning() << "Termination failed";
            }
        }
        else
        {
            qWarning() << "Invalid msg queue";
        }
    }
    else
    {
        qWarning() << "Failed to Create AFMOsUtils Instance";
    }

    return retStatus;
}

/**
  * @brief xappReportAppSettingsChange - Callback to report the App Setting Change.
  * @param appName - Name of the Pre-Integrated App.
  * @param settingName - Name of the Pre-Integrated App setting.
  * @param settingValue - Value of the Pre-Integrated App setting.
  * @return AFM_API_SUCCESS on Success & AFM_API_FAILED on Failure.
  */
eAFM_Status xappReportAppSettingsChange(const unsigned char *appName, const unsigned char *settingName,
                                       const unsigned char *settingValue)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED;
    eAFM_AppId appId = AFM_APP_ID_INVALID;
    mqd_t msgQueue = -1;

    do
    {
        XAppHelperInterface *xAppHelperInstance = XAppHelperInterface::getInstance();
        if (NULL == xAppHelperInstance)
        {
            qWarning() << "Failed to get xAppHelper Instance";
            break;
        }

        AFMOsUtils *pOsUtilInstance = xAppHelperInstance->getOsUtilInstance();
        if (NULL == pOsUtilInstance)
        {
            qWarning() << "Failed to get AFMOsUtils Instance";
            break;
        }

        appId = (eAFM_AppId)getMatchingAppId((const char*)appName);
        if (AFM_APP_ID_INVALID == appId)
        {
            qWarning() << "Invalid App Id for App:" << QString((const char*)appName);
            break;
        }

        if ((NULL == settingName) || (NULL == settingValue))
        {
            qWarning() << "Invalid Setting Name or Invalid Setting Value for App:" << QString((const char*)appName);
            break;
        }

        int settingNameLength = strlen((const char*)settingName) + 1; //Adding one for NULL Character
        if (AFM_MAX_SYS_SETTING_NAME_SIZE < settingNameLength)
        {
            qWarning() << "Invalid Setting Name Length for App:" << QString((const char*)appName);
            break;
        }

        int settingValLength = strlen((const char*)settingValue) + 1; //Adding one for NULL Character
        if (AFM_MAX_SYS_SETTING_VALUE_SIZE < settingValLength)
        {
            qWarning() << "Invalid Setting Value Length for App:" << QString((const char*)appName);
            break;
        }

        msgQueue = pOsUtilInstance->msgQueueOpen(AFM_TASK_MSQ_INDEX);
        if (-1 == msgQueue)
        {
            qWarning() << "Invalid Msg Queue";
            break;
        }

        tAFM_EventInfo appSettingChangeInfo;
        appSettingChangeInfo.m_eventId = AFM_EVENT_REPORT_APP_SETTINGS_CHANGE;
        appSettingChangeInfo.m_eventPayload.m_appSettingChngEventData.m_appId = appId;
        /* Copy Setting Name and Value to the Reported App Settings Changed Message */
        strncpy(appSettingChangeInfo.m_eventPayload.m_appSettingChngEventData.m_settingsName,
                (const char*)settingName, settingNameLength);
        strncpy(appSettingChangeInfo.m_eventPayload.m_appSettingChngEventData.m_settingsValue,
                (const char*)settingValue, settingValLength);

        uint32_t eventSize = sizeof(appSettingChangeInfo);

        retStatus = pOsUtilInstance->msgQueueSend (msgQueue, &appSettingChangeInfo,
                                                   eventSize, AFM_MSGQ_PRIO_HIGH);
        if (AFM_STATUS_SUCCESS != retStatus)
        {
            qWarning() << "Unable to send App Settings Change Info to AFM Task for App:"
                       << QString((const char*)appName) << " for Setting:" << QString((const char*)settingName)
                       << " with Value:" << QString((const char*)settingValue);
            retStatus = AFM_STATUS_FAILED;
        }

        qDebug() << "Successfully Notified App Settings Change Info to AFM Task for App:"
                 << QString((const char*)appName) << " for Setting:" << QString((const char*)settingName)
                 << " with Value:" << QString((const char*)settingValue);

        retStatus = pOsUtilInstance->msgQueueClose(&msgQueue);
        if (AFM_STATUS_SUCCESS != retStatus)
        {
            qWarning() << "Msg Queue Close failed";
            retStatus = AFM_STATUS_FAILED;
        }
    } while(0);

    return retStatus;
}


#ifdef ENABLE_NETFLIX_PRE_INTEGRATED_OTT_APP

/**
  * @brief netflixAppLaunchConfirm  Callback that confirms Pre-integrated OTT App Launch. It posts this event to Master App task.
  * @param appName  Name of the Pre-integrated OTT App.
  * @param appState State of the Pre-integrated OTT App to be moved into while launching.
  * @return 0 on Success & -1 on failure.
  */
int32_t netflixAppLaunchConfirm(const unsigned char *appName, uint32_t appState)
{
    uint32_t notifyType = XAPP_HELPER_NOTIFY_LAUNCH_CONFIRM;
    uint32_t reason = 0; //Dummy reason as it will not used in case of launch
    int32_t retStatus = XAPP_HELPER_STATUS_SUCCESS; //Return Status of Callback API
    eAFM_Status status = AFM_STATUS_FAILED; // Status of Confirmation Notification API

    status = xappNotifyConfirm(appName, appState, notifyType, reason);
    if (AFM_STATUS_SUCCESS != status)
    {
        qWarning() << "Failed to Notify Netflix App Launch Confirmation. Status:" << status;
        retStatus = XAPP_HELPER_STATUS_FAILED;
    }

    return retStatus;
}

/**
  * @brief netflixAppExitConfirm Callback that confirms Pre-integrated OTT App Exit. It posts this event to Master App task.
  * @param appName  Name of the Pre-integrated OTT App.
  * @param appState State of the Pre-integrated OTT App to be moved into while launching.
  * @param reason   Reason for Pre-integrated OTT App Exit.
  * @return 0 on Success & -1 on failure.
  */
int32_t netflixAppExitConfirm(const unsigned char *appName, uint32_t appState, uint32_t reason, const unsigned char *description)
{
    Q_UNUSED(description);
    uint32_t notifyType = XAPP_HELPER_NOTIFY_EXIT_CONFIRM;
    int32_t retStatus = XAPP_HELPER_STATUS_SUCCESS; //Return Status of Callback API
    eAFM_Status status = AFM_STATUS_FAILED; // Status of Confirmation Notification API

    status = xappNotifyConfirm(appName, appState, notifyType, reason);
    if (AFM_STATUS_SUCCESS != status)
    {
        qWarning() << "Failed to Notify Netflix App Exit Confirmation. Status:" << status;
        retStatus = XAPP_HELPER_STATUS_FAILED;
    }

    return retStatus;
}

/**
  * @brief netflixAppStateConfirm Callback that confirms Pre-integrated OTT App State. It posts this event to Master App task.
  * @param appName  Name of the Pre-integrated OTT App.
  * @param appState State of the Pre-integrated OTT App moved.
  * @return 0 on Success & -1 on failure.
  */
int32_t netflixAppStateConfirm(const unsigned char *appName, uint32_t appState, uint32_t reason)
{
    uint32_t notifyType = XAPP_HELPER_NOTIFY_STATE_CONFIRM;
    int32_t retStatus = XAPP_HELPER_STATUS_SUCCESS; //Return Status of Callback API
    eAFM_Status status = AFM_STATUS_FAILED; // Status of Confirmation Notification API

    if ((XAPP_STATE_KILLED == appState) || (XAPP_STATE_SUSPENDED == appState))
    {
        notifyType = XAPP_HELPER_NOTIFY_EXIT_CONFIRM;
    }

    status = xappNotifyConfirm(appName, appState, notifyType, reason);
    if (AFM_STATUS_SUCCESS != status)
    {
        qWarning() << "Failed to Notify Netflix App State Confirmation. Status:" << status;
        retStatus = XAPP_HELPER_STATUS_FAILED;
    }

    return retStatus;
}

/**
  * @brief netflixAppKeyProcessConfirm Callback that confirms key is processed by Pre-integrated OTT App State. It posts this event to Master App task.
  * @param appName Name of the Pre-integrated OTT App.
  * @param key     Value of the key processed.
  * @return 0 on Success & -1 on failure.
  */
int32_t netflixAppKeyProcessConfirm(const unsigned char *appName, uint32_t key)
{
    qDebug() << "netflixAppKeyProcessConfirm" << "appName" << QString((const char*)appName) <<" Key : " << hex << key;
    return XAPP_HELPER_STATUS_SUCCESS;
}

/**
  * @brief netflixAppResetConfirm Callback that confirms Pre-integrated OTT App was reset.
  *           It posts this event to AppFramework Manager task.
  * @param appName Name of the Pre-integrated OTT App.
  * @return - XAPP_HELPER_STATUS_SUCCESS on Success & XAPP_HELPER_STATUS_FAILED on failure.
  */
int32_t netflixAppResetConfirm(const unsigned char *appName)
{
    eAFM_Status status = AFM_STATUS_FAILED; // Status of Confirmation Notification API
    int32_t retStatus = XAPP_HELPER_STATUS_SUCCESS; //Return Status of Callback API

    qDebug() << "netflixAppResetConfirm" << "appName" << QString((const char*)appName);
    status = xappNotifyAppResetStatus(appName);
    if (AFM_STATUS_SUCCESS != status)
    {
        qWarning() << "Failed to Notify Netflix App Reset Confirmation. Status: " << status;
        retStatus = XAPP_HELPER_STATUS_FAILED;
    }
    return retStatus;

}

/**
 * @brief netflixSystemRequest() - request to retrieve or validate information on system
 * @param appName - Name of the application.
 * @param reqType - request type.
 * @param reqInfo - request info for request type.
 * returns XAPP_HELPER_STATUS_SUCCESS/XAPP_HELPER_STATUS_FAILED
 */
int32_t netflixSystemRequest(const unsigned char *appName, const unsigned char *reqType, const unsigned char *reqInfo)
{
    /* Currently systemrequest for netflixApp is not supported */
    qDebug() << "netflixSystemRequest -> " << "appName:" << QString((const char*)appName)
             << " reqType:" << QString((const char*)reqType) << " reqInfo:" << QString((const char*)reqInfo);
    return XAPP_HELPER_STATUS_SUCCESS;
}

/**
  * @brief netflixAppReportSettingsChange Callback that reports change in Pre-integrated OTT App setting. It posts this event to AFM task.
  * @param appName      Name of the Pre-integrated OTT App.
  * @param settingName  Name of the Pre-integrated OTT App setting.
  * @param settingValue Value of the Pre-integrated OTT App setting.
  * @return 0 on Success & -1 on failure.
  */
int32_t netflixAppReportSettingsChange(const unsigned char *appName, const unsigned char *settingName, const unsigned char *settingValue)
{
    /* Currently no Settings Change is needed to be reported for netflixApp */
    qDebug() << "netflixAppReportSettingsChange -> " << "appName:" << QString((const char*)appName)
             << " settingName:" << QString((const char*)settingName) << " settingValue:" << QString((const char*)settingValue);
    return XAPP_HELPER_STATUS_SUCCESS;
}

/**
  * @brief netflixAppSettingsUpdateConfirm Callback that confirms that Pre-integrated OTT App setting got updated. It posts this event to Master App task.
  * @param appName      Name of the Pre-integrated OTT App.
  * @param settingName  Name of the Pre-integrated OTT App setting.
  * @param settingValue Value of the Pre-integrated OTT App setting.
  * @return 0 on Success & -1 on failure.
  */
int32_t netflixAppSettingsUpdateConfirm(const unsigned char *appName, const unsigned char *settingName, const unsigned char *settingValue)
{
    /* Currently no need to notify Settings Update Confirmation */
    qDebug() << "netflixAppSettingsUpdateConfirm -> " << "appName:" << QString((const char*)appName)
             << " settingName:" << QString((const char*)settingName) << " settingValue:" << QString((const char*)settingValue);
    return XAPP_HELPER_STATUS_SUCCESS;
}

/**
  * @brief netflixAppPayloadHandleConfirm Callback that confirms that Pre-Integrated OTT App has handled the Payload. It posts this event to AFM task.
  * @param appName      Name of the Pre-Integrated OTT App.
  * @param payloadType  Type of the Payload sent to Pre-Integrated OTT App.
  * @param status       Status of Payload Handling by Pre-Integrated OTT App.
  * @param failureReason Reason incase of Failure in Handling Payload by Pre-Integrated OTT App.
  * @return 0 on Success & -1 on failure.
  */
int32_t netflixAppPayloadHandleConfirm(const unsigned char *appName, const unsigned char *payloadType, uint32_t status, const unsigned char *failureReason)
{
    /* Currently no need to notify Payload handled Confirmation */
    qDebug() << "netflixAppPayloadHandleConfirm -> " << "appName:" << QString((const char*)appName) << " status:" << status
             << " payloadType:" << QString((const char*)payloadType) << " failureReason:" << QString((const char*)failureReason);
    return XAPP_HELPER_STATUS_SUCCESS;
}

#endif //ENABLE_NETFLIX_PRE_INTEGRATED_OTT_APP

#ifdef ENABLE_METRO_PRE_INTEGRATED_OTT_APP

/**
  * @brief metroAppLaunchConfirm  Callback that confirms Pre-integrated OTT App Launch. It posts this event to Master App task.
  * @param appName  Name of the Pre-integrated OTT App.
  * @param appState State of the Pre-integrated OTT App to be moved into while launching.
  * @return 0 on Success & -1 on failure.
  */
int32_t metroAppLaunchConfirm(const unsigned char *appName, uint32_t appState)
{
    uint32_t notifyType = XAPP_HELPER_NOTIFY_LAUNCH_CONFIRM;
    uint32_t reason = 0; //Dummy reason as it will not used in case of launch
    int32_t retStatus = XAPP_HELPER_STATUS_SUCCESS; //Return Status of Callback API
    eAFM_Status status = AFM_STATUS_FAILED; // Status of Confirmation Notification API

    status = xappNotifyConfirm(appName, appState, notifyType, reason);
    if (AFM_STATUS_SUCCESS != status)
    {
        qWarning() << "Failed to Notify metro App Launch Confirmation. Status:" << status;
        retStatus = XAPP_HELPER_STATUS_FAILED;
    }

    return retStatus;
}

/**
  * @brief metroAppExitConfirm Callback that confirms Pre-integrated OTT App Exit. It posts this event to Master App task.
  * @param appName  Name of the Pre-integrated OTT App.
  * @param appState State of the Pre-integrated OTT App to be moved into while exiting.
  * @param reason   Reason for Pre-integrated OTT App Exit.
  * @param description   Description for Pre-integrated OTT App Exit.
  * @return 0 on Success & -1 on failure.
  */
int32_t metroAppExitConfirm(const unsigned char *appName, uint32_t appState, uint32_t reason, const unsigned char *description)
{
    Q_UNUSED(description);
    uint32_t notifyType = XAPP_HELPER_NOTIFY_EXIT_CONFIRM;
    int32_t retStatus = XAPP_HELPER_STATUS_SUCCESS; //Return Status of Callback API
    eAFM_Status status = AFM_STATUS_FAILED; // Status of Confirmation Notification API

    status = xappNotifyConfirm(appName, appState, notifyType, reason);
    if (AFM_STATUS_SUCCESS != status)
    {
        qWarning() << "Failed to Notify metro App Exit Confirmation. Status:" << status;
        retStatus = XAPP_HELPER_STATUS_FAILED;
    }

    return retStatus;
}

/**
  * @brief metroAppStateConfirm Callback that confirms Pre-integrated OTT App State. It posts this event to Master App task.
  * @param appName  Name of the Pre-integrated OTT App.
  * @param appState State of the Pre-integrated OTT App moved.
  * @param reason   Reason for Pre-integrated OTT App.
  * @return 0 on Success & -1 on failure.
  */
int32_t metroAppStateConfirm(const unsigned char *appName, uint32_t appState, uint32_t reason)
{
    uint32_t notifyType = XAPP_HELPER_NOTIFY_STATE_CONFIRM;
    int32_t retStatus = XAPP_HELPER_STATUS_SUCCESS; //Return Status of Callback API
    eAFM_Status status = AFM_STATUS_FAILED; // Status of Confirmation Notification API

    if ((XAPP_STATE_KILLED == appState) || (XAPP_STATE_SUSPENDED == appState))
    {
        notifyType = XAPP_HELPER_NOTIFY_EXIT_CONFIRM;
    }

    status = xappNotifyConfirm(appName, appState, notifyType, reason);
    if (AFM_STATUS_SUCCESS != status)
    {
        qWarning() << "Failed to Notify metro App State Confirmation. Status:" << status;
        retStatus = XAPP_HELPER_STATUS_FAILED;
    }

    return retStatus;
}

/**
  * @brief metroAppKeyProcessConfirm Callback that confirms key is processed by Pre-integrated OTT App State. It posts this event to Master App task.
  * @param appName Name of the Pre-integrated OTT App.
  * @param key     Value of the key processed.
  * @return 0 on Success & -1 on failure.
  */
int32_t metroAppKeyProcessConfirm(const unsigned char *appName, uint32_t key)
{
    qDebug() << "metroAppKeyProcessConfirm" << "appName" << QString((const char*)appName) <<" Key : " << key;
    return XAPP_HELPER_STATUS_SUCCESS;
}

/**
  * @brief metroAppResetConfirm Callback that confirms Pre-integrated OTT App was reset.
  *           It posts this event to AppFramework Manager task.
  * @param appName Name of the Pre-integrated OTT App.
  * @return - XAPP_HELPER_STATUS_SUCCESS on Success & XAPP_HELPER_STATUS_FAILED on failure.
  */
int32_t metroAppResetConfirm(const unsigned char *appName)
{
    eAFM_Status status = AFM_STATUS_FAILED; // Status of Confirmation Notification API
    int32_t retStatus = XAPP_HELPER_STATUS_SUCCESS; //Return Status of Callback API

    qDebug() << "metroAppResetConfirm" << "appName" << QString((const char*)appName);
    status = xappNotifyAppResetStatus(appName);
    if (AFM_STATUS_SUCCESS != status)
    {
        qWarning() << "Failed to Notify metro App Reset Confirmation. Status: " << status;
        retStatus = XAPP_HELPER_STATUS_FAILED;
    }
    return retStatus;

}

/**
 * @brief metroSystemRequest() - request to retrieve or validate information on system
 * @param appName - Name of the application.
 * @param reqType - request type.
 * @param reqInfo - request info for request type.
 * returns XAPP_HELPER_STATUS_SUCCESS/XAPP_HELPER_STATUS_FAILED
 */
int32_t metroSystemRequest(const unsigned char *appName, const unsigned char *reqType, const unsigned char *reqInfo)
{
    int32_t retStatus = XAPP_HELPER_STATUS_SUCCESS; //Return Status of Callback API
    eAFM_Status status = AFM_STATUS_FAILED; // Status of Confirmation Notification API

    status = xappNotifySystemRequest(appName, reqType, reqInfo);

    if (AFM_STATUS_SUCCESS != status)
    {
        qWarning() << "Failed to Notify system request with Status:" << status;
        retStatus = XAPP_HELPER_STATUS_FAILED;
    }

    return retStatus;
}

/**
  * @brief metroAppReportSettingsChange Callback that reports change in Pre-integrated OTT App setting. It posts this event to AFM task.
  * @param appName      Name of the Pre-integrated OTT App.
  * @param settingName  Name of the Pre-integrated OTT App setting.
  * @param settingValue Value of the Pre-integrated OTT App setting.
  * @return 0 on Success & -1 on failure.
  */
int32_t metroAppReportSettingsChange(const unsigned char *appName, const unsigned char *settingName, const unsigned char *settingValue)
{
    /* Currently no Settings Change is needed to be reported for metroApp */
    qDebug() << "metroAppReportSettingsChange -> " << "appName:" << QString((const char*)appName)
             << " settingName:" << QString((const char*)settingName) << " settingValue:" << QString((const char*)settingValue);
    return XAPP_HELPER_STATUS_SUCCESS;
}

/**
  * @brief metroAppSettingsUpdateConfirm Callback that confirms that Pre-integrated OTT App setting got updated. It posts this event to Master App task.
  * @param appName      Name of the Pre-integrated OTT App.
  * @param settingName  Name of the Pre-integrated OTT App setting.
  * @param settingValue Value of the Pre-integrated OTT App setting.
  * @return 0 on Success & -1 on failure.
  */
int32_t metroAppSettingsUpdateConfirm(const unsigned char *appName, const unsigned char *settingName, const unsigned char *settingValue)
{
    /* Currently no need to notify Settings Update Confirmation */
    qDebug() << "metroAppSettingsUpdateConfirm -> " << "appName:" << QString((const char*)appName)
             << " settingName:" << QString((const char*)settingName) << " settingValue:" << QString((const char*)settingValue);
    return XAPP_HELPER_STATUS_SUCCESS;
}

/**
  * @brief metroAppPayloadHandleConfirm Callback that confirms that Pre-Integrated OTT App has handled the Payload. It posts this event to AFM task.
  * @param appName      Name of the Pre-Integrated OTT App.
  * @param payloadType  Type of the Payload sent to Pre-Integrated OTT App.
  * @param status       Status of Payload Handling by Pre-Integrated OTT App.
  * @param failureReason Reason incase of Failure in Handling Payload by Pre-Integrated OTT App.
  * @return 0 on Success & -1 on failure.
  */
int32_t metroAppPayloadHandleConfirm(const unsigned char *appName, const unsigned char *payloadType, uint32_t status, const unsigned char *failureReason)
{
    /* Currently no need to notify Payload handled Confirmation */
    qDebug() << "metroAppPayloadHandleConfirm -> " << "appName:" << QString((const char*)appName) << " status:" << status
             << " payloadType:" << QString((const char*)payloadType) << " failureReason:" << QString((const char*)failureReason);
    return XAPP_HELPER_STATUS_SUCCESS;
}

#endif //ENABLE_METRO_PRE_INTEGRATED_OTT_APP


#ifdef ENABLE_YOUTUBE_PRE_INTEGRATED_OTT_APP
/**
  * @brief youtubeAppLaunchConfirm Callback that confirms Pre-integrated OTT App Launch. It posts this event to Master App task.
  * @param appName  Name of the Pre-integrated OTT App.
  * @param appState State of the Pre-integrated OTT App to be moved into while launching.
  * @return 0 on Success & -1 on failure.
  */
int32_t youtubeAppLaunchConfirm(const unsigned char *appName, uint32_t appState)
{
    uint32_t notifyType = XAPP_HELPER_NOTIFY_LAUNCH_CONFIRM;
    uint32_t reason = 0; //Dummy reason as it will not used in case of launch
    int32_t retStatus = XAPP_HELPER_STATUS_SUCCESS; //Return Status of Callback API
    eAFM_Status status = AFM_STATUS_FAILED; // Status of Confirmation Notification API

    status = xappNotifyConfirm(appName, appState, notifyType, reason);
    if (AFM_STATUS_SUCCESS != status)
    {
        qWarning() << "Failed to Notify Youtube App Launch Confirmation. Status:" << status;
        retStatus = XAPP_HELPER_STATUS_FAILED;
    }

    return retStatus;
}

/**
  * @brief youtubeAppExitConfirm Callback that confirms Pre-integrated OTT App Exit. It posts this event to Master App task.
  * @param appName  Name of the Pre-integrated OTT App.
  * @param appState State of the Pre-integrated OTT App to be moved into while launching.
  * @param reason   Reason for Pre-integrated OTT App Exit.
  * @return 0 on Success & -1 on failure.
  */
int32_t youtubeAppExitConfirm(const unsigned char *appName, uint32_t appState, uint32_t reason, const unsigned char *description)
{
    Q_UNUSED(description);
    uint32_t notifyType = XAPP_HELPER_NOTIFY_EXIT_CONFIRM;
    int32_t retStatus = XAPP_HELPER_STATUS_SUCCESS; //Return Status of Callback API
    eAFM_Status status = AFM_STATUS_FAILED; // Status of Confirmation Notification API

    status = xappNotifyConfirm(appName, appState, notifyType, reason);
    if (AFM_STATUS_SUCCESS != status)
    {
        qWarning() << "Failed to Notify Youtube App Exit Confirmation. Status:" << status;
        retStatus = XAPP_HELPER_STATUS_FAILED;
    }

    return retStatus;
}

/**
  * @brief youtubeAppStateConfirm Callback that confirms Pre-integrated OTT App State. It posts this event to Master App task.
  * @param appName  Name of the Pre-integrated OTT App.
  * @param appState State of the Pre-integrated OTT App moved.
  * @return 0 on Success & -1 on failure.
  */
int32_t youtubeAppStateConfirm(const unsigned char *appName, uint32_t appState, uint32_t reason)
{
    uint32_t notifyType = XAPP_HELPER_NOTIFY_STATE_CONFIRM;
    int32_t retStatus = XAPP_HELPER_STATUS_SUCCESS; //Return Status of Callback API
    eAFM_Status status = AFM_STATUS_FAILED; // Status of Confirmation Notification API

    if ((XAPP_STATE_KILLED == appState) || (XAPP_STATE_SUSPENDED == appState))
    {
        notifyType = XAPP_HELPER_NOTIFY_EXIT_CONFIRM;
    }

    status = xappNotifyConfirm(appName, appState, notifyType, reason);
    if (AFM_STATUS_SUCCESS != status)
    {
        qWarning() << "Failed to Notify Youtube App State Confirmation. Status:" << status;
        retStatus = XAPP_HELPER_STATUS_FAILED;
    }

    return retStatus;
}

/**
  * @brief youtbeAppKeyProcessConfirm Callback that confirms key is processed by Pre-integrated OTT App State. It posts this event to Master App task.
  * @param appName  Name of the Pre-integrated OTT App.
  * @param key      Value of the key processed.
  * @return 0 on Success & -1 on failure.
  */
int32_t youtubeAppKeyProcessConfirm(const unsigned char *appName, uint32_t key)
{
    qDebug() << "youtubeAppKeyProcessConfirm" << "appName" << QString((const char*)appName) <<" Key : " << hex << key;
    return XAPP_HELPER_STATUS_SUCCESS;
}

/**
  * @brief youtubeAppResetConfirm Callback that confirms Pre-integrated OTT App was reset.
  *           It posts this event to AppFramework Manager task.
  * @param appName Name of the Pre-integrated OTT App.
  * @return - XAPP_HELPER_STATUS_SUCCESS on Success & XAPP_HELPER_STATUS_FAILED on failure.
  */
int32_t youtubeAppResetConfirm(const unsigned char *appName)
{
    eAFM_Status status = AFM_STATUS_FAILED; // Status of Confirmation Notification API
    int32_t retStatus = XAPP_HELPER_STATUS_SUCCESS; //Return Status of Callback API

    qDebug() << "youtubeAppResetConfirm" << "appName" << QString((const char*)appName);
    status = xappNotifyAppResetStatus(appName);
    if (AFM_STATUS_SUCCESS != status)
    {
        qWarning() << "Failed to Notify YouTube App Reset Confirmation. Status: " << status;
        retStatus = XAPP_HELPER_STATUS_FAILED;
    }
    return retStatus;
}

/**
 * @brief youtubeSystemRequest() - request to retrieve or validate information on system
 * @param appName - Name of the application.
 * @param reqType - request type.
 * @param reqInfo - request info for request type.
 * returns XAPP_HELPER_STATUS_SUCCESS/XAPP_HELPER_STATUS_FAILED
 */
int32_t youtubeSystemRequest(const unsigned char *appName, const unsigned char *reqType, const unsigned char *reqInfo)
{
    /* Currently systemrequest for youtube is not supported */
    qDebug() << "youtubeSystemRequest -> " << "appName:" << QString((const char*)appName)
             << " reqType:" << QString((const char*)reqType) << " reqInfo:" << QString((const char*)reqInfo);
    return XAPP_HELPER_STATUS_SUCCESS;
}

/**
  * @brief youtubeAppReportSettingsChange Callback that reports change in Pre-integrated OTT App setting. It posts this event to AFM task.
  * @param appName      Name of the Pre-integrated OTT App.
  * @param settingName  Name of the Pre-integrated OTT App setting.
  * @param settingValue Value of the Pre-integrated OTT App setting.
  * @return 0 on Success & -1 on failure.
  */
int32_t youtubeAppReportSettingsChange(const unsigned char *appName, const unsigned char *settingName, const unsigned char *settingValue)
{
    /* Currently no Settings Change is needed to be reported for youtubeApp */
    qDebug() << "youtubeAppReportSettingsChange -> " << "appName:" << QString((const char*)appName)
             << " settingName:" << QString((const char*)settingName) << " settingValue:" << QString((const char*)settingValue);
    return XAPP_HELPER_STATUS_SUCCESS;
}

/**
  * @brief youtubeAppSettingsUpdateConfirm Callback that confirms that Pre-integrated OTT App setting got updated. It posts this event to Master App task.
  * @param appName      Name of the Pre-integrated OTT App.
  * @param settingName  Name of the Pre-integrated OTT App setting.
  * @param settingValue Value of the Pre-integrated OTT App setting.
  * @return 0 on Success & -1 on failure.
  */
int32_t youtubeAppSettingsUpdateConfirm(const unsigned char *appName, const unsigned char *settingName,const unsigned char *settingValue)
{
    /* Currently no need to notify Settings Update Confirmation */
    qDebug() << "youtubeAppSettingsUpdateConfirm -> " << "appName:" << QString((const char*)appName)
             << " settingName:" << QString((const char*)settingName) << " settingValue:" << QString((const char*)settingValue);
    return XAPP_HELPER_STATUS_SUCCESS;
}

/**
  * @brief youtubeAppPayloadHandleConfirm Callback that confirms that Pre-Integrated OTT App has handled the Payload. It posts this event to AFM task.
  * @param appName      Name of the Pre-Integrated OTT App.
  * @param payloadType  Type of the Payload sent to Pre-Integrated OTT App.
  * @param status       Status of Payload Handling by Pre-Integrated OTT App.
  * @param failureReason Reason incase of Failure in Handling Payload by Pre-Integrated OTT App.
  * @return 0 on Success & -1 on failure.
  */
int32_t youtubeAppPayloadHandleConfirm(const unsigned char *appName, const unsigned char *payloadType, uint32_t status, const unsigned char *failureReason)
{
    /* Currently no need to notify Payload handled Confirmation */
    qDebug() << "youtubeAppPayloadHandleConfirm -> " << "appName:" << QString((const char*)appName) << " status:" << status
             << " payloadType:" << QString((const char*)payloadType) << " failureReason:" << QString((const char*)failureReason);
    return XAPP_HELPER_STATUS_SUCCESS;
}

#endif //ENABLE_YOUTUBE_PRE_INTEGRATED_OTT_APP


#ifdef ENABLE_PRIMEVIDEO_PRE_INTEGRATED_OTT_APP
/**
  * @brief primeVideoAppLaunchConfirm Callback that confirms Pre-integrated OTT App Launch. It posts this event to Master App task.
  * @param appName  Name of the Pre-integrated OTT App.
  * @param appState State of the Pre-integrated OTT App to be moved into while launching.
  * @return 0 on Success & -1 on failure.
  */
int32_t primeVideoAppLaunchConfirm(const unsigned char *appName, uint32_t appState)
{
    uint32_t notifyType = XAPP_HELPER_NOTIFY_LAUNCH_CONFIRM;
    uint32_t reason = 0; //Dummy reason as it will not used in case of launch
    int32_t retStatus = XAPP_HELPER_STATUS_SUCCESS; //Return Status of Callback API
    eAFM_Status status = AFM_STATUS_FAILED; // Status of Confirmation Notification API

    status = xappNotifyConfirm(appName, appState, notifyType, reason);
    if (AFM_STATUS_SUCCESS != status)
    {
        qWarning() << "Failed to Notify Amazon PrimeVideo App Launch Confirmation. Status:" << status;
        retStatus = XAPP_HELPER_STATUS_FAILED;
    }

    return retStatus;
}

/**
  * @brief primeVideoAppExitConfirm Callback that confirms Pre-integrated OTT App Exit. It posts this event to Master App task.
  * @param appName  Name of the Pre-integrated OTT App.
  * @param appState State of the Pre-integrated OTT App to be moved into while launching.
  * @param reason   Reason for Pre-integrated OTT App Exit.
  * @return 0 on Success & -1 on failure.
  */
int32_t primeVideoAppExitConfirm(const unsigned char *appName, uint32_t appState, uint32_t reason, const unsigned char *description)
{
    Q_UNUSED(description);
    uint32_t notifyType = XAPP_HELPER_NOTIFY_EXIT_CONFIRM;
    int32_t retStatus = XAPP_HELPER_STATUS_SUCCESS; //Return Status of Callback API
    eAFM_Status status = AFM_STATUS_FAILED; // Status of Confirmation Notification API

    status = xappNotifyConfirm(appName, appState, notifyType, reason);
    if (AFM_STATUS_SUCCESS != status)
    {
        qWarning() << "Failed to Notify Amazon PrimeVideo App Exit Confirmation. Status:" << status;
        retStatus = XAPP_HELPER_STATUS_FAILED;
    }

    return retStatus;
}

/**
  * @brief primeVideoAppStateConfirm Callback that confirms Pre-integrated OTT App State. It posts this event to Master App task.
  * @param appName  Name of the Pre-integrated OTT App.
  * @param appState State of the Pre-integrated OTT App moved.
  * @return 0 on Success & -1 on failure.
  */
int32_t primeVideoAppStateConfirm(const unsigned char *appName, uint32_t appState, uint32_t reason)
{
    uint32_t notifyType = XAPP_HELPER_NOTIFY_STATE_CONFIRM;
    int32_t retStatus = XAPP_HELPER_STATUS_SUCCESS; //Return Status of Callback API
    eAFM_Status status = AFM_STATUS_FAILED; // Status of Confirmation Notification API

    if ((XAPP_STATE_KILLED == appState) || (XAPP_STATE_SUSPENDED == appState))
    {
        notifyType = XAPP_HELPER_NOTIFY_EXIT_CONFIRM;
    }

    status = xappNotifyConfirm(appName, appState, notifyType, reason);
    if (AFM_STATUS_SUCCESS != status)
    {
        qWarning() << "Failed to Notify Amazon PrimeVideo App State Confirmation. Status:" << status;
        retStatus = XAPP_HELPER_STATUS_FAILED;
    }

    return retStatus;
}

/**
  * @brief primeVideoAppKeyProcessConfirm Callback that confirms key is processed by Pre-integrated OTT App State. It posts this event to Master App task.
  * @param appName  Name of the Pre-integrated OTT App.
  * @param key      Value of the key processed.
  * @return 0 on Success & -1 on failure.
  */
int32_t primeVideoAppKeyProcessConfirm(const unsigned char *appName, uint32_t key)
{
    qDebug() << "primeVideoAppKeyProcessConfirm" << "appName" << QString((const char*)appName) <<" Key : " << hex << key;
    return XAPP_HELPER_STATUS_SUCCESS;
}

/**
  * @brief primeVideoAppResetConfirm Callback that confirms Pre-integrated OTT App was reset.
  *           It posts this event to AppFramework Manager task.
  * @param appName  Name of the Pre-integrated OTT App.
  * @return - XAPP_HELPER_STATUS_SUCCESS on Success & XAPP_HELPER_STATUS_FAILED on failure.
  */
int32_t primeVideoAppResetConfirm(const unsigned char *appName)
{
    eAFM_Status status = AFM_STATUS_FAILED; // Status of Confirmation Notification API
    int32_t retStatus = XAPP_HELPER_STATUS_SUCCESS; //Return Status of Callback API

    qDebug() << "primeVideoAppResetConfirm" << "appName" << QString((const char*)appName);
    status = xappNotifyAppResetStatus(appName);
    if (AFM_STATUS_SUCCESS != status)
    {
        qWarning() << "Failed to Notify Amazon PrimeVideo App Reset Confirmation. Status:" << status;
        retStatus = XAPP_HELPER_STATUS_FAILED;
    }
    return retStatus;
}

/**
 * @brief primeVideoSystemRequest() - request to retrieve or validate information on system
 * @param appName - Name of the application.
 * @param reqType - request type.
 * @param reqInfo - request info for request type.
 * returns XAPP_HELPER_STATUS_SUCCESS/XAPP_HELPER_STATUS_FAILED
 */
int32_t primeVideoSystemRequest(const unsigned char *appName, const unsigned char *reqType, const unsigned char *reqInfo)
{
    /* Currently systemrequest for primevideo is not supported */
    qDebug() << "primeVideoSystemRequest -> " << "appName:" << QString((const char*)appName)
             << " reqType:" << QString((const char*)reqType) << " reqInfo:" << QString((const char*)reqInfo);
    return XAPP_HELPER_STATUS_SUCCESS;
}

/**
  * @brief primeVideoAppReportSettingsChange Callback that reports change in Pre-integrated OTT App setting. It posts this event to AFM task.
  * @param appName      Name of the Pre-integrated OTT App.
  * @param settingName  Name of the Pre-integrated OTT App setting.
  * @param settingValue Value of the Pre-integrated OTT App setting.
  * @return 0 on Success & -1 on failure.
  */
int32_t primeVideoAppReportSettingsChange(const unsigned char *appName, const unsigned char *settingName, const unsigned char *settingValue)
{
    /* Currently no Settings Change is needed to be reported for primeVideoApp */
    qDebug() << "primeVideoAppReportSettingsChange -> " << "appName:" << QString((const char*)appName)
             << " settingName:" << QString((const char*)settingName) << " settingValue:" << QString((const char*)settingValue);
    return XAPP_HELPER_STATUS_SUCCESS;
}

/**
  * @brief primeVideoAppSettingsUpdateConfirm Callback that confirms that Pre-integrated OTT App setting got updated. It posts this event to Master App task.
  * @param appName      Name of the Pre-integrated OTT App.
  * @param settingName  Name of the Pre-integrated OTT App setting.
  * @param settingValue Value of the Pre-integrated OTT App setting.
  * @return 0 on Success & -1 on failure.
  */
int32_t primeVideoAppSettingsUpdateConfirm(const unsigned char *appName,const unsigned char *settingName,const unsigned char *settingValue)
{
    /* Currently no need to notify Settings Update Confirmation */
    qDebug() << "primeVideoAppSettingsUpdateConfirm -> " << "appName:" << QString((const char*)appName)
             << " settingName:" << QString((const char*)settingName) << " settingValue:" << QString((const char*)settingValue);
    return XAPP_HELPER_STATUS_SUCCESS;
}

/**
  * @brief primeVideoAppPayloadHandleConfirm Callback that confirms that Pre-Integrated OTT App has handled the Payload. It posts this event to AFM task.
  * @param appName      Name of the Pre-Integrated OTT App.
  * @param payloadType  Type of the Payload sent to Pre-Integrated OTT App.
  * @param status       Status of Payload Handling by Pre-Integrated OTT App.
  * @param failureReason Reason incase of Failure in Handling Payload by Pre-Integrated OTT App.
  * @return 0 on Success & -1 on failure.
  */
int32_t primeVideoAppPayloadHandleConfirm(const unsigned char *appName, const unsigned char *payloadType, uint32_t status, const unsigned char *failureReason)
{
    /* Currently no need to notify Payload handled Confirmation */
    qDebug() << "primeVideoAppPayloadHandleConfirm -> " << "appName:" << QString((const char*)appName) << " status:" << status
             << " payloadType:" << QString((const char*)payloadType) << " failureReason:" << QString((const char*)failureReason);
    return XAPP_HELPER_STATUS_SUCCESS;
}

#endif //ENABLE_PRIMEVIDEO_PRE_INTEGRATED_OTT_APP


#ifdef ENABLE_SYSTEMUI_PRE_INTEGRATED_SYS_APP
/**
  * @brief systemUIAppLaunchConfirm Callback that confirms Pre-integrated Sys App Launch. It posts this event to AFM task.
  * @param appName  Name of the Pre-integrated Sys App.
  * @param appState State of the Pre-integrated Sys App to be moved into while launching.
  * @return 0 on Success & -1 on failure.
  */
int32_t systemUIAppLaunchConfirm(const unsigned char *appName, uint32_t appState)
{
    uint32_t notifyType = XAPP_HELPER_NOTIFY_LAUNCH_CONFIRM;
    uint32_t reason = 0; //Dummy reason as it will not used in case of launch
    int32_t retStatus = XAPP_HELPER_STATUS_SUCCESS; //Return Status of Callback API
    eAFM_Status status = AFM_STATUS_FAILED; // Status of Confirmation Notification API

    status = xappNotifyConfirm(appName, appState, notifyType, reason);
    if (AFM_STATUS_SUCCESS != status)
    {
        qWarning() << "Failed to Notify SystemUI App Launch Confirmation. Status:" << status;
        retStatus = XAPP_HELPER_STATUS_FAILED;
    }

    return retStatus;
}

/**
  * @brief systemUIAppExitConfirm Callback that confirms Pre-integrated Sys App Exit. It posts this event to AFM task.
  * @param appName  Name of the Pre-integrated Sys App.
  * @param appState State of the Pre-integrated Sys App to be moved into while launching.
  * @param reason   Reason for Pre-Integrated Sys App Exit.
  * @return 0 on Success & -1 on failure.
  */
int32_t systemUIAppExitConfirm(const unsigned char *appName, uint32_t appState, uint32_t reason,
                                      const unsigned char *description)
{
    Q_UNUSED(description);
    uint32_t notifyType = XAPP_HELPER_NOTIFY_EXIT_CONFIRM;
    int32_t retStatus = XAPP_HELPER_STATUS_SUCCESS; //Return Status of Callback API
    eAFM_Status status = AFM_STATUS_FAILED; // Status of Confirmation Notification API

    status = xappNotifyConfirm(appName, appState, notifyType, reason);
    if (AFM_STATUS_SUCCESS != status)
    {
        qWarning() << "Failed to Notify SystemUI App Exit Confirmation. Status:" << status;
        retStatus = XAPP_HELPER_STATUS_FAILED;
    }

    return retStatus;
}

/**
  * @brief systemUIAppStateConfirm Callback that confirms Pre-Integrated Sys App State. It posts this event to AFM task.
  * @param appName  Name of the Pre-Integrated Sys App.
  * @param appState State of the Pre-Integrated Sys App moved.
  * @return 0 on Success & -1 on failure.
  */
int32_t systemUIAppStateConfirm(const unsigned char *appName, uint32_t appState, uint32_t reason)
{
    uint32_t notifyType = XAPP_HELPER_NOTIFY_STATE_CONFIRM; //Notification Type
    int32_t retStatus = XAPP_HELPER_STATUS_SUCCESS; //Return Status of Callback API
    eAFM_Status status = AFM_STATUS_FAILED; // Status of Confirmation Notification API

    if ((XAPP_STATE_KILLED == appState) || (XAPP_STATE_SUSPENDED == appState))
    {
        notifyType = XAPP_HELPER_NOTIFY_EXIT_CONFIRM;
    }

    status = xappNotifyConfirm(appName, appState, notifyType, reason);
    if (AFM_STATUS_SUCCESS != status)
    {
        qWarning() << "Failed to Notify SystemUI App State Confirmation. Status:" << status;
        retStatus = XAPP_HELPER_STATUS_FAILED;
    }

    return retStatus;
}

/**
  * @brief systemUIAppReportSettingsChange Callback that reports change in Pre-integrated Sys App setting. It posts this event to AFM task.
  * @param appName      Name of the Pre-Integrated Sys App.
  * @param settingName  Name of the Pre-Integrated Sys App setting.
  * @param settingValue Value of the Pre-Integrated Sys App setting.
  * @return 0 on Success & -1 on failure.
  */
int32_t systemUIAppReportSettingsChange(const unsigned char *appName, const unsigned char *settingName, const unsigned char *settingValue)
{
    eAFM_Status status = AFM_STATUS_FAILED; // Status of Notification API
    int32_t retStatus = XAPP_HELPER_STATUS_SUCCESS; //Return Status of Callback API

    /* Report Settings Change to AFM Task */
    qDebug() << "systemUIAppReportSettingsChange -> " << "appName:" << QString((const char*)appName)
             << " settingName:" << QString((const char*)settingName)
             << " settingValue:" << QString((const char*)settingValue);
    status = xappReportAppSettingsChange(appName, settingName, settingValue);
    if (AFM_STATUS_SUCCESS != status)
    {
        qWarning() << "Failed to Report SystemUI App Settings Change. Status:" << status;
        retStatus = XAPP_HELPER_STATUS_FAILED;
    }
    return retStatus;
}

/**
  * @brief systemUIAppSettingsUpdateConfirm Callback that confirms that Pre-Integrated Sys App setting got updated. It posts this event to AFM task.
  * @param appName      Name of the Pre-Integrated Sys App.
  * @param settingName  Name of the Pre-Integrated Sys App setting.
  * @param settingValue Value of the Pre-Integrated Sys App setting.
  * @return 0 on Success & -1 on failure.
  */
int32_t systemUIAppSettingsUpdateConfirm(const unsigned char *appName, const unsigned char *settingName, const unsigned char *settingValue)
{
    /* Currently no need to notify Settings Update Confirmation */
    /* TODO:: Send Settings Update to AFM Task */
    qDebug() << "systemUIAppSettingsUpdateConfirm -> " << "appName:" << QString((const char*)appName)
             << " settingName:" << QString((const char*)settingName) << " settingValue:" << QString((const char*)settingValue);
    return XAPP_HELPER_STATUS_SUCCESS;
}

/**
  * @brief systemUIAppPayloadHandleConfirm Callback that confirms that Pre-Integrated Sys App has handled the Payload. It posts this event to AFM task.
  * @param appName      Name of the Pre-Integrated Sys App.
  * @param payloadType  Type of the Payload sent to Pre-Integrated Sys App.
  * @param status       Status of Payload Handling by Pre-Integrated Sys App.
  * @param failureReason Reason incase of Failure in Handling Payload by Pre-Integrated Sys App.
  * @return 0 on Success & -1 on failure.
  */
int32_t systemUIAppPayloadHandleConfirm(const unsigned char *appName, const unsigned char *payloadType, uint32_t status, const unsigned char *failureReason)
{
    /* Currently no need to notify Payload handled Confirmation */
    qDebug() << "systemUIAppPayloadHandleConfirm -> " << "appName:" << QString((const char*)appName) << " status:" << status
             << " payloadType:" << QString((const char*)payloadType) << " failureReason:" << QString((const char*)failureReason);
    return XAPP_HELPER_STATUS_SUCCESS;
}
/**
  * @brief systemUIAppKeyProcessConfirm Callback that confirms key is processed by Pre-integrated OTT App State. It posts this event to Master App task.
  * @param appName  Name of the Pre-integrated OTT App.
  * @param key      Value of the key processed.
  * @return 0 on Success & -1 on failure.
  */
int32_t systemUIAppKeyProcessConfirm(const unsigned char *appName, uint32_t key)
{
    qDebug() << "systemUIAppKeyProcessConfirm" << "appName" << QString((const char*)appName) <<" Key : " << hex << key;
    return XAPP_HELPER_STATUS_SUCCESS;
}

/* Added this API to make common callbacks for systemUI apps as per other apps */
/**
  * @brief primeVideoAppKeyProcessConfirm Callback that confirms key is processed by Pre-integrated OTT App State. It posts this event to Master App task.
  * @param appName  Name of the Pre-integrated OTT App.
  * @param key      Value of the key processed.
  * @return 0 on Success & -1 on failure.
  */
int32_t systemUIAppResetConfirm(const unsigned char *appName)
{
    qDebug() << "systemUIAppResetConfirm" << "appName" << QString((const char*)appName);
    return XAPP_HELPER_STATUS_SUCCESS;
}

/**
 * @brief systemUISystemRequest() - request to retrieve or validate information on system
 * @param appName - Name of the application.
 * @param reqType - request type.
 * @param reqInfo - request info for request type.
 * returns XAPP_HELPER_STATUS_SUCCESS/XAPP_HELPER_STATUS_FAILED
 */
int32_t systemUISystemRequest(const unsigned char *appName, const unsigned char *reqType, const unsigned char *reqInfo)
{
    /* Currently SystemRequest for systemUI is not supported */
    qDebug() << "systemUISystemRequest -> " << "appName:" << QString((const char*)appName)
             << " reqType:" << QString((const char*)reqType) << " reqInfo:" << QString((const char*)reqInfo);
    return XAPP_HELPER_STATUS_SUCCESS;
}
#endif //ENABLE_SYSTEMUI_PRE_INTEGRATED_SYS_APP



// xAppHelperInterface.cpp
