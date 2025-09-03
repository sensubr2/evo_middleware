/*****************************************************************************
 *  Copyright (c) 2013  : NDS Ltd
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  MOR
 *  Task/Module Name    :  HDI to CDI Conversion Layer
 *  File Name           :  hdishim_transcoder.h
 *  Author               :
 *  Originated          :  01/03/2013
 *
 *  Description         :  Implementation of Video decoder module
 *
 ******************************************************************************
 *  Modification History  (Ref. Clearcase for Modification History)
 *  ---------------------------------------------------------------------------
 *  $Revision:   1.0  $$Author:   Sivakumar Arumugam $$Date:   Mar 01 2013 14:51:00   $
 *******************************************************************************/
/*CQ=>ULive01741319 - Initial SHIM transcoding changes CI_373  */
/*CQ=>ULive01506568 - Transcoding support in SHIM CI_397*/
/*ULive01908116-Transcoding Error Handling Support CI_406*/
/*CQ=>Changes to remove CDI inclusion dependency to CORE - cq used - ULive01931354 - CI_425  */
/*CQ=>ULive02072477 - Streaming failed when STB is having 2SR+PDL download+play from HDD+tranfer in progress CI_469*/

#ifndef HDISHIM_TRANSCODER_H
#define HDISHIM_TRANSCODER_H

#include <stdint.h>

#include "type.h"
#include "hditype.h"
#include "xtvtypes.h"

/********************************************MACROS*******************************/

#ifdef SHIM_CONFIG_NUM_OF_TRANSCODERS
#define MAX_NUM_OF_TRANSCODERS   (SHIM_CONFIG_NUM_OF_TRANSCODERS) /*Max 2 should be supported as of now*/
#else
#define MAX_NUM_OF_TRANSCODERS  0
#endif/*SHIM_CONFIG_NUM_OF_TRANSCODERS*/

#ifdef SHIM_CONFIG_NUM_OF_TRANSFERS
#define MAX_NUM_OF_TRANSFERS    (SHIM_CONFIG_NUM_OF_TRANSFERS)
#else
#define MAX_NUM_OF_TRANSFERS    0
#endif/*SHIM_CONFIG_NUM_OF_TRANSFERS*/

#define MAX_NUM_OF_TRANSCODE_COMPONENTS   (10)/*1-Video, 8- Audio,1-Subtitle*/

#ifdef SHIM_CONFIG_NUM_OF_TRANSCODING_BLENDERS
#define NUM_OF_TRANSCODING_BLENDERS      (SHIM_CONFIG_NUM_OF_TRANSCODING_BLENDERS) /*Number of blenders supporting transcoding*/
#else
#define NUM_OF_TRANSCODING_BLENDERS 0
#endif/*SHIM_CONFIG_NUM_OF_TRANSCODING_BLENDERS*/

#define NUM_OF_TRANSCODING_SURFACE        (MAX_NUM_OF_TRANSCODERS) /*Should be defined in the sw configuration file*/

#define SHIM_MAX_NUM_OF_SURFACE     ( SHIM_VIDEO_SURFACE_MAX + NUM_OF_TRANSCODING_SURFACE)/*Number of normal Video surface + number surface used for transcoding alone*/
/* #define SHIM_VIDEO_BLENDER_MAX          *//*This should be defined in SHIM config*/

#define NUM_OF_TRANSCODING_VIEWPORT      (NUM_OF_TRANSCODING_BLENDERS) /*Number of viewports is equal to number of blenders*/

#ifdef SHIM_CONFIG_ST310_CHIPSET
#define SHIM_MAX_NUM_OF_AUDIO_MIXER    (1) /*Max number of audio mixer devices supported*/
#else
#ifdef ENABLE_LP64_SUPPORT
#define SHIM_MAX_NUM_OF_AUDIO_MIXER    SHIM_CONFIG_MAX_NUM_OF_AUDIO_MIXER
#else
#define SHIM_MAX_NUM_OF_AUDIO_MIXER    (3) /*Max number of audio mixer devices supported*/
#endif /*ENABLE_LP64_SUPPORT*/
#endif

#define MUXER_CONTAINER_MPEG2_TS_FEATURE_DVB_DIT    0x00000001 /*DVB DIT feature enabled*/

