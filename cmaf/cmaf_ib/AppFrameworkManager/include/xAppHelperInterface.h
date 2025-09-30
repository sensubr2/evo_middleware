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
  * xAppHelperInterface.h
  * ============================
  * @brief  This class is a singleton class responsible for providing the Interface for XAppHelper Library.
  * This class interacts with XAppHelper Library to init, terminate, launch, get App state, process keys,
  * reset third party pre-integrated apps.
  */


#ifndef XAPPHELPERINTERFACE_H
#define XAPPHELPERINTERFACE_H

#include <QObject>
#include <mqueue.h>
#include "AFMDefs.h"
#include "AFMOsUtils.h"
#include "xapp_helper.h"


using namespace cmaf_appframeworkmgr;

/*
 **************************************************************************
 * List of common Macros
 **************************************************************************
 */

#define XAPP_HELPER_THREAD_PRIORITY                                 50
#define XAPP_HELPER_COMMON_BITFIELD_HAS_BIT_SET(bitfield, mask)     ((bitfield & mask) == mask)

/**
  * @brief XAPP_HELPER_STATUS_SUCCESS - Value of Success Status of xApp Helper Interface.
  */
#define XAPP_HELPER_STATUS_SUCCESS                                  (0)

/**
  * @brief XAPP_HELPER_STATUS_FAILED - Value of Failure Status of xApp Helper Interface.
  */
#define XAPP_HELPER_STATUS_FAILED                                   (-1)

/**
  * @brief XAPP_HELPER_APP_MAX - Value of Maximum No of xApps Supported by xAppHelper Interface.
  *       Currently this value is same as AFM_APP_ID_MAX, which can change in future.
  */
#define XAPP_HELPER_APP_MAX                                         AFM_APP_ID_MAX

/**
 * @brief XAPP_HELPER_APP_STATE_MAP, defines Mapper between App State & XApp State.
 */
#define XAPP_HELPER_APP_STATE_MAP                                           \
    {                                                                       \
        { AFM_APP_STATE_RUNNING,            XAPP_STATE_ACTIVE           },  \
        { AFM_APP_STATE_NOT_RUNNING,        XAPP_STATE_KILLED           },  \
        { AFM_APP_STATE_SUSPENDED,          XAPP_STATE_SUSPENDED        }   \
    };

/**
 * @brief XAPP_HELPER_APP_EXIT_REASON_MAP, defines Mapper between App Exit Reason & XApp Exit Reason.
 */
#define XAPP_HELPER_APP_EXIT_REASON_MAP                                                             \
    {                                                                                               \
        { AFM_APP_EXIT_REASON_USER_KILL,                XAPP_REASON_USER_KILLED                 },  \
        { AFM_APP_EXIT_REASON_USER_NAV,                 XAPP_REASON_USER_NAVIGATED_OUT          },  \
        { AFM_APP_EXIT_REASON_DIAL_STOP,                XAPP_REASON_DIAL_STOP                   },  \
        { AFM_APP_EXIT_REASON_LOW_RESOURCE,             XAPP_REASON_MEMORY_LOW                  },  \
        { AFM_APP_EXIT_REASON_UNKNOWN_EXIT,             XAPP_REASON_UNKNOWN                     },  \
        { AFM_APP_EXIT_REASON_CRITICAL_SYSTEM_EXIT,     XAPP_REASON_CRITICAL_SYSTEM_EVENT       },  \
        { AFM_APP_EXIT_REASON_EX_SOFTWARE,              XAPP_REASON_EX_SOFTWARE                 },  \
        { AFM_APP_EXIT_REASON_EX_TEMPFAIL,              XAPP_REASON_EX_TEMPFAIL                 },  \
        { AFM_APP_EXIT_REASON_RESERVED,                 XAPP_REASON_RESERVED                    },  \
        { AFM_APP_EXIT_REASON_LOW_POWER_STANDBY,        XAPP_REASON_USER_LOWPOWER_STANDBY       },  \
        { AFM_APP_EXIT_REASON_SCREENSAVER,              XAPP_REASON_SCREEN_SAVER_MODE           },  \
        { AFM_APP_EXIT_REASON_SHUTDOWN,                 XAPP_REASON_USER_SHUTDOWN               },  \
        { AFM_APP_EXIT_REASON_VOICE_ASSISTANCE_REQUEST, XAPP_REASON_VOICE_ASSISTANCE_REQUEST    }   \
    };

/**
 * @brief XAPP_HELPER_APP_PAYLOAD_TYPE_MAP, defines Mapper between App Payload Type & XApp Payload Type.
 */
#define XAPP_HELPER_APP_PAYLOAD_TYPE_MAP                                                                      \
    {                                                                                                         \
        { AFM_APP_PAYLOAD_TYPE_DIAL_LAUNCH_PARAM_UPDATE,    XAPP_PAYLOAD_TYPE_DIAL_LAUNCH_PARAM_UPDATE    },  \
        { AFM_APP_PAYLOAD_TYPE_DISPLAY_MSG,                 XAPP_PAYLOAD_TYPE_DISPLAY_MSG                 },  \
        { AFM_APP_PAYLOAD_TYPE_DISPLAY_MSG_TIMEOUT,         XAPP_PAYLOAD_TYPE_DISPLAY_MSG_TIMEOUT         },  \
        { AFM_APP_PAYLOAD_TYPE_REMOVE_MSG,                  XAPP_PAYLOAD_TYPE_REMOVE_MSG                  },  \
        { AFM_APP_PAYLOAD_TYPE_REMOVE_ALL_MSG,              XAPP_PAYLOAD_TYPE_REMOVE_ALL_MSG              }   \
    };

