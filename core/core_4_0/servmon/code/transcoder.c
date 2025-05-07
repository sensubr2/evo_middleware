/************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : TRANSCODER
*  Task/Module Name    : TRANSCODER
*  File Name           : transcoder.c
*  Author              : ramaraom
*  Originated          :
*
*  Description         :  Implements managment of the resources such as -
*                         transcoder
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:   ramaraom  $$Date:   Mar 13 2013 14:32:12  $
*
******************************************************************************/

/*lint -e652 -e49 -e601 -e19*/

#include <assert.h>
#include <string.h>        /* to use memcpy */
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_xml.h"

/* HDI includes */
#include "type.h"
#include "hditype.h"
#include "hdishim_transcoder.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"

#include "api_cmm.h"
#include "api_upnp.h"
#include "coredbg.h"

#include "cmi_cmm.h"
#include "transcoder.h"
#ifndef ENABLE_VWS_SUPPORT
#include "ums_dm_mw_if.h"
#endif
#include "psi_gen.h"
#include "ca_core.h"

#include "svm_trans.h"

/*lint +e652 +e49 +e601 +e19*/

#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)

#define TRANSCODER_MAX_MPEG2_STREAM                 2   /* Currently one video and one audio can be encoded. */

#ifndef TRANSCODER_MAX_NUM_PROFILES
#define TRANSCODER_MAX_NUM_PROFILES                 8   /* Currently one video and one audio can be encoded. */
#endif /* !TRANSCODER_MAX_NUM_PROFILES */


#define TRANSCODER_PROF_SD_VIDEO_MAX_HEIGHT     (576)
#define TRANSCODER_PROF_SD_VIDEO_MAX_WIDTH      (720)


#define TRANSCODER_PROFILE_CONFIG_FILE   "/NDS/config/core_transcoding_config.xml"
#define TRANSCODER_STRCMP(s1,s2) \
               (strcmp((const char *)(s1), (const char *)(s2)))


/* TRANSCODING PROFILES: XML Configuration */
#define TRANSCODER_PROF_CONFIG_BOOL_TRUE        "TRUE"
#define TRANSCODER_PROF_CONFIG_BOOL_FALSE       "FALSE"
#define TRANSCODER_PROF_CONFIG_ELEM_BIT_RATE_CONTROL_VARIABLE       "VBR"
#define TRANSCODER_PROF_CONFIG_ELEM_BIT_RATE_CONTROL_CONSTANT       "CBR"

#define TRANSCODER_PROF_CONFIG_ELEM_ENCODING_PRIORITY               "encoding_priority"
#define TRANSCODER_PROF_CONFIG_ELEM_ENCODING_PRIORITY_REAL_TIME     "RT"
#define TRANSCODER_PROF_CONFIG_ELEM_ENCODING_PRIORITY_NON_REAL_TIME "NRT"

/* 1. TRANSCODING PROFILE CONFIGURATION */
#define TRANSCODER_PROF_CONFIG_ELEM_PROFILE         "profile"
#define TRANSCODER_PROF_CONFIG_ELEM_PROFILE_ID      "id"
#define TRANSCODER_PROF_CONFIG_ELEM_PROFILE_NAME    "name"
#define TRANSCODER_PROF_CONFIG_ELEM_PROFILE_NAME_MAX_LENGTH (24)


/* 2. TRANSCODING PROFILE MUXER CONFIGURATION */
#define TRANSCODER_PROF_CONFIG_ELEM_MUXER           "muxer"

#define TRANSCODER_PROF_CONFIG_ELEM_MUXER_BIT_RATE              "bit_rate"
#define TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER             "container"
#define TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_TYPE        "type"

#define TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_BIT_RATE_CONTROL            "bit_rate_control"

/* 3. TRANSCODING PROFILE MUXER MPEG2 TS CONTAINER CONFIGURATION */
#define TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS                "MPEG2_TS"
#define TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_PACKET_SIZE    "packet_size"

#define TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_PACKET_SIZE_188    "188"
#define TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_PACKET_SIZE_192    "192"

#define TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_DIT_CONTROL        "dit_control"
#define TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_PSI_CONTROL        "psi_control"

#define TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_PMT_PID            "pmt_pid"
#define TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_PCR_PID            "pcr_pid"
#define TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_ID                 "ts_id"
#define TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_PROGRAM_NUMBER     "program_num"
#define TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_STREAM             "stream"
#define TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_STREAM_VIDEO       "VIDEO"
#define TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_STREAM_AUDIO       "AUDIO"
#define TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_STREAM_TYPE        "type"
#define TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_STREAM_PID         "pid"
#define TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_STREAM_ID          "streamid"
#define TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_STREAM_STREAMTYPE  "streamtype"



/* 4. TRANSCODING PROFILE VIDEO ENCODER CONFIGURATION */
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER                   "video_encoder"

#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_FORMAT           "encoding_format"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_CODEC_MPEG4_AVC   "AVC"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_CODEC_MPEG2       "MPEG2"

#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_PROFILE                  "encoding_profile"

/* 5. TRANSCODING PROFILE VIDEO ENCODER CODEC CONFIGURATION */
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG2_PROFILE_SP         "SP"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG2_PROFILE_MP         "MP"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG2_PROFILE_422P       "422P"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG2_PROFILE_SNR        "SNR"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG2_PROFILE_SP_SPATIAL "SP_SPATIAL"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG2_PROFILE_HP         "HP"

#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_CBP    "CBP"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_BP     "BP"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_XP     "XP"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_MP     "MP"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_HiP    "HiP"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_Hi10P  "Hi10P"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_Hi422P "Hi422P"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_Hi444P "Hi444P"


#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_PROFILE_LVL                  "encoding_profile_level"

#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L1     "L1"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L1B    "L1B"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L1_1   "L1.1"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L1_2   "L1.2"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L1_3   "L1.3"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L2     "L2"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L2_1   "L2.1"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L2_2   "L2.2"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L3     "L3"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L3_1   "L3.1"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L3_2   "L3.2"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L4     "L4"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L4_1   "L4.1"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L4_2   "L4.2"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L5     "L5"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L5_1   "L5.1"


#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG2_PROFILE_LVL_LL         "LL"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG2_PROFILE_LVL_ML         "ML"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG2_PROFILE_LVL_H_14       "H.14"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG2_PROFILE_LVL_HL         "HL"

#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_BIT_RATE_CONTROL  "bit_rate_control"

#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_CEILING_BIT_RATE  "ceiling_bit_rate"

#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_AVERAGE_BIT_RATE  "average_bit_rate"

#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_SCAN_TYPE             "scan_type"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_SCAN_TYPE_INTERLACED  "i"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_SCAN_TYPE_PROGRESSIVE "p"

#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE    "frame_rate"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_23_976     "23.976"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_24         "24"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_25         "25"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_29_97      "29.97"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_30         "30"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_50         "50"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_59_94      "59.94"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_60         "60"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_7_493      "7.493"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_10         "10"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_11_988     "11.988"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_12         "12"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_12_5       "12.5"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_14_985     "14.985"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_15         "15"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_20         "20"


#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_RESOLUTION    "resolution"

#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_AUTO_SCENE_DETECT "auto_scene_detect"

#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_DEFAULT_ASPECT_RATIO    "16X9"

#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_CODEC                         "codec"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_ENTROPY_MODE          "entropy_mode"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_ENTROPY_MODE_CAVLC    "CAVLC"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_ENTROPY_MODE_CABAC    "CABAC"

#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_RAU_TYPE          "rau_type"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_RAU_TYPE_OPEN     "OPEN"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_RAU_TYPE_CLOSE    "CLOSE"


#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_RAU_LENGTH        "rau_length"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_NUM_B_FRAMES      "num_b_frames"

#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR   "sample_aspect_ratio"

#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_1_1       "1X1"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_12_11     "12X11"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_10_11     "10X11"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_16_11     "16X11"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_40_33     "40X33"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_24_11     "24X11"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_20_11     "20X11"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_32_11     "32X11"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_80_33     "80X33"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_18_11     "18X11"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_15_11     "15X11"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_64_33     "64X33"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_160_99    "160X99"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_EXTENDED  "EXTENDED"


#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_EXT_WIDTH     "ext_sample_aspect_ratio_width"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_EXT_HEIGHT    "ext_sample_aspect_ratio_height"

#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_KEY_FRAME_RATE        "key_frame_rate"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_KEY_FRAME_RATE_IDR    "IDR"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_KEY_FRAME_RATE_IDR_I  "IDR AND I"


#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG2_GOP_TYPE          "gop_type"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG2_GOP_TYPE_OPEN     "OPEN"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG2_GOP_TYPE_CLOSE    "CLOSE"


#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG2_GOP_LENGTH        "gop_length"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG2_NUM_B_FRAMES      "num_b_frames"

#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG2_DISPLAY_ASPECT_RATIO   "display_aspect_ratio"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG2_DISPLAY_ASPECT_RATIO_1_1      "1X1"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG2_DISPLAY_ASPECT_RATIO_4_3      "4X3"
#define TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG2_DISPLAY_ASPECT_RATIO_16_9     "16X9"

/* 6. TRANSCODING PROFILE AUDIO ENCODER CONFIGURATION */

#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER                   "audio_encoder"

#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_FORMAT               "encoding_format"

#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_FORMAT_AAC_ADTS      "AAC_ADTS"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_FORMAT_AAC_LOAS      "AAC_LOAS"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_FORMAT_MPEG_ISO      "MPEG_ISO"


/* 7. TRANSCODING PROFILE AUDIO ENCODER CODEC CONFIGURATION */

#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_PROFILE          "encoding_profile"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_AAC_PROFILE_LC       "LC"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_AAC_PROFILE_HE       "HE"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_AAC_PROFILE_HE_V2    "HE.V2"

#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_ISO_PROFILE_11172_P3_L1  "11172.P3.L1"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_ISO_PROFILE_11172_P3_L2  "11172.P3.L2"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_ISO_PROFILE_11172_P3_L3  "11172.P3.L3"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_ISO_PROFILE_13818_P3_L1  "13818.P3.L1"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_ISO_PROFILE_13818_P3_L2  "13818.P3.L2"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_ISO_PROFILE_13818_P3_L3  "13818.P3.L3"


#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_PROFILE_LVL    "encoding_profile_level"

#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_AAC_PROFILE_LVL_L1     "L1"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_AAC_PROFILE_LVL_L2     "L2"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_AAC_PROFILE_LVL_L3     "L3"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_AAC_PROFILE_LVL_L4     "L4"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_AAC_PROFILE_LVL_L5     "L5"

#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_CONTROL  "bit_rate_control"

#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_CEILING_BIT_RATE  "ceiling_bit_rate"

#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_AVERAGE_BIT_RATE  "average_bit_rate"

#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_16_Kbps      "16 kbit/s"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_20_Kbps      "20 kbit/s"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_32_Kbps      "32 kbit/s"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_40_Kbps      "40 kbit/s"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_44_1_Kbps    "44.1 kbit/s"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_48_Kbps      "48 kbit/s"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_50_Kbps      "50 kbit/s"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_52_Kbps      "52 kbit/s"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_56_Kbps      "56 kbit/s"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_64_Kbps      "64 kbit/s"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_80_Kbps      "80 kbit/s"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_96_Kbps      "96 kbit/s"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_100_Kbps     "100 kbit/s"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_112_Kbps     "112 kbit/s"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_128_Kbps     "128 kbit/s"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_160_Kbps     "160 kbit/s"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_192_Kbps     "192 kbit/s"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_200_Kbps     "200 kbit/s"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_226_Kbps     "226 kbit/s"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_256_Kbps     "256 kbit/s"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_300_Kbps     "300 kbit/s"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_320_Kbps     "320 kbit/s"



#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_SAMPLE_RATE               "sample_rate"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_SAMPLE_RATE_8_KHZ         "8 kHz"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_SAMPLE_RATE_11_025_KHZ    "11.025 kHz"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_SAMPLE_RATE_12_KHZ        "12 kHz"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_SAMPLE_RATE_16_KHZ        "16 kHz"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_SAMPLE_RATE_20_05_KHZ     "20.05 kHz"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_SAMPLE_RATE_24_KHZ        "24 kHz"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_SAMPLE_RATE_32_KHZ        "32 kHz"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_SAMPLE_RATE_44_1_KHZ      "44.1 kHz"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_SAMPLE_RATE_48_KHZ        "48 kHz"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_SAMPLE_RATE_64_KHZ        "64 kHz"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_SAMPLE_RATE_88_2_KHZ      "88.2 kHz"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_SAMPLE_RATE_96_KHZ        "96 kHz"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_SAMPLE_RATE_AUTO          "AUTO"


#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_CHANNEL_SELECT            "channel_select"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_CHANNEL_SELECT_DEFAULT    "DEFAULT"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_CHANNEL_SELECT_MONOMIX    "MONO MIX"

#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_CODEC                     "codec"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_CODEC_MPEG_ISO_GENERATE_CRC       "generate_crc"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_CODEC_MPEG_ISO_EMPHASIS           "emphasis"

#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_CODEC_MPEG_ISO_EMPHASIS_NONE      "NONE"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_CODEC_MPEG_ISO_EMPHASIS_50_15     "50/15"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_CODEC_MPEG_ISO_EMPHASIS_CCITT_J17 "CCITT J.17"

#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_CODEC_MPEG_ISO_AUDIO_HEADERS      "audio_headers"

#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_CODEC_MPEG_ISO_AUDIO_HEADER_PRIVACY_BIT       "privacy"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_CODEC_MPEG_ISO_AUDIO_HEADER_COPYRIGHT_BIT     "copyright"
#define TRANSCODER_PROF_CONFIG_ELEM_AUDIO_CODEC_MPEG_ISO_AUDIO_HEADER_ORIGINAL_BIT      "original"

#define TRANSCODER_PROF_NAME_STRING_PREFIX      "Profile_"
#define TRANSCODER_PROF_NAME_STRING_SEPERATOR   '_'
#define TRANSCODER_PROF_NAME_STRING_MINIMUM_LENGTH      (96)


/* DLNA Standard related defines */
#define TRANSCODER_PROF_DLNA_PROFILE_STRING_SEPERATOR       '_'
#define TRANSCODER_PROF_DLNA_PROFILE_STRING_MINIMUM_LENGTH  (32)
#define TRANSCODER_PROF_DLNA_CONTAINER_MPEG2_TS             "TS"

#define TRANSCODER_PROF_DLNA_VIDEO_PROFILE_FORMAT           "MP"

#define TRANSCODER_PROF_DLNA_VIDEO_STANDARD_SD              "SD"
#define TRANSCODER_PROF_DLNA_VIDEO_STANDARD_HD              "HD"


#define TRANSCODER_PROF_DLNA_AUDIO_ENCODING_FORMAT          "HEAAC"
#define TRANSCODER_PROF_DLNA_AUDIO_PROFILE_LEVEL            "L2"
#define TRANSCODER_PROF_DLNA_AUDIO_STANDARD_ISO             "ISO"

#define TRANSCODER_MPEG2_TS_PSI_SECTION_MAX_LENGTH  (1024)


#define TRANSCODER_BITS_PER_SEC_TO_KILO_BITS_PER_SEC(_VAL_)	((_VAL_)/1024)

typedef struct  _transcoder_mpeg2_ts_psi
{
    UBYTE   pat[TRANSCODER_MPEG2_TS_PSI_SECTION_MAX_LENGTH];
    USHORT  pat_length;
    UBYTE   pmt[TRANSCODER_MPEG2_TS_PSI_SECTION_MAX_LENGTH];
    USHORT  pmt_length;
}TRANSCODER_MPEG2_TS_PSI;


/* holds basic capabilities of muxer,video encoder and audio encoder */
typedef struct _transcoder_device
{
    DEVICE_NO                        device_no;
    MUXER_BASIC_CAPABILITIES         muxer_capability;
    VIDEO_ENCODER_BASIC_CAPABILITIES video_encoder_capability;
    AUDIO_ENCODER_BASIC_CAPABILITIES audio_encoder_capability;

}TRANSCODER_DEVICE;

/* Transoder Muxer Configuration */
typedef struct
{
    BIT_RATE    rate_control;               /* VBR/CBR */
    ULONG       ceiling_bit_rate;           /* Ceiling bit rate for MUXER OUTPUT */
    ULONG       pmt_pid;                    /* PID for PMT */
    ULONG       pcr_pid;                    /* PID for PCR */
    ULONG       ts_id;                      /* TS id */
    ULONG       program_number;             /* Program Number in PAT */
    MUXER_MPEG2_STREAM streams[TRANSCODER_MAX_MPEG2_STREAM];    /* Stream details */
    UBYTE       packet_size;                /* MPEG2 TS packet size */
    UBYTE       dit_control;                /* Discontinuity Control */
    UBYTE       psi_control;                /* PSI Generation Control */
    UBYTE       num_streams;                /* Number of streams*/

}TRANCODER_PROFILE_MUXER_MPEG2_TS;


typedef struct _transcoder_profile_muxer
{
    MUXER_CONTAINER_TYPE    container_type;             /* Muxer Container type*/
    union
    {
        TRANCODER_PROFILE_MUXER_MPEG2_TS    mpeg2_ts;   /* MPEG 2 TS Container Details. */
    }container;

}TRANCODER_PROFILE_MUXER;

/* Transcoder Video Encoder Configuration */
typedef struct _transcoder_profile_video_encoder_mpeg4_avc
{
    ULONG   entropy_mode;
    ULONG   rau_type;
    ULONG   rau_length;
    ULONG   num_b_frames;
    ULONG   sample_aspect_ratio;
    ULONG   ext_sample_aspect_ratio_width;
    ULONG   ext_sample_aspect_ratio_height;
    ULONG   key_frame_rate;

}TRANCODER_PROFILE_VIDEO_ENCODER_MPEG4_AVC;


typedef struct _transcoder_profile_video_encoder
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
    BIT_RATE                rate_control;
    UBYTE                   auto_scene_detect;

    union
    {
        VIDEO_ENCODER_MPEG4_AVC_CONFIG      mpeg4avc;
        VIDEO_ENCODER_MPEG2_CONFIG          mpeg2;
    }codec;

}TRANCODER_PROFILE_VIDEO_ENCODER;

/* Transoder Audio Encoder Configuration */
typedef struct
{
    ENCODING_PRIORITY       priority;
    AUDIO_ENCODING_FORMAT   format;
    ULONG                   format_profile;
    ULONG                   format_profile_level;
    ULONG                   ceilng_bit_rate;
    ULONG                   avg_bit_rate;
    ULONG                   sample_rate;
    BIT_RATE                rate_control;
    UBYTE                   channel_select;

    union
    {
        AUDIO_ENCODER_MPEG_ISO_CONFIG   mpeg_iso;
    }codec;

}TRANCODER_PROFILE_AUDIO_ENCODER;

/* Transcoder Profiles */
typedef struct
{
    UBYTE                   profile_name[TRANSCODER_PROF_CONFIG_ELEM_PROFILE_NAME_MAX_LENGTH];
    UBYTE                   profile_id;
    TRANCODER_PROFILE_MUXER muxer;
    TRANCODER_PROFILE_VIDEO_ENCODER video;
    TRANCODER_PROFILE_AUDIO_ENCODER audio;

}TRANSCODER_PROFILE;


#define TRANSCODER_STRING uint8_t *


/* The number of transcoders in the system (must not be greater than MAX_NUMBER_OF_TRANSCODER_SESSIONS)*/
DEVICE_NO xc_num_transcoders;

/* For storing details of transcoders*/
static TRANSCODER_DEVICE f_transcoders[MAX_NUMBER_OF_TRANSCODER_SESSIONS];
static TRANSCODER_MPEG2_TS_PSI mpeg2_ts_psi[MAX_NUMBER_OF_TRANSCODER_SESSIONS];

/* For storing details of transcoder profiles */
static TRANSCODER_PROFILE   *f_trans_profiles;
static USHORT               f_num_trans_profiles;

static SYSTEMUTIL_XML_Node_t TRANSCODE_IXML_NodeGetChildNode(SYSTEMUTIL_XML_Node_t nodeptr,const TRANSCODER_STRING localname);
static const TRANSCODER_STRING TRANSCODE_IXML_GetChildTextNodeValue(SYSTEMUTIL_XML_Element_t parent);
static const TRANSCODER_STRING TRANSCODE_IXML_NodeGetChildElementValue(SYSTEMUTIL_XML_Node_t nodeptr,const TRANSCODER_STRING name);
static SYSTEM_STATUS TRANSCODE_Ctx_Mem_Free(void *ptr);
static void *TRANSCODE_Ctx_Mem_Alloc(uint32_t size);

#ifdef VALIDATE_TRANSCODER_PROFILE_CONFIGURATION
static STATUS TranscoderValidateProfiles(void);
static STATUS TranscoderValidateMuxerProfile(DEVICE_NO transcoder, TRANCODER_PROFILE_MUXER *muxer);
static STATUS TranscoderValidateVideoEncoderProfile(DEVICE_NO transcoder, TRANCODER_PROFILE_VIDEO_ENCODER *video);
static STATUS TranscoderValidateAudioEncoderProfile(DEVICE_NO transcoder, TRANCODER_PROFILE_AUDIO_ENCODER *audio);
#endif /* VALIDATE_TRANSCODER_PROFILE_CONFIGURATION */

static STATUS TranscoderIsVideoScalingSupported(BOOLEAN *video_scaling);
static STATUS TranscoderReadProfiles(const char *config_file);
static STATUS TranscoderReadMuxerProfile(ULONG prof_indx, SYSTEMUTIL_XML_Element_t pnode);
static STATUS TranscoderReadVideoEncoderProfile(ULONG prof_indx, SYSTEMUTIL_XML_Element_t pnode);
static STATUS TranscoderReadVideoEncoderCodecProfile(ULONG prof_indx, SYSTEMUTIL_XML_Node_t vnode);
static STATUS TranscoderReadAudioEncoderProfile(ULONG prof_indx, SYSTEMUTIL_XML_Element_t pnode);
static STATUS TranscoderReadAudioEncoderCodecProfile(ULONG prof_indx, SYSTEMUTIL_XML_Node_t vnode);

static STATUS TranscoderMapVideoEncodingFormat(ULONG prof_indx, const TRANSCODER_STRING pStr);
static STATUS TranscoderMapVideoEncodingProfile(ULONG prof_indx, const TRANSCODER_STRING pStr);
static STATUS TranscoderMapVideoEncodingProfileLevel(ULONG prof_indx, const TRANSCODER_STRING pStr);
static STATUS TranscoderMapVideoEncoderFrameRate(ULONG prof_indx, const TRANSCODER_STRING pStr);
static STATUS TranscoderMapVideoEncoderSAR(ULONG prof_indx, const TRANSCODER_STRING pStr);
static STATUS TranscoderMapVideoEncoderDisplayAspectRatio(ULONG prof_indx, const TRANSCODER_STRING pStr);
static STATUS TranscoderMapAudioEncodingFormat(ULONG prof_indx, const TRANSCODER_STRING pStr);
static STATUS TranscoderMapAudioEncoderProfile(ULONG prof_indx, const TRANSCODER_STRING pStr);
static STATUS TranscoderMapAudioEncoderProfileLevel(ULONG prof_indx, const TRANSCODER_STRING pStr);
static STATUS TranscoderMapAudioEncoderCeilingBitRate(ULONG prof_indx, const TRANSCODER_STRING pStr);
static STATUS TranscoderMapAudioEncoderAverageBitRate(ULONG prof_indx, const TRANSCODER_STRING pStr);
static STATUS TranscoderMapAudioEncoderSampleRate(ULONG prof_indx, const TRANSCODER_STRING pStr);

static STATUS TranscoderFormProfileNameString(ULONG profile_indx, char *dest, USHORT *length);
static STATUS TranscoderSetMuxerParams(DEVICE_NO trancoder, ULONG profile_indx);
static STATUS TranscoderSetVideoEncoderParams(DEVICE_NO trancoder, ULONG profile_indx);
static STATUS TranscoderSetAudioEncoderParams(DEVICE_NO trancoder, ULONG profile_indx);
static ULONG TranscoderConvertAudioSampleRateinHz(AUDIO_ENCODER_SAMPLE_RATE sample_rate);
static STATUS TranscoderFormDlnaOrgPnString(ULONG profile_indx, char *dest, USHORT *length);
static STATUS TranscoderPrintDlnaVideoProfile(ULONG profile_indx, char *dest, int *length);
static STATUS TranscoderPrintDlnaAudioProfile(ULONG profile_indx, char *dest, int *length);
static STATUS TranscoderPrintDlnaAudioEncodingFormat(ULONG profile_indx, char *dest, int *length);
static STATUS TranscoderPrintDlnaAudioFormatProfileLevel(ULONG profile_indx, char *dest, int *length);
static STATUS TranscoderPrintDlnaAudioStandard(ULONG profile_indx, char *dest, int *length);
static STATUS TranscoderPrintDlnaContainerType(ULONG profile_indx, char *dest, int *length);
static STATUS TranscoderPrintDlnaVideoFormatProfile(ULONG profile_indx, char *dest, int *length);
static STATUS TranscoderPrintDlnaVideoStandard(ULONG profile_indx, char *dest, int *length);

static STATUS TranscoderPrintToBuffer(const TRANSCODER_PROFILEPROBPRINTER printer_methods[],
                                    char prop_separator, ULONG profile_indx, char *dest, int *length);

static STATUS TranscoderGenerateMpeg2TsPSI(TRANCODER_PROFILE_MUXER_MPEG2_TS *mpeg2_ts, TRANSCODER_MPEG2_TS_PSI *psi);
static STATUS TranscoderGenerateMpeg2TsPAT(TRANCODER_PROFILE_MUXER_MPEG2_TS *mpeg2_ts, TRANSCODER_MPEG2_TS_PSI *psi);
static STATUS TranscoderGenerateMpeg2TsPMT(TRANCODER_PROFILE_MUXER_MPEG2_TS *mpeg2_ts, TRANSCODER_MPEG2_TS_PSI *psi);

