/*****************************************************************************
*  Copyright (c) 1995-1999  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    API Phase 2.5
*  Task/Module Name    :    API
*  File Name           :    apitype.h
*  Author              :    Peter Rogers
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
*  $Revision:   1.15  $$Author:   prathimak  $$Date:   Jul 31 2007 15:22:30  $
*
******************************************************************************/
/* Phase 4.0 - Merged on top of 1.8.1.0 */

#ifndef APITYPE_H
#define APITYPE_H

/* ----------- The following used to be in TYPE.H in the CORE project but are not in TYPE.H in CORE1 project */

#ifdef ENABLE_LP64_SUPPORT
#include "stddef.h"            // add here to redefined size_t which is done in later part. Redifining size_t cause error if compiled with gnu++11 option for cpp file.
#endif/*ENABLE_LP64_SUPPORT*/

#include <stdint.h>     // added here as generic includes

/*! \file apitype.h
 *
 * \brief API for Generic Type Definition Module.s
 */

/**************
 *  Defines         *
 **************/

/*! \ingroup apireturn_types
 * \brief   general event handler return codes
 * @{
 */
#define ERROR                   0xFFFF
                         /*!< Error during processing */
#define STATUS_DEFER_DEFAULT    0xFFFE
                         /*!< Default case */
#define STATUS_CONTINUE         0xFFFD
                      /*!< continue with the processing */
#define STATUS_NOT_HANDLED      0xFFFC
                            /*!< status is not handled */
#define ILLEGAL_FEATURE         0xFFFB
                            /*!< Feature not allowed */
#define ILLEGAL_PARAMETER       0xFFFA
                         /*!< Parameter not allowed */
#define PROTOCOL_NOT_SUPPORTED  0xFFF8
                         /*!< Protocol not supported */
#define INVALID_TAG             0xFFF9
                                 /*!< Tag is invalid */
/* Values 0xFFF8 and 0xFFF7 are used in Core3.1,
   For compatability with Core3.1 and Core4.0, NVM_TABLE_NOT_FOUND is set to 0xFFF6  */
#define NVM_TABLE_NOT_FOUND     0xFFF6
                        /*!< NVRAM table is not found */

#define NO_DELIVERY_DESC_FOR_REGION  0xFFF5
           /*!< Region does not have delivery description */
#define LOCAL_TIME_NON_EXISTENT      0xFFF4
           /*!< Local time during DST change do not exist */

/*invalid values for series id and ucrid*/
#define INVALID_SERIES_ID           (0x0)
                          /*!< Series ID is not valid */
#define INVALID_UPID                (0x0)
         /*!< Unique Program identifier(PID) is not valid */
#define INVALID_PUSH_ID             (0x0)
                        /*!< Push identifier is not valid*/
#define INVALID_CRID                (0x0)
                                /*!< Crid is not valid*/

#define STATUS_MORE_DATA_AVAILABLE     (0xFFF2)
                        /*!< More data available than the available buffer */

#define STATUS_OOB_SERVER_NOT_AVAILABLE     (0xFFF1)
      /*!< OIG server not available,hence grid window query to be made with GRID_FLAG_IN_BAND*/

/* Service Group Discovery */
#define STATUS_ASYNCHRONOUS                 (0xFFF0)
                            /*!< asynchronous service group*/
#define STATUS_NETWORK_CONNECTIVITY_LOST    (0xFFEF)
/*!< Network connectivity not present */
#define STATUS_GROUP_ID_NOT_ACQUIRED    (0xFFEE)
/*!< Group IDentifier is not acquired */
#define STATUS_GROUP_ID_ACQUISITION_IN_PROGRESS (0xFFED)
/*!< Group IDentifier acquisition is in progress*/

#define TS_NOT_FOUND_IN_NETWORK     0xFFEC

/*! \brief   Default Event Reference for VOD streams (SPTS) */
#define IP_VOD_DEFAULT_SERVICE_ID          (0xFFFF)
            /*!<Default sevice identifier for Internet protocol(IP) Voice on demand(VOD)*/
#define IP_VOD_DEFAULT_TRANSPORT_STREAM_ID (0xFFFF)
    /*!< Default transport stream Identifier forInternet protocol(IP) Voice on demand(VOD)*/
#define IP_VOD_DEFAULT_NETWORK_ID          (0xFFFF)
           /*!< Default network identifier for Internet protocol(IP) Voice on demand(VOD)*/

/*! \brief   Types of IP Address */
#define IPV4_ADDRESS_TYPE   (0) /*!< It is an IPv4 address type */
#define IPV6_ADDRESS_TYPE   (1) /*!< It is an IPv6 address type */

#ifdef FEATURE_HMC_NWMGR_SUPPORTED
#define MAX_IFACE_NAME_LENGTH (10) /*!< Maximum length of the interface name */
#else
#define MAX_IFACE_NAME_LENGTH (6) /*!< Maximum length of the interface name */
#endif

#define HOPPING_TRANSPONDER_NIT_LINKAGE_DESC_LENGTH (255)


/*! \brief   Types of Stream Content ( Refer to DVB Doc: 300468 under component descriptor.) */
#define STREAM_CONTENT_VIDEO              ( 0x01 )
#define STREAM_CONTENT_AUDIO              ( 0x02 )
#define STREAM_CONTENT_DATA               ( 0x03 )
#define STREAM_CONTENT_AC3_AC3_PLUS_AUDIO ( 0x04 )
#define STREAM_CONTENT_AVC_H264_VIDEO     ( 0x05 )
#define STREAM_CONTENT_AAC_AUDIO          ( 0x06 )

/*! \brief   Types of Component Type for MPEG 2 Audio( Refer to DVB Doc: 300468 under component descriptor.) */
/*
 * Value 0x00: Reserved for future use.
 * Value 0x06 to 0x3F: Reserved for future use.
 * Value 0x43 to 0xAF: Reserved for future use.
 * Value 0xB0 to 0xFE: User defined values.
 * Value 0xFF: Reserved for future use.
 */
#define COMPONENT_TYPE_MPEG1_LAYER2_AUDIO_SINGLE_MONO                         ( 0x01 )
#define COMPONENT_TYPE_MPEG1_LAYER2_AUDIO_DUAL_MONO                           ( 0x02 )
#define COMPONENT_TYPE_MPEG1_LAYER2_AUDIO_STEREO                              ( 0x03 )
#define COMPONENT_TYPE_MPEG1_LAYER2_AUDIO_MULTI_LINGUAL_MULTI_CHANNEL         ( 0x04 )
#define COMPONENT_TYPE_MPEG1_LAYER2_AUDIO_SURROUND_SOUND                      ( 0x05 )
#define COMPONENT_TYPE_MPEG1_LAYER2_AUDIO_VISUALLY_IMPAIRED                   ( 0x40 )
#define COMPONENT_TYPE_MPEG1_LAYER2_AUDIO_HARD_OF_HEARING                     ( 0x41 )
#define COMPONENT_TYPE_MPEG1_LAYER2_AUDIO_RECEIVER_MIXED_SUPPLEMENTARY_AUDIO  ( 0x42 )


/*! \brief   Types of Component Type for AC3 Audio( Refer to DVB Doc: 300468 under component descriptor.) */
#define COMPONENT_TYPE_AC3_AUDIO_MODES_START      ( 0x00 )
#define COMPONENT_TYPE_AC3_AUDIO_MODES_END        ( 0x7F )
#define COMPONENT_TYPE_AC3_PLUS_AUDIO_MODES_START ( 0x80 )
#define COMPONENT_TYPE_AC3_PLUS_AUDIO_MODES_END   ( 0xFF )


