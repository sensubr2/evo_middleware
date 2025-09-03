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
CDI header file for the emm device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_NSKEMMFILTER_H__
#define __NDS_CDI_NSKEMMFILTER_H__

/* Include the platform-specific IOCTL macros. */
#include <cdi_stdint.h>
#include <common_ioctl.h>
#include <nsk_ioctl.h>
#include <common.h>

/* Definitions and types. */
/* EMM Events definitions. */
#define NSKEMM_EVENT_DATA_DISCARDED    (0x00000001U)
#define NSKEMM_EVENT_EMM_READY         (0x00000002U)

/* Capabilities Versions definitions. */
#define NSKEMM_CAP_V0    (0x00000001U)

/* NskEmmCapsEx structure */
typedef struct NskEmmCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} NskEmmCapsEx;

/* NskEmmCapsV0 structure */
typedef struct NskEmmCapsV0_cdi
{
    uint32_t  features;
    uint16_t  numEmmsMax;
} NskEmmCapsV0;

/* Address Register Group Labels definitions. */
#define NSKEMM_ADDRESS_REGISTER_00    (0U)
#define NSKEMM_ADDRESS_REGISTER_01    (1U)
#define NSKEMM_ADDRESS_REGISTER_10    (2U)
#define NSKEMM_ADDRESS_REGISTER_11    (3U)

/* EMM Table ID Filtering Modes definitions. */
#define NSKEMM_MODE_DISABLE_TID       (0U)
#define NSKEMM_MODE_ENABLE_TID        (1U)
#define NSKEMM_MODE_ENABLE_TID_NDS    (2U)

/* NskEmmFilterDefinition structure */
typedef struct NskEmmFilterDefinition_cdi
{
    uint8_t  address[4];
    uint8_t  mask[4];
    uint8_t  registerLabel;
} NskEmmFilterDefinition;

/* NskEmmFilter structure */
typedef struct NskEmmFilter_cdi
{
    uint8_t                 tableId[16];
    uint8_t                 tableIdFlag[16];
    NskEmmFilterDefinition  filterDefinition[8];
    uint8_t                 numFilterDefs;
} NskEmmFilter;

/* NskEmmData structure */
typedef struct NskEmmData_cdi
{
    uint8_t  emm[180];
} NskEmmData;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == NSKEMM_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define NSKEMM_GET_CAPS_EX_VERSIONS          (int)CDI_IOR_T(CDI_NSK_ID, (CDI_DEV_NSKEMM_BASE+0U), uint32_t)

/* int ioctl(int fd,
             int request == NSKEMM_GET_CAPS_EX,
             NskEmmCapsEx *arg);
*/
#define NSKEMM_GET_CAPS_EX                   (int)CDI_IORW_T(CDI_NSK_ID, (CDI_DEV_NSKEMM_BASE+1U), NskEmmCapsEx)

/* int ioctl(int fd,
             int request == NSKEMM_START);
*/
#define NSKEMM_START                         (int)CDI_IO(CDI_NSK_ID, (CDI_DEV_NSKEMM_BASE+2U))

/* int ioctl(int fd,
             int request == NSKEMM_STOP);
*/
#define NSKEMM_STOP                          (int)CDI_IO(CDI_NSK_ID, (CDI_DEV_NSKEMM_BASE+3U))

/* int ioctl(int fd,
             int request == NSKEMM_SET_BUFFER_SIZE,
             uint16_t *numEmms);
*/
#define NSKEMM_SET_BUFFER_SIZE               (int)CDI_IOW_T(CDI_NSK_ID, (CDI_DEV_NSKEMM_BASE+4U), uint16_t)

/* int ioctl(int fd,
             int request == NSKEMM_ATTACH_SOURCE,
             DeviceName *source);
*/
#define NSKEMM_ATTACH_SOURCE                 (int)CDI_IOW_T(CDI_NSK_ID, (CDI_DEV_NSKEMM_BASE+5U), DeviceName)

/* int ioctl(int fd,
             int request == NSKEMM_SUBSCRIBE_EVENTS,
             int events);
*/
#define NSKEMM_SUBSCRIBE_EVENTS              (int)CDI_IOW_I(CDI_NSK_ID, (CDI_DEV_NSKEMM_BASE+6U))

/* int ioctl(int fd,
             int request == NSKEMM_GET_EVENTS,
             int *events);
*/
#define NSKEMM_GET_EVENTS                    (int)CDI_IOR_I(CDI_NSK_ID, (CDI_DEV_NSKEMM_BASE+7U))

/* int ioctl(int fd,
             int request == NSKEMM_SET_FILTER,
             NskEmmFilter *params);
*/
#define NSKEMM_SET_FILTER                    (int)CDI_IOW_T(CDI_NSK_ID, (CDI_DEV_NSKEMM_BASE+8U), NskEmmFilter)

/* int ioctl(int fd,
             int request == NSKEMM_GET_EMM,
             NskEmmData *data);
*/
#define NSKEMM_GET_EMM                       (int)CDI_IOR_T(CDI_NSK_ID, (CDI_DEV_NSKEMM_BASE+9U), NskEmmData)

/* int ioctl(int fd,
             int request == NSKEMM_CHOOSE_CMCHANNEL_PATH,
             uint8_t *path);
*/
#define NSKEMM_CHOOSE_CMCHANNEL_PATH         (int)CDI_IOW_T(CDI_NSK_ID, (CDI_DEV_NSKEMM_BASE+10U), uint8_t)

#endif
/* End of File. */
