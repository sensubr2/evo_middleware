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
CDI header file for the general purpose dma device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_GPDMACHANNEL_H__
#define __NDS_CDI_GPDMACHANNEL_H__

/* THIS DEVICE HAS BEEN OBSOLETED, as of CDI [version 2] Issue 17.

 All definitions within this file are obsolete.
*/

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <common.h>
#include <cdi_sys_types.h>

/* Definitions and types. */
/* GPDMAChannel Event definitions. */
#define GPDMA_CHANNEL_EVENT_BLOCKLIST_COMPLETE    (0x00000001U)

/* GPDMAChannel CapVersion definitions. */
#define GPDMA_CHANNEL_CAP_V0    (0x00000001U)
#define GPDMA_CHANNEL_CAP_V1    (0x00000002U)
#define GPDMA_CHANNEL_CAP_V2    (0x00000004U)

/* GPDMAChannel Cap definitions. */

/* GPDMAChannelConfiguration structure */
typedef struct GPDMAChannelConfiguration_cdi
{
    DeviceName  source;
    DeviceName  destination;
} GPDMAChannelConfiguration;

/* GPDMAChannelBlock structure */
typedef struct GPDMAChannelBlock_cdi
{
    uint32_t  sourceOffset;
    uint32_t  destinationOffset;
    uint32_t  length;
    uint8_t   scramblingMode;
} GPDMAChannelBlock;

/* GPDMAChannelListAddBlock structure */
typedef struct GPDMAChannelListAddBlock_cdi
{
    uint32_t           blockListID;
    uint32_t           numBlocksToAdd;
    GPDMAChannelBlock  *blocks;
} GPDMAChannelListAddBlock;

/* Functionality Definitions definitions. */
#define GPDMA_CHANNEL_FEATURE_MIXED_BLOCKLIST         (0x00000001U)
#define GPDMA_CHANNEL_FEATURE_SCRAMBLING_BLOCKLIST    (0x00000002U)

/* Functionality Definitions definitions. */

/* Obsolete:
   The following definitions for Functionality Definitions (GPDMA_CHANNEL_CAP_*)
   are obsolete as of CDI [version 2] Issue 14.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define GPDMA_CHANNEL_CAP_MIXED_BLOCKLIST    (GPDMA_CHANNEL_FEATURE_MIXED_BLOCKLIST)

/* GPDMAChannelCapsEx structure */
typedef struct GPDMAChannelCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} GPDMAChannelCapsEx;

/* GPDMAChannelCaps structure */

/* Obsolete:
   The following definition for GPDMAChannelCaps is obsolete
   as of CDI [version 2] Issue 4.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct GPDMAChannelCaps_cdi
{
    uint32_t  numSourceConnections;
    uint32_t  numDestConnections;
    uint8_t   numBlockListsMax;
    uint8_t   numBlocksInBlockListMax;
    uint32_t  functionalityMask;
    uint8_t   alignment;
    size_t    blockLengthMax;
} GPDMAChannelCaps;

typedef GPDMAChannelCaps GPDMAChannelCapsV0;

/* GPDMAChannelCapsV1 structure */

/* Obsolete:
   The following definition for GPDMAChannelCapsV1 is obsolete
   as of CDI [version 2] Issue 14.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct GPDMAChannelCapsV1_cdi
{
    uint32_t  numSourceConnections;
    uint32_t  numDestConnections;
    uint8_t   numBlockListsMax;
    uint16_t  numBlocksInBlockListMax;
    uint32_t  functionalityMask;
    uint8_t   alignment;
    size_t    blockLengthMax;
} GPDMAChannelCapsV1;

/* GPDMAChannelCapsV2 structure */
typedef struct GPDMAChannelCapsV2_cdi
{
    uint32_t  numSourceConnections;
    uint32_t  numDestConnections;
    uint8_t   numBlockListsMax;
    uint16_t  numBlocksInBlockListMax;
    uint32_t  features;
    uint8_t   alignment;
    size_t    blockLengthMax;
    size_t    blockLengthMin;
    size_t    blockLengthStep;
} GPDMAChannelCapsV2;

/* GPDMAChannelListStartEx structure */
typedef struct GPDMAChannelListStartEx_cdi
{
    uint32_t  blockListId;
    uint16_t  firstBlockIndex;
    uint16_t  lastBlockIndex;
} GPDMAChannelListStartEx;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == GPDMA_CHANNEL_SUBSCRIBE_EVENTS,
             int eventMask);