/*
 **************************************************************************
 * List of Structures
 **************************************************************************
 */

/**
  * @brief txApp_InterfaceInfo defines Structure for holding App Helper Interface Info.
  */
typedef struct _xApp_InterfaceInfo
{
    uint32_t                    m_appId;
    Xapp_info                   m_appInfo;
    xapp_notifyCallbacks        m_notifyCb;
    xapp_notifySettingsChanged  m_settingsCb;
    xapp_notifyReset            m_resetCb;
    xapp_notifyPayloadHandled   m_payloadCb;
} txApp_InterfaceInfo;

/**
  * @brief txApp_AppStateMap defines Structure that Maps App State to XApp State.
  */
typedef struct _xApp_AppStateMap
{
    eAFM_AppState   m_appState;
    uint32_t        m_xAppState;
} txApp_AppStateMap;

/**
  * @brief txApp_AppExitReasonMap defines Structure that Maps App Exit Reason to XApp Exit Reason.
  */
typedef struct _xApp_AppExitReasonMap
{
    eAFM_ExitReason     m_appExitReason;
    uint32_t            m_xAppExitReason;
} txApp_AppExitReasonMap;

/**
  * @brief txApp_AppPayloadTypeMap defines Structure that Maps App Payload Type  to xApp Payload Type.
  */
typedef struct _xApp_AppPayloadTypeMap
{
    eAFM_AppPayloadType     m_appPayloadType;
    QString                 m_xAppPayloadType;
} txApp_AppPayloadTypeMap;

/*
 **************************************************************************
 * List of common Enums
 **************************************************************************
 */

typedef enum _xApp_NotifyType
{
    XAPP_HELPER_NOTIFY_LAUNCH_CONFIRM,
    XAPP_HELPER_NOTIFY_EXIT_CONFIRM,
    XAPP_HELPER_NOTIFY_STATE_CONFIRM
} exApp_NotifyType;


namespace cmaf_appframeworkmgr
{

/**
  * @brief XAppHelperInterface, provides interfaces to interact with Xapp Helper library.
  */
class XAppHelperInterface : public QObject{
    Q_OBJECT

private:
    static XAppHelperInterface  *m_pInstance;                         //  Singleton Instance of the App Helper Interface
    static AFMOsUtils           *m_pOsUtilInstance;                   //  Instance of OS Utils
    XAppInterfaceV0             m_appInterfaceV0;
    txApp_InterfaceInfo         m_appInterfaceInfo[XAPP_HELPER_APP_MAX];
    bool                        m_isInitialized;                      //  Variable holding App Helper Library Initialization status
    int                         m_threadPriority;                     //  Thread Priority for App Helper Library
    uint32_t                    m_appInterfaceVersion;                //  Version of App Helper Library Interface
    uint32_t                    m_noOfXApps;                          //  No of OTT Apps supported by App Helper Library

    /**
      * @brief  XAppHelperInterface is the constructor for XAppHelperInterface
      */
    XAppHelperInterface(void);

    /**
      * @brief  XAppHelperInterface is the constructor for XAppHelperInterface, initialized with xappHelperThreadPriority
      * @param  xappHelperThreadPriority provides the thread priority to execute the xapp helper code
      */
    XAppHelperInterface(int xappHelperThreadPriority);

    /**
      * @brief  destroyOsUtilInstance Destroys instance of AFMOsUtils
      * @param  None.
      * @return None
      */
    void destroyOsUtilInstance(void);

    /**
      * @brief  getXappInterfaceV0 , Gets XappInterfaceV0, app interface version 0 elements returned by xapp helper library
      * @param  None
      * @return Returns XAppInterfaceV0, Returns XappInterfaceV0
      */
    XAppInterfaceV0 getXappInterfaceV0(void);

    /**
      * @brief  setXappInterfaceV0 , Sets  XappInterfaceV0, app interface version 0 elements returned by xapp helper library
      * @param  None
      * @return None
      */
    void setXappInterfaceV0(XAppInterfaceV0 appV0);

    /**
      * @brief  getXappInterfaceInfo, Gets  tXApp_InterfaceInfo,  pointer to Xapps[XAPP_HELPER_APP_MAX]
      * @param  None
      * @return XAppInterfaceV0, Returns pointer to Xapps[XAPP_HELPER_APP_MAX]
      */
    txApp_InterfaceInfo* getXappInterfaceInfo(void);

    /**
      * @brief getAppInterfaceInfo Gets the App Interface Info.
      * @param appId               Pre-integrated OTT Application Identifier.
      * @param appInterfaceInfo    Returns appInterfaceInfo
      * @return None
      */
    void getAppInterfaceInfo(int appId, txApp_InterfaceInfo *appInterfaceInfo);

    /**
      * @brief validateAppFps      Validates the Function pointers returned by the Apps.
      * @param count               Index of App
      * @return AFM_API_SUCCESS on Success & AFM_API_FAILED on failure.
      */
    eAFM_Status validateAppFps(int count);

public:
    /**
      * @brief  XAppHelperInterface is the destructor for XAppHelperInterface
      */
    ~XAppHelperInterface();