/*******************************************************************************
 *
 *  Function Name : CORESetTranscoders
 *  Description   : Store the number of transcoder devices..
 *
 *  Parameters    :
 *        DEVICE_NO: number of transcoders.
 *  Changes       : transcoder structures.
 *  Returns       :
 *        OK: the information has been stored properly.
 *        NOT_OK: if number of transcoders is higher than expected.
 *
 ******************************************************************************/
HDI_STATUS CORESetTranscoders (DEVICE_NO num_transcoders)
{
    int i;
    HDI_STATUS  hdi_status = NOT_OK;

    if (num_transcoders <= MAX_NUMBER_OF_TRANSCODER_SESSIONS)
    {
        xc_num_transcoders = num_transcoders;

        for (i = 0; i < xc_num_transcoders; i++)
        {
            f_transcoders[i].device_no = (DEVICE_NO)i;
            memset(&f_transcoders[i].muxer_capability, 0, sizeof (f_transcoders[i].muxer_capability));
            memset(&f_transcoders[i].video_encoder_capability, 0, sizeof (f_transcoders[i].video_encoder_capability));
            memset(&f_transcoders[i].audio_encoder_capability, 0, sizeof (f_transcoders[i].audio_encoder_capability));
        }

        hdi_status = OK;
    }

    return hdi_status;
}


/*******************************************************************************
 *
 *  Function Name : CORESetTranscoderCapabilities
 *  Description   : Drivers inform the core of the capabilities of a
 *                  transcoder device.
 *
 *  Parameters    :
 *                  DEVICE_NO: device number of the transcoder.
 *                  TRANSCODER_DEVICE_CAPABILITIES: pointer to a structure detailling capabilities.
 *  Changes       :
 *  Returns       :
 *                  OK: the information has been stored properly.
 *                  PARAMETER_ERROR: if device_no is illegal.
 *
 ******************************************************************************/
HDI_STATUS  CORESetTranscoderCapabilities(DEVICE_NO transcoder, TRANSCODER_DEVICE_CAPABILITIES *capabilities)
{
    HDI_STATUS  hdi_status = PARAMETER_ERROR;

    if (transcoder < xc_num_transcoders)
    {
        memcpy(&f_transcoders[transcoder].muxer_capability,
                &capabilities->muxer,
                sizeof (f_transcoders[transcoder].muxer_capability));

        memcpy(&f_transcoders[transcoder].video_encoder_capability,
                &capabilities->video_encoder,
                sizeof (f_transcoders[transcoder].video_encoder_capability));

        memcpy(&f_transcoders[transcoder].audio_encoder_capability,
                &capabilities->audio_encoder,
                sizeof (f_transcoders[transcoder].audio_encoder_capability));

        hdi_status  = OK;
    }

    return hdi_status;
}

/*******************************************************************************
 *
 *  Function Name : TranscoderIsVideoScalingSupported
 *  Description   : Checks whether video scaling is supported or not
 *
 *  Parameters    :
 *                  BOOLEAN *video_scaling
 *
 *  Changes       : video_scaling.
 *  Returns       :
 *                  OK.
 *
 ******************************************************************************/
static STATUS TranscoderIsVideoScalingSupported(BOOLEAN *video_scaling)
{
    int i;

    *video_scaling  = FALSE;

    for (i=0; i<xc_num_transcoders; i++)
    {
        if (f_transcoders[i].video_encoder_capability.features & HDISHIM_VIDEO_ENCODER_FEATURE_VIDEO_SCALING)
        {
            *video_scaling = TRUE;
            break;
        }
    }

    return OK;
}

#ifdef VALIDATE_TRANSCODER_PROFILE_CONFIGURATION
/*******************************************************************************
 *
 *  Function Name : TranscoderValidateMuxerProfile
 *  Description   : Validates the Muxer profile against the driver capabilities
 *
 *  Parameters    :
 *                  DEVICE_NO: device number of the transcoder.
 *                  TRANCODER_PROFILE_MUXER: pointer to a structure detailling capabilities.
 *  Changes       : None.
 *  Returns       :
 *                  OK: if the profile is valid.
 *                  NOT_OK: if the profile cant be supported.
 *
 ******************************************************************************/
static STATUS TranscoderValidateMuxerProfile(DEVICE_NO transcoder, TRANCODER_PROFILE_MUXER *muxer)
{
    MUXER_CONTAINER_CAPABILITIES muxer_container_caps;
    STATUS  status = NOT_OK;
    HDI_STATUS hdi_status = FEATURE_NOT_SUPPORTED;

    TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateMuxerProfile",
                             "Validating muxer[%u]",
                             transcoder));
    do
    {
        /* compare the Mulitplexer Container Capabilities with cfg parameters */
        if((f_transcoders[transcoder].muxer_capability.container_types & muxer->container_type) != muxer->container_type)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateMuxerProfile",
                                     "muxer[%u] container type 0x%X Not Supported",
                                     transcoder,
                                     muxer->container_type));
            break;
        }


        /* Get Mulitplexer Container Capabilities */
        muxer_container_caps.container_type = muxer->container_type;

        hdi_status = HDISHIM_GetMulitplexerContainerCapabilities(transcoder, &muxer_container_caps);

        if(hdi_status != OK)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateMuxerProfile",
                                     "HDISHIM_GetMulitplexerContainerCapabilities(%u) Failed [%d]",
                                     transcoder,
                                     hdi_status));
            break;
        }

        /* Validate the container specific configuration one by one. */
        /* As of now only MPEG2 TS Container is supported. */
        if((muxer_container_caps.container.mpeg2_ts.packet_sizes & muxer->container.mpeg2_ts.packet_size) != muxer->container.mpeg2_ts.packet_size)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateMuxerProfile",
                                     "muxer[%u] packet_size 0x%X not supported",
                                     transcoder,
                                     muxer->container.mpeg2_ts.packet_size));
            break;
        }

        if((muxer_container_caps.container.mpeg2_ts.rate_controls & muxer->container.mpeg2_ts.rate_control) != muxer->container.mpeg2_ts.rate_control)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateMuxerProfile",
                                     "muxer[%u] rate_control 0x%X matched",
                                     transcoder,
                                     muxer->container.mpeg2_ts.rate_control));
            break;
        }

        if(muxer->container.mpeg2_ts.dit_control == TRUE)
        {
            if((muxer_container_caps.container.mpeg2_ts.features & MUXER_CONTAINER_MPEG2_TS_FEATURE_DVB_DIT) != MUXER_CONTAINER_MPEG2_TS_FEATURE_DVB_DIT)
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateMuxerProfile",
                                     "muxer[%u] DIT Not supported",
                                     transcoder));
                break;
            }
        }

        TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateMuxerProfile",
                             "Validating muxer[%u] SUCCEED!",
                             transcoder));

        status = OK;
    }while(0);

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TranscoderValidateVideoEncoderProfile
 *  Description   : Validates the video encoder profile against the driver capabilities
 *
 *  Parameters    :
 *                  DEVICE_NO: device number of the transcoder.
 *                  TRANCODER_PROFILE_VIDEO_ENCODER: pointer to a structure detailling capabilities.
 *  Changes       : None.
 *  Returns       :
 *                  OK: if the profile is valid.
 *                  NOT_OK: if the profile cant be supported.
 *
 ******************************************************************************/
static STATUS TranscoderValidateVideoEncoderProfile(DEVICE_NO transcoder, TRANCODER_PROFILE_VIDEO_ENCODER *video)
{
    HDI_STATUS hdi_status = FEATURE_NOT_SUPPORTED;
    STATUS ret_status = NOT_OK;

    VIDEO_ENCODER_CODEC_CAPABILITIES video_codec_caps;
    VIDEO_ENCODER_CODEC_PROFILE_LEVEL_CAPABILITIES video_profile_level_caps;

    do
    {
        /* Validate whether the video encoding format is supported or not. */
        if((f_transcoders[transcoder].video_encoder_capability.encoding_formats & video->format) != video->format)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateVideoEncoderProfile",
                                     "video encoder[%u] encoding_format 0x%X not supported",
                                     transcoder,
                                     video->format));
            break;
        }

        /* Get Video Encoder Codec Capabilities */
        video_codec_caps.encoder_format = video->format;
        hdi_status = HDISHIM_GetVideoEncoderCodecCapabilities(transcoder,&video_codec_caps);
        if(hdi_status != OK)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateVideoEncoderProfile",
                                     "HDISHIM_GetVideoEncoderCodecCapabilities(%u) Failed [%d]",
                                     transcoder,
                                     hdi_status));
            break;
        }


        /* Validate the video codec's generic configuration one by one. */
        if((video_codec_caps.rate_controls & video->rate_control) != video->rate_control)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateVideoEncoderProfile",
                                     "video encoder[%u] rate_controls 0x%X not supported",
                                     transcoder,
                                     video->rate_control));
            break;
        }

        if((video->resolution_width % video_codec_caps.widthAlignment) != 0)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateVideoEncoderProfile",
                                     "video encoder[%u] width %u not supported. Supported width alignment %u pixels",
                                     transcoder,
                                     video->resolution_width,
                                     video_codec_caps.widthAlignment));
            break;
        }

        if((video->resolution_height % video_codec_caps.heightAlignment) != 0)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateVideoEncoderProfile",
                                     "video encoder[%u] height %u not supported. Supported height alignment %u pixels",
                                     transcoder,
                                     video->resolution_height,
                                     video_codec_caps.heightAlignment));
            break;
        }
        if((video_codec_caps.scanTypes & video->scan_type) != video->scan_type)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateVideoEncoderProfile",
                                     "video encoder[%u] scan_type 0x%X not supported",
                                     transcoder,
                                     video->scan_type));
            break;
        }

        /* Validate the video codec's specific capabilities. */
        if(video->format == VIDEO_ENCODING_FORMAT_MPEG4_AVC)
        {
            /* MPEG4 AVC related configurations are validated here. */
            if((video_codec_caps.codec.mpeg4_avc.entropy_modes & video->codec.mpeg4avc.entropy_mode) != video->codec.mpeg4avc.entropy_mode)
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateVideoEncoderProfile",
                                     "video encoder[%u] entropy_mode 0x%X not supported",
                                     transcoder,
                                     video->codec.mpeg4avc.entropy_mode));
                break;
            }

            if((video_codec_caps.codec.mpeg4_avc.rau_types & video->codec.mpeg4avc.rau_type) != video->codec.mpeg4avc.rau_type)
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateVideoEncoderProfile",
                                     "video encoder[%u] rau_type 0x%X not supported",
                                     transcoder,
                                     video->codec.mpeg4avc.rau_type));
                break;
            }

            if((video->codec.mpeg4avc.rau_length == 0) || (video_codec_caps.codec.mpeg4_avc.rau_max_length < video->codec.mpeg4avc.rau_length))
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateVideoEncoderProfile",
                                     "video encoder[%u] rau_length %u not supported. Max rau_len %u",
                                     transcoder,
                                     video->codec.mpeg4avc.rau_length,
                                     video_codec_caps.codec.mpeg4_avc.rau_max_length));
                break;
            }

            if(video_codec_caps.codec.mpeg4_avc.num_max_b_frames < video->codec.mpeg4avc.num_b_frames)
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateVideoEncoderProfile",
                                     "video encoder[%u] num_b_frames %u not supported. Max num_b_frames %u",
                                     transcoder,
                                     video->codec.mpeg4avc.num_b_frames,
                                     video_codec_caps.codec.mpeg4_avc.num_max_b_frames));
                break;
            }

            if((video_codec_caps.codec.mpeg4_avc.key_frame_modes & video->codec.mpeg4avc.key_frame_rate) != video->codec.mpeg4avc.key_frame_rate)
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateVideoEncoderProfile",
                                     "video encoder[%u] key_frame_rate %u not supported.",
                                     transcoder,
                                     video->codec.mpeg4avc.key_frame_rate));
                break;
            }

            if((video_codec_caps.codec.mpeg4_avc.restricted_sample_aspect_ratio_flag == TRUE)
                && (video_codec_caps.codec.mpeg4_avc.restricted_sample_aspect_ratio != video->codec.mpeg4avc.sample_aspect_ratio))
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateVideoEncoderProfile",
                                     "video encoder[%u] sample_aspect_ratio %u not supported.",
                                     transcoder,
                                     video->codec.mpeg4avc.sample_aspect_ratio));

                break;
            }

        }
        else if (video->format == VIDEO_ENCODING_FORMAT_MPEG2)
        {
            /* MPEG2 related configurations are validated here. */
            if((video_codec_caps.codec.mpeg2.gop_types & video->codec.mpeg2.gop_type) != video->codec.mpeg2.gop_type)
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateVideoEncoderProfile",
                                     "video encoder[%u] gop_type %u not supported.",
                                     transcoder,
                                     video->codec.mpeg2.gop_type));
                break;
            }

            if((video->codec.mpeg2.gop_length == 0) || (video_codec_caps.codec.mpeg2.gop_max_length < video->codec.mpeg4avc.rau_length))
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateVideoEncoderProfile",
                                     "video encoder[%u] gop_length %u not supported. Max len %u",
                                     transcoder,
                                     video->codec.mpeg2.gop_length,
                                     video_codec_caps.codec.mpeg2.gop_max_length));
                break;
            }

            if(video_codec_caps.codec.mpeg2.max_num_b_frames < video->codec.mpeg2.num_b_frames)
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateVideoEncoderProfile",
                                     "video encoder[%u] num_b_frames %u not supported. Max num_b_frames %u",
                                     transcoder,
                                     video->codec.mpeg2.num_b_frames,
                                     video_codec_caps.codec.mpeg2.max_num_b_frames));
                break;
            }

            if((video_codec_caps.codec.mpeg2.display_aspect_ratios & video->codec.mpeg2.display_aspect_ratio) != video->codec.mpeg2.display_aspect_ratio)
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateVideoEncoderProfile",
                                     "video encoder[%u] display_aspect_ratio 0x%X not supported.",
                                     transcoder,
                                     video->codec.mpeg2.display_aspect_ratio));
                break;
            }

        }

        /* Get Video Codec profile level capabilities. */
        video_profile_level_caps.encoder_format = video->format;
        video_profile_level_caps.encoder_format_profile = video->format_profile;
        video_profile_level_caps.encoder_format_profile_level = video->format_profile_level;

        hdi_status = HDISHIM_GetVideoEncoderCodecProfileLevelCapabilities(transcoder,&video_profile_level_caps);

        if(hdi_status != OK)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateVideoEncoderProfile",
                                     "HDISHIM_GetVideoEncoderCodecProfileLevelCapabilities(%u) Failed [%d] for profile level 0x%X",
                                     transcoder,
                                     hdi_status,
                                     video->format_profile_level));
            break;
        }

        /* Validate codec profile level configuration one by one. */
        if(video->rate_control == BIT_RATE_VARIABLE)
        {
            if(video->avg_bit_rate > video->ceiling_bit_rate)
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateVideoEncoderProfile",
                                     "video encoder[%u] Average Bit rate %u is above Ceiling bit rate %u",
                                     transcoder,
                                     video->avg_bit_rate,
                                     video->ceiling_bit_rate));
                break;
            }

            if((video->ceiling_bit_rate < video_profile_level_caps.min_bit_rate) ||
                        (video->ceiling_bit_rate > video_profile_level_caps.max_bit_rate))
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateVideoEncoderProfile",
                                     "video encoder[%u] Ceiling bit rate %u out of range (%u to %u)",
                                     transcoder,
                                     video->ceiling_bit_rate,
                                     video_profile_level_caps.min_bit_rate,
                                     video_profile_level_caps.max_bit_rate));
                break;
            }

            if((video->avg_bit_rate < video_profile_level_caps.min_bit_rate) ||
                                (video->avg_bit_rate > video_profile_level_caps.max_bit_rate))
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateVideoEncoderProfile",
                                     "video encoder[%u] Average bit rate %u out of range (%u to %u)",
                                     transcoder,
                                     video->avg_bit_rate,
                                     video_profile_level_caps.min_bit_rate,
                                     video_profile_level_caps.max_bit_rate));
                break;
            }
        }
        else if(video->rate_control == (UBYTE)BIT_RATE_CONSTANT)
        {
            if((video->ceiling_bit_rate < video_profile_level_caps.min_bit_rate) ||
                            (video->ceiling_bit_rate > video_profile_level_caps.max_bit_rate))
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateVideoEncoderProfile",
                                     "video encoder[%u] Ceiling bit rate %u out of range (%u to %u)",
                                     transcoder,
                                     video->ceiling_bit_rate,
                                     video_profile_level_caps.min_bit_rate,
                                     video_profile_level_caps.max_bit_rate));
                break;
            }
        }

        if((video_profile_level_caps.frame_rates & video->frame_rate) != video->frame_rate)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateVideoEncoderProfile",
                                 "video encoder[%u] frame_rate 0x%X not supported.",
                                 transcoder,
                                 video->frame_rate));
            break;
        }

        if((video->resolution_height > video_profile_level_caps.max_resolution_height) ||
                                    (video->resolution_height < video_profile_level_caps.min_resolution_height))
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateVideoEncoderProfile",
                                 "video encoder[%u] resolution_height %u out of range (%u to %u)",
                                 transcoder,
                                 video->resolution_height,
                                 video_profile_level_caps.min_resolution_height,
                                 video_profile_level_caps.max_resolution_height));
            break;
        }

        if((video->resolution_width > video_profile_level_caps.max_resolution_width) ||
                                    (video->resolution_width < video_profile_level_caps.min_resolution_width))
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateVideoEncoderProfile",
                                 "video encoder[%u] resolution_width %u out of range (%u to %u)",
                                 transcoder,
                                 video->resolution_width,
                                 video_profile_level_caps.min_resolution_width,
                                 video_profile_level_caps.max_resolution_width));
            break;
        }

        ret_status = OK;

    }while(0);

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : TranscoderValidateAudioEncoderProfile
 *  Description   : Validates the Audio encoder profile against the driver capabilities
 *
 *  Parameters    :
 *                  DEVICE_NO: device number of the transcoder.
 *                  TRANCODER_PROFILE_AUDIO_ENCODER: pointer to a structure detailling capabilities.
 *  Changes       : None.
 *  Returns       :
 *                  OK: if the profile is valid.
 *                  NOT_OK: if the profile cant be supported.
 *
 ******************************************************************************/
static STATUS TranscoderValidateAudioEncoderProfile(DEVICE_NO transcoder, TRANCODER_PROFILE_AUDIO_ENCODER *audio)
{
    HDI_STATUS hdi_status = FEATURE_NOT_SUPPORTED;
    STATUS ret_status = NOT_OK;
    int i;

    AUDIO_ENCODER_CODEC_CAPABILITIES audio_codec_caps;
    AUDIO_ENCODER_CODEC_PROFILE_LEVEL_CAPABILITIES audio_profile_level_caps;
    AUDIO_ENCODER_CODEC_PROFILE_LEVEL_BIT_RATE_CAPABILITIES audio_profile_level_bitrate_caps;

    do
    {
        /* validate whether the audio encoding format is supported or not */
        if((f_transcoders[transcoder].audio_encoder_capability.encoding_formats & audio->format) != audio->format)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateAudioEncoderProfile",
                                     "AudioEncoder[%u] encoding_format 0x%X not supported",
                                     transcoder,
                                     audio->format));
            break;
        }

        /* Get Audio Encoder Codec Capabilities */
        audio_codec_caps.encoder_format = audio->format;

        hdi_status = HDISHIM_GetAudioCodecCapabilities(transcoder, &audio_codec_caps);

        if(hdi_status != OK)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateAudioEncoderProfile",
                                     "HDISHIM_GetAudioCodecCapabilities(%u) Failed [%d]",
                                     transcoder,
                                     hdi_status));
            break;
        }

        /* Validate Audio Encoder Codec generic configuration one by one */
        if((audio_codec_caps.encoder_format_profiles & audio->format_profile) != audio->format_profile)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateAudioEncoderProfile",
                                     "AudioEncoder[%u] format_profile 0x%X not supported",
                                     transcoder,
                                     audio->format_profile));
            break;
        }

        if(audio->channel_select == HDISHIM_AUDIO_ENCODER_FEATURE_MONO_MIX)
        {
            if((audio_codec_caps.features & HDISHIM_AUDIO_ENCODER_FEATURE_MONO_MIX) != HDISHIM_AUDIO_ENCODER_FEATURE_MONO_MIX)
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateAudioEncoderProfile",
                                         "AudioEncoder[%u] Channel select Mono Mixnot supported",
                                         transcoder));
                break;
            }
        }

        if((audio_codec_caps.rate_controls & audio->rate_control) != audio->rate_control)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateAudioEncoderProfile",
                                     "AudioEncoder[%u] rate_control 0x%X not supported",
                                     transcoder,
                                     audio->rate_control));
            break;
        }

        /* Validate Audio Encoder Codec specific configurations*/
        if (audio->format == AUDIO_ENCODING_MPEG_ISO)
        {
            /* MPEG ISO specific configurations are validated here */
            if ((audio->codec.mpeg_iso.emphasis != HDISHIM_AUDIO_ENCODER_MPEG_ISO_EMPHASIS_NONE)
                && ((audio_codec_caps.codec.mpeg_iso->features & HDISHIM_AUDIO_ENCODER_CODEC_MPEG_ISO_FEATURE_CAN_SET_EMPHASIS)
                        != HDISHIM_AUDIO_ENCODER_CODEC_MPEG_ISO_FEATURE_CAN_SET_EMPHASIS))
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateAudioEncoderProfile",
                                     "AudioEncoder[%u] emphasis 0x%X not supported",
                                     transcoder,
                                     audio->codec.mpeg_iso.emphasis));
                break;
            }

            if ((audio->codec.mpeg_iso.generate_crc != FALSE)
                && ((audio_codec_caps.codec.mpeg_iso->features & HDISHIM_AUDIO_ENCODER_CODEC_MPEG_ISO_FEATURE_CAN_GENERATE_CRC)
                        != HDISHIM_AUDIO_ENCODER_CODEC_MPEG_ISO_FEATURE_CAN_GENERATE_CRC))
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateAudioEncoderProfile",
                                     "AudioEncoder[%u] CRC Generation not supported",
                                     transcoder));
                break;
            }
        }

        /* Get Audio Encoder Codec profile level capabilities */
        audio_profile_level_caps.encoder_format = audio->format;
        audio_profile_level_caps.encoder_format_profile = audio->format_profile;
        audio_profile_level_caps.encoder_format_profile_level = audio->format_profile_level;

        hdi_status = HDISHIM_GetAudioEncoderCodecProfileLevelCapabilities(
                                                    transcoder,
                                                    &audio_profile_level_caps);
        if(hdi_status != OK)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateAudioEncoderProfile",
                                     "HDISHIM_xxxxProfileLevelCapabilities(%u) Failed [%d] for profile level 0x%X",
                                     transcoder,
                                     hdi_status,
                                     audio->format_profile_level));
            break;
        }

        /* Audio Encoder Codec profile level configurations are validated here. */

        audio_profile_level_bitrate_caps.encoder_format = audio->format;
        audio_profile_level_bitrate_caps.encoder_format_profile = audio->format_profile;
        audio_profile_level_bitrate_caps.encoder_format_profile_level = audio->format_profile_level;
        audio_profile_level_bitrate_caps.sample_rate = audio->sample_rate;

        /* Get Audio Encoder Codec profile level Bit rate capabilities. */
        hdi_status = HDISHIM_GetAudioEncoderCodecProfileLevelBitRateCapabilities(
                                                    transcoder,
                                                    &audio_profile_level_bitrate_caps);
        if(hdi_status != OK)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateAudioEncoderProfile",
                                     "HDISHIM_xxxxBitRateCapabilities(%u) Failed [%d] for profile level 0x%X sample rate 0x%X",
                                     transcoder,
                                     hdi_status,
                                     audio->format_profile_level,
                                     audio->sample_rate));
            break;
        }

        for(i=0; i<audio_profile_level_bitrate_caps.num_bit_rates; i++)
        {
            if(audio_profile_level_bitrate_caps.bit_rates[i] == audio->ceilng_bit_rate)
            {
                break;
            }
        }

        if(i >= audio_profile_level_bitrate_caps.num_bit_rates)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateAudioEncoderProfile",
                                     "AudioEncoder[%u] ceiling bit rate [0x%X] not supported for profile level 0x%X sample rate 0x%X",
                                     transcoder,
                                     audio->ceilng_bit_rate,
                                     audio->format_profile_level,
                                     audio->sample_rate));
            break;
        }

        if (audio->rate_control == BIT_RATE_VARIABLE)
        {
            for(i=0; i<audio_profile_level_bitrate_caps.num_bit_rates; i++)
            {
                if(audio_profile_level_bitrate_caps.bit_rates[i] == audio->avg_bit_rate)
                {
                    break;
                }
            }

            if(i >= audio_profile_level_bitrate_caps.num_bit_rates)
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateAudioEncoderProfile",
                                     "AudioEncoder[%u] Average bit rate [0x%X] not supported for profile level 0x%X sample rate 0x%X",
                                     transcoder,
                                     audio->ceilng_bit_rate,
                                     audio->format_profile_level,
                                     audio->sample_rate));
                break;
            }

        }

        ret_status  = OK;

    }while(0);

    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : TranscoderValidateProfiles
 *  Description   : Validates the transcoder capabilities
 *
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : OK on valid transcoder profile configuration
 *                  NOT_OK on any invalid configuration
 *
 ******************************************************************************/
