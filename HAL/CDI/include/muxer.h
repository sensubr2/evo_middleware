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
CDI header file for the muxer device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_MUXER_H__
#define __NDS_CDI_MUXER_H__

/* Include the platform-specific IOCTL macros. */
#include <cdi_stdint.h>
#include <common_ioctl.h>
#include <common.h>

/* Definitions and types. */
/* Capabilities Versions definitions. */
#define MUXER_CAP_V0    (0x00000001U)

/* Event definitions. */
#define MUXER_EVENT_UNRECOVERABLE_ERROR          (0x00000001U)
#define MUXER_EVENT_DATA_PROCESSING_COMPLETED    (0x00000002U)

/*  definitions. */
#define MUXER_CONTAINER_TYPE_MPEG2TS    (0x00000001U)

/* MPEG-2 Transport Stream Packet Size definitions. */
#define MUXER_CONTAINER_TYPE_MPEG2TS_PACKETSIZE_188    (0x01U)
#define MUXER_CONTAINER_TYPE_MPEG2TS_PACKETSIZE_192    (0x02U)

/* MPEG-2 Transport Stream Feature definitions. */
#define MUXER_CONTAINER_TYPE_MPEG2TS_FEATURE_DVB_DIT    (0x00000001U)

/* MuxerMPEG2TSCaps structure */
typedef struct MuxerMPEG2TSCaps_cdi
{
    uint32_t  features;
    uint8_t   packetSizes;
    uint8_t   rateControls;
} MuxerMPEG2TSCaps;

/* MuxerMPEG2TSPSI structure */
typedef struct MuxerMPEG2TSPSI_cdi
{
    uint32_t  streamID;
    uint32_t  streamType;
    uint32_t  tpid;
} MuxerMPEG2TSPSI;

/* MuxerMPEG2TSConfigure structure */
typedef struct MuxerMPEG2TSConfigure_cdi
{
    uint8_t   packetSize;
    uint8_t   rateControl;
    uint32_t  cbrBitRate;
    uint32_t  transportStreamId;
    uint32_t  programNumber;
    uint32_t  pmtTpid;
    uint32_t  pcrTpid;
    uint8_t   psiControl;
    uint8_t   ditControl;
} MuxerMPEG2TSConfigure;

/* MuxerCapsEx structure */
typedef struct MuxerCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} MuxerCapsEx;

/* Muxer Feature definitions. */
#define MUXER_FEATURE_UNRECOVERABLE_ERROR           (0x00000001U)
#define MUXER_FEATURE_SOURCE_CHANGE_WHILE_MUXING    (0x00000002U)
#define MUXER_FEATURE_FORCE_STOP                    (0x00000004U)

/* MuxerCapsV0 structure */
typedef struct MuxerCapsV0_cdi
{
    uint32_t  features;
    uint8_t   numPorts;
    uint8_t   numElementaryFiltersMax;
    uint32_t  containerTypes;
} MuxerCapsV0;

/* MuxerContainerTypeCaps structure */
typedef struct MuxerContainerTypeCaps_cdi
{
    uint32_t  containerType;
    union
    {
        MuxerMPEG2TSCaps  mpeg2ts;
        uint8_t           reserved[64];
    } u;
} MuxerContainerTypeCaps;

/* MuxerPortCaps structure */
typedef struct MuxerPortCaps_cdi
{
    uint8_t  port;
    uint8_t  numSourceConnections;
} MuxerPortCaps;

/* MuxerConnectionName structure */
typedef struct MuxerConnectionName_cdi
{
    uint8_t         port;
    ConnectionName  connection;
} MuxerConnectionName;

/* MuxerConfigure structure */
typedef struct MuxerConfigure_cdi
{
    uint32_t  containerType;
    union
    {
        MuxerMPEG2TSConfigure  mpeg2ts;
        uint8_t                reserved[64];
    } u;
} MuxerConfigure;

/* MuxerAttachment structure */
typedef struct MuxerAttachment_cdi
{
    uint8_t     port;
    DeviceName  name;
    uint32_t    containerType;
    union
    {
        MuxerMPEG2TSPSI  mpeg2ts;
        uint8_t          reserved[64];
    } u;
} MuxerAttachment;

/* MuxerESAttachment structure */
typedef struct MuxerESAttachment_cdi
{
    DeviceInstance  esfilterInstance;
    uint32_t        containerType;
    union
    {
        MuxerMPEG2TSPSI  mpeg2ts;
        uint8_t          reserved[64];
    } u;
} MuxerESAttachment;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == MUXER_SUBSCRIBE_EVENTS,
             int eventMask);
