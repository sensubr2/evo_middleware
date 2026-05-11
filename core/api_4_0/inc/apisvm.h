/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        :  Core version 1.0
*  Task/Module Name    :  Service Monitor
*  File Name           :  apisvm.h
*  Author              :  John Wood
*  Originated          :  20/12/95
*
*  Description         :  Header file for the API functions related to
*                      :  the Service Monitor Task.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.60  $$Author:   rameshbabup  $$Date:   Jun 27 2007 20:01:24  $
*
******************************************************************************/
/* Phase 4.0 - Merged on top of 1.54 */
#ifndef APISVM_HEADER
#define APISVM_HEADER

/*! \file apisvm.h
 *  \brief  Header file for the API functions related to
*                        the Service Monitor Task.The Service Monitor provides an interface to the Application.
 *
 *  The Service Monitor (SVM) provides service selection and tuning
 *  The SVM also establishes the paths needed for the elementary streams packets to be decoded or recorded.
 *   These paths are known as Xconnections.
 *
 */

#include "locator.h"
#include "apiinit.h"

#ifdef ENABLE_EDID_VIDEO_MODE_EXTN_SUPPORT
#define MAX_VIDEO_MODES 107
#else
#define MAX_VIDEO_MODES 32
#endif

#define MAX_AUDIO_MODES 32

/**************
 *  Defines   *
 **************/

/*! \brief   Bitmask values for frontend types */
#define SATELLITE_FRONTEND_BIT_MASK     (0x0001)
#define CABLE_FRONTEND_BIT_MASK         (0x0002)
#define IP_FRONTEND_BIT_MASK            (0x0004)
#define TERRESTRIAL_FRONTEND_BIT_MASK   (0x0008)
#define NWF_FRONTEND_BIT_MASK           (0x0010)
#define OTT_FRONTEND_BIT_MASK           (0x0020)
#define CORE_MAX_ABR_SUB_CHANNELS       (32)
#define CORE_MAX_ABR_STREAM_TYPE        (3)

/*! @} */
/*! \brief   STB Serial number size */
#define SERIAL_NUMBER_STRING_SIZE                  (11)
/*! @} */
/*! \ingroup apisvm_status_values
 * @{
 */


/*! \brief   STATUS return values used in API functions */
#define NO_SERVICE_DATA                             16   /*!<  Service data absent */
#define NVRAM_FAILURE                               17   /*!<  Failure occurs in Nvram  */
#define NUMBER_OUT_OF_RANGE                         18   /*!<  number exceeding limit */
#define NO_SERVICE_ASSIGNED_TO_THIS_NUMBER          19   /*!<  no functionality assigned */
#define AUDIO_NOT_IN_USE                            20   /*!<  audio is not used  */
#define SUBTITLES_NOT_IN_USE                        21   /*!<  usage of subtitle is absent */
#define SERVICE_FAILURE                             22   /*!<  particular service failed */
#define COMPONENT_UNAVAILABLE                       23   /*!<  no component present */
#define SEARCH_IN_PROGRESS                          24   /*!<  carrying out search */
#define NO_NETWORK_ID                               25   /*!<  Network ID is not set */
#define EVENT_NOT_ENABLED                           26   /*!<   event presently unavialable*/
#define INVALID_PARAMETER                           27   /*!<  parameter passed is invalid */
#define NETWORK_SEARCH_NOT_IN_PROGRESS              28   /*!<  network search is not in progress currently */
#define SATCR_USER_BAND_INFO_NOT_SET                29   /*!<   */
#define LNB_NOT_MAPPED                              30   /*!<  low noise block is not mapped */
#define DATA_NOT_AVAILABLE                          31   /*!<  Data currently unavailable */
#define STATUS_SYNC                                 32   /*!<  Synchronisation of the status */
#define STATUS_ASYNC                                33   /*!<  status is not in synchronisation */
#define IP_CARRIER_NOT_PRESENT                      34   /*!<  IP carrier is absent */
#define TUNER_NOT_AVAILABLE                         35   /*!<  tuner does not exist */
#define ERROR_INVALID_OPERATION                     36   /*!<  tuner does not exist */
/*! @} */

/*! \ingroup apisvm_error
 * @{
 */

/*! \brief  Manual IP Address setting API Errors codes*/
#define ERR_INTERFACE_NOT_OPEN                      300   /*!< problem caused in interfacing  */
#define FEATURE_NOT_SUPPORTED_FOR_INTERFACE         301   /*!< feature not support for particular interface */
#define ERR_NO_NETWORK_PARAMETERS                   302   /*!<  network parameter unavailable */
#define ERR_INVALID_IP_ADDRESS                      303   /*!<  Required IP adddress not valid  */
#define ERR_INVALID_SUBNET_MASK                     304   /*!<  Desired subnet mask is invalid */
#define ERR_INVALID_GATEWAY                         305   /*!<  Gateway is invalid */

/*! @} */


/*! \ingroup apisvm_indicator_values
 * @{
 */

/*! \brief   Defines for Front Pannel Indicators */
#define INDICATOR_MAIL              (0x00)   /*!<  B-Mail Indicator */
#define INDICATOR_USER_1            (0x01)
#define INDICATOR_USER_2            (0x02)
#define INDICATOR_USER_3            (0x03)
#define INDICATOR_USER_4            (0x04)
#define INDICATOR_USER_5            (0x05)
#define INDICATOR_USER_6            (0x06)
#define INDICATOR_USER_7            (0x07)
#define INDICATOR_USER_8            (0x08)
#define INDICATOR_USER_9            (0x09)
#define INDICATOR_USER_10           (0x0a)
#define INDICATOR_USER_11           (0x0b)
#define INDICATOR_USER_12           (0x0c)
#define INDICATOR_COMMAND           (0x0d)
#define INDICATOR_STANDBY           (0x0e)
#define INDICATOR_ALARM             (0x0f)
#define INDICATOR_RECORD            (0x10)
#define INDICATOR_PLAY              (0x11)
#define INDICATOR_ONLINE            (0x12)
#define INDICATOR_FASTFORWARD       (0x13)
#define INDICATOR_REWIND            (0x14)
#define INDICATOR_POWERUP           (0x15)

/*! @} */

/*! \ingroup apisvm_defines
 * @{
 */

#define MAX_IP_ADDR_STR_LEN     (20)   /*!< Maximum allowed string length for IP address  */

#ifndef IPV6_ADDRESS_LENGTH
#define IPV6_ADDRESS_LENGTH     (16)   /*!< IP address length in case of  IPV6 */
#endif

#define FIPS_CODE_SIZE           (6)   /*!<   size allowed for FIPS code size*/
#define NODE_GROUP_SIZE          (6)   /*!<   size allowed for group size  */
#define MAC_ADDR_SIZE            (6)   /*!<  size alllowed for MAC address */
#define CONFIG_FILE_SIZE         (64)   /*!<  size of configuration file */
#define SESSION_ID_LENGTH        (25)   /*!<  size of session id */

#define MAX_NO_OF_PTS_BYTES      (5)   /*!<  maximum allowed bytes for PTS   */
#define MAX_NO_OF_PCR_BYTES      (5)   /*!<  maximum allowed bytes for PCR */

#define HDMI_NOT_CONNECTED       (0)   /*!< HDMI not connected value*/
#define HDMI_CONNECTED           (1)   /*!< HDMI connected value */

#define EEDID_NAME_SIZE          (16) /*!< Size for the EDID name string */
#define EEDID_MANUFACTURER_SIZE  (6) /*!< size for the EDID manufacturer string */
#define EEDID_SERIAL_NUMBER_SIZE (16) /*!< Size for the EDID serial number string */
#define HDMI_MAX_NUMBER_OF_PORTS (1) /*!< maximum number of HDMI ports*/

#define MAX_VIDEO_OUT_GROUPS       2 /*!< maximum number of video output groups */

#define SERVICE_STATUS_UNAVALIBLE_INFO_TAG  0
#define SERVICE_STATUS_NOT_LOCKED_INFO_TAG  1

#define INVALID_PSEUDO_CHANNEL_NUMBER 0x7F7F

#define REMOTE_DEVICE_NAME_MAX_LENGTH       64
#define REMOTE_DEVICE_IP_MAX_LENGTH         46

/* Max client name string length */
#define MAX_NOTIFICATION_CLIENT_NAME_LENGTH              (16)

#define MAX_VERSION_ID_STRING_LENGTH    (32)

/*! @} */

/**************
 *  typedefs  *
 **************/

/*! \ingroup apisvm_types
     * @{
     */

typedef enum rf_port_number
{
    /*0*/RF_PORT_0 = 0,
    /*1*/RF_PORT_1
}RF_PORT_NUMBER;

/*! \brief to mention the satcr userband info */
typedef struct satcr_userband_info
{
	DEVICE_NO 		tuner_device_id;
	ULONG 			user_band_freq;
	USHORT 			user_band;
	UBYTE 			satcr_no;
}SATCR_USERBAND_INFO;

/*! \brief to mention the display formats */
typedef enum _display_format
{
    /* 0 */ DF_PASS_THROUGH,
    /* 1 */ DF_LETTER_BOX,
    /* 2 */ DF_PILLAR_BOX,
    /* 3 */ DF_FIT_TO_SCREEN,
    /* 4 */ DF_CENTER_CUT_12_5_PERCENT,
    /* 5 */ DF_CENTER_CUT_6_25_PERCENT,
    /* 6 */ DF_CENTER_CUT_3_125_PERCENT,
    /* 7 */ DF_CENTER_CUT_TO_14_9_AND_BLACK_BARS,
    /* 8 */ DF_INVALID_FORMAT
}DISPLAY_FORMAT;

/*! \brief to mention the type of override method */
typedef enum _df_override_type
{
    /* 0 */ OVERRIDE_CURRENT_SERVICE
}DF_OVERRIDE_TYPE;

/*! \brief to mention the type of video output group */
typedef enum _video_output_type
{
    /* 0 */ STANDARD_DEFINITION,
    /* 1 */ HIGH_DEFINITION
}VIDEO_OUTPUT_TYPE;

/*! \brief to mention the type of display type mode */
typedef enum _display_format_slot
{
    /* 0 */ DF_TYPE_OVERRIDE = 0,
    /* 1 */ DF_TYPE_PREFERRED = 1
}DF_SETTINGS_TYPE;

/*! \brief List of supported display resolutions */
typedef enum display_resolution
{
    /* ANY CHANGES MADE TO THIS ENUM MUST BE MAPPED THROUGH TO f_disp_res_def IN HDTV.C */
    DR_PASS_THROUGH  = 0,   /*!< Resolution is set to input video's resolution */
    DR_640X480P = 1,
    DR_720X480I = 2,
    DR_720X480P = 3,
    DR_720X576I = 4,
    DR_720X576P = 5,
    DR_1280X720P = 6,
    DR_1920X1080I = 7,
    DR_1920X1080P = 8,
    DR_3840X2160P = 9,
    MAX_DISPLAY_RESOLUTIONS = 10,
    DR_AUTO = 0xFE
} DISPLAY_RESOLUTION;

/*! \brief Video refresh rate */
typedef enum refresh_rate
{
    RF_PASS_THROUGH = 0,    /*!< Refresh rate is set to input video's refresh rate */
    RF_25HZ = 1,
    RF_50HZ = 2,
    RF_30HZ = 3,
    RF_60HZ = 4,
    RF_29_97HZ = 5,
    RF_59_94HZ = 6,
    RF_24HZ = 7,
    RF_23_976HZ = 8,
    MAX_REFRESH_RATE = 9,
    RF_AUTO = 0xFE
} REFRESH_RATE;

/*! \brief Specifies a video mode in terms of the resolution and refresh rate */
typedef struct video_mode
{
    DISPLAY_RESOLUTION  resolution;
    REFRESH_RATE        refresh_rate;
} VIDEO_MODE;

/*! \brief video modes supported by a display in terms of resoultion and refresh rate */
typedef struct video_modes_supported
{
    VIDEO_MODE vid_mode[MAX_VIDEO_MODES];
    STATUS supported[MAX_VIDEO_MODES];
    USHORT num_of_vid_modes;
}VIDEO_MODES_SUPPORTED;

/*! \brief status of HDCP link */
typedef enum hdcp_status
{
    HDCP_AUTHENTICATE_ERROR,
    HDCP_OK,
    HDCP_RX_NO_HDCP_SUPPORT,
    HDCP_RX_BKSV_ERROR,
    HDCP_RX_BKSV_REVOKED,
    HDCP_TX_AKSV_ERROR,
    HDCP_REPEATER_AUTHENTICATE_ERROR,
    HDCP_LINK_FAILURE,
    HDCP_RX_DEVICES_EXCEEDED,
    HDCP_REPEATER_DEPTH_EXCEEDED,
    HDCP_NOT_ENOUGH_MEM,
    HDCP_NO_AUTHENTICATED_LINK,
    HDCP_REPEATER_FIFO_NOT_READY,
    HDCP_DISABLED,
    HDCP_AUTHENTICATION_IN_PROGRESS,    /*!< HDCP is currently being authenticated */
    HDCP_NO_RX_ATTACHED,
    HDCP_TX_LOW_VALUE_CONTENT,
    HDCP_KNOWN_HDCP_CAP_RX,
    HDCP_EXCHANGE_KM,
    HDCP_LOCALITY_CHECK,
    HDCP_EXCHANGE_KS,
    HDCP_TEST_FOR_REPEATER,
    HDCP_AUTHENTICATED,
    HDCP_WAIT_FOR_RX_ID_LIST,
    HDCP_VERIFY_RX_ID_LIST,
    HDCP_SEND_RX_ID_LIST_ACK,
    HDCP_CSM,
    HDCP_STATUS_UNKNOWN = 0xFF
} HDCP_STATUS;

/*! \brief status of HDCP Version */

typedef enum hdcp_version
{
    HDCP_VERSION_UNKNOWN,
    HDCP_VERSION_1_x,
    HDCP_VERSION_2_2

}HDCP_VERSION;


typedef enum video_color_depth
{
    VIDEO_COLOR_DEPTH_UNKNOWN,
    VIDEO_COLOR_DEPTH_8_BITS,
    VIDEO_COLOR_DEPTH_10_BITS,
    VIDEO_COLOR_DEPTH_12_BITS,
    VIDEO_COLOR_DEPTH_16_BITS

}VIDEO_COLOR_DEPTH;


typedef enum video_pixel_format
{
    VIDEO_PIXEL_FORMAT_UNKNOWN,
    VIDEO_PIXEL_FORMAT_RGB,
    VIDEO_PIXEL_FORMAT_YCbCr422,
    VIDEO_PIXEL_FORMAT_YCbCr444,
    VIDEO_PIXEL_FORMAT_YCbCr420

}VIDEO_PIXEL_FORMAT;

/*! \brief diagnostics for EEDID */
typedef struct audio_modes_supported {
    ULONG audio_mode[MAX_AUDIO_MODES];
    ULONG num_audio_modes;
} AUDIO_MODES_SUPPORTED;

typedef struct eedid_diags
{
    BYTE * model;
    BYTE * name;
    BYTE * manufacturer;
    HDCP_STATUS hdcp_status;
    HDCP_VERSION    hdcp_version;
    VIDEO_MODES_SUPPORTED  *vid_modes_supported;
    VIDEO_COLOR_DEPTH   color_depth;
    VIDEO_PIXEL_FORMAT  pixel_format;
    STATUS    hdmi_coonection_status;
    int hdmiVersion;
    UBYTE max_horiz_image_size; /* Maximum horizontal image size in cm */
    UBYTE max_vert_image_size;  /* Maximum vertical image size in cm */
    HDCP_VERSION    curr_hdcp_protocol;
    AUDIO_MODES_SUPPORTED  audio_modes_supported;
}EEDID_DIAGS;

/* This should be defined in defines.mk for each project default values are below*/
#define MAX_HORIZONTAL_CLIENT_DEVICES    2
#define MAX_VERTICAL_CLIENT_DEVICES         2

#define MAX_REMOTE_DEVICE                   (MAX_HORIZONTAL_CLIENT_DEVICES + MAX_VERTICAL_CLIENT_DEVICES)

typedef struct _remote_client_info
{
    UBYTE dev_name[REMOTE_DEVICE_NAME_MAX_LENGTH];
    UBYTE dev_ip[REMOTE_DEVICE_IP_MAX_LENGTH];

} REMOTE_CLIENT_INFO;

/* This structure is used to get information about remotely connected clients */
typedef struct _diagnostics_remote_client_info
{
   UBYTE type; /* This type is used to indicate type of remotely connected device i.e horizaontal,vertical device */
   USHORT *num_client_connected; /* This parameter is passed to get number of connected clients. This is both input and output parameter  */
   REMOTE_CLIENT_INFO *remote_client_info; /* This structure would be used to get device info*/
}DIAGNOSTICS_REMOTE_CLIENT_INFO;
/*! \brief   Indexing services of specified type*/
typedef enum
{
   /* 0 */ SS_STARTUP,
   /* 1 */ SS_DELIVERY_NOT_FOUND_IN_NIT,
   /* 2 */ SS_AWAITING_SIGNAL_LOCK,
   /* 3 */ SS_NO_SIGNAL_LOCK,
   /* 4 */ SS_ATTEMPTING_ALTERNATE_FREQ,
   /* 5 */ SS_NO_SERVICE_SELECTED,
   /* 6 */ SS_MISMATCHED_TS_ID_IN_PAT,
   /* 7 */ SS_AWAITING_SERVICE_INFORMATION,
   /* 8 */ SS_SERVICE_UNAVAILABLE,
   /* 9 */ SS_SERVICE_RUNNING,
   /* 10*/ SS_TUNER_NON_EXISTENT
} SERVICE_STATUS;

/*! \brief   components used */
typedef enum
{
   /* 0 */ CT_VIDEO,
   /* 1 */ CT_AUDIO,
   /* 2 */ CT_DATA,
   /* 3 */ CT_SUBTITLES,
   /* 4 */ CT_TELETEXT,
   /* 5 */ CT_DSMCC,
   /* 6 */ CT_PRIVATE_TRIGGER,
   /* CT_CLOSED_CAPTION - is removed, as it uses the subtitle component flow */
#ifdef ENABLE_USER_PRIVATE_DATA_SUPPORT
   /* 7 */ CT_PRIVATE_DATA, /* added PRIVATE_DATA component */
#endif /* ENABLE_USER_PRIVATE_DATA_SUPPORT */
   /* 8 */ CT_END

} COMPONENT_TYPE;

/*! \brief   component availability status. */
typedef enum EsRunningStatus
{
   /* 0 */ CS_NOT_RUNNING,
   /* 1 */ CS_AWAITING_CW_VALID,
   /* 2 */ CS_WAITING_RUNNING,
   /* 3 */ CS_RUNNING_TIMEOUT,
   /* 4 */ CS_RUNNING,
   /* 5 */ CS_ERROR,
   /* 6 */ CS_DESCRAMBLE_FAIL
} COMPONENT_STATUS;

/*! \brief  Default Line Standard*/
typedef enum
{
   /* 0 */ dls_525_line,
   /* 1 */ dls_625_line
} DEF_LINE_STD;


/*! \brief   Line Standard */
typedef enum
{
   /* 0 */ PAL_625,
   /* 1 */ NTSC_525
} PAL_NTSC;


/*! \brief   IEC 958 output support */
typedef enum iec958_support
{
   /* 0 */ NO_IEC958,
   /* 1 */ FIXED_PCM,
   /* 2 */ SWITCHABLE
} IEC958_SUPPORT;


/*! \brief  output preference */
typedef enum
{
   /* 0 */ DIGITAL_AUDIO_HDMI_OUTPUT,
   /* 1 */ DIGITAL_AUDIO_IEC958_OUTPUT
}DIGITAL_AUDIO_OUTPUT_TYPE;

/*! \brief  output preference */
typedef enum
{
   /* 0 */ DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF,
   /* 1 */ DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PREF,
   /* 2 */ DIGITAL_AUDIO_FORMAT_UNDECODED_AC3_PLUS_PREF,
   /* 3 */ DIGITAL_AUDIO_FORMAT_AUTO /* This flag is added to synchronize the entries in NVRAM */
} DIGITAL_AUDIO_FORMAT_PREFERNCE;

/*! \brief  output format */
typedef enum
{
   /* 0 */ DIGITAL_AUDIO_FORMAT_NO_SUPPORT,
   /* 1 */ DIGITAL_AUDIO_FORMAT_FIXED_PCM,
   /* 2 */ DIGITAL_AUDIO_FORMAT_SWITCHABLE
}DIGITAL_AUDIO_OUTPUT_FORMAT;



/*! \brief  IEC 958 output preference */
typedef enum iec958_output_pref
{
   /* 0 */ DECODED_PCM_PREF,
   /* 1 */ UNDECODED_AC3_PREF
} IEC958_OUTPUT_PREF;

/*! \brief   Dolby Digital (AC3) enabled modes */
typedef enum
{
   /* 0 */ DD_PREFERRED,
   /* 1 */ DD_NOT_PREFERRED,
   /* 2 */ DD_NEVER,
   /* 3 */ DD_ONLY,
   /* 4 */ DD_AND_MPEG
} DOLBYDIGITAL_STATUS;

/*! \brief   Dolby Digital (AC3) Operational Mode */
typedef enum
{
    OPMODE_LINE_MONO = 0,
    OPMODE_LINE_STEREO = 1,
    OPMODE_RF = 2
} DOLBYDIGITAL_OPMODE;

/*! \brief   Dolby Digital (AC3) Operational Mode configurable support */
typedef enum
{
   /* 0 */ OPMODE_SWITCHABLE_NONE,
   /* 1 */ OPMODE_SWITCHABLE_STEREO_RF,
   /* 2 */ OPMODE_SWITCHABLE_STEREO_MONO,
   /* 3 */ OPMODE_SWITCHABLE_MONO_RF,
   /* 4 */ OPMODE_SWITCHABLE_ALL

} OPMODE_SUPPORT;

/*! \brief   DOCSIS(Data Over Cable Specification) cable modem status */
typedef enum
{
    RANGING=0,
    REGISTERING=1,
    REGISTERED=2
}CABLE_MODEM_STATUS;

/*! \brief   Possible callback diagnostic values */
typedef enum
{
   /* 0  */ CBD_NOT_INITIALISED,
   /* 1  */ CBD_CALLBACK_INITIALISED,
   /* 2  */ CBD_CONNECTED_OK,
   /* 3  */ CBD_COMPLETED_OK,
   /* 4  */ CBD_MODEM_ACCESS_ERROR,
   /* 5  */ CBD_MODEM_RESET_ERROR,
   /* 6  */ CBD_MODEM_NO_CARRIER,
   /* 7  */ CBD_MODEM_NO_DIALTONE,
   /* 8  */ CBD_MODEM_BUSY,
   /* 9  */ CBD_MODEM_NO_ANSWER,
   /* 10 */ CBD_MODEM_DIAL_ERROR,
   /* 11 */ CBD_INVALID_PROTOCOL,
   /* 12 */ CBD_LINK_IN_USE,
   /* 13 */ CBD_CARRIER_DROPPED,
   /* 14 */ CBD_TIMEOUT_EXCEEDED,
   /* 15 */ CBD_FAILED_ON_CONNECT,
   /* 16 */ CBD_FAILED_ON_SEND,
   /* 17 */ CBD_FAILED_ON_RECEIVE,
   /* 18 */ CBD_FAILED_ON_DISCONNECT
} CB_DIAG_STATUS;


/*! \brief   Types of diagnostic info that can be requested */
/* New enum values should be added at the end */
typedef enum
{
   /* 0  */ STB_IP_ADDRESS,
   /* 1  */ STB_MAC_ADDRESS,
   /* 2  */ LAST_REPORTBACK_TIME,
   /* 3  */ LAST_REPORTBACK_STATUS,
   /* 4  */ CABLE_TS_FREQUENCY,
   /* 5  */ CABLE_QAM_MODULATION_MODE,
   /* 6  */ CABLE_SYMBOL_RATE,
   /* 7  */ DOCSIS_CM_STATUS,
   /* 8  */ NODE_GROUP_ID,
   /* 9  */ SW_DOWNLOAD_STATUS,
   /* 10 */ DOCSIS_MAC_ADDRESS,
   /* 11 */ EXTERNAL_MAC_ADDRESS,
    /* Local information */
   /* 12 */ LI_VOD_NODE_GROUP_ID,
   /* 13 */ LI_REGION_ID,
   /* 14 */ LI_LEP_ID,
   /* 15 */ LI_OOB_ADDR_TABLE,
   /* 16 */ LI_OOB_EMM_TABLE,
   /* 17 */ LI_OOB_OIG_TABLE,
   /* 18 */ LI_OOB_NMS_TABLE,
   /* 19 */ LI_NIT_PORT_NUM,
   /* 20 */ LI_BAT_PORT_NUM,
   /* 21 */ LI_SDT_PORT_NUM,
   /* 22 */ LI_EIT_PORT_NUM,
   /* 23 */ LI_EMM_PORT_NUM,
   /* 24 */ LI_FIPS_CODE_TABLE,
    /* Basic video info */
   /* 25 */ BV_POWER_AGC_IN_DBMV,
   /* 26 */ BV_AQM_MER,
    /* Digital video info */
   /* 27 */ DV_POWER_AGC_IN_DBMV,
   /* 28 */ DV_FEC_LOCK,
   /* 29 */ DV_VIDEO_PID,
   /* 30 */ DV_AUDIO_PID,
   /* 31 */ DV_ECM_PID,
   /* 32 */ DV_PMT_PID,
    /* FAT table info */
   /* 33 */ FAT_PCR_LOCK,
   /* 34 */ FAT_SNR,
   /* 35*/ FAT_FEC_BER,
    /* DOCSIS downstream info */
   /* 36 */ DOCSIS_DS_CHANNEL_FREQ,
   /* 37 */ DOCSIS_DS_QAM_MODE,
   /* 38 */ DOCSIS_DS_SYMBOL_RATE,
   /* 39 */ DOCSIS_DS_SIGNAL_LOCK,
   /* 40 */ DOCSIS_DS_SNR,
   /* 41*/ DOCSIS_DS_PACKET_SYNC,
    /* DOCSIS upstream info */
   /* 42 */ DOCSIS_US_CHANNEL_FREQ,
   /* 43 */ DOCSIS_US_SYMBOL_RATE,
   /* 44 */ DOCSIS_US_TX_POWER,
   /* 45 */ DOCSIS_US_MODULATION_PROFILE,
   /* 46 */ DOCSIS_US_UCID,
    /* DOCSIS Internet Protocol info */
   /* 47 */ DOCSIS_IP_DNS_SERVER,
   /* 48 */ DOCSIS_IP_DHCP_SERVER,
   /* 49 */ DOCSIS_IP_DEFAULT_GW,
   /* 50 */ DOCSIS_IP_SUBNET_MASK,
   /* 51 */ DOCSIS_IP_UNI_TX_COUNT,
   /* 52 */ DOCSIS_IP_UNI_RX_COUNT,
   /* 53 */ DOCSIS_IP_SYS_UPTIME,
    /* STB Network information */
   /* 54 */ STB_NI_IP_ADDRESS,
   /* 55 */ STB_NI_SUB_NET_MASK,
   /* 56 */ STB_NI_DEFAULT_GATEWAY,
   /* 57 */ STB_NI_DNS_SERVER_TABLE,
   /* 58 */ STB_NI_DHCP_SERVER,
   /* 59 */ STB_NI_UNI_TX_COUNT,
   /* 60 */ STB_NI_UNI_RX_COUNT,
   /* 61 */ STB_NI_MCAST_TX_COUNT,
   /* 62 */ STB_NI_MCAST_RX_COUNT,
   /* 63 */ STB_NI_MCAST_TABLE,
   /* 64 */ STB_NI_OOB_DATA_CHANNEL_TYPE,
   /* 65 */ STB_NI_TUNNEL_TABLE,
    /* CM Network information */
   /* 66 */ STB_CM_IP_ADDRESS,
   /* 67 */ STB_CM_SUB_NET_MASK,
   /* 68 */ STB_CM_DEFAULT_GATEWAY,
   /* 69 */ STB_CM_CONFIG_FILE,
   /* 70 */ STB_CM_DHCP_SERVER,
   /* 71 */ STB_CM_UNI_TX_COUNT,
   /* 72 */ STB_CM_UNI_RX_COUNT,
   /* 73 */ STB_CM_MCAST_TX_COUNT,
   /* 74 */ STB_CM_MCAST_RX_COUNT,
   /* 75 */ STB_CM_CMTS_MAC_ADDRESS,
    /* DVBSI info */
   /* 76 */ DVBSI_NIT_LAST_RX,
   /* 77 */ DVBSI_BAT_LAST_RX,
   /* 78 */ DVBSI_TOT_LAST_RX,
   /* 79 */ DVBSI_NUM_TRANSPORT_STREAMS,
    /* AMS component version */
   /* 80 */ AMS_VERSION_NUMBER,
   /* 81 */ LI_OOB_SRM_TABLE,
   /* 82 */ LI_OOB_EMMG_TABLE,
   /* 83 */ LI_ICHANNEL_TABLE,
   /* 84 */ STB_NI_DNS_SERVER_ADDR_COUNT,
   /* 85 */ STB_NI_MCAST_ADDR_COUNT,
   /* 86 */ STB_CM_MAC_ADDRESS,
    /* DBM information*/
   /* 87 */ BOUQUET_ID,
    /* CA System information */
   /* 88 */ CA_SYSTEM_ID,
   /* 89 */ CA_CARD_ID,
   /* 90 */ CA_CARD_STATUS,
    /* DVBSI info */
   /* 91 */ DVBSI_NO_OF_TS_IN_BAT,
   /* 92 */ DVBSI_NO_OF_TS_IN_NIT,
   /* 93 */ LI_OOB_NMS_ADDR_COUNT,
    /* VOD info */
   /* 94 */ VOD_STB_CATALOGUE_ID,
   /* 95 */ VOD_LAST_SRM_SESSION_STATUS,
   /* 96 */ VOD_LAST_SRM_SESSION_ID,
   /* 97 */ VOD_LAST_CONTROL_SESSION_STATUS,
   /* 98 */ VOD_LAST_CONTROL_SESSION_ID,
   /* 99 */ VOD_START_OF_LAST_SESSION_DATE_AND_TIME,
   /* 100 */ VOD_END_OF_LAST_SESSION_DATE_AND_TIME,
   /* 101 */ VOD_SESSION_FAILURES_COUNT,
   /* 102 */ VOD_LAST_MODULATION_TYPE,
   /* 103 */ VOD_LAST_FREQUENCY,
   /* 104 */ VOD_LAST_SYMBOL_RATE,
   /* 105 */ VOD_LAST_TS_ID,
   /* 106 */ VOD_LAST_SERVICE_ID,
   /* 107 */ VOD_SERVICE_GROUP_ID,
   /* 108 */ EEDID_DIAGNOSTICS,
   /* 109 */ HDMI_DIAGNOSTICS,
   /* 110 */ STB_IP_CONNECTION_STATUS,
   /* 111 */ MULTICAST_GROUP_ADDR,
   /* 112 */ STB_NI_IFACE_NAME,
   /* 113 */ CURRENT_AVERAGE_STREAMING_BITRATE,
   /* 114 */ ABR_CURRENT_DECODED_CHUNK_BITRATE,
   /* 115 */ ABR_CURRENT_DECODED_CHUNK_NUMBER,
   /* 116 */ ABR_NUMBER_OF_SUB_CHANNEL,
   /* 117 */ ABR_CURRENT_DOWNLOADING_CHUNK_BITRATE,
    /*118*/ STB_NI_TX_BYTES_COUNT,
    /*119*/ STB_NI_RX_BYTES_COUNT,
    /*120*/ STB_NI_LINK_SPEED,
    /*121*/ VOD_SERVER_IP_ADDRESS,
   /* IPV6 Support */
   /* 122 */ STB_INDEXED_IP_ADDRESS,
   /* 123 */ STB_INDEXED_DNS_ADDRESS,
   /* 124 */ STB_INDEXED_DHCP_ADDRESS,
   /* 125 */ STB_IP_ADDRESS_COUNT,
   /* 126 */ STB_DNS_ADDRESS_COUNT,
   /* 127 */ STB_DHCP_ADDRESS_COUNT,
   /* STB CABLE MODEM LAN port connection status, ULive01709515 */
   /* 128 */ STB_CM_LANPORT_CONNECTION_STATUS,
   /* 129 */ AMS_DIAG_INFO,
   /* 130 */ NW_DEV_INFO,
   /* 131 */ MGW_STB_SERVER_HOSTING_STATUS,
   /* 132 */ GW_NUM_CLIENT_CONNECTED,
   /* 133 */ GW_REMOTE_CLIENT_INFO,
   /* 134 */ ACTIVE_SOURCE_CONNECTION_TYPE_SI,
   /* 135 */ ACTIVE_SOURCE_CONNECTION_TYPE_HYBRID_SERVICE,
   /* 136 */ GW_REMOTE_CLIENT_LOCATOR_INFO,
   /* 137 */ STB_NI_LAN_UP_TIME,
   /* 138 */ STB_INTERFACE_MAC_ADDRESS,
   /* 139 */ VOICE_ASSISTANT_DIAGNOSTICS,
   /* 140 */ HDMI_CEC_DIAGNOSTICS
   /* New enum values should be added here */
} DIAGNOSTIC_TYPE;


/*! \brief   Wakeup causes for PASSIVE_STANDBY_MODE / SHUT_DOWN_MODE */
typedef enum _wakeup_causes
{
    WAKEUP_CAUSE_POWER_ON = 0,
    WAKEUP_CAUSE_IR = 1,
    WAKEUP_CAUSE_FP = 2,
    WAKEUP_CAUSE_ALARM = 3
} WAKEUP_CAUSES;

/*! \brief   Low power standby supported modes */
typedef enum _low_power_standby_support_mode
{
    NOT_SUPPORTED = 0,
    SHUT_DOWN = 1,
    PASSIVE_STANDBY = 2
} LOW_POWER_MODE;

/*! \brief Power Device Capabilities for SHUT_DOWN_MODE / PASSIVE_STANDBY_MODE */
typedef struct _power_device_capabilities
{
    BOOLEAN initialised;
    BOOLEAN wakeup_src_alarm;
    LOW_POWER_MODE low_power_mode;
    ULONG max_alarm_duration;
} POWER_DEVICE_CAPABILITIES;

/*! \brief ES Module type used in #APIGetComponentEsInfo */
typedef enum _ES_COMPONENT_
{
    ES_COMPONENT_NONE       = 0X00,
    ES_COMPONENT_VIDEO      = 0X01,
    ES_COMPONENT_AUDIO      = 0X02,
    ES_COMPONENT_OTHERS     = 0X03,
    ES_COMPONENT_INVALID    = 0X04
} ES_COMPONENT;

/* @} */

