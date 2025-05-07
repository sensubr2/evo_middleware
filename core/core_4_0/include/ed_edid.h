/*****************************************************************************
*  Copyright (c) 2005  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  A3
*  Task/Module Name    :  EDID structure handling
*  File Name           :  ed_edid.h
*  Author              :  Rich Meston
*  Originated          :  08/02/2005
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   srilakshmir  $$Date:   Mar 07 2007 20:12:00  $
*
******************************************************************************/

#ifndef EDID_H_INCLUDED
#define EDID_H_INCLUDED

#define EDID_TAG                    0x00

#define EEDID_BLOCK_SIZE            128
#define EDID_HEADER_SIZE            8
#define NO_OF_STD_TIMING_DESC       8
#define DETAILED_TIMING_DESC_SIZE   18

/* Definition of a structure to hold an EDID block - 128 bytes buffer with field mapping */
typedef struct {
	union {
		UBYTE _buffer[EEDID_BLOCK_SIZE];

        struct {
			/* Header */
            UBYTE header[EDID_HEADER_SIZE];

			/* Vendor / Product Information */
			UBYTE id_manufacturer_id[2];
			UBYTE id_product_code[2];
			UBYTE id_serial_number[4];
			UBYTE week_of_manufacture;
			UBYTE year_of_manufacture;

			/* EDID Structure Version / Revision */
			UBYTE version_no;
			UBYTE revision_no;

            /* Basic Display Parameters / Features */
            UBYTE video_input_definition;
            UBYTE max_horiz_image_size;
            UBYTE max_vert_image_size;
            UBYTE gamma;
            UBYTE feature_support;

            /* Color Characteristics */
            UBYTE rg_low;
            UBYTE bw_low;
            UBYTE red_x;
            UBYTE red_y;
            UBYTE green_x;
            UBYTE green_y;
            UBYTE blue_x;
            UBYTE blue_y;
            UBYTE white_x;
            UBYTE white_y;

            /* Established Timings */
            UBYTE est_timings[2];
            UBYTE man_rsvd_timings;

            /* Standard Timing Identification */
            UBYTE std_timing_id[NO_OF_STD_TIMING_DESC][2];

            /* Detailed Timing Descriptions */
            UBYTE detailed_timing_desc[4][DETAILED_TIMING_DESC_SIZE];

            /* Extension Flag */
            UBYTE extension_flag;

            /* Checksum */
            UBYTE checksum;
        } fields;
    } block;
} EDID_BLOCK;

/* Aspect Ratio Definitions */
typedef enum {
    AR_16_TO_10,
    AR_4_TO_3,
    AR_5_TO_4,
    AR_16_TO_9
} EDID_ASPECT_RATIO;

/* Holds an X/Y point (used for colour-space location) */
typedef struct xypoint {
    float x;
    float y;
} XYPOINT;

/* Chromaticity locations */
typedef struct edid_chroma {
    XYPOINT red;
    XYPOINT green;
    XYPOINT blue;
    XYPOINT white;
} EDID_CHROMA;

/* Decoded Standard Timing Information */
typedef struct edid_std_timing {
    BOOLEAN valid;
    USHORT horiz_active_pixels;
    EDID_ASPECT_RATIO aspect_ratio;
    UBYTE refresh_rate;
} EDID_STANDARD_TIMING;

/* Decoded Detailed Timing Information */
typedef struct edid_detailed_timing {
    ULONG   pixel_clock;
    USHORT  horiz_active;
    USHORT  horiz_blanking;
    USHORT  vert_active;
    USHORT  vert_blanking;
    USHORT  horiz_sync_offset;
    USHORT  horiz_sync_width;
    UBYTE   vert_sync_offset;
    UBYTE   vert_sync_width;
    USHORT  horiz_image_size;
    USHORT  vert_image_size;
    UBYTE   horiz_border;
    UBYTE   vert_border;
    BOOLEAN interlaced;
} EDID_DETAILED_TIMING;

/* Decoded Detailed Timing Descriptor - Monitor Range Limits */
typedef struct edid_td_range_limits {
    UBYTE min_vert_rate;
    UBYTE max_vert_rate;
    UBYTE min_horiz_rate;
    UBYTE max_horiz_rate;
    USHORT max_pixel_clock;

    /* Secondary Generalised Timing Formula parameters */
    BOOLEAN secondary_gtf;
    USHORT start_freq;
    float C;
    USHORT M;
    UBYTE K;
    float J;
} EDID_TD_RANGE_LIMITS;

/* CEA-861-B Short Audio Descriptor audio format codes.  */
typedef enum
{
    EDID_AUDIO_LINEAR_PCM= 1,
    EDID_AUDIO_AC3,
    EDID_AUDIO_MPEG1,
    EDID_AUDIO_MP3,
    EDID_AUDIO_MPEG2,
    EDID_AUDIO_AAC,
    EDID_AUDIO_DTS,
    EDID_AUDIO_ATRAC,   /* Adaptive Transform Acoustic Coding */
    EDID_AUDIO_SACD,    /* Super Audio CDs - Added this field to maintain the enum values according to spec.*/
    EDID_AUDIO_AC3_PLUS
} EDID_AUDIO_FORMAT;

typedef struct edid_sad
{
    EDID_AUDIO_FORMAT format;
    UBYTE nrChannels;
    UBYTE maxBitRateDividedBy8kHz;
    UBYTE nrBits;
} EDID_SAD;

/* Function Prototypes */
BOOLEAN EDID_CheckBlockChecksum(const UBYTE *block);
BOOLEAN EDID_CheckBlock(const EDID_BLOCK *block);
void    EDID_Eisa3IDToString(const UBYTE *eisa_3_id, char *id_string);
void    EDID_ExtractChromaticity(const EDID_BLOCK *block, EDID_CHROMA *chroma);
void    EDID_DecodeStdTimingIDs(const EDID_BLOCK *block, EDID_STANDARD_TIMING *timing);
BOOLEAN EDID_QryDetailedTimingDesc(const UBYTE *detailed_timing);
void    EDID_DecodeDetailedTiming(const UBYTE *detailed_timing, EDID_DETAILED_TIMING *timing);
UBYTE   EDID_GetTimingDescType(const UBYTE *detailed_timing);
void    EDID_TD_GetASCIIString(const UBYTE *desc, char *text);
void    EDID_TD_DecodeMonitorRangeLimits(const UBYTE *desc, EDID_TD_RANGE_LIMITS *limits);

#ifdef TRUST_EDID_BLOCK_SUPPORT
void SelectAudioComponentOnHDMIHotPlugIn(void);
#endif /* TRUST_EDID_BLOCK_SUPPORT */

#endif /* EDID_H_INCLUDED */
