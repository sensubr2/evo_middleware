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
CDI header file for the vbi encoder device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_VBI_H__
#define __NDS_CDI_VBI_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <common.h>

/* Definitions and types. */
/* Capabilities Versions definitions. */
#define VBI_CAP_V0    (0x00000001U)

/* Event Definitions definitions. */
#define VBI_EVENT_DATA_CONSUMED    (0x00000001U)

/* VbiAttachment structure */
typedef struct VbiAttachment_cdi
{
    uint8_t  dencId;
    uint8_t  inputIndex;
} VbiAttachment;

/* VbiLineData structure */
typedef struct VbiLineData_cdi
{
    uint16_t  line;
    uint8_t   *data;
} VbiLineData;

/* VbiCapsEx structure */
typedef struct VbiCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} VbiCapsEx;

/* VbiCapsV0 structure */
typedef struct VbiCapsV0_cdi
{
    uint32_t  features;
    uint8_t   numConnections;
    uint32_t  modulations;
} VbiCapsV0;

/* VbiLineConfigure structure */
typedef struct VbiLineConfigure_cdi
{
    uint16_t  line;
    uint32_t  modulation;
} VbiLineConfigure;

/* VbiConfigure structure */
typedef struct VbiConfigure_cdi
{
    uint16_t          numLines;
    VbiLineConfigure  *lines;
} VbiConfigure;

/* VbiControl structure */
typedef struct VbiControl_cdi
{
    uint32_t  modulation;
    uint8_t   control;
} VbiControl;

/* VbiFrameData structure */
typedef struct VbiFrameData_cdi
{
    uint16_t     numLines;
    VbiLineData  *lines;
} VbiFrameData;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == VBI_SUBSCRIBE_EVENTS,
             int eventMask);
*/
#define VBI_SUBSCRIBE_EVENTS             (int)CDI_IOW_I(CDI_ANAOUTS_ID, (CDI_DEV_VBI_BASE+0U))

/* int ioctl(int fd,
             int request == VBI_GET_EVENTS,
             int *events);
*/
#define VBI_GET_EVENTS                   (int)CDI_IOR_I(CDI_ANAOUTS_ID, (CDI_DEV_VBI_BASE+1U))

/* int ioctl(int fd,
             int request == VBI_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define VBI_GET_CAPS_EX_VERSIONS         (int)CDI_IOR_T(CDI_ANAOUTS_ID, (CDI_DEV_VBI_BASE+2U), uint32_t)

/* int ioctl(int fd,
             int request == VBI_GET_CAPS_EX,
             VbiCapsEx *arg);
*/
#define VBI_GET_CAPS_EX                  (int)CDI_IORW_T(CDI_ANAOUTS_ID, (CDI_DEV_VBI_BASE+3U), VbiCapsEx)

/* int ioctl(int fd,
             int request == VBI_GET_CONNECTION_IDS,
             VbiAttachment *arg);
*/
#define VBI_GET_CONNECTION_IDS           (int)CDI_IOR_T(CDI_ANAOUTS_ID, (CDI_DEV_VBI_BASE+4U), VbiAttachment)

/* int ioctl(int fd,
             int request == VBI_ATTACH,
             VbiAttachment *arg);
*/
#define VBI_ATTACH                       (int)CDI_IOW_T(CDI_ANAOUTS_ID, (CDI_DEV_VBI_BASE+5U), VbiAttachment)

/* int ioctl(int fd,
             int request == VBI_CONFIGURE_LINES,
             VbiConfigure *arg);
*/
#define VBI_CONFIGURE_LINES              (int)CDI_IOW_T(CDI_ANAOUTS_ID, (CDI_DEV_VBI_BASE+6U), VbiConfigure)

/* int ioctl(int fd,
             int request == VBI_CONTROL_MODULATION,
             VbiControl *arg);
*/
#define VBI_CONTROL_MODULATION           (int)CDI_IOW_T(CDI_ANAOUTS_ID, (CDI_DEV_VBI_BASE+7U), VbiControl)

/* int ioctl(int fd,
             int request == VBI_INSERT_PERSISTENT,
             VbiLineData *arg);
*/
#define VBI_INSERT_PERSISTENT            (int)CDI_IOW_T(CDI_ANAOUTS_ID, (CDI_DEV_VBI_BASE+8U), VbiLineData)

/* int ioctl(int fd,
             int request == VBI_INSERT_FRAME,
             VbiFrameData *arg);
*/
#define VBI_INSERT_FRAME                 (int)CDI_IOW_T(CDI_ANAOUTS_ID, (CDI_DEV_VBI_BASE+9U), VbiFrameData)

#endif
/* End of File. */