/*! \ingroup apisvm_defines
 * @{
 */
#define CABLE_SYMBOL_RATE_UNKNOWN 0xFFFFFFFF

/*! @} */

/**************
 *  structs   *
 **************/

/*! \ingroup apisvm_general_types
 * @{
 */

/*! \brief to store the propoerties of video output group */
typedef struct _video_out_group
{
    USHORT video_out_group_id;
    USHORT ports_connected;
    VIDEO_OUTPUT_TYPE video_out_group_type;
}VIDEO_OUT_GROUP;

/*! \brief to store the available video output group details */
typedef struct _available_video_output_groups
{
    UBYTE num_video_out_groups;
    VIDEO_OUT_GROUP video_out_group[MAX_VIDEO_OUT_GROUPS];
}AVAILABLE_VIDEO_OUTPUT_GROUPS;


/*! \brief Address table for OOB(Out-Of-Band) */
typedef struct cStbOobAddrTable
{
    USHORT  instance;
    int     table_id;
    IPADDRESS   ip_address;
    USHORT  port;
    USHORT  pid;

} OOBADDRTABLE;

/*! \brief EMM table for OOB(Out-Of-Band) */
typedef struct cStbOobEmmTable
{
    USHORT  instance;
    IPADDRESS   ip_address;
    USHORT  port;

} OOBEMMTABLE;

/*! \brief OIG table structure */
typedef struct cStbOigTable
{
    USHORT      instance;
    IPADDRESS   ip_address;
    USHORT      status;
    NDS_TIME    last_access;

} OIGTABLE;
/*! \brief Modem connection status. */
typedef struct cStbSrmTable
{
    USHORT  instance;
    IPADDRESS   ip_address;
    USHORT  port;

} SRMTABLE;

/*! \brief EMM generator Table structure */
typedef struct cStbEmmgTable
{
    USHORT  instance;
    IPADDRESS   ip_address;
    USHORT  port;

} EMMGTABLE;

/*! \brief  ICHAN table structure*/
typedef struct cStbIchanTable
{
    USHORT  instance;
    IPADDRESS   ip_address;
    USHORT  port;

} ICHANTABLE;

/*! \brief Structure giving network parameters*/
typedef struct cStbNetworkParameters
{
    UBYTE    stb_ip_address[MAX_IP_ADDR_STR_LEN];
    UBYTE    stb_subnet_mask[MAX_IP_ADDR_STR_LEN];
    UBYTE    stb_gateway_address[MAX_IP_ADDR_STR_LEN];
    UBYTE    stb_dns_server1[MAX_IP_ADDR_STR_LEN];
    UBYTE    stb_dns_server2[MAX_IP_ADDR_STR_LEN];
    UBYTE    device_type;
}NETWORK_PARAMETERS;

/*! \brief Specifications of  interface module */
typedef enum interface_type
{
  IF_RS232,
  IF_CABLE,
  IF_EXT_PSTN,
  IF_INT_PSTN,
  IF_ETHERNET
}INTERFACE_TYPE;
/*! \brief Structure for IP table */
typedef struct cStbAddrTable
{
    USHORT  instance;
    IPADDRESS ip_address;
} IPTABLE;

/*! \brief Structure for FIPS table */
typedef struct FipsTable
{
    USHORT  instance;
    UBYTE   fips_code[FIPS_CODE_SIZE];
} FIPSTABLE;
/* @} */


/*! \ingroup apisvm_types
     * @{
     */
/*! \brief   translations of data types in the SNMP MIBs.Taken from the MIB NDS-CORE-SMI.mi2 */
/*! \brief  Representation for lock status*/
typedef enum lockstatustype
{
    locked=1,
    notLocked=2
} LOCKSTATUSTYPE;

/*! \brief  Representation for Data Channel of OOB( Out-Of-Band ).Taken from the MIB NDS-CORE-STB-MIB.mi2 */
typedef enum oobdatachanneltype
{
    docsis=1,
    oneWayDsg=2,
    twoWayDsg=3
} OOBDATACHANNELTYPE;

/*! \brief  contains the hdmi and hdcp version information*/
typedef struct hdmi_info_version_1
{
    USHORT hdmi_version_major;      /* Major version in number */
    USHORT hdmi_version_minor;      /* Minor version in number */
    UBYTE  hdmi_version_revision;   /* Revision in alphabet a,b,c,.. */
    UBYTE  reserved1;
    USHORT hdcp_version_major;      /* Major version in number */
    USHORT hdcp_version_minor;      /* Minor version in number */
    UBYTE  hdcp_version_revision;   /* Revision in alphabet a,b,c,.. */
    UBYTE  reserved2;
}HDMI_INFO_VERSION_1;

/*! \brief  contains the hdmi and hdcp versions for multiple ports*/
typedef struct hdmi_diags
{
    ULONG number_of_ports_present;
    HDMI_INFO_VERSION_1 hdmi_info[HDMI_MAX_NUMBER_OF_PORTS];
}HDMI_DIAGS;

/*! \brief  contains the HDMI CEC opcode and write error status for CEC diagnostics */
typedef struct hdmi_cec_diags
{
    ULONG cec_opcode;             /*!< Last CEC opcode received/transmitted */
    ULONG cec_write_error_status; /*!< CEC write error status from the SHIM layer */
}HDMI_CEC_DIAGS;

typedef enum ip_connection_status
{
  IP_STATUS_UNKNOWN,    /* IP acquisition not initiated*/
  IP_STATUS_ACQUIRING,  /* IP acquisition initiated*/
  IP_STATUS_SUCCESS,    /* IP acquired */
  IP_STATUS_FAILED      /* IP acquiring failure */
} IP_CONNECTION_STATUS; /* can be static or DHCP */

typedef struct multicast_group_info
{
   XCONNECTION xconnection;
   UBYTE ip_stream_type; /* type can be AV etc defined in apitype.h e.g  IP_STREAM_TYPE_AV */
   IPADDRESS_AND_PORT multicast_addr;
} MULTICAST_GROUP_INFO;
/*ULive01128936 */
#define PHYSICAL_MEDIA_SPEED_UNDEFINED              (0x00000000U)
#define PHYSICAL_MEDIA_SPEED_ETHERNET_10BASE_T      (0x00000001U) /*!< @brief The physical Ethernet media is 10baseT. */
#define PHYSICAL_MEDIA_SPEED_ETHERNET_100BASE_TX    (0x00000002U) /*!< @brief The physical Ethernet media is 100baseTX. */
#define PHYSICAL_MEDIA_SPEED_ETHERNET_1000BASE_TX   (0x00000004U) /*!< @brief The physical Ethernet media is 1000baseTX. */
#define PHYSICAL_MEDIA_SPEED_ETHERNET_AUTO          (0x00000008U) /*!< @brief The physical Ethernet media is AUTO . */

#define PHYSICAL_MEDIA_DUPLEX_UNDEFINED     (0x00000000U)
#define PHYSICAL_MEDIA_DUPLEX_HALF          (0x00000001U) /*!< @brief The physical media is in half duplex. */
#define PHYSICAL_MEDIA_DUPLEX_FULL          (0x00000002U) /*!< @brief The physical media is in full duplex. */
#define PHYSICAL_MEDIA_DUPLEX_AUTO          (0x00000004U) /*!< @brief The physical media is in AUTO */

typedef struct _physical_media_settings
{
    ULONG speed;
    ULONG duplex;
} PHYSICAL_MEDIA_SETTINGS;

/*CQ 875334 - [IPV6] Add IPV6 support to MHCORE*/
/*New structure and enum added for IPV6 and IPV4 */
typedef enum network_interface_info
{
   STB_DEFAULT_INTERFACE,
   STB_ETHERNET_0,
   STB_WIFI,
   STB_CM_0
}NETWORK_INTERFACE_INFO;
/*The Interface info is mainly defined for future use, STB_DEFAULT_INTERFACE is supported presently */

typedef enum ip_address_requested
{
   IPV4_ONLY,
   IPV6_ONLY,
   IPV4_AND_IPV6
}IP_ADDRESS_REQUESTED;

typedef struct ip_address_count
{
    NETWORK_INTERFACE_INFO net_interface_info;/* _IN_ Specifies the interface for which IPaddress is queried,For future use */
    IP_ADDRESS_REQUESTED ipaddress_type; /*_IN_ Specifies the type of address the caller is interested*/
    UBYTE num_ip_address; /*_OUT_ Contains the num of address available for the specified address type and interface type*/
}IP_ADDRESS_COUNT;

typedef struct indexed_ip_address
{
    NETWORK_INTERFACE_INFO net_interface_info;/*_IN_ Specifies the interface for which IPaddress is queried,For future use */
    IP_ADDRESS_REQUESTED ipaddress_type;/*_IN_ Specifies the type of address the caller is interested*/
    UBYTE index; /* _IN_ Specifies the index according to the count queried */
    IPADDRESS ip_address;/* _OUT_ The IPaddress according which will be returned to the caller based on the parameters passed*/
}INDEXED_IP_ADDRESS;

/*! \brief Network device type */
typedef enum nw_device_type
{
    NW_DEVICE_TYPE_NONE,       /*!< Network device type None */
    NW_DEVICE_TYPE_ETHERNET,   /*!< Network device type Onboard Ethernet */
    NW_DEVICE_TYPE_WIFI,       /*!< Network device type onboard Wifi */
    NW_DEVICE_TYPE_DONGLE      /*!< Network device type USB Dongle */
}NW_DEVICE_TYPE;

/*! \brief Network device dongle sub types */
typedef enum nw_device_dongle_sub_type
{
    NW_DEVICE_DONGLE_SUB_TYPE_NONE,      /*!< Network device dongle sub type None */
    NW_DEVICE_DONGLE_SUB_TYPE_ETHERNET,  /*!< Network device dongle sub type Ethernet */
    NW_DEVICE_DONGLE_SUB_TYPE_WIFI,      /*!< Network device dongle sub type Wifi */
    NW_DEVICE_DONGLE_SUB_TYPE_MODEM       /*!< Network device dongle sub type MODEM */
}NW_DEVICE_DONGLE_SUB_TYPE;

/*! \brief Network device information */
typedef struct nw_device_info
{
    NW_DEVICE_TYPE device_type;                  /*!< Network device type */
    NW_DEVICE_DONGLE_SUB_TYPE dongle_sub_type;   /*!< Network device sub type */
    BOOLEAN is_active;                           /*!< Is network device currently active */
    union
    {
        struct
        {
            ULONG vendor_id;              /*!< Vendor Id for dongle sub type modem */
            ULONG product_id;             /*!< Product Id for dongle sub type modem */
            USB_GSM_CFG config;           /*!< Dongle sub type modem Configuration */
        }dongle_modem_info;
    }device_info;
}NW_DEVICE_INFO;

/*! \brief Ams diagnostic information */
typedef struct ams_diagnostic_info
{
    BOOLEAN ams_status;            /*!< Ams status */
    ULONG last_callback_time;      /*!< Last callback time */
    BOOLEAN last_callback_status;  /*!< last callback status */
    ULONG forward_recurrence;
}AMS_DIAGNOSTIC_INFO;

/*! \brief indiacates whether MGW is running or not. used in diagnostic OSD of MGW */
typedef enum mgw_server_hosting_status
{
    MGW_SERVER_HOSTING_STATUS_UNKNOWN,           /*!<  mgw server hosting status is UNKNOWN */
    MGW_SERVER_HOSTING_STATUS_HOSTED,            /*!<  mgw server hosting status is hosted */
    MGW_SERVER_HOSTING_STATUS_NOT_HOSTED         /*!<  mgw server hosting status is not hosted */
}MGW_SERVER_HOSTING_STATUS;

/*! \brief Voice Assistant Diagnostic information */
#define MAX_DEVICE_ID_LENGTH        (12)

typedef enum
{
    VC_VSK_SESSION_STATE_NONE,
    VC_VSK_SESSION_STATE_OUTH_TOKEN_API_IN_PROGRESS,
    VC_VSK_SESSION_STATE_OUTH_TOKEN_API_SUCCESS,
    VC_VSK_SESSION_STATE_OUTH_TOKEN_API_FAILED,
    VC_VSK_SESSION_STATE_ENABLESKILL_API_IN_PROGRESS,
    VC_VSK_SESSION_STATE_ENABLESKILL_API_SUCCESS,
    VC_VSK_SESSION_STATE_ENABLESKILL_API_FAILED,
    VC_VSK_SESSION_STATE_DISABLESKILL_API_IN_PROGRESS,
    VC_VSK_SESSION_STATE_DISABLESKILL_API_SUCCESS,
    VC_VSK_SESSION_STATE_DISABLESKILL_API_FAILED
} VC_VSK_SESSION_STATE;

typedef enum vc_mqtt_state
{
    VC_MQTT_STATE_NONE,
    VC_MQTT_STATE_INIT_ERROR,
    VC_MQTT_STATE_CRED_MISSING,
    VC_MQTT_STATE_CRED_DOWNLOAD_IN_PROGRESS,
    VC_MQTT_STATE_CRED_DOWNLOAD_FAILED,
    VC_MQTT_STATE_CRED_DOWNLOAD_SUCCESS,
    VC_MQTT_STATE_TOPIC_LIST_READY,
    VC_MQTT_STATE_TOPIC_LOAD_ERROR
} VC_MQTT_STATE;

typedef enum vc_mqtt_connect_state
{
    VC_MQTT_CONNECT_STATE_NONE,
    VC_MQTT_CONNECT_STATE_CONNECTED_TO_NETWORK,
    VC_MQTT_CONNECT_STATE_IN_PROGRESS,
    VC_MQTT_CONNECT_STATE_FAILED_RETRY_IN_PROGRESS,
    VC_MQTT_CONNECT_STATE_FAILED,
    VC_MQTT_CONNECT_STATE_CONNECTED
} VC_MQTT_CONNECT_STATE;


typedef enum vc_mqtt_connect_error
{
    VC_MQTT_CONNECT_ERROR_NONE,
    VC_MQTT_CONNECT_ERROR_FAILURE,
    VC_MQTT_CONNECT_ERROR_TOPIC_MISSING,
    VC_MQTT_CONNECT_ERROR_CERTIFICATE_DOWNLOAD,
    VC_MQTT_CONNECT_ERROR_CERTIFICATE_REVOKED,
    VC_MQTT_CONNECT_ERROR_RETRY_IN_PROGRESS
} VC_MQTT_CONNECT_ERROR;

typedef struct vc_diagnostic_info
{
    BOOLEAN is_authorized;                          /*!< Voice assistance is authorized for the user */
    BOOLEAN is_enabled;                             /*!< Voice assistance is enabled */
    BOOLEAN is_mqtt_connected;                      /*!< MQTT connection established status */
    BOOLEAN is_acl_connected;                       /*!< STB is connected with ACL (Amazon S3 access control lists) */
    BOOLEAN is_avs_active;                          /*!< AVS process is active to handle Voice assistant requests */
    BOOLEAN is_appmode_connected;                   /*!< STB moved to connected mode */
    BOOLEAN is_ottapp_active;                       /*!< Is OTT app/Third part app active */
    BOOLEAN is_ca_error_present;                    /*!< Any CA errors present (card releated errors) */
    BOOLEAN is_ui_ready;                            /*!< UI is ready to process voice assistant request */
    BOOLEAN is_resource_released;                   /*!< Audio resource released status */
    BOOLEAN is_ffv_audio_pipe_started;              /*!< FFV audio pipe status */
    UBYTE   device_id[MAX_DEVICE_ID_LENGTH + 1];    /*!< Device id */
    UBYTE   *last_vsk_payload;                      /*!< Payload of last VSK command received */
    NDS_TIME last_vsk_received_time;                /*!< Time when last VSK command received */
    VC_VSK_SESSION_STATE    vsk_status;             /*!< VSK status */
    VC_MQTT_STATE           mqtt_state;             /*!< MQTT state */
    VC_MQTT_CONNECT_STATE   mqtt_connect_state;     /*!< MQTT connection state */
    VC_MQTT_CONNECT_ERROR   mqtt_connect_error;     /*!< MQTT connection error */
} VC_DIAGNOSTICS_INFO;


/*! \brief  The diagnostic parameters */
typedef union
{
    IPADDRESS           ip_address;                 /*!<   STB IP Address */
    INDEXED_IP_ADDRESS  indexed_ip_address;         /*!<   Queries the IP address based on the index passed by the application */
    IP_ADDRESS_COUNT    ip_address_count;           /*!<   Count of IP address IPV6 and/or IPV4 for a given interface */
    UBYTE               mac_address[MAC_ADDR_SIZE]; /*!<   STB 48-bit MAC address */
    NDS_TIME            last_reportback_time;       /*!<   Date / time of last reportback */
    CB_DIAG_STATUS      last_reportback_status;     /*!<   Status of last reportback */
    ULONG               cable_ts_frequency;         /*!<   Transport stream frequency in units of 1 kHz*/
    UBYTE               cable_qam_modulation_mode;  /*!<   See apisvm.h for DVB_QAM16, DVB_QAM32 etc. */
    ULONG               cable_symbol_rate;          /*!<   In units of 1000 symbols per second or CABLE_SYMBOL_RATE_UNKNOWN */
    ULONG               counter;                    /*!<   SNR or PRE FEC BER */
    ULONG               dns_addr_count;             /*!<   count of the total no. of DNS addresses */
    ULONG               mcast_addr_count;           /*!<   count of the total no. of addresses in Mcast table*/
    CABLE_MODEM_STATUS  docsis_cm_status;           /*!<   DOCSIS cable modem status */
    USHORT              port_number;                /*!<   UDP port numbers */
    USHORT              power_DBMv;                 /*!<   Power in DBMv */
    USHORT              pid;
    ULONG               packet_counter;             /*!<   SNMP counter type - for UDP packets in etc. */
    ULONG               sys_up_time;                /*!<   Time in ticks since last boot */
    NDS_TIME            last_received;              /*!<   Time NIT, BAT & TOT last received */
    USHORT              ams_version;                /*!<   AMS vesion.  High byte = major, low = minor */
    UBYTE               ams_version_str[MAX_VERSION_ID_STRING_LENGTH];
    ULONG               region_id;                  /*!<   Region id */
    ULONG               node_group_id;              /*!<   This is now deprecated !*/
    FIPSTABLE           fips_code;                  /*!<   FIPS code */
    USHORT              lep_id;                     /*!<   LEP */
    OOBADDRTABLE        oobAddrTable;
    OOBEMMTABLE         oobEmmTable;
    OIGTABLE            oigTable;
    IPTABLE             ipTable;                    /*!<   List of IP addresses DNS, traps, mcast groups */
    LOCKSTATUSTYPE      lock_status;                /*!<   equivalent of LockStatus type in the core mib */
    ULONG               packet_sync;                /*!<   DOCSIS downstream packet sync */
    ULONG               cable_modulation_profile;   /*!<   DOCSIS upstream modulation profile */
    ULONG               ucid;                       /*!<   DOCSIS upstream channel ID (router port) */
    OOBDATACHANNELTYPE  channel_type;               /*!<   Type of return path : 2 way DOCSIS, DSG etc */
    UBYTE               config_file_name[CONFIG_FILE_SIZE]; /*!<   DOCSIS config file name - truncated at 64 bytes */
    UBYTE               vod_node_group_id[NODE_GROUP_SIZE]; /*!<   VOD Node group id - the real mcoy*/
    SRMTABLE            srmTable;
    EMMGTABLE           emmgTable;
    ICHANTABLE          ichanTable;
    USHORT              bouquet_id;                         /*!<   Bouquet Id */
    USHORT              ca_system_id;                       /*!<   CA System Id */
    ULONG               ca_card_id;                         /*!<   Card Id */
    UBYTE               ca_card_status;                     /*!<   Card Status */
    USHORT              dvbsi_no_of_ts_in_bat;              /*!<   no of TS in BAT */
    USHORT              dvbsi_no_of_ts_in_nit;              /*!<   no of TS in NIT */
    ULONG               nms_addr_count;                     /*!< count of the total no. of NMS server list */
    USHORT              vod_catalogue_id;                   /*!< catalogue Id assigned to the STB */
    USHORT              vod_last_srm_session_status;        /*!< Last VOD SRM session status */
    BYTE                vod_last_srm_session_id[SESSION_ID_LENGTH];
                                                            /*!< Last VOD SRM session Id */
    USHORT              vod_last_control_session_status;    /*!< Last VOD Control session status */
    BYTE                vod_last_control_session_id[SESSION_ID_LENGTH];
                                                            /*!< Last VOD Control session Id */
    NDS_TIME            vod_start_of_last_session_data_and_time;
                                                    /*!< Starting Date and time of last VOD session */
    NDS_TIME            vod_end_of_last_session_data_and_time;
                                                    /*!< End Date and time of last VOD session */
    ULONG               vod_session_failures_count; /*!< Number of VOD session failures happened since last reboot */
    UBYTE               vod_last_modulation_type;   /*!< Last tuned VOD channel modulation type.See DVB_QAM16, DVB_QAM32 etc. */
    ULONG               vod_last_frequency;         /*!< Last tuned VOD channel frequency in units of 1 kHz*/
    ULONG               vod_last_symbol_rate;       /*!< Last tuned VOD channel symbol rate in units of 1000 symbols per second */
    USHORT              vod_last_ts_id;             /*!< Transport stream Id of VOD channel tuned to */
    USHORT              vod_last_service_id;        /*!< servicce Id of Last VOD channel tuned to */
    EEDID_DIAGS         eedid_diags;                /*!< eedid diagnostic structure */
    ULONG               vod_service_group_id;       /*!< Service group Id of the VOD Barker channel */
    HDMI_DIAGS          hdmi_diags;                 /*!< hdmi diagnostic structure */
    HDMI_CEC_DIAGS      hdmi_cec_diags;             /*!< hdmi cec diagnostic structure */
    IP_CONNECTION_STATUS ip_status;                 /*!< IP address acquisition status */
    MULTICAST_GROUP_INFO multicast_group_info;      /*!< multicast group structure of a stream */
    UBYTE               stb_iface_name[MAX_IFACE_NAME_LENGTH]; /*!< Configured interface name of the STB */
    ULONG               current_average_streaming_bitrate;     /*!< Average Bitrate of currently streaming content. At present only supported for ABR*/
    ULONG               abr_current_decoding_bitrate;          /*!< bitrate of currently decoding chunk*/
    ULONG               abr_current_decoding_chunk_number;     /*!< currently decoding chunk number*/
    ULONG               abr_number_of_sub_channel;             /*!< ABR only, number of subchannels available for current service*/
    ULONG               abr_current_downloading_chunk_bitrate; /*!< Chunk number of currently downloading chunk*/
    PHYSICAL_MEDIA_SETTINGS physical_media_settings;            /*ULive01128936  To get Network Media Speed and duplex settings. */
    UBYTE               padding[64];                /*!< Not referenced but used to set max. size of union */
    BOOLEAN             cm_lanport_connection_status;      /*!< STB Cable Modem LAN port connection status, ULive01709515 */
    AMS_DIAGNOSTIC_INFO ams_diagnostic_info;        /*! AMS Diagnostic information */
    NW_DEVICE_INFO      nw_device_info;             /*! Currently or previously connected network device information */
    MGW_SERVER_HOSTING_STATUS mgw_server_hosting_status; /*! \ indiacates MGW running status. used in diagnostic OSD of MGW */
    DIAGNOSTICS_REMOTE_CLIENT_INFO  diag_remote_client; /*! indicates number of remotely conencted device information . currently used in diagnostic OSD of MGW */
    LOCATOR           remote_client_locator_info;	/*! indicates locator information of remotely conencted device information. currently used in diagnostic OSD of MGW */
    ULONG               front_end_source; /*!< Front End Source like , Satellite /IP */
    ULONG               lan_up_time_in_secs;                /* lan up time in secs */
    UBYTE               network_iface_name[MAX_IFACE_NAME_LENGTH];
    VC_DIAGNOSTICS_INFO vc_info;                    /*! Voice Assistant Diagnostic information */
} DIAGNOSTIC_PARAMETER;
/* @} */

#ifdef FEATURE_DEBUG_DIAGNOSTICS
typedef enum diagnostic_feature_id
{
    FEATURE_ID_CAL,
    FEATURE_ID_HTTP,
    FEATURE_ID_MEDIA_CONN_INFO,
    FEATURE_ID_HYBRID_INFO,
    FEATURE_ID_EIT_INFO,
    FEATURE_ID_AMS,
    FEATURE_ID_DSMCC,
    FEATURE_ID_IFACE_STATISTICS,
    FEATURE_ID_AV_OUTPUT
}DIAGNOSTIC_FEATURE_ID;
#endif /* FEATURE_DEBUG_DIAGNOSTICS */

/*! \ingroup apisvm_general_types
 * @{
 */
/*! \brief Video Configuration parameters */
typedef struct video_config
{
    USHORT horiz_res;
    USHORT vert_res;
    ASPECT_RATIOS aspect_ratio;
    FRAME_RATES fr;
    BOOLEAN line_std_allowed;
} VIDEO_CONFIG;


/*! \brief Audio Configuration parameters */
typedef struct audio_config
{
    AUDIO_CODING_STANDARDS standard_id;
    FRAME_RATES            fr;
    union
    {
        MPEG_AUDIO_PARAMETERS mpeg_status;
        AC3_AUDIO_PARAMETERS  ac3_status;
    }parameters;
} AUDIO_CONFIG;


/*! \brief Structure delay information for each port */
typedef struct
{
    USHORT pcm_delay;
    USHORT ac3_delay;
}DIGITAL_AUDIO_DELAY_INFO;

/*! \brief Structure describing STB identification features */
typedef struct stb_identity_structure
{
    UBYTE       manufacturer_id;
    UBYTE       model_id;
    UBYTE       hardware_id;
    UBYTE       reserved;
    USHORT      receiver_software_version;
    USHORT      core_version;
    USHORT      driver_version;
    USHORT      ca_version;
    ULONG       serial_no;
    ULONG       release_no;
} STB_IDENTITY;
/* @} */


/*! \brief Structure describing STB identification features */
typedef struct stb_identity_ex_structure
{
    STB_IDENTITY identity;
    UBYTE       download_version_id;     /* download version identification */
    UBYTE       bca_version_no;          /* BCA version number */
    UBYTE       model_id_BL2;            /* model identification for second loader */
    UBYTE       is_valid_bl2;             /* validity of second loader */
    USHORT      software_version_id_bl2; /* second loader software version */
    USHORT      reserved1;               /* reserved for future use */
    ULONG       ca_ident_no;             /* conditional access identification number */
    ULONG       broadcaster;             /* broadcaster reference */
#ifdef SERIAL_NUMBER_FROM_SERIAL_PARTITION
    UBYTE       serial_number[SERIAL_NUMBER_STRING_SIZE];/*serial number array */
#endif
    ULONG       reserved2;               /* reserved for future use */
    ULONG       reserved3;               /* reserved for future use */
} STB_IDENTITY_EX;
/* @} */

/*! \ingroup apisvm_types
     * @{
     */
/*! \brief Xconnection types */
typedef enum
{
    /* Basic xconnection types, to be opened through the PSC */
    XCONNTYPE_LIVE_VIEWING,
    XCONNTYPE_LIVE_PAUSE_RECORD,
    XCONNTYPE_SCHEDULED_RECORD,
    XCONNTYPE_PLAYBACK,
    /* xconnection used to keep tables updated when no other running with
    a frontend involved. opened automatically by the core when it is necessary */
    XCONNTYPE_NULL_CONSUMER,
    /* xconnection opened when application wants to check LNB-Cable-Tuner
    phisical connection with APIStartTuningMonitoring */
    XCONNTYPE_TUNING_MONITORING,
    XCONNTYPE_VOD_PLAYBACK,
    XCONNTYPE_SERVICE_GROUP_DISCOVERY,    /* Service Group Discovery*/
    XCONNTYPE_NETWORK_FILE_PLAYBACK,      /* HTTP Streaming Player */
    XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK,  /* Recorded Content transcoded and streamed to network  */
    XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE,  /* Recorded Content transcoded and stored as file  */
    XCONNTYPE_TRANSFER_TO_NETWORK,        /* Transfer transcoded content to network */
    XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE,
    XCONNTYPE_LIVE_TO_VERTICAL_DEVICE,    /* Live to vertical device */
    XCONNTYPE_LIVE_TO_HORIZONTAL_DEVICE,  /* Live to horizontal device */
    XCONNTYPE_PLAY_DRM_TO_NETWORK,        /*Passthrough streaming of DRM encrypted content to CD*/
    XCONNTYPE_PLAY_TO_VERTICAL_DEVICE,    /*Passthrough streaming of DRM encrypted content to IPC*/
    XCONNTYPE_LDAI_SCD,                   /* Smart Content Delivery for Linear Dynamic Ad Insertion */
    XCONNTYPE_USBCAM_LIVE_VIEWING,        /* USB CAM Live Play back Xconnection */
    XCONNTYPE_INVALID
} XCONNTYPE;
/* @} */

/*! \ingroup apisvm_types
 * @{
 */
/*! \brief Xconnection status */
typedef enum
{
    XCONNSTATUS_CREATED,
    XCONNSTATUS_DESTROYED
} XCONNSTATUS;


/*!\brief table type */
#define    XLATE_TABLE            0    /*!< translation table */
#define    SYMB_RATE_TABLE        1    /*!< symbol rate table */
#define    ALL_TABLES             2    /*!< translation table & symbol rate table */
/* @} */

/*! \ingroup apisvm_general_types
 * @{
 */
/*! \brief Entries for DVB(Digital Video Broadcasting Specification) SC table */
typedef struct dvb_sc_table_entry
{
    ULONG cable_frequency;
    ULONG cable_baud_rate;
    ULONG statellite_frequency;
    UBYTE statellite_polarisation;
    UBYTE cable_qam_type;
}DVB_SC_TABLE_ENTRY;
/* @} */

/*! \brief   PCM data for playing out PCM audio */
typedef struct _pcm_audio_data_
{
    char*    pcm_buffer;
    USHORT   sample_size;
    USHORT   sample_rate;
    USHORT   channels;
    ULONG    length;
}PCM_AUDIO_DATA;

/*! \ingroup apisvm_defines
 * @{
 */

/*! \brief   FEC coding scheme - obtained from delivery descriptor */
/*! \brief NOTE: these values do not correspond to their HDI counterparts */
#define DVB_QAM_UNDEFINED               (0)
#define DVB_QAM16                       (1)
#define DVB_QAM32                       (2)
#define DVB_QAM64                       (3)
#define DVB_QAM128                      (4)
#define DVB_QAM256                      (5)

#define DVB_FEC_INNER_UNDEFINED         (0)
#define DVB_FEC_INNER_1_2               (1)
#define DVB_FEC_INNER_2_3               (2)
#define DVB_FEC_INNER_3_4               (3)
#define DVB_FEC_INNER_5_6               (4)
#define DVB_FEC_INNER_7_8               (5)
#define DVB_FEC_INNER_1_3               (6)
#define DVB_FEC_INNER_1_4               (7)
#define DVB_FEC_INNER_2_4               (8)
#define DVB_FEC_INNER_2_5               (9)
#define DVB_FEC_INNER_3_5               (10)
#define DVB_FEC_INNER_4_5               (11)
#define DVB_FEC_INNER_8_9               (12)
#define DVB_FEC_INNER_9_10              (13)
#define DVB_FEC_INNER_NONE              (15)
#define DVB_FEC_INNER_AUTO              (255)

#define DVB_FEC_OUTER_UNDEFINED         (0)
#define DVB_FEC_OUTER_NONE              (1)
#define DVB_FEC_OUTER_RS                (2)


/*! \brief Added common Satellite & Terrestrial defines */
#define DVB_POLARISATION_H              (0)
#define DVB_POLARISATION_V              (1)
#define DVB_POLARISATION_CL             (2)
#define DVB_POLARISATION_CR             (3)
#define DVB_MODULATION_QPSK             (1)
#define DVB_MODULATION_BPSK             (2)
#define DVB_BANDWIDTH_8MHZ              (0)
#define DVB_BANDWIDTH_7MHZ              (1)
#define DVB_BANDWIDTH_6MHZ              (2)
#define DVB_BANDWIDTH_5MHZ              (3)
#define DVB_BANDWIDTH_10MHZ             (4)
#define DVB_BANDWIDTH_1_712MHZ          (5)

/* DVBT - hierarchy info */
#define DVB_NON_HIERARCHICAL            (0)
#define DVB_HIERARCHY_ALPHA_ONE         (1)
#define DVB_HIERARCHY_ALPHA_TWO         (2)
#define DVB_HIERARCHY_ALPHA_FOUR        (3)
#define DVB_HIERARCHY_AUTO              (4)

/* DVBT - constellation */
#define DVB_CONST_QPSK                  (0)
#define DVB_CONST_16QAM                 (1)
#define DVB_CONST_64QAM                 (2)
#define DVB_CONST_AUTO                  (3)

/* DVBT - Guard Intervel */
#define DVB_GUARD_1_32                  (0)
#define DVB_GUARD_1_16                  (1)
#define DVB_GUARD_1_8                   (2)
#define DVB_GUARD_1_4                   (3)
#define DVB_GUARD_AUTO                  (4)
#define DVB_GUARD_1_128                 (5)
#define DVB_GUARD_19_128                (6)
#define DVB_GUARD_19_256                (7)

/* ISDB_T_B - Guard Intervel */
#define ISDB_TERRESTRIAL_BRAZIL_GUARD_1_32         (0)
#define ISDB_TERRESTRIAL_BRAZIL_GUARD_1_16         (1)
#define ISDB_TERRESTRIAL_BRAZIL_GUARD_1_8          (2)
#define ISDB_TERRESTRIAL_BRAZIL_GUARD_1_4          (3)
#define ISDB_TERRESTRIAL_BRAZIL_GUARD_AUTO         (4)

/* DVBT - transmission mode */
#define DVB_TRANSMISSION_MODE_2K        (0)
#define DVB_TRANSMISSION_MODE_8K        (1)
#define DVB_TRANSMISSION_MODE_AUTO      (2)
#define DVB_TRANSMISSION_MODE_4K        (3)
#define DVB_TRANSMISSION_MODE_1K        (4)
#define DVB_TRANSMISSION_MODE_16K       (5)
#define DVB_TRANSMISSION_MODE_32K       (6)

/* ISDB_T_B - transmission mode */
#define ISDB_TERRESTRIAL_BRAZIL_TRANSMISSION_MODE_1         (0)
#define ISDB_TERRESTRIAL_BRAZIL_TRANSMISSION_MODE_2         (1)
#define ISDB_TERRESTRIAL_BRAZIL_TRANSMISSION_MODE_3         (2)

/* DVBT2 - input output mode*/
#define DVB_SISO                        (0)
#define DVB_MISO                        (1)
#define DVB_IO_AUTO                     (2)

