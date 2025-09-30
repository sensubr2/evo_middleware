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
 * File Name         : xAppTestFrameworkDefs.h
 * Author            : Kandasamy M
 * Description       : This File defines list of common Macros, Structures &
 *                     Macros used by xapp helper Test Framework Application
 ******************************************************************************/

#ifndef __XAPP_TEST_FRAMEWORK_DEF_H__
#define __XAPP_TEST_FRAMEWORK_DEF_H__

/************************************
 ***     Macros Declarations      ***
 ***********************************/
#ifdef ENABLE_XAPPTEST_DEBUG
#define XAPPTEST_LOG_DBG(fmt, rest...)    printf("[XAPPTEST] <DBG> %s [%d] %s(): " fmt, __FILE__, __LINE__, __FUNCTION__, ## rest); printf("\n");
#define XAPPTEST_LOG_ERR(fmt, rest...)    printf("[XAPPTEST] <ERR> %s [%d] %s(): " fmt, __FILE__, __LINE__, __FUNCTION__, ## rest); printf("\n");
#else
#define XAPPTEST_LOG_DBG(fmt, rest...)
#define XAPPTEST_LOG_ERR(fmt, rest...)
#endif

/**
 * @brief XAPPTEST_MAX_NO_OF_APPS, defines maximum limit for number of Applications.
 */
#define XAPPTEST_MAX_NO_OF_APPS                              1

/**
 * @brief XAPPTEST_PRIORITY_VALUE, defines Thread Priority to be used by xapp Helper Threads.
 */
#define XAPPTEST_PRIORITY_VALUE                              50

/**
 * @brief XAPPTEST_MAX_APP_LAUNCH_PARAM_SIZE, defines maximum limit for Application
 *        Launch Param. DIAL requires max 4K. Another 512 is allowed for App Parameters.
 *        As DIAL cannot be tested via this Test App, setting it to 512.
 */
#define XAPPTEST_MAX_APP_LAUNCH_PARAM_SIZE                   (512)

/**
 * @brief XAPPTEST_MAX_APP_STATE_WAIT_TIME, defines wait time to be used Application State Confirmation.
 */
#define XAPPTEST_MAX_APP_STATE_WAIT_TIME                     10

/**
 * @brief XAPPTEST_APP_STATE_SYNC_TIMEOUT, defines timeout to be used Application State Synchronization.
 */
#define XAPPTEST_APP_STATE_SYNC_TIMEOUT                      1

/**
 * @brief XAPPTEST_APP_MENU_OPTION_TIMEOUT, defines menu option timeout to be used xapp Helper Test Application.
 */
#define XAPPTEST_APP_MENU_OPTION_TIMEOUT                     1

/**
 * @brief XAPPTEST_MAX_LOCATION_SIZE, defines maximum size to be used for Application location.
 */
#define XAPPTEST_MAX_LOCATION_SIZE                           (256)

/**
 * @brief XAPPTEST_MAX_PAYLOAD_TYPE_SIZE, defines maximum size to be used for Application Payload.
 */
#define XAPPTEST_MAX_PAYLOAD_TYPE_SIZE                       (XAPPTEST_MAX_APP_LAUNCH_PARAM_SIZE)

/**
 * @brief XAPPTEST_INVALID_VALUE, defines generic Invalid value.
 */
#define XAPPTEST_INVALID_VALUE                               0xFFFFFFFF

/**
 * @brief XAPPTEST_MAX_SETTING_NAME_SIZE, defines maximum size to be used for Application Setting Name.
 */
#define XAPPTEST_MAX_SETTING_NAME_SIZE                       (32)

/**
 * @brief XAPPTEST_MAX_SETTING_VALUE_SIZE, defines maximum size to be used for Application Setting Value.
 */
#define XAPPTEST_MAX_SETTING_VALUE_SIZE                      (32)

/**
 * @brief XAPPTEST_EXIT_REQUEST_TAG, defines tag value to be used to request Application - Self Exit.
 */
#define XAPPTEST_EXIT_REQUEST_TAG                            "exit"

/**
 * @brief XAPPTEST_CRASH_REQUEST_TAG, defines tag value to be used to request Application - Self Crash.
 */
#define XAPPTEST_CRASH_REQUEST_TAG                           "crash"

/************************************
 *** Structure/Enum Declarations ***
 ***********************************/

/**
 * @brief txApp_callbacks defines Structure for holding xApp Helper API Callbacks.
 */
typedef struct _xApp_callbacks
{
    xapp_notifyCallbacks        m_notifyCb;
    xapp_notifySettingsChanged  m_settingsCb;
    xapp_notifyReset            m_resetCb;
    xapp_notifyPayloadHandled   m_payloadCb;
} txApp_callbacks;

/**
 * @brief exApp_initLevel, defines Initialization Status of xapp helper Test Framework.
 */
typedef enum _xApp_initLevel
{
    XAPPTEST_NOT_INITIALIZED             = 0x0,
    XAPPTEST_SEM_INITIALIZED             = 0x1,
    XAPPTEST_XAPP_INITIALIZED            = 0x2,
    XAPPTEST_XAPP_INFO_INITIALIZED       = 0x4,
    XAPPTEST_INITIALIZED                 = 0x7
} exApp_initLevel;

/**
 * @brief exApp_apiStatus, defines list of API Return Status supported by xapp helper Test Framework.
 */
typedef enum _xApp_apiStatus
{
    XAPPTEST_STATUS_FAILED      = -1,
    XAPPTEST_STATUS_SUCCESS     = 0
} exApp_apiStatus;

#endif /* __XAPP_TEST_FRAMEWORK_DEF_H__ */
