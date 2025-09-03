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
CDI header file for the otp device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_NSKOTP_H__
#define __NDS_CDI_NSKOTP_H__


/* Definitions and types. */
/* NSK Tag Definitions definitions. */
#define OTP_DESC_TAG_NSK_ID           (0x20U)
#define OTP_DESC_TAG_NSK_BULK128_0    (0x21U)
#define OTP_DESC_TAG_NSK_BULK128_1    (0x22U)
#define OTP_DESC_TAG_NSK_BULK128_2    (0x23U)
#define OTP_DESC_TAG_NSK_BULK128_3    (0x24U)
#define OTP_DESC_TAG_NVCOUNTER        (0x25U)

/* The definitions below which start OPT are compatibility definitions which
   should not be used in new code, and are included only for compatibility
   with a previous issue of this header which contained definitions with
   this spelling mistake */

/* Compatibility definitions. */
#define OPT_DESC_TAG_NSK_ID           (OTP_DESC_TAG_NSK_ID)
#define OPT_DESC_TAG_NSK_BULK128_0    (OTP_DESC_TAG_NSK_BULK128_0)
#define OPT_DESC_TAG_NSK_BULK128_1    (OTP_DESC_TAG_NSK_BULK128_1)
#define OPT_DESC_TAG_NSK_BULK128_2    (OTP_DESC_TAG_NSK_BULK128_2)
#define OPT_DESC_TAG_NSK_BULK128_3    (OTP_DESC_TAG_NSK_BULK128_3)

/* Request Identifier definitions. */
#define OTP_REQUEST_READ_FULLCHIPCONFIGURATION    (OTP_REQUEST_RESERVED_A)
#define OTP_REQUEST_MAX_NVCOUNTER_UPDATES         (OTP_REQUEST_RESERVED_B)

#endif
/* End of File. */
