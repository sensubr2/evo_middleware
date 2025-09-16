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



/* STATUS return values used in API functions */
#define NO_SERVICE_DATA                             16
#define NVRAM_FAILURE                               17
#define NUMBER_OUT_OF_RANGE                         18
#define NO_SERVICE_ASSIGNED_TO_THIS_NUMBER          19
#define AUDIO_NOT_IN_USE                            20
#define SUBTITLES_NOT_IN_USE                        21
#define SERVICE_FAILURE                             22
#define COMPONENT_UNAVAILABLE                       23
#define SEARCH_IN_PROGRESS                          24
#define NO_NETWORK_ID                               25
#define EVENT_NOT_ENABLED                           26
#define INVALID_PARAMETER                           27
#define NETWORK_SEARCH_NOT_IN_PROGRESS              28
#define SATCR_USER_BAND_INFO_NOT_SET				29
#define LNB_NOT_MAPPED								30

/*Manual IP Address setting API Errors codes*/
#define ERR_INTERFACE_NOT_OPEN                      300
#define FEATURE_NOT_SUPPORTED_FOR_INTERFACE         301
#define ERR_NO_NETWORK_PARAMETERS                   302


/* Defines for Front Pannel Indicators */
#define INDICATOR_MAIL      (0x00)
#define INDICATOR_USER_1    (0x01)
#define INDICATOR_USER_2    (0x02)
#define INDICATOR_USER_3    (0x03)
#define INDICATOR_USER_4    (0x04)
#define INDICATOR_USER_5    (0x05)
#define INDICATOR_USER_6    (0x06)
#define INDICATOR_USER_7    (0x07)
#define INDICATOR_USER_8    (0x08)
#define INDICATOR_USER_9    (0x09)
#define INDICATOR_USER_10    (0x0a)
#define INDICATOR_USER_11    (0x0b)
#define INDICATOR_USER_12    (0x0c)

#define MAX_IP_ADDR_STR_LEN							(20)
#define IPV6_ADDRESS_LENGTH				16
#define IPV4_ADDRESS_TYPE               0 /* If it is an IPv4 address type */
#define IPV6_ADDRESS_TYPE               1 /* If it is an IPv6 address type */

#define FIPS_CODE_SIZE      (6)
#define NODE_GROUP_SIZE     (6)
#define MAC_ADDR_SIZE       (6)
#define CONFIG_FILE_SIZE    (64)

#ifdef SERVICE_GROUP_DISCOVERY
/* This linkage type is used to get the Vod barker Ts id from the Linkage Descriptor*/
#define VOD_BARKER_LINKAGE_TYPE         (0xA2)
#endif
typedef enum SERVICE_STATUS_
{
    SS_STARTUP,
    SS_AWAITING_SIGNAL_LOCK,
    SS_NO_SIGNAL_LOCK,
    SS_NO_SERVICE_SELECTED,
    SS_AWAITING_SERVICE_INFORMATION,
    SS_SERVICE_UNAVAILABLE,
    SS_SERVICE_RUNNING
} SERVICE_STATUS;


typedef enum COMPONENT_TYPE_
{
    CT_VIDEO,
    CT_AUDIO,
    CT_DATA,
    CT_SUBTITLES,
    CT_TELETEXT,
    CT_DSMCC,
    CT_PRIVATE_TRIGGER
} COMPONENT_TYPE;


typedef enum COMPONENT_STATUS_
{
    CS_NOT_RUNNING,
    CS_AWAITING_CW_VALID,
    CS_WAITING_RUNNING,
    CS_RUNNING_TIMEOUT,
    CS_RUNNING,
    CS_ERROR
} COMPONENT_STATUS;


typedef enum DEF_LINE_STD_
{
    dls_525_line,
    dls_625_line
} DEF_LINE_STD;


/* Line Standard */
typedef enum PAL_NTSC_
{
    PAL_625,
    NTSC_525
} PAL_NTSC;


/* IEC 958 output support */
typedef enum iec958_support_
{
    NO_IEC958,
    FIXED_PCM,
    SWITCHABLE
} IEC958_SUPPORT;

/* IEC 958 output preference */
typedef enum iec958_output_pref_
{
    DECODED_PCM_PREF,
    UNDECODED_AC3_PREF
} IEC958_OUTPUT_PREF;

/* Dolby Digital (AC3) enabled modes */
typedef enum DOLBYDIGITAL_STATUS_
{
    DD_PREFERRED,
    DD_NOT_PREFERRED,
    DD_NEVER,
    DD_ONLY,
    DD_AND_MPEG
} DOLBYDIGITAL_STATUS;

/* Dolby Digital (AC3) Operational Mode */
typedef enum DOLBYDIGITAL_OPMODE_
{
    OPMODE_LINE_MONO = 0,
    OPMODE_LINE_STEREO = 1,
    OPMODE_RF = 2
} DOLBYDIGITAL_OPMODE;

/* Dolby Digital (AC3) Operational Mode configurable support */
typedef enum OPMODE_SUPPORT_
{
    OPMODE_SWITCHABLE_NONE,
    OPMODE_SWITCHABLE_STEREO_RF,
    OPMODE_SWITCHABLE_STEREO_MONO,
    OPMODE_SWITCHABLE_MONO_RF,
    OPMODE_SWITCHABLE_ALL

} OPMODE_SUPPORT;

/* DOCSIS cable modem status */
typedef enum CABLE_MODEM_STATUS_
{
    RANGING=0,
    REGISTERING=1,
    REGISTERED=2
}CABLE_MODEM_STATUS;

/* Possible callback diagnostic values */
typedef enum CB_DIAG_STATUS_
{
    CBD_NOT_INITIALISED,
    CBD_CALLBACK_INITIALISED,
    CBD_CONNECTED_OK,
    CBD_COMPLETED_OK,
    CBD_MODEM_ACCESS_ERROR,
    CBD_MODEM_RESET_ERROR,
    CBD_MODEM_NO_CARRIER,
    CBD_MODEM_NO_DIALTONE,
    CBD_MODEM_BUSY,
    CBD_MODEM_NO_ANSWER,
    CBD_MODEM_DIAL_ERROR,
    CBD_INVALID_PROTOCOL,
    CBD_LINK_IN_USE,
    CBD_CARRIER_DROPPED,
    CBD_TIMEOUT_EXCEEDED,
    CBD_FAILED_ON_CONNECT,
    CBD_FAILED_ON_SEND,
    CBD_FAILED_ON_RECEIVE,
    CBD_FAILED_ON_DISCONNECT
} CB_DIAG_STATUS;