/*! \brief   Types of Component Type for AAC Audio( Refer to DVB Doc: 300468 under component descriptor.) */
/*
 * Value 0x00: Reserved for future use.
 * Value 0x02: Reserved for future use.
 * Value 0x04: Reserved for future use.
 * Value 0x06 to 0x3F: Reserved for future use.
 * Value 0x47 to 0xAF: Reserved for future use.
 * Value 0xB0 to 0xFE: User defined values.
 * Value 0xFF: Reserved for future use.
 */
#define COMPONENT_TYPE_AAC_AUDIO_SINGLE_MONO                       ( 0x01 )
#define COMPONENT_TYPE_AAC_AUDIO_STEREO                            ( 0x03 )
#define COMPONENT_TYPE_AAC_AUDIO_SURROUND_SOUND                    ( 0x05 )
#define COMPONENT_TYPE_AAC_AUDIO_VISUALLY_IMPAIRED                 ( 0x40 )
#define COMPONENT_TYPE_AAC_AUDIO_HARD_OF_HEARING                   ( 0x41 )
#define COMPONENT_TYPE_AAC_AUDIO_REC_MIXED_SUPPL_AUDIO             ( 0x42 )

/* Below are version 2 AAC audio */
#define COMPONENT_TYPE_AAC_AUDIO_VERSION2_STEREO                   ( 0x43 )
#define COMPONENT_TYPE_AAC_AUDIO_VERSION2_VISUALLY_IMPAIRED        ( 0x44 )
#define COMPONENT_TYPE_AAC_AUDIO_VERSION2_HARD_OF_HEARING          ( 0x45 )
#define COMPONENT_TYPE_AAC_AUDIO_VERSION2_REC_MIXED_SUPPL_AUDIO    ( 0x46 )

/*! \brief   Content Identifier */

/*This is the #define which clients should use to define the buffer size for creating
  content identifier and fetching string data. This is overridden by defining this macro as
  project config. If it is not defined as project config, this will be considered as 64 bytes
  by default*/

#ifndef MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN
#define MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN           1u
#endif

/*! \brief    psi/si table PID's */
#define PID_PAT             (USHORT)0x0000
#define PID_CAT             (USHORT)0x0001
#define PID_NIT             (USHORT)0x0010
#define PID_BAT             (USHORT)0x0011
#define PID_SDT             (USHORT)0x0011
#define PID_EIT             (USHORT)0x0012
#define PID_TDT             (USHORT)0x0014              /* time offset table as well */
#define PID_PDT             (USHORT)0x0021              /* NDC PDTS (private data table) */
#define PID_NDS_PDT         (USHORT)0x0021              /* Default PID for NDS_PDT_CA */
#define NULL_PACKET_PID     ((USHORT)0x1FFF)
#define PID_TVCT            (USHORT)0x1FFB              /*According to the ATSC A65 spec*/

#define PID_LMT             ((USHORT)0x0021)
#define PID_SMT             ((USHORT)0x0021)
#define PID_EMT             ((USHORT)0x0021)
#define PID_OCT             ((USHORT)0x0021)
#define PID_DEA             (USHORT)(0x1FFC)

#define PID_MOE             (USHORT)0x0022
#define PID_MOO             (USHORT)0x0022
#define PID_MOX             (USHORT)0x0022
#define PID_MOC             (USHORT)0x0022
/*This is default value of skevtb pid for Adsmart feature in Evolution. BDL service schedule comes
   on SKEVTB PID. The default value of skevt pid is configured as per BSkyB project, other projects may
   override this skevtb pid in project configuration. */
#ifndef SKEVT_B_PID
#define PID_SKEVTB             (USHORT)0x1322
#else
#define PID_SKEVTB             (USHORT)SKEVT_B_PID
#endif

#define DOWNLOAD_TYPE_PERSISTENT_SUPPORTED_MAX      4

/*! @} */

/**************
 *  typedefs  *
 **************/

typedef void* DB_HANDLE;

typedef USHORT STATUS;

/*! \ingroup apitype_typedefs
 * @{
 */
/*! \brief  Payload for Video ondemand(VOD) group identifier acquisition */
typedef struct pl_vod_group_id_acq_status
{
    STATUS acq_status;
    ULONG group_id;
}PL_VOD_GROUP_ID_ACQ_STATUS;

/*! \brief  Area of On screen Display(OSD)  */
typedef struct
{
    USHORT x_start, y_start;
    USHORT width, height;
    const OSDYUVCOLOUR *palette;
    COLOUR_DEPTH c4_16;
} OSDAREA;

/*! \brief  On screen Display(OSD) colours in Red,blue,green   */
typedef struct
{
    UBYTE r;
    UBYTE g;
    UBYTE b;
  UBYTE transp;
} OSDRGBCOLOUR;

/*! \brief  is used to represent 64 bit unsigned data */
#ifdef ENABLE_LP64_SUPPORT /*Not changing the existing flow so changing to uint32_t*/
typedef struct tagmw_ulong64
{
    uint32_t data[2];          /* [0]-> low (unsigned), [1]-> high (unsigned)*/
}MW_ULONG64;

/*! \brief  is used to represent 64 bit signed data */
typedef struct tagmw_long64
{
    int32_t data[2];           /* [0]-> low (signed), [1]-> high (signed) */
}MW_LONG64;

#else
typedef struct tagmw_ulong64
{
    ULONG data[2];          /* [0]-> low (unsigned), [1]-> high (unsigned)*/
}MW_ULONG64;

/*! \brief  is used to represent 64 bit signed data */
typedef struct tagmw_long64
{
    LONG data[2];           /* [0]-> low (signed), [1]-> high (signed) */
}MW_LONG64;
#endif /* ENABLE_LP64_SUPPORT*/

/*! @} */

/*
** _SIZE_T_DEFINED  = 68K
** _SIZE_T_DEF      = MIPS
** __size_t         = ST20
** _SIZE_T          = EMMA2 Green Hills
*/

/*! \ingroup apitype_defines
 * @{
 */

/* *****************************************************************************************/
/* HDTV EVENTS ARE DEFINED IN THE FILE APIHDTV.H - THE NUMBERS 10500 TO 10599 ARE RESERVED */
#define HDTV_EVENT_START            0x00010500UL  /*!< Start of High Definition Television(HDTV) event */
/* ----------------------- HDTV EVENTS USE THESE NUMBERS --------------------------------- */
#define HDTV_EVENT_END              0x00010599UL /*!< End of High Definition Television(HDTV) event */
#define EV_HDMI_MSK                0xFFFFFF00UL /*!< EV_HMDI_MASK */
/* *****************************************************************************************/
/*! @} */

/**************
 *  typedefs  *
 **************/

/*! \ingroup apitype_typedefs
 * @{
 */
/*! \brief   typedefs for Size variables.  */
#if !defined _SIZE_T_DEFINED && !defined _SIZE_T_DEF && !defined __size_t && !defined _SIZE_T && !defined _SIZE_T_DEFINED_
/* CQ1146848-Adding chipset ( ZR39265 ) for size_t definition */
#if defined(BCM7454) || defined(BCM7324) || defined(BCM7400S_LE) || defined(ZR39265) || defined(BCM7301)
typedef __typeof(sizeof(int)) size_t;
#else
typedef unsigned int size_t;
#endif
#define _SIZE_T_DEFINED /*!< Define size */
#define _SIZE_T_DEF /*!< Size define */
#define __size_t
#define _SIZE_T
#define _SIZE_T_DEFINED_
#endif
/*! @} */

/**************
 *  typedefs  *
 **************/

/*! \ingroup apitype_typedefs
 * @{
 */
/*! \brief   Application PCR */
typedef struct app_pcr
{
    UBYTE value[5];
} APP_PCR;

/*! \brief    Application PTS  */
typedef struct app_pts
{
    UBYTE value[5];
} APP_PTS;

