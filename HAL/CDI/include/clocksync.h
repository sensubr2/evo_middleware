/*
Copyright ((c)) NDS Limited 2005-2020

P R O P R I E T A R Y  &  C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

P L E A S E     N O T E :

This header file has been automatically generated from a source CDI
Specification file in XML format.
*/
/*
CDI Issue 25
*/

/*
CDI header file for the clock sync device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_CLOCKSYNC_H__
#define __NDS_CDI_CLOCKSYNC_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <common.h>

/* Definitions and types. */
/* ClockValue structure */
typedef struct ClockValue_cdi
{
    uint32_t  high;
    uint32_t  low;
} ClockValue;

/* ClockSync Event definitions. */
#define CLOCK_SYNC_EVENT_VALUE_REACHED    (0x00000001U)
#define CLOCK_SYNC_EVENT_CLOCK_PRIMED     (0x00000002U)

/* Capabilities Versions definitions. */
#define CLOCK_SYNC_CAP_V0    (0x00000001U)
#define CLOCK_SYNC_CAP_V1    (0x00000002U)

/* PCR Modes definitions. */
#define CLOCK_SYNC_PCRMODE_BROADCAST_JITTER    (0x00000001U)
#define CLOCK_SYNC_PCRMODE_HIGH_JITTER         (0x00000002U)
#define CLOCK_SYNC_PCRMODE_PRIME_ONLY          (0x00000004U)

/* ClockSyncCapsEx structure */
typedef struct ClockSyncCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} ClockSyncCapsEx;

/* Device Features definitions. */
#define CLOCK_SYNC_FEATURE_PRIMING_EVENTS            (0x00000001U)
#define CLOCK_SYNC_FEATURE_REPRIMING_MODE_CONTROL    (0x00000002U)
#define CLOCK_SYNC_FEATURE_DECODER_LOCK_CONTROL      (0x00000004U)
#define CLOCK_SYNC_FEATURE_FEEDBACK_CONTROL          (0x00000008U)
#define CLOCK_SYNC_FEATURE_NRT_TRANSCODE             (0x00000010U)
#define CLOCK_SYNC_FEATURE_NRT_TRANSCODE_ALARM       (0x00000020U)

/* ClockSyncCapsV0 structure */

/* Obsolete:
   The following definition for ClockSyncCapsV0 is obsolete
   as of CDI [version 2] Issue 15.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct ClockSyncCapsV0_cdi
{
    uint32_t  features;
} ClockSyncCapsV0;

/* ClockSyncCapsV1 structure */
typedef struct ClockSyncCapsV1_cdi
{
    uint32_t  features;
    uint32_t  PCRModes;
    uint32_t  jitterToleranceMax;
} ClockSyncCapsV1;

/* ClockSyncConfigurePCRMode structure */
typedef struct ClockSyncConfigurePCRMode_cdi
{
    uint32_t  PCRMode;
    uint32_t  jitterTolerance;
} ClockSyncConfigurePCRMode;

/*  definitions. */
#define CLOCK_SYNC_REPRIMING_MODE_DISABLED    (0U)
#define CLOCK_SYNC_REPRIMING_MODE_ENABLED     (1U)

/* Feedback Mode definitions. */
#define CLOCK_SYNC_FEEDBACK_PUSH    (1U)
#define CLOCK_SYNC_FEEDBACK_PULL    (2U)

/* Decoder Lock Control definitions. */
#define CLOCK_SYNC_DECODER_LOCK_DISABLED    (0U)
#define CLOCK_SYNC_DECODER_LOCK_ENABLED     (1U)


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == CLOCK_SYNC_SUBSCRIBE_EVENTS,
             int eventMask);
*/
#define CLOCK_SYNC_SUBSCRIBE_EVENTS               (int)CDI_IOW_I(CDI_CLOCK_ID, (CDI_DEV_CLKSYNC_BASE+0U))