#define MUXER_CONTAINER_MPEG2_TS_PACKET_SIZE_188    0x00000001 /*TS Packet Size 188*/
#define MUXER_CONTAINER_MPEG2_TS_PACKET_SIZE_192    0x00000002 /*TS Packet Size 192*/

#define HDISHIM_VIDEO_ENCODER_FEATURE_UNRECOVERABLE_ERROR   0x00000004

#define HDISHIM_VIDEO_ENCODER_FEATURE_AUTO_SCENE_DETECT        0x00000008

#define HDISHIM_VIDEO_ENCODER_FEATURE_VIDEO_SCALING                  0x00000010

#define HDISHIM_VIDEO_ENCODER_CODEC_FEATURE_CLOSED_CAPTIONS (0x00000001)

#define HDISHIM_AUDIO_ENCODER_FEATURE_SHARED_HARDWARE_ENCODER 0x00000001
#define HDISHIM_AUDIO_ENCODER_FEATURE_CAN_SHARE_SOURCE      0x00000002
#define HDISHIM_AUDIO_ENCODER_FEATURE_MONO_MIX              0x00000004
#define HDISHIM_AUDIO_ENCODER_FEATURE_UNRECOVERABLE_ERROR   0x00000008

#define HDISHIM_AUDIO_ENCODER_CODEC_MPEG_ISO_FEATURE_CAN_GENERATE_CRC 0x00000001

#define HDISHIM_AUDIO_ENCODER_CODEC_MPEG_ISO_FEATURE_CAN_SET_EMPHASIS 0x00000002


#define HDISHIM_AUDIO_ENCODER_MPEG_ISO_HEADER_PRIVATE_BIT (0x00800000)

#define HDISHIM_AUDIO_ENCODER_MPEG_ISO_HEADER_COPYRIGHT_BIT (0x10000000)

#define HDISHIM_AUDIO_ENCODER_MPEG_ISO_HEADER_ORIGINAL_BIT (0x20000000)

#define HDISHIM_AUDIO_ENCODER_MPEG_ISO_EMPHASIS_NONE        (0x00)

#define HDISHIM_AUDIO_ENCODER_MPEG_ISO_EMPHASIS_50_15   (0x01)

#define HDISHIM_AUDIO_ENCODER_MPEG_ISO_EMPHASIS_CCITT_J17 (0x03)

#define HDISHIM_AUDIO_ENCODER_CHANNEL_DEFAULT   0x01

#define HDISHIM_AUDIO_ENCODER_CHANNEL_MONO_MIX  0x02

#define MAX_NUM_ENCODER_BITRATES 22 /*Maximum number of encoder bitrates*/



/*********************************************ENUMS*******************************/
typedef enum _transcoding_devices
{
   VIDEO_ENCODER,
   AUDIO_ENCODER,
   MUXER,
   TRANSCODE_OUTPUT_BUFFER
}TRANSCODING_DEVICES;

typedef enum bit_rate
{
    BIT_RATE_CONSTANT       = 0x00000001,
    BIT_RATE_VARIABLE       = 0x00000002
}BIT_RATE;

typedef enum encoding_priority
{
    ENCODING_PRIORITY_REAL_TIME     = 0x00000001,
    ENCODING_PRIORITY_NONREAL_TIME  = 0x00000002
}ENCODING_PRIORITY;

typedef enum _muxer_container_types
{
    MUXER_CONTAINER_TYPE_MPEG2_TS       = 0x00000001U
}MUXER_CONTAINER_TYPE;

typedef enum video_encoding_format
{
    VIDEO_ENCODING_FORMAT_MPEG2         = 0x00000002,
    VIDEO_ENCODING_FORMAT_MPEG4_AVC     = 0x00000004
}VIDEO_ENCODING_FORMAT;

