/*****************************************************************************
 *  Copyright (c) 2005  : NDS Ltd
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  SHIM
 *  Task/Module Name    :  HDI to CDI Conversion Layer
 *  File Name           :  shim_hdmi.h
 *  Author              :
 *  Originated          :  03/10/2008
 *
 *  Description         :  Header file for hdi2cdi debug macros
 *
 ******************************************************************************
 *
 *  Modification History  (Ref. CVS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.2  $$Author:   sitaramm  $$Date:   Oct  3 2008 10:00:00  $
 *
 ******************************************************************************/
/** \addtogroup STRUCAPI
*/
/*CQ=>ULive00667849 - setting aspect ratio during initialization stage v1.24 */
/*CQ=>ULive00667847 - HDMI/HDCP issues observed in DBS (Clone of 3 CQ's reported in SHIM1.0) v1.24 */
/*CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72 */
/*CQ=>ULive00879890 - CDI Issue 15 updates in SHIM 2.0 - v1.91 */
/*CQ=>ULive00859325 -HDMI 3D Feature Implementation in SHIM2.0 -v1.97*/
/*CQ=>ULive00971961 - Compilation error in projects without HDMI support v2.08 */
/*CQ=>ULive01143941 - CLONE of 972153: HDCP Doesnot work with Non Compliant TV v2.55 */
/*CQ=>ULive01464363 - SHIM2.0 changes to support HDMI-CEC [Consumer Electronics Control] - vCI_257 */
/*
CQ=>ULive01267629 - Implement the PIP feature in SHIM CI_284 (warnings removed)
CQ=>ULive01946190 - Implementation of Changes for HDMI CEC one touch play and key events.CI_455
CQ=>ULive02210192- Genie Tool Support: For HDMI CI_481, Removing warnings CI_482
CQ=>ULive02248962- 4k resolution Support from SHIM CI_515
CQ=>ULive02316193 - EEDID parsing for Short Video Descriptor and YCbCr420VDB CI_524_04
CQ=>ULive02391802 -CLONE of 2387661: Shall provide and interface to turn ON or OFF EEDID preferences for selecting the pixe ... CI 577
*/
#ifndef SHIM_HDMI_H
#define SHIM_HDMI_H

#define IS_AV_PORT(x)       ((x == DVI) || (x == HDMI) || \
    (x == RGBHV) || (x == YPrPb) || \
    (x == SD))
#define IS_HDMIDVI_PORT(x)  ((x == DVI) || (x == HDMI))
#define IS_ANALOG_PORT(x)   ((x == RGBHV) || (x == YPrPb) || (x == SD))
#define AV_PORT_TO_BIT(x)   (1 << x)



#define SHIM_HDMI_EEDID_MAX_CACHE_BLOCKS                        (10) /* Maximum no. of EEDID blocks allowed for Caching */
#define SHIM_HDMI_EEDID_MONITOR_NAME_STRING_SIZE                (13)  /* Max. allowed Monitor Name Size */
#define HDMI_DEFAULT_VSI_DATA_BYTE       (0x00) /*default value to fill in VSI infoframe payload in case of basic video format*/
#define HDMI_VSI_PAYLOAD_MAX_LENGTH     (6)      /*default pay load length, need to change when transmitting 3D metadata in future*/
#ifdef SHIM_HDMI_CEC_SUPPORT
#define HDMI_CEC_OPCODE_BROADCAST                        0x0F
#define HDMI_CEC_OPCODE_STANDBY                            0x36
#define HDMI_CEC_OPCODE_IMAGE_VIEW_ON               0x04
#define HDMI_CEC_OPCODE_ACTIVE_SOURCE                 0x82
#define HDMI_CEC_OPCODE_REQUEST_ACTIVE_SOURCE     0x85
#define HDMI_CEC_OPCODE_INACTIVE_SOURCE             0x9D
#define HDMI_CEC_OPCODE_GIVE_POWER_STATUS          0x8F
#define HDMI_CEC_OPCODE_REPORT_POWER_STATUS     0x90
#define HDMI_CEC_POWER_STATUS_ON                            0x00
#define HDMI_CEC_OPCODE_GIVE_PHYSICAL_ADDRESS      0x83
#define HDMI_CEC_OPCODE_REPORT_PHYSICAL_ADDRESS 0x84
#define HDMI_CEC_OPCODE_SET_STREAM_PATH                 0x86
#define HDMI_CEC_OPCODE_SET_MENU_STATUS                 0x8E
#define HDMI_CEC_DEVICE_MENU_ACTIVE                           0x00
#define HDMI_CEC_OPCODE_SET_SYSTEM_AUDIO_MODE   0x72
#define HDMI_CEC_AUDIO_MODE_ON                                  0x00
#define HDMI_CEC_OPCODE_DECK_STATUS                         0x1B
#define HDMI_CEC_OPCODE_MENU_REQUEST                        0x8D
#define HDMI_CEC_OPCODE_MENU_STATUS                         0x8E
#define HDMI_CEC_MENU_STATUS_ACTIVE                     0x00
#define HDMI_CEC_MENU_STATUS_QUERY                      0x02
#define HDMI_CEC_MENU_STATUS_INACTIVE                 0x01
#define HDMI_CEC_OPCODE_USER_CONTROL_PRESSED    0x44
#define HDMI_CEC_OPCODE_ROUTING_CHANGE               0x80
#define HDMI_CEC_OPCODE_GIVE_VENDOR_ID    0x8c
#define HDMI_CEC_OPCODE_OSD_NAME    0x46
#define HDMI_CEC_OPCODE_SET_OSD_NAME    0x47
#define HDMI_CEC_OPCODE_FEATURE_ABORT 0x00



