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
CDI header file for the cinavia audio watermark detector device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_CAWD_H__
#define __NDS_CDI_CAWD_H__

/* Include the platform-specific IOCTL macros. */
#include <cawd_ioctl.h>
#include <common.h>

/* Definitions and types. */
/* CAWDEnforcementSavedState structure */
typedef struct CAWDEnforcementSavedState_cdi
{
    void      *enforcementState;
    uint16_t  enforcementStateSize;
} CAWDEnforcementSavedState;

/* CAWD Event definitions. */
#define CAWD_EVENT_STREAM_WATERMARK                         (0x00000001U)
#define CAWD_EVENT_STREAM_WATERMARK_DATA_BUFFER_OVERFLOW    (0x00000002U)

/* CAWD Capabilities Version definitions. */
#define CAWD_CAP_V0    (0x00000001U)

/* CAWDCapsEx structure */
typedef struct CAWDCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} CAWDCapsEx;

/* CAWDCapsV0 structure */
typedef struct CAWDCapsV0_cdi
{
    uint32_t  features;
    uint8_t   numConnections;
    uint8_t   numSourcesMax;
    uint8_t   enforcementSavedStateSize;
    uint8_t   watermarksBufferDepth;
} CAWDCapsV0;

/* CAWDStreamWatermarkConfiguration structure */
typedef struct CAWDStreamWatermarkConfiguration_cdi
{
    void      *enforceablePayloads;
    uint32_t  enforceablePayloadsSize;
} CAWDStreamWatermarkConfiguration;

/* CAWDAttachment structure */
typedef struct CAWDAttachment_cdi
{
    DeviceName  name;
    uint16_t    attachmentId;
} CAWDAttachment;

/* CAWDDataBlock structure */
typedef struct CAWDDataBlock_cdi
{
    uint16_t  attachmentId;
    uint8_t   copyManagementField;
    uint16_t  arSet;
} CAWDDataBlock;

/* CAWDReadStreamWatermarks structure */
typedef struct CAWDReadStreamWatermarks_cdi
{
    uint32_t       numDataBlocksToRead;
    CAWDDataBlock  *dataBlocks;
    uint32_t       numDataBlocksReturned;
} CAWDReadStreamWatermarks;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == CAWD_SUBSCRIBE_EVENTS,
             int eventMask);
*/
#define CAWD_SUBSCRIBE_EVENTS                (int)CDI_IOW_I(CDI_CAWD_ID, (CDI_DEV_CAWD_BASE+0U))

/* int ioctl(int fd,
             int request == CAWD_GET_EVENTS,
             int *events);
*/
#define CAWD_GET_EVENTS                      (int)CDI_IOR_I(CDI_CAWD_ID, (CDI_DEV_CAWD_BASE+1U))

/* int ioctl(int fd,
             int request == CAWD_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define CAWD_GET_CAPS_EX_VERSIONS            (int)CDI_IOR_T(CDI_CAWD_ID, (CDI_DEV_CAWD_BASE+2U), uint32_t)

/* int ioctl(int fd,
             int request == CAWD_GET_CAPS_EX,
             CAWDCapsEx *caps);
*/
#define CAWD_GET_CAPS_EX                     (int)CDI_IORW_T(CDI_CAWD_ID, (CDI_DEV_CAWD_BASE+3U), CAWDCapsEx)

/* int ioctl(int fd,
             int request == CAWD_GET_CONNECTION_NAME,
             ConnectionName *name);
*/
#define CAWD_GET_CONNECTION_NAME             (int)CDI_IORW_T(CDI_CAWD_ID, (CDI_DEV_CAWD_BASE+4U), ConnectionName)

/* int ioctl(int fd,
             int request == CAWD_CONFIGURE,
             CAWDStreamWatermarkConfiguration *arg);
*/
#define CAWD_CONFIGURE                       (int)CDI_IOW_T(CDI_CAWD_ID, (CDI_DEV_CAWD_BASE+5U), CAWDStreamWatermarkConfiguration)

/* int ioctl(int fd,
             int request == CAWD_ATTACH_SOURCE,
             CAWDAttachment *device);
*/
#define CAWD_ATTACH_SOURCE                   (int)CDI_IOW_T(CDI_CAWD_ID, (CDI_DEV_CAWD_BASE+6U), CAWDAttachment)

/* int ioctl(int fd,
             int request == CAWD_DETACH_SOURCE,
             uint16_t attachmentId);
*/
#define CAWD_DETACH_SOURCE                   (int)CDI_IOW_T(CDI_CAWD_ID, (CDI_DEV_CAWD_BASE+7U), uint16_t)

/* int ioctl(int fd,
             int request == CAWD_GET_DEFAULT_SAVED_STATE,
             CAWDEnforcementSavedState *defaultSavedState);
*/
#define CAWD_GET_DEFAULT_SAVED_STATE         (int)CDI_IORW_T(CDI_CAWD_ID, (CDI_DEV_CAWD_BASE+8U), CAWDEnforcementSavedState)

/* int ioctl(int fd,
             int request == CAWD_START,
             CAWDEnforcementSavedState *enforcementSavedState);
*/
#define CAWD_START                           (int)CDI_IOW_T(CDI_CAWD_ID, (CDI_DEV_CAWD_BASE+9U), CAWDEnforcementSavedState)

/* int ioctl(int fd,
             int request == CAWD_STOP,
             CAWDEnforcementSavedState *enforcementSavedState);
*/
#define CAWD_STOP                            (int)CDI_IORW_T(CDI_CAWD_ID, (CDI_DEV_CAWD_BASE+10U), CAWDEnforcementSavedState)

/* int ioctl(int fd,
             int request == CAWD_READ_STREAM_WATERMARKS,
             CAWDReadStreamWatermarks *arg);
*/
#define CAWD_READ_STREAM_WATERMARKS          (int)CDI_IORW_T(CDI_CAWD_ID, (CDI_DEV_CAWD_BASE+11U), CAWDReadStreamWatermarks)

#endif
/* End of File. */
