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
CDI Issue 3
*/

/*
CDI header file for the smartcard reader device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_NSKSCREADER_H__
#define __NDS_CDI_NSKSCREADER_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <nsk_ioctl.h>
#include <cdi_stdint.h>

/* Definitions and types. */
/* Smartcard Reader Device Configuration definitions. */
#define SCREADER_CONFIG_NDS_EXTENSIONS    (0x00000008U)

/* Pin Usage Definitions definitions. */
#define SCREADER_NSK_PIN_C4_ISO7816    (0x08U)
#define SCREADER_NSK_PIN_C7_ISO7816    (0x04U)
#define SCREADER_NSK_PIN_C8_ISO7816    (0x10U)
#define SCREADER_NSK_PIN_C4_HIGH       (0x20U)
#define SCREADER_NSK_PIN_C7_HIGH       (0x80U)
#define SCREADER_NSK_PIN_C8_HIGH       (0x40U)


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == SCREADER_NSK_SET_PINS,
             uint8_t *pins);
*/
#define SCREADER_NSK_SET_PINS         (int)CDI_IOW_T(CDI_SCREADER_ID, (CDI_DEV_NSKSCRDR_BASE+0U), uint8_t)

/* int ioctl(int fd,
             int request == SCREADER_NSK_GET_PINS,
             uint8_t *pins);
*/
#define SCREADER_NSK_GET_PINS         (int)CDI_IOR_T(CDI_SCREADER_ID, (CDI_DEV_NSKSCRDR_BASE+1U), uint8_t)

#endif
/* End of File. */