static STATUS TranscoderValidateProfiles(void)
{
    STATUS status = OK;
    int i,j;

    if (xc_num_transcoders > 0)
    {
        /* Validate Every transcoder profile configuration against eachtranscoder device. */
        for (i = 0; ((i < xc_num_transcoders) && (status == OK)); i++)
        {
            for (j = 0; ((j < f_num_trans_profiles) && (status == OK)); j++)
            {
                status  = TranscoderValidateMuxerProfile(i, &f_trans_profiles[j].muxer);

                if (status != OK)
                {
                    TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateProfiles",
                                     "FAILED! in muxer[%u] validation of profile <%s>.",
                                     i,f_trans_profiles[j].profile_name));
                    break;
                }

                status = TranscoderValidateVideoEncoderProfile(i, &f_trans_profiles[j].video);

                if (status != OK)
                {
                    TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateProfiles",
                                     "FAILED! in video encoder[%u] validation of profile <%s>.",
                                     i,f_trans_profiles[j].profile_name));
                    break;
                }

                status = TranscoderValidateAudioEncoderProfile(i, &f_trans_profiles[j].audio);

                if (status != OK)
                {
                    TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateProfiles",
                                     "FAILED! in audio encoder[%u] validation of profile <%s>.",
                                     i,f_trans_profiles[j].profile_name));
                    break;
                }
            }
        }
    }
    else
    {
        status = NOT_OK;
        TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateProfiles",
                         "FAILED! Transcoders not available."));

    }

    if (f_num_trans_profiles > TRANSCODER_MAX_NUM_PROFILES)
    {
        TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderValidateProfiles",
                         "FAILED! number of profiles %u Exceeded the limit %u.",
                         f_num_trans_profiles,
                         TRANSCODER_MAX_NUM_PROFILES));
        status = NOT_OK;
    }

    return status;
}
#endif /* VALIDATE_TRANSCODER_PROFILE_CONFIGURATION */

/*******************************************************************************
 *
 *  TranscoderMapXXXXXXX are the mapper functions maps the transcoder profile
 *  properties XML configuration to the corresponding HDI Values.
 *
 * Transcoder profile properties' string constants are chosen based on UMS
 * string constants to avoid string conversions.
 *
 ******************************************************************************/


/*******************************************************************************
 *
 *  Function Name : TranscoderMapVideoEncodingFormat
 *  Description   : Maps the encoding format string in the xml to
 *                : hdi shim value
 *
 *  Parameters    : prof_indx,pStr
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS TranscoderMapVideoEncodingFormat(ULONG prof_indx, const TRANSCODER_STRING pStr)
{
    STATUS status = OK;

    TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderMapVideoEncodingFormat",
                       "PROFILE NUM:%u Encoding Format %s",
                       prof_indx,
                       pStr));

    if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_CODEC_MPEG4_AVC) == 0)
    {
        f_trans_profiles[prof_indx].video.format = VIDEO_ENCODING_FORMAT_MPEG4_AVC;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_CODEC_MPEG2) == 0)
    {
        f_trans_profiles[prof_indx].video.format = VIDEO_ENCODING_FORMAT_MPEG2;
    }
    else
    {
        TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderMapVideoEncodingFormat",
                       "PROFILE NUM:%u FAILED! Unknown Encoding Format %s",
                       prof_indx,
                       pStr));
        status = NOT_OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TranscoderMapVideoEncodingProfile
 *  Description   : Maps the encoding profile string in the xml to
 *                : hdi shim value
 *
 *  Parameters    : prof_indx,pStr
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS TranscoderMapVideoEncodingProfile(ULONG prof_indx, const TRANSCODER_STRING pStr)
{
    STATUS status = OK;

    TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderMapVideoEncodingProfile",
                       "PROFILE NUM:%u Encoding Profile %s",
                       prof_indx,
                       pStr));

    switch (f_trans_profiles[prof_indx].video.format)
    {
        case VIDEO_ENCODING_FORMAT_MPEG4_AVC:
        {
            if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_CBP) == 0)
            {
                f_trans_profiles[prof_indx].video.format_profile = HDISHIM_VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_CBP;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_BP) == 0)
            {
                f_trans_profiles[prof_indx].video.format_profile = HDISHIM_VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_BP;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_XP) == 0)
            {
                f_trans_profiles[prof_indx].video.format_profile = HDISHIM_VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_XP;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_MP) == 0)
            {
                f_trans_profiles[prof_indx].video.format_profile = HDISHIM_VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_MP;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_HiP) == 0)
            {
                f_trans_profiles[prof_indx].video.format_profile = HDISHIM_VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_HiP;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_Hi10P) == 0)
            {
                f_trans_profiles[prof_indx].video.format_profile = HDISHIM_VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_Hi10P;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_Hi422P) == 0)
            {
                f_trans_profiles[prof_indx].video.format_profile = HDISHIM_VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_Hi422P;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_Hi444P) == 0)
            {
                f_trans_profiles[prof_indx].video.format_profile = HDISHIM_VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_Hi444P;
            }
            else
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderMapVideoEncodingProfile",
                               "PROFILE NUM:%u FAILED! Unknown MPEG4 AVC Profile %s",
                               prof_indx,
                               pStr));

                status = NOT_OK;
            }
            break;
        }

        case VIDEO_ENCODING_FORMAT_MPEG2:
        {
            if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG2_PROFILE_SP) == 0)
            {
                f_trans_profiles[prof_indx].video.format_profile = HDISHIM_VIDEO_ENCODER_MPEG2_CODEC_PROFILE_SP;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG2_PROFILE_MP) == 0)
            {
                f_trans_profiles[prof_indx].video.format_profile = HDISHIM_VIDEO_ENCODER_MPEG2_CODEC_PROFILE_MP;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG2_PROFILE_422P) == 0)
            {
                f_trans_profiles[prof_indx].video.format_profile = HDISHIM_VIDEO_ENCODER_MPEG2_CODEC_PROFILE_422P;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG2_PROFILE_SNR) == 0)
            {
                f_trans_profiles[prof_indx].video.format_profile = HDISHIM_VIDEO_ENCODER_MPEG2_CODEC_PROFILE_SNR;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG2_PROFILE_SP_SPATIAL) == 0)
            {
                f_trans_profiles[prof_indx].video.format_profile = HDISHIM_VIDEO_ENCODER_MPEG2_CODEC_PROFILE_SP_SPATIAL;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG2_PROFILE_HP) == 0)
            {
                f_trans_profiles[prof_indx].video.format_profile = HDISHIM_VIDEO_ENCODER_MPEG2_CODEC_PROFILE_HP;
            }
            else
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderMapVideoEncodingProfile",
                               "PROFILE NUM:%u FAILED! Unknown MEPG2 Profile %s",
                               prof_indx,
                               pStr));
                status = NOT_OK;
            }

            break;
        }

        default:
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderMapVideoEncodingProfile",
                       "PROFILE NUM:%u FAILED! Unknown Encoding Profile %s",
                       prof_indx,
                       pStr));
            status = NOT_OK;
            break;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TranscoderMapVideoEncodingProfileLevel
 *  Description   : Maps the profile level string in the xml to
 *                : hdi shim value
 *
 *  Parameters    : prof_indx,pStr
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS TranscoderMapVideoEncodingProfileLevel(ULONG prof_indx, const TRANSCODER_STRING pStr)
{
    STATUS status = OK;

    TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderMapVideoEncodingProfileLevel",
                       "PROFILE NUM:%u Encoding Profile Level %s",
                       prof_indx,
                       pStr));

    switch (f_trans_profiles[prof_indx].video.format)
    {
        case VIDEO_ENCODING_FORMAT_MPEG4_AVC:
        {
            if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L1) == 0)
            {
                f_trans_profiles[prof_indx].video.format_profile_level = VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L1;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L1B) == 0)
            {
                f_trans_profiles[prof_indx].video.format_profile_level = VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L1b;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L1_1) == 0)
            {
                f_trans_profiles[prof_indx].video.format_profile_level = VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L1_1;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L1_2) == 0)
            {
                f_trans_profiles[prof_indx].video.format_profile_level = VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L1_2;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L1_3) == 0)
            {
                f_trans_profiles[prof_indx].video.format_profile_level = VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L1_3;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L2) == 0)
            {
                f_trans_profiles[prof_indx].video.format_profile_level = VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L2;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L2_1) == 0)
            {
                f_trans_profiles[prof_indx].video.format_profile_level = VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L2_1;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L2_2) == 0)
            {
                f_trans_profiles[prof_indx].video.format_profile_level = VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L2_2;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L3) == 0)
            {
                f_trans_profiles[prof_indx].video.format_profile_level = VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L3;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L3_1) == 0)
            {
                f_trans_profiles[prof_indx].video.format_profile_level = VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L3_1;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L3_2) == 0)
            {
                f_trans_profiles[prof_indx].video.format_profile_level = VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L3_2;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L4) == 0)
            {
                f_trans_profiles[prof_indx].video.format_profile_level = VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L4;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L4_1) == 0)
            {
                f_trans_profiles[prof_indx].video.format_profile_level = VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L4_1;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L4_2) == 0)
            {
                f_trans_profiles[prof_indx].video.format_profile_level = VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L4_2;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L5) == 0)
            {
                f_trans_profiles[prof_indx].video.format_profile_level = VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L5;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L5_1) == 0)
            {
                f_trans_profiles[prof_indx].video.format_profile_level = VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L5_1;
            }
            else
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderMapVideoEncodingProfileLevel",
                               "PROFILE NUM:%u FAILED! Unknown MPEG4 AVC Profile Level %s",
                               prof_indx,
                               pStr));
                status = NOT_OK;
            }
            break;
        }

        case VIDEO_ENCODING_FORMAT_MPEG2:
        {
            if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG2_PROFILE_LVL_LL) == 0)
            {
                f_trans_profiles[prof_indx].video.format_profile_level = HDISHIM_VIDEO_ENCODER_MPEG2_CODEC_PROFILE_LEVEL_LL;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG2_PROFILE_LVL_ML) == 0)
            {
                f_trans_profiles[prof_indx].video.format_profile_level = HDISHIM_VIDEO_ENCODER_MPEG2_CODEC_PROFILE_LEVEL_ML;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG2_PROFILE_LVL_H_14) == 0)
            {
                f_trans_profiles[prof_indx].video.format_profile_level = HDISHIM_VIDEO_ENCODER_MPEG2_CODEC_PROFILE_LEVEL_H_14;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG2_PROFILE_LVL_HL) == 0)
            {
                f_trans_profiles[prof_indx].video.format_profile_level = HDISHIM_VIDEO_ENCODER_MPEG2_CODEC_PROFILE_LEVEL_HL;
            }
            else
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderMapVideoEncodingProfileLevel",
                               "PROFILE NUM:%u FAILED! Unknown MEPG2 Profile Level %s",
                               prof_indx,
                               pStr));
                status = NOT_OK;
            }

            break;
        }

        default:
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderMapVideoEncodingProfileLevel",
                           "PROFILE NUM:%u FAILED! Unknown Encoding Profile Level %s",
                           prof_indx,
                           pStr));

            status = NOT_OK;
            break;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TranscoderMapVideoEncoderFrameRate
 *  Description   : Maps the Frame rate string in the xml to
 *                : hdi shim value
 *
 *  Parameters    : prof_indx,pStr
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS TranscoderMapVideoEncoderFrameRate(ULONG prof_indx, const TRANSCODER_STRING pStr)
{
    STATUS status = OK;

    TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderMapVideoEncoderFrameRate",
                       "PROFILE NUM:%u Frame Rate %s",
                       prof_indx,
                       pStr));


    if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_23_976) == 0)
    {
        f_trans_profiles[prof_indx].video.frame_rate = HDISHIM_VIDEO_ENCODER_FRAME_RATE_23_976;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_24) == 0)
    {
        f_trans_profiles[prof_indx].video.frame_rate = HDISHIM_VIDEO_ENCODER_FRAME_RATE_24;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_25) == 0)
    {
        f_trans_profiles[prof_indx].video.frame_rate = HDISHIM_VIDEO_ENCODER_FRAME_RATE_25;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_29_97) == 0)
    {
        f_trans_profiles[prof_indx].video.frame_rate = HDISHIM_VIDEO_ENCODER_FRAME_RATE_29_97;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_30) == 0)
    {
        f_trans_profiles[prof_indx].video.frame_rate = HDISHIM_VIDEO_ENCODER_FRAME_RATE_30;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_50) == 0)
    {
        f_trans_profiles[prof_indx].video.frame_rate = HDISHIM_VIDEO_ENCODER_FRAME_RATE_50;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_59_94) == 0)
    {
        f_trans_profiles[prof_indx].video.frame_rate = HDISHIM_VIDEO_ENCODER_FRAME_RATE_59_94;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_60) == 0)
    {
        f_trans_profiles[prof_indx].video.frame_rate = HDISHIM_VIDEO_ENCODER_FRAME_RATE_60;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_7_493) == 0)
    {
        f_trans_profiles[prof_indx].video.frame_rate = HDISHIM_VIDEO_ENCODER_FRAME_RATE_7_493;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_10) == 0)
    {
        f_trans_profiles[prof_indx].video.frame_rate = HDISHIM_VIDEO_ENCODER_FRAME_RATE_10;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_11_988) == 0)
    {
        f_trans_profiles[prof_indx].video.frame_rate = HDISHIM_VIDEO_ENCODER_FRAME_RATE_11_988;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_12) == 0)
    {
        f_trans_profiles[prof_indx].video.frame_rate = HDISHIM_VIDEO_ENCODER_FRAME_RATE_12;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_12_5)== 0)
    {
        f_trans_profiles[prof_indx].video.frame_rate = HDISHIM_VIDEO_ENCODER_FRAME_RATE_12_5;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_14_985) == 0)
    {
        f_trans_profiles[prof_indx].video.frame_rate = HDISHIM_VIDEO_ENCODER_FRAME_RATE_14_985;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_15) == 0)
    {
        f_trans_profiles[prof_indx].video.frame_rate = HDISHIM_VIDEO_ENCODER_FRAME_RATE_15;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_20) == 0)
    {
        f_trans_profiles[prof_indx].video.frame_rate = HDISHIM_VIDEO_ENCODER_FRAME_RATE_20;
    }
    else
    {
        TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderMapVideoEncoderFrameRate",
                       "PROFILE NUM:%u FAILED! Unknown Frame Rate %s",
                       prof_indx,
                       pStr));
        status  = NOT_OK;
    }


    return status;
}

/*******************************************************************************
 *
 *  Function Name : TranscoderMapVideoEncoderSAR
 *  Description   : Maps the Sample Aspect ratio string in the xml to
 *                : hdi shim value
 *
 *  Parameters    : prof_indx,pStr
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS TranscoderMapVideoEncoderSAR(ULONG prof_indx, const TRANSCODER_STRING pStr)
{
    STATUS status = OK;

    TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderMapVideoEncoderSAR",
                       "PROFILE NUM:%u MPEG4 AVC Sample Aspect Ratio %s",
                       prof_indx,
                       pStr));

    if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_1_1) == 0)
    {
        f_trans_profiles[prof_indx].video.codec.mpeg4avc.sample_aspect_ratio = HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_1_1;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_12_11) == 0)
    {
        f_trans_profiles[prof_indx].video.codec.mpeg4avc.sample_aspect_ratio = HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_12_11;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_10_11) == 0)
    {
        f_trans_profiles[prof_indx].video.codec.mpeg4avc.sample_aspect_ratio = HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_10_11;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_16_11) == 0)
    {
        f_trans_profiles[prof_indx].video.codec.mpeg4avc.sample_aspect_ratio = HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_16_11;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_40_33) == 0)
    {
        f_trans_profiles[prof_indx].video.codec.mpeg4avc.sample_aspect_ratio = HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_40_33;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_24_11) == 0)
    {
        f_trans_profiles[prof_indx].video.codec.mpeg4avc.sample_aspect_ratio = HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_24_11;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_20_11) == 0)
    {
        f_trans_profiles[prof_indx].video.codec.mpeg4avc.sample_aspect_ratio = HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_20_11;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_32_11) == 0)
    {
        f_trans_profiles[prof_indx].video.codec.mpeg4avc.sample_aspect_ratio = HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_32_11;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_80_33) == 0)
    {
        f_trans_profiles[prof_indx].video.codec.mpeg4avc.sample_aspect_ratio = HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_80_33;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_18_11) == 0)
    {
        f_trans_profiles[prof_indx].video.codec.mpeg4avc.sample_aspect_ratio = HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_18_11;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_15_11) == 0)
    {
        f_trans_profiles[prof_indx].video.codec.mpeg4avc.sample_aspect_ratio = HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_15_11;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_64_33) == 0)
    {
        f_trans_profiles[prof_indx].video.codec.mpeg4avc.sample_aspect_ratio = HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_64_33;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_160_99)== 0)
    {
        f_trans_profiles[prof_indx].video.codec.mpeg4avc.sample_aspect_ratio = HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_160_99;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_EXTENDED) == 0)
    {
        f_trans_profiles[prof_indx].video.codec.mpeg4avc.sample_aspect_ratio = HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_EXTENDED;
    }
    else
    {
        TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderMapVideoEncoderSAR",
                       "PROFILE NUM:%u FAILED! Unknown MPEG4 AVC Sample Aspect Ratio %s",
                       prof_indx,
                       pStr));
        status  = NOT_OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TranscoderMapVideoEncoderDisplayAspectRatio
 *  Description   : Maps the Display Aspect ratio string in the xml to
 *                : hdi shim value
 *
 *  Parameters    : prof_indx,pStr
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS TranscoderMapVideoEncoderDisplayAspectRatio(ULONG prof_indx, const TRANSCODER_STRING pStr)
{
    STATUS status = OK;

    TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderMapVideoEncoderDisplayAspectRatio",
                       "PROFILE NUM:%u MPEG4 AVC Sample Aspect Ratio %s",
                       prof_indx,
                       pStr));

    if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG2_DISPLAY_ASPECT_RATIO_1_1) == 0)
    {
        f_trans_profiles[prof_indx].video.codec.mpeg2.display_aspect_ratio  = HDISHIM_VIDEO_ENCODER_DISPLAY_ASPECT_RATIO_1_1;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG2_DISPLAY_ASPECT_RATIO_4_3) == 0)
    {
        f_trans_profiles[prof_indx].video.codec.mpeg2.display_aspect_ratio = HDISHIM_VIDEO_ENCODER_DISPLAY_ASPECT_RATIO_4_3;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG2_DISPLAY_ASPECT_RATIO_16_9) == 0)
    {
        f_trans_profiles[prof_indx].video.codec.mpeg2.display_aspect_ratio = HDISHIM_VIDEO_ENCODER_DISPLAY_ASPECT_RATIO_16_9;
    }
    else
    {
        TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderMapVideoEncoderDisplayAspectRatio",
                       "PROFILE NUM:%u FAILED! Unknown MPEG2 Display Aspect Ratio %s",
                       prof_indx,
                       pStr));
        status  = NOT_OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TranscoderConvertToHDIAudioEncoderBitRate
 *  Description   : Converts the Bit rate string to
 *                : hdi shim value
 *
 *  Parameters    : prof_indx,pStr
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS TranscoderConvertToHDIAudioEncoderBitRate(const TRANSCODER_STRING pStr, AUDIO_ENCODER_BIT_RATE *bit_rate)
{
    STATUS status = OK;

    if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_16_Kbps) == 0)
    {
        *bit_rate   = AUDIO_ENCODER_BIT_RATE_16_Kbps;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_20_Kbps) == 0)
    {
        *bit_rate   = AUDIO_ENCODER_BIT_RATE_20_Kbps;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_32_Kbps) == 0)
    {
        *bit_rate   = AUDIO_ENCODER_BIT_RATE_32_Kbps;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_40_Kbps) == 0)
    {
        *bit_rate   = AUDIO_ENCODER_BIT_RATE_40_Kbps;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_44_1_Kbps) == 0)
    {
        *bit_rate   = AUDIO_ENCODER_BIT_RATE_44_1_Kbps;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_48_Kbps) == 0)
    {
        *bit_rate   = AUDIO_ENCODER_BIT_RATE_48_Kbps;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_50_Kbps) == 0)
    {
        *bit_rate   = AUDIO_ENCODER_BIT_RATE_50_Kbps;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_52_Kbps) == 0)
    {
        *bit_rate   = AUDIO_ENCODER_BIT_RATE_52_Kbps;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_56_Kbps) == 0)
    {
        *bit_rate   = AUDIO_ENCODER_BIT_RATE_56_Kbps;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_64_Kbps) == 0)
    {
        *bit_rate   = AUDIO_ENCODER_BIT_RATE_64_Kbps;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_80_Kbps) == 0)
    {
        *bit_rate   = AUDIO_ENCODER_BIT_RATE_80_Kbps;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_96_Kbps) == 0)
    {
        *bit_rate   = AUDIO_ENCODER_BIT_RATE_96_Kbps;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_100_Kbps) == 0)
    {
        *bit_rate   = AUDIO_ENCODER_BIT_RATE_100_Kbps;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_112_Kbps) == 0)
    {
        *bit_rate   = AUDIO_ENCODER_BIT_RATE_112_Kbps;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_128_Kbps) == 0)
    {
        *bit_rate   = AUDIO_ENCODER_BIT_RATE_128_Kbps;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_160_Kbps) == 0)
    {
        *bit_rate   = AUDIO_ENCODER_BIT_RATE_160_Kbps;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_192_Kbps) == 0)
    {
        *bit_rate   = AUDIO_ENCODER_BIT_RATE_192_Kbps;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_200_Kbps) == 0)
    {
        *bit_rate   = AUDIO_ENCODER_BIT_RATE_200_Kbps;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_226_Kbps) == 0)
    {
        *bit_rate   = AUDIO_ENCODER_BIT_RATE_226_Kbps;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_256_Kbps) == 0)
    {
        *bit_rate   = AUDIO_ENCODER_BIT_RATE_256_Kbps;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_300_Kbps) == 0)
    {
        *bit_rate   = AUDIO_ENCODER_BIT_RATE_300_Kbps;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_320_Kbps) == 0)
    {
        *bit_rate   = AUDIO_ENCODER_BIT_RATE_320_Kbps;
    }
    else
    {
        status = NOT_OK;
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : TranscoderMapAudioEncodingFormat
 *  Description   : Maps the Encoding format configured in the xml to
 *                : hdi shim value
 *
 *  Parameters    : prof_indx,pStr
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS TranscoderMapAudioEncodingFormat(ULONG prof_indx, const TRANSCODER_STRING pStr)
{
    STATUS status = OK;

    TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderMapAudioEncodingFormat",
                       "PROFILE NUM:%u Encoding Format %s",
                       prof_indx,
                       pStr));


    if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_FORMAT_MPEG_ISO) == 0)
    {
        f_trans_profiles[prof_indx].audio.format = AUDIO_ENCODING_MPEG_ISO;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_FORMAT_AAC_ADTS) == 0)
    {
        f_trans_profiles[prof_indx].audio.format = AUDIO_ENCODING_AAC_ADTS;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_FORMAT_AAC_LOAS) == 0)
    {
        f_trans_profiles[prof_indx].audio.format = AUDIO_ENCODING_AAC_LOAS;
    }
    else
    {
        TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderMapAudioEncodingFormat",
                           "PROFILE NUM:%u Unknown Encoding Format %s",
                           prof_indx,
                           pStr));

        status = NOT_OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TranscoderMapAudioEncoderProfile
 *  Description   : Maps the Profile string configured in the xml to
 *                : hdi shim value
 *
 *  Parameters    : prof_indx,pStr
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS TranscoderMapAudioEncoderProfile(ULONG prof_indx, const TRANSCODER_STRING pStr)
{
    STATUS status = OK;

    TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderMapAudioEncoderProfile",
                       "PROFILE NUM:%u Encoding Profile %s",
                       prof_indx,
                       pStr));

    switch (f_trans_profiles[prof_indx].audio.format)
    {
        case AUDIO_ENCODING_AAC_LOAS:
        case AUDIO_ENCODING_AAC_ADTS:
            if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_AAC_PROFILE_LC) == 0)
            {
                f_trans_profiles[prof_indx].audio.format_profile = AUDIO_ENCODER_AAC_CODEC_PROFILE_LC;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_AAC_PROFILE_HE) == 0)
            {
                f_trans_profiles[prof_indx].audio.format_profile = AUDIO_ENCODER_AAC_CODEC_PROFILE_HE;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_AAC_PROFILE_HE_V2) == 0)
            {
                f_trans_profiles[prof_indx].audio.format_profile = AUDIO_ENCODER_AAC_CODEC_PROFILE_HE_V2;
            }
            else
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderMapAudioEncoderProfile",
                           "PROFILE NUM:%u Unknown AAC Profile %s",
                           prof_indx,
                           pStr));
                status = NOT_OK;
            }

            break;

        case AUDIO_ENCODING_MPEG_ISO:
            if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_ISO_PROFILE_11172_P3_L1) == 0)
            {
                f_trans_profiles[prof_indx].audio.format_profile = AUDIO_ENCODER_MPEG_ISO_CODEC_PROFILE_11172_P3_L1;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_ISO_PROFILE_11172_P3_L2) == 0)
            {
                f_trans_profiles[prof_indx].audio.format_profile = AUDIO_ENCODER_MPEG_ISO_CODEC_PROFILE_11172_P3_L2;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_ISO_PROFILE_11172_P3_L3) == 0)
            {
                f_trans_profiles[prof_indx].audio.format_profile = AUDIO_ENCODER_MPEG_ISO_CODEC_PROFILE_11172_P3_L3;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_ISO_PROFILE_13818_P3_L1) == 0)
            {
                f_trans_profiles[prof_indx].audio.format_profile = AUDIO_ENCODER_MPEG_ISO_CODEC_PROFILE_13818_P3_L1;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_ISO_PROFILE_13818_P3_L2) == 0)
            {
                f_trans_profiles[prof_indx].audio.format_profile = AUDIO_ENCODER_MPEG_ISO_CODEC_PROFILE_13818_P3_L2;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_ISO_PROFILE_13818_P3_L3) == 0)
            {
                f_trans_profiles[prof_indx].audio.format_profile = AUDIO_ENCODER_MPEG_ISO_CODEC_PROFILE_13818_P3_L3;
            }
            else
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderMapAudioEncoderProfile",
                           "PROFILE NUM:%u Unknown MPEG ISO Profile %s",
                           prof_indx,
                           pStr));
                status = NOT_OK;
            }
            break;

            default:
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderMapAudioEncoderProfile",
                           "PROFILE NUM:%u Unknown Encoding Profile %s",
                           prof_indx,
                           pStr));
                status = NOT_OK;
                break;
    }


    return status;
}

/*******************************************************************************
 *
 *  Function Name : TranscoderMapAudioEncoderProfileLevel
 *  Description   : Maps the Profile Level string configured in the xml to
 *                : hdi shim value
 *
 *  Parameters    : prof_indx,pStr
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS TranscoderMapAudioEncoderProfileLevel(ULONG prof_indx, const TRANSCODER_STRING pStr)
{
    STATUS status = OK;

    TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderMapAudioEncoderProfileLevel",
                       "PROFILE NUM:%u Encoding Profile Level %s",
                       prof_indx,
                       pStr));


    switch (f_trans_profiles[prof_indx].audio.format)
    {
        case AUDIO_ENCODING_AAC_LOAS:
        case AUDIO_ENCODING_AAC_ADTS:
            if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_AAC_PROFILE_LVL_L1) == 0)
            {
                f_trans_profiles[prof_indx].audio.format_profile_level = AUDIO_ENCODER_AAC_CODEC_PROFILE_LEVEL_L1;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_AAC_PROFILE_LVL_L2) == 0)
            {
                f_trans_profiles[prof_indx].audio.format_profile_level = AUDIO_ENCODER_AAC_CODEC_PROFILE_LEVEL_L2;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_AAC_PROFILE_LVL_L3) == 0)
            {
                f_trans_profiles[prof_indx].audio.format_profile_level = AUDIO_ENCODER_AAC_CODEC_PROFILE_LEVEL_L3;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_AAC_PROFILE_LVL_L4) == 0)
            {
                f_trans_profiles[prof_indx].audio.format_profile_level = AUDIO_ENCODER_AAC_CODEC_PROFILE_LEVEL_L4;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_AAC_PROFILE_LVL_L5) == 0)
            {
                f_trans_profiles[prof_indx].audio.format_profile_level = AUDIO_ENCODER_AAC_CODEC_PROFILE_LEVEL_L5;
            }
            else
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderMapAudioEncoderProfileLevel",
                       "PROFILE NUM:%u FAILED! Unknown AAC Profile Level %s",
                       prof_indx,
                       pStr));
                status = NOT_OK;
            }

            break;

        case AUDIO_ENCODING_MPEG_ISO:
            break;

        default:
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderMapAudioEncoderProfileLevel",
                   "PROFILE NUM:%u FAILED! Unknown Encoding Profile Level %s",
                   prof_indx,
                   pStr));

            status = NOT_OK;
            break;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TranscoderMapAudioEncoderCeilingBitRate
 *  Description   : Maps the Ceiling bit rate string configured in the xml to
 *                : hdi shim value
 *
 *  Parameters    : prof_indx,pStr
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS TranscoderMapAudioEncoderCeilingBitRate(ULONG prof_indx, const TRANSCODER_STRING pStr)
{
    STATUS status;
    AUDIO_ENCODER_BIT_RATE bit_rate;

    status  = TranscoderConvertToHDIAudioEncoderBitRate(
                                pStr,
                                &bit_rate);
    if (status == OK)
    {
        f_trans_profiles[prof_indx].audio.ceilng_bit_rate = (ULONG)bit_rate;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TranscoderMapAudioEncoderAverageBitRate
 *  Description   : Maps the Average bit rate string configured in the xml to
 *                : hdi shim value
 *
 *  Parameters    : prof_indx,pStr
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS TranscoderMapAudioEncoderAverageBitRate(ULONG prof_indx, const TRANSCODER_STRING pStr)
{
    STATUS status;
    AUDIO_ENCODER_BIT_RATE bit_rate;

    status  = TranscoderConvertToHDIAudioEncoderBitRate(
                                pStr,
                                &bit_rate);
    if (status == OK)
    {
        f_trans_profiles[prof_indx].audio.avg_bit_rate = (ULONG)bit_rate;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TranscoderMapAudioEncoderSampleRate
 *  Description   : Maps the sample rate string configured in the xml to hdi shim value
 *                :
 *
 *  Parameters    : prof_indx,pStr
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS TranscoderMapAudioEncoderSampleRate(ULONG prof_indx, const TRANSCODER_STRING pStr)
{
    STATUS status = OK;

    TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderMapAudioEncoderSampleRate",
                   "PROFILE NUM:%u Encoding Sample Rate %s",
                   prof_indx,
                   pStr));

    if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_SAMPLE_RATE_8_KHZ) == 0)
    {
        f_trans_profiles[prof_indx].audio.sample_rate = HDISHIM_AUDIO_ENCODER_SAMPLE_RATE_8_KHZ;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_SAMPLE_RATE_11_025_KHZ) == 0)
    {
        f_trans_profiles[prof_indx].audio.sample_rate = HDISHIM_AUDIO_ENCODER_SAMPLE_RATE_11_025_KHZ;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_SAMPLE_RATE_12_KHZ) == 0)
    {
        f_trans_profiles[prof_indx].audio.sample_rate = HDISHIM_AUDIO_ENCODER_SAMPLE_RATE_12_KHZ;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_SAMPLE_RATE_16_KHZ) == 0)
    {
        f_trans_profiles[prof_indx].audio.sample_rate = HDISHIM_AUDIO_ENCODER_SAMPLE_RATE_16_KHZ;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_SAMPLE_RATE_20_05_KHZ) == 0)
    {
        f_trans_profiles[prof_indx].audio.sample_rate = HDISHIM_AUDIO_ENCODER_SAMPLE_RATE_20_05_KHZ;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_SAMPLE_RATE_24_KHZ) == 0)
    {
        f_trans_profiles[prof_indx].audio.sample_rate = HDISHIM_AUDIO_ENCODER_SAMPLE_RATE_24_KHZ;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_SAMPLE_RATE_32_KHZ) == 0)
    {
        f_trans_profiles[prof_indx].audio.sample_rate = HDISHIM_AUDIO_ENCODER_SAMPLE_RATE_32_KHZ;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_SAMPLE_RATE_44_1_KHZ) == 0)
    {
        f_trans_profiles[prof_indx].audio.sample_rate = HDISHIM_AUDIO_ENCODER_SAMPLE_RATE_44_1_KHZ;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_SAMPLE_RATE_48_KHZ) == 0)
    {
        f_trans_profiles[prof_indx].audio.sample_rate = HDISHIM_AUDIO_ENCODER_SAMPLE_RATE_48_KHZ;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_SAMPLE_RATE_64_KHZ) == 0)
    {
        f_trans_profiles[prof_indx].audio.sample_rate = HDISHIM_AUDIO_ENCODER_SAMPLE_RATE_64_KHZ;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_SAMPLE_RATE_88_2_KHZ) == 0)
    {
        f_trans_profiles[prof_indx].audio.sample_rate = HDISHIM_AUDIO_ENCODER_SAMPLE_RATE_88_2_KHZ;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_SAMPLE_RATE_96_KHZ) == 0)
    {
        f_trans_profiles[prof_indx].audio.sample_rate = HDISHIM_AUDIO_ENCODER_SAMPLE_RATE_96_KHZ;
    }
    else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_SAMPLE_RATE_AUTO) == 0)
    {
        f_trans_profiles[prof_indx].audio.sample_rate = HDISHIM_AUDIO_ENCODER_SAMPLE_RATE_AUTO;
    }
    else
    {
        TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderMapAudioEncoderSampleRate",
                       "PROFILE NUM:%u FAILED! Unknown Sample Rate %s",
                       prof_indx,
                       pStr));
        status = NOT_OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TranscoderMapAudioEncoderEmphasis
 *  Description   : Maps the emphasis string configured in the xml to hdi shim value
 *                :
 *
 *  Parameters    : prof_indx,pStr
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS TranscoderMapAudioEncoderEmphasis(ULONG prof_indx, const TRANSCODER_STRING pStr)
{
    STATUS status = OK;

    TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderMapAudioEncoderEmphasis",
                   "PROFILE NUM:%u MPEG ISO Emphasis %s",
                   prof_indx,
                   pStr));

    switch (f_trans_profiles[prof_indx].audio.format)
    {
        case AUDIO_ENCODING_MPEG_ISO:
            if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_CODEC_MPEG_ISO_EMPHASIS_NONE) == 0)
            {
                f_trans_profiles[prof_indx].audio.codec.mpeg_iso.emphasis = HDISHIM_AUDIO_ENCODER_MPEG_ISO_EMPHASIS_NONE;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_CODEC_MPEG_ISO_EMPHASIS_50_15) == 0)
            {
                f_trans_profiles[prof_indx].audio.codec.mpeg_iso.emphasis = HDISHIM_AUDIO_ENCODER_MPEG_ISO_EMPHASIS_50_15;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_CODEC_MPEG_ISO_EMPHASIS_CCITT_J17) == 0)
            {
                f_trans_profiles[prof_indx].audio.codec.mpeg_iso.emphasis = HDISHIM_AUDIO_ENCODER_MPEG_ISO_EMPHASIS_CCITT_J17;
            }
            else
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderMapAudioEncoderEmphasis",
                               "PROFILE NUM:%u FAILED! Unknown MPEG ISO Emphasis %s",
                               prof_indx,
                               pStr));
                status  = NOT_OK;
            }

            break;

        default:
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderMapAudioEncoderEmphasis",
                           "PROFILE NUM:%u FAILED! Unknown Codec [%u] to Map Emphasis %s",
                           prof_indx,
                           f_trans_profiles[prof_indx].audio.format,
                           pStr));
            status  = NOT_OK;
            break;
    }

    return status;
}

/******************************************************************************
 * @brief   This function is used as the memory allocation function for the
 *          context created to configure the properties using the property config XML.
 *          This function must not be accessed anywhere else as it allocated memory
 *          from global heap
 * @param[in]  uint32_t size  : Size of memory required
 *
 * @return   void * - pointer to buffer allocated if successful
 *           NULL - on failure
 ******************************************************************************/
