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
CDI header file for the lnb device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_LNB_H__
#define __NDS_CDI_LNB_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <cdi_stdint.h>

/* Definitions and types. */
/* LNB Polarisation definitions. */

/* Obsolete:
   The following definitions for LNB Polarisation (LNB_POLARISATION_*)
   are obsolete as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define LNB_POLARISATION_HORIZONTAL    (0x01U)
#define LNB_POLARISATION_VERTICAL      (0x02U)
#define LNB_POLARISATION_LHCP          (0x04U)
#define LNB_POLARISATION_RHCP          (0x08U)
#define LNB_POLARISATION_NONE          (0x80U)

/* LNB Band definitions. */

/* Obsolete:
   The following definitions for LNB Band (LNB_BAND_*)
   are obsolete as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define LNB_BAND_LOW     (0x01U)
#define LNB_BAND_HIGH    (0x02U)
#define LNB_BAND_NONE    (0x80U)

/* LNB Voltage Definitions definitions. */
#define LNB_VOLTAGE_NONE    (0x01U)
#define LNB_VOLTAGE_18V     (0x02U)
#define LNB_VOLTAGE_19V     (0x04U)
#define LNB_VOLTAGE_13V     (0x08U)
#define LNB_VOLTAGE_14V     (0x10U)
#define LNB_VOLTAGE_12V     (0x20U)
#define LNB_VOLTAGE_5V      (0x40U)

/* LNB Tone Definitions definitions. */
#define LNB_TONE_NONE           (0x01U)
#define LNB_TONE_CONTINUOUS     (0x02U)
#define LNB_TONE_UNMODULATED    (0x04U)
#define LNB_TONE_MODULATED      (0x08U)

/* LNB Event Definitions definitions. */
#define LNB_EVENT_OVERCURRENT_OCCURRED    (0x00000001U)

/* Capabilities Versions definitions. */
#define LNB_CAP_V0    (0x00000001U)
#define LNB_CAP_V1    (0x00000002U)

/* LNBConfiguration structure */
typedef struct LNBConfiguration_cdi
{
    uint8_t  polarisation;
    uint8_t  band;
} LNBConfiguration;

/* Satellite Position definitions. */

/* Obsolete:
   The following definitions for Satellite Position (LNB_POSITION_*)
   are obsolete as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define LNB_POSITION_A    (0U)
#define LNB_POSITION_B    (1U)

/* LNBCapsEx structure */
typedef struct LNBCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} LNBCapsEx;

/* DiSEqC Version Definitions definitions. */

/* Obsolete:
   The following definitions for DiSEqC Version Definitions (LNB_DISEQC_VERSION_*)
   are obsolete as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define LNB_DISEQC_NONE              (0U)
#define LNB_DISEQC_VERSION_SIMPLE    (1U)
#define LNB_DISEQC_VERSION_1_0       (2U)
#define LNB_DISEQC_VERSION_1_2       (3U)
#define LNB_DISEQC_VERSION_2_0       (4U)
#define LNB_DISEQC_VERSION_2_1       (5U)
#define LNB_DISEQC_VERSION_2_3       (6U)
#define LNB_DISEQC_VERSION_3_0       (7U)

/* LNBCaps structure */

/* Obsolete:
   The following definition for LNBCaps is obsolete
   as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct LNBCaps_cdi
{
    uint8_t  diSEqC;
    uint8_t  polarisations;
    uint8_t  bands;
} LNBCaps;

typedef LNBCaps LNBCapsV0;

/* LNB Device Features definitions. */
#define LNB_FEATURE_OVERCURRENT    (0x00000001U)

/* DiSEqC Protocol Definitions definitions. */
#define LNB_DISEQC_PROTOCOL_NONE      (0U)
#define LNB_DISEQC_PROTOCOL_SIMPLE    (1U)
#define LNB_DISEQC_PROTOCOL_1_X       (2U)
#define LNB_DISEQC_PROTOCOL_2_X       (3U)

