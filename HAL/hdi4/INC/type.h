/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    INCLUDE
*  Task/Module Name    :    API HDI CORE and APPLICATIONS
*  File Name           :    type.h
*  Author              :
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.14  $$Author:   jhoonshin  $$Date:   Jan 12 2009 18:47:36  $
*
******************************************************************************/

#ifndef TYPE_H
#define TYPE_H

#ifdef ENABLE_GCC_COMPILATION
#include <time.h>
#endif

#if defined(_CC3) && !defined(_EMMA2)
#pragma no_switch_jump_table
#endif

#ifndef _MRI
#define packed
#define interrupt
#endif /* #ifndef _MRI */

#ifndef NULL
#ifndef __cplusplus
#define NULL ((void *)0)
#else
#define NULL 0
#endif
#endif

#ifndef __wtypes_h__
typedef enum boolean
{
    FALSE = 0,
    TRUE  = 1
} BOOLEAN;
#endif /* __wtypes_h__ */

typedef unsigned char       UBYTE;      /* Unsigned  8 bit quantity  */
#ifndef _INC_WINDOWS
typedef   signed char        BYTE;      /* Signed    8 bit quantity  */
#endif
typedef unsigned short int  USHORT;     /* Unsigned 16 bit quantity  */
typedef   signed short int   SHORT;     /* Signed   16 bit quantity  */
typedef unsigned long  int  ULONG;      /* Unsigned 32 bit quantity  */
#ifndef _INC_WINDOWS
typedef   signed long  int   LONG;      /* Signed   32 bit quantity  */
#endif

typedef void* TAG;


/* general purpose return values */
#define OK     0
#define NOT_OK 1

/* NDS Time Structure  for days & seconds */
typedef struct nds_time
{
    ULONG   mutc;
    USHORT  mjd;
}NDS_TIME;


typedef struct osdyuvcolour
{
  UBYTE y;
  UBYTE u;
  UBYTE v;
  UBYTE transp;
} OSDYUVCOLOUR;


typedef enum colour_depth
{
    FOUR_COLOURS     = 0,
    SIXTEEN_COLOURS  = 1,
    TWO_FIVE_SIX_COLOURS  = 2,
    SIXTEEN_BIT_COLOURS = 4,
    TWENTYFOUR_BIT_COLOURS = 8,
    THIRTYTWO_BIT_COLOURS =16
} COLOUR_DEPTH;

typedef enum osd_pages
{
    OSD_PAGE_0 = 0,
    OSD_PAGE_1 = 1
} OSD_PAGES;

typedef enum bpp
{
    BPP1,
    BPP2,
    BPP4,
    BPP8,
    BPP32
} BPP;


/* table_id_combinations */
typedef enum table_id_combinations
{
    EXTENSIONS_NONE  = 0,
    EXTENSIONS_1     = 1,
    EXTENSIONS_12    = 2,
    EXTENSIONS_123   = 3
} TABLE_ID_COMBINATIONS;


/* the following definitions were originally defined in hditype.h */
typedef enum video_standards
{
    CS_PAL_BG    = 0,
    CS_PAL_I     = 1,
    CS_PAL_N     = 2,
    CS_SECAM     = 3,
    CS_NTSC_625  = 4,
    CS_NTSC_M    = 5,
    CS_PAL_M     = 6,
    CS_SECAM_M   = 7,
    CS_PAL_525   = 8,
    CS_PAL_DK    = 9,
    CS_PAL_H     = 10,
    CS_SECAM_BG  = 11,
    CS_SECAM_DK  = 12
} VIDEO_STANDARDS;


/* the following definitions were originally defined in hdivideo.h */
typedef enum aspect_ratios
{
    AR16_9  = 0,
    AR4_3   = 1
} ASPECT_RATIOS;

typedef enum frame_rates
{
    FR_25HZ    = 0,  /* Interlaced */
    FR_50HZ    = 1,  /* Interlaced */
    FR_30HZ    = 2,  /* Interlaced */
    FR_60HZ    = 3,  /* Interlaced */
    FR_29_97HZ = 4,  /* Interlaced */
    FR_59_94HZ = 5,  /* Interlaced */
    FR_24        = 6,  /* progressive */
    FR_25PHZ     = 7,  /* progressive */
    FR_50PHZ     = 8,  /* progressive */
    FR_30PHZ     = 9,  /* progressive */
    FR_60PHZ     = 10, /* progressive */
    FR_29_97PHZ  = 11, /* progressive */
    FR_59_94PHZ  = 12, /* progressive */
    FR_23_976PHZ = 13  /* progressive */
} FRAME_RATES;

typedef enum video_stop_modes
{
    FZ_FRAME   = 0,
    FZ_BLACK   = 1,
    FZ_DEFAULT = 2
} VIDEO_STOP_MODES;

typedef enum tv_aspect_ratios
{
    TV_4_3         = 0,
    TV_16_9        = 1,
    TV_ALL_RATIOS  = 2
} TV_ASPECT_RATIOS;

typedef enum ttxt_modes
{
    TTXT_MODE_OFF  = 0,
    TTXT_MODE_ON   = 1
} TTXT_MODES;


