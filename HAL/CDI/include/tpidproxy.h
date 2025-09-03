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
CDI header file for the tpid proxy device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_TPIDPROXY_H__
#define __NDS_CDI_TPIDPROXY_H__

/* Include the platform-specific IOCTL macros. */
#include <cdi_stdint.h>
#include <common_ioctl.h>
#include <common.h>

/* IOCTL functions. */

/* int ioctl(int fd,
             int request == TPIDPROXY_ATTACH_TSCHANNEL,
             DeviceName *tschannel);
*/
#define TPIDPROXY_ATTACH_TSCHANNEL                 (int)CDI_IOW_T(CDI_SECSCRAM_ID, (CDI_DEV_TPIDPROXY_BASE+0U), DeviceName)

/* int ioctl(int fd,
             int request == TPIDPROXY_SET_PRIMARY_PID,
             uint32_t *tpid);
*/
#define TPIDPROXY_SET_PRIMARY_PID                  (int)CDI_IOW_T(CDI_SECSCRAM_ID, (CDI_DEV_TPIDPROXY_BASE+1U), uint32_t)

/* int ioctl(int fd,
             int request == TPIDPROXY_ATTACH_PRIMARY_CMCHANNEL,
             DeviceInstance *cmchannel);
*/
#define TPIDPROXY_ATTACH_PRIMARY_CMCHANNEL         (int)CDI_IOW_T(CDI_SECSCRAM_ID, (CDI_DEV_TPIDPROXY_BASE+2U), DeviceInstance)

/* int ioctl(int fd,
             int request == TPIDPROXY_DETACH_PRIMARY_CMCHANNEL);
*/
#define TPIDPROXY_DETACH_PRIMARY_CMCHANNEL         (int)CDI_IO(CDI_SECSCRAM_ID, (CDI_DEV_TPIDPROXY_BASE+3U))

#endif
/* End of File. */