#endif /*#ifdef SHIM_HDMI_CEC_SUPPORT*/

#if defined(SHIM_HDMI_CEC_SUPPORT) && defined(SHIM_HDMI_CEC_DIAGNOSTICS)
/*! \brief Enum to represent tracked CEC opcodes for diagnostics */
typedef enum
{
    HDMI_CEC_DIAG_OPCODE_NONE,
    HDMI_CEC_DIAG_OPCODE_ACTIVE_SOURCE,
    HDMI_CEC_DIAG_OPCODE_INACTIVE_SOURCE,
    HDMI_CEC_DIAG_OPCODE_IMAGE_VIEW_ON,
    HDMI_CEC_DIAG_OPCODE_STANDBY,
    HDMI_CEC_DIAG_OPCODE_UNDEFINED
}HDMI_CEC_DIAG_OPCODE;

typedef enum
{
    HDMI_CEC_DIAG_WRITE_ERROR_STATUS_NONE,
    HDMI_CEC_DIAG_WRITE_ERROR_STATUS_TIMEOUT,
    HDMI_CEC_DIAG_WRITE_ERROR_STATUS_HOST_UNREACHABLE,
    HDMI_CEC_DIAG_WRITE_ERROR_STATUS_UNKNOWN
}HDMI_CEC_DIAG_WRITE_ERROR_STATUS;

/*! \brief Internal storage structure for HDMI CEC diagnostic information */
typedef struct hdmi_cec_diag_store_info {
    HDMI_CEC_DIAG_OPCODE cec_diag_opcode;
    HDMI_CEC_DIAG_WRITE_ERROR_STATUS cec_diag_write_status;
} HDMI_CEC_DIAG_STORE_INFO;

#endif /* defined(SHIM_HDMI_CEC_SUPPORT) && defined(SHIM_HDMI_CEC_DIAGNOSTICS) */

#define HDCP2_2_BITMASK_IN_HDCP2VERSION   0x04


#define SHIM_HDMI_COLORIMETRY_XVCC601 (0x01)
#define SHIM_HDMI_COLORIMETRY_XVCC709 (0x02)
#define SHIM_HDMI_COLORIMETRY_BT2020CYCC (0x20)
#define SHIM_HDMI_COLORIMETRY_BT2020YCC (0x40)
#define SHIM_HDMI_COLORIMETRY_BT2020RGB (0x80)
#define SHIM_HDMI_FIFO_BUF_MAX                  10

#define SHIM_HDMI_HDR_TYPE_NONE 0
#define SHIM_HDMI_HDR_TYPE_HDR10 1
#define SHIM_HDMI_HDR_TYPE_HLG 2

#define HDR_NOT_SUPPORTED 0
#define HDR_SUPPORTED 1

/* HDMI States */
typedef enum
{
  HDMI_CLOSED,
  HDMI_OPENED,
  HDMI_ATTACHED,
  HDMI_READY,
  HDMI_CONFIGURED,
  HDMI_AV_RUNNING,
  HDMI_MONITOR,
  HDMI_TRANSITIONING,
  HDMI_MAX_STATE
}HDMI_STATE;

/* HDCP States */
typedef enum
{
  HDCP_NONE,
  HDCP_DISABLED,
  HDCP_AUTHENTICATING,
  HDCP_AUTHENTICATED,
  HDCP_MAX_STATE
} HDMI_HDCP_STATE;


/* HDCP Encryption Status */
typedef enum
{
  HDCP_ENCRYPTION_ENABLED,
  HDCP_ENCRYPTION_DISABLED
} HDCP_ENCRYPTION_STATE;

/* HDCP encryption modes */
typedef enum
{
  HDCP_ENCRYPTION_EESS,
  HDCP_ENCRYPTION_OESS
} HDCP_ENCRYPTION_SIGNAL;