/*! \brief   Language reference : ISO 639 standard */
typedef struct
{
    UBYTE lang[3];
} ISO639;

/*! \brief   Country Code Structure */ /* moved from apisienq.h */
typedef struct
{
    UBYTE country[3];
} COUNTRY_CODE;

/*! \brief   Parameters for Event handler */
typedef struct
{
    ULONG event;
    ULONG event_mask;
    STATUS (*Handler) (ULONG event, void *payload);
#ifdef ENABLE_MULTI_PROCESS_FRAMEWORK
    STATUS (*ProxyHandler) (ULONG event, void *payload);
#endif
} EVENTHDL;

/*! \brief    psi/si table types */
typedef enum
{
    PMT,
    PAT,
    CAT,
    NIT,
    SDT,
    BAT,
    EIT_SCHED,
    EIT_PF,
    TDT,
    CDT,
    PDT,
    TOT,
    EIT_REF,
    DSMCC,
    SDTA,
    DEA,
    LMT,
    SMT,
    EMT,
    OCT,
    MOE, /* Multi Offer event Table */
    MOO, /* Multi Offer offer Table */
    MOX, /* Multi Offer extended Info Table */
    MOC, /* Multi Offer Control Table */
    EIT_PFO,
    MHC,    /* MHCarousel */
    NDS_PDT_CA, /* NDS PDT PID for CA information */
    AIT, /* Application Information Table */
    SCTE_SUB,
    TVCT,
    SKEVT_B,
    SCTE_35_RULE_SPLICE,
    APIT, /* Special Section */
    TOTAL_NUMBER_OF_TABLE_TYPES /* Add new table type before TOTAL_NUMBER_OF_PIDS, also change special_pids array in table.c */
} TABLE_TYPE;

/*! \brief   Information about types of audio components  */
typedef enum
{
    NO_AUDIO,
    MPEG_ONE_AUDIO,
    MPEG_TWO_AUDIO,
    MPEG_FOUR_AUDIO,
    AC3_AUDIO,
    AC3_PLUS_AUDIO,
    MPEG_TWO_AAC_AUDIO,
    MPEG_FOUR_AAC_AUDIO
} AUDIO_COMPONENT_TYPE;

/*! \brief subtitle type selection parameters */
typedef enum {
    SUB_TYPE_NONE = 0x00,
    SUB_TYPE_NORMAL_PREFERRED,
    SUB_TYPE_HARD_OF_HEARING_PREFERRED,
    SUB_TYPE_NORMAL_ONLY,
    SUB_TYPE_HARD_OF_HEARING_ONLY,
    SUB_TYPE_PREF_NOT_SET = 0xFF
} SUBTITLE_TYPE_PREF;

/*! \brief Information about types of video components */
typedef enum _VIDEO_TYPE_
{
    VIDEO_TYPE_NONE,
    VIDEO_TYPE_MPEG_1,
    VIDEO_TYPE_MPEG_2,
    VIDEO_TYPE_MPEG_4,
    VIDEO_TYPE_MPEG_4_PART_2,
    VIDEO_TYPE_HEVC
} VIDEO_TYPE;

/*! \brief ES Module information as available in PMT, used in #APIGetComponentEsInfo */
typedef struct _MODULE_ES_INFO_
{
    union
    {
        AUDIO_COMPONENT_TYPE audio_type;
        VIDEO_TYPE          video_type;
        UBYTE               es_type;
    } module_type;
    USHORT  es_pid;
    UBYTE   language[3];    /* this will is valid only for audio */
    UBYTE   component_tag;
} MODULE_ES_INFO;

/*! \brief   table_id extensions  */
typedef struct tid_extensions
{
    USHORT table_id_extension_1;
    USHORT table_id_extension_2;
    USHORT table_id_extension_3;
    TABLE_ID_COMBINATIONS sub_table_id_mask;
} TID_EXTENSIONS;

/*! \brief   References for service */
typedef struct
{
    USHORT service_id;
    USHORT transport_stream_id;
    USHORT original_network_id;
} SERVICE_REF;

/*! \brief   Structure giving details about Digital video Broadcating(DVB) events */
typedef struct
{
    USHORT event_id;
    USHORT service_id;
    USHORT transport_stream_id;
    USHORT original_network_id;
} DVB_EVENT_REF;

/*! \brief  Union giving network identifier, bouquet id and event reference  */
typedef union table_params_
{
    DVB_EVENT_REF *event_ref;
    USHORT network_id;
    USHORT bouquet_id;
} TABLE_PARAMS;

/*! \brief  Structure gives NIT time out information */
typedef struct tag_nit_timeout_event_info
{
    USHORT network_id;                 /*!< If network id is available*/
    UBYTE frontend_delivery_tag; /*mainly used for hybrid services*/
    UBYTE ip_delivery_stream_type;
}NIT_TIMEOUT_INFO;

/*! \brief  Union giving event ref and bouquet id */
typedef union sub_table_event_info
{
    DVB_EVENT_REF event_ref;
    USHORT bouquet_id;
    NIT_TIMEOUT_INFO nit_timeout_info;
}SUB_TABLE_EVENT_INFO;


/*! \brief   Structure giving details about table type and event information */
typedef struct pl_sub_table_info
{
    TABLE_TYPE type;
    SUB_TABLE_EVENT_INFO event_info;
}PL_SUB_TABLE_INFO;


/*! \brief   If we are using the generic CA, don't redefine this type! */
#define GCA_DVB_EVENT_REF_DEFINED
            /*!< DVB event refernce is defined */
/*! \brief  Delivery descriptors for delivery through satellite  */
typedef struct satellite_delivery
{
    uint32_t frequency;
    uint32_t symbol_rate;
    USHORT orbital_position;
    UBYTE modulation;
    UBYTE FEC_inner;
    UBYTE west_east_flag;
    UBYTE polarisation;
} SATELLITE_DELIVERY;

/*! \brief  Delivery descriptors for deliverythrough cable  */
typedef struct cable_delivery
{
    uint32_t frequency;
    uint32_t symbol_rate;
    UBYTE modulation;
    UBYTE FEC_inner;
    UBYTE FEC_outer;
} CABLE_DELIVERY;

/*! \brief  delivery descriptors for delivery through terrestrial means  */
typedef struct terrestrial_delivery
{
    uint32_t frequency;
    UBYTE bandwidth;
    UBYTE hierarchy_info;
    UBYTE code_rate_lo;
    UBYTE code_rate_hi;
    UBYTE constellation;
    UBYTE guard_interval;
    UBYTE transmission_mode;
    UBYTE other_frequency_flag;
} TERRESTRIAL_DELIVERY;

/*! \brief  delivery descriptors for delivery through terrestrial means  */
typedef struct atsc_terrestrial_delivery
{
    uint32_t frequency;
    UBYTE modulation;
} ATSC_TERRESTRIAL_DELIVERY;

/*! \brief  Delivery descriptors for delivery through analog cable  */
typedef struct analogue_cable_delivery
{
    USHORT channel_number;
    USHORT service_id;
} ANALOGUE_CABLE_DELIVERY;

/*! \brief delivery descriptors for delivery through 2nd generation terrestrial means */
typedef struct dvbt2_delivery
{
    uint32_t frequency;
    USHORT plp_id;
    UBYTE bandwidth;
    UBYTE siso_miso;
    UBYTE guard_interval;
    UBYTE transmission_mode;
    UBYTE other_frequency_flag;
} T2_TERRESTRIAL_DELIVERY;

/*! \brief delivery descriptors for delivery through isdbt means */
typedef struct isdbt_delivery
{
    uint32_t frequency;
    USHORT area_code;
    UBYTE guard_interval;
    UBYTE transmission_mode;
} ISDB_TERRESTRIAL_BRAZIL_DELIVERY;