/* Types of diagnostic info that can be requested */
typedef enum DIAGNOSTIC_TYPE_
{
    STB_IP_ADDRESS,
    STB_MAC_ADDRESS,
    LAST_REPORTBACK_TIME,
    LAST_REPORTBACK_STATUS,
    CABLE_TS_FREQUENCY,
    CABLE_QAM_MODULATION_MODE,
    CABLE_SYMBOL_RATE,
    DOCSIS_CM_STATUS,
    NODE_GROUP_ID,
    SW_DOWNLOAD_STATUS,
    DOCSIS_MAC_ADDRESS,
    EXTERNAL_MAC_ADDRESS,
    /* Local information */
    LI_VOD_NODE_GROUP_ID,
    LI_REGION_ID,
    LI_LEP_ID,
    LI_OOB_ADDR_TABLE,
    LI_OOB_EMM_TABLE,
    LI_OOB_OIG_TABLE,
    LI_OOB_NMS_TABLE,
    LI_NIT_PORT_NUM,
    LI_BAT_PORT_NUM,
    LI_SDT_PORT_NUM,
    LI_EIT_PORT_NUM,
    LI_EMM_PORT_NUM,
    LI_FIPS_CODE_TABLE,
    /* Basic video info */
    BV_POWER_AGC_IN_DBMV,
    BV_AQM_MER,
    /* Digital video info */
    DV_POWER_AGC_IN_DBMV,
    DV_FEC_LOCK,
    DV_VIDEO_PID,
    DV_AUDIO_PID,
    DV_ECM_PID,
    DV_PMT_PID,
    /* FAT table info */
    FAT_PCR_LOCK,
    FAT_SNR,
    FAT_FEC_BER,
    /* DOCSIS downstream info */
    DOCSIS_DS_CHANNEL_FREQ,
    DOCSIS_DS_QAM_MODE,
    DOCSIS_DS_SYMBOL_RATE,
    DOCSIS_DS_SIGNAL_LOCK,
    DOCSIS_DS_SNR,
    DOCSIS_DS_PACKET_SYNC,
    /* DOCSIS upstream info */
    DOCSIS_US_CHANNEL_FREQ,
    DOCSIS_US_SYMBOL_RATE,
    DOCSIS_US_TX_POWER,
    DOCSIS_US_MODULATION_PROFILE,
    DOCSIS_US_UCID,
    /* DOCSIS Internet Protocol info */
    DOCSIS_IP_DNS_SERVER,
    DOCSIS_IP_DHCP_SERVER,
    DOCSIS_IP_DEFAULT_GW,
    DOCSIS_IP_SUBNET_MASK,
    DOCSIS_IP_UNI_TX_COUNT,
    DOCSIS_IP_UNI_RX_COUNT,
    DOCSIS_IP_SYS_UPTIME,
    /* STB Network information */
    STB_NI_IP_ADDRESS,
    STB_NI_SUB_NET_MASK,
    STB_NI_DEFAULT_GATEWAY,
    STB_NI_DNS_SERVER_TABLE,
    STB_NI_DNS_SERVER_ADDR_COUNT,
    STB_NI_DHCP_SERVER,
    STB_NI_UNI_TX_COUNT,
    STB_NI_UNI_RX_COUNT,
    STB_NI_MCAST_TX_COUNT,
    STB_NI_MCAST_RX_COUNT,
    STB_NI_MCAST_TABLE,
    STB_NI_MCAST_ADDR_COUNT,
    STB_NI_OOB_DATA_CHANNEL_TYPE,
    STB_NI_TUNNEL_TABLE,
    /* CM Network information */
    STB_CM_IP_ADDRESS,
    STB_CM_SUB_NET_MASK,
    STB_CM_DEFAULT_GATEWAY,
    STB_CM_CONFIG_FILE,
    STB_CM_DHCP_SERVER,
    STB_CM_UNI_TX_COUNT,
    STB_CM_UNI_RX_COUNT,
    STB_CM_MCAST_TX_COUNT,
    STB_CM_MCAST_RX_COUNT,
    STB_CM_CMTS_MAC_ADDRESS,
    /* DVBSI info */
    DVBSI_NIT_LAST_RX,
    DVBSI_BAT_LAST_RX,
    DVBSI_TOT_LAST_RX,
    DVBSI_NUM_TRANSPORT_STREAMS,
    /* AMS component version */
    AMS_VERSION_NUMBER,
    LI_OOB_SRM_TABLE,
    LI_OOB_EMMG_TABLE,
    LI_ICHANNEL_TABLE
} DIAGNOSTIC_TYPE;

#define CABLE_SYMBOL_RATE_UNKNOWN 0xFFFFFFFF

typedef struct cIpAddress{
    UBYTE   type;
    union address_
    {
    ULONG   IPv4_Address;
    UBYTE   IPv6_Address [IPV6_ADDRESS_LENGTH];
    }address;
}IPADDRESS;

typedef struct cStbOobAddrTable_
{
    USHORT  instance;
    int     table_id;
    IPADDRESS   ip_address;
    USHORT  port;
    USHORT  pid;

} OOBADDRTABLE;

typedef struct cStbOobEmmTable
{
    USHORT  instance;
    IPADDRESS   ip_address;
    USHORT  port;

} OOBEMMTABLE;

typedef struct cStbOigTable
{
    USHORT      instance;
    IPADDRESS   ip_address;
    USHORT      status;
    NDS_TIME    last_access;

} OIGTABLE;
typedef struct cStbSrmTable
{
    USHORT  instance;
    IPADDRESS   ip_address;
    USHORT  port;

} SRMTABLE;

typedef struct cStbEmmgTable
{
    USHORT  instance;
    IPADDRESS   ip_address;
    USHORT  port;

} EMMGTABLE;

typedef struct cStbIchanTable
{
    USHORT  instance;
    IPADDRESS   ip_address;
    USHORT  port;

} ICHANTABLE;

typedef struct cStbNetworkParameters
{
    UBYTE    stb_ip_address[MAX_IP_ADDR_STR_LEN];
    UBYTE    stb_subnet_mask[MAX_IP_ADDR_STR_LEN];
    UBYTE    stb_gateway_address[MAX_IP_ADDR_STR_LEN];
    UBYTE    stb_dns_server1[MAX_IP_ADDR_STR_LEN];
    UBYTE    stb_dns_server2[MAX_IP_ADDR_STR_LEN];
}NETWORK_PARAMETERS;

typedef enum interface_type
{
  IF_RS232,
  IF_CABLE,
  IF_EXT_PSTN,
  IF_INT_PSTN,
  IF_ETHERNET
}INTERFACE_TYPE;
typedef struct cStbAddrTable
{
    USHORT  instance;
    ULONG   ip_address;

} IPTABLE;

typedef struct FipsTable
{
    USHORT  instance;
    UBYTE   fips_code[FIPS_CODE_SIZE];
} FIPSTABLE;

/* translations of data types in the SNMP MIBs */