/* HD Video Codes */
typedef enum
{
  HD_NO_VIDEO_CODE_AVAILABLE = 0,
  HD_VID_CODE_640x480_P_5994_60_AR4_3 = 1,
  HD_VID_CODE_720x480_P_5994_60_AR4_3,
  HD_VID_CODE_720x480_P_5994_60_AR16_9,
  HD_VID_CODE_1280x720_P_5994_60_AR16_9,
  HD_VID_CODE_1920x1080_I_5994_60_AR16_9,
  HD_VID_CODE_720x480_I_5994_60_AR4_3,
  HD_VID_CODE_1140x480_I_5994_60_AR4_3 = HD_VID_CODE_720x480_I_5994_60_AR4_3,
  HD_VID_CODE_720x480_I_5994_60_AR16_9,
  HD_VID_CODE_1140x480_I_5994_60_AR16_9 = HD_VID_CODE_720x480_I_5994_60_AR16_9,
  HD_VID_CODE_720x240_P_5994_60_AR4_3,
  HD_VID_CODE_1140x240_P_5994_60_AR4_3 = HD_VID_CODE_720x240_P_5994_60_AR4_3,
  HD_VID_CODE_720x240_P_5994_60_AR16_9,
  HD_VID_CODE_1140x240_P_5994_60_AR16_9 = HD_VID_CODE_720x240_P_5994_60_AR16_9,
  HD_VID_CODE_2880x480_I_5994_60_AR4_3,                                                   /* 10 */
  HD_VID_CODE_2880x480_I_5994_60_AR16_9,
  HD_VID_CODE_2880x240_P_5994_60_AR4_3,
  HD_VID_CODE_2880x240_P_5994_60_AR16_9,
  HD_VID_CODE_1440x480_P_5994_60_AR4_3,
  HD_VID_CODE_1440x480_P_5994_60_AR16_9,
  HD_VID_CODE_1920x1080_P_5994_60_AR16_9,
  HD_VID_CODE_720x576_P_50_AR4_3,
  HD_VID_CODE_720x576_P_50_AR16_9,
  HD_VID_CODE_1280x720_P_50_AR16_9,
  HD_VID_CODE_1920x1080_I_50_AR16_9,                                                      /* 20 */
  HD_VID_CODE_720x576_I_50_AR4_3,
  HD_VID_CODE_1440x576_I_50_AR4_3 = HD_VID_CODE_720x576_I_50_AR4_3,
  HD_VID_CODE_720x576_I_50_AR16_9,
  HD_VID_CODE_1440x576_I_50_AR16_9 = HD_VID_CODE_720x576_I_50_AR16_9,
  HD_VID_CODE_720x288_P_50_AR4_3,
  HD_VID_CODE_1440x288_P_50_AR4_3 = HD_VID_CODE_720x288_P_50_AR4_3,
  HD_VID_CODE_720x288_P_50_AR16_9,
  HD_VID_CODE_1440x288_P_50_AR16_9 = HD_VID_CODE_720x288_P_50_AR16_9,
  HD_VID_CODE_2880x576_I_50_AR4_3,
  HD_VID_CODE_2880x576_I_50_AR16_9,
  HD_VID_CODE_2880x288_P_50_AR4_3,
  HD_VID_CODE_2880x288_P_50_AR16_9,
  HD_VID_CODE_1440x576_P_50_AR4_3,
  HD_VID_CODE_1440x576_P_50_AR16_9,                                                       /* 30 */
  HD_VID_CODE_1920x1080_P_50_AR16_9,
  HD_VID_CODE_1920x1080_P_2397_24_AR16_9,
  HD_VID_CODE_1920x1080_P_25_AR16_9,
  HD_VID_CODE_1920x1080_P_2997_30_AR16_9,
  HD_VID_CODE_2880x480_P_5994_60_AR4_3,
  HD_VID_CODE_2880x480_P_5994_60_AR16_9,
  HD_VID_CODE_2880x576_P_50_AR4_3,
  HD_VID_CODE_2880x576_P_50_AR16_9,
  HD_VID_CODE_1920x1080_I_50_AR16_9_1250,
  HD_VID_CODE_1920x1080_I_100_AR16_9,                                                     /* 40 */
  HD_VID_CODE_1280x720_P_100_AR16_9,
  HD_VID_CODE_720x576_P_100_AR4_3,
  HD_VID_CODE_720x576_P_100_AR16_9,
  HD_VID_CODE_720x576_I_100_AR4_3,
  HD_VID_CODE_1440x576_I_100_AR4_3 = HD_VID_CODE_720x576_I_100_AR4_3,
  HD_VID_CODE_720x576_I_100_AR16_9,
  HD_VID_CODE_1440x576_I_100_AR16_9 = HD_VID_CODE_720x576_I_100_AR16_9,
  HD_VID_CODE_1920x1080_I_11988_120_AR16_9,
  HD_VID_CODE_1280x720_P_11988_120_AR16_9,
  HD_VID_CODE_720x480_P_11988_120_AR4_3,
  HD_VID_CODE_720x480_P_11988_120_AR16_9,
  HD_VID_CODE_720x480_I_11988_120_AR4_3,                                                  /* 50 */
  HD_VID_CODE_1440x480_I_11988_120_AR4_3 = HD_VID_CODE_720x480_I_11988_120_AR4_3,
  HD_VID_CODE_720x480_I_11988_120_AR16_9,
  HD_VID_CODE_1440x480_I_11988_120_AR16_9 = HD_VID_CODE_720x480_I_11988_120_AR16_9,
  HD_VID_CODE_720x576_P_200_AR4_3,
  HD_VID_CODE_720x576_P_200_AR16_9,
  HD_VID_CODE_720x576_I_200_AR4_3,
  HD_VID_CODE_1440x576_I_200_AR4_3 = HD_VID_CODE_720x576_I_200_AR4_3,
  HD_VID_CODE_720x576_I_200_AR16_9,
  HD_VID_CODE_1440x576_I_200_AR16_9 = HD_VID_CODE_720x576_I_200_AR16_9,
  HD_VID_CODE_720x480_P_23976_240_AR4_3,
  HD_VID_CODE_720x480_P_23976_240_AR16_9,
  HD_VID_CODE_720x480_I_23976_240_AR4_3,
  HD_VID_CODE_1440x480_I_23976_240_AR4_3 = HD_VID_CODE_720x480_I_23976_240_AR4_3,
  HD_VID_CODE_720x480_I_23976_240_AR16_9,
  HD_VID_CODE_1440x480_I_23976_240_AR16_9 = HD_VID_CODE_720x480_I_23976_240_AR16_9,
  HD_VID_CODE_1280x720_P_24_AR16_9,  /* 60 */
  HD_VID_CODE_1280x720_P_25_AR16_9,
  HD_VID_CODE_1280x720_P_30_AR16_9,
  HD_VID_CODE_1920x1080_P_11988_120_AR_16_9,
  HD_VID_CODE_1920x1080_P_100_AR_16_9,
  HD_VID_CODE_1280x720_P_2398_24_AR64_27,
  HD_VID_CODE_1280x720_P_25_AR64_27,
  HD_VID_CODE_1280x720_P_2997_30_AR64_27,
  HD_VID_CODE_1280x720_P_50_AR64_27,
  HD_VID_CODE_1280x720_P_5994_60_AR64_27,
  HD_VID_CODE_1280x720_P_100_AR64_27,  /* 70 */
  HD_VID_CODE_1280x720_P_11988_120_AR64_27,
  HD_VID_CODE_1920x1080_P_2398_24_AR64_27,
  HD_VID_CODE_1920x1080_P_25_AR64_27,
  HD_VID_CODE_1920x1080_P_2997_30_AR64_27,
  HD_VID_CODE_1920x1080_P_50_AR64_27,
  HD_VID_CODE_1920x1080_P_5994_60_AR64_27,
  HD_VID_CODE_1920x1080_P_100_AR64_27,
  HD_VID_CODE_1920x1080_P_11988_120_AR64_27,

  HD_VID_CODE_1680x720_P_2398_24_AR64_27,
  HD_VID_CODE_1680x720_P_25_AR64_27,  /* 80 */
  HD_VID_CODE_1680x720_P_2997_30_AR64_27,
  HD_VID_CODE_1680x720_P_50_AR64_27,
  HD_VID_CODE_1680x720_P_5994_60_AR64_27,
  HD_VID_CODE_1680x720_P_100_AR64_27,
  HD_VID_CODE_1680x720_P_11988_120_AR64_27,

  HD_VID_CODE_2560x1080_P_2398_24_AR64_27,
  HD_VID_CODE_2560x1080_P_25_AR64_27,
  HD_VID_CODE_2560x1080_P_2997_30_AR64_27,
  HD_VID_CODE_2560x1080_P_50_AR64_27,
  HD_VID_CODE_2560x1080_P_5994_60_AR64_27, /* 90 */
  HD_VID_CODE_2560x1080_P_100_AR64_27,
  HD_VID_CODE_2560x1080_P_11988_120_AR64_27,

  HD_VID_CODE_3840x2160_P_2398_24_AR16_9,
  HD_VID_CODE_3840x2160_P_25_AR16_9,
  HD_VID_CODE_3840x2160_P_2997_30_AR16_9,
  HD_VID_CODE_3840x2160_P_50_AR16_9,
  HD_VID_CODE_3840x2160_P_5994_60_AR16_9, /* 97 */

  HD_VID_CODE_4096x2160_P_2398_24_AR256_135,
  HD_VID_CODE_4096x2160_P_25_AR256_135,
  HD_VID_CODE_4096x2160_P_2997_30_AR256_135,  /* 100*/
  HD_VID_CODE_4096x2160_P_50_AR256_135,
  HD_VID_CODE_4096x2160_P_5994_60_AR256_135,

  HD_VID_CODE_3840x2160_P_2398_24_AR64_27,
  HD_VID_CODE_3840x2160_P_25_AR64_27,
  HD_VID_CODE_3840x2160_P_2997_30_AR64_27,
  HD_VID_CODE_3840x2160_P_50_AR64_27,
  HD_VID_CODE_3840x2160_P_5994_60_AR64_27, /* 107 */

  HD_VID_CODE_OTHER                                                                       /*  */
} HD_VIDEO_CODE;


