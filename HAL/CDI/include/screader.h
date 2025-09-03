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
CDI header file for the smartcard reader device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_SCREADER_H__
#define __NDS_CDI_SCREADER_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <cdi_stdint.h>

/* Definitions and types. */
/* Smartcard Reader Device Configuration definitions. */
#define SCREADER_CONFIG_GENERIC_ISO_7816    (0x00000001U)
#define SCREADER_CONFIG_B_ZERO_PRIME        (0x00000002U)
#define SCREADER_CONFIG_EMV_2000            (0x00000004U)

/* Event Definitions definitions. */
#define SCREADER_EVENT_CARD_INSERTED    (0x00000001U)
#define SCREADER_EVENT_CARD_REMOVED     (0x00000002U)

/* SCREADER_ATR_SIZE definitions. */
#define SCREADER_ATR_SIZE    (33U)

/* SCReaderReset structure */
typedef struct SCReaderReset_cdi
{
    uint8_t  atrBytes[SCREADER_ATR_SIZE];
} SCReaderReset;

/* Screader capability version definitions. */
#define SCREADER_CAP_V0    (0x00000001U)
#define SCREADER_CAP_V1    (0x00000002U)
#define SCREADER_CAP_V2    (0x00000004U)

/* SCREADER_VCC_LEVEL_ definitions. */
#define SCREADER_VCC_LEVEL_5V    (0x01U)
#define SCREADER_VCC_LEVEL_3V    (0x02U)

/* Protocol definitions. */
#define SCREADER_PROTOCOL_T0     (0x00000001U)
#define SCREADER_PROTOCOL_T1     (0x00000002U)
#define SCREADER_PROTOCOL_T2     (0x00000004U)
#define SCREADER_PROTOCOL_T3     (0x00000008U)
#define SCREADER_PROTOCOL_T4     (0x00000010U)
#define SCREADER_PROTOCOL_T5     (0x00000020U)
#define SCREADER_PROTOCOL_T6     (0x00000040U)
#define SCREADER_PROTOCOL_T7     (0x00000080U)
#define SCREADER_PROTOCOL_T8     (0x00000100U)
#define SCREADER_PROTOCOL_T9     (0x00000200U)
#define SCREADER_PROTOCOL_T10    (0x00000400U)
#define SCREADER_PROTOCOL_T11    (0x00000800U)
#define SCREADER_PROTOCOL_T12    (0x00001000U)
#define SCREADER_PROTOCOL_T13    (0x00002000U)
#define SCREADER_PROTOCOL_T14    (0x00004000U)
#define SCREADER_PROTOCOL_T15    (0x00008000U)

/* ClockRateConversionFactor definitions. */

/* Obsolete:
   The following definitions for ClockRateConversionFactor (SCREADER_CLOCK_RATE_F*)
   are obsolete as of CDI [version 2] Issue 17.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define SCREADER_CLOCK_RATE_F372_4    (0x00000001U)
#define SCREADER_CLOCK_RATE_F372_5    (0x00000002U)
#define SCREADER_CLOCK_RATE_F512      (0x00000004U)
#define SCREADER_CLOCK_RATE_F558      (0x00000008U)
#define SCREADER_CLOCK_RATE_F744      (0x00000010U)
#define SCREADER_CLOCK_RATE_F768      (0x00000020U)
#define SCREADER_CLOCK_RATE_F1024     (0x00000040U)
#define SCREADER_CLOCK_RATE_F1116     (0x00000080U)
#define SCREADER_CLOCK_RATE_F1488     (0x00000100U)
#define SCREADER_CLOCK_RATE_F1536     (0x00000200U)
#define SCREADER_CLOCK_RATE_F1860     (0x00000400U)
#define SCREADER_CLOCK_RATE_F2048     (0x00000800U)

/* BaudRateAdjustmentFactor definitions. */

/* Obsolete:
   The following definitions for BaudRateAdjustmentFactor (SCREADER_BAUD_RATE_*)
   are obsolete as of CDI [version 2] Issue 17.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define SCREADER_BAUD_RATE_D1     (0x00000001U)
#define SCREADER_BAUD_RATE_D2     (0x00000002U)
#define SCREADER_BAUD_RATE_D4     (0x00000004U)
#define SCREADER_BAUD_RATE_D8     (0x00000008U)
#define SCREADER_BAUD_RATE_D12    (0x00000010U)
#define SCREADER_BAUD_RATE_D16    (0x00000020U)
#define SCREADER_BAUD_RATE_D20    (0x00000040U)
#define SCREADER_BAUD_RATE_D32    (0x00000080U)

/* Convention definitions. */
#define SCREADER_CONVENTION_DIRECT      (0x00000001U)
#define SCREADER_CONVENTION_INDIRECT    (0x00000002U)

