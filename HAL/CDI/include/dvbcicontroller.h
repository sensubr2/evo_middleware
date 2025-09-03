/*
Copyright ((c)) NDS Limited 2005-2023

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
CDI Issue 2
*/

/*
CDI header file for the dvb-ci controller device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_DVBCICONTROLLER_H__
#define __NDS_CDI_DVBCICONTROLLER_H__

/* Include the platform-specific IOCTL macros. */
#include <dvbci_ioctl.h>
#include <common.h>
#include <cdi_sys_types.h>

/* Definitions and types. */
/* Capabilities Versions definitions. */
#define DVBCICONTROLLER_CAP_V0    (0x00000001U)
#define DVBCICONTROLLER_CAP_V1    (0x00000002U)

/* Chunk Input commands definitions. */
#define DVBCICONTROLLER_CHUNKINPUT_CMD_DATA    (0x00000000U)

/* DVB-CI Controller Features definitions. */
#define DVBCICONTROLLER_FEATURE_SLOT_BYPASS    (0x00000001U)
#define DVBCICONTROLLER_FEATURE_USB_SUPPORT    (0x00000010U)

/* Max chunks in a chunk list definitions. */
#define DVBCICONTROLLER_MAX_CHUNKS_IN_CHUNKLIST    (2U)

/* DVBCIControllerCapsEx structure */
typedef struct DVBCIControllerCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} DVBCIControllerCapsEx;

/* DVBCIControllerCapsV0 structure */
typedef struct DVBCIControllerCapsV0_cdi
{
    uint32_t  features;
    uint8_t   numSourceConnections;
    uint8_t   numSlots;
} DVBCIControllerCapsV0;

/* DVBCIControllerCapsV1 structure */
typedef struct DVBCIControllerCapsV1_cdi
{
    uint32_t  features;
    uint8_t   numSourceConnections;
    uint8_t   numSlots;
    uint32_t  commands;
    uint32_t  numMaxInputChunkQueueEntries;
    uint32_t  chunkStartAlignment;
} DVBCIControllerCapsV1;

/* DVB-CI Controller events definitions. */
#define DVBCICONTROLLER_EVENT_INPUT_CHUNK_LIST_COMPLETED    (0x00000001U)
#define DVBCICONTROLLER_EVENT_INPUT_ABORT_FINISHED          (0x00000002U)
#define DVBCICONTROLLER_EVENT_OUTPUT_CHUNK_LIST_READY       (0x00000004U)

/* DVBCIBufferDescriptor structure */
typedef struct DVBCIBufferDescriptor_cdi
{
    uint32_t  inputBufferSize;
    void      *inputPtr;
    uint32_t  outputBufferSize;
    void      *outputPtr;
} DVBCIBufferDescriptor;

/* DVBCIChunkDescriptor structure */
typedef struct DVBCIChunkDescriptor_cdi
{
    uint32_t  chunkID;
    uint32_t  command;
    void      *ptr;
    size_t    length;
} DVBCIChunkDescriptor;

/* DVBCIChunkListReady structure */
typedef struct DVBCIChunkListReady_cdi
{
    uint32_t              chunkListID;
    uint32_t              numChunks;
    DVBCIChunkDescriptor  *chunks;
} DVBCIChunkListReady;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == DVBCICONTROLLER_GET_SOURCE_CONNECTION_NAME,
             ConnectionName *name);
*/
#define DVBCICONTROLLER_GET_SOURCE_CONNECTION_NAME         (int)CDI_IORW_T(CDI_DVBCI_ID, (CDI_DEV_DVBCICON_BASE+0U), ConnectionName)

/* int ioctl(int fd,
             int request == DVBCICONTROLLER_ATTACH_SOURCE,
             DeviceName  *arg);
*/
#define DVBCICONTROLLER_ATTACH_SOURCE                      (int)CDI_IOW_T(CDI_DVBCI_ID, (CDI_DEV_DVBCICON_BASE+1U), DeviceName )

/* int ioctl(int fd,
             int request == DVBCICONTROLLER_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define DVBCICONTROLLER_GET_CAPS_EX_VERSIONS               (int)CDI_IOR_T(CDI_DVBCI_ID, (CDI_DEV_DVBCICON_BASE+2U), uint32_t)

/* int ioctl(int fd,
             int request == DVBCICONTROLLER_GET_CAPS_EX,
             DVBCIControllerCapsEx  *caps);
*/
#define DVBCICONTROLLER_GET_CAPS_EX                        (int)CDI_IORW_T(CDI_DVBCI_ID, (CDI_DEV_DVBCICON_BASE+3U), DVBCIControllerCapsEx )

/* int ioctl(int fd,
             int request == DVBCICONTROLLER_SUBSCRIBE_EVENTS,
             int eventMask);
*/
#define DVBCICONTROLLER_SUBSCRIBE_EVENTS                   (int)CDI_IOW_I(CDI_DVBCI_ID, (CDI_DEV_DVBCICON_BASE+4U))

/* int ioctl(int fd,
             int request == DVBCICONTROLLER_BUFFER_CONFIGURE,
             DVBCIBufferDescriptor  *bufferDescriptor);
*/
#define DVBCICONTROLLER_BUFFER_CONFIGURE                   (int)CDI_IORW_T(CDI_DVBCI_ID, (CDI_DEV_DVBCICON_BASE+5U), DVBCIBufferDescriptor )

/* int ioctl(int fd,
             int request == DVBCICONTROLLER_INPUT_CHUNK_LIST_READY,
             DVBCIChunkListReady *chunks);
*/
#define DVBCICONTROLLER_INPUT_CHUNK_LIST_READY             (int)CDI_IORW_T(CDI_DVBCI_ID, (CDI_DEV_DVBCICON_BASE+6U), DVBCIChunkListReady)

/* int ioctl(int fd,
             int request == DVBCICONTROLLER_GET_INPUT_CHUNK_STATUS,
             uint32_t *bytesProcessed);
*/
#define DVBCICONTROLLER_GET_INPUT_CHUNK_STATUS             (int)CDI_IOR_T(CDI_DVBCI_ID, (CDI_DEV_DVBCICON_BASE+8U), uint32_t)

/* int ioctl(int fd,
             int request == DVBCICONTROLLER_INPUT_PROCESS_ABORT);
*/
#define DVBCICONTROLLER_INPUT_PROCESS_ABORT                (int)CDI_IO(CDI_DVBCI_ID, (CDI_DEV_DVBCICON_BASE+9U))

/* int ioctl(int fd,
             int request == DVBCICONTROLLER_GET_OUTPUT_CHUNK_STATUS,
             DVBCIChunkListReady *chunks);
*/
#define DVBCICONTROLLER_GET_OUTPUT_CHUNK_STATUS            (int)CDI_IORW_T(CDI_DVBCI_ID, (CDI_DEV_DVBCICON_BASE+10U), DVBCIChunkListReady)

/* int ioctl(int fd,
             int request == DVBCICONTROLLER_OUTPUT_CHUNK_LIST_RELEASE,
             DVBCIChunkListReady *chunks);
*/
#define DVBCICONTROLLER_OUTPUT_CHUNK_LIST_RELEASE          (int)CDI_IORW_T(CDI_DVBCI_ID, (CDI_DEV_DVBCICON_BASE+11U), DVBCIChunkListReady)

/* int ioctl(int fd,
             int request == DVBCICONTROLLER_GET_EVENTS,
             int *events);
*/
#define DVBCICONTROLLER_GET_EVENTS                         (int)CDI_IOR_I(CDI_DVBCI_ID, (CDI_DEV_DVBCICON_BASE+12U))

#endif
/* End of File. */