/*HDMI_VIC field in VSI infoframes-extended resolution transmission*/
typedef enum
{
    SHIM_HDMI_VIC_4Kx2K_30Hz =0x01,  /*for 4K x 2k video signal transmission @30hz*/
    SHIM_HDMI_VIC_4Kx2K_25Hz =0x02,  /*for 4K x 2k video signal transmission @25hz*/
    SHIM_HDMI_VIC_4Kx2K_24Hz =0x03,  /*for 4K x 2k video signal transmission @24hz*/
    SHIM_HDMI_VIC_4Kx2K_24Hz_SMPTE =0x04  /*for 4K x 2k video signal transmission @24hz SMPTE*/
}HDMI_VIC;


/* HDMI EDID CEA Data block Tags */
typedef enum BHDM_EDID_CeaDataBlockTag
{
  EDID_CeaDBTag_RESERVED0,
  EDID_CeaDBTag_AudioDB,
  EDID_CeaDBTag_VideoDB,
  EDID_CeaDBTag_VSDB,
  EDID_CeaDBTag_SpeakerDB,
  EDID_CeaDBTag_RESERVED5,
  EDID_CeaDBTag_RESERVED6,
  EDID_CeaDBTag_ExtendedDB
} EDID_CeaDataBlockTag ;


typedef enum BHDM_EDID_CeaDataBlockExtendedTag
{
    EDID_CeaDBExtTag_VideoCapabilityDB = 0,
    EDID_CeaDBExtTag_VendorSpecificVideoDB,
    EDID_CeaDBExtTag_VESADispDeviceDB,
    EDID_CeaDBExtTag_VESAVIdeoTimingBlockExt,
    EDID_CeaDBExtTag_ReservedHDMIVideoDB,
    EDID_CeaDBExtTag_ColorimetryDB,
    EDID_CeaDBExtTag_HDRStaticMetadataDB,
    EDID_CeaDBExtTag_Reserved0 =12,
    EDID_CeaDBExtTag_VideoFormatPreferenceDB,
    EDID_CeaDBExtTag_YCbCr420VideoDB,
    EDID_CeaDBExtTag_YCbCr420CapabilityMapDataBlock,
    EDID_CeaDBExtTag_Reserved1,
    EDID_CeaDBExtTag_VendorSpecificAudioDB,
    EDID_CeaDBExtTag_Reserved2,
    EDID_CeaDBExtTag_Reserved3 = 31,
    EDID_CeaDBExtTag_InfoframeDB,
    EDID_CeaDBExtTag_Reserved4
}EDID_CeaDataBlockExtendedTag;

