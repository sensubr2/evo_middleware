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
CDI header file for the power device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_POWER_H__
#define __NDS_CDI_POWER_H__

/* THIS DEVICE HAS BEEN OBSOLETED, as of CDI [version 2] Issue 14

 All definitions within this file are obsolete.
*/

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <cdi_stdint.h>

/* Definitions and types. */
/* Power StandbyLevel definitions. */

/* Obsolete:
   The following definitions for Power StandbyLevel (POWER_STANDBY_LEVEL_*)
   are obsolete as of CDI [version 2] Issue 14
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define POWER_STANDBY_LEVEL_PASSIVE    (0x00000001U)

/* Power Capability Verisons definitions. */

/* Obsolete:
   The following definitions for Power Capability Verisons (POWER_CAP_V*)
   are obsolete as of CDI [version 2] Issue 14
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define POWER_CAP_V0    (0x00000001U)
#define POWER_CAP_V1    (0x00000002U)

/* Wake Up Causes definitions. */

/* Obsolete:
   The following definitions for Wake Up Causes (POWER_WAKE_UP_CAUSE_*)
   are obsolete as of CDI [version 2] Issue 14
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define POWER_WAKE_UP_CAUSE_POWER_ON      (0x00000001U)
#define POWER_WAKE_UP_CAUSE_REMOTE        (0x00000002U)
#define POWER_WAKE_UP_CAUSE_FRONTPANEL    (0x00000004U)
#define POWER_WAKE_UP_CAUSE_ALARM         (0x00000008U)

/* Power Feature definitions. */

/* Obsolete:
   The following definitions for Power Feature (POWER_FEATURE_*)
   are obsolete as of CDI [version 2] Issue 14
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define POWER_FEATURE_WAKE_UP_ALARM    (0x00000001U)

/* PowerCapsEx structure */

/* Obsolete:
   The following definition for PowerCapsEx is obsolete
   as of CDI [version 2] Issue 14
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct PowerCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} PowerCapsEx;

/* PowerCapsV0 structure */

/* Obsolete:
   The following definition for PowerCapsV0 is obsolete
   as of CDI [version 2] Issue 6
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct PowerCapsV0_cdi
{
    uint8_t   standbyLevels;
    uint32_t  features;
    uint32_t  wakeupAlarmDurationMax;
} PowerCapsV0;

/* PowerCapsV1 structure */

/* Obsolete:
   The following definition for PowerCapsV1 is obsolete
   as of CDI [version 2] Issue 14
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct PowerCapsV1_cdi
{
    uint8_t   standbyLevels;
    uint32_t  wakeupCauses;
    uint32_t  features;
    uint32_t  wakeupAlarmDurationMax;
} PowerCapsV1;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == POWER_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/

/* Obsolete:
   The following definition for ioctl POWER_GET_CAPS_EX_VERSIONS
   is obsolete as of CDI [version 2] Issue 14
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define POWER_GET_CAPS_EX_VERSIONS          (int)CDI_IOR_T(CDI_ENVCNTRL_ID, (CDI_DEV_POWER_BASE+0U), uint32_t)

/* int ioctl(int fd,
             int request == POWER_GET_CAPS_EX,
             PowerCapsEx *caps);
*/

/* Obsolete:
   The following definition for ioctl POWER_GET_CAPS_EX
   is obsolete as of CDI [version 2] Issue 14
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define POWER_GET_CAPS_EX                   (int)CDI_IORW_T(CDI_ENVCNTRL_ID, (CDI_DEV_POWER_BASE+1U), PowerCapsEx)

/* int ioctl(int fd,
             int request == POWER_WAKE_UP_ALARM_CONTROL,
             int control);
*/

/* Obsolete:
   The following definition for ioctl POWER_WAKE_UP_ALARM_CONTROL
   is obsolete as of CDI [version 2] Issue 14
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define POWER_WAKE_UP_ALARM_CONTROL         (int)CDI_IOW_I(CDI_ENVCNTRL_ID, (CDI_DEV_POWER_BASE+2U))

/* int ioctl(int fd,
             int request == POWER_SET_WAKE_UP_ALARM,
             uint32_t *count);
*/

/* Obsolete:
   The following definition for ioctl POWER_SET_WAKE_UP_ALARM
   is obsolete as of CDI [version 2] Issue 14
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define POWER_SET_WAKE_UP_ALARM             (int)CDI_IOW_T(CDI_ENVCNTRL_ID, (CDI_DEV_POWER_BASE+3U), uint32_t)

/* int ioctl(int fd,
             int request == POWER_GET_WAKE_UP_ALARM,
             uint32_t *count);
*/

/* Obsolete:
   The following definition for ioctl POWER_GET_WAKE_UP_ALARM
   is obsolete as of CDI [version 2] Issue 6
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define POWER_GET_WAKE_UP_ALARM             (int)CDI_IOR_T(CDI_ENVCNTRL_ID, (CDI_DEV_POWER_BASE+4U), uint32_t)

/* int ioctl(int fd,
             int request == POWER_SET_STANDBY_MODE,
             int mode);
*/

/* Obsolete:
   The following definition for ioctl POWER_SET_STANDBY_MODE
   is obsolete as of CDI [version 2] Issue 14
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define POWER_SET_STANDBY_MODE              (int)CDI_IOW_I(CDI_ENVCNTRL_ID, (CDI_DEV_POWER_BASE+5U))

/* int ioctl(int fd,
             int request == POWER_GET_WAKE_UP_CAUSE,
             uint32_t *cause);
*/

/* Obsolete:
   The following definition for ioctl POWER_GET_WAKE_UP_CAUSE
   is obsolete as of CDI [version 2] Issue 14
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define POWER_GET_WAKE_UP_CAUSE             (int)CDI_IOR_T(CDI_ENVCNTRL_ID, (CDI_DEV_POWER_BASE+6U), uint32_t)

#endif
/* End of File. */
