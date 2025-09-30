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
 * xAppHelperApi.h
 * ============================
 * @brief  This File includes all Callback fucntion for App Launch, Exit, KeyProccess,Settings canged,Payloan update.
 */

#ifndef __XAPPHELPERAPI_H__
#define __XAPPHELPERAPI_H__

#include "xAppHelperDef.h"
#include "xapp_helper.h"

#ifdef __cplusplus
extern "C"{
#endif

/*
 **************************************************************************
 * Function Prototype
 **************************************************************************
 */
  /**
    * @brief xapp_get_number_of_apps()    Get Number of supported apps from NAB.
    * @param pNrApps                      no of supported Apps.
    * @return XAPPHELPER_STATUS_SUCCESS  on Success & XAPPHELPER_STATUS_FAILED  on failure.
    */
    int32_t xapp_get_number_of_apps(uint8_t *pNrApps);

  /**
    * @brief xapp_get_app_info()        send app payload (updated dial Launch Param) to Application.
    * @param pAppInfoList                list of Id of Info required from the Application.
    * @param nrApps                     no of supported Apps.
    * @return XAPPHELPER_STATUS_SUCCESS  on Success & XAPPHELPER_STATUS_FAILED  on failure.
    */
    int32_t xapp_get_app_info(Xapp_info *pAppInfoList,        uint8_t nrApps);

  /**
    * @brief xapp_Launch     launches Pre-integrated OTT App.
    * @param pAppName         name of the Pre-integrated OTT App to be launched.
    * @param appState        state of the Pre-integrated OTT App change into.
    * @param pLocation        location of the Pre-integrated OTT App.
    * @param pLaunchParams     launch parameters required by Pre-Integrated App like Dial Data, launch point info, etc..,
    * @param notifyCb        callback Function - for Launch, Exit , Notify, etc
    * @return XAPPHELPER_STATUS_SUCCESS  on Success & XAPPHELPER_STATUS_FAILED  on failure.
    */
    int32_t xapp_Launch(const unsigned char  *pAppName,
                                            uint32_t appState,
                                            const unsigned char *pLocation,
                                            const unsigned char *pLaunchParams,
                                            xapp_notifyCallbacks notifyCb);

  /**
    * @brief xapp_requestApplicationState  requests Pre-integrated OTT App to move to particular State.
    * @param pAppName                       name of the Pre-integrated OTT App whose state has to be changed.
    * @param pAppParams                     resume Params for Pre-integrated OTT App to be launched.
    * @param appState                      state of the Pre-integrated OTT App change into.
    * @param reason                        reason for exiting the Pre-integrated OTT Apps.
    * @return XAPPHELPER_STATUS_SUCCESS  on Success & XAPPHELPER_STATUS_FAILED  on failure.
    */
    int32_t xapp_requestApplicationState(       const unsigned char     *pAppName,
                                                                    const unsigned char *pAppParams,
                                                                    uint32_t appState,
                                                                    uint32_t reason);

  /**
    * @brief xapp_processKey()      sends key to OTT Application for processing.
    * @param pAppName                name of the Pre-integrated OTT App to be process key.
    * @param key                    key to be sent to Pre-integrated OTT App for processing.
    * @param downFlag               repeat key to be sent to Pre-integrated OTT App.
    * @return XAPPHELPER_STATUS_SUCCESS  on Success & XAPPHELPER_STATUS_FAILED  on failure.
    */
    int32_t xapp_processKey(const unsigned char *pAppName,
                                                    uint32_t key,
                                                    uint8_t downFlag);

  /**
    * @brief xapp_settingsChanged()     requests to change Pre-integrated OTT App setting.
    * @param pAppName                    name of the Pre-integrated OTT App.
    * @param pSettingName                name of the settings to be changed.
    * @param pSettingValue               value of the settings.
    * @param settingsChangedCB                 callback function to change application setting.
    * @return XAPPHELPER_STATUS_SUCCESS  on Success & XAPPHELPER_STATUS_FAILED  on failure.
    */
    int32_t xapp_settingsChanged(const unsigned char *pAppName,
                                                        const unsigned char *pSettingName,
                                                        const unsigned char *pSettingValue,
                                                        xapp_notifySettingsChanged settingsChangedCB);

  /**
    * @brief xapp_reset()      reset Pre-integrated OTT App to Reset.
    * @param pAppName           name of the Pre-integrated OTT App to be reset.
    * @param resetCb           callback function for app reset.
    * @return XAPPHELPER_STATUS_SUCCESS  on Success & XAPPHELPER_STATUS_FAILED  on failure.
    */
    XAPP_HELPER_API_STATUS xapp_reset(const unsigned char *pAppName, xapp_notifyReset resetCb);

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
                                                    xapp_notifyPayloadHandled payloadHandledCb);

  /**
    * @brief xapp_systemResponse()  system response for given request reqType.
    * @param appName                Pre-integrated Application Identifier.
    * @param reqType                request type
    * @param respInfo               response information
    * @param respStatus             response status: success/failure
    * @param  errMessage            error string on respStatus failure
    * @returns XAPPHELPER_STATUS_SUCCESS/XAPPHELPER_STATUS_FAILED
    */
    int32_t xapp_systemResponse(const unsigned char *pAppName,
                                 const unsigned char *pReqType,
                                 const unsigned char *pRespInfo,
                                 const unsigned char *pRespStatus,
                                 const unsigned char *pErrMessage);
  /**
    * @brief xapp_confirmAppLaunch      confirms successful launch of Pre-integrated OTT App.
    * @param  pAppName                  name of the Pre-integrated OTT App.
    * @param  appState                  current state of the Pre-integrated OTT App.
    * @return None.
    */
    void xapp_confirmAppLaunch(const unsigned char *pAppName,        uint32_t appState);

  /**
    * @brief xapp_systemRequest - request to retrieve or validate information on system.
    * @param appName            - Name of the application.
    * @param reqType            - request type.
    * @param reqInfo            - request info for request type.
    * @return XAPPHELPER_STATUS_SUCCESS/XAPPHELPER_STATUS_FAILED.
    */
    int32_t xapp_systemRequest(const unsigned char *pAppName,
                                const unsigned char *pReqType,
                                const unsigned char *pReqInfo);

  /**
    * @brief confirmApplicationState   confirms Pre-integrated OTT App state.
    * @param  pAppName                 name of the Pre-integrated OTT App.
    * @param  appState                 current state of the Pre-integrated OTT App.
    * @param  reason                   exit reason, in case of Pre-integrated OTT App exit.
    * @return None.
    */
    void xapp_confirmApplicationState(const unsigned char *pAppName,
                                                    uint32_t appState,
                                                    uint32_t reason);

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
                                     const unsigned char *pDescription);

  /**
    * @brief confirmKeyProcessed   confirmation on Key's sent being processed.
    * @param  pAppName             name of the Pre-integrated OTT App.
    * @param  key                  key value
    * @return None.
    */
    void xapp_confirmKeyProcessed(const unsigned char *pAppName,    const uint32_t key);

  /**
    * @brief confirmSettingsChanged        confirmation on settings being changed.
    * @param  pAppName                     name of the Pre-integrated OTT App.
    * @param  pSettingName                 settings name of Pre-integrated OTT App.
    * @param  pSettingValue                settings value name of Pre-integrated OTT App
    * @return None.
    */
    void xapp_confirmSettingsChanged(const unsigned char *pAppName,
                                                     const unsigned char *pSettingName,
                                                     const unsigned char *pSettingValue);

  /**
    * @brief reportAppSettingsChanged   settings changed by application is passed onto AFM.
    * @param  pAppName                  Pre-integrated OTT App name
    * @param  pSettingName              settings name of Pre-integrated OTT App name
    * @param  pSettingValue             settings value name of Pre-integrated OTT App name
    * @return None.
    */
    void xapp_reportAppSettingsChanged(const unsigned char *pAppName,
                                                     const unsigned char *pSettingName,
                                                     const unsigned char *pSettingValue);

  /**
    * @brief confirmAppReset       callback confirming App reset.
    * @param  pAppName             Pre-integrated OTT App name for which reset is done.
    * @return None.
    */
    void xapp_confirmAppReset(const unsigned char *pAppName);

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
                                                const unsigned char *pFailureReason);

#ifdef __cplusplus
}
#endif

#endif // __XAPPHELPERAPI_H__