/* HDMI EDID Audio Format Tags */
typedef enum BHDM_EDID_AudioFormatTags
{
  AudioFmt_Reserved_0,
  AudioFmt_IEC60958,
  AudioFmt_AC3,
  AudioFmt_MPEG1,
  AudioFmt_MP3,
  AudioFmt_MPEG2,
  AudioFmt_AAC,
  AudioFmt_DTS,
  AudioFmt_ATRAC,
  AudioFmt_OneBitAudio,
  AudioFmt_DDPlus,
  AudioFmt_DTS_HD,
  AudioFmt_MAT,
  AudioFmt_DST,
  AudioFmt_WMAPro,
  AudioFmt_Reserved_15
} EDID_AudioFormatTag;

typedef enum
{
  DVI_DIGITAL_INTERFACE,
  HDMI_DIGITAL_INTERFACE
} DIGITAL_INTERFACE;

typedef enum
{
  HDR_EOTF_TraditionalGammaSDRLuminance    = 1, /*If ET Flag 0th bit is set */
  HDR_EOTF_TraditionalGammaHDRLuminance    = 2, /*If ET Flag 1st bit is set */
  HDR_EOTF_SMPTE_ST2084HDRLuminance        = 4, /*If ET Flag 2nd bit is set */
  HDR_EOTF_ARIBHDRLuminance                = 8  /*If ET Flag 3rd bit is set */
}HDMI_HDR_EOTF;

typedef struct
{
    uint8_t bit8PixFmts;
    uint8_t bit10PixFmts;
    uint8_t bit12PixFmts;
    uint8_t bit16PixFmts;
}SHIM_HDMI_PixelFormats;



#ifdef SHIM_HDMI_DEVICE_DEBUG
typedef struct SHIM_HDMI_Eedid_s
{
  char     MonitorName[SHIM_HDMI_EEDID_MONITOR_NAME_STRING_SIZE];       /* Monitor(HDMI Sink) Name */
  uint32_t SerialNumber;                                                /* Monitor Serial Number   */
  uint8_t  ManufactureYear;                                             /* Year of Manufacturer*/
  uint8_t  ManufactureWeek;                                             /* Week of Manufacturer */
  uint8_t  Version;                                                     /* EEDID Version */
  uint8_t  Revision;                                                    /* EEDID Revision*/
}SHIM_HDMI_EEDID_t;

typedef struct SHIM_HDMI_BCaps_s
{
  BOOLEAN                         bFastReAuth;                    /*  HDMI reciever supports Fast ReAuthentication or not */
  BOOLEAN                         bHDCP_1_1;                      /*  HDMI reciever supports HDCP 1_1 or not */
  BOOLEAN                         bFastTransfer;                  /*  HDMI reciever supports Fast Transfer(400 KHz) or not */
  BOOLEAN                         bReadyKSV_FIFO;                 /*  HDMI reciever supports Ready KSV FIFO*/
  BOOLEAN                         bHDCPRepeater;                  /*  HDMI sink is repeater or not */
  BOOLEAN                         bHDMISupport;                   /*  HDMI reciever supports HDMI or not */
}SHIM_HDMI_BCAPS_t;