static void *TRANSCODE_Ctx_Mem_Alloc(uint32_t size)
{
    return (PseudoMalloc((size_t)size));
}

/******************************************************************************
 * @brief   This function is used as the memory free function for the
 *          context created to configure the properties using the property config XML.
 *          This function must not be accessed anywhere else as it frees memory
 *          allocated from global heap
 * @param[in] void *ptr  : pointer to buffer to be freed
 *
 * @return   SYSTEM_STATUS_OK
 ******************************************************************************/
static SYSTEM_STATUS TRANSCODE_Ctx_Mem_Free(void *ptr)
{
    PseudoFree(ptr);

    return SYSTEM_STATUS_OK;
}

const TRANSCODER_STRING TRANSCODE_IXML_GetChildTextNodeValue(SYSTEMUTIL_XML_Element_t parent)
{
    SYSTEMUTIL_XML_Node_t node = SYSTEMUTIL_XML_Node_getFirstChild(
                                                (SYSTEMUTIL_XML_Node_t)parent);
    const TRANSCODER_STRING string = NULL;

    if (node != NULL)
    {
        if (SYSTEMUTIL_XML_Node_getNodeType(node) == eTEXT_NODE)
        {
            string = SYSTEMUTIL_XML_Node_getNodeValue(node);
        }
    }

    return string;
}

SYSTEMUTIL_XML_Node_t TRANSCODE_IXML_NodeGetChildNode(SYSTEMUTIL_XML_Node_t nodeptr,const TRANSCODER_STRING localname)
{
    SYSTEMUTIL_XML_Node_t test_node;

    test_node = SYSTEMUTIL_XML_Node_getFirstChild(nodeptr);

    while (test_node != NULL)
    {
        const TRANSCODER_STRING test_name = SYSTEMUTIL_XML_Node_getNodeName(test_node);

        if (test_name != NULL)
        {
            if (TRANSCODER_STRCMP(test_name, localname) == 0)
            {
                break;
            }
        }

        test_node = SYSTEMUTIL_XML_Node_getNextSibling(test_node);
    }

    return test_node;
}

const TRANSCODER_STRING TRANSCODE_IXML_NodeGetChildElementValue(SYSTEMUTIL_XML_Node_t nodeptr,const TRANSCODER_STRING name)
{
    SYSTEMUTIL_XML_Node_t node;
    const TRANSCODER_STRING value;

    value = NULL;
    node = TRANSCODE_IXML_NodeGetChildNode(nodeptr, name);

    if (node != NULL)
    {
        if (SYSTEMUTIL_XML_Node_getNodeType(node) == eELEMENT_NODE)
        {
            value = TRANSCODE_IXML_GetChildTextNodeValue((SYSTEMUTIL_XML_Element_t)node);
        }
    }

    return value;
}

/*******************************************************************************
 *
 *  Function Name : TranscoderReadMuxerProfile
 *  Description   : reads the muxer profile
 *                :
 *
 *  Parameters    : prof_indx,pnode
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS TranscoderReadMuxerProfile(ULONG prof_indx, SYSTEMUTIL_XML_Element_t pnode)
{
    STATUS status = NOT_OK;
    ULONG num_nodes = 0;
    UBYTE idx = 0;

    SYSTEMUTIL_XML_NodeList_t clist = NULL;           /*clist: Container Node List */
    SYSTEMUTIL_XML_NodeList_t mlist = NULL;           /*pslist: Properties Sub-elements Node List */
    SYSTEMUTIL_XML_NodeList_t slist = NULL;           /*pslist: Properties Sub-elements Node List */
    SYSTEMUTIL_XML_Node_t   cnode = NULL;             /*cnode: Container Node */
    SYSTEMUTIL_XML_Node_t   mnode = NULL;
    SYSTEMUTIL_XML_Node_t   node = NULL;

    const TRANSCODER_STRING pStr = NULL;

    do
    {
        mlist = SYSTEMUTIL_XML_Element_getElementsByTagName(
                            (SYSTEMUTIL_XML_Element_t)pnode,
                            (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_MUXER);
        if (NULL == mlist)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadMuxerProfile",
                                     "PROFILE NUM:%u FAILED! to Read <%s> tag",
                                     prof_indx,
                                     TRANSCODER_PROF_CONFIG_ELEM_MUXER));
            break; /*DO-WHILE loop */
        }


        mnode = SYSTEMUTIL_XML_NodeList_item(mlist, 0);

        /*<container type="MPEG2_TS">*/
        clist = SYSTEMUTIL_XML_Element_getElementsByTagName(
                            (SYSTEMUTIL_XML_Element_t)mnode,
                            (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER);

        if (NULL == clist)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadMuxerProfile",
                                     "PROFILE NUM:%u FAILED! To Read <%s> tag",
                                     prof_indx,
                                     TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER));
            break; /*DO-WHILE loop */
        }


        cnode = SYSTEMUTIL_XML_NodeList_item(clist, 0);

        pStr = SYSTEMUTIL_XML_Element_getAttribute(
                                    (SYSTEMUTIL_XML_Element_t)cnode,
                                    (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_TYPE);
        if(pStr == NULL)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadMuxerProfile",
                                     "PROFILE NUM:%u FAILED! To Get Attrib <%s> in <%s> tag",
                                     prof_indx,
                                     TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_TYPE,
                                     TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER));
            break;
        }

        TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadMuxerProfile",
                           "PROFILE NUM:%u Container type %s", prof_indx, pStr));

        if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS) == 0)
        {
            f_trans_profiles[prof_indx].muxer.container_type = MUXER_CONTAINER_TYPE_MPEG2_TS;
        }
        else
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadMuxerProfile",
                               "PROFILE NUM:%u FAILED! Unknown Muxer Container type %s", prof_indx, pStr));
            break;
        }


        /*<packet_size>188</packet_size>*/
        pStr = TRANSCODE_IXML_NodeGetChildElementValue(
                        cnode,
                        (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_PACKET_SIZE);

        if(pStr == NULL)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadMuxerProfile",
                               "PROFILE NUM:%u FAILED! to Get Child Element %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_PACKET_SIZE));
            break;
        }

        TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadMuxerProfile",
                           "PROFILE NUM:%u MPEG2 TS Pocket Size %s",
                           prof_indx,
                           pStr));

        if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_PACKET_SIZE_188) == 0)
        {
            f_trans_profiles[prof_indx].muxer.container.mpeg2_ts.packet_size = MUXER_CONTAINER_MPEG2_TS_PACKET_SIZE_188;
        }
        else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_PACKET_SIZE_192) == 0)
        {
            f_trans_profiles[prof_indx].muxer.container.mpeg2_ts.packet_size = MUXER_CONTAINER_MPEG2_TS_PACKET_SIZE_192;
        }
        else
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadMuxerProfile",
                               "PROFILE NUM:%u FAILED! Unknown MPEG2 TS Packet Size %s",
                               prof_indx,
                               pStr));
            break;
        }


        TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadMuxerProfile",
                           "PROFILE NUM:%u MPEG2 TS Bit Rate Control %s",
                           prof_indx,
                           pStr));

        /*<bit_rate_control>"VBR"</bit_rate_control>*/
        pStr = TRANSCODE_IXML_NodeGetChildElementValue(cnode,
                        (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_BIT_RATE_CONTROL);
        if(pStr == NULL)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadMuxerProfile",
                               "PROFILE NUM:%u FAILED! to Get Child Element %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_BIT_RATE_CONTROL));
            break;
        }

        if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_BIT_RATE_CONTROL_VARIABLE) == 0)
        {
            f_trans_profiles[prof_indx].muxer.container.mpeg2_ts.rate_control = BIT_RATE_VARIABLE;
        }
        else if ((TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_BIT_RATE_CONTROL_CONSTANT) == 0))
        {
            f_trans_profiles[prof_indx].muxer.container.mpeg2_ts.rate_control = BIT_RATE_CONSTANT;
        }
        else
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadMuxerProfile",
                               "PROFILE NUM:%u FAILED! Unknown MPEG2 TS Bit Rate Control %s",
                               prof_indx,
                               pStr));
            break;
        }

        /*<bit_rate>21000</bit_rate>*/
        pStr = TRANSCODE_IXML_NodeGetChildElementValue(
                            cnode,
                            (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_MUXER_BIT_RATE);

        if(pStr == NULL)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadMuxerProfile",
                               "PROFILE NUM:%u FAILED! to Get Child Element %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_MUXER_BIT_RATE));
            break;
        }

        TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadMuxerProfile",
                           "PROFILE NUM:%u MPEG2 TS Bit Rate %s",
                           prof_indx,
                           pStr));

        f_trans_profiles[prof_indx].muxer.container.mpeg2_ts.ceiling_bit_rate = atoi((char *)pStr);

        /*<dit_control>"TRUE"</dit_control>*/
        pStr = TRANSCODE_IXML_NodeGetChildElementValue(
                                cnode,
                                (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_DIT_CONTROL);

        if(pStr == NULL)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadMuxerProfile",
                               "PROFILE NUM:%u FAILED! to Get Child Element %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_DIT_CONTROL));

            break;
        }

        TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadMuxerProfile",
                           "PROFILE NUM:%u MPEG2 TS DIT Control %s",
                           prof_indx,
                           pStr));


        if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_BOOL_TRUE) == 0)
        {
            f_trans_profiles[prof_indx].muxer.container.mpeg2_ts.dit_control = TRUE;
        }
        else  if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_BOOL_FALSE) == 0)
        {
            f_trans_profiles[prof_indx].muxer.container.mpeg2_ts.dit_control = FALSE;
        }
        else
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadMuxerProfile",
                               "PROFILE NUM:%u FAILED! Unknown MPEG2 TS DIT Control %s",
                               prof_indx,
                               pStr));
            break;
        }

        /*<psi_control>"FALSE"</psi_control>*/
        pStr = TRANSCODE_IXML_NodeGetChildElementValue(
                        cnode,
                        (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_PSI_CONTROL);

        if(pStr == NULL)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadMuxerProfile",
                               "PROFILE NUM:%u FAILED! to Get Child Element %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_PSI_CONTROL));
            break;
        }

        TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadMuxerProfile",
                           "PROFILE NUM:%u MPEG2 TS PSI Control %s",
                           prof_indx,
                           pStr));


        if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_BOOL_FALSE) == 0)
        {
            f_trans_profiles[prof_indx].muxer.container.mpeg2_ts.psi_control = FALSE;
        }
        else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_BOOL_TRUE) == 0)
        {
            f_trans_profiles[prof_indx].muxer.container.mpeg2_ts.psi_control = TRUE;
        }
        else
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadMuxerProfile",
                               "PSI Control (%s) Not Supported", pStr));
            break;
        }


        /*<pmt_pid>100</pmt_pid>*/
        pStr = TRANSCODE_IXML_NodeGetChildElementValue(
                            cnode,
                            (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_PMT_PID);

        if(pStr == NULL)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadMuxerProfile",
                               "PROFILE NUM:%u FAILED! to Get Child Element %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_PMT_PID));
            break;
        }

        TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadMuxerProfile",
                           "PROFILE NUM:%u MPEG2 TS PMT PID %s",
                           prof_indx,
                           pStr));

        f_trans_profiles[prof_indx].muxer.container.mpeg2_ts.pmt_pid = atoi((char *)pStr);

        /*<pcr_pid>102</pcr_pid>*/
        pStr = TRANSCODE_IXML_NodeGetChildElementValue(
                            cnode,
                            (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_PCR_PID);

        if(pStr == NULL)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadMuxerProfile",
                               "PROFILE NUM:%u FAILED! to Get Child Element %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_PCR_PID));
            break;
        }

        TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadMuxerProfile",
                           "PROFILE NUM:%u MPEG2 TS PMT PID %s",
                           prof_indx,
                           pStr));

        f_trans_profiles[prof_indx].muxer.container.mpeg2_ts.pcr_pid = atoi((char *)pStr);


        /*<ts_id>1</ts_id>*/
        pStr = TRANSCODE_IXML_NodeGetChildElementValue(
                            cnode,
                            (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_ID);

        if(pStr == NULL)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadMuxerProfile",
                               "PROFILE NUM:%u FAILED! to Get Child Element %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_ID));
            break;
        }

        TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadMuxerProfile",
                           "PROFILE NUM:%u MPEG2 TS TS ID %s",
                           prof_indx,
                           pStr));

        f_trans_profiles[prof_indx].muxer.container.mpeg2_ts.ts_id = atoi((char *)pStr);


        /*<program_num>1</program_num>*/
        pStr = TRANSCODE_IXML_NodeGetChildElementValue(
                            cnode,
                            (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_PROGRAM_NUMBER);

        if(pStr == NULL)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadMuxerProfile",
                               "PROFILE NUM:%u FAILED! to Get Child Element %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_PROGRAM_NUMBER));
            break;
        }

        TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadMuxerProfile",
                           "PROFILE NUM:%u MPEG2 TS Program Number %s",
                           prof_indx,
                           pStr));

        f_trans_profiles[prof_indx].muxer.container.mpeg2_ts.program_number = atoi((char *)pStr);


        /*<stream type ="VIDEO" pid =200 streamid =8 streamtype=250> */
        slist = SYSTEMUTIL_XML_Element_getElementsByTagName(
                            (SYSTEMUTIL_XML_Element_t)mnode,
                            (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_STREAM);

        if (NULL == slist)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadMuxerProfile",
                                     "PROFILE NUM:%u FAILED! to Read <%s> tag",
                                     prof_indx,
                                     TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_STREAM));
            break; /*DO-WHILE loop */
        }

        num_nodes = SYSTEMUTIL_XML_NodeList_length(slist);

        if (num_nodes > TRANSCODER_MAX_MPEG2_STREAM)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadMuxerProfile",
                                     "PROFILE NUM:%u Too Many <%s> tags Present",
                                     prof_indx,
                                     TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_STREAM));
            break;
        }

        f_trans_profiles[prof_indx].muxer.container.mpeg2_ts.num_streams= (UBYTE)num_nodes;

        for (idx = 0u; idx < num_nodes; idx++)
        {
            node = SYSTEMUTIL_XML_NodeList_item(slist, idx);

            if (node != NULL)
            {

                pStr = SYSTEMUTIL_XML_Element_getAttribute(
                                            (SYSTEMUTIL_XML_Element_t)node,
                                            (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_STREAM_TYPE);

                if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_STREAM_VIDEO) == 0)
                {
                    f_trans_profiles[prof_indx].muxer.container.mpeg2_ts.streams[idx].comp = VIDEO_STREAM;
                }
                else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_STREAM_AUDIO) == 0)
                {
                    f_trans_profiles[prof_indx].muxer.container.mpeg2_ts.streams[idx].comp = AUDIO_STREAM;
                }
                else
                {
                    TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadMuxerProfile",
                                       "stream type (%s) Not Supported", pStr));
                    break;
                }


                pStr = SYSTEMUTIL_XML_Element_getAttribute(
                                            (SYSTEMUTIL_XML_Element_t)node,
                                            (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_STREAM_PID);
                if(pStr == NULL)
                {
                    TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadMuxerProfile",
                                     "PROFILE NUM:%u FAILED! To Get Attrib <%s> in <%s> tag occarance %u",
                                     prof_indx,
                                     TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_STREAM_PID,
                                     TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_STREAM,
                                     idx));
                    break;
                }

                f_trans_profiles[prof_indx].muxer.container.mpeg2_ts.streams[idx].es_pid = atoi((char *)pStr);


                pStr = SYSTEMUTIL_XML_Element_getAttribute(
                                            (SYSTEMUTIL_XML_Element_t)node,
                                            (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_STREAM_ID);
                if(pStr == NULL)
                {
                    TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadMuxerProfile",
                                     "PROFILE NUM:%u FAILED! To Get Attrib <%s> in <%s> tag occarance %u",
                                     prof_indx,
                                     TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_STREAM_ID,
                                     TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_STREAM,
                                     idx));
                    break;
                }

                f_trans_profiles[prof_indx].muxer.container.mpeg2_ts.streams[idx].stream_id = atoi((char *)pStr);

                pStr = SYSTEMUTIL_XML_Element_getAttribute(
                                            (SYSTEMUTIL_XML_Element_t)node,
                                            (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_STREAM_STREAMTYPE);
                if(pStr == NULL)
                {
                    TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadMuxerProfile",
                                     "PROFILE NUM:%u FAILED! To Get Attrib <%s> in <%s> tag occarance %u",
                                     prof_indx,
                                     TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_STREAM_STREAMTYPE,
                                     TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_STREAM,
                                     idx));

                    break;
                }

                f_trans_profiles[prof_indx].muxer.container.mpeg2_ts.streams[idx].stream_type = atoi((char *)pStr);

            }
            else
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadMuxerProfile",
                                 "PROFILE NUM:%u FAILED! To Read <%s> tag occarance %u",
                                 prof_indx,
                                 TRANSCODER_PROF_CONFIG_ELEM_MUXER_CONTAINER_MPEG2_TS_STREAM,
                                 idx));
                break;
            }
        }

        if (idx < num_nodes)
        {
            break;
        }

        status = OK;

    }while(false);

    if(NULL != clist)
    {
        SYSTEMUTIL_XML_NodeList_free(clist);
    }

    if(NULL != slist)
    {
        SYSTEMUTIL_XML_NodeList_free(slist);
    }

    if(NULL != mlist)
    {
        SYSTEMUTIL_XML_NodeList_free(mlist);
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : TranscoderReadVideoEncoderCodecProfile
 *  Description   : reads the Video encoder codec profile
 *                :
 *
 *  Parameters    : prof_indx,vnode
 *
 *  Changes       : transcoder profile structure
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS TranscoderReadVideoEncoderCodecProfile(ULONG prof_indx, SYSTEMUTIL_XML_Node_t vnode)
{
    SYSTEMUTIL_XML_NodeList_t codec_list = NULL;
    SYSTEMUTIL_XML_Node_t   codec_node = NULL;

    const TRANSCODER_STRING pStr = NULL;
    STATUS  status = NOT_OK;

    do
    {
        codec_list = SYSTEMUTIL_XML_Element_getElementsByTagName(
                        (SYSTEMUTIL_XML_Element_t)vnode,
                        (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_CODEC);

        if (NULL == codec_list)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderCodecProfile",
                                     "PROFILE NUM:%u FAILED! to Read <%s> tag",
                                     prof_indx,
                                     TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_CODEC));
            break; /*DO-WHILE loop */
        }

        codec_node = SYSTEMUTIL_XML_NodeList_item(codec_list, 0);

        if (f_trans_profiles[prof_indx].video.format == VIDEO_ENCODING_FORMAT_MPEG4_AVC)
        {
            /*<entropy_mode>"CAVLC"</entropy_mode>*/
            pStr = TRANSCODE_IXML_NodeGetChildElementValue(
                            codec_node,
                            (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_ENTROPY_MODE);

            if(pStr == NULL)
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderCodecProfile",
                               "PROFILE NUM:%u FAILED! to Get Child Element %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_ENTROPY_MODE));
                break;
            }

            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderCodecProfile",
                           "PROFILE NUM:%u MPEG4 AVC Entropy Mode %s",
                           prof_indx,
                           pStr));

            if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_ENTROPY_MODE_CAVLC) == 0)
            {
                f_trans_profiles[prof_indx].video.codec.mpeg4avc.entropy_mode = HDISHIM_VIDEO_ENCODER_MPEG4_AVC_ENTROPY_MODE_CAVLC;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_ENTROPY_MODE_CABAC) == 0)
            {
                f_trans_profiles[prof_indx].video.codec.mpeg4avc.entropy_mode = HDISHIM_VIDEO_ENCODER_MPEG4_AVC_ENTROPY_MODE_CABAC;
            }
            else
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderCodecProfile",
                               "PROFILE NUM:%u FAILED! Unknown MPEG4 AVC Entropy Mode %s",
                               prof_indx,
                               pStr));
                break;
            }

            /*<rau_type>"OPEN"</rau_type>*/
            pStr = TRANSCODE_IXML_NodeGetChildElementValue(
                                codec_node,
                                (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_RAU_TYPE);
            if(pStr == NULL)
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderCodecProfile",
                               "PROFILE NUM:%u FAILED! to Get Child Element %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_RAU_TYPE));
                break;
            }

            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderCodecProfile",
                           "PROFILE NUM:%u MPEG4 AVC RAU Type %s",
                           prof_indx,
                           pStr));

            if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_RAU_TYPE_OPEN) == 0)
            {
                f_trans_profiles[prof_indx].video.codec.mpeg4avc.rau_type = HDISHIM_VIDEO_ENCODER_MPEG4_AVC_RAU_TYPE_OPEN;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_RAU_TYPE_CLOSE) == 0)
            {
                f_trans_profiles[prof_indx].video.codec.mpeg4avc.rau_type = HDISHIM_VIDEO_ENCODER_MPEG4_AVC_RAU_TYPE_CLOSE;
            }
            else
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderCodecProfile",
                           "PROFILE NUM:%u FAILED! Unknown MPEG4 AVC RAU Type %s",
                           prof_indx,
                           pStr));
                break;
            }

            /*<rau_length>25</rau_length>*/
            pStr = TRANSCODE_IXML_NodeGetChildElementValue(
                            codec_node,
                            (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_RAU_LENGTH);

            if(pStr == NULL)
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderCodecProfile",
                               "PROFILE NUM:%u FAILED! to Get Child Element %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_RAU_LENGTH));
                break;
            }

            f_trans_profiles[prof_indx].video.codec.mpeg4avc.rau_length = atoi((char *)pStr);


            /*<num_b_frames>3</num_b_frames>*/
            pStr = TRANSCODE_IXML_NodeGetChildElementValue(
                                codec_node,
                                (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_NUM_B_FRAMES);
            if(pStr == NULL)
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderCodecProfile",
                               "PROFILE NUM:%u FAILED! to Get Child Element %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_NUM_B_FRAMES));
                break;
            }

            f_trans_profiles[prof_indx].video.codec.mpeg4avc.num_b_frames = atoi((char *)pStr);

            /*<sample_aspect_ratio>"1:1"</sample_aspect_ratio>*/
            pStr = TRANSCODE_IXML_NodeGetChildElementValue(
                                codec_node,
                                (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR);
            if(pStr == NULL)
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderCodecProfile",
                               "PROFILE NUM:%u FAILED! to Get Child Element %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR));

                break;
            }

            if (TranscoderMapVideoEncoderSAR(prof_indx, pStr)!=OK)
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderProfile",
                                   "PROFILE NUM:%u FAILED! to Map Sample Aspect Ratio %s",
                                   prof_indx,
                                   pStr));
                break;
            }

            if (f_trans_profiles[prof_indx].video.codec.mpeg4avc.sample_aspect_ratio == HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_EXTENDED)
            {
                /*<ext_sample_aspect_ratio_width>100</ext_sample_aspect_ratio_width>*/
                pStr = TRANSCODE_IXML_NodeGetChildElementValue(
                                codec_node,
                                (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_EXT_WIDTH);
                if(pStr == NULL)
                {
                    TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderCodecProfile",
                                   "PROFILE NUM:%u FAILED! to Get Child Element %s",
                                   prof_indx,
                                   TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_EXT_WIDTH));
                    break;
                }

                f_trans_profiles[prof_indx].video.codec.mpeg4avc.ext_sample_aspect_ratio_width = atoi((char *)pStr);

                /*<ext_sample_aspect_ratio_height>102</ext_sample_aspect_ratio_width>*/
                pStr = TRANSCODE_IXML_NodeGetChildElementValue(
                                codec_node,
                                (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_EXT_HEIGHT);
                if(pStr == NULL)
                {
                    TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderCodecProfile",
                                   "PROFILE NUM:%u FAILED! to Get Child Element %s",
                                   prof_indx,
                                   TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_EXT_HEIGHT));
                    break;
                }

                f_trans_profiles[prof_indx].video.codec.mpeg4avc.ext_sample_aspect_ratio_height = atoi((char *)pStr);

            }

            /*<key_frame_rate>"IDR"</key_frame_rate>*/
            pStr = TRANSCODE_IXML_NodeGetChildElementValue(
                                codec_node,
                                (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_KEY_FRAME_RATE);
            if(pStr == NULL)
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderCodecProfile",
                               "PROFILE NUM:%u FAILED! to Get Child Element %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_KEY_FRAME_RATE));
                break;
            }

            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderCodecProfile",
                           "PROFILE NUM:%u MPEG4 AVC Key Aspect Ratio %s",
                           prof_indx,
                           pStr));

            if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_KEY_FRAME_RATE_IDR) == 0)
            {
                f_trans_profiles[prof_indx].video.codec.mpeg4avc.key_frame_rate = HDISHIM_VIDEO_ENCODER_MPEG4_AVC_KEY_FRAME_IDR;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_KEY_FRAME_RATE_IDR_I) == 0)
            {
                f_trans_profiles[prof_indx].video.codec.mpeg4avc.key_frame_rate = HDISHIM_VIDEO_ENCODER_MPEG4_AVC_KEY_FRAME_IDR_AND_I;
            }
            else
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderCodecProfile",
                           "PROFILE NUM:%u FAILED! Unknown MPEG4 AVC Key Aspect Ratio %s",
                           prof_indx,
                           pStr));
                break;
            }

        }
        else if (f_trans_profiles[prof_indx].video.format == VIDEO_ENCODING_FORMAT_MPEG2)
        {
            /*<gop_type>"OPEN"</gop_type>*/
            pStr = TRANSCODE_IXML_NodeGetChildElementValue(
                                codec_node,
                                (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG2_GOP_TYPE);
            if(pStr == NULL)
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderCodecProfile",
                               "PROFILE NUM:%u FAILED! to Get Child Element %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG2_GOP_TYPE));
                break;
            }

            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderCodecProfile",
                           "PROFILE NUM:%u MPEG2 GOP Type %s",
                           prof_indx,
                           pStr));

            if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG2_GOP_TYPE_OPEN) == 0)
            {
                f_trans_profiles[prof_indx].video.codec.mpeg2.gop_type  = HDISHIM_VIDEO_ENCODER_MPEG2_GOP_TYPE_OPEN;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG2_GOP_TYPE_CLOSE) == 0)
            {
                f_trans_profiles[prof_indx].video.codec.mpeg2.gop_type = HDISHIM_VIDEO_ENCODER_MPEG2_GOP_TYPE_CLOSED;
            }
            else
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderCodecProfile",
                           "PROFILE NUM:%u FAILED! Unknown MPEG2 GOP Type %s",
                           prof_indx,
                           pStr));
                break;
            }

            /*<gop_length>25</gop_length>*/
            pStr = TRANSCODE_IXML_NodeGetChildElementValue(
                            codec_node,
                            (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG2_GOP_LENGTH);

            if(pStr == NULL)
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderCodecProfile",
                               "PROFILE NUM:%u FAILED! to Get Child Element %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG2_GOP_LENGTH));
                break;
            }

            f_trans_profiles[prof_indx].video.codec.mpeg2.gop_length    = atoi((char *)pStr);


            /*<num_b_frames>3</num_b_frames>*/
            pStr = TRANSCODE_IXML_NodeGetChildElementValue(
                                codec_node,
                                (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG2_NUM_B_FRAMES);
            if(pStr == NULL)
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderCodecProfile",
                               "PROFILE NUM:%u FAILED! to Get Child Element %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG2_NUM_B_FRAMES));
                break;
            }

            f_trans_profiles[prof_indx].video.codec.mpeg2.num_b_frames  = atoi((char *)pStr);

            /*<display_aspect_ratio>1:1</display_aspect_ratio>*/
            pStr = TRANSCODE_IXML_NodeGetChildElementValue(
                                codec_node,
                                (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG2_DISPLAY_ASPECT_RATIO);
            if(pStr == NULL)
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderCodecProfile",
                               "PROFILE NUM:%u FAILED! to Get Child Element %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG2_DISPLAY_ASPECT_RATIO));

                break;
            }

            if (TranscoderMapVideoEncoderDisplayAspectRatio(prof_indx, pStr)!=OK)
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderProfile",
                                   "PROFILE NUM:%u FAILED! to Map Display Aspect Ratio %s",
                                   prof_indx,
                                   pStr));
                break;
            }
        }
        else
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderCodecProfile",
                       "PROFILE NUM:%u FAILED! Unknown Encoding Format",
                       prof_indx));
            break;
        }
        status = OK;

    }while (0);

    if(NULL != codec_list)
    {
        SYSTEMUTIL_XML_NodeList_free(codec_list);
    }
    return status;
}