/*! \brief   alternate language code Structure */
typedef struct tag_alternate_language_codes
{
    ISO639 *actual_lang_code;    /*!< pointer to an array of structures containing actual language codes */
    ISO639 *alter_lang_code;     /*!< pointer to an array of structures containing alternate language codes */
    UBYTE no_of_lang_codes;      /*!< count of number of language codes */
    ULONG component_mask;        /*!< component code, currently this is not being used, a value 0 is passed */
}ALTERNATE_LANG_CODES;

/*! \brief Service Group Id Reference */
typedef struct group_id_ref
{
   ULONG group_id;
   SERVICE_REF linkage_service;
}GROUP_ID_REF;

/*! \brief  Payload for Video ondemand(VOD) group identifier acquisition status & group id ref */
typedef struct
{
    STATUS acq_status;
    GROUP_ID_REF group_id_ref;
}PL_VOD_GROUP_ID_REF_ACQ_STATUS;

/*! \brief subtitle type */
typedef enum {
    SUBTITLE_TYPE_NONE = 0x00,
    SUBTITLE_TYPE_NORMAL,
    SUBTITLE_TYPE_HARD_OF_HEARING
} SUB_TYPE;

/*! \brief subtitle-closed caption  standard */
typedef enum {
    STANDARD_NONE = 0x00,
    STANDARD_DVB_SUBTITLE,
    STANDARD_TXT_SUBTITLE,
    STANDARD_SCTE_SUBTITLE,
    STANDARD_CC708,
    STANDARD_CC608,
    STANDARD_TTML_SUBTITLE,
    MAX_STANDARD = STANDARD_TTML_SUBTITLE
} SUBTITLE_STANDARD;

/*! \brief  subtitle info containing standard and subtitle type */
typedef struct
{
    SUBTITLE_STANDARD standard;
    SUB_TYPE sub_type;
} SUBTITLE_INFO;

/*! \brief  subtitle user preference setting */
typedef enum
{
    PREF_ENABLE_NONE = 0x00,
    PREF_ENABLE_SUBTITLE,
    PREF_ENABLE_CLOSED_CAPTION,
    PREF_ENABLE_SUB_CLOSED_CAPTION,
    PREF_ENABLE_INVALID
} SUBTITLE_USER_PREF;

/*! \brief  client subtitle display preference settings */
typedef struct
{
    SUBTITLE_STANDARD display_pref[MAX_STANDARD];
} SUB_CC_DISPLAY_PREF;

/*! \brief All SDT Collection status */
typedef enum{
    SDT_COLLECTION_STATUS_NONE = 0xFF,
    SDT_COLLECTION_STATUS_FULL = 0x00,
    SDT_COLLECTION_STATUS_PARTIAL
} SDT_COLLECTION_STATUS;

/*! \brief ID's of Features */
typedef enum _FEATURE_ID
{
    FEATURE_ID_NONE                 = 0x00,
    FEATURE_ID_COMPANION_DEVICE     = 0x01,
    FEATURE_ID_MRDVR                = 0x02,
    FEATURE_ID_REMOTE_UI            = 0x03,
    FEATURE_ID_WI_FI                = 0x04,
    FEATURE_ID_IP_ETH               = 0x05,
    FEATURE_ID_PASSIVE_STANDBY      = 0x06,
    FEATURE_ID_HDD_EXTENDER         = 0x07,
    FEATURE_ID_CONTENT_STREAMING    = 0x08,
    FEATURE_ID_SYNC_AND_GO          = 0x09,
    FEATURE_ID_MEDIA_GATEWAY_CLIENT = 0x0A,
    FEATURE_ID_MEDIA_GATEWAY        = 0x0B,
    FEATURE_ID_PDL                  = 0x0C,
    FEATURE_ID_VSOAPI_DEVICE        = 0x0D,
    FEATURE_ID_DRM2DISK             = 0x0E,
    FEATURE_ID_HE_PURCHASE_SUPPORT  = 0x0F,
    FEATURE_ID_LIVE_STREAMING       = 0x10,
    FEATURE_ID_PANORAMA             = 0x11,
    FEATURE_ID_MOCA                 = 0x12,
    FEATURE_ID_BRIDGE_WIFI          = 0x13
}FEATURE_ID;

/* Enumerations for IP service delivery sub type */
typedef enum _SERVICE_DELIVERY_SUB_TYPE
{
    SERVICE_DEL_SUB_TYPE_UNKNOWN,
    SERVICE_DEL_SUB_TYPE_MULITCAST,
    SERVICE_DEL_SUB_TYPE_ABR
}SERVICE_DEL_SUB_TYPE;

/* Note: This shall be in sync with MODE in cal.h  As of now only ABR_MODE is present.
   Future sub type modes must be appended to this enum and corresponding mapper must be written in data provider.*/
typedef enum service_sub_type_del_mode
{
    SERVICE_DEL_ABR_MODE_HLS,
    SERVICE_DEL_ABR_MODE_NDS,
    SERVICE_DEL_ABR_MODE_SMOOTH,
    SERVICE_DEL_ABR_MODE_MPEGDASH
}SERVICE_SUB_TYPE_DEL_MODE;

/* Add the Client index which are needed randomization number
 * should be the same array index of dealy configured in cloud_sync.cfg */
typedef enum _CLIENT_ID_FOR_RANDOM_DELAY
{
    CLIENT_ID_RANDOM_DELAY_SWDL_REBOOT,
    CLIENT_ID_PERIODIC_CLOUD_SYNC_DELAY_FAVORITE,
    CLIENT_ID_NWM_DELAY_CTAP_CONNECTIVITY,
    CLIENT_ID_NWM_DELAY_SAC_CONNECTIVITY,
    CLIENT_ID_DEFAULT_CLOUD_SYNC_DELAY_FAVORITE,
    CLIENT_ID_BOOTSTRAP_DELAY_NOTIFICATION,
    CLIENT_ID_SEK_PERIODIC_UPDATE,
    CLIENT_ID_SEK_IMMEDIATE_UPDATE,
    CLIENT_ID_BAT_SYNC_DELAY,
    CLIENT_ID_RANDOM_DELAY_SWDL_SNOOZE,
    CLIENT_ID_RANDOM_DELAY_AUTO_STANDBY,
    CLIENT_ID_INVALID
}CLIENT_ID_FOR_RANDOM_DELAY;

/******************************************************************************
    The IP-Related changes required for IP-Tunning.
******************************************************************************/

#ifndef IPV6_ADDRESS_LENGTH
#define IPV6_ADDRESS_LENGTH (16)   /*!< IP address length in case of  IPV6 */
#endif

/* CQ1725235: Maximum length for URL streaming (ABR, TS, NON_TS VOD, CABLE/IP VOD, IPTV)
 *            may not require to be greater than 1k. The length greater than 256 bytes
 *            is required only for few projects (like Newco) as of now. */

#ifdef ENABLE_LONG_URL_SUPPORT
/* ULive01931494: Long URL support to support Youtube playback */
#define NW_PB_MAX_URL_LENGTH        (1024 * 4)
#else /* !ENABLE_LONG_URL_SUPPORT */
#define NW_PB_MAX_URL_LENGTH        (256)
#endif /* ENABLE_LONG_URL_SUPPORT */

#define UNICAST_URL_LENGTH (1536)

/*Added for struct GROUP_INFO*/
#define RMD_MEDIA_URL_MAX_LENGTH    (1024)
#define GROUP_NAME_MAX_LENGTH       (64)

#define MAX_IP_DELIVERY_NAME_LENGTH (48)

#define ADDRESS_TYPE_IP_ADDRESS (0)
#define ADDRESS_TYPE_DOMAIN_NAME (1)