typedef enum _video_encoder_frame_rate
{
    HDISHIM_VIDEO_ENCODER_FRAME_RATE_23_976             = 0x00000001,
    HDISHIM_VIDEO_ENCODER_FRAME_RATE_24                 = 0x00000002,
    HDISHIM_VIDEO_ENCODER_FRAME_RATE_25                 = 0x00000004,
    HDISHIM_VIDEO_ENCODER_FRAME_RATE_29_97              = 0x00000008,
    HDISHIM_VIDEO_ENCODER_FRAME_RATE_30                 = 0x00000010,
    HDISHIM_VIDEO_ENCODER_FRAME_RATE_50                 = 0x00000020,
    HDISHIM_VIDEO_ENCODER_FRAME_RATE_59_94              = 0x00000040,
    HDISHIM_VIDEO_ENCODER_FRAME_RATE_60                 = 0x00000080,
    HDISHIM_VIDEO_ENCODER_FRAME_RATE_7_493              = 0x00000100,
    HDISHIM_VIDEO_ENCODER_FRAME_RATE_10                 = 0x00000200,
    HDISHIM_VIDEO_ENCODER_FRAME_RATE_11_988             = 0x00000400,
    HDISHIM_VIDEO_ENCODER_FRAME_RATE_12                 = 0x00000800,
    HDISHIM_VIDEO_ENCODER_FRAME_RATE_12_5               = 0x00001000,
    HDISHIM_VIDEO_ENCODER_FRAME_RATE_14_985             = 0x00002000,
    HDISHIM_VIDEO_ENCODER_FRAME_RATE_15                 = 0x00004000,
    HDISHIM_VIDEO_ENCODER_FRAME_RATE_20                 = 0x00008000
}VIDEO_ENCODER_FRAME_RATE;


typedef enum _video_encoder_display_aspect_ratio
{
    HDISHIM_VIDEO_ENCODER_DISPLAY_ASPECT_RATIO_1_1      = 0x00000001,
    HDISHIM_VIDEO_ENCODER_DISPLAY_ASPECT_RATIO_4_3      = 0x00000002,
    HDISHIM_VIDEO_ENCODER_DISPLAY_ASPECT_RATIO_16_9     = 0x00000004
}VIDEO_ENCODER_DISPLAY_ASPECT_RATIO;

typedef enum _video_encoder_scan_type
{
    HDISHIM_VIDEO_ENCODER_SCAN_TYPE_PROGRESSIVE     = 0x00000001,
    HDISHIM_VIDEO_ENCODER_SCAN_TYPE_INTERLACED      = 0x00000002
}VIDEO_ENCODER_SCAN_TYPE;

typedef enum _video_encoder_mpeg2_gop_type
{
    HDISHIM_VIDEO_ENCODER_MPEG2_GOP_TYPE_OPEN   = 0x00000001,
    HDISHIM_VIDEO_ENCODER_MPEG2_GOP_TYPE_CLOSED = 0x00000002,
}VIDEO_ENCODER_MPEG2_GOP_TYPE;

typedef enum _video_encoder_mpeg2_codec_profile
{
    HDISHIM_VIDEO_ENCODER_MPEG2_CODEC_PROFILE_SP    = 0x00000001,
    HDISHIM_VIDEO_ENCODER_MPEG2_CODEC_PROFILE_MP    = 0x00000002,
    HDISHIM_VIDEO_ENCODER_MPEG2_CODEC_PROFILE_422P  = 0x00000004,
    HDISHIM_VIDEO_ENCODER_MPEG2_CODEC_PROFILE_SNR   = 0x00000008,
    HDISHIM_VIDEO_ENCODER_MPEG2_CODEC_PROFILE_SP_SPATIAL    = 0x00000010,
    HDISHIM_VIDEO_ENCODER_MPEG2_CODEC_PROFILE_HP    = 0x00000020
}VIDEO_ENCODER_MPEG2_CODEC_PROFILE;

typedef enum _video_encoder_mpeg2_codec_profile_level
{
    HDISHIM_VIDEO_ENCODER_MPEG2_CODEC_PROFILE_LEVEL_LL      = 0x00000001,
    HDISHIM_VIDEO_ENCODER_MPEG2_CODEC_PROFILE_LEVEL_ML      = 0x00000002,
    HDISHIM_VIDEO_ENCODER_MPEG2_CODEC_PROFILE_LEVEL_H_14    = 0x00000004,
    HDISHIM_VIDEO_ENCODER_MPEG2_CODEC_PROFILE_LEVEL_HL      = 0x00000008
}VIDEO_ENCODER_MPEG2_CODEC_PROFILE_LEVEL;

typedef enum _video_encoder_mpeg4_avc_entropy_mode
{
    HDISHIM_VIDEO_ENCODER_MPEG4_AVC_ENTROPY_MODE_CAVLC  = 0x00000001,
    HDISHIM_VIDEO_ENCODER_MPEG4_AVC_ENTROPY_MODE_CABAC  = 0x00000002
}VIDEO_ENCODER_MPEG4_AVC_ENTROPY_MODE;