/* the following definitions were originally defined in hdiaudio.h */
typedef enum audio_coding_standards
{
    MPEG  = 0,
    AC3   = 1
} AUDIO_CODING_STANDARDS;

typedef enum mpeg_a_spl_freqs
{
    SAMPLING_44_1  = 0,
    SAMPLING_48    = 1,
    SAMPLING_32    = 2
} MPEG_A_SPL_FREQS;

typedef enum mpeg_a_modes
{
    STEREO_MODE          = 0,
    JOINT_STEREO_MODE    = 1,
    DUAL_CHANNEL_MODE    = 2,
    SINGLE_CHANNEL_MODE  = 3
} MPEG_A_MODES;

typedef enum mpeg_a_emphasis
{
    EMPHASIS_NONE       = 0,
    EMPHASIS_15_50      = 1,
    EMPHASIS_CCITT_J17  = 2
} MPEG_A_EMPHASIS;

typedef struct mpeg_audio_parameters
{
    UBYTE            layer;
    UBYTE            bitrate_index;
    MPEG_A_SPL_FREQS sampling_frequency;
    MPEG_A_MODES     mode;
    MPEG_A_EMPHASIS  emphasis;
} MPEG_AUDIO_PARAMETERS;

typedef struct ac3_audio_parameters
{
    UBYTE sample_rate_code;
    UBYTE frame_rate_code;
    UBYTE audio_coding_mode;
    UBYTE bit_stream_mode;
} AC3_AUDIO_PARAMETERS;

typedef enum ac3_downmix_methods
{
    SURROUND_STEREO      = 0,
    CONVENTIONAL_STEREO  = 1
} AC3_DOWNMIX_METHODS;

typedef enum audio_routing
{
    AUDIO_NORMAL = 0,
    AUDIO_MONO   = 1,
    AUDIO_LEFT   = 2,
    AUDIO_RIGHT  = 3
} AUDIO_ROUTING;

typedef enum digital_audio_sources
{
    DECODED_PCM        = 0,
    UNDECODED_AC3      = 1, /*legacy box only */
    PASS_THROUGH_AUDIO = 1,
    TRANSCODED_AC3     = 2
} DIGITAL_AUDIO_SOURCES;

typedef enum digital_audio_output
{
    HDMI_OUTPUT,
    IEC958_OUTPUT
} DIGITAL_AUDIO_OUTPUT;

/* the following definitions were originally defined in hdidrive.h */
typedef enum operating_modes
{
    NORMAL_MODE    = 0,
    STANDBY_MODE   = 1,
    SHUTDOWN_MODE  = 2,
    PASSIVE_STANDBY_MODE = 3
} OPERATING_MODES;


/* the following definitions were originally defined in hdifront.h */
typedef enum rf_front_ends
{
    SATELLITE    = 0,
    CABLE        = 1,
    TERRESTRIAL  = 2,
    MEMORY       = 3,
    IP           = 4
} RF_FRONT_ENDS;

typedef enum satellite_rf_inputs
{
    MAIN  = 0,
    AUX   = 1
} SATELLITE_RF_INPUTS;

typedef enum polarisation_modes
{
    VOLTAGE_MODE             = 0,
    PULSE_MODE               = 1,
    CURRENT_MODE             = 2,
    NO_POLARISATION_CONTROL  = 3
} POLARISATION_MODES;



/* UHF Channel Numbering           */
/*                                 */
/* Country Codes:  EUR - Europe    */
/*                 CHI - China     */
/*                 JAP - Japan     */
/*                 AUS - Australia */

typedef enum
{
    EUR_UHF,
    CHI_UHF,
    USA_UHF,
    JAP_UHF,
    AUS_UHF,
    JAP_VHF,
    USA_VHF,
    WEU_VHF
} CHANNEL_MODE;

typedef unsigned long DEVICE_NO;

typedef enum file_status
{
    FILE_OK                  = 0x00,
    FILE_EOF                 = 0x01,
    NOT_FOUND                = 0x02,
    CREATE_FAILURE           = 0x03,
    DELETE_FAILURE           = 0x04,
    READ_ERROR               = 0x05,
    WRITE_ERROR              = 0x06,
    SHARE_ERROR              = 0x07,
    RESOURCE_ERROR           = 0x08,
    FILE_START_OF_FILE       = 0x09,
    WRITE_DELAY              = 0x0A,

    /* Following elems are applied to SHIM only, not for regular HDI project */
    SERVER_CONNECTION_ERROR  = 0x10,    /* Server not available */
    SERVER_ACCESS_FORBIDDEN  = 0x11,    /* Server rejected the request */
    SERVER_BUSY              = 0x12,    /* Server is busy */
    CLIENT_CONNECTION_FAILED = 0x13,    /* Client cannot open a socket */
    CLIENT_CONNECTION_LOST   = 0x14,    /* Client lost the network connection */
    NETWORK_READ_TIME_OUT    = 0x15     /* Read operation timed out due to network load. */
} FILE_STATUS;

typedef unsigned long XCONNECTION_HANDLE;

#define XCONNECTION_HANDLE_ILLEGAL 0xFFFFFFFFu
#define XCONNECTION_HANDLE_INVALID (0L)

#endif /* #ifndef TYPE_H */