#define IP_STREAM_TYPE_INVALID (0)
#define IP_STREAM_TYPE_AV (1)
#define IP_STREAM_TYPE_OCT_DATA (2)
#define IP_STREAM_TYPE_SI_DATA (3)
#define IP_STREAM_TYPE_CA_DATA (4)
#define IP_STREAM_TYPE_OIG_DATA (5)
#define IP_STREAM_TYPE_ECM (6)
#define IP_STREAM_TYPE_CMDC_DATA (7)  /* SI needs to be fetched from CMDC server */
#define IP_STREAM_TYPE_RESERVED (0xFE) /* stream type not used currently */
#define IP_STREAM_TYPE_ALL (0xFF)
#define NW_PB_MAX_LENGTH_OF_LAST_VIEWED_BYTE_POSITION (20) /* CQ961001 */
#define FDCA_MOCA_PASSWORD_SIZE          (17)

/*! \brief IP(Internet Protocol) address for IPV4 and IPV6 */
typedef struct cIpAddress
{
    UBYTE   type;
    union
    {
        uint32_t   IPv4_Address;
        UBYTE   IPv6_Address [IPV6_ADDRESS_LENGTH];
    }address;

}IPADDRESS;

typedef struct ip_address_and_port
{
    IPADDRESS ipaddr;
    USHORT port;
}IPADDRESS_AND_PORT;

/*! \brief  Delivery descriptor for delivery through IP  */
typedef struct ip_delivery
{
    USHORT port; /* Use 0 as the port, if not known */
    UBYTE stream_type; /* to identify is it AV stream or SI or OCT. */
    UBYTE address_type; /* 1 - Name; 0 - IP Address */

    union
    {
        UBYTE host_name[MAX_IP_DELIVERY_NAME_LENGTH];
        IPADDRESS ip_address;
    }address;
}IP_DELIVERY;

/*! \brief  delivery params required UDP playback; used when #NWF_PLAYBACK_TYPE is #IP_UDP_PLAYBACK
    for the input parameters of API: #APISetNWFPlbDeliveryParameters
 */
typedef struct _IP_UDP_PLAYBACK_PROPERTY_
{
    UBYTE url[NW_PB_MAX_URL_LENGTH];    /* URL to fetch the content */
} IP_UDP_PLAYBACK_PROPERTY;

/*! \brief  Delivery descriptor for delivery through IP Unicast  */
typedef struct _IP_UNICAST_DELIVERY
{
    UBYTE *unicast_dld_url;
    UBYTE *unicast_dld_url_option;
} IP_UNICAST_DELIVERY;

/*! \brief  Structure giving details about delivery descriptor */
typedef struct
{
    UBYTE tag;
    union
    {
        SATELLITE_DELIVERY          satellite;
        CABLE_DELIVERY              cable;
        TERRESTRIAL_DELIVERY        terrestrial;
        ATSC_TERRESTRIAL_DELIVERY   atsc_terrestrial_delivery;
        ANALOGUE_CABLE_DELIVERY     analogue_cable;
        IP_DELIVERY                 ip;            /*IP Delivery decriptor*/
        T2_TERRESTRIAL_DELIVERY     t2_terrestrial;
        ISDB_TERRESTRIAL_BRAZIL_DELIVERY    isdb_tb_delivery;
        IP_UNICAST_DELIVERY         ip_unicast_delivery;
    } network;
} DELIVERY_DESC;

/*! \brief MoCA parameters to be used by MoCA module*/
typedef struct _FDCA_MOCA
{
    ULONG   frequency;
    ULONG   lof;           /* Last Operating Freqency */
    ULONG   password_length;
    UBYTE   password[FDCA_MOCA_PASSWORD_SIZE];
}FDCA_MOCA;

/*! \brief Lists different download EMM related operations */
typedef enum _DOWNLOAD_EMM_OPERATION
{
    DOWNLOAD_EMM_INIT = 0,                  /* Download EMM module Init operation */
    DOWNLOAD_EMM_INFO_AVAILABLE_STATUS,     /* Download EMM info available status operation */
    DOWNLOAD_EMM_TIMER_RUNNING_STATUS,      /* Download EMM info timer running status operation */
    DOWNLOAD_EMM_INFO_SAVE,                 /* Download EMM info save operation */
    DOWNLOAD_EMM_INFO_GET,                  /* Download EMM info get operation */
    DOWNLOAD_EMM_INFO_REMOVE,               /* Download EMM info remove operation */
    DOWNLOAD_EMM_HANDLE_SNOOZE_TIMER,       /* Download EMM snooze timer handling */
    DOWNLOAD_EMM_INVALID_OPERATION = 0XFF   /* Download EMM info invalid operation */
} DOWNLOAD_EMM_OPERATION;

/*! \brief Download EMM info */
typedef struct _DOWNLOAD_EMM_INFO
{
    USHORT      dl_sw_type;             /* Software download type */
    USHORT      dl_sw_version;          /* Software download version */
} DOWNLOAD_EMM_INFO;

/*! \brief Persistent download EMM info */
typedef struct _PERSISTENT_DOWNLOAD_EMM_INFO
{
    DOWNLOAD_EMM_INFO   dl_emm_info[DOWNLOAD_TYPE_PERSISTENT_SUPPORTED_MAX];    /* All download types EMM info  */
    NDS_TIME            dl_emm_received_time;                                   /* Time when EMM received */
} PERSISTENT_DOWNLOAD_EMM_INFO;

/*! \brief Download EMM operation param */
typedef union _DOWNLOAD_EMM_OPERATION_PARAM
{
    BOOLEAN                         emm_available_status;       /* Download EMM available status */
    BOOLEAN                         emm_timer_running_status;   /* Download EMM expiry timer running status */
    ULONG                           emm_snooze_time;            /* Download EMM snooze time in milli seconds */
    DOWNLOAD_EMM_INFO               emm_info_save;              /* Download EMM info save data  */
    PERSISTENT_DOWNLOAD_EMM_INFO    emm_info_get;               /* Download EMM info get data  */
} DOWNLOAD_EMM_OPERATION_PARAM;

/*! \brief MoCA parameters to be used by MoCA module*/
typedef struct _MOCA_PARAMS
{
    FDCA_MOCA fdca;
    BOOLEAN is_password_valid; /*First time, the password memory will be default to 0xFF, so password is invalid*/
}MOCA_PARAMS;

/*! \brief  Lists different network file playback subtype available */
typedef enum playback_type
{
    HTTP_TS_PLAYBACK = 0,
    HTTP_NONTS_PLAYBACK,
    HTTP_ABR_PLAYBACK,
    HTTP_ABR_VOD_PLAYBACK,
    IP_MULTICAST_PLAYBACK,
    IP_UDP_PLAYBACK,
    CABLE_PLAYBACK,
    STREAM_FROM_VERTICAL_DEVICE_PLAYBACK,
    HTTP_NONTS_PLAYBACK_SECURE,
    UNKNOWN_TYPE_PLAYBACK,
    HTTP_INVALID_TYPE = 0XFF
}NWF_PLAYBACK_TYPE;

typedef enum lnbtype
{
 LNB_TYPE_UNKNOWN  = 0,
 LNB_TYPE_UNIVERSAL,
 LNB_TYPE_NORTH,
 LNB_TYPE_SOUTH,
 LNB_TYPE_VH,
 LNB_TYPE_C_BAND,
/* adding new LNB type ,it support different range of frequencies and it takes LO1 */
 LNB_TYPE_DIGITAL_NORTH,
 LNB_TYPE_DIGITAL_SOUTH
}LNBTYPE;