/* SCReaderUARTParams structure */
typedef struct SCReaderUARTParams_cdi
{
    uint8_t  cardClock;
    uint8_t  cardBaudRate;
    uint8_t  nakRetries;
    uint8_t  parityRetries;
    uint8_t  workWaitTime;
    uint8_t  guardTime;
    uint8_t  convention;
} SCReaderUARTParams;

/* SCREADER_PPS_SIZE definitions. */
#define SCREADER_PPS_SIZE    (6U)

/* SCReaderPPS structure */
typedef struct SCReaderPPS_cdi
{
    uint8_t  request[SCREADER_PPS_SIZE];
    uint8_t  response[SCREADER_PPS_SIZE];
} SCReaderPPS;

/* SCReaderTransfer structure */

/* Obsolete:
   The following definition for SCReaderTransfer is obsolete
   as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct SCReaderTransfer_cdi
{
    uint32_t  type;
    uint32_t  commandLength;
    uint8_t   *command;
    uint32_t  responseLength;
    uint8_t   *response;
    uint32_t  timeout;
} SCReaderTransfer;

/* Smartcard Reader Feature Definitions definitions. */
#define SCREADER_FEATURE_CONTROL_UART_PARAMS    (0x00000001U)

/* SCReaderCapsEx structure */
typedef struct SCReaderCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} SCReaderCapsEx;

/* SCReaderCaps structure */

/* Obsolete:
   The following definition for SCReaderCaps is obsolete
   as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct SCReaderCaps_cdi
{
    uint32_t  configurations;
    uint32_t  protocols;
    uint32_t  clockRateConversionFactors;
    uint32_t  baudRateAdjustmentFactors;
} SCReaderCaps;

typedef SCReaderCaps SCReaderCapsV0;

/* SCReaderCapsV1 structure */

/* Obsolete:
   The following definition for SCReaderCapsV1 is obsolete
   as of CDI [version 2] Issue 17.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct SCReaderCapsV1_cdi
{
    uint32_t  configurations;
    uint32_t  protocols;
    uint32_t  clockRateConversionFactors;
    uint32_t  baudRateAdjustmentFactors;
    uint8_t   vccLevels;
} SCReaderCapsV1;

/* SCReaderCapsV2 structure */
typedef struct SCReaderCapsV2_cdi
{
    uint32_t  features;
    uint32_t  configurations;
    uint32_t  protocols;
    uint32_t  TA1Combinations[8];
    uint8_t   vccLevels;
} SCReaderCapsV2;

/* Transfer Type definitions. */
#define SCREADER_TRANSFER_APDU     (0U)
#define SCREADER_TRANSFER_BLOCK    (1U)

/* Operation Type definitions. */
#define SCREADER_OP_READ     (0x1U)
#define SCREADER_OP_WRITE    (0x2U)

/* SCReaderTransferEx structure */
typedef struct SCReaderTransferEx_cdi
{
    uint32_t  type;
    uint8_t   opType;
    uint32_t  commandLength;
    uint8_t   *command;
    uint32_t  responseLength;
    uint8_t   *response;
    uint32_t  timeout;
} SCReaderTransferEx;

/* SCReaderProtoParams structure */
typedef struct SCReaderProtoParams_cdi
{
    uint32_t            protocol;
    SCReaderUARTParams  params;
} SCReaderProtoParams;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == SCREADER_SUBSCRIBE_EVENTS,
             int eventMask);
*/
#define SCREADER_SUBSCRIBE_EVENTS             (int)CDI_IOW_I(CDI_SCREADER_ID, (CDI_DEV_SCREAD_BASE+0U))

/* int ioctl(int fd,
             int request == SCREADER_GET_EVENTS,
             int *events);
*/

/* Obsolete:
   The following definition for ioctl SCREADER_GET_EVENTS
   is obsolete as of CDI [version 2] Issue 17.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define SCREADER_GET_EVENTS                   (int)CDI_IOR_I(CDI_SCREADER_ID, (CDI_DEV_SCREAD_BASE+1U))

/* int ioctl(int fd,
             int request == SCREADER_GET_CAPS,
             SCReaderCaps *caps);
*/

