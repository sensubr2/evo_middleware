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
CDI header file for the rf4ce control device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_RF4CECONTROL_H__
#define __NDS_CDI_RF4CECONTROL_H__

/* Include the platform-specific IOCTL macros. */
#include <cdi_stdint.h>
#include <common_ioctl.h>
#include <rf4cecommon.h>

/* Definitions and types. */
/* Capabilities Versions definitions. */
#define RF4CE_CTRL_CAP_V0    (0x00000001U)
#define RF4CE_CTRL_CAP_V1    (0x00000002U)

/* Event Definitions definitions. */
#define RF4CE_CTRL_EVENT_PAIRING_DEVICE_PAIRED             (0x00000001U)
#define RF4CE_CTRL_EVENT_PAIRING_DEVICE_NOT_FOUND          (0x00000002U)
#define RF4CE_CTRL_EVENT_PAIRING_MULTIPLE_DEVICES_FOUND    (0x00000004U)
#define RF4CE_CTRL_EVENT_PAIRING_DUPLICATE_PAIR_FOUND      (0x00000008U)
#define RF4CE_CTRL_EVENT_UNPAIRING_DEVICE_UNPAIRED         (0x00000010U)
#define RF4CE_CTRL_EVENT_MSO_DEVICE_PAIRED                 (0x00000020U)

/* RF4CECtrlRemoteInputDevice structure */

/* Obsolete:
   The following definition for RF4CECtrlRemoteInputDevice is obsolete
   as of CDI [version 2] Issue 16
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct RF4CECtrlRemoteInputDevice_cdi
{
    uint16_t          profileId;
    RF4CEIEEEAddress  address;
} RF4CECtrlRemoteInputDevice;

/* Max Number of Profiles Supported definitions. */
#define RF4CE_CTRL_MAX_PROFILES    (10U)

/* RF4CE Node Capabilities definitions. */
#define RF4CE_CTRL_NODE_CAPS_TYPE_TARGET                  (0x01U)
#define RF4CE_CTRL_NODE_CAPS_PWR_SOURCE_AC                (0x02U)
#define RF4CE_CTRL_NODE_CAPS_SECURITY_CAPABLE             (0x04U)
#define RF4CE_CTRL_NODE_CAPS_CHANNEL_NORMALIZE_CAPABLE    (0x08U)

/* Diagnostics definitions. */
#define RF4CE_CTRL_CONSTANT_DIAGNOSTICS_AGILITY         (0x00000001U)
#define RF4CE_CTRL_CONSTANT_DIAGNOSTICS_LINK_QUALITY    (0x00000002U)
#define RF4CE_CTRL_CONSTANT_DIAGNOSTICS_TX_POWER        (0x00000004U)

/* RF4CECtrlCapsEx structure */
typedef struct RF4CECtrlCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} RF4CECtrlCapsEx;

/* RF4CECtrlCapsV0 structure */

/* Obsolete:
   The following definition for RF4CECtrlCapsV0 is obsolete
   as of CDI [version 2] Issue 16
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct RF4CECtrlCapsV0_cdi
{
    uint32_t  features;
    uint32_t  numSupportedProfiles;
    uint32_t  pairingTableEntriesMax;
} RF4CECtrlCapsV0;

/* RF4CE Control Feature definitions. */
#define RF4CE_CTRL_FEATURE_DIAGNOSTICS    (0x00000001U)

/* RF4CECtrlCapsV1 structure */
typedef struct RF4CECtrlCapsV1_cdi
{
    uint32_t  features;
    uint32_t  numSupportedProfiles;
    uint32_t  pairingTableEntriesMax;
    uint8_t   nodeCapabilities;
} RF4CECtrlCapsV1;

/* RF4CECtrlNetworkInfo structure */
typedef struct RF4CECtrlNetworkInfo_cdi
{
    RF4CEIEEEAddress  address;
    uint16_t          shortAddress;
    uint16_t          panID;
} RF4CECtrlNetworkInfo;