/* Taken from the MIB NDS-CORE-SMI.mi2 */
typedef enum lockstatustype
{
    locked=1,
    notLocked=2
} LOCKSTATUSTYPE;

/* Taken from the MIB NDS-CORE-STB-MIB.mi2 */
typedef enum oobdatachanneltype
{
    docsis=1,
    oneWayDsg=2,
    twoWayDsg=3
} OOBDATACHANNELTYPE;

/* The diagnostic parameters */
typedef union DIAGNOSTIC_PARAMETER_
{
    IPADDRESS               ip_address;                 /* STB IP Address */
    UBYTE               mac_address[MAC_ADDR_SIZE]; /* STB 48-bit MAC address */
    NDS_TIME            last_reportback_time;       /* Date / time of last reportback */
    CB_DIAG_STATUS      last_reportback_status;     /* Status of last reportback */
    ULONG               cable_ts_frequency;         /* Transport stream frequency in units of 1 kHz*/
    UBYTE               cable_qam_modulation_mode;  /* See apisvm.h for DVB_QAM16, DVB_QAM32 etc. */
    ULONG               cable_symbol_rate;          /* In units of 1000 symbols per second or CABLE_SYMBOL_RATE_UNKNOWN */
    ULONG               counter;                    /* SNR or PRE FEC BER */
    ULONG               dns_addr_count;             /* count of the total no. of DNS addresses */
    ULONG               mcast_addr_count;           /* count of the total no. of addresses in Mcast table*/
    CABLE_MODEM_STATUS  docsis_cm_status;           /* DOCSIS cable modem status */
    USHORT              port_number;                /* UDP port numbers */
    USHORT              power_DBMv;                 /* Power in DBMv */
    USHORT              pid;
    ULONG               packet_counter;             /* SNMP counter type - for UDP packets in etc. */
    ULONG               sys_up_time;                /* Time in ticks since last boot */
    NDS_TIME            last_received;              /* Time NIT, BAT & TOT last received */
    USHORT              ams_version;                /* AMS vesion.  High byte = major, low = minor */
    ULONG               region_id;                  /* Region id */
    ULONG               node_group_id;              /* This is now deprecated !*/
    FIPSTABLE           fips_code;                  /* FIPS code */
    USHORT              lep_id;                     /* LEP */
    OOBADDRTABLE        oobAddrTable;
    OOBEMMTABLE         oobEmmTable;
    OIGTABLE            oigTable;
    IPTABLE             ipTable;                    /* List of IP addresses DNS, traps, mcast groups */
    LOCKSTATUSTYPE      lock_status;                /* equivalent of LockStatus type in the core mib */
    ULONG               packet_sync;                /* DOCSIS downstream packet sync */
    ULONG               cable_modulation_profile;   /* DOCSIS upstream modulation profile */
    ULONG               ucid;                       /* DOCSIS upstream channel ID (router port) */
    OOBDATACHANNELTYPE  channel_type;               /* Type of return path : 2 way DOCSIS, DSG etc */
    UBYTE               config_file_name[CONFIG_FILE_SIZE]; /* DOCSIS config file name - truncated at 64 bytes */
    UBYTE               vod_node_group_id[NODE_GROUP_SIZE]; /* VOD Node group id - the real mcoy*/
    SRMTABLE            srmTable;
    EMMGTABLE           emmgTable;
    ICHANTABLE          ichanTable;

    UBYTE               padding[64];                /* Not referenced but used to set max. size of union */
} DIAGNOSTIC_PARAMETER;



/* Video Config */
typedef struct video_config
{
    USHORT horiz_res;
    USHORT vert_res;
    ASPECT_RATIOS aspect_ratio;
    FRAME_RATES fr;
    BOOLEAN line_std_allowed;
} VIDEO_CONFIG;


/* Audio Config */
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


/* Xconnection types */
typedef enum XCONNTYPE_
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
    XCONNTYPE_VOD_PLAYBACK
    #ifdef SERVICE_GROUP_DISCOVERY
        ,XCONNTYPE_SERVICE_GROUP_DISCOVERY
    #endif
} XCONNTYPE;


/* Xconnection status */
typedef enum XCONNSTATUS_ 
{
    XCONNSTATUS_CREATED,
    XCONNSTATUS_DESTROYED
} XCONNSTATUS;


/* table type */
#define    XLATE_TABLE            0    /* translation table */
#define    SYMB_RATE_TABLE        1    /* symbol rate table */
#define    ALL_TABLES            2    /* translation table & symbol rate table */


typedef struct dvb_sc_table_entry
{
    ULONG cable_frequency;
    ULONG cable_baud_rate;
    ULONG statellite_frequency;
    UBYTE statellite_polarisation;
    UBYTE cable_qam_type;
}DVB_SC_TABLE_ENTRY;


/* FEC coding scheme - obtained from delivery descriptor */
/* NOTE: these values do not correspond to their HDI counterparts */
#define DVB_QAM_UNDEFINED            (0)
#define DVB_QAM16                    (1)
#define DVB_QAM32                    (2)
#define DVB_QAM64                    (3)
#define DVB_QAM128                    (4)
#define DVB_QAM256                    (5)

#define DVB_FEC_INNER_UNDEFINED     (0)
#define DVB_FEC_INNER_1_2           (1)
#define DVB_FEC_INNER_2_3           (2)
#define DVB_FEC_INNER_3_4           (3)
#define DVB_FEC_INNER_5_6           (4)
#define DVB_FEC_INNER_7_8           (5)
#define DVB_FEC_INNER_1_3		(6)
#define DVB_FEC_INNER_1_4		(7)
#define DVB_FEC_INNER_2_4		(8)
#define DVB_FEC_INNER_2_5		(9)
#define DVB_FEC_INNER_3_5		(10)
#define DVB_FEC_INNER_4_5		(11)
#define DVB_FEC_INNER_8_9		(12)
#define DVB_FEC_INNER_9_10		(13)
#define DVB_FEC_INNER_NONE          (15)

#define DVB_FEC_OUTER_UNDEFINED        (0)
#define DVB_FEC_OUTER_NONE            (1)
#define DVB_FEC_OUTER_RS            (2)


/* Added common Satellite & Terrestrial defines */
#define DVB_POLARISATION_H        (0)
#define DVB_POLARISATION_V        (1)
#define DVB_POLARISATION_CL       (2)
#define DVB_POLARISATION_CR       (3)
#define DVB_MODULATION_QPSK        (1)
#define DVB_MODULATION_BPSK        (2)
#define DVB_BANDWIDTH_8MHZ        (0)
#define DVB_BANDWIDTH_7MHZ        (1)
#define DVB_BANDWIDTH_6MHZ        (2)


#define SATELLITE_DELIVERY_TAG        (0)
#define CABLE_DELIVERY_TAG            (1)
#define TERRESTRIAL_DELIVERY_TAG    (2)
#define SC_SATELLITE_DELIVERY_TAG     (3)
#define SC_CABLE_DELIVERY_TAG         (4)