    /**
      * @brief  getInstance gets Singleton instance of XAppHelperInterface
      * @param  None.
      * @return Returns XAppHelperInterface object.
      *         Returns Instance if already exists or creates new instance.
      */
    static XAppHelperInterface* getInstance(void);

    /**
      * @brief  getInstance Gets Singleton instance of XAppHelperInterface
      * @param  xappHelperThreadPriority, provides the thread priority to execute the xapp helper code
      * @return Returns XAppHelperInterface object.
      *         Returns Instance if already exists or creates new instance.
      */
    static XAppHelperInterface* getInstance(int xappHelperThreadPriority);

    /**
      * @brief  getSysUtilInstance Gets instance of getSysUtilInstance
      * @param  None.
      * @return Returns AFMOsUtils object.
      */
    AFMOsUtils* getOsUtilInstance(void);

    /**
      * @brief  init Initializes App Helper Library and gets interface version details of App Helper Library.
      * @param  None.
      * @return Returns AFM_API_SUCCESS on Success & AFM_API_FAILED on failure.
      */
    eAFM_Status init();

    /**
      * @brief  term Resets interface version details and terminates App Helper Library.
      * @param  None.
      * @return Returns AFM_API_SUCCESS on Success & AFM_API_FAILED on failure.
      */
    eAFM_Status term();

    /**
      * @brief isValidXAppState () Checks if given state is a valid Pre-Integrated OTT XApp State.
      * @param xAppState - value of xapp State.
      * @return Returns true on Success & false on failure.
      */
    bool isValidXAppState(const uint32_t xAppState);

    /**
     * @brief isValidXAppExitReason () Checks if given exit reason is a valid Pre-Integrated XApp Exit Reason.
     * @param xAppExitReason - value of xapp Exit Reason.
     * @return Returns true on Success & false on failure.
     */
    bool isValidXAppExitReason(const uint32_t xAppExitReason);

    /**
     * @brief getMatchingAppState () Returns Matching App State for the given XApp State.
     * @param xAppState - XApp State for which matching App State is required.
     * @param appState - Matching App State for the given XApp State.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status getMatchingAppState(const uint32_t xAppState, eAFM_AppState &appState);

    /**
      * @brief getMatchingAppExitReason () Returns Matching App Exit Reason for the given XApp Exit Reason.
      * @param xAppExitReason - xApp Exit Reason for which matching App Exit Reason is required.
      * @param exitReason - Matching App Exit Reason for the given xApp Exit Reason.
      * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
      */
     eAFM_Status getMatchingAppExitReason(const uint32_t xAppExitReason, eAFM_ExitReason &exitReason);

    /**
     * @brief getMatchingXAppState () Returns Matching XApp State for the given App State.
     * @param appState - Application State for which matching xApp State is required.
     * @param xAppState - Matching XApp State for the given App State.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status getMatchingXAppState(const eAFM_AppState appState, uint32_t &xAppState);

    /**
     * @brief getMatchingXAppExitReason () Returns Matching XApp Exit Reason for the given App Exit Reason.
     * @param exitReason - Application Exit Reason for which matching xApp Exit Reason is required.
     * @param xAppExitReason - Matching XApp Exit Reason for the given App Exit Reason.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status getMatchingXAppExitReason(const eAFM_ExitReason exitReason, uint32_t &xAppExitReason);

    /**
     * @brief getMatchingXAppPayloadType () Returns Matching XPayload type for the given XPayload type.
     * @param payloadType - Type of payload type sent to xAppHelperInterface.
     * @param xPayloadType - Matching payload type for the given XPayload type.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status getMatchingXAppPayloadType(eAFM_AppPayloadType payloadType, QString &payloadData);

    /**
      * @brief  getXAppCount It populates Pre-Integrated App Count (i.e) no of Apps using App Helper Library API’s.
      * @param  noOfApps     On Success, No of Pre-Integrated Apps is returned.
      * @return Returns AFM_API_SUCCESS on Success & AFM_API_FAILED on failure.
      */
    eAFM_Status getXAppCount(uint8_t &noOfApps);

    /**
      * @brief  getXAppInfo It populates App info for each of Pre-Integrated Apps using App Helper Library API’s.
      * @param  noOfApps No of Pre-Integrated Apps for which data needs to be fetched.
      * @param  appNames On Success, Name of the Pre-Integrated Apps fetched in a list.
      * @param  appVers  On Success, Versions of the Pre-Integrated Apps fetched in a list.
      * @param  appMetas On Success, Metadata of the Pre-Integrated Apps fetched in a list..
      * @return Returns  AFM_API_SUCCESS on Success & AFM_API_FAILED on failure.
      */
    eAFM_Status getXAppInfo(uint8_t noOfApps, QStringList &appName, QStringList &appVer, QStringList &appMeta);

    /**
      * @brief  launchApp       launches Pre-integrated App.
      * @param  appId           Pre-integrated Application Identifier.
      * @param  appState        State of the Pre-integrated App to be launched into.
      * @param  launchParam     launch parameters required by Pre-Integrated App like Dial Data, launch point info, etc..,
      * @return AFM_API_SUCCESS on Success & AFM_API_FAILED on failure.
      */
    eAFM_Status launchApp(int appId , uint32_t appState, QString location, QString launchParam);