typedef enum _video_encoder_mpeg4_avc_rau_type
{
    HDISHIM_VIDEO_ENCODER_MPEG4_AVC_RAU_TYPE_OPEN   = 0x00000001,
    HDISHIM_VIDEO_ENCODER_MPEG4_AVC_RAU_TYPE_CLOSE  = 0x00000002
}VIDEO_ENCODER_MPEG4_AVC_RAU_TYPE;

typedef enum _video_encoder_mpeg4_avc_key_frame
{
    HDISHIM_VIDEO_ENCODER_MPEG4_AVC_KEY_FRAME_IDR       = 0x00000001,
    HDISHIM_VIDEO_ENCODER_MPEG4_AVC_KEY_FRAME_IDR_AND_I = 0x00000002
}VIDEO_ENCODER_MPEG4_AVC_KEY_FRAME;

typedef enum _video_encoder_mpeg4_avc_sar
{
    HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_UNSPECIFIED,
    HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_1_1,
    HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_12_11,
    HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_10_11,
    HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_16_11,
    HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_40_33,
    HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_24_11,
    HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_20_11,
    HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_32_11,
    HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_80_33,
    HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_18_11,
    HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_15_11,
    HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_64_33,
    HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_160_99,
    HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_EXTENDED
}VIDEO_ENCODER_MPEG4_AVC_SAR;

typedef enum _video_encoder_mpeg4_avc_codec_profile
{
    HDISHIM_VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_CBP   = 0x00000001,
    HDISHIM_VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_BP    = 0x00000002,
    HDISHIM_VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_XP    = 0x00000004,
    HDISHIM_VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_MP    = 0x00000008,
    HDISHIM_VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_HiP   = 0x00000010,
    HDISHIM_VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_Hi10P = 0x00000020,
    HDISHIM_VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_Hi422P= 0x00000040,
    HDISHIM_VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_Hi444P= 0x00000080,
}VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE;

typedef enum _video_encoder_mpeg4_avc_codec_profile_level
{
    VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L1  = 0x00000001,
    VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L1b = 0x00000002,
    VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L1_1    = 0x00000004,
    VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L1_2    = 0x00000008,
    VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L1_3    = 0x00000010,
    VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L2      = 0x00000020,
    VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L2_1    = 0x00000040,
    VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L2_2    = 0x00000080,
    VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L3      = 0x00000100,
    VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L3_1    = 0x00000200,
    VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L3_2    = 0x00000400,
    VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L4      = 0x00000800,
    VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L4_1    = 0x00001000,
    VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L4_2    = 0x00002000,
    VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L5      = 0x00004000,
    VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L5_1    = 0x00008000
}VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL;

typedef enum _audio_encoding_format
{
    AUDIO_ENCODING_MPEG_ISO                     = 0x00000001,
    AUDIO_ENCODING_AAC_ADTS                     = 0x00000002,
    AUDIO_ENCODING_AAC_LOAS                     = 0x00000004
}AUDIO_ENCODING_FORMAT;

typedef enum _audio_encoder_sample_rate
{
    HDISHIM_AUDIO_ENCODER_SAMPLE_RATE_8_KHZ             = 0x00000001,
    HDISHIM_AUDIO_ENCODER_SAMPLE_RATE_11_025_KHZ        = 0x00000002,
    HDISHIM_AUDIO_ENCODER_SAMPLE_RATE_12_KHZ            = 0x00000004,
    HDISHIM_AUDIO_ENCODER_SAMPLE_RATE_16_KHZ            = 0x00000008,
    HDISHIM_AUDIO_ENCODER_SAMPLE_RATE_20_05_KHZ         = 0x00000010,
    HDISHIM_AUDIO_ENCODER_SAMPLE_RATE_24_KHZ            = 0x00000020,
    HDISHIM_AUDIO_ENCODER_SAMPLE_RATE_32_KHZ            = 0x00000040,
    HDISHIM_AUDIO_ENCODER_SAMPLE_RATE_44_1_KHZ          = 0x00000080,
    HDISHIM_AUDIO_ENCODER_SAMPLE_RATE_48_KHZ            = 0x00000100,
    HDISHIM_AUDIO_ENCODER_SAMPLE_RATE_64_KHZ            = 0x00000200,
    HDISHIM_AUDIO_ENCODER_SAMPLE_RATE_88_2_KHZ          = 0x00000400,
    HDISHIM_AUDIO_ENCODER_SAMPLE_RATE_96_KHZ            = 0x00000800,
    HDISHIM_AUDIO_ENCODER_SAMPLE_RATE_AUTO              = 0x80000000
}AUDIO_ENCODER_SAMPLE_RATE;