/* Service Types NDS Defined*/
#define    SRVC_TYPE_NDS_ALL_TYPES        (0x00)


/* Service Types DVB Defined*/
#define    SRVC_TYPE_DIGITAL_TV        (0x01)
#define    SRVC_TYPE_DIGITAL_RADIO        (0x02)
#define    SRVC_TYPE_TELETEXT            (0x03)
#define    SRVC_TYPE_NVOD_REFERENCE    (0x04)
#define    SRVC_TYPE_NVOD_TIME_SHIFT    (0x05)
#define    SRVC_TYPE_MOSAIC            (0x06)
#define    SRVC_TYPE_PAL_CODED            (0x07)
#define    SRVC_TYPE_SECAM_CODED        (0x08)
#define    SRVC_TYPE_D_D2_MAC_CODED    (0x09)
#define    SRVC_TYPE_FM_RADIO            (0x0A)
#define    SRVC_TYPE_NTSC_CODED        (0x0B)
#define    SRVC_TYPE_DATA_BROADCAST    (0x0C)
/* 0x0D reserved Common Interface use */

#define SRVC_TYPE_RCS_MAP		    		(0x0E)
#define SRVC_TYPE_RCS_FLS		    		(0x0F)
#define SRVC_TYPE_DVB_MHP		    		(0x10)
#define SRVC_TYPE_MPEG2_HD_DIGITAL_TV   	(0x11)
/* 0x12 to 0x15 reserved for future use */

#define SRVC_TYPE_AVC_SD_DIGITAL_TV    		(0x16) /* AVC means Advanced Codec */
#define SRVC_TYPE_AVC_SD_NVOD_TIME_SHIFT    (0x17)
#define SRVC_TYPE_AVC_SD_NVOD_REFERENCE    	(0x18)
#define SRVC_TYPE_AVC_HD_DIGITAL_TV    	    (0x19)
#define SRVC_TYPE_AVC_HD_NVOD_TIME_SHIFT    (0x1A)
#define SRVC_TYPE_AVC_HD_NVOD_REFERENCE     (0x1B)
/* 0x1C to 0x7F reserved for future use */
#define    SRVC_TYPE_PURE_INTERACTIVE    (0x82)
#define    SRVC_TYPE_RECORDABLE_INTERACTIVE    (0x92)

/* For Channel definitions to be returned to App */
#define BYTES_SHORT_CHANNEL_NAME_LEN    	(17)
#define BYTES_DVB_CHANNEL_NAME_LEN      	(33)

#define NETWORK_UNKNOWN             		(0)
#define NETWORK_DVB                 		(1)
#define NETWORK_PSIP                		(2)

/*
 * The payload for SVM events to the application
 */

typedef struct psip_channel_info
{
    ULONG   major_id;
    USHORT  minor_id;
    USHORT  channel_TSID;
    USHORT  program_number;
    UBYTE   short_name[BYTES_SHORT_CHANNEL_NAME_LEN];
} PSIP_CHANNEL_INFO;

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

typedef struct chanel_info
{
    union ch_info_
    {
        PSIP_CHANNEL_INFO   psip_info;
        DVB_CHANNEL_INFO    dvb_info;
    } ch_info;
    UBYTE type_tag;
} CHANNEL_INFO;

//JU@NDS for MOR: closed because we don't use it and it is diffecalt for generation
/* XRPC_OFF */

typedef struct channel_def
{
    CHANNEL_INFO  ch_info;
    DELIVERY_DESC *p_desc;
}CHANNEL_DEF;

/* XRPC_ON */
typedef struct pl_new_channel_definition
{
    CHANNEL_INFO ch_info;
}PL_NEW_CHANNEL_DEFINITION;

typedef struct pl_signal_quality
{
    ULONG error_count;   /* number of errors */
    ULONG error_window;  /* number of bits checked */
    UBYTE signal_level;  /* normalised signal level */
    UBYTE signal_margin; /* signal margin in 1/10 dBs */
    XCONNECTION xconnection;
} PL_SIGNAL_QUALITY;

typedef struct pl_set_line_standard
{
    PAL_NTSC line_standard;
} PL_SET_LINE_STANDARD;

typedef struct pl_service_status
{
    SERVICE_REF    service_ref;
    SERVICE_STATUS  status;
    XCONNECTION xconnection;
} PL_SERVICE_STATUS;

typedef struct pl_component_status
{
    SERVICE_REF         service_ref;
    COMPONENT_TYPE    component;
    COMPONENT_STATUS     status;
    XCONNECTION xconnection;
} PL_COMPONENT_STATUS;

typedef struct pl_itinerant_end
{
    SERVICE_REF    service_ref;
} PL_ITINERANT_END;

typedef enum LANG_PREF_
{
    OVERRIDE_LANG = 0,
    PREF1_LANG    = 1,
    PREF2_LANG    = 2,
    PREF3_LANG    = 3,
    DEFAULT_LANG  = 4
    }LANG_PREF;

typedef struct pl_lang_status
{
    ISO639 lang ;
    LANG_PREF opt ;
} PL_LANG_STATUS ;

typedef struct pl_video_parameters
{
    VIDEO_CONFIG video_config;
} PL_VIDEO_PARAMETERS;

typedef struct pl_audio_parameters
{
    AUDIO_CONFIG audio_config;
} PL_AUDIO_PARAMETERS;

typedef struct PL_AUDIO_FILE_COMPLETED_
{
	ULONG event_qualifier;
}PL_AUDIO_FILE_COMPLETED;


typedef struct pl_search_mode_ts_found
{
    DELIVERY_DESC    found;
} PL_SEARCH_MODE_TS_FOUND;

typedef struct pl_search_mode_stop
{
    USHORT    tsFound;
    USHORT    tsTotal;
} PL_SEARCH_MODE_STOP;

typedef struct pl_notify_xconnection
{
    XCONNECTION xconnection;
    XCONNTYPE xconn_type;
    XCONNSTATUS xconn_status;
} PL_XCONNECTION_NEW_STATUS;

typedef struct pl_video_frame_tick
{
    ULONG timecode;
} PL_VIDEO_FRAME_TICK;

typedef enum TUNER_STATUS
{
    TUNER_LOCKED,
    TUNER_NOT_LOCKED,
    TUNER_NOT_USED
} TUNER_STATUS;

typedef enum display_mode
{
    HORIZ_EXPANSION,
    PILLARBOX,
    VERT_PAN_SCAN,
    HORIZ_COMPRESSION,
    LETTERBOX,
    HORIZ_PAN_SCAN
} DISPLAY_MODE;