typedef enum _content_format_type
{
    CONTENT_FORMAT_TYPE_UNKNOWN = 0,
    CONTENT_FORMAT_TYPE_MPEG2_TS,           /*! \brief  MPEG2 TS format */
    CONTENT_FORMAT_TYPE_MPEG2_TS_AUDIO_ONLY,
    CONTENT_FORMAT_TYPE_MPEGDASH,           /*! \brief  DASH format for Non-TS playback */
    CONTENT_FORMAT_TYPE_MPEGDASH_SECURE,    /*! \brief  DASH format for Non-TS secure playback */
    CONTENT_FORMAT_TYPE_HLS,                 /*! \brief  HLS format for Non-TS playback */
    CONTENT_FORMAT_TYPE_LAST
}CONTENT_FORMAT_TYPE;


/*! \brief  Groups delivery params required for network file TS playback */
typedef struct http_playback_property
{
   /* CQ961001: Feature: Play From Last Viewed Byte Position support for Network Player*/
   UBYTE   url[NW_PB_MAX_URL_LENGTH];
   ULONG   bitrate;                    /*bitrate of content to be played*/
   ULONG   content_duration;
   ULONG   http_timeout; /*brief content type in millisecond*/
   UBYTE   last_viewed_position[NW_PB_MAX_LENGTH_OF_LAST_VIEWED_BYTE_POSITION]; /*last viewed position in byte*/
   ULONG   last_viewed_time_position; /*last viewed position in time (msec)*/
   CONTENT_FORMAT_TYPE  ucf_type; /*To identify user content format(MPEG2_TS or MPEGDASH etc) */
   BOOLEAN audio_only; /* contains true if audio file playback is involved*/
}HTTP_TS_PLAYBACK_PROPERTY;


/*! \brief  delivery params required for network file NONTS playback */
typedef struct http_nonts_playback_property
{
   UBYTE url[NW_PB_MAX_URL_LENGTH];
}HTTP_NONTS_PLAYBACK_PROPERTY;


/*! \brief  delivery params required for network file abr vod playback */
typedef struct http_abr_vod_property
{
   UBYTE url[NW_PB_MAX_URL_LENGTH];
}HTTP_ABR_VOD_PROPERTY;


/*! \brief  delivery params required for network file abr playback */
typedef struct http_abr_property
{
    UBYTE url[NW_PB_MAX_URL_LENGTH];
}HTTP_ABR_PROPERTY;


/*! \brief  union of delivery params for different network file playback types */
typedef union delivery_property
{
   HTTP_TS_PLAYBACK_PROPERTY http_ts_playback_prop;
   HTTP_NONTS_PLAYBACK_PROPERTY http_nts_property;
   HTTP_ABR_VOD_PROPERTY http_abr_vod_property;
   HTTP_ABR_PROPERTY http_abr_property;
   IP_UDP_PLAYBACK_PROPERTY udp_plbk_property;
   DELIVERY_DESC cable_plbk_property;
}NWF_DELIVERY_PROPERTY;


/*! \brief  Gives the delivery params for the network file playback type */
typedef struct ip_delivery_descriptor
{
   NWF_PLAYBACK_TYPE del_type;
   NWF_DELIVERY_PROPERTY delivery_prop;
}IP_DELIVERY_DESC_EX;


/*! \brief  Gives the delivery params and service_ref for diff network file playback types */
typedef struct tag_ip_del_desc
{
    IP_DELIVERY_DESC_EX nwf_service_delivery_param;
    SERVICE_REF this_service_ref;
}IP_SERVICE_LIST_TABLE;


typedef enum
{
    LNB_22KHZ_TONE_OFF,
    LNB_22KHZ_TONE_ON,
    LNB_22KHZ_TONE_INVALID = 0xFF
} LNB_22KHZ_TONE;

/*! \brief   LNB Config - originally defined in apisvm.h  */
typedef struct
{
    USHORT lo1;                 /* in MHz */
    USHORT lo2;                 /* higher frequency when tone enabled */
    USHORT sw_point;            /* frequency to enable tone switching */
    BOOLEAN invert;
    POLARISATION_MODES polarisation_mode;       /* changed name from pol_mode - struct defined in type.h */
} LNB_CONFIG;

/*! \brief    Extended LNB Config - originally defined in apisvm.h */
typedef struct
{
    UBYTE lnb_type;
    USHORT lo1;                 /*!<  local oscillator freq1 in MHz */
    USHORT lo2;                 /*!< higher frequency when tone enabled */
    USHORT lo3;
    USHORT sw_point;            /*!< frequency to enable tone switching */
    BOOLEAN invert;
    POLARISATION_MODES polarisation_mode;       /* changed name from pol_mode - struct defined in type.h */
    USHORT orbital_position;    /*!< if orbital position is 28.0 then give the value as 0x0280 */
    UBYTE west_east_flag;       /*!< 0 - west 1 - East */
    UBYTE diseqc_port_mapped;
    UBYTE diseqc_satcr_no;      /* LNB connected to which SATCR/DISEQC device ? */
    LNB_22KHZ_TONE lnb_22khz_tone;     /* If lnb_22khz_tone = 22KHZ_TONE_OFF/ON, this variable is used for setupLnb.
                                          Otherwise, "g_22KHzOnOffFlag" variable will be used for setupLnb */
} LNB_CONFIG_EX;

/*! \brief   transport stream reference   */
typedef struct transport_ref
{
    USHORT transport_stream_id;
    USHORT original_network_id;
    BOOLEAN valid;
} TRANSPORT_REF;

/*! \brief   Parameters of CRID */
typedef struct _CRID_INFO
{
    USHORT series_id;
    USHORT series_exp_date;
    ULONG upid;
    USHORT upid_exp_date;
}CRID_INFO;

typedef struct _GROUP_INFO
{
    USHORT group_id;
    USHORT parent_group_id;
    UBYTE  group_name[GROUP_NAME_MAX_LENGTH];
    UBYTE  media_url[RMD_MEDIA_URL_MAX_LENGTH];
}GROUP_INFO;

/*! \brief  Extended information on data  */
typedef struct DATA_IN_EX_INFO
{
    UBYTE *data;
    USHORT length;
}DATA_IN_EX_INFO;

/*! \brief  Content identifiers,specific type */
typedef enum
{
    OPPV_CONTENT_IDENTIFIER=0x00
/*on including more identifiers in Content identifier descriptor..it should be added here*/
}CONTENT_IDENTIFIER_TYPE;

/*! \brief  Identifier for cthe content */
typedef union
{
    UBYTE oppv_content_identifier[5];
 /*other identifiers needs to be added when other identifiers come Content identifier descriptor*/
}CONTENT_IDENTIFIER;

/*! @} */

/*! \ingroup apitype_defines
 * @{
 */
/*! \brief    PPV_MULTIOFFER_SUPPORT */
#define MAX_OFFER_NAME_LENGTH      (63)
                              /*!< Maximum length of offer name */
#define MAX_OFFER_REF_LENGTH       (22)
                           /*!< Maximum length of offer refernce  */
#define MAX_CA_OFFER_REF_LENGTH    (22)
      /*!< Maximum length of Conditional Access(CA) offer reference  */
#define MAX_OFFER_FECM_LENGTH      (61)
   /*!< Maximum length of FECM (Future Entitlement control Message) */
#define MAX_OFFER_PRICE_LENGTH     (48)
                            /*!< Maximum length of offer price */

#define PACKAGE_OFFER           0
                                       /*!< Package offer */
#define PROGRAM_OFFER           1
                                       /*!< Program offer */
#define PPV_ALL_GENRE           (0xFF)
                                 /*!< Pay per view all genre */
/*! @} */

/**************
 *  typedefs  *
 **************/

/*! \ingroup apitype_typedefs
 * @{
 */
/*! \brief  Structure giving information on Pay per view(PPV) multioffer
                PPV_MULTIOFFER_SUPPORT*/