typedef enum _audio_encoder_bit_rate
{
    AUDIO_ENCODER_BIT_RATE_16_Kbps,
    AUDIO_ENCODER_BIT_RATE_20_Kbps,
    AUDIO_ENCODER_BIT_RATE_32_Kbps,
    AUDIO_ENCODER_BIT_RATE_40_Kbps,
    AUDIO_ENCODER_BIT_RATE_44_1_Kbps,
    AUDIO_ENCODER_BIT_RATE_48_Kbps,
    AUDIO_ENCODER_BIT_RATE_50_Kbps,
    AUDIO_ENCODER_BIT_RATE_52_Kbps,
    AUDIO_ENCODER_BIT_RATE_56_Kbps,
    AUDIO_ENCODER_BIT_RATE_64_Kbps,
    AUDIO_ENCODER_BIT_RATE_80_Kbps,
    AUDIO_ENCODER_BIT_RATE_96_Kbps,
    AUDIO_ENCODER_BIT_RATE_100_Kbps,
    AUDIO_ENCODER_BIT_RATE_112_Kbps,
    AUDIO_ENCODER_BIT_RATE_128_Kbps,
    AUDIO_ENCODER_BIT_RATE_160_Kbps,
    AUDIO_ENCODER_BIT_RATE_192_Kbps,
    AUDIO_ENCODER_BIT_RATE_200_Kbps,
    AUDIO_ENCODER_BIT_RATE_226_Kbps,
    AUDIO_ENCODER_BIT_RATE_256_Kbps,
    AUDIO_ENCODER_BIT_RATE_300_Kbps,
    AUDIO_ENCODER_BIT_RATE_320_Kbps
}AUDIO_ENCODER_BIT_RATE;

typedef enum audio_encoder_mpeg_iso_codec_profile
{
    AUDIO_ENCODER_MPEG_ISO_CODEC_PROFILE_11172_P3_L1    = 0x00000001,
    AUDIO_ENCODER_MPEG_ISO_CODEC_PROFILE_11172_P3_L2    = 0x00000002,
    AUDIO_ENCODER_MPEG_ISO_CODEC_PROFILE_11172_P3_L3    = 0x00000004,
    AUDIO_ENCODER_MPEG_ISO_CODEC_PROFILE_13818_P3_L1    = 0x00000008,
    AUDIO_ENCODER_MPEG_ISO_CODEC_PROFILE_13818_P3_L2    = 0x00000010,
    AUDIO_ENCODER_MPEG_ISO_CODEC_PROFILE_13818_P3_L3    = 0x00000020
}AUDIO_ENCODER_MPEG_ISO_CODEC_PROFILE;

typedef enum audio_encoder_aac_codec_profile
{
    AUDIO_ENCODER_AAC_CODEC_PROFILE_LC      = 0x00000001,
    AUDIO_ENCODER_AAC_CODEC_PROFILE_HE      = 0x00000002,
    AUDIO_ENCODER_AAC_CODEC_PROFILE_HE_V2   = 0x00000004
}AUDIO_ENCODER_AAC_CODEC_PROFILE;

typedef enum audio_encoder_aac_codec_profile_level
{
    AUDIO_ENCODER_AAC_CODEC_PROFILE_LEVEL_L1    = 0x00000001,
    AUDIO_ENCODER_AAC_CODEC_PROFILE_LEVEL_L2    = 0x00000002,
    AUDIO_ENCODER_AAC_CODEC_PROFILE_LEVEL_L3    = 0x00000004,
    AUDIO_ENCODER_AAC_CODEC_PROFILE_LEVEL_L4    = 0x00000008,
    AUDIO_ENCODER_AAC_CODEC_PROFILE_LEVEL_L5    = 0x00000010
}AUDIO_ENCODER_AAC_CODEC_PROFILE_LEVEL;

