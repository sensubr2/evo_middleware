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
CDI header file for the segmented display device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_FPSEGMENTEDDISPLAY_H__
#define __NDS_CDI_FPSEGMENTEDDISPLAY_H__

/* Include the platform-specific IOCTL macros. */
#include <common_ioctl.h>
#include <cdi_stdint.h>

/* Definitions and types. */
/* FPSegmentedDisplay Type definitions. */
#define FP_SEGMENTED_DISPLAY_TYPE_SEVEN_SEGMENT                    (0x00000001U)
#define FP_SEGMENTED_DISPLAY_TYPE_ELEVEN_SEGMENT                   (0x00000002U)
#define FP_SEGMENTED_DISPLAY_TYPE_FOURTEEN_SEGMENT                 (0x00000004U)
#define FP_SEGMENTED_DISPLAY_TYPE_SIXTEEN_SEGMENT                  (0x00000008U)
#define FP_SEGMENTED_DISPLAY_TYPE_SEVEN_SEGMENT_NO_SEPARATOR       (0x00000010U)
#define FP_SEGMENTED_DISPLAY_TYPE_ELEVEN_SEGMENT_NO_SEPARATOR      (0x00000020U)
#define FP_SEGMENTED_DISPLAY_TYPE_FOURTEEN_SEGMENT_NO_SEPARATOR    (0x00000040U)
#define FP_SEGMENTED_DISPLAY_TYPE_SIXTEEN_SEGMENT_NO_SEPARATOR     (0x00000080U)
#define FP_SEGMENTED_DISPLAY_TYPE_SEPARATOR                        (0x01000000U)

/* FPSegmentedDisplayCaps structure */
typedef struct FPSegmentedDisplayCaps_cdi
{
    uint32_t  unitType;
    uint32_t  numUnits;
} FPSegmentedDisplayCaps;

/* FPSegmentedDisplay Segment definitions. */
#define FP_SEGMENTED_DISPLAY_SEGMENT_A            (0x00000001U)
#define FP_SEGMENTED_DISPLAY_SEGMENT_B            (0x00000002U)
#define FP_SEGMENTED_DISPLAY_SEGMENT_C            (0x00000004U)
#define FP_SEGMENTED_DISPLAY_SEGMENT_D            (0x00000008U)
#define FP_SEGMENTED_DISPLAY_SEGMENT_E            (0x00000010U)
#define FP_SEGMENTED_DISPLAY_SEGMENT_F            (0x00000020U)
#define FP_SEGMENTED_DISPLAY_SEGMENT_G            (0x00000040U)
#define FP_SEGMENTED_DISPLAY_SEGMENT_H            (0x00000080U)
#define FP_SEGMENTED_DISPLAY_SEGMENT_I            (0x00000100U)
#define FP_SEGMENTED_DISPLAY_SEGMENT_J            (0x00000200U)
#define FP_SEGMENTED_DISPLAY_SEGMENT_K            (0x00000400U)
#define FP_SEGMENTED_DISPLAY_SEGMENT_L            (0x00000800U)
#define FP_SEGMENTED_DISPLAY_SEGMENT_M            (0x00001000U)
#define FP_SEGMENTED_DISPLAY_SEGMENT_N            (0x00002000U)
#define FP_SEGMENTED_DISPLAY_SEGMENT_O            (0x00004000U)
#define FP_SEGMENTED_DISPLAY_SEGMENT_P            (0x00008000U)
#define FP_SEGMENTED_DISPLAY_SEGMENT_SEPARATOR    (0x80000000U)

/* FPSegmentedDisplayControl structure */
typedef struct FPSegmentedDisplayControl_cdi
{
    uint32_t  firstUnitIndex;
    uint32_t  lastUnitIndex;
    uint32_t  *segments;
} FPSegmentedDisplayControl;

/* FPSegmentedDisplay Luminosity definitions. */
#define FP_SEGMENTED_DISPLAY_LUMINOSITY_OFF       (0U)
#define FP_SEGMENTED_DISPLAY_LUMINOSITY_NORMAL    (1U)
#define FP_SEGMENTED_DISPLAY_LUMINOSITY_LOW       (2U)
#define FP_SEGMENTED_DISPLAY_LUMINOSITY_HIGH      (3U)


/* IOCTL functions. */

/* int ioctl(int fd,
             int request == FP_SEGMENTED_DISPLAY_GET_CAPS,
             FPSegmentedDisplayCaps *arg);
*/
#define FP_SEGMENTED_DISPLAY_GET_CAPS                   (int)CDI_IOR_T(CDI_USROUTP_ID, (CDI_DEV_FPSEG_BASE+0U), FPSegmentedDisplayCaps)

/* int ioctl(int fd,
             int request == FP_SEGMENTED_DISPLAY_CONTROL,
             FPSegmentedDisplayControl *arg);
*/
#define FP_SEGMENTED_DISPLAY_CONTROL                    (int)CDI_IOW_T(CDI_USROUTP_ID, (CDI_DEV_FPSEG_BASE+1U), FPSegmentedDisplayControl)

/* int ioctl(int fd,
             int request == FP_SEGMENTED_DISPLAY_LUMINOSITY_CONTROL,
             int arg);
*/
#define FP_SEGMENTED_DISPLAY_LUMINOSITY_CONTROL         (int)CDI_IOW_I(CDI_USROUTP_ID, (CDI_DEV_FPSEG_BASE+2U))

#endif
/* End of File. */
