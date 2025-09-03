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
CDI header file for the audio volume leveller device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_AUDIOVOLUMELEVELLER_H__
#define __NDS_CDI_AUDIOVOLUMELEVELLER_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <cdi_stdint.h>
#include <common.h>

/* Definitions and types. */
/* Capabilities Version definitions. */
#define AUDIO_VOLUMELEVELLER_CAP_V0    (0x00000001U)

/* AudioVolumeLevellerCapsEx structure */
typedef struct AudioVolumeLevellerCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} AudioVolumeLevellerCapsEx;

/* AudioVolumeLevellerCapsV0 structure */
typedef struct AudioVolumeLevellerCapsV0_cdi
{
    uint32_t  features;
    uint32_t  numSourceConnections;
    int16_t   inputLevelMax;
    uint16_t  inputLevelStep;
    int16_t   outputLevelMax;
    uint16_t  outputLevelStep;
} AudioVolumeLevellerCapsV0;

/* AudioVolumeLevellerConfiguration structure */
typedef struct AudioVolumeLevellerConfiguration_cdi
{
    int16_t  inputVolumeLevel;
    int16_t  outputVolumeLevel;
} AudioVolumeLevellerConfiguration;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == AUDIO_VOLUMELEVELLER_GET_CONNECTION_NAME,
             ConnectionName *name);
*/
#define AUDIO_VOLUMELEVELLER_GET_CONNECTION_NAME          (int)CDI_IORW_T(CDI_AUDPOPRO_ID, (CDI_DEV_AUD_LEV_BASE+0U), ConnectionName)

/* int ioctl(int fd,
             int request == AUDIO_VOLUMELEVELLER_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define AUDIO_VOLUMELEVELLER_GET_CAPS_EX_VERSIONS         (int)CDI_IOR_T(CDI_AUDPOPRO_ID, (CDI_DEV_AUD_LEV_BASE+1U), uint32_t)

/* int ioctl(int fd,
             int request == AUDIO_VOLUMELEVELLER_GET_CAPS_EX,
             AudioVolumeLevellerCapsEx *arg);
*/
#define AUDIO_VOLUMELEVELLER_GET_CAPS_EX                  (int)CDI_IORW_T(CDI_AUDPOPRO_ID, (CDI_DEV_AUD_LEV_BASE+2U), AudioVolumeLevellerCapsEx)

/* int ioctl(int fd,
             int request == AUDIO_VOLUMELEVELLER_ATTACH_SOURCE,
             DeviceName *arg);
*/
#define AUDIO_VOLUMELEVELLER_ATTACH_SOURCE                (int)CDI_IOW_T(CDI_AUDPOPRO_ID, (CDI_DEV_AUD_LEV_BASE+3U), DeviceName)

/* int ioctl(int fd,
             int request == AUDIO_VOLUMELEVELLER_CONFIGURE,
             AudioVolumeLevellerConfiguration *config);
*/
#define AUDIO_VOLUMELEVELLER_CONFIGURE                    (int)CDI_IOW_T(CDI_AUDPOPRO_ID, (CDI_DEV_AUD_LEV_BASE+4U), AudioVolumeLevellerConfiguration)

/* int ioctl(int fd,
             int request == AUDIO_VOLUMELEVELLER_LEVEL_CONTROL,
             int enable);
*/
#define AUDIO_VOLUMELEVELLER_LEVEL_CONTROL                (int)CDI_IOW_I(CDI_AUDPOPRO_ID, (CDI_DEV_AUD_LEV_BASE+5U))

#endif
/* End of File. */