typedef enum diseqc_switch_mode
{
    SWITCH_MODE_NONE,
    SWITCH_MODE_DISEQC,
    SWITCH_MODE_SATCR
} DISEQC_SWITCH_MODE;
#ifdef SERVICE_GROUP_DISCOVERY
typedef enum group_id_acq_source
{
    VOD_BARKER_TS = 0,              /*tune to VOD Barker TS &aquire group id */
    DHCP_PRIVATE_PARAMETER = 1      /*Acquire group id from DHCP as a private parameter */
}GROUP_ID_ACQ_SOURCE;
/*******************************************************************************
 *
 *  Function Name : APIGetVodNodeGroupIdEx
 *  Description   : This is called by the app querying for the Service Group Id.
 *
 *  Parameters    : ULONG *group_id, 
 *                  GROUP_ID_ACQ_SOURCE source, 
 *                  BOOLEAN forced_acquire
 *  Changes       : group_id
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS  APIGetVodNodeGroupIdEx(ULONG *group_id,
                               GROUP_ID_ACQ_SOURCE source, 
                               BOOLEAN forced_acquire);

#endif
/************************************************************************
* API SVM FUNCTION PROTOTYPES
************************************************************************/
/*****************************************************************************
*
* Function Name : APIEnableTimeCodeEvent
* Description   : Enables video frame tick events
*
* Returns       : INVALID_PARAMETER if wrong parameter is passed.
*                 OK if successful in enabling/disabling event
*                 ERROR otherwise
* Parameters:
*         IN      bEnable - Enable/Disable time code event.
*
*****************************************************************************/
STATUS APIEnableTimeCodeEvent(BOOLEAN bEnable);

/*****************************************************************************
*
* Function Name : APIGetTimeCode
* Description   : Returns the latest video frame time code to Application.
*
* Returns       : OK
*                 ERROR if no new events are received from HDI.
*                 EVENT_NOT_ENABLED if frame time code event is not enabled.
* Parameters:
*         IN      *timecode
*
*****************************************************************************/
STATUS APIGetTimeCode(ULONG *timecode /* \XRPC IN */);

/*********************************************************************
 * Function: APICurrentServiceStatus
 *
 * Description: To be used only with valid xconnection number.
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
STATUS APICurrentServiceStatus(SERVICE_REF *service /* \XRPC OUT */, SERVICE_STATUS *status /* \XRPC OUT */, 
                               XCONNECTION xconnection);

/*******************************************************************************
 *
 *  Function Name : APIGetTunerStatus
 *  Description   : Returns status of the given tuner
 *
 * Returns:
 *        OK
 *        ERROR
 *      ILLEGAL_PARAMETER if tuner number is invalid
 *
 * Parameters:
 *        IN     tuner_no
 *        OUT     tuner_status
 *********************************************************************/

STATUS APIGetTunerStatus(DEVICE_NO tuner_no, TUNER_STATUS *tuner_status /* \XRPC OUT */);

/*********************************************************************
 * Function: APICurrentComponentStatus
 *
 * Description: To be used only with valid xconnection number.
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
STATUS APICurrentComponentStatus(SERVICE_REF *service /* \XRPC OUT */, COMPONENT_TYPE component_type,
               COMPONENT_STATUS *component_status /* \XRPC OUT */, XCONNECTION xconnection);

/*********************************************************************
 * Function: APISelectComponent
 *
 * Description: To be used only with valid xconnection number.
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
STATUS APISelectComponent(const SERVICE_REF *service_ref /* \XRPC IN */, UBYTE component_tag, 
                          XCONNECTION xconnection);

/*********************************************************************
 * Function: APISetAudioPreferenceLanguage
 *
 * Description:
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
STATUS APISetAudioPreferenceLanguage(LANG_PREF preference,ISO639 *lang /* \XRPC IN */);

/*********************************************************************
 * Function: APIEnquireAudioPreferenceLanguage
 *
 * Description:
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
STATUS APIEnquireAudioPreferenceLanguage(LANG_PREF preference,ISO639 *lang /* \XRPC OUT */);

/*********************************************************************
 * Function: APIEnquireCurrentAudioLanguage
 *
 * Description: To be used only with valid xconnection number.
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
STATUS APIEnquireCurrentAudioLanguage(LANG_PREF *preference /* \XRPC OUT */,ISO639 *lang /* \XRPC OUT */, 
                                      XCONNECTION xconnection);

/*********************************************************************
 * Function: APIDisplaySubtitles
 *
 * Description: Enable/Disable subtitles in given xconnection and
 *        store the value in NVRAM to be used later with other xconnections.
 *        If XCONNECTION_INVALID is given, the value is only stored in
 *        NVRAM.
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        BOOLEAN      IN : TRUE to enable subtitles, FALSE to disable
 *        XCONNECTION  IN : real xconnection number or XCONNECTION_INVALID
 *********************************************************************/
STATUS APIDisplaySubtitles(BOOLEAN subtitles_on, XCONNECTION xconnection);

/*********************************************************************
 * Function: APIEnquireCurrentSubtitleLanguage
 *
 * Description: To be used only with valid xconnection number.
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
STATUS APIEnquireCurrentSubtitleLanguage(LANG_PREF *preference /* \XRPC OUT */,
                                         ISO639 *lang /* \XRPC OUT */, XCONNECTION xconnection);

/*********************************************************************
 * Function: APISetSubtitlePreferenceLanguage
 *
 * Description:
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
STATUS APISetSubtitlePreferenceLanguage(LANG_PREF preference,ISO639 *lang /* \XRPC IN */);

/*********************************************************************
 * Function: APIEnquireSubtitlePreferenceLanguage
 *
 * Description:
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
STATUS APIEnquireSubtitlePreferenceLanguage(LANG_PREF preference,ISO639 *lang /* \XRPC OUT */);

/*********************************************************************
 * Function: APIEnquireVideoParameters
 *
 * Description: To be used only with a valid xconnection number.
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
STATUS APIEnquireVideoParameters(VIDEO_CONFIG *vc /* \XRPC OUT */, XCONNECTION xconnection);

/*********************************************************************
 * Function: APISetLineStandard
 *
 * Description:
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
STATUS APISetLineStandard(BOOLEAN allow_625, BOOLEAN allow_525);

/*********************************************************************
 * Function: APIGetLineStandard
 *
 * Description:
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
STATUS APIGetLineStandard(BOOLEAN *allowed_625 /* \XRPC OUT */, BOOLEAN *allowed_525 /* \XRPC OUT */);

/*********************************************************************
 * Function: APISetDefLineStandard
 *
 * Description:
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
STATUS APISetDefLineStandard(DEF_LINE_STD def_standard);

/*********************************************************************
 * Function: APIGetDefLineStandard
 *
 * Description:
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
STATUS APIGetDefLineStandard(DEF_LINE_STD *def_standard /* \XRPC OUT */);