typedef struct SHIM_HDMI_BStatus_s
{
  uint8_t                         Dev_Cnt;                        /*  Total number down stream devices attached */
  BOOLEAN                         bMax_Dev_Exceeded;              /*  Max. devices exceeded */
  uint8_t                         CascadeDepth;                   /*  Repeater Cascade depth */
  BOOLEAN                         bMax_CascadeExceeded;           /*  Repeater cascade depth exceeded */
  BOOLEAN                         bHDMISupport;                   /*  HDMI reciever supports HDMI or not */
}SHIM_HDMI_BSTATUS_t;

typedef struct SHIM_HDMI_TimeStamp_s
{
  ULONG ulSecs; /* Seconds */
  ULONG ulNSecs; /* Nano seconds */
}SHIM_HDMI_TIMESTAMP_t;

/* HDMI_HDCP Events */
typedef enum
{
  HDMI_HOTPLUG,
  HDMI_HOTUNPLUG,
  HDMI_HDCP_AUTHENTICATED,
  HDMI_HDCP_AUTHENTICATION_FAILED,
  HDMI_HDCP_KSV_REVOKED,
  HDMI_HDCP_KSV_INVALID,
  HDMI_HDCP_LINK_INTEGRITY_FAILED,
  HDMI_HDCP_LINK_INTEGRITY_NOACK,
  HDMI_MAX_EVENT
}HDMI_EVENT;

typedef struct SHIM_HDMI_Debug_s
{
  SHIM_HDMI_EEDID_t   EEDIDInfo;
  SHIM_HDMI_BCAPS_t   BCapsInfo;
  SHIM_HDMI_BSTATUS_t BStatusInfo;

  SHIM_HDMI_TIMESTAMP_t Hdmi_State_TS[HDMI_MAX_STATE];
  SHIM_HDMI_TIMESTAMP_t Hdcp_State_TS[HDCP_MAX_STATE];
  SHIM_HDMI_TIMESTAMP_t Hdmi_Event_TS[HDMI_MAX_EVENT];

}SHIM_HDMI_Debug_t;


#endif
#ifdef SHIM_HDMI_SUPPORTED_SINKS
/* For TV specific Hacks */
typedef struct SHIM_HDMI_SinkInfo_s
{
  char     MonitorName[SHIM_HDMI_EEDID_MONITOR_NAME_STRING_SIZE];       /* Monitor(HDMI Sink) Name */
  uint32_t SerialNumber;                                                /* Monitor Serial Number   */
  uint8_t  ucAction;
  /* Actions have to be defined */
}SHIM_HDMI_SINK_INFO_t;
#endif

#define HD_VID_CODE_MAX HD_VID_CODE_OTHER

typedef struct
{
    uint8_t  nb_vic;
    uint8_t vic[HD_VID_CODE_MAX];
}SHIM_HDMI_EEDID_VideoDB;

/* SHIM_HDMIHDRStaticMetadata structure */
typedef struct
{
    uint8_t  EOTF;
    uint8_t  staticMetadataDescriptor;
    uint8_t  desiredContentMaxLuminanceData;
    uint8_t  desiredContentMaxFrameAverageLuminanceData;
    uint8_t  desiredContentMinLuminanceData;
} SHIM_HDMI_EEDID_HDRStaticMetadata;

