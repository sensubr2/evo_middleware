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
CDI header file for the otp device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_OTP_H__
#define __NDS_CDI_OTP_H__

/* Include the platform-specific IOCTL macros. */
#include <cdi_stdint.h>
#include <common_ioctl.h>
#include <common.h>

/* Definitions and types. */
/* OTP Request Identifiers definitions. */
#define OTP_REQUEST_READ_ALL_DESCRIPTORS        (1U)
#define OTP_REQUEST_READ_ALL_DESCRIPTORS_ALT    (0U)
#define OTP_REQUEST_RESERVED_A                  (2U)
#define OTP_REQUEST_RESERVED_B                  (3U)

/* OtpGetData structure */
typedef struct OtpGetData_cdi
{
    uint32_t        requestId;
    DescriptorList  otpDesc;
} OtpGetData;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == OTP_GET_DATA,
             OtpGetData *data);
*/
#define OTP_GET_DATA         (int)CDI_IORW_T(CDI_SECSCRAM_ID, (CDI_DEV_OTP_BASE+0U), OtpGetData)

#endif
/* End of File. */