typedef struct PPV_Multioffer_Info
{
   USHORT  offer_id;
   USHORT  NumOfItemsInThisOffer; /*!< Total Number of event or offer id stored under this offer */

   USHORT  first_broadcast_day;
   USHORT  last_broadcast_day;

   ULONG   first_broadcast_time;
   ULONG   last_broadcast_time;

   UBYTE   program_package_flag;  /*!< 1 - Program Offer, 0-Package offer */
   UBYTE   copy_protection_flag;  /*!< 1 - Copy Protected, 0 - Not protected */
   UBYTE   genre_code;
   UBYTE   morality_code;

   USHORT  offer_price_length;
   USHORT  reserved;             /*!< Future use */

   UBYTE   offer_price[ MAX_OFFER_PRICE_LENGTH ];
   UBYTE   offer_name[ MAX_OFFER_NAME_LENGTH ];      /*!< length + data ( Max 61 character + Null terminator ) */
   UBYTE   offer_reference [MAX_OFFER_REF_LENGTH]; /*!< length + data (Max 20 character + Null terminator) */
   UBYTE   purchase_bundle[MAX_OFFER_FECM_LENGTH];  /*!< payload length + payload bytes */
   UBYTE   ca_offer_reference [MAX_CA_OFFER_REF_LENGTH]; /*!< length + data (Max 20 character + Null terminator) */
} PPV_MULTIOFFER_INFO;
/*! @} */

/*! \ingroup apitype_defines
 * @{
 */
/* Signed NIT support */
#define MAX_NUM_NIT_PASSPHRASES     2
                /*!< Maximum number of network information table(NIT) passphrases */
#define MAX_NIT_PASSPHRASE_LENGTH   255
                 /*!< Maximum length of network information table(NIT) passphrase */
/* Signed BAT support */
#define MAX_NUM_BAT_PASSPHRASES     2
                /*!< Maximum number of bouquet association table(BAT) passphrases */
#define MAX_BAT_PASSPHRASE_LENGTH 255
                 /*!< Maximum length of bouquet association table(BAT) passphrase */

#define INVALID_PASSPHRASE_LENGTH   (0xFFFF)
                /*!< Length of passphrase is not valid */
/*! @} */

/**************
 *  typedefs  *
 **************/

/*! \ingroup apitype_typedefs
 * @{
 */
/*! \brief  Parameters of network information table passphrase */
typedef struct signed_nit_passphrase
{
   USHORT passphrase_length;
   UBYTE  reserved;
   UBYTE  passphrase[MAX_NIT_PASSPHRASE_LENGTH];
}NIT_PASSPHRASE;
/*! @} */

/*! \ingroup apitype_typedefs
 * @{
 */
/*! \brief  Parameters of bouqet association table passphrase */

typedef struct signed_bat_passphrase
{
   USHORT passphrase_length;
   UBYTE  reserved;
   UBYTE  passphrase[MAX_BAT_PASSPHRASE_LENGTH];
}BAT_PASSPHRASE;

#if defined(HBBTV_AIT_SUPPORT) || defined(ENABLE_SARFT_SUPPORT)
/*! \brief  AIT Application Types which can be supported */
typedef enum ait_application_type {
    DVB_ALL_APPLICATIONS            = 0x0000, /* This value is reserved for future use, but we are using it */
    DVB_J_APPLICATION               = 0x0001,
    DVB_HTML_APPLICATION            = 0x0002,
    DVB_BROADCAST_APPLICATION       = 0x0010,
    NGB_J_XLET_APPLICATION          = 0x7F01,
    NGB_J_MIDLET_APPLICATION        = 0x7F02,
    NGB_H_APPLICATION               = 0x7F11,
    TEST_DVB_J_APPLICATION          = 0x8001,
    TEST_DVB_HTML_APPLICATION       = 0x8002,
    TEST_DVB_BROADCAST_APPLICATION  = 0x8010,
    DVB_INVALID_APPLICATION         = 0xFFFF
} AIT_APPLICATION_TYPE;
#endif /* HBBTV_AIT_SUPPORT or ENABLE_SARFT_SUPPORT */

/*! \ingroup apitype_defines
 * @{
 */
#define OOB_SI_GLOBAL_REGION_ID    (0)
                    /*!< OOB global region ID */
/*! \brief  DVB prefix and special character codes */
#define DVB_CYRILLIC_PRE    0x01
                    /*!< Digital Video Broadcasting(DVB) cyrillic prefix*/
#define DVB_ARABIC_PRE      0x02
                    /*!<  Digital Video Broadcasting(DVB) arabic prefix */
#define DVB_GREEK_PRE       0x03
                    /*!<  Digital Video Broadcasting(DVB) greek prefix */
#define DVB_HEBREW_PRE      0x04
                    /*!<  Digital Video Broadcasting(DVB) hebrew prefix */
#define DVB_LATIN5_PRE      0x05
                    /*!<  Digital Video Broadcasting(DVB) latin5 prefix */

/*CQ 884086:Handling of Non-DVB Thai Strings*/
#ifndef DVB_LATIN6_PRE
#define DVB_LATIN6_PRE      0x06
                    /*!<  Digital Video Broadcasting(DVB) latin6 prefix */
#endif

#ifndef DVB_THAI_PRE
#define DVB_THAI_PRE        0x07
                    /*!<  Digital Video Broadcasting(DVB) Thai prefix */
#endif

#define DVB_INDIAN_PRE      0x08
                    /*!<  Digital Video Broadcasting(DVB) Indian prefix */
#define DVB_LATIN7_PRE      0x09
                    /*!< Digital Video Broadcasting(DVB) latin7 prefix */
#define DVB_CELTIC_PRE      0x0A
                    /*!< Digital Video Broadcasting(DVB) Celtic prefix */
#define DVB_LATIN9_PRE      0x0B
                    /*!< Digital Video Broadcasting(DVB) latin9 prefix */
#define DVB_RESERVED_PRE_E  0x0E
                    /*!< DVB prefix used to denote alternate character set */
#define DVB_8859_EXT_PRE    0x10
                    /*!<Digital Video Broadcasting(DVB) prefix extension.
                    Extended 8859 is used to get at the following tables:
               10 (Latin 6)
               11 (Thai)
               13 (Latin 7)
               14 (Latin 8)
               15 (Latin 9)
            Currently there is no use for these charsets.*/
#define DVB_UNICODE_PRE     0x11
                              /*!< Digital Video Broadcasting(DVB) Unicode Prefix*/
#define DVB_KOREAN_PRE      0x12
                    /*!< Digital Video Broadcasting(DVB) Korean prefix */
#define DVB_GB2312_PRE      0x13     /*!< Subject to confirmation from DVB */
                              /*!< Digital Video Broadcasting(DVB) GB2312 prefix*/
#define DVB_BIG5_TRADITIONAL_CHINESE_PRE      0x14
                    /*!< Digital Video Broadcasting(DVB) Big 5 Traditional chinese prefix */
#define DVB_UTF8_PRE      0x15
                    /*!< Digital Video Broadcasting(DVB) UTF8 prefix */

#define NDS_REVERSED_HEBREW 0x9F
                                                      /*!< Reversed hebrew */

/*! \brief   single byte special characters */
#define DVB_EMPHASIS_ON_SB  0x86
                  /*!< Digital Video Broadcasting(DVB) pays emphasis on single byte */
#define DVB_EMPHASIS_OFF_SB 0x87
              /*!< Digital Video Broadcasting(DVB) removes emphasis on single byte  */
#define DVB_NEW_LINE_SB     0x8A
                          /*!< Digital Video Broadcasting(DVB) single byte new line */
/*! \brief    double byte special characters */
#define DVB_EMPHASIS_ON_DB  0xE086
                 /*!< Digital Video Broadcasting(DVB) pays emphasis on double byte  */
#define DVB_EMPHASIS_OFF_DB 0xE087
               /*!< Digital Video Broadcasting(DVB) removes emphasis on single byte  */