#define ATSC_TRANSMISSION_SCTE_MODE_1   (2)
#define ATSC_TRANSMISSION_SCTE_MODE_2   (3)
#define ATSC_TRANSMISSION_ATSC_8VSB     (4)
#define ATSC_TRANSMISSION_ATSC_16VSB    (5)

#define SATELLITE_DELIVERY_TAG          (0x0)
#define CABLE_DELIVERY_TAG              (0x1)
#define TERRESTRIAL_DELIVERY_TAG        (0x2)
#define SC_SATELLITE_DELIVERY_TAG       (0x3)
#define SC_CABLE_DELIVERY_TAG           (0x4)
#define IP_DELIVERY_TAG                 (0x5)
/* IP_MS_DELIVERY_TAG is removed as it is not getting used */
#define T2_TERRESTRIAL_DELIVERY_TAG     (0x7)
#define ISDBTb_DELIVERY_TAG             (0x8)
/* ULive01464264 */
#define ATSC_TERRESTRIAL_DELIVERY_TAG   (0x9)
#define IP_UNICAST_DELIVERY_TAG         (0xA)


/*! \brief  Service Types NDS Defined*/
#define    SRVC_TYPE_NDS_ALL_TYPES      (0x00)


/*! \brief  Service Types DVB Defined*/
#define    SRVC_TYPE_DIGITAL_TV         (0x01)
#define    SRVC_TYPE_DIGITAL_RADIO      (0x02)
#define    SRVC_TYPE_TELETEXT           (0x03)
#define    SRVC_TYPE_NVOD_REFERENCE     (0x04)
#define    SRVC_TYPE_NVOD_TIME_SHIFT    (0x05)
#define    SRVC_TYPE_MOSAIC             (0x06)
#define    SRVC_TYPE_PAL_CODED          (0x07)
#define    SRVC_TYPE_SECAM_CODED        (0x08)
#define    SRVC_TYPE_D_D2_MAC_CODED     (0x09)
#define    SRVC_TYPE_FM_RADIO           (0x0A)
#define    SRVC_TYPE_NTSC_CODED         (0x0B)
#define    SRVC_TYPE_DATA_BROADCAST     (0x0C)
/* 0x0D reserved Common Interface use */

#define SRVC_TYPE_RCS_MAP               (0x0E)
#define SRVC_TYPE_RCS_FLS               (0x0F)
#define SRVC_TYPE_DVB_MHP               (0x10)

#ifndef SRVC_TYPE_MPEG2_HD_DIGITAL_TV
#define SRVC_TYPE_MPEG2_HD_DIGITAL_TV   (0x11)
#endif

/* 0x12 to 0x15 reserved for future use */

#define SRVC_TYPE_AVC_SD_DIGITAL_TV         (0x16) /* AVC means Advanced Codec */
#define SRVC_TYPE_AVC_SD_NVOD_TIME_SHIFT    (0x17)
#define SRVC_TYPE_AVC_SD_NVOD_REFERENCE     (0x18)

/* CR:854345*/
/* Macro introduced to support Service type 0x93 for HD OCN services. The value
   needs to be defined in project defines */

#ifndef SRVC_TYPE_AVC_HD_DIGITAL_TV
#define SRVC_TYPE_AVC_HD_DIGITAL_TV         (0x19)
#endif

#define SRVC_TYPE_AVC_HD_NVOD_TIME_SHIFT    (0x1A)
#define SRVC_TYPE_AVC_HD_NVOD_REFERENCE     (0x1B)
#define SRVC_TYPE_3D_HD_DIGITAL_TV          (0x1C)
#define SRVC_TYPE_3D_HD_NVOD_TIME_SHIFT     (0x1D)
#define SRVC_TYPE_3D_HD_NVOD_REFERENCE      (0x1E)
#define SRVC_TYPE_HEVC_DIGITAL_TV           (0x1F)
#define SRVC_TYPE_HEVC_HDR_DIGITAL_TV       (0x20)

/* 0x21 to 0x7F reserved for future use */

/* 0x80 to 0xFE User defined Service type */
#define SRVC_TYPE_PURE_INTERACTIVE          (0x82)
#define SRVC_TYPE_RECORDABLE_INTERACTIVE    (0x92)
#define SRVC_TYPE_BROADCASTER_DOWNLOAD      (0xC6)
#define SRVC_TYPE_SMART_CONTENT_DELIVERY    (0xC7) /* Used for delivering binary data through PES (eg) Dynamic Ad Insertion data */
#define SRVC_TYPE_MULTIFEED_TYPE_1          (0xD3)
#define SRVC_TYPE_MULTIFEED_TYPE_2          (0xD4)
#define SRVC_TYPE_PRIVATE_02                (0xFA)

/*! \brief   For Channel definitions to be returned to App */
#define BYTES_SHORT_CHANNEL_NAME_LEN        (17)
/* EPG information in SDT will have a maximum of 15 bytes for Service Genre */
#define BYTES_SERVICE_GENRE_LENGTH          (15)
/*!<   Number of bytes allowed for service genre */

/*! \brief Core supports dvb channel name length of 33 bytes while scan, this value can be
 *   overridden by defining BYTES_DVB_CHANNEL_NAME_LEN in project specific defines.mk
 */
#ifndef BYTES_DVB_CHANNEL_NAME_LEN
#define BYTES_DVB_CHANNEL_NAME_LEN          (33)
#endif

#define NETWORK_UNKNOWN                     (0)
#define NETWORK_DVB                         (1)
#define NETWORK_PSIP                        (2)
#define NETWORK_DVB_EX                      (3)
#define NETWORK_DVB_EPG_INFO                (4)

#define MAX_AUDIO_OUTPUT_FORMAT             (2)   /*!<  Number of Audio Ports HDMI & SPDIF*/

/*! \low power stand by support bit mask definitions*/
#define POWER_MODE_SHUTDOWN_SUPPORT         (0x00000001)
#define POWER_MODE_PASSIVE_STANDBY_SUPPORT  (0x00000002)


#define MAX_NUM_OF_FRONTEND_TYPES_SUPPORTED            2
/*!< Maximum num of frontend type supported */

#ifndef NUM_SATCRS_CONNECTED
#define NUM_SATCRS_CONNECTED (1)
#endif

/* @} */


/*! \ingroup apisvm_general_types
 *
 *  \brief  The payload for SVM events to the application
 *   @{
 */

/*! \brief Structure giving information on PSIP(Program System Information Protocol) channel */
typedef struct psip_channel_info
{
    ULONG   major_id;
    USHORT  minor_id;
    USHORT  channel_TSID;
    USHORT  program_number;
    UBYTE   short_name[BYTES_SHORT_CHANNEL_NAME_LEN];
} PSIP_CHANNEL_INFO;

/*! \brief Structure giving information on DVB(Digital Video Broadcasting Specification) channel  */
typedef struct dvd_channel_info
{
    SERVICE_REF service_ref;
    UBYTE       eitsc_flag;
    UBYTE       eitpf_flag;
    UBYTE       free_ca_mode;
    UBYTE       running_status;
    UBYTE       service_type;
    UBYTE       short_name[BYTES_DVB_CHANNEL_NAME_LEN];
} DVB_CHANNEL_INFO;

/* DOX TV ?OCN does not transmit BAT at all. Pseudo channel numbers are transmitted as a part of SDT as private
   descriptor within the service descriptor loop.New channel definition is posted, along with channel no as a
   part of the payload PL_NEW_CHANNEL_DEFINITION,channel no is included in the following structure
*/

typedef struct dvd_channel_info_ex
{
    SERVICE_REF service_ref;
    UBYTE       eitsc_flag;
    UBYTE       eitpf_flag;
    UBYTE       free_ca_mode;
    UBYTE       running_status;
    UBYTE       service_type;
    UBYTE       short_name[BYTES_DVB_CHANNEL_NAME_LEN];
    USHORT      pseudo_channel_no;
    ULONG       reserved;
} DVB_CHANNEL_INFO_EX;

/*! \brief Structure giving information on DVB channel plus record_replay_info and epg_info */
/*ULive01149891*/
typedef struct dvd_channel_info_epg
{
    SERVICE_REF service_ref;
    UBYTE       eitsc_flag;
    UBYTE       eitpf_flag;
    UBYTE       free_ca_mode;
    UBYTE       running_status;
    UBYTE       service_type;
    UBYTE       short_name[BYTES_DVB_CHANNEL_NAME_LEN];
    USHORT      pseudo_channel_no;
    UBYTE       xtv_record_replay_info;
    UBYTE       num_of_genres;
    UBYTE       service_genre_bytes[BYTES_SERVICE_GENRE_LENGTH];
    UBYTE       reserved[32];
}DVB_CHANNEL_INFO_EPG;

#ifdef CHANNEL_FOUND_EVENT_ROLLBACK
/*! \brief Channel information,either PSIP(Program System Information Protocol) or DVB(Digital
*                Video Broadcasting Specification ) channel  */
typedef struct chanel_info
{
    union
    {
        PSIP_CHANNEL_INFO       psip_info;
        DVB_CHANNEL_INFO        dvb_info;
        DVB_CHANNEL_INFO_EX     dvb_info_ex;
    } ch_info;
    UBYTE type_tag;
} CHANNEL_INFO;
#endif

/*! \brief Channel information,either PSIP(Program System Information Protocol) or DVB(Digital
* Video Broadcasting Specification ) channel Ex version  */
typedef struct chanel_info_epg
{
    union
    {
        PSIP_CHANNEL_INFO       psip_info;
        DVB_CHANNEL_INFO        dvb_info;
        DVB_CHANNEL_INFO_EX     dvb_info_ex;
        DVB_CHANNEL_INFO_EPG    dvb_info_epg;
    } ch_info;
    UBYTE type_tag;
} CHANNEL_INFO_EX;

/*! \brief  Channel information required for tuning*/
typedef struct channel_def
{
#ifdef CHANNEL_FOUND_EVENT_ROLLBACK
    CHANNEL_INFO  ch_info;
#else
    CHANNEL_INFO_EX ch_info;
#endif
    DELIVERY_DESC *p_desc;
}CHANNEL_DEF;

#ifdef CHANNEL_FOUND_EVENT_ROLLBACK
/*! \brief Definition for a new payload(PL) channel */
typedef struct pl_new_channel_definition
{
    CHANNEL_INFO ch_info;
}PL_NEW_CHANNEL_DEFINITION;
#endif

/*CQ 1271145: Making PL_NEW_CHANNEL_DEFINITION_EX as open
* as engine is converting old payload into new payload structure
* for CHANNEL_FOUND_EVENT_ROLLBACK */
/*! \brief Definition for a new payload(PL) channel */
typedef struct pl_new_channel_definition_ex
{
    TAG    service_list_buff;
    USHORT no_of_services;
}PL_NEW_CHANNEL_DEFINITION_EX;


/*! \brief Parameters for signal quality Payload  */
typedef struct pl_signal_quality
{
    uint32_t error_count;       /* number of errors */
    uint32_t error_window;      /* number of bits checked */
    UBYTE signal_level;         /* normalised signal level */
    UBYTE signal_margin;        /* signal margin in 1/10 dBs */
    XCONNECTION xconnection;
} PL_SIGNAL_QUALITY;

/*! \brief Parameters for extended signal quality Payload  */
typedef struct pl_signal_quality_xt
{
    uint32_t error_count;       /* number of errors */
    uint32_t error_window;      /* number of bits checked */
    UBYTE signal_level;         /* normalised signal level */
    UBYTE signal_margin;        /* signal margin in 1/10 dBs */
    USHORT carrier_noise;       /* Carrier to Noise ratio as 0-255 [CSCuy17200-changed the data type to USHORT as value given by MW is in multiples of 10dB and can exceed 255] */
    XCONNECTION xconnection;
    ULONG reserved;             /* reserved for future use */
} PL_SIGNAL_QUALITY_XT;

/*! \brief Parameters for signal quality */
typedef PL_SIGNAL_QUALITY_XT     SIGNAL_QUALITY_XT;

/*! \brief   set line standard for Payload */
typedef struct pl_set_line_standard
{
    PAL_NTSC line_standard;
} PL_SET_LINE_STANDARD;

/*! \brief  Parameters for Status of Payload service */
typedef struct pl_service_status
{
    SERVICE_REF     service_ref;
    SERVICE_STATUS  status;
    XCONNECTION xconnection;
} PL_SERVICE_STATUS;

typedef struct rf_strength_capability
{
    USHORT signal_strength_min;
    USHORT signal_strength_max;
} RF_STRENGTH_CAPABILITY;

/*! \brief  values of service unavailable status reasons */
typedef enum _service_status_unavailable_reasons
{
    SERVICE_STATUS_INFO_PAT_TIMEOUT,
    SERVICE_STATUS_INFO_PMT_TIMEOUT,
    SERVICE_STATUS_INFO_PMT_PID_NOT_FOUND,
    SERVICE_STATUS_INFO_INVALID_TS,
    SERVICE_STATUS_INFO_PMT_NOT_AVAILABLE,
    SERVICE_STATUS_INFO_STREAM_PAUSED,
    SERVICE_STATUS_INFO_INVALID = 0xFF
} SERVICE_STATUS_UNAVAILABLE_REASONS;

/*! \brief  values of service tune fail reasons */

typedef enum __tag_service_tune_failed_reason
{
   SERVICE_TUNE_ERROR_HTTP_REQUEST_TIMED_OUT = 0x0,
    SERVICE_TUNE_ERROR_HTTP_BAD_SYNTAX = 0x1,
    SERVICE_TUNE_ERROR_HTTP_PROTO_NOT_SUPPORTED = 0x2,
    SERVICE_TUNE_ERROR_IP_CONNECT_REQ_FAILED = 0x3,
    SERVICE_TUNE_ERROR_CONTENT_NOT_FOUND = 0x4,
    SERVICE_TUNE_ERROR_INVALID_URL = 0x5,
    SERVICE_TUNE_ERROR_HTTP_OBJECT_REDIRECTED = 0x6,
    SERVICE_TUNE_ERROR_HTTP_INTERNAL_ERROR = 0x7,
    SERVICE_TUNE_ERROR_HTTP_SERVER_ERROR = 0x8,
    SERVICE_TUNE_ERROR_HTTP_NETWORK_DOWN = 0x9,
    SERVICE_TUNE_ERROR_CONNECTION_REFUSED = 0xA,
    SERVICE_TUNE_ERROR_HTTP_ACCESS_FORBIDDEN = 0xB,
    SERVICE_TUNE_ERROR_NAME_LOOKUP_FAILED = 0xC,
    SERVICE_TUNE_ERROR_HTTP_CONTENT_GONE = 0xD,
    SERVICE_TUNE_ERROR_UNSPECIFIED_IP_ERROR = 0xE,
    SERVICE_TUNE_ERROR_PROTOCOL_NOT_SUPPORTED = 0xF,
    SERVICE_TUNE_ERROR_ABR_POINTER_FILE_ACQUISITION_FAILED = 0x10,
    SERVICE_TUNE_ERROR_ABR_AVAILABLE_BITRATE_NOT_SUPPORTED = 0x11,
    SERVICE_TUNE_ERROR_ABR_POINTER_FILE_SERVICE_NOT_AVAILBLE = 0x12,
    SERVICE_TUNE_ERROR_ABR_META_DATA_IS_NOT_AVAILABLE = 0x13,
    SERVICE_TUNE_ERROR_ABR_PMT_IS_NOT_AVAILABLE = 0x14,
    SERVICE_TUNE_ERROR_MGW_SIGNAL_LOSS = 0x15,
    SERVICE_TUNE_ERROR_UNKNOWN = 0x16,
    SERVICE_TUNE_ERROR_INVALID = 0xFF
}SERVICE_TUNE_FAILED_REASON;

/*! \brief  values of service awaiting lock status reasons */
typedef enum _service_status_awaiting_lock_reasons
{
    SERVICE_STATUS_AWAITING_LOCK_REASON_UNAVAILABLE = 0,
    SERVICE_STATUS_AWAITING_LOCK_REASON_SERVICE_SUSPENDED,
    SERVICE_STATUS_AWAITING_LOCK_REASON_INVALID = 0xFF
} SERVICE_STATUS_AWAITING_LOCK_REASONS;

/*! \brief reasons for service unavailable status occured */
typedef struct _service_status_unavailable_info
{
   SERVICE_STATUS_UNAVAILABLE_REASONS reason;
} SERVICE_STATUS_UNAVAILABLE_INFO;

/*! \brief reasons for service tune failed status occured */
typedef struct _service_status_tune_failed_info
{
   SERVICE_TUNE_FAILED_REASON tune_failed_reason;
} SERVICE_STATUS_TUNE_FAILED_INFO;

/*! \brief reasons for service awaiting lock status occured */
typedef struct _service_status_awaiting_lock_info
{
   SERVICE_STATUS_AWAITING_LOCK_REASONS reason;
} SERVICE_STATUS_AWAITING_LOCK_INFO;

/*! \brief service status informations */
typedef union _service_status_info
{
    SERVICE_STATUS_UNAVAILABLE_INFO serv_unavailable_info;
    SERVICE_STATUS_TUNE_FAILED_INFO service_tune_failed_info;
    SERVICE_STATUS_AWAITING_LOCK_INFO service_awaiting_lock_info;
    UBYTE reserved_for_future[64];
} SERVICE_STATUS_INFORMATION;

/*! \brief service status additional informations */
typedef struct _service_status_additional_info
{
    UBYTE tag; /* reserved for future use */
    SERVICE_STATUS_INFORMATION serv_status_info;
} SERVICE_STATUS_ADDITIONAL_INFO;


/*! \brief Parameters for Status of Payload component */
typedef struct pl_component_status
{
    SERVICE_REF         service_ref;
    COMPONENT_TYPE      component;
    COMPONENT_STATUS    status;
    XCONNECTION xconnection;
} PL_COMPONENT_STATUS;

/*! \brief  itinerant end for payload */
typedef struct pl_itinerant_end
{
    SERVICE_REF    service_ref;
} PL_ITINERANT_END;

typedef struct api_sound_device_config
{
     DEVICE_NO device_no; /* sound device number */
     UBYTE sound_device_weight; /* sound device output weight to be mixed with audio decoder output at the audio mixer level  0 - 100*/
}API_SOUND_DEVICE_CONFIG;

/*! \ingroup apisvm_types
 * @{
 */
/*! \brief Language selection parameters */
typedef enum {
    OVERRIDE_LANG = 0,
    PREF1_LANG    = 1,
    PREF2_LANG    = 2,
    PREF3_LANG    = 3,
    DEFAULT_LANG  = 4
    }LANG_PREF;
/* @} */

/*! \ingroup apisvm_general_types
 * @{
 */
/*! \brief  Language Status structure for Paylaod*/
typedef struct pl_lang_status
{
    ISO639 lang ;
    LANG_PREF opt ;
} PL_LANG_STATUS ;

/*! \brief video parameters for payload*/
typedef struct pl_video_parameters
{
    VIDEO_CONFIG video_config;
} PL_VIDEO_PARAMETERS;

/*! \brief  audio parameters for Paylaod*/
typedef struct pl_audio_parameters
{
    AUDIO_CONFIG audio_config;
} PL_AUDIO_PARAMETERS;

/*! \brief  audio file play status */
typedef enum
{
    AUDIO_FILE_PLAY_INVALID             = -1, /* play state invalid */
    AUDIO_FILE_PLAY_COMPLETED           = 0,  /* audio file play completed */
    AUDIO_FILE_PLAY_IN_PROGRESS         = 1,  /* audio file play is in progress */
    AUDIO_FILE_PLAY_STOPPED             = 2,  /* audio file play stopped from CORE */
    AUDIO_FILE_PLAY_ERROR               = 3   /* audio file play/stop call to driver failed */
} AUDIO_FILE_PLAY_STATUS;

/*! \brief audio file parameter for Paylaod*/
typedef struct
{
    ULONG event_qualifier;
    AUDIO_FILE_PLAY_STATUS file_play_status; /* indicates the current status of the audio file play */
    ULONG reserved;
} PL_AUDIO_FILE_PLAY_STATUS;

/* based on AUDIO_TYPE in hdiaudio.h. */
/* Not all platforms support all these values. */
typedef enum
{
    AUDIO_DATA_FORMAT_INVALID                             = -1, /* used when autodetection fails; don't specify this explicitly */
    AUDIO_DATA_FORMAT_MPEG1_PES                           = 0,
    AUDIO_DATA_FORMAT_MPEG2_PES                           = 1,
    AUDIO_DATA_FORMAT_LPCM_PES                            = 2,
    AUDIO_DATA_FORMAT_PCM_RAW_48KHZ_STEREO_16BIT_SIMSBF   = 3
} AUDIO_DATA_FORMAT;

/*! \brief Availability Status of the tuner*/
typedef enum
{
    TUNER_LOCKED,
    TUNER_NOT_LOCKED,
    TUNER_NOT_USED,
    TUNER_NON_EXISTENT
} TUNER_STATUS;

/*! \brief search mode for Paylaod*/
typedef struct pl_search_mode_ts_found
{
    DELIVERY_DESC    found;
} PL_SEARCH_MODE_TS_FOUND;

/*! \brief search mode extend for Paylaod*/
typedef struct pl_search_mode_ts_found_ex
{
    DELIVERY_DESC    found;
    USHORT transport_stream_id;
    USHORT original_network_id;
    UBYTE  signal_strength;
    PL_SIGNAL_QUALITY_XT signal_quality;
} PL_SEARCH_MODE_TS_FOUND_EX;

/*! \brief ts status payload*/
typedef struct pl_search_mode_ts_status
{
    PL_SIGNAL_QUALITY_XT signal_quality;
    DELIVERY_DESC desc;
    TUNER_STATUS lock_status;
    USHORT transport_stream_id;
    USHORT original_network_id;
    UBYTE tables_acquired;
} PL_SEARCH_MODE_TS_STATUS;


/*! \brief stop Paylaod search mode*/
typedef struct pl_search_mode_stop
{
    USHORT    tsFound;
    USHORT    tsTotal;
} PL_SEARCH_MODE_STOP;

/*! \brief xconnection new status for Paylaod*/
typedef struct pl_notify_xconnection
{
    XCONNECTION xconnection;
    XCONNTYPE xconn_type;
    XCONNSTATUS xconn_status;
} PL_XCONNECTION_NEW_STATUS;

/*! \brief video frame tick for Paylaod*/
typedef struct pl_video_frame_tick
{
    ULONG timecode;
} PL_VIDEO_FRAME_TICK;

typedef struct pl_pitch_info
{
    DEVICE_NO device_num;
    ULONG pitch;
} PL_SOUND_PITCH_INFO;

/*! \brief Payload for Request Content Streaming */
typedef struct pl_request_start_content_streaming
{
    CONTEXT_ID context_id;
    UBYTE      content_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];

}PL_REQUEST_START_CONTENT_STREAMING;

/*! \brief Payload for Request Content Transfer */
typedef struct pl_request_start_content_transfer
{
    CONTEXT_ID context_id;
    UBYTE      content_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];
    ULONG      offset;
}PL_REQUEST_START_CONTENT_TRANSFER;


#define INVALID_PID  (0xFFFF)
#define MAX_DECODING_COMPONENTS  (10)
/* @} */

/*! \ingroup apisvm_types
     * @{
     */
/*! \brief Type of stream encoding*/
typedef enum tagStreamEncodingType
{
    ST_MPEG_1_VIDEO,
    ST_MPEG_2_VIDEO,
    ST_MPEG_4_VIDEO,
    ST_MPEG_1_AUDIO,
    ST_MPEG_2_AUDIO,
    ST_MPEG_2_AAC_AUDIO,
    ST_MPEG_4_AAC_AUDIO,
    ST_MPEG_4_AUDIO,
    ST_AC3_AUDIO,
    ST_SUBTITLES_STREAM,
    ST_TELETEXT_STREAM,
    ST_DSMCC_DATA,
    ST_MPEG_4_PART2_VIDEO,
    ST_HEVC_VIDEO,
    ST_UNKNOWN_STREAM
}STREAM_ENCODING_TYPE;
/* @} */

/*! \ingroup apisvm_general_types
 * @{
 */
/*! \brief Structure mentioning the info of any component in a service */
typedef struct tagComponentsInfo
{
    COMPONENT_TYPE               comp_type;
    STREAM_ENCODING_TYPE      stream_type;
    USHORT                                comp_pid;
    ULONG                                  reserved;
} COMPONENTS_INFO;

/*!\brief Structure describing the component info of the components that are
  * being decoded in a service  */
typedef struct tagDecodingCompInfo
{
    COMPONENTS_INFO    comp_info[MAX_DECODING_COMPONENTS];
    USHORT                     pcr_pid;
} DECODING_COMP_INFO;
/* @} */

/*! \ingroup apisvm_types
     * @{
     */

/*! \ tuning monitoring param type */
typedef enum
{
    TUNING_MONITORING_PARAM_TYPE_NONE          = 0,
    TUNING_MONITORING_PARAM_TYPE_TS_REFERENCE  = 1,
    TUNING_MONITORING_PARAM_TYPE_DELIVERY_DESC = 2,
} TUNING_MONITORING_PARAM_TYPE;

/*! \brief Parameters for frontend types*/
typedef enum
{
    SATELLITE_FRONTEND,
    CABLE_FRONTEND,
    IP_FRONTEND,
    TERRESTRIAL_FRONTEND,
    NWF_FRONTEND,
    OTT_FRONTEND,
    INVALID_FRONTEND = 0xff
} FRONTEND_TYPE;

/*! \brief Parameters for deployment modes*/
typedef enum
{
    DEPLOYMENT_MODE_DTH,
    DEPLOYMENT_MODE_IPMDU,
    DEPLOYMENT_MODE_UNICAST,
    DEPLOYMENT_MODE_INVALID = 0xff
} DEPLOYMENT_MODE;

/*! \brief Parameters for Installation Mode*/
typedef enum
{
    SATELLITE_MODE,     /* Satellite mode */
    CABLE_MODE,         /* Cable mode */
    IP_MODE,            /* Pure IP(OTT) mode */
    TERRESTRIAL_MODE,   /* Terrestrial mode */
    SAT_OTT_MODE,       /* Satellite & Pure IP (OTT) mode */
    IPMC_OTT_MODE,      /* IP Multicast & OTT mode */
    IPMC_MODE,          /* Pure IP Multicast mode */
    INVALID_MODE = 0xff
} INSTALLATION_MODE;

/*! \bried Parameters for frontend sub types */
typedef enum
{
    FRONTEND_SUB_TYPE_UNAVAILABLE = 0,
    FRONTEND_SUB_TYPE_TS = 1,           /* TS sub type producer */
    FRONTEND_SUB_TYPE_NON_TS = 2,       /* Non - TS sub type producer */
    FRONTEND_SUB_TYPE_ABR = 3,          /* ABR sub type producer */
    FRONTEND_SUB_TYPE_IP_STREAMING = 4, /* IP_Streaming sub type producer */
    FRONTEND_SUB_TYPE_IP_UDP_VOD = 5,   /* IP VOD sub type producer */
    FRONTEND_SUB_TYPE_ABR_VOD = 6       /* ABR VOD sub type producer */
} FRONTEND_SUB_TYPE;

 /*! \ Front End Info */
 typedef struct
 {
   DEVICE_NO     tuner_no;
   FRONTEND_TYPE tuner_type;
 } FRONTEND_INFO;

 typedef enum _SOURCE_CONNECTION_TYPE
 {
     SOURCE_CONNECTION_TYPE_HYBRID_SERVICE    = 0x0,
     SOURCE_CONNECTION_TYPE_SI                = 0x1,
     SOURCE_CONNECTION_TYPE_INVALID           = 0xff
 }SOURCE_CONNECTION_TYPE;

 typedef struct
 {
     SOURCE_CONNECTION_TYPE    source_connection_type;
     FRONTEND_TYPE             front_end_type;
 }FRONTEND_SOURCE_CONFIG;

 /*! \ tuning monitoring info */
 typedef struct
 {
   TUNING_MONITORING_PARAM_TYPE tuning_mon_param_type;
   FRONTEND_INFO                tuner_info;
   union
   {
     SERVICE_REF     service_ref;
     DELIVERY_DESC   delivery_desc;
   } tuning_mon_params;
 } TUNING_MONITORING_INFO;

 /*! \brief  action to be performed, i,e commence or free BAT */
typedef enum
{
    COMMENCE_BOUQUET,
    FREE_BOUQUET
}BOUQUET_ACTION;

 /*! \brief  bouquet_id, its source and action to be performed */
typedef struct additional_bouquet_info
{
     USHORT bouquet_id;
     FRONTEND_TYPE source;
     BOUQUET_ACTION action;
}ADDITIONAL_BOUQUET_INFO;


typedef struct
{
    BOOLEAN used;
    ADDITIONAL_BOUQUET_INFO bouquet;
}BOUQUET_INFO;

/*! \brief Parameters for display mode*/
typedef enum display_mode
{
    HORIZ_EXPANSION,
    PILLARBOX,
    VERT_PAN_SCAN,
    HORIZ_COMPRESSION,
    LETTERBOX,
    HORIZ_PAN_SCAN,
    PILLAR_BOX_MODE,
    LETTER_BOX_MODE,
    CENTER_CUT_MODE,
    FIT_TO_SCREEN_MODE
} DISPLAY_MODE;

/*! \brief Diseqc switch mode*/
typedef enum diseqc_switch_mode
{
    SWITCH_MODE_NONE,
    SWITCH_MODE_DISEQC,
    SWITCH_MODE_SATCR,
    SWITCH_MODE_FTM,
    SWITCH_MODE_EN50607
} DISEQC_SWITCH_MODE;

/*! \brief Service Group Discovery */
typedef enum group_id_acq_source
{
    VOD_BARKER_TS = 0,              /*tune to VOD Barker TS &aquire group id */
    DHCP_PRIVATE_PARAMETER = 1      /*Acquire group id from DHCP as a private parameter */
}GROUP_ID_ACQ_SOURCE;
/* @} */

/*! \ingroup apisvm_general_types
 * @{
 */

/*! \brief The payload to be sent with the EV_TEMPERATURE_WARNING event to the
 *  application
 */
/*! \brief  temperature specifications for Paylaod*/
typedef struct pl_temperature_warning
{
    UBYTE temperature_warning;
    ULONG cpu_temperature;
    ULONG hdd_temperature;
    ULONG device_number;
    UBYTE device_type;
} PL_TEMPERATURE_WARNING;

/*! \brief  Payload for the event that will be notified to App when
 *          low threshold is reached in the TS buffer of front-end
 */
typedef struct tagTsbufferLowThresholdReached{
    XCONNECTION xconnection;
    ULONG buffer_level;
}PL_TSBUFFER_LOW_THRESHOLD_REACHED;

/*! \brief  Payload for the event that will be notified to App when
 *          high threshold is reached in the TS buffer of front-end
 */
typedef struct tagTsbufferHighThresholdReached{
    XCONNECTION xconnection;
    ULONG buffer_level;
}PL_TSBUFFER_HIGH_THRESHOLD_REACHED;

/* @} */

/*! \ingroup apisvm_types
     * @{
     */
    /*! \brief States for temperature warning*/
typedef enum temp_warning_states
{
    TEMP_WARNING_OFF,
    TEMP_WARNING_ON,
    TEMP_SHUTDOWN
}TEMP_WARNING_STATES;

/*! \brief API device types*/
typedef enum
{
    DEVICE_TUNER,
    DEVICE_LNB_OUTPUT,
    DEVICE_PHONE,
    DEVICE_BOARD,
    DEVICE_HARD_DISK_DRIVE
} API_DEVICE_TYPE;

/*! \brief  API Device Numbers */
typedef enum
{
    DEVICE_NUMBER_0,
    DEVICE_NUMBER_1
} API_DEVICE_NUMBERS;

/*! \brief Subtitle Component Type*/
typedef enum
{
    DVB_SUBTITLE = 0x00,
    TTXT_SUBTITLE = 0x01
} SUBTITLE_COMPONENT_TYPE;

/*! \brief Component Override Selection Type*/
typedef enum
{
    COMPONENT_OVERRIDE_SELECTION_NONE       = 0x00, /* To have backward compatibility for override selection */
    COMPONENT_OVERRIDE_SELECTION_BY_INDEX   = 0x01, /* Used to select component based on index within the language */
    COMPONENT_OVERRIDE_SELECTION_BY_TYPE    = 0x02  /* Used to select component based on type (eg For Audio AC3/MPEG4, For Subtitle DVB subtitle /Teletext subtitle)*/
} COMPONENT_OVERRIDE_SELECTION_TYPE;

typedef struct _api_tuner_info
{
    DEVICE_NO tuner_device_num; /* to get the tuner device number. */
    FRONTEND_TYPE tuner_type;    /* to get the tuner type */
    FRONTEND_SUB_TYPE tuner_sub_type; /* to get the tuner sub type */
} API_TUNER_INFO;

/*! \brief    Device info queried by the application for a device type. */
typedef union _api_device_info
{
    API_TUNER_INFO *tuner_info;
} API_DEVICE_INFO;

/*! \brief Override Selection Value*/
typedef union
{
    UBYTE index; /* to select audio based on the index with in the language */
    AUDIO_COMPONENT_TYPE audio_comp_type; /* Accessed if component type is audio and override selection is type */
    SUBTITLE_COMPONENT_TYPE sub_type; /* Accessed if component type is subtitle and override selection is type */
} OVERRIDE_SELECTION_VALUE;

/*! \brief Component Override Selection Info*/
typedef struct
{
    COMPONENT_TYPE comp_type;
    COMPONENT_OVERRIDE_SELECTION_TYPE comp_override_sel_type;
    OVERRIDE_SELECTION_VALUE value;
} COMPONENT_OVERRIDE_SELECTION_INFO;

/*! \brief Number of API device*/
typedef ULONG API_DEVICE_NUMBER;
/*! \brief API device temperature*/
typedef ULONG API_DEVICE_TEMPERATURE;

/*! \brief  Front panel text display device*/
typedef enum device_name
{
    DEVICE_HDMI,
    DEVICE_TEXTDISPLAY,
    DEVICE_POWER
} DEVICE_NAME;

/*! \brief  HDMI Information for Front panel text display*/
typedef struct hdmi_info
{
    USHORT hdmi_version_major;      /*!< Major version in number */
    USHORT hdmi_version_minor;      /*!< Minor version in number */
    UBYTE  hdmi_version_revision;   /*!< Revision in alphabet a,b,c,.. */
    UBYTE  reserved1;
    USHORT hdcp_version_major;      /*!< Major version in number */
    USHORT hdcp_version_minor;      /*!< Minor version in number */
    UBYTE  hdcp_version_revision;   /*!< Revision in alphabet a,b,c,.. */
    UBYTE  reserved2;
}HDMI_INFO;

