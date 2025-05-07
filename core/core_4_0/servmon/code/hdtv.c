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
*  Project Name     : A3
*  Task/Module Name : HDTV functionality
*  File Name        : hdtv.c
*  Author           : Rich Meston
*  Originated       : 18/03/2005
*
*  Description      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.8  $$Author:   prathimak  $$Date:   Jul 25 2007 10:51:26  $
*
******************************************************************************/
/*lint -e607 */
/* ANSI includes */
#include <string.h>
#include <stdio.h>
#ifdef ENABLE_MHC_SUPPORT
#include "stdint.h"
#include "stdbool.h"
#endif

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"
#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif
#ifdef ENABLE_PAL_SUPPORT
#include "pal_hdcp.h"
#endif

/* HDI includes */
#include "device.h"
#include "hditype.h"
#include "hdievent.h"
#include "hdiosd.h"
#include "hdivideo.h"
#include "hdishim_av.h"
#include "hdisys.h"

/* XTV includes */
#include "xtv1_037.h"

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apisvm.h"
#include "apigui.h"
#include "apigfx.h"
#include "apihdtv.h"
#include "apixdbg.h"
#include "apiinit.h"
#include "api_cmm.h"
#include "api_dvci.h"
#include "apisienq.h"
#ifdef ENABLE_MHC_SUPPORT
#include "apimhc.h"
#endif
#include "apicontext.h"
#include "apirtc.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "locator.h"
#include "apiprov.h"

/* Intermodule includes */
#include "ucos.h"
#include "rtc.h"
#include "database.h"
#include "coretask.h"
#include "svmevent.h"
#include "ed_edid.h"
#include "ed_blkmp.h"
#include "ed_diext.h"
#include "ed_tiext.h"
#include "ca_core.h"
#include "sienq.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "svmcmpnt.h"
#include "intevent.h"
#include "xconn.h"
#include "dldcore.h"
#include "coredbg.h"
#include "svmar.h"
#include "svmaudio.h"
#include "core_cfg.h"
#if (defined(ENABLE_SUPPORT_CDM_v15) && defined(ENABLE_DRM_SUPPORT))
#include "vg_drm_hardening.h"
#endif

/* Intramodule includes */
#include "svmxconn.h"
#include "svmopctl.h"
#include "context.h"
#include "hdtv.h"
#ifdef ENABLE_CENTER_CUT_MODE
#include "svmnvram.h"
#endif /*ENABLE_CENTER_CUT_MODE*/
#include "res_mang.h"
#include "svmcontext.h"

#ifdef HDTV
#include "appevent.h"
#include <stdarg.h>

#ifdef CLOSED_CAPTIONS_USED
#include "apicc.h"
#include "svmccaps.h"
#endif

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#ifdef ENABLE_SECURE_DATA
#include "ap_mw_client_event.h"
#endif

#include "apiplay.h"
#include "play.h"

#ifdef ENABLE_HTTP_PLAYER
#include "shimip.h"
#ifdef ENABLE_MPEG_DASH
#include "avcu_api.h"
#ifdef ENABLE_DRM_SUPPORT
#include "avcu_cdm_api.h"
#endif /*ENABLE_DRM_SUPPORT*/
#endif /*ENABLE_MPEG_DASH*/
#include "httpplyr.h"
#endif

/*lint +e607 */

/* lint -e525 -e539 -e725  Remove indent warnings from Lint */

/*=============================================================================*/
/*                                                                             */
/* LOCAL CONSTANTS                                                             */
/*                                                                             */
/*=============================================================================*/
#ifdef ENABLE_AUTO_EDID_SUPPORT
#define RESOLUTION_MASK                         0xF0
#define REFRESH_RATE_MASK                       0x0F
#endif

 /* E-EDID Data is block length (128) minus tag and checksum = 126 bytes */
#define BLOCK_MAP_DATA_LENGTH 126
#define BLOCK_MAP_DATA_START  1
/* EDID BLOCK MAP, repeat index */
#define EDID_BLOCK_MAP_REPEAT_INDEX  127
/* Invalid EDID BLOCK Number, EDID Block Number starts from 0 to 254. */
#define INVALID_EDID_BLOCK_NUMBER    255

#ifdef ENABLE_EDID_VIDEO_MODE_EXTN_SUPPORT
/* The Short Video Descriptor video modes are described in CEA-861-F  */
#define MAX_SVD_VIDEO_MODE 108   /* 107 entries, index 0 is ignored */
#else
/* The Short Video Descriptor video modes are described in CEA-861-B (Table 13) */
#define MAX_SVD_VIDEO_MODE 35   /* 34 entries, index 0 is ignored */
#endif

/* Mask for extracting the native mode bit from SVD's */
#define SVD_NATIVE_MODE_MASK    0x80

/* Scaled Aspect Ratio representations */
#define VERTICAL_SCALE_FACTOR 10000
#define SCALED_16_TO_10 6250    /* (10 * VERTICAL_SCALE_FACTOR) / 16 */
#define SCALED_4_TO_3 7500      /* (3  * VERTICAL_SCALE_FACTOR) / 4  */
#define SCALED_5_TO_4 8000      /* (4  * VERTICAL_SCALE_FACTOR) / 5  */
#define SCALED_16_TO_9 5625     /* (9  * VERTICAL_SCALE_FACTOR) / 16 */

/* E-EDID Acquisition Timeout - 1 second */
#define EEDID_TIMEOUT 50

/* HDCP timeout - 2 soconds - according to HDCP specification we have to try for every 2 seconds */
#define HDCP_TIMEOUT (100)

/* How many times to try authentication before we decide to flag a failure. */
#define HDCP_ATTEMPTS_BEFORE_ERROR 2

/* Index of the preferred timing in the detailed timing array */
#define PREFERRED_DETAILED_INDEX 0

/* This MUST be numerically the next in the AV_PORT enum */
#define MAX_AV_PORTS 5

#define ONE_THOUSAND 1000
#define ONE_HUNDERED 100
#define SIXTY 60
#define HALF 0.5
#define ZERO 0
#define TWO 2

/* The Short Audio Descriptor video modes are described in CEA-861-B (Table 13) */
#define MAX_SVD_AUDIO_MODE 16   /* 16 entries, index 0 is ignored */

#define RF_PASS_THRU (0)

/* this is the default resolution / refresh rate to be used in any cases where the
 * resolution can not be determined.
 */
#define DEFAULT_RESOLUTION    (DR_720X576P)
#define DEFAULT_SCAN_MODE     (PROGRESSIVE)
#define DEFAULT_PAL_REFRESH_RATE  (RF_50HZ)
#define DEFAULT_NTSC_REFRESH_RATE  (RF_60HZ)


#define EDID_DETAILED_TIMING_BLOCK_START_OFFSET         0x36
#define EDID_DETAILED_TIMING_BLOCKS                     0x04
#define EDID_DETAILED_TIMING_BLOCK_SIZE                 (18)
#define EDID_MONITOR_NAME_STRING_SIZE                   (13)

#define HDTV_VID_CODE_3840x2160_P_2398_24_AR16_9        93
#define HDTV_VID_CODE_3840x2160_P_25_AR16_9             94
#define HDTV_VID_CODE_3840x2160_P_2997_30_AR16_9        95

/* HDR related defines */
#define HDTV_STB_HDR_NOT_SUPPORTED 0
#define HDTV_STB_HDR_SUPPORTED 1

#define HDTV_DISPLAY_HDR_TYPE_NONE 0
#define HDTV_DISPLAY_HDR_TYPE_HDR10 1
#define HDTV_DISPLAY_HDR_TYPE_HLG 2

/* HDR - PQ10 */
#define HDR_HDR10_VUI_TRANSFER_CHARACTERISTICS 16

/* HDR - HLG10 */
#define HDR_HLG_VUI_TRANSFER_CHARACTERISTICS 14
#define HDR_HLG_SEI_PREF_TRANSFER_CHARACTERISTICS 18

#ifdef FEATURE_DEBUG_DIAGNOSTICS
#define MAX_EDID_AUDIO_FORMAT        15
#define MAX_HDCP_STATUS              28
#endif /*FEATURE_DEBUG_DIAGNOSTICS*/
/*=============================================================================*/
/*                                                                             */
/* LOCAL ENUMERATIONS                                                          */
/*                                                                             */
/*=============================================================================*/

/* Enum used for display-mode helper function */
typedef enum letter_pillar {
    LP_NONE,
    LP_LETTERBOX,
    LP_PILLARBOX
} LETTER_PILLAR;

typedef enum f_vm_short_status
{
    F_VM_SHORT_NOT_INIT,
    F_VM_SHORT_INIT
} F_VM_SHORT_STATUS;

/*=============================================================================*/
/*                                                                             */
/* LOCAL STRUCTURES / UNION ETC                                                */
/*                                                                             */
/*=============================================================================*/

/* This structure and the defined vm_* variables hold video mode details as they are received */
typedef struct video_mode_list {
    VIDEO_MODE_EXT video_mode[MAX_VIDEO_MODES];
    UBYTE num_video_modes;
} VIDEO_MODE_LIST;

/* Parameterised representation of Short Video Descriptor */
typedef struct {
    DISPLAY_RESOLUTION resolution;
    REFRESH_RATE refresh_rate;
} CEA_SVD_DEF;

/* Parameterised representaion of DISPLAY_RESOLUTION */
typedef struct {
    USHORT horizontal;
    USHORT vertical;
    BOOLEAN interlaced;
} DISP_RES_DEF;

typedef struct audio_mode_list {
    EDID_SAD audio_mode[MAX_AUDIO_MODES];
    UBYTE num_audio_modes;
} AUDIO_MODE_LIST;

/* Parameterised representaion of Basic display parameters */
typedef struct basic_display_parameters
{
    UBYTE max_horiz_image_size; /* Maximum horizontal image size in cm */
    UBYTE max_vert_image_size;  /* Maximum vertical image size in cm */
}BASIC_DISPLAY_PARAMETERS;

/*=============================================================================*/
/*                                                                             */
/* LOCAL DATA DEFINITIONS                                                      */
/*                                                                             */
/*=============================================================================*/

/* Digital copy protection enable status received from verifier as CCI data */

typedef struct{
    BOOLEAN cci_hdcp_enable;
    BOOLEAN cci_image_constrain_info;
    XCONNECTION xconnection;
    HDISHIM_HDCP_VER  hdcp_protocol[HDISHIM_HDCP_MAX_VERSIONS];
    UBYTE   hdcp_restriction[HDISHIM_HDCP_MAX_VERSIONS];
}CCI_HDCP_DATA;

CCI_HDCP_DATA f_hdcp_data[XC_MAX_NUM_CONSUMERS] =   {
                                                        {FALSE,FALSE,XCONNECTION_INVALID},
                                                        {FALSE,FALSE,XCONNECTION_INVALID},
                                                        {FALSE,FALSE,XCONNECTION_INVALID},
                                                        {FALSE,FALSE,XCONNECTION_INVALID}
                                                    };

static UBYTE hdcp_timer_try_to_authenticate_only;

/* Flag to indicate HDCP failure case*/
static BOOLEAN f_hdcp_failed = FALSE;

/* Flag to indicate if acquisition is in progress (to stop it being started again!) */
static BOOLEAN f_acquiring_eedid = FALSE;

static BOOLEAN f_hdcp_netflix_best_effort = FALSE;
static BOOLEAN f_hdcp_enabled_from_nonts = FALSE;

/* HDTV timers */
static ULONG f_eedid_timer_id = INVALID_TIMER_ID; /* for EEDID acquisition */
static ULONG f_hdcp_timer_id = INVALID_TIMER_ID;  /* for HDCP */
/* HDTV counters */
static ULONG f_hdcp_attempts = 0u;                   /* for HDCP */

/* Decoder/Port information structures */
/*CQ:1277469:PIP Enabling multiple decoder based component control*/
static DECODER_INFO f_av_decoder_info[MAX_NUM_DECODERS];

static PORT_INFO f_av_port_info[MAX_AV_PORTS];       /* Index is AV_PORT */

#ifdef ENABLE_HDR_SUPPORT
static UBYTE f_stb_hdr_caps = HDTV_STB_HDR_NOT_SUPPORTED;
static UBYTE f_display_device_hdr_caps = HDTV_DISPLAY_HDR_TYPE_NONE;
#endif /* ENABLE_HDR_SUPPORT */

#ifdef AR_BACKWARD_COMPATIBILITY
/* set to TRUE if the EPG or Interactive has set the input video window to full screen */
static BOOLEAN f_full_screen_input_win = TRUE;

/* set to TRUE if Core has resized the input video window */
static BOOLEAN f_resized_input_win = FALSE;
#endif

/* Stores port for which outstanding an EEDID acquisition is in progress */
static AV_PORT f_EEDID_port;
/* Stores decoder for which outstanding an EEDID acquisition is in progress */
static DEVICE_NO f_EEDID_decoder;

/* Cache of HDCP status; to be used to notify app when HDMI port is stopped in lower layer. */
static HDCP_STATUS f_hdmi_hdcp_status;    /* CQ1743866 */

/* E-EDID Block Map parsing variables */
static UBYTE f_block_map_index;
static UBYTE f_block_map[BLOCK_MAP_DATA_LENGTH];
static UBYTE f_no_of_block_map = 0;

/* No of EDID Extension Blocks Available */
static UBYTE f_no_of_edid_extn_blocks = 0;

/* Video Modes extracted from E-EDID blocks */
static VIDEO_MODE_LIST f_vm_detailed;        /* Detailed Video Mode Descriptors */
static VIDEO_MODE_LIST f_vm_standard;        /* Standard Video Mode Descriptors */
static VIDEO_MODE_LIST f_vm_short;           /* Short Video Mode Descriptors)   */
static  F_VM_SHORT_STATUS svm_status = F_VM_SHORT_NOT_INIT;

static char manufacturer[EEDID_MANUFACTURER_SIZE] = {'\0'};
static char monitor_serial_number[EEDID_SERIAL_NUMBER_SIZE] = {'\0'};
static char monitor_name[EEDID_NAME_SIZE] = {'\0'};

/* Basic display parameters */
static BASIC_DISPLAY_PARAMETERS f_basic_display_parameters = { 0, 0 };

#ifdef ENABLE_EDID_VIDEO_MODE_EXTN_SUPPORT
/* The following array defines the resolution and refresh rate of the Short Video Descriptor modes */
/* ENSURE THAT AMBIGUOUS REFRESH RATE PAIRS 59.94/60HZ AND 23.976/24HZ ARE DEFINED AS 60HZ AND 24HZ RESPECTIVELY */
static CEA_SVD_DEF f_video_mode_list[MAX_SVD_VIDEO_MODE] = {
/*  0 */ {DR_PASS_THROUGH,  RF_PASS_THROUGH },
/*  1 */ {DR_640X480P,      RF_60HZ },
/*  2 */ {DR_720X480P,      RF_60HZ },
/*  3 */ {DR_720X480P,      RF_60HZ },
/*  4 */ {DR_1280X720P,     RF_60HZ },
/*  5 */ {DR_1920X1080I,    RF_60HZ },
/*  6 */ {DR_720X480I,      RF_60HZ },  /* Double Clocked 720 -> 1440 */
/*  7 */ {DR_720X480I,      RF_60HZ },  /* Double Clocked 720 -> 1440 */
/*  8 */ {DR_PASS_THROUGH,  RF_60HZ },
/*  9 */ {DR_PASS_THROUGH,  RF_60HZ },
/* 10 */ {DR_PASS_THROUGH,  RF_60HZ },
/* 11 */ {DR_PASS_THROUGH,  RF_60HZ },
/* 12 */ {DR_PASS_THROUGH,  RF_60HZ },
/* 13 */ {DR_PASS_THROUGH,  RF_60HZ },
/* 14 */ {DR_PASS_THROUGH,  RF_60HZ },
/* 15 */ {DR_PASS_THROUGH,  RF_60HZ },
/* 16 */ {DR_1920X1080P,    RF_60HZ },
/* 17 */ {DR_720X576P,      RF_50HZ },
/* 18 */ {DR_720X576P,      RF_50HZ },
/* 19 */ {DR_1280X720P,     RF_50HZ },
/* 20 */ {DR_1920X1080I,    RF_50HZ },
/* 21 */ {DR_PASS_THROUGH,  RF_50HZ },  /* Double Clocked 720 -> 1440 */
/* 22 */ {DR_PASS_THROUGH,  RF_50HZ },  /* Double Clocked 720 -> 1440 */
/* 23 */ {DR_PASS_THROUGH,  RF_50HZ },
/* 24 */ {DR_PASS_THROUGH,  RF_50HZ },
/* 25 */ {DR_PASS_THROUGH,  RF_50HZ },
/* 26 */ {DR_PASS_THROUGH,  RF_50HZ },
/* 27 */ {DR_PASS_THROUGH,  RF_50HZ },
/* 28 */ {DR_PASS_THROUGH,  RF_50HZ },
/* 29 */ {DR_PASS_THROUGH,  RF_50HZ },
/* 30 */ {DR_PASS_THROUGH,  RF_50HZ },
/* 31 */ {DR_1920X1080P,    RF_50HZ },
/* 32 */ {DR_1920X1080P,    RF_24HZ },
/* 33 */ {DR_1920X1080P,    RF_24HZ },
/* 34 */ {DR_1920X1080P,    RF_24HZ },
/* 35 */ {DR_PASS_THROUGH,  RF_60HZ },
/* 36 */ {DR_PASS_THROUGH,  RF_60HZ },
/* 37 */ {DR_PASS_THROUGH,  RF_50HZ },
/* 38 */ {DR_PASS_THROUGH,  RF_50HZ },
/* 39 */ {DR_1920X1080I,    RF_50HZ },
/* 40 */ {DR_PASS_THROUGH,  RF_PASS_THROUGH },
/* 41 */ {DR_PASS_THROUGH,  RF_PASS_THROUGH },
/* 42 */ {DR_PASS_THROUGH,  RF_PASS_THROUGH },
/* 43 */ {DR_PASS_THROUGH,  RF_PASS_THROUGH },
/* 44 */ {DR_PASS_THROUGH,  RF_PASS_THROUGH },
/* 45 */ {DR_PASS_THROUGH,  RF_PASS_THROUGH },
/* 46 */ {DR_PASS_THROUGH,  RF_PASS_THROUGH },
/* 47 */ {DR_PASS_THROUGH,  RF_PASS_THROUGH },
/* 48 */ {DR_PASS_THROUGH,  RF_PASS_THROUGH },
/* 49 */ {DR_PASS_THROUGH,  RF_PASS_THROUGH },
/* 50 */ {DR_PASS_THROUGH,  RF_PASS_THROUGH },
/* 51 */ {DR_PASS_THROUGH,  RF_PASS_THROUGH },
/* 52 */ {DR_PASS_THROUGH,  RF_PASS_THROUGH },
/* 53 */ {DR_PASS_THROUGH,  RF_PASS_THROUGH },
/* 54 */ {DR_PASS_THROUGH,  RF_PASS_THROUGH },
/* 55 */ {DR_PASS_THROUGH,  RF_PASS_THROUGH },
/* 56 */ {DR_PASS_THROUGH,  RF_PASS_THROUGH },
/* 57 */ {DR_PASS_THROUGH,  RF_PASS_THROUGH },
/* 58 */ {DR_PASS_THROUGH,  RF_PASS_THROUGH },
/* 59 */ {DR_PASS_THROUGH,  RF_PASS_THROUGH },
/* 60 */ {DR_1280X720P,     RF_24HZ },
/* 61 */ {DR_1280X720P,     RF_25HZ },
/* 62 */ {DR_1280X720P,     RF_30HZ },
/* 63 */ {DR_PASS_THROUGH,  RF_PASS_THROUGH },
/* 64 */ {DR_PASS_THROUGH,  RF_PASS_THROUGH },
/* 65 */ {DR_1280X720P,     RF_24HZ },
/* 66 */ {DR_1280X720P,     RF_25HZ },
/* 67 */ {DR_1280X720P,     RF_30HZ },
/* 68 */ {DR_1280X720P,     RF_50HZ },
/* 69 */ {DR_1280X720P,     RF_60HZ },
/* 70 */ {DR_PASS_THROUGH,  RF_PASS_THROUGH },
/* 71 */ {DR_PASS_THROUGH,  RF_PASS_THROUGH },
/* 72 */ {DR_1920X1080P,    RF_24HZ },
/* 73 */ {DR_1920X1080P,    RF_25HZ },
/* 74 */ {DR_1920X1080P,    RF_30HZ },
/* 75 */ {DR_1920X1080P,    RF_50HZ },
/* 76 */ {DR_1920X1080P,    RF_60HZ },
/* 77 */ {DR_PASS_THROUGH,  RF_PASS_THROUGH },
/* 78 */ {DR_PASS_THROUGH,  RF_PASS_THROUGH },
/* 79 */ {DR_PASS_THROUGH,  RF_24HZ },
/* 80 */ {DR_PASS_THROUGH,  RF_25HZ },
/* 81 */ {DR_PASS_THROUGH,  RF_30HZ },
/* 82 */ {DR_PASS_THROUGH,  RF_50HZ },
/* 83 */ {DR_PASS_THROUGH,  RF_60HZ },
/* 84 */ {DR_PASS_THROUGH,  RF_PASS_THROUGH },
/* 85 */ {DR_PASS_THROUGH,  RF_50HZ },
/* 86 */ {DR_PASS_THROUGH,  RF_24HZ },
/* 87 */ {DR_PASS_THROUGH,  RF_25HZ },
/* 88 */ {DR_PASS_THROUGH,  RF_30HZ },
/* 89 */ {DR_PASS_THROUGH,  RF_50HZ },
/* 90 */ {DR_PASS_THROUGH,  RF_60HZ },
/* 91 */ {DR_PASS_THROUGH,  RF_PASS_THROUGH },
/* 92 */ {DR_PASS_THROUGH,  RF_PASS_THROUGH },
/* 93 */ {DR_3840X2160P,    RF_24HZ },
/* 94 */ {DR_3840X2160P,    RF_25HZ },
/* 95 */ {DR_3840X2160P,    RF_30HZ },
/* 96 */ {DR_3840X2160P,    RF_50HZ },
/* 97 */ {DR_3840X2160P,    RF_60HZ },
/* 98 */ {DR_PASS_THROUGH,  RF_24HZ },
/* 99 */ {DR_PASS_THROUGH,  RF_25HZ },
/*100 */ {DR_PASS_THROUGH,  RF_30HZ },
/*101 */ {DR_PASS_THROUGH,  RF_50HZ },
/*102 */ {DR_PASS_THROUGH,  RF_60HZ },
/*103 */ {DR_3840X2160P,    RF_24HZ },
/*104 */ {DR_3840X2160P,    RF_25HZ },
/*105 */ {DR_3840X2160P,    RF_30HZ },
/*106 */ {DR_3840X2160P,    RF_50HZ },
/*107 */ {DR_3840X2160P,    RF_60HZ },
};
#else
/* The following array defines the resolution and refresh rate of the Short Video Descriptor modes */
/* ENSURE THAT AMBIGUOUS REFRESH RATE PAIRS 59.94/60HZ AND 23.976/24HZ ARE DEFINED AS 60HZ AND 24HZ RESPECTIVELY */
static CEA_SVD_DEF f_video_mode_list[MAX_SVD_VIDEO_MODE] = {
/*  0 */ {DR_PASS_THROUGH,  RF_PASS_THROUGH },
/*  1 */ {DR_640X480P,      RF_60HZ },
/*  2 */ {DR_720X480P,      RF_60HZ },
/*  3 */ {DR_720X480P,      RF_60HZ },
/*  4 */ {DR_1280X720P,     RF_60HZ },
/*  5 */ {DR_1920X1080I,    RF_60HZ },
/*  6 */ {DR_720X480I,      RF_60HZ },  /* Double Clocked 720 -> 1440 */
/*  7 */ {DR_720X480I,      RF_60HZ },  /* Double Clocked 720 -> 1440 */
/*  8 */ {DR_PASS_THROUGH,  RF_60HZ },
/*  9 */ {DR_PASS_THROUGH,  RF_60HZ },
/* 10 */ {DR_PASS_THROUGH,  RF_60HZ },
/* 11 */ {DR_PASS_THROUGH,  RF_60HZ },
/* 12 */ {DR_PASS_THROUGH,  RF_60HZ },
/* 13 */ {DR_PASS_THROUGH,  RF_60HZ },
/* 14 */ {DR_PASS_THROUGH,  RF_60HZ },
/* 15 */ {DR_PASS_THROUGH,  RF_60HZ },
/* 16 */ {DR_1920X1080P,    RF_60HZ },
/* 17 */ {DR_720X576P,      RF_50HZ },
/* 18 */ {DR_720X576P,      RF_50HZ },
/* 19 */ {DR_1280X720P,     RF_50HZ },
/* 20 */ {DR_1920X1080I,    RF_50HZ },
/* 21 */ {DR_PASS_THROUGH,  RF_50HZ },  /* Double Clocked 720 -> 1440 */
/* 22 */ {DR_PASS_THROUGH,  RF_50HZ },  /* Double Clocked 720 -> 1440 */
/* 23 */ {DR_PASS_THROUGH,  RF_50HZ },
/* 24 */ {DR_PASS_THROUGH,  RF_50HZ },
/* 25 */ {DR_PASS_THROUGH,  RF_50HZ },
/* 26 */ {DR_PASS_THROUGH,  RF_50HZ },
/* 27 */ {DR_PASS_THROUGH,  RF_50HZ },
/* 28 */ {DR_PASS_THROUGH,  RF_50HZ },
/* 29 */ {DR_PASS_THROUGH,  RF_50HZ },
/* 30 */ {DR_PASS_THROUGH,  RF_50HZ },
/* 31 */ {DR_1920X1080P,    RF_50HZ },
/* 32 */ {DR_1920X1080P,    RF_24HZ },
/* 33 */ {DR_1920X1080P,    RF_24HZ },
/* 34 */ {DR_1920X1080P,    RF_24HZ },
};
#endif

static DISP_RES_DEF f_disp_res_def[MAX_DISPLAY_RESOLUTIONS] = {
    {0,0,FALSE},      /* DR_PASS_THROUGH */
    {640,480,FALSE},  /* DR_640X480P */
    {720,480,TRUE},   /* DR_720X480I */
    {720,480,FALSE},  /* DR_720X480P */
    {720,576,TRUE},   /* DR_720X576I */
    {720,576,FALSE},  /* DR_720X576P */
    {1280,720,FALSE}, /* DR_1280X720P */
    {1920,1080,TRUE}, /* DR_1920X1080I */
    {1920,1080,FALSE}, /* DR_1920X1080P */
    {3840,2160,FALSE} /* DR_38400X2160P */
};



static AUDIO_MODE_LIST f_am_short;           /* Short Audio Mode Descriptors   */

/* Store maximum allowed audio delay. Value is set by HDI */
static USHORT f_max_hdmi_audio_delay=0,f_max_spdif_audio_delay=0;

/* Store maximum allowed audio delay. Value is set by HDI */
static USHORT f_max_audio_delay;

#ifdef CORE_STEREOSCOPIC_3D_SUPPORT
/*3D TV Signalling variables*/
static HDMI_EXTENDED_CONFIG f_hdmi_config_buff = {0};
#endif

#ifdef HDTV_DEBUG
/* buffer for debug output */
static UBYTE f_txt_buff[90];
#endif

#if defined(CORE_STEREOSCOPIC_3D_SUPPORT)|| defined(TRUST_EDID_BLOCK_SUPPORT)
static BOOLEAN f_hdmi_hotplugin = FALSE;

/* BEGIN_IRIS_LIVE_FIX_RESCHANGE */
/* PURPOSE: Reselect Audio only on HDMI hotplug not resolution change */
#if defined(FEATURE_DAI_SDK) || defined (IRIS_LIVE_FIX)
static BOOLEAN f_hdmi_hotplug_detected = FALSE;
static BOOLEAN f_is_audio_selection_required = FALSE;
#endif
/* END_IRIS_LIVE_FIX_RESCHANGE */

#endif

#ifdef FEATURE_DEBUG_DIAGNOSTICS

/* VIDEO FORMATS as per HDMI Spec */
static char* f_video_mode_str[MAX_SVD_VIDEO_MODE] = {
/*  0 */ "Undefined",
/*  1 */ "640x480p@60 4:3",
/*  2 */ "720x480p@60 4:3",
/*  3 */ "720x480p@60 16:9",
/*  4 */ "1280x720p@60 16:9",
/*  5 */ "1920x1080i@60 16:9",
/*  6 */ "720(1440)x480i@60 4:3",
/*  7 */ "720(1440)x480i@60 16:9",
/*  8 */ "720(1440)x240p@60 4:3",
/*  9 */ "720(1440)x240p@60 16:9",
/* 10 */ "2880x480i@60 4:3",
/* 11 */ "2880x480i@60 16:9",
/* 12 */ "2880x240p@60 4:3",
/* 13 */ "2880x240p@60 16:9",
/* 14 */ "1440x480p@60 4:3",
/* 15 */ "1440x480p@60 16:9",
/* 16 */ "1920x1080p@60 16:9",
/* 17 */ "720x576p@50 4:3",
/* 18 */ "720x576p@50 16:9",
/* 19 */ "1280x720p@50 16:9",
/* 20 */ "1920x1080i@50 16:9",
/* 21 */ "720(1440)x576i@50 4:3",
/* 22 */ "720(1440)x576i@50 16:9" ,
/* 23 */ "720(1440)x288p@50 4:3",
/* 24 */ "720(1440)x288p@50 16:9",
/* 25 */ "2880x576i@50 4:3",
/* 26 */ "2880x576i@50 16:9",
/* 27 */ "2880x288p@50 4:3",
/* 28 */ "2880x288p@50 16:9",
/* 29 */ "1440x576p@50 4:3",
/* 30 */ "1440x576p@50 16:9",
/* 31 */ "1920x1080p@50 16:9",
/* 32 */ "1920x1080p@24 16:9",
/* 33 */ "1920x1080p@24 16:9",
/* 34 */ "1920x1080p@24 16:9"
#ifdef ENABLE_EDID_VIDEO_MODE_EXTN_SUPPORT
/* 35 */ ,"2880x480p@60 4:3",
/* 36 */ "2880x480p@60 16:9",
/* 37 */ "2880x576p@50 4:3",
/* 38 */ "2880x576p@50 16:9",
/* 39 */ "1920x1080i@50 16:9",
/* 40 */ "1920x1080i@100 16:9",
/* 41 */ "1280x720p@100 16:9",
/* 42 */ "720x576p@100 4:3",
/* 43 */ "720x576p@100 16:9",
/* 44 */ "720(1440)x576i@100 4:3",
/* 45 */ "720(1440)x576i@100 16:9",
/* 46 */ "1920x1080i@120 16:9",
/* 47 */ "1280x720p@120 16:9",
/* 48 */ "720x480p@120 4:3",
/* 49 */ "720x480p@120 16:9",
/* 50 */ "720(1440)x480i@120 4:3",
/* 51 */ "720(1440)x480i@120 16:9",
/* 52 */ "720x576p@200 4:3",
/* 53 */ "720x576p@200 16:9",
/* 54 */ "720(1440)x576i@200 4:3",
/* 55 */ "720(1440)x576i@200 16:9",
/* 56 */ "720x480p@240 4:3",
/* 57 */ "720x480p@240 16:9",
/* 58 */ "720(1440)x480i@240 4:3",
/* 59 */ "720(1440)x480i@240 16:9",
/* 60 */ "1280x720p@24 16:9",
/* 61 */ "1280x720p@25 16:9",
/* 62 */ "1280x720p@30 16:9",
/* 63 */ "1920x1080p@120 16:9",
/* 64 */ "1920x1080p@100 16:9",
/* 65 */ "1280x720p@24 64:27",
/* 66 */ "1280x720p@25 64:27",
/* 67 */ "1280x720p@30 64:27",
/* 68 */ "1280x720p@50 64:27",
/* 69 */ "1280x720p@60 64:27",
/* 70 */ "1280x720p@100 64:27",
/* 71 */ "1280x720p@120 64:27",
/* 72 */ "1920x1080p@24 64:27",
/* 73 */ "1920x1080p@25 64:27",
/* 74 */ "1920x1080p@30 64:27",
/* 75 */ "1920x1080p@50 64:27",
/* 76 */ "1920x1080p@60 64:27",
/* 77 */ "1920x1080p@100 64:27",
/* 78 */ "1920x1080p@120 64:27",
/* 79 */ "1680x720p@24 64:27",
/* 80 */ "1680x720p@25 64:27",
/* 81 */ "1680x720p@30 64:27",
/* 82 */ "1680x720p@50 64:27",
/* 83 */ "1680x720p@60 64:27",
/* 84 */ "1680x720p@100 64:27",
/* 85 */ "1680x720p@50 64:27",
/* 86 */ "2560x1080p@24 64:27",
/* 87 */ "2560x1080p@25 64:27",
/* 88 */ "2560x1080p@30 64:27",
/* 89 */ "2560x1080p@50 64:27",
/* 90 */ "2560x1080p@60 64:27",
/* 91 */ "2560x1080p@100 64:27",
/* 92 */ "2560x1080p@120 64:27",
/* 93 */ "3840x2160p@24 16:9",
/* 94 */ "3840x2160p@25 16:9",
/* 95 */ "3840x2160p@30 16:9",
/* 96 */ "3840x2160p@50 16:9",
/* 97 */ "3840x2160p@60 16:9",
/* 98 */ "4096x2160p@24 256:135",
/* 99 */ "4096x2160p@25 256:135",
/*100 */ "4096x2160p@30 256:135",
/*101 */ "4096x2160p@50 256:135",
/*102 */ "4096x2160p@60 256:135",
/*103 */ "3840x2160p@24 64:27",
/*104 */ "3840x2160p@25 64:27",
/*105 */ "3840x2160p@30 64:27",
/*106 */ "3840x2160p@50 64:27",
/*107 */ "3840x2160p@60 64:27"
#endif /*ENABLE_EDID_VIDEO_MODE_EXTN_SUPPORT*/
};

/* Pixel Formats */
static char * f_str_pixel_format[]=
{
    "RGB",
    "YCbCr422",
    "YCbCr444",
    "YCbCr420",
    "UNKNOWN"
};

/* Color depths in bits per pixel */
static char * f_str_color_depth[]=
{
    "8",
    "10",
    "12",
    "16",
    "NA"
};

/* HDMI Versions */
static char * f_str_hdmi_ver[]=
{
    "1.0.0",
    "1.1.0",
    "1.2.0",
    "1.2.a",
    "1.3.0",
    "1.3.a",
    "1.4.0",
    "1.4.a",
    "1.4.b",
    "2.0.0",
    "N/A"
};

/* HDCP versions */
static char * f_str_hdcp_ver[]=
{
    "none",
    "1.x",
    "2.2",
    "none"
};


/* HDCP Status */
static char * f_str_hdcp_status[MAX_HDCP_STATUS]=
{
    "Status Unknown",
    "Authentication Error",
    "Enabled",
    "No Support on Receiver",
    "Receiver BKSV Error",
    "Receiver BKSV Revoked",
    "Transmitter AKSV Error",
    "Repeater Authentication Error",
    "Link Failure",
    "Receiver Devices Exceeded",
    "Repeater Depth Exceeded",
    "Memory Insufficient",
    "No Authentication Link",
    "Repeater Queue Not Ready",
    "Disabled",
    "Authentication In Progress",    /*!< HDCP is currently being authenticated */
    "No Receivers Attached",
    "Transmitter Low Value Content",
    "Receiver Known to be HDCP Capable",
    "Exchanging Km",
    "Locality Check",
    "Exchanging Ks",
    "Repeater Test",
    "Authenticated",
    "Wait for Receiver ID list",
    "Verify Receiver ID list",
    "Sending Receiver ID list Ack",
    "Content Stream Management"

};


/* Audio Peference */
static char *f_str_audio_format_pref[] =
{
    "unknown",
    "PCM",
    "Dolby Digital",
    "Dolby Digital+"
};

/* HDMI Audio Formats */
static char * f_str_audio_mode[MAX_EDID_AUDIO_FORMAT]=
{
    "unknown",
    "Linear PCM",
    "Dolby Digital",
    "MPEG1",
    "MP3",
    "MPEG2",
    "AAC",
    "DTS",
    "ATRAC",   /* Adaptive Transform Acoustic Coding */
    "SACD",    /* Super Audio CDs - Added this field to maintain the enum values according to spec.*/
    "Dolby Digital+",
    "DTS-HD",
    "MLP Dolby TrueHD",
    "DST Audio",
    "Microsoft WMA Pro"

};
#endif /*FEATURE_DEBUG_DIAGNOSTICS*/


/*=============================================================================*/
/*                                                                             */
/* PUBLIC FUNCTION PROTOTYPES                                                  */
/*                                                                             */
/*=============================================================================*/
#ifdef CORE_STEREOSCOPIC_3D_SUPPORT
static STATUS HDMISignalling3Dstate(void);
static void HDMIGetVsiConfig(HDI_HDMI_VSI_CONFIG *hdi_hdmi_vsi_config);
#endif
/*=============================================================================*/
/*                                                                             */
/* LOCAL FUNCTION PROTOTYPES                                                   */
/*                                                                             */
/*=============================================================================*/
static STATUS GetRefreshRateDef(REFRESH_RATE refresh_rate, REFRESH_RATE_DEF *refresh_rate_def);
static STATUS PortToAPIPort(AV_PORT core_port, AV_OUTPUT_PORT *api_port);
static STATUS ConvertFrameRateToRefreshRate(FRAME_RATES     frame_rate,
                                       FRAME_RATE_DEF *frame_rate_def);

static STATUS VideoModeToHDRes(DEVICE_NO decoder, VIDEO_MODE *video_mode, HD_RESOLUTION *hd_res, VIDEO_SCAN_MODE *scan_mode);
#ifdef CORE_FUTURE_USE
static BOOLEAN GetOptimalMode(AV_PORT port, VIDEO_MODE *optimal_mode);
#endif /* CORE_FUTURE_USE */
#ifdef ENABLE_PAL_SUPPORT
static ULONG convertHDCPStatusToPAL(HDI_HDCP_STATUS hdcp_status);
static void sendPALHDCPStatus(HDI_HDCP_STATUS hdcp_status, HDISHIM_HDCP_VER hdcp_version, BOOLEAN hdcp_enable, BOOLEAN analog_output);
#endif

static void convertHDCPVersion(HDISHIM_HDCP_VER hdcp_version, ULONG *major_version, ULONG *minor_version);

#ifdef ENABLE_HTTP_PLAYER
static HTTP_PLAYER_HDCP_STATE convertHDCPStatusToPlayer(HDI_HDCP_STATUS hdcp_status);
static void sendPlayerHDCPStatus(HDI_HDCP_STATUS hdcp_status, HDISHIM_HDCP_VER hdcp_version, BOOLEAN hdcp_enable, BOOLEAN analog_output);
#endif /* ENABLE_HTTP_PLAYER */

#ifdef ENABLE_SUPPORT_CDM_v15
static ULONG convertHDCPStatusToDRM(HDI_HDCP_STATUS hdcp_status);
static void sendDRMHDCPStatus(HDI_HDCP_STATUS hdcp_status, HDISHIM_HDCP_VER hdcp_version, BOOLEAN hdcp_enable, BOOLEAN analog_output);
#endif /* ENABLE_HTTP_PLAYER */

static BOOLEAN IsPreferredMode(AV_PORT port, DISPLAY_RESOLUTION resolution);
static BOOLEAN GetHighestPrioritySupportedResolution(AV_PORT port,
                                                     DISPLAY_RESOLUTION requested_resolution,
                                                     DISPLAY_RESOLUTION *found_resolution);
static BOOLEAN HorizVertToDisplayResolution(USHORT horizontal,
                                                   USHORT vertical,
                                                   BOOLEAN interlaced,
                                                   DISPLAY_RESOLUTION *result);
static STATUS GetSourceVideoMode(DEVICE_NO decoder, VIDEO_MODE *source_mode);

#ifdef AR_BACKWARD_COMPATIBILITY
static STATUS ConvertAPIAspectRatioToAspectRatio(TV_ASPECT_RATIOS api_ar,
                                                            ASPECT_RATIOS *core_ar);
static STATUS ConvertAspectRatioToAPIAspectRatio(ASPECT_RATIOS core_ar,
                                                            TV_ASPECT_RATIOS *api_ar);
#endif /* AR_BACKWARD_COMPATIBILITY */
static STATUS ShortVidDescToVideoMode(UBYTE short_video_descriptor,
                                                VIDEO_MODE_EXT *video_mode);
static STATUS StandardVidDescToVideoMode(const EDID_STANDARD_TIMING *standard_video_descriptor,
                                                    VIDEO_MODE_EXT *video_mode);
static STATUS DetailedVidDescToVideoMode(const EDID_DETAILED_TIMING *detailed_video_descriptor,
                                                          VIDEO_MODE_EXT *video_mode);
static STATUS HDTVSetTimer(USHORT delay, ULONG timer_event, ULONG *timer_id);

static void HDTVCancelTimer(ULONG *timer_id);

static STATUS ConvertHDCPStateToStatus(HDCP_STATE_EX hdcp_state, HDISHIM_HDCP_VER hdcp_ver,
                                                HDCP_STATUS *hdcp_status);
static STATUS ConvertHDIHDCPStatusToHDCPStatus(HDI_HDCP_STATUS hdcp_state,
                                                HDCP_STATUS *hdcp_status);
static void EEDIDBlockAcquisitionFinished(void);
static UBYTE GetNextEDIDExtnBlockNumber(void);

static STATUS ShortAudDescToAudMode(UBYTE short_audio_descriptor[],
                                                EDID_SAD *sad);
static BOOLEAN IsFilmModeSet(AV_PORT port);
#ifdef FILM_MODE_PASSTHROUGH_SUPPORT
static STATUS CalculateResolutionInfoFromSource(DEVICE_NO decoder, VIDEO_MODE *mode);
static REFRESH_RATE ConvertTo1080iSupportedRefreshRate(REFRESH_RATE refresh_rate);
#endif /* FILM_MODE_PASSTHROUGH_SUPPORT */
STATUS UpdateHdtvResolution(HD_RESOLUTION hd_res, AV_PORT av_port,
                                    VIDEO_SCAN_MODE scan_mode, REFRESH_RATE scan_rate);


#ifdef HDTV_DEBUG
static void VIDEO_MODE_LIST_Display(VIDEO_MODE_LIST *this, const char *list_type);
char *GetPortText(char *temp, AV_OUTPUT_PORT port);
char *GetResolutionText(char *temp, DISPLAY_RESOLUTION resolution);
#endif

STATUS HDTVConstrainHDImage(DEVICE_NO decoder, AV_PORT port, BOOLEAN constrain);

#ifdef FIX_ZOOM_MODE_CQ632863
/* CQ632863, Changes done for Astro DVRLite.
 * This function has to be removed after the refractoring of Aspect Ratio done in single place.
 */
STATUS SetZoomDisplayMode (void);
#endif /*FIX_ZOOM_MODE_CQ632863*/

static void SetHDCPEnableData(XCONNECTION xconn,UBYTE b_cci_hdcp_enable);
static void SetCCIImageConstrainInfo(XCONNECTION xconn,BOOLEAN cci_img_constrain_info);

/*Extern Function*/
extern STATUS GFX_SetInputVideoWindow(USHORT horz_ratio, USHORT vert_ratio,
                               USHORT width_ratio, USHORT height_ratio);
extern HDI_STATUS HDISetMixScreenOffsetXt ( DEVICE_NO device,BYTE horizontal,
                                                                 BYTE vertical);

#ifdef ENABLE_LP64_SUPPORT
UBYTE CLIENT_GetDefaultUserVideoPreference(DISPLAY_RESOLUTION input_resolution);
#endif /* ENABLE_LP64_SUPPORT */


static VIDEO_PIXEL_FORMAT  ConvertHDIPixelFormatToAPIPixelFormat(UBYTE pixel_format);
static VIDEO_COLOR_DEPTH   ConvertHDIColorDepthToAPIColorDepth(HDISHIM_COLOUR_DEPTH color_depth);
static HDCP_VERSION ConvertHDIHDCPVerToAPIHDCPVer(HDISHIM_HDCP_VER hdcp_version);
static STATUS GetUniqueVideoModes(VIDEO_MODES_SUPPORTED *vid_modes_supported, VIDEO_MODE_LIST *video_mode_list);
/*=============================================================================*/
/*                                                                             */
/* LOCAL MACROS                                                                */
/*                                                                             */
/*=============================================================================*/

/*******************************************************************************
 *
 *  Function Name : PortToAPIPort
 *  Description   : Converts Core port type to API port type
 *
 *  Parameters    : core_port - port enum to convert
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS PortToAPIPort(AV_PORT core_port, AV_OUTPUT_PORT *api_port)
{
    STATUS status = OK;

    if (api_port != NULL)
    {
        switch (core_port)
        {
        case DVI:
            *api_port = DVI_AV_PORT;
            break;

        case HDMI:
            *api_port = HDMI_AV_PORT;
            break;

        case RGBHV:
            *api_port = RGBHV_AV_PORT;
            break;

        case YPrPb:
            *api_port = YPrPb_AV_PORT;
            break;

        case SD:
            *api_port = SD_AV_PORT;
            break;
        default:
            status = ERROR;
        }
    }
    else
    {
        status = ERROR;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : ConvertFrameRateToRefreshRate
 *  Description   : Converts HDI refresh rate enum value to equivalent API value
 *
 *  Parameters    : frame_rate [in] - frame rate to get parameters for
 *                  frame_rate_def [out] - definition of frame rate
 *
 *  Returns       : OK or ERROR
 *
 ******************************************************************************/
static STATUS ConvertFrameRateToRefreshRate(FRAME_RATES     frame_rate,
                                       FRAME_RATE_DEF *frame_rate_def)
{

    STATUS status = OK;

    /* In Native mode - To reconfigure Drivers, convert Frame rate value given into
       scan rate to be configured
     */
    switch (frame_rate)
    {
        case FR_25HZ:
            frame_rate_def->refresh_rate = RF_50HZ;
            frame_rate_def->interlaced   = TRUE;
            break;

        case FR_50HZ:
            frame_rate_def->refresh_rate = RF_50HZ;
            frame_rate_def->interlaced   = TRUE;
            break;

        case FR_30HZ:
            frame_rate_def->refresh_rate = RF_60HZ;
            frame_rate_def->interlaced   = TRUE;
            break;

        case FR_60HZ:
            frame_rate_def->refresh_rate = RF_60HZ;
            frame_rate_def->interlaced   = TRUE;
            break;

        case FR_29_97HZ:
            frame_rate_def->refresh_rate = RF_60HZ;
            frame_rate_def->interlaced   = TRUE;
            break;

        case FR_59_94HZ:
            frame_rate_def->refresh_rate = RF_59_94HZ;
            frame_rate_def->interlaced   = TRUE;
            break;

        case FR_24:
            frame_rate_def->refresh_rate = RF_24HZ;
            frame_rate_def->interlaced   = FALSE;
            break;

        case FR_25PHZ:
            frame_rate_def->refresh_rate = RF_25HZ;
            frame_rate_def->interlaced   = FALSE;
            break;

        case FR_50PHZ:
            frame_rate_def->refresh_rate = RF_50HZ;
            frame_rate_def->interlaced   = FALSE;
            break;

        case FR_30PHZ:
            frame_rate_def->refresh_rate = RF_30HZ;
            frame_rate_def->interlaced   = FALSE;
            break;

        case FR_60PHZ:
            frame_rate_def->refresh_rate = RF_60HZ;
            frame_rate_def->interlaced   = FALSE;
            break;

        case FR_23_976PHZ:
            frame_rate_def->refresh_rate = RF_23_976HZ;
            frame_rate_def->interlaced   = FALSE;
            break;

        case FR_29_97PHZ:
            frame_rate_def->refresh_rate = RF_29_97HZ;
            frame_rate_def->interlaced   = FALSE;
            break;

        case FR_59_94PHZ:
            frame_rate_def->refresh_rate = RF_59_94HZ;
            frame_rate_def->interlaced   = FALSE;
            break;

        default:
            status = ERROR;
            break;

    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VIDEO_MODE_LIST_Display
 *  Description   : Displays the conetns of a VIDEO_MODE_LIST via debug
 *
 *  Parameters    : this [in]      - the video mode list to be displayed
 *                  list_type [in] - title text for the display
 *
 *  Returns       : Nothing
 *
 ******************************************************************************/
#ifdef HDTV_DEBUG
static void VIDEO_MODE_LIST_Display(VIDEO_MODE_LIST *this, const char *list_type)
{
    UBYTE i;
    char temp[64];

    HDTV_DBG((MW_LOG_DEBUG, NULL, "%s: Count = %d", list_type, this->num_video_modes));

    for (i = 0; i < this->num_video_modes; i ++)
    {
        HDTV_DBG((MW_LOG_DEBUG, NULL, "\t%s, Optimal=%s",
                  GetVideoModeText(temp, this->video_mode[i].video_mode),
                  this->video_mode[i].optimal_mode ? "TRUE" : "FALSE"));
    }

}
#endif


/*******************************************************************************
 *
 *  Function Name : VideoModeToHDRes
 *
 *  Description   : Converts API Video Mode to HDI HD_RES structure. If refresh
 *                  rate is pass through then choose appropriate frame rate.
 *
 *  Parameters    : video_mode [in/out] - video mode to convert. If frame rate
 *                                        is pass thru then this will be updated
 *                  hd_res [out]    - resulting hd res
 *                  scan_mode [out] - resulting scan mode
 *
 *  Returns       : OK / ILLEGAL_PARAMETER / ERROR
 *
 ******************************************************************************/
 /*CQ:1277469:PIP Enabling multiple decoder based component control*/
static STATUS VideoModeToHDRes(DEVICE_NO decoder, VIDEO_MODE      *video_mode,
                               HD_RESOLUTION   *hd_res,
                               VIDEO_SCAN_MODE *scan_mode)
{
    STATUS status = OK;
    HDI_STATUS hdi_status = NOT_OK;
    DISPLAY_RESOLUTION_DEF res = {0};
    REFRESH_RATE_DEF ref = {0};
    VIDEO_STATUS   video_status;
    FRAME_RATE_DEF rate_def;

    status = GetDisplayResolutionDef(video_mode->resolution, &res);

    if (status == OK)
    {
        hd_res->horizontal = res.horizontal;
        hd_res->vertical   = res.vertical;
        *scan_mode         = res.interlaced ? INTERLACED : PROGRESSIVE;

        /* was a specific refresh rate specified? */
        if (video_mode->refresh_rate == RF_PASS_THROUGH)
        {
            /* Set refresh rate to incoming video rate */
            hdi_status = HDIGetVideoStatusXt(decoder, &video_status);

            if ((hdi_status != OK) || (video_status.state != VIDEO_RUNNING) ||
                (video_status.vert_size == 0) || (video_status.horz_size == 0))
            {
                /* we have no information on the video frame rate so base it on whether
                 * it is progressive or interlaced.
                 */
                if (*scan_mode == PROGRESSIVE)
                {
                    video_status.frame_rate = FR_50PHZ;
                }
                else
                {
                    video_status.frame_rate = FR_25HZ;
                }

            }

            status = ConvertFrameRateToRefreshRate(video_status.frame_rate, &rate_def);

            if (status == OK)
            {
                video_mode->refresh_rate = rate_def.refresh_rate;
            }

        }

        if(status == OK)
        {
             /* As application gives the video mode values specified by client,
              * it is not needed to be constrained.*/
             if ((status == OK) && (GetRefreshRateDef(video_mode->refresh_rate, &ref) == OK))
             {
                 hd_res->scan_rate = ref.refresh_rate_x_100;
             }
             else
             {
                status = ERROR;
             }
        }
    }

    return status;
}

#ifdef CORE_FUTURE_USE
/*******************************************************************************
 *
 *  Function Name : GetOptimalMode
 *  Description   : Searches supported video modes for the optimal one
 *
 *  Parameters    : port [in] - the port whose modes are searched
 *                  optimal_mode [out] - optimal mode
 *
 *  Returns       : TRUE if mode is found
 *
 ******************************************************************************/
static BOOLEAN GetOptimalMode(AV_PORT port, VIDEO_MODE *optimal_mode)
{
    BOOLEAN found = FALSE;
    UBYTE i;

    if (port == HDMI || port == DVI)
    {
        /* This only applies to HDMI or DVI ports */
        for (i = 0; i < f_av_port_info[port].num_video_modes && !found; i++)
        {
            if (f_av_port_info[port].video_modes[i].optimal_mode)
            {
                *optimal_mode = f_av_port_info[port].video_modes[i].video_mode;
                found = TRUE;
            }
        }
    }

    return found;
}
#endif /* CORE_FUTURE_USE */


/*******************************************************************************
 *
 *  Function Name : IsPreferredMode
 *  Description   : Checks to see if the supplied mode is preferred
 *
 *  Parameters    : port       [in] - the port
 *                  resolution [in] - the video mode to check
 *
 *  Returns       : TRUE if the mode is in the preferred list
 *
 ******************************************************************************/
static BOOLEAN IsPreferredMode(AV_PORT port, DISPLAY_RESOLUTION resolution)
{
    BOOLEAN found = FALSE;
    UBYTE i;
    PORT_INFO *ptr = &f_av_port_info[port];

    /* Search through the preferred mode list for the port to see if this is preferred */
    for (i = 0; i < ptr->num_pref_video_modes && !found; i ++)
    {
        /* Set the loop-exit/return flag if a match is found */
        if (ptr->pref_video_modes[i].resolution == resolution)
        {
            found = TRUE;
        }
    }

    return found;
}

/*******************************************************************************
 *
 *  Function Name : GetHighestPrioritySupportedResolution
 *  Description   : Searches the alternative mode priority list for another mode -
 *                  called when another mode is requested but not allowed.
 *
 *  Parameters    : port                 [in]  - the port
 *                  requested_resolution [in]  - the unsupported resolution to replace
 *                  found_resolution     [out] - the highest priority alternative resolution
 *
 *  Returns       : TRUE if a new mode is found, FALSE if there is no other mode
 *
 ******************************************************************************/
static BOOLEAN GetHighestPrioritySupportedResolution(AV_PORT port,
                                                     DISPLAY_RESOLUTION requested_resolution,
                                                     DISPLAY_RESOLUTION *found_resolution)
{
    BOOLEAN found = FALSE;
    UBYTE i;
    PORT_INFO *ptr = &f_av_port_info[port];

    /* Search through the priority list for another supported resolution */
    for (i = 0; (i < MAX_ALT_RESOLUTIONS) && !found; i ++)
    {
        /* has the user enabled this resolution in the UI? */
        if (IsPreferredMode(port, ptr->res_priorities[requested_resolution].resolution[i]) == TRUE)
        {
            *found_resolution = ptr->res_priorities[requested_resolution].resolution[i];
            found = TRUE;

        }
    }

    return found;
}


/*******************************************************************************
 *
 *  Function Name : HorizVertToDisplayResolution
 *  Description   : Attempts to find the DISPLAY_RESOLUTION enum for the supplied
 *                  horizontal and vertical (and scan mode) supplied
 *
 *  Parameters    : horizontal [in] - horizontal size
 *                  vertical [in]   - vertical size
 *                  interlaced [in] - scan mode (TRUE=interlaced, FALSE=progressive)
 *                  result [out]    - the DISPLAY_RESOLUTION
 *
 *  Returns       : TRUE if a match was found, FALSE if the mode is not in the enum
 *
 ******************************************************************************/
static BOOLEAN HorizVertToDisplayResolution(USHORT horizontal,
                                                   USHORT vertical,
                                                   BOOLEAN interlaced,
                                                   DISPLAY_RESOLUTION *result)
{
    BOOLEAN match = FALSE;
    DISPLAY_RESOLUTION i;
    DISPLAY_RESOLUTION_DEF res;
    STATUS status;

    horizontal = horizontal;        /*Lint warning 715*/
    *result = DR_PASS_THROUGH;      /* Default return value */

    /* Need to map some vertical resolutions here: 240p->480p, 240i->480i, 1080p->1080i */
    if (vertical == 240)
    {
        /* Convert 240i/p to 480i/p */
        vertical = 480;
    }

    /* MPEG compression works on 16x16 pixel blocks. As 1080 is not divisible by 16, the
     * next highest vertical size of 1088 is used for encoding. The encoder should set the
     * display size to 1080 but sometimes it doesn't. Core should therefore treat a vertical
     * resolution of 1088 as 1080.
     */
    if (vertical == 1088)
    {
        vertical = 1080;
    }

    /* Search for a match.
     *
     * NOTE: we start at DR_720X480I rather than DR_640X480P as DR_640X480P is not
     *       a supported output resolution.
     */
    for (i = DR_720X480I; i < MAX_DISPLAY_RESOLUTIONS && !match; i ++)
    {
        status = GetDisplayResolutionDef((DISPLAY_RESOLUTION)i, &res); /*lint !e534 */

        /* For the input video there can be different horizontal resolutions e.g. for 1080i
         * horizontal resolution can be 1920, 1440, 1280 & 960, so we don't check the
         * horizontal resolution.
         */
        if ((status == OK) &&
            (res.vertical == vertical) &&
            (res.interlaced == interlaced))
        {
            /* Terminate the loop and set the return values */
            match = TRUE;
            *result = (DISPLAY_RESOLUTION)i;
        }
    }

    return match;
}

/*******************************************************************************
 *
 *  Function Name : GetSourceVideoMode
 *  Description   : Retrieves the source video mode detailes and attempts to
 *                  represent them with a VIDEO_MODE structure
 *
 *  Parameters    : source_mode [out] - the VIDEO_MODE of the source
 *
 *  Returns       : OK / ILLEGAL_PARAMETER / ERROR
 *
 ******************************************************************************/
 /*CQ:1277469:PIP Enabling multiple decoder based component control*/
static STATUS GetSourceVideoMode(DEVICE_NO decoder, VIDEO_MODE *source_mode)
{
    STATUS status = OK;
    HDI_STATUS hdi_status = NOT_OK;
    BOOLEAN found_resolution;
    VIDEO_STATUS video_status;
    DEF_LINE_STD def_standard = dls_625_line;

    /* first we need to check if video is running. It may be stopped if we are on
     * the initial startup screens before we have tuned to the initial channel.
     */
    hdi_status = HDIGetVideoStatusXt(decoder, &video_status);

    if ((hdi_status != OK) || (video_status.state != VIDEO_RUNNING))
    {
        /* no video running or some other problem so return last set resolution from BSL */
        if (HDTVGetFdcaResolution(&source_mode->resolution) != OK)
        {
            /* couldn't get last resolution so use default */
           source_mode->resolution = DEFAULT_RESOLUTION;
        }

        /* ULive02085307: Refresh rates should be based on default line standard */
        status = GetDefLineStandard(&def_standard);
        if (dls_625_line == def_standard)
        {
            source_mode->refresh_rate = DEFAULT_PAL_REFRESH_RATE;
        }
        else
        {
            source_mode->refresh_rate = DEFAULT_NTSC_REFRESH_RATE;
        }
        status = OK;
    }
    else
    {
        /* Search for a resolution match */
        FRAME_RATE_DEF frame_rate_def;

        if (ConvertFrameRateToRefreshRate(video_status.frame_rate, &frame_rate_def) == OK)
        {
            found_resolution = HorizVertToDisplayResolution(video_status.horz_size,
                                                            video_status.vert_size,
                                                            frame_rate_def.interlaced,
                                                            &(source_mode->resolution));

            source_mode->refresh_rate = frame_rate_def.refresh_rate;

            status = found_resolution ? OK : ERROR;
        }
        else
        {
            status = ERROR;
        }
    }

    return status;

}

#ifdef AR_BACKWARD_COMPATIBILITY
/*******************************************************************************
 *
 *  Function Name : APIAspectRatioToAspectRatio
 *  Description   : Converts an API aspect ratio enum to a Core aspect ratio enum
 *
 *  Parameters    : api_ar [in]   - Input API Aspect Ratio
 *                  core_ar [out] - Outoput Core Aspect Ratio
 *
 *  Returns       : OK / ILLEGAL_PARAMETER / ERROR
 *
 ******************************************************************************/
static STATUS ConvertAPIAspectRatioToAspectRatio(TV_ASPECT_RATIOS api_ar,
                                                            ASPECT_RATIOS *core_ar)
{
    STATUS status = OK;

    if (core_ar != NULL)
    {
        switch (api_ar)
        {
            case TV_4_3:
                *core_ar=AR4_3;
                break;

            case TV_16_9:
                *core_ar = AR16_9;
                break;

            default:
                status = ERROR;
                break;
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : AspectRatioToAPIAspectRatio
 *  Description   : Converts a Core aspect ratio enum to an API aspect ratio enum
 *
 *  Parameters    : core_ar [in] - Core Aspect Ratio
 *                  api_ar [out] - API Aspect Ratio
 *
 *  Returns       : OK / ILLEGAL_PARAMETER / ERROR
 *
 ******************************************************************************/
static STATUS ConvertAspectRatioToAPIAspectRatio(ASPECT_RATIOS core_ar,
                                                            TV_ASPECT_RATIOS *api_ar)
{
    STATUS status = OK;

    if (api_ar != NULL)
    {
        switch (core_ar)
        {
            case AR16_9:
                *api_ar = TV_16_9;
                break;

            case AR4_3:
                *api_ar = TV_4_3;
                break;

            default:
                status = ERROR;
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    return status;
}
#endif /* AR_BACKWARD_COMPATIBILITY */

/*******************************************************************************
 *
 *  Function Name : ShortVidDescToVideoMode
 *  Description   : Converts a Short Video Descriptor to a VIDEO_MODE structure
 *
 *  Parameters    : short_video_descriptor [in] - descriptor to convert
 *                  video_mode [out] - output video mode descriptor
 *
 *  Returns       : OK / ILLEGAL_PARAMETER / ERROR
 *
 ******************************************************************************/
static STATUS ShortVidDescToVideoMode(UBYTE short_video_descriptor,
                                                VIDEO_MODE_EXT *video_mode)
{
    STATUS status = OK;

#ifdef HDTV_DEBUG
    char temp[64];
#endif

    if (video_mode != NULL)
    {
        /* Initialise the structure with default values */
        video_mode->video_mode.refresh_rate = RF_PASS_THROUGH;
        video_mode->video_mode.resolution = DR_PASS_THROUGH;
        video_mode->optimal_mode = FALSE;

        /* Drop off the native mode flag otherwise the array search won't work! */
        short_video_descriptor &= ~SVD_NATIVE_MODE_MASK;

        if (short_video_descriptor < MAX_SVD_VIDEO_MODE)
        {
            /* Recognised video mode so return the details */
            video_mode->video_mode.resolution   = f_video_mode_list[short_video_descriptor].resolution;
            video_mode->video_mode.refresh_rate = f_video_mode_list[short_video_descriptor].refresh_rate;
            video_mode->optimal_mode = FALSE;
        }
        else
        {
            /* Unrecognised or invalid */
            status = ERROR;
        }

        HDTV_DBG((MW_LOG_DEBUG, "ShortVidDescToVideoMode", "%s",
                  GetVideoModeText(temp, video_mode->video_mode)));

    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : StandardVidDescToVideoMode
 *  Description   : Converts a standard video descriptor to a VIDEO_MODE structure
 *
 *  Parameters    : standard_video_descriptor [in] - pointer to std vid descriptor
 *                  video_mode [out] - returned video mode descriptor
 *
 *  Returns       : OK / ILLEGAL_PARAMETER / ERROR
 *
 ******************************************************************************/
static STATUS StandardVidDescToVideoMode(const EDID_STANDARD_TIMING *standard_video_descriptor,
                                                    VIDEO_MODE_EXT *video_mode)
{
    STATUS status = ERROR;
    ULONG scaled_vertical;
    USHORT vertical;
    UBYTE i;

#ifdef HDTV_DEBUG
    char temp[64];
#endif

    if (video_mode != NULL && standard_video_descriptor != NULL)
    {
        /* Initialise the structure with default values */
        video_mode->video_mode.refresh_rate = RF_PASS_THROUGH;
        video_mode->video_mode.resolution = DR_PASS_THROUGH;
        video_mode->optimal_mode = FALSE;

        /* Populate the refresh rate member of the structure */
        /* Standard video timings only allow refresh rates between 60 and 123Hz - therefore
           the only valid refresh rate is 60Hz */
        if (standard_video_descriptor->refresh_rate == SIXTY)
            video_mode->video_mode.refresh_rate = RF_60HZ;

        /* Populate the resolution member of the structure */
        video_mode->video_mode.resolution = DR_PASS_THROUGH;    /* un-matched result */

        /* Use the aspect ratio to determine the number of lines - avoid
           floating point arithmetic by scaling the values*/

        switch (standard_video_descriptor->aspect_ratio)
        {
            case AR_16_TO_10:
                scaled_vertical = (ULONG)(standard_video_descriptor->horiz_active_pixels) * SCALED_16_TO_10;
                break;

            default:
            case AR_4_TO_3:
                scaled_vertical = (ULONG)(standard_video_descriptor->horiz_active_pixels) * SCALED_4_TO_3;
                break;

            case AR_5_TO_4:
                scaled_vertical = (ULONG)(standard_video_descriptor->horiz_active_pixels) * SCALED_5_TO_4;
                break;

            case AR_16_TO_9:
                scaled_vertical = (ULONG)(standard_video_descriptor->horiz_active_pixels) * SCALED_16_TO_9;
                break;

        }

        /* Scale the up-scaled value back to something real */
        vertical = (USHORT)(scaled_vertical / VERTICAL_SCALE_FACTOR);

        for (i = 0; i < (UBYTE)MAX_DISPLAY_RESOLUTIONS; i ++)
        {
            if ((f_disp_res_def[i].horizontal == standard_video_descriptor->horiz_active_pixels) &&
                (f_disp_res_def[i].vertical == vertical))
            {
                /* We have found the resolution parameters - get the resolution enum now (i) */
                video_mode->video_mode.resolution = (DISPLAY_RESOLUTION)i;
                status = OK;
                break;
            }
        }

        HDTV_DBG((MW_LOG_DEBUG, "StandardVidDescToVideoMode", "%s, Optimal=%s",
                  GetVideoModeText(temp, video_mode->video_mode),
                  video_mode->optimal_mode ? "TRUE" : "FALSE"));
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : DetailedVidDescToVideoMode
 *  Description   : Converts an 18-byte detailed video descriptor to VIDEO_MODE
 *
 *  Parameters    : detailed_video_descriptor [in] - video descriptor to convert
 *                  video_mode [out] - video mode output
 *
 *  Returns       : OK / ILLEGAL_PARAMETER / ERROR
 *
 ******************************************************************************/
static STATUS DetailedVidDescToVideoMode(const EDID_DETAILED_TIMING *detailed_video_descriptor,
                                                  VIDEO_MODE_EXT *video_mode)
{
    STATUS status = ERROR;
    double dbl_refresh_rate;
    USHORT refresh_rate_x_1000;
    USHORT vertical;
    USHORT horizontal;
    UBYTE i;

#ifdef HDTV_DEBUG
    char temp[64];
#endif

    if (video_mode != NULL && detailed_video_descriptor != NULL)
    {
        /* Initialise the structure with default values */
        video_mode->video_mode.refresh_rate = RF_PASS_THROUGH;
        video_mode->video_mode.resolution = DR_PASS_THROUGH;
        video_mode->optimal_mode = FALSE;

        /* Calculate the refresh rate as a double precision value. */
        dbl_refresh_rate = (double)detailed_video_descriptor->pixel_clock /
                           (double)( (detailed_video_descriptor->horiz_active + detailed_video_descriptor->horiz_blanking) *
                                     (detailed_video_descriptor->vert_active + detailed_video_descriptor->vert_blanking +
                                     (detailed_video_descriptor->interlaced ? HALF : ZERO)) );

        /* In order to perform comparisons, the refresh rate is represented as an integer.  This
           will allow comparison matches within a tolerence of 0.001Hz */
        refresh_rate_x_1000 = (USHORT)(dbl_refresh_rate * ONE_THOUSAND);

        /* Populate the refresh rate member of the structure */
        switch (refresh_rate_x_1000)
        {
            case 25000:
                video_mode->video_mode.refresh_rate = RF_25HZ;
                break;
            case 50000:
                video_mode->video_mode.refresh_rate = RF_50HZ;
                break;
            case 30000:
                video_mode->video_mode.refresh_rate = RF_30HZ;
                break;
            case 60000:
                video_mode->video_mode.refresh_rate = RF_60HZ;
                break;
            case 29970:
                video_mode->video_mode.refresh_rate = RF_29_97HZ;
                break;
            case 59940:
                video_mode->video_mode.refresh_rate = RF_59_94HZ;
                break;
            case 23976:
                video_mode->video_mode.refresh_rate = RF_23_976HZ;
                break;
            default:
                video_mode->video_mode.refresh_rate = RF_PASS_THROUGH;
                break;
        }

        /* Populate the resolution member of the structure */
        video_mode->video_mode.resolution = DR_PASS_THROUGH;    /* un-matched result */

        /* For interlaced modes, double the reported vertical resolution */
        if (detailed_video_descriptor->interlaced)
        {
            vertical = (USHORT)((ULONG)detailed_video_descriptor->vert_active * TWO);
        }
        else
        {
            vertical = detailed_video_descriptor->vert_active;
        }

        /* If the horizontal ratio is 1440 or 2880 then it's multi-clocked per pixel
           so it actually represents 720 horizontal pixels */
        if (detailed_video_descriptor->horiz_active == 1440)
        {
            horizontal = 720;
        }
        else
        {
            horizontal = detailed_video_descriptor->horiz_active;
        }

        for (i = 0; i < (UBYTE)MAX_DISPLAY_RESOLUTIONS; i ++)
        {
            if ((f_disp_res_def[i].horizontal == horizontal) &&
                (f_disp_res_def[i].vertical == vertical) &&
                (f_disp_res_def[i].interlaced == detailed_video_descriptor->interlaced))
            {
                /* We have found the resolution parameters - get the resolution enum now (i) */
                video_mode->video_mode.resolution = (DISPLAY_RESOLUTION)i;
                status = OK;
                break;
            }
        }

#ifdef HDTV_DEBUG
        if (video_mode->video_mode.resolution != (DISPLAY_RESOLUTION)RF_PASS_THROUGH)
        {
            HDTV_DBG((MW_LOG_DEBUG, "DetailedVidDescToVideoMode",
                      "%s", GetVideoModeText(temp, video_mode->video_mode)));
        }
        else
        {
            HDTV_DBG((MW_LOG_DEBUG, "DetailedVidDescToVideoMode",
                      "No Match for requested mode"));
        }
#endif
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    return status;

}


/*******************************************************************************
 *
 *  Function Name : HDTVSetTimer
 *  Description   : Sets the HDTV timer.  There is only one timer, but it is
 *                  associated with a mode to indicate how the timeout should
 *                  be handled.
 *
 *  Parameters    : delay - time delay in timer ticks (20mS)
 *                  timer_event - event to send on timeout
 *                  timer_id - returned timer id
 *
 *  Returns       : OK / NOT_OK
 *
 ******************************************************************************/
static STATUS HDTVSetTimer(USHORT delay, ULONG timer_event, ULONG *timer_id)
{
    STATUS status;

    status = TimerSetTimerEx(timer_id,
                           delay,
                           SVM_EV_QUEUE,
                           SVM_TASK,
                           SVM_TASK,
                           timer_event);
    if(status != OK)
    {
        HDTV_DBG((MW_LOG_ERROR, "HDTVSetTimer",
                  "TimerSetTimerEx status %d Timer ID we got %d", status, *timer_id));
    }
    return((status == OK) ? OK : NOT_OK);
}


/*******************************************************************************
 *
 *  Function Name : HDTVCancelTimer
 *  Description   : Cancels the specified HDTV timer
 *
 *  Parameters    : timer_id
 *
 *  Returns       : None
 *
 ******************************************************************************/
static void HDTVCancelTimer(ULONG *timer_id)
{
    STATUS status;

    /* Cancel the timer if it is running */
    if (*timer_id != INVALID_TIMER_ID)
    {
        status = TimerClearTimerEx(SVM_TASK, *timer_id);

        if(status != OK)
        {
            HDTV_DBG((MW_LOG_ERROR, "HDTVCancelTimer",
                      "TimerClearTimerEx Timer id %d status %d", *timer_id, status));
        }
        /* after cancellation set invalid timer id */
        *timer_id = INVALID_TIMER_ID;
    }

}

static void convertHDCPVersion(HDISHIM_HDCP_VER hdcp_version, ULONG *major_version, ULONG *minor_version)
{
    STATUS status = NOT_OK;
    switch(hdcp_version)
        {
            case HDISHIM_HDCP_VER_1_X:
                *major_version = HDISHIM_HDCP_VER_1_X;
                *minor_version = 4;// default version for 1.x is 1.4
                break;

            case HDISHIM_HDCP_VER_2_2:
                *major_version = HDISHIM_HDCP_VER_2_2;
                *minor_version = HDISHIM_HDCP_VER_2_2;
                break;

            case HDISHIM_HDCP_NOT_SUPPORTED:
            default:
                *major_version = 0;
                *minor_version = 0;
                break;
        }
}

#ifdef ENABLE_PAL_SUPPORT
static ULONG convertHDCPStatusToPAL(HDI_HDCP_STATUS hdcp_status)
{
    ULONG pal_HDCP_status = PAL_HDCP_STATE_UNDEFINED;

    switch(hdcp_status)
    {
        case HDI_HDCP_OK:
             pal_HDCP_status = PAL_HDCP_STATE_ENGAGED;
        break;
        case HDI_HDCP_RX_NO_HDCP_SUPPORT:
            pal_HDCP_status = PAL_HDCP_STATE_NOT_SUPPORTED;
        break;
        case HDI_HDCP_AUTHENTICATE_ERROR:
        case HDI_HDCP_RX_BKSV_ERROR:
        case HDI_HDCP_TX_AKSV_ERROR:
        case HDI_HDCP_RX_BKSV_REVOKED:
        case HDI_HDCP_REPEATER_AUTHENTICATE_ERROR:
        case HDI_HDCP_NO_AUTHENTICATED_LINK:
        case HDI_HDCP_LINK_FAILURE:
        case HDI_HDCP_RX_DEVICES_EXCEEDED:
        case HDI_HDCP_REPEATER_DEPTH_EXCEEDED:
        case HDI_HDCP_NOT_ENOUGH_MEM:
        case HDI_HDCP_REPEATER_FIFO_NOT_READY:
            pal_HDCP_status = PAL_HDCP_STATE_NOT_ENGAGED;
        break;
    }
    return pal_HDCP_status;
}

static void sendPALHDCPStatus(HDI_HDCP_STATUS hdcp_status, HDISHIM_HDCP_VER hdcp_version, BOOLEAN hdcp_enable, BOOLEAN analog_output)
{
    ULONG major_ver = 0;
    ULONG minor_ver = 0;
    ULONG pal_HDCP_status = PAL_HDCP_STATE_NO_DIGITAL_OUTPUT;
    if(analog_output == TRUE)
    {
        HDTV_DBG((MW_LOG_DEBUG, "sendPALHDCPStatus",
                     "hdcp status:%d major:%d minor:%d ",
                     PAL_HDCP_STATE_NO_DIGITAL_OUTPUT, major_ver, minor_ver));
        PAL_Notify_HDCP_Status((uint32_t)PAL_HDCP_STATE_NO_DIGITAL_OUTPUT, (uint32_t)major_ver, (uint32_t)minor_ver);
    }
    else
    {
        pal_HDCP_status = convertHDCPStatusToPAL(hdcp_status);
        convertHDCPVersion(hdcp_version, &major_ver, &minor_ver);

        HDTV_DBG((MW_LOG_DEBUG, "sendPALHDCPStatus",
                     "hdcp status:%d major:%d minor:%d ",
                     pal_HDCP_status, major_ver, minor_ver));
        PAL_Notify_HDCP_Status((uint32_t)pal_HDCP_status, (uint32_t)major_ver, (uint32_t)minor_ver);
    }
}
#endif

#ifdef ENABLE_HTTP_PLAYER
static HTTP_PLAYER_HDCP_STATE convertHDCPStatusToPlayer(HDI_HDCP_STATUS hdcp_status)
{
    HTTP_PLAYER_HDCP_STATE player_HDCP_status = PLAYER_HDCP_STATE_UNDEFINED;

    switch(hdcp_status)
    {
        case HDI_HDCP_OK:
             player_HDCP_status = PLAYER_HDCP_STATE_ENGAGED;
        break;
        case HDI_HDCP_RX_NO_HDCP_SUPPORT:
            player_HDCP_status = PLAYER_HDCP_STATE_NOT_SUPPORTED;
        break;
        case HDI_HDCP_AUTHENTICATE_ERROR:
        case HDI_HDCP_RX_BKSV_ERROR:
        case HDI_HDCP_TX_AKSV_ERROR:
        case HDI_HDCP_RX_BKSV_REVOKED:
        case HDI_HDCP_REPEATER_AUTHENTICATE_ERROR:
        case HDI_HDCP_NO_AUTHENTICATED_LINK:
        case HDI_HDCP_LINK_FAILURE:
        case HDI_HDCP_RX_DEVICES_EXCEEDED:
        case HDI_HDCP_REPEATER_DEPTH_EXCEEDED:
        case HDI_HDCP_NOT_ENOUGH_MEM:
        case HDI_HDCP_REPEATER_FIFO_NOT_READY:
            player_HDCP_status = PLAYER_HDCP_STATE_NOT_ENGAGED;
        break;
    }
    return player_HDCP_status;
}

static void sendPlayerHDCPStatus(HDI_HDCP_STATUS hdcp_status, HDISHIM_HDCP_VER hdcp_version, BOOLEAN hdcp_enable, BOOLEAN analog_output)
{
    ULONG major_ver = 0;
    ULONG minor_ver = 0;
    HTTP_PLAYER_HDCP_STATE player_HDCP_status = PLAYER_HDCP_STATE_NO_DIGITAL_OUTPUT;

    HDTV_DBG((MW_LOG_DEBUG, "sendPlayerHDCPStatus",
                         "Entry: hdi hdcp status : %d, hdcp_version = %d, hdcp_enable = %d, analog_output = %d ",
                         hdcp_status, hdcp_version, hdcp_enable, analog_output));

    if(analog_output == TRUE)
    {
        HDTV_DBG((MW_LOG_DEBUG, "sendPlayerHDCPStatus",
                         "hdcp status:%d major:%d minor:%d ",
                         PLAYER_HDCP_STATE_NO_DIGITAL_OUTPUT, major_ver, minor_ver));
        Player_Notify_HDCP_Status(PLAYER_HDCP_STATE_NO_DIGITAL_OUTPUT, (uint32_t)major_ver, (uint32_t)minor_ver);
    }
    else
    {
        player_HDCP_status = convertHDCPStatusToPlayer(hdcp_status);
        convertHDCPVersion(hdcp_version, &major_ver, &minor_ver);

        HDTV_DBG((MW_LOG_DEBUG, "sendPlayerHDCPStatus",
                     "hdcp status:%d major:%d minor:%d ",
                     player_HDCP_status, major_ver, minor_ver));
        Player_Notify_HDCP_Status(player_HDCP_status, (uint32_t)major_ver, (uint32_t)minor_ver);
    }
}
#endif /* ENABLE_HTTP_PLAYER */


#if (defined(ENABLE_SUPPORT_CDM_v15) && defined(ENABLE_DRM_SUPPORT))

static ULONG convertHDCPStatusToDRM(HDI_HDCP_STATUS hdcp_status)
{
    ULONG drm_HDCP_status;

    switch(hdcp_status)
    {
        case HDI_HDCP_OK:
             drm_HDCP_status = VGC_DRM_HDCP_STATE_ENGAGED;
        break;
        default:
            drm_HDCP_status = VGC_DRM_HDCP_STATE_NOT_ENGAGED;
        break;
    }
    return drm_HDCP_status;
}

static void sendDRMHDCPStatus(HDI_HDCP_STATUS hdcp_status, HDISHIM_HDCP_VER hdcp_version, BOOLEAN hdcp_enable, BOOLEAN analog_output)
{
    ULONG major_ver = 0;
    ULONG minor_ver = 0;
    ULONG drm_HDCP_status;
    DRM_HDCP_INFO drm_hdcp_info = {0};

    drm_HDCP_status = convertHDCPStatusToDRM(hdcp_status);
    convertHDCPVersion(hdcp_version, &major_ver, &minor_ver);

    HDTV_DBG((MW_LOG_DEBUG, "sendDRMHDCPStatus",
                 "hdcp status:%d major:%d minor:%d ",
                 drm_HDCP_status, major_ver, minor_ver));

    drm_hdcp_info.connection_status = drm_HDCP_status;
    drm_hdcp_info.major = major_ver;
    drm_hdcp_info.minor = minor_ver;
    VGDRM_Hardening_WV_SetHDCPStatus(&drm_hdcp_info);
}
#endif

/*******************************************************************************
 *
 *  Function Name : ConvertHDCPStateToStatus
 *  Description   : Converts a supplied HDCP state (from the HDCP authentication
 *                  state machine in the drivers) to a HDCP status for use within
 *                  Core / HD-API.
 *
 *  Parameters    : hdcp_state [in] - input HDCP state
 *                  hdcp_status [out] - output HDCP status
 *
 *  Returns       : OK / ILLEGAL_PARAMETER / ERROR
 *
 ******************************************************************************/
static STATUS ConvertHDCPStateToStatus(HDCP_STATE_EX hdcp_state, HDISHIM_HDCP_VER hdcp_ver,
                                                HDCP_STATUS *hdcp_status)
{
    STATUS status = OK;

    if (hdcp_status != NULL)
    {
        if (hdcp_ver == HDISHIM_HDCP_VER_1_X)
        {
            switch (hdcp_state.hdcp_1_x_state)
        {
            case HDCP_H0_NO_RX_ATTACHED:
            case HDCP_H1_READ_EDID:
                /* Strictly it's too early to tell anything about the
                   content protection here as the hardware is still
                   waiting to do find out anything about the TV */

            case HDCP_H2_XMIT_DVI:
            case HDCP_H3_XMIT_HDMI:
            case HDCP_A0_WT_4_ACTIVE_RX:
                *hdcp_status = HDCP_RX_NO_HDCP_SUPPORT;
                break;

            case HDCP_A1_EXCHANGE_KSV:
            case HDCP_A2_COMPUTATIONS:
            case HDCP_A3_VALIDATE_RECEIVER:
            case HDCP_A5_LINK_INTEGRITY_CHECK:
            case HDCP_A6_TEST_FOR_REPEATER:
            case HDCP_A8_WAIT_FOR_READY:
            case HDCP_A9_READ_KSV_LIST:
                *hdcp_status = HDCP_AUTHENTICATION_IN_PROGRESS;
                break;

            case HDCP_A4_AUTHENTICATED:
                *hdcp_status = HDCP_OK;
                break;

            default:
                status = ERROR;
                break;
        }
    }
        else if (hdcp_ver == HDISHIM_HDCP_VER_2_2)
        {
            switch (hdcp_state.hdcp_2_2_state)
            {
                case SHIM_HDCP_H0_NO_RX_ATTACHED:
                    *hdcp_status = HDCP_NO_RX_ATTACHED;
                    break;

                case SHIM_HDCP_H1_TX_LOW_VALUE_CONTENT:
                    *hdcp_status = HDCP_TX_LOW_VALUE_CONTENT;
                    break;

                case SHIM_HDCP_A0_KNOWN_HDCP_CAP_RX:
                    *hdcp_status = HDCP_KNOWN_HDCP_CAP_RX;
                    break;

                case SHIM_HDCP_A1_EXCHANGE_Km:
                    *hdcp_status = HDCP_EXCHANGE_KM;
                    break;

                case SHIM_HDCP_A2_LOCALITY_CHECK:
                    *hdcp_status = HDCP_LOCALITY_CHECK;
                    break;

                case SHIM_HDCP_A3_EXCHANGE_Ks:
                    *hdcp_status = HDCP_EXCHANGE_KS;
                    break;

                case SHIM_HDCP_A4_TEST_FOR_REPEATER:
                    *hdcp_status = HDCP_TEST_FOR_REPEATER;
                    break;

                case SHIM_HDCP_A5_AUTHENTICATED:
                    *hdcp_status = HDCP_OK; /*Previously HDCP_AUTHENTICATED. */
                    /*Since HDCP_AUTHENTICATED is an non zero value, EPG is treating it as an error. So changed value as like HDCP 1.x success case */
                    break;

                case SHIM_HDCP_A6_WAIT_FOR_RX_ID_LIST:
                    *hdcp_status = HDCP_WAIT_FOR_RX_ID_LIST;
                    break;

                case SHIM_HDCP_A7_VERIFY_RX_ID_LIST:
                    *hdcp_status = HDCP_VERIFY_RX_ID_LIST;
                    break;

                case SHIM_HDCP_A8_SEND_RX_ID_LIST_ACK:
                    *hdcp_status = HDCP_SEND_RX_ID_LIST_ACK;
                    break;

                case SHIM_HDCP_A9_CSM:
                    *hdcp_status = HDCP_CSM;
                    break;
            }
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : ConvertHDIHDCPStatusToHDCPStatus
 *  Description   : Converts a supplied HDI_HDCP_STATUS to a HDCP_STATUS for use within
 *                  Core / HD-API.
 *
 *  Parameters    : hdcp_state [in] - input HDCP state
 *                  hdcp_status [out] - output HDCP status
 *
 *  Returns       : OK / ILLEGAL_PARAMETER / ERROR
 *
 ******************************************************************************/
static STATUS ConvertHDIHDCPStatusToHDCPStatus(HDI_HDCP_STATUS hdcp_state,
                                                HDCP_STATUS *hdcp_status)
{
    STATUS status = OK;

    if (hdcp_status != NULL)
    {
        switch (hdcp_state)
        {
            case HDI_HDCP_AUTHENTICATE_ERROR:
                *hdcp_status = HDCP_AUTHENTICATE_ERROR;
            break;

            case HDI_HDCP_OK:
                *hdcp_status = HDCP_OK;
            break;

            case HDI_HDCP_RX_NO_HDCP_SUPPORT:
                *hdcp_status = HDCP_RX_NO_HDCP_SUPPORT;
            break;

            case HDI_HDCP_RX_BKSV_ERROR:
                *hdcp_status = HDCP_RX_BKSV_ERROR;
            break;

            case HDI_HDCP_RX_BKSV_REVOKED:
                *hdcp_status = HDCP_RX_BKSV_REVOKED;
            break;

            case HDI_HDCP_TX_AKSV_ERROR:
                *hdcp_status = HDCP_TX_AKSV_ERROR;
            break;

            case HDI_HDCP_REPEATER_AUTHENTICATE_ERROR:
                *hdcp_status = HDCP_REPEATER_AUTHENTICATE_ERROR;
            break;

            case HDI_HDCP_LINK_FAILURE:
                *hdcp_status = HDCP_LINK_FAILURE;
            break;

            case HDI_HDCP_RX_DEVICES_EXCEEDED:
                *hdcp_status = HDCP_RX_DEVICES_EXCEEDED;
            break;

            case HDI_HDCP_REPEATER_DEPTH_EXCEEDED:
                *hdcp_status = HDCP_REPEATER_DEPTH_EXCEEDED;
            break;

            case HDI_HDCP_NOT_ENOUGH_MEM:
                *hdcp_status = HDCP_NOT_ENOUGH_MEM;
            break;

            case HDI_HDCP_NO_AUTHENTICATED_LINK:
                *hdcp_status = HDCP_NO_AUTHENTICATED_LINK;
            break;

            case HDI_HDCP_REPEATER_FIFO_NOT_READY:
                *hdcp_status = HDCP_REPEATER_FIFO_NOT_READY;
            break;

            default:
                status = ERROR;
            break;
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    return status;
}

#ifdef ENABLE_TEVEL_SENSOR
/****************************************************************************
 *
 *  Function Name   : CoreSendHDCPStatus
 *  Description     : Posts the HDCP status to the MW Client. Called from Shim
 *
 *  Parameters      : [in] : HDI_HDCP_STATUS hdi_hdcp_status : HDCP status
 *  Changes         : none
 *  Returns         : none
 *
 ******************************************************************************/
void CoreSendHDCPStatus(HDI_HDCP_STATUS hdi_hdcp_status)
{
    MW_CLIENT_PL_HDCP_STATUS pl_hdcp_status;

    ConvertHDIHDCPStatusToHDCPStatus(hdi_hdcp_status,&pl_hdcp_status.hdcp_status);

    /*Post hdcp status to mw client*/
    (void)OSQEasyPost(&pl_hdcp_status, sizeof(pl_hdcp_status), MW_CLIENT_EV_QUEUE, OSGetTaskID(), MW_CLIENT_TASK, MW_CLIENT_EV_HDCP_STATUS);

    AP_MWC_DBG((MW_LOG_DEBUG,INS_FILE_LINE, "For Func3", "posted event=0x%X to MWC Data3=%d \n",MW_CLIENT_EV_HDCP_STATUS,pl_hdcp_status.hdcp_status));
}
#endif /* ENABLE_TEVEL_SENSOR */

#ifdef ENABLE_SECURE_DATA
/****************************************************************************
 *
 *  Function Name   : CoreSendEDIDStatus
 *  Description     : Posts the EDID status to the MW Client. Called from Shim
 *                    in case of failure in EDID data acquisition.
 *
 *  Parameters      : [in] : USHORT edid_status : EDID status
 *  Changes         : none
 *  Returns         : none
 *
 ******************************************************************************/
void CoreSendEDIDStatus(USHORT edid_status)
{
    MW_CLIENT_PL_EDID_STATUS pl_edid_status;

    if (edid_status != OK)
    {
        /*Post no edid status to mw client*/
        pl_edid_status.edid_status = EDID_STATUS_NO_EDID;
        (void)OSQEasyPost(&pl_edid_status, sizeof(pl_edid_status), MW_CLIENT_EV_QUEUE, OSGetTaskID(), MW_CLIENT_TASK, MW_CLIENT_EV_EDID_STATUS);

        AP_MWC_DBG((MW_LOG_DEBUG,INS_FILE_LINE, "For Func2", "Posted event=0x%X to MWC Data2=%d \n",MW_CLIENT_EV_EDID_STATUS,pl_edid_status.edid_status));
    }
}
#endif /* ENABLE_SECURE_DATA */

static BOOLEAN IsFilmModeSet(AV_PORT port)
{
    BOOLEAN film_mode = FALSE;
#ifdef FILM_MODE_PASSTHROUGH_SUPPORT
    film_mode = ((DR_1920X1080P == f_av_port_info[port].requested_video_mode.resolution) &&
            (RF_24HZ == f_av_port_info[port].requested_video_mode.refresh_rate));
#endif
    return film_mode;
}

#ifdef FILM_MODE_PASSTHROUGH_SUPPORT
static STATUS CalculateResolutionInfoFromSource(DEVICE_NO decoder, VIDEO_MODE *mode)
{
    STATUS status = ERROR;

    if ((status = GetSourceVideoMode(decoder, mode)) == OK)
    {
        if ((DR_1920X1080P == mode->resolution) &&
            ((RF_23_976HZ == mode->refresh_rate) || (RF_24HZ == mode->refresh_rate)))
        {
            /* Passthrough */
            mode->resolution   = DR_PASS_THROUGH;
            mode->refresh_rate = RF_PASS_THROUGH;
        }
        else
        {
            /* If input is not Film mode, set out put to 1080i50Hz | 1080i60Hz */
            mode->resolution   = DR_1920X1080I;
            mode->refresh_rate = ConvertTo1080iSupportedRefreshRate(mode->refresh_rate);
        }
    }

    return status;
}

static REFRESH_RATE ConvertTo1080iSupportedRefreshRate(REFRESH_RATE refresh_rate)
{
    REFRESH_RATE filed_rate = RF_PASS_THROUGH;

    if (RF_PASS_THROUGH < refresh_rate && RF_23_976HZ >= refresh_rate)
    {
        switch(refresh_rate)
        {
            case RF_25HZ:
            case RF_50HZ:
                filed_rate = RF_50HZ;
                break;
            case RF_30HZ:
            case RF_60HZ:
            case RF_29_97HZ:
            case RF_59_94HZ:
                filed_rate = RF_60HZ;
                break;
            default:
                break;
        }
    }
    return filed_rate;
}
#endif /* FILM_MODE_PASSTHROUGH_SUPPORT */
/*=============================================================================*/
/*                                                                             */
/* HELPER FUNCTIONS (non-static)                                               */
/*                                                                             */
/*=============================================================================*/

/*******************************************************************************
 *
 *  Function Name : GetDisplayResolutionDef
 *  Description   : Returns a definition structure for the suppled DISPLAY_RESOLUTION
 *
 *  Parameters    : display resolution [in] - Display Resolution to convert
 *                  display_resolution_def [out] - Output definition
 *
 *  Returns       : OK / ILLEGAL_PARAMETER / ERROR
 *
 ******************************************************************************/
STATUS GetDisplayResolutionDef(DISPLAY_RESOLUTION      display_res,
                                      DISPLAY_RESOLUTION_DEF *display_res_def)
{
    STATUS status = OK;

    if (display_res_def != NULL)
    {
        if (display_res > DR_PASS_THROUGH &&
            display_res < MAX_DISPLAY_RESOLUTIONS)
        {
            /* Assign H/V/I info to the return parameter */
            display_res_def->horizontal = f_disp_res_def[display_res].horizontal;
            display_res_def->vertical = f_disp_res_def[display_res].vertical;
            display_res_def->interlaced = f_disp_res_def[display_res].interlaced;
        }
        else
        {
            status = ERROR;
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : GetRefreshRateDef
 *  Description   : Returns a definition structure for the suppled REFRESH_RATE
 *
 *  Parameters    : refresh_rate [in] - Refresh rate to convert
 *                  refresh_def [out] - Converted refresh rate
 *
 *  Returns       : OK / ILLEGAL_PARAMETER / ERROR
 *
 ******************************************************************************/
static STATUS GetRefreshRateDef(REFRESH_RATE refresh_rate, REFRESH_RATE_DEF *refresh_def)
{
    STATUS status = OK;

    if (refresh_def != NULL)
    {
        switch (refresh_rate)
        {
        case RF_25HZ:
            refresh_def->refresh_rate_x_100 = 2500;
            break;
        case RF_50HZ:
            refresh_def->refresh_rate_x_100 = 5000;
            break;
        case RF_30HZ:
            refresh_def->refresh_rate_x_100 = 3000;
            break;
        case RF_60HZ:
            refresh_def->refresh_rate_x_100 = 6000;
            break;
        case RF_29_97HZ:
            refresh_def->refresh_rate_x_100 = 2997;
            break;
        case RF_59_94HZ:
            refresh_def->refresh_rate_x_100 = 5994;
            break;
        case RF_24HZ:
            refresh_def->refresh_rate_x_100 = 2400;
            break;
        case RF_23_976HZ:
            refresh_def->refresh_rate_x_100 = 2398;
            break;
        case RF_PASS_THROUGH:
            refresh_def->refresh_rate_x_100 = RF_PASS_THRU;
            break;
        default:
            status = ERROR;
            break;
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    return status;

}

/*******************************************************************************
 *
 *  Function Name : ConvertResolutionToCAresolution
 *  Description   : Convert from Core's DISPLAY_RESOLUTION to CASM's
 *                  CA_DISPLAY_RESOLUTION
 *
 *  Parameters    : resolution - Core's resolution type
 *  Changes       :
 *  Returns       : CASM's resolution type
 *
 ******************************************************************************/
static CA_DISPLAY_RESOLUTION ConvertResolutionToCAresolution(DISPLAY_RESOLUTION resolution)
{
    CA_DISPLAY_RESOLUTION casm_display_resolution;

    switch (resolution)
    {
        case DR_720X480P:
            casm_display_resolution = CA_RESOLUTION_480p;
            break;

        case DR_720X576P:
            casm_display_resolution = CA_RESOLUTION_576p;
            break;

        case DR_720X576I:
            casm_display_resolution = CA_RESOLUTION_576i;
            break;

        case DR_1280X720P:
            casm_display_resolution = CA_RESOLUTION_720p;
            break;

        case DR_1920X1080I:
            casm_display_resolution = CA_RESOLUTION_1080i;
            break;

        case DR_720X480I:
        default:
            casm_display_resolution = CA_RESOLUTION_480i;
            break;
    }

    return casm_display_resolution;
}

/*******************************************************************************
 *
 *  Function Name : GetPortText
 *  Description   : Returns a text description of the port
 *
 *  Parameters    : temp [in] - buffer and return value for text
 *                  port [in/out] - port to display
 *
 *  Changes       : supplied temp buffer
 *  Returns       : pointer to supplied buffer, filled with text description
 *
 ******************************************************************************/

#ifdef HDTV_DEBUG
char *GetPortText(char *temp, AV_OUTPUT_PORT port)
{
    static char* port_text[6] = {"DVI", "HDMI", "RGBHV", "YPrPb", "SD"};

    /* Set the string to zero length */
    temp[0] = '\0';

    if (port > SD_AV_PORT)
    {
        strcpy(temp, "[UNKNOWN PORT]");
    }
    else
    {
        sprintf(temp, "%s", port_text[port]);
    }

    return temp;
}

/*******************************************************************************
 *
 *  Function Name : GetResolutionText
 *  Description   : Returns a text description of resolution
 *
 *  Parameters    : temp [in] - buffer and return value for text
 *                  resolution [in/out] - resolution to display
 *
 *  Changes       : supplied temp buffer
 *  Returns       : pointer to supplied buffer, filled with text description
 *
 ******************************************************************************/

char *GetResolutionText(char *temp, DISPLAY_RESOLUTION resolution)
{
    DISPLAY_RESOLUTION_DEF res;

    /* Set the string to zero length */
    temp[0] = '\0';

    if (GetDisplayResolutionDef(resolution, &res) != OK)
    {
        strcpy(temp, "[UNKNOWN RESOLUTION]");
    }
    else
    {
        sprintf(temp, "Res=%dx%d%c",
                      res.horizontal, res.vertical, res.interlaced ? 'i' : 'p');
    }

    return temp;
}

/*******************************************************************************
 *
 *  Function Name : GetVideoModeText
 *  Description   : Returns a text description of resolution/refresh rate
 *
 *  Parameters    : temp [in] - buffer and return value for text
 *                  video_mode [in/out] - mode to display
 *
 *  Changes       : supplied temp buffer
 *  Returns       : pointer to supplied buffer, filled with text description
 *
 ******************************************************************************/
char *GetVideoModeText(char *temp, VIDEO_MODE mode)
{
    DISPLAY_RESOLUTION_DEF res;
    REFRESH_RATE_DEF ref;

    /* Set the string to zero length */
    temp[0] = '\0';

    if (mode.resolution == DR_PASS_THROUGH)
    {
        strcpy(temp, "[RESOLUTION PASS THROUGH] "); /*lint !e534 */
    }

    else if (GetDisplayResolutionDef(mode.resolution, &res) != OK)
    {
        strcpy(temp, "[UNKNOWN RESOLUTION] "); /*lint !e534 */
    }
    else
    {
        sprintf(temp, "Res=%dx%d%c ",
                      res.horizontal, res.vertical, res.interlaced ? 'i' : 'p');
    }

    if (GetRefreshRateDef(mode.refresh_rate, &ref) != OK)
    {
        strcat(temp, "[UNKNOWN REFRESH RATE]"); /*lint !e534 */
    }
    else if (ref.refresh_rate_x_100 == RF_PASS_THRU)
    {
        strcat(temp, "[RF PASS THROUGH]");
    }
    else
    {
        sprintf((char *)f_txt_buff, "Ref=%.3fHz",
                (float)ref.refresh_rate_x_100 / 100.0);

        strcat(temp, (const char *)f_txt_buff);
    }

    return temp;
}
#endif


/*******************************************************************************
 *
 *  Function Name : HDTVInitialise
 *
 *  Description   : Performs initialision of HDTV structures
 *
 *  Parameters    : None
 *
 *  Returns       : Nothing
 *
 ******************************************************************************/
void HDTVInitialise(void)
{
    UBYTE                    port;
    DISPLAY_RESOLUTION       display_resolution;
    DISPLAY_RESOLUTION_DEF   display_res_def;
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder = GetDefaultContextDecoder();

    /* get the start-up resolution from the BSL */
    if (HDTVGetFdcaResolution(&display_resolution) != OK)
    {
        /* Couldn't get resolution so use default */
        display_resolution = DEFAULT_RESOLUTION;
    }

     /* determine scan mode */
    if (GetDisplayResolutionDef(display_resolution, &display_res_def) != OK)
    {
        /* couldn't get scan mode so use defaults */
        display_resolution = DEFAULT_RESOLUTION;

    }
    /* set resolution for each port except SD port */
    for(port = 0 ; port < MAX_AV_PORTS; port++)
    {
        if(((1<< port) != SD_PORT_BIT) &&
            (f_av_decoder_info[decoder].decoder_outputs & (1 << port)))
        {
            f_av_port_info[port].current_video_mode.resolution = display_resolution;
            f_av_port_info[port].current_video_mode.refresh_rate = RF_50HZ;

        } /* end if port supported */

    } /* end of each port */
#ifdef ENABLE_HDR_SUPPORT
    HDISHIM_GetStbHDRCaps(&f_stb_hdr_caps);
#endif /* ENABLE_HDR_SUPPORT */
}


/*******************************************************************************
 *
 *  Function Name : HDTVGetFdcaResolution
 *  Description   : Gets the actual resolution set in NVRAM
 *
 *  Parameters    : display_resolution [out] - the current video mode applied
 *
 *  Returns       : OK / NOT_OK
 *
 ******************************************************************************/
STATUS HDTVGetFdcaResolution(DISPLAY_RESOLUTION *display_resolution)
{
    BOOLEAN         interlaced;
    USHORT          i;
    STATUS          status = OK;
    FDCA_RESOLUTION fdca_resolution;

    /* Set the default display reswolution */
    *display_resolution = DEFAULT_RESOLUTION;

    if(GetFdcaResolution(&fdca_resolution) == OK)
    {
        /* Convert the FDCA resolution into Dispaly resolution value */
        for (i = 0; i < (UBYTE)MAX_DISPLAY_RESOLUTIONS; i++)
        {
            interlaced = (fdca_resolution.scan_mode == PROGRESSIVE) ? FALSE : TRUE;
            if ((f_disp_res_def[i].horizontal == fdca_resolution.horz_resolution) &&
                (f_disp_res_def[i].vertical == fdca_resolution.vert_resolution) &&
                (f_disp_res_def[i].interlaced == interlaced) )
            {
                /* We have found the resolution parameters - get the resolution enum now (i) */
                *display_resolution = (DISPLAY_RESOLUTION)i;
                break;
            }
        }

    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VGDRM_HARDENING_WV_AnalogRestrictionNotify
 *  Description   : Callback from DRMA, for WV-CDM15+ projects. This CB is to be
 *                  used for disabling analog videeo out, or CGMS handling.
 *  Parameters    : restriction [in] - The  analog output restriction that the device must apply.
 *                                      See \ref VGC_DRM_ANALOG_OUTPUT_RESTRICTION_TYPES
 *                  value [in] - An integer value associated with the restriction.
 *                              The CGMS-A value that needs to be applied when the restriction is
 *                                  \ref VGC_DRM_ANALOG_RESTRICTION_APPLY_CGMSA
 *  Returns       : None
 *
 ******************************************************************************/
void VGDRM_HARDENING_WV_AnalogRestrictionNotify (uint32_t restriction, uint32_t restriction_value)
{
    //TODO: Handle controlling of CGMS / Disabling Port
}

/* BEGIN_IRIS_LIVE_FIX_RESCHANGE */
/* PURPOSE: Reselect Audio only on HDMI hotplug not resolution change */
#if defined(FEATURE_DAI_SDK) || defined (IRIS_LIVE_FIX)
/*******************************************************************************
 *
 *  Function Name : HDTVUpdateHDMIHotplugStatus
 *  Description   : Update HDMI Hotplug status
 *
 *  Parameters    : hotplug_status [in] - TRUE/FALSE
 *
 *  Returns       : None
 *
 ******************************************************************************/
void HDTVUpdateHDMIHotplugStatus(BOOLEAN hotplug_status)
{
#if defined(TRUST_EDID_BLOCK_SUPPORT)

    /* For EDID supported platforms, audio selection should happen
     * only when hotplug is detected and it should not happen during
     * resolution change which is controlled with this flag.
     *
     * This will set to TRUE when HDMI hotplug is detected and
     * resetted to FALSE as soon as EDID is requested from HDTVEnablePort.
     * Set/reset is updated from the appengine (HDMI_EventHandler)
     */

    f_hdmi_hotplug_detected = hotplug_status;
#endif
}
#endif
/* END_IRIS_LIVE_FIX_RESCHANGE */

/*******************************************************************************
 *
 *  Function Name : HDTVEnablePort
 *  Description   : Enables/Disables a port
 *
 *  Parameters    : port [in] - port to enable / disable
 *                  enable [ib] - new state of the port (TRUE = enabled)
 *
 *  Returns       : OK / ERROR
 *
 ******************************************************************************/
STATUS HDTVEnablePort(AV_PORT port, BOOLEAN enable)
{
    PL_CONTENT_PROTECTION_STATUS payload_out;
    SVM_PL_ANALOG_COPY_PROTECTION mv_payload;
    HDI_STATUS hdi_status;
    STATUS status = OK;
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder = GetDefaultContextDecoder();
    BOOLEAN cci_hdcp_enable = FALSE;
#ifdef ENABLE_HDCP2_2
    XCONNECTION  xconn = XCONNECTION_INVALID;
    CORE_CONNECTION *pcc = NULL;
    CONTEXT *pContext = NULL;
#endif /*ENABLE_HDCP2_2*/
    BOOLEAN analog_port_enabled = FALSE;

    /* reset the values */
    if (port == HDMI)
    {
        hdcp_timer_try_to_authenticate_only = (UBYTE)FALSE;
        f_hdcp_attempts = 0;
        f_hdcp_failed = FALSE;
    }

    /* are we changing state ? */
    /* if we're disabling the HDMI port then we need to disable HDCP as well */
    if ((enable == FALSE) && (port == HDMI))
    {
        /* reset the hdcp status variables when we disable hdcp */
        f_av_port_info[HDMI].hdcp_enabled = FALSE;
        f_av_port_info[HDMI].hdcp_support = FALSE;
        f_av_port_info[HDMI].hdcp_status = HDI_HDCP_AUTHENTICATE_ERROR;
        f_av_port_info[HDMI].hdcp_version = HDISHIM_HDCP_NOT_SUPPORTED;
        hdi_status = HDIDisableHDCPXt(decoder, port);

        HDTV_DBG((MW_LOG_NOTICE, "HDTVEnablePort",
                    "HDIDisableHDCPXt(decoder=%d, port=%d) return status %d",
                    decoder, port, hdi_status));

        /* HDCP is disabled so switch off the image constrain */
        HDTVConstrainHDImage(decoder,port,FALSE);
        /*CQ 971485 - constrain not done on YPrPB */

        payload_out.port = HDMI_AV_PORT;
        payload_out.status = HDCP_DISABLED;

        f_hdmi_hdcp_status = HDCP_DISABLED;

        /* Post hdcp disabled message to Application */
        OSQEasyPost(&payload_out,
                    sizeof(PL_CONTENT_PROTECTION_STATUS),
                    APP_EV_QUEUE,
                    OSGetTaskID(),
                    APP_TASK,
                    EV_HDCP_STATUS);
    }

    /* Reserve the port (which enables it) */
    hdi_status = HDIReserveHDPortXt(decoder, port, enable);

    HDTV_DBG((MW_LOG_ERROR, "HDTVEnablePort",
                "HDIReserveHDPortXt(decoder %d Port=%d, Enable=%d) return status %d",
                decoder, port, enable, hdi_status));

    if (hdi_status == OK)
    {
        /* CQ1286822: Updating the enabling of the port before going to hot plug event functionality.
         * The flow to get resolution for output params in case of applying DF requires that the port is enabled.
         * Only then, the output params are calculated correctly and set to drivers. */
        /* The call succeeded - set the flag in the port info structure */
        f_av_port_info[port].enabled = enable;

        /* As part of aspect ratio refactoring, HDMI-DVI hot plug event is handled here
         * i.e. where the port is getting reserved  */
#ifndef AR_BACKWARD_COMPATIBILITY
        if(TRUE == enable)
        {
            if((HDMI == port) || (DVI == port))
            {
                SVMAR_Handle_HDMI_DVIHotPlugEvent(port);
            }
        }
#endif
        if (port == HDMI)
        {
            /* cancel the HDCP timer */
            HDTVCancelTimer(&f_hdcp_timer_id);

#ifdef ENABLE_HDR_SUPPORT
            /*
             * Reset the Display Device HDR Capabilities.
             * In case of port enable = TRUE,
             * Display Device HDR capabilities will be fetched after EEDID acquisition.
             */
            f_display_device_hdr_caps = HDTV_DISPLAY_HDR_TYPE_NONE;
#endif /* ENABLE_HDR_SUPPORT */

            if (enable == TRUE)
            {
                f_hdcp_attempts = 0;

                cci_hdcp_enable = GetHDCPEnableData();

                /* if cci hdcp is eanbled then call call enable hdcp and start the timer */
                if ( cci_hdcp_enable == TRUE )
                {
#ifdef ENABLE_HDCP2_2
                    CONTEXT_GetDefaultContext(&pContext);
                    if (pContext != NULL)
                    {
                        xconn = CONTEXT_GetXconnection(pContext->context_id);
                        if (xconn != XCONNECTION_INVALID)
                        {
                            if (XCGetCoreConnection(xconn, &pcc) == OK)
                            {
                                SetHDCPProtocol(pcc);
                            }
                        }
                    }
#endif
                    HDTVSetTimer(HDCP_TIMEOUT, SVM_EV_HDTV_HDCP_TIMER, &f_hdcp_timer_id);
                    hdi_status = HDIEnableHDCPXt(decoder, port);

                    HDTV_DBG((MW_LOG_NOTICE, "HDTVEnablePort",
                                "HDIEnableHDCPXt decoder %d port %d return status %d, timer started.",
                                decoder, port, hdi_status));
                }

/* BEGIN_IRIS_LIVE_FIX_RESCHANGE */
/* PURPOSE: Reselect Audio only on HDMI hotplug not resolution change */
#if defined(FEATURE_DAI_SDK) || defined (IRIS_LIVE_FIX)
#if defined(TRUST_EDID_BLOCK_SUPPORT)
                /* Audio selection is expected to happen only during the HDMI hotplug case.
                * It is not expected to happen during the user resolution change.
                * Setting the flag f_is_audio_selection_required based on HDMI hotplug status.
                */
                if( f_hdmi_hotplug_detected == TRUE )
                {
                    f_is_audio_selection_required = TRUE;
                }
#endif
#endif
/* END_IRIS_LIVE_FIX_RESCHANGE */

                /* now that the port is reserved, we can acquire EEDID. */
                (void)AcquireEEDIDBlocks(f_av_decoder_info[decoder].decoder_id, port);

#if (defined(ENABLE_SUPPORT_CDM_v15) && defined(ENABLE_DRM_SUPPORT))
                VIEWING_DEVICE_CAPS device_caps = {0};
                HDISHIM_PL_HDCP_CAPABILITY hdcp_caps = {0};

                HDISHIM_GetStbHDCPCaps(&hdcp_caps);
                device_caps.device_type = E_DEVICE_HDCP;
                device_caps.device.hdcp_caps.is_supported = hdcp_caps.is_hdcp_supported;
                device_caps.device.hdcp_caps.is_srm_supported = hdcp_caps.is_srm_supported;
                device_caps.device.hdcp_caps.major = hdcp_caps.hdcp_major_ver;
                device_caps.device.hdcp_caps.minor = hdcp_caps.hdcp_minor_ver;
                VGDRM_Hardening_WV_SetViewingDeviceCaps(&device_caps);
#endif
            }
        }
        else if (port == YPrPb)
        {
            /* handling copy protection based on port YPrPb, RGB in future */
            mv_payload.decoder = f_av_decoder_info[decoder].decoder_id;
            mv_payload.mv_operation = HANDLE_PORT_STATUS;
            mv_payload.port = port;
            mv_payload.resolution = (DISPLAY_RESOLUTION)0;
            mv_payload.port_enable = enable;

            status = OSQEasyPost(&mv_payload,
                                    sizeof(SVM_PL_ANALOG_COPY_PROTECTION),
                                    SVM_EV_QUEUE,
                                    SVM_TASK,
                                    SVM_TASK,
                                    SVM_EV_APPLY_ANALOG_COPY_PROTECTION );

            MACROVISION_DEBUG ((CORE_SEVERITY_NONE, INS_FILE_LINE,"HDTVEnablePort", "MV_DBG - HDTVEnablePort,SVM_EV_APPLY_ANALOG_COPY_PROTECTION,status:%d",status));

#if (defined(ENABLE_SUPPORT_CDM_v15) && defined(ENABLE_DRM_SUPPORT))
            VIEWING_DEVICE_CAPS device_caps = {0};
            device_caps.device_type = E_DEVICE_ANALOG;
            device_caps.device.analog_caps.is_supported = TRUE;
            device_caps.device.analog_caps.is_disable_supported = TRUE;
            device_caps.device.analog_caps.is_cgms_supported = FALSE;
            device_caps.device.analog_caps.restrictionCB = VGDRM_HARDENING_WV_AnalogRestrictionNotify;
            VGDRM_Hardening_WV_SetViewingDeviceCaps(&device_caps);
#endif
        }
    }
    else
    {
        /* Error reserving/unreserving port - set the return status to ERROR */
        status = ERROR;
    }

#if (defined(ENABLE_SUPPORT_CDM_v15) && defined(ENABLE_DRM_SUPPORT))
    /* first check to see if component output is active */
    for (port = RGBHV; port <= SD; port++)
    {
        if (HDTVQryPortAvailable(port))
        {
            if ((HDTVGetPortEnabled(port, &analog_port_enabled) == OK) &&
                (analog_port_enabled == TRUE))
            {
                break;
            }
        }
    }
    if(!analog_port_enabled)
    {
        VIEWING_DEVICE_CAPS a_device_caps = {0};
        a_device_caps.device_type = E_DEVICE_ANALOG;
        a_device_caps.device.analog_caps.is_supported = FALSE;
        a_device_caps.device.analog_caps.is_disable_supported = FALSE;
        a_device_caps.device.analog_caps.is_cgms_supported = FALSE;
        a_device_caps.device.analog_caps.restrictionCB = VGDRM_HARDENING_WV_AnalogRestrictionNotify;
        VGDRM_Hardening_WV_SetViewingDeviceCaps(&a_device_caps);
    }
#endif

    return status;
}

/*******************************************************************************
 *
 *  Function Name : HDTVQryPortAvailable
 *  Description   : Determines if the port is available within the decoder port list
 *
 *  Parameters    : port [in] - port to query if available
 *
 *  Returns       : TRUE if specified port is available
 *
 ******************************************************************************/
BOOLEAN HDTVQryPortAvailable(AV_PORT port)
{
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder=GetDefaultContextDecoder();

    /* Returns TRUE if the port is available within the decoder list and the list is valid */
    BOOLEAN port_available = FALSE;
    {
        /* As of now we have made it for Main decoder, once context store will be in place
           this will be taken care for other decoders as well */
        if (f_av_decoder_info[decoder].valid)
        {
            port_available = (f_av_decoder_info[decoder].decoder_outputs & (1 << port)) ? TRUE : FALSE;
        }
    }
    return port_available;
}


/*******************************************************************************
 *
 *  Function Name : HDTVGetDecoderOutputs
 *  Description   : Returns a copy of the Decoder Information Block
 *
 *  Parameters    : outputs [out] - output bit mask
 *
 *  Returns       : OK / ILLEGAL_PARAMETER
 *
 ******************************************************************************/
 /*CQ:1277469:PIP Enabling multiple decoder based component control*/
STATUS HDTVGetDecoderOutputs(DEVICE_NO decoder, USHORT *outputs)
{
    STATUS status = OK;

    if (outputs != NULL)
    {
        /* Copy the decoder outputs value to the return points */
        *outputs = f_av_decoder_info[decoder].decoder_outputs;
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : HDTVGetPortEnabled
 *  Description   : Returns TRUE if the port is enabled
 *
 *  Parameters    : port_number [in] - the type of the port
 *                  port_enabled [out] - Ptr to BOOLEAN which is TRUE if port is enabled
 *
 *  Returns       : OK / ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS HDTVGetPortEnabled(AV_PORT port_number, BOOLEAN *port_enabled)
{
    STATUS status = OK;

    if ((port_number < (AV_PORT)MAX_AV_PORTS) && (port_enabled != NULL))
    {
        *port_enabled = f_av_port_info[port_number].enabled;
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    return status;

}

/*******************************************************************************
 *
 *  Function Name : HDTVGetPortConnected
 *  Description   : Returns TRUE if the port is connected
 *
 *  Parameters    : port_number [in] - the type of the port
 *                  port_connected [out] - Ptr to BOOLEAN which is TRUE if connected
 *
 *  Returns       : OK / ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS HDTVGetPortConnected(AV_PORT port_number, BOOLEAN *port_connected)
{
    STATUS status = OK;

    if ((port_number < (AV_PORT)MAX_AV_PORTS) && (port_connected != NULL))
    {
        *port_connected = f_av_port_info[port_number].connected;
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : HDTVSetPortEnabledState
 *  Description   : Sets the enabled state from initialisation
 *
 *  Parameters    : port [in] - Port to enable / disable
 *                  enabled [in] - state of port
 *
 *  Returns       : OK / ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS HDTVSetPortEnabled(AV_PORT port, BOOLEAN enabled)
{
    STATUS status = OK;

    if (port < (AV_PORT)MAX_AV_PORTS)
    {
        f_av_port_info[port].enabled = enabled;
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : HDTVSetOutputsForDecoder
 *  Description   : Initiailsation function - sets up the outputs for the specific decoder
 *                  Called from CORESetDecoderOutputXt().  Initialises internal port
 *                  structures as well.
 *
 *  Parameters    : decoder [in]    - the decoder number
 *                  capability [in] - capability bitmask
 *
 ******************************************************************************/
void HDTVSetOutputsForDecoder(DEVICE_NO decoder, DECODER_OUTPUT_CAPABILITY *capability)
{
    UBYTE port = 0;
    PORT_INFO *ptr = NULL;
    /* PortBit variable is moved to here to avoid compilation
       issues in STBS */
    USHORT PortBit = 0;
#ifndef AR_BACKWARD_COMPATIBILITY
        BOOLEAN IsHDVideoOPGroupAvailable = FALSE;
#endif /* AR_BACKWARD_COMPATIBILITY */

    /* Store the decoder information */
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    f_av_decoder_info[decoder].decoder_id = decoder;
    f_av_decoder_info[decoder].decoder_outputs = capability->capability;
    f_av_decoder_info[decoder].valid = TRUE;
    f_hdmi_hdcp_status    = HDCP_DISABLED;

    /* Initialise the port arrays to contain default information where necessary */
    for (port = 0; port < (UBYTE)MAX_AV_PORTS; port++)
    {
        PortBit = (1 << port);

        if ((capability->capability) & PortBit)
        {
#ifndef AR_BACKWARD_COMPATIBILITY

            if((HDMI_PORT_BIT == PortBit) || (YPrPb_PORT_BIT == PortBit) || (DVI_PORT_BIT == PortBit))
            {
                /*CQ 1288043:Context implementation in CORE for Picture in Picture*/
                if((FALSE == IsHDVideoOPGroupAvailable) && (g_available_video_op_groups.num_video_out_groups < MAX_VIDEO_OUT_GROUPS))
                {
                    g_available_video_op_groups.num_video_out_groups++;
                    g_available_video_op_groups.video_out_group[
                        HD_VIDEO_OUTPUT_GROUP_OFFSET].video_out_group_id = HD_VIDEO_OUTPUT_GROUP_ID;
                    g_available_video_op_groups.video_out_group[
                        HD_VIDEO_OUTPUT_GROUP_OFFSET].video_out_group_type = HIGH_DEFINITION;
                    IsHDVideoOPGroupAvailable = TRUE;
                }/* end if */

                g_available_video_op_groups.video_out_group[
                HD_VIDEO_OUTPUT_GROUP_OFFSET].ports_connected |= PortBit;
            }
#endif /*AR_BACKWARD_COMPATIBILITY */

            ptr = &f_av_port_info[port];

            /* Setup the default settings */
            ptr->aspect_ratio = AR16_9;
            ptr->connected = FALSE;
            ptr->current_video_mode.resolution = DR_PASS_THROUGH;
            ptr->current_video_mode.refresh_rate = RF_PASS_THROUGH;
            ptr->display_mode = HORIZ_EXPANSION;
            ptr->hdcp_enabled = FALSE;
            ptr->hdcp_support = FALSE;
            ptr->hdcp_status = HDI_HDCP_AUTHENTICATE_ERROR;
            ptr->hdcp_version = HDISHIM_HDCP_NOT_SUPPORTED;
            ptr->hdcp_link_temporary_problem = FALSE;
            ptr->hdcp_previously_authenticated = FALSE;
            ptr->native_ref = FALSE;
            ptr->native_res = FALSE;
            ptr->requested_video_mode.resolution = DR_PASS_THROUGH;
            ptr->requested_video_mode.refresh_rate = RF_PASS_THROUGH;
            memset(&ptr->res_priorities, sizeof(ptr->res_priorities), DR_PASS_THROUGH);

            /* Available Video Modes */
            ptr->video_modes[0].optimal_mode = FALSE;
            ptr->video_modes[0].video_mode.resolution = DR_640X480P;
            ptr->video_modes[0].video_mode.refresh_rate = RF_PASS_THROUGH;
            ptr->num_video_modes = 1;

            /* Preferred Video Modes */
            ptr->pref_video_modes[0].resolution = DR_640X480P;
            ptr->pref_video_modes[0].refresh_rate = RF_PASS_THROUGH;
            ptr->num_pref_video_modes = 1;

            ptr->EEDID_acquisition_attempted = FALSE;

            /* 1277391 */
            /* In GET project we have one box with only HDMI port.
               In function PreventTapingXt, to prevent the HDI call
               HDIPreventTapingXt in case of SD port, we have added the condition checks
               like whether SD port is available or not and SD port is enabled
               or not before calling HDI interface.(Similarly as we are doing for YPrPb).
               Because of this for SD port we are making the enabled flag
               as TRUE. */
            if(((UBYTE)SD == port) || ((UBYTE)RGBHV == port))
            {
                ptr->enabled = TRUE;
            }
            else
            {
                ptr->enabled = FALSE;
            }
        }
    }
}

#ifdef ENABLE_HDR_SUPPORT
/*******************************************************************************
 *
 *  Function Name : HDTVConfigureHDR
 *  Description   : Configures the HDR signalling based on
 *                  STB/Display device capabilities and video params
 *
 *  Parameters    : dev_no [in] - device no
 *                  video_state [in] - to get video params
 *
 *  Returns       : void
 *
 ******************************************************************************/
void HDTVConfigureHDR(DEVICE_NO dev_no, XCONNECTION xconn)
{
    ULONG hdrSupport = HDMI_HDR_SIGNALLING_NONE;
    HDI_STATUS hdi_status;
    VIDEO_HDR_PARAMS v_hdr_params_p;

    hdi_status = HDISHIM_GetVideoHDRParams(dev_no, &v_hdr_params_p);

    HDTV_DBG((MW_LOG_DEBUG, "HDTVConfigureHDR",
             "xconn %d VUI_transferChar 0x%x SEI_prefTransferChar 0x%x ",
             v_hdr_params_p.xconn, v_hdr_params_p.VUI_transferChar, v_hdr_params_p.SEI_prefTransferChar));

    /*                  Truth Table for HDR Signalling
     +==================+================+===================================+
     |   INPUT STREAM   |   TV SUPPORT   |         HDMI OUTPUT               |
     +==================+================+===================================+
     |                  |   SDR / HLG    | Backward compatible HDR           |
     |                  |                |(Notify HDR NOT supported to EPG)  |
     |     HDR10        |----------------|-----------------------------------|
     |                  |     HDR10      | HDR Display                       |
     |------------------|----------------|-----------------------------------|
     |                  |  SDR / HDR10   | Backward compatible HLG           |
     |      HLG         |----------------|-----------------------------------|
     |                  |      HLG       | HLG Display                       |
     |------------------|----------------|-----------------------------------|
     | Non HDR10 / HLG  |  HDR10 / HLG   | SDR content on HDR display        |
     |------------------|----------------|-----------------------------------|
     | Non HDR10 / HLG  |     SDR        | SDR content on SDR display        |
     ===================|================|====================================*/
    if((hdi_status == OK) && (v_hdr_params_p.xconn == xconn))
    {
        HDTV_DBG((MW_LOG_DEBUG, "HDTVConfigureHDR","STB HDR Caps :0x%x Display device HDR Caps : 0x%x ",
                  f_stb_hdr_caps, f_display_device_hdr_caps ));

        if((f_stb_hdr_caps == HDTV_STB_HDR_SUPPORTED) && (f_display_device_hdr_caps != HDTV_DISPLAY_HDR_TYPE_NONE))
        {
            if ( (v_hdr_params_p.VUI_transferChar == HDR_HDR10_VUI_TRANSFER_CHARACTERISTICS ) &&
                ( f_display_device_hdr_caps & HDTV_DISPLAY_HDR_TYPE_HDR10))
            {
                /* HDR10 video on HDR10 supported display */
                hdrSupport = HDMI_HDR_SIGNALLING_HDR10;
            }
            else if (((v_hdr_params_p.SEI_prefTransferChar == HDR_HLG_SEI_PREF_TRANSFER_CHARACTERISTICS)||
                    (v_hdr_params_p.VUI_transferChar == HDR_HLG_VUI_TRANSFER_CHARACTERISTICS)) &&
                    ( f_display_device_hdr_caps & HDTV_DISPLAY_HDR_TYPE_HLG))
            {
                /* HLG video on HLG supported display */
                hdrSupport = HDMI_HDR_SIGNALLING_HLG;
            }
            else
            {
                /* SDR video on HDR supported STB/Display */
                hdrSupport = HDMI_HDR_SIGNALLING_NONE;
            }

            HDISHIM_ConfigureHDRSignalling(dev_no, &hdrSupport);
        }

        /* HDR10 video on legacy / HLG display*/
        if ((f_stb_hdr_caps == HDTV_STB_HDR_SUPPORTED) && \
            ((f_display_device_hdr_caps & HDTV_DISPLAY_HDR_TYPE_HDR10) != HDTV_DISPLAY_HDR_TYPE_HDR10) && \
            (v_hdr_params_p.VUI_transferChar == HDR_HDR10_VUI_TRANSFER_CHARACTERISTICS))
        {
            /* Not Supported OSD need to be sent to Application.*/
            OSQEasyPost(NULL, 0, APP_EV_QUEUE, SVM_TASK, APP_TASK, EV_HDR_VIDEO_NOT_SUPPORTED);

            HDTV_DBG((MW_LOG_DEBUG, "HDTVConfigureHDR", " HDR10 on legacy display EV_HDR_VIDEO_NOT_SUPPORTED event posted to APP"));
        }
    }
}
#endif /* ENABLE_HDR_SUPPORT */
/*******************************************************************************
 *
 *  Function Name : ActionHDMIDVIHotplug
 *  Description   : Triggered on a hotplug event
 *
 *  Parameters    : payload [in] - message payload
 *
 *  Returns       : OK
 *
 ******************************************************************************/
STATUS ActionHDMIDVIHotplug(void *payload)
{
    PL_HDMI_DVI_HOTPLUG hotplug_event;
    HDI_PL_HDMI_DVI_HOTPLUG_XT *event = (HDI_PL_HDMI_DVI_HOTPLUG_XT *)payload;
    STATUS status = OK;

    HDTV_DBG((MW_LOG_NOTICE, "ActionHDMIDVIHotplug",
                "Received HDI_EV_HDMI_DVI_HOTPLUG_XT:Decoder=%d, Port=%d, Hotplug=%d",
                event->decoder, event->port, event->hotplug));

   IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"[IEX_LOGGER]ActionHDMIDVIHotplug", "HDMI hotplug %d", event->hotplug));


    /* whenever we get hot plug event first stop the timer */
    HDTVCancelTimer(&f_hdcp_timer_id);

    /* assining the port values to false */
    f_av_port_info[event->port].hdcp_support = FALSE;
    f_av_port_info[event->port].hdcp_enabled = FALSE;
    f_av_port_info[event->port].hdcp_status = HDI_HDCP_AUTHENTICATE_ERROR;
    f_av_port_info[event->port].hdcp_version = HDISHIM_HDCP_NOT_SUPPORTED;
    f_av_port_info[event->port].hdcp_previously_authenticated = FALSE;
    f_av_port_info[event->port].hdcp_link_temporary_problem = FALSE;
    f_hdmi_hdcp_status  = HDCP_DISABLED;

    hdcp_timer_try_to_authenticate_only = (UBYTE)FALSE;

    if (event->hotplug == TRUE)
    {
        /* HDMI cable plugged in, so change the connected state to true */
        f_av_port_info[event->port].connected = TRUE;
    }
    else
    {

        /* HDMI cable plugged out, so change the connected state to false */
        f_av_port_info[event->port].connected = FALSE;
        f_av_port_info[event->port].EEDID_acquisition_attempted = FALSE;

        /* Free the EDID cache is present */
        if (f_av_port_info[event->port].edid_block != NULL)
        {
            APIPseudoFree(f_av_port_info[event->port].edid_block);
            f_av_port_info[event->port].edid_block = NULL;
            f_av_port_info[event->port].edid_block_size = 0;
        }

        /* CQ1141977 Resetting the Port info as the cable is plugged out */
        memset(f_av_port_info[event->port].video_modes, 0 , MAX_VIDEO_MODES * sizeof(VIDEO_MODE_EXT));

        memset(monitor_name, '\0', EEDID_NAME_SIZE);
        memset(manufacturer, '\0', EEDID_MANUFACTURER_SIZE);
        memset(monitor_serial_number, '\0', EEDID_SERIAL_NUMBER_SIZE);
#ifdef ENABLE_AUTO_EDID_SUPPORT
        (void)ResetAudioPreferenceOnHdmiUnplug();
#endif

    }

#if defined(CORE_STEREOSCOPIC_3D_SUPPORT)|| defined(TRUST_EDID_BLOCK_SUPPORT)
    f_hdmi_hotplugin = event->hotplug;
#endif

    if (PortToAPIPort(event->port, &hotplug_event.port) == OK)
    {
        /* sending hot plug event to applicaion */
        hotplug_event.hotplug = event->hotplug;
        (void)OSQEasyPost(&hotplug_event, sizeof(hotplug_event), APP_EV_QUEUE, SVM_TASK, APP_TASK, EV_HDMI_DVI_HOTPLUG);

        HDTV_DBG((MW_LOG_NOTICE, "ActionHDMIDVIHotplug",
                "Sending Hot Plug Event %d to Application", hotplug_event.hotplug));

#ifdef ENABLE_TEVEL_SENSOR
        if (event->port == HDMI)
        {
            /*Send HDMI hotplug event to MW client*/
            (void)OSQEasyPost(&hotplug_event, sizeof(hotplug_event), MW_CLIENT_EV_QUEUE, SVM_TASK, MW_CLIENT_TASK, MW_CLIENT_EV_HDMI_HOTPLUG);
            AP_MWC_DBG((MW_LOG_DEBUG, INS_FILE_LINE,"For Func4", "Posted event=0x%X to MWC Data4=%d \n",EV_HDMI_DVI_HOTPLUG,hotplug_event));
        }
#endif /* ENABLE_TEVEL_SENSOR */
    }

    IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"[IEX_LOGGER]ActionHDMIDVIHotplug", "HDMI hotplug %d, return status=%d", event->hotplug, status));

    return status;
}

#ifdef ENABLE_AUTO_EDID_SUPPORT
/*******************************************************************************
 *
 *  Function Name : HDTVGetEDIDPreferedRefreshRate
 *  Description   : Compares user prefered resolution specified in client.h with the EDID resolutions and sets the
 *                      the refresh rate if resolution found in the EDID list.If not then sets
                        default resolution from the client config.
 *  Parameters    : user_pref_resolution [in] - user preferred resolution
                    video_mode [out] - message payload
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS HDTVGetEDIDPreferedRefreshRate(DISPLAY_RESOLUTION user_pref_resolution, _out_ VIDEO_MODE *video_mode)
{
    UBYTE preference_index =0;
    UBYTE edid_index =0;
    BOOLEAN match_found = FALSE;
    PORT_INFO *ptr = &f_av_port_info[f_EEDID_port];
    USHORT refresh_rate_pref_list_size = 0;
    USHORT sort_array_index;
    UBYTE default_video_mode = 0;
    UBYTE max_refresh_rate_index = 0;
    STATUS status = NOT_OK;
    REFRESH_RATE refresh_rate_preference[MAX_REFRESH_RATE] = {0};
    if (ptr->EEDID_acquisition_attempted == TRUE)
    {
        refresh_rate_pref_list_size = CLIENT_GetEDIDRefreshRatePreferenceList(refresh_rate_preference);
        if ((refresh_rate_pref_list_size != 0) && (ptr->num_video_modes != 0))
        {
            for (edid_index = 0; edid_index < ptr->num_video_modes; edid_index++)
            {
                if (user_pref_resolution == ptr->video_modes[edid_index].video_mode.resolution)
                {
                    sort_array_index = 0;
                    while ((sort_array_index < refresh_rate_pref_list_size) && (ptr->video_modes[edid_index].video_mode.refresh_rate != refresh_rate_preference[sort_array_index]))
                    {
                        sort_array_index ++;
                    }
                    if((sort_array_index > max_refresh_rate_index) && (sort_array_index < refresh_rate_pref_list_size))
                    {
                        max_refresh_rate_index = sort_array_index;
                        match_found = TRUE;
                    }
                }
            }

            if(match_found == TRUE)
            {
                video_mode->resolution = user_pref_resolution;
                video_mode->refresh_rate = refresh_rate_preference[max_refresh_rate_index];
                status = OK;
            }
        }
    }

    if ((match_found != TRUE) || (ptr->EEDID_acquisition_attempted == FALSE))
    {
        default_video_mode = CLIENT_GetDefaultUserVideoPreference(user_pref_resolution);
        video_mode->resolution = (default_video_mode & RESOLUTION_MASK)>> BIT_TO_SHIFT;
        video_mode->refresh_rate = default_video_mode & REFRESH_RATE_MASK;
        status = OK;
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : HDTVGetEDIDPreferedVideoMode
 *  Description   : Compares the EDID parameters (i.e the device resolution/refresh rate supported) with the
 *                      with the client's preferred resolution parameters defined in client.h.
 *  Parameters    : video_mode [out] - message payload
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS HDTVGetEDIDPreferedVideoMode (_out_ VIDEO_MODE *video_mode)
{
    UBYTE preference_index =0;
    UBYTE edid_index =0;
    BOOLEAN match_found = FALSE;
    VIDEO_MODE video_modes_preference[MAX_VIDEO_MODES]={{0xFFFF,0xFFFF}};
    PORT_INFO *ptr = &f_av_port_info[f_EEDID_port];
    USHORT size = 0;
    UBYTE default_video_mode = 0;
    STATUS status = NOT_OK;
    if (TRUE == IsAutoResolutionEnabled())
    {
        if (ptr->EEDID_acquisition_attempted == TRUE)
        {
            size = CLIENT_GetEDIDResolutionPreferenceList(video_modes_preference);
            if ((size != 0) && (ptr->num_video_modes != 0))
            {
                for (; (preference_index < size) && (match_found != TRUE); preference_index++)
                {
                    for (edid_index = 0; edid_index < ptr->num_video_modes; edid_index++)
                    {
                        if (video_modes_preference[preference_index].resolution == ptr->video_modes[edid_index].video_mode.resolution &&
                        video_modes_preference[preference_index].refresh_rate == ptr->video_modes[edid_index].video_mode.refresh_rate)
                        {
                            video_mode->resolution = ptr->video_modes[edid_index].video_mode.resolution;
                            video_mode->refresh_rate = ptr->video_modes[edid_index].video_mode.refresh_rate;
                            match_found = TRUE;
                            break;
                        }
                    }
                }
            }
        }
        if ((match_found != TRUE) || (ptr->EEDID_acquisition_attempted == FALSE))
        {
            default_video_mode = CLIENT_GetEDIDDefaultVideoPreference();
            video_mode->resolution = (default_video_mode & RESOLUTION_MASK)>> BIT_TO_SHIFT;
            video_mode->refresh_rate = default_video_mode & REFRESH_RATE_MASK;
        }
        status = OK;
    }
    return status;
}
#endif

/*******************************************************************************
 *
 *  Function Name : HDTVSetResolutionRequest
 *  Description   : Attempts to set the requested resolution for each decoder.
 *                  resolution procedure for the supplied mode, preferred modes,
 *                  resolution priorities and optimal modes - see the documentation
 *                  for details.
 *
 *  Parameters    : port            [in] - the port
 *                  mode            [in] - the video mode to attempt to set
 *
 *  Returns       : OK      - mode set
 *                  ERROR   - an error occured (mode was not set)
 *
 ******************************************************************************/
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
STATUS HDTVSetResolutionRequest(AV_PORT port, VIDEO_MODE mode)
{
    UBYTE i = 0;
    STATUS status = ERROR;

    for (i=0;i<MAX_NUM_DECODERS;++i)
    {
        if (f_av_decoder_info[i].valid
            && (f_av_decoder_info[i].decoder_outputs & (1 << port))
            && f_av_port_info[port].enabled)
        {
            status = HDTVSetResolution(i, port, mode,TRUE);
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : ActionSetAVPortResolution
 *  Description   : Triggered on a set Resolution event
 *
 *  Parameters    : payload [in] - message payload
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS ActionSetAVPortResolution(void *payload)
{
    STATUS status = NOT_OK;
    SVM_PL_HD_RESOLUTION_INFO  *hd_resolution_payload = (SVM_PL_HD_RESOLUTION_INFO *)payload;

    if (hd_resolution_payload)
    {
        HDTV_DBG((MW_LOG_DEBUG, "ActionSetAVPortResolution",
                  "port=%d, mode=%d", hd_resolution_payload->av_port, hd_resolution_payload->video_mode));
        status = HDTVSetResolutionRequest(hd_resolution_payload->av_port, hd_resolution_payload->video_mode);
    }
    HDTV_DBG((MW_LOG_DEBUG, "ActionSetAVPortResolution","ret status=%d", status));
    return (status);
}

/*CQ:1277469:PIP Enabling multiple decoder based component control*/
/*******************************************************************************
 *
 *  Function Name : HDTVSetResolution
 *  Description   : Attempts to set the specified resolution.  There is a complex
 *                  resolution procedure for the supplied mode, preferred modes,
 *                  resolution priorities and optimal modes - see the documentation
 *                  for details.
 *
 *  Parameters    : port            [in] - the port
 *                  mode            [in] - the video mode to attempt to set
 *                  called_from_api [in] - TRUE is called from APISetAVPortResolution
 *
 *  Returns       : OK      - mode set
 *                  ERROR   - an error occured (mode was not set)
 *
 ******************************************************************************/
STATUS HDTVSetResolution(DEVICE_NO decoder, AV_PORT port, VIDEO_MODE mode, BOOLEAN called_from_api)
{
    BOOLEAN               resolution_changed     = FALSE;
    BOOLEAN               valid_resolution       = FALSE;
    BOOLEAN               is_resolution_hd;
    STATUS                status = ERROR;
    HD_RESOLUTION         hd_res;
    VIDEO_SCAN_MODE       scan_mode = (VIDEO_SCAN_MODE){0};
    DISPLAY_RESOLUTION    alternative_resolution = DR_PASS_THROUGH;
    SVM_PL_ANALOG_COPY_PROTECTION    mv_payload;
    ULONG                 mv_ret_ev;
    SVM_PL_SYNC_RETURN    mv_ret_payload;
    BOOLEAN               b_anti_taping;

    /* Only update the requested video mode if called from the API */
    if (called_from_api)
    {
        f_av_port_info[port].requested_video_mode = mode;
    }

#ifdef FILM_MODE_PASSTHROUGH_SUPPORT
    if (TRUE == IsFilmModeSet(port))
    {
       CalculateResolutionInfoFromSource(decoder, &mode);
    }
#endif /* FILM_MODE_PASSTHROUGH_SUPPORT */

    /* Set the native refresh rate flag based on the refresh rate parameter */
    f_av_port_info[port].native_ref = (mode.refresh_rate == RF_PASS_THROUGH) ? TRUE : FALSE;


    if (mode.resolution != DR_PASS_THROUGH)
    {
        /* NOT DR_PASS_THROUGH - SPECIFIC RESOLUTION */

        /* Set the native mode flag for resolution */
        f_av_port_info[port].native_res = FALSE;

        /* if this is a UI call then we don't check if it is a preferred mode.
         * This is because the UI can override the preferred modes when the user
         * presses the front panel FORMAT key.
         */
        if (called_from_api == TRUE)
        {
            valid_resolution = TRUE;
        }
        else
        {
            /* has this resolution been enabled by the UI? */
            valid_resolution = IsPreferredMode(port, mode.resolution);
        }
    }
    else
    {
        /* DR_PASS_THROUGH */
        VIDEO_MODE source_mode;

        /* Set the native mode flag for resolution */
        f_av_port_info[port].native_res = TRUE;

        /* next we need to get the current resolution of the video */
        if (GetSourceVideoMode(decoder, &source_mode) == OK)
        {
            /* has this resolution been enabled by the UI? */
            if (IsPreferredMode(port, source_mode.resolution) == TRUE)
            {
                mode.resolution = source_mode.resolution;
                valid_resolution = TRUE;
            }
            /* no so get alternative resolution */
            else if (GetHighestPrioritySupportedResolution(port, source_mode.resolution, &alternative_resolution) == TRUE)
            {
                mode.resolution = alternative_resolution;
                valid_resolution = TRUE;
            }

        }

    } /* end if pass thru resolution */

    if (valid_resolution == TRUE)
    {

        if (f_av_port_info[port].downscale_enabled  &&  mode.resolution > f_av_port_info[port].downscaled_mode.resolution)
        {
            valid_resolution = FALSE;
        }
        status = VideoModeToHDRes(decoder, &mode, &hd_res, &scan_mode);

        if (status == OK)
        {
       /* if the resolution has changed only for default context decoded or we haven't made the first
             * resolultion change.
             */
            if ( (f_av_port_info[port].current_video_mode.resolution   != mode.resolution) ||
                 (f_av_port_info[port].current_video_mode.refresh_rate != mode.refresh_rate) ||
                 (f_av_port_info[port].resolution_init == FALSE))
            {
                /* Set the current resolution in the port info structure */
                f_av_port_info[port].current_video_mode = mode;
                f_av_port_info[port].resolution_init    = TRUE;
                resolution_changed = TRUE;
            }
        }
        else
        {
            valid_resolution = FALSE;
        }

    }

    if (valid_resolution == TRUE)
    {
        /* if the resolution has changed then set the output resolution */
        if (resolution_changed == TRUE)
        {
            /* Resolution selection is OK - the hd_res and scan_mode parameters
               contain the information required to set the mode.  Action the mode
               change and send a resolution changed event */
            PL_RESOLUTION_CHANGED resolution_changed_payload;

            /* The video plane has been disabled by now so that we don't see a flash
             * of video when changing the resolution. We also will now disable the OSD
             * and still planes so we don't see any flashes of these during the resolution
             * change.
             *
             * If only the frame rate has changed then we don't disable the still and OSD planes.
             * This is because the video does not get broken up on a frame rate change, only on a
             * resolution change.
             */

             /* CQ785208 In CDI platform, OSD disabling support from hardware is not there ,
              * but stillplane will be disabled as it's a software plane
              * So removing disabling and enabling of the OSD and still planes here.!*/

            is_resolution_hd = IsResolutionHD(mode.resolution);

            b_anti_taping = GetMVAntiTapingData();

            /*if HD resolution disable antitaping in YpbPr port */
            if(port == YPrPb && is_resolution_hd == TRUE && b_anti_taping == TRUE)
            {

                mv_payload.decoder = f_av_decoder_info[decoder].decoder_id;
                mv_payload.mv_operation = HANDLE_RESOLUTION_CHANGED;
                mv_payload.port = port;
                mv_payload.resolution = mode.resolution;
                mv_payload.port_enable = FALSE;

                status = OSQEasyPostSync(&mv_payload,
                                sizeof(SVM_PL_ANALOG_COPY_PROTECTION),
                                SVM_EV_QUEUE,
                                SVM_TASK,
                                SVM_TASK,
                                SVM_EV_APPLY_ANALOG_COPY_PROTECTION,
                                &mv_ret_ev,
                                &mv_ret_payload,
                                sizeof(SVM_PL_SYNC_RETURN));

                MACROVISION_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HDTVSetResolution", "MV_DBG - posting SVM_EV_APPLY_ANALOG_COPY_PROTECTION, for HD resolution"));
            }

            if (port == HDMI)
            {
                (void)HDISHIMEnableVideoport(port, FALSE);
            }

            /* Action the mode change */
            status = HDISetHDResolutionXt(f_av_decoder_info[decoder].decoder_id,
                                          port,
                                          &hd_res,
                                          scan_mode);

            if(OK == status)
            {
                (void)SVMAR_HandleVideoStateChange();
            }

            HDTV_DBG((MW_LOG_NOTICE, "HDTVSetResolution","HDISetHDResolutionXt() Return status 0x%x ", status));

            if ((port == HDMI) && (status != OK))
            {
                /* Set resolution_init to FALSE so that HDISetHDResolutionXt is called again */
                f_av_port_info[port].resolution_init = FALSE;
            }

            if (status != OK)
            {
                HDTV_DBG((MW_LOG_NOTICE, "HDTVSetResolution","HDISetHDResolutionXt status:%d port:%d",status, port));
            }

            OSTimeDly(5U);
            /*if SD resolution*/
            if(port == YPrPb && is_resolution_hd == FALSE && b_anti_taping == TRUE)
            {

                mv_payload.decoder = f_av_decoder_info[decoder].decoder_id;
                mv_payload.mv_operation = HANDLE_RESOLUTION_CHANGED;
                mv_payload.port = port;
                mv_payload.resolution = mode.resolution;
                mv_payload.port_enable = FALSE;

                OSQEasyPost(&mv_payload,
                                      sizeof(SVM_PL_ANALOG_COPY_PROTECTION),
                                      SVM_EV_QUEUE,
                                      SVM_TASK,
                                      SVM_TASK,
                                      SVM_EV_APPLY_ANALOG_COPY_PROTECTION );

                MACROVISION_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HDTVSetResolution", "MV_DBG - posting SVM_EV_APPLY_ANALOG_COPY_PROTECTION, for SD resolution"));
            }

            /*  DV3 needs to be informed about new resolution. CQ 141940 */

            /*  Removing the Dependency of Below GFX Resolution settings Api not called , when there is a failure of SHIM Settings (From above HDISetHDResolutionXt Api) .

            In SkyMex Context : Since Transcode enabled , so viewport/blender will not be attached during the box bootup. Hence there will not be viewport to configure.
            So HDISetHDResolutionXt will fail , hence below GFX resolution setting api will not be called.

            Though there is a failure in SHIM , but we are handling this here because , video viewport will be configured properly in SHIM during HDIEnableDecoderXt.
            Hence removed the status check condition.*/
            status = APIDavinci_SetOutputResolution((ULONG)mode.resolution);

            if (port == HDMI)
            {
                (void)HDISHIMEnableVideoport(port, TRUE);
            }


            /* CQ785208 :Removed code to enable OSD and still plane , as we are not disabling now.*/

            if (status == OK)
            {
                if (called_from_api)
                {
                    /* update hdtv video resolution to FDCA */
                    UpdateHdtvResolution(hd_res, port, scan_mode, mode.refresh_rate);
                }

                /* Send the resolution changed event */
                if (PortToAPIPort(port, &resolution_changed_payload.port) == OK)
                {
                    resolution_changed_payload.video_resolution = mode.resolution;

                    OSQEasyPost(&resolution_changed_payload,
                                sizeof(PL_RESOLUTION_CHANGED),
                                APP_EV_QUEUE,
                                OSGetTaskID(),
                                APP_TASK,
                                EV_RESOLUTION_CHANGED);

                    HDTV_DBG((MW_LOG_NOTICE, "HDTVSetResolution",
                              "[EV_RESOLUTION_CHANGED event] port %s",
                              GetPortText((char *)f_txt_buff, resolution_changed_payload.port)));

                    HDTV_DBG((MW_LOG_NOTICE, "HDTVSetResolution",
                              "                              resolution %s",
                              GetResolutionText((char *)f_txt_buff, resolution_changed_payload.video_resolution)));

                }
                else
                {
                    status = ERROR;
                }
            }
            else
            {
                /* Failed to set the new resolution */
                status = ERROR;
            }
        } /* end if resolution changed */
    }
    else
    {
        /* Resolution selection failed - send an incompatible resolution event
           and return an ERROR status */
        PL_HDMI_DVI_INCOMPATIBLE_RESOLUTION pl_hdmi_dvi_incompatible_resolution;

        pl_hdmi_dvi_incompatible_resolution.port = port;
        pl_hdmi_dvi_incompatible_resolution.video_resolution = mode.resolution;

        /* Send an incompatible resolution event so the App can sort it out */
        OSQEasyPost(&pl_hdmi_dvi_incompatible_resolution,
                    sizeof(PL_HDMI_DVI_INCOMPATIBLE_RESOLUTION),
                    APP_EV_QUEUE,
                    OSGetTaskID(),
                    APP_TASK,
                    EV_HDMI_DVI_INCOMPATIBLE_RESOLUTION);

        status = ERROR;

        HDTV_DBG((MW_LOG_NOTICE, "HDTVSetResolution",
                  "[EV_HDMI_DVI_INCOMPATIBLE_RESOLUTION event] port %s",
                  GetPortText((char *)f_txt_buff, pl_hdmi_dvi_incompatible_resolution.port)));

        HDTV_DBG((MW_LOG_NOTICE, "HDTVSetResolution",
                  "                                            resolution %s",
                  GetResolutionText((char *)f_txt_buff, pl_hdmi_dvi_incompatible_resolution.video_resolution)));

    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : HDTVGetResolution
 *  Description   : Returns the currently selected resolution
 *
 *  Parameters    : port [in]  - the port
 *                  mode [out] - the currently applied video mode
 *
 *  Returns       : OK                  - OK
 *                  ILLEGAL_PARAMETER   - the mode parameter is illegal
 *
 ******************************************************************************/
 /*CQ:1277469:PIP Enabling multiple decoder based component control*/
STATUS HDTVGetResolution(DEVICE_NO decoder, AV_PORT port, VIDEO_MODE *mode)
{
    STATUS status = OK;
    decoder = decoder; /* decoder is added for future enhancement */

    /* Get the values out of the f_av_port_info structure */
    if (mode != NULL)
    {
        *mode = f_av_port_info[port].current_video_mode;
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    return status;

}
#ifdef AR_BACKWARD_COMPATIBILITY
/*******************************************************************************
 *
 *  Function Name : HDTVSetAspectRatio
 *  Description   : Sets the aspect ratio for the specfied port
 *
 *  Parameters    : port [in] - port to set aspect ratio on
 *                  display_type [in] - aspect ratio
 *
 *  Returns       : OK / ILLEGAL_PARAMETER / ERROR
 *
 ******************************************************************************/
 /*CQ:1277469:PIP Enabling multiple decoder based component control*/
STATUS HDTVSetAspectRatio(DEVICE_NO decoder, AV_PORT port, TV_ASPECT_RATIOS display_type)
{
    STATUS status = OK;
    ASPECT_RATIOS aspect_ratio;

    if (ConvertAPIAspectRatioToAspectRatio(display_type, &aspect_ratio) == OK)
    {
        if (port < (AV_PORT)MAX_AV_PORTS)
        {
            /* Determine if the aspect ratio has changed */
            if (aspect_ratio != f_av_port_info[port].aspect_ratio)
            {
                ASPECT_RATIOS orig_ratio;

                /* cache original AR in case of failure. */
                orig_ratio = f_av_port_info[port].aspect_ratio;

                /* Store the information for later retrieval by the API */
                f_av_port_info[port].aspect_ratio = aspect_ratio;

                (void)HDISetHDTVAspectRatioXt(decoder, port, aspect_ratio);

                /* if the current format is letterbox then we need to change to pillar box and vice versa */
                if ((f_av_port_info[port].display_mode == PILLARBOX) &&
                    (aspect_ratio == AR4_3))
                {
                    f_av_port_info[port].display_mode = LETTERBOX;
                }
                else if ((f_av_port_info[port].display_mode == LETTERBOX) &&
                    (aspect_ratio == AR16_9))
                {
                    f_av_port_info[port].display_mode = PILLARBOX;
                }

                /* Set the display format with the current parameters - this will force a
                   recalculation and application of aspect ratio and letter/pillarboxing */
                status = HDTVSetDisplayFormat(decoder, port, f_av_port_info[port].display_mode);

                /* if the aspect ratio change failed, restore the original value. */
                if (status != OK)
                {
                    f_av_port_info[port].aspect_ratio = orig_ratio;

                    HDISetHDTVAspectRatioXt(decoder, port, orig_ratio);

                }
                /* now set the CC to match the Display Type */
#ifdef CLOSED_CAPTIONS_USED
                else if ((port == YPrPb) || (port == HDMI))
                {
                    smccSetAspectRatio(aspect_ratio, f_av_port_info[port].display_mode);
                }
#endif
            }
        }
        else
        {
            status = ILLEGAL_PARAMETER;
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : HDTVGetAspectRatio
 *  Description   : Gets the aspect ratio for the specified port
 *
 *  Parameters    : port [in] - port to query aspect ratio for
 *                  display_type [out] - return of aspect ratio
 *
 *  Returns       : OK / ILLEGAL_PARAMETER
 *
 ******************************************************************************/
 /*CQ:1277469:PIP Enabling multiple decoder based component control*/
STATUS HDTVGetAspectRatio(DEVICE_NO decoder, AV_PORT port, TV_ASPECT_RATIOS *display_type)
{
    STATUS status = OK;

    if (port < (AV_PORT)MAX_AV_PORTS && display_type != NULL)
    {
        /* Store the information for later retrieval by the API */
        status = ConvertAspectRatioToAPIAspectRatio(f_av_port_info[port].aspect_ratio, display_type);
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : HDTVSetDisplayFormat
 *  Description   : Sets the display format (Letter / Pillarbox)
 *
 *  Parameters    : port [in] - port on which to set format
 *                  display_type [in] - new display type
 *
 *  Returns       : OK / ERROR
 *
 ******************************************************************************/
 /*CQ:1277469:PIP Enabling multiple decoder based component control*/
STATUS HDTVSetDisplayFormat(DEVICE_NO decoder, AV_PORT port, DISPLAY_MODE display_type)
{
    VIDEO_STATUS  video_status;
    ASPECT_RATIOS source_aspect_ratio = AR16_9;
    ASPECT_RATIOS display_aspect_ratio = AR16_9;
    STATUS        status = OK;
    HDI_STATUS    hdi_status = OK;

    hdi_status = HDIGetVideoStatusXt(decoder, &video_status);

    if (hdi_status == OK)
    {
        source_aspect_ratio = video_status.pel_aspect_ratio;

        /* Determine the aspect ratio of the display */
        display_aspect_ratio = f_av_port_info[port].aspect_ratio;

        /* inform drivers of display aspect ratio */
        (void)HDISetHDTVAspectRatioXt(decoder, port, display_aspect_ratio);

        HDTV_DBG((MW_LOG_DEBUG, "HDTVSetDisplayFormat",
                  "source=%d, display=%d", source_aspect_ratio, display_aspect_ratio));

        switch (source_aspect_ratio)
        {
            case AR4_3:

                /* SOURCE VIDEO IS 4:3 */

                if (display_aspect_ratio == AR4_3)
                {
                    /* For crop mode we use the input video window. This is per decoder and not
                     * per port. So if we have 4:3 video on a 16:9 TV, when we apply the crop
                     * format for the component output we set the input video window to crop.
                     * However, when we apply the format to the SD port we see that the TV and
                     * and video have the same aspect ratio and so we remove the cropping. The
                     * component output has precedence over the SD output hence this test. There
                     * wouldn't be this problem if input windows could be supported on a per port
                     * basis.
                     */

                    /*CQ100836 - control letter/pillarbox bars - also in other places below */
                    (void)GFX_SetPillarLetterBoxBars(FALSE);

                    if (port != SD)
                    {
                        if (f_resized_input_win == TRUE)
                        {
                            /* set back to full screen */
                            (void)GFX_SetInputVideoWindow(0, 0, FULL_WIDTH, FULL_HEIGHT);
                            f_resized_input_win = FALSE;
                        }
                    }
                }
                else
                {
                    /* DISPLAY IS 16:9 */

                    /* Handle based on the display_type */
                    switch (display_type)
                    {
                        case HORIZ_EXPANSION:
                            if (f_resized_input_win == TRUE)
                            {
                                /* set back to full screen */
                                (void)GFX_SetInputVideoWindow(0, 0, FULL_WIDTH, FULL_HEIGHT);
                                f_resized_input_win = FALSE;
                            }

                            /* disable all bars, TV will stretch horizontally */
                            hdi_status = HDIEnableHDLetterPillarboxXt(decoder, port, FALSE, FALSE);
                            (void)GFX_SetPillarLetterBoxBars(FALSE);
                            break;

                        case PILLARBOX:
                            if (f_resized_input_win == TRUE)
                            {
                                /* set back to full screen */
                                (void)GFX_SetInputVideoWindow(0, 0, FULL_WIDTH, FULL_HEIGHT);
                                f_resized_input_win = FALSE;
                            }

                            /* enable pillarbox */
                            hdi_status = HDIEnableHDLetterPillarboxXt(decoder, port, FALSE, TRUE);
                            (void)GFX_SetPillarLetterBoxBars(TRUE);
                            break;

                        case VERT_PAN_SCAN:    /* crop */
                        case HORIZ_PAN_SCAN:/* crop */
                            if (f_full_screen_input_win == TRUE)
                            {
                                /* disable all bars */
                                hdi_status = HDIEnableHDLetterPillarboxXt(decoder, port, FALSE, FALSE);
                                (void)GFX_SetPillarLetterBoxBars(FALSE);
#ifdef FIX_ZOOM_MODE_CQ632863
                                /* CQ632863, Changes done for Astro DVRLite.
                                 * This condition check is added for not to apply Zoom mode in pig window through TV settings
                                 * and also on channel chnage done in pig window, as per Astro requirement.
                                 * if GFX_IsVideoOutputWindowEnabled() is FALSE, Video is in Full Screen,
                                 * if its TRUE, Video is in pig window.
                                 */
                                if ( GFX_IsVideoOutputWindowEnabled() == FALSE )
                                {
#endif /*FIX_ZOOM_MODE_CQ632863*/

                                    /* take 16:9 portion of 4:3 video */
                                    (void)GFX_SetInputVideoWindow(0, VERT_12_5_PERCENT, FULL_WIDTH, HEIGHT_75_PERCENT);
#ifdef FIX_ZOOM_MODE_CQ632863
                                    HDIEnableHDIOVideoWindowsXt(decoder, HDMI, TRUE, GFX_IsVideoOutputWindowEnabled());
                                    HDIEnableHDIOVideoWindowsXt(decoder, YPrPb, TRUE, GFX_IsVideoOutputWindowEnabled());
                                }
#endif /*FIX_ZOOM_MODE_CQ632863*/

                                f_resized_input_win = TRUE;
                            }
                            break;

                        default:
                            status = ILLEGAL_PARAMETER;
                            break;
                    }
                }
                break;

            case AR16_9:
                /* SOURCE VIDEO IS 16:9 */
                if (display_aspect_ratio == AR16_9)
                {
                    (void)GFX_SetPillarLetterBoxBars(FALSE);
                    if (f_resized_input_win == TRUE)
                    {
                        /* set back to full screen */
                        (void)GFX_SetInputVideoWindow(0, 0, FULL_WIDTH, FULL_HEIGHT);
                        f_resized_input_win = FALSE;
                    }

                    /* disable all bars */
                    hdi_status = HDIEnableHDLetterPillarboxXt(decoder, port, FALSE, FALSE);
                }
                else
                {
                    /* Handle based on the display_type */
                    switch (display_type)
                    {
                        case HORIZ_EXPANSION:
                            if (f_resized_input_win == TRUE)
                            {
                                /* set back to full screen */
                                (void)GFX_SetInputVideoWindow(0, 0, FULL_WIDTH, FULL_HEIGHT);
                                f_resized_input_win = FALSE;
                            }

                            /* disable all bars, TV will stretch vertically */
                            hdi_status = HDIEnableHDLetterPillarboxXt(decoder, port, FALSE, FALSE);
                            (void)GFX_SetPillarLetterBoxBars(FALSE);
                            break;

                        case LETTERBOX:
                            if (f_resized_input_win == TRUE)
                            {
                                /* set back to full screen */
                                (void)GFX_SetInputVideoWindow(0, 0, FULL_WIDTH, FULL_HEIGHT);
                                f_resized_input_win = FALSE;
                            }

                            /* enable letterbox */
                            hdi_status = HDIEnableHDLetterPillarboxXt(decoder, port, TRUE, FALSE);
                            (void)GFX_SetPillarLetterBoxBars(TRUE);
                            break;

                        case VERT_PAN_SCAN:    /* crop */
                        case HORIZ_PAN_SCAN:/* crop */
                            if (f_full_screen_input_win == TRUE)
                            {
                                /* disable all bars */
                                hdi_status = HDIEnableHDLetterPillarboxXt(decoder, port, FALSE, FALSE);
                                (void)GFX_SetPillarLetterBoxBars(FALSE);

                                /* enable automatic panning */
                                HDIEnableManualPanningXt(decoder,FALSE);

                                f_resized_input_win = TRUE;
                            }
                            break;

                        default:
                            status = ILLEGAL_PARAMETER;
                            break;
                    }

                }
                break;
            default:
                status = ERROR;
                break;
        }

    }

    if (status == OK)
    {
        /* Store for the GET function */
        f_av_port_info[port].display_mode = display_type;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : HDTVGetdisplayFormat
 *  Description   : Get the display mode for the specified port
 *
 *  Parameters    : port [in] - the port to query
 *                  display_type [out] - the display type of the port
 *
 *  Returns       : OK / ILLEGAL_PARAMETER
 *
 ******************************************************************************/
 /*CQ:1277469:PIP Enabling multiple decoder based component control*/
STATUS HDTVGetDisplayFormat(DEVICE_NO decoder, AV_PORT port, DISPLAY_MODE *display_type)
{
    STATUS status = OK;

    if (display_type != NULL && port < (AV_PORT)MAX_AV_PORTS)
    {
        *display_type = f_av_port_info[port].display_mode;
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    return status;
}
#endif /* AR_BACKWARD_COMPATIBILITY */

/*******************************************************************************
 *
 *  Function Name : HDTVGetAVPortHDCPStatus
 *  Description   : Gets the HDCP status of the specified port
 *
 *  Parameters    : port [in] - the port to query
 *                  cp_status[out] - the returned HDCP protection status
 *
 *  Returns       : OK / ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS HDTVGetAVPortHDCPStatus(AV_PORT port, HDCP_STATUS *cp_status)
{

    STATUS status = OK;
    HDCP_STATE_EX xmit_state;
    HDISHIM_HDCP_VER hdcp_ver;
    USHORT bstatus;
    BOOLEAN copy_protected;

    DEVICE_NO decoder=GetDefaultContextDecoder();
    if (cp_status != NULL)
    {
        /* Check that the information is available */
        if (port == RGBHV || port == YPrPb || port == SD)
        {
            /* HDCP doesn't apply to Component or SD ports */
            status = ILLEGAL_PARAMETER;
        }
        else
        {

            status = HDISHIM_GetHDCPStatusXtEx(decoder,
                                        port,
                                        &xmit_state,
                                        &bstatus,
                                       &copy_protected,
                                       &hdcp_ver);

            if (status == OK)
            {
                HDTV_DBG((MW_LOG_DEBUG, "HDTVGetAVPortHDCPStatus",
                          "<HDCP>: xmit_state=%d, bstatus=%04X, copy_protected=%d",
                          xmit_state, bstatus, copy_protected));

                if (ConvertHDCPStateToStatus(xmit_state, hdcp_ver, cp_status) != OK)
                {
                    status = ERROR;
                }
            }
            else
            {
                status = ERROR;
            }

        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : HDTVSetPrefModes
 *  Description   : Sets the preferred modes from the EPG
 *
 *  Parameters    : port [in] - the port for which to set the preferred modes
 *                  num_video_modes [in] - the number of preferred video modes
 *                  user_video_modes[in] - array of preferred video modes
 *
 *  Returns       : OK / ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS HDTVSetPrefModes(AV_PORT           port,
                        USHORT            num_video_modes,
                        const VIDEO_MODE *user_video_modes)
{
    STATUS status = OK;
    UBYTE i;

    if ((user_video_modes != NULL) &&
        (num_video_modes <= MAX_USER_VIDEO_MODES) &&
        (num_video_modes != 0))
    {
        /* Store the user supplied video modes */
        for (i = 0; i < num_video_modes; i++)
        {
            f_av_port_info[port].pref_video_modes[i].resolution = user_video_modes[i].resolution;
            f_av_port_info[port].pref_video_modes[i].refresh_rate = user_video_modes[i].refresh_rate;
        }

        /* Store the number of preferred modes */
        f_av_port_info[port].num_pref_video_modes = (UBYTE)num_video_modes;
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    return status;

}

/*******************************************************************************
 *
 *  Function Name : HDTVGetVideoModeCount
 *  Description   :
 *
 *  Parameters    : port [in] - the port to query the video mode count from
 *
 *  Returns       : OK / ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS HDTVGetVideoModeCount(AV_PORT port, USHORT *mode_count)
{
    STATUS status = OK;

    if (port < (AV_PORT)MAX_AV_PORTS)
    {
        *mode_count = (USHORT)f_av_port_info[port].num_video_modes;
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : HDTVGetVideoMode
 *  Description   : Gets the video mode from the specified port
 *
 *  Parameters    : port [in] - the port to get a video mode for
 *                  mode_number [in] - the index of the mode in the internal list
 *                  video_mode [out] - the returned video mode
 *
 *  Returns       : OK / ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS HDTVGetVideoMode(AV_PORT port,
                                USHORT mode_number,
                                VIDEO_MODE_EXT *video_mode)
{

    STATUS status = OK;

    if (mode_number < MAX_VIDEO_MODES && video_mode != NULL)
    {
        *video_mode = f_av_port_info[port].video_modes[mode_number];
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : HDTVSetResolutionPriorities
 *  Description   : Sets the priorities for resolution
 *
 *  Parameters    : port [in] - the port to set the priorities for
 *                  input_resolution [in] - the input resolution to set priorities for
 *                  res_priorities [in] - array of prioritised alternative resolutions
 *
 *  Returns       : OK / ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS HDTVSetResolutionPriorities(AV_PORT port,
                                        DISPLAY_RESOLUTION input_resolution,
                                        const RESOLUTION_PRIORITIES *res_priorities)
{
    STATUS status = OK;
    UBYTE i;

    if (res_priorities != NULL && port < (AV_PORT)MAX_AV_PORTS)
    {
#ifdef HDTV_DEBUG
        /* Display the resolution priorities */
        DISPLAY_RESOLUTION_DEF res;
        /*lint -save -e534  Ignore the return value */
        GetDisplayResolutionDef(input_resolution, &res);
        /*lint -restore */
        HDTV_DBG((MW_LOG_DEBUG, "HDTVSetResolutionPriorities", "Resolution priorities for %dx%d%c",
                 res.horizontal, res.vertical, res.interlaced ? 'i' : 'p'));
#endif

        /* check the resolution list before storing them. */
        for (i = 0; i < MAX_ALT_RESOLUTIONS; i ++)
        {
            if ((res_priorities->resolution[i] >= MAX_DISPLAY_RESOLUTIONS) ||
                (res_priorities->resolution[i] == DR_PASS_THROUGH))
            {
                HDTV_DBG((MW_LOG_ERROR, "HDTVSetResolutionPriorities",
                          "\t ERROR: Unrecognised display resolution (%u), aborting...",
                          res_priorities->resolution[i]));
                status = ILLEGAL_PARAMETER;
                break;
            }
        }

        if (status == OK)
        {
            for (i = 0; i < MAX_ALT_RESOLUTIONS; i ++)
            {
#ifdef HDTV_DEBUG
                GetDisplayResolutionDef(res_priorities->resolution[i], &res); /*lint !e534 */
                HDTV_DBG((MW_LOG_DEBUG, "HDTVSetResolutionPriorities",
                          "\t %dx%d%c", res.horizontal, res.vertical, res.interlaced ? 'i' : 'p'));
#endif

                /* Copy the resolution priority list */
                f_av_port_info[port].res_priorities[input_resolution].resolution[i] =
                                                res_priorities->resolution[i];

            }
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : HDTVGetAVPortDiagnostics
 *  Description   : Returns a port diagnostics structure
 *
 *  Parameters    : port [in] - the port on which to get diagnostic info
 *                  diagnostics [out] - diagnostic information for the port
 *
 *  Returns       : OK / ILLEGAL_PARAMETER
 *
 ******************************************************************************/
 /*CQ:1277469:PIP Enabling multiple decoder based component control*/
STATUS HDTVGetAVPortDiagnostics(DEVICE_NO decoder, AV_PORT port, AV_PORT_DIAGS *diagnostics)
{
    STATUS status = OK;

    if (diagnostics != NULL && port < (AV_PORT)MAX_AV_PORTS)
    {
        /* Port type has already been assigned in the calling function */

        PORT_DIAGS_DVI_HDMI *diags = &(diagnostics->port.dvi_hdmi);
        DISPLAY_RESOLUTION_DEF res = {0};
        REFRESH_RATE_DEF ref = {0};
        status = GetDisplayResolutionDef(f_av_port_info[port].current_video_mode.resolution, &res);
        if (status == OK)
        {
            status = GetRefreshRateDef(f_av_port_info[port].current_video_mode.refresh_rate, &ref);
        }

        if (status == OK)
        {

            /* Need to determine the following HDCP states
            1. No-HDCP or HDCP-compliant -- DI-EXT???
            2. No connection (easy), not a repeater, is a repeater (not easy)
            */
            if (f_av_port_info[port].connected)
            {
                /* we don't support repeaters for the time being, so... */
                diags->connection_status = DEVICE_CONNECTED_NOT_REPEATER;
            }
            else
            {
                diags->connection_status = DEVICE_NOT_CONNECTED;
            }

            diags->hdcp_enabled = f_av_port_info[port].hdcp_enabled;

            if (diags->hdcp_enabled)
            {
                diags->sink_status = COMPLIANT_HDCP_DEVICE;
            }
            else
            {
                diags->sink_status = NON_HDCP_DEVICE;
            }

            diags->video_horizontal_lines = res.horizontal;
            diags->video_vertical_lines = res.vertical;

            diags->video_scan_rate = (UBYTE)(ref.refresh_rate_x_100 / ONE_HUNDERED);

            diags->video_aspect_ratio = f_av_port_info[port].aspect_ratio;
            diags->video_progressive = !res.interlaced;
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
    return status;
}


/*******************************************************************************
 *
 *  Function Name : HDTVGetAnalogueResolution
 *  Description   : Returns CA display resolution
 *
 *  Parameters    : void
 *
 *  Returns       : analog display resolution
 *
 ******************************************************************************/
 /*CQ:1277469:PIP Enabling multiple decoder based component control*/
CA_DISPLAY_RESOLUTION HDTVGetAnalogueResolution(DEVICE_NO decoder)
{
    CA_DISPLAY_RESOLUTION analogue_display_resolution;
    BOOLEAN               port_enabled;
    VIDEO_MODE            mode;

    /* If the analogue component output is not active or there is some other
     * problem then return a default value of SD only (480i) as there is always a SD
     * output.
     */
    analogue_display_resolution = CA_RESOLUTION_SD_ONLY;

    /* first check to see if component output is active */
    if (HDTVQryPortAvailable(YPrPb))
    {
        if ((HDTVGetPortEnabled(YPrPb, &port_enabled) == OK) &&
            (port_enabled == TRUE))
        {
            /* Get the component resolution information */
            if (HDTVGetResolution(decoder, YPrPb, &mode) == OK)
            {
                analogue_display_resolution = ConvertResolutionToCAresolution(mode.resolution);
            }
        }
    }

    return analogue_display_resolution;

}

/*******************************************************************************
 *
 *  Function Name : HDTVCheckAndAcquirePortInfo
 *  Description   : Checks validity of port information, and requests new info
 *                  if (a) it's invalid and (b) it's available (i.e. DVI/HDMI)
 *
 *  Parameters    : port [in] - the port on which to get port information
 *
 *  Returns       : TRUE if information is available
 *                  FALSE if no info is available - Triggers E-EDID acquisition for HDMI/DVI
 *
 ******************************************************************************/
BOOLEAN HDTVCheckAndAcquirePortInfo(AV_PORT port)
{
    BOOLEAN result = FALSE;
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder=GetDefaultContextDecoder();

    if (f_av_port_info[port].enabled == TRUE)
    {
        if ((port != HDMI && port != DVI) || f_av_port_info[port].EEDID_acquisition_attempted)
        {
            /* This is the case if
                - the port is SD or component, OR
                - the port is HDMI/DVI and E-EDID had been successfully acquired, OR
                - HDMI/DVI but E-EDID failed to be acquired and populated with defaults */

            result = TRUE;
        }
        else
        {
            /* Kick off a request for the E-EDID information if we're not already acquiring it */
            if (f_acquiring_eedid == FALSE)
            {
                HDTV_DBG((MW_LOG_NOTICE, "HDTVCheckAndAcquirePortInfo",
                          "E-EDID INFORMATION INVALID - ACQUIRING..."));

                /* Ignore the result - we can't do anything with it anyway */
                AcquireEEDIDBlocks(f_av_decoder_info[decoder].decoder_id, port); /*lint !e534 */
            }
        }
    }

    return result;

}


/*******************************************************************************
 *
 *  Function Name : ActionHDTVEEdidTimer
 *  Description   : Handles the timeout of the EEDID timer
 *
 *  Parameters    : payload is ignored
 *
 *  Returns       : OK
 *
 ******************************************************************************/
STATUS ActionHDTVEEdidTimer(void *payload)
{
    payload = payload;  /*remove PCLINT warning 715*/
    /* This means that the first E-EDID block wasn't received in time */
    HDTV_DBG((MW_LOG_NOTICE, "ActionHDTVEEdidTimer", "E-EDID Acquisition Failure"));

    /* if timer id is valid then proceed */
    if(f_eedid_timer_id != INVALID_TIMER_ID)
    {
        /* Assign invalid timer ID */
        f_eedid_timer_id = INVALID_TIMER_ID;

        /* Load the port info with default information and indicate that the
           information is valid - this will stop issues with not being
           able to acquire information from E-EDID enabled ports */

        f_av_port_info[f_EEDID_port].num_video_modes = 0;

        /* This information is valid - best we can do if we can't get the real stuff */
        f_av_port_info[f_EEDID_port].EEDID_acquisition_attempted = TRUE;

        /* Also, ensure that the acquisition is labelled as NOT in progress */
        f_acquiring_eedid = FALSE;
    }
    return OK;
}


/*******************************************************************************
 *
 *  Function Name : ActionHDTVHdcpTimer
 *  Description   : Handles the timeout of the HDCP timer
 *
 *  Parameters    : payload is ignored
 *
 *  Returns       : OK
 *
 ******************************************************************************/
STATUS ActionHDTVHdcpTimer(void *payload)
{
    SVM_PL_NETFLIX_BLOCK hdcp_payload;
    PL_CONTENT_PROTECTION_STATUS protection_status;
    HDI_STATUS hdi_status;
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder=GetDefaultContextDecoder();

    payload = payload;  /*remove PCLINT warning 715*/
    /* if timer id is valid then proceed */
    if(f_hdcp_timer_id != INVALID_TIMER_ID)
    {
        /* Assign invalid timer ID */
        f_hdcp_timer_id = INVALID_TIMER_ID;
        /* check the port is enabled and connected */
        if (f_av_port_info[HDMI].connected == TRUE &&
            f_av_port_info[HDMI].enabled == TRUE)
        {
            /* check that we haven't had an HDCP_OK event since the timer fired. */
            if (f_av_port_info[HDMI].hdcp_enabled == FALSE ||
                f_av_port_info[HDMI].hdcp_support == FALSE)
            {
                /* if attempts == 2 and we did not receive content protection status from HDI then
                 * only we can constrain image and post event to application, otherwise just try
                 * for reauthentication
                 */
                if (++f_hdcp_attempts == HDCP_ATTEMPTS_BEFORE_ERROR && hdcp_timer_try_to_authenticate_only != TRUE)
                {
                    /* this case will come when we don't get any status from HDI, now we can
                     * assume that hdcp is not supported, so we can contrain the image and post
                     * hdcp not supported message to application
                     */

                    if(f_hdcp_netflix_best_effort == FALSE)
                    {
                        f_av_port_info[HDMI].hdcp_support = FALSE;
                        f_hdcp_failed = TRUE;
                        f_hdmi_hdcp_status = HDCP_RX_NO_HDCP_SUPPORT;
                        if(!f_hdcp_enabled_from_nonts)
                        {
                            /* hdcp not supported so constrain the image */
                            HDTVConstrainHDImage(decoder,
                                                    HDMI,
                                                    TRUE);
                            /*CQ 971485 - constraining only HDMI port*/
                            protection_status.port = HDMI_AV_PORT;
                            protection_status.status = HDCP_RX_NO_HDCP_SUPPORT;

                            OSQEasyPost(&protection_status,
                                    sizeof(protection_status),
                                    APP_EV_QUEUE,
                                    SVM_TASK,
                                    APP_TASK,
                                    EV_HDCP_STATUS);

                            HDTV_DBG((MW_LOG_DEBUG, "ActionHDTVHdcpTimer",
                                    "Posting HDCP status %d to Application", protection_status.status));
                        }
                    }
                    else
                    {
                        /*Netflix BestEffort hdcp was not engaged,so disable hdcp */
                        hdcp_payload.hdcp_enable = 0;
                        /* marking best effort in payload ensures f_hdcp_netflix_best_effort is maintained same.*/
                        hdcp_payload.isBestEffort=TRUE;
                        OSQEasyPost(&hdcp_payload,
                                sizeof(SVM_PL_NETFLIX_BLOCK),
                                SVM_EV_QUEUE,
                                SVM_TASK,
                                SVM_TASK,
                                SVM_EV_NETFLIX_COPY_PROTECTION);
                    }
                }

                if (f_hdcp_attempts == HDCP_ATTEMPTS_BEFORE_ERROR)
                {
                    /* this case will come when we get continous CP failure from HDI.
                     * So notify PAL about error
                     */
#ifdef ENABLE_DRM_SUPPORT
#ifdef ENABLE_SUPPORT_CDM_v15
                    sendDRMHDCPStatus(HDI_HDCP_RX_NO_HDCP_SUPPORT, 0, FALSE, FALSE);
#elif defined(ENABLE_PAL_SUPPORT)
                    sendPALHDCPStatus(HDI_HDCP_RX_NO_HDCP_SUPPORT, 0, FALSE, FALSE);
#endif
#endif
#ifdef ENABLE_HTTP_PLAYER
                    sendPlayerHDCPStatus(HDI_HDCP_RX_NO_HDCP_SUPPORT, 0, FALSE, FALSE);
#endif /* ENABLE_HTTP_PLAYER */
                }
                /* This timer runs indefinitely, whilst HDCP authentication is still failing. */
                HDTVSetTimer(HDCP_TIMEOUT, SVM_EV_HDTV_HDCP_TIMER, &f_hdcp_timer_id);

                hdi_status = HDIEnableHDCPXt(decoder, HDMI);

                HDTV_DBG((MW_LOG_NOTICE, "ActionHDTVHdcpTimer",
                        "HDIEnableHDCPXt decoder %d port %d return status %u",
                        decoder, HDMI, hdi_status));

            }
        }
    }
    return OK;
}


/*******************************************************************************
 *
 *  Function Name : ActionCopyProtectionStatus
 *  Description   : Fired when the HDCP transmitter link-state changes
 *
 *  Parameters    : payload is ignored
 *
 *  Returns       : OK / ERROR
 *
 ******************************************************************************/
STATUS ActionCopyProtectionStatus(void *payload)
{
    SVM_PL_NETFLIX_BLOCK hdcp_payload;
    PL_CONTENT_PROTECTION_STATUS payload_out;
    HDISHIM_PL_COPY_PROTECTION_STATUS_XT *payload_in = (HDISHIM_PL_COPY_PROTECTION_STATUS_XT *)payload;
    HDI_HDCP_STATUS hdi_hdcp_status;
    HDI_STATUS hdi_status;
    STATUS status = ERROR;
    AV_PORT port;
    HDISHIM_HDCP_VER hdcp_protocol;
    BOOLEAN constrain_image, cancel_hdcp_timer, reauthenticate_hdcp;
    BOOLEAN cci_hdcp_enable = GetHDCPEnableData();
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder=GetDefaultContextDecoder();
    UBYTE restriction;
    hdi_hdcp_status = payload_in->status;
    port = payload_in->port_affected;
    hdcp_protocol= payload_in->hdcp_protocol;
#ifdef ENABLE_TEVEL_SENSOR
    MW_CLIENT_PL_HDCP_STATUS pl_hdcp_status;
#endif /* ENABLE_TEVEL_SENSOR */

    HDTV_DBG((MW_LOG_DEBUG, "ActionCopyProtectionStatus",
                "[HDI_PL_COPY_PROTECTION_STATUS_XT] status %d port %d cci_hdcp_enable %d  hdcp_protocol %d",
                hdi_hdcp_status, port, cci_hdcp_enable,hdcp_protocol));
    IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"[IEX_LOGGER]ActionCopyProtectionStatus", "port %d, hdi_hdcp_status %d hdcp_protocol %d", port, hdi_hdcp_status,hdcp_protocol));

    /* handle the events only when hdcp enabled in CCI and port is HDMI */
    if((cci_hdcp_enable == TRUE) && (port == (AV_PORT)HDMI))
    {
        if((FALSE == f_av_port_info[port].enabled) ||
            (FALSE == f_av_port_info[port].connected))
        {
            /* CQ100716
            ** Ignore any events from the driver in case HDMI is either unplugged
            ** or disabled.
            */

            /* cancel the timer */
            HDTVCancelTimer(&f_hdcp_timer_id);
            HDTV_DBG((MW_LOG_DEBUG, "ActionCopyProtectionStatus", "HDCP ignored as HDMI disabled/unplugged"));
            status = OK;
        }
        else
        {
            /*
            ** HDMI is plugged in and enabled.
            */
            payload_out.port = HDMI_AV_PORT;

            /* assign the values which will be set for most of the statuses */
            constrain_image = TRUE;
            cancel_hdcp_timer = TRUE;
            reauthenticate_hdcp = FALSE;
            f_av_port_info[port].hdcp_support = TRUE;
            f_hdcp_failed = TRUE;

            if((f_hdcp_netflix_best_effort == TRUE) && (hdi_hdcp_status != HDI_HDCP_OK))
            {
                /*
                ** Netflix BestEffort Policy applied when we are not able to Engage HDCP.
                */
                /* assign the values which will be set for most of the statuses */
                constrain_image = FALSE;
                /*calling the Netflix action handler with payload hdcp_enable =0 so as to disable the hdcp after trying for best effort*/
                /*Netflix BestEffort hdcp was not engaged,so disable hdcp */
                hdcp_payload.hdcp_enable = 0;
                /* marking best effort in payload ensures f_hdcp_netflix_best_effort is maintained same.*/
                hdcp_payload.isBestEffort=TRUE;
                OSQEasyPost(&hdcp_payload,sizeof(SVM_PL_NETFLIX_BLOCK),SVM_EV_QUEUE,
                                              SVM_TASK,SVM_TASK,SVM_EV_NETFLIX_COPY_PROTECTION);
            }
            else
            {
                switch (hdi_hdcp_status)
                {
                    /* copy protection is ok, so canel the timer and remove the constrained image */
                    case HDI_HDCP_OK:
                    {
                        f_av_port_info[port].hdcp_enabled = TRUE;
                        f_av_port_info[port].hdcp_status = hdi_hdcp_status;
                        f_av_port_info[port].hdcp_version = hdcp_protocol;
                        f_av_port_info[port].hdcp_previously_authenticated = TRUE;
                        f_hdcp_failed = FALSE;

                        restriction = GetHDCPRestriction(hdcp_protocol);
                        if (restriction == HDCP_FAILURE_RESTRICT_VIDEO_DOWNSCALE)
                        {
                            /* Downscale the resolution to 1080i KARTS */

                            f_av_port_info[port].downscaled_mode.resolution = DR_1920X1080I;
                            f_av_port_info[port].downscaled_mode.refresh_rate = RF_PASS_THROUGH;
                            f_av_port_info[port].downscale_enabled = TRUE;


                            if (f_av_port_info[port].current_video_mode.resolution > DR_1920X1080I)
                            {
                                HDTVSetResolution( decoder, port, f_av_port_info[port].downscaled_mode,FALSE);
                            }


                        constrain_image = FALSE;
                    }
                        else if (restriction == HDCP_FAILURE_RESTRICT_VIDEO_CONSTRAIN)
                        {
                            f_av_port_info[port].downscale_enabled = FALSE;
                            constrain_image = TRUE;
                        }
                        else
                        {
                            f_av_port_info[port].downscale_enabled = FALSE;
                        constrain_image = FALSE;
                    }
                    }
                    break;

                    /* authentication failed, try for reauthentication and enable constrain image */
                    case HDI_HDCP_AUTHENTICATE_ERROR:
                    case HDI_HDCP_RX_BKSV_ERROR:
                    case HDI_HDCP_TX_AKSV_ERROR:
                    case HDI_HDCP_RX_BKSV_REVOKED:
                    case HDI_HDCP_REPEATER_AUTHENTICATE_ERROR:
                    case HDI_HDCP_NO_AUTHENTICATED_LINK:
                    case HDI_HDCP_LINK_FAILURE:
                    case HDI_HDCP_RX_DEVICES_EXCEEDED:
                    case HDI_HDCP_REPEATER_DEPTH_EXCEEDED:

                    {
                        f_av_port_info[port].hdcp_enabled = FALSE;
                        f_av_port_info[port].hdcp_status = HDI_HDCP_AUTHENTICATE_ERROR;
                        f_av_port_info[port].hdcp_version = HDISHIM_HDCP_NOT_SUPPORTED;
                        reauthenticate_hdcp = TRUE;
                        cancel_hdcp_timer = FALSE;
                    }
                    break;

                    /* no need to try for reauthentication, cancel timer and enable constrain image */
                    case HDI_HDCP_NOT_ENOUGH_MEM:
                    case HDI_HDCP_REPEATER_FIFO_NOT_READY:
                    {
                        f_av_port_info[port].hdcp_enabled = FALSE;
                        f_av_port_info[port].hdcp_status = HDI_HDCP_AUTHENTICATE_ERROR;
                        f_av_port_info[port].hdcp_version = HDISHIM_HDCP_NOT_SUPPORTED;
                    }
                    break;

                    /* hdcp not supported by tv, no need to try for reauthentication, cancel timer and enable constrain image */
                    case HDI_HDCP_RX_NO_HDCP_SUPPORT:
                    {
                        f_av_port_info[port].hdcp_support = FALSE;
                        f_av_port_info[port].hdcp_enabled = FALSE;
                        f_av_port_info[port].hdcp_status = HDI_HDCP_RX_NO_HDCP_SUPPORT;
                        f_av_port_info[port].hdcp_version = HDISHIM_HDCP_NOT_SUPPORTED;
                    }
                    break;
                }
            }
            /* start hdcp reauthentication if required */
            if(reauthenticate_hdcp == TRUE)
            {
                /* if timer is not active then do reauthentication and start the timer */
                if (f_hdcp_timer_id == INVALID_TIMER_ID)
                {
                    HDTVSetTimer(HDCP_TIMEOUT, SVM_EV_HDTV_HDCP_TIMER, &f_hdcp_timer_id);
                    hdi_status = HDIEnableHDCPXt(decoder, port);

                    HDTV_DBG((MW_LOG_ERROR, "ActionCopyProtectionStatus",
                                "HDIEnableHDCPXt decoder %d port %d return status %d", payload_in->decoder, port, hdi_status));
                }
                /* timer should be active to do reauthenticarion */
                cancel_hdcp_timer = FALSE;
            }
            /* No reauthentication means, HDCP status is decided. So pass it to PAL */
            else
            {
#ifdef ENABLE_DRM_SUPPORT
#ifdef ENABLE_SUPPORT_CDM_v15
                sendDRMHDCPStatus(hdi_hdcp_status,hdcp_protocol,f_av_port_info[port].hdcp_enabled,FALSE);
#elif defined(ENABLE_PAL_SUPPORT)
                sendPALHDCPStatus(hdi_hdcp_status,hdcp_protocol,f_av_port_info[port].hdcp_enabled,FALSE);
#endif
#endif
#ifdef ENABLE_HTTP_PLAYER
                sendPlayerHDCPStatus(hdi_hdcp_status,hdcp_protocol,f_av_port_info[port].hdcp_enabled,FALSE);
#endif /* ENABLE_HTTP_PLAYER */
            }

            /* cancelling the timer if required */
            if (cancel_hdcp_timer == TRUE)
            {
                HDTVCancelTimer(&f_hdcp_timer_id);
            }

            /* constrain the image based on the copy protection status */
            if(!f_hdcp_enabled_from_nonts)
            {
                HDTVConstrainHDImage( decoder,port,constrain_image);
            }
            /*CQ971485*/
            /* converting the HDI HDCP status to HDCP status for application */
            if (ConvertHDIHDCPStatusToHDCPStatus(hdi_hdcp_status,
                                                    &payload_out.status) == OK)
            {
                /* once copy protection state is posted then we should not post event from hdcp timer, hdcp timer
                 * can try to reauthenticate only
                 */
                hdcp_timer_try_to_authenticate_only = (UBYTE)TRUE;

                /* Update the cache after conversion and before notifying to application. */
                f_hdmi_hdcp_status = payload_out.status;

                /* Post the API message */
                if(!f_hdcp_enabled_from_nonts)
                {
                    OSQEasyPost(&payload_out,
                                sizeof(PL_CONTENT_PROTECTION_STATUS),
                                APP_EV_QUEUE,
                                OSGetTaskID(),
                                APP_TASK,
                                EV_HDCP_STATUS);

                    HDTV_DBG((MW_LOG_DEBUG, "ActionCopyProtectionStatus",
                                "Posting HDCP status %d to Application", payload_out.status));
                }
            }
#ifdef ENABLE_TEVEL_SENSOR
            if (HDI_HDCP_OK == hdi_hdcp_status
                || HDI_HDCP_AUTHENTICATE_ERROR == hdi_hdcp_status
                || HDI_HDCP_RX_BKSV_ERROR == hdi_hdcp_status
                || HDI_HDCP_RX_BKSV_REVOKED == hdi_hdcp_status )
            {
                ConvertHDIHDCPStatusToHDCPStatus(hdi_hdcp_status, &pl_hdcp_status.hdcp_status);
                /*Post to MW Client*/
                (void)OSQEasyPost(&pl_hdcp_status, sizeof(pl_hdcp_status), MW_CLIENT_EV_QUEUE, OSGetTaskID(), MW_CLIENT_TASK, MW_CLIENT_EV_HDCP_STATUS);
                AP_MWC_DBG((MW_LOG_DEBUG,INS_FILE_LINE, "For Func3:", "Posted event=0x%X to MWC Data3=%d \n",MW_CLIENT_EV_HDCP_STATUS,pl_hdcp_status.hdcp_status));
            }
#endif  /* ENABLE_TEVEL_SENSOR */
        }
    }
    else
    {
        if((TRUE == f_av_port_info[port].enabled) ||
            (TRUE == f_av_port_info[port].connected))
        {
            /* We are NOT sending HDCP status to PAL/Player, as there is no CCI request
             * But make sure we cache it, so we can send in next CCI enable ie.,playback.
             */
            if(port == (AV_PORT)HDMI)
            {
                HDTV_DBG((MW_LOG_DEBUG, "ActionCopyProtectionStatus",
                            "Caching HDCP status"));
                f_av_port_info[port].hdcp_status = hdi_hdcp_status;
                f_av_port_info[port].hdcp_version = hdcp_protocol;
            }
        }
    }
    IEX_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"[IEX_LOGGER]ActionCopyProtectionStatus", "port %d, hdi_hdcp_status %d, return status=%d", port, hdi_hdcp_status, status));

    return status;
}


/*******************************************************************************
 *
 *  Function Name : HDTVResolutionChanged
 *  Description   : Called when the drivers indicate that there has been a change
 *                  in resolution or frame rate and updates the current resolution
 *                  if necessary.
 *
 *  Parameters    : resolution_changed   - TRUE if resolution has changed
 *                  frame_rate_changed   - TRUE if frame rate has changed
 *
 *  Returns       : None
 *
 ******************************************************************************/
 /*CQ:1277469:PIP Enabling multiple decoder based component control*/
 void HDTVResolutionChanged(DEVICE_NO decoder, BOOLEAN resolution_changed,
                            BOOLEAN frame_rate_changed)
{
    VIDEO_MODE mode;
    AV_PORT port;

    /* This applies to all ports */
    for (port = DVI; port <= SD; port ++)
    {
        /* has this port been enabled? */
        if (f_av_port_info[port].enabled == TRUE)
        {
            /* RESOLUTION */
            if (f_av_port_info[port].native_res == TRUE)
            {
                /* Need to re-evaluate the resolution */
                mode.resolution = DR_PASS_THROUGH;
            }
            else
            {
                /* Set the resolution to whatever the calling original function requested */
                mode.resolution = f_av_port_info[port].requested_video_mode.resolution;
            }

            /* REFRESH RATE */
            if (f_av_port_info[port].native_ref == TRUE)
            {
                /* Need to re-evaluate the refresh rate */
                mode.refresh_rate = RF_PASS_THROUGH;
            }
            else
            {
                /* Set the refresh rate to whatever the calling original function requested */
                mode.refresh_rate = f_av_port_info[port].requested_video_mode.refresh_rate;
            }

            /* changes to resolution do not affect the SD port */
            /* HDTVSetResolution should get called only for HD render */
            if((port != SD) && (RGBHV != port) && (HDTVQryPortAvailable(port)))
            {
                /* only change if resolution has changed and native mode is on or
                 * if there has been a change in frame rate
                 */
                /* ULive02062106: In case of FILM_MODE_PASSTHROUGH_SUPPORT feature
                 * if user has selected film mode(1080P 24Hz) then always invoke
                 * HDTVSetResolution(). HDTVSetResolution() has a check to not set resolution
                 * if there is no change in resolution info.
                 */
                if (((resolution_changed == TRUE) &&  (f_av_port_info[port].native_res == TRUE)) ||
                    (frame_rate_changed == TRUE) || IsFilmModeSet(port))
                {
                    HDTVSetResolution(decoder, port, mode, FALSE);   /*lint !e534 */
                }
            }

        }
    }

}

/*******************************************************************************
 *
 *  Function Name : HDTVIsResolutionChangeRequired
 *  Description   : Called to confirm if resolution change is actually required when the drivers
 *                       indicate that there has been a change in resolution or frame rate.
 *               This function is added for film mode support feature where video plane disable
 *                       shall happen only when m/w is changing resolution.
 *
 *  Parameters    : resolution_changed   - TRUE if resolution has changed
 *                  frame_rate_changed   - TRUE if frame rate has changed
 *
 *  Returns       : resolution_change_required - TRUE if resolution shall change
 *
 ******************************************************************************/
 /*CQ 2375820 - TCH XH2S - Quick double video flashes after channel change or DCA*/
BOOLEAN HDTVIsResolutionChangeRequired(DEVICE_NO decoder)
{
    BOOLEAN  is_res_ref_rate_changed = FALSE;
#ifdef FILM_MODE_PASSTHROUGH_SUPPORT
    BOOLEAN  valid_resolution        = FALSE;
    VIDEO_MODE mode = {0};

    if (f_av_port_info[HDMI].enabled == TRUE)
    {

        CalculateResolutionInfoFromSource(decoder, &mode);

        if (mode.resolution == DR_PASS_THROUGH)
        {
            GetSourceVideoMode(decoder, &mode);
        }
        /* finally check if resolution change is needed to be done */
        if ( (f_av_port_info[HDMI].current_video_mode.resolution   != mode.resolution)   ||
             (f_av_port_info[HDMI].current_video_mode.refresh_rate != mode.refresh_rate) ||
             (f_av_port_info[HDMI].resolution_init == FALSE) )
        {
              is_res_ref_rate_changed = TRUE;
        }
    }
#endif /* FILM_MODE_PASSTHROUGH_SUPPORT */
    return (is_res_ref_rate_changed);
}

#ifdef AR_BACKWARD_COMPATIBILITY
#ifdef ENABLE_CENTER_CUT_MODE
/*******************************************************************************
 *
 *  Function Name : DisableCenterCutMode
 *  Description   : This function used for Disabling Center cut mode.
 *                  (setting input window to full screen)
 *
 *  Parameters    : None
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
 /*CQ:1277469:PIP Enabling multiple decoder based component control*/
void DisableCenterCutMode(DEVICE_NO decoder)
{
    /* disabling input window */
    (void)HDIEnableHDIOVideoWindowsXt(decoder, SD, FALSE, GFX_IsVideoOutputWindowEnabled());

    /* setting input window to full screen */
    (void)HDISetHDInputVideoWindowXt(decoder, SD, 0, 0, FULL_WIDTH, FULL_HEIGHT);
}

/*******************************************************************************
 *
 *  Function Name : EnableCenterCutMode
 *  Description   : This function used for setting center cut mode.
 *
 *  Parameters    : None
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
 /*CQ:1277469:PIP Enabling multiple decoder based component control*/
void EnableCenterCutMode(DEVICE_NO decoder)
{
    /* set input window with center cut values */
    (void)HDISetHDInputVideoWindowXt(decoder, SD, HORIZ_12_5_PERCENT, 0, WIDTH_75_PERCENT, FULL_HEIGHT);

    /* disable all bars */
    (void)HDIEnableHDLetterPillarboxXt(decoder, SD, FALSE, FALSE);
    (void)HDIEnableLetterboxModeXt(decoder, FALSE);
    (void)GFX_SetPillarLetterBoxBars(FALSE);

    /* enable input window */
    (void)HDIEnableHDIOVideoWindowsXt(decoder, SD, TRUE, GFX_IsVideoOutputWindowEnabled());
}


/*******************************************************************************
 *
 *  Function Name : HandleCenterCutMode
 *  Description   : Center cut mode applied only if display mode is center cut,
 *                  source video is 16:9 and TV_type selected is 4:3,
 *                  if either of condition doesn't satisfy input window is set
 *                  to full screen.
 *
 *  Parameters    : None
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void HandleCenterCutMode(void)
{
    VIDEO_STATUS video_status;
    TV_ASPECT_RATIOS display_type;
    DISPLAY_MODE display_mode;
    /* CQ 689874 - [Astro] - Flicker for a while in quarter screen area
       Introduced this variable to disable the center cut mode only if
       earlier center cut mode is enabled */
    static USHORT is_centercut = (USHORT)FALSE;
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder;
    decoder=GetDefaultContextDecoder();

    /* get display type */
    (void)GetNvDisplayType(&display_type);

    /* get current display mode */
    GetCurrentDisplayMode(&display_mode);

    /* get current status of video decoder (video is 16:9 or 4:3) */
    (void)HDIGetVideoStatusXt(decoder, &video_status);
    /*
     * applying center cut mode on channel change flow
     * only if display_mode is center cut, video is 16:9 and TV_type is 4:3
     */
    if ((display_mode == CENTER_CUT_MODE) &&
        (video_status.pel_aspect_ratio == AR16_9) &&
        (display_type == TV_4_3)
        /* This below condition check is added for not to apply center cut mode,
         * when channel change is done in pig window.
         * if GFX_IsVideoOutputWindowEnabled() is FALSE, Video is in Full Screen,
         * if its TRUE, Video is in pig window.
         */
        && (GFX_IsVideoOutputWindowEnabled() == FALSE)
        )
    {
        /* center cut mode applied */
        EnableCenterCutMode(decoder);
        is_centercut= (USHORT)TRUE;
    }
    else if (TRUE == (BOOLEAN)is_centercut)
    {
        /* disabling input window and setting input window to full screen */
        DisableCenterCutMode(decoder);
        is_centercut=(USHORT)FALSE;
    }
}
#endif /*ENABLE_CENTER_CUT_MODE*/


/*******************************************************************************
 *
 *  Function Name : HDTVAspectRatioChanged
 *  Description   : Called when the drivers indicate that there has been an
 *                  aspect ratio change.
 *
 *  Parameters    : None
 *
 *  Returns       : Nothing
 *
 ******************************************************************************/
void HDTVAspectRatioChanged(void)
{
    AV_PORT port;
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder=GetDefaultContextDecoder(); /* This will be presently for main decoder */

#ifdef ENABLE_CENTER_CUT_MODE
    HandleCenterCutMode();
#endif /*ENABLE_CENTER_CUT_MODE*/

    /* This applies to all ports */
    for (port = DVI; port <= SD; port ++)
    {
        /* has this port been enabled? */
        if (f_av_port_info[port].enabled == TRUE)
        {
            /* 1277391 */
            if((SD != port) && (RGBHV != port))
            {
                HDTVSetDisplayFormat(decoder,port, f_av_port_info[port].display_mode); /*lint !e534 */
            }
        }
    }

}
#endif /* AR_BACKWARD_COMPATIBILITY */
/*******************************************************************************
 *
 *  Function Name : AcquireEEDIDBlocks
 *  Description   : Start the (asynchronous) acquisition process for E-EDID blocks
 *                  by initialising necessary variables and requesting first block
 *
 *  Parameters    : decoder [in] - the decoder number (for A3, always 0)
 *                  port [in] - the port type to acquire info for
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS AcquireEEDIDBlocks(DEVICE_NO decoder, AV_PORT port)
{
    STATUS status = OK;

    /* Start the acquisition of E-EDID blocks.  This is an event-driven process with
       a timeout.  This function requests E-EDID block 0 (EDID Base Block). */

    if ((port == (AV_PORT)HDMI || port == (AV_PORT)DVI) && port < (AV_PORT)MAX_AV_PORTS)
    {
        if (!f_acquiring_eedid)
        {
            f_acquiring_eedid = TRUE;

#ifdef HDTV_DEBUG
            /*CQ:1277469:PIP Enabling multiple decoder based component control*/
            if (!f_av_decoder_info[decoder].valid)
            {
                HDTV_DBG((MW_LOG_WARNING, "AcquireEEDIDBlocks",
                          "Unexpected Event: The decoder (%d on %d) not yet initialised!",
                          decoder, port));
            }

            if (decoder != f_av_decoder_info[decoder].decoder_id)
            {
                HDTV_DBG((MW_LOG_WARNING, "AcquireEEDIDBlocks",
                          "UNEXPECTED DECODER: Set up for decoder %d, requesting EEDID blocks from %d",
                          f_av_decoder_info[decoder].decoder_id, decoder));
            }
#endif

            /* Store the port that the information is beign acquired for */
            f_EEDID_port = port;

            /* Store the decoder that the information is beign acquired for */
            f_EEDID_decoder = decoder;

            /* Clear the EEDID attempted flag - the information is being acquired... */
            f_av_port_info[f_EEDID_port].EEDID_acquisition_attempted = FALSE;

            /* Clear the block map structure and set the pointer to 0: this is
               required so if there is no block map, this is the last block requested */

            memset(f_block_map, 0, BLOCK_MAP_DATA_LENGTH);  /*lint !e534 */
            f_block_map_index = 0;

            /* Clear the value of number of block map data available */
            f_no_of_block_map = 0;

            /* Clear the Number of EDID Extension Blocks Available */
            f_no_of_edid_extn_blocks = 0;

            /* Set up the video mode storage */
            f_vm_standard.num_video_modes = 0;
            f_vm_detailed.num_video_modes = 0;
            f_vm_short.num_video_modes = 0;

            /* Set the number of video modes to 0 to start with */
            f_av_port_info[f_EEDID_port].num_video_modes = 0;


            /* Set up the audio mode storage */
            f_am_short.num_audio_modes = 0;

            /* Free EDID Block Cache if already allocated */
            if (f_av_port_info[f_EEDID_port].edid_block != NULL)
            {
                APIPseudoFree(f_av_port_info[f_EEDID_port].edid_block);
                f_av_port_info[f_EEDID_port].edid_block = NULL;
                f_av_port_info[f_EEDID_port].edid_block_size = 0;
            }
            f_av_port_info[f_EEDID_port].edid_block = APIPseudoMalloc(MAX_EDID_SIZE_IN_BYTES);
            f_av_port_info[f_EEDID_port].edid_block_size = 0;

            HDTV_DBG((MW_LOG_DEBUG, "AcquireEEDIDBlocks", "Acquiring decoder=%d, port=%d, block=%d",
                      decoder,
                      f_EEDID_port, 0));

            HDTVCancelTimer(&f_eedid_timer_id);

            /* Use a specific timer function to abstract from Core */
            HDTVSetTimer(EEDID_TIMEOUT, SVM_EV_HDTV_EEDID_TIMER, &f_eedid_timer_id); /*lint !e534 */ /* 1 second */

            status = HDIGetEEDIDBlockXt(decoder, f_EEDID_port, 0); /*lint !e534 */

            /* check return status, if call failed then we should unset the global. */
            if (status != OK)
            {
                f_acquiring_eedid = FALSE;
                HDTVCancelTimer(&f_eedid_timer_id);

                HDTV_DBG((MW_LOG_DEBUG, "AcquireEEDIDBlocks", "Failed to get EEDID block"));
            }
        }
#ifdef HDTV_DEBUG
        else
        {
            HDTV_DBG((MW_LOG_DEBUG, "AcquireEEDIDBlocks", "Already acquiring E-EDID!"));
        }
#endif
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : ActionHandleEEDIDBlock
 *  Description   : Parses an E-EDID block passed up from the drivers
 *
 *  Parameters    : payload containing pointer to block and length
 *
 *
 *  Returns       : None
 *
 ******************************************************************************/
STATUS ActionHandleEEDIDBlock(void *payload)
{
    UBYTE i=0;
#ifdef HDTV_EEDID_DEBUG
    UBYTE j=0;
#endif
    VIDEO_MODE_EXT vid_mode;        /* Temporary */
    EDID_SAD aud_mode;        /* An SAD */
    SVM_PL_EEDID_BLOCK *eedid_block = (SVM_PL_EEDID_BLOCK*)payload;
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder=GetDefaultContextDecoder();
    /* The Block Number of the Next EDID Extn Block to be requested */
    UBYTE next_edid_extn_block_number = INVALID_EDID_BLOCK_NUMBER;

    /* Stop the E-EDID Watchdog Timer running */
    HDTVCancelTimer(&f_eedid_timer_id);

    /* Handle the block depending on the type */

    HDTV_DBG((MW_LOG_DEBUG, "ActionHandleEEDIDBlock", "Block Length is %d bytes", eedid_block->block_length));
    HDTV_DBG((MW_LOG_DEBUG, "ActionHandleEEDIDBlock", "E-EDID Block Tag is %02X", eedid_block->block[0]));

#ifdef HDTV_EEDID_DEBUG
    printf ("UBYTE Block[] = {"); /*lint !e534 */
    for (i = 0; i < 128; i +=8)
    {
        for (j = i; j < i+8; j ++)
            printf ("0x%02X, ", eedid_block->block[j]); /*lint !e534 */

        printf ("\n                 "); /*lint !e534 */
    }
    printf ("};\n");
#endif

    if (f_av_port_info[f_EEDID_port].edid_block != NULL)
    {
        if (f_av_port_info[f_EEDID_port].edid_block_size + eedid_block->block_length <=
            MAX_EDID_SIZE_IN_BYTES)
        {
            memcpy(&(f_av_port_info[f_EEDID_port].edid_block[f_av_port_info[f_EEDID_port].edid_block_size]),
                   eedid_block->block, eedid_block->block_length);
            f_av_port_info[f_EEDID_port].edid_block_size += eedid_block->block_length;
        }
        else
        {
            HDTV_DBG((MW_LOG_WARNING, "ActionHandleEEDIDBlock", "EDID Cache insufficient. Max Size: %d, Current size: %d, New Block Size: %d",
                                      MAX_EDID_SIZE_IN_BYTES, f_av_port_info[f_EEDID_port].edid_block_size, eedid_block->block_length));
        }
    }

    if (EDID_CheckBlockChecksum(eedid_block->block))
    {
        switch(eedid_block->block[0])
        {
            case EDID_TAG:
            {
                EDID_BLOCK *block = (EDID_BLOCK *)(void*)eedid_block->block;
                EDID_STANDARD_TIMING standard_timing[8];
                EDID_DETAILED_TIMING detailed_timing;
                /* RSM UBYTE no_of_detailed_blocks;*/

                HDTV_DBG((MW_LOG_DEBUG, "ActionHandleEEDIDBlock", "EDID Block\n")); /*lint !e534 */

                /*************************************************/
                /* **** Extract the Established Video Modes **** */
                /*************************************************/

                /* Established timing modes are not supported for DirecTV */


                /**********************************************/
                /* **** Extract the Standard Video Modes **** */
                /**********************************************/

                EDID_DecodeStdTimingIDs(block, standard_timing);
                for (i = 0; i < 8; i ++)
                {
                    /* 8 modes are available, but some may be unused (so valid == FALSE) */
                    if (standard_timing[i].valid)
                    {
                        if (StandardVidDescToVideoMode(&standard_timing[i], &vid_mode) == OK)
                        {
                            f_vm_standard.video_mode[f_vm_standard.num_video_modes++] = vid_mode;
                        }
                    }
                }

                /**********************************************/
                /* **** Extract the Detailed Video Modes **** */
                /**********************************************/

                /* In the base EDID block there are exactly 4 populated Detailed Timing blocks */
                for (i = 0; i < 4; i ++)
                {
                    /* Only use this if it is NOT a descriptor (i.e. it IS timing information) */
                    if (!EDID_QryDetailedTimingDesc(block->block.fields.detailed_timing_desc[i]))
                    {
                        /* Decode the detailed timing information blocks */
                        EDID_DecodeDetailedTiming(block->block.fields.detailed_timing_desc[i], &detailed_timing);

                        if (DetailedVidDescToVideoMode(&detailed_timing, &vid_mode) == OK)
                        {
                            f_vm_detailed.video_mode[f_vm_detailed.num_video_modes++] = vid_mode;

                            /* The first detailed mode is optimal */
                            if (f_vm_detailed.num_video_modes == 1)
                            {
                                f_vm_detailed.video_mode[0].optimal_mode = TRUE;
                            }
                        }
                    }
                }


                SvmExtractEEDIDName(eedid_block->block);
                EDID_Eisa3IDToString(block->block.fields.id_manufacturer_id, manufacturer);

                /* Extract Basic display parameters */
                f_basic_display_parameters.max_horiz_image_size = block->block.fields.max_horiz_image_size; /* block->block._buffer[21] */
                f_basic_display_parameters.max_vert_image_size = block->block.fields.max_vert_image_size; /* block->block._buffer[22] */

                /* The extension flag gives the Number of (optional) 128-byte EDID extension blocks to follow.*/
                /* If there are Extn Blocks, then request Block 1 */
                if (block->block.fields.extension_flag)
                {
                    /* Update the value of Number of EDID Extn blocks available */
                    f_no_of_edid_extn_blocks = block->block.fields.extension_flag;
                    HDTV_DBG((MW_LOG_DEBUG, "ActionHandleEEDIDBlock", "Total No of EDID EXT Blocks[%d]", f_no_of_edid_extn_blocks)); /*lint !e534 */

                    /* Request Block 1, which can either be used for Extension data if there is only one extension,
                                        otherwise block 1 is used as a block map */
                    HDIGetEEDIDBlockXt(f_av_decoder_info[decoder].decoder_id, f_EEDID_port, 1); /*lint !e534 */
                }
                else
                {
                    EEDIDBlockAcquisitionFinished();
                }
            }
            break;

            case EEDID_DIEXT_TAG:
            {
                /* For the moment, DI-EXT is not used to determine the HDCP status as it doesn't
                 seem to reliably inform us of the capability - e.g. a Sony KLM-23V TV does
                 not return any DI-EXT block, but DOES support HDCP (apparently) */

                DIEXT_BLOCK *block = (DIEXT_BLOCK *)(void*)eedid_block->block;
                DIEXT_FORMAT format;

                HDTV_DBG((MW_LOG_DEBUG, "ActionHandleEEDIDBlock", "DI-EXT")); /*lint !e534 */

                /* The only piece of information required from DI-EXT is the HDCP support */
                DIEXT_DecodeFormat(block, &format);

                /* Set the state to supported or unsupported */
                f_av_port_info[f_EEDID_port].hdcp_support = format.hdcp;

                HDTV_DBG((MW_LOG_DEBUG, "ActionHandleEEDIDBlock",
                            "DI-EXT: HDCP Support Flag: %d", f_av_port_info[f_EEDID_port].hdcp_support));

                /* Increment the Block Map Index */
                f_block_map_index ++;

                /* Get the Block Number of the Next EDID Extension Block */
                next_edid_extn_block_number = GetNextEDIDExtnBlockNumber();

                /* If Next EDID Extension Block Number is 0, then this is last EDID Extension Block */
                if (0 == next_edid_extn_block_number)
                {
                    EEDIDBlockAcquisitionFinished();
                }
                else
                {
                    /* Request the next block */
                    HDIGetEEDIDBlockXt(decoder, f_EEDID_port, (USHORT)next_edid_extn_block_number); /*lint !e534 */
                }
            }
            break;

            case EEDID_TIEXT_TAG:
            {
                TIEXT_BLOCK *block = (TIEXT_BLOCK *)(void*)eedid_block->block;
                const UBYTE *timing_desc[MAX_DESCRIPTORS_PER_TIEXT];
                UBYTE no_of_detailed_blocks;
                TIEXT_NATIVE_SUPPORT native_support;
                EDID_DETAILED_TIMING detailed_timing;

                HDTV_DBG((MW_LOG_DEBUG, "ActionHandleEEDIDBlock", "TI-EXT")); /*lint !e534 */

                /* TI-EXT Revision 3 contains Short Video Descriptors */
                if (block->block.fields.revision_no == 3)
                {
                    /* Contains Short Video Descriptors */
                    CEA_DATA_BLOCK_COLLECTION data_block_col;
                    TIEXT_DecodeCEADataBlock(block, &data_block_col);

                    /* Define the video modes */
                    for (i = 0; i < data_block_col.no_of_short_video_desc; i ++)
                    {
                        if (ShortVidDescToVideoMode(data_block_col.short_video_desc[i], &vid_mode) == OK)
                        {
                            f_vm_short.video_mode[f_vm_short.num_video_modes++] = vid_mode;
                        }
                    }

                    /* Define the audio modes */
                    for (i = 0; i < data_block_col.no_of_short_audio_desc; i ++)
                    {
                        if (ShortAudDescToAudMode(data_block_col.short_audio_desc[i], &aud_mode) == OK)
                        {
                            f_am_short.audio_mode[f_am_short.num_audio_modes++] = aud_mode;
                        }
                    }
                }

                /* TI-EXT Revision 2 and above contains Native Support Information */
                if (block->block.fields.revision_no >= 2)
                {
                    /* Decode the native information */
                    TIEXT_DecodeNativeByte(block, &native_support);
                }

                /* Get a set of pointers to the timing descriptor blocks */
                no_of_detailed_blocks = TIEXT_GetTimingBlocks(block, timing_desc);

                /* Define the video modes */
                for (i = 0; ( ( i < no_of_detailed_blocks ) && ( i < MAX_DESCRIPTORS_PER_TIEXT ) ); i ++)
                {
                    /* Decode the detailed timing information blocks */
                    EDID_DecodeDetailedTiming(timing_desc[i], &detailed_timing);

                    if (DetailedVidDescToVideoMode(&detailed_timing, &vid_mode) == OK)
                    {
                        f_vm_detailed.video_mode[f_vm_detailed.num_video_modes++] = vid_mode;
                    }
                }

                /* Increment the Block Map Index */
                f_block_map_index ++;

                /* Get the Block Number of the Next EDID Extension Block */
                next_edid_extn_block_number = GetNextEDIDExtnBlockNumber();

                /* If Next EDID Extension Block Number is 0, then this is last EDID Extension Block */
                if (0 == next_edid_extn_block_number)
                {
                    EEDIDBlockAcquisitionFinished();
                }
                else
                {
                    /* Request the next block */
                    HDIGetEEDIDBlockXt(decoder, f_EEDID_port, (USHORT)next_edid_extn_block_number); /*lint !e534 */
                }
            }
            svm_status = F_VM_SHORT_INIT;

            break;

            case EEDID_BLKMP_TAG:
            {
                HDTV_DBG((MW_LOG_DEBUG, "ActionHandleEEDIDBlock", "Block Map"));

                /* Copy the block map - info starts at index 1 and is 126 in length */
                memcpy(f_block_map, &eedid_block->block[BLOCK_MAP_DATA_START], BLOCK_MAP_DATA_LENGTH); /*lint !e534 */

                /* Increment the Number of Block Maps Available and Set the Block Map index to 0*/
                f_no_of_block_map ++;
                f_block_map_index = 0;

                /* Get the Block Number of the Next EDID Extension Block */
                next_edid_extn_block_number = GetNextEDIDExtnBlockNumber();

                /* If Next EDID Extension Block Number is 0, then this is last EDID Extension Block */
                if (0 == next_edid_extn_block_number)
                {
                    EEDIDBlockAcquisitionFinished();
                }
                else
                {
                    /* Request the next block */
                    HDIGetEEDIDBlockXt(decoder, f_EEDID_port, (USHORT)next_edid_extn_block_number); /*lint !e534 */
                }
            }
            break;

            default:
            {
                HDTV_DBG((MW_LOG_DEBUG, "ActionHandleEEDIDBlock", "Unknown Block Type (%02X)", eedid_block->block[0]));

                /* Increment the Block Map Index */
                f_block_map_index ++;

                /* Get the Block Number of the Next EDID Extension Block */
                next_edid_extn_block_number = GetNextEDIDExtnBlockNumber();

                /* If Next EDID Extension Block Number is 0, then this is last EDID Extension Block */
                if (0 == next_edid_extn_block_number)
                {
                    EEDIDBlockAcquisitionFinished();
                }
                else
                {
                    /* Request the next block */
                    HDIGetEEDIDBlockXt(decoder, f_EEDID_port, (USHORT)next_edid_extn_block_number); /*lint !e534 */
                }
            }
            break;
        }
    }
    else
    {
#ifdef HDTV_DEBUG
        /* Checksum failure */
        UBYTE total = 0;

        for (i = 0; i < 127; i ++)
        {
            total += eedid_block->block[i];
        }
        HDTV_DBG((MW_LOG_DEBUG, "ActionHandleEEDIDBlock", "Checksum (of next block) should be 0x%02X", 0x100-total));
#endif
    }

    /* Free EEDID block */
    APIPseudoFree(eedid_block->block);

    return OK;
}



/*******************************************************************************
 *
 *  Function Name : SvmExtractEEDIDName
 *  Description   : extracts information from the EEDID of the display, this is used to
 *                     extract the name and serial number from the eedid block
 *
 *  Parameters    : EEDID_DIAGS [out]: the structure for passing the EEDID diagnostics
 *
 *
 *  Returns       : void
 *
 ******************************************************************************/


void SvmExtractEEDIDName(UBYTE *eedid)
{

    LONG num_detailed_desc = 0;
    LONG offset = 0;

    for(num_detailed_desc = 0; num_detailed_desc < EDID_DETAILED_TIMING_BLOCKS; num_detailed_desc++)
    {
        /* Locate N th detailed descriptor block */
        offset = EDID_DETAILED_TIMING_BLOCK_START_OFFSET + (num_detailed_desc * EDID_DETAILED_TIMING_BLOCK_SIZE);

        /* Check whether detailed timing block is in descriptor mode */
        if ((eedid[offset] == 0x00) && (eedid[offset+1] == 0x00) && (eedid[offset+2] == 0x00))
        {


            HDTV_DBG((MW_LOG_DEBUG, "SvmExtractEEDIDName", "detailed timing check"));
            /* Check Monitor Serial number descriptor */
            if ((eedid[offset+3] == 0xFF) && (eedid[offset+4] == 0x00))
            {
                /* Monitor SL number string lenght is same as name length */
                strncpy (monitor_serial_number, (const char *)&(eedid[offset+5]), EDID_MONITOR_NAME_STRING_SIZE);

                monitor_serial_number[EDID_MONITOR_NAME_STRING_SIZE] = '\0';

                HDTV_DBG((MW_LOG_DEBUG, "SvmExtractEEDIDName",
                                        "serial number is %s", monitor_serial_number));
            }

            /* Check Monitor name descriptor */
            if (((eedid[offset+3] == 0xFC) || (eedid[offset+3] == 0xFE)) && (eedid[offset+4] == 0x00))
            {
                strncpy (monitor_name, (const char *)&(eedid[offset+5]), EDID_MONITOR_NAME_STRING_SIZE);

                monitor_name[EDID_MONITOR_NAME_STRING_SIZE] = '\0';

            }
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : SvmVideoModesPopulated
 *  Description   : extracts information from the EEDID of the display to check the
 *                     video  modes available
 *
 *  Parameters    : EEDID_DIAGS [out]: the structure for passing the EEDID diagnostics
 *
 *
 *  Returns       : void
 *
 ******************************************************************************/
void SvmVideoModesPopulated(EEDID_DIAGS *eedid)
{
    STATUS status = OK;
    VIDEO_MODES_SUPPORTED temp = {{{0,0}}, {0}, 0};

    eedid->vid_modes_supported->num_of_vid_modes = 0;

    do
    {
        /* Short Video Mode Descriptors */
        if (svm_status == F_VM_SHORT_INIT)
        {
            if (OK != GetUniqueVideoModes(&temp, &f_vm_short))
            {
                HDTV_DBG((MW_LOG_ERROR, "SvmVideoModesPopulated", "Failed to get Short Video Mode Descriptors"));
                status = ERROR;
                break;
            }
        }
        else
        {
            HDTV_DBG((MW_LOG_ERROR, "SvmVideoModesPopulated", "svm_status != F_VM_SHORT_INIT"));
            status = ERROR;
            break;
        }

        /* Detailed Video Mode Descriptors: Ignoring the failure */
        (void) GetUniqueVideoModes(&temp, &f_vm_detailed);

        /* Standard Video Mode Descriptors: Ignoring the failure */
        (void) GetUniqueVideoModes(&temp, &f_vm_standard);

    }while(FALSE);

    if (OK == status)
    {
        memcpy(eedid->vid_modes_supported, &temp, sizeof(temp));
    }
}

/*******************************************************************************
 *
 *  Function Name : GetUniqueVideoModes
 *  Description   : Copy the resolutions from video_mode_list to vid_modes_supported
 *                  by ignoring the repeated resolutions.
 *
 *  Parameters    : VIDEO_MODES_SUPPORTED [out]: Contains list of res. without duplicates in it
 *                  VIDEO_MODE_LIST [in]: input list of res. structure
 *
 *  Returns       : OK
 *                  ERROR -- incase of NULL args or empty input res.
 *
 ******************************************************************************/
STATUS GetUniqueVideoModes(VIDEO_MODES_SUPPORTED *vid_modes_supported, VIDEO_MODE_LIST *video_mode_list)
{
    STATUS status = OK;
    ULONG indx, vid_mode_index;
    BOOLEAN match_found = FALSE;

    if ((NULL != video_mode_list) &&
            (NULL != vid_modes_supported) &&
            (video_mode_list->num_video_modes > 0))
    {
        for(vid_mode_index = 0; vid_mode_index < MAX_VIDEO_MODES - vid_modes_supported->num_of_vid_modes; vid_mode_index++)
        {
            vid_modes_supported->supported[vid_modes_supported->num_of_vid_modes] = HDMI_VIDEO_MODE_NOT_SUPPORTED;

            if ((video_mode_list->video_mode[vid_mode_index].video_mode.refresh_rate != RF_PASS_THROUGH) &&
                    (video_mode_list->video_mode[vid_mode_index].video_mode.resolution != DR_PASS_THROUGH))
            {
                /* CQ 1285524: Avoids Duplicate resolution */
                for (indx = 0; indx < vid_modes_supported->num_of_vid_modes; indx++)
                {
                    if ((video_mode_list->video_mode[vid_mode_index].video_mode.refresh_rate == vid_modes_supported->vid_mode[indx].refresh_rate) &&
                            (video_mode_list->video_mode[vid_mode_index].video_mode.resolution == vid_modes_supported->vid_mode[indx].resolution))
                    {
                        match_found = TRUE;
                        break;
                    }
                }

                if(FALSE == match_found)
                {
                    vid_modes_supported->vid_mode[vid_modes_supported->num_of_vid_modes] = video_mode_list->video_mode[vid_mode_index].video_mode;
                    vid_modes_supported->supported[vid_modes_supported->num_of_vid_modes] = HDMI_VIDEO_MODE_SUPPORTED; /*Video mode Supported*/
                    vid_modes_supported->num_of_vid_modes++;

                    HDTV_DBG((MW_LOG_DEBUG, "GetUniqueVideoModes", "resolution is %d refresh_rate %d",
                                vid_modes_supported->vid_mode[vid_modes_supported->num_of_vid_modes - 1].resolution,
                                vid_modes_supported->vid_mode[vid_modes_supported->num_of_vid_modes - 1].refresh_rate));
                }
                else
                {
                    /* Reset the variable match_found */
                    match_found = FALSE;
                }
            }
        }

        HDTV_DBG((MW_LOG_DEBUG, "GetUniqueVideoModes", "Added num_of_vid_modes: %d",
                    vid_modes_supported->num_of_vid_modes));
    }
    else
    {
        status = ERROR;
        HDTV_DBG((MW_LOG_ERROR, "GetUniqueVideoModes", "Invalid Args or Zero supported video modes"));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : ConvertHDIPixelFormatToAPIPixelFormat
 *  Description   : converts SHIM PIXEL format to API pixel Format
 *
 *
 *  Parameters    : pixel_format
 *
 *
 *  Returns       : VIDEO_PIXEL_FORMAT
 *
 ******************************************************************************/
static VIDEO_PIXEL_FORMAT  ConvertHDIPixelFormatToAPIPixelFormat(UBYTE pixel_format)
{
    VIDEO_PIXEL_FORMAT  api_pixel_format = VIDEO_PIXEL_FORMAT_UNKNOWN;

    switch(pixel_format)
    {
        case SHIM_HDMI_PIXEL_FORMAT_RGB:
            api_pixel_format = VIDEO_PIXEL_FORMAT_RGB;
            break;

        case SHIM_HDMI_PIXEL_FORMAT_YCbCr422:
            api_pixel_format = VIDEO_PIXEL_FORMAT_YCbCr422;
            break;

        case SHIM_HDMI_PIXEL_FORMAT_YCbCr420:
            api_pixel_format = VIDEO_PIXEL_FORMAT_YCbCr420;
            break;

        case SHIM_HDMI_PIXEL_FORMAT_YCbCr444:
            api_pixel_format = VIDEO_PIXEL_FORMAT_YCbCr444;
            break;

        default:
            break;
    }

    return api_pixel_format;
}

/*******************************************************************************
 *
 *  Function Name : ConvertHDIHDCPVerToAPIHDCPVer
 *  Description   : converts SHIM HDCP Version to API HDCP version
 *
 *
 *  Parameters    : HDCP Version
 *
 *
 *  Returns       : HDCP_VERSION
 *
 ******************************************************************************/
static HDCP_VERSION ConvertHDIHDCPVerToAPIHDCPVer(HDISHIM_HDCP_VER hdcp_version)
{
    HDCP_VERSION    api_hdcp_ver = HDCP_VERSION_UNKNOWN;

    switch(hdcp_version)
    {
        case HDISHIM_HDCP_VER_1_X:
            api_hdcp_ver = HDCP_VERSION_1_x;
            break;

        case HDISHIM_HDCP_VER_2_2:
            api_hdcp_ver = HDCP_VERSION_2_2;
            break;

        default:
            break;
    }

    return api_hdcp_ver;
}

/*******************************************************************************
 *
 *  Function Name : ConvertHDIColorDepthToAPIColorDepth
 *  Description   : converts SHIM Color Depth to API Color Depth
 *
 *
 *  Parameters    : color_depth
 *
 *
 *  Returns       : VIDEO_COLOR_DEPTH
 *
 ******************************************************************************/
static VIDEO_COLOR_DEPTH   ConvertHDIColorDepthToAPIColorDepth(HDISHIM_COLOUR_DEPTH color_depth)
{
    VIDEO_COLOR_DEPTH   api_color_depth = VIDEO_COLOR_DEPTH_UNKNOWN;

    switch(color_depth)
    {
        case SHIM_HDMI_COLOUR_DEPTH_8:
            api_color_depth = VIDEO_COLOR_DEPTH_8_BITS;
            break;

        case SHIM_HDMI_COLOUR_DEPTH_10:
            api_color_depth = VIDEO_COLOR_DEPTH_10_BITS;
            break;

        case SHIM_HDMI_COLOUR_DEPTH_12:
            api_color_depth = VIDEO_COLOR_DEPTH_12_BITS;
            break;

        case SHIM_HDMI_COLOUR_DEPTH_16:
            api_color_depth = VIDEO_COLOR_DEPTH_16_BITS;
            break;

        default:
            break;
    }

    return api_color_depth;
}

/*******************************************************************************
 *
 *  Function Name : HdtvEEDIDDiagnostics
 *  Description   : extracts information from the EEDID of the display
 *
 *
 *  Parameters    : EEDID_DIAGS [out]: the structure for passing the EEDID diagnostics
 *
 *
 *  Returns       : STATUS OK if succesful
 *                                    NOT_OK if failed
 ******************************************************************************/
STATUS HdtvEEDIDDiagnostics(EEDID_DIAGS *eedid)
{
    HDCP_STATUS hdcp_status = HDCP_DISABLED;
    AV_PORT hdtv_port = HDMI;
    BOOLEAN hdmi_conn_status = FALSE;
    USHORT ret_val = NOT_OK;
    HDISHIM_HDMI_PortConfig hdmi_port_config = {0};
    HDISHIM_HDCP_VER sink_hdcp_ver = HDISHIM_HDCP_NOT_SUPPORTED;
    DEVICE_NO decoder = GetDefaultContextDecoder();

    if(NULL != eedid)
    {
        if (HDTVQryPortAvailable(hdtv_port))
        {
            HDTVGetPortConnected(hdtv_port, &hdmi_conn_status);
        }

        if (TRUE == hdmi_conn_status)
        {
            eedid->hdmi_coonection_status = HDMI_CONNECTED;

            if(NULL != eedid->vid_modes_supported)
            {
                SvmVideoModesPopulated(eedid);
            }

            if (OK != HDTVGetAVPortHDCPStatus(HDMI, &hdcp_status))
            {
                HDTV_DBG((MW_LOG_DEBUG, "HdtvEEDIDDiagnostics", "HDTVGetAVPortHDCPStatus() status NOT OK  f_hdmi_hdcp_status %d",
                                            f_hdmi_hdcp_status));

                hdcp_status = f_hdmi_hdcp_status;
            }

            eedid->hdcp_status = hdcp_status;

            HDTV_DBG((MW_LOG_DEBUG, "HdtvEEDIDDiagnostics", "hdcp status is %d",hdcp_status));

            if (OK != HDISHIM_GetHDMIPortConfig(decoder, HDMI, &hdmi_port_config))
            {
                HDTV_DBG((MW_LOG_DEBUG, "HdtvEEDIDDiagnostics", "HDISHIM_GetHDMIStatus() status NOT OK"));
            }
            else
            {
                eedid->hdmiVersion = hdmi_port_config.version;
                eedid->color_depth  = ConvertHDIColorDepthToAPIColorDepth(hdmi_port_config.colour_depth);
                eedid->pixel_format = ConvertHDIPixelFormatToAPIPixelFormat(hdmi_port_config.pixelformat);
            }

            HDTV_DBG((MW_LOG_DEBUG, "HdtvEEDIDDiagnostics", "hdmi port config  version: %d colordepth %#x  pixelformat:%#x",eedid->hdmiVersion,eedid->color_depth, eedid->pixel_format));
            if(OK != HDISHIM_GetSinkHDCPSupportEx(decoder, HDMI, &sink_hdcp_ver))
            {
                HDTV_DBG((MW_LOG_DEBUG, "HdtvEEDIDDiagnostics", "HDISHIM_GetSinkHDCPSupportEx() status NOT OK"));
            }
            else
            {
                eedid->hdcp_version = ConvertHDIHDCPVerToAPIHDCPVer(sink_hdcp_ver);
            }

            eedid->curr_hdcp_protocol = ConvertHDIHDCPVerToAPIHDCPVer(HDISHIM_CurrHDCPProtocol());

            if(manufacturer[0] == '\0')
            {
                strcpy(manufacturer, "None");
            }

            if(monitor_name[0] == '\0')
            {
                strcpy(monitor_name, "No Information");
            }

            if(monitor_serial_number[0] == '\0')
            {
                strcpy(monitor_serial_number, "No Information");
            }

            /* CQ1497219: Caller will pass memory for manufacturer, model & name parameters and
               strings needs to be copied. */
            if(NULL != eedid->manufacturer)
            {
                strncpy((char *)eedid->manufacturer, (const char *)manufacturer, EEDID_MANUFACTURER_SIZE);
                HDTV_DBG((MW_LOG_DEBUG, "HdtvEEDIDDiagnostics", "manufacturer code is %s",eedid->manufacturer));
            }

            if(NULL != eedid->name)
            {
                strncpy((char *)eedid->name, (const char *)monitor_name, EEDID_NAME_SIZE);
                HDTV_DBG((MW_LOG_DEBUG, "HdtvEEDIDDiagnostics", "model code is %s",eedid->name));
            }

            if(NULL != eedid->model)
            {
                strncpy((char *)eedid->model, (const char *)monitor_serial_number, EEDID_SERIAL_NUMBER_SIZE);
                HDTV_DBG((MW_LOG_DEBUG, "HdtvEEDIDDiagnostics", "model no is %s",eedid->model));
            }

            /* Basic display parameters */
            eedid->max_horiz_image_size = f_basic_display_parameters.max_horiz_image_size;
            eedid->max_vert_image_size = f_basic_display_parameters.max_vert_image_size;

            if (OK != HDTVGetAudioModes(&(eedid->audio_modes_supported.num_audio_modes), &(eedid->audio_modes_supported.audio_mode[0])))
            {
                HDTV_DBG((MW_LOG_DEBUG, "HdtvEEDIDDiagnostics", "HDTVGetAudioModes() status NOT OK"));
            }

            ret_val = OK;
        }
        else
        {
            eedid->hdmi_coonection_status = HDMI_NOT_CONNECTED;

            HDTV_DBG((MW_LOG_DEBUG, "HdtvEEDIDDiagnostics", "NOT CONNECTED OVER HDMI"));
        }
    }

    return ret_val;
}



/*******************************************************************************
 *
 *  Function Name : AddVideoMode
 *  Description   : Adds a video mode to the video_mode list.  Checks for
 *                  duplicates and discards if they are the same.
 *
 *  Parameters    : port [in] - the port to add a mode to
 *                  mode [in] - the video mode to add to the list
 *
 *  Returns       : none
 *
 ******************************************************************************/
static void AddVideoMode(AV_PORT port, VIDEO_MODE_EXT mode)
{

    UBYTE i;
    BOOLEAN found = FALSE;
    PORT_INFO *ptr = &f_av_port_info[port];

    /* Search the current list to see if this Resolution+Refresh Rate already exists */
    for (i = 0; i < ptr->num_video_modes; i ++)
    {
        if (ptr->video_modes[i].video_mode.resolution == mode.video_mode.resolution &&
            ptr->video_modes[i].video_mode.refresh_rate == mode.video_mode.refresh_rate)
        {
            /* If either has the optimal_mode flag set, then make sure it stays set */
            ptr->video_modes[i].optimal_mode |= mode.optimal_mode;

            found = TRUE;

            /* Our work here is done... */
            break;
        }
    }

    /* If there were no duplicate resolution+refresh rate, then add this mode to the list */
    if (!found)
    {
        ptr->video_modes[ptr->num_video_modes++] = mode;
    }

}

/*******************************************************************************
 *
 *  Function Name : EEDIDBlockAcquisitionFinished
 *  Description   : Finishes the E-EDID block acquisition process by building the
 *                  the final supported video mode lists, setting up default
 *                  preferred modes etc.
 *
 *  Parameters    : none
 *
 *  Returns       : none
 *
 ******************************************************************************/
static void EEDIDBlockAcquisitionFinished(void)
{
    PORT_INFO *ptr = &f_av_port_info[f_EEDID_port];
#ifdef ENABLE_AUTO_EDID_SUPPORT
    VIDEO_MODE edid_video_mode = {{0xFFFF,0xFFFF}};
    STATUS status = NOT_OK;
#endif

#ifdef HDTV_DEBUG
    char temp[64];
#endif

#ifdef ENABLE_HDR_SUPPORT
    DEVICE_NO decoder = GetDefaultContextDecoder();
    XCONNECTION  xconn = XCONNECTION_INVALID;
    CONTEXT *pContext = NULL;
#endif /* ENABLE_HDR_SUPPORT */

#ifdef ENABLE_SECURE_DATA
    MW_CLIENT_PL_EDID_STATUS pl_edid_status;
#endif /* ENABLE_SECURE_DATA */

    /* Do anything necessary once the E-EDID blocks are acquired */
    UBYTE i;

    /* Set the valid flag */
    ptr->EEDID_acquisition_attempted = TRUE;

    /* cancel the acquisition timer */
    HDTVCancelTimer(&f_eedid_timer_id);

    /* Combine the seperate video mode structures into a single prioritised one for this port */
    /* 1 - preferred detailed timing */
    ptr->num_video_modes = 0;
    AddVideoMode(f_EEDID_port, f_vm_detailed.video_mode[PREFERRED_DETAILED_INDEX]);

    /* 2a - Short Video Descriptors */
    for (i = 1; i < f_vm_short.num_video_modes; i ++)
    {
        AddVideoMode(f_EEDID_port, f_vm_short.video_mode[i]);
    }

    /* 2b - other detailed timings */
    for (i = 1; i < f_vm_detailed.num_video_modes; i ++)
    {
        AddVideoMode(f_EEDID_port, f_vm_detailed.video_mode[i]);
    }

    /* 3 - Standard Timings */
    for (i = 0; i < f_vm_standard.num_video_modes; i ++)
    {
        AddVideoMode(f_EEDID_port, f_vm_standard.video_mode[i]);
    }

#ifdef HDTV_DEBUG
    VIDEO_MODE_LIST_Display(&f_vm_standard, "Standard Modes");
    VIDEO_MODE_LIST_Display(&f_vm_detailed, "Detailed Modes");
    VIDEO_MODE_LIST_Display(&f_vm_short, "Short Video Modes");

    HDTV_DBG((MW_LOG_DEBUG, "EEDIDBlockAcquisitionFinished", "---------------------------------------------------------"));
    HDTV_DBG((MW_LOG_DEBUG, "EEDIDBlockAcquisitionFinished", "Overall:"));
    for (i = 0; i < f_av_port_info[f_EEDID_port].num_video_modes; i ++)
    {
        DISPLAY_RESOLUTION_DEF res;
        REFRESH_RATE_DEF ref;
        STATUS status_res, status_ref;

        status_res = GetDisplayResolutionDef(ptr->video_modes[i].video_mode.resolution, &res);
        status_ref = GetRefreshRateDef(ptr->video_modes[i].video_mode.refresh_rate, &ref);
        HDTV_DBG((MW_LOG_DEBUG, "EEDIDBlockAcquisitionFinished", "\t[RES=%s][REF=%s]] %s",
                  status_res == OK ? "OK" : "FAIL",
                  status_ref == OK ? "OK" : "FAIL",
                  GetVideoModeText(temp, ptr->video_modes[i].video_mode))); /*lint !e534 */
    }
    HDTV_DBG((MW_LOG_DEBUG, "EEDIDBlockAcquisitionFinished", "***** EEDID Acquisition Completed *****")); /*lint !e534 */
#endif

#ifdef ENABLE_AUTO_EDID_SUPPORT
    /* If User preference is auto then depending upon the project resolution priority
           preference and EDID support the resolution is changed.*/
    status = HDTVGetEDIDPreferedVideoMode(&edid_video_mode);
    if (status == OK)
    {
        status = HDTVSetResolutionRequest(f_EEDID_port, edid_video_mode);
    }
#endif
#ifdef ENABLE_HDR_SUPPORT
    /*
     * Now that EEDID acquisition is finished, fetch Display Device HDR capabilities.
     */
    HDISHIM_GetDisplayDeviceHDRCaps(&f_display_device_hdr_caps);
    if((f_stb_hdr_caps == HDTV_STB_HDR_SUPPORTED) && (f_display_device_hdr_caps != HDTV_DISPLAY_HDR_TYPE_NONE))
    {
        /*
         * HDMI hot plug use case, configure the HDR signalling.
         */
		CONTEXT_GetDefaultContext(&pContext);
		if (pContext != NULL)
		{
			xconn = CONTEXT_GetXconnection(pContext->context_id);

			HDTV_DBG((MW_LOG_DEBUG, "EEDIDBlockAcquisitionFinished", "f_display_device_hdr_caps : 0x%x xconn %d ",f_display_device_hdr_caps, xconn));

			if (xconn != XCONNECTION_INVALID)
			{
				HDTVConfigureHDR(decoder,xconn);
			}
		}
    }
#endif /* ENABLE_HDR_SUPPORT */

    /* Try switching HDCP on - it may or may not work depending on whether
       the hardware supports it, but for now it's all that can be done */

    /* Post the event */
    OSQEasyPost(NULL, 0, APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_AV_PORT_VIDEO_MODES_READY);

    /* Clear the flag indicating acquisition is in progress */
    f_acquiring_eedid = FALSE;

#ifdef TRUST_EDID_BLOCK_SUPPORT
    if(f_hdmi_hotplugin == TRUE)
    {
#ifdef ENABLE_AUTO_EDID_SUPPORT
        (void)SelectAutoEdidAudioPreference();

        if((IsAutoEdidModeEnabled() == TRUE)
            /* BEGIN_IRIS_LIVE_FIX_RESCHANGE */
            /* PURPOSE: Reselect Audio only on HDMI hotplug not resolution change */
            /* Added f_is_audio_selection_required flag verification which is
             * updated based on the HDMI hotplug status.
             */
#if defined(FEATURE_DAI_SDK) || defined (IRIS_LIVE_FIX)
            && (TRUE == f_is_audio_selection_required)
#endif
            /* END_IRIS_LIVE_FIX_RESCHANGE */
            )
#endif
        {
            (void)SelectAudioComponentOnHDMIHotPlugIn();
        }

        /* BEGIN_IRIS_LIVE_FIX_RESCHANGE */
        /* PURPOSE: Reselect Audio only on HDMI hotplug not resolution change */
#if defined(FEATURE_DAI_SDK) || defined (IRIS_LIVE_FIX)
        f_is_audio_selection_required = FALSE;
#endif
        /* END_IRIS_LIVE_FIX_RESCHANGE */
    }
#endif /* TRUST_EDID_BLOCK_SUPPORT */

#ifdef ENABLE_SECURE_DATA
    /*Post success status to mw client*/
    pl_edid_status.edid_status = EDID_STATUS_SUCCESS;
    (void)OSQEasyPost(&pl_edid_status, sizeof(pl_edid_status), MW_CLIENT_EV_QUEUE, SVM_TASK, MW_CLIENT_TASK, MW_CLIENT_EV_EDID_STATUS);
    AP_MWC_DBG((MW_LOG_DEBUG, INS_FILE_LINE,"For Func2:", "Posted event=0x%X to MWC Data2=%d \n",MW_CLIENT_EV_EDID_STATUS,pl_edid_status.edid_status));
#endif /* ENABLE_SECURE_DATA */

}


/*******************************************************************************
 *
 *  Function Name : GetNextEDIDExtnBlockNumber
 *
 *  Description   : Updates the No of EDID Extension Blocks Available and
 *                  returns the Block number of the Next EDID Extension Block
 *                  that needs to be requested.
 *
 *  Parameters    : None
 *
 *  Returns       : 0 - If there are no more EDID Extension Blocks Available (or)
 *                    - Valid EDID Extension Block Number [2 to 254, except 128]
 *
 ******************************************************************************/
static UBYTE GetNextEDIDExtnBlockNumber(void)
{
    UBYTE block_number_of_block_map = INVALID_EDID_BLOCK_NUMBER;
    UBYTE edid_extn_block_number    = INVALID_EDID_BLOCK_NUMBER;

    /* Decrement the Number of EDID Extn Blocks Available */
    f_no_of_edid_extn_blocks --;

    /* If the Number of EDID Extn block Available is 0 (or)
          the Block Map Tag is 0, then the last EDID Extn block is reached. */
    if ((f_no_of_edid_extn_blocks == 0) || (f_block_map[f_block_map_index] == 0))
    {
        edid_extn_block_number = 0;
    }
    else
    {
        /* Identify the Block Number of the Block Map */
        /* Block Map can come either at Block Number 1 or 128 */
        block_number_of_block_map = ((f_no_of_block_map - 1) * EDID_BLOCK_MAP_REPEAT_INDEX) + 1;

        /* Identify the Block Number of the Next EDID Extension Block.
           EDID Extension Block Starts from 1 to 254, except 128.
           In case there is an EDID Block Map, then EDID Extension Block
           will always start be after the Block Map */
        edid_extn_block_number = (block_number_of_block_map + 1) + f_block_map_index;
    }

    HDTV_DBG((MW_LOG_DEBUG,
              "GetNextEDIDExtnBlockNumber",
              "EDID Extn Blocks Remain: %d, Block Map Index: %d, Next EDID Extn Block: %d",
              f_no_of_edid_extn_blocks, f_block_map_index, edid_extn_block_number));

    return edid_extn_block_number;
}


/*******************************************************************************
 *
 *  Function Name : ShortAudDescToAudMode
 *  Description   : Converts a Short Audio Descriptor to a AUDIO_MODE structure
 *                  extracts the audio format and max nr channels
 *                  currently ignores the maximum data rate and bit resolution data
 *  Parameters    : short_audio_descriptor [in] - descriptor to convert
 *                  sad [out] - output audio mode descriptor
 *
 *  Returns       : OK / ILLEGAL_PARAMETER
 *
 ******************************************************************************/
static STATUS ShortAudDescToAudMode(UBYTE short_audio_descriptor[],
                                                EDID_SAD *sad)
{
    STATUS status = OK;

    if (sad != NULL)
    {
        sad->format = (short_audio_descriptor[0] >> 3) & 15;
        sad->nrChannels = short_audio_descriptor[0] & 7;

        /* do not bother to decode the nrBits nor bitrate */
        sad->maxBitRateDividedBy8kHz = 0;
        sad->nrBits = 0;
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : HDTVGetAudioSupport
 *  Description   : Converts a Short Audio Descriptor to a AUDIO_MODE structure
 *                  extracts the audio format and max nr channels
 *                  currently ignores the maximum data rate and bit resolution data
 *  Parameters    : mode [in] - type of audio format
 *                  sad [out] - struct to receive the EDID SAD data
 *
 *  Returns       : OK
                    ILLEGAL_PARAMETER null pointer to nrChannels
                    ILLEGAL_FEATURE audio format not found in EDID list
 *
 ******************************************************************************/
STATUS HDTVGetAudioSupport (EDID_AUDIO_FORMAT mode, EDID_SAD *sad)
{
    STATUS status = ILLEGAL_FEATURE;
    LONG uiX;

    if(sad != NULL)
    {
        /*set default values */
        sad->nrChannels = 0;
        sad->format = 0;
        sad->nrBits = 0;
        sad->maxBitRateDividedBy8kHz = 0;

        for(uiX = 0; uiX < f_am_short.num_audio_modes; uiX++)
        {
            if(f_am_short.audio_mode[uiX].format == mode)
            {
                /* *sad = f_am_short.audio_mode[uiX]; */
                sad->nrChannels = f_am_short.audio_mode[uiX].nrChannels;
                sad->format = f_am_short.audio_mode[uiX].format;
                sad->nrBits = f_am_short.audio_mode[uiX].nrBits;
                sad->maxBitRateDividedBy8kHz = f_am_short.audio_mode[uiX].maxBitRateDividedBy8kHz;
                status = OK;
                break;
            }
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : HDTVGetAudioModes
 *  Description   : Finds the numer of audio modes supported and gives the
 *                  list of supported modes.
 *  Parameters    : num [out] - number of audio modes
 *                  audio_modes [out] - array of audio modes
 *
 *  Returns       : OK
                    ILLEGAL_PARAMETER null pointer to num
                    ILLEGAL_FEATURE audio format not found
 *
 ******************************************************************************/

STATUS HDTVGetAudioModes (ULONG * num, ULONG* audio_modes)
{
    STATUS status = ILLEGAL_FEATURE;
    UBYTE count;
    if ((NULL == num) || ( NULL == audio_modes))
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        *num = f_am_short.num_audio_modes;

        for(count = 0; count < f_am_short.num_audio_modes; count++)
        {
            audio_modes[count] = (ULONG)f_am_short.audio_mode[count].format;
            status = OK;
        }
    }
    return status;
}


#ifdef AR_BACKWARD_COMPATIBILITY
/*******************************************************************************
 *
 *  Function Name : HDTVVideoInputWinChange
 *  Description   : Called when EPG or Interactive has changed the input video
 *                  window size.
 *  Parameters    : full_screen [IN] - TRUE if input video window is full screen
 *
 *  Returns       : Nothing
 *
 ******************************************************************************/
void HDTVVideoInputWinChange(BOOLEAN full_screen)
{
    UBYTE port;
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder = GetDefaultContextDecoder(); /* This will be presently for main decoder */
    f_full_screen_input_win = full_screen;

    /* Core can resize the input video window when performing stretch or crop.
     * The EPG or Interactive has priority over Core on setting the window size.
     * So if the window size has changed then set f_resized_input_win to FALSE to indicate that
     * Core did not do the last resize.
     */
    if (full_screen == FALSE)
    {
        f_resized_input_win = FALSE;
    }
    else
    {
        /* EPG has gone to full screen, we need to reapply any
         * display formatting e.g. crop/stretch to all active ports
         */
        for (port = 0; port < MAX_AV_PORTS; port++)
        {
            if (f_av_port_info[port].enabled == TRUE)
            {
                /* 1277391 */
                if(((UBYTE)SD != port) && ((UBYTE)RGBHV != port))
                {
                    HDTVSetDisplayFormat(decoder,port, f_av_port_info[port].display_mode);
                }
            }
        }
    }

}
#endif /* AR_BACKWARD_COMPATIBILITY */

/*******************************************************************************
 *
 *  Function Name : HDTVSetScreenOffset
 *  Description   : Offsets the complete screen (all layers) position, all ports
 *
 *  Parameters    : horizontal, vertical - screen offset in pixels (signed)
 *
 *  Returns       : OK / ILLEGAL_PARAMETER / ERROR
 *
 ******************************************************************************/
STATUS HDTVSetScreenOffset(SHORT horizontal, SHORT vertical)
{
    STATUS status = OK;
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder = GetDefaultContextDecoder();  /*CQ1279810*/

    HDTV_DBG((MW_LOG_API, "HDTVSetScreenOffset", "horizontal %d, vertical %d", horizontal, vertical));

    if ((horizontal > 127) || (horizontal < -128) ||
        (vertical > 127) || (vertical < -128))
    {
        status = ILLEGAL_PARAMETER;
    }
    else
    {
        (void)HDISetMixScreenOffsetXt(decoder, horizontal, vertical);
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : HDTVIsNativeModeEnabled
 *  Description   : Called to determine if native mode is enabled on any port
 *
 *  Parameters    : None
 *
 *  Returns       : TRUE if any port has native mode enabled
 *
 ******************************************************************************/
BOOLEAN HDTVIsNativeModeEnabled(void)
{
    BOOLEAN native_mode_enabled = FALSE;
    AV_PORT port;


    /* This applies to all ports */
    for (port = DVI; port <= SD; port ++)
    {
        /* has this port been enabled and is native mode on? */
        if ((f_av_port_info[port].enabled == TRUE) &&
            (f_av_port_info[port].native_res == TRUE))
        {
            native_mode_enabled = TRUE;
            break;
        }
    }

    return native_mode_enabled;
}

BOOLEAN HDTVIsFilmModeEnabled(void)
{
    BOOLEAN film_mode_enabled = FALSE;
#ifdef FILM_MODE_PASSTHROUGH_SUPPORT
    AV_PORT port;

    for (port = DVI; port < SD; port++)
    {
        if (TRUE == IsFilmModeSet(port))
        {
            film_mode_enabled = TRUE;
            break;
        }
    }
#endif
    return film_mode_enabled;
}


/*******************************************************************************
 *
 *  Function Name : HDTVSetMaxAudioDelay()
 *
 *  Description   : Sets the maximum allowed audio delay. This will be called after HDI
 *                   initialisation.
 *
 *  Parameters    :
 *     max_audio_delay-if 0, means no audio delay is supported. otherwise audio
 *                        delay in millisecond.
 *
 *  Returns       : OK
 *
 ******************************************************************************/
STATUS HDTVSetMaxDigitalAudioDelay(DIGITAL_AUDIO_OUTPUT_TYPE output,USHORT max_audio_delay)
{
    STATUS status = OK;

    /*
    ** Set the maximum audio delay
    ** max_audio_delay = 0, means no audio delay is supported.
    ** other value would mean maximum audio delay in millisecond.
    */
    if(output == DIGITAL_AUDIO_HDMI_OUTPUT)
    {
        f_max_hdmi_audio_delay = max_audio_delay;
    }
    else if(output == DIGITAL_AUDIO_IEC958_OUTPUT)
    {
        f_max_audio_delay = f_max_spdif_audio_delay = max_audio_delay;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : HDTVSetAudioDelay()
 *
 *  Description   : Set the audio delay to the given value.
 *
 *  Parameters    :
 *     audio_delay- Delay in millisecond.
 *     output - HDMI/SPDIF
 *
 *  Returns       :
 *     OK - If delay set is success.
 *     ILLEGAL_FEATURE - Either max delay is not set or driver does not support the feature.
 *     ILLEGAL_PARAMETER - Requested value is greated than driver supported value.
 *     NOT_OK - If HDI has returned an error.
 *
 ******************************************************************************/


STATUS HDTVSetDigitalAudioDelay(DIGITAL_AUDIO_OUTPUT_TYPE output,USHORT audio_delay)
{
    STATUS status = OK;

    HDTV_DBG((MW_LOG_API, "HDTVSetDigitalAudioDelay", "New audio delay: %d, HDMI Max Delay:%d SPDIF Max Delay:%d", audio_delay, f_max_hdmi_audio_delay,f_max_spdif_audio_delay));

    switch(output)
    {
        case DIGITAL_AUDIO_HDMI_OUTPUT:
                 /* If maximum audio delay is ZERO then the driver does not support audio delay */
                 if (f_max_hdmi_audio_delay == 0)
                 {
                     status = ILLEGAL_FEATURE;
                     HDTV_DBG((MW_LOG_ERROR, "HDTVSetDigitalAudioDelay", "Failed error: ILLEGAL_FEATURE"));
                 }
                  /* Audio delay should not exceed maximum value */
                 if (audio_delay > f_max_hdmi_audio_delay)
                 {
                     status = ILLEGAL_PARAMETER;
                     HDTV_DBG((MW_LOG_ERROR, "HDTVSetDigitalAudioDelay", "Failed error: ILLEGAL_PARAMETER"));
                 }
                 break;

        case DIGITAL_AUDIO_IEC958_OUTPUT:
                 /* If maximum audio delay is ZERO then the driver does not support audio delay */
                 if(f_max_spdif_audio_delay == 0)
                 {
                     status = ILLEGAL_FEATURE;
                     HDTV_DBG((MW_LOG_ERROR, "HDTVSetDigitalAudioDelay", "Failed error: ILLEGAL_FEATURE"));
                 }
                  /* Audio delay should not exceed maximum value */
                 if (audio_delay > f_max_spdif_audio_delay)
                 {
                     status = ILLEGAL_PARAMETER;
                     HDTV_DBG((MW_LOG_ERROR, "HDTVSetDigitalAudioDelay", "Failed error: ILLEGAL_PARAMETER"));
                 }
                 break;

         default: HDTV_DBG((MW_LOG_ERROR, "HDTVSetDigitalAudioDelay", "No audio Output Parameter"));
                break;

    }

    if(status != ILLEGAL_FEATURE || status != ILLEGAL_PARAMETER)
    {
        /* Set audio delay */
        if (HDISetDigitalAudioDelay((DIGITAL_AUDIO_OUTPUT)output,audio_delay) != OK)
        {
            status = NOT_OK;
            HDTV_DBG((MW_LOG_ERROR, "HDTVSetDigitalAudioDelay","HDISetDigitalAudioDelay failed stauts=%d",status));
        }
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : HDTVSetMaxAudioDelay()
 *
 *  Description   : Sets the maximum allowed audio delay. This will be called after HDI
 *                   initialisation.
 *
 *  Parameters    :
 *     max_audio_delay-if 0, means no audio delay is supported. otherwise audio
 *                        delay in millisecond.
 *
 *  Returns       : OK
 *
 ******************************************************************************/
STATUS HDTVSetMaxAudioDelay(USHORT max_audio_delay)
{
    STATUS status = OK;

    /*
    ** Set the maximum audio delay
    ** max_audio_delay = 0, means no audio delay is supported.
    ** other value would mean maximum audio delay in millisecond.
    */
    f_max_audio_delay = max_audio_delay;

    return status;
}

/*******************************************************************************
 *
 *  Function Name : HDTVSetAudioDelay()
 *
 *  Description   : Set the audio delay to the given value.
 *
 *  Parameters    :
 *     audio_delay- Delay in millisecond.
 *
 *  Returns       :
 *     OK - If delay set is success.
 *    ILLEGAL_FEATURE - Either max delay is not set or driver does not support the feature.
 *    ILLEGAL_PARAMETER - Requested value is greated than driver supported value.
 *    NOT_OK - If HDI has returned an error.
 *
 ******************************************************************************/
STATUS HDTVSetAudioDelay(USHORT audio_delay)
{
    STATUS status = OK;

    HDTV_DBG((MW_LOG_API, "HDTVSetAudioDelay", "New audio delay: %d, Max Delay:%d", audio_delay, f_max_audio_delay));

    /* If maximum audio delay is ZERO then the driver does not support audio delay */
    if (f_max_audio_delay == 0)
    {
        status = ILLEGAL_FEATURE;
        HDTV_DBG((MW_LOG_ERROR, "HDTVSetAudioDelay", "Failed error: ILLEGAL_FEATURE"));
    }
    else
    {
        /* Audio delay should not exceed maximum value */
        if (audio_delay > f_max_audio_delay)
        {
            status = ILLEGAL_PARAMETER;
            HDTV_DBG((MW_LOG_ERROR, "HDTVSetAudioDelay", "Failed error: ILLEGAL_PARAMETER"));
        }
        else
        {
            /* Set audio delay */
            if (HDISetIEC958AudioDelay(audio_delay) != OK)
            {
                status = NOT_OK;
            }
        }
    }

    return status;
}

#ifdef HDTV_DEBUG
void CoreHdtvDebug (UBYTE nSeverity, const char* szFunction, const char *msg, ...)
{
    char print_buffer[256];
    va_list argptr;

    /* Error message */
    va_start(argptr, msg);
    vsprintf(print_buffer, msg, argptr);
    va_end(argptr);

    /* RS232 TX */
    CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CoreHdtvDebug","HDTVDBG: %u, Func- %s,-> %s", nSeverity,  szFunction, print_buffer));
}

#endif /* HDTV_DEBUG */

/*******************************************************************************
 *
 *  Function Name : IsAutoResolutionMatch
 *  Description   : Checks if the incoming resolution is the same as in the TV
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
 /*CQ:1277469:PIP Enabling multiple decoder based component control*/
BOOLEAN IsAutoResolutionMatch (DEVICE_NO decoder)
{
    VIDEO_STATUS video;
    STATUS status ;
    BOOLEAN match = FALSE;
    AV_PORT port = HDMI;
    VIDEO_MODE mode;
    DISPLAY_RESOLUTION_DEF display_res;

    status = HDIGetVideoStatusXt (decoder, &video);
    if (status == OK)
    {
        status = HDTVGetResolution(decoder, port,&mode);
        if (status == OK)
        {
            status = GetDisplayResolutionDef(mode.resolution,&display_res);
            if ((status == OK) &&
                (display_res.vertical == video.vert_size) &&
                (display_res.horizontal == video.horz_size))
            {
                match = TRUE;
            }
        }
    }
    return match;
}

/*******************************************************************************
 *
 *  Function Name : UpdateHdtvResolution
 *  Description   : stores hdtv video params in FDCA
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS UpdateHdtvResolution(
                                    HD_RESOLUTION hd_res,
                                    AV_PORT av_port,
                                    VIDEO_SCAN_MODE scan_mode,
                                    REFRESH_RATE scan_rate)
{
    FDCA_RESOLUTION new_resolution;
    STATUS status = OK;

    if(ForegroundDownloadMode() == TRUE)
    {
        /* Set new resoultion */
        new_resolution.av_port = av_port;
        new_resolution.horz_resolution = hd_res.horizontal;
        new_resolution.vert_resolution = hd_res.vertical;
        new_resolution.scan_mode = scan_mode;
        new_resolution.scan_rate = scan_rate;

#ifdef ENABLE_HEVC_SUPPORT
        if ( (new_resolution.horz_resolution == 3840) &&
             (new_resolution.vert_resolution == 2160) )
        {
            switch(scan_rate)
            {
                case RF_25HZ:
                    new_resolution.scan_rate = RF_50HZ;
                    break;

                case RF_30HZ:
                    new_resolution.scan_rate = RF_60HZ;
                    break;

               default:
                    break;
            }

            new_resolution.horz_resolution = 1920;
            new_resolution.vert_resolution = 1080;
        }
#endif

        /* Update the FDCA structure */
        status = SetFdcaResolution(&new_resolution);
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : ActionSetCCICopyProtection
 *  Description   : Enables or disables HDCP(High bandwidth Digital Content Protection)
 *                       Enables or disables Constraint Image Token on HD analogue port.
 *  Parameters    : decoder -decoder to apply value
 *                  hdcp_enable - HDCP enable status.
 *                  image_constrain_info - constrain image info
 *
 *  Returns       : OK or NOT_OK
 *
 ******************************************************************************/
STATUS ActionSetCCICopyProtection(void *payload)
{
    SVM_PL_CCI_BLOCK *hdcp_payload = (SVM_PL_CCI_BLOCK*)payload;
    PL_CONTENT_PROTECTION_STATUS payload_out;
    HDI_STATUS hdi_status = NOT_OK;
    STATUS status = OK;
    BOOLEAN cci_hdcp_enable = FALSE;
    BOOLEAN cci_image_constrain_info = FALSE;
    XCONNTYPE xconn_type;

    /* Resetting this variable as netflix/VOD HDCP is not in this context */
    f_hdcp_netflix_best_effort = FALSE;
    f_hdcp_enabled_from_nonts = FALSE;

    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder=GetDefaultContextDecoder();
    XCGetLock();
    status = XCGetXconnType(hdcp_payload->xconn, &xconn_type);
    XCFreeLock();

    if(xconn_type != XCONNTYPE_NETWORK_FILE_PLAYBACK)
    {
#ifdef VG_SESSION_SUPPORT
        /*CQ:1741854: HDCP is not getting enabled*/
        XC_STATE_MACHINE xc_state = XC_AVAILABLE;
#endif /* VG_SESSION_SUPPORT */

#ifdef ENABLE_HDCP2_2
        CORE_CONNECTION *pcc;
#endif /*ENABLE_HDCP2_2*/

#ifdef VG_SESSION_SUPPORT
        /*CQ:1741854: HDCP is not getting enabled*/
        XCGetLock();
        status = XCIsValid(hdcp_payload->xconn, &xc_state);
        XCFreeLock();

        if (status == OK)
#endif /* VG_SESSION_SUPPORT */
        {
            HDTV_DBG((MW_LOG_ERROR, "ActionSetCCICopyProtection",
                    "hdmi port %s hdmi port %s decoder %d hdcp enable %d image constrain %d",
                    (f_av_port_info[HDMI].connected ? "connected" : "not-connected" ),
                    (f_av_port_info[HDMI].enabled ? "enabled" : "disabled" ),
                    decoder,
                    hdcp_payload->hdcp_enable,
                    hdcp_payload->image_constrain));

            SetCCIImageConstrainInfo(hdcp_payload->xconn,hdcp_payload->image_constrain);
            cci_image_constrain_info = GetCCIImageConstrainInfo();

            /*
                * 1 - Enable image constrain, SD o/p.
                * 0 - don't enable constraint image, allow HD.

             * This macro is added for blanking out all analogue ports when CIT bit is set only for NewcoHDPVR.
             * HDI spec needs to be modified for reporting YPrPb port availability when it is connected to SD blender.
             * Once this modification is done, this macro will be removed from project defines.mk
             */
#ifndef CORE_BLANKOUT_ANALOGUE_PORT_FOR_CIT_CQ881008
           /* handle the events only when image constraint Token/CIT is enabled in CCI and port is YPrPb */
            if ( !(HDTVQryPortAvailable(YPrPb)) ||
                (f_av_port_info[YPrPb].enabled != TRUE) )
            {
                /*
                ** Ignore any events in case YPrPb is either unavailable
                ** or disabled.
                */

                HDTV_DBG((MW_LOG_DEBUG, "ActionSetCCICopyProtection", "Image Constraint is ignored as YPrPb not enabled"));
                status = OK;
            }
            else
#endif /* BLANKOUT_ANALOGUE_PORT_FOR_CIT_CQ881008 */

            {    /*
                ** YPrPb is available and enabled.
                */
                /* constrain the image based on the copy protection status, the size of the constrained image is hardcoded in SHIM to SD for YPrPb */
                HDTV_DBG((MW_LOG_DEBUG, "ActionSetCCICopyProtection","Setting the Image Constraint %d", cci_image_constrain_info));
                status = HDTVConstrainHDImage(decoder,YPrPb,cci_image_constrain_info);

            }

            /* HDMI o/p to be used on HDCP failure */
            /* This would be project specific, the width & height set from APISetConstrainedImageSize,shall be used.*/
            /* handle hdcp info */

            SetHDCPEnableData(hdcp_payload->xconn,hdcp_payload->hdcp_enable);
            cci_hdcp_enable = GetHDCPEnableData();

            /* check HDMI cable is connected and port is enabled */
            if((f_av_port_info[HDMI].connected == TRUE) && (f_av_port_info[HDMI].enabled == TRUE))
            {
                /* cancel the timer */
                HDTVCancelTimer(&f_hdcp_timer_id);

                if(cci_hdcp_enable == TRUE)
                {
#ifdef ENABLE_HDCP2_2
                    if (XCGetCoreConnection(hdcp_payload->xconn, &pcc) == OK)
                    {
                        SetHDCPProtocol(pcc);
                    }
#endif
                    /* call hdi api to enable hdcp only when hdcp is not enabled or not supported */
                    if ((f_av_port_info[HDMI].hdcp_support != TRUE || f_av_port_info[HDMI].hdcp_enabled != TRUE))
                    {
                        /* start HDCP timer */
                        HDTVSetTimer(HDCP_TIMEOUT, SVM_EV_HDTV_HDCP_TIMER, &f_hdcp_timer_id);
                        f_hdcp_failed = FALSE;
                        /*reset value as HDCP timer is started */
                        f_hdcp_attempts = 0;

                        /* Enable HDCP */
                        hdi_status = HDIEnableHDCPXt(decoder, HDMI);

                        HDTV_DBG((MW_LOG_ERROR, "ActionSetCCICopyProtection",
                                    "HDIEnableHDCPXt decoder %d port %d return status %d", decoder, HDMI, hdi_status));
                    }
                    else
                    {
                        HDTV_DBG((MW_LOG_ERROR, "ActionSetCCICopyProtection",
                                    "HDCP Already Enabled decoder %d port %d", decoder, HDMI));
                    }
                }
                else
                {
                    /* reset the hdcp status variables when we disable hdcp */
                    f_av_port_info[HDMI].hdcp_enabled = FALSE;
                    f_av_port_info[HDMI].hdcp_support = FALSE;
                    f_av_port_info[HDMI].hdcp_status = HDI_HDCP_AUTHENTICATE_ERROR;
                    f_av_port_info[HDMI].hdcp_version = HDISHIM_HDCP_NOT_SUPPORTED;

                    /* reset the variables when hdcp is disabled */
                    hdcp_timer_try_to_authenticate_only = (UBYTE)FALSE;
                    f_hdcp_attempts = 0;
                    f_hdcp_failed = FALSE;

                    /* Disable HDCP */
                    hdi_status = HDIDisableHDCPXt(decoder, HDMI);

                    HDTV_DBG((MW_LOG_ERROR, "ActionSetCCICopyProtection",
                                    "HDIDisableHDCPXt decoder %d port %d return status %d", decoder, HDMI, hdi_status));

                    /* HDCP is disabled so switch off the image constrain */
                    HDTVConstrainHDImage(decoder,HDMI,FALSE);

                    if (f_av_port_info[HDMI].downscale_enabled == TRUE)
                    {
                        f_av_port_info[HDMI].downscale_enabled = FALSE;
                        HDTVSetResolution(decoder,  HDMI, f_av_port_info[HDMI].requested_video_mode, FALSE);
                    }

                    payload_out.port = HDMI_AV_PORT;
                    payload_out.status = HDCP_DISABLED;

                    f_hdmi_hdcp_status = HDCP_DISABLED;

                    /* Post hdcp disabled message to Application */
                    OSQEasyPost(&payload_out,
                                sizeof(PL_CONTENT_PROTECTION_STATUS),
                                APP_EV_QUEUE,
                                OSGetTaskID(),
                                APP_TASK,
                                EV_HDCP_STATUS);
                }
                if( hdi_status != OK )
                {
                    status = NOT_OK;
                }
            }

        }
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : ActionSetNetflixOutputCopyProtection
 *  Description   : Enables or disables HDCP(High bandwidth Digital Content Protection)
 *                       Enables or disables Constraint Image Token on HD analogue port.
 *  Parameters    : decoder -decoder to apply value
 *                  hdcp_enable - HDCP enable status.
 *                  image_constrain_info - constrain image info
 *
 *  Returns       : OK or NOT_OK
 *
 ******************************************************************************/
STATUS ActionSetNetflixOutputCopyProtection(void *payload)
{
    SVM_PL_NETFLIX_BLOCK *hdcp_payload = (SVM_PL_NETFLIX_BLOCK*)payload;
    PL_CONTENT_PROTECTION_STATUS payload_out;
    HDI_STATUS hdi_status = NOT_OK;
    STATUS status = OK;
    BOOLEAN netflix_hdcp_enable = FALSE;
    BOOLEAN netflix_image_constrain_info = FALSE;
    BOOLEAN ypbpr_port_enabled = FALSE;
    XCONNTYPE xconn_type = XCONNTYPE_NETWORK_FILE_PLAYBACK;
    XCONNECTION xconnection = 0;
    f_hdcp_netflix_best_effort = FALSE;
    f_hdcp_enabled_from_nonts = TRUE;
    XCGetLock();
    status = XCGetXconnByType(&xconnection,xconn_type);
    XCFreeLock();

    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder=GetDefaultContextDecoder();

#if VG_SESSION_SUPPORT
    /*CQ:1741854: HDCP is not getting enabled*/
    XC_STATE_MACHINE xc_state = XC_AVAILABLE;
#endif /* VG_SESSION_SUPPORT */
#ifdef ENABLE_HDCP2_2
		CORE_CONNECTION *pcc;
#endif /*ENABLE_HDCP2_2*/

#if VG_SESSION_SUPPORT
    /*CQ:1741854: HDCP is not getting enabled*/
    XCGetLock();
    status = XCIsValid(xconnection, &xc_state);
    XCFreeLock();

    if (status == OK)
#endif /* VG_SESSION_SUPPORT */
    {
        HDTV_DBG((MW_LOG_ERROR, "ActionSetNetflixOutputCopyProtection",
                "hdmi port %s hdmi port %s decoder %d hdcp enable %d image constrain %d",
                (f_av_port_info[HDMI].connected ? "connected" : "not-connected" ),
                (f_av_port_info[HDMI].enabled ? "enabled" : "disabled" ),
                decoder,
                hdcp_payload->hdcp_enable,
                hdcp_payload->image_constrain));

        SetCCIImageConstrainInfo(xconnection,hdcp_payload->image_constrain);
        netflix_image_constrain_info = GetCCIImageConstrainInfo();

        /*
             * 1 - Enable image constrain, SD o/p.
             * 0 - don't enable constraint image, allow HD.

             * This macro is added for blanking out all analogue ports when CIT bit is set only for NewcoHDPVR.
             * HDI spec needs to be modified for reporting YPrPb port availability when it is connected to SD blender.
             * Once this modification is done, this macro will be removed from project defines.mk
             */
#ifndef CORE_BLANKOUT_ANALOGUE_PORT_FOR_CIT_CQ881008
       /* handle the events only when image constraint Token/CIT is enabled in CCI and port is YPrPb */
        if ( !(HDTVQryPortAvailable(YPrPb)) ||
            (f_av_port_info[YPrPb].enabled != TRUE) )
        {
            /*
            ** Ignore any events in case YPrPb is either unavailable
            ** or disabled.
            */

            HDTV_DBG((MW_LOG_DEBUG, "ActionSetNetflixOutputCopyProtection", "Image Constraint is ignored as YPrPb not enabled"));
            status = OK;
        }
        else
#endif /* BLANKOUT_ANALOGUE_PORT_FOR_CIT_CQ881008 */

        {    /*
            ** YPrPb is available and enabled.
            */
            ypbpr_port_enabled = TRUE;
            /* constrain the image based on the copy protection status, the size of the constrained image is hardcoded in SHIM to SD for YPrPb */
            HDTV_DBG((MW_LOG_DEBUG, "ActionSetNetflixOutputCopyProtection","Setting the Image Constraint %d", netflix_image_constrain_info));
            status = HDTVConstrainHDImage(decoder,YPrPb,netflix_image_constrain_info);

        }
        SetHDCPEnableData(xconnection,hdcp_payload->hdcp_enable);
        netflix_hdcp_enable = GetHDCPEnableData();

        f_hdcp_netflix_best_effort = hdcp_payload->isBestEffort;

        /* check HDMI cable is connected and port is enabled */
        if((f_av_port_info[HDMI].connected == TRUE) && (f_av_port_info[HDMI].enabled == TRUE))
        {
            /* cancel the timer */
            HDTVCancelTimer(&f_hdcp_timer_id);

            if(netflix_hdcp_enable == TRUE)
            {
                /* Clear the previous constraints applied if any - for instance, if the previously tuned linear service
                 * was HDCP enabled and the image constrained was applied; this change will make sure that any constraint for
                 * next VOD playback will be reverted
                 */
                HDTVConstrainHDImage(decoder,HDMI,FALSE);
#ifdef ENABLE_HDCP2_2
                if (XCGetCoreConnection(xconnection, &pcc) == OK)
                {
                    SetHDCPProtocol(pcc);
                }
#endif
                /* call hdi api to enable hdcp only when hdcp is not enabled or not supported */
                if ((f_av_port_info[HDMI].hdcp_support != TRUE || f_av_port_info[HDMI].hdcp_enabled != TRUE))
                {
                    /* start HDCP timer */
                    f_hdcp_failed = FALSE;
                    f_hdcp_attempts = 0;
                    hdcp_timer_try_to_authenticate_only = (UBYTE)FALSE;
                    HDTVSetTimer(HDCP_TIMEOUT, SVM_EV_HDTV_HDCP_TIMER, &f_hdcp_timer_id);

                    /* Enable HDCP */
                    hdi_status = HDIEnableHDCPXt(decoder, HDMI);

                    HDTV_DBG((MW_LOG_ERROR, "ActionSetNetflixOutputCopyProtection",
                                "HDIEnableHDCPXt decoder %d port %d return status %d", decoder, HDMI, hdi_status));
                }
                else
                {
#ifdef ENABLE_DRM_SUPPORT
#ifdef ENABLE_SUPPORT_CDM_v15
                    sendDRMHDCPStatus(f_av_port_info[HDMI].hdcp_status,f_av_port_info[HDMI].hdcp_version,TRUE,FALSE);
#elif defined(ENABLE_PAL_SUPPORT)
                    sendPALHDCPStatus(f_av_port_info[HDMI].hdcp_status,f_av_port_info[HDMI].hdcp_version,TRUE,FALSE);
#endif
#endif
#ifdef ENABLE_HTTP_PLAYER
                    sendPlayerHDCPStatus(f_av_port_info[HDMI].hdcp_status,f_av_port_info[HDMI].hdcp_version,TRUE,FALSE);
#endif /* ENABLE_HTTP_PLAYER */

                    HDTV_DBG((MW_LOG_ERROR, "ActionSetNetflixOutputCopyProtection",
                                "HDCP Already Enabled decoder %d port %d", decoder, HDMI));
                }
            }
            else
            {
                /* reset the hdcp status variables when we disable hdcp */
                f_av_port_info[HDMI].hdcp_enabled = FALSE;
                f_av_port_info[HDMI].hdcp_support = FALSE;
                f_av_port_info[HDMI].hdcp_status = HDI_HDCP_AUTHENTICATE_ERROR;
                f_av_port_info[HDMI].hdcp_version = HDISHIM_HDCP_NOT_SUPPORTED;

                /* reset the variables when hdcp is disabled */
                hdcp_timer_try_to_authenticate_only = (UBYTE)FALSE;
                f_hdcp_attempts = 0;
                f_hdcp_failed = FALSE;

                /* Disable HDCP */
                hdi_status = HDIDisableHDCPXt(decoder, HDMI);
                HDTV_DBG((MW_LOG_ERROR, "ActionSetNetflixOutputCopyProtection",
                                "HDIDisableHDCPXt decoder %d port %d return status %d", decoder, HDMI, hdi_status));
                /* HDCP is disabled so switch off the image constrain */
                HDTVConstrainHDImage(decoder,HDMI,FALSE);

                if (f_av_port_info[HDMI].downscale_enabled == TRUE)
                {
                    f_av_port_info[HDMI].downscale_enabled = FALSE;
                    HDTVSetResolution(decoder,  HDMI, f_av_port_info[HDMI].requested_video_mode, FALSE);
                }

                payload_out.port = HDMI_AV_PORT;
                payload_out.status = HDCP_DISABLED;

                f_hdmi_hdcp_status = HDCP_DISABLED;

                /* Post hdcp disabled message to Application */
                if(!f_hdcp_enabled_from_nonts)
                {
                    OSQEasyPost(&payload_out,
                            sizeof(PL_CONTENT_PROTECTION_STATUS),
                            APP_EV_QUEUE,
                            OSGetTaskID(),
                            APP_TASK,
                            EV_HDCP_STATUS);
                }
            }
            if( hdi_status != OK )
            {
                status = NOT_OK;
            }
        }
        /* In case of VOD-DRM playback without (HDMI)TV, DRM de-authenticates decryption
         * The solution is, when no TV assume 2.2 and allow playback. When TV is
         * connected, actual status of TV will facilitate playback.
         */
#ifdef ENABLE_DRM_SUPPORT
#ifdef ENABLE_SUPPORT_CDM_v15
        else
        {
            HDTV_DBG((MW_LOG_DEBUG, "ActionSetNetflixOutputCopyProtection",
                            "play requested without HDMI, so assume 2.2"));
            sendDRMHDCPStatus(HDI_HDCP_OK, HDISHIM_HDCP_VER_2_2, TRUE,FALSE);
        }
#elif defined(ENABLE_PAL_SUPPORT)
        else
        {
            HDTV_DBG((MW_LOG_DEBUG, "ActionSetNetflixOutputCopyProtection",
                            "play requested without HDMI, so assume 2.2"));
            sendPALHDCPStatus(HDI_HDCP_OK, HDISHIM_HDCP_VER_2_2, TRUE,FALSE);
        }
#endif
#endif

        CGMS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                      "ActionSetNetflixOutputCopyProtection",
                      "Analog Copy Protection is Best Effort Required[%d] for YPbPbr[%d]",
                      hdcp_payload->is_best_effort_analog, ypbpr_port_enabled));
        SetNetflixAnalogCopyProtection(xconnection, hdcp_payload->is_best_effort_analog, ypbpr_port_enabled);

    }

    return status;
}




/*******************************************************************************
 *
 *  Function Name : HDTVConstrainHDImage
 *  Description   : Enables or disables HD Image Constrain
 *
 *  Parameters    : decoder -decoder to apply value
 *                  port - port to enable or disable image constrain
 *                  constrain - enable or disable image constrain.
 *
 *  Returns       : OK or NOT_OK
 *
 ******************************************************************************/
STATUS HDTVConstrainHDImage(DEVICE_NO decoder, AV_PORT port, BOOLEAN constrain)
{
    HDI_STATUS hdi_status;
    STATUS status = OK;

    hdi_status = HDIConstrainHDImageSizeXt(decoder,port,constrain);
    if(hdi_status != OK)
        {
            status = NOT_OK;
        HDTV_DBG((MW_LOG_NOTICE, "HDTVConstrainHDImage",
                    "HDIConstrainHDImageSizeXt(decoder =%d, port=%d) enabled %d hdi_status=%d",
                    decoder, port, constrain, hdi_status));
    }
    return status;
}

#ifdef FIX_ZOOM_MODE_CQ632863
#ifdef AR_BACKWARD_COMPATIBILITY
/* CQ632863, Changes done for Astro DVRLite.
 * This is the hack function for ASTRO to set the ZOOM Aspect ratio,
 * This function will be called by gfx(epgengine) for setting zoom mode while going
 * to full screen from pig window.
 * This function has to be removed after the refractoring of Aspect Ratio done in single place.
 */
/*******************************************************************************
 *
 *  Function Name : SetZoomDisplayMode
 *  Description   : This function is used for setting zoom mode.
 *                  This function will be called by gfx(epgengine)for setting zoom
 *                  mode while going to full screen from pig window.
 *
 *  Parameters    :
 *
 *  Returns       : OK or NOT_OK
 *
 ******************************************************************************/
STATUS SetZoomDisplayMode (void)
{
    STATUS status = NOT_OK;
    DISPLAY_MODE hdmi_display_mode = (DISPLAY_MODE)0;
    DISPLAY_MODE yprpb_display_mode = (DISPLAY_MODE)0;
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    DEVICE_NO decoder=GetDefaultContextDecoder(); /* This will be presently for main decoder */

    status = HDTVGetDisplayFormat(decoder, HDMI, &hdmi_display_mode);

    if((status == OK ) && (VERT_PAN_SCAN == hdmi_display_mode))
    {
        status = HDTVSetDisplayFormat(decoder, HDMI, hdmi_display_mode);
    }

    status = HDTVGetDisplayFormat(decoder, YPrPb, &yprpb_display_mode);

    if((status == OK ) && (VERT_PAN_SCAN == yprpb_display_mode))
    {
        status = HDTVSetDisplayFormat(decoder, YPrPb, yprpb_display_mode);
    }

    return status;
}

#endif /*FIX_ZOOM_MODE_CQ632863*/

#endif /* AR_BACKWARD_COMPATIBILITY */

/*******************************************************************************
 *  Function Name : SetHDCPEnableData
 *  Description   : Sets HDCP enable data correspnding to the xconnection
 *  Parameters    : XCONNECTION xconn,BOOLEAN b_cci_hdcp_enable
 *  Returns       : None
 *
 ******************************************************************************/
static void SetHDCPEnableData(XCONNECTION xconn,UBYTE b_cci_hdcp_enable)
{
    UBYTE idx = 0;
    UBYTE free_slot = XC_MAX_NUM_CONSUMERS;

    /*Check for an entry for the xconn in the store. If not present, add an entry in free slot and store hdcp enable data*/
    for(idx=0;idx <XC_MAX_NUM_CONSUMERS;idx++)
    {
        if(xconn == f_hdcp_data[idx].xconnection)
        {
            if(0 != b_cci_hdcp_enable)
            {
                f_hdcp_data[idx].cci_hdcp_enable = TRUE;
            }
            else
            {
                f_hdcp_data[idx].cci_hdcp_enable = FALSE;
            }
            free_slot = XC_MAX_NUM_CONSUMERS;
            break;
        }
        else if(XCONNECTION_INVALID == f_hdcp_data[idx].xconnection)
        {
            free_slot = idx;
        }
    }

    if(free_slot != XC_MAX_NUM_CONSUMERS)
    {
        if(0 != b_cci_hdcp_enable)
        {
            f_hdcp_data[free_slot].cci_hdcp_enable = TRUE;
        }
        else
        {
            f_hdcp_data[free_slot].cci_hdcp_enable = FALSE;
        }
        f_hdcp_data[free_slot].xconnection = xconn;
    }
}

/*******************************************************************************
 *  Function Name : GetHDCPEnableData
 *  Description   : Returns HDCPEnable data. Since we may have both MAIN & PIP Live
 *               active, we need to return a combination of anti taping data(enabled/disabled)
 *               for all xconnections.
 *  Parameters    : None
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN GetHDCPEnableData(void)
{
    UBYTE idx;
    BOOLEAN b_hdcp_enable = FALSE;
    CONTEXT *context = NULL;
    STATUS status = NOT_OK;

    /*return the stored hdcp enable data after oring the data for all valid xconnections*/
    for(idx=0;idx <XC_MAX_NUM_CONSUMERS;idx++)
    {
        if(XCONNECTION_INVALID != f_hdcp_data[idx].xconnection)
        {
            status = CONTEXT_GetContextByXconnection(f_hdcp_data[idx].xconnection, &context);
            if((status == OK) && (context->display_context.enable_diplay == TRUE))
            {
                b_hdcp_enable = (b_hdcp_enable|f_hdcp_data[idx].cci_hdcp_enable);
            }
        }
    }
    return b_hdcp_enable;
}



/*******************************************************************************
 *  Function Name : SetHDCProtocolOrder
 *  Description   : Sets HDCP protocol order correspnding to the xconnection
 *  Parameters    : XCONNECTION xconn,HDISHIM_HDCP_VER * hdcp_protocol , UBYTE hdcp_restriction
 *  Returns       : None
 *
 ******************************************************************************/
void SetHDCProtocolOrder(XCONNECTION xconn,HDISHIM_HDCP_VER *hdcp_protocol, UBYTE *hdcp_restriction)
{
    UBYTE idx = 0;
    UBYTE free_slot = XC_MAX_NUM_CONSUMERS;


    /*Check for an entry for the xconn in the store. If not present, add an entry in free slot and store hdcp enable data*/
    for(idx=0;idx <XC_MAX_NUM_CONSUMERS;idx++)
    {

        if(xconn == f_hdcp_data[idx].xconnection)
        {
            memcpy(f_hdcp_data[idx].hdcp_protocol, hdcp_protocol, sizeof (HDISHIM_HDCP_VER) *HDISHIM_HDCP_MAX_VERSIONS);
            memcpy(f_hdcp_data[idx].hdcp_restriction, hdcp_restriction, sizeof (UBYTE) *HDISHIM_HDCP_MAX_VERSIONS);
            free_slot = XC_MAX_NUM_CONSUMERS;
            break;
        }
        else if(XCONNECTION_INVALID == f_hdcp_data[idx].xconnection)
        {
            free_slot = idx;
        }
    }

    if(free_slot != XC_MAX_NUM_CONSUMERS)
    {
        memcpy(f_hdcp_data[free_slot].hdcp_protocol, hdcp_protocol, sizeof (HDISHIM_HDCP_VER) *HDISHIM_HDCP_MAX_VERSIONS);
        memcpy(f_hdcp_data[free_slot].hdcp_restriction, hdcp_restriction, sizeof (UBYTE) *HDISHIM_HDCP_MAX_VERSIONS);
        f_hdcp_data[free_slot].xconnection = xconn;
    }
}


/*******************************************************************************
 *  Function Name : GetHDCPProtocolOrder
 *  Description   : Returns GetHDCPProtocolOrder and restriction if any. Since we may have both MAIN & PIP Live
 *               active, we need to return a combination of anti taping data(enabled/disabled)
 *               for all xconnections.
 *  Parameters    : None
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
void GetHDCPProtocolOrder(HDISHIM_HDCP_VER *hdcp_protocol, UBYTE *hdcp_restriction)
{
    UBYTE idx, jdx, kdx, available = 0, xcon_count =0,hdcp_idx =0 ;
    UBYTE restriction = 0;


    for (jdx=HDISHIM_HDCP_VER_2_2;jdx>=HDISHIM_HDCP_VER_1_X;jdx--)
    {
        available = 0; xcon_count =0;   restriction= 0;
        /*return the stored hdcp enable data after oring the data for all valid xconnections*/
        for(idx=0;idx <XC_MAX_NUM_CONSUMERS;idx++)
        {

            if(XCONNECTION_INVALID != f_hdcp_data[idx].xconnection)
            {
                kdx = 0; xcon_count++;
                while(f_hdcp_data[idx].hdcp_protocol[kdx] > HDISHIM_HDCP_NOT_SUPPORTED)
                {
                    if (f_hdcp_data[idx].hdcp_protocol[kdx] == jdx)
                    {
                        available++;
                        restriction |= f_hdcp_data[idx].hdcp_restriction[kdx];
                        break;
                    }
                    kdx++;
                }
            }

        }

        // If any of X-Connection has HDCP protocol set, then update protocol list accordingly.
        if (available > 0)
        {
            hdcp_protocol[hdcp_idx] = jdx;
            hdcp_restriction[hdcp_idx] = restriction & (~(restriction -1));

            hdcp_idx++;
        }
     }

    hdcp_protocol[hdcp_idx] = HDISHIM_HDCP_NOT_SUPPORTED;
}

UBYTE GetHDCPRestriction(HDISHIM_HDCP_VER hdcp_protocol)
{
    UBYTE idx, jdx;
    UBYTE restriction = 0;

    for(idx=0;idx <XC_MAX_NUM_CONSUMERS;idx++)
    {
        if(XCONNECTION_INVALID != f_hdcp_data[idx].xconnection)
        {
            for (jdx= 0;f_hdcp_data[idx].hdcp_protocol[jdx] != HDISHIM_HDCP_NOT_SUPPORTED;jdx++)
            {
                if (f_hdcp_data[idx].hdcp_protocol[jdx] == hdcp_protocol)
                {
                    restriction |= f_hdcp_data[idx].hdcp_restriction[jdx];
                    break;
                }
            }
        }
    }

    if (restriction == 0)
    {
        restriction = HDCP_FAILURE_RESTRICT_VIDEO_FULLSCALE;
    }
    else
    {
        restriction = restriction & (~(restriction -1));
    }


    return restriction;
}



/*******************************************************************************
 *  Function Name : ClearHDCPEnableData
 *  Description   : Clears HDCP enable data. Called when live service(MAIN/PIP)
 *               is disabled.
 *  Parameters    : XCONNECTION xconn
 *  Returns       : None
 *
 ******************************************************************************/
void ClearHDCPData(XCONNECTION xconn)
{
    UBYTE idx;

    for(idx=0;idx <XC_MAX_NUM_CONSUMERS;idx++)
    {
        if(xconn == f_hdcp_data[idx].xconnection)
        {
            f_hdcp_data[idx].cci_hdcp_enable = FALSE;
            f_hdcp_data[idx].cci_image_constrain_info = FALSE;
            f_hdcp_data[idx].xconnection = XCONNECTION_INVALID;
            f_hdcp_data[idx].hdcp_protocol[0] = HDISHIM_HDCP_NOT_SUPPORTED;
            f_hdcp_data[idx].hdcp_restriction[0]=HDCP_FAILURE_RESTRICT_VIDEO_FULLSCALE;
            break;
        }
    }
}

/*******************************************************************************
 *  Function Name : SetCCIImageConstrainInfo
 *  Description   : Sets Image constraint data correspnding to the xconnection
 *  Parameters    : XCONNECTION xconn,BOOLEAN b_cci_hdcp_enable
 *  Returns       : None
 *
 ******************************************************************************/
static void SetCCIImageConstrainInfo(XCONNECTION xconn,BOOLEAN cci_img_constrain_info)
{
    UBYTE idx = 0;
    UBYTE free_slot = XC_MAX_NUM_CONSUMERS;

    /*Check for an entry for the xconn in the store. If not present, add an entry in free slot and store image constrain data*/
    for(idx=0;idx <XC_MAX_NUM_CONSUMERS;idx++)
    {
        if(xconn == f_hdcp_data[idx].xconnection)
        {
            f_hdcp_data[idx].cci_image_constrain_info = cci_img_constrain_info;
            free_slot = XC_MAX_NUM_CONSUMERS;
            break;
        }
        else if(XCONNECTION_INVALID == f_hdcp_data[idx].xconnection)
        {
            free_slot = idx;
        }
    }

    if(free_slot != XC_MAX_NUM_CONSUMERS)
    {
        f_hdcp_data[free_slot].cci_image_constrain_info = cci_img_constrain_info;
        f_hdcp_data[free_slot].xconnection = xconn;
    }
}

/*******************************************************************************
 *  Function Name : GetCCIImageContrainInfo
 *  Description   : Returns GetCCIImageContrainInfo data. Since we may have both MAIN & PIP Live
 *               active, we need to return a combination of image constrain data
 *               for all xconnections.
 *  Parameters    : None
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN GetCCIImageConstrainInfo(void)
{
    UBYTE idx;
    BOOLEAN cci_img_constrain_info = FALSE;

    /*return the stored image constrain data after oring the data for all valid xconnections*/
    for(idx=0;idx <XC_MAX_NUM_CONSUMERS;idx++)
    {
        if(XCONNECTION_INVALID != f_hdcp_data[idx].xconnection)
        {
            cci_img_constrain_info = (cci_img_constrain_info|f_hdcp_data[idx].cci_image_constrain_info);
        }
    }
    return cci_img_constrain_info;
}



#ifdef CORE_STEREOSCOPIC_3D_SUPPORT
STATUS ActionSignalling3Dstate(void *payload)
{
    STATUS status = NOT_OK;
    SVM_PL_3D_SIGNALLING_STATE  *hdmi_config_payload = (SVM_PL_3D_SIGNALLING_STATE *)payload;
    if(hdmi_config_payload->update_cache_data ==  TRUE)
    {
        memcpy(&f_hdmi_config_buff, &hdmi_config_payload->hdmi_config, sizeof(HDMI_EXTENDED_CONFIG));
    }
    status = HDMISignalling3Dstate();
    return (status);
}

HDMI_VIDEO_FORMAT GetHdmiVideoFormat()
{
    return f_hdmi_config_buff.hdmi_video_format;
}

static void HDMIGetVsiConfig(HDI_HDMI_VSI_CONFIG *hdi_hdmi_vsi_config)
{
    hdi_hdmi_vsi_config->hdmi_video_format  = f_hdmi_config_buff.hdmi_video_format;
    hdi_hdmi_vsi_config->hdmi_3d_structure  = f_hdmi_config_buff.hdmi_3D_structure;
    hdi_hdmi_vsi_config->hdmi_3d_ext_data   = f_hdmi_config_buff.hdmi_3D_ext_data;
    hdi_hdmi_vsi_config->hdmi_vic           = f_hdmi_config_buff.hdmi_vic;
}

static STATUS HDMISignalling3Dstate(void)
{
    STATUS status = NOT_OK;
    HDI_HDMI_VSI_CONFIG hdi_hdmi_vsi_config;

    HDMIGetVsiConfig(&hdi_hdmi_vsi_config);
    if(f_hdmi_hotplugin == TRUE)
    {
        status = HDIConfigureHDMIVsi(0, &hdi_hdmi_vsi_config);
    }
    return (status);
}
#endif /* CORE_STEREOSCOPIC_3D_SUPPORT */

/*******************************************************************************
 *  Function Name : ActionHandleHDTVHdcpEnableFlag
 *  Description   : Sets/ resets the hdcp_enabled bit of hdmi port. ulive01747645
 *  Parameters    : is_enable - decides hdcp_enabled to be set to true/ false.

 *  Returns       : OK or ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS ActionHandleHDTVHdcpEnableFlag(void *payload)
{
    STATUS status = OK;

    if(NULL != payload)
    {
        /* Set/ reset the hdcp_enabled byte based on the request. */
        f_av_port_info[HDMI].hdcp_enabled = ((SVM_PL_HDTV_HDCP_STATUS *)payload)->is_enable;
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    return status;
}


/*******************************************************************************
 *  Function Name : HDTVApplyCopyProtection
 *  Description   : Apply copy protection on the xconnection
 *  Parameters    : [IN]xconn
 *  Returns       : OK / ILLEGAL_PARAMETER / NOT_OK
 *
 ******************************************************************************/
STATUS HDTVApplyCopyProtection(XCONNECTION xconn)
{
    UBYTE idx = 0;
    BOOLEAN b_hdcp_enable = FALSE;
    HDI_STATUS hdi_status = OK;
    PL_CONTENT_PROTECTION_STATUS payload_out;
    STATUS status = OK;
#ifdef ENABLE_HDCP2_2
    CORE_CONNECTION *pcc = NULL;
#endif /*ENABLE_HDCP2_2*/

    DEVICE_NO decoder = GetDefaultContextDecoder();

    if(xconn == XCONNECTION_INVALID)
    {
        status = ILLEGAL_PARAMETER;
    }
    /* check HDMI cable is connected and port is enabled */
    else if((f_av_port_info[HDMI].connected == TRUE) && (f_av_port_info[HDMI].enabled == TRUE))
    {
        /* Get the HDCP enable status */
        for(idx = 0; idx < XC_MAX_NUM_CONSUMERS; idx++)
        {
            if(xconn == f_hdcp_data[idx].xconnection)
            {
                b_hdcp_enable = f_hdcp_data[idx].cci_hdcp_enable;
                break;
            }
        }

        if (idx >= XC_MAX_NUM_CONSUMERS)
        {
            return OK;
        }

        /* cancel the timer */
        HDTVCancelTimer(&f_hdcp_timer_id);

        if(b_hdcp_enable == TRUE)
        {
#ifdef ENABLE_HDCP2_2
            if (XCGetCoreConnection(xconn, &pcc) == OK)
            {
                SetHDCPProtocol(pcc);
            }
#endif
            /* call hdi api to enable hdcp only when hdcp is not enabled or not supported */
            if ((f_av_port_info[HDMI].hdcp_support != TRUE || f_av_port_info[HDMI].hdcp_enabled != TRUE))
            {
                /* start HDCP timer */
                HDTVSetTimer(HDCP_TIMEOUT, SVM_EV_HDTV_HDCP_TIMER, &f_hdcp_timer_id);
                f_hdcp_failed = FALSE;

                /* Enable HDCP */
                hdi_status = HDIEnableHDCPXt(decoder, HDMI);

                HDTV_DBG((MW_LOG_DEBUG, "HDTVApplyCopyProtection",
                            "HDIEnableHDCPXt decoder %d port %d return status %d", decoder, HDMI, hdi_status));
            }
            else
            {
                HDTV_DBG((MW_LOG_DEBUG, "HDTVApplyCopyProtection",
                            "HDCP Already Enabled decoder %d port %d", decoder, HDMI));
            }
        }
        else
        {
            /* reset the hdcp status variables when we disable hdcp */
            f_av_port_info[HDMI].hdcp_enabled = FALSE;
            f_av_port_info[HDMI].hdcp_support = FALSE;
            f_av_port_info[HDMI].hdcp_status = HDI_HDCP_AUTHENTICATE_ERROR;
            f_av_port_info[HDMI].hdcp_version = HDISHIM_HDCP_NOT_SUPPORTED;

            /* reset the variables when hdcp is disabled */
            hdcp_timer_try_to_authenticate_only = (UBYTE)FALSE;
            f_hdcp_attempts = 0;
            f_hdcp_failed = FALSE;

            /* Disable HDCP */
            hdi_status = HDIDisableHDCPXt(decoder, HDMI);

            HDTV_DBG((MW_LOG_DEBUG, "HDTVApplyCopyProtection",
                            "HDIDisableHDCPXt decoder %d port %d return status %d", decoder, HDMI, hdi_status));

            /* HDCP is disabled so switch off the image constrain */
            HDTVConstrainHDImage(decoder,HDMI,FALSE);

            if (f_av_port_info[HDMI].downscale_enabled == TRUE)
            {
                f_av_port_info[HDMI].downscale_enabled = FALSE;
                HDTVSetResolution(decoder,  HDMI, f_av_port_info[HDMI].requested_video_mode, FALSE);
            }

            payload_out.port = HDMI_AV_PORT;
            payload_out.status = HDCP_DISABLED;

            f_hdmi_hdcp_status = HDCP_DISABLED;

            /* Post hdcp disabled message to Application */
            OSQEasyPost(&payload_out,
                        sizeof(PL_CONTENT_PROTECTION_STATUS),
                        APP_EV_QUEUE,
                        OSGetTaskID(),
                        APP_TASK,
                        EV_HDCP_STATUS);
        }
        if( hdi_status != OK )
        {
            status = NOT_OK;
        }
    }
    return(status);
}

/*******************************************************************************
 *
 *  Function Name : ActionGetEDID
 *  Description   : Handler function to get the cached EDID information
 *
 *  Parameters    : payload [in] - message payload
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS ActionGetEDID(void *payload)
{
    SVM_PL_AV_PORT_EDID *edid_payload = (SVM_PL_AV_PORT_EDID*) payload;
    STATUS status = ERROR;

    if (edid_payload != NULL)
    {
        if ((f_av_port_info[edid_payload->av_port].EEDID_acquisition_attempted == TRUE) &&
            (f_av_port_info[edid_payload->av_port].edid_block != NULL))
        {
            if (f_av_port_info[edid_payload->av_port].edid_block_size <= *(edid_payload->pBuffer_len))
            {
                memcpy(edid_payload->edid_buffer,
                       f_av_port_info[edid_payload->av_port].edid_block,
                       f_av_port_info[edid_payload->av_port].edid_block_size);
                *(edid_payload->pBuffer_len) = f_av_port_info[edid_payload->av_port].edid_block_size;
                status = OK;
            }
            else
            {
                HDTV_DBG((MW_LOG_ERROR, "ActionGetEDID",
                                "EDID Buffer size insufficient. Required: %d, Passed: %d",
                                f_av_port_info[edid_payload->av_port].edid_block_size,
                                *(edid_payload->pBuffer_len)));
                status = ILLEGAL_PARAMETER;
            }
        }
        else
        {
            HDTV_DBG((MW_LOG_ERROR, "ActionGetEDID",
                            "EDID not acquired for the PORT: %d",
                            edid_payload->av_port));
            status = ERROR;
        }
    }
    else
    {
        HDTV_DBG((MW_LOG_ERROR, "ActionGetEDID",
                        "edid_payload is NULL"));
        status = ILLEGAL_PARAMETER;
    }

    HDTV_DBG((MW_LOG_DEBUG, "ActionGetEDID",
                    "Return status: %d", status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : ActionGetEDIDStatus
 *  Description   : Handler function to get EDID status
 *
 *  Parameters    : payload [in] - message payload
 *
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS ActionGetEDIDStatus(void *payload)
{
    SVM_PL_AV_PORT_EDID_STATUS *edid_payload = (SVM_PL_AV_PORT_EDID_STATUS*) payload;
    STATUS status = OK;

    if (edid_payload != NULL)
    {
        if ((f_av_port_info[edid_payload->av_port].EEDID_acquisition_attempted == TRUE) &&
            (f_av_port_info[edid_payload->av_port].edid_block != NULL))
        {
            HDTV_DBG((MW_LOG_ERROR, "ActionGetEDIDStatus",
                            "EDID acquired for the PORT: %d",
                            edid_payload->av_port));

            *(edid_payload->status) = TRUE;
        }
        else
        {
            HDTV_DBG((MW_LOG_ERROR, "ActionGetEDID",
                            "EDID not acquired for the PORT: %d",
                            edid_payload->av_port));

            *(edid_payload->status) = FALSE;
        }
    }
    else
    {
        HDTV_DBG((MW_LOG_ERROR, "ActionGetEDIDStatus",
                        "edid_payload is NULL"));
        status = ILLEGAL_PARAMETER;
    }

    HDTV_DBG((MW_LOG_DEBUG, "ActionGetEDIDStatus",
                    "Return status: %d", status));

    return status;
}

#ifdef FEATURE_DEBUG_DIAGNOSTICS
/*******************************************************************************
 *
 *  Function Name : ColorDepthStr
 *  Description   : Color depth to string
 *
 *
 *  Parameters    : UBYTE colour_depth
 *
 *
 *  Returns       : char *
 *
 ******************************************************************************/
static char *ColorDepthStr(UBYTE colour_depth)
{
    int i;

    switch (colour_depth)
    {
        case SHIM_HDMI_COLOUR_DEPTH_8:
            i = 0;
            break;

        case SHIM_HDMI_COLOUR_DEPTH_10:
            i = 1;
            break;

        case SHIM_HDMI_COLOUR_DEPTH_12:
            i = 2;
            break;

        case SHIM_HDMI_COLOUR_DEPTH_16:
            i = 3;
            break;

        default:
            i = 4;
            break;
    }

    return f_str_color_depth[i];
}

/*******************************************************************************
 *
 *  Function Name : PixelFormatStr
 *  Description   : pixel format to string
 *
 *  Parameters    : UBYTE pixel_format
 *
 *  Returns       : char *
 *
 ******************************************************************************/
static char *PixelFormatStr(UBYTE pixel_format)
{
    int i;

    switch (pixel_format)
    {
        case SHIM_HDMI_PIXEL_FORMAT_RGB:
            i = 0;
            break;

        case SHIM_HDMI_PIXEL_FORMAT_YCbCr422:
            i = 1;
            break;

        case SHIM_HDMI_PIXEL_FORMAT_YCbCr444:
            i = 2;
            break;

        case SHIM_HDMI_PIXEL_FORMAT_YCbCr420:
            i = 3;
            break;

        default:
            i = 4;
            break;
    }

    return f_str_pixel_format[i];
}

static DIGITAL_AUDIO_FORMAT_PREFERNCE ConvertAudioSrcToFormat(DIGITAL_AUDIO_SOURCES src, DIGITAL_AUDIO_FORMAT_PREFERNCE user_pref)
{
        DIGITAL_AUDIO_FORMAT_PREFERNCE format = DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF;

        switch(src)
        {
            case PASS_THROUGH_AUDIO:
                format = user_pref;
                break;
            default:
                format = (DIGITAL_AUDIO_FORMAT_PREFERNCE)src;
                break;
        }

        return format;

}
/*******************************************************************************
 *
 *  Function Name : PrintAudioOutPutInfo
 *  Description   : Generates audio output info in readable format
 *                  format
 *
 *  Parameters    : DIGITAL_AUDIO_OUTPUT_TYPE output_type[in] audio output info
 *                  UBYTE *diag_buffer[out]: buffer for diag info
 *                  USHORT buffer_size[in]: length of the buffer
 *
 *
 *  Returns       : bytes written
 *
 ******************************************************************************/
static int PrintAudioOutPutInfo(DIGITAL_AUDIO_OUTPUT_TYPE output_type,UBYTE *diag_buffer, USHORT buffer_size)
{
    DIGITAL_AUDIO_PORT_INFO audio_port_info;

    int bytes_written = 0;
    int bytes_remain = buffer_size;
    int total_bytes_written = 0;
    int i;

    GetAudioPortInfo(
                output_type,
                &audio_port_info);


    do
    {

        if (audio_port_info.output_inuse == FALSE)
        {
            break;
        }

        bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                bytes_remain,
                                " \n%s Audio : %s\n",
                                (output_type == DIGITAL_AUDIO_HDMI_OUTPUT) ? "HDMI" : "SPDIF",
                                (audio_port_info.enabled == TRUE) ? "Enabled" : "Disabled");

        bytes_remain -= bytes_written;
        total_bytes_written += bytes_written;

        if (bytes_remain <=0)
        {
            break;
        }

        if (audio_port_info.enabled == FALSE)
        {
            break;
        }

        if (audio_port_info.user_pref_format > DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PLUS_PREF)
        {
            i = 0;
        }
        else
        {
            i = audio_port_info.user_pref_format + 1;
        }

        bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                bytes_remain,
                                "User Preference : %s\n",
                                f_str_audio_format_pref[i]);

        bytes_remain -= bytes_written;
        total_bytes_written += bytes_written;

        if (bytes_remain <=0)
        {
            break;
        }

        audio_port_info.current_set_format = ConvertAudioSrcToFormat(audio_port_info.current_set_format, audio_port_info.user_pref_format);
        if (audio_port_info.current_set_format > DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PLUS_PREF)
        {
            i = 0;
        }
        else
        {
            i = audio_port_info.current_set_format + 1;
        }

        printf ("AUD> audio_port_info.current_set_format %u, i %u\n", audio_port_info.current_set_format, i);
        bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                bytes_remain,
                                "Current Output : %s\n",
                                f_str_audio_format_pref[i]);

        bytes_remain -= bytes_written;
        total_bytes_written += bytes_written;

        if (bytes_remain <=0)
        {
            break;
        }

    }while (0);

    return total_bytes_written;
}

/*******************************************************************************
 *
 *  Function Name : PrintEDIDAudioFormats
 *  Description   : prints all the audio formats supported by the HDMI
 *
 *
 *  Parameters    : UBYTE *diag_buffer[out]: buffer for diag info
 *                  USHORT buffer_size[in]: length of the buffer
 *
 *
 *  Returns       : void
 *
 *
 *  Returns       : bytes written
 *
 ******************************************************************************/
static int PrintEDIDAudioFormats(UBYTE *diag_buffer, USHORT buffer_size)
{
    int bytes_written = 0;
    int bytes_remain = buffer_size;
    int i;
    int temp;
    int total_bytes_written = 0;

    do
    {
        if (f_am_short.num_audio_modes > 0)
        {
            bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                    bytes_remain,
                                    " \nHDMI Audio Formats\n");

            bytes_remain -= bytes_written;
            total_bytes_written += bytes_written;

            if (bytes_remain <=0)
            {
                break;
            }
        }


        for (i=0;i<f_am_short.num_audio_modes;i++)
        {
            if (f_am_short.audio_mode[i].format < MAX_EDID_AUDIO_FORMAT)
            {
                temp = f_am_short.audio_mode[i].format;
                bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                        bytes_remain,
                                        " %s : %u channels\n",
                                        f_str_audio_mode[temp],
                                        f_am_short.audio_mode[i].nrChannels);

                bytes_remain -= bytes_written;

                }
            else
            {
                temp = 0;
            bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                    bytes_remain,
                                    " %s (%u):  %u channels\n",
                                    f_str_audio_mode[temp],
                                    f_am_short.audio_mode[i].format,
                                    f_am_short.audio_mode[i].nrChannels);

            bytes_remain -= bytes_written;

                }

            total_bytes_written += bytes_written;

            if (bytes_remain <=0)
            {
                break;
            }
        }

        if (bytes_remain <=0)
        {
            break;
        }
    }while (0);

    return total_bytes_written;
}

/*******************************************************************************
 *
 *  Function Name : PrintVideoCodeCap
 *  Description   : prints the video format of a given video code in
 *                  readable format
 *
 *  Parameters    : HDISHIM_HDMI_PixelFormats *vic[in]: video format information
 *                  UBYTE *diag_buffer[out]: buffer for diag info
 *                  USHORT buffer_size[in]: length of the buffer
 *                  UBYTE video_code[in]: video code
 *
 *
 *  Returns       : void
 *
 *
 *  Returns       : bytes written
 *
 ******************************************************************************/
static int PrintVideoCodeCap(HDISHIM_HDMI_PixelFormats *vic, UBYTE *diag_buffer, USHORT buffer_size, UBYTE video_code)
{
    UBYTE caps;
    int bytes_written = 0;
    int bytes_remain = buffer_size;
    int total_bytes_written = 0;
    BOOLEAN multiple_values = FALSE;

    /* Format Example */
    /* RGB(8,10) YCbCr422(8,12) YCbCr444(10) YCbCr420(8) */

    caps    = vic[video_code].bit8PixFmts
                        | vic[video_code].bit10PixFmts
                        | vic[video_code].bit12PixFmts
                        | vic[video_code].bit16PixFmts;

    do{
        if (caps==0)
        {
            break;
        }

        if (caps & SHIM_HDMI_PIXEL_FORMAT_RGB)
        {
            multiple_values = FALSE;
            bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                    bytes_remain,
                                    "%s(",
                                    PixelFormatStr(SHIM_HDMI_PIXEL_FORMAT_RGB));

            bytes_remain -= bytes_written;
            total_bytes_written += bytes_written;

            if (bytes_remain <=0)
            {
                break;
            }

            if (vic[video_code].bit8PixFmts & SHIM_HDMI_PIXEL_FORMAT_RGB)
            {
                bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                        bytes_remain,
                                        "%s",
                                        ColorDepthStr(SHIM_HDMI_COLOUR_DEPTH_8));

                multiple_values = TRUE;

                bytes_remain -= bytes_written;
                total_bytes_written += bytes_written;

                if (bytes_remain <=0)
                {
                    break;
                }
            }


            if (vic[video_code].bit10PixFmts & SHIM_HDMI_PIXEL_FORMAT_RGB)
            {
                bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                        bytes_remain,
                                        (multiple_values) ? ",%s" :"%s",
                                        ColorDepthStr(SHIM_HDMI_COLOUR_DEPTH_10));

                multiple_values = TRUE;

                bytes_remain -= bytes_written;
                total_bytes_written += bytes_written;

                if (bytes_remain <=0)
                {
                    break;
                }
            }

            if (vic[video_code].bit12PixFmts & SHIM_HDMI_PIXEL_FORMAT_RGB)
            {
                bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                        bytes_remain,
                                        (multiple_values) ? ",%s" :"%s",
                                        ColorDepthStr(SHIM_HDMI_COLOUR_DEPTH_12));

                multiple_values = TRUE;

                bytes_remain -= bytes_written;
                total_bytes_written += bytes_written;

                if (bytes_remain <=0)
                {
                    break;
                }
            }

            if (vic[video_code].bit16PixFmts & SHIM_HDMI_PIXEL_FORMAT_RGB)
            {
                bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                        bytes_remain,
                                        (multiple_values) ? ",%s" :"%s",
                                        ColorDepthStr(SHIM_HDMI_COLOUR_DEPTH_16));

                multiple_values = TRUE;

                bytes_remain -= bytes_written;
                total_bytes_written += bytes_written;

                if (bytes_remain <=0)
                {
                    break;
                }
            }

            *(diag_buffer+total_bytes_written) = ')';
            total_bytes_written++;
            bytes_remain--;

            if (bytes_remain <=0)
            {
                break;
            }
        }

        if (caps & SHIM_HDMI_PIXEL_FORMAT_YCbCr422)
        {
            multiple_values = FALSE;
            bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                    bytes_remain,
                                    "%s(",
                                    PixelFormatStr(SHIM_HDMI_PIXEL_FORMAT_YCbCr422));

            bytes_remain -= bytes_written;
            total_bytes_written += bytes_written;

            if (bytes_remain <=0)
            {
                break;
            }

            if (vic[video_code].bit8PixFmts & SHIM_HDMI_PIXEL_FORMAT_YCbCr422)
            {
                bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                        bytes_remain,
                                        "%s",
                                        ColorDepthStr(SHIM_HDMI_COLOUR_DEPTH_8));

                multiple_values = TRUE;

                bytes_remain -= bytes_written;
                total_bytes_written += bytes_written;

                if (bytes_remain <=0)
                {
                    break;
                }
            }


            if (vic[video_code].bit10PixFmts & SHIM_HDMI_PIXEL_FORMAT_YCbCr422)
            {
                bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                        bytes_remain,
                                        (multiple_values) ? ",%s" :"%s",
                                        ColorDepthStr(SHIM_HDMI_COLOUR_DEPTH_10));

                multiple_values = TRUE;

                bytes_remain -= bytes_written;
                total_bytes_written += bytes_written;

                if (bytes_remain <=0)
                {
                    break;
                }
            }

            if (vic[video_code].bit12PixFmts & SHIM_HDMI_PIXEL_FORMAT_YCbCr422)
            {
                bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                        bytes_remain,
                                        (multiple_values) ? ",%s" :"%s",
                                        ColorDepthStr(SHIM_HDMI_COLOUR_DEPTH_12));

                multiple_values = TRUE;

                bytes_remain -= bytes_written;
                total_bytes_written += bytes_written;

                if (bytes_remain <=0)
                {
                    break;
                }
            }

            if (vic[video_code].bit16PixFmts & SHIM_HDMI_PIXEL_FORMAT_YCbCr422)
            {
                bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                        bytes_remain,
                                        (multiple_values) ? ",%s" :"%s",
                                        ColorDepthStr(SHIM_HDMI_COLOUR_DEPTH_16));

                multiple_values = TRUE;

                bytes_remain -= bytes_written;
                total_bytes_written += bytes_written;

                if (bytes_remain <=0)
                {
                    break;
                }
            }

            *(diag_buffer+total_bytes_written) = ')';
            total_bytes_written++;
            bytes_remain--;

            if (bytes_remain <=0)
            {
                break;
            }
        }

        if (caps & SHIM_HDMI_PIXEL_FORMAT_YCbCr444)
        {
            multiple_values = FALSE;
            bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                    bytes_remain,
                                    "%s(",
                                    PixelFormatStr(SHIM_HDMI_PIXEL_FORMAT_YCbCr444));

            bytes_remain -= bytes_written;
            total_bytes_written += bytes_written;

            if (bytes_remain <=0)
            {
                break;
            }

            if (vic[video_code].bit8PixFmts & SHIM_HDMI_PIXEL_FORMAT_YCbCr444)
            {
                bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                        bytes_remain,
                                        "%s",
                                        ColorDepthStr(SHIM_HDMI_COLOUR_DEPTH_8));

                multiple_values = TRUE;

                bytes_remain -= bytes_written;
                total_bytes_written += bytes_written;

                if (bytes_remain <=0)
                {
                    break;
                }
            }


            if (vic[video_code].bit10PixFmts & SHIM_HDMI_PIXEL_FORMAT_YCbCr444)
            {
                bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                        bytes_remain,
                                        (multiple_values) ? ",%s" :"%s",
                                        ColorDepthStr(SHIM_HDMI_COLOUR_DEPTH_10));

                multiple_values = TRUE;

                bytes_remain -= bytes_written;
                total_bytes_written += bytes_written;

                if (bytes_remain <=0)
                {
                    break;
                }
            }

            if (vic[video_code].bit12PixFmts & SHIM_HDMI_PIXEL_FORMAT_YCbCr444)
            {
                bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                        bytes_remain,
                                        (multiple_values) ? ",%s" :"%s",
                                        ColorDepthStr(SHIM_HDMI_COLOUR_DEPTH_12));

                multiple_values = TRUE;

                bytes_remain -= bytes_written;
                total_bytes_written += bytes_written;

                if (bytes_remain <=0)
                {
                    break;
                }
            }

            if (vic[video_code].bit16PixFmts & SHIM_HDMI_PIXEL_FORMAT_YCbCr444)
            {
                bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                        bytes_remain,
                                        (multiple_values) ? ",%s" :"%s",
                                        ColorDepthStr(SHIM_HDMI_COLOUR_DEPTH_16));

                multiple_values = TRUE;

                bytes_remain -= bytes_written;
                total_bytes_written += bytes_written;

                if (bytes_remain <=0)
                {
                    break;
                }
            }

            *(diag_buffer+total_bytes_written) = ')';
            total_bytes_written++;
            bytes_remain--;

            if (bytes_remain <=0)
            {
                break;
            }
        }

        if (caps & SHIM_HDMI_PIXEL_FORMAT_YCbCr420)
        {
            multiple_values = FALSE;
            bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                    bytes_remain,
                                    "%s(",
                                    PixelFormatStr(SHIM_HDMI_PIXEL_FORMAT_YCbCr420));

            bytes_remain -= bytes_written;
            total_bytes_written += bytes_written;

            if (bytes_remain <=0)
            {
                break;
            }

            if (vic[video_code].bit8PixFmts & SHIM_HDMI_PIXEL_FORMAT_YCbCr420)
            {
                bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                        bytes_remain,
                                        "%s",
                                        ColorDepthStr(SHIM_HDMI_COLOUR_DEPTH_8));

                multiple_values = TRUE;

                bytes_remain -= bytes_written;
                total_bytes_written += bytes_written;

                if (bytes_remain <=0)
                {
                    break;
                }
            }


            if (vic[video_code].bit10PixFmts & SHIM_HDMI_PIXEL_FORMAT_YCbCr420)
            {
                bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                        bytes_remain,
                                        (multiple_values) ? ",%s" :"%s",
                                        ColorDepthStr(SHIM_HDMI_COLOUR_DEPTH_10));

                multiple_values = TRUE;

                bytes_remain -= bytes_written;
                total_bytes_written += bytes_written;

                if (bytes_remain <=0)
                {
                    break;
                }
            }

            if (vic[video_code].bit12PixFmts & SHIM_HDMI_PIXEL_FORMAT_YCbCr420)
            {
                bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                        bytes_remain,
                                        (multiple_values) ? ",%s" :"%s",
                                        ColorDepthStr(SHIM_HDMI_COLOUR_DEPTH_12));

                multiple_values = TRUE;

                bytes_remain -= bytes_written;
                total_bytes_written += bytes_written;

                if (bytes_remain <=0)
                {
                    break;
                }
            }

            if (vic[video_code].bit16PixFmts & SHIM_HDMI_PIXEL_FORMAT_YCbCr420)
            {
                bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                        bytes_remain,
                                        (multiple_values) ? ",%s" :"%s",
                                        ColorDepthStr(SHIM_HDMI_COLOUR_DEPTH_16));

                multiple_values = TRUE;

                bytes_remain -= bytes_written;
                total_bytes_written += bytes_written;

                if (bytes_remain <=0)
                {
                    break;
                }
            }

            *(diag_buffer+total_bytes_written) = ')';
            total_bytes_written++;
            bytes_remain--;

            if (bytes_remain <=0)
            {
                break;
            }

        }

        *(diag_buffer+total_bytes_written) = '\n';
        total_bytes_written++;
        bytes_remain--;

        if (bytes_remain <=0)
        {
            break;
        }

    }while(0);

    return total_bytes_written;
}

/*******************************************************************************
 *
 *  Function Name : ExtVideoCodeToVideoCode
 *  Description   : converts the extended video code into corresponding video
 *                  code [refer HDMI spec]
 *
 *  Parameters    : UBYTE ext_video_code[in]: extended video code
 *
 *
 *  Returns       : video code
 *
 ******************************************************************************/
static UBYTE ExtVideoCodeToVideoCode(UBYTE ext_video_code)
{
    UBYTE vic = 0;

    switch (ext_video_code)
    {
        case HDI_HDMI_VIC_4Kx2K_24Hz:
            vic = HDTV_VID_CODE_3840x2160_P_2398_24_AR16_9;
            break;

        case HDI_HDMI_VIC_4Kx2K_25Hz:
            vic = HDTV_VID_CODE_3840x2160_P_25_AR16_9;
            break;

        case HDI_HDMI_VIC_4Kx2K_30Hz:
            vic = HDTV_VID_CODE_3840x2160_P_2997_30_AR16_9;
            break;

        default:
            break;
    }

    return vic;
}

/*******************************************************************************
 *
 *  Function Name : HDTVAvOutputDiag
 *  Description   : Generates HDMI related diagnostic information in human readable
 *                  format
 *
 *  Parameters    : UBYTE *diag_buffer[out]: buffer for diag info
 *                  USHORT buffer_size[in]: length of the buffer
 *
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS HDTVAvOutputDiag(UBYTE *diag_buffer, USHORT buffer_size)
{
    HDI_SHIM_HDMI_DIAG diag;
    HDI_STATUS  hdi_status;

    HDISHIM_HDMI_PixelFormats   tv_caps[MAX_SVD_VIDEO_MODE];
    HDISHIM_HDMI_PixelFormats   drv_caps[MAX_SVD_VIDEO_MODE];

    UBYTE   vic = 0;
    int bytes_written = 0;
    int bytes_remain = buffer_size;
    int total_bytes_written = 0;

    int i;

    diag.tv    = tv_caps;
    diag.drv   = drv_caps;
    diag.num_tv    = diag.num_drv = MAX_SVD_VIDEO_MODE;

    memset(tv_caps, 0, sizeof(tv_caps));
    memset(drv_caps, 0, sizeof(drv_caps));


    /* Try to Get the HDMI diagnostics from SHIM */
    hdi_status = HDISHIM_GetHDMIOutputDiag(0, &diag);

    switch (hdi_status)
    {
        case OK:
        {
            /* HDMI diagnostics from SHIM */
            do
            {
                /* EEDID Preference */
                bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                        bytes_remain,
                                        "HDMI Diagnostics\nEEDID Preference : %s\nEDID : %s Present\n\n",
                                        (diag.eedid_preference == TRUE) ? "ON": "OFF",
                                        (diag.edid_retrieval == TRUE) ? "": "not");

                bytes_remain -= bytes_written;
                total_bytes_written += bytes_written;

                if (bytes_remain <=0)
                {
                    break;
                }


                /* Current Video Code */
                /* Eg. 1920x1080p@60 16:9 */
                if (diag.video_code != 0)
                {
                    if (diag.video_code < MAX_SVD_VIDEO_MODE)
                    {
                        vic = diag.video_code;
                    }
                }
                else if (diag.ext_video_code != 0)
                {
                    vic = ExtVideoCodeToVideoCode(diag.ext_video_code);
                }

                /* Current Video Format */
                /* Eg. RGB 8 bpp */

                bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                        bytes_remain,
                                        "\nCurrent Settings:\n %s %s %s bpp\n",
                                        f_video_mode_str[vic],
                                        PixelFormatStr(diag.pixel_format),
                                        ColorDepthStr(diag.colour_depth));

                bytes_remain -= bytes_written;
                total_bytes_written += bytes_written;

                if (bytes_remain <=0)
                {
                    break;
                }


                /* Driver Capabilites of Current Video Code */
                /* Eg. STB : RGB(8,10) YCbCr422(10) YCbCr444(8) */
                bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                        bytes_remain,
                                        " Based On\n  STB : ");

                bytes_remain -= bytes_written;
                total_bytes_written += bytes_written;

                if (bytes_remain <=0)
                {
                    break;
                }

                bytes_written = PrintVideoCodeCap(diag.drv, diag_buffer+total_bytes_written, bytes_remain, vic);

                bytes_remain -= bytes_written;
                total_bytes_written += bytes_written;

                if (bytes_remain <=0)
                {
                    break;
                }

                if (diag.edid_retrieval)
                {
                    /* EDID is Available */
                    /* TV Capabilites of Current Video Code */
                    /* Eg. TV : RGB(8,10) YCbCr422(10) YCbCr444(8) */
                    if (diag.tv[vic].bit8PixFmts || diag.tv[vic].bit10PixFmts || diag.tv[vic].bit12PixFmts || diag.tv[vic].bit16PixFmts)
                    {
                        bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                                bytes_remain,
                                                "  TV : ");

                        bytes_remain -= bytes_written;
                        total_bytes_written += bytes_written;

                        if (bytes_remain <=0)
                        {
                            break;
                        }

                        bytes_written = PrintVideoCodeCap(diag.tv, diag_buffer+total_bytes_written, bytes_remain, vic);

                        bytes_remain -= bytes_written;
                        total_bytes_written += bytes_written;

                        if (bytes_remain <=0)
                        {
                            break;
                        }
                    }
                    else
                    {
                        bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                                bytes_remain,
                                                "  TV : Not Supported");

                        bytes_remain -= bytes_written;
                        total_bytes_written += bytes_written;

                        if (bytes_remain <=0)
                        {
                            break;
                        }
                    }
                }

                bytes_written = PrintAudioOutPutInfo(DIGITAL_AUDIO_HDMI_OUTPUT,
                                    diag_buffer+total_bytes_written,
                                    bytes_remain);

                bytes_remain -= bytes_written;
                total_bytes_written += bytes_written;

                if (bytes_remain <=0)
                {
                    break;
                }


                bytes_written = PrintAudioOutPutInfo(DIGITAL_AUDIO_IEC958_OUTPUT,
                                        diag_buffer+total_bytes_written,
                                        bytes_remain);

                bytes_remain -= bytes_written;
                total_bytes_written += bytes_written;

                if (bytes_remain <=0)
                {
                    break;
                }



                if (diag.hdmi_version >= SHIM_HDMI_SPEC_HDMI_2_0)
                {
                    diag.hdmi_version = SHIM_HDMI_SPEC_HDMI_2_0;
                }

                bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                        bytes_remain,
                                        " \nHDMI Version : %s\n",
                                        f_str_hdmi_ver[diag.hdmi_version-1]);

                bytes_remain -= bytes_written;
                total_bytes_written += bytes_written;

                if (bytes_remain <=0)
                {
                    break;
                }

                bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                        bytes_remain,
                                        "\nHDCP : %s in stream\n",
                                        GetHDCPEnableData() ? "ENABLED" : "DISABLED");

                bytes_remain -= bytes_written;
                total_bytes_written += bytes_written;

                if (bytes_remain <=0)
                {
                    break;
                }

                bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                        bytes_remain,
                                        "\nHDCP Version\n TV  : %s\n",
                                        f_str_hdcp_ver[diag.hdcp_version_tv]);

                bytes_remain -= bytes_written;
                total_bytes_written += bytes_written;

                if (bytes_remain <=0)
                {
                    break;
                }

                if (diag.hdcp_requested)
                {
                    bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                            bytes_remain,
                                            " STB  : %s\n",
                                            f_str_hdcp_ver[diag.curr_hdcp_protocol]);
                }
                else
                {
                    bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                            bytes_remain,
                                            " STB  : %s\n",
                                            f_str_hdcp_ver[0]);
                }

                bytes_remain -= bytes_written;
                total_bytes_written += bytes_written;

                if (bytes_remain <=0)
                {
                    break;
                }

                bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                        bytes_remain,
                                        "\nHDCP Encryption : %s\n",
                                        diag.hdcp_encrypted ? "ON" : "OFF");

                bytes_remain -= bytes_written;
                total_bytes_written += bytes_written;

                if (bytes_remain <=0)
                {
                    break;
                }

                if (f_hdmi_hdcp_status >= MAX_HDCP_STATUS)
                {
                    i = 0;
                }
                else
                {
                    i =  f_hdmi_hdcp_status + 1;
                }

                bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                        bytes_remain,
                                        "HDCP STATUS  : %s\n",
                                        f_str_hdcp_status[i]);

                bytes_remain -= bytes_written;
                total_bytes_written += bytes_written;

                if (bytes_remain <=0)
                {
                    break;
                }

                if (diag.edid_retrieval)
                {
                    /* EDID is Available */
                    /* Driver + TV Capabilites of All Video Codes */
                    bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                            bytes_remain,
                                            " \nVideo Formats Supported :\n");

                    bytes_remain -= bytes_written;
                    total_bytes_written += bytes_written;

                    if (bytes_remain <=0)
                    {
                        break;
                    }

                    /* Eg. STB : RGB(8,10) YCbCr422(10) YCbCr444(8) */
                    /* Eg. TV : RGB(8) YCbCr422(10) YCbCr444(10) */

                    for (i=1; i<diag.num_drv; i++)
                    {
                        /* STB Capabilities are given Higher Priority */
                        if (diag.drv[i].bit8PixFmts || diag.drv[i].bit10PixFmts || diag.drv[i].bit12PixFmts || diag.drv[i].bit16PixFmts)
                        {
                            bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                                    bytes_remain,
                                                    " \n%s\n",
                                                    f_video_mode_str[i]);

                            bytes_remain -= bytes_written;
                            total_bytes_written += bytes_written;

                            if (bytes_remain <=0)
                            {
                                break;
                            }

                            bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                                    bytes_remain,
                                                    " STB : ");

                            bytes_remain -= bytes_written;
                            total_bytes_written += bytes_written;

                            if (bytes_remain <=0)
                            {
                                break;
                            }


                            bytes_written = PrintVideoCodeCap(diag.drv, diag_buffer+total_bytes_written, bytes_remain, i);

                            bytes_remain -= bytes_written;
                            total_bytes_written += bytes_written;

                            if (bytes_remain <=0)
                            {
                                break;
                            }

                            if (diag.tv[i].bit8PixFmts || diag.tv[i].bit10PixFmts || diag.tv[i].bit12PixFmts || diag.tv[i].bit16PixFmts)
                            {
                                bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                                        bytes_remain,
                                                        " TV : ");

                                bytes_remain -= bytes_written;
                                total_bytes_written += bytes_written;

                                if (bytes_remain <=0)
                                {
                                    break;
                                }
                                bytes_written = PrintVideoCodeCap(diag.tv, diag_buffer+total_bytes_written, bytes_remain, i);

                                bytes_remain -= bytes_written;
                                total_bytes_written += bytes_written;

                                if (bytes_remain <=0)
                                {
                                    break;
                                }
                            }
                            else
                            {
                                bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                                        bytes_remain,
                                                        " TV : Not Supported\n");

                                bytes_remain -= bytes_written;
                                total_bytes_written += bytes_written;

                                if (bytes_remain <=0)
                                {
                                    break;
                                }


                            }
                        }
                    }

                    if (bytes_remain <=0)
                    {
                        break;
                    }

                    for (i=1; i<diag.num_tv; i++)
                    {
                        if ((!(diag.drv[i].bit8PixFmts || diag.drv[i].bit10PixFmts || diag.drv[i].bit12PixFmts || diag.drv[i].bit16PixFmts))
                            && ((diag.tv[i].bit8PixFmts || diag.tv[i].bit10PixFmts || diag.tv[i].bit12PixFmts || diag.tv[i].bit16PixFmts)))
                        {
                            bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                                    bytes_remain,
                                                    " \n%s\n",
                                                    f_video_mode_str[i]);

                            bytes_remain -= bytes_written;
                            total_bytes_written += bytes_written;

                            if (bytes_remain <=0)
                            {
                                break;
                            }

                            bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                                    bytes_remain,
                                                    " TV : ");

                            bytes_remain -= bytes_written;
                            total_bytes_written += bytes_written;

                            if (bytes_remain <=0)
                            {
                                break;
                            }

                            bytes_written = PrintVideoCodeCap(diag.tv, diag_buffer+total_bytes_written, bytes_remain, i);

                            bytes_remain -= bytes_written;
                            total_bytes_written += bytes_written;

                            if (bytes_remain <=0)
                            {
                                break;
                            }
                        }

                    }

                    if (bytes_remain <=0)
                    {
                        break;
                    }

                }
                else
                {
                    /* EDID is not available */
                    for (i=1; i<diag.num_drv; i++)
                    {
                        /* Print only the STB Capabilities */
                        if (diag.drv[i].bit8PixFmts || diag.drv[i].bit10PixFmts || diag.drv[i].bit12PixFmts || diag.drv[i].bit16PixFmts)
                        {
                            bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                                    bytes_remain,
                                                    " \n%s\n",
                                                    f_video_mode_str[i]);

                            bytes_remain -= bytes_written;
                            total_bytes_written += bytes_written;

                            if (bytes_remain <=0)
                            {
                                break;
                            }

                            bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                                    bytes_remain,
                                                    " STB : ");

                            bytes_remain -= bytes_written;
                            total_bytes_written += bytes_written;

                            if (bytes_remain <=0)
                            {
                                break;
                            }


                            bytes_written = PrintVideoCodeCap(diag.drv, diag_buffer+total_bytes_written, bytes_remain, i);

                            bytes_remain -= bytes_written;
                            total_bytes_written += bytes_written;

                            if (bytes_remain <=0)
                            {
                                break;
                            }
                        }
                    }

                    if (bytes_remain <=0)
                    {
                        break;
                    }
                }

                PrintEDIDAudioFormats(diag_buffer+total_bytes_written, bytes_remain);

            }while (0);
        }
            break;

        case PORT_ERROR:
        case HARDWARE_RESTRICTION:
        {
            bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                    bytes_remain,
                                    "HDMI Not Available\n \n");

            bytes_remain -= bytes_written;
            total_bytes_written += bytes_written;
        }
            break;

        default:
        {
            bytes_written = snprintf((char *)diag_buffer+total_bytes_written,
                                    bytes_remain,
                                    "HDMI State Unknown\n \n");

            bytes_remain -= bytes_written;
            total_bytes_written += bytes_written;
        }
            break;

    }

    return OK;
}
#endif /*FEATURE_DEBUG_DIAGNOSTICS*/

#endif /* HDTV */

