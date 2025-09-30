/******************************************************************************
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
 *
 ******************************************************************************
 * Project Name      : xAppHelper Test Framework
 * File Name         : MetroStubCallback.h
 * Author            : Kandasamy M
 * Description       : This File contain all the Metro specific - Stub Callbacks
 *                     required for testing xAppHelper Framework
 ******************************************************************************/

#ifndef __METRO_STUB_CALLBACK_H__
#define __METRO_STUB_CALLBACK_H__

/**
  * @brief metroAppLaunchConfirm - Stub Callback that confirms Metro OTT App Launch.
  * @param appName  Name of the Metro OTT App.
  * @param appState State of the Metro OTT App to be moved into while launching.
  * @return 0 on Success & -1 on failure.
  */
int32_t metroAppLaunchConfirm(const unsigned char *appName, uint32_t appState);

/**
  * @brief metroAppExitConfirm - Stub Callback that confirms Metro OTT App Exit.
  * @param appName  Name of the Metro OTT App.
  * @param appState State of the Metro OTT App to be moved into while launching.
  * @param reason   Reason for Metro OTT App Exit.
  * @return 0 on Success & -1 on failure.
  */
int32_t metroAppExitConfirm(const unsigned char *appName, uint32_t appState, uint32_t reason,
                            const unsigned char *description);

/**
  * @brief metroAppStateConfirm - Stub Callback that confirms Metro OTT App State.
  * @param appName  Name of the Metro OTT App.
  * @param appState State of the Metro OTT App moved.
  * @return 0 on Success & -1 on failure.
  */
int32_t metroAppStateConfirm(const unsigned char *appName, uint32_t appState, uint32_t reason);

/**
  * @brief youtbeAppKeyProcessConfirm - Stub Callback that confirms key is processed by Metro OTT App State.
  * @param appName  Name of the Metro OTT App.
  * @param key      Value of the key processed.
  * @return 0 on Success & -1 on failure.
  */
int32_t metroAppKeyProcessConfirm(const unsigned char *appName, uint32_t key);

/**
  * @brief metroAppResetConfirm - Stub Callback that confirms Metro OTT App was reset.
  * @param appName Name of the Metro OTT App.
  * @return 0 on Success & -1 on failure.
  */
int32_t metroAppResetConfirm(const unsigned char *appName);

/**
 * @brief metroSystemRequest() - request to retrieve or validate information on system
 * @param appName - Name of the Metro OTT App.
 * @param reqType - request type.
 * @param reqInfo - request info for request type.
 * returns 0 on Success & -1 on failure.
 */
int32_t metroSystemRequest(const unsigned char *appName, const unsigned char *reqType,
                           const unsigned char *reqInfo);

/**
  * @brief metroAppReportSettingsChange - Stub Callback that reports change in Metro OTT App setting.
  * @param appName      Name of the Metro OTT App.
  * @param settingName  Name of the Metro OTT App setting.
  * @param settingValue Value of the Metro OTT App setting.
  * @return 0 on Success & -1 on failure.
  */
int32_t metroAppReportSettingsChange(const unsigned char *appName, const unsigned char *settingName,
                                     const unsigned char *settingValue);

/**
  * @brief metroAppSettingsUpdateConfirm - Stub Callback that confirms that Metro OTT App setting got updated.
  * @param appName      Name of the Metro OTT App.
  * @param settingName  Name of the Metro OTT App setting.
  * @param settingValue Value of the Metro OTT App setting.
  * @return 0 on Success & -1 on failure.
  */
int32_t metroAppSettingsUpdateConfirm(const unsigned char *appName, const unsigned char *settingName,
                                      const unsigned char *settingValue);

/**
  * @brief metroAppPayloadHandleConfirm - Stub Callback that confirms that Metro OTT App has handled the Payload.
  * @param appName      Name of the Metro OTT App.
  * @param payloadType  Type of the Payload sent to Metro OTT App.
  * @param status       Status of Payload Handling by Metro OTT App.
  * @param failureReason Reason incase of Failure in Handling Payload by Metro OTT App.
  * @return 0 on Success & -1 on failure.
  */
int32_t metroAppPayloadHandleConfirm(const unsigned char *appName, const unsigned char *payloadType,
                                     uint32_t status, const unsigned char *failureReason);

#endif /* __METRO_STUB_CALLBACK_H__ */
/* End of File. */
