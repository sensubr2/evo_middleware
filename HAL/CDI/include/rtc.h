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
CDI header file for the real time clock device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_RTC_H__
#define __NDS_CDI_RTC_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <cdi_stdint.h>

/* Definitions and types. */
/* RTCValue structure */
typedef struct RTCValue_cdi
{
    uint32_t  UTC;
    uint32_t  MJD;
} RTCValue;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == RTC_SET_CLOCK,
             RTCValue *arg);
*/
#define RTC_SET_CLOCK         (int)CDI_IOW_T(CDI_ENVCNTRL_ID, (CDI_DEV_RTC_BASE+0U), RTCValue)

/* int ioctl(int fd,
             int request == RTC_GET_CLOCK,
             RTCValue *arg);
*/
#define RTC_GET_CLOCK         (int)CDI_IOR_T(CDI_ENVCNTRL_ID, (CDI_DEV_RTC_BASE+1U), RTCValue)

#endif
/* End of File. */
