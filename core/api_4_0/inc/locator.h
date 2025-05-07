/*******************************************************************************
 *           Copyright (c) 2012       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file Locator.h
 *  \brief Common Util header.
 *
 *  Interfaces to deal with common Locator headers across AppEngine,
 *  SDBM & other M/w services components.
 *  \author Satish Ambati
 *
 */

#ifndef _LOCATOR_H_
#define _LOCATOR_H_


/* Max supported user band frequencies for SATCR device */
#ifndef MAX_USERBAND
#define MAX_USERBAND			(8)
#endif

#define LANG_CODE_STR_LEN		(3)

#define CURRENCY_CODE_STR_LEN   (3)
#define COUNTRY_CODE_MAX_LENGTH (3)

#define MAX_HOST_NAME_LENGTH	(MAX_IP_DELIVERY_NAME_LENGTH)

/* Modified Julian Date representation */
#define MJD_01JAN1970			(40587)

/* Number of millisecond in a minute (60 * 1000) */
#define NUM_MILLISECOND_IN_A_MINUTE     (60000)

#define NUM_SECONDS_IN_A_DAY			(24L * 60L * 60L)


#ifndef NUMBER_OF_MILLISECONDS_PER_OS_TICK
    #define NUMBER_OF_MILLISECONDS_PER_OS_TICK  (10) /* REMEMBER change this if target h/w change */
#endif

#define NUMBER_OF_MILLISECONDS_PER_SEC   (1000)

/* IP Configuration */
#define MAX_IPV4_ADDR_LEN       (4)
#define MAX_IPV6_ADDR_LEN       (16)
#define MAX_IP_ADDR_LEN         (MAX_IPV6_ADDR_LEN)

/* Return Path Mask */
#define RPATH_MASK_RS232        (0x01)
#define RPATH_MASK_CABLE        (0x02)
#define RPATH_MASK_EXT_PSTN     (0x04)
#define RPATH_MASK_INT_PSTN     (0x08)
#define RPATH_MASK_ETHERNET     (0x10)

#define PPC_PARAMS_LEN          (4)
#define CLIENT_PPC_TARGET_SET   (2)

/* Max closed caption fonts support */
#define MAX_CLOSE_CAPTION_FONTS (8)

/* This is required for the storing the content id and instance id url in the
   locator, returned as part of CMDC or MRDVR or nPVR response from the server.
sdbm_util.h*/
#define EPGE_MAX_LOCATOR_URI_LENGTH (MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN)     /*!< @brief Maximum length of
                                                                                              Content identifier */
/* Service type */
typedef UBYTE SERVICE_TYPE;

/* Service Chanenel Number */
typedef USHORT SERVICE_CHANNEL_NUM;

typedef struct tm ANSI_TIME;

/* Application component type constants mapped from serviceenquiry class */
typedef enum _APP_COMPONENT_TYPE
{
    APP_CT_VIDEO            = 0,
    APP_CT_AUDIO            = 1,
    APP_CT_DSMCC            = 2,
    APP_CT_DATA             = 3,
    APP_CT_SUBTITLES        = 4,
    APP_CT_TELETEXT         = 5,
    APP_CT_PRIVATE_TRIGGER  = 6,
    APP_CT_ALL              = 7
}APP_COMPONENT_TYPE;

#define MAX_NUM_COMPONENTS  (APP_CT_ALL + 1)

/* Diseqc configuration */
typedef enum _DISEQC_MODE
{
    DISEQC_MODE_A = 0,
    DISEQC_MODE_B = 1,
    DISEQC_MODE_C = 2,
    DISEQC_MODE_D = 3,
    DISEQC_MODE_NONE        = 4,
    DISEQC_MODE_TONEBURST_A = 5,
    DISEQC_MODE_TONEBURST_B = 6
} DISEQC_MODE;