#define DVB_NEW_LINE_DB     0xE08A
                          /*!< Digital Video Broadcasting(DVB) double byte new line */
#define DVB_SPECIAL_UNI_PRE 0xE0
                            /*!< Digital Video Broadcasting(DVB) special unit prefix*/

#define DVB_8859_EXT_LATIN1_PRE           0x01 /*!< Added to support western european character */

#define DVB_8859_EXT_LATIN2_PRE           0X02

/*!< Base for uniquely identifying Extended character sets?defined by DVB */

#define NDS_DVB_EXTENDED_CHARSET_BASE     0XA0

/* CSCux11477: */
/*!< Added to support baltic languages(Estonian Lithuanian Latvian) along with LATIN5*/
#define NDS_DVB_LATIN5_EXTENDED_CHARSET   0XA1

/* CQ955935 */
/*!< Property names to be used by application for APIGetSTBProperty */

#define    PROPERTY_MANUFACTURER_NAME      (1) /*!< To query Manufacturer name */
#define    PROPERTY_MANUFACTURER_ID        (2) /*!< To query Manufacturer ID */
#define    PROPERTY_MODEL_NAME             (3) /*!< To query Model name */
#define    PROPERTY_MODEL_TYPE             (4) /*!< To query Model name */
#define    PROPERTY_MODEL_VER              (5) /*!< To query Model version */
#define    PROPERTY_HW_TYPE                (6) /*!< To query Hardware Type */
#define    PROPERTY_STB_ID                 (7) /*!< To query STB identifier  */
#define    PROPERTY_FUSION_OS_PROFILE      (8) /*!< To query Fusion OS profile */
#define    PROPERTY_FUSION_OS_PROFILE_VER  (9) /*!< To query Fusion OS profile version */
#define    PROPERTY_FUSION_OS_SW_VER       (10)/*!< To query Fusion OS software version  */
#define    PROPERTY_COUNTRY                (11)/*!< To query country info */
#define    PROPERTY_RTE_SW_VER             (12)/*!< To query RTE software version */
#define    PROPERTY_OPERATOR_SN            (13)/*!< To query Operator specific serial no. */
#define    PROPERTY_CWE_PERSONALIZATION_DATA (14)/*!< To query personalization data */
#define    PROPERTY_BSL2_MODEL_TYPE          (15)/*!< To query BL2 model */
#define    PROPERTY_BSL2_SW_VER              (16)/*!< To query BL2 version */
#define    PROPERTY_BSL2_CONFIG_MODEL_TYPE   (17)/*!< To query BL2Config version */
#define    PROPERTY_BSL2_CONFIG_SW_VER       (18)/*!< To query BL2Config model */
#define    PROPERTY_BSL3_MODEL_TYPE          (19)/*!< To query BL3 version */
#define    PROPERTY_BSL3_SW_VER              (20)/*!< To query BL3 model */
#define    PROPERTY_SECONDARY_RTE_MODEL_TYPE (21)/*!< To query MRS2 model */
#define    PROPERTY_SECONDARY_RTE_SW_VER     (22)/*!< To query MRS2 version */

/*ULive01299628*/
/*The values for start and end of text have been chosen based on below criteria:
*1. It does not match any DVB prefix i.e from 0x01 -0x1f or any NDS private lang prefix
*2. Is common across all the languages. These bytes are reserved for future use in DVB Spec*/
#define DVB_UNICODE_START_OF_TEXT               (0x88)
#define DVB_UNICODE_END_OF_TEXT                 (0x89)
#define DVB_EXT_PREFIX_LEN                      (0x03)
#define DVB_PREFIX_LEN                          (0x01)

/*! @} */

/*! \brief   components used */
typedef enum Aux_Data_Comp_Type
{
    /* 0 */ AUX_CT_NONE,
    /* 1 */ AUX_CT_AUDIO,
    /* 2 */ AUX_CT_MAX,
} AUX_DATA_COMP_TYPE;

 /*! \brief    Auxillary data components used */
typedef enum
{
    /* 0 */ /* PDT_FECM_DATA, */
    /* 1 */ /* PDT_MLTI_PRICE_DATA, */
    /* 2 */ /* PDT_CA_DATA, */
    /* 3 */ PDT_AUX_DATA = 3,
    /* 4 */ PDT_MAX
}PDT_DATA_TYPE;

typedef USHORT      CONTEXT_ID;         /* Unique ID for the context */

/* CQ 862939 - Porting USBWare MNT changes to main */
/* Max string size in USB_CONFIG structure */
#define GSM_CONFIG_STRING_MAXSIZE                   (25)    /*!< including null-termination */
#define MAX_USB_GSM_CONFIG_PARAMMS                  (4)     /* !< usb config parameters */

/* CQ 862939 - Porting USBWare MNT changes to main */
typedef enum usb_gsm_config_type_enum
{
    USB_GSM_APN = 0,
    USB_GSM_USERNAME = 1,
    USB_GSM_PASSWORD = 2,
    USB_GSM_DIAL_STRING = 3
}USB_GSM_CONFIG_TYPE;

/***********
Config array would be a array of structure with members type, length,  value pair as follows -
USB_GSM_APN, Length of APN, apn[],                                   Type = APN followed by Null terminated APN String e.g., dth.airtel.in
USB_GSM_USERNAME, Length of UserName, user_name[],         Type = USERNAME, followed by Null terminated  logon user name
USB_GSM_PASSWORD, Length of Password, user_password[];  logon password

E.g Config Setting -
    0,13,dth.airtel.in
    1,5,Nitin
    2,8,Password
***********/
typedef struct usb_config
{
    USB_GSM_CONFIG_TYPE config_type;
    UBYTE config_length;
    UBYTE config_string[GSM_CONFIG_STRING_MAXSIZE];
}USB_CONFIG;

typedef struct usbGSMConfig
{
    USB_CONFIG config_array[MAX_USB_GSM_CONFIG_PARAMMS];
}USB_GSM_CFG;

typedef enum src_type_for_fdca_info
{
    FDCA_INFO_FROM_NVRAM = 0,
    FDCA_INFO_FROM_FLASH_HEADER
}SRC_TYPE_FOR_FDCA_INFO;

/*! \brief Structure for storing details of Flash Header FDCA */
typedef struct
{
    union
    {
        DELIVERY_DESC delivery_desc;
    } fdca;
} DLD_FDCA_INFO;

typedef struct _TS_STREAM_RANGE {
    USHORT ts_limit_start;
    USHORT ts_limit_end;
} TS_STREAM_RANGE;

typedef enum dcss_vendor_type {
    DCSS_VENDOR_INVERTO,
    DCSS_VENDOR_ZINWELL,
    DCSS_VENDOR_GI,
    DCSS_VENDOR_MAX
} DCSS_VENDOR_TYPE;

typedef enum dcss_inverto_lnb_type
{
    DCSS_INVERTO_DEFAULT,
    DCSS_INVERTO_MXL,
    DCSS_INVERTO_MAX
} DCSS_INVERTO_LNB_TYPE;

typedef struct _DCSS_PROGRAM_DATA
{
    USHORT config_version;
    USHORT config_data_num_bytes;
    DCSS_VENDOR_TYPE odu_vendor_type;
    UBYTE sub_lnb_type;
    UBYTE *config_data;
}DCSS_PROGRAM_DATA;

typedef enum
{
    ONSCREEN_APP_TYPE_NONE  = 0,
    ONSCREEN_APP_TYPE_EPG   = 1,
    ONSCREEN_APP_TYPE_ITV   = 2
} ONSCREEN_APP_TYPE;

typedef struct _COVERTFP_OFFSET
{
    USHORT x_start;
    USHORT y_start;
} COVERTFP_OFFSET;

#endif /* #ifndef APITYPE_H */