/* LNBCapsV1 structure */
typedef struct LNBCapsV1_cdi
{
    uint32_t  features;
    uint32_t  diseqc;
    uint32_t  voltages;
    uint32_t  tones;
} LNBCapsV1;

/* LNB Status Definitions definitions. */
#define LNB_STATUS_NORMAL         (0x00000000U)
#define LNB_STATUS_OVERCURRENT    (0x00000001U)


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == LNB_GET_CAPS,
             LNBCaps *caps);
*/

/* Obsolete:
   The following definition for ioctl LNB_GET_CAPS
   is obsolete as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define LNB_GET_CAPS                     (int)CDI_IOR_T(CDI_LNB_ID, (CDI_DEV_LNB_BASE+0U), LNBCaps)

/* int ioctl(int fd,
             int request == LNB_POWER_CONTROL,
             int control);
*/

/* Obsolete:
   The following definition for ioctl LNB_POWER_CONTROL
   is obsolete as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define LNB_POWER_CONTROL                (int)CDI_IOW_I(CDI_LNB_ID, (CDI_DEV_LNB_BASE+1U))

/* int ioctl(int fd,
             int request == LNB_CONFIGURE,
             LNBConfiguration *arg);
*/

/* Obsolete:
   The following definition for ioctl LNB_CONFIGURE
   is obsolete as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define LNB_CONFIGURE                    (int)CDI_IOW_T(CDI_LNB_ID, (CDI_DEV_LNB_BASE+2U), LNBConfiguration)

/* int ioctl(int fd,
             int request == LNB_SET_SAT_POSITION,
             int position);
*/

/* Obsolete:
   The following definition for ioctl LNB_SET_SAT_POSITION
   is obsolete as of CDI [version 2] Issue 8.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define LNB_SET_SAT_POSITION             (int)CDI_IOW_I(CDI_LNB_ID, (CDI_DEV_LNB_BASE+3U))

/* int ioctl(int fd,
             int request == LNB_SUBSCRIBE_EVENTS,
             int eventMask);
*/
#define LNB_SUBSCRIBE_EVENTS             (int)CDI_IOW_I(CDI_LNB_ID, (CDI_DEV_LNB_BASE+4U))

/* int ioctl(int fd,
             int request == LNB_GET_EVENTS,
             int *events);
*/
#define LNB_GET_EVENTS                   (int)CDI_IOR_I(CDI_LNB_ID, (CDI_DEV_LNB_BASE+5U))

/* int ioctl(int fd,
             int request == LNB_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define LNB_GET_CAPS_EX_VERSIONS         (int)CDI_IOR_T(CDI_LNB_ID, (CDI_DEV_LNB_BASE+6U), uint32_t)

/* int ioctl(int fd,
             int request == LNB_GET_CAPS_EX,
             LNBCapsEx *caps);
*/
#define LNB_GET_CAPS_EX                  (int)CDI_IORW_T(CDI_LNB_ID, (CDI_DEV_LNB_BASE+7U), LNBCapsEx)

/* int ioctl(int fd,
             int request == LNB_VOLTAGE_CONTROL,
             uint32_t *control);
*/
#define LNB_VOLTAGE_CONTROL              (int)CDI_IOW_T(CDI_LNB_ID, (CDI_DEV_LNB_BASE+8U), uint32_t)

/* int ioctl(int fd,
             int request == LNB_TONE_CONTROL,
             uint32_t *control);
*/
#define LNB_TONE_CONTROL                 (int)CDI_IOW_T(CDI_LNB_ID, (CDI_DEV_LNB_BASE+9U), uint32_t)

/* int ioctl(int fd,
             int request == LNB_GET_STATUS,
             uint32_t *status);
*/
#define LNB_GET_STATUS                   (int)CDI_IOR_T(CDI_LNB_ID, (CDI_DEV_LNB_BASE+10U), uint32_t)

#endif
/* End of File. */
