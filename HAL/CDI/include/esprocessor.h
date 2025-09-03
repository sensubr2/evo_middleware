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
CDI header file for the elementary stream processor device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_ESPROCESSOR_H__
#define __NDS_CDI_ESPROCESSOR_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <common.h>
#include <cdi_sys_types.h>

/* Definitions and types. */
#ifndef _PTS_DEFINED_
#define _PTS_DEFINED_
typedef tag_PTS_do_not_use_in_client PTS;
#endif

/* Trigger Type definitions. */
#define ESPROCESSOR_TRIGGER_TYPE_IMMEDIATE               (0x00000000U)
#define ESPROCESSOR_TRIGGER_TYPE_PTS                     (0x00000001U)
#define ESPROCESSOR_TRIGGER_TYPE_SPLICE_DISCONTINUITY    (0x00000002U)
#define ESPROCESSOR_TRIGGER_TYPE_CANCEL                  (0x80000000U)

/* Notification Type definitions. */
#define ESPROCESSOR_NOTIFICATION_TYPE_PTS              (0x00000000U)
#define ESPROCESSOR_NOTIFICATION_TYPE_PROCESS_UNTIL    (0x00000001U)
#define ESPROCESSOR_NOTIFICATION_TYPE_PROCESS_FROM     (0x00000002U)
#define ESPROCESSOR_NOTIFICATION_TYPE_CANCEL           (0x80000000U)

/* EsProcessorTriggerDesc structure */
typedef struct EsProcessorTriggerDesc_cdi
{
    DeviceInstance  sourceElementaryFilter;
    uint32_t        notificationID;
    uint32_t        triggerType;
    PTS             triggerPTS;
    uint32_t        triggerPTSTolerance;
} EsProcessorTriggerDesc;

/* ES Processor Events definitions. */
#define ESPROCESSOR_EVENT_NOTIFICATION             (0x00000001U)
#define ESPROCESSOR_EVENT_NOTIFICATION_OVERFLOW    (0x00000002U)

/* Capabilities Versions definitions. */
#define ESPROCESSOR_CAP_V0    (0x00000001U)

/* EsProcessorCapsEx structure */
typedef struct EsProcessorCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} EsProcessorCapsEx;

/* EsProcessorCapsV0 structure */
typedef struct EsProcessorCapsV0_cdi
{
    uint32_t  features;
    uint16_t  numNotificationBlocksMax;
    uint8_t   numEsFilterConnectionsMax;
} EsProcessorCapsV0;

/* EsProcessorNotification structure */
typedef struct EsProcessorNotification_cdi
{
    uint32_t  notificationID;
    uint32_t  notificationType;
    PTS       notificationPTS;
    uint32_t  PTSTolerance;
} EsProcessorNotification;

/* EsProcessorDataBlock structure */
typedef struct EsProcessorDataBlock_cdi
{
    uint32_t  notificationType;
    uint32_t  notificationID;
    PTS       notifyingPTS;
} EsProcessorDataBlock;

/* EsProcessorReadDataBlocks structure */
typedef struct EsProcessorReadDataBlocks_cdi
{
    uint32_t              numDataBlocksToRead;
    EsProcessorDataBlock  *dataBlocks;
    uint32_t              numDataBlocksReturned;
} EsProcessorReadDataBlocks;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == ESPROCESSOR_SUBSCRIBE_EVENTS,
             int eventMask);
*/
#define ESPROCESSOR_SUBSCRIBE_EVENTS             (int)CDI_IOW_I(CDI_ESPROC_ID, (CDI_DEV_ESPROC_BASE+0U))

/* int ioctl(int fd,
             int request == ESPROCESSOR_GET_EVENTS,
             int *events);
*/
#define ESPROCESSOR_GET_EVENTS                   (int)CDI_IOR_I(CDI_ESPROC_ID, (CDI_DEV_ESPROC_BASE+1U))

/* int ioctl(int fd,
             int request == ESPROCESSOR_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define ESPROCESSOR_GET_CAPS_EX_VERSIONS         (int)CDI_IOR_T(CDI_ESPROC_ID, (CDI_DEV_ESPROC_BASE+2U), uint32_t)

/* int ioctl(int fd,
             int request == ESPROCESSOR_GET_CAPS_EX,
             EsProcessorCapsEx *arg);
*/
#define ESPROCESSOR_GET_CAPS_EX                  (int)CDI_IORW_T(CDI_ESPROC_ID, (CDI_DEV_ESPROC_BASE+3U), EsProcessorCapsEx)

/* int ioctl(int fd,
             int request == ESPROCESSOR_ATTACH_SINK,
             DeviceName *sinkDevice);
*/
#define ESPROCESSOR_ATTACH_SINK                  (int)CDI_IOW_T(CDI_ESPROC_ID, (CDI_DEV_ESPROC_BASE+4U), DeviceName)

/* int ioctl(int fd,
             int request == ESPROCESSOR_SELECT_SOURCE,
             DeviceInstance *sourceElementaryFilter);
*/
#define ESPROCESSOR_SELECT_SOURCE                (int)CDI_IOW_T(CDI_ESPROC_ID, (CDI_DEV_ESPROC_BASE+5U), DeviceInstance)

/* int ioctl(int fd,
             int request == ESPROCESSOR_PROCESS_UNTIL,
             EsProcessorTriggerDesc *arg);
*/
#define ESPROCESSOR_PROCESS_UNTIL                (int)CDI_IOW_T(CDI_ESPROC_ID, (CDI_DEV_ESPROC_BASE+6U), EsProcessorTriggerDesc)

/* int ioctl(int fd,
             int request == ESPROCESSOR_PROCESS_FROM,
             EsProcessorTriggerDesc *arg);
*/
#define ESPROCESSOR_PROCESS_FROM                 (int)CDI_IOW_T(CDI_ESPROC_ID, (CDI_DEV_ESPROC_BASE+7U), EsProcessorTriggerDesc)

/* int ioctl(int fd,
             int request == ESPROCESSOR_SET_NOTIFICATION,
             EsProcessorNotification *arg);
*/
#define ESPROCESSOR_SET_NOTIFICATION             (int)CDI_IOW_T(CDI_ESPROC_ID, (CDI_DEV_ESPROC_BASE+8U), EsProcessorNotification)

/* int ioctl(int fd,
             int request == ESPROCESSOR_READ_NOTIFICATIONS,
             EsProcessorReadDataBlocks *arg);
*/
#define ESPROCESSOR_READ_NOTIFICATIONS           (int)CDI_IORW_T(CDI_ESPROC_ID, (CDI_DEV_ESPROC_BASE+9U), EsProcessorReadDataBlocks)

/* int ioctl(int fd,
             int request == ESPROCESSOR_RESET);
*/
#define ESPROCESSOR_RESET                        (int)CDI_IO(CDI_ESPROC_ID, (CDI_DEV_ESPROC_BASE+10U))

#endif
/* End of File. */
