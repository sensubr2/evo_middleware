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
CDI header file for the remod device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_REMOD_H__
#define __NDS_CDI_REMOD_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <cdi_stdint.h>

/* Definitions and types. */
/* Remod Standard definitions. */
#define REMOD_STANDARD_PAL_B          (0x00000001U)
#define REMOD_STANDARD_PAL_D          (0x00000002U)
#define REMOD_STANDARD_PAL_G          (0x00000004U)
#define REMOD_STANDARD_PAL_H          (0x00000008U)
#define REMOD_STANDARD_PAL_I          (0x00000010U)
#define REMOD_STANDARD_PAL_M          (0x00000020U)
#define REMOD_STANDARD_PAL_N          (0x00000040U)
#define REMOD_STANDARD_PAL_N_C        (0x00000080U)
#define REMOD_STANDARD_NTSC_M         (0x00000100U)
#define REMOD_STANDARD_NTSC_M_443     (0x00000200U)
#define REMOD_STANDARD_NTSC_J         (0x00000400U)
#define REMOD_STANDARD_SECAM_BGH      (0x00000800U)
#define REMOD_STANDARD_SECAM_DKK1L    (0x00001000U)

/* RemodCaps structure */
typedef struct RemodCaps_cdi
{
    uint32_t  standards;
    uint32_t  frequencyMin;
    uint32_t  frequencyMax;
    uint32_t  frequencyStep;
    uint8_t   avMixerId;
} RemodCaps;

/* RemodConfiguration structure */
typedef struct RemodConfiguration_cdi
{
    uint32_t  standard;
    uint32_t  frequency;
} RemodConfiguration;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == REMOD_GET_CAPS,
             RemodCaps *arg);
*/
#define REMOD_GET_CAPS          (int)CDI_IOR_T(CDI_ANAOUTS_ID, (CDI_DEV_REMOD_BASE+0U), RemodCaps)

/* int ioctl(int fd,
             int request == REMOD_CONFIGURE,
             RemodConfiguration *arg);
*/
#define REMOD_CONFIGURE         (int)CDI_IOW_T(CDI_ANAOUTS_ID, (CDI_DEV_REMOD_BASE+1U), RemodConfiguration)

#endif
/* End of File. */