/* Network type mask */
typedef enum _NETWORK_TYPE_MASK
{
    NETWORK_TYPE_MASK_UNKNOWN       = (0x00000000),
    NETWORK_TYPE_MASK_BROADCASTER   = (0x00000001),
    NETWORK_TYPE_MASK_OTHER         = (0x00000002)
} NETWORK_TYPE_MASK;

/* EPG defined service types based on flag vlaues.
 * This could be used to address multiple service types
 */
typedef enum _SERVICE_TYPE_MASK
{
    SERV_TYPE_MASK_UNKNOWN              					=(0x00000000),
    SERV_TYPE_MASK_DIGITAL_TV           					=(0x00000001),
    SERV_TYPE_MASK_DIGITAL_RADIO        					=(0x00000002),
    SERV_TYPE_MASK_TELETEXT             					=(0x00000004),
    SERV_TYPE_MASK_NVOD_REF             					=(0x00000008),
    SERV_TYPE_MASK_NVOD_SHIFTED         					=(0x00000010),
    SERV_TYPE_MASK_MOSAIC               					=(0x00000020),
    SERV_TYPE_MASK_PAL_CODED            					=(0x00000040),
    SERV_TYPE_MASK_SECAM_CODED          					=(0x00000080),
    SERV_TYPE_MASK_DD2_MAC              					=(0x00000100),
    SERV_TYPE_MASK_FM_RADIO             					=(0x00000200),
    SERV_TYPE_MASK_NTSC_CODED           					=(0x00000400),
    SERV_TYPE_MASK_DATA_BROADCAST       					=(0x00000800),
    SERV_TYPE_MASK_URL                  					=(0x00001000),
    SERV_TYPE_MASK_PURE_INTERACTIVE     					=(0x00002000),
    SERV_TYPE_MASK_RECORD_INTERACTIVE   					=(0x00004000),
    SERV_TYPE_MASK_AVC_SD_DIGITAL_TV    					=(0x00008000),
    SERV_TYPE_MASK_AVC_SD_NVOD_SHIFT    					=(0x00010000),
    SERV_TYPE_MASK_AVC_SD_NVOD_REF      					=(0x00020000),
    SERV_TYPE_MASK_AVC_HD_DIGITAL_TV    					=(0x00040000),
    SERV_TYPE_MASK_AVC_HD_NVOD_SHIFT    					=(0x00080000),
    SERV_TYPE_MASK_AVC_HD_NVOD_REF      					=(0x00100000),
    SERV_TYPE_MASK_MULTIFEED            					=(0x00200000),
    SRVC_TYPE_MASK_SMART_CONTENT_DELIVERY                   =(0x00400000),
    /*SERV_TYPE_MASK_RCS_MAP                                =(0x00200000),
    SERV_TYPE_MASK_RCS_FLS                                  =(0x00400000),    currently not supported
    SERV_TYPE_MASK_DVB_MHP                                  =(0x00800000),*/
    SERV_TYPE_MASK_MPEG2_HD_DIGITAL_TV                      =(0x01000000),
    SERV_TYPE_MASK_AVC_HD_FRAME_COMPATIBLE_3D_DIGITAL_TV    =(0x02000000),
    SERV_TYPE_MASK_AVC_HD_FRAME_COMPATIBLE_3D_TIME_SHIFT    =(0x04000000),
    SERV_TYPE_MASK_AVC_HD_FRAME_COMPATIBLE_3D_REFERENCE     =(0x08000000),
    SERV_TYPE_MASK_PRIVATE_02                               =(0x10000000),
    SERV_TYPE_MASK_HEVC_DIGITAL_TV                          =(0x20000000),
    SERV_TYPE_MASK_HEVC_HDR_DIGITAL_TV                      =(0x40000000),
    SRVC_TYPE_MASK_BROADCASTER_DOWNLOAD                     =(0x80000000),
    SERV_TYPE_MASK_LAST                                     =(0x80000000),
    SERV_TYPE_MASK_ALL                                      =(0xffffffff)
} SERVICE_TYPE_MASK;

