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
CDI header file for the hddac device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_HDDAC_H__
#define __NDS_CDI_HDDAC_H__

/* THIS DEVICE HAS BEEN OBSOLETED, as of CDI [version 2] Issue 6

 All definitions within this file are obsolete.
*/

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <avoutputcommon.h>

/* Definitions and types. */
/* HDDAC OutputFormat definitions. */
#define HDDAC_OUTPUT_FORMAT_YCbCr    (0x01U)
#define HDDAC_OUTPUT_FORMAT_RGB      (0x02U)

/* HDDAC ColourSpace definitions. */
#define HDDAC_COLOUR_SPACE_SMPTE_240M    (0x01U)
#define HDDAC_COLOUR_SPACE_ITU_601       (0x02U)
#define HDDAC_COLOUR_SPACE_ITU_709       (0x04U)

/* HDDAC CapVersion definitions. */
#define HDDAC_CAP_V0    (0x00000001U)
#define HDDAC_CAP_V1    (0x00000002U)

/* HDDACConfiguration structure */

/* Obsolete:
   The following definition for HDDACConfiguration is obsolete
   as of CDI [version 2] Issue 4.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct HDDACConfiguration_cdi
{
    uint32_t  standard;
    uint32_t  outputFormat;
    uint32_t  colourSpace;
    uint8_t   embeddedSynchro;
} HDDACConfiguration;

/* HDDACCapsEx structure */
typedef struct HDDACCapsEx_cdi
{
    uint32_t  version;
    void      *capability;
    uint32_t  capabilitySize;
} HDDACCapsEx;

/* HDDACCaps structure */

/* Obsolete:
   The following definition for HDDACCaps is obsolete
   as of CDI [version 2] Issue 4.
   The definition may be removed in a future version of the
   CDI specification and from this header file.
*/
typedef struct HDDACCaps_cdi
{
    uint32_t  standards;
    uint32_t  outputFormats;
    uint32_t  colourSpaces;
    uint8_t   blenderId;
} HDDACCaps;

typedef HDDACCaps HDDACCapsV0;

/* HDDACCapsV1 structure */
typedef struct HDDACCapsV1_cdi
{
    uint32_t  standards;
    uint32_t  outputFormats;
    uint32_t  colorSpaces;
    VBICaps   vbiCaps;
    uint8_t   numBlenderConnections;
} HDDACCapsV1;

/* HDDACConfigurationEx structure */
typedef struct HDDACConfigurationEx_cdi
{
    uint32_t  standard;
    uint32_t  outputFormat;
    uint32_t  colourSpace;
    uint8_t   embeddedSynchro;
    uint8_t   teletextStandard;
} HDDACConfigurationEx;


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == HDDAC_GET_CAPS,
             HDDACCaps *arg);
*/

/* Obsolete:
   The following definition for ioctl HDDAC_GET_CAPS
   is obsolete as of CDI [version 2] Issue 4.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define HDDAC_GET_CAPS                           (int)CDI_IOR_T(CDI_ANAOUTS_ID, (CDI_DEV_HDDAC_BASE+0U), HDDACCaps)

/* int ioctl(int fd,
             int request == HDDAC_CONFIGURE,
             HDDACConfiguration *arg);
*/

/* Obsolete:
   The following definition for ioctl HDDAC_CONFIGURE
   is obsolete as of CDI [version 2] Issue 4.
   The definition may be removed in a future version of the CDI specification
   and from this header file.
*/
#define HDDAC_CONFIGURE                          (int)CDI_IOW_T(CDI_ANAOUTS_ID, (CDI_DEV_HDDAC_BASE+1U), HDDACConfiguration)

/* int ioctl(int fd,
             int request == HDDAC_GET_BLENDER_CONNECTION_IDS,
             int *blenderConnectionIds);
*/
#define HDDAC_GET_BLENDER_CONNECTION_IDS         (int)CDI_IOR_I(CDI_ANAOUTS_ID, (CDI_DEV_HDDAC_BASE+2U))

/* int ioctl(int fd,
             int request == HDDAC_GET_CAPS_EX_VERSIONS,
             uint32_t *versions);
*/
#define HDDAC_GET_CAPS_EX_VERSIONS               (int)CDI_IOR_T(CDI_ANAOUTS_ID, (CDI_DEV_HDDAC_BASE+3U), uint32_t)

/* int ioctl(int fd,
             int request == HDDAC_GET_CAPS_EX,
             HDDACCapsEx *arg);
*/
#define HDDAC_GET_CAPS_EX                        (int)CDI_IORW_T(CDI_ANAOUTS_ID, (CDI_DEV_HDDAC_BASE+4U), HDDACCapsEx)

/* int ioctl(int fd,
             int request == HDDAC_ATTACH_BLENDER,
             uint8_t *blenderId);
*/
#define HDDAC_ATTACH_BLENDER                     (int)CDI_IOW_T(CDI_ANAOUTS_ID, (CDI_DEV_HDDAC_BASE+5U), uint8_t)

/* int ioctl(int fd,
             int request == HDDAC_CONFIGURE_EX,
             HDDACConfigurationEx *arg);
*/
#define HDDAC_CONFIGURE_EX                       (int)CDI_IOW_T(CDI_ANAOUTS_ID, (CDI_DEV_HDDAC_BASE+6U), HDDACConfigurationEx)

/* int ioctl(int fd,
             int request == HDDAC_VBI_CONTROL,
             VBIControl *arg);
*/
#define HDDAC_VBI_CONTROL                        (int)CDI_IOW_T(CDI_ANAOUTS_ID, (CDI_DEV_HDDAC_BASE+7U), VBIControl)

/* int ioctl(int fd,
             int request == HDDAC_VBI_INSERT_DATA,
             VBIData *arg);
*/
#define HDDAC_VBI_INSERT_DATA                    (int)CDI_IOW_T(CDI_ANAOUTS_ID, (CDI_DEV_HDDAC_BASE+8U), VBIData)

/* int ioctl(int fd,
             int request == HDDAC_SET_MACROVISION,
             MacrovisionWaveform *arg);
*/
#define HDDAC_SET_MACROVISION                    (int)CDI_IOW_T(CDI_ANAOUTS_ID, (CDI_DEV_HDDAC_BASE+9U), MacrovisionWaveform)

#endif
/* End of File. */