    /**
      * @brief requestAppState  Requests Pre-integrated App to move to particular State.
      * @param appId            Pre-integrated Application Identifier.
      * @param appState         State of the Pre-integrated App to be launched into.
      * @param exitReason       Reason for exiting the Pre-integrated App.
      * @return AFM_API_SUCCESS on Success & AFM_API_FAILED on failure.
      */
    eAFM_Status requestAppState(int appId , uint32_t appState, QString appParams, uint32_t exitReason);

    /**
      * @brief resetApp  Resets Pre-integrated App.
      * @param appId     Pre-integrated Application Identifier.
      * @return AFM_API_SUCCESS on Success & AFM_API_FAILED on failure.
      */
    eAFM_Status resetApp(int appId);

    /**
      * @brief processKey  Sends key to Pre-integrated App for processing.
      * @param appId       Pre-integrated Application Identifier.
      * @param key         Key to be sent to Pre-integrated App for processing.
      * @param keyState    State of key sent for processing.
      * @return AFM_API_SUCCESS on Success & AFM_API_FAILED on failure.
      */
    eAFM_Status processKey(int appId, uint32_t key, eAFM_KeyState keyState);

    /**
      * @brief changeAppSetting   Requests to change Pre-Integrated App setting.
      * @param appId          Pre-integrated Application Identifier.
      * @param settingName    Name of the setting changed.
      * @param settingValue   Value of the setting changed.
      * @return AFM_API_SUCCESS on Success & AFM_API_FAILED on failure.
      */
    eAFM_Status changeAppSetting(int appId, QString settingName, QString settingValue);

    /**
      * @brief sendPayload    Sends Payload to Pre-integrated App to handle.
      * @param appId          Pre-integrated Application Identifier.
      * @param appPayloadType    App Payload type sent to Pre-integrated App.
      * @param appPayload        App Payload Sent to Pre-integrated App.
      * @return AFM_API_SUCCESS on Success & AFM_API_FAILED on failure.
      */
    eAFM_Status sendPayload(int appId, eAFM_AppPayloadType appPayloadType, QString appPayload);

    /**
      * @brief systemResponse    System response for given request reqType.
      * @param appName           Name of the App
      * @param reqType           Request type
      * @param respInfo          response information
      * @param respStatus        error status: success/failure
      * @param  errMessage       error string on respStatus failure
      * @return SUCESS/FAILURE
      */
    eAFM_Status systemResponse(QString appName, QString reqType, QString respInfo,
                                                QString respStatus, QString errMessage);
};

} // namespace cmaf_app_helper

/**
  * @brief xappNotifyConfirm  Validates the Function pointers returned by the Apps.
  * @param appName            Name of the App
  * @param xAppState           State of the App
  * @param notifyType         Callback Type - Launch, Exit , Notify, etc
  * @param xAppExitReason     Reason incase of Exit/Suspend
  * @return AFM_API_SUCCESS on Success & AFM_API_FAILED on failure.
  */
eAFM_Status xappNotifyConfirm(const unsigned char *appName, uint32_t xAppState, uint32_t notifyType, uint32_t xAppExitReason);

/**
  * @brief xappNotifyAppResetStatus  Callback to notify the Reset Apps status.
  * @param appName - Name of the App
  * @return AFM_API_SUCCESS on Success & AFM_API_FAILED on failure.
  */
eAFM_Status xappNotifyAppResetStatus(const unsigned char *appName);

/**
  * @brief xappReportAppSettingsChange - Callback to report the App Setting Change.
  * @param appName - Name of the Pre-Integrated App.
  * @param settingName - Name of the Pre-Integrated App setting.
  * @param settingValue - Value of the Pre-Integrated App setting.
  * @return AFM_API_SUCCESS on Success & AFM_API_FAILED on Failure.
  */
eAFM_Status xappReportAppSettingsChange(const unsigned char *appName, const unsigned char *settingName,
                                        const unsigned char *settingValue);

#ifdef ENABLE_NETFLIX_PRE_INTEGRATED_OTT_APP
/**
  * @brief netflixAppLaunchConfirm  Callback that confirms Pre-integrated OTT App Launch. It posts this event to AFM task.
  * @param appName  Name of the Pre-integrated OTT App.
  * @param appState State of the Pre-integrated OTT App to be moved into while launching.
  * @return 0 on Success & -1 on failure.
  */
int32_t netflixAppLaunchConfirm(const unsigned char *appName, uint32_t appState);

/**
  * @brief netflixAppExitConfirm Callback that confirms Pre-integrated OTT App Exit. It posts this event to AFM task.
  * @param appName  Name of the Pre-integrated OTT App.
  * @param appState State of the Pre-integrated OTT App to be moved into while launching.
  * @param reason   Reason for Pre-integrated OTT App Exit.
  * @return 0 on Success & -1 on failure.
  */
int32_t netflixAppExitConfirm(const unsigned char *appName, uint32_t appState, uint32_t reason,
                                     const unsigned char *description);

/**
  * @brief netflixAppStateConfirm Callback that confirms Pre-integrated OTT App State. It posts this event to AFM task.
  * @param appName  Name of the Pre-integrated OTT App.
  * @param appState State of the Pre-integrated OTT App moved.
  * @return 0 on Success & -1 on failure.
  */
int32_t netflixAppStateConfirm(const unsigned char *appName, uint32_t appState, uint32_t reason);

/**
  * @brief netflixAppKeyProcessConfirm Callback that confirms key is processed by Pre-integrated OTT App State. It posts this event to AFM task.
  * @param appName Name of the Pre-integrated OTT App.
  * @param key     Value of the key processed.
  * @return 0 on Success & -1 on failure.
  */