typedef enum _CA_TYPE_MASK
{
    CA_TYPE_MASK_UNKNOWN                =(0x00000000),
    CA_TYPE_MASK_FTA                    =(0x00000001),
    CA_TYPE_MASK_SCRAMBLED              =(0x00000002),
    CA_TYPE_MASK_ALL                    =(0x0000000f)
}CA_TYPE_MASK;

/* */
typedef enum _SERVICE_GENRE_TYPE
{
    SERV_GENRE_TYPE_COMMON              =0x01,
    SERV_GENRE_TYPE_PAYTV,
    SERV_GENRE_TYPE_HDTV,
    SERV_GENRE_TYPE_FOUR,
    SERV_GENRE_TYPE_FIVE,
    SERV_GENRE_TYPE_SIX,
    SERV_GENRE_TYPE_SEVEN,
    SERV_GENRE_TYPE_EIGHT,
    SERV_GENRE_TYPE_NINE,
    SERV_GENRE_TYPE_TEN,
    SERV_GENRE_TYPE_ELEVEN,
    SERV_GENRE_TYPE_TWELEVE,
    SERV_GENRE_TYPE_THIRTEEN,
    SERV_GENRE_TYPE_FOURTEEN,
    SERV_GENRE_TYPE_FIFTEEN,
    SERV_GENRE_TYPE_SIXTEEN             = 0xFF /* Box Office Service Genre should always be the last one i.e with value 255 */
} SERVICE_GENRE_TYPE;

/*Used to get the locator origin information. This is used to differentiate
between the events that originate from network and local STB.
Ex: In case where a recorded content from network PVR (PVR maintained in
the Headend), locator type will be LOCATOR_TYPE_XTV_EVENT and
origin type will be ORIGIN_TYPE_REMOTE_NETWORK */
typedef enum _CONTENT_ORIGIN_TYPE_
{
    ORIGIN_TYPE_UNDEF = -1,
    ORIGIN_TYPE_LOCAL = 0,          /* Content originated from the local STB. */
    ORIGIN_TYPE_HOME_NETWORK = 1,   /* Content originated from the Home Network.
                                          Ex: Multi Room DVR, Companion Devices */
    ORIGIN_TYPE_REMOTE_NETWORK = 2, /* Content originated from a remote network.
                                          Ex: Network PVR. */
    ORIGIN_TYPE_LAST_VALUE = 3
}CONTENT_ORIGIN_TYPE;

/* */
typedef enum _LOCATOR_TYPE
{
    LOCATOR_TYPE_UNKNOWN            = (0x00),

    /* Service Locator */
    LOCATOR_TYPE_DVB_SERVICE        = (0x01),
    LOCATOR_TYPE_DVB_REF_SERVICE    = (0x04),
    LOCATOR_TYPE_DVB_TS_SERVICE     = (0x05),

    /* Service Locator */
    LOCATOR_TYPE_DVB_EVENT          = (0x02),
    LOCATOR_TYPE_DVB_REF_EVENT      = (0x06),
    LOCATOR_TYPE_DVB_TS_EVENT       = (0x07),

    LOCATOR_TYPE_XTV_EVENT          = (0x03),
    LOCATOR_TYPE_IP_EVENT          = (0x08),

    LOCATOR_TYPE_HND_OBJECT        = (0x09),
    LOCATOR_TYPE_GROUP_CONTENT     = (0x0A),
    LOCATOR_TYPE_LINK_EVENT        = (0x0B)
} LOCATOR_TYPE;

/* */
typedef enum _LOCATOR_CACHE_TYPE
{
    LOCATOR_CACHE_TYPE_DVB_SI                   = (0x00),
    LOCATOR_CACHE_TYPE_DVB_FTA_SEARCH           = (0x01),
    LOCATOR_CACHE_TYPE_DVB_FTA_STORED           = (0x02),
    LOCATOR_CACHE_TYPE_DVB_EVENT_SEARCHED_OOB   = (0x03)
} LOCATOR_CACHE_TYPE;

