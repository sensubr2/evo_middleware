/*
Copyright ((c)) NDS Limited 2005-2019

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
FOS Helper Issue 9
*/

/*
FOS header file for the power management helper.
This file is immutable. Do not edit.
*/

#ifndef __NDS_OSI_XPOWER_H__
#define __NDS_OSI_XPOWER_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdint.h>

/* Definitions and types. */
/* Ancillary Devices definitions. */
#define XPOWER_ANCILLARY_SATA    (0x00000001U)
#define XPOWER_ANCILLARY_USB     (0x00000002U)
#define XPOWER_ANCILLARY_CM      (0x00000004U)

/* Power State definitions. */
#define XPOWER_STATE_ACTIVE                     (0x00000001U)
#define XPOWER_STATE_PASSIVE_STANDBY_SUSPEND    (0x00000002U)
#define XPOWER_STATE_PASSIVE_STANDBY_OFF        (0x00000004U)
#define XPOWER_STATE_ACTIVE_STANDBY             (0x00000008U)
#define XPOWER_STATE_LOW_POWER_STANDBY          (0x00000010U)

/* Power State definitions. */
#define XPOWER_WAKE_UP_CAUSE_POWER_ON           (0x00000001U)
#define XPOWER_WAKE_UP_CAUSE_REMOTE             (0x00000002U)
#define XPOWER_WAKE_UP_CAUSE_FRONTPANEL         (0x00000004U)
#define XPOWER_WAKE_UP_CAUSE_TIMER              (0x00000008U)
#define XPOWER_WAKE_UP_CAUSE_WATCHDOG           (0x00000010U)
#define XPOWER_WAKE_UP_CAUSE_AUTH_FAILURE       (0x00000020U)
#define XPOWER_WAKE_UP_CAUSE_CLIENT_RESET       (0x00000040U)
#define XPOWER_WAKE_UP_CAUSE_WAKE_ON_LAN        (0x00000080U)
#define XPOWER_WAKE_UP_CAUSE_WAKE_ON_MOCA       (0x00000100U)
#define XPOWER_WAKE_UP_CAUSE_DRIVER_INTERNAL    (0x00000200U)

int32_t xpower_initialise(const int priority);

void xpower_terminate(void);

/* Power Management Features definitions. */
#define XPOWER_FEATURE_POWER_STATE_IMMEDIATE         (0x00000001U)
#define XPOWER_FEATURE_ENHANCED_STATE_TRANSITIONS    (0x00000002U)
#define XPOWER_FEATURE_WAKE_UP_DRIVER_INTERNAL       (0x00000004U)
#define XPOWER_FEATURE_LOW_POWER_STANDBY             (0x00000008U)

/* XPowerCapabilities structure */
typedef struct XPowerCapabilities_cdi
{
    uint32_t  powerStates;
    uint32_t  wakeupCauses;
    uint32_t  wakeupAlarmDurationMax;
    uint32_t  features;
} XPowerCapabilities;

int xpower_get_capabilities(XPowerCapabilities * const capabilities);

int xpower_get_controllable_devices(uint32_t xPowerState,
                                    uint32_t *devices);

int xpower_get_immediate_devices(uint32_t xPowerState,
                                 uint32_t *devices);

int32_t xpower_set_state(uint32_t xPowerState,
                         uint32_t wakeupCauses);

int32_t xpower_set_deferred_state(uint32_t xPowerState,
                                  uint32_t devices);

int32_t xpower_set_immediate_state(uint32_t xPowerState,
                                   uint32_t devices);

int xpower_set_wake_up_alarm(uint32_t count);

int xpower_get_wake_up_cause(uint32_t *cause);

#ifdef __cplusplus
};
#endif

#endif /* __NDS_OSI_XPOWER_H__ */
/* End of File. */