/*! \brief  Text Information for Front panel text display*/
typedef struct text_info
{
   ULONG supported_charset;         /*!< bit fields of the supported charset */
   UBYTE num_of_rows;               /*!< Number of rows in the device */
   UBYTE num_units_in_row;          /*!< Number of text units which can be displayed in a row */
   USHORT reserved;
} TEXT_INFO;

/*! \brief  Power device Information for passive standby support */
typedef struct power_device_info
{
    ULONG  low_power_standby_supported;
    ULONG  wakeup_sources;
    ULONG  max_alarm_duration;
}POWER_DEVICE_INFO;

/*! \brief  Device Capability for Front panel text display*/
typedef struct device_capability
{
    ULONG  version;
    union
    {
        HDMI_INFO hdmi_info;
        TEXT_INFO text_info;   /*!< Text device capabilities */
        POWER_DEVICE_INFO power_info;   /*!< Power device capabilities */
    } device_info;
} DEVICE_CAPABILITY;

/*! \brief  Character set used for Front panel text display*/
typedef enum char_set
{
    CHARSET_ISO_8859_001  = 0x00000001,   /*!< Latin-1, West European */
    CHARSET_ISO_8859_002  = 0x00000002,   /*!< Latin-2, East European */
    CHARSET_ISO_8859_003  = 0x00000004,   /*!< Latin-3, South European */
    CHARSET_ISO_8859_004  = 0x00000008,   /*!< Latin-4, Baltic */
    CHARSET_ISO_8859_005  = 0x00000010,   /*!< Cyrillic */
    CHARSET_ISO_8859_006  = 0x00000020,   /*!< Arabic */
    CHARSET_ISO_8859_007  = 0x00000040,   /*!< Greek */
    CHARSET_ISO_8859_008  = 0x00000080,   /*!< Hebrew */
    CHARSET_ISO_8859_009  = 0x00000100,   /*!< Latin-5, Turkish */
    CHARSET_ISO_8859_010  = 0x00000200,   /*!< Latin-6, Nordic */
    CHARSET_ISO_8859_011  = 0x00000400,   /*!< Thai */
    CHARSET_ISO_8859_012  = 0x00000800,
    CHARSET_ISO_8859_013  = 0x00001000,   /*!< Latin-7, Baltic */
    CHARSET_ISO_8859_014  = 0x00002000,   /*!< Latin-8, Celtic */
    CHARSET_ISO_8859_015  = 0x00004000,   /*!< Latin-9, West European, Euro */
    CHARSET_USER_DEFINE_1 = 0x80000000    /*!< User defined character set*/
} CHARACTER_SET;

/*! \brief  Structure containing character set,
*       row in which the text has to be displayed and the text to be displayed.
*/
typedef struct fp_text_info
{
    CHARACTER_SET char_set; /*!< The character set used in the text. */
    UBYTE charset_index;    /*!< only valid when charSet is CHARSET_USER_DEFINE */
    UBYTE row_index;        /*!< Index of the row which has to be updated.  */
    UBYTE offset;           /*!< Offset of the starting position in the row. */
    UBYTE text_length;      /*!< Length of the text passed.  This should be same as "num_of_units_in_row" returned in device capabilities. */
    UBYTE * p_text;         /*!< this need not be a null terminated string. */
} FP_TEXT_INFO;
/* @} */

/*! \brief  Enum containing Command to Start, stop the EIT-SC scan.
*/
typedef enum tagEitsc_scan_command
{
    EITSC_SCAN_START,
    EITSC_SCAN_STOP
}EITSC_SCAN_COMMAND;
/* @} */

/*! \brief  Enum containing the error codes of the EIT-SC scan.
*/
typedef enum tagEitscScanErrorCode
{
    EITSC_SCAN_ERR_NO_ERROR,
    EITSC_SCAN_ERR_STOPPED_BY_APP,
    EITSC_SCAN_ERR_STOPPED_BY_CORE
}EITSC_SCAN_ERROR_CODE;
/* @} */

/*! \brief  Enum containing the status codes of the EIT-SC scan.
*/
typedef enum tagEitsc_scan_status
{
    EITSC_SCAN_STATUS_STARTED,
    EITSC_SCAN_STATUS_COMPLETED,
    EITSC_SCAN_STATUS_STOPPED,
    EITSC_SCAN_STATUS_INPROGRESS
}EITSC_SCAN_STATUS;
/* @} */

/*! \brief  Payload structure containing error code, status, ts_id and nw_id of the EIT-SC scan.
*/
typedef  struct tagPlEitscScanState
{
    EITSC_SCAN_STATUS       eitsc_scan_status;
    EITSC_SCAN_ERROR_CODE   eitsc_scan_error;
    USHORT                  transport_stream_id;         /* Holds the scanning TS-ID */
    USHORT                  original_network_id;         /* Holds the scanning Network_id*/
    ULONG                   reserved;                    /* Reserved for future use */
}PL_EITSC_SCAN_STATUS;
/* @} */

/*! \brief  Enum containing the status of HOME ts monitoring.
*/
typedef enum home_ts_status
{
    HOME_TS_MONITORING_STARTED = 0,
    HOME_TS_MONITORING_STOPPED
}HOME_TS_STATUS;
/* @} */

/*! \brief  Payload structure containing home ts monitoring status
*/
typedef struct tag_pl_home_ts_monitoring_status
{
    HOME_TS_STATUS home_ts_tune_status;
}PL_HOME_TS_MONITORING_STATUS;


/*! \ brief Enums containing status  for APIPingRemoteHost  */


typedef enum  ping_status
{
    PING_STATUS_OK,               /*!< on successful PING*/
    PING_STATUS_NOT_OK            /*!< error code will specify the exact error. */
} PING_STATUS;

/*! \ brief Enums containing error code  for APIPingRemoteHost  */

typedef enum ping_error_code
{
    PING_ERROR_NONE           = 0,/*!< No error */
    PING_ERROR_TIMEOUT        = 1,/*!< Request timed-out*/
    PING_MAX_REQ_REACHED      = 2,/*!< Maximum no. of ping requests has reached */
    PING_SOCKET_ERROR         = 3,/*!< Socket error */
    PING_SOCKET_CB_ERROR      = 4,/*!< Failed to register for a socket callback */
    PING_DNS_RESOLUTION_ERROR = 5,/*!< DNS resolution Failed */
    PING_RESOURCE_UNAVAILABLE = 6,/*!< internal resource such as timer unavailable */
    PING_INTERNAL_ERROR       = 7 /*!< Failed to allocate memory */
}PING_ERROR_CODE;

/*! \brief client handle used for APIPingRemoteHost*/

typedef ULONG PING_HANDLE;

/*! \ brief callback definition for APIPingRemoteHost  */

typedef void (*PINGFNCLBK)(PING_HANDLE handle,  /*!< client handle */
                           ULONG round_trip_time,  /*!< in milli seconds */
                           PING_STATUS ping_status,  /*!< stauts of the response */
                           PING_ERROR_CODE error_code);  /*!< error code in case of error
                                                              or else set to none*/

/* @} */

/*! \brief  Payload structure containing new frequency locked for this
        TS_ID and network_id
*/
typedef struct pl_mfn_alternate_frequency_locked
{
    USHORT transport_stream_id;
    USHORT network_id;
    ULONG frequency_locked;
} PL_MFN_ALTERNATE_FREQUENCY_LOCKED;
/* @} */


/* @} */
/*! \brief  Payload structure containing new frequency locked for this
        TS_ID and network_id and delivery tag

*/
typedef struct pl_mfn_alternate_frequency_locked_ex
{
    USHORT transport_stream_id;
    USHORT network_id;
    DELIVERY_DESC delivery;
} PL_MFN_ALTERNATE_FREQUENCY_LOCKED_EX;
/* @} */

/*! \brief  Payload structure containing Transport ID and Original network ID of Home TS
*/
typedef struct pl_notify_home_ts_found
{
    USHORT transport_stream_id;
    USHORT original_network_id;
}PL_NOTIFY_HOME_TS_FOUND;
/* @} */

/*! \brief  Payload structure containing Transport ID and Original network ID of Home TS
*/
typedef struct pl_nit_acquired_on_home_ts
{
    USHORT network_id;
    USHORT number_of_new_transports;
}PL_NIT_ACQUIRED_ON_HOME_TS;
/* @} */

#define HOME_TS_PARAMS_TAG          (0x01)
#define STEP_SCAN_TABLES_TAG        (0x02)
#define STEP_SCAN_TYPE_TAG          (0x03)
#define STEP_SCAN_SERV_LIST_BUFF_TAG    (0x04)
#define STEP_SCAN_NETWORK_TYPE_TAG  (0x05)

#define INVALID_LINKAGE_TYPE        (0xFF)
#define DVBT2_PLP_ID_UNKNOWN        (0x8000) /*Invalid Plp_id*/
#define DVBT2_SYSTEM_ID_INVALID     (0xFFFF) /*Invalid T2_SYSTEM_ID*/

/*! \brief   This data type is used to specify the configuration needed to search for Home TS during stepscan. */

typedef struct hts_params
{
    TABLE_TYPE home_ts_search_table;
    USHORT bat_nit_id;
    UBYTE linkage_type;
    ULONG reserved;
}HOME_TS_PARAMS;

typedef struct serv_list_buff_info
{
    TAG   buff_ptr;
    ULONG buff_size;
} SERV_LIST_BUFFER_INFO;

/*! \brief   This data type is used to specify the type of DVB step scan. */
typedef enum config_step_scan_type
{
    CONFIG_SCAN_TYPE_NONE,
    CONFIG_SCAN_TYPE_DVB_S,
    CONFIG_SCAN_TYPE_DVB_C,
    CONFIG_SCAN_TYPE_DVB_C2,
    CONFIG_SCAN_TYPE_DVB_T,
    CONFIG_SCAN_TYPE_DVB_T2,
    CONFIG_SCAN_TYPE_ISDB_Tb,
    CONFIG_SCAN_TYPE_MAX
}CONFIG_SCAN_TYPE;

/*! \brief   This data type is used to specify the type step scan. */
typedef enum progress_event_type
{
    PROGRESS_TYPE_NONE,   /*DVB-T2 MFN/FTA/ DVB-T/DVB-C/DVB-S  scan*/
    PROGRESS_TYPE_LEVEL1, /*DVB-T2 Level1 scan*/
    PROGRESS_TYPE_PLP     /*DVB-T2 Level2/PLP scan*/
}SCAN_PROGRESS_EVENT_TYPE;

/*! \brief   This data type is used to specify the configuration needed to do a network search or step scan. */

typedef struct network_search_config
{
    UBYTE tag;
    BOOLEAN is_signal_monitor_req;  /*If App sets this value then core starts timer after lock event to get the stable signal strength and quality*/
    union CONFIG_TYPE_
    {
        HOME_TS_PARAMS home_ts_params;
        ULONG step_scan_tables;
        CONFIG_SCAN_TYPE config_scan_type;
        SERV_LIST_BUFFER_INFO *serv_list_buff_info;
        BOOLEAN is_home_nw_scan;
    }type;
}NETWORK_SEARCH_CONFIG;

/*!\brief  mask for list of tables to be scheduled during step scan*/
#define STEP_SCAN_SELECT_TABLE_NONE  (0X00)
#define STEP_SCAN_SELECT_TABLE_BAT   (0X01)
#define STEP_SCAN_SELECT_TABLE_NIT   (0X02)
#define STEP_SCAN_SELECT_TABLE_SDTA  (0X04)
#define STEP_SCAN_SELECT_TABLE_TVCT  (0x08)
#define STEP_SCAN_SELECT_TABLE_PAT   (0x10)

/*! \brief   This structure is used in APISelectAndStoreOverrideLanguage(). */
typedef struct _SERVICE_OVERRIDE_LANGAUGE_PREFERENCE_
{
    SERVICE_REF service_ref;
    ISO639      override_lang;
} SERVICE_OVERRIDE_LANGAUGE_PREFERENCE;

/************************************************************
*                   3D  TV  SUPPORT                         *
*************************************************************/
/*! \ brief This Enum defines the video format supported  */
typedef enum hdmi_video_format
{
    HDMI_BASIC_VIDEO_FORMAT         = 0X00,
    HDMI_EXTENDED_VIDEO_FORMAT      = 0X01,
    HDMI_3D_VIDEO_FORMAT            = 0X02
}HDMI_VIDEO_FORMAT;

/*! \ brief This Enum defines the transmission format of 3D video data */
typedef enum hdmi_3d_structure
{
    HDMI_3D_STRUCTURE_NONE                      = 0X00,
    HDMI_3D_STRUCTURE_FRAME_PACKING             = 0X01,
    HDMI_3D_STRUCTURE_FIELD_ALTERNATIVE         = 0X02,
    HDMI_3D_STRUCTURE_LINE_ALTERNATIVE          = 0X04,
    HDMI_3D_STRUCTURE_SIDE_BY_SIDE_FULL         = 0X08,
    HDMI_3D_STRUCTURE_L_DEPTH                   = 0X10,
    HDMI_3D_STRUCTURE_L_DEPTH_GFX_GFX_DEPTH     = 0X20,
    HDMI_3D_STRUCTURE_TOP_AND_BOTTOM            = 0X40,
    HDMI_3D_STRUCTURE_SIDE_BY_SIDE_HALF         = 0X80
}HDMI_3D_STRUCTURE;

/*! \ brief This Enum defines the extended data */
typedef enum hdmi_3d_ext_data
{
    HDMI_3D_EXT_DATA_NONE               = 0X00,
    HDMI_3D_EXT_HORIZ_SUB_SAMPLE_00     = 0X01,
    HDMI_3D_EXT_HORIZ_SUB_SAMPLE_01     = 0X02,
    HDMI_3D_EXT_HORIZ_SUB_SAMPLE_10     = 0X04,
    HDMI_3D_EXT_HORIZ_SUB_SAMPLE_11     = 0X08,
    HDMI_3D_EXT_QUINCUNX_ODD_L_ODD_R    = 0X10,
    HDMI_3D_EXT_QUINCUNX_ODD_L_EVEN_R   = 0X20,
    HDMI_3D_EXT_QUINCUNX_EVEN_L_ODD_R   = 0X40,
    HDMI_3D_EXT_QUINCUNX_EVEN_L_EVEN_R  = 0X80
}HDMI_3D_EXT_DATA;

/*! \brief   This Enum defines extended  resolution support info. */
typedef enum hdmi_vic
{
    HDMI_VIC_NONE               = 0X00,
    HDMI_VIC_4kx2k_30Hz         = 0X01,
    HDMI_VIC_4kx2k_25Hz         = 0X02,
    HDMI_VIC_4kx2k_24Hz         = 0X04,
    HDMI_VIC_4kx2k_24Hz_SMPTE   = 0X08
}HDMI_VIC;

/*! \brief   This structure is used to handle 3D capabilities of HDMI. */
typedef struct hdmi_3d_vsi_caps
{
    ULONG  hdmi_3D_structure;
    ULONG  hdmi_3D_ext_data;
    ULONG  hdmi_vic;
}HDMI_3D_VSI_CAPS;

/*! \brief   This structure provides the configuration parameter for 3D
support. */
typedef struct hdmi_extended_config
{
    HDMI_VIDEO_FORMAT   hdmi_video_format;   /* Enable/Disable 3D signalling
                                                on HDMI output*/
    HDMI_3D_STRUCTURE   hdmi_3D_structure;   /* 3D structure indicating the
                                                video format */
    HDMI_3D_EXT_DATA    hdmi_3D_ext_data;    /* 3D Extended data field */
    HDMI_VIC            hdmi_vic;            /* VIC field for extended
                                                resolution format */
}HDMI_EXTENDED_CONFIG;

/*! \brief   This structure provides the vendor name & brief description of
STB. */
typedef struct hdmi_spd
{
    UBYTE vendor_name[8];
    UBYTE product_description[16];
    UBYTE source;
}HDMI_SPD;

/**********************************************************************/

/*! \brief   This structure provides the payload parameter for Watermarking
support. Total 40 bits of data can be passed in the description. */
typedef struct watermarking_data
{
    UBYTE high;         /* Carrying most significant 8bits (32-39) */
    ULONG  low ;        /* Carrying least significant 32 bits (0-31) */
} WATERMARKING_DATA;


/*! \ brief Enum containing query type for catchup/restart tv */
typedef enum restart_catchup_property
{
    RESTART_SERVICE_AVAILABILITY,    /*!< Restart availability for service */
    RESTART_EVENT_AVAILABILITY,      /*!< Restart availability for event */
    CATCHUP_AVAILABILITY,            /*!< Catch up tv availability */
    RESTART_SERVICE_URL,             /*!< Request for service url */
    RESTART_EVENT_URL                /*!< Request for event url */
} RESTART_CATCHUP_PROPERTY;

/*! \brief This structure is used in APIGetRestartCatchupCapabilities */
typedef struct restart_service_propery
{
    BOOLEAN supported;
    ULONG url_length;                /*!< if url_length is zero, then the same service url should be used */
    ULONG window_depth;              /*!< window depth in seconds */
}RESTART_SERVICE_PROPERTY;

/*! \brief This structure is used in APIGetRestartCatchupCapabilities */
typedef struct restart_event_property
{
    BOOLEAN supported;
    ULONG url_length;               /*!< if url_length is zero, then the same service url should be used */
}RESTART_EVENT_PROPERTY;

typedef enum _CORE_ABR_ASSET_TYPE
{
    CORE_ABR_ASSET_TYPE_INVALID = -1,
    CORE_ABR_ASSET_TYPE_LIVE = 0,
    CORE_ABR_ASSET_TYPE_VOD,
    CORE_ABR_ASSET_TYPE_GROWING_VOD,
    CORE_ABR_ASSET_TYPE_LAST,
} CORE_ABR_ASSET_TYPE;

typedef struct _CORE_ABR_SEGMENT_RANGE
{
    ULONG start;      ///< Start index of the segment range. >
    ULONG end;        ///< End index of the segment range. >
    BOOLEAN valid;    ///< Will be false if structure is not intended segment range for a stream. >
} CORE_ABR_SEGMENT_RANGE;

/*! \brief This Structure is for showing the IP information on the Diagnostic screen*/
typedef struct _CORE_ABR_DIAGNOSTIC_INFO_
{
    ULONG  buffer_level_in_bytes;          /*!< Buffer level in bytes*/
    ULONG  buffer_duration_in_milli;       /*!< Buffer duration in milli secs*/
    ULONG  observed_bitrate;               /*!< Current bitrate */
    ULONG  downloaded_chunk_no;            /*!< downloaded chunk number */
    ULONG  decoded_chunk_no;               /*!< decoded chunk number*/
    ULONG  downloaded_chunk_size;          /*!< downloaded chunk size */
    ULONG  decoded_chunk_size;             /*!< decoded chunk size*/
    ULONG  downloaded_chunk_bitrate;       /*!< downloaded chunk bitrate*/
    ULONG  decoded_chunk_bitrate;          /*!< decoded chunk bitrate*/
    ULONG  sub_chunnel_list_kbps[CORE_MAX_ABR_SUB_CHANNELS];    /*!< sub channel list kbps */
    ULONG  actual_sub_channels_num;        /*!< actual size of the array above */
    CORE_ABR_ASSET_TYPE  abr_asset_type;   /*!< Asset type Live or VOD */
    CORE_ABR_SEGMENT_RANGE segment_ranges[CORE_MAX_ABR_STREAM_TYPE];   /*!< V/A/S stream start and end segment number available in downloaded manifest */
    ULONG  download_elapsed_time[CORE_MAX_ABR_STREAM_TYPE];            /*!< Time taken in Video/Audio/Subtitle segment download */
    ULONG  playlist_elapsed_time;    /*!< Time taken in Playlist file download */
    ULONG  playlist_publish_time;    /*!< publishTime attribute from MPD file */
} CORE_ABR_DIAGNOSTIC_INFO;

/*! \brief  Payload structure search mode
*/
typedef struct pl_network_search_mode_progress
{
    SCAN_PROGRESS_EVENT_TYPE progress_type;
}PL_NETWORK_SEARCH_MODE_PROGRESS;

/*! \brief This union contains the unique identifiers of an remote action */
typedef union
{
    CONTEXT_ID   context_id;
}REMOTE_ACTION_IDENTIFIER;

/*! \ brief Enum containing Gateway Client Status*/
typedef enum _GATEWAY_CLIENT_STATUS
{
    GATEWAY_CLIENT_STATUS_NONE,                                 /*!< Gateway Client Status None*/
    GATEWAY_CLIENT_STATUS_DRM_ACTIVATION_IN_PROGRESS,           /*!< Gateway Client Status DRM activation in-progress*/
    GATEWAY_CLIENT_STATUS_SAC4_IN_PROGRESS,                     /*!< Gateway Client Status SAC4 in-progress*/
} GATEWAY_CLIENT_STATUS;

/*! \ brief Enum containing Gateway Status*/
typedef enum _GATEWAY_STATUS
{
    GATEWAY_STATUS_NONE,           /*!< Gateway Status None*/
    GATEWAY_STATUS_NOT_AVAILABLE,  /*!< Gateway Status Not Available*/
    GATEWAY_STATUS_AVAILABLE,      /*!< Gateway Status Available*/
} GATEWAY_STATUS;

/*! \ brief Enum containing Gateway Reason.*/
typedef enum _GATEWAY_REASON
{
    GATEWAY_REASON_NONE,                   /*!< Gateway Reason None*/
    GATEWAY_REASON_SERVICE_LIST_TIME_OUT,  /*!< Gateway Reason Service List Timeout*/
    GATEWAY_REASON_GRACEFUL_DISCONNECT,  /*!< Gateway Reason graceful disconnect by sending byebye message */
} GATEWAY_REASON;


/*! \brief This structure is used for Gateway Update Infomration */
typedef struct _GATEWAY_STATUS_INFO
{
    GATEWAY_STATUS status;         /*!< Gateway Status.*/
    GATEWAY_REASON reason;        /*!< Gateway Reason.Client shall query reason if status is Not Available*/
}GATEWAY_STATUS_INFO;

/*! \brief  typedef for event Callback Function pointer for content streaming
 *          and content transfer */
typedef STATUS (*FP_CORE_NOTIFICATION_HANDLER_CB) (ULONG event, void *payload);

/*! \brief  typedef for event Callback Function pointer for Gateway status.*/
typedef STATUS (*FP_GATEWAY_STATUS_HANDLER_CB) (const UBYTE* device_udn, GATEWAY_STATUS_INFO *info);


/* @} */

/*! \ brief Enum containing data service action type */
typedef enum
{
    DATA_SERVICE_ACTION_TYPE_ENABLE = 0,
    DATA_SERVICE_ACTION_TYPE_DISABLE
}DATA_SERVICE_ACTION_TYPE;
/* @} */

/*! \ brief Enum containing data service param type */
typedef enum
{
    DATA_SERVICE_PARAM_TYPE_SERVICE_TYPE = 0
}DATA_SERVICE_PARAM_TYPE;
/* @} */

/*! \brief This structure contains data service parameters */
typedef union tag_data_service_param
{
    UBYTE       *service_type;
}DATA_SERVICE_PARAM;
/* @} */

/*! \brief This structure contains data service action parameters */
typedef struct tag_data_service_action_param
{
    DATA_SERVICE_PARAM_TYPE     ds_param_type;
    DATA_SERVICE_PARAM          ds_param;
}DATA_SERVICE_ACTION_PARAM;
/* @} */

#ifdef FEATURE_GENIE_SUPPORT
/*! \brief This structure contains data service action parameters */
typedef struct tag_xconn_details
{
    XCONNECTION         xconn;
    XCONNTYPE           xconn_type;
    ULONG               prod_dev_no;
    FRONTEND_TYPE       prod_frontend_type;
    ULONG               demux_dev_no;
    ULONG               cons_dev_no;
}XCONN_DETAILS;
/* @} */
#endif /* FEATURE_GENIE_SUPPORT */

/*! \brief This enum contains CDI device operation parameters */
typedef enum
{
    HDW_CTRL_ACTION_INVALID,
    HDW_CTRL_ACTION_CLOSE_MEDIA_DEVICES,
    HDW_CTRL_ACTION_OPEN_MEDIA_DEVICES,
    HDW_CTRL_ACTION_CLOSE_BLENDER_DEVICES,
    HDW_CTRL_ACTION_OPEN_BLENDER_DEVICES,
    HDW_CTRL_ACTION_MAX
}HDW_CTRL_ACTION;

/**************
 *  Protos    *
 **************/
/************************************************************************
* API SVM FUNCTION PROTOTYPES
************************************************************************/
/*! \ingroup apisvm_functions
 * @{
 */
/*****************************************************************************
*
* Function Name : APIEnableTimeCodeEvent
******************************************************************************/
/*!

* \brief       This API is called to Enable/Disable video frame timecode events
*
* \param[in]   bEnable  flag that indicates whether to enable video frame timecode
*                       events. This should be set to TRUE to enable time code
*                       events or FALSE otherwise.
* \return      STATUS   ILLEGAL PARAMETER if wrong parameter is passed.
*                       OK if successful in enabling/disabling event
*                       ERROR otherwise
*
* \todo        f_frameTimeCodeEvCount
*
*
*****************************************************************************/
STATUS APIEnableTimeCodeEvent(BOOLEAN bEnable);

/*****************************************************************************
*
* Function Name : APIGetTimeCode
******************************************************************************/
/*!

* \brief        Called by Application to read the latest timecode value.
*               Returns the latest video frame time code to Application.
*
* \param[out]   *timecode                         Latest time code.
* \return       STATUS                                OK
*               ERROR if no new events are received from HDI.
*               EVENT_NOT_ENABLED if frame time code event is not enabled.
*
* \todo         f_frameTickEvCount
*
*
*****************************************************************************/
STATUS APIGetTimeCode(ULONG *timecode);

/*********************************************************************
 * Function: APICurrentServiceStatus

 ******************************************************************************/
 /*!
 *
 * \brief        Obtain the current service and the status of the service
 *               To be used only with valid xconnection number.
 *               This section lists the functions used to enquire about the status of the current
 *               service on a specified xconnection.
 *
 * \param[out]   *service        Pointer to the service reference (service, transport
 *                               stream and original network identifications) of the service.
 * \param[out]   status          Pointer to the status of the service.
 *\ param[in]    xconnection     The xconnection for which the service information is required.
 *
 * \return       STATUS          OK on successful
 *                               ERROR otherwise
 *
 *********************************************************************/
STATUS APICurrentServiceStatus(SERVICE_REF *service, SERVICE_STATUS *status,
                               XCONNECTION xconnection);

/*******************************************************************************
 *
 *  Function Name : APIGetTunerStatus

 ******************************************************************************/
 /*!
 *  \brief             This API is used to retrieve the Tuner status.
 *
 * \param[in]          tuner_no          tuner number
 * \param[out]         tuner_status      Tuner status can be  TUNER_NOT_USED,TUNER_LOCKED,
 *                                       DVB_S_FRONT_END
 *\return              STATUS            OK
 *                                       ERROR
 *                                       ILLEGAL_PARAMETER if tuner
 *                                       number is invalid
 *
 *********************************************************************/

STATUS APIGetTunerStatus(DEVICE_NO tuner_no, TUNER_STATUS *tuner_status);

/*******************************************************************************
 *
 *  Function Name : APIGetRfSignalStrengthCapability

 ******************************************************************************/
 /*!
 *  \brief       This API is used by the application to get the tuner RF
 *               capabilities. The maximum & minimum signal strength in DB that
 *               a tuner will be able to detect.
 *
 * \param[in]    frontend_type: The frontend type given by the application.
 *                              IP_FRONTEND is not supported
 * \param[in]    tuner_no: Tuner Device ID
 * \param[out]   *rf_strength_cap: Tuner RF capabilities filled in the structure
 *                                 allocated by Application
 *
 * \return       STATUS
 *                   OK - Successful call.
 *                   NOT_OK - Not successful.
 *
 *********************************************************************/
STATUS APIGetRfSignalStrengthCapability(FRONTEND_TYPE frontend_type,
                DEVICE_NO tuner_no, RF_STRENGTH_CAPABILITY *rf_strength_cap);

/*******************************************************************************
 *
 *  Function Name : APIGetTunerSignalQuality

 ******************************************************************************/
 /*!
 *  \brief       This API is used by the application to get the tuner
 *               normalised signal level, signal margin in 1/10 dBs,
 *               number of errors, and number of bits checked
 *
 * \param[in]    frontend_type: The frontend type given by the application.
 *                              IP_FRONTEND is not supported
 * \param[in]    tuner_no: Tuner Device ID
 * \param[out]   *signal_quality: Tuner signal quality parameters filled
 *                                     in the structure allocated by Application
 *
 * \return       STATUS
 *                   OK - Successful call.
 *                   NOT_OK - Not successful.
 *
 *********************************************************************/
    STATUS APIGetTunerSignalQuality(FRONTEND_TYPE frontend_type, DEVICE_NO tuner_no,
                                   SIGNAL_QUALITY_XT *signal_quality);

/*******************************************************************************
 *
 *  Function Name : APIGetTunerStatusEx

 ******************************************************************************/
 /*!
 *  \brief       This API is used to get status of the given tuner,
 *               takes tuner number and
 *               type as input..
 *
 * \param[in]    tuner_no           tuner number
 * \param[in]    FRONTEND_TYPE      fro_type
 * \param[out]   tuner_status       Tuner status can be  TUNER_NOT_USED,
 *                                  TUNER_LOCKED,
 * \return       STATUS             OK
 *                                  ERROR
 *                                  ILLEGAL_PARAMETER if tuner
 *                                  number is invalid
 *
 *********************************************************************/
STATUS APIGetTunerStatusEx(FRONTEND_TYPE fro_type, DEVICE_NO tuner_no, TUNER_STATUS *tuner_status);


/*********************************************************************
 * Function: APICurrentComponentStatus

 ******************************************************************************/
 /*!
 *
 * \brief         To be used only with valid xconnection number.
 *                Obtain the current status of one of the components of the current service.
 *                This function retrieves the status of one of the components of the current
 *                service on a specified xconnection.
 *
 * \param[out]     *service             Pointer to the service reference (service,
 *                                      transport stream and original network
 *                                      identifications) of the service.
 * \param[in]      component_type       Component type.
 * \param[out]     *component_status    Pointer to the status of the specified component.
 * \param[in]      xconnection          The xconnection for which the service
*
 * \return         STATUS               OK
 *                                      ERROR
 *********************************************************************/
STATUS APICurrentComponentStatus(SERVICE_REF *service, COMPONENT_TYPE component_type,
               COMPONENT_STATUS *component_status, XCONNECTION xconnection);

/*********************************************************************
 * Function: APISelectComponent

 ******************************************************************************/
 /*!
 *
 * \brief          To be used only with valid xconnection number.
 *                 Select a service component. Replace currently running component with
 *                 specified component. This function replaces a component in the current
 *                 service on a specified  xconnection with a component from a different service
 *                 on the same xconnection.
 *
  * \param[in]     *service_ref     Pointer to the service reference (service,
 *                                  transport stream and original network identifi
 *                                  cations) of the service containing the new component.
 * \param[in]      component_tag    Component tag of the component in the specified
 *                                  service to replace the current running component with.
 * \param[in]      xconnection      The xconnection on which the current
 *                                  service is running.
 *
 * \return         OK
 *                 COMPONENT_UNAVAILABLE
 *                 SERVICE_FAILURE
 *********************************************************************/
STATUS APISelectComponent(const SERVICE_REF *service_ref, UBYTE component_tag,
                          XCONNECTION xconnection);

/*********************************************************************
 * Function: APISetAudioPreferenceLanguage

 ******************************************************************************/
 /*!
 *
 * \brief         API shell function which posts an event into the SVM queue
 *                for selection of the first audio language.This function sets the audio language
 *                for a specified preference level.
 *
 ]*
 * \param[in]     preference    Preference level to be set.
 * \param[in]     *lang         Pointer to the ISO 639 audio language code.
  * \return       OK
 *                ERROR
 *********************************************************************/
STATUS APISetAudioPreferenceLanguage(LANG_PREF preference,ISO639 *lang);

/*********************************************************************
 * Function: APIEnquireAudioPreferenceLanguage

 ******************************************************************************/
 /*!
 *
 * \brief          Obtain particular preference language for audio.
 *                 Returns Language and indication of retrieval success.
  *                This function enquires about the audio language for a specified preferencelevel.
 *
  * \param[in]     preference   Preference level to enquire about.
 * \param[out]     *lang        Pointer to the ISO 639 audio language code.
 * \return         OK
 *                 ERROR
 *********************************************************************/
STATUS APIEnquireAudioPreferenceLanguage(LANG_PREF preference,ISO639 *lang);

/*********************************************************************
 * Function: APIEnquireCurrentAudioLanguage

 ******************************************************************************/
 /*!
 *
 * \brief            To be used only with valid xconnection number.
 *                   Get the current audio language,This function enquires about the audio
*                    language being used by the current service on a specified xconnection,
*                    and its preference level.
 *
 * \param[out]       *preference  Pointer to the preference level.
 * \param[out]       *lang        Pointer to the ISO 639 audio language code.
 * \param[in]        xconnection  The xconnection for which the service
 *                                audio language information is required.
 *
 * \return           OK,   AUDIO_NOT_IN_USE
 *                   ERROR
 *  \todo            lang
 *********************************************************************/
STATUS APIEnquireCurrentAudioLanguage(LANG_PREF *preference,ISO639 *lang,
                                      XCONNECTION xconnection);

/*********************************************************************
 * Function: APIEnquireCurrentAudioType

 ******************************************************************************/
 /*!
 *
 * \brief                      To be used only with valid xconnection number.
 *                              Get the current audio type,This function enquires about the audio
*                               type being used by the current service on a specified xconnection
*
 *
 * \param[out]             *audio_type                             Pointer to the audio stream type.
 * \param[in]              xconnection                     The xconnection for which the service
 *                                                                   audio type information is required.
 *
 * \return                   OK,   AUDIO_NOT_IN_USE
 *                              ERROR
 *********************************************************************/
 STATUS APIEnquireCurrentAudioType(USHORT *audio_type, XCONNECTION xconnection);

/*********************************************************************
 * Function: APIDisplaySubtitles

 ******************************************************************************/
 /*!
 *
 * \brief                    Enable/Disable subtitles in given xconnection and
 *                              store the value in NVRAM to be used later with other xconnections.
 *                              If XCONNECTION_INVALID is given, the value is only stored in
 *                              NVRAM.This section describes the API functions relating to the display of
 *                              subtitles and selection of the subtitle language.
  *
 * \param[in]            subtitles_on               TRUE to switch display of subtitles on, FALSE to switch
 *                                    display of subtitles off.
 *                             xconnection                The xconnection for which subtitles
 *                                                         are to be switched on or off, or XCONNECTION_INVALID
 *                                                         to set the subtitles on or off for future xconnections only.
 *
 * \return                  OK
 *                             ERROR
 *********************************************************************/
STATUS APIDisplaySubtitles(BOOLEAN subtitles_on, XCONNECTION xconnection);