/* Obsolete:
   The following definition for ioctl SCREADER_GET_CAPS
   is obsolete as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define SCREADER_GET_CAPS                     (int)CDI_IOR_T(CDI_SCREADER_ID, (CDI_DEV_SCREAD_BASE+2U), SCReaderCaps)

/* int ioctl(int fd,
             int request == SCREADER_CONFIGURE,
             uint32_t *scReaderConfiguration);
*/
#define SCREADER_CONFIGURE                    (int)CDI_IOW_T(CDI_SCREADER_ID, (CDI_DEV_SCREAD_BASE+3U), uint32_t)

/* int ioctl(int fd,
             int request == SCREADER_CHECK_CARD_PRESENCE,
             int *presence);
*/
#define SCREADER_CHECK_CARD_PRESENCE          (int)CDI_IOR_I(CDI_SCREADER_ID, (CDI_DEV_SCREAD_BASE+4U))

/* int ioctl(int fd,
             int request == SCREADER_RESET,
             SCReaderReset *atr);
*/
#define SCREADER_RESET                        (int)CDI_IOR_T(CDI_SCREADER_ID, (CDI_DEV_SCREAD_BASE+5U), SCReaderReset)

/* int ioctl(int fd,
             int request == SCREADER_POWER_OFF);
*/
#define SCREADER_POWER_OFF                    (int)CDI_IO(CDI_SCREADER_ID, (CDI_DEV_SCREAD_BASE+6U))

/* int ioctl(int fd,
             int request == SCREADER_PPS,
             SCReaderPPS *arg);
*/
#define SCREADER_PPS                          (int)CDI_IORW_T(CDI_SCREADER_ID, (CDI_DEV_SCREAD_BASE+7U), SCReaderPPS)

/* int ioctl(int fd,
             int request == SCREADER_TRANSFER,
             SCReaderTransfer *arg);
*/

/* Obsolete:
   The following definition for ioctl SCREADER_TRANSFER
   is obsolete as of CDI [version 2] Issue 5.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define SCREADER_TRANSFER                     (int)CDI_IORW_T(CDI_SCREADER_ID, (CDI_DEV_SCREAD_BASE+8U), SCReaderTransfer)

/* int ioctl(int fd,
             int request == SCREADER_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define SCREADER_GET_CAPS_EX_VERSIONS         (int)CDI_IOR_T(CDI_SCREADER_ID, (CDI_DEV_SCREAD_BASE+9U), uint32_t)

/* int ioctl(int fd,
             int request == SCREADER_GET_CAPS_EX,
             SCReaderCapsEx *arg);
*/
#define SCREADER_GET_CAPS_EX                  (int)CDI_IORW_T(CDI_SCREADER_ID, (CDI_DEV_SCREAD_BASE+10U), SCReaderCapsEx)

/* int ioctl(int fd,
             int request == SCREADER_SET_VCC_LEVEL,
             int arg);
*/
#define SCREADER_SET_VCC_LEVEL                (int)CDI_IOW_I(CDI_SCREADER_ID, (CDI_DEV_SCREAD_BASE+11U))

/* int ioctl(int fd,
             int request == SCREADER_WARM_RESET,
             SCReaderReset *atr);
*/
#define SCREADER_WARM_RESET                   (int)CDI_IOR_T(CDI_SCREADER_ID, (CDI_DEV_SCREAD_BASE+12U), SCReaderReset)

/* int ioctl(int fd,
             int request == SCREADER_TRANSFER_EX,
             SCReaderTransferEx *arg);
*/
#define SCREADER_TRANSFER_EX                  (int)CDI_IORW_T(CDI_SCREADER_ID, (CDI_DEV_SCREAD_BASE+13U), SCReaderTransferEx)

/* int ioctl(int fd,
             int request == SCREADER_GET_NEXT_EVENT,
             uint32_t *event);
*/
#define SCREADER_GET_NEXT_EVENT               (int)CDI_IOR_T(CDI_SCREADER_ID, (CDI_DEV_SCREAD_BASE+14U), uint32_t)

/* int ioctl(int fd,
             int request == SCREADER_GET_UART_CONFIG,
             SCReaderProtoParams *arg);
*/
#define SCREADER_GET_UART_CONFIG              (int)CDI_IOR_T(CDI_SCREADER_ID, (CDI_DEV_SCREAD_BASE+15U), SCReaderProtoParams)

/* int ioctl(int fd,
             int request == SCREADER_SET_UART_CONFIG,
             SCReaderUARTParams *arg);
*/
#define SCREADER_SET_UART_CONFIG              (int)CDI_IOW_T(CDI_SCREADER_ID, (CDI_DEV_SCREAD_BASE+16U), SCReaderUARTParams)

#endif
/* End of File. */