/*******************************************************************************
 *
 *  Function Name : TranscoderReadVideoEncoderProfile
 *  Description   : reads the Video encoder profile
 *                :
 *
 *  Parameters    : prof_indx,pnode
 *
 *  Changes       : transcoder profile structure
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS TranscoderReadVideoEncoderProfile(ULONG prof_indx, SYSTEMUTIL_XML_Element_t pnode)
{
    STATUS status = NOT_OK;

    SYSTEMUTIL_XML_NodeList_t vlist = NULL;           /*pslist: Properties Sub-elements Node List */
    SYSTEMUTIL_XML_Node_t   vnode = NULL;

    const TRANSCODER_STRING pStr = NULL;

    do
    {
        /* Video encoder */
        vlist = SYSTEMUTIL_XML_Element_getElementsByTagName(
                                (SYSTEMUTIL_XML_Element_t)pnode,
                                (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER);

        if (NULL == vlist)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderProfile",
                                     "PROFILE NUM:%u FAILED! to Read <%s> tag",
                                     prof_indx,
                                     TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER));
            break; /*DO-WHILE loop */
        }

        vnode = SYSTEMUTIL_XML_NodeList_item(vlist, 0);

        /*<encoding_priority>"RT"</encoding_priority>*/
        pStr = TRANSCODE_IXML_NodeGetChildElementValue(
                            vnode,
                            (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_ENCODING_PRIORITY);

        if(pStr == NULL)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderProfile",
                               "PROFILE NUM:%u FAILED! to Get Child Element %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_ENCODING_PRIORITY));
            break;
        }

        TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderProfile",
                           "PROFILE NUM:%u Encoding Priority %s",
                           prof_indx,
                           pStr));

        if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_ENCODING_PRIORITY_REAL_TIME) == 0)
        {
            f_trans_profiles[prof_indx].video.priority = ENCODING_PRIORITY_REAL_TIME;
        }
        else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_ENCODING_PRIORITY_NON_REAL_TIME) == 0)
        {
            f_trans_profiles[prof_indx].video.priority = ENCODING_PRIORITY_NONREAL_TIME;
        }
        else
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderProfile",
                               "PROFILE NUM:%u FAILED! Unknown Encoding Priority %s",
                               prof_indx,
                               pStr));
            break;
        }


        /*<encoding_format>"MPEG4_AVC"</encoding_format>*/
        pStr = TRANSCODE_IXML_NodeGetChildElementValue(
                                vnode,
                                (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_FORMAT);
        if(pStr == NULL)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderProfile",
                               "PROFILE NUM:%u FAILED! to Get Child Element %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_FORMAT));
            break;
        }

        TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderProfile",
                           "PROFILE NUM:%u Encoding Format %s",
                           prof_indx,
                           pStr));

        if (TranscoderMapVideoEncodingFormat(prof_indx,pStr)!=OK)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderProfile",
                               "PROFILE NUM:%u FAILED! to Map Encoding Format %s",
                               prof_indx,
                               pStr));
            break;
        }


        /*<encoding_profile>"CBP"</encoding_profile>*/
        pStr = TRANSCODE_IXML_NodeGetChildElementValue(
                                vnode,
                                (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_PROFILE);

        if(pStr == NULL)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderProfile",
                               "PROFILE NUM:%u FAILED! to Get Child Element %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_PROFILE));

            break;
        }

        TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderProfile",
                           "PROFILE NUM:%u Encoding Profile %s",
                           prof_indx,
                           pStr));

        if (TranscoderMapVideoEncodingProfile(prof_indx, pStr)!=OK)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderProfile",
                               "PROFILE NUM:%u FAILED! to Map Encoding Profile %s",
                               prof_indx,
                               pStr));
            break;
        }

        /*<encoding_profile_level>"L1B"</encoding_profile_level>*/
        pStr = TRANSCODE_IXML_NodeGetChildElementValue(
                                vnode,
                                (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_PROFILE_LVL);

        if(pStr == NULL)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderProfile",
                               "PROFILE NUM:%u FAILED! to Get Child Element %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_PROFILE_LVL));
            break;
        }

        TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderProfile",
                           "PROFILE NUM:%u Encoding Profile Lvl %s",
                           prof_indx,
                           pStr));

        if (TranscoderMapVideoEncodingProfileLevel(prof_indx, pStr)!=OK)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderProfile",
                               "PROFILE NUM:%u FAILED! to Map Encoding Profile Level %s",
                               prof_indx,
                               pStr));
            break;
        }

        /*<bit_rate_control>"VBR"</bit_rate_control>*/
        pStr = TRANSCODE_IXML_NodeGetChildElementValue(
                                vnode,
                                (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_BIT_RATE_CONTROL);
        if(pStr == NULL)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderProfile",
                               "PROFILE NUM:%u FAILED! to Get Child Element %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_BIT_RATE_CONTROL));
            break;
        }

        TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderProfile",
                           "PROFILE NUM:%u Bit Rate Control %s",
                           prof_indx,
                           pStr));

        if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_BIT_RATE_CONTROL_VARIABLE) == 0)
        {
            f_trans_profiles[prof_indx].video.rate_control = BIT_RATE_VARIABLE;
        }
        else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_BIT_RATE_CONTROL_CONSTANT) == 0)
        {
            f_trans_profiles[prof_indx].video.rate_control = BIT_RATE_CONSTANT;
        }
        else
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderProfile",
                               "PROFILE NUM:%u FAILED! Unknown Bit Rate Control %s",
                               prof_indx,
                               pStr));
            break;
        }


        /*<ceiling_bit_rate>21000</ceiling_bit_rate>*/
        pStr = TRANSCODE_IXML_NodeGetChildElementValue(
                            vnode,
                            (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_CEILING_BIT_RATE);
        if(pStr == NULL)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderProfile",
                               "PROFILE NUM:%u FAILED! to Get Child Element %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_CEILING_BIT_RATE));
            break;
        }

        TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderProfile",
                           "PROFILE NUM:%u Ceiling Bit Rate %s",
                           prof_indx,
                           pStr));

        f_trans_profiles[prof_indx].video.ceiling_bit_rate = atoi((char *)pStr);

        /*<average_bit_rate>21000</average_bit_rate>*/
        pStr = TRANSCODE_IXML_NodeGetChildElementValue(
                            vnode,
                            (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_AVERAGE_BIT_RATE);
        if(pStr == NULL)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderProfile",
                               "PROFILE NUM:%u FAILED! to Get Child Element %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_AVERAGE_BIT_RATE));
            break;
        }

        TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderProfile",
                           "PROFILE NUM:%u Average Bit Rate %s",
                           prof_indx,
                           pStr));

        f_trans_profiles[prof_indx].video.avg_bit_rate = atoi((char *)pStr);


        /*<scan_type>"i"</scan_type>*/
        pStr = TRANSCODE_IXML_NodeGetChildElementValue(
                            vnode,
                            (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_SCAN_TYPE);
        if(pStr == NULL)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderProfile",
                               "PROFILE NUM:%u FAILED! to Get Child Element %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_SCAN_TYPE));
            break;
        }

        TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderProfile",
                           "PROFILE NUM:%u Scan Type %s",
                           prof_indx,
                           pStr));

        if (TRANSCODER_STRCMP(pStr,
                    TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_SCAN_TYPE_INTERLACED) == 0)
        {
            f_trans_profiles[prof_indx].video.scan_type = HDISHIM_VIDEO_ENCODER_SCAN_TYPE_INTERLACED;
        }
        else if (TRANSCODER_STRCMP(pStr,
                    TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_SCAN_TYPE_PROGRESSIVE) == 0)
        {
            f_trans_profiles[prof_indx].video.scan_type = HDISHIM_VIDEO_ENCODER_SCAN_TYPE_PROGRESSIVE;
        }
        else
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderProfile",
                               "PROFILE NUM:%u FAILED! Unknown Scan Type %s",
                               prof_indx,
                               pStr));
            break;
        }


        /*<frame_rate>25</frame_rate>*/
        pStr = TRANSCODE_IXML_NodeGetChildElementValue(
                        vnode,
                        (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE);

        if(pStr == NULL)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderProfile",
                               "PROFILE NUM:%u FAILED! to Get Child Element %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE));
            break;
        }

        if (TranscoderMapVideoEncoderFrameRate(prof_indx, pStr)!=OK)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderProfile",
                               "PROFILE NUM:%u FAILED! to Map Frame Rate %s",
                               prof_indx,
                               pStr));
            break;
        }



        /*<resolution>"430*720"</resolution>*/
        pStr = TRANSCODE_IXML_NodeGetChildElementValue(
                    vnode,
                    (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_RESOLUTION);

        if(pStr == NULL)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderProfile",
                               "PROFILE NUM:%u FAILED! to Get Child Element %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_RESOLUTION));
            break;
        }

        TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderProfile",
                           "PROFILE NUM:%u Resolution %s",
                           prof_indx,
                           pStr));

        sscanf((char *)pStr,
                "%u*%u",
                (unsigned int *)&f_trans_profiles[prof_indx].video.resolution_width,
                (unsigned int *)&f_trans_profiles[prof_indx].video.resolution_height);


        /*<auto_scene_detect>"TRUE"</auto_scene_detect>*/
        pStr = TRANSCODE_IXML_NodeGetChildElementValue(
                        vnode,
                        (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_AUTO_SCENE_DETECT);
        if(pStr == NULL)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderProfile",
                               "PROFILE NUM:%u FAILED! to Get Child Element %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_AUTO_SCENE_DETECT));
            break;
        }

        if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_BOOL_TRUE) == 0)
        {
            f_trans_profiles[prof_indx].video.auto_scene_detect = (UBYTE)TRUE;
        }
        else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_BOOL_FALSE) == 0)
        {
            f_trans_profiles[prof_indx].video.auto_scene_detect = (UBYTE)FALSE;
        }
        else
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadVideoEncoderProfile",
                               "PROFILE NUM:%u FAILED! Unknown Auto Scene Detect %s",
                               prof_indx,
                               pStr));
            break;
        }


        status = TranscoderReadVideoEncoderCodecProfile(prof_indx,vnode);


    }while(false);

    if(NULL != vlist)
    {
        SYSTEMUTIL_XML_NodeList_free(vlist);
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : TranscoderReadAudioEncoderProfile
 *  Description   : reads the Audio encoder profile
 *                :
 *
 *  Parameters    : prof_indx,pnode
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS TranscoderReadAudioEncoderProfile(ULONG prof_indx, SYSTEMUTIL_XML_Element_t pnode)
{
    STATUS status = NOT_OK;

    SYSTEMUTIL_XML_NodeList_t alist = NULL;           /*pslist: Properties Sub-elements Node List */
    SYSTEMUTIL_XML_Node_t   anode = NULL;             /*anone: Attribute Node */

    const TRANSCODER_STRING pStr = NULL;

    do
    {
        /* Audio encoder */
        alist = SYSTEMUTIL_XML_Element_getElementsByTagName(
                        (SYSTEMUTIL_XML_Element_t)pnode,
                        (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER);

        if (NULL == alist)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadAudioEncoderProfile",
                     "PROFILE NUM:%u FAILED! to Read <%s> tag",
                     prof_indx,
                     TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER));
            break;
        }


        anode = SYSTEMUTIL_XML_NodeList_item(alist, 0);

        /*<encoding_priority>"RT"</encoding_priority>*/
        pStr = TRANSCODE_IXML_NodeGetChildElementValue(
                        anode,
                        (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_ENCODING_PRIORITY);
        if(pStr == NULL)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadAudioEncoderProfile",
                               "PROFILE NUM:%u FAILED! to Get Child Element %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_ENCODING_PRIORITY));
            break;
        }

        TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadAudioEncoderProfile",
                           "PROFILE NUM:%u Encoding Priority %s",
                           prof_indx,
                           pStr));

        if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_ENCODING_PRIORITY_REAL_TIME) == 0)
        {
            f_trans_profiles[prof_indx].audio.priority = ENCODING_PRIORITY_REAL_TIME;
        }
        else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_ENCODING_PRIORITY_NON_REAL_TIME) == 0)
        {
            f_trans_profiles[prof_indx].audio.priority = ENCODING_PRIORITY_NONREAL_TIME;
        }
        else
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadAudioEncoderProfile",
                               "PROFILE NUM:%u FAILED! Unknown Encoding Priority %s",
                               prof_indx,
                               pStr));
            break;
        }


        /*<encoding_format>"AAC_ADTS"</encoding_format>*/
        pStr = TRANSCODE_IXML_NodeGetChildElementValue(
                        anode,
                        (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_FORMAT);

        if(pStr == NULL)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadAudioEncoderProfile",
                               "PROFILE NUM:%u FAILED! to Get Child Element %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_FORMAT));
            break;
        }

        if (TranscoderMapAudioEncodingFormat(prof_indx, pStr)!=OK)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadAudioEncoderProfile",
                               "PROFILE NUM:%u FAILED! to Map Encoding Format %s",
                               prof_indx,
                               pStr));
            break;
        }

        /*<encoding_profile>"LC"</encoding_profile>*/
        pStr = TRANSCODE_IXML_NodeGetChildElementValue(
                        anode,
                        (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_PROFILE);


        if(pStr == NULL)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadAudioEncoderProfile",
                               "PROFILE NUM:%u FAILED! to Get Child Element %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_PROFILE));
            break;
        }

        if (TranscoderMapAudioEncoderProfile(prof_indx, pStr)!=OK)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadAudioEncoderProfile",
                               "PROFILE NUM:%u FAILED! to Map Encoder Profile %s",
                               prof_indx,
                               pStr));
            break;
        }

        /*<encoding_profile_level>"L1"</encoding_profile_level>*/
        pStr = TRANSCODE_IXML_NodeGetChildElementValue(
                        anode,
                        (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_PROFILE_LVL);
        if(pStr == NULL)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadAudioEncoderProfile",
                               "PROFILE NUM:%u FAILED! to Get Child Element %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_PROFILE_LVL));
            break;
        }

        if (TranscoderMapAudioEncoderProfileLevel(prof_indx, pStr)!=OK)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadAudioEncoderProfile",
                               "PROFILE NUM:%u FAILED! to Map Encoder Profile Level %s",
                               prof_indx,
                               pStr));
            break;
        }


        /*<bit_rate_control>"VBR"</bit_rate_control>*/
        pStr = TRANSCODE_IXML_NodeGetChildElementValue(
                    anode,
                    (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_CONTROL);
        if(pStr == NULL)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadAudioEncoderProfile",
                               "PROFILE NUM:%u FAILED! to Get Child Element %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_BIT_RATE_CONTROL));
            break;
        }

        TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadAudioEncoderProfile",
                           "PROFILE NUM:%u Encoding Bit Rate Control %s",
                           prof_indx,
                           pStr));

        if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_BIT_RATE_CONTROL_VARIABLE) == 0)
        {
            f_trans_profiles[prof_indx].audio.rate_control = BIT_RATE_VARIABLE;
        }
        else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_BIT_RATE_CONTROL_CONSTANT) == 0)
        {
            f_trans_profiles[prof_indx].audio.rate_control = BIT_RATE_CONSTANT;
        }
        else
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadAudioEncoderProfile",
                               "PROFILE NUM:%u FAILED! Unknown Bit rate control %s",
                               prof_indx,
                               pStr));
            break;
        }


        /*<ceiling_bit_rate>12000</ceiling_bit_rate>*/
        pStr = TRANSCODE_IXML_NodeGetChildElementValue(
                        anode,
                        (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_CEILING_BIT_RATE);
        if(pStr == NULL)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadAudioEncoderProfile",
                               "PROFILE NUM:%u FAILED! to Get Child Element %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_CEILING_BIT_RATE));
            break;
        }

        TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadAudioEncoderProfile",
                           "PROFILE NUM:%u Encoding Ceiling Bit Rate %s",
                           prof_indx,
                           pStr));

        if(TranscoderMapAudioEncoderCeilingBitRate(prof_indx, pStr)!=OK)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadAudioEncoderProfile",
                               "PROFILE NUM:%u FAILED! to Map Ceiling Bit Rate %s",
                               prof_indx,
                               pStr));
            break;
        }

        /*<average_bit_rate>12000</average_bit_rate>*/
        pStr = TRANSCODE_IXML_NodeGetChildElementValue(
                        anode,
                        (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_AVERAGE_BIT_RATE);

        if(pStr == NULL)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadAudioEncoderProfile",
                               "PROFILE NUM:%u FAILED! to Get Child Element %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_AVERAGE_BIT_RATE));
            break;
        }

        TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadAudioEncoderProfile",
                           "PROFILE NUM:%u Encoding Average Bit Rate %s",
                           prof_indx,
                           pStr));


        if((TranscoderMapAudioEncoderAverageBitRate(prof_indx, pStr)!=OK)
            && (f_trans_profiles[prof_indx].audio.rate_control == BIT_RATE_VARIABLE))
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadAudioEncoderProfile",
                               "PROFILE NUM:%u FAILED! Failed to Map Average Bit Rate %s",
                               prof_indx,
                               pStr));
            break;
        }

        /*<sample_rate>1200</sample_rate>*/
        pStr = TRANSCODE_IXML_NodeGetChildElementValue(
                        anode,
                        (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_SAMPLE_RATE);

        if(pStr == NULL)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadAudioEncoderProfile",
                               "PROFILE NUM:%u FAILED! to Get Child Element %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_SAMPLE_RATE));
            break;
        }

        if(TranscoderMapAudioEncoderSampleRate(prof_indx, pStr)!=OK)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadAudioEncoderProfile",
                               "PROFILE NUM:%u FAILED! to Map Sample Rate %s",
                               prof_indx,
                               pStr));
            break;
        }

        /*<channel_select>"DEFAULT"</channel_select>*/
        pStr = TRANSCODE_IXML_NodeGetChildElementValue(
                        anode,
                        (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_CHANNEL_SELECT);

        if(pStr == NULL)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadAudioEncoderProfile",
                               "PROFILE NUM:%u FAILED! to Get Child Element %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_CHANNEL_SELECT));
            break;
        }

        TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadAudioEncoderProfile",
                           "PROFILE NUM:%u Encoding Channel Select %s",
                           prof_indx,
                           pStr));

        if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_CHANNEL_SELECT_DEFAULT) == 0)
        {
            f_trans_profiles[prof_indx].audio.channel_select = HDISHIM_AUDIO_ENCODER_CHANNEL_DEFAULT;
        }
        else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_CHANNEL_SELECT_MONOMIX) == 0)
        {
            f_trans_profiles[prof_indx].audio.channel_select = HDISHIM_AUDIO_ENCODER_CHANNEL_MONO_MIX;
        }
        else
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadAudioEncoderProfile",
                               "PROFILE NUM:%u FAILED! Unknown Channel Select %s",
                               prof_indx,
                               pStr));
            break;
        }

        status = TranscoderReadAudioEncoderCodecProfile(prof_indx, anode);

    }while(false);

    if(NULL != alist)
    {
        SYSTEMUTIL_XML_NodeList_free( alist );
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : TranscoderReadAudioEncoderCodecProfile
 *  Description   : Reads the Audio encoder codec profile from project configuration.
 *
 *  Parameters    : prof_indx, anode
 *  Changes       : transcoding profile structures.
 *  Returns       :
 *                  OK: the information has been stored properly.
 *                  NOT_OK: On Failure.
 *
 ******************************************************************************/
static STATUS TranscoderReadAudioEncoderCodecProfile(ULONG prof_indx, SYSTEMUTIL_XML_Node_t anode)
{
    SYSTEMUTIL_XML_NodeList_t codec_list = NULL;
    SYSTEMUTIL_XML_Node_t   codec_node = NULL;
    SYSTEMUTIL_XML_NodeList_t audio_headers_list = NULL;
    SYSTEMUTIL_XML_Node_t   audio_header_node = NULL;

    const TRANSCODER_STRING pStr = NULL;
    STATUS  status = NOT_OK;

    do
    {
        codec_list = SYSTEMUTIL_XML_Element_getElementsByTagName(
                        (SYSTEMUTIL_XML_Element_t)anode,
                        (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_CODEC);

        if (NULL == codec_list)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadAudioEncoderCodecProfile",
                                     "PROFILE NUM:%u FAILED! to Read <%s> tag",
                                     prof_indx,
                                     TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODER_CODEC));
            break; /*DO-WHILE loop */
        }

        codec_node = SYSTEMUTIL_XML_NodeList_item(codec_list, 0);

        if (f_trans_profiles[prof_indx].audio.format == AUDIO_ENCODING_MPEG_ISO)
        {
            /*<generate_crc>"TRUE"</generate_crc>*/
            pStr = TRANSCODE_IXML_NodeGetChildElementValue(
                            codec_node,
                            (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_AUDIO_CODEC_MPEG_ISO_GENERATE_CRC);

            if(pStr == NULL)
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadAudioEncoderCodecProfile",
                               "PROFILE NUM:%u FAILED! to Get Child Element %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_AUDIO_CODEC_MPEG_ISO_GENERATE_CRC));
                break;
            }

            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadAudioEncoderCodecProfile",
                           "PROFILE NUM:%u MPEG ISO Generate CRC %s",
                           prof_indx,
                           pStr));

            if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_BOOL_TRUE) == 0)
            {
                f_trans_profiles[prof_indx].audio.codec.mpeg_iso.generate_crc = (UBYTE)TRUE;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_BOOL_FALSE) == 0)
            {
                f_trans_profiles[prof_indx].audio.codec.mpeg_iso.generate_crc = (UBYTE)FALSE;
            }
            else
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadAudioEncoderCodecProfile",
                               "PROFILE NUM:%u FAILED! Unknown MPEG ISO Generate CRC %s",
                               prof_indx,
                               pStr));
                break;
            }

            /*<emphasis>"TRUE"</emphasis>*/
            pStr = TRANSCODE_IXML_NodeGetChildElementValue(
                                codec_node,
                                (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_AUDIO_CODEC_MPEG_ISO_EMPHASIS);
            if(pStr == NULL)
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadAudioEncoderCodecProfile",
                               "PROFILE NUM:%u FAILED! to Get Child Element %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_AUDIO_CODEC_MPEG_ISO_EMPHASIS));
                break;
            }


            if (TranscoderMapAudioEncoderEmphasis(prof_indx, pStr)!=OK)
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadAudioEncoderCodecProfile",
                               "PROFILE NUM:%u FAILED! to Map Emphasis %s",
                               prof_indx,
                               pStr));
                break;
            }

            audio_headers_list = SYSTEMUTIL_XML_Element_getElementsByTagName(
                                        (SYSTEMUTIL_XML_Element_t)anode,
                                        (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_AUDIO_CODEC_MPEG_ISO_AUDIO_HEADERS);

            if (NULL == audio_headers_list)
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadAudioEncoderCodecProfile",
                               "PROFILE NUM:%u FAILED! to get Tag %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_AUDIO_CODEC_MPEG_ISO_AUDIO_HEADERS));
                break;
            }

            audio_header_node = SYSTEMUTIL_XML_NodeList_item(audio_headers_list, 0);

            pStr = SYSTEMUTIL_XML_Element_getAttribute(
                                        (SYSTEMUTIL_XML_Element_t)audio_header_node,
                                        (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_AUDIO_CODEC_MPEG_ISO_AUDIO_HEADER_PRIVACY_BIT);

            if (pStr == NULL)
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadAudioEncoderCodecProfile",
                               "PROFILE NUM:%u FAILED! to get Attrib %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_AUDIO_CODEC_MPEG_ISO_AUDIO_HEADER_PRIVACY_BIT));
                break;
            }

            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadAudioEncoderCodecProfile",
                           "PROFILE NUM:%u MPEG ISO Audio Header Bit Privacy %s",
                           prof_indx,
                           pStr));

            if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_BOOL_TRUE) == 0)
            {
                f_trans_profiles[prof_indx].audio.codec.mpeg_iso.header_flags |= HDISHIM_AUDIO_ENCODER_MPEG_ISO_HEADER_PRIVATE_BIT;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_BOOL_FALSE) != 0)
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadAudioEncoderCodecProfile",
                               "PROFILE NUM:%u FAILED! Audio Header Privacy Bit %s Unknown",
                               prof_indx,
                               pStr));
                break;
            }

            pStr = SYSTEMUTIL_XML_Element_getAttribute(
                                        (SYSTEMUTIL_XML_Element_t)audio_header_node,
                                        (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_AUDIO_CODEC_MPEG_ISO_AUDIO_HEADER_COPYRIGHT_BIT);

            if (pStr == NULL)
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadAudioEncoderCodecProfile",
                               "PROFILE NUM:%u FAILED! to get Attrib %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_AUDIO_CODEC_MPEG_ISO_AUDIO_HEADER_COPYRIGHT_BIT));
                break;
            }

            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadAudioEncoderCodecProfile",
                           "PROFILE NUM:%u MPEG ISO Audio Header Copyright Privacy %s",
                           prof_indx,
                           pStr));

            if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_BOOL_TRUE) == 0)
            {
                f_trans_profiles[prof_indx].audio.codec.mpeg_iso.header_flags |= HDISHIM_AUDIO_ENCODER_MPEG_ISO_HEADER_COPYRIGHT_BIT;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_BOOL_FALSE) != 0)
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadAudioEncoderCodecProfile",
                               "PROFILE NUM:%u FAILED! Audio Header Copyright Bit %s Unknown",
                               prof_indx,
                               pStr));
                break;
            }

            pStr = SYSTEMUTIL_XML_Element_getAttribute(
                                        (SYSTEMUTIL_XML_Element_t)audio_header_node,
                                        (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_AUDIO_CODEC_MPEG_ISO_AUDIO_HEADER_ORIGINAL_BIT);


            if (pStr == NULL)
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadAudioEncoderCodecProfile",
                               "PROFILE NUM:%u FAILED! to get Attrib %s",
                               prof_indx,
                               TRANSCODER_PROF_CONFIG_ELEM_AUDIO_CODEC_MPEG_ISO_AUDIO_HEADER_ORIGINAL_BIT));
                break;
            }

            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadAudioEncoderCodecProfile",
                           "PROFILE NUM:%u MPEG ISO Audio Header Original Privacy %s",
                           prof_indx,
                           pStr));
            if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_BOOL_TRUE) == 0)
            {
                f_trans_profiles[prof_indx].audio.codec.mpeg_iso.header_flags |= HDISHIM_AUDIO_ENCODER_MPEG_ISO_HEADER_ORIGINAL_BIT;
            }
            else if (TRANSCODER_STRCMP(pStr, TRANSCODER_PROF_CONFIG_BOOL_FALSE) != 0)
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadAudioEncoderCodecProfile",
                               "PROFILE NUM:%u FAILED! Audio Header Original Bit %s Unknown",
                               prof_indx,
                               pStr));
                break;
            }
        }
        else if ((f_trans_profiles[prof_indx].audio.format == AUDIO_ENCODING_AAC_ADTS)
                    || (f_trans_profiles[prof_indx].audio.format == AUDIO_ENCODING_AAC_LOAS))
        {
            /* Nothing to read. */
        }
        else
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadAudioEncoderCodecProfile",
                       "PROFILE NUM:%u FAILED! Unknown Encoding Format %u",
                       prof_indx,
                       f_trans_profiles[prof_indx].audio.format));
            break;
        }
        status = OK;

    }while (0);

    if(NULL != audio_headers_list)
    {
        SYSTEMUTIL_XML_NodeList_free(audio_headers_list);
    }

    if(NULL != codec_list)
    {
        SYSTEMUTIL_XML_NodeList_free(codec_list);
    }
    return status;
}


