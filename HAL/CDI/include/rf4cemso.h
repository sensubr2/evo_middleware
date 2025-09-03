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
CDI header file for the rf4ce mso data device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_RF4CEMSO_H__
#define __NDS_CDI_RF4CEMSO_H__

/* Include the platform-specific IOCTL macros. */
#include <cdi_stdint.h>
#include <common_ioctl.h>
#include <rf4cecommon.h>

/* Definitions and types. */
/* Capabilities Version definitions. */
#define RF4CE_MSO_DATA_CAP_V0    (0x00000001U)

/* Event definitions. */
#define RF4CE_MSO_DATA_EVENT_DATA_READ     (0x00000001U)
#define RF4CE_MSO_DATA_EVENT_DATA_WRITE    (0x00000002U)

/* RIB Attribute definitions. */
#define RF4CE_MSO_DATA_RIB_ATTR_PERIPHERAL_IDS           (0x00000001U)
#define RF4CE_MSO_DATA_RIB_ATTR_RF_STATISTICS            (0x00000002U)
#define RF4CE_MSO_DATA_RIB_ATTR_VERSIONING               (0x00000004U)
#define RF4CE_MSO_DATA_RIB_ATTR_BATTERY_STATUS           (0x00000008U)
#define RF4CE_MSO_DATA_RIB_ATTR_SHORT_RF_RETRY_PERIOD    (0x00000010U)
#define RF4CE_MSO_DATA_RIB_ATTR_IF_RF_DATABASE           (0x00000020U)
#define RF4CE_MSO_DATA_RIB_ATTR_VALIDATION_CONFIG        (0x00000040U)
#define RF4CE_MSO_DATA_RIB_ATTR_GENERAL_PURPOSE          (0x00000080U)

/* RF4CEMSODataTransfer structure */
typedef struct RF4CEMSODataTransfer_cdi
{
    RF4CEIEEEAddress  address;
    uint8_t           attribute;
    uint8_t           index;
    uint8_t           *buffer;
    uint8_t           bufferSize;
} RF4CEMSODataTransfer;

/* RF4CEMSODataEvent structure */
typedef struct RF4CEMSODataEvent_cdi
{
    RF4CEIEEEAddress  address;
    uint32_t          events;
} RF4CEMSODataEvent;

/* RF4CEMSODataCapsEx structure */
typedef struct RF4CEMSODataCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} RF4CEMSODataCapsEx;

/* RF4CEMSODataCapsV0 structure */
typedef struct RF4CEMSODataCapsV0_cdi
{
    uint32_t  features;
    uint32_t  ribReadable;
    uint32_t  ribWritable;
} RF4CEMSODataCapsV0;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == RF4CE_MSO_DATA_SUBSCRIBE_EVENTS,
             int eventMask);
*/
#define RF4CE_MSO_DATA_SUBSCRIBE_EVENTS             (int)CDI_IOW_I(CDI_RF4CE_ID, (CDI_DEV_RF4CE_MSO_DATA_BASE+0U))

/* int ioctl(int fd,
             int request == RF4CE_MSO_DATA_GET_EVENTS,
             RF4CEMSODataEvent *events);
*/
#define RF4CE_MSO_DATA_GET_EVENTS                   (int)CDI_IORW_T(CDI_RF4CE_ID, (CDI_DEV_RF4CE_MSO_DATA_BASE+1U), RF4CEMSODataEvent)

/* int ioctl(int fd,
             int request == RF4CE_MSO_DATA_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define RF4CE_MSO_DATA_GET_CAPS_EX_VERSIONS         (int)CDI_IOR_T(CDI_RF4CE_ID, (CDI_DEV_RF4CE_MSO_DATA_BASE+2U), uint32_t)

/* int ioctl(int fd,
             int request == RF4CE_MSO_DATA_GET_CAPS_EX,
             RF4CEMSODataCapsEx *arg);
*/
#define RF4CE_MSO_DATA_GET_CAPS_EX                  (int)CDI_IORW_T(CDI_RF4CE_ID, (CDI_DEV_RF4CE_MSO_DATA_BASE+3U), RF4CEMSODataCapsEx)

/* int ioctl(int fd,
             int request == RF4CE_MSO_DATA_READ,
             RF4CEMSODataTransfer *data);
*/
#define RF4CE_MSO_DATA_READ                         (int)CDI_IORW_T(CDI_RF4CE_ID, (CDI_DEV_RF4CE_MSO_DATA_BASE+4U), RF4CEMSODataTransfer)

/* int ioctl(int fd,
             int request == RF4CE_MSO_DATA_WRITE,
             RF4CEMSODataTransfer *data);
*/
#define RF4CE_MSO_DATA_WRITE                        (int)CDI_IOW_T(CDI_RF4CE_ID, (CDI_DEV_RF4CE_MSO_DATA_BASE+5U), RF4CEMSODataTransfer)

#endif
/* End of File. */
