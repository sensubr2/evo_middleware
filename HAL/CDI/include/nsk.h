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
CDI header file for the nsk device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_NSK_H__
#define __NDS_CDI_NSK_H__

/* Include the platform-specific IOCTL macros. */
#include <cdi_stdint.h>
#include <common_ioctl.h>
#include <nsk_ioctl.h>
#include <common.h>

/* Definitions and types. */
/* Capabilities Versions definitions. */
#define NSK_CAP_V0    (0x00000001U)

/* NSK Events definitions. */
#define NSK_EVENT_STANDARD    (0x00000001U)

/* NSKData32Block structure */
typedef struct NSKData32Block_cdi
{
    uint32_t  offset;
    uint32_t  length;
    uint32_t  *buffer;
} NSKData32Block;

/* NSKData8Block structure */
typedef struct NSKData8Block_cdi
{
    uint32_t  offset;
    uint32_t  length;
    uint8_t   *buffer;
} NSKData8Block;

/* NSKCapsEx structure */
typedef struct NSKCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} NSKCapsEx;

/* NSK Device Feature definitions. */
#define NSK_FEATURE_NSK_2_1                            (0x00000001U)
#define NSK_FEATURE_NV_COUNTER                         (0x00000002U)
#define NSK_FEATURE_WRITE_OTP_KEY                      (0x00000004U)
#define NSK_FEATURE_ONE_SHOT_BITS                      (0x00000008U)
#define NSK_FEATURE_INDEPENDENT_UPPER_LOWER_SCB_OUT    (0x00000010U)

/* NSKCapsV0 structure */
typedef struct NSKCapsV0_cdi
{
    uint32_t  features;
} NSKCapsV0;

/* NSKEventEx structure */
typedef struct NSKEventEx_cdi
{
    uint32_t  acpuInt;
    uint32_t  acpuError;
} NSKEventEx;

/* NSKExecCommand structure */
typedef struct NSKExecCommand_cdi
{
    uint32_t       command;
    uint32_t       control;
    NSKData8Block  data;
} NSKExecCommand;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == NSK_SUBSCRIBE_EVENTS,
             int eventMask);
*/
#define NSK_SUBSCRIBE_EVENTS               (int)CDI_IOW_I(CDI_NSK_ID, (CDI_DEV_NSKNSK_BASE+0U))

/* int ioctl(int fd,
             int request == NSK_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define NSK_GET_CAPS_EX_VERSIONS           (int)CDI_IOR_T(CDI_NSK_ID, (CDI_DEV_NSKNSK_BASE+1U), uint32_t)

/* int ioctl(int fd,
             int request == NSK_GET_CAPS_EX,
             NSKCapsEx *arg);
*/
#define NSK_GET_CAPS_EX                    (int)CDI_IORW_T(CDI_NSK_ID, (CDI_DEV_NSKNSK_BASE+2U), NSKCapsEx)

/* int ioctl(int fd,
             int request == NSK_GET_EVENT_EX,
             NSKEventEx *event);
*/
#define NSK_GET_EVENT_EX                   (int)CDI_IOR_T(CDI_NSK_ID, (CDI_DEV_NSKNSK_BASE+3U), NSKEventEx)

/* int ioctl(int fd,
             int request == NSK_ACKNOWLEDGE_KTE);
*/
#define NSK_ACKNOWLEDGE_KTE                (int)CDI_IO(CDI_NSK_ID, (CDI_DEV_NSKNSK_BASE+4U))

/* int ioctl(int fd,
             int request == NSK_READ_DATA32,
             NSKData32Block *data);
*/
#define NSK_READ_DATA32                    (int)CDI_IORW_T(CDI_NSK_ID, (CDI_DEV_NSKNSK_BASE+5U), NSKData32Block)

/* int ioctl(int fd,
             int request == NSK_WRITE_DATA32,
             NSKData32Block *data);
*/
#define NSK_WRITE_DATA32                   (int)CDI_IOW_T(CDI_NSK_ID, (CDI_DEV_NSKNSK_BASE+6U), NSKData32Block)

/* int ioctl(int fd,
             int request == NSK_READ_DATA8,
             NSKData8Block *data);
*/
#define NSK_READ_DATA8                     (int)CDI_IORW_T(CDI_NSK_ID, (CDI_DEV_NSKNSK_BASE+7U), NSKData8Block)

/* int ioctl(int fd,
             int request == NSK_WRITE_DATA8,
             NSKData8Block *data);
*/
#define NSK_WRITE_DATA8                    (int)CDI_IOW_T(CDI_NSK_ID, (CDI_DEV_NSKNSK_BASE+8U), NSKData8Block)

/* int ioctl(int fd,
             int request == NSK_CONFIGURATION_COMPLETE,
             uint32_t *reserved);
*/
#define NSK_CONFIGURATION_COMPLETE         (int)CDI_IOW_T(CDI_NSK_ID, (CDI_DEV_NSKNSK_BASE+9U), uint32_t)

/* int ioctl(int fd,
             int request == NSK_EXECUTE_COMMAND,
             NSKExecCommand *arg);
*/
#define NSK_EXECUTE_COMMAND                (int)CDI_IOW_T(CDI_NSK_ID, (CDI_DEV_NSKNSK_BASE+10U), NSKExecCommand)

/* int ioctl(int fd,
             int request == NSK_INCREMENT_NV_COUNTER);
*/
#define NSK_INCREMENT_NV_COUNTER           (int)CDI_IO(CDI_NSK_ID, (CDI_DEV_NSKNSK_BASE+11U))

/* int ioctl(int fd,
             int request == NSK_WRITE_OTP_KEY,
             DescriptorList *descs);
*/
#define NSK_WRITE_OTP_KEY                  (int)CDI_IOW_T(CDI_NSK_ID, (CDI_DEV_NSKNSK_BASE+12U), DescriptorList)

/* int ioctl(int fd,
             int request == NSK_SET_ONE_SHOT_BITS,
             uint32_t *bits);
*/
#define NSK_SET_ONE_SHOT_BITS              (int)CDI_IOW_T(CDI_NSK_ID, (CDI_DEV_NSKNSK_BASE+13U), uint32_t)

#endif
/* End of File. */
