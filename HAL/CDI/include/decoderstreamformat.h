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
CDI header file for the video and image decoding device.
This file is immutable. Do not edit.
*/

#ifndef __NDS_CDI_DECODERSTREAMFORMAT_H__
#define __NDS_CDI_DECODERSTREAMFORMAT_H__

#include <common.h>

/* Definitions and types. */
/* Decoder DisplayAspectRatio definitions. */
#define DECODER_DISPLAY_ASPECT_RATIO_4_3      (2U)
#define DECODER_DISPLAY_ASPECT_RATIO_16_9     (3U)
#define DECODER_DISPLAY_ASPECT_RATIO_221_1    (4U)

/* Decoder SampleAspectRatio definitions. */
#define DECODER_SAMPLE_ASPECT_RATIO_UNSPECIFIED    (0U)
#define DECODER_SAMPLE_ASPECT_RATIO_1_1            (1U)
#define DECODER_SAMPLE_ASPECT_RATIO_12_11          (2U)
#define DECODER_SAMPLE_ASPECT_RATIO_10_11          (3U)
#define DECODER_SAMPLE_ASPECT_RATIO_16_11          (4U)
#define DECODER_SAMPLE_ASPECT_RATIO_40_33          (5U)
#define DECODER_SAMPLE_ASPECT_RATIO_24_11          (6U)
#define DECODER_SAMPLE_ASPECT_RATIO_20_11          (7U)
#define DECODER_SAMPLE_ASPECT_RATIO_32_11          (8U)
#define DECODER_SAMPLE_ASPECT_RATIO_80_33          (9U)
#define DECODER_SAMPLE_ASPECT_RATIO_18_11          (10U)
#define DECODER_SAMPLE_ASPECT_RATIO_15_11          (11U)
#define DECODER_SAMPLE_ASPECT_RATIO_64_33          (12U)
#define DECODER_SAMPLE_ASPECT_RATIO_160_99         (13U)
#define DECODER_SAMPLE_ASPECT_RATIO_4_3            (14U)
#define DECODER_SAMPLE_ASPECT_RATIO_3_2            (15U)
#define DECODER_SAMPLE_ASPECT_RATIO_2_1            (16U)
#define DECODER_SAMPLE_ASPECT_RATIO_EXTENDED       (255U)

/* Decoder ScanType definitions. */
#define DECODER_SCAN_TYPE_UNKNOWN        (0U)
#define DECODER_SCAN_TYPE_PROGRESSIVE    (1U)
#define DECODER_SCAN_TYPE_INTERLACED     (2U)

/* Pel Aspect Ratio (PAR) definitions. */
#define DECODER_PEL_ASPECT_RATIO_UNSPECIFIED    (0x00U)
#define DECODER_PEL_ASPECT_RATIO_1_0000         (0x01U)
#define DECODER_PEL_ASPECT_RATIO_0_6735         (0x02U)
#define DECODER_PEL_ASPECT_RATIO_0_7031         (0x03U)
#define DECODER_PEL_ASPECT_RATIO_0_7615         (0x04U)
#define DECODER_PEL_ASPECT_RATIO_0_8055         (0x05U)
#define DECODER_PEL_ASPECT_RATIO_0_8437         (0x06U)
#define DECODER_PEL_ASPECT_RATIO_0_8935         (0x07U)
#define DECODER_PEL_ASPECT_RATIO_0_9157         (0x08U)
#define DECODER_PEL_ASPECT_RATIO_0_9815         (0x09U)
#define DECODER_PEL_ASPECT_RATIO_1_0255         (0x0AU)
#define DECODER_PEL_ASPECT_RATIO_1_0695         (0x0BU)
#define DECODER_PEL_ASPECT_RATIO_1_0950         (0x0CU)
#define DECODER_PEL_ASPECT_RATIO_1_1575         (0x0DU)
#define DECODER_PEL_ASPECT_RATIO_1_2015         (0x0EU)

#endif
/* End of File. */