/* RF4CECtrlPairDevice structure */
typedef struct RF4CECtrlPairDevice_cdi
{
    uint16_t  profileId;
    uint32_t  pairingTimeout;
} RF4CECtrlPairDevice;

/* RF4CECtrlPairedDeviceInfo structure */

/* Obsolete:
   The following definition for RF4CECtrlPairedDeviceInfo is obsolete
   as of CDI [version 2] Issue 16
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct RF4CECtrlPairedDeviceInfo_cdi
{
    RF4CECtrlRemoteInputDevice  device;
    uint16_t                    shortAddress;
    uint16_t                    panID;
} RF4CECtrlPairedDeviceInfo;

/* RF4CECtrlPairedDeviceInfoEx structure */
typedef struct RF4CECtrlPairedDeviceInfoEx_cdi
{
    RF4CEIEEEAddress  address;
    uint16_t          numSupportedProfiles;
    uint16_t          profileIds[RF4CE_CTRL_MAX_PROFILES];
    uint16_t          sourceNetworkAddress;
    uint16_t          destinationNetworkAddress;
    uint16_t          panID;
    int32_t           logicalChannel;
    uint8_t           nodeCapabilities;
    uint32_t          frameCounter;
    uint8_t           linkKey[16];
} RF4CECtrlPairedDeviceInfoEx;

/* RF4CECtrlDiagnosticsCaps structure */
typedef struct RF4CECtrlDiagnosticsCaps_cdi
{
    uint32_t  constant;
    uint32_t  managed;
} RF4CECtrlDiagnosticsCaps;

/* RF4CECtrlDiagnostic structure */
typedef struct RF4CECtrlDiagnostic_cdi
{
    uint32_t  constant;
    uint32_t  managed;
} RF4CECtrlDiagnostic;

/* RF4CECtrlLinkQuality structure */
typedef struct RF4CECtrlLinkQuality_cdi
{
    RF4CEIEEEAddress  address;
    uint8_t           linkQuality;
} RF4CECtrlLinkQuality;

/* RF4CECtrlTxPower structure */
typedef struct RF4CECtrlTxPower_cdi
{
    int8_t  power;
    int8_t  powerMax;
    int8_t  powerMin;
} RF4CECtrlTxPower;

/* RF4CECtrlAgility structure */
typedef struct RF4CECtrlAgility_cdi
{
    uint8_t  agilityThreshold;
    uint8_t  transmitFailures;
    uint8_t  bkChan1;
    uint8_t  transmitFailureBkChan1;
    uint8_t  bkChan2;
    uint8_t  transmitFailureBkChan2;
} RF4CECtrlAgility;

/* RF4CECtrlGetDiagnostic structure */
typedef struct RF4CECtrlGetDiagnostic_cdi
{
    RF4CECtrlDiagnostic  diagnostic;
    union
    {
        RF4CECtrlAgility      agility;
        RF4CECtrlLinkQuality  linkQuality;
        RF4CECtrlTxPower      txPower;
        uint8_t               reserved[64];
    } u;
} RF4CECtrlGetDiagnostic;

/* Pairing Flag definitions. */
#define RF4CE_CTRL_PAIRING_FLAG_TEMPORARY    (0x00000001U)

/* RF4CECtrlPairedDeviceInfoEx2 structure */
typedef struct RF4CECtrlPairedDeviceInfoEx2_cdi
{
    int16_t           index;
    RF4CEIEEEAddress  address;
    uint16_t          numSupportedProfiles;
    uint16_t          profileIds[RF4CE_CTRL_MAX_PROFILES];
    uint16_t          sourceNetworkAddress;
    uint16_t          destinationNetworkAddress;
    uint16_t          panID;
    int32_t           logicalChannel;
    uint8_t           nodeCapabilities;
    uint32_t          flags;
    uint32_t          frameCounter;
    uint8_t           linkKey[16];
} RF4CECtrlPairedDeviceInfoEx2;

