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
CDI Issue 10
*/

/*
CDI header file for the smartcard reader device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_VGSCREADER_H__
#define __NDS_CDI_VGSCREADER_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <vg_ioctl.h>
#include <cdi_stdint.h>

/* Definitions and types. */
/* SCReader Configuration Definitions definitions. */
#define SCREADER_CONFIG_NDS_VIDEOGUARD    (0x00000010U)

/* SCReader Event Definitions definitions. */
#define SCREADER_EVENT_CARD_ERROR    (0x00000010U)

/* Convention Type Definition definitions. */
#define SCREADER_VIDEOGUARD_CONVENTION_INVERSE    (0U)
#define SCREADER_VIDEOGUARD_CONVENTION_DIRECT     (1U)

/* SCReaderVideoGuardUARTParams structure */
typedef struct SCReaderVideoGuardUARTParams_cdi
{
    uint8_t  cardClock;
    uint8_t  cardBaudRate;
    uint8_t  nakRetries;
    uint8_t  parityRetries;
    uint8_t  workWaitTime;
    uint8_t  guardTime;
    uint8_t  convention;
    uint8_t  protocol;
} SCReaderVideoGuardUARTParams;

/* SCReader VCC Level definitions. */

/* Obsolete:
   The following definitions for SCReader VCC Level (SCREADER_VIDEOGUARD_VCC_*)
   are obsolete as of CDI [version 2] Issue 3.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define SCREADER_VIDEOGUARD_VCC_3V    (0U)
#define SCREADER_VIDEOGUARD_VCC_5V    (1U)

/* Command pin mask definitions. */
#define SCREADER_VIDEOGUARD_UART_COMMAND_C4_COMMS_ON    (0x08U)
#define SCREADER_VIDEOGUARD_UART_COMMAND_C8_COMMS_ON    (0x10U)
#define SCREADER_VIDEOGUARD_UART_COMMAND_C4_ON          (0x20U)
#define SCREADER_VIDEOGUARD_UART_COMMAND_C8_ON          (0x40U)

/* CA Module Type definitions. */
#define SCREADER_VIDEOGUARD_CAMODULE_ICAM    (1U)

/* CA Module Version definitions. */
#define SCREADER_VIDEOGUARD_CAMODULE_VER_ICAM_1_1    (0x1U)
#define SCREADER_VIDEOGUARD_CAMODULE_VER_ICAM_2      (0x2U)
#define SCREADER_VIDEOGUARD_CAMODULE_VER_ICAM_2_1    (0x21U)
#define SCREADER_VIDEOGUARD_CAMODULE_VER_ICAM_2_2    (0x22U)

/* SCReaderVideoGuardUARTHardwareInfo structure */
typedef struct SCReaderVideoGuardUARTHardwareInfo_cdi
{
    uint8_t  caModuleType;
    uint8_t  caModuleVersion;
    uint8_t  uartModuleVersion;
} SCReaderVideoGuardUARTHardwareInfo;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == SCREADER_VIDEOGUARD_SET_VCC_LEVEL,
             int arg);
*/

/* Obsolete:
   The following definition for ioctl SCREADER_VIDEOGUARD_SET_VCC_LEVEL
   is obsolete as of CDI [version 2] Issue 3.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define SCREADER_VIDEOGUARD_SET_VCC_LEVEL                  (int)CDI_IOW_I(CDI_SCREADER_ID, (CDI_DEV_VGSCRDR_BASE+0U))

/* int ioctl(int fd,
             int request == SCREADER_VIDEOGUARD_SET_CARD_ID,
             uint32_t *id);
*/
#define SCREADER_VIDEOGUARD_SET_CARD_ID                    (int)CDI_IOW_T(CDI_SCREADER_ID, (CDI_DEV_VGSCRDR_BASE+1U), uint32_t)

/* int ioctl(int fd,
             int request == SCREADER_VIDEOGUARD_SET_IRD_ID,
             uint32_t *id);
*/
#define SCREADER_VIDEOGUARD_SET_IRD_ID                     (int)CDI_IOW_T(CDI_SCREADER_ID, (CDI_DEV_VGSCRDR_BASE+2U), uint32_t)

/* int ioctl(int fd,
             int request == SCREADER_VIDEOGUARD_SET_UART_COMMAND,
             uint8_t *pin_mask);
*/
#define SCREADER_VIDEOGUARD_SET_UART_COMMAND               (int)CDI_IOW_T(CDI_SCREADER_ID, (CDI_DEV_VGSCRDR_BASE+3U), uint8_t)

/* int ioctl(int fd,
             int request == SCREADER_VIDEOGUARD_GET_UART_HARDWARE_INFO,
             SCReaderVideoGuardUARTHardwareInfo *arg);
*/
#define SCREADER_VIDEOGUARD_GET_UART_HARDWARE_INFO         (int)CDI_IOR_T(CDI_SCREADER_ID, (CDI_DEV_VGSCRDR_BASE+4U), SCReaderVideoGuardUARTHardwareInfo)

/* int ioctl(int fd,
             int request == SCREADER_VIDEOGUARD_GET_UART_PARAMS,
             SCReaderVideoGuardUARTParams *arg);
*/
#define SCREADER_VIDEOGUARD_GET_UART_PARAMS                (int)CDI_IOR_T(CDI_SCREADER_ID, (CDI_DEV_VGSCRDR_BASE+5U), SCReaderVideoGuardUARTParams)

/* int ioctl(int fd,
             int request == SCREADER_VIDEOGUARD_SET_UART_PARAMS,
             SCReaderVideoGuardUARTParams *arg);
*/
#define SCREADER_VIDEOGUARD_SET_UART_PARAMS                (int)CDI_IOW_T(CDI_SCREADER_ID, (CDI_DEV_VGSCRDR_BASE+6U), SCReaderVideoGuardUARTParams)

/* int ioctl(int fd,
             int request == SCREADER_VIDEOGUARD_GET_NEXT_EVENT,
             int *event);
*/
#define SCREADER_VIDEOGUARD_GET_NEXT_EVENT                 (int)CDI_IOR_I(CDI_SCREADER_ID, (CDI_DEV_VGSCRDR_BASE+7U))

#endif
/* End of File. */