/*********************************************************************
 * Function: APIEnableComponent
 *
 * Description: To be used only with a valid xconnection number.
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
STATUS APIEnableComponent(COMPONENT_TYPE component, BOOLEAN enable, XCONNECTION xconnection);

/*********************************************************************
 * Function: APIStartVideoDecoding
 *
 * Description: To be used only with a valid xconnection number
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
STATUS APIStartVideoDecoding(XCONNECTION xconnection);

/*********************************************************************
 * Function: APIStopVideoDecoding
 *
 * Description: To be used only with a valid xconnection number.
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
STATUS APIStopVideoDecoding(VIDEO_STOP_MODES mode, XCONNECTION xconnection);

/*********************************************************************
 * Function: APISetDefaultFreezeFrameMode
 *
 * Description:
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
STATUS APISetDefaultFreezeFrameMode(VIDEO_STOP_MODES mode);

/*********************************************************************
 * Function: APIGetDefaultFreezeFrameMode
 *
 * Description:
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
STATUS APIGetDefaultFreezeFrameMode(VIDEO_STOP_MODES *mode /* \XRPC OUT */);

/*********************************************************************
 * Function: APIGetDisplayType
 *
 * Description:
 *
 * Returns:
 *
 * Parameters:
 *        TV_ASPECT_RATIOS * OUT : pointer to aspect ratio
 *********************************************************************/
STATUS APIGetDisplayType(TV_ASPECT_RATIOS *display_type /* \XRPC OUT */);
#ifdef AR_BACKWARD_COMPATIBILITY
/*********************************************************************
 * Function: APISetDisplayType
 *
 * Description:
 *
 * Returns:
 *
 * Parameters:
 *        TV_ASPECT_RATIOS IN
 *********************************************************************/


STATUS APISetDisplayType(TV_ASPECT_RATIOS display_type);
#endif
/*********************************************************************
 * Function: APISet525LineCompStd
 *
 * Description:
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        VIDEO_STANDARDS IN
 *********************************************************************/
STATUS APISet525LineCompStd(VIDEO_STANDARDS std);

/*********************************************************************
 * Function: APIGet525LineCompStd
 *
 * Description:
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        VIDEO_STANDARDS * OUT
 *********************************************************************/
STATUS APIGet525LineCompStd(VIDEO_STANDARDS *std /* \XRPC OUT */);

/*********************************************************************
 * Function: APISet625LineCompStd
 *
 * Description:
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        VIDEO_STANDARDS IN
 *********************************************************************/
STATUS APISet625LineCompStd(VIDEO_STANDARDS std);

/*********************************************************************
 * Function: APIGet625LineCompStd
 *
 * Description:
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        XCONNECTION       IN
 *********************************************************************/
STATUS APIGet625LineCompStd(VIDEO_STANDARDS *std /* \XRPC OUT */);

/*********************************************************************
 * Function: APISetCompositeVideoOutput
 *
 * Description:
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        HANNEL_MODE     IN
 *      UBYTE           IN
 *        XCONNECTION     IN
 *********************************************************************/
STATUS APISetCompositeVideoOutput(CHANNEL_MODE mode, UBYTE ch);

/*********************************************************************
 * Function: APIGetCompositeVideoOutput
 *
 * Description:
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        XCONNECTION     IN
 *        CHANNEL_MODE *  OUT
 *      UBYTE *         OUT
 *********************************************************************/
STATUS APIGetCompositeVideoOutput(CHANNEL_MODE *mode /* \XRPC OUT */, UBYTE *ch /* \XRPC OUT */);

/*********************************************************************
 * Function: APISetEmailIndicator
 *
 * Description:
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
STATUS APISetEmailIndicator(BOOLEAN on);

/*********************************************************************
 * Function: APISetFrontPanelIndicator
 *
 * Description:
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
STATUS APISetFrontPanelIndicator(UBYTE indicator, BOOLEAN on);

/*********************************************************************
 * Function: APISetStandby
 *
 * Description:
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
STATUS APISetStandby(OPERATING_MODES standby);

/*********************************************************************
 * Function: APIGetStandby
 *
 * Description:
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
STATUS APIGetStandby(OPERATING_MODES *standby /* \XRPC OUT */);

/*********************************************************************
 * Function: APIEnquireAudioLimits
 *
 * Description:
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
STATUS APIEnquireAudioLimits(BYTE *min_level /* \XRPC OUT */,BYTE *max_level /* \XRPC OUT */,BOOLEAN *balance /* \XRPC OUT */);

/*********************************************************************
 * Function: APIGetVolume
 *
 * Description:
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
STATUS APIGetVolume (BYTE *left_level /* \XRPC OUT */,BYTE *right_level /* \XRPC OUT */);

/*********************************************************************
 * Function: APISetVolume
 *
 * Description:
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
STATUS APISetVolume (BYTE left_level,BYTE right_level);

/*********************************************************************
 * Function: APIGetDefaultVolume
 *
 * Description:
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
STATUS APIGetDefaultVolume (BYTE *left_level /* \XRPC OUT */,BYTE *right_level /* \XRPC OUT */);

/*********************************************************************
 * Function: APISetDefaultVolume
 *
 * Description:
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
STATUS APISetDefaultVolume (BYTE left_level,BYTE right_level);

/*********************************************************************
 * Function: APISetMuteStatus
 *
 * Description:
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
STATUS APISetMuteStatus (BOOLEAN mute);

/*********************************************************************
 * Function: APIGetMuteStatus
 *
 * Description:
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
STATUS APIGetMuteStatus (BOOLEAN *mute /* \XRPC OUT */);

/*********************************************************************
 * Function: APIGetAudioRouting
 *
 * Description:
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
STATUS APIGetAudioRouting (AUDIO_ROUTING *ar /* \XRPC OUT */);

/*********************************************************************
 * Function: APISetAudioRouting
 *
 * Description:
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
STATUS APISetAudioRouting (AUDIO_ROUTING ar);

/*********************************************************************
 * Function: APISetAutoBleep
 *
 * Description:
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
STATUS APISetAutoBleep (BOOLEAN bleep);

/*********************************************************************
 * Function: APIGetAutoBleepStatus
 *
 * Description:
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
STATUS APIGetAutoBleepStatus (BOOLEAN *bleep /* \XRPC OUT */);

/*********************************************************************
 * Function: APIBleep
 *
 * Description:
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
STATUS APIBleep (void);

/***********************************************************************
 *
 *  Function Name : APIGetDiagnosticParameter
 *  Description   : This function gets the diagnostic parameter
 *                  specified by the diagnostic_type argument.
 *
 *  Arguments In  : diagnostic_type - The type of diagnostic parameter
 *                                    to get.
 *
 *  Modifies      : diagnostic_parameter - The returned parameter.
 *  Returns       : OK if successful,
 *                  ILLEGAL_PARAMETER if undefined diagnostic type
 *                  or ERROR if parameter could not be obtained.
 *
 ***********************************************************************/