/*encoder states*/
typedef enum _encoder_states
{
   ENCODER_CLOSED,
   ENCODER_OPENED,
   ENCODER_ATTACHED,
   ENCODER_STOPPED,
   ENCODER_ENCODING,
   ENCODER_PASSTHROUGH = ENCODER_ENCODING
}ENCODER_STATES;

/*Muxer states*/
typedef enum _muxer_states
{
   MUXER_CLOSED,
   MUXER_OPENED,
   MUXER_CONFIGURED,
   MUXER_ATTACHED,
   MUXER_MUXING,
   MUXER_STOPPING
}MUXER_STATES;

typedef enum _shim_stream_comps
{
   INVALID_STREAM = 0x0,
   VIDEO_STREAM,
   AUDIO_STREAM,
   SUBTITLE_STREAM
}TRANSCODER_STREAM_COMPS;


typedef struct _SHIM_MS_PAT_AND_PMT
{
    char                          *pmt; /* Bytes array containing a raw (i.e. no TS packet header) PMT. */
    unsigned int          pmt_size; /* number of bytes in the "pmt" bytes array */
    char                          *pat; /* Bytes array containing a raw (i.e. no TS packet header) PAT. */
    unsigned int          pat_size; /* number of bytes in the "pat" bytes array */
} SHIM_MS_PAT_AND_PMT;


/******************************************Structures*******************************/
typedef struct _muxer_basic_capabilities
{
    ULONG   container_types;/* ORed value of MUXER_CONTAINER_TYPE */
    ULONG   max_streams;    /* Maximum number of streams */

}MUXER_BASIC_CAPABILITIES;

typedef struct
{
    ULONG   features;
    ULONG   packet_sizes;
    ULONG   rate_controls;

}MUXER_MPEG2_TS_CAPABILITIES;

typedef struct muxer_container_capabilities
{
    MUXER_CONTAINER_TYPE    container_type;
    union
    {
        MUXER_MPEG2_TS_CAPABILITIES mpeg2_ts;
    }container;

}MUXER_CONTAINER_CAPABILITIES;

typedef struct _video_encoder_capabilities
{
    ULONG   encoding_formats;/* ORed of VIDEO_ENCODING_FORMAT */
    ULONG   features;
    ULONG   reserved[2];

}VIDEO_ENCODER_BASIC_CAPABILITIES;

typedef struct
{
    ULONG   gop_types;
    ULONG   gop_max_length;
    ULONG   max_num_b_frames;
    ULONG   display_aspect_ratios;

}VIDEO_ENCODER_CODEC_MPEG2_CAPABILITIES;

typedef struct _video_encoder_codec_mpeg4_avc_capabilities
{
    ULONG   entropy_modes;
    ULONG   rau_types;
    ULONG   rau_max_length;
    ULONG   num_max_b_frames;
    ULONG   key_frame_modes;
    BOOLEAN restricted_sample_aspect_ratio_flag;
    ULONG   restricted_sample_aspect_ratio;
}VIDEO_ENCODER_CODEC_MPEG4_AVC_CAPABILITIES;

typedef struct _video_encoder_codec_profile_level_capabilities
{
    ULONG   encoder_format;
    ULONG   encoder_format_profile;
    ULONG   encoder_format_profile_level;
    ULONG   min_bit_rate;
    ULONG   max_bit_rate;
    ULONG   frame_rates;
    ULONG   max_resolution_height;
    ULONG   max_resolution_width;
    ULONG   min_resolution_height;
    ULONG   min_resolution_width;

}VIDEO_ENCODER_CODEC_PROFILE_LEVEL_CAPABILITIES;

typedef struct _video_encoder_codec_capabilities
{
    VIDEO_ENCODING_FORMAT   encoder_format;
    ULONG   features;
    ULONG   rate_controls;
    signed int widthAlignment;
    signed int heightAlignment;
    unsigned char   scanTypes;
    union
    {
        VIDEO_ENCODER_CODEC_MPEG2_CAPABILITIES      mpeg2;
        VIDEO_ENCODER_CODEC_MPEG4_AVC_CAPABILITIES  mpeg4_avc;
    }codec;

}VIDEO_ENCODER_CODEC_CAPABILITIES;

typedef struct _audio_encoder_capabilities
{
    ULONG   encoding_formats;   /* ORed of AUDIO_ENCODING_FORMAT */
    ULONG   features;
}AUDIO_ENCODER_BASIC_CAPABILITIES;

