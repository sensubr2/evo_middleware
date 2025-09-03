/*
Copyright ((c)) NDS Limited 2005-2012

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
CDI Issue 4
*/

/*
CDI header file for BSKYB IOCTL definitions.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_BSKYB_IOCTL_H__
#define __NDS_CDI_BSKYB_IOCTL_H__

#include <common_ioctl.h>

#ifndef CDI_BSKYB_ID
#error CDI_BSKYB_ID not defined.
#endif

#define CDI_DEV_BSKYB_SCR_BASE        (0x00U)
#define CDI_DEV_BSKYB_SWDLD_BASE      (0x10U)

/* Front end chapter devices. */
/* 0x90-0x9F are reserved for BSkyB supplement. */
#define CDI_DEV_TUNER_BSKYB_BASE      (0x90U)

#endif /* __NDS_CDI_BSKYB_IOCTL_H__ */
/* End of File. */

