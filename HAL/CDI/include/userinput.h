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
CDI header file for the user input device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_USERINPUT_H__
#define __NDS_CDI_USERINPUT_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <cdi_stdint.h>
#include <common.h>

/* IOCTL functions. */

/* int ioctl(int fd,
             int request == USER_INPUT_GET_CAPS,
             uint32_t *mode);
*/
#define USER_INPUT_GET_CAPS          (int)CDI_IOR_T(CDI_USRINP_ID, (CDI_DEV_USRINP_BASE+0U), uint32_t)

/* int ioctl(int fd,
             int request == USER_INPUT_CONFIGURE,
             uint32_t *mode);
*/
#define USER_INPUT_CONFIGURE         (int)CDI_IOW_T(CDI_USRINP_ID, (CDI_DEV_USRINP_BASE+1U), uint32_t)

#endif
/* End of File. */