/*********************************************************************
 * Function: APISuspendSubtitles

 ******************************************************************************/
 /*!
 *
 * \brief                    This function used to suspend subtitle, without updating NVRAM.
 *
 * \param[in]            NA
 *
 * \return                  OK
 *********************************************************************/
STATUS APISuspendSubtitles(void);

/*********************************************************************
 * Function: APIResumeSubtitles

 ******************************************************************************/
 /*!
 *
 * \brief                    This function used to resume subtitle, without updating NVRAM.
 *
 * \param[in]            NA
 *
 * \return                  OK
 *********************************************************************/
STATUS APIResumeSubtitles(void);

/*********************************************************************
 * Function: APISetSubtitlePref

 ******************************************************************************/
 /*!
 *
 * \brief                     function used to set subtitle pref
 *                              [use PREF_NONE for disabling subtitle]
 *                              [use PREF_SUB  for enabling subtitle]
 *                              [use PREF_CC   for enabling CC]
 *                              [use PREF_BOTH for enabling subtitle and CC]
  *
 * \param[in]            sub_user_pref               Subtitle User preference setting
 *                             xconnection                The xconnection for which subtitles/closedcaptions
 *                                                         are to be switched on or off, or XCONNECTION_INVALID
 *                                                         to set the subtitles/cc  on or off for future xconnections only.
 *
 * \return                  OK
 *                             ERROR
 *********************************************************************/
STATUS APISetSubtitlePref(SUBTITLE_USER_PREF sub_user_pref, XCONNECTION xconnection);

/*******************************************************************************
 *
 *  Function Name : APIDisplayTeletext

 ******************************************************************************/
 /*!
 *  \brief                      function used to start and stop teletext
 *                               [use TRUE and FALSE for teletext_on]
 * \param[in]              teletext_on                           denotes if the Teletext Magazine Player is to
 ]*                                                 be switched on or off.
 *                                                                          TRUE to enable teletext, FALSE to disable
 *  \param[in]              osd_tag                                 denotes the OSD area tag in which the
 *                                                                          Teletext image is to be displayed.(For
 ]*                                           enabling teletext this parameter needs to be valid.
 *                                                                          For disabling it may be set to NULL)
 *  \param[in]             xconnection                          denotes the xconnection to which the
 *                                            Teletext is to be switched on/off.
 *  \return                  STATUS                                OK - function executed successfully
 *                                                                        COMPONENT_UNAVAILABLE - If the current
 *                                        service does not have the Teletext component
 *                                                                       ERROR - If the function does not successfully
 *                                            switch the display of Teletext on or off
 *
 ******************************************************************************/
STATUS APIDisplayTeletext(BOOLEAN teletext_on, TAG osd_tag, XCONNECTION xconnection);

/*******************************************************************************
 *
 *  Function Name : APISetTeletextTransparencyLevel

 ******************************************************************************/
 /*!
 *  \brief                     This function changes the level of transparency dynamically for the
 *                     Teletext Image on OSD.
 *
 * \param[in]              transparency_level       the level of transparency.
 *                                         Valid range from 0x00 to 0xFF (where 0x00 - fully transparent,
 *                            0xFF - Opaque)
 *
 *  \return                   STATUS                                OK - function executed successfully
 *                                                                  ERROR - the function is not executed successfully
 *
 ******************************************************************************/
STATUS APISetTeletextTransparencyLevel(UBYTE transparency_level);

/*******************************************************************************
 *
 *  Function Name : APISendTeletextKey

 ******************************************************************************/
 /*!
 * \brief                        It sends the keys to the Magazine Player whenever it receives the keys
 *                                        which are needed for the Player
 *
 *  \param[in]               key_to_send                        App key event which is to be passed to the
 *                                            teletext module
 *  \return                    STATUS                                OK - function executed successfully
 *                                                                          ERROR - the function is not executed
 *                                             successfully
 *
 ******************************************************************************/
STATUS APISendTeletextKey(ULONG key_to_send);

/*********************************************************************
 * Function: APIEnquireCurrentSubtitleLanguage
 *
 ******************************************************************************/
 /*!
 *
 *\brief                      This function enquires about the current subtitle language being used by
 *                                the current service on a specified xconnection, and its preference level.
 *
  * \param[out]                   *preference                     Pointer to the preference level.
 * \param[out]                   *lang                         Pointer to the ISO 639 subtitle language code.
 * \param[in]                   xconnection                       The xconnection for which the service
 * \return                         OK
  *                                  ERROR,  SUBTITLES_NOT_IN_USE
 *                                                                          subtitle language information is required.
 *********************************************************************/
STATUS APIEnquireCurrentSubtitleLanguage(LANG_PREF *preference,
                                         ISO639 *lang, XCONNECTION xconnection);

/*********************************************************************
 * Function: APIGetCurrentSubtitleInfo
 *
 ******************************************************************************/
 /*!
 *
 *\brief                      This function gets the currently displaying subtitle type[HOH, Normal],
 *                              language [ISO language] and
 *                              standard [DVB Subtitle,TXT Subtitle SCTE 27, CC 608, CC 708].
 *
 * \param[out]                   *preference               Pointer to the preference level.
 * \param[out]                   *lang                        Pointer to the ISO 639 subtitle language code.
 * \param[out]                   *subtitle_info             Pointer to subtitle_info
 * \param[in]                   xconnection                       The xconnection for which the service
 * \return                         OK
  *                                  ERROR, ILLEGAL_PARAMETER
 *********************************************************************/
STATUS APIGetCurrentSubtitleInfo( LANG_PREF *preference,
                                    ISO639 *lang,
                                    SUBTITLE_INFO * subtitle_info,
                                    XCONNECTION xconnection
                                    );

/*********************************************************************
 * Function: APISetSubtitlePreferenceLanguage

 ******************************************************************************/
 /*!
 *
 * \brief                       API shell function which posts an event into the SVM queue
 *                                  for selection of a particular subtitles language.This function sets the
 *                    subtitle language for a specified preference level.
 *
  * \param[in]               preference                   Preference level.
 * \param[in]               *lang                         Pointer to the ISO 639 subtitle language code.
 * \return                   OK
 *                              ERROR
 *********************************************************************/
STATUS APISetSubtitlePreferenceLanguage(LANG_PREF preference,ISO639 *lang);

/*********************************************************************
 * Function: APISetSubtitlePreferenceLanguageEx

 ******************************************************************************/
 /*!
 *
 * \brief                       API shell function which posts an event into the SVM queue
 *                                  for selection of a particular subtitles language.This function sets the
 *                    subtitle language for a specified preference level.
 *
  * \param[in]               preference                   Preference level.
 * \param[in]               *lang                         Pointer to the ISO 639 subtitle language code.
 * \param[in]               xconnection                       The xconnection for which the service
 * \param[out]             *subtitle_info             Pointer to subtitle_info
 * \return                   OK
 *                              ERROR
 *********************************************************************/
STATUS APISetSubtitlePreferenceLanguageEx( LANG_PREF preference,
                                           ISO639 * lang,
                                           XCONNECTION xconnection,
                                           SUBTITLE_INFO * subtitle_info
                                         );

/*********************************************************************
 * Function: APISetSubtitleTypePreference
 ******************************************************************************/
 /*!
 *
 * \brief     API shell function which posts an event into the SVM queue
 *            for selection of a particular subtitle type preference .
 *
  * \param[in]  preference  Preference level.
 * \return      OK
 *              ERROR
 *********************************************************************/
STATUS APISetSubtitleTypePreference(SUBTITLE_TYPE_PREF subtitle_type);

/*********************************************************************
 * Function: APIEnquireSubtitlePreferenceLanguage

 ******************************************************************************/
 /*!
 *
 * \brief                        Obtain a particular preference language for subtitles.This function
 *                         enquires about the subtitle language associated with a specified
 *                                  preference level.
 *
  * \param[in]               preference                  Preference level.
 * \param[out]                *lang                       Pointer to the ISO 639 subtitle language code.
 * \return                     OK
 *                                ERROR
 *********************************************************************/
STATUS APIEnquireSubtitlePreferenceLanguage(LANG_PREF preference,ISO639 *lang);

/*********************************************************************
 * Function: APIEnquireVideoParameters

 ******************************************************************************/
 /*!
 *
 * \brief                    To be used only with a valid xconnection number.Function enquires about
 *                                 the current video configuration for a specified xconnection
 *
  * \param[out]               *vc                                     Pointer to the current video configuration
 *  \param[in]                 xconnection                         The xconnection for which the video
 *                                                                          configuration is required.
 * \return                     OK
 *                                ERROR
 *********************************************************************/
STATUS APIEnquireVideoParameters(VIDEO_CONFIG *vc, XCONNECTION xconnection);

/*********************************************************************
 * Function: APISetLineStandard

 ******************************************************************************/
 /*!
 *
 * \brief                       This function specifies which line standards are allowed.
 *
  * \param[in]                allow_625          Specifies whether or not 625 line standards are allowed.
 *  \param[in]                allow_525          Specifies whether or not 525 line standards are allowed.
 *  \return                     OK
 *                                ILLEGAL_PARAMETER,  ILLEGAL_FEATURE,  NVRAM_FAILURE
 *********************************************************************/
STATUS APISetLineStandard(BOOLEAN allow_625, BOOLEAN allow_525);

/*********************************************************************
 * Function: APIGetLineStandard

 ******************************************************************************/
 /*!
 *
 * \brief                       This function enquires about which line standard(s) are currently allowed
 *
 * \param[out]                allow_625                  Pointer to the allowed status of625 line standards.
 * \param[out]                allow_525                  Pointer to the allowed status of525 line standards.
 *
  * \return                     OK
 *
 *********************************************************************/
STATUS APIGetLineStandard(BOOLEAN *allowed_625, BOOLEAN *allowed_525);

/*********************************************************************
 * Function: APISetDefLineStandard

 ******************************************************************************/
 /*!
 *
 * \brief                       This function sets the default line standard.
 *
  * \param[in]                 def_standard                           Default line standard.
  * \return                     OK
 *                                NVRAM_FAILURE
 *********************************************************************/
STATUS APISetDefLineStandard(DEF_LINE_STD def_standard);

/*********************************************************************
 * Function: APIGetDefLineStandard

 ******************************************************************************/
 /*!
 *
 * \brief                       This function enquires about the current default line standard.
 *
  * \param[out]                 *def_standard                        Pointer to the current default line
 *                                                                                   standard.
 * \return                     OK
 *********************************************************************/
STATUS APIGetDefLineStandard(DEF_LINE_STD *def_standard);

/*********************************************************************
 * Function: APIEnableComponent

 ******************************************************************************/
 /*!
 *
 * \brief                        To be used only with a valid xconnection number.This function disables
 *                                  or enables the decoding of a single component in thecurrent service
 *                        on a specified xconnection.
 *
  * \param[in]                 component                     Type of component to be disabled orenabled.
 * \param[in]                 enable                              TRUE to enable decoding of the component,
 *                                             FALSE to disable decoding.
 * \param[in]                 xconnection                             The xconnection for which the service
 *                                            component is to be disabled or enabled
 *
 * \return                       OK
 *********************************************************************/
STATUS APIEnableComponent(COMPONENT_TYPE component, BOOLEAN enable, XCONNECTION xconnection);

/*********************************************************************
 * Function: APIStartVideoDecoding

 ******************************************************************************/
 /*!
 *
 * \brief                To be used only with a valid xconnection number.Activate video ES decoding.
 *                             This function starts the decoding process for the video and audio streams
*                    on a specified xconnection
 *
 * \param[in]                 xconnection                         The xconnection for which the decoding
 *                                                process is to be started.
 * \return                     OK
 *
 *********************************************************************/
STATUS APIStartVideoDecoding(XCONNECTION xconnection);

/*********************************************************************
 * Function: APIStopVideoDecoding

 ******************************************************************************/
 /*!
 *
 * \brief               To be used only with a valid xconnection number. Activate video ES decoding.
 *                                  This function stops the decoding process for the video and audio
 *            streams on a specified xconnection, and specifies the video stop mode to be used.
 *
  * \param[in]                  mode                                      Video stop mode to be used.
 * \param[in]                  xconnection                             The xconnection for which the
 *                                            decoding process is to be stopped.
 * \return                        OK
  *
 *********************************************************************/
STATUS APIStopVideoDecoding(VIDEO_STOP_MODES mode, XCONNECTION xconnection);

/*********************************************************************
 * Function: APISetDefaultFreezeFrameMode

 ******************************************************************************/
 /*!
 *
 *  \brief                          Updates stop mode used when not decoding video ES.This function
 *                    sets the default video stop mode to be used when video decoding
 *                                    stops without a request from the Application (for example, when
 *                        decoding stops due to loss of input signal to the STB).
 *
  * \param[in]                   mode                                    Default video stop mode.
 * \return                     OK
  *                          NVRAM_FAILURE
 *********************************************************************/
STATUS APISetDefaultFreezeFrameMode(VIDEO_STOP_MODES mode);

/*********************************************************************
 * Function: APIGetDefaultFreezeFrameMode

 ******************************************************************************/
 /*!
 *
 * \brief                           Updates stop mode used when not decoding video ES.This function
 *                            enquires about the default video stop mode to be used when
 *                                       video decoding stops without a request from the Application (for
 *                       example, when decoding stops due to loss of input signal to the STB).
 *
 *                                   ILLEGAL_PARAMETER, NVRAM_FAILURE
 * \param[out]                    mode                               Pointer to the default video stop mode.
  * \return                        OK
 *
 *********************************************************************/
STATUS APIGetDefaultFreezeFrameMode(VIDEO_STOP_MODES *mode);

/*********************************************************************
 * Function: APISetVideoStopMode

 ******************************************************************************/
 /*!
 *
 * \brief   This API Sets the video stop mode to the specified mode to video decoder associated with the
 *          xconnection passed
 *
 * \param[in]   stop_mode - Stop mode to be set
 *              xconn - Xconnection to which the stop mode should be set
 * \returns     ILLEGAL_PARAMETER - Invalid Xconnection is passed
 *              OK- Successfull
 *              ILLEGAL_FEATURE - If xconnction passed doesn't have a decoder as a consumer
 *              NOT_OK -  Failure to set the video stop mode.

 *
 *********************************************************************/

STATUS APISetVideoStopMode(VIDEO_STOP_MODES stop_mode, XCONNECTION xconn);

/*********************************************************************
 * Function: APIGetDisplayType

 ******************************************************************************/
 /*!
 *
 * \brief                          This function gets the aspect ratio of the TV or monitor last specified.
 *
  * \param[out]                 *display_type                   Pointer to the aspect ratio of the TV.
 *
 * \return                        OK
 *                                   ERROR
 *                                   ILLEGAL_PARAMETER
 *********************************************************************/
STATUS APIGetDisplayType(TV_ASPECT_RATIOS *display_type);

/*********************************************************************
 * Function: APISetDisplayType
 *
 ******************************************************************************/
 /*!
 *
 * \brief                          This function defines the aspect ratio of the TV or monitor.
 *
 * \param[in]                   display_type                   Aspect ratio of the TV
  * \return                        OK
 *                                   ERROR
 *                                   ILLEGAL_PARAMETER
 *********************************************************************/
STATUS APISetDisplayType(TV_ASPECT_RATIOS display_type);

/*********************************************************************
 * Function: APISet525LineCompStd
 *
 ******************************************************************************/
 /*!
 *
 * \brief                  This function sets the composite video standard to be used for the composite
 *                                      video output when decoding 525 line video
 *
 * \param[in]                    std                             525 line composite video standard.

 * \return                        OK
 *                                   ILLEGAL_FEATURE
 *                                   NVRAM_FAILURE
 *********************************************************************/
STATUS APISet525LineCompStd(VIDEO_STANDARDS std);

/*********************************************************************
 * Function: APIGet525LineCompStd
 *
 ******************************************************************************/
 /*!
 *
 * \brief                           This function enquires about the current composite video standard
 *                                 used for the   composite video output when decoding 525 line video.
 *
  * \param[out]                    *std                        Pointer to the current 525 line composite
  *                                        video standard.
 * \return                          OK
  *                                   ERROR
  *                                   ILLEGAL_PARAMETER
 *********************************************************************/
STATUS APIGet525LineCompStd(VIDEO_STANDARDS *std);

/*********************************************************************
 * Function: APISet625LineCompStd
 *
 ******************************************************************************/
 /*!
 *
 * \brief                           This function sets the composite video standard to be used for the
 *                                  composite    video output when decoding 625 line video
 *
  * \ param[in]                    std                         625 line composite video standard.
  * \return                        OK
 *                                   ILLEGAL_FEATURE
 *                                   NVRAM_FAILURE
 *********************************************************************/
STATUS APISet625LineCompStd(VIDEO_STANDARDS std);

/*********************************************************************
 * Function: APIGet625LineCompStd
 *
 ******************************************************************************/
 /*!
 *
 * \brief                           This function enquires about the current composite video standard used
 *                                      for the composite video output when decoding 625 line video.

  * \param[out]                 *std            Pointer to the current 625 line composite video standard.
 * \return                  STATUS         OK
  *
 *********************************************************************/
STATUS APIGet625LineCompStd(VIDEO_STANDARDS *std);

/*********************************************************************
 * Function: APISetCompositeVideoOutput
 *
 ******************************************************************************/
 /*!
 *
 * \brief                          Sets the UHF output for the RF output of the remodulator.This function
 *                        uses a specified channel mode (band plan) and channel number
 *                                    to set the vision carrier frequency of the UHF/VHF modulator output.
 *
  *
 * \param[in]                    mode                    Channel mode (band plan).
 * \param[in]                    ch                         Channel number.
 * \return                          OK
  *                                   ILLEGAL_FEATURE
 *********************************************************************/
STATUS APISetCompositeVideoOutput(CHANNEL_MODE mode, UBYTE ch);

/*********************************************************************
 * Function: APIGetCompositeVideoOutput
 *
 ******************************************************************************/
 /*!
 *
 * \brief                           Retrieves UHF/VHF channel mode and number for remodulator
 *                                    RF-output.This function enquires about the channel mode and channel
 *                         number currently used to set the UHF/VHF modulator vision carrier frequency.
 *
  *
 * \param[out]                    *mode                       Pointer to the channel mode (band plan).
 *\ param[out]                    *ch                            Pointer to the channel number.
 * \return                        OK
 *
 *********************************************************************/
STATUS APIGetCompositeVideoOutput(CHANNEL_MODE *mode, UBYTE *ch);

/*********************************************************************
 * Function: APISetEmailIndicator
 *
 ******************************************************************************/
 /*!
 *
 * \brief                           This function sets the state of the Mail front panel indicator.
 *
 * \param[in]                    on                      Specifies the state of the Mail front panel indicator.
 *                                                                   TRUE = indicator on, FALSE = indicator off.
  * \return                        OK
 *                                   ERROR,  ILLEGAL_PARAMETER,  ILLEGAL_FEATURE
 *********************************************************************/
STATUS APISetEmailIndicator(BOOLEAN on);

/*********************************************************************
 * Function: APISetFrontPanelIndicator
 *
 ******************************************************************************/
 /*!
 *
 * \brief              This function sets the state of either the Mail front panel indicator or one of the
 *                       private front panel indicators.Converts the API indicator to the HDI equivalent
 *                                   and then calls the HDI functon to turn the indicator on or off.
 *
  * \param[in]                    on                             Specifies the state of the front panel indicator.
 *                                                                        TRUE = indicator on, FALSE = indicator off.
 * \param[in]                    indicator                           The front panel indicator to control.
 * \return                        OK
 *                                   ERROR
 *                                   ILLEGAL_FEATURE
 *                                   ILLEGAL_PARAMETER
 *********************************************************************/
STATUS APISetFrontPanelIndicator(UBYTE indicator, BOOLEAN on);

/*********************************************************************
 * Function: APISetFrontPanelIndicatorEx
 *
 ******************************************************************************/
 /*!
 *
 * \brief              This function sets the state of either the Mail front panel indicator or one of the
 *                       private front panel indicators.Converts the API indicator to the HDI equivalent
 *                                   and then calls the HDI functon to turn the indicator on or off.
 *                                   Additionally it also sets the color of front panel indicator.
 *
 * \param[in]                    on                             Specifies the state of the front panel indicator.
 *                                                                        TRUE = indicator on, FALSE = indicator off.
 * \param[in]                    indicator                      The front panel indicator to control.
 * \param[in]                    color                          Specifies the color of front panel indicator.
 *                                                              RED    0th Byte = 0x000000FF
 *                                                              GREEN  1st Byte = 0x0000FF00
 *                                                              BLUE   2nd Byte = 0x00FF0000
 *                                                              UNUSED 3rd Byte = 0xFF000000
 *                                                              Other colors are combinations of RED, GREEN and BLUE
 * \return                        OK
 *                                   ERROR
 *                                   ILLEGAL_FEATURE
 *                                   ILLEGAL_PARAMETER
 *********************************************************************/
STATUS APISetFrontPanelIndicatorEx(UBYTE indicator, BOOLEAN on, uint32_t color);


#ifdef ENABLE_FP_LED_MULTIBLINK
/*********************************************************************
 * Function: APISetMultiBlinkFPIndicator
 *
 ******************************************************************************/
 /*!
 *
 * \brief             This function blink the mentioned front panel indicator multiple time based on the input.
 *                     Also it converts the API indicator to the HDI equivalent LED type & then calls HDI api.
 *
 * \param[in]      no_of_times  - Specifies how many times the front panel indicator to blink.
 *
 * \param[in]      indicator       - The front panel indicator to control.
 * \return           OK
 *                     NOT_OK
 *********************************************************************/
STATUS APISetMultiBlinkFPIndicator(UBYTE indicator, UBYTE no_of_times);
#endif /* ENABLE_FP_LED_MULTIBLINK */

/*********************************************************************
 * Function: APISetFrontPanelBreathIndicator
 *
 ******************************************************************************/
 /*!
 *
 * \brief              This function sets the state of front panel indicator or one of the
 *                       private front panel indicators.Converts the API indicator to the HDI equivalent
 *                                   and then calls the HDI functon to turn the indicator on or off.
 *
  * \param[in]                    on                             Specifies the state of the front panel indicator.
 *                                                                        TRUE = indicator on, FALSE = indicator off.
 * \param[in]                    indicator                           The front panel indicator to control.
 * \return                        OK
 *                                   ERROR
 *                                   ILLEGAL_FEATURE
 *                                   ILLEGAL_PARAMETER
 *********************************************************************/
STATUS APISetFrontPanelBreathIndicator(UBYTE indicator, BOOLEAN on);

/*********************************************************************
 * Function: APISetStandby

 ******************************************************************************/
 /*!
 *
 * \brief                      Also sets video standard if entering normal operating mode.This function
 *                        sets the operating mode of the STB.
 *
 * \param[in]                    standby                             Operating mode to be set.
  * \return                        OK
 *                                    ILLEGAL_FEATURE
 *********************************************************************/
STATUS APISetStandby(OPERATING_MODES standby);

/*********************************************************************
 * Function: APIGetStandby
 *
 ******************************************************************************/
 /*!

 * \brief                       Also sets video standard if entering normal operating mode.This function
 *                    enquires about the current operating mode of the STB.
 *
  * \param[out]                    *standby                            Pointer to the current operating mode.
  * \return                        OK
 *
 *********************************************************************/
STATUS APIGetStandby(OPERATING_MODES *standby);

/*********************************************************************
 * Function: APISetSTBOperatingMode

 ******************************************************************************/
 /*!
 *
 * \brief                       This function puts the STB into the mode requested
 *                              by application. Timer is the wakeup alarm duration for
 *                              SHUT_DOWN_MODE or PASSIVE_STANDBY_MODE.
 *                              Also sets video standard if entering normal operating mode.
 *                              Support added for SHUTDOWN_MODE and PASSIVE_STANDBY_MODE.
 *
 * \param[in]                   mode                           Operating mode to be set.
 * \param[in]                   timer                          Wakeup Alarm Duration
 *
 * \return                      OK
 *                              NOT_OK
 *                              ILLEGAL_FEATURE
 *                              ILLEGAL_PARAMETER
 *********************************************************************/

STATUS  APISetSTBOperatingMode(OPERATING_MODES mode, ULONG timer);

/*********************************************************************
 * Function: APIGetSTBWakeupCause

 ******************************************************************************/
 /*!
 *
 * \brief                      This function supplies the source of Wakeup of STB from SHUTDOWN_MODE or
 *                             PASSIVE_STANDBY_MODE.
 *
 * \param[out]                 *wake_up_cause             Pointer to store the wake up cause.
 *
 * \return                      OK
 *                              NOT_OK
 *                              ILLEGAL_FEATURE
 *                              ILLEGAL_PARAMETER
 *********************************************************************/

STATUS APIGetSTBWakeupCause(WAKEUP_CAUSES *wake_up_cause);

/*********************************************************************
 * Function: APIGetSTBOperatingMode
 *
 ******************************************************************************/
 /*!
 * \brief                       This function returns the current operating mode of the STB
 *
 * \param[out]                  *mode               Pointer to the current operating mode.
 * \return                      OK on success
 *                              ILLEGAL_PARAMETER on NULL input pointer
 *
 *********************************************************************/
STATUS APIGetSTBOperatingMode (OPERATING_MODES *mode);

/*********************************************************************
 * Function: APIEnquireAudioLimits
 *
 ******************************************************************************/
 /*!
 *
 * \brief              This function enquires about the minimum and maximum audio volume levels
 *                       supported by the hardware and whether independent audio channel level
 *                                 control is supported.
 *
 * \param[out]           *min_level       Pointer to the minimum audio volume limit supported.
 * \param[o              *max_level        Pointer to the maximum audio volume limit supported.
 * \param[out]          *balance       Pointer to the independent audio channel control indication.
* \return                           OK
*
*********************************************************************/
STATUS APIEnquireAudioLimits(BYTE *min_level,BYTE *max_level,BOOLEAN *balance);

/*********************************************************************
 * Function: APIGetVolume
 *
 ******************************************************************************/
 /*!
 *
 * \brief                        This function enquires about the current audio volume levels for the left
 *                        and right audio channels.
 *
  * \param[out]                      *left_level              Pointer to the current audio volume level for
  *                                                         the left audio channel.
 * \param[out]                      *right_level               Pointer to the current audio volume level for
 *                                                        the right audio channel.
 * \return                            OK
 *********************************************************************/
STATUS APIGetVolume (BYTE *left_level,BYTE *right_level);

/*********************************************************************
 * Function: APISetVolume
 *
 ******************************************************************************/
 /*!
 *
 * \brief                          This function sets the  audio volume of the current service for the left
 *                        and right audio channels.
 *
  * \param[in]                      left_level                  Audio volume level for the left audio channel.
 * \param[in]                      right_level                 Audio volume level for the right audio channel.
 * \return                          OK
 *                                     ILLEGAL_PARAMETER
 *********************************************************************/
STATUS APISetVolume (BYTE left_level,BYTE right_level);

/*********************************************************************
 * Function: APIGetDefaultVolume
 *
 ******************************************************************************/
 /*!
 *
 * \brief                             This function enquires about the default audio volume levels for the
 *                                      left and right audio channels.
 *
 * \param[out]                      *left_level                    Pointer to the default audio volume level
 *                                                     for the left audio channel.
 * \param[out]                      *right_level                   Pointer to the default audio volume level
 *                                                for the right audio channel.
 * \return                          OK
 *
 *********************************************************************/
STATUS APIGetDefaultVolume (BYTE *left_level,BYTE *right_level);

/*********************************************************************
 * Function: APISetDefaultVolume
 *
 ******************************************************************************/
 /*!
 *
 * \brief                            This function sets the default audio volume levels for the left and
 *                                     right audio channels.
 *
  * \param[in]          left_level                Default audio volume level for the left audio channel.
 * \param[in          right_level                Default audio volume level for the right audio channel.
 * \return                            OK
  *                                     NVRAM_FAILURE
  *                                     ILLEGAL_PARAMETER
 *********************************************************************/
STATUS APISetDefaultVolume (BYTE left_level,BYTE right_level);

/*********************************************************************
 * Function: APISetMuteStatus
 *
 ******************************************************************************/
 /*!
 *
 * \brief                             This function switches muting of the audio output on or off.
 *
 * \param[in]                      mute                           TRUE to mute the audio output, FALSE to
 *                                            un-mute the audio output.
 * \return                          OK
 *                                     ERROR
 *
 *********************************************************************/
STATUS APISetMuteStatus (BOOLEAN mute);

/*********************************************************************
 * Function: APIGetMuteStatus
 *
 ******************************************************************************/
 /*!
 *
 * \brief                       This function enquires about the current mute status of the audio output.
 *
 * \param[out]                      *mute                         Pointer to the current mute status for
 *                                            the audio output.
 * \return                          OK
 *
 *********************************************************************/
STATUS APIGetMuteStatus (BOOLEAN *mute);

/*********************************************************************
 * Function: APIIsPassThroughAudioOnHDMI
 *
 ******************************************************************************/
 /*!
 *
 * \brief                       This function checks if current audio mode is Pass Through.
 *
 * \param[out]                  *is_pass_through_audio
 * \return                      OK
 *
 *********************************************************************/
STATUS APIIsPassThroughAudioOnHDMI (BOOLEAN *is_pass_through_audio);

/*******************************************************************************
 *
 *  Function Name : APISetDigitalMuteStatus

 ******************************************************************************/
 /*!
 *  \brief                      This API is used to set the digital mute status to TRUE/FALSE to control
 *                                        digital audio output.
 *
 *
 *  \param[in]                    digital_mute                      TRUE audio muted, FALSE audio unmuted
 * \return                          OK                        on success
 *                         NOT_OK                     Failure
 *                                     ILLEGAL_FEATURE                   SPDIF is not supported
 *                                     ILLEGAL_PARAMETER        Invalid parameter
 *
 ******************************************************************************/
STATUS APISetDigitalMuteStatus (BOOLEAN digital_mute);

/*******************************************************************************
 *
 *  Function Name : APIGetDigitalMuteStatus

 ******************************************************************************/
 /*!
 *  \brief                            This API is used to get the current digital mute status
 *
 *  \param[out]                    *digital_mute                  The current mute status is stored here
 * \return                          OK
 *                                     ILLEGAL_PARAMETER           Null pointer is passed to API.
 *
 ******************************************************************************/
STATUS APIGetDigitalMuteStatus (BOOLEAN *digital_mute);

/*********************************************************************
 * Function: APIGetAudioRouting
 *
 ******************************************************************************/
 /*!
 *
 * \brief                   This function enquires about the current audio output routing configuration.
 *
  * \param[out]                     *ar                            Pointer to the current audio output routing
  *                                                 configuration.
 * \return                            OK

 *********************************************************************/
STATUS APIGetAudioRouting (AUDIO_ROUTING *ar);

/*********************************************************************
 * Function: APISetAudioRouting
 *
 ******************************************************************************/
 /*!
 *
 * \brief                            This function controls the audio output routing configuration for the
 *                                     left and right audio channels.
 *
 * \param[in]                      ar                            Audio output routing configuration required.
* \return                           OK
*                                      ILLEGAL_FEATURE
*                                      ILLEGAL_PARAMETER
*
*********************************************************************/
STATUS APISetAudioRouting (AUDIO_ROUTING ar);

/*********************************************************************
 * Function: APIBleep
 *
 ******************************************************************************/
 /*!
 *
 * \brief                            This function generates a short tone of 40 milliseconds duration.
 *
  * \param[]                        none
 * \return                            OK
  *                                     ERROR
  *                                     ILLEGAL_PARAMETER, ILLEGAL_FEATURE
 *********************************************************************/
STATUS APIBleep (_in_ UBYTE duration);

/***********************************************************************
 *
 *  Function Name : APIGetDiagnosticParameter

 ******************************************************************************/
 /*!
 *  \brief                           This function gets the diagnostic parameter
 *                                     specified by the diagnostic_type argument.
 *
 *  \param[in]                   diagnostic_type                  The type of diagnostic parameter
 *                                                                             to get.
 *
 *\param[in,out]               diagnostic_parameter      Holds the diagnostic information for the
 *                                                    caller on return
 *  \todo                           *diagnostic_parameter        The returned parameter.
 *
 *  \return                         OK if successful,
 *                                     ILLEGAL_PARAMETER if undefined diagnostic type
 *                                     or ERROR if parameter could not be obtained.
 *
 ***********************************************************************/

STATUS APIGetDiagnosticParameter(DIAGNOSTIC_TYPE diagnostic_type,
                                 DIAGNOSTIC_PARAMETER* diagnostic_parameter);

/* **********************************************************************
 *
 *  Function Name : APIGetDiagnosticParameterEx
 *
 ********************************************************************************/
 /* !
 *  \brief                           This function gets the diagnostic parameter
 *                                     specified by the diagnostic_type argument
 *                                                  and the Network Device type.
 *
 *  \param[in]                   diagnostic_type                  The type of diagnostic parameter
 *                                                                             to get.
 *  \param[in]                   nw_dev_type                      The Network Device type.
 *
 *  \param[in,out]               diagnostic_parameter      Holds the diagnostic information for the
 *                                                    caller on return
 *  \todo                           *diagnostic_parameter        The returned parameter.
 *
 *  \return                         OK if successful,
 *                                     ILLEGAL_PARAMETER if undefined diagnostic type
 *                                     or ERROR if parameter could not be obtained.
 *
 ***********************************************************************/
STATUS APIGetDiagnosticParameterEx(DIAGNOSTIC_TYPE diagnostic_type,
		                                 DIAGNOSTIC_PARAMETER* diagnostic_parameter,ULONG nw_dev_type);

#ifdef FEATURE_DEBUG_DIAGNOSTICS
/****************************************************************************
 *
 *  Function Name : APIGetFeatureDiagnosticsInfo
 *  Description   : This function gets the diagnostic info for the feature specified by
 *                    the feature_id argument.
 *
 *  Arguments In  : feature_id : The feature to get diagnostic info.
 *                          buffer_size : The output buffer size.
 *
 *  Modifies      : diagnostics_info    - The returned parameter
 *  Returns       : OK if successful, ILLEGAL_PARAMETER if diagnostics_info is not allocated memory
 *                      or buffer_size is zero, ERROR if improper feature_id.
 *
 ******************************************************************************/
STATUS APIGetFeatureDiagnosticsInfo(DIAGNOSTIC_FEATURE_ID feature_id,
    USHORT buffer_size, UBYTE *diagnostics_info);
#endif /* FEATURE_DEBUG_DIAGNOSTICS */

/*******************************************************************************
 *
 *  Function Name : APISetDiagnosticParameter

 ******************************************************************************/
 /*!
 *  \brief                       This function sets the diagnostic parameter
 *                               specified by the diagnostic_type argument.
 *
 *  \param[in]                   diagnostic_type         The type of diagnostic
 *                                                       parameter to set.
 *
 *  \param[in]                   *diagnostic_parameter   Holds the diagnostic
 *                                                       information to be set.
 *
 *  \return                      OK if successful,
 *                               ILLEGAL_PARAMETER if undefined diagnostic type
 *                               or NOT_OK if parameter could not be set.
 *
 ******************************************************************************/