typedef struct _audio_encoder_codec_mpeg_iso_capabilities
{
    uint32_t  features;
}AUDIO_ENCODER_CODEC_MPEG_ISO_CAPABILITIES;


typedef struct _audio_encoder_codec_aac_capabilities
{
    ULONG   reserved[4];
}AUDIO_ENCODER_CODEC_AAC_CAPABILITIES;

typedef struct _audio_encoder_codec_profile_level_capabilities
{
    ULONG   encoder_format;
    ULONG   encoder_format_profile;
    ULONG   encoder_format_profile_level;
    ULONG   sample_rates;

}AUDIO_ENCODER_CODEC_PROFILE_LEVEL_CAPABILITIES;


typedef struct _audio_encoder_codec_profile_level_bit_rate_capabilities
{
    ULONG   encoder_format;
    ULONG   encoder_format_profile;
    ULONG   encoder_format_profile_level;
    ULONG   sample_rate;
    ULONG   num_bit_rates;
    ULONG  bit_rates[MAX_NUM_ENCODER_BITRATES];
}AUDIO_ENCODER_CODEC_PROFILE_LEVEL_BIT_RATE_CAPABILITIES;



typedef struct _audio_encoder_codec_capabilities
{
    ULONG   encoder_format;
    ULONG   encoder_format_profiles;
    ULONG   features;
    ULONG   rate_controls;
    union
    {
        AUDIO_ENCODER_CODEC_MPEG_ISO_CAPABILITIES    *mpeg_iso;
    }codec;
}AUDIO_ENCODER_CODEC_CAPABILITIES;


typedef struct _transoder_device_capabilities
{
    MUXER_BASIC_CAPABILITIES                  muxer;
    VIDEO_ENCODER_BASIC_CAPABILITIES    video_encoder;
    AUDIO_ENCODER_BASIC_CAPABILITIES    audio_encoder;

}TRANSCODER_DEVICE_CAPABILITIES;


typedef struct _transcoder_struct
{
   int videoencoder; /*video encoder inside the transcoder*/
   int audioencoder; /*audio encoder inside the transcoder*/
   int muxer;/*muxer inside the transcoder*/
   int transcodeoutputbuffer; /*transcode output buffer inside the transcoder*/
   int xconnection; /*Xconnection used by this transcoder currently,If multiple xconnection is sharing the same transcoder in future introduce array*/
}SHIM_TRANSCODER_INFO;



typedef struct _muxer_mpeg2_stream
{
   unsigned short int      es_pid;
   ULONG        stream_id;
   ULONG        stream_type;
   TRANSCODER_STREAM_COMPS comp;
   uint8_t muxer_port_num;

} MUXER_MPEG2_STREAM;


typedef struct _muxer_mpeg2_ts_config
{
    UBYTE       packet_size;
    UBYTE       rate_control;
    ULONG		ceiling_bit_rate;
    UBYTE       dit_control;
    UBYTE       psi_control;
    UBYTE     num_streams;
    MUXER_MPEG2_STREAM    *streams;
    ULONG     pmt_pid;
    ULONG          pcr_pid;
    ULONG       program_number;
    ULONG       transport_stream_id;

}MUXER_MPEG2_TS_CONFIG;


typedef struct _muxer_config
{
    MUXER_CONTAINER_TYPE    container_type;
    union
    {
        MUXER_MPEG2_TS_CONFIG   mpeg2_ts;
    }container;

}MUXER_CONFIG;

typedef struct _video_encoder_mpeg2_config
{
    ULONG       gop_type;
    ULONG       gop_length;
    ULONG       num_b_frames;
    ULONG       display_aspect_ratio;
}VIDEO_ENCODER_MPEG2_CONFIG;


typedef struct _video_encoder_mpeg4_avc_config
{
    ULONG   entropy_mode;
    ULONG   rau_type;
    ULONG   rau_length;
    ULONG   num_b_frames;
    ULONG   sample_aspect_ratio;
    ULONG   ext_sample_aspect_ratio_width;
    ULONG   ext_sample_aspect_ratio_height;
    ULONG   key_frame_rate;
}VIDEO_ENCODER_MPEG4_AVC_CONFIG;