/* RF4CECtrlValidationResult structure */
typedef struct RF4CECtrlValidationResult_cdi
{
    RF4CEIEEEAddress  *device;
    uint8_t           result;
} RF4CECtrlValidationResult;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == RF4CE_CTRL_SUBSCRIBE_EVENTS,
             int eventMask);
*/
#define RF4CE_CTRL_SUBSCRIBE_EVENTS                        (int)CDI_IOW_I(CDI_RF4CE_ID, (CDI_DEV_RF4CE_CTRL_BASE+0U))

/* int ioctl(int fd,
             int request == RF4CE_CTRL_GET_EVENTS,
             uint32_t *events);
*/
#define RF4CE_CTRL_GET_EVENTS                              (int)CDI_IOR_T(CDI_RF4CE_ID, (CDI_DEV_RF4CE_CTRL_BASE+1U), uint32_t)

/* int ioctl(int fd,
             int request == RF4CE_CTRL_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define RF4CE_CTRL_GET_CAPS_EX_VERSIONS                    (int)CDI_IOR_T(CDI_RF4CE_ID, (CDI_DEV_RF4CE_CTRL_BASE+2U), uint32_t)

/* int ioctl(int fd,
             int request == RF4CE_CTRL_GET_CAPS_EX,
             RF4CECtrlCapsEx *arg);
*/
#define RF4CE_CTRL_GET_CAPS_EX                             (int)CDI_IORW_T(CDI_RF4CE_ID, (CDI_DEV_RF4CE_CTRL_BASE+3U), RF4CECtrlCapsEx)

/* int ioctl(int fd,
             int request == RF4CE_CTRL_GET_SUPPORTED_PROFILES,
             uint16_t *profiles);
*/
#define RF4CE_CTRL_GET_SUPPORTED_PROFILES                  (int)CDI_IOR_T(CDI_RF4CE_ID, (CDI_DEV_RF4CE_CTRL_BASE+4U), uint16_t)

/* int ioctl(int fd,
             int request == RF4CE_CTRL_RESET,
             int factoryReset);
*/
#define RF4CE_CTRL_RESET                                   (int)CDI_IOW_I(CDI_RF4CE_ID, (CDI_DEV_RF4CE_CTRL_BASE+5U))

/* int ioctl(int fd,
             int request == RF4CE_CTRL_GET_NETWORK_INFO,
             RF4CECtrlNetworkInfo *networkInfo);
*/
#define RF4CE_CTRL_GET_NETWORK_INFO                        (int)CDI_IOR_T(CDI_RF4CE_ID, (CDI_DEV_RF4CE_CTRL_BASE+6U), RF4CECtrlNetworkInfo)

/* int ioctl(int fd,
             int request == RF4CE_CTRL_PAIR_DEVICE,
             RF4CECtrlPairDevice *pairingRequest);
*/
#define RF4CE_CTRL_PAIR_DEVICE                             (int)CDI_IOW_T(CDI_RF4CE_ID, (CDI_DEV_RF4CE_CTRL_BASE+7U), RF4CECtrlPairDevice)

/* int ioctl(int fd,
             int request == RF4CE_CTRL_GET_NUM_PAIRED_DEVICES,
             uint32_t *numPairedDevices);
*/
#define RF4CE_CTRL_GET_NUM_PAIRED_DEVICES                  (int)CDI_IOR_T(CDI_RF4CE_ID, (CDI_DEV_RF4CE_CTRL_BASE+8U), uint32_t)

/* int ioctl(int fd,
             int request == RF4CE_CTRL_GET_PAIRING_TABLE,
             RF4CECtrlPairedDeviceInfo *deviceInfo);
*/

/* Obsolete:
   The following definition for ioctl RF4CE_CTRL_GET_PAIRING_TABLE
   is obsolete as of CDI [version 2] Issue 16
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define RF4CE_CTRL_GET_PAIRING_TABLE                       (int)CDI_IOR_T(CDI_RF4CE_ID, (CDI_DEV_RF4CE_CTRL_BASE+9U), RF4CECtrlPairedDeviceInfo)

/* int ioctl(int fd,
             int request == RF4CE_CTRL_UNPAIR_DEVICE,
             RF4CECtrlRemoteInputDevice *device);
*/