/*******************************************************************************
 *
 *  Function Name : TranscoderReadProfiles
 *  Description   : Reads the transcoding profile from project configuration.
 *
 *  Parameters    :
 *  Changes       : transcoding profile structures.
 *  Returns       :
 *                  OK: the information has been stored properly.
 *                  NOT_OK: On Failure.
 *
 ******************************************************************************/
static STATUS TranscoderReadProfiles(const char *config_file)
{
    STATUS ret_status = NOT_OK;

    SYSTEM_STATUS xml_status = SYSTEMUTIL_STATUS_FAILED;
    uint32_t plist_len = 0, pindex = 0;
    const TRANSCODER_STRING pStr = NULL;

    SYSTEMUTIL_CTX_Context xml_ctx_handle = NULL;
    SYSTEMUTIL_XML_Document_t doc = NULL;
    SYSTEMUTIL_XML_NodeList_t plist = NULL;           /*plist: profoile Node List */
    SYSTEMUTIL_XML_Node_t   pnode = NULL;             /*pnode: profile Node*/


    TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadProfiles",
                                 "Reading Transcoder Profile from <%s>",
                                 config_file));

    TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadProfiles",
                                 "sizeof(TRANSCODER_PROFILE) = %u",
                                 sizeof(TRANSCODER_PROFILE)));

    do
    {
        if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Init())
        {
            TRANSCODE_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "TranscoderReadProfiles",
                                         "SYSTEMUTIL_XML_Init FAILED!"));
            break;
        }

        /* Create a XML Context handle */
        xml_status = SYSTEMUTIL_CTX_ContextCreate(&xml_ctx_handle,
                                                  (SYSTEMUTIL_CTX_AllocMemFunc)TRANSCODE_Ctx_Mem_Alloc,
                                                  (SYSTEMUTIL_CTX_FreeMemFunc)TRANSCODE_Ctx_Mem_Free,
                                                   NULL,
                                                   NULL);
        if (SYSTEMUTIL_STATUS_OK != xml_status)
        {
            TRANSCODE_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "TranscoderReadProfiles",
                                         "FAILED! to create Context [0x%x]", xml_status));
            break; /*DO-WHILE loop */
        }

        /* Load the XML document */
        xml_status = SYSTEMUTIL_XML_LoadDocument((const uint8_t *)config_file, &doc, xml_ctx_handle);

        if (SYSTEMUTIL_STATUS_OK != xml_status)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadProfiles",
                                         "FAILED! to Load XML document %s [0x%x]", config_file, xml_status));
            break; /*DO-WHILE loop */
        }

        /* Get profile element from document */
        plist = SYSTEMUTIL_XML_Document_getElementsByTagName(doc, (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_PROFILE);

        if (NULL == plist)
        {
            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadProfiles",
                                         "FAILED to read <%s> tag",
                                         TRANSCODER_PROF_CONFIG_ELEM_PROFILE));
            break; /*DO-WHILE loop */
        }

        /* Fetch the required profile from plist */
        plist_len = SYSTEMUTIL_XML_NodeList_length(plist);

        f_trans_profiles = PseudoMalloc(((plist_len) * sizeof(TRANSCODER_PROFILE)));

        if (NULL == f_trans_profiles)
        {
            TRANSCODE_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "TranscoderReadProfiles",
                                         "FAILED! To PseudoMalloc of (%u)", ((plist_len) * sizeof(TRANSCODER_PROFILE))));
            break; /*DO-WHILE loop */
        }

        memset (f_trans_profiles, 0x00, ((plist_len) * sizeof(TRANSCODER_PROFILE)));

        f_num_trans_profiles    = plist_len;

        for (pindex = 0; pindex < plist_len; pindex++)
        {
            pnode = SYSTEMUTIL_XML_NodeList_item(plist, pindex);

            pStr = SYSTEMUTIL_XML_Element_getAttribute(
                                            (SYSTEMUTIL_XML_Element_t)pnode,
                                            (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_PROFILE_ID);
            if(pStr == NULL)
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadProfiles",
                                   "FAILED! to get <%s> Attribute in <%s> tag",
                                   TRANSCODER_PROF_CONFIG_ELEM_PROFILE_ID,
                                   TRANSCODER_PROF_CONFIG_ELEM_PROFILE));
                break;
            }

            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadProfiles",
                               "Profile[%u] ID %s",
                               pindex,
                               pStr));

            f_trans_profiles[pindex].profile_id = atoi((char *)pStr);


            pStr = SYSTEMUTIL_XML_Element_getAttribute(
                                            (SYSTEMUTIL_XML_Element_t)pnode,
                                            (const TRANSCODER_STRING)TRANSCODER_PROF_CONFIG_ELEM_PROFILE_NAME);
            if(pStr == NULL)
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadProfiles",
                                   "FAILED! to get <%s> Attribute in <%s> tag",
                                   TRANSCODER_PROF_CONFIG_ELEM_PROFILE_NAME,
                                   TRANSCODER_PROF_CONFIG_ELEM_PROFILE));
                break;
            }


            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadProfiles",
                               "Profile[%u] Name %s",
                               pindex,
                               pStr));

            strncpy((char *)&f_trans_profiles[pindex].profile_name,(char *)pStr, TRANSCODER_PROF_CONFIG_ELEM_PROFILE_NAME_MAX_LENGTH);
            f_trans_profiles[pindex].profile_name[TRANSCODER_PROF_CONFIG_ELEM_PROFILE_NAME_MAX_LENGTH - 1] = 0;

            /* Read Muxer Profile */
            ret_status = TranscoderReadMuxerProfile(pindex,(SYSTEMUTIL_XML_Element_t)pnode);

            if(ret_status != OK)
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadProfiles",
                                         "Reading MuxerProfile FAILED!"));
                break;
            }

            /* Read Video Encoder Profile */
            ret_status = TranscoderReadVideoEncoderProfile(pindex,(SYSTEMUTIL_XML_Element_t) pnode);

            if(ret_status != OK)
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadProfiles",
                                         "Reading VideoEncoderProfile FAILED!"));
                break;
            }


            /* Read Audio Encoder Profile */
            ret_status = TranscoderReadAudioEncoderProfile(pindex,(SYSTEMUTIL_XML_Element_t) pnode);

            if(ret_status != OK)
            {
                TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadProfiles",
                                         "Reading AudioEncoderProfile FAILED!"));
                break;
            }

        }

        if (pindex < plist_len)
        {
            break;
        }

        TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderReadProfiles",
                                     "Reading Transcoder Profile from <%s> SUCCEED!",
                                     config_file));

        ret_status = OK;

    }while(false);


    if(NULL != xml_ctx_handle)
    {
        if(NULL != doc)
        {
            SYSTEMUTIL_XML_Document_free(doc);
        }

        if(NULL != plist)
        {
            SYSTEMUTIL_XML_NodeList_free(plist);
        }

        /* Destroy the XML Context handle */
        xml_status = SYSTEMUTIL_CTX_ContextDestroy(xml_ctx_handle);
        if (SYSTEMUTIL_STATUS_OK != xml_status)
        {
            /*NOTE: We don't return error on failing of XML Context destroy */
        }
    }


#ifdef VALIDATE_TRANSCODER_PROFILE_CONFIGURATION
    if(ret_status == OK)
    {
        ret_status = TranscoderValidateProfiles();
    }
#endif /* VALIDATE_TRANSCODER_PROFILE_CONFIGURATION */

    if (ret_status != OK)
    {
        f_num_trans_profiles    = 0;

        if (f_trans_profiles != NULL)
        {
            PseudoFree(f_trans_profiles);
            f_trans_profiles = NULL;
        }

#ifdef VALIDATE_TRANSCODER_PROFILE_CONFIGURATION
        OSTimeDly(300);
        assert(0);
#endif /* VALIDATE_TRANSCODER_PROFILE_CONFIGURATION */
    }

    return (ret_status);
}


/*******************************************************************************
 *
 *  Function Name : TRANSCODER_PrintVideoEncodingFormat
 *  Description   : Prints the Video encoding format in the given buffer
 *
 *  Parameters    :
 *                  profile_indx: transcoding profile index
 *                  dest: destination buffer to print.
 *  Changes       : length: number of in bytes written.
 *  Returns       :
 *                  OK: if successfully printed.
 *                  NOT_OK: on failure.
 *
 ******************************************************************************/
STATUS TRANSCODER_PrintVideoEncodingFormat(ULONG profile_indx, char *dest, int *length)
{
    STATUS status = OK;

    switch (f_trans_profiles[profile_indx].video.format)
    {
        case VIDEO_ENCODING_FORMAT_MPEG2:
            *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_CODEC_MPEG2);
            break;

        case VIDEO_ENCODING_FORMAT_MPEG4_AVC:
            *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_CODEC_MPEG4_AVC);
            break;

        default:
            status = NOT_OK;
            *length = 0;
            break;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TRANSCODER_PrintVideoEncodingProfile
 *  Description   : Prints the Video encoding profile in the given buffer
 *
 *  Parameters    :
 *                  profile_indx: transcoding profile index
 *                  dest: destination buffer to print.
 *  Changes       : length: number of in bytes written.
 *  Returns       :
 *                  OK: if successfully printed.
 *                  NOT_OK: on failure.
 *
 ******************************************************************************/
STATUS TRANSCODER_PrintVideoEncodingProfile(ULONG profile_indx, char *dest, int *length)
{
    STATUS status = OK;

    switch (f_trans_profiles[profile_indx].video.format)
    {

        case VIDEO_ENCODING_FORMAT_MPEG2:
            switch (f_trans_profiles[profile_indx].video.format_profile)
            {
                case HDISHIM_VIDEO_ENCODER_MPEG2_CODEC_PROFILE_SP:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG2_PROFILE_SP);
                    break;

                case HDISHIM_VIDEO_ENCODER_MPEG2_CODEC_PROFILE_MP:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG2_PROFILE_MP);
                    break;

                case HDISHIM_VIDEO_ENCODER_MPEG2_CODEC_PROFILE_422P:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG2_PROFILE_422P);
                    break;

                case HDISHIM_VIDEO_ENCODER_MPEG2_CODEC_PROFILE_SNR:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG2_PROFILE_SNR);
                    break;

                case HDISHIM_VIDEO_ENCODER_MPEG2_CODEC_PROFILE_SP_SPATIAL:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG2_PROFILE_SP_SPATIAL);
                    break;

                case HDISHIM_VIDEO_ENCODER_MPEG2_CODEC_PROFILE_HP:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG2_PROFILE_HP);
                    break;

                default:
                    *length = 0;
                    status = NOT_OK;
                    break;
            }
            break;

        case VIDEO_ENCODING_FORMAT_MPEG4_AVC:
            switch (f_trans_profiles[profile_indx].video.format_profile)
            {
                case HDISHIM_VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_CBP:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_CBP);
                    break;

                case HDISHIM_VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_BP:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_BP);
                    break;

                case HDISHIM_VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_XP:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_XP);
                    break;

                case HDISHIM_VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_MP:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_MP);
                    break;

                case HDISHIM_VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_HiP:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_HiP);
                    break;

                case HDISHIM_VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_Hi10P:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_Hi10P);
                    break;

                case HDISHIM_VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_Hi422P:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_Hi422P);
                    break;

                case HDISHIM_VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_Hi444P:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_Hi444P);
                    break;

                default:
                    *length = 0;
                    status = NOT_OK;
                    break;
            }
            break;

        default:
            *length = 0;
            status = NOT_OK;
            break;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TRANSCODER_PrintVideoEncodingProfileLevel
 *  Description   : Prints the Video encoding profile level in the given buffer
 *
 *  Parameters    :
 *                  profile_indx: transcoding profile index
 *                  dest: destination buffer to print.
 *  Changes       : length: number of in bytes written.
 *  Returns       :
 *                  OK: if successfully printed.
 *                  NOT_OK: on failure.
 *
 ******************************************************************************/