STATUS APISetDiagnosticParameter(DIAGNOSTIC_TYPE diagnostic_type,
                                 DIAGNOSTIC_PARAMETER* diagnostic_parameter );

/*********************************************************************
 * Function: APIEnquireSTBIdentity
 *
 ******************************************************************************/
 /*!
 *
 * \brief                            This function enquires about the STB identity information.
 *
 * \param[out]                   *identity                      Pointer to the STB identity information.
 *  \return                        OK if successful
 *********************************************************************/
STATUS APIEnquireSTBIdentity(STB_IDENTITY *identity);

/*********************************************************************
 * Function: APIEnquireSTBIdentityEx
 *
 ******************************************************************************/
 /*!
 *
 * \brief                            This function enquires about the STB identity information.
 *
 * \param[out]                   *identity_ex                      Pointer to the STB identity information.
 *  \return                        OK if successful
 *********************************************************************/
STATUS APIEnquireSTBIdentityEx(STB_IDENTITY_EX *identity_ex);

/*********************************************************************
 * Function: APIEnquireDriverVersion
 *
 ******************************************************************************/
 /*!
 *
 * \brief         This section describes the API function relating to the STB driver software version.
 *
  * \param[out]                      **driver_version
  *  \return                         OK if successful
 *********************************************************************/
STATUS APIEnquireDriverVersion(const UBYTE **driver_version);

/*********************************************************************
 * Function: APIGetStartupOperatingMode
 *
 ******************************************************************************/
 /*!
 *
 * \brief      This API is used to determine whether the STB should start-up in standby or normal
 *
 * \param[out]                     *operating_mode                   Operating mode.
  *  \return                        OK if successful,   ILLEGAL_PARAMETER- ILLEGAL_PARAMETER
  *                                     ERROR - Failure in NVRAM access.
 *********************************************************************/
STATUS APIGetStartupOperatingMode(OPERATING_MODES *operating_mode);

/*********************************************************************
 * Function: APISetScartPin8
 ******************************************************************************/
 /*!
 *
 * \brief                  This function sets the state of pin 8 of the VCR and TV SCART connectors.
 *
 * \param[in]        vcr_pin8_level                    State of pin 8 for the VCR SCART connector.
 * \param[in]         tv_pin8_level                           State of pin 8 for the TV SCART connector.

 * \return                         OK
 *                                    ERROR
 *                                    ILLEGAL_PARAMETER, ILLEGAL_FEATURE
 *********************************************************************/
STATUS APISetScartPin8 (SCART_PIN8_LEVELS vcr_pin8_level,
                        SCART_PIN8_LEVELS tv_pin8_level);

/*********************************************************************
 * Function: APIGetScartPin8
 *
 ******************************************************************************/
 /*!
 *
 * \brief                   This function gets the state of pin 8 of the VCR and TV SCART connectors.
 *                This function is not supported and always returns with a STATUS of ILLEGAL_FEATURE.
 *
  * \param[in]                     *vcr_pin8_level
 * \param[in]                     *tv_pin8_level
 * \return                         OK
 *                                    ERROR
 *                                    ILLEGAL_PARAMETER, ILLEGAL_FEATURE
 *********************************************************************/
STATUS APIGetScartPin8 (SCART_PIN8_LEVELS *vcr_pin8_level,
                        SCART_PIN8_LEVELS *tv_pin8_level);

/*********************************************************************
 * Function: APISetScartVideoFormat
 *
 ******************************************************************************/
 /*!
 *
 * \brief       This function sets the video output formats used by the VCR and TV SCART connectors.
 *
 * \param[in]            vcr_video_format         Output video format for the VCR SCART connector.
 * \param[in]              tv_video_format      Output video format for the TV SCART connector.
 * \return                         OK
 *                                    ERROR
 *                                    ILLEGAL_PARAMETER, ILLEGAL_FEATURE
 *********************************************************************/
STATUS APISetScartVideoFormat (SCART_VIDEO_FORMATS vcr_video_format,
                               SCART_VIDEO_FORMATS tv_video_format);

/*********************************************************************
 * Function: APIGetScartVideoFormat
 *
 ******************************************************************************/
 /*!
 *
 * \brief    This function gets the VCR and TV SCART connector video output formats last specified.
 *
  * \param[out]           *vcr_video_format       Pointer to the output video format for the
  *                                        VCR SCART connector.
 * \param[out]           *tv_video_format          Pointer to the output video format for the
 *                                         TV SCART connector.
 * \return                           OK
  *                                    NOT_OK
  *                                    ILLEGAL_PARAMETER
 *********************************************************************/
STATUS APIGetScartVideoFormat (SCART_VIDEO_FORMATS *vcr_video_format,
                               SCART_VIDEO_FORMATS *tv_video_format);

/*********************************************************************
 * Function: APIGetXConnectionType
 ******************************************************************************/
 /*!
 *
 * \brief                          This API is used to retrieve the type of xconnection. See
 *                                  XCONNTYPE definition for more information about the
 *                                  different types.returns xconnection type  in API format
 *
 * \param[in]                   xconnection                  Xconnection number.
 * \param[out]                 *conn_type                Possible type of xconnections are
 *                                         XCONNTYPE_LIVE_VIEWING,
 *                                                                     XCONNTYPE_LIVE_PAUSE_RECORD ,
 *                                                                    XCONNTYPE_SCHEDULED_RECORD ,
 *                                        XCONNTYPE_PLAYBACK ,
 *                                        XCONNTYPE_NULL_CONSUMER ,
 *                                        XCONNTYPE_TUNING_MONITORING
 * \return                       OK

 *                                  ERROR                          if xconnection is not a valid number
 *                                  ILLEGAL_PARAMETER     if pointer to xconnection type is NULL
 *
 *********************************************************************/
STATUS APIGetXConnectionType(XCONNECTION xconnection, XCONNTYPE *conn_type);

/*********************************************************************
 * Function: APIGetXConnectionByType
 ******************************************************************************/
 /*!
 *
 *\brief                           Provide the xconnection number of the type of xconnection
 *                                   given as parameter. If there is more than one xconnection
 *                                   of the same type running, only one will be returned.
 *                                   This can be updated in the future adding a counter of
 *                                   xconnection also as output parameter and returning an
 *                                   array of xconnection numbers.
 *                                  If there is no xconnection of the given type running,
 *                                  XCONNECTION_INVALID is returned.returns xconnection
 *                                  This API is used to get the xconnection by giving type of
 *                         xconnection as input parameter.
 *
  * \param[out]                   *xconnection               Pointer to the xconnection
 * \param[in]                   conn_type                    Possible type of xconnections are
 *                                             XCONNTYPE_LIVE_VIEWING,
 *                                                                 XCONNTYPE_LIVE_PAUSE_RECORD ,
 *                                          XCONNTYPE_SCHEDULED_RECORD ,
 *                                                                  XCONNTYPE_PLAYBACK ,
 *                                        XCONNTYPE_NULL_CONSUMER ,
 *                                        XCONNTYPE_TUNING_MONITORING
 * \return                          STATUS                     OK
  *                                                       ERROR
  *                                                      NOT_OK
  *
 *********************************************************************/
STATUS APIGetXConnectionByType(XCONNECTION *xconnection, XCONNTYPE conn_type);

 /*********************************************************************
* Function: APISetSkew
 ******************************************************************************/
 /*!
 *
 * \brief     This function rotates the mechanical polarizer while searching for signal strength peaks
 *
  * \param[in]            skew                      Required angular position of the mechanical polarizer.
 *                                                           This is a normalised value for the full angular position r
 *                                    ange of the mechanical polarizer.
 * \return              STATUS                       OK
  *                                         FEATURE_RESTRICTED
 *********************************************************************/
STATUS APISetSkew( UBYTE skew );

/*********************************************************************
 * Function: APIStoreHorizPeak
 *
 ******************************************************************************/
 /*!
 *
 * \brief                           used to configure the mechanical polariser
 *
 * \param[in]                     horizontal_ref
 * \return                         STATUS                       OK
 *                                                                   ERROR
 *                                                                   ILLEGAL_FEATURE
*
 *********************************************************************/
STATUS APIStoreHorizPeak( UBYTE horizontal_ref );

/*********************************************************************
 * Function: APIStoreVerticalPeak
 *
 ******************************************************************************/
 /*!
 *
 * \brief                           used to configure the mechanical polariser
 *
 * \param[in]                     vertical_ref
 * \return                         STATUS                       OK
 *                                                                   ERROR
 *                                                                   ILLEGAL_FEATURE
 *********************************************************************/
STATUS APIStoreVerticalPeak(UBYTE vertical_ref);

/*********************************************************************
 * Function: APISetConfigLNB
 *
 ******************************************************************************/
 /*!
 *
 * \brief                           Configure the LNB parameters to be used by all
 *                                    satellite tuners.Set NVRAM with new LNB configuration and post SVM
 *                             event to enact LNB change.This function sets the configuration of the LNB.
 *
 * \param[in]                     config                      Specifies the required configuration of the LNB.
 * \return                         STATUS                       OK
 *                                                                       NVRAM_FAILURE
 *********************************************************************/
STATUS APISetConfigLNB(LNB_CONFIG config);

/*********************************************************************
 * Function: APIGetConfigLNB
 *
 ******************************************************************************/
 /*!
 *
 * \brief                           Retrieve current LNB configuration from NVRAM.This function
 *                    enquires about the current configuration of the LNB.
 *
 * \param[out]                    *config                    Pointer to the current LNB configuration.

 * \return                         STATUS                       OK
 *
 *********************************************************************/
STATUS APIGetConfigLNB(LNB_CONFIG *config);

/*********************************************************************
 * Function: APIManualTune
 *
 ******************************************************************************/
 /*!
 *
 * \brief                            Tune the xconnection given with the delivery descriptor.
 *                                     The xconnection should have a front-end involved. If
 *                                     given xconnection is XCONNECTION_INVALID, a NULL-consumer
 *                                     will be created. This should be done only in the initialisation
 *                                     of the STB, because NULL-consumer is created automatically
 *                                     after that.Manual tune to a transport stream.This function tunes
 *                                      a specified xconnection to a specified delivery system.
 *
 * \param[in]                      *tuning_data                      Pointer to the required tuning data.
 * \param[in]                      xconn                                The xconnection to be tuned.
  * \return                          STATUS                              OK
 *                                                                              Non-zero error code
 *********************************************************************/
STATUS APIManualTune(DELIVERY_DESC *tuning_data, XCONNECTION xconn);

/*********************************************************************
 * Function: APIRegisterAlternateFrontEndDeliveryDescriptor
 *
 ******************************************************************************/
 /*!
 *
 * \brief                            Save the given delivery descriptor as alternate front end delivery
 *                                    descriptor which will be used to create a null consumer when there
 *                                    is a signal loss on primary front end.
 *
 * \param[in]                      *delivery_desc     Pointer to the delivery descriptor to .be registered
 * \return                           STATUS                OK
 *                                                                  ERROR in case of failure
 *                                                                  ILLEGAL_FEATURE is feature not defined
 *********************************************************************/
STATUS APIRegisterAlternateFrontEndDeliveryDescriptor(DELIVERY_DESC *delivery_desc);

/*********************************************************************
 * Function: APIResetFrontEndInfoBySourceConnectionType
 *
 ******************************************************************************/
 /*!
 *
 * \brief                            This function is called by the application to reset the front end type used
 *                                    by MW to default one or client defined, based on source connection type
 *                                    passed
 *
 * \param[in]                      source_connection: source connection to be used to reset
 *
 * \return                           STATUS  OK
 *                                                  NOT_OK in case of failure
 *                                                  ILLEGAL_FEATURE is feature not defined
 *********************************************************************/
STATUS APIResetFrontEndInfoBySourceConnectionType(SOURCE_CONNECTION_TYPE source_connection);

/*********************************************************************
 * Function: APIGetDeliveryDescByXconnection
 *
 ******************************************************************************/
 /*!
 *
 * \brief
 *
 * \param[in]   *tuning_data           Pointer to the required tuning data.
 * \param[in]   xconn                  The xconnection to be tuned.
 * \return     STATUS                  ILLEGAL_PARAMETER :- If Null pointer input or
 *                                     invalid xconnection or
 *                                     xconn type playback is given
 *                                     NOT_OK :- If we not able to get type from
 *                                               xconnection or
 *                                               or delivery descriptors from xconnection
 *                                     OK : If everything goes well
 *********************************************************************/
STATUS APIGetDeliveryDescByXconnection(DELIVERY_DESC* delivery, XCONNECTION xconnection);


/******************************************************************************
*  Function Name : APIRegisterSIMonitoringTS
******************************************************************************/
/*!
 *  \brief        This function is called by the application to provide core
 *                with the set of ts_id and network_id on which SI Monitoring
 *                should be done.
 *
 *  \param[in]    *service_ref     pointer to the array of structure filled
 *                                 with ts_id and network_id.
 *  \param[in]    num_of_ts        size of the array which is equal to the
 *                                 number of transponders that are registered.
 *  \param[in]    resreved         reserved for future use.
 *
 * \todo          registered_home_ts structure is updated with the input ids.
 *
 *  \return       OK                 On Success
 *                INVALID_PARAMETER  Any of the data is wrong
 *
 ******************************************************************************/
STATUS APIRegisterSIMonitoringTS (SERVICE_REF *service_ref, UBYTE num_of_ts, ULONG reserved);

/*********************************************************************
 * Function: APIRequestSignalQualityEvents
 *
 ******************************************************************************/
 /*!
 *
 * \brief                             To be called only with a valid xconnection number. Application
 *                        interface to enable/disable receipt of Signal
 *                                  Quality events by posting SVM_EV_ACTIVATE_SIGNAL_LEVEL event
 *                                  This function allows the Application to enable or disable the generation
 *                                       of signal quality events by the Core for a specified xconnection.
 *
  * \param[in]                      enable                    Specifies whether or not signal quality events
  *                                        are to be generated by them Core.
 * \param[in]                      xconn                              The xconnection for which the signal
 *                                                                     quality events are to be enabled or disabled.
 * \return                          STATUS                            OK
 *
 *********************************************************************/
STATUS APIRequestSignalQualityEvents(BOOLEAN enable, XCONNECTION xconn);


/*********************************************************************
 * Function: APIStartTuningMonitoring
 ******************************************************************************/
 /*!
 *
 * \brief                           Will enable EPG to monitor signal strength for the given tuner number
 *                                    of specified type and tuning monitoring param type such as service ref
 *                                     or delivery desc
 *
  * \param[in]                     TUNING_MONITORING_INFO        Tuner No,type,monitoring params
 * \param[out]                     *xconnection            Xconnection created for tuner monitoring
 * \return                          STATUS                       OK/Error/
 *                                                                        ILLEGAL_PARAMETER
 *********************************************************************/
STATUS APIStartTuningMonitoring (const TUNING_MONITORING_INFO* tuning_mon_info,
                                    XCONNECTION* xconnection );

/*********************************************************************
 * Function: APIEndTuningMonitoring
 *
 ******************************************************************************/
 /*!
 *
 * \brief                         This function is used to stop monitoring the tuner by destroying the
 *                        xconnection for this purpose. If the xconnection
 *                                    given was created only for this purpouse, it will be
 *                                    destroyed; otherwise, it will remain active.
 *                                  Destroy xconnection created for the tuner monitoring purposes only
 *
 * \param[in]                     xconnection
  * \return                          STATUS                       OK
 *                                                                       ERROR
 *********************************************************************/
STATUS APIEndTuningMonitoring(XCONNECTION xconnection);

/*********************************************************************
 * Function    : APISetIEC958OutputPreference
 *
 ******************************************************************************/
 /*!
 *
 * \brief                             This API is used to set the IEC958 Output Preference -
 *                        Decoded PCM preferred or Undecoded AC3 is preferred.
 *
 * \param[in]                      preference                          IEC 958 output preference
  * \return                          STATUS                       OK
 *                                                                        ILLEGAL_PARAMETER
 *********************************************************************/
STATUS APISetIEC958OutputPreference(IEC958_OUTPUT_PREF preference);


/*********************************************************************
 * Function    : APIGetIEC958OutputPreference
 *
 ******************************************************************************/
 /*!
 *
 * \brief                              This API is used to retrieve the IEC 958 output preference
 *
  * \param[out]                       *iec958OutputPref            IEC 958 output preference
  * \return                           STATUS                           OK,  ILLEGAL_PARAMETER
 *********************************************************************/
STATUS APIGetIEC958OutputPreference(IEC958_OUTPUT_PREF * iec958OutputPref);

/*******************************************************************************
 *
 * Function:    APIGetDolbyDigitalSupport

 ******************************************************************************/
 /*!
 * \brief                             Returns audio decoder capabilities:
 *                                      Dolby Digital decoder is present
 *                                      IEC 958 (S/P DIF) output support
 *                                      Dolby digital decoder operational mode switching support
 *
  * \param[out]          *dd_decoder_present             TRUE if Dolby Digital decoder is supported
 * \param[out]                     *iec_958_support                          IEC 958 support
 * \param[out]          *op_mode_switching                     TRUE if Dolby Digital decoder operational
 *                                                                                          mode switching is supported
 * \return                           STATUS                                       OK
 *
 *****************************************************************************/
STATUS APIGetDolbyDigitalSupport(BOOLEAN *dd_decoder_present,
                                  IEC958_SUPPORT *iec_958_support,
                                  OPMODE_SUPPORT *op_mode_switching);

/*******************************************************************************
 *
 * Function:    APIGetDolbyDigitalEnableStatus

 ******************************************************************************/
 /*!
 * \brief                             Gets the audio stream selection method
 *
 * \param[out]                     *dd_status                            Current audio stream selection method
  * \return                          STATUS                                          OK
 *
 ******************************************************************************/
STATUS APIGetDolbyDigitalEnableStatus(DOLBYDIGITAL_STATUS *dd_status);


/*******************************************************************************
 *
 * Function:    APISetDolbyDigitalEnableStatus

 ******************************************************************************/
 /*!
 * \brief                             Sets the audio stream selection method out of items in
 *                                      DOLBYDIGITAL_STATUS:
 *                                      DD_PREFERRED     - Use DD, else MPEG audio
 *                                      DD_NOT_PREFERRED - Use MPEG audio, else DD
 *                                      DD_NEVER         - Do NOT use DD audio
 *                                      DD_ONLY          - Only use DD audio
  * \param[in]                     dd_status                         Audio stream selection method to set
  * \return                           STATUS                                          OK
 ******************************************************************************/

STATUS APISetDolbyDigitalEnableStatus(DOLBYDIGITAL_STATUS dd_status);

/*******************************************************************************
 *
 * Function:    APISetAudioPreference

 ******************************************************************************/
 /*!
 * \brief           Sets the selected audio preference
 *                  AUDIO_PREFERENCE:
 *                  AUDIO_LANGUAGE_PREFERRED_OVER_TYPE - User selected audio
 *                          language takes preference over audio type
 *                  AUDIO_TYPE_PREFERRED_OVER_LANGUAGE - Audio type (Dolby/PCM)
 *                          takes priority over user set audio language
 *
 * \param[in]       aud_preference - desired audio preference
 * \return          STATUS
 *                        OK                      On success
 *                        ILLEGAL_PARAMETER       if given parameter is invalid
 ******************************************************************************/
STATUS APISetAudioPreference(AUDIO_PREFERENCE aud_preference);

/*******************************************************************************
 *
 * Function:    APIGetAudioPreference

 ******************************************************************************/
 /*!
 * \brief           Gets the selected audio preference
 *                  AUDIO_PREFERENCE:
 *                  AUDIO_LANGUAGE_PREFERRED_OVER_TYPE - User selected audio
 *                          language takes preference over audio type
 *                  AUDIO_TYPE_PREFERRED_OVER_LANGUAGE - Audio type (Dolby/PCM)
 *                          takes priority over user set audio language
 *
 * \param[out]      aud_preference - desired audio preference
 * \return          STATUS
 *                         OK                     On success
 *                         ILLEGAL_PARAMETER      if given parameter is invalid
 ******************************************************************************/
STATUS APIGetAudioPreference(AUDIO_PREFERENCE *aud_preference);

/*******************************************************************************
 *
 * Function:    APIGetDolbyDigitalOperationalMode

 ******************************************************************************/
 /*!
 * \brief                             Gets the Dolby Digital decoder current operational mode
 *
 * \param[out]                     *dd_opmode                                  Dolby Digital decoder current
 * \return                           STATUS                                            OK
 *
 ******************************************************************************/
STATUS APIGetDolbyDigitalOperationalMode(DOLBYDIGITAL_OPMODE *dd_opmode);


/*******************************************************************************
 *
 * Function:    APISetDolbyDigitalOperationalMode

 ******************************************************************************/
 /*!
 * \brief                               Sets the Dolby Digital decoder operational mode out of items in
 *                                        DOLBYDIGITAL_OPMODE:
 *                                        OPMODE_LINE - Line output
 *                                        OPMODE_RF   - RF output
 * \param[in]                       dd_opmode                                          Dolby Digital decoder
 *                                                                                                   operational mode to set
  * \return                   STATUS                                      OK On success
 *                                        NOT_OK                                             if feature is not supported
 *                                        ILLEGAL_PARAMETER                         if given parameter is invalid
 *
 ******************************************************************************/
STATUS APISetDolbyDigitalOperationalMode(DOLBYDIGITAL_OPMODE dd_opmode);

/******************************************************************************
*  Function Name : APIEnableIRReceiverPower
******************************************************************************/
/*!

*  \brief                                Allows the application to control the dc power, which is
*                                          output on the STB second RF output to the IR receiver (TV Link).
*
*  \param[in]                        enabled                TRUE to enable dc power, FALSE to disable.
*  \return                              OK
*                                          ERROR
*                                          ILLEGAL_FEATURE
*                                          ILLEGAL_PARAMETER
*
******************************************************************************/
STATUS APIEnableIRReceiverPower(BOOLEAN enabled);
 /******************************************************************************
 *    Function Name : APIGetCopyProtectionInfo
 ******************************************************************************/
 /*!
  *    \brief            This API is used by application to get the Copy Protection information
  *                         for the currently decoding event. The various Copy Protection
  *                        techniques are Digital Copy Protection,
  *                        APS, Image constraint, CGMS, HDCP, Macrovision.
  *
 *    \param[in]            xconnection                     Xconnection value.
 *    \param[out]            *copy_protection_inf        Pointer to the variable, whose bits
 *                                                are updated in this API.
 *    \return                 STATUS                        OK
 *                                                ILLEGAL_PARAMETER
 *
 ******************************************************************************/
 STATUS APIGetCopyProtectionInfo(XCONNECTION xconnection, ULONG *copy_protection_info);
 /******************************************************************************
 *    Function Name :APISetDisplayMode
 ******************************************************************************/
 /*!

 *    \brief                      Allows the application to control the dc power,
 *                             which isoutput on the STB second RF output to
 *                              the IR receiver (TV Link).sed to define how
 *                            video should be displayed when aspect
 *                            ratio does not match with display device.
 *
 *    \param[in]            display_mode    defines how to format content on display
 *    \return                              OK
 *                                            ERROR
 *                                            ILLEGAL_FEATURE
 *                                            ILLEGAL_PARAMETER
 *
 ******************************************************************************/

STATUS APISetDisplayMode(DISPLAY_MODE display_mode);
/******************************************************************************
*  Function Name : APIGetDisplayMode
******************************************************************************/
/*!

*  \brief                                Allows the application to control the dc power, which is
*                                          output on the STB second RF output to the IR receiver (TV Link).
*                                          Used to get the curent display mode settings
 *
*  \param[in]                        *display_mode                       current display mode settings
* \todo                                 *display_mode
*  \return                              OK
*                                          ILLEGAL_PARAMETER
*
******************************************************************************/
STATUS APIGetDisplayMode(DISPLAY_MODE *display_mode);
/******************************************************************************
*  Function Name : APIDHCPControlEnable
******************************************************************************/
/*!

*  \brief                                This API disables or enables DHCP. In case of a disable
 *                                        request this function will apply the static network parameters
 *                                        set through the prior API call APISetNetworkParameters to the
 *                                        TCP/IP stack. In case the static network parameters are not set
 *                                        through a prior call to APISetNetworkParameters this function
 *                                   will fail returning an error ERR_NO_NETWORK_PARAMETERS. In case
 *                                        of an enable it will close and re-open the interface to acquire
 *                                        the network parameters dynamically through DHCP.
 *
*  \param[in]                         state                              TRUE/FALSE
*  \return                              STATUS
******************************************************************************/
STATUS APIDHCPControlEnable(BOOLEAN state);

/******************************************************************************
*  Function Name : APIDHCPControlEnableEx
******************************************************************************/
/*!

*  \brief                                This API disables or enables DHCP for the given network type. In case
 *                                         of a disable request this function will apply the static network parameters
 *                                        set through the prior API call APISetNetworkParameters to the
 *                                        TCP/IP stack. In case the static network parameters are not set
 *                                        through a prior call to APISetNetworkParameters this function
 *                                        will fail returning an error ERR_NO_NETWORK_PARAMETERS. In case
 *                                        of an enable it will close and re-open the interface to acquire
 *                                        the network parameters dynamically through DHCP.
 *
*  \param[in]                         state                              TRUE/FALSE
*  \param[in]                         dev_type                         ETHERNET_DEV/WIFI_DEV
*  \return                              STATUS
******************************************************************************/
STATUS APIDHCPControlEnableEx(BOOLEAN state, ULONG dev_type);
/******************************************************************************
*  Function Name : APISetNetworkParameters
******************************************************************************/
/*!

*  \brief                                 This API allows the user to set the network parameters to be
 *                                         applied when APIDHCPControlEnable is called.
*
*  \param[in]                        net_params                         ip, gateway, subnet settings.
*  \param[in]                        interface_type                     The interface to apply the settings to.
*  \param[in]                         nw_dev_type                      ETHERNET_DEV/WIFI_DEV
*  \return                              STATUS
******************************************************************************/
STATUS APISetNetworkParametersEx(NETWORK_PARAMETERS net_params, INTERFACE_TYPE interface_type, ULONG nw_dev_type);

/******************************************************************************
*  Function Name : APISetNetworkParameters
******************************************************************************/
/*!

*  \brief                                 This API allows the user to set the network parameters to be
 *                                         applied when APIDHCPControlEnable is called.
*
*  \param[in]                        net_params                         ip, gateway, subnet settings.
*  \param[in]                        interface_type                     The interface to apply the settings to.
*  \return                              STATUS
******************************************************************************/
STATUS APISetNetworkParameters(NETWORK_PARAMETERS net_params, INTERFACE_TYPE  interface_type);
/******************************************************************************
*  Function Name : APIStopCoreInternalXconn
******************************************************************************/
/*!

*  \brief                               Stops the CORE internal xconnections
*
*  \param[in]                        None
*  \return                            OK - Successful call.
*                               It returns OK,  If none of the CORE internal connections are active
*                                           If all the internal connections that are active are closed
*
*                       NOT_OK - failure
*                               It returns NOT_OK if any of the xconnections failed to stop
*
******************************************************************************/
STATUS APIStopCoreInternalXconn (void);
/* API functions added for step scan functionality */
/******************************************************************************
*  Function Name : APISetNetworkSearchTable
******************************************************************************/
/*!

*  \brief                                This API is used to start the Step Scan search
*
*  \param[in]                        table_entries                 number of delivery descriptors in table
*  \param[in]                        *search_table               delivery descriptor table
*  \return                              OK                                         if succesful
*                                          SEARCH_IN_PROGRESS          if a step scan is currently being
*                                                     performed.
 *                                         NO_NETWORK_ID                   if a network id has not been set
*                                          ILLEGAL_PARAMETER
*
******************************************************************************/
STATUS  APISetNetworkSearchTable(const USHORT table_entries, const DELIVERY_DESC *search_table);
/******************************************************************************
*  Function Name : APIAbortNetworkSearch
******************************************************************************/
/*!

*  \brief                                Aborts the step scan search in progress.
*
*  \param[]                           none
*  \return                              OK                                          if succesful
*                                          ERROR
*                                          NETWORK_SEARCH_NOT_IN_PROGRESS
*
******************************************************************************/
STATUS APIAbortNetworkSearch(void);
/******************************************************************************
*  Function Name : APIRegisterSupplementarySection
******************************************************************************/
/*!

*  \brief                                Although Core4 is still not compatible with North American
 *                                        cable, we need to support this function to link with
 *                                        iEngine. It will be properly implemented when we add all the
 *                                        North American cable stuff.
*
*  \param[in]                        *section                              pointer to application section buffer
*  \return                             STATUS
*
******************************************************************************/
STATUS APIRegisterSupplementarySection(UBYTE *section);
/******************************************************************************
*  Function Name : APISetSatCRUserBandInfo
******************************************************************************/
/*!

*  \brief                               To Set SatCR user band information's like User band slot number
*                         and User band slot center frequency to each tuner
*
*  \param[in]                        tuner_device_id        Tuner mapping with the band
*  \param[in]                        user_band            Selecting user band
*  \param[in]                        user_band_freq        To set the band frequency
*
*  \return                              OK,  NOT_OK
*                                          ILLEGAL_FEATURE
*                                          ILLEGAL_PARAMETER
*
******************************************************************************/
STATUS APISetSatCRUserBandInfo(DEVICE_NO tuner_device_id, USHORT user_band, ULONG user_band_freq);
/******************************************************************************
*  Function Name : APISetSatCRUserBandInfoEx
******************************************************************************/
/*!

*  \brief                               To Set SatCR user band information's like User band slot number
*                         and User band slot center frequency to each tuner.
*                         In case multiple satcr devices are used, every tuner will be having a userband
*                         associated with each satcr device. Here we use satcr number along with tuner number
*                         to pick the corresponding userband and ub frequency.
*                         To FDCA, the userband stored, shall be that of Tuner 0 and satcr device connected to Home network.
*                         for this we use the network id.
*
*  \param[in]                        satcr_ub_info        satcr userband info
*  \param[in]                        network_id           network id
*
*  \return                              OK,  NOT_OK
*                                          ILLEGAL_FEATURE
*                                          ILLEGAL_PARAMETER
*
******************************************************************************/
STATUS APISetSatCRUserBandInfoEx(SATCR_USERBAND_INFO *satcr_ub_info, USHORT network_id);
/******************************************************************************
*  Function Name : APISetConfigLNBEx
******************************************************************************/
/*!

*  \brief                               This API is used to configure the LNB parameters.
*
*  \param[in]                        lnb_number                 LNB number
*  \param[in]                        lnb_config_ex              LNB configuration details like low band
 *                                                                    frequency, high band  frequency, switch point,
 *                                             inverted spectrum, polarization mode,
 *                                                                          orbital position, west east flag and DiSEqC
 *                                            port mapped.
*  \return                             OK if succesful
 *                                         ERROR
 *                                        INVALID_PARAMETER
 *                                        SEARCH_IN_PROGRESS
 *
******************************************************************************/
STATUS APISetConfigLNBEx(UBYTE lnb_number, LNB_CONFIG_EX lnb_config_ex);
/******************************************************************************
*  Function Name : APIGetLastPcrAndPts
******************************************************************************/
/*!

*  \brief                                To get the video/audio pts and pcr..
*
*  \param[in]                        xconnection               xconnection
*  \param[in]                        component                Type of the component
*  \param[out]                       *pts                        Video/Audio PTS
*  \param[out]                       *pcr                       Pcr
*  \return                              OK
*                                          ERROR
*                                          ILLEGAL_FEATURE
*                                          ILLEGAL_PARAMETER
*
******************************************************************************/
STATUS APIGetLastPcrAndPts(XCONNECTION xconnection, COMPONENT_TYPE component, APP_PTS *pts, APP_PCR *pcr);

/******************************************************************************
*  Function Name : APISetDiSEqCSwitchMode
******************************************************************************/
/*!

*  \brief                                This API is used to select the DiSEqC switch mode. Application has
*                                       to call this API whenever user is changing the DiSEqC switch mode like
*                                       NONE, DISEQC and SATCR. During Boot up also application has to set
*                                         DiSEqC switch mode by reading it from NVRAM
*
*  \param[in]                        diseqc_switch_mode                 To Configure DISEQC_SWITCH_MODE
*                                                     like NONE, DISEQC and SATCR.
*  \return                              void
*
******************************************************************************/
STATUS APISetDiSEqCSwitchMode(DISEQC_SWITCH_MODE diseqc_switch_mode);

/*******************************************************************************
 *  Function Name : APIGetVodNodeGroupIdEx

 ******************************************************************************/
 /*!
 *  \brief                               This is called by the app querying for the Service Group Id.This API
 *                         supplies the VOD group id information to the caller. This group id has
 *                      to be supplied during the VOD session creation process, for the head-end
 *                     to identify the VOD service group the STB belongs to & thereby determine
 *                         the resources that can be used for the VOD session.
 *
 *  \param[out]                       *group_id        The group id is updated in this parameter on return.
 *                                        Caller is supposed to check this parameter only if
 *                                            v
 *   \param[in]                      source                Identifies the group id acquisition source
 *   \param[in]                      forced_acquire        This flag when set to TRUE, acquires the most
 *                                        updated group id from  the source, else supplies
 *                                             the cached version to the caller
 *
 *  \todo                               group_id
 *  \return                             STATUS
 *                         OK                                  In case of Success & the
 *                                                            group id is updated in the
 *                                                                 group_id parameter
 *                         STATUS_ASYNCHRONOUS             If case acquisition is in progress.
 *                         STATUS_NETWORK_CONNECTIVITY_LOST     Failure, In network down case.
 *                         STATUS_GROUP_ID_NOT_ACQUIRED_YET         Failure, In case API called
 *                                                            before first time acquisition
 *                                                         with "forced_acquire" set to FALSE.
 *                         ILLEGAL_PARAMETER                 In case of NULL parameters
 *                                                    or improper enumeration values.
 *                         NOT_OK                           In all other failure cases.
 *
 ******************************************************************************/
STATUS  APIGetVodNodeGroupIdEx(ULONG *group_id,
                               GROUP_ID_ACQ_SOURCE source,
                               BOOLEAN forced_acquire);

