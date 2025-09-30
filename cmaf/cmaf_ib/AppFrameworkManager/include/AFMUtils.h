/**
 *  Copyright (c) Synamedia Limited 2020
 *
 *  P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 *  The copyright of this code and related documentation together with
 *  any other associated intellectual property rights are vested in
 *  Synamedia Limited and may not be used except in accordance with the terms
 *  of the licence that you have entered into with Synamedia Limited.
 *  Use of this material without an express license from Synamedia Limited
 *  shall be an infringement of copyright and any other intellectual
 *  property rights that may be incorporated with this material.
 */


#ifndef __AFMUTILS_H__
#define __AFMUTILS_H__


/**
* ==================
* AFMUtils.h
* ==================
* @brief This File contains general utility API's required by Application Framework Manager.
*/

#include <stdint.h>
#include <QString>
#include "AFMDefs.h"

namespace cmaf_appframeworkmgr
{

    /**
     * @brief isValidRequestType() Checks if given Request Type is valid.
     * @param requestType - Type of Request sent to Application Framework Manager.
     * @return Returns true on Success & false on failure.
     */
    bool isValidRequestType(const eAFM_RequestType requestType);

    /**
     * @brief isValidAppPayloadType() Checks if given App Payload Type is valid.
     * @param payloadType - App Payload Type sent to Application.
     * @return Returns true on Success & false on failure.
     */
    bool isValidAppPayloadType(const eAFM_AppPayloadType appPayloadType);


    /**
     * @brief isValidAppId() Checks if given App Id is valid.
     * @param appId - Id of Application.
     * @return Returns true on Success & false on failure.
     */
    bool isValidAppId(const eAFM_AppId appId);

    /**
     * @brief isValidAppId() Checks if given App Id is valid.
     * @param appType - Type of Application.
     * @param appId - Id of Application.
     * @return Returns true on Success & false on failure.
     */
    bool isValidAppId(eAFM_AppType appType, const eAFM_AppId appId);

    /**
     * @brief isValidAppLocation() Checks if given App Location is valid.
     * @param appLocation - Location of Application.
     * @return Returns true on Success & false on failure.
     */
    bool isValidAppLocation(const QString appLocation);

    /**
     * @brief isValidAppId() Checks if given App Type is valid.
     * @param appType - Type of Application.
     * @return Returns true on Success & false on failure.
     */
     bool isValidAppType(const eAFM_AppType appType);

    /**
     * @brief getMatchingAppId - Returns Matching App Id for given App Name.
     * @param appName - Name of the App.
     * @return Returns Matching Application Id on Success &
     *                 AFM_APP_ID_INVALID on failure.
     */
    int getMatchingAppId(const QString appName);


    /**
     * @brief getMatchingAppName - Returns Matching App Name for given App Id.
     * @param appId - Id of the App.
     * @return Returns Matching Application Name on Success &
     *                 Null String on failure.
     */
    QString getMatchingAppName(const int appId);


    /**
     * @brief isValidHDIKeyName - Checks if key Name is valid.
     * @param hdiKeyName - Name of the HDI Key.
     * @return Returns true if Key Name is valid & false otherwise.
     */
    bool isValidHDIKeyName(const QString hdiKeyName);


    /**
     * @brief isValidHDIKeyId - Checks if key id is valid.
     * @param hdiKeyId - Id of the HDI Key.
     * @return Returns true if Key Id is valid & false otherwise.
     */
    bool isValidHDIKeyId(const uint32_t hdiKeyId);


    /**
     * @brief getMatchingHDIKeyId - Gets HDI key Id if HDI Key Name is valid.
     * @param hdiKeyName - Name of the HDI Key.
     * @param hdiKeyId - HDI Key Id for the given HDI Key Name.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status getMatchingHDIKeyId(const QString hdiKeyName, uint32_t *hdiKeyId);


    /**
     * @brief isValidCDIKeyId - Checks if CDI key id is valid.
     * @param cdiKeyId - Id of the CDI Key.
     * @return Returns true if CDI Key Id is valid & false otherwise.
     */
    bool isValidCDIKeyId(const uint32_t cdiKeyId);


    /**
     * @brief getMatchingCDIKeyId - Gets CDI key Id if CDI Key Name is valid.
     * @param cdiKeyName - Name of the CDI Key.
     * @param cdiKeyId - CDI Key Id for the given CDI Key Name.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status getMatchingCDIKeyId(const QString cdiKeyName, uint32_t *cdiKeyId);


    /**
     * @brief getIndexOfNumberKey - Returns Index of the Number Key.
     * @param hdiKeyId - HDI Key Id.
     * @param indexOfNumKey - Output Parameter containing index of Number Key.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    eAFM_Status getIndexOfNumberKey(const uint32_t hdiKeyId, int &indexOfNumKey);


    /**
     * @brief isValidKeyState () Checks if given key state is a valid key State.
     * @param keyState - value of key State.
     * @return Returns true on Success & false on failure.
     */
    bool isValidKeyState(const eAFM_KeyState keyState);


    /**
     * @brief isValidAppState() Checks if given state is a valid Application State.
     * @param appState - State of the Application to be validated.
     * @@return true if valid & false if in-valid.
     */
    bool isValidAppState(eAFM_AppState appState);


    /**
     * @brief isValidAppExitReason () Checks if given exit reason is a valid App Exit Reason.
     * @param appExitReason - value of App Exit Reason.
     * @return Returns true on Success & false on failure.
     */
    bool isValidAppExitReason(const eAFM_ExitReason appExitReason);


    /**
     * @brief readFile - Reads and returns file content as byte array.
     * @param absoluteFilePath - Absolute path of the file to opened.
     * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
     */
    QString readFile(const QString &absoluteFilePath);


    /**
     * @brief getIntentActionOfApp - Gets Intent Action for the given App ID.
     * @param appId - ID of OTT App.
     * @return Returns Intent Action on Success & empty Qstring on failure.
     */
    QString getIntentActionOfApp(eAFM_AppId appId);

};
#endif /* __AFMUTILS_H__ */