STATUS TRANSCODER_PrintVideoEncodingProfileLevel(ULONG profile_indx, char *dest, int *length)
{
    STATUS status = OK;

    switch (f_trans_profiles[profile_indx].video.format)
    {

        case VIDEO_ENCODING_FORMAT_MPEG2:
            switch (f_trans_profiles[profile_indx].video.format_profile_level)
            {
                case HDISHIM_VIDEO_ENCODER_MPEG2_CODEC_PROFILE_LEVEL_LL:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG2_PROFILE_LVL_LL);
                    break;

                case HDISHIM_VIDEO_ENCODER_MPEG2_CODEC_PROFILE_LEVEL_ML:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG2_PROFILE_LVL_ML);
                    break;

                case HDISHIM_VIDEO_ENCODER_MPEG2_CODEC_PROFILE_LEVEL_H_14:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG2_PROFILE_LVL_H_14);
                    break;

                case HDISHIM_VIDEO_ENCODER_MPEG2_CODEC_PROFILE_LEVEL_HL:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG2_PROFILE_LVL_HL);
                    break;

                default:
                    *length = 0;
                    status = NOT_OK;
                    break;
            }
            break;

        case VIDEO_ENCODING_FORMAT_MPEG4_AVC:
            switch (f_trans_profiles[profile_indx].video.format_profile_level)
            {
                case VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L1:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L1);
                    break;

                case VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L1b:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L1B);
                    break;

                case VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L1_1:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L1_1);
                    break;

                case VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L1_2:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L1_2);
                    break;

                case VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L1_3:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L1_3);
                    break;

                case VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L2:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L2);
                    break;

                case VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L2_1:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L2_1);
                    break;

                case VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L2_2:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L2_2);
                    break;

                case VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L3:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L3);
                    break;

                case VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L3_1:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L3_1);
                    break;

                case VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L3_2:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L3_2);
                    break;

                case VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L4:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L4);
                    break;

                case VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L4_1:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L4_1);
                    break;

                case VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L4_2:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L4_2);
                    break;

                case VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L5:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L5_1);
                    break;

                case VIDEO_ENCODER_MPEG4_AVC_CODEC_PROFILE_LEVEL_L5_1:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODING_MPEG4_AVC_PROFILE_LVL_L5_1);
                    break;

                default:
                    *length = 0;
                    status = NOT_OK;
                    break;
            }
            break;

        default:
            *length = 0;
            status = NOT_OK;
            break;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TRANSCODER_PrintAudioEncodingFormat
 *  Description   : Prints the Audio encoding format in the given buffer
 *
 *  Parameters    :
 *                  profile_indx: transcoding profile index
 *                  dest: destination buffer to print.
 *  Changes       : length: number of in bytes written.
 *  Returns       :
 *                  OK: if successfully printed.
 *                  NOT_OK: on failure.
 *
 ******************************************************************************/
STATUS TRANSCODER_PrintAudioEncodingFormat(ULONG profile_indx, char *dest, int *length)
{
    STATUS status = OK;

    switch (f_trans_profiles[profile_indx].audio.format)
    {
        case AUDIO_ENCODING_MPEG_ISO:
            *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_FORMAT_MPEG_ISO);
            break;

        case AUDIO_ENCODING_AAC_ADTS:
            *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_FORMAT_AAC_ADTS);
            break;

        case AUDIO_ENCODING_AAC_LOAS:
            *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_FORMAT_AAC_LOAS);
            break;

        default:
            status = NOT_OK;
            *length = 0;
            break;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TRANSCODER_PrintAudioEncodingProfile
 *  Description   : Prints the audio encoding profile in the given buffer
 *
 *  Parameters    :
 *                  profile_indx: transcoding profile index
 *                  dest: destination buffer to print.
 *  Changes       : length: number of in bytes written.
 *  Returns       :
 *                  OK: if successfully printed.
 *                  NOT_OK: on failure.
 *
 ******************************************************************************/
STATUS TRANSCODER_PrintAudioEncodingProfile(ULONG profile_indx, char *dest, int *length)
{
    STATUS status = OK;

    switch (f_trans_profiles[profile_indx].audio.format)
    {
        case AUDIO_ENCODING_MPEG_ISO:
            switch (f_trans_profiles[profile_indx].audio.format_profile)
            {
                case AUDIO_ENCODER_MPEG_ISO_CODEC_PROFILE_11172_P3_L1:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_ISO_PROFILE_11172_P3_L1);
                    break;

                case AUDIO_ENCODER_MPEG_ISO_CODEC_PROFILE_11172_P3_L2:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_ISO_PROFILE_11172_P3_L2);
                    break;

                case AUDIO_ENCODER_MPEG_ISO_CODEC_PROFILE_11172_P3_L3:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_ISO_PROFILE_11172_P3_L3);
                    break;

                case AUDIO_ENCODER_MPEG_ISO_CODEC_PROFILE_13818_P3_L1:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_ISO_PROFILE_13818_P3_L1);
                    break;

                case AUDIO_ENCODER_MPEG_ISO_CODEC_PROFILE_13818_P3_L2:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_ISO_PROFILE_13818_P3_L2);
                    break;

                case AUDIO_ENCODER_MPEG_ISO_CODEC_PROFILE_13818_P3_L3:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_ISO_PROFILE_13818_P3_L3);
                    break;

                default:
                    status = NOT_OK;
                    *length = 0;
                    break;
            }
            break;

        case AUDIO_ENCODING_AAC_ADTS:
        case AUDIO_ENCODING_AAC_LOAS:
            switch (f_trans_profiles[profile_indx].audio.format_profile)
            {
                case AUDIO_ENCODER_AAC_CODEC_PROFILE_LC:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_AAC_PROFILE_LC);
                    break;

                case AUDIO_ENCODER_AAC_CODEC_PROFILE_HE:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_AAC_PROFILE_HE);
                    break;

                case AUDIO_ENCODER_AAC_CODEC_PROFILE_HE_V2:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_AUDIO_ENCODING_AAC_PROFILE_HE_V2);
                    break;

                default:
                    status = NOT_OK;
                    *length = 0;
                    break;
            }
            break;

        default:
            status = NOT_OK;
            *length = 0;
            break;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TRANSCODER_PrintAudioEncodingProfileLevel
 *  Description   : Prints the Audio encoding profile level in the given buffer
 *
 *  Parameters    :
 *                  profile_indx: transcoding profile index
 *                  dest: destination buffer to print.
 *  Changes       : length: number of in bytes written.
 *  Returns       :
 *                  OK: if successfully printed.
 *                  NOT_OK: on failure.
 *
 ******************************************************************************/
STATUS TRANSCODER_PrintAudioEncodingProfileLevel(ULONG profile_indx, char *dest, int *length)
{
    *length = 0;
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : TRANSCODER_PrintVideoEncodingResolution
 *  Description   : Prints the Video encoding resolution in the given buffer
 *
 *  Parameters    :
 *                  profile_indx: transcoding profile index
 *                  dest: destination buffer to print.
 *  Changes       : length: number of in bytes written.
 *  Returns       :
 *                  OK: if successfully printed.
 *                  NOT_OK: on failure.
 *
 ******************************************************************************/
 STATUS TRANSCODER_PrintVideoEncodingResolution(ULONG profile_indx, char *dest, int *length)
{
    *length = sprintf (dest, "%ux%u",
                        (unsigned int)f_trans_profiles[profile_indx].video.resolution_width,
                        (unsigned int)f_trans_profiles[profile_indx].video.resolution_height);
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : TRANSCODER_PrintVideoEncodingFrameRate
 *  Description   : Prints the Video encoding frame rate in the given buffer
 *
 *  Parameters    :
 *                  profile_indx: transcoding profile index
 *                  dest: destination buffer to print.
 *  Changes       : length: number of in bytes written.
 *  Returns       :
 *                  OK: if successfully printed.
 *                  NOT_OK: on failure.
 *
 ******************************************************************************/
STATUS TRANSCODER_PrintVideoEncodingFrameRate(ULONG profile_indx, char *dest, int *length)
{
    STATUS status = OK;

    switch (f_trans_profiles[profile_indx].video.frame_rate)
    {
        case HDISHIM_VIDEO_ENCODER_FRAME_RATE_23_976:
            *length = sprintf (dest, "%sFPS", TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_23_976);
            break;

        case HDISHIM_VIDEO_ENCODER_FRAME_RATE_24:
            *length = sprintf (dest, "%sFPS", TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_24);
            break;

        case HDISHIM_VIDEO_ENCODER_FRAME_RATE_25:
            *length = sprintf (dest, "%sFPS", TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_25);
            break;

        case HDISHIM_VIDEO_ENCODER_FRAME_RATE_29_97:
            *length = sprintf (dest, "%sFPS", TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_29_97);
            break;

        case HDISHIM_VIDEO_ENCODER_FRAME_RATE_30:
            *length = sprintf (dest, "%sFPS", TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_30);
            break;

        case HDISHIM_VIDEO_ENCODER_FRAME_RATE_50:
            *length = sprintf (dest, "%sFPS", TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_50);
            break;

        case HDISHIM_VIDEO_ENCODER_FRAME_RATE_59_94:
            *length = sprintf (dest, "%sFPS", TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_59_94);
            break;

        case HDISHIM_VIDEO_ENCODER_FRAME_RATE_60:
            *length = sprintf (dest, "%sFPS", TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_60);
            break;

        case HDISHIM_VIDEO_ENCODER_FRAME_RATE_7_493:
            *length = sprintf (dest, "%sFPS", TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_7_493);
            break;

        case HDISHIM_VIDEO_ENCODER_FRAME_RATE_10:
            *length = sprintf (dest, "%sFPS", TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_10);
            break;

        case HDISHIM_VIDEO_ENCODER_FRAME_RATE_11_988:
            *length = sprintf (dest, "%sFPS", TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_11_988);
            break;

        case HDISHIM_VIDEO_ENCODER_FRAME_RATE_12:
            *length = sprintf (dest, "%sFPS", TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_12);
            break;

        case HDISHIM_VIDEO_ENCODER_FRAME_RATE_12_5:
            *length = sprintf (dest, "%sFPS", TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_12_5);
            break;

        case HDISHIM_VIDEO_ENCODER_FRAME_RATE_14_985:
            *length = sprintf (dest, "%sFPS", TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_14_985);
            break;

        case HDISHIM_VIDEO_ENCODER_FRAME_RATE_15:
            *length = sprintf (dest, "%sFPS", TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_15);
            break;

        case HDISHIM_VIDEO_ENCODER_FRAME_RATE_20:
            *length = sprintf (dest, "%sFPS", TRANSCODER_PROF_CONFIG_ELEM_VIDEO_ENCODER_FRAME_RATE_20);
            break;

        default:
            *length = 0;
            status = NOT_OK;
            break;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TRANSCODER_PrintVideoEncodingAspectRatio
 *  Description   : Prints the Video encoding aspect ratio in the given buffer
 *
 *  Parameters    :
 *                  profile_indx: transcoding profile index
 *                  dest: destination buffer to print.
 *  Changes       : length: number of in bytes written.
 *  Returns       :
 *                  OK: if successfully printed.
 *                  NOT_OK: on failure.
 *
 ******************************************************************************/
STATUS TRANSCODER_PrintVideoEncodingAspectRatio(ULONG profile_indx, char *dest, int *length)
{
    STATUS status = OK;
    BOOLEAN video_scaling = FALSE;

    TranscoderIsVideoScalingSupported(&video_scaling);

    switch (f_trans_profiles[profile_indx].video.format)
    {
        case VIDEO_ENCODING_FORMAT_MPEG2:
            switch (f_trans_profiles[profile_indx].video.codec.mpeg2.display_aspect_ratio)
            {
                case HDISHIM_VIDEO_ENCODER_DISPLAY_ASPECT_RATIO_1_1:
                    /*
                     * NOTE: Video OUTPUT Aspect Ratio cases yet to be implemented in the stack.
                     * In case the transcoder device doesn't support internal scaling the
                     * decoder's input aspect ratio is the output of the transcoder.
                     * So currently the aspect ratio is set with the default aspect ratio.
                     * this has to be changed when support for transcoder device has internal scaling.
                     */
                    if (video_scaling == FALSE)
                    {
                        *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_DEFAULT_ASPECT_RATIO);
                    }
                    break;

                case HDISHIM_VIDEO_ENCODER_DISPLAY_ASPECT_RATIO_4_3:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG2_DISPLAY_ASPECT_RATIO_4_3);
                    break;

                case HDISHIM_VIDEO_ENCODER_DISPLAY_ASPECT_RATIO_16_9:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG2_DISPLAY_ASPECT_RATIO_16_9);
                    break;

                default:
                    *length = 0;
                    status = NOT_OK;
                    break;
            }

            break;

        case VIDEO_ENCODING_FORMAT_MPEG4_AVC:
            switch (f_trans_profiles[profile_indx].video.codec.mpeg4avc.sample_aspect_ratio)
            {
                case HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_1_1:
                    /*
                     * NOTE: Video OUTPUT Aspect Ratio cases yet to be implemented in the stack.
                     * In case the transcoder device doesn't support internal scaling the
                     * decoder's input aspect ratio is the output of the transcoder.
                     * So currently the aspect ratio is set with the default aspect ratio.
                     * this has to be changed when support for transcoder device has internal scaling.
                     */
                    if (video_scaling == FALSE)
                    {
                        *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_DEFAULT_ASPECT_RATIO);
                    }
                    break;

                case HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_12_11:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_12_11);
                    break;

                case HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_10_11:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_10_11);
                    break;

                case HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_16_11:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_16_11);
                    break;

                case HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_40_33:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_40_33);
                    break;

                case HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_24_11:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_24_11);
                    break;

                case HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_20_11:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_20_11);
                    break;

                case HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_32_11:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_32_11);
                    break;

                case HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_80_33:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_80_33);
                    break;

                case HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_18_11:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_18_11);
                    break;

                case HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_15_11:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_15_11);
                    break;

                case HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_64_33:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_64_33);
                    break;

                case HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_160_99:
                    *length = sprintf (dest, TRANSCODER_PROF_CONFIG_ELEM_VIDEO_CODEC_MPEG4_AVC_SAR_160_99);
                    break;

                case HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_EXTENDED:
                    *length = sprintf (dest, "%uX%u",
                                (unsigned int)f_trans_profiles[profile_indx].video.codec.mpeg4avc.ext_sample_aspect_ratio_width,
                                (unsigned int)f_trans_profiles[profile_indx].video.codec.mpeg4avc.ext_sample_aspect_ratio_height);
                    break;

                case HDISHIM_VIDEO_ENCODER_MPEG4_AVC_SAR_UNSPECIFIED:
                    *length = 0;
                    break;

                default:
                    *length = 0;
                    status = NOT_OK;
                    break;
            }
            break;

        default:
            *length = 0;
            status = NOT_OK;
            break;

    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TRANSCODER_PrintMuxerBitRate
 *  Description   : Prints the muxer bit rate in the given buffer
 *
 *  Parameters    :
 *                  profile_indx: transcoding profile index
 *                  dest: destination buffer to print.
 *  Changes       : length: number of in bytes written.
 *  Returns       :
 *                  OK: if successfully printed.
 *                  NOT_OK: on failure.
 *
 ******************************************************************************/