/*******************************************************************************
 *  Function Name : APIGetVodNodeGroupIdReference

 ******************************************************************************/
 /*!
 *  \brief           This is called by the app querying for the Service Group Id
 *                   reference.This API supplies the VOD barker ts id and the
 *                   corresponding service reference information to the caller.
 *                   The VOD barker ts id along with the service mask corresponding
 *                   to the linkage service reference is used to find the actual
 *                   group id which has to be supplied during the VOD session creation
 *                   process, for the head-end to identify the VOD service group
 *                   the STB belongs to & thereby determine the resources that
 *                   can be used for the VOD session.The api can work both synchronous
 *                   and asynchronous
 *
 *  \param[out]                       *group_id_ref  The group id and corresponding service reference
 *                                     is updated in this parameter in case of synchronous call.
 *
 *   \param[in]                      source             Identifies the group id acquisition source
 *   \param[in]                      forced_acquire     This flag when set to TRUE, acquires the most
 *                                      updated group id from  the source, else supplies
 *                                           the cached version to the caller
 *
 *  \return                             STATUS
 *                       OK                                 In case of Success & the
 *                                                          group id is updated in the
 *                                                               group_id parameter
 *                       STATUS_ASYNCHRONOUS            If case acquisition is in progress.
 *                       STATUS_NETWORK_CONNECTIVITY_LOST    Failure, In network down case.
 *                       STATUS_GROUP_ID_NOT_ACQUIRED_YET       Failure, In case API called
 *                                                          before first time acquisition
 *                                                       with "forced_acquire" set to FALSE.
 *                       ILLEGAL_PARAMETER              In case of NULL parameters
 *                                                  or improper enumeration values.
 *                       NOT_OK                           In all other failure cases.
 *
 ******************************************************************************/

STATUS APIGetVodNodeGroupIdReference (GROUP_ID_REF *group_id_ref,
                                  GROUP_ID_ACQ_SOURCE source,
                                BOOLEAN forced_acquire);

/******************************************************************************
*  Function Name : APIGetTemperatureWarning
******************************************************************************/
/*!

*  \brief                               Get the current temperature warning state.
*
*  \param[out]                            *warning_on                         pointer to place TRUE/FALSE state
*  \return                              STATUS                                             OK
*                                                                                                   ERROR
*                                                                                                   ILLEGAL_PARAMETER
*
******************************************************************************/
STATUS APIGetTemperatureWarning(BOOLEAN *warning_on);

/******************************************************************************
*  Function Name : APIGetDeviceTemperatureState
******************************************************************************/
/*!

*  \brief           Get the current temperature warning state.
*
*  \param[out]      *current_warning_state    pointer to place current warning
*                                             state of the device
*  \param[in]       device_no                 Device number
*                                             (Currently supporting only 1 device,
*                                             so the value for this should be 0)
*  \param[in]      device_type                 Device type
*  \return          STATUS                     OK
*                                              ERROR
*                                              ILLEGAL_PARAMETER
*
******************************************************************************/
STATUS APIGetDeviceTemperatureState(API_DEVICE_TYPE device_type,
                                    DEVICE_NO device_no,
                                    TEMP_WARNING_STATES *current_warning_state);
/***************************************************************************
 *
 *  Function Name : APIGetDeviceTemperature()
 *
 ***************************************************************************/
/*!
 *  \brief                               Get the temperature of the specified device type/number.
 *                                         Temperature shall be returned in Kelvin
 *
 *  \param[in]                       device                             The device type to get temperature of
 *  \param[in]                       device_number                 Identify a particular device amoung
 *                                                                                              many (from 0)
 *  \param[out]                     temperature                      The returned temperature (in Kelvin)
 *
 *  \return                             OK                                                  Temperature returned
 *                                          NOT_OK                                           Device has failed test
 *                                      ILLEGAL_PARAMETER     Either device type of device number
 *                                                                                    not supported, or NULL parameter
 *                                                                                                received
 *
 ***************************************************************************/
STATUS APIGetDeviceTemperature(API_DEVICE_TYPE device,
                                      API_DEVICE_NUMBER device_number,
                                      API_DEVICE_TEMPERATURE *temperature);

/*******************************************************************************
 *
 *  Function Name : APIResetSTB

 ******************************************************************************/
 /*!
 *  \brief                                 Does the hardware reset of the STB.
 *
 * \param[in]                          none
 *
 *  \return                              None
 *
 *****************************************************************************/
void APIResetSTB(void);

/*******************************************************************************
 *
 *  Function Name : APIGetDecodingComponentsInfo
 ******************************************************************************/
 /*!
 *  \brief                         to get the details about the components that are being decoded in the
 *                                          currently tuned service
 *
 *  \param[in]                          xconnection               The xconnection number associated with
 *                                                                         the current service that is being viewed live.
 *
 *  \param[out]                       *pdec_info                        A valid pointer is given as input
 *                                                      & the function updates the components Info in this structure
 *
 *  \return                            OK - On success
 *                                  ILLEGAL_PARAMETER      If the function arguements are not as expected.
 *                                        NOT_OK                             If the function faces some error
 *
 *
 *****************************************************************************/
STATUS APIGetDecodingComponentsInfo (XCONNECTION xconnection,
                                DECODING_COMP_INFO *pdec_info);

/****************************************************************************
 *
 *  Function Name : APISetLNB22KHz

 ******************************************************************************/
 /*!
 *  \brief                            To Enable/Disable 22KHz tone generation based on user preference
 * \param[in]                       b22KHzflag
 *
 *  \return                          OK                                       if succesful
 *                                      NOT_OK                                failure.
 *
 ******************************************************************************/
STATUS APISet22KHzTone (const BOOLEAN b22KHzflag);

/****************************************************************************
 *
 *  Function Name : APISetLNBPower

 ******************************************************************************/
/*!
 *  \brief     To Enable/Disable LNB Power
 * \param[in]  lnb_no: Current LNB number to control power
               lnb_power: ON/OFF to control LNB power
               polarization_mode: This is to set to Vertical/Horizontal/LHCP etc
                                  when lnb_power is ON
 *
 *  \return    OK      if succesful
 *             NOT_OK  failure.
 *
 ******************************************************************************/

STATUS APISetLNBPower(UBYTE lnb_mo, BOOLEAN lnb_power,POLARISATION_MODES polarisation_mode);

/*********************************************************************
 * Function: APIRequestSignalQualityEventsXt
 *
 ******************************************************************************/
 /*!
 *
 * \brief                             To be called only with a valid xconnection number. Application
 *                        interface to enable/disable receipt of Extended Signal
 *                                  Quality events. This function posts SVM_EV_ACTIVATE_SIGNAL_LEVEL_XT
 *                                  event to the SVM task which further
 *                                  This function allows the Application to enable or disable the generation
 *                                       of signal quality events by the Core for a specified xconnection.
 *
  * \param[in]                      state                    Specifies whether or not signal quality events
  *                                        are to be generated by them Core.
 * \param[in]                      xconnection            The xconnection for which the signal
 *                                                                     quality events are to be enabled or disabled.
 * \return                          STATUS                    OK, NOT_OK
 *
 *********************************************************************/
STATUS APIRequestSignalQualityEventsXt(BOOLEAN state, XCONNECTION xconnection);


/*********************************************************************
 * Function: APIGetSTBProperty
 *
 ******************************************************************************/
 /*!
 *
 * \brief                             Gets the properties of STB..
 *
  * \param[in]                      property                 Property in question.
  * \param[in]                      max_length               maximum capacity of *data buffer.
  * \param[out]                     data                     Driver fills corresponding data here.
  * \param[out]                     actual_length            Actual data size.
 * \return                          STATUS                   OK, NOT_OK, FEATURE_NOT_SUPPORTED, PARAMETER_ERROR
 *
 *********************************************************************/
STATUS APIGetSTBProperty(ULONG property, ULONG max_length, UBYTE *data,ULONG *actual_length);


/*********************************************************************
 * Function: APITriggerStreamRefresh

 ******************************************************************************/
 /*!
 * \brief       API function exposed to Application to be able to flush a certain
 *              component type.
 *
 * \param[in]   component_type   CT_AUDIO / CT_VIDEO Component to be flushed
 *
 * \return      OK                 successful flush of the required component.
 *              ERROR
 *              ILLEGAL_PARAMETER  when the parameter is wrong
 *              ILLEAGAL_FEATURE   if the feature is not supported
 *********************************************************************/
STATUS APITriggerStreamRefresh(COMPONENT_TYPE component_type);

/*********************************************************************
 * Function: APIUpdateAudioEncodingFormat

 ******************************************************************************/
 /*!
 * \brief       API function exposed to Application change Audio Encoding type on the fly
 *
 * \param[in]   encoding_format Encoding Format to which the decoder has to be configured
 *
 * \return      OK                 Successful Configuring of Audio Decoder.
 *              ERROR              Failure of IOCTL to configure/decoder doesnt support format
 *              ILLEGAL_PARAMETER  when the parameter is wrong
 *              ILLEAGAL_FEATURE   if the feature is not supported
 *********************************************************************/
STATUS APIUpdateAudioEncodingFormat(ULONG encoding_format);

/*********************************************************************
 * Function: APISelectOverrideLanguage

 ******************************************************************************/
 /*!
 * \brief       API function exposed to Application to set a override language
 *              through indexing or by indicating the type.
 *
 * \param[in]   *language   pointer to ISO639 audio language code
 * \param[in]   info    structure to hold the required parameters to select the
 *                      required audio as override.
 *
 * \return      OK                 successful set of audio language.
 *              ERROR              when the parameters are correct but the data is not found
 *                                 in cache
 *              ILLEGAL_PARAMETER  when the parameter is wrong
 *              ILLEAGAL_FEATURE   if the feature is not supported
 *********************************************************************/
STATUS APISelectOverrideLanguage(ISO639 *language, COMPONENT_OVERRIDE_SELECTION_INFO *info);

/*********************************************************************
 * Function: APISelectOverrideLanguageEx

 ******************************************************************************/
 /*!
 * \brief       API function exposed to Application to set a override language
 *              through indexing or by indicating the type using xconnection
 *
 * \param[in]   xconn  if the xconnection is valid it will use the xconn and override the language track.
 *                      else it will use the default xconnection and override the language track.
 * \param[in]   *language   pointer to ISO639 audio language code
 * \param[in]   info    structure to hold the required parameters to select the
 *                      required audio as override.
 *
 * \return      OK                 successful set of audio language.
 *              ERROR              when the parameters are correct but the data is not found
 *                                 in cache
 *              ILLEGAL_PARAMETER  when the parameter is wrong
 *              ILLEAGAL_FEATURE   if the feature is not supported
 *********************************************************************/
STATUS APISelectOverrideLanguageEx(XCONNECTION xconn, ISO639 *language, COMPONENT_OVERRIDE_SELECTION_INFO *info);

/******************************************************************************
 * Function: APIGet22KHzToneStatus
 ******************************************************************************/
 /*!
 *
 * \brief      .This API is used to get whether the 22KHz tone generation is
 *              enabled (or) disabled for the given xconnection.
 *
 * \param[in]  .xconnection: Valid Xconnection number
 *
 * \param[out] .*pb22KHzflag: An allocated pointer as input, which will be
 *                 updated as follows:
 *               TRUE - If 22KHz is enabled
 *               FALSE - If 22KHz is not enabled.

 *
 * \return     .OK - Success
 *              NOT_OK - Failure
 *              INVALID_PARAMETERS - If the pointer "pb22KHzflag" is not allocated
                   (or) an invalid xconnection is given as input.
 *
 *
 ******************************************************************************/
STATUS APIGet22KHzToneStatus (XCONNECTION xconnection, BOOLEAN *pb22KHzflag);
/*******************************************************************************
 *
 *  Function Name : APIPlayAudioData
 *
 ******************************************************************************/
/*!
 * \brief               Receiving the audio type, data, size of file, count and qualifier
 *                        from application and calls HDI function to play the audio.
 *
 *  \param[in]      format                  Audio data format of the file to be played
 *  \param[in]      *data                   The actual audio data to be played.
 *  \param[in]      size                      Size of the audio data to be played.
 *  \param[in]      play_count            Number of times the audio data to be played.
 *                                                   If value is greater than '0' than it plays audio
 *                                                   data for the play_count number of time.
 *                                                   If the value is given as "AUDIO_CLIP_LOOP_INFINITE" (0)
 *                                                   than loop will be played infinitely.
 *  \param[out]     *qualifier              Qualifier to identify an audio data play request uniquely.
 *
 *  \return            STATUS
 *                        OK                               on success.
 *                        ILLEGAL_PARAMETER    If one or more parameter is not valid.
 *                        ILLEGAL_FEATURE         If the given audio format is not supported or driver
 *                                                           does not support audio data play.
 *                        ERROR                         If driver could not play audio data or
 *                                                           unknown error occurred.
 *
 ******************************************************************************/
STATUS APIPlayAudioData (AUDIO_DATA_FORMAT format, UBYTE *data, ULONG size, USHORT play_count, ULONG *qualifier);

/*******************************************************************************
 *
 *  Function Name : APIStopAudioData
 *
 ******************************************************************************/
/*!
 * \brief                Stops the audio play for given qualifier.
 *
 * \param[in]        qualifier                 Qualifier to stop the audio data being played
 *                                                     (unique id for each request).
 *
 * \return              STATUS
 *                         OK                                on success.
 *                         ILLEGAL_PARAMETER     If the given qualifier is not valid.
 *                         ERROR                          If driver could not stop audio data play or
 *                                                             unknown error occurred.
 *
 ******************************************************************************/
STATUS APIStopAudioData (ULONG qualifier);



/*******************************************************************************
 *
 *  Function Name : APISetDigitalAudioOutputPreference
 *
 ******************************************************************************/
/*!
 * \brief            Sets the preference given by user for the desired audio Output
 *
 * \param[in]        audio_output              Output type i.e HDMI/SPDIF etc
 * \param[in]        audio_preference          Output prefernce i.e PCM/AC3 etc
 *
 * \return              STATUS
 *                         OK                                on success.
 *                         ILLEGAL_PARAMETER     If the given prefernce is not valid.
 *
 *
 ******************************************************************************/
STATUS APISetDigitalAudioOutputPreference(DIGITAL_AUDIO_OUTPUT_TYPE audio_output ,DIGITAL_AUDIO_FORMAT_PREFERNCE audio_preference);


/*******************************************************************************
 *
 *  Function Name : APIGetDolbyDigitalInfo
 *
 ******************************************************************************/
/*!
 * \brief            Returns the capability of the audio port selected
 *
 * \param[in]        audio_output              Output type i.e HDMI/SPDIF etc
 * \param[out]       dd_decoder_present        TRUE if decoder present else FALSE
 * \param[out]       audio_format              if its Not supprted or PCM or switcable(PCm and AC3)
 * \param[out]       op_mode_switching          TRUE if Dolby Digital decoder operational mode switching is supported
 *
 * \return              STATUS
 *                         OK                                on success.
 *                         ILLEGAL_PARAMETER     If the given prefernce is not valid.
 *
 *
 ******************************************************************************/
STATUS APIGetDolbyDigitalInfo(DIGITAL_AUDIO_OUTPUT_TYPE audio_output , BOOLEAN *dd_decoder_present,
                              DIGITAL_AUDIO_OUTPUT_FORMAT *audio_format, OPMODE_SUPPORT *op_mode_switching);

/******************************************************************************
 * Function: APISetTSBufferInputThreshold
 ******************************************************************************/
 /*!
 *
 * \brief      .This API will be used by the Engine to set the higher and the
 *                  lower threshold of the TS buffer levels in the Front-End.
 *
 * \param[in]  .xconnection: Xconnection number
 *
 * \param[in] .high_threshold: The higher threshold level of the TS buffer
 *                  level that will be stored in the front-end. The level is
 *                  mentioned in terms of number of seconds.
 * \param[in] .low_threshold: The lower threshold level of the TS buffer
 *                  level that will be stored in the front-end. The level is
 *                  mentioned in terms of number of seconds.
 *
 *
 * \return     .OK - Success
 *              NOT_OK - Failure
 *
 *
 ******************************************************************************/

STATUS APISetTSBufferInputThreshold (XCONNECTION xconnection, ULONG high_threshold, ULONG low_threshold);

/******************************************************************************
 * Function: APIGetTSBufferLevel
 ******************************************************************************/
 /*!
 *
 * \brief      .This API will be used by the Engine to set the higher and the
 *                  lower threshold of the TS buffer levels in the Front-End.
 *
 * \param[in]  .xconnection: Valid Xconnection number
 *
 * \param[in,out] .pbufferlevel: An allocated pointer of type ULONG is given as
 *                  input and Core will update the pointer with the current TS
 *                  buffer level in the front-end. The TS Buffer level is in
 *                  terms of seconds.
 *
 * \return     .OK - Success
 *              NOT_OK - Failure
 *              ILLEGAL_PARAMETER - Unallocated arg as input
 *
 *
 ******************************************************************************/

STATUS APIGetTSBufferLevel (XCONNECTION xconnection, ULONG *pbufferlevel);

/******************************************************************************
 * Function: APIGetNumOfDevices
 ******************************************************************************/
 /*!
 *
 * \brief      This function returns the number of devices supported for
 *                 the mentioned device type.
 *
 * \param[in]  device_name: Device Type
 *
 * \param[out] p_num_devices: Instances of the device
 *
 * \return     OK - Success
 *             NOT_OK - Failure
 *             ILLEGAL_PARAMETER - Invalid Output parameter - p_num_devices
 *             ILLEGAL_FEATURE - Invalid Device Name
 *
 *
 ******************************************************************************/

STATUS APIGetNumOfDevices (DEVICE_NAME device_name, DEVICE_NO *p_num_devices);

/******************************************************************************
 * Function: APIGetDeviceCapability
 ******************************************************************************/
 /*!
 *
 * \brief      This function returns the device capability for the given
 *                 device type and device instance.
 *
 * \param[in]  device_name: Device Type
 * \param[in]  device_no: Instances of the device
 *
 * \param[out] p_capability: Device specific information
 *
 * \return     OK - Success
 *             NOT_OK - Failure
 *             ILLEGAL_PARAMETER - Invalid Output parameter - p_capability
 *             ILLEGAL_FEATURE - Invalid Device Name
 *
 *
 ******************************************************************************/

STATUS APIGetDeviceCapability (DEVICE_NAME device_name, DEVICE_NO device_no, DEVICE_CAPABILITY *p_capability);

/******************************************************************************
 * Function: APIDisplayFrontPanelText
 ******************************************************************************/
 /*!
 *
 * \brief      This function is used display some text on the Front panel
 *                 Text Display device
 *
 * \param[in]  p_fptext: Text Information
 * \param[in]  device_no: Instances of the device
 *
 *
 * \return     OK - Success
 *             NOT_OK - Failure
 *             ILLEGAL_PARAMETER - Invalid Output parameter - p_fptext
 *             ILLEGAL_FEATURE - Invalid Device Name
 *
 *
 ******************************************************************************/

STATUS APIDisplayFrontPanelText (DEVICE_NO device_no, FP_TEXT_INFO *p_fptext);

/******************************************************************************
 * Function: APIClearFrontPanelText
 ******************************************************************************/
 /*!
 *
 * \brief     This function is used to clear the entire display on the
 *                 Front panel Text Display device
 *
 * \param[in]  device_no: Instances of the device
 *
 *
 * \return     OK - Success
 *             NOT_OK - Failure
 *             ILLEGAL_FEATURE - Invalid Device Name
 *
 *
 ******************************************************************************/

STATUS APIClearFrontPanelText (DEVICE_NO device_no);


/******************************************************************************
 * Function: APIEitscScanControl
 ******************************************************************************/
 /*!
 *
 * \brief      This API handles the EIT-SC scan start and stop.
 *
 *
 * \param[in]  Command: EITSC_SCAN_START
 *                  Action: EIT-SC scan shall be triggered.
 *             Command: EITSC_SCAN_STOP
 *                  Action: EIT-SC stop shall be triggered.
 *
 * \return
 *             OK - successful call
 *             NOT_OK - Failure case
 *             ILLEGAL_PARAMETER - Unknown command is passed
 *
 *
 *
 *
 ******************************************************************************/

STATUS APIEitscScanControl(EITSC_SCAN_COMMAND eitsc_scan_cmd );


/******************************************************************************
 * Function: APIPingRemoteHost
 ******************************************************************************/
 /*!
 * \brief     This API shall do an ICMP PING to a remote host and find out its status
 *
 * \param[in]   remote_address
 *              IP address or FQDN of the remote host which needs to be Pinged.
 * \param[in]   timeout
 *              timeout in seconds.
 * \param[in]   max_retries
 *              Maximum retries which the STB should perform to PING the remote server.
 * \param[in]   ping_callback_fn
 *              Application callback function.
 * \param[out]  ping_handle
 *              pointer to ping_handle. If this API returns OK, this handle will be returned to the application for identifying the response.
 *
 * \return      OK - successful call
                NOT_OK - failed to post an event to Utiltask or to allocate memory.
 *              ILLEGAL_PARAMETER - If illegal parameters are supplied.
 *
 *
 ******************************************************************************/
STATUS APIPingRemoteHost(const BYTE* remote_address,
                         USHORT  timeout,
                         USHORT max_retries,
                         PINGFNCLBK ping_callback_fn,
                         PING_HANDLE *ping_handle);

/*******************************************************************************
 * Function Name : APIPingRemoteHostEx
  ******************************************************************************/
 /*!
 * Description   : This API shall do an ICMP PING to a remote host
 *
 * Parameters    : in - remote_address
 *                        IP address or FQDN of the remote host which needs to be Pinged.
 *                 in - timeout
 *                       timeout in seconds.
 *                 in - max_retries
 *                       Maximum retries which the STB should perform to PING the remote server.
 *                 in - nw_device_type
 *                       nw_device_type can either be ethernet or wifi
 *                 in - ping_callback_fn
 *                       Application callback function.
 *                 out - ping_handle
 *                        pointer to ping_handle,this handle will be returned to the application for identifying the response.
 * Changes       :
 * Returns       : OK - successful call
 *                 NOT_OK - failed to post an event to Utiltask
                            or failed to allocate memory
 *                 ILLEGAL_PARAMETER - If illegal parameters are supplied.
 *
 *
 ******************************************************************************/
STATUS APIPingRemoteHostEx(const BYTE* remote_address,
                         USHORT  timeout,
                         USHORT max_retries,
                         ULONG nw_device_type,
                         PINGFNCLBK ping_callback_fn,
                         PING_HANDLE *ping_handle);


/******************************************************************************
 * Function: APISetNetworkSearchConfiguration
 ******************************************************************************/
 /*!
 *
 * \brief     This API is used to set the configuration required for
 *            performing a step scan.
 *
 * \param[in]  config:  Pointer to a structure which contains the network
 *                      search configuration.
 * If application calls this API two times with different table type than core conside this as multiple
 * table configuration for search.
 *
 *
 * \return     OK - Success
 *             ILLEGAL_PARAMETER - NULL Pointer is passed
 *
 ******************************************************************************/
STATUS APISetNetworkSearchConfiguration(NETWORK_SEARCH_CONFIG *config);

/*********************************************************************
 * Function: APIEnquireCurrentAudioIndex

 ************************************************************************/
 /*!
 *
 * \brief      To be used only with valid xconnection number.
 *             This function enquires about the audio index currently
 *             selcted based on the PMT
 *
 * \param[in]  xconnection     The xconnection for which the service
 *                             audio language information is required.
 * \param[out] audio_index     Pointer to hold the index
 *
 * \return     OK
 *             AUDIO_NOT_IN_USE
 *             ERROR
 *
 *********************************************************************/
STATUS APIEnquireCurrentAudioIndex(XCONNECTION xconnection, USHORT *audio_index);

/******************************************************************************
 * Function: APIGetVideoOutputGroups

 ******************************************************************************/
 /*!
 *
 *  \brief      This API is used to get list of the available video output
 *              groups and the ports connected to each video output group.
 *
 *  \param[out]  pVideo_output_groups   Pointer to the data structure to
 *                                      which the video output group details
 *                                      have to be copied
 *  \return      OK - Successful call
 *               ILLEGAL_PARAMTER - If wrong parameter is passed
 *
 ******************************************************************************/
STATUS APIGetVideoOutputGroups (
             AVAILABLE_VIDEO_OUTPUT_GROUPS* pVideo_output_groups);

/******************************************************************************
 * Function: APISetAspectRatioAndDisplayFormat

 ******************************************************************************/
 /*!
 *  \brief      This API is used to set the aspect ratio of a particular video
 *              output group.It is also used to set the preferred Display format
 *              to be used in case the decoded video's aspect ratio does not
 *              match the set aspect ratio. This API can be used to set
 *              preferred as well as override settings.
 *
 *  \param[in]  video_out_group_id  Indicates the  group of video output port for
 *                                  which the settings have to be applied
 *  \param[in]  df_type             Indicates to which slot the aspect ratio
 *                                  and display format applies to.
 *  \param[in]  aspect_ratio        Aspect ratio for all the display devices connected to
 *                                  the video_output_group.
 *  \param[in]  display_format      Display format to be used in case the
 *                                  decoded video aspect ratio does not match
 *                                  the aspect ratio of the video_output_group
 *  \param[in]  override type       The type of override to be applied. See data type
 *                                  DF_OVERRIDE_TYPE for further details
 *
 *  \return      OK                 -   Successful call
 *               ERROR              -   If internal function call fails
 *               ILLEGAL_PARAMTER   -   If wrong parameter is passed
 *
 *******************************************************************************/

STATUS APISetAspectRatioAndDisplayFormat(UBYTE video_out_group_id,
              DF_SETTINGS_TYPE df_type, TV_ASPECT_RATIOS aspect_ratio,
              DISPLAY_FORMAT display_format, DF_OVERRIDE_TYPE override_type);

/******************************************************************************
 * Function: APIGetAspectRatioAndDisplayFormat

 ******************************************************************************/
 /*!
 *  \brief      This API is used to get the aspect ratio and the display format
 *              used for a particular video output group. This API can be used to
 *              get both the preferred and the overridden settings.
 *
 *  \param[in]  video_out_group_id  Indicates the  group of video output port from
 *                                  which the settings have to be copied
 *  \param[in]  df_type             Indicates from which slot the aspect ratio
 *                                  and display format has to be copied
 *  \param[out] aspect_ratio        Pointer to the variable where the current
 *                                  aspect ratio for all the display devices
 *                                  connected to the video_output_group should
 *                                  be copied
 *  \param[out] display_format      Pointer to the variable where the display
 *                                  format of the video_output_group should
 *                                  be copied
 *  \param[out] override type       Pointer to the variable where the override type
 *                                  should be copied
 *
 *  \return      OK                 -   Successful call
 *               ERROR              -   If internal function call fails
 *               ILLEGAL_PARAMTER   -   If wrong parameter is passed
 *
 *******************************************************************************/
STATUS APIGetAspectRatioAndDisplayFormat (UBYTE video_out_group_id,
            DF_SETTINGS_TYPE df_type, TV_ASPECT_RATIOS *aspect_ratio,
            DISPLAY_FORMAT *display_format, DF_OVERRIDE_TYPE* override_type);

/******************************************************************************
 * Function: APIGetCurrentDisplayFormat

 ******************************************************************************/
 /*!
 *  \brief      This API is used to get the currently applied aspect ratio and
 *              the display format used for a particular video output group.
 *
 *  \param[in]  video_out_group_id  Indicates the  group of video output port
 *                                  from which the settings have to be copied
 *
 *  \param[out] aspect_ratio        Pointer to the variable where the current
 *                                  aspect ratio for all the display devices
 *                                  connected to the video_output_group should
 *                                  be copied
 *  \param[out] display_format      Pointer to the variable where the display
 *                                  format of the video_output_group should
 *                                  be copied
 *
 *  \return      OK                 -   Successful call
 *               ERROR              -   If internal function call fails
 *               ILLEGAL_PARAMTER   -   If wrong parameter is passed
 *
 *******************************************************************************/
STATUS APIGetCurrentDisplayFormat (UBYTE video_out_group_id,
                                             TV_ASPECT_RATIOS *aspect_ratio,
                                             DISPLAY_FORMAT *display_format);


/******************************************************************************
 * Function: APISetOutputVideoWindowXt

 ******************************************************************************/
/*!
*  \brief   Function to set the output window with the given dimensions
*
*  \param[in]   video_out_group_id  The id of the video group to which the output
*                                   video window has to be applied
*  \param[in]   x                   horizontal value of top left corner of output
*                                   window in pixels
*  \param[in]   y                   vertical value of top left corner of output
*                                   window in rows
*  \param[in]   width               width of output window in pixels
*  \param[in]   height              height of output window in rows
*
*  \return      OK                 -   Successful call
*               ERROR              -   If internal function call fails
*               ILLEGAL_PARAMTER   -   If wrong parameter is passed
*
******************************************************************************/
STATUS APISetOutputVideoWindowXt (UBYTE video_out_group_id,
                                   USHORT x,
                                   USHORT y,
                                   USHORT width,
                                   USHORT height);

/******************************************************************************
 * Function: APISetInputVideoWindowXt

 ******************************************************************************/
/*!
*  \brief   This API is used to set the input video window for a particular
*           video output group. This window determines the area of input video
*           to be selected for display.
*
*  \param[in]   video_out_group_id  The id of the video group to which the input
*                                   video window has to be applied
*  \param[in]   horz_ratio          Horizontal point in the incoming video which
*                                   corresponds to the top left hand corner of
*                                   the area to be displayed.
*  \param[in]   vert_ratio          Vertical point in the incoming video which
*                                   corresponds to the top left hand corner of
*                                   the area to be displayed.
*  \param[in]   width               Width of the area in percentage of input
*                                   video size
*  \param[in]   height              Height of the area in percentage of input
*                                   video size
*
*  \return      OK                 -   Successful call
*               ERROR              -   If internal function call fails
*               ILLEGAL_PARAMTER   -   If wrong parameter is passed
*
******************************************************************************/
STATUS APISetInputVideoWindowXt (UBYTE video_out_group_id,
                                  USHORT horz_ratio,
                                  USHORT vert_ratio,
                                  USHORT width_ratio,
                                  USHORT height_ratio);

/******************************************************************************
 * Function: APIEnableIOVideoWindowsXt

 ******************************************************************************/
/*!
*  \brief   This routine allows the application to individually enable/disable
*           the input and output video windows for a particular video output group.
*
*  \param[in]   video_out_group_id      type of video output group
*
*  \param[in]   input_enable            TRUE enables the input window
*                                       FALSE disables the input window
*
*  \param[in]   output_enable           TRUE enables the output window
*                                       FALSE disables the output window
*
*  \return      OK                 -   Successful call
*               ERROR              -   If internal function call fails
*               ILLEGAL_PARAMTER   -   If wrong parameter is passed
*
******************************************************************************/
STATUS APIEnableIOVideoWindowsXt(UBYTE video_op_group_id,
                              BOOLEAN input_enable, BOOLEAN output_enable);

/******************************************************************************
 * Function: APIMoveOutputVideoWindowXt

 ******************************************************************************/
 /*!
 *  \brief   This routine is similar to  APISetOutputVideoWindow. The extra
 *           parameter is to control the speed of moving the window.  When
 *           output windows are not enabled, this command's behaviour is
 *           identical to APISetOutputVideoWindow.  When output windowing
 *           is enabled the window is moved in N stepsto the specified
 *           position and size.  Unlike the input window, the output window
 *           parameters are specified in absolute values.
 *
 *  \param[in]  x   horizontal value of top left corner of output window in pixels
 *  \param[in]  y   vertical value of top left corner of output window in pixels
 *  \param[in]  width   width of output window in pixels
 *  \param[in]  height  height of output window in pixels
 *  \param[in]  steps   Number of steps (frames ) to execute the move.
 *
 *  \return      OK                 -   Successful call
 *               ERROR              -   If internal function call fails
 *               ILLEGAL_PARAMTER   -   If wrong parameter is passed
 *
 ******************************************************************************/

STATUS APIMoveOutputVideoWindowXt (UBYTE video_output_group_id,
                     USHORT x, USHORT y, USHORT width, USHORT height,  USHORT steps);

/**************************************************************************
 * Function: APISelectAndStoreOverrideLanguage

 ***************************************************************************/
 /*!
 * \brief       The API can be used to enable/disable a service to
 *              override a particular language.
 *              1. During enable, the API has 2-step action:
 *                 a. To override the current decoding audio/subtitle with
 *                    requested one.
 *                 b. To remember the overridden language for this particular
 *                    service for future use when we tune back to same service.
 *
 *              2. During disable, Application calls the API with override
 *                 selection as none. COMPONENT_OVERRIDE_SELECTION_NONE option
 *                 within the structure COMPONENT_OVERRIDE_SELECTION_INFO
 *                 can be used for this purpose.
 *
 * \param[in]   xconnection        required xconnection value
 * \param[in]   serv_lang_pref     pointer to structure with service reference
 *                                 & the ISO language code.
 *
 * \param[in]   info               structure to hold the required parameters
 *                                 to select the required audio as override.
 *
 * \return      OK                 successful set of audio language.
 *              ILLEGAL_PARAMETER  when the parameter is wrong
 *              ILLEAGAL_FEATURE   if the feature is not supported
 *
 *************************************************************************/
STATUS APISelectAndStoreOverrideLanguage( XCONNECTION xconnection,
                                          SERVICE_OVERRIDE_LANGAUGE_PREFERENCE *serv_lang_pref,
                                          COMPONENT_OVERRIDE_SELECTION_INFO *info );
/************************************************************************
 * Function: APISetNumberOfTuners

 ************************************************************************/
 /*!
 *
 * \brief      This API is used to set number of tuners for particular
 *             frontend type. Need to be called at the bootup before
 *             initiating any xconnection related operation in degraded
 *             mode(at present).
 *
 * \param[in]  frontend_type:    Type of Frontend for which number of tuners
 *                               need to be set.
 * \param[in]  num_of_tuners:    Total number of tuner to be set.
 *
 * \return     OK  -  Success
 *             ILLEGAL_PARAMETER - If number of tuners passed is equal to 0
 *                                 or greater than total tuners present for
 *                                 frontend or Invalid frontend type is passed.
 *
 ************************************************************************/
STATUS APISetNumberOfTuners(FRONTEND_TYPE frontend_type, UBYTE num_of_tuners);

 /************************************************************************/
 /*!
 *  Function Name : APIGetNumberOfTuners
 *
 *  \brief   : This API is used to get number of active and total tuners for particular
 *                  frontend type.
 *
 * \param[in]  : frontend_type - Type of Frontend.
 * \param[out] : num_active_tuners -  number of tuners set by APISetNumberOfTuners. If not set
 *                                                   by the API, will return total number of tuners..
 * \param[out] :total_num_tuners - total number of tuners of frontend type.
 *
 * \return       :  OK - successful call
 *                  ILLEGAL_PARAMETER  null pointer input or invalid frontend type.
 *
 ******************************************************************************/