typedef struct _video_encoder_config
{
    ENCODING_PRIORITY       priority;
    VIDEO_ENCODING_FORMAT   format;
    ULONG                   format_profile;
    ULONG                   format_profile_level;
    ULONG                   ceiling_bit_rate;
    ULONG                   avg_bit_rate;
    ULONG                   scan_type;
    ULONG                   frame_rate;
    ULONG                   resolution_height;
    ULONG                   resolution_width;
    UBYTE                   auto_scene_detect;
    UBYTE                   rate_control;

    union
    {
        VIDEO_ENCODER_MPEG2_CONFIG          mpeg2;
        VIDEO_ENCODER_MPEG4_AVC_CONFIG  mpeg4avc;
    }codec;
}VIDEO_ENCODER_CONFIG;

typedef struct
{
    ULONG       header_flags;
    UBYTE       generate_crc;
    UBYTE       emphasis;
}AUDIO_ENCODER_MPEG_ISO_CONFIG;

typedef struct
{
    ENCODING_PRIORITY      priority;
    AUDIO_ENCODING_FORMAT   format;
    ULONG                   format_profile;
    ULONG                   format_profile_level;
    ULONG                   ceilng_bit_rate;
    ULONG                   avg_bit_rate;
    ULONG                   sample_rate;
    UBYTE                   rate_control;
    UBYTE                   channel_select;


    union
    {
        AUDIO_ENCODER_MPEG_ISO_CONFIG   mpeg_iso;
    }codec;

}AUDIO_ENCODER_CONFIG;

typedef struct
{
    UBYTE        *pmt;
    USHORT     pmt_size;
    USHORT     pmt_pid;
    UBYTE        *pat;
    USHORT     pat_size;

} HDI_SHIM_PSI_DATA;



/*****************************************************API's***********************************************************************/
extern HDI_STATUS   CORESetTranscoders(DEVICE_NO num_transcoders);

extern HDI_STATUS   CORESetTranscoderCapabilities(DEVICE_NO transcoder, TRANSCODER_DEVICE_CAPABILITIES *capabilities);

HDI_STATUS  HDISHIM_GetMultiplexerContainerCapabilities(DEVICE_NO transcoder, MUXER_CONTAINER_CAPABILITIES *capabilities);

HDI_STATUS HDISHIM_GetVideoEncoderCodecCapabilities(DEVICE_NO transcoder, VIDEO_ENCODER_CODEC_CAPABILITIES * codec_caps);

HDI_STATUS HDISHIM_GetVideoEncoderCodecProfileLevelCapabilities(DEVICE_NO transcoder, VIDEO_ENCODER_CODEC_PROFILE_LEVEL_CAPABILITIES * profile_level_caps);

HDI_STATUS  HDISHIM_GetAudioCodecCapabilities(DEVICE_NO transcoder, AUDIO_ENCODER_CODEC_CAPABILITIES *codec_caps);

HDI_STATUS HDISHIM_GetAudioEncoderCodecProfileLevelCapabilities( DEVICE_NO transcoder,  AUDIO_ENCODER_CODEC_PROFILE_LEVEL_CAPABILITIES *prof_level_caps);

HDI_STATUS HDISHIM_GetAudioEncoderCodecProfileLevelBitRateCapabilities( DEVICE_NO transcoder, AUDIO_ENCODER_CODEC_PROFILE_LEVEL_BIT_RATE_CAPABILITIES * profile_level_caps);

HDI_STATUS HDISHIM_EnableTranscoderXt(DEVICE_NO transcoder, XCONNECTION xconn);

HDI_STATUS HDISHIM_DisableTranscoderXt(DEVICE_NO transcoder, XCONNECTION xconn);

HDI_STATUS HDISHIM_SetMultiplexerParams(DEVICE_NO transcoder, MUXER_CONFIG *config);

HDI_STATUS HDISHIM_SetVideoEncoderParams(DEVICE_NO transcoder, VIDEO_ENCODER_CONFIG *config);

HDI_STATUS HDISHIM_SetAudioEncoderParams(DEVICE_NO transcoder, AUDIO_ENCODER_CONFIG *config);

HDI_STATUS TranscodersInit(void);
HDI_STATUS SHIMFormTranscoderStructure ( int numoftranscoders );
HDI_STATUS SHIMFillTranscoderCaps (int transcodernumber,TRANSCODER_DEVICE_CAPABILITIES *ptranscaps);


#endif/* HDISHIM_TRANSCODER_H*/

