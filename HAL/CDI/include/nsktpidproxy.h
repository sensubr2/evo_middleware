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
CDI header file for the tpid proxy device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_NSKTPIDPROXY_H__
#define __NDS_CDI_NSKTPIDPROXY_H__

/* Include the platform-specific IOCTL macros. */
#include <nsk_ioctl.h>
#include <tpidproxy.h>

/* Definitions and types. */
/* Merge Mode definitions. */
#define TPIDPROXY_NSK_MERGE_MODE_IGNORE_CC     (0x00000000U)
#define TPIDPROXY_NSK_MERGE_MODE_CORRECT_CC    (0x00000001U)

/* TpidProxyNskAttachSecondaryCmChannel structure */
typedef struct TpidProxyNskAttachSecondaryCmChannel_cdi
{
    DeviceInstance  cmChannel;
    uint32_t        mergeMode;
    uint32_t        tpid;
} TpidProxyNskAttachSecondaryCmChannel;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == TPIDPROXY_NSK_ATTACH_SECONDARY_CMCHANNEL,
             TpidProxyNskAttachSecondaryCmChannel *info);
*/
#define TPIDPROXY_NSK_ATTACH_SECONDARY_CMCHANNEL         (int)CDI_IOW_T(CDI_SECSCRAM_ID, (CDI_DEV_NSKTPIDPROXY_BASE+0U), TpidProxyNskAttachSecondaryCmChannel)

/* int ioctl(int fd,
             int request == TPIDPROXY_NSK_DETACH_SECONDARY_CMCHANNEL);
*/
#define TPIDPROXY_NSK_DETACH_SECONDARY_CMCHANNEL         (int)CDI_IO(CDI_SECSCRAM_ID, (CDI_DEV_NSKTPIDPROXY_BASE+1U))

#endif
/* End of File. */