typedef struct SHIM_HDMI_s
{
  OS_EVENT                        *pSem;                                  /*  Semaphore to manipulate HDMI device data structure */
  OS_EVENT                        *phdmiStbySem;                          /*  Semaphore to get the HDMI standby status mode */
  uint32_t                        hdmi_version;                           /*  HDMI supported version */
  uint32_t                        hdcp_version;                           /*  HDCP supported version */
  uint32_t                        features;                               /*  HDMI features */
  HDMIVideoCapabilities           hdmi_videoCaps;                         /*  Mainly for 3D Feature support. To get the HDMI video capabilities i.e video codes and extended video codes and 3D stuructures*/
  HDMI_STATE                      hdmi_state;                             /*  State of HDMI device */
  HD_RESOLUTION                   resolution;                             /*  Resolution of HDMI device */
  ASPECT_RATIOS                   aspect_ratio;                           /*  Aspect ratio for HDMI device */
  VIDEO_SCAN_MODE                 scan_mode;                              /*  HDMI scan mode */
  HDMI_HDCP_STATE                 hdcp_state;                             /*  State of HDCP */
  HDCP_ENCRYPTION_STATE           hdcp_encryption;                        /*  HDCP encryption enabled or not */
  HDCP_ENCRYPTION_SIGNAL          hdcp_enc_signal;                        /*  HDCP encryption signal is Enhanced ESS or Original ESS */
  DIGITAL_INTERFACE               edid_interface;                         /*  HDMI or DVI interface */
  HDMICapsEx                      caps;                                   /*  HDMI capabilities */
  HDMIConnectionStatus            status;                                 /*  connected display status whether it powered or attached */
  HDMIAttachmentIds               attachments_list;                       /*  Attached Device Identifier list, that can be attached to HDMI */
  HDMIAttachSource                attachments;                            /*  Sources attached to the HDMI */
  HDMIColorimetry                 colorimetry;                            /*  HDMI calorimetry */
  HDMIGetEEDIDBlock               gEEDID[SHIM_HDMI_EEDID_MAX_CACHE_BLOCKS+1];     /*  Caching EEDID Information */
  int                             fd;                                     /*  opened file descriptor of HDMI device */
  int                             protocol;                               /*  HDMI protocol HDMI/DVI */
  int                             bcaps_protocol;                         /*  HDCP Protocol HDMI/DVI */
  int                             f_hdmiFd;                               /*  opened file descriptor of HDMI Outlet device */
  char                            name[NDS_MAX_DEV_LENGTH];               /*  Name of HDMI device */
  uint8_t                         video_code;                             /*  HDMI video code */
  uint8_t                         vic_cea861;                             /*  HDMI video code as per cea861*/
  uint8_t                         pixelFormat;                            /*  HDMI Pixel Format */
  uint8_t                         colourDepth;
  uint8_t                         LinkIntegrityCount;                     /*  Counter to check Link Integrity failures */
  uint8_t                          numvideoCodes;                                                  /*  number of video codes supported by the HDMI devices*/
  uint8_t                           numExtendedvideoCodes;                                          /*  number of extended video codes supported by the device*/
  uint8_t                           num3DStructures;                                                /*  number of 3D structures supported by the device*/
  uint8_t                           num3DExts;                                                      /*  number of extended 3D structures*/
  BOOLEAN                         presence;                               /*  Flag to indicate HDMI display presence */
  BOOLEAN                         running;                                /*  Flag to indicate HDMI running or not */
  BOOLEAN                         hdcpEnabled;                            /*  Flag to indicate HDCP enabled or not*/
  BOOLEAN                         bcapsRetrieval;                         /*  Flag to indicate HDCP BCaps retrieved or not */
  BOOLEAN                         bstatusRetrieval;                       /*  Flag to indicate HDCP BStatus retrieved or not */
  BOOLEAN                         edidRetrieval;                          /*  Flag to indicate EEDID info retrieved or not */
  BOOLEAN                         edid_audioSupport;                      /*  Flag to indicate Audio supoort */
  BOOLEAN                         HDTV_AC3Support;                        /*  HDMI device supports AC3 audio or not*/
  BOOLEAN                         bRxHDCPSupport;                         /*  HDMI reciever supports HDCP or not */
  BOOLEAN                         bSCDC_present;                          /*  HDMI device supports SCDC or not */
#ifdef SHIM_HDMI_HDCP_CTS_COMPLIANCE
  BOOLEAN                         bRxBStatusHDMImode;                     /* HDMI status mode bit as read from BSTATUS
                                                                             Indicates if the Tv has moved to HDMI mode or not*/
#endif

#ifdef SHIM_HDMI_STANDBY_SUPPORTED
  BOOLEAN                         hdmi_standby;                           /*  Flag for HDMI Standby status */
  BOOLEAN                         isHDMIStopped;                          /*  HDMI device  Stopped by middleware*/
#endif
#ifdef SHIM_HDMI_DEVICE_DEBUG
  SHIM_HDMI_Debug_t               Hdmi_Debug_Info;                        /*  HDMI device debug Information */
#endif
  int                             hdcp_retry_attempts;                    /* Nb of attempts left for restarting Authentication,
                                                                             inorder to get AUTHENTICATED event */
  BOOLEAN                         hdcp_failed;                            /* Indicates whether HDCP is Authenticated or not in the last attempt */
  BOOLEAN                         hdcp_requested;                         /* Indicates whether CORE had requested for HDCP */
#ifdef SHIM_HDMI_CEC_SUPPORT
  uint8_t                         cec_src_physical_addr[2];               /* Source Physical address of HDMI device, 2 bytes long */
  uint8_t                         cec_logical_address;                    /* To store the CEC logical address of the STB */
#endif /* SHIM_HDMI_CEC_SUPPORT */
    HDI_HDMI_VIC ExtVideoCode;
    SHIM_HDMI_PixelFormats  drv_pixelformats[HD_VID_CODE_MAX];
    SHIM_HDMI_PixelFormats  eedid_vic[HD_VID_CODE_MAX];
    SHIM_HDMI_EEDID_VideoDB eedid_vdb;
    SHIM_HDMI_EEDID_HDRStaticMetadata   eedid_hdr;                    /*  HDMI EEDID HDR Static Metadata */
    uint8_t  eedid_preference;
    uint8_t  ycbcr420_cmdb[16]; /* 16 x 8 bits - 120 Video codes max */
    uint8_t ycbcr420_cmdb_len;
    uint8_t eedid_colorimetry;
    uint8_t drv_xtd_colorimetry;

    uint8_t hdcp2version_reg;
    uint8_t csm_type;
    HDISHIM_HDCP_VER hdcp_version_tv;
    HDISHIM_HDCP_VER hdcp_protocol_list_mw[HDISHIM_HDCP_MAX_VERSIONS];
    uint32_t hdcp_order_version;
    uint32_t curr_hdcp_order_version;
    HDISHIM_HDCP_VER curr_hdcp_protocol;
    BOOLEAN hdmi_post_hotplug;	/* This was added to post HOTPLUG notification from SHIM to CORE when driver notification is
                                 * not happening/missing during in cases of HDMI close and Open is happening from MW without reboot
                                 */
} SHIM_HDMI_t;