/* Enumerations for service delivery type */
typedef enum _SERVICE_DELIVERY_TYPE
{
    SERVICE_DELIVERY_TYPE_NONE                  = (0x00),
    SERVICE_DELIVERY_TYPE_SAT                   = (0x01),
    SERVICE_DELIVERY_TYPE_IP                    = (0x02),
    SERVICE_DELIVERY_TYPE_CABLE                 = (0x04),
    SERVICE_DELIVERY_TYPE_TERRESTRIAL           = (0x08),
    SERVICE_DELIVERY_TYPE_TERRESTRIAL2          = (0x10),
    SERVICE_DELIVERY_TYPE_ISDB_TERRESTRIAL      = (0x20),
    SERVICE_DELIVERY_TYPE_ATSC_TERRESTRIAL      = (0x40),
    SERVICE_DELIVERY_TYPE_IP_EX                 = (0x80)
} SERVICE_DELIVERY_TYPE;

typedef struct _EPG_DELIVERY_DESC
{
    ULONG   desc_frequency  ;
    ULONG   desc_symbol_rate;
    UBYTE   desc_flags      ;
} EPG_DELIVERY_DESC;

typedef struct _EPG_DELIVERY_DESC_EX
{
    ULONG   desc_frequency  ;
    ULONG   desc_symbol_rate;
    ULONG   desc_flags      ;
} EPG_DELIVERY_DESC_EX;

typedef struct
{
    TABLE_TYPE table_type;
    USHORT pid;
}TABLE_TYPE_PID;

typedef struct _LOCATOR_CACHE_DATA
{
    ULONG   cache_type;
    ULONG   cache_index;
} LOCATOR_CACHE_DATA;

typedef struct IP_EVENT_LOC_
{
    USHORT catalogue_id;
    ULONG  programme_id ;
    ULONG  group_programme_id;
} IP_EVENT_LOC;

typedef struct _LOCATOR
{
    ULONG loc_type;
    union
    {
        SERVICE_REF     srv_ref;
        DVB_EVENT_REF   evt_ref;
        ULONG           xtv_prog_id;
        IP_EVENT_LOC    ip_evt_loc;
    } loc;

    union
    {
        LOCATOR_CACHE_DATA  cache_info;
        DVB_EVENT_REF ts_evt_ref;
    } extra_info;
    CONTENT_ORIGIN_TYPE origin_type;
    UBYTE content_identifier[EPGE_MAX_LOCATOR_URI_LENGTH + 3];
} LOCATOR;

#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
/* structure to store information for locator creation */
typedef struct _LOCATOR_CREATION_PARAM
{
    UBYTE content_id[EPGE_MAX_LOCATOR_URI_LENGTH];
    UBYTE content_instance_id[EPGE_MAX_LOCATOR_URI_LENGTH];
    UBYTE other_identifier[EPGE_MAX_LOCATOR_URI_LENGTH];
    /* For XPUSH contents, using UPID corresponding information
       can be fetched from server. */
    ULONG upid;
    USHORT loc_type;
    USHORT origin_type;
} LOCATOR_CREATION_PARAM;
#endif /* FEATURE_UNIFIED_CONTENT_IDENTIFIER */

typedef struct _APPMGR_SCREENSAVER_SETTINGS
{
    UBYTE is_enabled;
    UBYTE time_out;
    UBYTE screensaver_type;
    UBYTE commit_mask;
} APPMGR_SCREENSAVER_SETTINGS;

/*CQ1744146*/
typedef enum _CLIENT_BIT_MASK
{
   CLIENT_BIT_MASK_UNDEF = 0x0000,
   CLIENT_BIT_MASK_PURCHASE_REQUIRED = 0x0001,/*!< Purchase required */
   CLIENT_BIT_MASK_LASTVALUE = 0xffff
}CLIENT_BIT_MASK;

#endif /* _LOCATOR_H_ */