int32_t netflixAppKeyProcessConfirm(const unsigned char *appName, uint32_t key);

/**
  * @brief netflixAppResetConfirm Callback that confirms Pre-integrated OTT App was reset.
  *           It posts this event to AppFramework Manager task.
  * @param appName Name of the Pre-integrated OTT App.
  * @return XAPP_HELPER_STATUS_SUCCESS on Success & XAPP_HELPER_STATUS_FAILED on failure.
  */
int32_t netflixAppResetConfirm(const unsigned char *appName);

/**
 * @brief netflixSystemRequest() - request to retrieve or validate information on system
 * @param appName - Name of the application.
 * @param reqType - request type.
 * @param reqInfo - request info for request type.
 * returns XAPP_HELPER_STATUS_SUCCESS/XAPP_HELPER_STATUS_FAILED
 */
int32_t netflixSystemRequest(const unsigned char *appName, const unsigned char *reqType, const unsigned char *reqInfo);

/**
  * @brief netflixAppReportSettingsChange Callback that reports change in Pre-integrated OTT App setting. It posts this event to AFM task.
  * @param appName      Name of the Pre-integrated OTT App.
  * @param settingName  Name of the Pre-integrated OTT App setting.
  * @param settingValue Value of the Pre-integrated OTT App setting.
  * @return 0 on Success & -1 on failure.
  */
int32_t netflixAppReportSettingsChange(const unsigned char *appName, const unsigned char *settingName, const unsigned char *settingValue);

/**
  * @brief netflixAppSettingsUpdateConfirm Callback that confirms that Pre-integrated OTT App setting got updated. It posts this event to AFM task.
  * @param appName      Name of the Pre-integrated OTT App.
  * @param settingName  Name of the Pre-integrated OTT App setting.
  * @param settingValue Value of the Pre-integrated OTT App setting.
  * @return 0 on Success & -1 on failure.
  */
int32_t netflixAppSettingsUpdateConfirm(const unsigned char *appName, const unsigned char *settingName, const unsigned char *settingValue);

/**
  * @brief netflixAppPayloadHandleConfirm Callback that confirms that Pre-Integrated OTT App has handled the Payload. It posts this event to AFM task.
  * @param appName      Name of the Pre-Integrated OTT App.
  * @param payloadType  Type of the Payload sent to Pre-Integrated OTT App.
  * @param status       Status of Payload Handling by Pre-Integrated OTT App.
  * @param failureReason Reason incase of Failure in Handling Payload by Pre-Integrated OTT App.
  * @return 0 on Success & -1 on failure.
  */
int32_t netflixAppPayloadHandleConfirm(const unsigned char *appName, const unsigned char *payloadType, uint32_t status, const unsigned char *failureReason);
#endif //ENABLE_NETFLIX_PRE_INTEGRATED_OTT_APP

#ifdef ENABLE_METRO_PRE_INTEGRATED_OTT_APP
/**
  * @brief metroAppLaunchConfirm  Callback that confirms Pre-integrated OTT App Launch. It posts this event to AFM task.
  * @param appName  Name of the Pre-integrated OTT App.
  * @param appState State of the Pre-integrated OTT App to be moved into while launching.
  * @return 0 on Success & -1 on failure.
  */
int32_t metroAppLaunchConfirm(const unsigned char *appName, uint32_t appState);

/**
  * @brief metroAppExitConfirm Callback that confirms Pre-integrated OTT App Exit. It posts this event to AFM task.
  * @param appName  Name of the Pre-integrated OTT App.
  * @param appState State of the Pre-integrated OTT App to be moved into while launching.
  * @param reason   Reason for Pre-integrated OTT App Exit.
  * @param description   Description for Pre-integrated OTT App Exit.
  * @return 0 on Success & -1 on failure.
  */
int32_t metroAppExitConfirm(const unsigned char *appName, uint32_t appState, uint32_t reason,
                                     const unsigned char *description);

/**
  * @brief metroAppStateConfirm Callback that confirms Pre-integrated OTT App State. It posts this event to AFM task.
  * @param appName  Name of the Pre-integrated OTT App.
  * @param appState State of the Pre-integrated OTT App moved.
  * @param reason   Reason for Pre-integrated OTT App.
  * @return 0 on Success & -1 on failure.
  */
int32_t metroAppStateConfirm(const unsigned char *appName, uint32_t appState, uint32_t reason);

/**
  * @brief metroAppKeyProcessConfirm Callback that confirms key is processed by Pre-integrated OTT App State. It posts this event to AFM task.
  * @param appName Name of the Pre-integrated OTT App.
  * @param key     Value of the key processed.
  * @return 0 on Success & -1 on failure.
  */
int32_t metroAppKeyProcessConfirm(const unsigned char *appName, uint32_t key);

/**
  * @brief metroAppResetConfirm Callback that confirms Pre-integrated OTT App was reset.
  *           It posts this event to AppFramework Manager task.
  * @param appName Name of the Pre-integrated OTT App.
  * @return XAPP_HELPER_STATUS_SUCCESS on Success & XAPP_HELPER_STATUS_FAILED on failure.
  */
int32_t metroAppResetConfirm(const unsigned char *appName);

