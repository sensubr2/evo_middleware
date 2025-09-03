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
CDI header file for NSK IOCTL definitions.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_NSK_IOCTL_H__
#define __NDS_CDI_NSK_IOCTL_H__

/* NSK Supplement devices */
#ifndef CDI_NSK_ID
#ifdef __NDS_CDI_STRICT_IOCTL
#error CDI_NSK_ID not defined.
#else
#define CDI_NSK_ID CDI_INVALID_ID
#endif
#endif


#define CDI_DEV_NSKEMM_BASE   (0x00U)
#define CDI_DEV_NSKNSK_BASE   (0x10U)

/* Smartcard Reader reserved range in common_ioctl.h: 0x60 to 0x7f */
#define CDI_DEV_NSKSCRDR_BASE  (0x60U)

/* CmChannel reserved range in common_ioctl.h: 0x58 to 0x5f */
#define CDI_DEV_NSKCMCHANNEL_BASE  (0x58U)

/* TpidProxy reserved range in common_ioctl.h: 0x68 to 0x6f */
#define CDI_DEV_NSKTPIDPROXY_BASE  (0x68U)

/* M2MChannel reserved range in common_ioctl.h: 0x88 to 0x8f */
#define CDI_DEV_NSKM2MCHANNEL_BASE   (0x88U)

#endif /* __NDS_CDI_NSK_IOCTL_H__ */
/* End of File. */

		
