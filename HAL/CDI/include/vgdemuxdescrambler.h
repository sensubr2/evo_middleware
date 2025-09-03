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
CDI header file for the demux descrambler device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_VGDEMUXDESCRAMBLER_H__
#define __NDS_CDI_VGDEMUXDESCRAMBLER_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <vg_ioctl.h>
#include <cdi_stdint.h>

/* IOCTL functions. */

/* int ioctl(int fd,
             int request == DEMUX_DESCRAMBLER_VIDEOGUARD_SET_CA_VALUE,
             uint8_t *value);
*/

/* Obsolete:
   The following definition for ioctl DEMUX_DESCRAMBLER_VIDEOGUARD_SET_CA_VALUE
   is obsolete as of CDI [version 2] Issue 3.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define DEMUX_DESCRAMBLER_VIDEOGUARD_SET_CA_VALUE         (int)CDI_IOW_T(CDI_DEMUX_ID, (CDI_DEV_VGDMXDESC_BASE+0U), uint8_t)

#endif
/* End of File. */
