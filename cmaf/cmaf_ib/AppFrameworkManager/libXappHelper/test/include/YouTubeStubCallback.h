/******************************************************************************
 * Copyright (c) Synamedia Limited 2022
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
 * File Name         : YouTubeStubCallback.h
 * Author            : Sasikumar M
 * Description       : This File contain all the YouTube specific - Stub
 *                     Callbacks, required for testing xAppHelper Framework
 ******************************************************************************/

#ifndef __YOUTUBE_STUB_CALLBACK_H__
#define __YOUTUBE_STUB_CALLBACK_H__

/**
  * @brief youtubeAppLaunchConfirm - Stub Callback that confirms YouTube OTT App Launch.
  * @param appName  Name of the YouTube OTT App.
  * @param appState State of the YouTube OTT App to be moved into while launching.
  * @return 0 on Success & -1 on failure.
  */
int32_t youtubeAppLaunchConfirm(const unsigned char *appName, uint32_t appState);

/**
  * @brief youtubeAppExitConfirm - Stub Callback that confirms YouTube OTT App Exit.
  * @param appName  Name of the YouTube OTT App.
  * @param appState State of the YouTube OTT App to be moved into while launching.
  * @param reason   Reason for YouTube OTT App Exit.
  * @return 0 on Success & -1 on failure.
  */
int32_t youtubeAppExitConfirm(const unsigned char *appName, uint32_t appState, uint32_t reason,
                              const unsigned char *description);

/**
  * @brief youtubeAppStateConfirm - Stub Callback that confirms YouTube OTT App State.
  * @param appName  Name of the YouTube OTT App.
  * @param appState State of the YouTube OTT App moved.
  * @return 0 on Success & -1 on failure.
  */
int32_t youtubeAppStateConfirm(const unsigned char *appName, uint32_t appState, uint32_t reason);

/**
  * @brief youtbeAppKeyProcessConfirm - Stub Callback that confirms key is processed by YouTube OTT App State.
  * @param appName  Name of the YouTube OTT App.
  * @param key      Value of the key processed.
  * @return 0 on Success & -1 on failure.
  */
int32_t youtubeAppKeyProcessConfirm(const unsigned char *appName, uint32_t key);

/**
  * @brief youtubeAppResetConfirm - Stub Callback that confirms YouTube OTT App was reset.
  * @param appName Name of the YouTube OTT App.
  * @return 0 on Success & -1 on failure.
  */
int32_t youtubeAppResetConfirm(const unsigned char *appName);

/**
 * @brief youtubeSystemRequest() - request to retrieve or validate information on system
 * @param appName - Name of the YouTube OTT App.
 * @param reqType - request type.
 * @param reqInfo - request info for request type.
 * returns 0 on Success & -1 on failure.
 */
int32_t youtubeSystemRequest(const unsigned char *appName, const unsigned char *reqType,
                             const unsigned char *reqInfo);

/**
  * @brief youtubeAppReportSettingsChange - Stub Callback that reports change in YouTube OTT App setting.
  * @param appName      Name of the YouTube OTT App.
  * @param settingName  Name of the YouTube OTT App setting.
  * @param settingValue Value of the YouTube OTT App setting.
  * @return 0 on Success & -1 on failure.
  */
int32_t youtubeAppReportSettingsChange(const unsigned char *appName, const unsigned char *settingName,
                                       const unsigned char *settingValue);

/**
  * @brief youtubeAppSettingsUpdateConfirm - Stub Callback that confirms that YouTube OTT App setting got updated.
  * @param appName      Name of the YouTube OTT App.
  * @param settingName  Name of the YouTube OTT App setting.
  * @param settingValue Value of the YouTube OTT App setting.
  * @return 0 on Success & -1 on failure.
  */
int32_t youtubeAppSettingsUpdateConfirm(const unsigned char *appName, const unsigned char *settingName,
                                        const unsigned char *settingValue);

/**
  * @brief youtubeAppPayloadHandleConfirm - Stub Callback that confirms that YouTube OTT App has handled the Payload.
  * @param appName      Name of the YouTube OTT App.
  * @param payloadType  Type of the Payload sent to YouTube OTT App.
  * @param status       Status of Payload Handling by YouTube OTT App.
  * @param failureReason Reason incase of Failure in Handling Payload by YouTube OTT App.
  * @return 0 on Success & -1 on failure.
  */
int32_t youtubeAppPayloadHandleConfirm(const unsigned char *appName, const unsigned char *payloadType,
                                       uint32_t status, const unsigned char *failureReason);


#endif /* __YOUTUBE_STUB_CALLBACK_H__ */
/* End of File. */