*/
#define MUXER_SUBSCRIBE_EVENTS                 (int)CDI_IOW_I(CDI_ENCODERS_ID, (CDI_DEV_MUXER_BASE+0U))

/* int ioctl(int fd,
             int request == MUXER_GET_EVENTS,
             int *events);
*/
#define MUXER_GET_EVENTS                       (int)CDI_IOR_I(CDI_ENCODERS_ID, (CDI_DEV_MUXER_BASE+1U))

/* int ioctl(int fd,
             int request == MUXER_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define MUXER_GET_CAPS_EX_VERSIONS             (int)CDI_IOR_T(CDI_ENCODERS_ID, (CDI_DEV_MUXER_BASE+2U), uint32_t)

/* int ioctl(int fd,
             int request == MUXER_GET_CAPS_EX,
             MuxerCapsEx  *caps);
*/
#define MUXER_GET_CAPS_EX                      (int)CDI_IORW_T(CDI_ENCODERS_ID, (CDI_DEV_MUXER_BASE+3U), MuxerCapsEx )

/* int ioctl(int fd,
             int request == MUXER_GET_CONTAINER_TYPE_CAPS,
             MuxerContainerTypeCaps  *arg);
*/
#define MUXER_GET_CONTAINER_TYPE_CAPS          (int)CDI_IORW_T(CDI_ENCODERS_ID, (CDI_DEV_MUXER_BASE+4U), MuxerContainerTypeCaps )

/* int ioctl(int fd,
             int request == MUXER_GET_PORT_CAPS,
             MuxerPortCaps *arg);
*/
#define MUXER_GET_PORT_CAPS                    (int)CDI_IORW_T(CDI_ENCODERS_ID, (CDI_DEV_MUXER_BASE+5U), MuxerPortCaps)

/* int ioctl(int fd,
             int request == MUXER_GET_PORT_CONNECTION_NAME,
             MuxerConnectionName *arg);
*/
#define MUXER_GET_PORT_CONNECTION_NAME         (int)CDI_IORW_T(CDI_ENCODERS_ID, (CDI_DEV_MUXER_BASE+6U), MuxerConnectionName)

/* int ioctl(int fd,
             int request == MUXER_CONFIGURE,
             MuxerConfigure *config);
*/
#define MUXER_CONFIGURE                        (int)CDI_IOW_T(CDI_ENCODERS_ID, (CDI_DEV_MUXER_BASE+7U), MuxerConfigure)

/* int ioctl(int fd,
             int request == MUXER_ATTACH_SOURCE,
             MuxerAttachment *arg);
*/
#define MUXER_ATTACH_SOURCE                    (int)CDI_IOW_T(CDI_ENCODERS_ID, (CDI_DEV_MUXER_BASE+8U), MuxerAttachment)

/* int ioctl(int fd,
             int request == MUXER_DETACH_SOURCE,
             uint8_t *port);
*/
#define MUXER_DETACH_SOURCE                    (int)CDI_IOW_T(CDI_ENCODERS_ID, (CDI_DEV_MUXER_BASE+9U), uint8_t)

/* int ioctl(int fd,
             int request == MUXER_ATTACH_ES_SOURCE,
             MuxerESAttachment *arg);
*/
#define MUXER_ATTACH_ES_SOURCE                 (int)CDI_IOW_T(CDI_ENCODERS_ID, (CDI_DEV_MUXER_BASE+10U), MuxerESAttachment)

/* int ioctl(int fd,
             int request == MUXER_DETACH_ES_SOURCE,
             DeviceInstance *esfilterInstance);
*/
#define MUXER_DETACH_ES_SOURCE                 (int)CDI_IOW_T(CDI_ENCODERS_ID, (CDI_DEV_MUXER_BASE+11U), DeviceInstance)

/* int ioctl(int fd,
             int request == MUXER_START);
*/
#define MUXER_START                            (int)CDI_IO(CDI_ENCODERS_ID, (CDI_DEV_MUXER_BASE+12U))

/* int ioctl(int fd,
             int request == MUXER_STOP);
*/
#define MUXER_STOP                             (int)CDI_IO(CDI_ENCODERS_ID, (CDI_DEV_MUXER_BASE+13U))

/* int ioctl(int fd,
             int request == MUXER_FORCE_STOP);
*/
#define MUXER_FORCE_STOP                       (int)CDI_IO(CDI_ENCODERS_ID, (CDI_DEV_MUXER_BASE+14U))

#endif
/* End of File. */