/**
 * @brief metroSystemRequest() - request to retrieve or validate information on system
 * @param appName - Name of the application.
 * @param reqType - request type.
 * @param reqInfo - request info for request type.
 * returns XAPP_HELPER_STATUS_SUCCESS/XAPP_HELPER_STATUS_FAILED
 */
int32_t metroSystemRequest(const unsigned char *appName, const unsigned char *reqType, const unsigned char *reqInfo);

/**
  * @brief metroAppReportSettingsChange Callback that reports change in Pre-integrated OTT App setting. It posts this event to AFM task.
  * @param appName      Name of the Pre-integrated OTT App.
  * @param settingName  Name of the Pre-integrated OTT App setting.
  * @param settingValue Value of the Pre-integrated OTT App setting.
  * @return 0 on Success & -1 on failure.
  */
int32_t metroAppReportSettingsChange(const unsigned char *appName, const unsigned char *settingName, const unsigned char *settingValue);

/**
  * @brief metroAppSettingsUpdateConfirm Callback that confirms that Pre-integrated OTT App setting got updated. It posts this event to AFM task.
  * @param appName      Name of the Pre-integrated OTT App.
  * @param settingName  Name of the Pre-integrated OTT App setting.
  * @param settingValue Value of the Pre-integrated OTT App setting.
  * @return 0 on Success & -1 on failure.
  */
int32_t metroAppSettingsUpdateConfirm(const unsigned char *appName, const unsigned char *settingName, const unsigned char *settingValue);

/**
  * @brief metroAppPayloadHandleConfirm Callback that confirms that Pre-Integrated OTT App has handled the Payload. It posts this event to AFM task.
  * @param appName      Name of the Pre-Integrated OTT App.
  * @param payloadType  Type of the Payload sent to Pre-Integrated OTT App.
  * @param status       Status of Payload Handling by Pre-Integrated OTT App.
  * @param failureReason Reason incase of Failure in Handling Payload by Pre-Integrated OTT App.
  * @return 0 on Success & -1 on failure.
  */
int32_t metroAppPayloadHandleConfirm(const unsigned char *appName, const unsigned char *payloadType, uint32_t status, const unsigned char *failureReason);
#endif //ENABLE_METRO_PRE_INTEGRATED_OTT_APP


#ifdef ENABLE_YOUTUBE_PRE_INTEGRATED_OTT_APP
/**
  * @brief youtubeAppLaunchConfirm Callback that confirms Pre-integrated OTT App Launch. It posts this event to AFM task.
  * @param appName  Name of the Pre-integrated OTT App.
  * @param appState State of the Pre-integrated OTT App to be moved into while launching.
  * @return 0 on Success & -1 on failure.
  */
int32_t youtubeAppLaunchConfirm(const unsigned char *appName, uint32_t appState);

/**
  * @brief youtubeAppExitConfirm Callback that confirms Pre-integrated OTT App Exit. It posts this event to AFM task.
  * @param appName  Name of the Pre-integrated OTT App.
  * @param appState State of the Pre-integrated OTT App to be moved into while launching.
  * @param reason   Reason for Pre-integrated OTT App Exit.
  * @return 0 on Success & -1 on failure.
  */
int32_t youtubeAppExitConfirm(const unsigned char *appName, uint32_t appState, uint32_t reason,
                                     const unsigned char *description);

/**
  * @brief youtubeAppStateConfirm Callback that confirms Pre-integrated OTT App State. It posts this event to AFM task.
  * @param appName  Name of the Pre-integrated OTT App.
  * @param appState State of the Pre-integrated OTT App moved.
  * @return 0 on Success & -1 on failure.
  */
int32_t youtubeAppStateConfirm(const unsigned char *appName, uint32_t appState, uint32_t reason);

/**
  * @brief youtbeAppKeyProcessConfirm Callback that confirms key is processed by Pre-integrated OTT App State. It posts this event to AFM task.
  * @param appName  Name of the Pre-integrated OTT App.
  * @param key      Value of the key processed.
  * @return 0 on Success & -1 on failure.
  */
int32_t youtubeAppKeyProcessConfirm(const unsigned char *appName, uint32_t key);

/**
  * @brief youtubeAppResetConfirm Callback that confirms Pre-integrated OTT App was reset.
  *           It posts this event to AppFramework Manager task.
  * @param appName Name of the Pre-integrated OTT App.
  * @return XAPP_HELPER_STATUS_SUCCESS on Success & XAPP_HELPER_STATUS_FAILED on failure.
  */
int32_t youtubeAppResetConfirm(const unsigned char *appName);

/**
 * @brief youtubeSystemRequest() - request to retrieve or validate information on system
 * @param appName - Name of the application.
 * @param reqType - request type.
 * @param reqInfo - request info for request type.
 * returns XAPP_HELPER_STATUS_SUCCESS/XAPP_HELPER_STATUS_FAILED
 */
int32_t youtubeSystemRequest(const unsigned char *appName, const unsigned char *reqType, const unsigned char *reqInfo);

/**
  * @brief youtubeAppReportSettingsChange Callback that reports change in Pre-integrated OTT App setting. It posts this event to AFM task.
  * @param appName      Name of the Pre-integrated OTT App.
  * @param settingName  Name of the Pre-integrated OTT App setting.
  * @param settingValue Value of the Pre-integrated OTT App setting.
  * @return 0 on Success & -1 on failure.
  */
int32_t youtubeAppReportSettingsChange(const unsigned char *appName, const unsigned char *settingName, const unsigned char *settingValue);