STATUS TRANSCODER_PrintMuxerBitRate(ULONG profile_indx, char *dest, int *length)
{
    STATUS status = OK;
    switch (f_trans_profiles[profile_indx].muxer.container_type)
    {
        case MUXER_CONTAINER_TYPE_MPEG2_TS:
            *length = sprintf (dest, "%uKbps",
            			(unsigned int)TRANSCODER_BITS_PER_SEC_TO_KILO_BITS_PER_SEC(f_trans_profiles[profile_indx].muxer.container.mpeg2_ts.ceiling_bit_rate));
            break;

        default:
            *length = 0;
            status = NOT_OK;
            break;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TranscoderPrintDlnaContainerType
 *  Description   : Prints the muxer container format in the given buffer
 *                  (AS per DLNA Video formats)
 *                  [WARNING!!!] This is not trivial.
 *                  Supporting more profiles requires extra care here.
 *  Parameters    :
 *                  profile_indx: transcoding profile index
 *                  dest: destination buffer to print.
 *  Changes       : length: number of in bytes written.
 *  Returns       :
 *                  OK: if successfully printed.
 *                  NOT_OK: on failure.
 *
 ******************************************************************************/
static STATUS TranscoderPrintDlnaContainerType(ULONG profile_indx, char *dest, int *length)
{
    STATUS status = OK;
    switch (f_trans_profiles[profile_indx].muxer.container_type)
    {
        case MUXER_CONTAINER_TYPE_MPEG2_TS:
            *length = sprintf (dest, TRANSCODER_PROF_DLNA_CONTAINER_MPEG2_TS);
            break;

        default:
            *length = 0;
            status = NOT_OK;
            break;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TranscoderPrintDlnaVideoFormatProfile
 *  Description   : Prints the video format Profile in the given buffer
 *                  (AS per DLNA Video formats)
 *                  [WARNING!!!] This is not trivial.
 *                  Supporting more profiles requires extra care here.
 *  Parameters    :
 *                  profile_indx: transcoding profile index
 *                  dest: destination buffer to print.
 *  Changes       : length: number of in bytes written.
 *  Returns       :
 *                  OK: if successfully printed.
 *                  NOT_OK: on failure.
 *
 ******************************************************************************/
static STATUS TranscoderPrintDlnaVideoFormatProfile(ULONG profile_indx, char *dest, int *length)
{
    STATUS status = OK;
    switch (f_trans_profiles[profile_indx].video.format)
    {
        case VIDEO_ENCODING_FORMAT_MPEG4_AVC:
            /* Currently only one profile is added. */
            *length = sprintf (dest, TRANSCODER_PROF_DLNA_VIDEO_PROFILE_FORMAT);
            break;

        default:
            *length = 0;
            status = NOT_OK;
            break;
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : TranscoderPrintDlnaAudioEncodingFormat
 *  Description   : Prints the audio encoding format in the given buffer
 *                  (AS per DLNA Video formats)
 *                  [WARNING!!!] This is not trivial.
 *                  Supporting more profiles requires extra care here.
 *  Parameters    :
 *                  profile_indx: transcoding profile index
 *                  dest: destination buffer to print.
 *  Changes       : length: number of in bytes written.
 *  Returns       :
 *                  OK: if successfully printed.
 *                  NOT_OK: on failure.
 *
 ******************************************************************************/
static STATUS TranscoderPrintDlnaAudioEncodingFormat(ULONG profile_indx, char *dest, int *length)
{
    STATUS status = OK;
    switch (f_trans_profiles[profile_indx].audio.format)
    {
        case AUDIO_ENCODING_AAC_ADTS:
        case AUDIO_ENCODING_AAC_LOAS:
            *length = sprintf (dest, TRANSCODER_PROF_DLNA_AUDIO_ENCODING_FORMAT);
            break;

        default:
            *length = 0;
            status = NOT_OK;
            break;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TranscoderPrintDlnaAudioFormatProfileLevel
 *  Description   : Prints the audio format Profile level in the given buffer
 *                  (AS per DLNA Video formats)
 *                  [WARNING!!!] This is not trivial.
 *                  Supporting more profiles requires extra care here.
 *  Parameters    :
 *                  profile_indx: transcoding profile index
 *                  dest: destination buffer to print.
 *  Changes       : length: number of in bytes written.
 *  Returns       :
 *                  OK: if successfully printed.
 *                  NOT_OK: on failure.
 *
 ******************************************************************************/
static STATUS TranscoderPrintDlnaAudioFormatProfileLevel(ULONG profile_indx, char *dest, int *length)
{
    STATUS status = OK;
    switch (f_trans_profiles[profile_indx].audio.format)
    {
        case AUDIO_ENCODING_AAC_ADTS:
        case AUDIO_ENCODING_AAC_LOAS:
            /* Currently only one profile level is added. */
            *length = sprintf (dest, TRANSCODER_PROF_DLNA_AUDIO_PROFILE_LEVEL);
            break;

        default:
            *length = 0;
            status = NOT_OK;
            break;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TranscoderPrintDlnaVideoStandard
 *  Description   : Prints the video standard in the given buffer
 *                  (AS per DLNA Video formats)
 *                  [WARNING!!!] This is not trivial.
 *                  Supporting more profiles requires extra care here.
 *  Parameters    :
 *                  profile_indx: transcoding profile index
 *                  dest: destination buffer to print.
 *  Changes       : length: number of in bytes written.
 *  Returns       :
 *                  OK: if successfully printed.
 *                  NOT_OK: on failure.
 *
 ******************************************************************************/
static STATUS TranscoderPrintDlnaVideoStandard(ULONG profile_indx, char *dest, int *length)
{
    STATUS status = OK;

    if ((f_trans_profiles[profile_indx].video.resolution_height > TRANSCODER_PROF_SD_VIDEO_MAX_HEIGHT)
        || (f_trans_profiles[profile_indx].video.resolution_width > TRANSCODER_PROF_SD_VIDEO_MAX_WIDTH))
    {
        *length = sprintf (dest, TRANSCODER_PROF_DLNA_VIDEO_STANDARD_HD);
    }
    else
    {
        *length = sprintf (dest, TRANSCODER_PROF_DLNA_VIDEO_STANDARD_SD);
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TranscoderPrintDlnaAudioStandard
 *  Description   : Prints the audio standard in the given buffer
 *                  (AS per DLNA Video formats)
 *                  [WARNING!!!] This is not trivial.
 *                  Supporting more profiles requires extra care here.
 *  Parameters    :
 *                  profile_indx: transcoding profile index
 *                  dest: destination buffer to print.
 *  Changes       : length: number of in bytes written.
 *  Returns       :
 *                  OK: if successfully printed.
 *                  NOT_OK: on failure.
 *
 ******************************************************************************/
static STATUS TranscoderPrintDlnaAudioStandard(ULONG profile_indx, char *dest, int *length)
{
    STATUS status = OK;
    /* Currently only one audio standard is added */
    *length = sprintf (dest, TRANSCODER_PROF_DLNA_AUDIO_STANDARD_ISO);

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TranscoderPrintToBuffer
 *  Description   : invokes the list of printer to buffer methods
 *                  forms the string
 *  Parameters    :
 *                  printer_methods - profile properties printer methods list
 *                  prop_separator  - property separator
 *                  profile_indx: transcoding profile index
 *                  dest: destination buffer to print.

 *  Changes       : length: number of in bytes written.
 *  Returns       :
 *                  OK: if successfully printed.
 *                  NOT_OK: on failure.
 *
 ******************************************************************************/
static STATUS TranscoderPrintToBuffer(const TRANSCODER_PROFILEPROBPRINTER printer_methods[],
                                    char prop_separator,
                                    ULONG profile_indx, char *dest, int *length)
{
    STATUS status = OK;
    int bytes_printed;
    int i = 0;

    while (TRUE)
    {
        bytes_printed = 0;

        /* Print the profile config property one by one in the dest buffer. */
        status = printer_methods[i](
                                profile_indx,
                                dest,
                                &bytes_printed);
        if (status != OK)
        {
            /* on failure. reset the length to 0. */
            *length = 0;
            break;
        }

        dest += bytes_printed;
        *length += bytes_printed;

        i++;

        /* check the end of list. */
        if (printer_methods [i] == NULL)
        {
            break;
        }

        if (bytes_printed > 0)
        {
            dest[0] = prop_separator;
            dest++;
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TranscoderPrintDlnaAudioProfile
 *  Description   : Forms video profile of DLNA.ORG_PN based on profile configuration
 *                  [WARNING!!!] This is not trivial.
 *                  Supporting more profiles requires extra care here.
 *  Parameters    :
 *                  profile_indx: transcoding profile index
 *                  dest: destination buffer to print.
 *  Changes       : length: number of in bytes written.
 *  Returns       :
 *                  OK: if successfully printed.
 *                  NOT_OK: on failure.
 *
 ******************************************************************************/
static STATUS TranscoderPrintDlnaAudioProfile(ULONG profile_indx, char *dest, int *length)
{

    STATUS status = NOT_OK;
    /* List of fucntions that prints the properties of the profile configuration in the dest buffer */
    const TRANSCODER_PROFILEPROBPRINTER printer_methods [] =
    {
        TranscoderPrintDlnaAudioEncodingFormat,
        TranscoderPrintDlnaAudioFormatProfileLevel,
        TranscoderPrintDlnaAudioStandard,
        NULL
    };

    if (profile_indx < f_num_trans_profiles)
    {
        status = TranscoderPrintToBuffer(
                            printer_methods,
                            TRANSCODER_PROF_DLNA_PROFILE_STRING_SEPERATOR,
                            profile_indx,
                            dest, length);
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TranscoderPrintDlnaVideoProfile
 *  Description   : Forms video profile of DLNA.ORG_PN based on profile configuration
 *                  [WARNING!!!] This is not trivial.
 *                  Supporting more profiles requires extra care here.
 *  Parameters    :
 *                  profile_indx: transcoding profile index
 *                  dest: destination buffer to print.
 *  Changes       : length: number of in bytes written.
 *  Returns       :
 *                  OK: if successfully printed.
 *                  NOT_OK: on failure.
 *
 ******************************************************************************/
static STATUS TranscoderPrintDlnaVideoProfile(ULONG profile_indx, char *dest, int *length)
{
    STATUS status = NOT_OK;

    /* List of fucntions that prints the properties of the profile configuration in the dest buffer */
    const TRANSCODER_PROFILEPROBPRINTER printer_methods [] =
    {
        TRANSCODER_PrintVideoEncodingFormat,
        TranscoderPrintDlnaContainerType,
        TranscoderPrintDlnaVideoFormatProfile,
        TranscoderPrintDlnaVideoStandard,
        NULL
    };


    if (profile_indx < f_num_trans_profiles)
    {
        status = TranscoderPrintToBuffer(
                        printer_methods,
                        TRANSCODER_PROF_DLNA_PROFILE_STRING_SEPERATOR,
                        profile_indx,
                        dest,
                        length);
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TranscoderFormDlnaOrgPnString
 *  Description   : Forms the DLNA.ORG_PN based on profile configuration
 *                  [WARNING!!!] This is not trivial.
 *                  Supporting more profiles requires extra care here.
 *  Parameters    :
 *                  profile_indx: transcoding profile index
 *                  dest: destination buffer to print.
 *  Changes       : length: number of in bytes written.
 *  Returns       :
 *                  OK: if successfully printed.
 *                  NOT_OK: on failure.
 *
 ******************************************************************************/
static STATUS TranscoderFormDlnaOrgPnString(ULONG profile_indx, char *dest, USHORT *length)
{
    STATUS status = NOT_OK;
    int str_len = 0;

    /* List of fucntions that prints the properties of the profile configuration in the dest buffer */
    const TRANSCODER_PROFILEPROBPRINTER printer_methods [] =
    {
        TranscoderPrintDlnaVideoProfile,
        TranscoderPrintDlnaAudioProfile,
        NULL
    };


    if ((profile_indx < f_num_trans_profiles)
        && (dest != NULL) && (length != NULL)
        && (*length >= TRANSCODER_PROF_DLNA_PROFILE_STRING_MINIMUM_LENGTH))
    {
        status = TranscoderPrintToBuffer(
                        printer_methods,
                        TRANSCODER_PROF_DLNA_PROFILE_STRING_SEPERATOR,
                        profile_indx,
                        dest,
                        &str_len);
        *length = (USHORT)str_len;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TranscoderFormProfileNameString
 *  Description   : Forms the profile name based on profile configuration
 *
 *  Parameters    :
 *                  profile_indx: transcoding profile index
 *                  dest: destination buffer to print.
 *  Changes       : length: number of in bytes written.
 *  Returns       :
 *                  OK: if successfully printed.
 *                  NOT_OK: on failure.
 *
 ******************************************************************************/
static STATUS TranscoderFormProfileNameString(ULONG profile_indx, char *dest, USHORT *length)
{
    STATUS status = NOT_OK;
    int bytes_printed;
    int str_len = 0;

    /* List of fucntions that prints the properties of the profile configuration in the dest buffer */
    const TRANSCODER_PROFILEPROBPRINTER printer_methods [] =
    {
        TRANSCODER_PrintVideoEncodingFormat,
        TRANSCODER_PrintVideoEncodingProfile,
        TRANSCODER_PrintVideoEncodingProfileLevel,
        TRANSCODER_PrintAudioEncodingFormat,
        TRANSCODER_PrintAudioEncodingProfile,
        TRANSCODER_PrintAudioEncodingProfileLevel,
        TRANSCODER_PrintVideoEncodingResolution,
        TRANSCODER_PrintVideoEncodingFrameRate,
        TRANSCODER_PrintVideoEncodingAspectRatio,
        TRANSCODER_PrintMuxerBitRate,
        NULL
    };


    if ((profile_indx < f_num_trans_profiles)
        && (dest != NULL) && (length != NULL)
        && (*length >= TRANSCODER_PROF_NAME_STRING_MINIMUM_LENGTH))
    {
        /* Print the profile name string prefix in the dest buffer */
        bytes_printed = sprintf (dest, TRANSCODER_PROF_NAME_STRING_PREFIX);
        dest += bytes_printed;
        str_len += bytes_printed;

        status = TranscoderPrintToBuffer(
                        printer_methods,
                        TRANSCODER_PROF_NAME_STRING_SEPERATOR,
                        profile_indx,
                        dest,
                        &str_len);
        *length = (USHORT)str_len;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TranscoderConvertAudioSampleRateinHz
 *  Description   : Converts the audio sample rate in units of Hz
 *
 *  Parameters    :
 *                  sample_rate: sample rate
 *  Changes       :
 *  Returns       : sample rate in units of Hz
 *
 ******************************************************************************/
static ULONG TranscoderConvertAudioSampleRateinHz(AUDIO_ENCODER_SAMPLE_RATE sample_rate)
{
    ULONG sample_rate_in_hz;

    switch (sample_rate)
    {
        case HDISHIM_AUDIO_ENCODER_SAMPLE_RATE_8_KHZ:
            sample_rate_in_hz = 8000;
            break;

        case HDISHIM_AUDIO_ENCODER_SAMPLE_RATE_11_025_KHZ:
            sample_rate_in_hz = 11025;
            break;

        case HDISHIM_AUDIO_ENCODER_SAMPLE_RATE_12_KHZ:
            sample_rate_in_hz = 12000;
            break;

        case HDISHIM_AUDIO_ENCODER_SAMPLE_RATE_16_KHZ:
            sample_rate_in_hz = 16000;
            break;

        case HDISHIM_AUDIO_ENCODER_SAMPLE_RATE_20_05_KHZ:
            sample_rate_in_hz = 20050;
            break;

        case HDISHIM_AUDIO_ENCODER_SAMPLE_RATE_24_KHZ:
            sample_rate_in_hz = 24000;
            break;

        case HDISHIM_AUDIO_ENCODER_SAMPLE_RATE_32_KHZ:
            sample_rate_in_hz = 32000;
            break;

        case HDISHIM_AUDIO_ENCODER_SAMPLE_RATE_44_1_KHZ:
            sample_rate_in_hz = 44100;
            break;

        case HDISHIM_AUDIO_ENCODER_SAMPLE_RATE_48_KHZ:
            sample_rate_in_hz = 48000;
            break;

        case HDISHIM_AUDIO_ENCODER_SAMPLE_RATE_64_KHZ:
            sample_rate_in_hz = 64000;
            break;

        case HDISHIM_AUDIO_ENCODER_SAMPLE_RATE_88_2_KHZ:
            sample_rate_in_hz = 88200;
            break;

        case HDISHIM_AUDIO_ENCODER_SAMPLE_RATE_96_KHZ:
            sample_rate_in_hz = 96000;
            break;

        default:
            sample_rate_in_hz = 0;
            break;
    }

    return sample_rate_in_hz;
}

/*******************************************************************************
 *
 *  Function Name : Transcoder_GetNumberOfTranscoderProfiles
 *  Description   : To get the number of transcoding profiles
 *
 *  Parameters    : num_profiles: number of profiles.
 *
 *
 *  Changes       :
 *  Returns       :
 *                  OK: the information has been stored properly.
 *                  PARAMETER_ERROR: if no profiles.
 *
 ******************************************************************************/
STATUS TRANSCODER_GetNumberOfTranscoderProfiles(USHORT *num_profiles)
{
    *num_profiles = f_num_trans_profiles;
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : Transcoder_GetTranscoderProfilesProp
 *  Description   : To get the profile property
 *
 *  Parameters    :
 *                  profile_num: number of the profile.
 *                  TRANSCODER_PROFILE_PROP: property of the profile.
 *                  TRANSCODER_PROFILE_PROP_VALUE:
 *  Changes       : transcoder profile structures.
 *  Returns       :
 *                  OK: the information has been stored properly.
 *                  PARAMETER_ERROR: if device_no is illegal.
 *
 ******************************************************************************/
STATUS TRANSCODER_GetTranscoderProfilesProp(USHORT profile_num, TRANSCODER_PROFILE_PROP prop, TRANSCODER_PROFILE_PROP_VALUE *prop_value)
{
    STATUS ret_status = NOT_OK;

    if (profile_num < f_num_trans_profiles)
    {
        ret_status = OK;

        switch(prop)
        {
            case TRANSCODER_PROFILE_PROP_PROFILE_ID:
                prop_value->val_int = f_trans_profiles[profile_num].profile_id;
                break;

            case TRANSCODER_PROFILE_PROP_PROFILE_NAME:
                ret_status = TranscoderFormProfileNameString(profile_num, (char *)prop_value->val_str.str, &prop_value->val_str.str_len);
                break;

            case TRANSCODER_PROFILE_PROP_VIDEO_ENCODING_FORMAT:
                prop_value->val_int = f_trans_profiles[profile_num].video.format;
                break;

            case TRANSCODER_PROFILE_PROP_VIDEO_ENCODING_RESOLUTION:
                prop_value->val_dim.height = f_trans_profiles[profile_num].video.resolution_height;
                prop_value->val_dim.width = f_trans_profiles[profile_num].video.resolution_width;
                break;

            case TRANSCODER_PROFILE_PROP_AUDIO_ENCODING_FORMAT:
                prop_value->val_int = f_trans_profiles[profile_num].audio.format;
                break;

            case TRANSCODER_PROFILE_PROP_MUXER_CONTAINER_TYPE:
                prop_value->val_int = f_trans_profiles[profile_num].muxer.container_type;
                break;

            case TRANSCODER_PROFILE_PROP_AUDIO_ENCODING_SAMPLE_RATE:
                prop_value->val_int = TranscoderConvertAudioSampleRateinHz((AUDIO_ENCODER_SAMPLE_RATE)f_trans_profiles[profile_num].audio.sample_rate);
                break;

            case TRANSCODER_PROFILE_PROP_OUTPUT_BIT_RATE:
                prop_value->val_int = f_trans_profiles[profile_num].muxer.container.mpeg2_ts.ceiling_bit_rate;
                break;

            case TRANSCODER_PROFILE_PROP_OUTPUT_BIT_RATE_CONTROL:
                prop_value->val_int = f_trans_profiles[profile_num].muxer.container.mpeg2_ts.rate_control;
                break;

            case TRANSCODER_PROFILE_PROP_DLNA_ORG_PN:
                ret_status = TranscoderFormDlnaOrgPnString(profile_num, (char *)prop_value->val_str.str, &prop_value->val_str.str_len);
                break;

            case TRANSCODER_PROFILE_PROP_VIDEO_FRAME_RATE:
                prop_value->val_int  = f_trans_profiles[profile_num].video.frame_rate;
                break;
            case TRANSCODER_PROFILE_PROP_ASPECT_RATIO:
                prop_value->val_int = f_trans_profiles[profile_num].video.codec.mpeg2.display_aspect_ratio;
                break;
            default:
                ret_status = NOT_OK;
                break;
        }
    }

    return ret_status;
}

#ifdef TRANSCODER_CAPABILITIES_UNIT_TEST
#define TRANSCODER_CONFIG_FILE_PATH             "/NDS/config"
#define TRANSCODER_CONFIG_FILE_NAME_MAX_LEN     256

static char f_trans_config_path[TRANSCODER_CONFIG_FILE_NAME_MAX_LEN];

void TranscoderTestTranscoderProfiles(void)
{
    int i;

    for (i=TRANSCODER_START_TEST_CASE_NO;i<=TRANSCODER_END_TEST_CASE_NO;i++)
    {
        if (f_trans_profiles!= NULL)
        {
            PseudoFree(f_trans_profiles);
            f_trans_profiles = NULL;
        }

        f_num_trans_profiles = 0;

        sprintf(f_trans_config_path, "%s/test_case_%u.xml",TRANSCODER_CONFIG_FILE_PATH,i);

        TranscoderReadProfiles((const char*)f_trans_config_path);
    }

}
#endif /* TRANSCODER_CAPABILITIES_UNIT_TEST */

/*******************************************************************************
 *
 *  Function Name : TRANSCODER_Init
 *  Description   : To initialise the transcoder sub module
 *
 *  Parameters    :
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS TRANSCODER_Init(void)
{
#ifndef TRANSCODER_CAPABILITIES_UNIT_TEST
    TranscoderReadProfiles(TRANSCODER_PROFILE_CONFIG_FILE);
#else
    TranscoderTestTranscoderProfiles();
    OSTimeDly(300);
    assert(0);

#endif /* !TRANSCODER_CAPABILITIES_UNIT_TEST */
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : TranscoderSetMuxerParams
 *  Description   : Sets the muxer configuration params to the drivers
 *
 *  Parameters    : trancoder, profile_indx
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS TranscoderSetMuxerParams(DEVICE_NO trancoder, ULONG profile_indx)
{
    STATUS status = NOT_OK;
    MUXER_CONFIG muxer_config;

    muxer_config.container_type = f_trans_profiles[profile_indx].muxer.container_type;

    switch (muxer_config.container_type)
    {
        case MUXER_CONTAINER_TYPE_MPEG2_TS:
        {
            muxer_config.container.mpeg2_ts.psi_control = f_trans_profiles[profile_indx].muxer.container.mpeg2_ts.psi_control;
            muxer_config.container.mpeg2_ts.dit_control = f_trans_profiles[profile_indx].muxer.container.mpeg2_ts.dit_control;

            muxer_config.container.mpeg2_ts.ceiling_bit_rate    = f_trans_profiles[profile_indx].muxer.container.mpeg2_ts.ceiling_bit_rate;
            muxer_config.container.mpeg2_ts.streams         = &f_trans_profiles[profile_indx].muxer.container.mpeg2_ts.streams[0];
            muxer_config.container.mpeg2_ts.num_streams     = f_trans_profiles[profile_indx].muxer.container.mpeg2_ts.num_streams;
            muxer_config.container.mpeg2_ts.program_number      = f_trans_profiles[profile_indx].muxer.container.mpeg2_ts.program_number;
            muxer_config.container.mpeg2_ts.transport_stream_id = f_trans_profiles[profile_indx].muxer.container.mpeg2_ts.ts_id;
            muxer_config.container.mpeg2_ts.rate_control        = f_trans_profiles[profile_indx].muxer.container.mpeg2_ts.rate_control;
            muxer_config.container.mpeg2_ts.packet_size     = f_trans_profiles[profile_indx].muxer.container.mpeg2_ts.packet_size;
            muxer_config.container.mpeg2_ts.pmt_pid         = f_trans_profiles[profile_indx].muxer.container.mpeg2_ts.pmt_pid;
            muxer_config.container.mpeg2_ts.pcr_pid         = f_trans_profiles[profile_indx].muxer.container.mpeg2_ts.pcr_pid;

            status = OK;
        }
            break;
        default:
            break;
    }

    if (status == OK)
    {
        status = HDISHIM_SetMultiplexerParams(trancoder, &muxer_config);
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TranscoderSetVideoEncoderParams
 *  Description   : Sets the video encoder configuration params to the drivers
 *
 *  Parameters    : trancoder, profile_indx
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS TranscoderSetVideoEncoderParams(DEVICE_NO trancoder, ULONG profile_indx)
{
    STATUS status = NOT_OK;
    VIDEO_ENCODER_CONFIG vid_en_conf;

    vid_en_conf.format  = f_trans_profiles[profile_indx].video.format;

    switch (vid_en_conf.format)
    {
        case VIDEO_ENCODING_FORMAT_MPEG4_AVC:
        {
            vid_en_conf.codec.mpeg4avc.entropy_mode     = f_trans_profiles[profile_indx].video.codec.mpeg4avc.entropy_mode;
            vid_en_conf.codec.mpeg4avc.rau_type         = f_trans_profiles[profile_indx].video.codec.mpeg4avc.rau_type;
            vid_en_conf.codec.mpeg4avc.rau_length       = f_trans_profiles[profile_indx].video.codec.mpeg4avc.rau_length;
            vid_en_conf.codec.mpeg4avc.num_b_frames     = f_trans_profiles[profile_indx].video.codec.mpeg4avc.num_b_frames;

            vid_en_conf.codec.mpeg4avc.sample_aspect_ratio              = f_trans_profiles[profile_indx].video.codec.mpeg4avc.sample_aspect_ratio;
            vid_en_conf.codec.mpeg4avc.ext_sample_aspect_ratio_width    = f_trans_profiles[profile_indx].video.codec.mpeg4avc.ext_sample_aspect_ratio_width;
            vid_en_conf.codec.mpeg4avc.ext_sample_aspect_ratio_height   = f_trans_profiles[profile_indx].video.codec.mpeg4avc.ext_sample_aspect_ratio_height;
            vid_en_conf.codec.mpeg4avc.key_frame_rate                   = f_trans_profiles[profile_indx].video.codec.mpeg4avc.key_frame_rate;

            status = OK;
        }
            break;
        default:
            break;
    }

    if (status == OK)
    {
        vid_en_conf.auto_scene_detect   = f_trans_profiles[profile_indx].video.auto_scene_detect;
        vid_en_conf.avg_bit_rate        = f_trans_profiles[profile_indx].video.avg_bit_rate;
        vid_en_conf.ceiling_bit_rate    = f_trans_profiles[profile_indx].video.ceiling_bit_rate;
        vid_en_conf.format_profile      = f_trans_profiles[profile_indx].video.format_profile;
        vid_en_conf.format_profile_level= f_trans_profiles[profile_indx].video.format_profile_level;
        vid_en_conf.frame_rate          = f_trans_profiles[profile_indx].video.frame_rate;
        vid_en_conf.priority            = f_trans_profiles[profile_indx].video.priority;
        vid_en_conf.rate_control        = f_trans_profiles[profile_indx].video.rate_control;
        vid_en_conf.resolution_height   = f_trans_profiles[profile_indx].video.resolution_height;
        vid_en_conf.resolution_width    = f_trans_profiles[profile_indx].video.resolution_width;
        vid_en_conf.scan_type           = f_trans_profiles[profile_indx].video.scan_type;

        status = HDISHIM_SetVideoEncoderParams(trancoder, &vid_en_conf);
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TranscoderSetAudioEncoderParams
 *  Description   : Sets the audio encoder configuration params to the drivers
 *
 *  Parameters    : trancoder, profile_indx
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS TranscoderSetAudioEncoderParams(DEVICE_NO trancoder, ULONG profile_indx)
{
    STATUS status = NOT_OK;
    AUDIO_ENCODER_CONFIG aud_en_conf;

    aud_en_conf.format  = f_trans_profiles[profile_indx].audio.format;

    switch (aud_en_conf.format)
    {
        case AUDIO_ENCODING_AAC_ADTS:
        case AUDIO_ENCODING_AAC_LOAS:
        {
            status = OK;
        }
            break;
        default:
            break;
    }

    if (status == OK)
    {
        aud_en_conf.avg_bit_rate    = f_trans_profiles[profile_indx].audio.avg_bit_rate;
        aud_en_conf.ceilng_bit_rate = f_trans_profiles[profile_indx].audio.ceilng_bit_rate;
        aud_en_conf.channel_select  = f_trans_profiles[profile_indx].audio.channel_select;
        aud_en_conf.format_profile  = f_trans_profiles[profile_indx].audio.format_profile;
        aud_en_conf.format_profile_level    = f_trans_profiles[profile_indx].audio.format_profile_level;
        aud_en_conf.priority        = f_trans_profiles[profile_indx].audio.priority;
        aud_en_conf.rate_control    = f_trans_profiles[profile_indx].audio.rate_control;
        aud_en_conf.sample_rate     = f_trans_profiles[profile_indx].audio.sample_rate;

        status = HDISHIM_SetAudioEncoderParams(trancoder, &aud_en_conf);
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TRANSCODER_SetTranscoderParams
 *  Description   : Sets the transcoder device configuration params to the drivers
 *
 *  Parameters    : trancoder, profile_indx
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS TRANSCODER_SetTranscoderParams(DEVICE_NO trancoder, ULONG profile_id)
{
    STATUS status = NOT_OK;
    int i;

    if (trancoder < xc_num_transcoders)
    {
        for (i = 0; i< f_num_trans_profiles; i++)
        {
            if (f_trans_profiles[i].profile_id == profile_id)
            {
                status = OK;
                status |= TranscoderSetMuxerParams(trancoder, i);
                status |= TranscoderSetVideoEncoderParams(trancoder, i);
                status |= TranscoderSetAudioEncoderParams(trancoder, i);
                break;
            }
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TRANSCODER_SetTranscoderParams
 *  Description   : Sets the transcoder device configuration params to the drivers
 *
 *  Parameters    : trancoder, profile_indx
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS TranscoderGenerateMpeg2TsPAT(TRANCODER_PROFILE_MUXER_MPEG2_TS *mpeg2_ts, TRANSCODER_MPEG2_TS_PSI *psi)
{
    STATUS status = NOT_OK;
    PSI_PAT_SECTION_INFO pat_section;
    PSI_PAT_PROGRAM program;
    PSI_SUBTABLE_INFO pat;

    pat.current_next_indicator  = 1;
    pat.last_section_number = 0;
    pat.version_number  = 0;
    pat.table_id        = 0x00;
    pat.table_id_extn   = mpeg2_ts->ts_id;

    program.program_map_pid = mpeg2_ts->pmt_pid;
    program.program_num = mpeg2_ts->program_number;

    pat_section.section_info.section_number = 0;

    PSI_PAT_InitSection(&pat_section);

    status = PSI_PAT_AddProgram(&pat_section, &program, &psi->pat[0]);
    if (status == OK)
    {
        PSI_PAT_GenerateSection(&pat, &pat_section, &psi->pat[0], &psi->pat_length);
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TRANSCODER_SetTranscoderParams
 *  Description   : Sets the transcoder device configuration params to the drivers
 *
 *  Parameters    : trancoder, profile_indx
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS TranscoderGenerateMpeg2TsPMT(TRANCODER_PROFILE_MUXER_MPEG2_TS *mpeg2_ts, TRANSCODER_MPEG2_TS_PSI *psi)
{
    STATUS status = OK;
    PSI_PMT_SECTION_INFO pmt_section;
    PSI_PMT_ES es;
    PSI_SUBTABLE_INFO pmt;
    int i;

    pmt.current_next_indicator  = 1;
    pmt.version_number  = 0;
    pmt.last_section_number = 0;
    pmt.table_id        = 2;
    pmt.table_id_extn   = mpeg2_ts->program_number;

    pmt_section.section_info.section_number = 0;
    pmt_section.pcr_pid = mpeg2_ts->pcr_pid;

    PSI_PMT_InitSection(&pmt_section);

    for (i=0; ((i<mpeg2_ts->num_streams)&&(status == OK)); i++)
    {
        es.stream_type  = mpeg2_ts->streams[i].stream_type;
        es.pid          = mpeg2_ts->streams[i].es_pid;
        status |= PSI_PMT_AddES(&pmt_section, &es, &psi->pmt[0]);
    }

    if (status == OK)
    {
        PSI_PMT_GenerateSection(&pmt, &pmt_section, &psi->pmt[0], &psi->pmt_length);
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TRANSCODER_SetTranscoderParams
 *  Description   : Sets the transcoder device configuration params to the drivers
 *
 *  Parameters    : trancoder, profile_indx
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS TranscoderGenerateMpeg2TsPSI(TRANCODER_PROFILE_MUXER_MPEG2_TS *mpeg2_ts, TRANSCODER_MPEG2_TS_PSI *psi)
{
    STATUS status = NOT_OK;

    status = TranscoderGenerateMpeg2TsPAT(mpeg2_ts, psi);

    TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderGenerateMpeg2TsPSI",
                             "PAT Genaration Status[%u] PAT Length %u",
                             status,
                             psi->pat_length));

    status |= TranscoderGenerateMpeg2TsPMT(mpeg2_ts, psi);

    TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TranscoderGenerateMpeg2TsPSI",
                             "PMT Genaration Status[%u] PMT Length %u",
                             status,
                             psi->pmt_length));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TRANSCODER_GeneratePSI
 *  Description   : Generates the PSI for the transcoders
 *
 *  Parameters    : trancoder, profile_indx
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS TRANSCODER_GeneratePSI(DEVICE_NO transcoder, ULONG profile_id)
{
    STATUS status = NOT_OK;
    int i;

    TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TRANSCODER_GeneratePSI",
                             "Generating PSI for transcoder %u profile id %u",
                             transcoder,
                             profile_id));

    if (transcoder < xc_num_transcoders)
    {
        for (i = 0; i< f_num_trans_profiles; i++)
        {
            if (f_trans_profiles[i].profile_id == profile_id)
            {
                switch (f_trans_profiles[i].muxer.container_type)
                {
                    case MUXER_CONTAINER_TYPE_MPEG2_TS:
                        /* Generate PSI only if the hardware PSI CONTROL is disabled. */
                        if (f_trans_profiles[i].muxer.container.mpeg2_ts.psi_control == FALSE)
                        {
                            status = TranscoderGenerateMpeg2TsPSI(
                                        &f_trans_profiles[i].muxer.container.mpeg2_ts,
                                        &mpeg2_ts_psi[transcoder]);
                        }
                        else
                        {
                            TRANSCODE_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "TRANSCODER_GeneratePSI",
                                                     "Hardware PSI Generation transcoder %u profile id %u",
                                                     transcoder,
                                                     profile_id));
                        }
                        break;
                }
                break;
            }
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TRANSCODER_GeneratePSI
 *  Description   : gives the PSI data for given transcoder
 *
 *  Parameters    : trancoder, profile_indx
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS TranscoderGetPSI(DEVICE_NO trancoder, SHIM_MS_PAT_AND_PMT *pat_pmt)
{
    STATUS status = NOT_OK;

    if (trancoder < xc_num_transcoders)
    {
        pat_pmt->pat = (char *)&mpeg2_ts_psi[trancoder].pat[0];
        pat_pmt->pat_size = mpeg2_ts_psi[trancoder].pat_length;
        pat_pmt->pmt = (char *)&mpeg2_ts_psi[trancoder].pmt[0];
        pat_pmt->pmt_size = mpeg2_ts_psi[trancoder].pmt_length;
        status = OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : TRANSCODER_GetOutputBitRate
 *  Description   : Get the output bit rate
 *
 *  Parameters    : profile_id
 *  Returns       : Bit rate in Kbps
 *
 ******************************************************************************/
ULONG TRANSCODER_GetOutputBitRate(ULONG profile_id)
{
    ULONG   op_bit_rate = 0;    /* Bit Rate is Kbps */
    int i;

    if (f_num_trans_profiles > 0)
    {
        for (i = 0; i< f_num_trans_profiles; i++)
        {
            if (f_trans_profiles[i].profile_id == profile_id)
            {
                switch (f_trans_profiles[i].muxer.container_type)
                {
                    case MUXER_CONTAINER_TYPE_MPEG2_TS:
                        /* Currently it works only for CBR */
                        if (f_trans_profiles[i].muxer.container.mpeg2_ts.rate_control == BIT_RATE_CONSTANT)
                        {
                            op_bit_rate = f_trans_profiles[i].muxer.container.mpeg2_ts.ceiling_bit_rate;
                        }
                        break;
                }

                break;
            }
        }
    }

    return op_bit_rate;
}
#endif /* ENABLE_CONTENT_STREAMING || ENABLE_SYNC_AND_GO */

