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
 * File Name         : MetroStubCallback.cpp
 * Author            : Kandasamy M
 * Description       : This File contain all the Netflix specific - Stub
 *                     Callbacks, required for testing xAppHelper Framework
 ******************************************************************************/

#include <stdio.h>
#include <string.h>
#include <semaphore.h>
#include <errno.h>
#include "xapp_helper.h"
#include "netflixcb.h"
#include "testappdef.h"

/* @brief g_appState Variable holding OTT Application State. */
extern uint32_t g_appState;

/* @brief g_appStateSem Semaphore to Syncronize OTT Application State. */
extern sem_t g_appStateSem;

/**
  * @brief netflixAppLaunchConfirm - Stub Callback that confirms Netflix OTT App Launch.
  * @param appName  Name of the Netflix OTT App.
  * @param appState State of the Netflix OTT App to be moved into while launching.
  * @return 0 on Success & -1 on failure.
  */
int32_t netflixAppLaunchConfirm(const unsigned char *appName, uint32_t appState)
{
    int32_t apiStatus = 0;

    /* Update the Application State & Wait for the State to Sync, before posting */
    g_appState = appState;

    apiStatus = sem_post(&g_appStateSem);
    if (-1 == apiStatus)
    {
        TESTAPP_LOG_DBG("Failed to post Semaphore Syncing App State, Error:(%d:%s).",
                        errno, strerror(errno));
    }
    else
    {
        TESTAPP_LOG_DBG("Successfully Received App Launch Confirmation for %s App with State:%x",
                        appName, appState);
    }

    return apiStatus;
}

/**
  * @brief netflixAppExitConfirm - Stub Callback that confirms Netflix OTT App Exit.
  * @param appName  Name of the Netflix OTT App.
  * @param appState State of the Netflix OTT App to be moved into while launching.
  * @param reason   Reason for Netflix OTT App Exit.
  * @return 0 on Success & -1 on failure.
  */
int32_t netflixAppExitConfirm(const unsigned char *appName, uint32_t appState, uint32_t reason,
                              const unsigned char *description)
{
    int32_t apiStatus = 0;

    /* Update the Application State & Wait for the State to Sync, before posting */
    g_appState = appState;

    apiStatus = sem_post(&g_appStateSem);
    if (-1 == apiStatus)
    {
        TESTAPP_LOG_DBG("Failed to post Semaphore Syncing App State, Error:(%d:%s).",
                        errno, strerror(errno));
    }
    else
    {
        TESTAPP_LOG_DBG("Successfully Received App Exit Confirmation for %s App with State:%x Reason:0x%0X description:%s",
                        appName, appState, reason, description);
    }

    return apiStatus;
}

/**
  * @brief netflixAppStateConfirm - Stub Callback that confirms Netflix OTT App State.
  * @param appName  Name of the Netflix OTT App.
  * @param appState State of the Netflix OTT App moved.
  * @return 0 on Success & -1 on failure.
  */
int32_t netflixAppStateConfirm(const unsigned char *appName, uint32_t appState, uint32_t reason)
{
    int32_t apiStatus = 0;

    /* Update the Application State & Wait for the State to Sync, before posting */
    g_appState = appState;

    apiStatus = sem_post(&g_appStateSem);
    if (-1 == apiStatus)
    {
        TESTAPP_LOG_DBG("Failed to post Semaphore Syncing App State, Error:(%d:%s).",
                        errno, strerror(errno));
    }
    else
    {
        if (XAPP_STATE_ACTIVE == appState)
        {
            TESTAPP_LOG_DBG("Successfully Received ACTIVE State Change Confirmation for %s App",
                            appName);
        }
        else
        {
            TESTAPP_LOG_DBG("Successfully Received App State Change Confirmation for %s App with State:%x Reason:0x%0X",
                            appName, appState, reason);
        }
    }

    return apiStatus;
}

/**
  * @brief youtbeAppKeyProcessConfirm - Stub Callback that confirms key is processed by Netflix OTT App State.
  * @param appName  Name of the Netflix OTT App.
  * @param key      Value of the key processed.
  * @return 0 on Success & -1 on failure.
  */
int32_t netflixAppKeyProcessConfirm(const unsigned char *appName, uint32_t key)
{
    TESTAPP_LOG_DBG("Successfully Received Key processed confirmation for %s App with key:0x%0X",
                    appName, key);
    return 0;
}

/**
  * @brief netflixAppResetConfirm - Stub Callback that confirms Netflix OTT App was reset.
  * @param appName Name of the Netflix OTT App.
  * @return 0 on Success & -1 on failure.
  */
int32_t netflixAppResetConfirm(const unsigned char *appName)
{
    TESTAPP_LOG_DBG("Successfully Received App Reset Confirmation for %s App", appName);
    return 0;
}

/**
 * @brief netflixSystemRequest() - request to retrieve or validate information on system
 * @param appName - Name of the Netflix OTT App.
 * @param reqType - request type.
 * @param reqInfo - request info for request type.
 * returns 0 on Success & -1 on failure.
 */
int32_t netflixSystemRequest(const unsigned char *appName, const unsigned char *reqType,
                             const unsigned char *reqInfo)
{
    TESTAPP_LOG_DBG("Successfully processed System Request for %s App with reqType:%s reqInfo:%s",
                    appName, reqType, reqInfo);
    return 0;
}

/**
  * @brief netflixAppReportSettingsChange - Stub Callback that reports change in Netflix OTT App setting.
  * @param appName      Name of the Netflix OTT App.
  * @param settingName  Name of the Netflix OTT App setting.
  * @param settingValue Value of the Netflix OTT App setting.
  * @return 0 on Success & -1 on failure.
  */
int32_t netflixAppReportSettingsChange(const unsigned char *appName, const unsigned char *settingName,
                                       const unsigned char *settingValue)
{
    TESTAPP_LOG_DBG("Successfully processed App Setting Change Reported by %s App with settingName:%s settingValue:%s",
                    appName, settingName, settingValue);
    return 0;
}

/**
  * @brief netflixAppSettingsUpdateConfirm - Stub Callback that confirms that Netflix OTT App setting got updated.
  * @param appName      Name of the Netflix OTT App.
  * @param settingName  Name of the Netflix OTT App setting.
  * @param settingValue Value of the Netflix OTT App setting.
  * @return 0 on Success & -1 on failure.
  */
int32_t netflixAppSettingsUpdateConfirm(const unsigned char *appName, const unsigned char *settingName,
                                        const unsigned char *settingValue)
{
    TESTAPP_LOG_DBG("Successfully Received Setting Update Confirmation for %s App for settingName:%s settingValue:%s",
                    appName, settingName, settingValue);
    return 0;
}

/**
  * @brief netflixAppPayloadHandleConfirm - Stub Callback that confirms that Netflix OTT App has handled the Payload.
  * @param appName      Name of the Netflix OTT App.
  * @param payloadType  Type of the Payload sent to Netflix OTT App.
  * @param status       Status of Payload Handling by Netflix OTT App.
  * @param failureReason Reason incase of Failure in Handling Payload by Netflix OTT App.
  * @return 0 on Success & -1 on failure.
  */
int32_t netflixAppPayloadHandleConfirm(const unsigned char *appName, const unsigned char *payloadType,
                                       uint32_t status, const unsigned char *failureReason)
{
    TESTAPP_LOG_DBG("Successfully Received Payload Update Confirmation for %s App with payloadType:%s failureReason:%s",
                    appName, payloadType, failureReason);
    return 0;
}