/* int ioctl(int fd,
             int request == CLOCK_SYNC_GET_EVENTS,
             int *events);
*/
#define CLOCK_SYNC_GET_EVENTS                     (int)CDI_IOR_I(CDI_CLOCK_ID, (CDI_DEV_CLKSYNC_BASE+1U))

/* int ioctl(int fd,
             int request == CLOCK_SYNC_GET_VALUE,
             ClockValue *value);
*/
#define CLOCK_SYNC_GET_VALUE                      (int)CDI_IOR_T(CDI_CLOCK_ID, (CDI_DEV_CLKSYNC_BASE+2U), ClockValue)

/* int ioctl(int fd,
             int request == CLOCK_SYNC_SET_EVENT_VALUE,
             ClockValue *value);
*/
#define CLOCK_SYNC_SET_EVENT_VALUE                (int)CDI_IOW_T(CDI_CLOCK_ID, (CDI_DEV_CLKSYNC_BASE+3U), ClockValue)

/* int ioctl(int fd,
             int request == CLOCK_SYNC_SET_SOURCE,
             DeviceName *device);
*/
#define CLOCK_SYNC_SET_SOURCE                     (int)CDI_IOW_T(CDI_CLOCK_ID, (CDI_DEV_CLKSYNC_BASE+4U), DeviceName)

/* int ioctl(int fd,
             int request == CLOCK_SYNC_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define CLOCK_SYNC_GET_CAPS_EX_VERSIONS           (int)CDI_IOR_T(CDI_CLOCK_ID, (CDI_DEV_CLKSYNC_BASE+5U), uint32_t)

/* int ioctl(int fd,
             int request == CLOCK_SYNC_GET_CAPS_EX,
             ClockSyncCapsEx *caps);
*/
#define CLOCK_SYNC_GET_CAPS_EX                    (int)CDI_IORW_T(CDI_CLOCK_ID, (CDI_DEV_CLKSYNC_BASE+6U), ClockSyncCapsEx)

/* int ioctl(int fd,
             int request == CLOCK_SYNC_CONFIGURE_PCR_MODE,
             ClockSyncConfigurePCRMode *arg);
*/
#define CLOCK_SYNC_CONFIGURE_PCR_MODE             (int)CDI_IOW_T(CDI_CLOCK_ID, (CDI_DEV_CLKSYNC_BASE+7U), ClockSyncConfigurePCRMode)

/* int ioctl(int fd,
             int request == CLOCK_SYNC_REPRIMING_MODE_CONTROL,
             int reprimingMode);
*/
#define CLOCK_SYNC_REPRIMING_MODE_CONTROL         (int)CDI_IOW_I(CDI_CLOCK_ID, (CDI_DEV_CLKSYNC_BASE+8U))

/* int ioctl(int fd,
             int request == CLOCK_SYNC_FEEDBACK_CONTROL,
             int feedbackMode);
*/
#define CLOCK_SYNC_FEEDBACK_CONTROL               (int)CDI_IOW_I(CDI_CLOCK_ID, (CDI_DEV_CLKSYNC_BASE+9U))

/* int ioctl(int fd,
             int request == CLOCK_SYNC_RESET);
*/
#define CLOCK_SYNC_RESET                          (int)CDI_IO(CDI_CLOCK_ID, (CDI_DEV_CLKSYNC_BASE+10U))

/* int ioctl(int fd,
             int request == CLOCK_SYNC_DECODER_LOCK_CONTROL,
             int lockMode);
*/
#define CLOCK_SYNC_DECODER_LOCK_CONTROL           (int)CDI_IOW_I(CDI_CLOCK_ID, (CDI_DEV_CLKSYNC_BASE+11U))

/* int ioctl(int fd,
             int request == CLOCK_SYNC_SET_NRT_TRANSCODE_MODE);
*/
#define CLOCK_SYNC_SET_NRT_TRANSCODE_MODE         (int)CDI_IO(CDI_CLOCK_ID, (CDI_DEV_CLKSYNC_BASE+12U))

#endif
/* End of File. */