STATUS APIGetNumberOfTuners(FRONTEND_TYPE frontend_type, UBYTE *num_active_tuners , UBYTE *total_num_tuners  );

 /******************************************************************************
  *
  *  Function Name : APIEnableBouquetEx
  ******************************************************************************/
  /*!
  *  \brief                          Enable/Disable the acquisition of the BAT.
  *  \param[in]                  ADDITIONAL_BOUQUET_INFO* bouquets
  *  \param[in]                  USHORT no_of_bouquets
  *
  *  \return                       STATUS      Value returned by the "Action" function
  *
  ******************************************************************************/
 STATUS APIEnableBouquetEx(ADDITIONAL_BOUQUET_INFO* bouquets, USHORT no_of_bouquets);


/******************************************************************************
 * Function: APIGetServiceStatusInfo
 ******************************************************************************/
 /*!
 *
 * \brief      This API is used to get the reasons for service
 *                unavailable status
 *
 * \param[in]  xconnection : xconnection no
 * \param[in]  service_status - service status which we posted to engine.
 * \prama[out] serv_status_info - will be updated with reasons for the service
 *                               unavailable status
 *
 * \return     OK - Success
 *             ILLEGAL PARAMETER -  1) If NULL Pointer is passed
 *                                  2) If invalid status is passed other
 *                                     than status SS_SERVICE_UNAVAILABLE
 *                                  3) If xconnection is invalid
 *
 ******************************************************************************/
STATUS APIGetServiceStatusInfo(XCONNECTION xconnection,
                                SERVICE_STATUS service_status,
                                SERVICE_STATUS_ADDITIONAL_INFO *serv_status_info);


/*******************************************************************************
 * Function: APIGetDeviceInfoByXconnection
 ******************************************************************************/
 /*!
 *  \brief         : Gets the device info based on input xconnection and device
 *                  type such as tuner.
                    1. Tuner device number is returned for requested tuner.
 *                  This api can be further extended to query info about other
 *                  devices if required by application.
 *
 *  \param[in]    : IN: Xconnection
 *                  IN: device_type
 *                : OUT: device_info    For tuner device, tuner number is given.
 *
 *  \return       : STATUS:
 *                : ILLEGAL_PARAMETER :- If Null pointer input or
 *                                       invalid xconnection or
 *                                       invalid device type is given.
 *                : OK : If required devie info can be obtained.
 *
 ******************************************************************************/
STATUS APIGetDeviceInfoByXconnection(XCONNECTION xconnection, API_DEVICE_TYPE device_type, API_DEVICE_INFO *device_info);


/******************************************************************************
 * Function: APISelectOverrideLanguageInAdvance
 ******************************************************************************/
 /*!
 *
 * \brief        1) This API is used by the Application to call the Core for storing
 *               the override languageof a specified component type. Till now we
 *               are remembering preference language in core and overridden language
 *               in EPG engine. So in Review buffer playback, Component PID will be
 *               selected initially with preference settings in Core and then second
 *               time with override language.
 *
 *               2) From now, while destroying Xconnection EPG Engine has to call this
 *               API with overriden information. Where core will store this overriden
 *               information which is used by next decoder Xconnection.
 *
 * \param[in]    xconnection : xconnection number
 * \param[in]    info : component override selection info
 *                      for which the language should be set
 * \param[in]    language : overridden language for the specified
 *                                  component
 * \param[in]    next_xconn_type : upcoming Xconnection type
 *
 * \return       OK - Success
 *               ILLEGAL PARAMETER - One or more parameters is erroneous.
 *
 ******************************************************************************/
 STATUS APISelectOverrideLanguageInAdvance (XCONNECTION xconnection,
                                             COMPONENT_OVERRIDE_SELECTION_INFO *info,
                                             ISO639 *language, XCONNTYPE next_xconn_type);

/******************************************************************************
 * Function: APISelectOverrideLanguageInAdvanceEx
 ******************************************************************************/
 /*!
 *
 * \brief        1) This API is used by the Application to call the Core for storing
 *               the override languageof a specified component type. Till now we
 *               are remembering preference language in core and overridden language
 *               in EPG engine. So in Review buffer playback, Component PID will be
 *               selected initially with preference settings in Core and then second
 *               time with override language.
 *
 *               2) From now, while destroying Xconnection EPG Engine has to call this
 *               API with overriden information. Where core will store this overriden
 *               information which is used by next decoder Xconnection.
 *
 * \param[in]    xconnection : xconnection number
 * \param[in]    info : component override selection info
 *                      for which the language should be set
 * \param[in]    language : overridden language for the specified
 *                                  component
 *\param[in]    subtitle info
 *
 * \param[in]    next_xconn_type : upcoming Xconnection type
 *
 * \return       OK - Success
 *               ILLEGAL PARAMETER - One or more parameters is erroneous.
 *
 ******************************************************************************/
 STATUS APISelectOverrideLanguageInAdvanceEx( XCONNECTION xconnection,
                                                       COMPONENT_OVERRIDE_SELECTION_INFO *info,
                                                       ISO639 *language,
                                                       SUBTITLE_INFO * subtitle_info,
                                                       XCONNTYPE next_xconn_type
                                                     );


/*! @} */



/*! @} */

/*! \ apisvm restart capabilities temporary defines
 * @{
 */

/*! \brief  Type of restart capability request*/




/*******************************************************************************
 *
 * Function Name :  APIGetRestartCatchupCapabilities
 *
 * \brief    :  1) This API will be used to get restart-tv capabilities, for input event or service.
 *
 * \param[in] -  req_type :Type of request, request can be any one of,
 *                           RESTART_SERVICE_AVAILABILITY
 *                           RESTART_EVENT_AVAILABILITY,
 *                           CATCH_UP_AVAILABLITY,
 *                           RESTART_SERVICE_URL,
 *                           RESTART_EVENT_URL
 *
 * \param[in] -  req_obj : It can be a dvb event reference or service reference
 *
 * \param[in] -  resp_obj : If the request type is,
 *                      1.  RESTART_SERVICE_AVAILABILITY, then the response contains,
 *                      availability field and url length and
 *                      window depth
 *                      2.  RESTART_EVENT_AVAILABILITY, then the response contains,
 *                      availability field and url length
 *                      3.  CATCH_UP_AVAILABLITY Meant for future usage
 *                      4.  RESTART_SERVICE_URL,response contains url
 *                      5.  RESTART_EVENT_URL , response contains url
 *
 * \return        :  OK - Success
 *                      ILLEGAL PARAMETER - One or more parameters is erroneous.
 *
 ******************************************************************************/
STATUS APIGetRestartCatchupCapabilities(RESTART_CATCHUP_PROPERTY req_type, void* req_obj, void* resp_obj);

/******************************************************************************
 * Function: APISetNWFPlbDeliveryParameters
 ******************************************************************************/
 /*!
 *
 * \brief       This function has to be called by the Application to register
 *              delivery parameters for IP related features and Cable VOD.
 *
 * \param[in]   service_ref - #SERVICE_REF of the service that has to be registered.
 * \param[in]   delivery_params - #IP_DELIVERY_DESC_EX - The actual tuning parameters.
 *
 * \param[out]
 *
 * \return      #OK                - Success Scenario
 *              #ERROR             - When setting the params fails for some reason
 *              #ILLEGAL_PARAMETER - If the given parameters are erroneous.
 *
 ******************************************************************************/
STATUS APISetNWFPlbDeliveryParameters(
            SERVICE_REF *service_ref,
            IP_DELIVERY_DESC_EX *delivery_params );

/******************************************************************************
 * Function: APIClearNWFPlbDeliveryParameters
 ******************************************************************************/
 /*!
 *
 * \brief      This API has to be called by Application the data that was
 *             registered via #APISetNWFPlbDeliveryParameters.
 *
 * \param[in]  service_ref - #SERVICE_REF that was registered.
 *
 * \prama[out] None.
 *
 * \return     #OK                - The registration is successfully cleared.
 *             #ILLEGAL_PARAMETER - If the given parameters are erroneous.
 *             #ERROR             - When clearing the params fails for some reason
 *
 ******************************************************************************/
STATUS APIClearNWFPlbDeliveryParameters ( SERVICE_REF *service_ref );

/******************************************************************************
 * Function: APISetFrontEndTypes
 ******************************************************************************/
 /*!
 *
 * \brief      This API will be used to set number of frontend types used
 *             in the selected mode of STB operation
 *
 * \param[in]  FRONTEND_TYPE *frontend_type - array of frontend types
 * \param[in]  UBYTE num_of_frontend_types - number of frontend types
 *
 *
 * \return     OK - Success
 *             ILLEGAL_PARAMETER - Parameter check failure
 *
 ******************************************************************************/
STATUS APISetFrontEndTypes(FRONTEND_TYPE *frontend_type, UBYTE num_of_frontend_types);

/******************************************************************************
 * Function: APIGetFrontEndTypes
 ******************************************************************************/
 /*!
 *
 * \brief      This API will be used to get the number of frontend types used
 *             in the selected mode of STB operation.
 *
 * \param[out] FRONTEND_TYPE *frontend_type - array of frontend types
 * \param[out] UBYTE num_of_frontend_types - number of frontend types
 *
 *
 * \return     OK - Success
 *             ILLEGAL_PARAMETER - Parameter check failure
 *
 ******************************************************************************/
STATUS APIGetFrontEndTypes(FRONTEND_TYPE *frontend_type, UBYTE *num_of_frontend_types);

/******************************************************************************
 * Function: APISetInstallationMode
 ******************************************************************************/
 /*!
 *
 * \brief      This API will be used to set installation mode
 *             selected during the FTI
 *
 * \param[in]  [IN] USHORT installationMode  - Mode of Installation
 *              INSTALLATION_MODE enum has the different type of modes
 *
 * \return     OK - Success
 *             ILLEGAL_PARAMETER - Parameter check failure
 *
 ******************************************************************************/
STATUS APISetInstallationMode(USHORT installation_Mode );


/******************************************************************************
 * Function: APIGetInstallationMode
 ******************************************************************************/
 /*!
 *
 * \brief      This API will be used to get the current installation mode
 *
 * \param      [OUT] USHORT *installation_Mode - current installated mode
 *
 * \return     STATUS: OK - Success.
 *             ILLEGAL_PARAMETER - On parameter check failure
 *
 ******************************************************************************/
STATUS APIGetInstallationMode(USHORT* installation_Mode);


/******************************************************************************
 * Function: APIConfigureSoundMixWeightWithAudioDecoder
 ******************************************************************************/
 /*!
 *
 * \brief       This API is used to configure the mixing weights of audio decoder
 *              output and PCM player output run time at the audio mixer level.
 *
 * \param[in]   API_SOUND_DEVICE_CONFIG sound_device_config -  sound_device_config
 *              structure which contains sound device number and Weight of the sound
 *              device output to be heard.The valid range is 0 to 100.
 *
 *
 * \return     OK - Success
 *             NOT_OK - Execution Failure
 *             ILLEGAL_PARAMETER - Parameter check failure
 *             ILLEGAL_FEATURE - If karaoke application is not supported
 *              & for hdi boxes
 *             Note: API returns the above values as returned by HDISHIM calls
 *
 ******************************************************************************/
STATUS APIConfigureSoundMixWeightWithAudioDecoder(API_SOUND_DEVICE_CONFIG sound_device_config );

/******************************************************************************
 * Function: APIEnableSoundMixing
 ******************************************************************************/
 /*!
 *
 * \brief       This API is used to start /stop processing the incoming audio from
 *              sound device and mixing it with the audio from audio decoder at the
 *              audio mixer level.
 *
 * \param[in]   DEVIC_NO device_num - Device Number of sound device
 * \param[in]   BOOLEAN enable - If TRUE, start sound mixing
 *              If FALSE , stop sound mixing
 *
 * \return      OK - Execution succeeded.
 *              NOT_OK - Execution Failure
 *              PARAMETER_ERROR - Invalid Parameter
 *              ILLEGAL_FEATURE - If karaoke application is not supported
 *              & for hdi boxes
 *              Note: API returns the above values as returned by HDISHIM calls
 *
 ******************************************************************************/
STATUS APIEnableSoundMixing (DEVICE_NO device_num, BOOLEAN enable );

/******************************************************************************
 * Function: APISetSoundDeviceSilenceThreshold
 ******************************************************************************/
 /*!
 *
 * \brief       This API is used to to configure the silence threshold
 *              for the sound device
 *
 * \param[in]   DEVIC_NO device_num - Device Number of Sound Device
 * \param[in]   BYTE threshold_value - threshold_value can range from
 *              [-120 to 0dB]
 *
 * \return      OK - Execution succeeded.
 *              NOT_OK - Execution Failure
 *              PARAMETER_ERROR - Invalid Parameter
 *              ILLEGAL_FEATURE - If karaoke application is not supported
 *              and for hdi boxes
 *              Note: API returns the above values as returned by HDISHIM calls
 *
 ******************************************************************************/
STATUS APISetSoundDeviceSilenceThreshold (DEVICE_NO device_num, BYTE threshold_value );
/******************************************************************************
 * Function: APIConfigure3DSignalling

******************************************************************************/
 /*!
 *
 * \brief        This API is used by the Application to configure the
 *               signalling of the 3D
 *               status to HDMI device connected to STB through HDMI port.
 *
 *
 * \param[in]    pointer to HDMI_EXTENDED_CONFIG
 *
 * \return       OK - Successful call
 *               NOT_OK - Not Succesful
 *               ILLEGAL_PARAMETER - Illegal parameter
 *
 ***********************************************************************/
 STATUS APIConfigure3DSignalling (DEVICE_NO hdmi_device_no, HDMI_EXTENDED_CONFIG *hdmi_config);

/******************************************************************************
 * Function: APIGet3DCapabalities

******************************************************************************/
 /*!
 *
 * \brief        This API is used by the Application to get the HDMI 3D
 *               capabilities
 *               before configuring the signalling of the 3D status to the
 *               HDMI device
 *               connected to STB through HDMI port.
 *
 * \param[out]   hdmi_3D_vsi_caps - structure defining HDMI 3D capabilities
 *
 * \return       OK - Successful call
 *               NOT_OK - Not Succesful
 *               ILLEGAL_PARAMETER - Illegal parameter
 *
 ******************************************************************************/
 STATUS APIGet3DCapabilities (DEVICE_NO hdmi_device_no, HDMI_3D_VSI_CAPS *hdmi_3D_vsi_caps);

/******************************************************************************
 * Function: APISetSPD

******************************************************************************/
 /*!
 *
 * \brief        This API is used by the Application to set the vendor and
 *               product description details after getting HDMI 3D
 *               capabilities.
 *
 * \param[in]    pointer to HDMI_SPD
 *
 * \return       OK - Successful call
 *               NOT_OK - Not Succesful
 *               ILLEGAL_PARAMETER - Illegal parameter
 *
 *****************************************************************************/
 STATUS APISetSPD (DEVICE_NO hdmi_device_no, HDMI_SPD *hdmi_spd);

/******************************************************************************
 * Function: APISetSubtitleUserPref
 ******************************************************************************/
 /*!
 *
 * \brief       Based on the Subtitle menu settings , Engine will call this API to set the
 *                       User preference of the Subtitle[NONE, SUBTITLE, CLOSED CAPTION or BOTH]
 *
 * \param       sub_user_pref [IN]
 *                   xconnection [IN]
 *
 * \return       OK - Successful call
 *               NOT_OK - Not Succesful
 *             ILLEGAL_PARAMETER - Parameter check failure
 *
 ******************************************************************************/
STATUS APISetSubtitleUserPref(SUBTITLE_USER_PREF sub_user_pref, XCONNECTION xconnection);

/******************************************************************************
 * Function: APIGetABRDiagnosticParameter
 ******************************************************************************/
 /*!
 *
 * \brief       This function gets the diagnostic parameter specified by
 *              the diagnostic_type argument.
 *
 * \param       diagnotic_type    - The type of diagnostic parameter to get
 *
 * \return      OK if successful, CALLING_PARAMETER_ERROR if undefined
 *              diagnostic type or ERROR if parameter could not be obtained.
 *
 ******************************************************************************/
STATUS APIGetABRDiagnosticParameter(XCONNECTION xconn , void* diagnostic_info , UBYTE res);

/******************************************************************************
 * Function: APIRemoteActionUpdateError
 ******************************************************************************/
 /*!
 *
 * \brief       This function is used to update the error based on feature ID.
 *
 * \param       feature_id    - FEATURE_CONTENT STREAMING/ FEATURE SYNC AND GO
 * \param       identifier    - Context of remote action
 * \param       error_code    -  Error code to map
 * \return      OK if successful, in updating the error code
 *              NOT_OK            if error code cannot be updated
 *
 ******************************************************************************/

STATUS APIRemoteActionUpdateError (FEATURE_ID feature_id, REMOTE_ACTION_IDENTIFIER *identifier, ULONG error_code);

/******************************************************************************
 * Function: APIGetComponentEsInfo
 ******************************************************************************/
 /*!
 *
 * \brief       This function gets the ES information for a given type of component
 *              i.e., Audio, Video or other. It provides all the available modules
 *              for the given type.
 *
 * \param[in]     xconnection       The xconnection for which the PMT data is requested.
 * \param[in]     comp_type         The component type for which data is requested.
 * \param[in/out] num_of_modules    The number of modules' data expected is given as input;
 *                                  If the API request is successful, then upon return
 *                                  this variable will be filled with the actual number
 *                                  of modules' information returned.
 * \param[out]    info              This is filled with the information as available in PMT
 *                                  if the API request is succesful. The size of this array
 *                                  of structure when the API is called must be equeal to
 *                                  the input value of #num_of_modules.
 *
 * \return      OK                  If successful
 *              ERROR               If inputs are valid, but something else is wrong.
 *              ILLEGAL_PARAMETER   If inputs are invalid (NULL pointer/enum out of value)
 *
 ******************************************************************************/
STATUS APIGetComponentEsInfo( XCONNECTION xconnection, ES_COMPONENT comp_type, MODULE_ES_INFO* info, UBYTE *num_of_modules );

/******************************************************************************
 * Function: APICheckForValidIF
 ******************************************************************************/
 /*!
 *
 * \brief       This function is used to check the given frequency falls in the
 *              IF range (950 MHZ to 2150 MHZ) or not.
 *
 * \param       local_osc_freq    - It tells the LNB Oscillator frequency.
 *                                  In case of C band LNB, this function will be
 *                                  called only once, since C band LNB has only
 *                                  one oscillator (5150 MHZ). For KU band,
 *                                  this function will be called twice with
 *                                  low band Oscillator (9750 MHZ) and high band oscillator.
 *
 *              signal_freq       - Given Tuning frequency.
 *
 * \return      OK - Given frequency is valid one.
 *              NOT_OK - Invalid frequency given.
 *
 ******************************************************************************/
STATUS APICheckForValidIF(ULONG local_osc_freq, ULONG signal_freq);

/******************************************************************************
* Function: APISetWatermarkingData
******************************************************************************/
/*!
*
* \brief             This API will set the water marking data with the lower layer.
*                       The feature is used to trace the illegal video distributers.
*                       Application should call this API as soon as a valid smart card
*                       is inserted or present. Currently in evolution application is passing
*                       smart card id in low value.
*                       Please see APIEnableWatermarking() for more details.
*
* \param            IN: watermarking_data.
*
* \return       : STATUS:
*                : OK     : Successful call.
*                : NOT_OK  : Not Successful.
*                : FEATURE_NOT_SUPPORTED : If the feature is not supported
*
******************************************************************************/
STATUS APISetWatermarkingData(WATERMARKING_DATA *watermarking_data);

/******************************************************************************
* Function: APIEnableWatermarking
******************************************************************************/
/*!
*
* \brief             This API will enable or disable watermarking with the lower layer.
*                       The feature is used to trace the illegal video distributers.
*                       When the content(as of now PDL) is played out STB will add the Card ID
*                       with each Audio/Video frame. Prior to this call Card ID needs to be
*                       set with lower layer by using APISetWatermarkingData().
*
* \param            IN: xconn:	Decoders xconnection number. From this decoder will be extracted.
*                        IN: enabled: Boolean value which enables/disables watermarking. At the time of
*                       playback start enable will be TRUE and at the time of Stop it should be FALSE.
*
* \return       : STATUS:
*                : OK     : Successful call.
*                : NOT_OK  : Not Successful.
*                : FEATURE_NOT_SUPPORTED : If the feature is not supported
*
******************************************************************************/

STATUS APIEnableWatermarking(XCONNECTION xconn, BOOLEAN enabled);

/******************************************************************************
* Function: APIGetRemoteClientInfo
******************************************************************************/
/*!
*
* \brief             This API will get the remote device information based on
*                    the passed client id.
*
* \param            IN: remote_client_id: Client id for which information is
*                       required
*                   OUT: client_info:     Remote client information
*
* \return       : STATUS:
*                : OK                : Successful call
*                : INVALID_PARAMETER : If input parameters are not valid
*                : NOT_OK            : Not Successful
*
******************************************************************************/

STATUS APIGetRemoteClientInfo(ULONG remote_client_id, REMOTE_CLIENT_INFO *client_info);

/******************************************************************************
* Function: APIDataServiceAction
******************************************************************************/
/*!
*
* \brief    Initiates data service actions
*           DATA_SERVICE_ACTION_TYPE_ENABLE  :
*                   Service id of this service type shall be identified from SDTA/SDT
*                   PMT collection shall be triggered in this service in common xconn
*                   PMT shall be notified to MHC
*           DATA_SERVICE_ACTION_TYPE_DISABLE :
*                   PMT collection shall be stopped in this service
*
* \param            IN: ds_action       : data service action
*                   IN: ds_action_param : data service action param
*
* \return       : STATUS:
*                : OK                : Successful call
*                : INVALID_PARAMETER : If input parameters are not valid
*                : NOT_OK            : Not Successful
*
******************************************************************************/
STATUS APIDataServiceAction(DATA_SERVICE_ACTION_TYPE ds_action, DATA_SERVICE_ACTION_PARAM *ds_action_param);

/******************************************************************************
 * Function: APIRegisterNotificationHandlerCB
 ******************************************************************************/
 /*!
 *  Function Name       . APIRegisterNotificationHandlerCB
 *  \brief              . This API will be used by Application to set the
 *                        middleware notfication callback handler function.
 *
 *                        API Behaviour for following sequential calls
 *                        ============================================
 *                        APIRegisterNotificationHandlerCB("C_NAME", (EM1 | EM2), clbk_fn);     : New client registeration
 *                              clbf_fn is registered for events EM1 and EM2
 *
 *                        APIRegisterNotificationHandlerCB("C_NAME", (EM3), clbk_fn);           : Update for events
 *                              clbf_fn is registered for three events EM1, EM2 and EM3
 *
 *                        APIRegisterNotificationHandlerCB("C_NAME", (EM1), NULL);              : Deregisteration for event EM1
 *                              clbf_fn is deregistered for EM1, therefore only EM2 and EM3 are notified
 *
 *                        APIRegisterNotificationHandlerCB("C_NAME", (EM2|EM3), NULL);          : Complete client deregisteration
 *                              clbf_fn is deregistered for EM2 & EM3, since clinet "C_NAME" is no more
 *                              registered for any events, core deletes internal client referance.
 *
 *
 *  \param[in]      client      - String carrying client name.
 *  \param[in]      event_mask	- events to be notified to the handler.
 *					              Only Content streaming related events will
 *                                be notified.
 *
 *  \param[in]      nofity_cb   - The function pointer of the callback function.
 *
 *
 *  \return         STATUS		  ILLEGAL_FEATURE/ ILLEGAL_PARAMETER /
 *                                STATUS_NOT_HANDLED / OK
 *
 *
 ******************************************************************************/
STATUS APIRegisterNotificationHandlerCB(const UBYTE* client,
                    ULONG event_mask, FP_CORE_NOTIFICATION_HANDLER_CB notify_cb);

/******************************************************************************
* Function: APIEnableHeartbeatOperation
******************************************************************************/
/*!
*
* \brief             This API will initiate the heartbeat operation with the default gateway as per the application request.
*
* \param            enables     :   TRUE    Enables heartbeat operation
*                                        :   FALSE    Disables heartbeat operation
*
* \return       : STATUS:
*                : OK                : Successful call
*                : FEATURE_NOT_SUPPORTED : If Heartbeat feature is not defined
*
******************************************************************************/
STATUS APIEnableHeartbeatOperation(BOOLEAN enabled);

/******************************************************************************
* Function: APIConnectToGateway
******************************************************************************/
/*!
*  Function Name       . APIConnectToGateway
*  \brief              . This API will be used by Application to connect
*                        and status will be send via status handler callback function.
*                        function.
*  \param[in]      device_udn      - Media Gateway Device UDN.
*
*  \param[in]      nofity_cb   - The function pointer of the callback function.
*
*  \return         STATUS                 FEATURE_NOT_SUPPORTED/ ILLEGAL_PARAMETER /
*                                ERROR / OK
*
*
******************************************************************************/
STATUS APIConnectToGateway(const UBYTE* device_udn,
                                 FP_GATEWAY_STATUS_HANDLER_CB notify_cb);


#ifdef FEATURE_GENIE_SUPPORT
/******************************************************************************
* Function: APIGetXconnDetailsById
******************************************************************************/
/*!
*
* \brief  This API gets Xconn details of a given xconn id
*
* \param    IN : XCONNECTION xconn: Xconn id
*           OUT: XCONN_DETAILS *xconn_details : Xconn details
* \return   : STATUS:
*           : OK if successful else NOT_OK/FEATURE_NOT_SUPPORTED
*
******************************************************************************/
STATUS APIGetXconnDetailsById(XCONNECTION xconn, XCONN_DETAILS *xconn_details);


/******************************************************************************
* Function: APIGetRecordXconnIdByServRef
******************************************************************************/
/*!
*
* \brief  This API gets Record Xconn Id of a given Service ref
*
* \param    IN : SERVICE_REF *serv_ref : service reference
*           OUT: XCONNECTION xconn: Xconn id
* \return   : STATUS:
*           : OK if successful else NOT_OK/FEATURE_NOT_SUPPORTED
*
******************************************************************************/
STATUS APIGetRecordXconnIdByServRef(SERVICE_REF *serv_ref, XCONNECTION *xconn);
#endif /* FEATURE_GENIE_SUPPORT */


/******************************************************************************
* Function: APIGetCommonXconnId
******************************************************************************/
/*!
*
* \brief  This API gets Common Xconn details
*
* \param    OUT: XCONN_DETAILS *xconn_details : Xconn details
* \return   : STATUS:
*           : OK if successful else NOT_OK/FEATURE_NOT_SUPPORTED
*
******************************************************************************/
STATUS APIGetCommonXconnId(XCONNECTION *xconn);

/******************************************************************************
 * Function: APIEnableAudioSync
 ******************************************************************************/
 /*!
 *
 * \brief       This API is used to enable /disable audio/clock sync
 *
 * \param[in]   BOOLEAN enable - If TRUE, enable audio sync
 *              If FALSE, disable audio sync
 *
 * \return      OK - Execution succeeded.
 *              NOT_OK - Execution Failure
 *              PARAMETER_ERROR - Invalid Parameter
 *              Note: API returns the above values as returned by HDISHIM calls
 *
 ******************************************************************************/
STATUS APIEnableAudioSync(BOOLEAN enable);


/*******************************************************************************
*
* Function Name :  APIResetAllOverridenLanguages
* Description   :  If FEATURE_PERSIST_OVERRIDE_AUDIO_LANGAUGE is enabled, delete
*                  the stored preference for all services and reset the RAM cache.
* Parameters    :  None
*
* Changes       :
* Returns       :  OK                 successful set of audio language.
*                  ILLEAGAL_FEATURE   if the feature is not supported
*
******************************************************************************/
STATUS APIResetAllOverridenLanguages(void);

/****************************************************************************
 *
 *  Function Name : APISetSatCRUserBandConfigType
 *  Description   : To set user band config type choosen by user for a particular box.
 *
 *  Arguments In  : User band config set (Box1, Box2, Box3 & etc).
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : OK if succesful
 *                  ILLEGAL_FEATURE
 *                  ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS APISetSatCRUserBandConfigType(ULONG ub_set_used);

/******************************************************************************
 * Function: APISetNetflixOutputCopyProtection
 ******************************************************************************/
 /*!
 *
 * \brief       Based on the levels, Post Netflix output copy protection to SVM task
 *
 * \param       IsBestEffort [IN]
 * \param       is_best_effort_analog [IN]
 *
 * \return       void
 *
 ******************************************************************************/

void APISetNetflixOutputCopyProtection(BOOLEAN IsBestEffort, BOOLEAN is_best_effort_analog);

/****************************************************************************
 *
 *  Function Name : APIHddReady
 *  Description   : To notify core that HDD is ready for use. It can be because of two reasons
                            1. HDD was in spin down mode and it's been spin up
                            2. HDD was ready for use, mark it in use and notify
 *
 *  Arguments In  : None
 *
 *  Modifies      : Nothing.
 *
 *  Returns       : OK if succesful
 *                  Error number in case OSQEasyPost returns error.
 *
 ******************************************************************************/
STATUS APIHddReady(void);

/****************************************************************************
 *
 *  Function Name : APIControlHardwareDevices
 *  Description   : To close and open any CDI device either in group or individual
 *  whenever applicatins needs so.
 *
 *  Arguments In  : HDW_CTRL_ACTION
 *
 *  Modifies      : CDI device states.
 *
 *  Returns       : OK if succesful
 *                  Error number in case OSQEasyPost returns error.
 *
 ******************************************************************************/
STATUS APIControlHardwareDevices(HDW_CTRL_ACTION action_req);


/*******************************************************************************
 *
 *  Function Name : APIXSwitchSystemModeExternal
 *  Description   : Switching SystemMode Helper to external app mode
 *
 *  Parameters    : none
 *  Changes       : Switching the systemmode helper to external mode
 *  Returns       : STATUS : OK : If switch mode is success or stubbed
 *                           ERROR : If swtich mode failed
 *
 *******************************************************************************************/

STATUS APIXSwitchSystemModeExternal(void);



/*******************************************************************************
 *
 *  Function Name : APIXSwitchSystemModeApp
 *  Description   : Switching SystemMode Helper to  app mode ie CDI Mode
 *
 *  Parameters    : none
 *  Changes       : Switching the systemmode helper to Native app mode ie CDI ode
 *  Returns       : STATUS : OK : If switch mode is success or stubbed
 *                           ERROR : If swtich mode failed
 *
 *******************************************************************************************/

STATUS APIXSwitchSystemModeApp(void);



/****************************************************************************
 *
 *  Function Name : CORE_GetRunningAppType
 *  Description   : Returns the type of application currently running(EPG/ITV)
 *
 *  Arguments In  : none
 *
 *  Returns       : ONSCREEN_APP_TYPE_ITV if an ITV app is running.
 *                  ONSCREEN_APP_TYPE_EPG/ONSCREEN_APP_TYPE_NONE if EPG is running.
 *
 ******************************************************************************/
ONSCREEN_APP_TYPE CORE_GetRunningAppType(void);
/****************************************************************************
 *
 *  Function Name : APIReacquireAudioResources
 *  Description   : Interface enable the audio resource, it will re-acquire the
 *                  audio resources and re-start the audio decoding only if was
 *                  previously freed by APIReleaseAudioResources
 *
 *  Arguments In  : none
 *
 *  Modifies      : re-acquires the audio resources and resumes audio decoding
 *
 *  Returns       : STATUS : OK : audio resource enabled
 *                           NOT_OK : error in re-enabling the audio resource
 *                           ILLEGAL_FEATURE : action not supported
 *
 ******************************************************************************/
STATUS APIReacquireAudioResources(void);

/****************************************************************************
 *
 *  Function Name : APIReleaseAudioResources
 *  Description   : Interface free the audio resource, it will stop the
 *                  audio decoding and release the audio resources.
 *
 *  Arguments In  : none
 *
 *  Modifies      : stops the audio decoding and releases the audio resources
 *
 *  Returns       : STATUS : OK : audio resource disabled
 *                           NOT_OK : error in disabling the audio resource
 *                           ILLEGAL_FEATURE : action not supported
 *
 ******************************************************************************/
STATUS APIReleaseAudioResources(void);

/*******************************************************************************
 *
 *  Function Name : APIGetAudioResourcesReleaseStatus
 *  Description   : Interface to get the audio resource released status
 *
 *  Parameters .  : is_released [out] - status of audio resource release
 *
 *  Changes       : none
 *  Returns       : STATUS : OK : ENABLE_AUDIO_RESOURCES_RELEASE enabled
 *                           ILLEGAL_FEATURE : ENABLE_AUDIO_RESOURCES_RELEASE not enabled
 *
 ******************************************************************************/
STATUS APIGetAudioResourcesReleaseStatus(BOOLEAN *is_released);

/******************************************************************************
*  Function Name  : APISetHDCPCopyProtection
*  Description    : Enables or disables HDCP(High bandwidth Digital Content Protection)
*  Parameters     : XCONNECTION xconnection(IN): Xconn id
*                   BOOLEAN enable_hdcp(IN) :HDCP protection enable or disable
*  Returns        : None
*
******************************************************************************/
void APISetHDCPCopyProtection(XCONNECTION xconnection, BOOLEAN enable_hdcp);

/******************************************************************************
*  Function Name : APIConfigureCompositePort
*  Description   : Enables or disables composite video and audio
*  Parameters    : BOOLEAN enable_composite(IN) :enable or disable composite port
*  Returns       : STATUS : OK : on Success
 *                          NOT_OK : on Failure
*
******************************************************************************/
STATUS APIConfigureCompositePort(BOOLEAN enable_composite);

/****************************************************************************
 *
 *  Function Name : APIEnableGFXClients
 *  Description   : Enables/Disables the graphics operations from MW clients like
 *                  Covert/Overt Finger Print, Subtitle, Teletext etc.
 *
 *  Arguments In  : gfx_actions_enable       TRUE: enable GFX Client actions,
 *                                           FALSE: disable GFX Client actions
 *  Modifies      : Resumes or Suspends Graphics actions from MW Graphics clients
 *
 *  Returns       : STATUS : OK if able to Resumes or Suspends Graphics actions
 *                           NOT_OK : if not able to Resumes or Suspends Graphics actions
 *
 ******************************************************************************/
STATUS APIEnableGFXClients(BOOLEAN gfx_actions_enable);

/******************************************************************************/
/*!
 *  brief               This function is used to play the pcm data through PCM player
 *  param[in]           pcm_play_data               PCM data
 *  return              STATUS
 *                        OK                         Play successful.
 *                        FEATURE_NOT_SUPPORTED      Feature is not supported.
 *
 *******************************************************************************/
STATUS APIPcmPlayerInjectData(PCM_AUDIO_DATA pcm_data);

/******************************************************************************/
/*!
 *  brief               This function is used to stop the pcm data being played
 *  param[in]           inject_mode = TRUE, stop the pcm data injection
 *                      FALSE, stop player
 *  return              STATUS
 *                      OK                         Play successful.
 *                      FEATURE_NOT_SUPPORTED      Feature is not supported.
 *
 *******************************************************************************/
STATUS APIPcmPlayerStopInjectingData(void);

/*! @} */

#endif