#ifdef SHIM_HDMI_CEC_SUPPORT
typedef struct _hdmi_cec_
{
    BOOLEAN oneTouchPlay;              /*If feature  one touch play is enabled*/
    BOOLEAN standBy;                   /*If stand by in and out scenarios are supported*/
    BOOLEAN keyEvent;                  /*if key events are supported */
    BOOLEAN cecEnable;                 /*if cec feature enabled*/
    BOOLEAN user_cec_enable;           /*User policy: set only by Engine via HDI; never by HW detection*/
    BOOLEAN user_one_touch_play_enable; /*User policy for One Touch Play: set only by Engine via HDI*/
}SHIM_HDMI_CEC;
#endif   /*SHIM_HDMI_CEC_SUPPORT*/

#ifdef SHIM_HDMI_SUPPORT
/*Inferface Routines */

/* Intialization APIs are following */
HDI_STATUS SHIM_HDMI_Init(void);
HDI_STATUS SHIM_HDMI_Setup(void);

HDI_STATUS SHIM_HDMI_HdcpRestart(SHIM_HDMI_t *pHdmi);

/* APIs to handle Standby scenario */
HDI_STATUS SHIM_HDMI_HandleOpMode(OPERATING_MODES mode);

/* APIs to configure/retrieve HDMI device settings */
HDI_STATUS SHIM_HDMI_ReservePort (BOOLEAN reserve);


HDI_STATUS SHIM_HDMI_SetHDResolution (HD_RESOLUTION *resolution, VIDEO_SCAN_MODE scan_mode);
void SHIM_HDMI_GetResolution(USHORT *pBlender_Height,USHORT *pBlender_Width);



/* APIs to cleanup resouce on exit */
void SHIM_HDMI_Exit(void);
#endif

/* APIs to handle Standby scenario */
BOOLEAN SHIM_HDMI_Get_StandByMode_Status (void);
BOOLEAN GetReceiverAudioSupport(void);
HDI_STATUS SHIM_HDMI_SetAudioMode(uint8_t audioMode);
HDI_STATUS SHIM_HDMISetTVAspectratio(ASPECT_RATIOS aratio);

#if defined(ENABLE_HDMI_MONITOR_MODE) && defined(SHIM_HDMI_SUPPORT)
HDI_STATUS SHIMDetachHDMIDevice(void);
HDI_STATUS SHIMAttachHDMIDevice(void);
#endif

#ifdef SHIM_HDMI_DEVICE_DEBUG
void SHIM_HDMI_Debug(void);
static void SHIM_HDMI_Device_Status(SHIM_HDMI_t *pHdmi);
static HDI_STATUS SHIM_HDMIParseEedidVesaBlock(SHIM_HDMI_t *pHdmi);

#define SHIM_HDMI_STATE_TIME_STAMP(pHdmi,state) \
do{ \
  if(OS_GetClockTime(&(pHdmi->Hdmi_Debug_Info.Hdmi_State_TS[state].ulSecs),&(pHdmi->Hdmi_Debug_Info.Hdmi_State_TS[state].ulNSecs)) < 0) \
  { \
    HDMI_DBG(ALL_FEATURES,LOG_ERROR,"Failed to get Timestamp"); \
  } \
}while(0)

#define SHIM_HDMI_HDCP_STATE_TIME_STAMP(pHdmi, state) \
do{ \
  if(OS_GetClockTime(&pHdmi->Hdmi_Debug_Info.Hdcp_State_TS[state].ulSecs,&pHdmi->Hdmi_Debug_Info.Hdcp_State_TS[state].ulNSecs) < 0) \
  { \
    HDMI_DBG(ALL_FEATURES,LOG_ERROR,"Failed to get Timestamp"); \
  } \
}while(0)

#define SHIM_HDMI_EVENT_TIME_STAMP(pHdmi, event) \
do{ \
  if(OS_GetClockTime(&pHdmi->Hdmi_Debug_Info.Hdmi_Event_TS[event].ulSecs,&pHdmi->Hdmi_Debug_Info.Hdmi_Event_TS[event].ulNSecs) < 0) \
  { \
    HDMI_DBG(ALL_FEATURES,LOG_ERROR,"Failed to get Timestamp"); \
  } \
}while(0)
#else

#define SHIM_HDMI_STATE_TIME_STAMP(pHdmi, state)
#define SHIM_HDMI_HDCP_STATE_TIME_STAMP(pHdmi, state)
#define SHIM_HDMI_EVENT_TIME_STAMP(pHdmi, event)

#endif

#endif
