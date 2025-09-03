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
CDI header file for the content management channel device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_NSKCMCHANNEL_H__
#define __NDS_CDI_NSKCMCHANNEL_H__

/* Include the platform-specific IOCTL macros. */
#include <nsk_ioctl.h>
#include <cmchannel.h>

/* Definitions and types. */
/* CmChannelNskKeyInfo structure */
typedef struct CmChannelNskKeyInfo_cdi
{
    uint8_t         parityControlEntries;
    uint8_t         *parityIn;
    uint8_t         *parityOut;
    DescriptorList  localDescramDesc;
    DescriptorList  esaDescramDesc;
    DescriptorList  localScramDesc;
} CmChannelNskKeyInfo;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == CMCHANNEL_WRITE_NSK_TRANSPORT_KEY,
             CmChannelNskKeyInfo *keyInfo);
*/
#define CMCHANNEL_WRITE_NSK_TRANSPORT_KEY         (int)CDI_IOW_T(CDI_SECSCRAM_ID, (CDI_DEV_NSKCMCHANNEL_BASE+0U), CmChannelNskKeyInfo)

#endif
/* End of File. */
