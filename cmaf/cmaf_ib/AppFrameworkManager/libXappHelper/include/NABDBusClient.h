/*
    Copyright (c) Synamedia Limited 2021

    P R O P R I E T A R Y & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    Synamedia Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with Synamedia Limited.
    Use of this material without an express license from Synamedia Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/*
*
*  Project Name            : xAppHelper
*  Task/Module Name        :
*  File Name               : NABDBusClient.h
*  Description             : Bridge between the NAB and XappHelper
*
******************************************************************************/

#ifndef __NABDBUSCLIENT_H__
#define __NABDBUSCLIENT_H__

#include "NABDBusProxy.h"

#include <unistd.h>
using std::string;

/*
 **************************************************************************
   Function Definitions
 **************************************************************************
 */

class NABDBusClient : public synamedia::NAB::xAppService_proxy,
                        public DBus::IntrospectableProxy,
                        public DBus::ObjectProxy
{
private:
    static NABDBusClient*  m_pDbusClientInstance;     // Singleton Instance of the NABDBusClient

  /**
    * @brief NABDBusClient - constructor function of NAB Dbus Client
    * @param connection      dbus connection
    * @param clientpath      dbus path
    * @param clientName      dbus Name
    * @return None.
    */
    NABDBusClient(DBus::Connection &connection, const string& clientPath,  const char* clientName);

public:
  /**
    * @brief ~NABDBusClient is the default destructor for NABDBusClinet
    */
    ~NABDBusClient();

  /**
    * @brief initialise    Initialise NAB Client Interface & also sets the NAB Client thread priorities.
    * @param priority      Thread priority to be used for NAB Client threads.
    * @return XAPPHELPER_STATUS_SUCCESS on Success & XAPPHELPER_STATUS_FAILED on failure.
    */
    int32_t initialise(const int32_t& priority);

  /**
    * @brief terminate - Terminates NAB Client Interface .
    * @param  None.
    * @return XAPPHELPER_STATUS_SUCCESS on Success & XAPPHELPER_STATUS_FAILED on failure.
    */
    int32_t terminate(void);

  /**
    * @brief  getInstance gets Singleton instance of NABDBusClient.
    * @param  connection            Object to DBus Connection.
    * @param  clientPath            DBus Client Path.
    * @param  clientName            DBus Client Name.
    * @return Returns NABDBusClient object.
    *         Returns Instance if already exists or creates new instance.
    */
    static NABDBusClient* getInstance(DBus::Connection &connection,
                                                    const string& clientPath,
                                                    const char* clientName);

  /**
    * @brief  getNABDBusClientInstance  NABDBusClient instance
    * @return Returns NABDBusClient object.Returns Instance if already exists
    */
    static NABDBusClient* getNABDBusClientInstance();

  /**
    * @brief getInterfaceVersions   get interface supported version from NAB server.
    * @param  versions              INTERFACE version is returned.
    * @param  status                success and failure status..
    * @return None
    */
    void getInterfaceVersions(uint32_t &versions, int32_t &status);

  /**
    * @brief getInterfaceFeature    get features supported for the requested interface version supported by NAB.
    * @param  interfaceVersion      interface version for which supported feature list is returned.
    * @param  features              supported features
    * @param  status                success and failure status.
    * @return None.
    */
    void getInterfaceFeature(uint32_t interfaceVersion, uint32_t &features, int32_t &status);

  /**
    * @brief getNumberOfApps()      get Number of supported apps.
    * @param nrApps             no of supported Apps.
    * @param  status                success and failure status..
    * @return None
    */
    void getNumberOfApps(uint8_t& nrApps, int32_t& status);

  /**
    * @brief  getAppInfo            get Application's name, version and metadata for the given no of Apps.
    * @param  pAppInfoList          populates App info like AppName, AppVer, AppMetaData etc.,.
    * @param  nrApps                No of supported Apps
    * @param  status            Success and failure status..
    * @return                   None
    */
    void getAppInfo(Xapp_info *pAppInfoList, uint8_t nrApps, int32_t& status);

  /**
    * @brief  launchApp             trigger to launch application in specified state
    * @param  pAppName              name of the app.
    * @param  appState              application to be started in appState
    * @param  pLocation             location of the application image
    * @param  pLaunchParams         launch parameters provided to application
    * @return XAPPHELPER_STATUS_SUCCESS on Success & XAPPHELPER_STATUS_FAILED on failure.
    */
    int32_t launchApp(const unsigned char *pAppName,
                          uint32_t            appState,
                          const unsigned char *pLocation,
                          const unsigned char *pLaunchParams);

  /**
     * @brief requestApplicationState - Move application to specified state, invoke.
     * @param  pAppName     application name
     * @param  pAppParams   application specific parameters
     * @param  appState     application to be moved to appState
     * @param  reason     reason for change in state
     * @return XAPPHELPER_STATUS_SUCCESS on Success & XAPPHELPER_STATUS_FAILED on failure.
     */
    int32_t requestApplicationState(const unsigned char *pappName,
                                    const unsigned char *pappParams,
                                    const uint32_t& appState,
                                    const uint32_t& reason);

  /**
     * @brief  processKey       keys passed to NAB server application.
     * @param  pAppName         application name
     * @param  key              key code sent to application
    * @param  downFlag              key up or down notification
    * @return XAPPHELPER_STATUS_SUCCESS on Success & XAPPHELPER_STATUS_FAILED on failure.
    */
    int32_t processKey(const unsigned char *pAppName,
                           const uint32_t& key,
                           const uint8_t& downFlag);

  /**
    * @brief settingsChanged    setting changes to be passed to NAB application.
    * @param  pAppName          application name
    * @param  psettingName      setting name changed
    * @param  psettingValue     setting value changed
     * @return XAPPHELPER_STATUS_SUCCESS on Success & XAPPHELPER_STATUS_FAILED on failure.
     */
    int32_t settingsChanged(const unsigned char *pAppName,
                                  const unsigned char *psettingName,
                                  const unsigned char *psettingValue);

  /**
    * @brief systemRequest- request to retrieve or validate information on system
    * @param appName      - Name of the application.
    * @param reqType      - request type.
    * @param reqInfo      - request info for request type.
    * @return none;
    */
    void systemRequest(const std::string& appName,
                              const std::string& reqType,
                              const std::string& reqInfo);

    /**
    * @brief resetApp               trigger to reset application data.
    * @param  pappName              application name
     * @return XAPPHELPER_STATUS_SUCCESS on Success & XAPPHELPER_STATUS_FAILED on failure.
     */
    int32_t resetApp (const unsigned char *pAppName);

  /**
    * @brief sendPayload              sending application specific data like Launch Param Update/Custom Message.
    * @param  pAppName                application name
    * @param  pPpayloadType           type of payload data
    * @param  payloadSize             size of payload
    * @param  pPayload                payload data
    * @return XAPPHELPER_STATUS_SUCCESS on Success & XAPPHELPER_STATUS_FAILED on failure.
    */
    int32_t sendPayload(const unsigned char *pAppName, const unsigned char *pPayloadType,
                           uint32_t payloadSize, const unsigned char *pPayload);

  /* signal handlers for this interface*/
  /**
    * @brief confirmAppLaunch       Callback that confirms Pre-integrated OTT App Launched
    * @param appName            Name of the App
    * @param appState           State of the App
    * return                    XAPPHELPER_STATUS_SUCCESS/XAPPHELPER_STATUS_FAILED
    */
    void confirmAppLaunch(const std::string& appName,
                                const uint32_t& appState);

   /**
    * @brief systemResponse    system response for given request reqType.
    * @param appName           Name of the Application.
    * @param reqType           request type
    * @param respInfo          response information
    * @param respStatus        error status: success/failure
    * @param  errMessage       error string on respStatus failure
    * @return XAPPHELPER_STATUS_SUCCESS/XAPPHELPER_STATUS_FAILED.
   */
  int32_t systemResponse(const unsigned char *pAppName, const unsigned char *pReqType,
        const unsigned char *pRespInfo, const unsigned char *pRespStatus, const unsigned char *pErrMessage);

  /**
    * @brief confirmApplicationState Callback that confirms Pre-integrated OTT App State
    * @param appName            Name of the App
    * @param appState           State of the Pre-integrated OTT App moved.
    * @param reason             Reason for Pre-integrated OTT App Exit.
    * return                    None
    */
    void confirmApplicationState(const std::string& appName,
                                            const uint32_t& appState,
                                            const uint32_t& reason);
  /**
    * @brief confirmAppExit Callback that confirms Pre-integrated OTT App Exit
    * @param appName            Name of the Pre-integrated OTT App.
    * @param appState           State of the Pre-integrated OTT App to be moved into while launching.
    * @param reason             Reason for Pre-integrated OTT App Exit.
    * @param description        Exit reason description.
    * return                    None
    */
    void confirmAppExit(const std::string& appName,
                                const uint32_t& appState,
                                const uint32_t& reason,
                                const std::string& description);

  /**
    * @brief confirmAppReset Callback that confirms Pre-integrated OTT App was reset.
    * @param appName Name of the Pre-integrated OTT App.
    * return          None
    */
    void confirmAppReset(const std::string& appName);

  /**
    * @brief confirmKeyProcessed Callback that confirms key is processed by Pre-integrated OTT App State.
    * @param appName   Name of the Pre-integrated OTT App.
    * @param key       Value of the key processed.
    * return           None
    */
    void confirmKeyProcessed(const std::string& appName,         const uint32_t& key);

  /**
    * @brief confirmSettingsChanged Callback that reports change in Pre-integrated OTT App setting
    * @param appName       Name of the Pre-integrated OTT App.
    * @param settingName   Name of the Pre-integrated OTT App setting.
    * @param settingValue  Value of the Pre-integrated OTT App setting.
    * return               None
    */
    void confirmSettingsChanged(const std::string& appName,
                                         const std::string& settingName,
                                         const std::string& settingValue);

  /**
    * @brief reportAppSettingsChanged   Callback to report the App Setting Change.
    * @param appName                    Name of the Pre-Integrated App.
    * @param settingName                Name of the Pre-Integrated App setting.
    * @param settingValue               Value of the Pre-Integrated App setting.
    * return                            None
    */
    void reportAppSettingsChanged(const std::string& appName,
                                            const std::string& settingName,
                                            const std::string& settingValue);

  /**
    * @brief confirmPayloadHandled Callback that confirms that Pre-Integrated OTT App has handled the Payload.
    * @param appName      Name of the Pre-Integrated OTT App.
    * @param payloadType  Type of the Payload sent to Pre-Integrated OTT App.
    * @param status       Status of Payload Handling by Pre-Integrated OTT App.
    * @param failureReason Reason incase of Failure in Handling Payload by Pre-Integrated OTT App.
    * return              None
    */
    void confirmPayloadHandled(const std::string& appName,
                                        const std::string& payloadType,
                                        const uint32_t& status,
                                        const std::string& failureReason);

};
#ifdef __cplusplus
extern "C"{
#endif
  /**
    * @brief NABDBusClientThread - DBus Client thread function. Creates Dbus and waits for Api call and signal
    * @param param - param received from thread creation
    * @return NULL.
    */
void* NABDBusClientThread(void* param);

#ifdef __cplusplus
}
#endif

#endif /*__NABDBUSCLIENT_H__*/