*/
#define GPDMA_CHANNEL_SUBSCRIBE_EVENTS                   (int)CDI_IOW_I(CDI_MEMORY_ID, (CDI_DEV_GPDCHAN_BASE+0U))

/* int ioctl(int fd,
             int request == GPDMA_CHANNEL_GET_EVENTS,
             int *events);
*/
#define GPDMA_CHANNEL_GET_EVENTS                         (int)CDI_IOR_I(CDI_MEMORY_ID, (CDI_DEV_GPDCHAN_BASE+1U))

/* int ioctl(int fd,
             int request == GPDMA_CHANNEL_GET_SOURCE_CONNECTION_NAME,
             ConnectionName *deviceName);
*/
#define GPDMA_CHANNEL_GET_SOURCE_CONNECTION_NAME         (int)CDI_IOR_T(CDI_MEMORY_ID, (CDI_DEV_GPDCHAN_BASE+2U), ConnectionName)

/* int ioctl(int fd,
             int request == GPDMA_CHANNEL_GET_SINK_CONNECTION_NAME,
             ConnectionName *deviceName);
*/
#define GPDMA_CHANNEL_GET_SINK_CONNECTION_NAME           (int)CDI_IOR_T(CDI_MEMORY_ID, (CDI_DEV_GPDCHAN_BASE+3U), ConnectionName)

/* int ioctl(int fd,
             int request == GPDMA_CHANNEL_GET_CAPS,
             GPDMAChannelCaps *caps);
*/

/* Obsolete:
   The following definition for ioctl GPDMA_CHANNEL_GET_CAPS
   is obsolete as of CDI [version 2] Issue 4.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define GPDMA_CHANNEL_GET_CAPS                           (int)CDI_IOR_T(CDI_MEMORY_ID, (CDI_DEV_GPDCHAN_BASE+4U), GPDMAChannelCaps)

/* int ioctl(int fd,
             int request == GPDMA_CHANNEL_CONFIGURE,
             GPDMAChannelConfiguration *config);
*/
#define GPDMA_CHANNEL_CONFIGURE                          (int)CDI_IOW_T(CDI_MEMORY_ID, (CDI_DEV_GPDCHAN_BASE+5U), GPDMAChannelConfiguration)

/* int ioctl(int fd,
             int request == GPDMA_CHANNEL_LIST_ADD_BLOCK,
             GPDMAChannelListAddBlock *arg);
*/
#define GPDMA_CHANNEL_LIST_ADD_BLOCK                     (int)CDI_IOW_T(CDI_MEMORY_ID, (CDI_DEV_GPDCHAN_BASE+6U), GPDMAChannelListAddBlock)

/* int ioctl(int fd,
             int request == GPDMA_CHANNEL_LIST_RESET,
             uint32_t *blockListID);
*/
#define GPDMA_CHANNEL_LIST_RESET                         (int)CDI_IOW_T(CDI_MEMORY_ID, (CDI_DEV_GPDCHAN_BASE+7U), uint32_t)

/* int ioctl(int fd,
             int request == GPDMA_CHANNEL_LIST_START,
             uint32_t *blockListID);
*/

/* Obsolete:
   The following definition for ioctl GPDMA_CHANNEL_LIST_START
   is obsolete as of CDI [version 2] Issue 4.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define GPDMA_CHANNEL_LIST_START                         (int)CDI_IOW_T(CDI_MEMORY_ID, (CDI_DEV_GPDCHAN_BASE+8U), uint32_t)

/* int ioctl(int fd,
             int request == GPDMA_CHANNEL_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define GPDMA_CHANNEL_GET_CAPS_EX_VERSIONS               (int)CDI_IOR_T(CDI_MEMORY_ID, (CDI_DEV_GPDCHAN_BASE+9U), uint32_t)

/* int ioctl(int fd,
             int request == GPDMA_CHANNEL_GET_CAPS_EX,
             GPDMAChannelCapsEx *arg);
*/
#define GPDMA_CHANNEL_GET_CAPS_EX                        (int)CDI_IORW_T(CDI_MEMORY_ID, (CDI_DEV_GPDCHAN_BASE+10U), GPDMAChannelCapsEx)

/* int ioctl(int fd,
             int request == GPDMA_CHANNEL_LIST_START_EX,
             GPDMAChannelListStartEx *arg);
*/
#define GPDMA_CHANNEL_LIST_START_EX                      (int)CDI_IOW_T(CDI_MEMORY_ID, (CDI_DEV_GPDCHAN_BASE+11U), GPDMAChannelListStartEx)

#endif
/* End of File. */