/**
  * @brief youtubeAppSettingsUpdateConfirm Callback that confirms that Pre-integrated OTT App setting got updated. It posts this event to AFM task.
  * @param appName      Name of the Pre-integrated OTT App.
  * @param settingName  Name of the Pre-integrated OTT App setting.
  * @param settingValue Value of the Pre-integrated OTT App setting.
  * @return 0 on Success & -1 on failure.
  */
int32_t youtubeAppSettingsUpdateConfirm(const unsigned char *appName, const unsigned char *settingName, const unsigned char *settingValue);

/**
  * @brief youtubeAppPayloadHandleConfirm Callback that confirms that Pre-Integrated OTT App has handled the Payload. It posts this event to AFM task.
  * @param appName      Name of the Pre-Integrated OTT App.
  * @param payloadType  Type of the Payload sent to Pre-Integrated OTT App.
  * @param status       Status of Payload Handling by Pre-Integrated OTT App.
  * @param failureReason Reason incase of Failure in Handling Payload by Pre-Integrated OTT App.
  * @return 0 on Success & -1 on failure.
  */
int32_t youtubeAppPayloadHandleConfirm(const unsigned char *appName, const unsigned char *payloadType, uint32_t status, const unsigned char *failureReason);
#endif //ENABLE_YOUTUBE_PRE_INTEGRATED_OTT_APP


#ifdef ENABLE_PRIMEVIDEO_PRE_INTEGRATED_OTT_APP
/**
  * @brief primeVideoAppLaunchConfirm Callback that confirms Pre-integrated OTT App Launch. It posts this event to AFM task.
  * @param appName  Name of the Pre-integrated OTT App.
  * @param appState State of the Pre-integrated OTT App to be moved into while launching.
  * @return 0 on Success & -1 on failure.
  */
int32_t primeVideoAppLaunchConfirm(const unsigned char *appName, uint32_t appState);

/**
  * @brief primeVideoAppExitConfirm Callback that confirms Pre-integrated OTT App Exit. It posts this event to AFM task.
  * @param appName  Name of the Pre-integrated OTT App.
  * @param appState State of the Pre-integrated OTT App to be moved into while launching.
  * @param reason   Reason for Pre-integrated OTT App Exit.
  * @return 0 on Success & -1 on failure.
  */
int32_t primeVideoAppExitConfirm(const unsigned char *appName, uint32_t appState, uint32_t reason,
                                          const unsigned char *description);

/**
  * @brief primeVideoAppStateConfirm Callback that confirms Pre-integrated OTT App State. It posts this event to AFM task.
  * @param appName  Name of the Pre-integrated OTT App.
  * @param appState State of the Pre-integrated OTT App moved.
  * @return 0 on Success & -1 on failure.
  */
int32_t primeVideoAppStateConfirm(const unsigned char *appName, uint32_t appState, uint32_t reason);

/**
  * @brief primeVideoAppKeyProcessConfirm Callback that confirms key is processed by Pre-integrated OTT App State. It posts this event to AFM task.
  * @param appName  Name of the Pre-integrated OTT App.
  * @param key      Value of the key processed.
  * @return 0 on Success & -1 on failure.
  */
int32_t primeVideoAppKeyProcessConfirm(const unsigned char *appName, uint32_t key);

/**
  * @brief primeVideoAppResetConfirm Callback that confirms Pre-integrated OTT App was reset.
  *           It posts this event to AppFramework Manager task.
  * @param appName  Name of the Pre-integrated OTT App.
  * @return XAPP_HELPER_STATUS_SUCCESS on Success & XAPP_HELPER_STATUS_FAILED on failure.
  */
int32_t primeVideoAppResetConfirm(const unsigned char *appName);

/**
 * @brief primeVideoSystemRequest() - request to retrieve or validate information on system
 * @param appName - Name of the application.
 * @param reqType - request type.
 * @param reqInfo - request info for request type.
 * returns XAPP_HELPER_STATUS_SUCCESS/XAPP_HELPER_STATUS_FAILED
 */
int32_t primeVideoSystemRequest(const unsigned char *appName, const unsigned char *reqType, const unsigned char *reqInfo);

/**
  * @brief primeVideoAppReportSettingsChange Callback that reports change in Pre-integrated OTT App setting. It posts this event to AFM task.
  * @param appName      Name of the Pre-integrated OTT App.
  * @param settingName  Name of the Pre-integrated OTT App setting.
  * @param settingValue Value of the Pre-integrated OTT App setting.
  * @return 0 on Success & -1 on failure.
  */
int32_t primeVideoAppReportSettingsChange(const unsigned char *appName, const unsigned char *settingName, const unsigned char *settingValue);

/**
  * @brief primeVideoAppSettingsUpdateConfirm Callback that confirms that Pre-integrated OTT App setting got updated. It posts this event to AFM task.
  * @param appName      Name of the Pre-integrated OTT App.
  * @param settingName  Name of the Pre-integrated OTT App setting.
  * @param settingValue Value of the Pre-integrated OTT App setting.
  * @return 0 on Success & -1 on failure.
  */
int32_t primeVideoAppSettingsUpdateConfirm(const unsigned char *appName, const unsigned char *settingName, const unsigned char *settingValue);

