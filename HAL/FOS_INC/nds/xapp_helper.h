/*
Copyright ((c)) NDS Limited 2005-2022

P R O P R I E T A R Y  &  C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

P L E A S E     N O T E :

This header file has been automatically generated from a source
Specification file in XML format.
*/
/*
FOS Helper Issue 6
*/

/*
FOS header file for the application helper helper.
This file is immutable. Do not edit.
*/

#ifndef __NDS_OSI_XAPP_HELPER_H__
#define __NDS_OSI_XAPP_HELPER_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdint.h>
#include <common.h>
#include <sys/select.h>
#include <nds/xapp_helper_properties.h>

/* Definitions and types. */
/* Application name size definitions. */
#define XAPP_NAME_SIZE    (64U)

/* Application metadata size definitions. */
#define XAPP_METADATA_SIZE    (128U)

/* Application state definitions. */
#define XAPP_STATE_ACTIVE       (0x00000001U)
#define XAPP_STATE_SUSPENDED    (0x00000002U)
#define XAPP_STATE_KILLED       (0x00000004U)

/* Interface version definitions. */
#define XAPP_INTERFACE_V0    (0x00000001U)

/* Application API reasons for handling errors/user actions. definitions. */
#define XAPP_REASON_RESERVED                    (0x00000000U)
#define XAPP_REASON_USER_KILLED                 (0x10000001U)
#define XAPP_REASON_USER_NAVIGATED_OUT          (0x10000002U)
#define XAPP_REASON_USER_LOWPOWER_STANDBY       (0x10000003U)
#define XAPP_REASON_SCREEN_SAVER_MODE           (0x10000004U)
#define XAPP_REASON_USER_SHUTDOWN               (0x10000005U)
#define XAPP_REASON_DIAL_STOP                   (0x20000001U)
#define XAPP_REASON_MEMORY_LOW                  (0x30000001U)
#define XAPP_REASON_UNKNOWN                     (0x30000002U)
#define XAPP_REASON_EX_SOFTWARE                 (0x30000003U)
#define XAPP_REASON_EX_TEMPFAIL                 (0x30000004U)
#define XAPP_REASON_CRITICAL_SYSTEM_EVENT       (0x40000001U)
#define XAPP_REASON_VOICE_ASSISTANCE_REQUEST    (0x40000002U)

typedef int32_t (*xapp_confirmLaunch_fp)(const unsigned char *appName,
                                         uint32_t appState);

typedef int32_t (*xapp_confirmApplicationState_fp)(const unsigned char *appName,
                                                   uint32_t appState,
                                                   uint32_t reason);

typedef int32_t (*xapp_confirmReset_fp)(const unsigned char *appName);

typedef int32_t (*xapp_confirmKeyProcessed_fp)(const unsigned char *appName,
                                               uint32_t key);

typedef int32_t (*xapp_settingsChangedAck_fp)(const unsigned char *appName,
                                              const unsigned char *settingName,
                                              const unsigned char *settingValue);

typedef int32_t (*xapp_exit_fp)(const unsigned char *appName,
                                uint32_t appState,
                                uint32_t reason,
                                const unsigned char *description);

typedef int32_t (*xapp_payloadHandled_fp)(const unsigned char *appName,
                                          const unsigned char *payloadType,
                                          uint32_t status,
                                          const unsigned char *failureReason);

typedef int32_t (*xapp_reportAppsettingsChanged_fp)(const unsigned char *appName,
                                                    const unsigned char *settingName,
                                                    const unsigned char *settingValue);

typedef int32_t (*xapp_systemRequest_fp)(const unsigned char *appName,
                                         const unsigned char *reqType,
                                         const unsigned char *reqInfo);

/* xapp_notifySettingsChanged structure */
typedef struct xapp_notifySettingsChanged_cdi
{
    xapp_settingsChangedAck_fp  settingsChangeProcessed;
} xapp_notifySettingsChanged;