STATUS APIGetDiagnosticParameter(DIAGNOSTIC_TYPE diagnostic_type,
                                 DIAGNOSTIC_PARAMETER* diagnostic_parameter/*\XRPC OUT*/);
/*********************************************************************
 * Function: APIEnquireSTBIdentity
 *
 * Description:
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
STATUS APIEnquireSTBIdentity(STB_IDENTITY *identity/* \XRPC IN OUT */);

/* \XRPC_OFF */

/* Not supported by \XRPC */
/*********************************************************************
 * Function: APIEnquireDriverVersion
 *
 * Description:
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
STATUS APIEnquireDriverVersion(const UBYTE **driver_version);

/* \XRPC_ON */
/*********************************************************************
 * Function: APIGetStartupOperatingMode
 *
 * Description:
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
STATUS APIGetStartupOperatingMode(OPERATING_MODES *operating_mode /* \XRPC IN */);

/*********************************************************************
 * Function: APISetScartPin8
 *
 * Description:
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
//JU@NDS for MOR: to close. We don't pass compilation due to it!!!
//SCART_PIN8_LEVELS is defined in device.hbut this file doesn't include this header file
/* STATUS APISetScartPin8 (SCART_PIN8_LEVELS vcr_pin8_level, 
                        SCART_PIN8_LEVELS tv_pin8_level); */

/* \XRPC_OFF */
/* Not supported by \XRPC */
/*********************************************************************
 * Function: APIGetScartPin8
 *
 * Description:
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
//JU@NDS for MOR: to close. We don't pass compilation due to it!!!
//SCART_PIN8_LEVELS is defined in device.hbut this file doesn't include this header file
/* STATUS APIGetScartPin8 (SCART_PIN8_LEVELS *vcr_pin8_level,
                        SCART_PIN8_LEVELS *tv_pin8_level);
*/
/* \XRPC_ON */

/*********************************************************************
 * Function: APISetScartVideoFormat
 *
 * Description:
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
//JU@NDS for MOR: to close. We don't pass compilation due to it!!!
//SCART_VIDEO_FORMATS is defined in device.hbut this file doesn't include this header file

/*STATUS APISetScartVideoFormat (SCART_VIDEO_FORMATS vcr_video_format,
                               SCART_VIDEO_FORMATS tv_video_format);
  */
/*********************************************************************
 * Function: APIGetScartVideoFormat
 *
 * Description:
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
//JU@NDS for MOR: to close. We don't pass compilation due to it!!!
//SCART_VIDEO_FORMATS is defined in device.hbut this file doesn't include this header file

/*
 * STATUS APIGetScartVideoFormat (SCART_VIDEO_FORMATS *vcr_video_format/ * \XRPC OUT * /,
 *                                SCART_VIDEO_FORMATS *tv_video_format / * \XRPC OUT * / );
 *
*/

/*********************************************************************
 * Function: APIGetXConnectionType
 *
 * Description: Get xconnection type of the given xconnection. See
 *              XCONNTYPE definition for more information about the
 *              different types.
 *
 * Returns:
 *        OK
 *        ERROR : if xconnection is not a valid number
 *
 * Parameters:
 *        XCONNECTION IN
 *        XCONNTYPE * OUT
 *********************************************************************/
STATUS APIGetXConnectionType(XCONNECTION xconnection, XCONNTYPE *conn_type /* \XRPC OUT */);

/*********************************************************************
 * Function: APIGetXConnectionByType
 *
 * Description: Provide the xconnection number of the type of xconnection
 *              given as parameter. If there is more than one xconnection
 *              of the same type running, only one will be returned.
 *              This can be updated in the future adding a counter of
 *              xconnection also as output parameter and returning an
 *              array of xconnection numbers.
 *                If there is no xconnection of the given type running,
 *              XCONNECTION_INVALID is returned.
 *
 * Returns:
 *        OK
 *
 * Parameters:
 *        XCONNTYPE     IN
 *        XCONNECTION * OUT
 *********************************************************************/
STATUS APIGetXConnectionByType(XCONNECTION *xconnection /* \XRPC OUT */, XCONNTYPE conn_type);

 /*********************************************************************
* Function: APISetSkew
 *
 * Description:
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
STATUS APISetSkew( UBYTE skew );

/*********************************************************************
 * Function: APIStoreHorizPeak
 *
 * Description:
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
STATUS APIStoreHorizPeak( UBYTE horizontal_ref );

/*********************************************************************
 * Function: APIStoreVerticalPeak
 *
 * Description:
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
STATUS APIStoreVerticalPeak(UBYTE vertical_ref);

/*********************************************************************
 * Function: APISetConfigLNB
 *
 * Description: Configure the LNB parameters to be used by all
 *        satellite tuners.
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        LNB_CONFIG  IN
 *        XCONNECTION IN
 *********************************************************************/
STATUS APISetConfigLNB(LNB_CONFIG config);

/*********************************************************************
 * Function: APIGetConfigLNB
 *
 * Description:
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
STATUS APIGetConfigLNB(LNB_CONFIG *config /* \XRPC OUT */);

/*********************************************************************
 * Function: APIManualTune
 *
 * Description: Tune the xconnection given with the delivery descriptor.
 *              The xconnection should have a front-end involved. If
 *              given xconnection is XCONNECTION_INVALID, a NULL-consumer
 *              will be created. This should be done only in the initialisation
 *              of the STB, because NULL-consumer is created automatically
 *              after that.
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        DELIVERY_DESC * IN
 *        XCONNECTION     IN
 *********************************************************************/
STATUS APIManualTune(DELIVERY_DESC *tuning_data /* \XRPC IN */, XCONNECTION xconn);

/*********************************************************************
 * Function: APIRequestSignalQualityEvents
 *
 * Description: To be called only with a valid xconnection number.
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        IN
 *        OUT
 *********************************************************************/
STATUS APIRequestSignalQualityEvents(BOOLEAN enable, XCONNECTION xconn);

/*********************************************************************
 * Function: APIStartTuningMonitoring
 *
 * Description: Function used to check if the connection between the
 *              LNB, cable and tuner is working properly. It is not
 *              suitable to check the dish orientation because to
 *              to that we can open a normal xconnection through the
 *              048 interface.
 *              If the tuner given as parameter is already asigned to
 *              an xconnection, that xconnection number is returned.
 *              If the tuner is not assigned to any xconnection, an
 *                special xconnection involving only the frontend is
 *              created and the number returned.
 *              The xconnection number should be used later to call
 *                APIRequestSignalQualityEvents and receive the quality
 *              information.
 *                APIEndTuningMonitoring should be called when the
 *                monitoring phase is finished.
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        DEVICE_NO     IN : tuner id (0,1..)
 *        XCONNECTION * OUT : xconnection to get the status
 *********************************************************************/