/**
  * @brief primeVideoAppPayloadHandleConfirm Callback that confirms that Pre-Integrated OTT App has handled the Payload. It posts this event to AFM task.
  * @param appName      Name of the Pre-Integrated OTT App.
  * @param payloadType  Type of the Payload sent to Pre-Integrated OTT App.
  * @param status       Status of Payload Handling by Pre-Integrated OTT App.
  * @param failureReason Reason incase of Failure in Handling Payload by Pre-Integrated OTT App.
  * @return 0 on Success & -1 on failure.
  */
int32_t primeVideoAppPayloadHandleConfirm(const unsigned char *appName, const unsigned char *payloadType, uint32_t status, const unsigned char *failureReason);
#endif //ENABLE_PRIMEVIDEO_PRE_INTEGRATED_OTT_APP


#ifdef ENABLE_SYSTEMUI_PRE_INTEGRATED_SYS_APP
/**
  * @brief systemUIAppLaunchConfirm Callback that confirms Pre-integrated Sys App Launch. It posts this event to AFM task.
  * @param appName  Name of the Pre-integrated Sys App.
  * @param appState State of the Pre-integrated Sys App to be moved into while launching.
  * @return 0 on Success & -1 on failure.
  */
int32_t systemUIAppLaunchConfirm(const unsigned char *appName, uint32_t appState);

/**
  * @brief systemUIAppExitConfirm Callback that confirms Pre-integrated Sys App Exit. It posts this event to AFM task.
  * @param appName  Name of the Pre-integrated Sys App.
  * @param appState State of the Pre-integrated Sys App to be moved into while launching.
  * @param reason   Reason for Pre-Integrated Sys App Exit.
  * @return 0 on Success & -1 on failure.
  */
int32_t systemUIAppExitConfirm(const unsigned char *appName, uint32_t appState, uint32_t reason,
                                      const unsigned char *description);

/**
  * @brief systemUIAppStateConfirm Callback that confirms Pre-Integrated Sys App State. It posts this event to AFM task.
  * @param appName  Name of the Pre-Integrated Sys App.
  * @param appState State of the Pre-Integrated Sys App moved.
  * @return 0 on Success & -1 on failure.
  */
int32_t systemUIAppStateConfirm(const unsigned char *appName, uint32_t appState, uint32_t reason);

/**
  * @brief systemUIAppReportSettingsChange Callback that reports change in Pre-integrated Sys App setting. It posts this event to AFM task.
  * @param appName      Name of the Pre-Integrated Sys App.
  * @param settingName  Name of the Pre-Integrated Sys App setting.
  * @param settingValue Value of the Pre-Integrated Sys App setting.
  * @return 0 on Success & -1 on failure.
  */
int32_t systemUIAppReportSettingsChange(const unsigned char *appName, const unsigned char *settingName, const unsigned char *settingValue);

/**
  * @brief systemUIAppSettingsUpdateConfirm Callback that confirms that Pre-Integrated Sys App setting got updated. It posts this event to AFM task.
  * @param appName      Name of the Pre-Integrated Sys App.
  * @param settingName  Name of the Pre-Integrated Sys App setting.
  * @param settingValue Value of the Pre-Integrated Sys App setting.
  * @return 0 on Success & -1 on failure.
  */
int32_t systemUIAppSettingsUpdateConfirm(const unsigned char *appName, const unsigned char *settingName, const unsigned char *settingValue);

/**
  * @brief systemUIAppPayloadHandleConfirm Callback that confirms that Pre-Integrated Sys App has handled the Payload. It posts this event to AFM task.
  * @param appName      Name of the Pre-Integrated Sys App.
  * @param payloadType  Type of the Payload sent to Pre-Integrated Sys App.
  * @param status       Status of Payload Handling by Pre-Integrated Sys App.
  * @param failureReason Reason incase of Failure in Handling Payload by Pre-Integrated Sys App.
  * @return 0 on Success & -1 on failure.
  */
int32_t systemUIAppPayloadHandleConfirm(const unsigned char *appName, const unsigned char *payloadType, uint32_t status, const unsigned char *failureReason);

/**
  * @brief systemUIAppResetConfirm Callback that confirms Pre-integrated OTT App was reset.
  *           It posts this event to AppFramework Manager task.
  * @param appName  Name of the Pre-integrated OTT App.
  * @return XAPP_HELPER_STATUS_SUCCESS on Success & XAPP_HELPER_STATUS_FAILED on failure.
  */
int32_t systemUIAppResetConfirm(const unsigned char *appName);

/**
 * @brief systemUISystemRequest() - request to retrieve or validate information on system
 * @param appName - Name of the application.
 * @param reqType - request type.
 * @param reqInfo - request info for request type.
 * returns XAPP_HELPER_STATUS_SUCCESS/XAPP_HELPER_STATUS_FAILED
 */
int32_t systemUISystemRequest(const unsigned char *appName, const unsigned char *reqType, const unsigned char *reqInfo);

/**
  * @brief systemUIAppKeyProcessConfirm Callback that confirms key is processed by Pre-integrated OTT App State. It posts this event to AFM task.
  * @param appName  Name of the Pre-integrated OTT App.
  * @param key      Value of the key processed.
  * @return 0 on Success & -1 on failure.
  */
int32_t systemUIAppKeyProcessConfirm(const unsigned char *appName, uint32_t key);


#endif //ENABLE_SYSTEMUI_PRE_INTEGRATED_SYS_APP


#endif // APPHELPERUSERINTERFACE_H