/* xapp_notifyReset structure */
typedef struct xapp_notifyReset_cdi
{
    xapp_confirmReset_fp  confirmAppReset;
} xapp_notifyReset;

/* xapp_notifyPayloadHandled structure */
typedef struct xapp_notifyPayloadHandled_cdi
{
    xapp_payloadHandled_fp  payloadHandled;
} xapp_notifyPayloadHandled;

/* xapp_notifyCallbacks structure */
typedef struct xapp_notifyCallbacks_cdi
{
    xapp_confirmLaunch_fp             confirmAppLaunch;
    xapp_confirmApplicationState_fp   confirmAppState;
    xapp_confirmKeyProcessed_fp       keyProcessed;
    xapp_exit_fp                      exitApp;
    xapp_reportAppsettingsChanged_fp  settingsChanged;
    xapp_systemRequest_fp             systemRequest;
} xapp_notifyCallbacks;

typedef int32_t (*xapp_launch_fp)(const unsigned char *appName,
                                  uint32_t appState,
                                  const unsigned char *location,
                                  const unsigned char *launchParams,
                                  xapp_notifyCallbacks notifyCb);

typedef int32_t (*xapp_requestApplicationState_fp)(const unsigned char *appName,
                                                   const unsigned char *appParams,
                                                   uint32_t appState,
                                                   uint32_t reason);

typedef int32_t (*xapp_reset_fp)(const unsigned char *appName,
                                 xapp_notifyReset resetCb);

typedef int32_t (*xapp_processKey_fp)(const unsigned char *appName,
                                      uint32_t key,
                                      uint8_t downflag);

typedef int32_t (*xapp_settingsChanged_fp)(const unsigned char *appName,
                                           const unsigned char *settingName,
                                           const unsigned char *settingValue,
                                           xapp_notifySettingsChanged settingsChangedCb);

typedef int32_t (*xapp_sendPayload_fp)(const unsigned char *appName,
                                       const unsigned char *payloadType,
                                       const uint32_t payloadSize,
                                       const unsigned char *payload,
                                       xapp_notifyPayloadHandled payloadHandledCb);

typedef int32_t (*xapp_systemResponse_fp)(const unsigned char *appName,
                                          const unsigned char *reqType,
                                          const unsigned char *respInfo,
                                          const unsigned char *respStatus,
                                          const unsigned char *errMessage);

/* xapp_api structure */
typedef struct xapp_api_cdi
{
    xapp_launch_fp                   launchApp;
    xapp_requestApplicationState_fp  requestAppState;
    xapp_reset_fp                    resetApp;
    xapp_processKey_fp               keyEvent;
    xapp_settingsChanged_fp          settingsChanged;
    xapp_sendPayload_fp              sendPayload;
    xapp_systemResponse_fp           systemResponse;
} xapp_api;

/* Xapp_info structure */
typedef struct Xapp_info_cdi
{
    unsigned char  appName[XAPP_NAME_SIZE];
    unsigned char  appVersion[XAPP_NAME_SIZE];
    unsigned char  appMetadata[XAPP_METADATA_SIZE];
    xapp_api       api;
} Xapp_info;

typedef int32_t (*xapp_get_number_of_apps_fp)(uint8_t *nrApps);

typedef int32_t (*xapp_get_app_info_fp)(Xapp_info *apps,
                                        uint8_t nrApps);

/* XAppInterfaceV0 structure */
typedef struct XAppInterfaceV0_cdi
{
    uint32_t                    features;
    xapp_get_number_of_apps_fp  getNrApps;
    xapp_get_app_info_fp        getAppInfo;
} XAppInterfaceV0;

int32_t xapp_initialize(const int priority);

int32_t xapp_terminate(void);

int32_t xapp_get_interface_versions(uint32_t *versions);

int32_t xapp_get_interface(const uint32_t interfaceVersion,
                           void *ptrInterface);

#ifdef __cplusplus
};
#endif

#endif /* __NDS_OSI_XAPP_HELPER_H__ */
/* End of File. */