STATUS APIStartTuningMonitoring(DEVICE_NO tuner_no, XCONNECTION *xconnection /* \XRPC OUT */);

/*********************************************************************
 * Function: APIEndTuningMonitoring
 *
 * Description: To finish the monitoring of a frontend. If the xconnection
 *              given was created only for this purpouse, it will be
 *              destroyed; otherwise, it will remain active.
 *
 * Returns:
 *        OK
 *        ERROR
 *
 * Parameters:
 *        XCONNECTION IN
 *********************************************************************/
STATUS APIEndTuningMonitoring(XCONNECTION xconnection);

/*********************************************************************
 * Function    : APISetIEC958OutputPreference
 *
 * Description    : Called on start-up to set the IEC958 (S/PDIF) output preference
 *
 *
 * Returns    :
 *        OK
 *        ERROR
 *
 * Parameters    :
 *        IEC958_OUTPUT_PREF     IN
 *********************************************************************/
STATUS APISetIEC958OutputPreference(IEC958_OUTPUT_PREF preference);


/*********************************************************************
 * Function    : APIGetIEC958OutputPreference
 *
 * Description    : Called to obtain the IEC958 output preference
 *
 *
 * Returns    :
 *        OK
 *        ERROR
 *
 * Parameters    :
 *        IEC958_OUTPUT_PREF     OUT
 *********************************************************************/
STATUS APIGetIEC958OutputPreference(IEC958_OUTPUT_PREF * iec958OutputPref /* \XRPC OUT */);

/*******************************************************************************
 *
 * Function:    APIGetDolbyDigitalSupport
 * Description: Returns audio decoder capabilities:
 *                Dolby Digital decoder is present
 *                IEC 958 (S/P DIF) output support
 *                Dolby digital decoder operational mode switching support
 * Returns:
 *         OK
 *
 * Parameters:
 *      BOOLEAN*         OUT : TRUE if Dolby Digital decoder is supported
 *      IEC958_SUPPORT*  OUT : IEC 958 support
 *      BOOLEAN*         OUT : TRUE if Dolby Digital decoder operational
 *                             mode switching is supported
 *****************************************************************************/
STATUS APIGetDolbyDigitalSupport(BOOLEAN *dd_decoder_present /* \XRPC OUT */, 
                                  IEC958_SUPPORT *iec_958_support /* \XRPC OUT */,
                                  OPMODE_SUPPORT *op_mode_switching /* \XRPC OUT */);

/*******************************************************************************
 *
 * Function:    APIGetDolbyDigitalEnableStatus
 * Description: Gets the audio stream selection method
 * Returns:
 *         OK
 * Parameters:
 *      DOLBYDIGITAL_STATUS*    OUT : Current audio stream selection method
 *
 ******************************************************************************/
STATUS APIGetDolbyDigitalEnableStatus(DOLBYDIGITAL_STATUS *dd_status /* \XRPC OUT */);


/*******************************************************************************
 *
 * Function:    APISetDolbyDigitalEnableStatus
 * Description: Sets the audio stream selection method out of items in
 *                  DOLBYDIGITAL_STATUS:
 *                  DD_PREFERRED     - Use DD, else MPEG audio
 *                  DD_NOT_PREFERRED - Use MPEG audio, else DD
 *                  DD_NEVER         - Do NOT use DD audio
 *                  DD_ONLY          - Only use DD audio
 * Returns:
 *         OK
 * Parameters:
 *      DOLBYDIGITAL_STATUS     IN : Audio stream selection method to set
 *
 ******************************************************************************/
STATUS APISetDolbyDigitalEnableStatus(DOLBYDIGITAL_STATUS dd_status);


/*******************************************************************************
 *
 * Function:    APIGetDolbyDigitalOperationalMode
 * Description: Gets the Dolby Digital decoder current operational mode
 * Returns:
 *         OK
 * Parameters:
 *      DOLBYDIGITAL_OPMODE*    OUT : Dolby Digital decoder current
 *                                    operational mode
 *
 ******************************************************************************/
STATUS APIGetDolbyDigitalOperationalMode(DOLBYDIGITAL_OPMODE *dd_opmode /* \XRPC OUT */);


/*******************************************************************************
 *
 * Function:    APISetDolbyDigitalOperationalMode
 * Description: Sets the Dolby Digital decoder operational mode out of items in
 *                  DOLBYDIGITAL_OPMODE:
 *                  OPMODE_LINE - Line output
 *                  OPMODE_RF   - RF output
 * Returns:
 *         OK                - On success
 *         NOT_OK            - if feature is not supported
 *         ILLEGAL_PARAMETER - if given parameter is invalid
 * Parameters:
 *      DOLBYDIGITAL_OPMODE   IN : Dolby Digital decoder
 *                                 operational mode to set
 *
 ******************************************************************************/
STATUS APISetDolbyDigitalOperationalMode(DOLBYDIGITAL_OPMODE dd_opmode);

/******************************************************************************
*  Function Name : APIEnableIRReceiverPower
*  Description   : Allows the application to control the dc power, which is
*                  output on the STB second RF output to the IR receiver (TV Link).
*
*  Parameters    : enabled  TRUE to enable dc power, FALSE to disable.
*  Changes       : NONE
*  Returns       : OK
*                  ERROR
*                  ILLEGAL_FEATURE
*		      ILLEGAL_PARAMETER
*
******************************************************************************/
STATUS APIEnableIRReceiverPower(BOOLEAN enabled);
#ifdef AR_BACKWARD_COMPATIBILITY
STATUS APISetDisplayMode(DISPLAY_MODE display_mode);
STATUS APIGetDisplayMode(DISPLAY_MODE *display_mode /* \XRPC OUT */);
#endif
STATUS APIDHCPControlEnable(BOOLEAN state);
STATUS APISetNetworkParameters(NETWORK_PARAMETERS net_params, INTERFACE_TYPE  interface_type);

//JU@NDS to close, we don't need it

 /* \XRPC_OFF */
/* API functions added for step scan functionality */
STATUS  APISetNetworkSearchTable(const USHORT table_entries, const DELIVERY_DESC *search_table);
STATUS APIAbortNetworkSearch(void);

STATUS APIRegisterSupplementarySection(UBYTE *section);

STATUS APISetSatCRUserBandInfo(DEVICE_NO tuner_device_id, USHORT user_band, ULONG user_band_freq);

STATUS APISetConfigLNBEx(UBYTE lnb_number, LNB_CONFIG_EX lnb_config_ex);

STATUS APISetDiSEqCSwitchMode(DISEQC_SWITCH_MODE diseqc_switch_mode);
 /* \XRPC_ON */

#endif