/* Obsolete:
   The following definition for ioctl RF4CE_CTRL_UNPAIR_DEVICE
   is obsolete as of CDI [version 2] Issue 16
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define RF4CE_CTRL_UNPAIR_DEVICE                           (int)CDI_IOW_T(CDI_RF4CE_ID, (CDI_DEV_RF4CE_CTRL_BASE+10U), RF4CECtrlRemoteInputDevice)

/* int ioctl(int fd,
             int request == RF4CE_CTRL_RESTRICT_PAIRING_TABLE_MAX_SIZE,
             uint32_t *numEntriesMax);
*/
#define RF4CE_CTRL_RESTRICT_PAIRING_TABLE_MAX_SIZE         (int)CDI_IOW_T(CDI_RF4CE_ID, (CDI_DEV_RF4CE_CTRL_BASE+11U), uint32_t)

/* int ioctl(int fd,
             int request == RF4CE_CTRL_GET_PAIRING_TABLE_MAX_SIZE,
             uint32_t *numEntriesMax);
*/
#define RF4CE_CTRL_GET_PAIRING_TABLE_MAX_SIZE              (int)CDI_IOR_T(CDI_RF4CE_ID, (CDI_DEV_RF4CE_CTRL_BASE+12U), uint32_t)

/* int ioctl(int fd,
             int request == RF4CE_CTRL_GET_PAIRING_TABLE_EX,
             RF4CECtrlPairedDeviceInfoEx *deviceInfo);
*/
#define RF4CE_CTRL_GET_PAIRING_TABLE_EX                    (int)CDI_IOR_T(CDI_RF4CE_ID, (CDI_DEV_RF4CE_CTRL_BASE+13U), RF4CECtrlPairedDeviceInfoEx)

/* int ioctl(int fd,
             int request == RF4CE_CTRL_UNPAIR_DEVICE_EX,
             RF4CEIEEEAddress *address);
*/
#define RF4CE_CTRL_UNPAIR_DEVICE_EX                        (int)CDI_IOW_T(CDI_RF4CE_ID, (CDI_DEV_RF4CE_CTRL_BASE+14U), RF4CEIEEEAddress)

/* int ioctl(int fd,
             int request == RF4CE_CTRL_GET_DIAGNOSTICS_CAPS,
             RF4CECtrlDiagnosticsCaps *caps);
*/
#define RF4CE_CTRL_GET_DIAGNOSTICS_CAPS                    (int)CDI_IOR_T(CDI_RF4CE_ID, (CDI_DEV_RF4CE_CTRL_BASE+15U), RF4CECtrlDiagnosticsCaps)

/* int ioctl(int fd,
             int request == RF4CE_CTRL_GET_DIAGNOSTIC,
             RF4CECtrlGetDiagnostic *diagnostic);
*/
#define RF4CE_CTRL_GET_DIAGNOSTIC                          (int)CDI_IORW_T(CDI_RF4CE_ID, (CDI_DEV_RF4CE_CTRL_BASE+16U), RF4CECtrlGetDiagnostic)

/* int ioctl(int fd,
             int request == RF4CE_CTRL_GET_PAIRING_TABLE_EX2,
             RF4CECtrlPairedDeviceInfoEx2 *deviceInfo);
*/
#define RF4CE_CTRL_GET_PAIRING_TABLE_EX2                   (int)CDI_IORW_T(CDI_RF4CE_ID, (CDI_DEV_RF4CE_CTRL_BASE+17U), RF4CECtrlPairedDeviceInfoEx2)

/* int ioctl(int fd,
             int request == RF4CE_CTRL_VALIDATION_RESULT,
             RF4CECtrlValidationResult *arg);
*/
#define RF4CE_CTRL_VALIDATION_RESULT                       (int)CDI_IOW_T(CDI_RF4CE_ID, (CDI_DEV_RF4CE_CTRL_BASE+18U), RF4CECtrlValidationResult)

#endif
/* End of File. */
