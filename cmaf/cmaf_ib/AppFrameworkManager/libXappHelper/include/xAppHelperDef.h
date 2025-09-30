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
 * xAppHelperDef.h
 * ============================
 * This file defines list of common Enums, Macros & Structures used across various
 * xAppHelper Interfaces / Modules.
 */

#ifndef __XAPPHELPERDEF_H__
#define __XAPPHELPERDEF_H__

#include "xapp_helper_properties.h"
#include "xapp_helper.h"

/*
 **************************************************************************
 * List of common Macros
 **************************************************************************
 */
/* Before completing the DBUS Thread creation AFM request version detail vai this thread using DBUS call.
 * so Added this timeout which is required for Thred creation*/
#define XAPPHELPER_THREAD_WAIT_TIMEOUT                  (2*100)
#define XAPPHELPER_DBUS_PROXY_TASK_NAME                 "XAPPHELPDBusTask" //XAPPHELPER_DBUS_CLIENT_TASK_NAME
#define XAPPHELPER_MAX_TASK_NAME_SIZE                   16 //XAPPHELPER_MAX_TASK_NAME_SIZE
#define XAPPHELPER_STATUS_SUCCESS                       (0) // xApp Helper API Sucess Status
#define XAPPHELPER_STATUS_FAILED                        (-1) // xApp Helper API Failure Status
#define XAPPHELPER_SYSTEM_REQUEST_MAX_REQ_TYPE_SIZE     (64)
#define XAPPHELPER_SYSTEM_REQUEST_MAX_REQ_INFO_SIZE     (64)

/**
 * @brief XAPP_MAX_APP_NAME_SIZE, defines maximum limit for Application Name.
 */
#define XAPP_MAX_APP_NAME_SIZE                                   XAPP_NAME_SIZE

/**
 * @brief XAPP_MAX_APP_VERSION_SIZE, defines maximum limit for Application Version.
 */
#define XAPP_MAX_APP_VERSION_SIZE                                XAPP_NAME_SIZE

/**
 * @brief XAPPMAX_APP_METADATA_SIZE, defines maximum limit for Application Metadata.
 */
#define XAPPMAX_APP_METADATA_SIZE                               XAPP_METADATA_SIZE

/**
 * @brief XAPP_MAX_APP_LAUNCH_PARAM_SIZE, defines maximum limit for Application
 *        Launch Param. DIAL requires max 4K. Another 512 is allowed for App Parameters.
 */
#ifndef XAPP_MAX_APP_LAUNCH_PARAM_SIZE
    #define XAPP_MAX_APP_LAUNCH_PARAM_SIZE                          ((4 * 1024) + 512)
#endif

/**
 * @brief XAPP_MAX_APP_LOCATION_SIZE, defines maximum limit for Application Location.
 */
#ifndef XAPP_MAX_APP_LOCATION_SIZE
    #define XAPP_MAX_APP_LOCATION_SIZE                              (256)
#endif

/**
 * @brief XAPP_MAX_DESCRIPTION_SIZE, defines maximum limit for description.
 */
#define XAPP_MAX_DESCRIPTION_SIZE                                   100

/**
 * @brief XAPP_MAX_SETTING_NAME_SIZE, defines maximum limit for Setting Name.
 */
#define XAPP_MAX_SETTING_NAME_SIZE                                  100

/**
 * @brief XAPP_MAX_SETTING_VALUE_SIZE, defines maximum limit for Setting Value.
 */
#define XAPP_MAX_SETTING_VALUE_SIZE                                 100

/**
 * @brief XAPP_MAX_APP_PAYLOAD_TYPE_SIZE, defines maximum limit for Application Payload Type.
 */
#define XAPP_MAX_APP_PAYLOAD_TYPE_SIZE                              100

/**
 * @brief XAPP_MAX_FAILURE_REASON_SIZE, defines maximum limit for description.
 */
#define XAPP_MAX_FAILURE_REASON_SIZE                                100

/**
 * @brief XAPP_MAX_APP_PAYLOAD_SIZE  defines maximum limit for application updated
 * launch param including '\0' character
 * based on current use only launch param data will be sent as additional payload to app
 * Future is we need to change the size as per requirements
 */
#define XAPP_MAX_APP_PAYLOAD_SIZE                                (XAPP_MAX_APP_LAUNCH_PARAM_SIZE)

/*
 **************************************************************************
 * List of common Structures and Enums
 **************************************************************************
  */
/* @brief txApp_InterfaceInfo defines Structure for holding App related CallBacks */
typedef struct _xAppResponseCBList
{
    xapp_notifyCallbacks        m_notifyCb;
    xapp_notifySettingsChanged  m_settingsCb;
    xapp_notifyReset            m_resetCb;
    xapp_notifyPayloadHandled   m_payloadCb;
} txAppResponseCBList;

/* @brief exAppResponseCBType enum holding type of CallBacks for internal */
typedef enum _xAppResponseCBType
{
    XAPP_HELPER_RESP_TYPE_INVALID           = -1,
    XAPP_HELPER_RESP_TYPE_LAUNCH_CONFIRM    = 0,
    XAPP_HELPER_RESP_TYPE_SETTINGS_CONFIRM  = 1,
    XAPP_HELPER_RESP_TYPE_RESET_CONFIRM     = 2,
    XAPP_HELPER_RESP_TYPE_PAYLOAD_CONFIRM   = 3,
    XAPP_HELPER_RESP_TYPE_MAX
} exAppResponseCBType;

/* @return XAPPHELPER_STATUS_SUCCESS  on Success & XAPPHELPER_STATUS_FAILED  on failure.*/
typedef  int32_t XAPP_HELPER_API_STATUS;

#endif // __XAPPHELPERDEF_H__

