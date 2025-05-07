/*****************************************************************************
*  Copyright (c) 2001  : NDS - Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV
*  Task/Module Name    :  Service Monitor (Core) (Servmon)
*  File Name           :  res_mang.h
*  Author              :  David White
*  Originated          :  18/12/2000
*
*  Description         :  These are all the reporting functions that the core needs
*                        for the purpose of allocation of hardware to xconnections.
*
*                      :  Note. Common XTV types are defined in xtype.h
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.36  $$Author:   dharmendrap  $$Date:   Jul 06 2007 15:47:28  $
******************************************************************************/

#ifndef RES_MANG_H
#define RES_MANG_H

#include "apisvm.h"
#include "apidev.h"
#include "ip_types.h"

/***************************************************************
 * GENERAL LABELS
 ***************************************************************/

/* The field capability in HDI4 is limiting the number of frontends and
decoders to 4, so we do here. */

#define XC_MAX_NUM_PRODUCERS                (MAX_PRODUCERS)
#define XC_MAX_NUM_CONSUMERS                (MAX_CONSUMERS)


#ifndef DMC_IP_FRONTEND_0
#define DMC_IP_FRONTEND_0       (DMC_MEMORY_FRONTEND_0)
#endif

#ifndef DMC_IP_FRONTEND_1
#define DMC_IP_FRONTEND_1       (DMC_MEMORY_FRONTEND_1)
#endif

#ifndef DMC_IP_FRONTEND_2
#define DMC_IP_FRONTEND_2       (DMC_MEMORY_FRONTEND_2)
#endif

#ifndef DMC_IP_FRONTEND_3
#define DMC_IP_FRONTEND_3       (DMC_MEMORY_FRONTEND_3)
#endif

/* GET - IP  CQ1134276 */
/*
#ifndef PDT_IPFRONTEND
#define PDT_IPFRONTEND          (PDT_MEMORYFRONTEND)
#endif
*/
/* GET - IP CQ1134276 */

/* XC_MAX_NUM_DEMUXES defined in xconn.h */

/* Satellite Frontend capabilities. */
#define XC_FRONTEND_DVB_S                   0x00000001
#define XC_FRONTEND_DVB_S2              0x00000002
#define XC_FRONTEND_QPSK_MODULATION     0x00000004
#define XC_FRONTEND_8PSK_MODULATION         0x00000008
#define XC_FRONTEND_16APSK_MODULATION       0x00000010
#define XC_FRONTEND_32APSK_MODULATION       0x00000020
#define XC_FRONTEND_ROLLOFF_0_35            0x00000040
#define XC_FRONTEND_ROLLOFF_0_25            0x00000080
#define XC_FRONTEND_ROLLOFF_0_20            0x00000100
#define XC_FRONTEND_ROLLOFF_AUTO            0x00000200
#define MAX_IP_STREAM_INFO                      (8)

/* Terrestrial Frontend capabilities. */
#define XC_FRONTEND_DVB_T               0x00000400
#define XC_FRONTEND_DVB_T2              0x00000800
#define XC_FRONTEND_DVB_ATSC            0x00001000


/* USB CDC related values. Reference : CDC120-20101103-track.pdf section 4 */

#define CORE_USB_DEVICECLASS_CDC        0x02    /* Communications Interface Class */

#define CORE_USB_CDC_SUBCLASS_ACM       0x02    /* Abstract Control Model */
#define CORE_USB_CDC_SUBCLASS_ECM       0x06    /* Ethernet Networking Control Model */
#define CORE_USB_CDC_SUBCLASS_NCM       0x0D    /* Network Control Model */

#define CORE_USB_CDC_PROTOCOL_GSM       0x04    /* GSM 7.07 */
#define CORE_USB_CDC_PROTOCOL_3GPP      0x05    /* 3GPP 27.07 */
#define CORE_USB_CDC_PROTOCOL_CDMA      0x06    /* CDMA */

#define INVALID_DEVICE_SUB_TYPE     0xFFFF

/*!< partition name max length */
#define PARTITION_NAME_MAX_LENGTH       (36)

/*!< device name max length */
#define DEVICE_NAME_MAX_LENGTH          (64)

#define DEVICE_FILE_SYSTEM_TYPE_VFAT         ("vfat")

#define DEVICE_FILE_SYSTEM_TYPE_EXT2         ("ext2")

#define DEVICE_FILE_SYSTEM_TYPE_EXT3         ("ext3")

#define PNP_DEVICE_MOUNT_PATH_NAME        ("/mnt/usb")

#define PNP_DEVICE_MOUNT_PATH_NAME_LEN                  (32)

#define PNP_MAX_NUMBER_OF_MEDIA_DEVICES                 (1)

#define PNP_MAX_NUMBER_OF_PARTITIONS_FOR_MEDIA_DEVICES    (1)

#ifdef ENABLE_USB_PLAYBACK_WITH_WK_JAILING
#define WK_PNP_DEVICE_MOUNT_PATH_NAME  (JAILED_WK_USB_MOUNT_PATH)
#endif

/***************************************************************
 * CURRENT SERVICE INFORMATION STRUCTURES
 ***************************************************************/

/* STATES OF HARDWARE STATE MACHINE */

typedef enum {
    HS_STARTUP,
    HS_AWAITING_SIGNAL_LOCK,
    HS_SIGNAL_LOCKED,
    HS_SIGNAL_NOT_LOCKED,
    HS_ATTEMPTING_ALTERNATE_FREQ
} HARDWARE_STATE;

typedef enum {
    PROD_DEV_NOT_USED,
    PROD_DEV_EXT_DISCONNECTED,
    PROD_DEV_EXT_CONNECTED,
    PROD_DEV_INT

} PROD_DEVICE_STATE;

/*
  Satellite front-ends need a lot of stored state for live TV for 2 reasons:
  1) The complexity of LNB control
  2) Changing F/E settings may take a long time, causing unnecessary delays
     if unnecessary configuration calls are made.
*/

/* This part is common for all satellite tuners so it is stored globally */

typedef struct
{
    ULONG lo1;              /* KHz */
    ULONG lo2;              /* KHz */
    ULONG switch_point;     /* KHz */
    BOOLEAN inverts_spectrum;
} LNB_PARAMS;

#define NUMBER_OF_LNBS_SUPPORTED 4

/* This part is common for all satellite tuners so it is stored globally */
typedef struct
{
    UBYTE lnb_type;
    ULONG lo1;              /* KHz */
    ULONG lo2;              /* KHz */
    ULONG lo3;              /* KHz */
    ULONG switch_point;     /* KHz */
    BOOLEAN inverts_spectrum;
    USHORT orbital_position;
    UBYTE west_east_flag;
    UBYTE diseqc_port_mapped;
    UBYTE diseqc_satcr_no;  /* This LNB is connected to which SATCR/DISEQC device ?*/
    POLARISATION_MODES polarisation_mode;
    LNB_22KHZ_TONE lnb_22khz_tone;     /* If lnb_22khz_tone = 22KHZ_TONE_OFF/ON, this variable is used for setupLnb.
                                          Otherwise, "g_22KHzOnOffFlag" variable will be used for setupLnb */
} LNB_PARAMS_EX;

/* This part is stored in service info */
typedef struct
{
    MODULATION_PARAMS modulation_params;
    RATE_PARAMS rate_params;
    BOOLEAN tone_on;
} TUNER;

/* CQ 672237 - To Handle tune request faliure  */
/* States of  Tune Request */
typedef enum tag_tune_request_state
{
    TUNE_REQUEST_NOT_MADE,
    TUNE_REQUEST_SUCCEED,
    TUNE_REQUEST_FAILED
}TUNE_REQUEST_STATE;

/*
    Structure with information about the service being used to tune
    the frontend, as well as delivery descriptor, state of the frontend, etc.
    "service_id" and "event_id" are stored in the CORE_CONNECTION structure
*/
typedef struct
{
    USHORT                  transport_stream_id;
    USHORT                  original_network_id;
    DELIVERY_DESC           delivery;               /* used by hdwrctrl*/
    TUNER                   tuner_params;           /* used by hdwrctrl */
    HARDWARE_STATE          hardware_state;         /* used by hdwrctrl */
    BOOLEAN                 tsref_valid;            /* used by hdrwctrl */
    BOOLEAN                 signal_quality_enabled; /* used by hdwrctrl */
    TUNE_REQUEST_STATE      tune_request_state;     /* used by hdwrctrl */
} TUNED_SERVICE_INFO;


/***************************************************************
 * PRODUCERS AND CONSUMERS
 ***************************************************************/
/*!
 *  @brief Device Tuner Capability enum - Tuner mode
 */
typedef enum CORE_TUNER_CAPABILITY
{
  CORE_SAT_DVB_S      = 0x00000001,
  CORE_SAT_DVB_S2     = 0x00000002,
  CORE_SAT_ABS_S      = 0x00000004,
  CORE_CABLE_ANNEX_A  = 0x00000008,
  CORE_CABLE_ANNEX_B  = 0x00000010,
  CORE_CABLE_ANNEX_C  = 0x00000020,
  CORE_CABLE_ANNEX_D  = 0x00000040,
  CORE_CABLE_ANALOGUE = 0x00000080,
  CORE_TERR_DVB_T     = 0x00000100,
  CORE_TERR_DVB_T2    = 0x00000200,
  CORE_TERR_ATSC      = 0x00000400,
  CORE_TERR_ISDB_T    = 0x00000800,
  CORE_TERR_ANALOGUE  = 0x00001000
} CORE_TUNER_CAPABILITY;

/*!
 *  @brief Device Tuner Sub Type enum
 */
typedef enum device_tuner_subtype
{
  DEVICE_TUNER_SAT      = 0x00000001,
  DEVICE_TUNER_CABLE    = 0x00000002,
  DEVICE_TUNER_TERR     = 0x00000004
} DEVICE_TUNER_SUB_TYPE;

/*!
 *  @brief Device Decoder Sub Type enum
 */
typedef enum device_decoder_sub_type
{
  DEVICE_DECODER_AUDIO  = 0x00000001,
  DEVICE_DECODER_VIDEO  = 0x00000002,
  DEVICE_DECODER_4K  	= 0x00000004
} DEVICE_DECODER_SUB_TYPE;



/*!
 *  @brief File Sub Type enum
 */
typedef enum device_file_sub_type
{
  DEVICE_FILE_PLAYBACK,
  DEVICE_FILE_RECORD
} DEVICE_FILE_SUB_TYPE;

/*!
 *  @brief File Sub Type enum
 */
typedef enum device_transcoder_sub_type
{
  DEVICE_TRANSCODER_DRM_TO_NETWORK,
  DEVICE_TRANSCODER_DRM_TO_STORAGE

} DEVICE_TRANSCODER_SUB_TYPE;

/*!
 *  @brief NW Sub Type enum
 */
typedef enum device_nw_prd_sub_type
{
  DEVICE_NW_PROD_IP,
  DEVICE_NW_PROD_MEMORY
} DEVICE_NW_PROD_SUB_TYPE;

/*!
 *  @brief Demux Sub Type enum
 */
typedef enum device_demux_sub_type
{
  DEVICE_DEMUX              = 0x00000001,
  DEVICE_DEMUX_CHUNK_INPUT  = 0x00000002
} DEVICE_DEMUX_SUB_TYPE;
/*!
 *  @brief fe modulation structure.
 */
typedef struct core_fe_modulation
{
  ULONG  qam;
  ULONG  psk;
  ULONG  analogue;
  ULONG  vsb;
} CORE_FRONTEND_MODULATION;

typedef struct sat_fe_dvb_s_caps
{
  SAT_MODULATION_CAPS mod;
  SAT_ROLLOFF_CAPS rolloff;
  BOOLEAN bLnbVoltage;
  BOOLEAN bLnbCurrent;
  BOOLEAN bLnbPulse;
  UBYTE reserved[32];
}SAT_FE_DVB_S_CAPS;

typedef struct sat_fe_dvb_s2_caps
{
  SAT_MODULATION_CAPS mod;
  SAT_ROLLOFF_CAPS rolloff;
  BOOLEAN bLnbVoltage;
  BOOLEAN bLnbCurrent;
  BOOLEAN bLnbPulse;
  UBYTE reserved[32];
}SAT_FE_DVB_S2_CAPS;

/*!
 *  @brief sat fe caps structure.
 */
typedef struct core_sat_fe_caps
{
  ULONG min_frequency;
  ULONG max_frequency;
  SAT_FE_DVB_S_CAPS sat_fe_dvb_s;
  SAT_FE_DVB_S_CAPS sat_fe_dvb_s2;
} CORE_SAT_FRONTEND_CAPS;

/*!
 *  @brief cable fe caps structure.
 */
typedef struct core_cable_fe_caps
{

  void*       extension_info;
  ULONG       tuning_step;
  ULONG       min_frequency;
  ULONG       max_frequency;
  BOOLEAN     auto_scanning;
  BOOLEAN     analogue_fe;
  BOOLEAN     auto_symbol;
  USHORT      supported_qam_bitmap;
  USHORT      channel_width;
  USHORT      capture_range;
  UBYTE       reserved[32];
} CORE_CABLE_FRONTEND_CAPS;

/*!
 *  @brief terr fe caps structure.
 */
typedef struct core_digital_fe_caps
{
  CORE_FRONTEND_MODULATION  modulation;
  ULONG min_frequency;
  ULONG max_frequency;
  UBYTE reserved[32];
} CORE_DIGITAL_FRONTEND_CAPS;

/*!
 *  @brief fe caps structure.
 */
typedef struct core_fe_caps
{
  CORE_SAT_FRONTEND_CAPS     satCaps;
  CORE_CABLE_FRONTEND_CAPS   cableCaps;
  CORE_DIGITAL_FRONTEND_CAPS terrCaps;
} CORE_FE_CAPABILITY;

typedef struct {
    TAG ipfe_play_tag;
} IPFE_PLAY_INFO;

typedef struct
{
    DEVICE_NO tuner_id;
    UBYTE lnb_no;
} LNB_FOR_TUNER;

typedef struct
{
    DEVICE_NO tuner_id;
    UBYTE diseqc_databyte;
} DISEQC_FOR_TUNER;

typedef struct xc_frontend_producer
{
    XC_PRODUCER             prod;
    TUNED_SERVICE_INFO      current_service; /* This is moved to avoid type casting, avoid any new attribute above this */
    ULONG                   tune_request_qualifier;
    DIGITAL_TUNE_TYPE       digital_tune_type;
    PROD_DEVICE_STATE       prod_dev_state; /* indicates whether the produce device is connected or disconnected(possible only
                                               for external tuner)*/
    CORE_FE_CAPABILITY      fe_caps;
} XC_FRONTEND_PRODUCER;

/*! \brief   This will contain the IP-address related information. */
typedef struct ip_address_desc
{
    UBYTE   address_mask; /*<! Bit mask identify the source address only or dest address only or both. */
    IP_ADDRESS_INFO src_ip_info;/*<! contains source IP and port Information */
    IP_ADDRESS_INFO dest_ip_info;/*<! contains source IP and port Information */
}IP_ADDRESS_DESC;

typedef struct ip_stream_information
{
    UBYTE stream_type;
    IP_ADDRESS_DESC ip_desc;
}IP_STREAM_INFORMATION;

typedef struct xc_ip_producer
{
    XC_PRODUCER         prod;
    TUNED_SERVICE_INFO  current_service;
    NWF_PLAYBACK_TYPE       (*GetProducerSubtype)(void *pprod);
    STATUS              (*PMT_Processed)(void *pcc);
}XC_IP_PRODUCER;

typedef struct
{
    XC_PRODUCER         prod;
    TUNED_SERVICE_INFO  current_service;
    NWF_PLAYBACK_TYPE       (*GetProducerSubtype)(void *pprod);
    IPFE_PLAY_INFO      play_info;
    IP_STREAM_INFORMATION ip_stream_info[MAX_IP_STREAM_INFO]; /* list of ip multicast joined on that Xconnection. */
    NWF_PLAYBACK_TYPE       plbk_type; /* tells the type of playback */
} XC_IPFE_PRODUCER;

typedef enum xc_nwfile_state_
{
    NW_FILE_INITIALISED = 0,
    NW_FILE_OPENED,
    NW_FILE_STOPPED,
    NW_FILE_STARTED,
    NW_FILE_RUNNING
}XC_NWFILE_STATE;

typedef STATUS (*PMT_Processed_cb)(CORE_CONNECTION * pcc);

typedef union
{
    /* GET - IP  CQ1134276 */
    IP_STREAM_INFORMATION ip_stream_info[MAX_IP_STREAM_INFO]; /* list of ip multicast joined on that Xconnection. */
    UBYTE uri[MAX_URI_LEN];/* ULive01170731-OTT VOD development in CORE */
}NWF_SRC_DETAILS;

typedef enum {
    PNP_DEVICE_STATE_NONE,         /* PnP Device will be in this state, if slot is not Initialized*/
    PNP_DEVICE_STATE_INITIALIZED,  /* PnP Device will be in this state, if slot is Initialized or slot is made free on detach*/
    PNP_DEVICE_STATE_UPDATING,     /* PnP Device will be in this state, if device info is getting updated */
    PNP_DEVICE_STATE_UPDATED,      /* PnP Device will be in this state, before notifying to AppTask */
    PNP_DEVICE_STATE_NOTIFIED_APP  /* PnP Device will be in this state, on notified to AppTask  */
} PNP_DEVICE_STATE;

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT

typedef enum stream_from_vertical_device_status{
    STREAM_FROM_VERTICAL_DEVICE_STATUS_NONE,
    STREAM_FROM_VERTICAL_DEVICE_STATUS_BUFFER_UNDERFLOW,
    STREAM_FROM_VERTICAL_DEVICE_STATUS_NO_SIGNAL_FROM_MGW,
    STREAM_FROM_VERTICAL_DEVICE_STATUS_SIGNAL_LOCKED_FROM_MGW
}STREAM_FROM_VERTICAL_DEVICE_STATUS;

#endif

typedef struct xc_nwfile_producer_
{
    XC_PRODUCER         prod;
    TUNED_SERVICE_INFO  current_service;
    NWF_PLAYBACK_TYPE   (*GetProducerSubtype)(void *pprod);
    STATUS              (*PMT_Processed)(void* pcc);
    void                (*Remove_Multicast_Entries)(void *pprod, UBYTE xconn_index);
    void                (*NwFileProducerTuneNewStream)(void *pprod, UBYTE xconn_index);
    TAG                 nwfile_play_tag; /* TAG is obtained from SHIM on OPEN call, same should be used for subsequent calls to SHIM */
    BOOLEAN             notify_pmt_complete;
    XC_NWFILE_STATE     nwfile_state;
    LONG               present_speed;          /* store the last speed numerator set in the playback */
    LONG               requested_speed;        /* store the requested speed numerator for the playback */
    NWF_PLAYBACK_TYPE   plbk_type;              /* tells the type of playback */
    ULONG               set_pos_request_tag;    /*this tag is used to map the request of set position with the callback received from shim*/
    ULONG               set_speed_request_tag;
    BOOLEAN             nw_pb_ca_status_request;
    NWF_SRC_DETAILS     nwf_src_details;        /* ULive01170731-OTT VOD development in CORE */
#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
    STREAM_FROM_VERTICAL_DEVICE_STATUS vertical_device_status;
#endif
}XC_NWFILE_PRODUCER;

/*!
 *  @brief decoder consumer structure.
 */
typedef struct decoder_consumer
{
  XC_CONSUMER         cons;
  MODULE              **modules;
#ifdef ENABLE_USBCAM_SUPPORT
  USHORT              elementary_pid_list[MAX_ELEMENTARY_PID_LIST_TO_CASM];
  ULONG               es_ca_not_authorised[MAX_ELEMENTARY_PID_LIST_ARRAY_SIZE];   /* bit field: 1 -> not authorised */
  UBYTE                video_presence;
#endif
} XC_DECODER_CONSUMER;

/*!
 *  @brief null consumer structure.
 */
typedef struct xc_null_consumer
{
  XC_CONSUMER         cons;
  TAG                 tag;
} XC_NULL_CONSUMER;

/*!
 *  @brief network consumer structure.
 */

#ifdef ENABLE_MEDIA_GATEWAY

typedef struct xc_network_consumer{
    XC_CONSUMER         cons;
    TAG                 tag;    /* Fixed position. See XC_NULL_CONSUMER */
    USHORT              elementary_pid_list[MAX_ELEMENTARY_PID_LIST_TO_CASM];
    ULONG               es_ca_not_authorised[MAX_ELEMENTARY_PID_LIST_ARRAY_SIZE];   /* bit field: 1 -> not authorised */
    UBYTE               video_recorded; /* PRB - TBD */
    TAG                 open_play_tag;
} XC_NETWORK_CONSUMER;

#endif

/*!
 *  @brief Partition Sub type from Partition table
 */
typedef enum tagPNPPartitionSubType
{
    PNP_PARTITION_SUB_TYPE_FAT16                = 0x06, /*!< FAT16  */
    PNP_PARTITION_SUB_TYPE_FAT32_0B             = 0x0b, /*!< FAT32 with CHS addressing */
    PNP_PARTITION_SUB_TYPE_FAT32_CB             = 0xcb, /*!< Secured FAT32 (corresponds with 0Bh) */
    PNP_PARTITION_SUB_TYPE_FAT32_CC             = 0xcc, /*!< Secured FAT32 (corresponds with 0Ch) */
    PNP_PARTITION_SUB_TYPE_FAT32_DB             = 0xdb, /*!< FAT32 system restore partition */
    PNP_PARTITION_SUB_TYPE_FAT32_0C             = 0x0c, /*!< FAT32 with LBA */
    PNP_PARTITION_SUB_TYPE_FAT32_1B             = 0x1b, /*!< Hidden FAT32 (corresponds with 0Bh) */
    PNP_PARTITION_SUB_TYPE_FAT32_1C             = 0x1c, /*!< Hidden FAT32 with LBA */
    PNP_PARTITION_SUB_TYPE_FAT32_7C             = 0x7c, /*!< APTI alternative FAT32 (LBA, SFN) (corresponds with 0Ch) */
    PNP_PARTITION_SUB_TYPE_FAT32_7D             = 0x7d, /*!< APTI alternative FAT32 (CHS, SFN) (corresponds with 0Bh)  */
    PNP_PARTITION_SUB_TYPE_FAT32_8B             = 0x8b, /*!< Legacy fault-tolerant FAT32  */
    PNP_PARTITION_SUB_TYPE_FAT32_8C             = 0x8c, /*!< Legacy fault-tolerant FAT32   */
    PNP_PARTITION_SUB_TYPE_FAT32_97             = 0x97, /*!< Hidden FAT32 (corresponds with 0Bh) */
    PNP_PARTITION_SUB_TYPE_FAT32_98             = 0x98, /*!< Hidden FAT32 (corresponds with 0Ch) */
    PNP_PARTITION_SUB_TYPE_LINUX                = 0x83, /*!< Linux  */
    PNP_PARTITION_SUB_TYPE_LINUX_PLAIN_TEXT     = 0x88  /*!< Linux Plain Text  */
}PNP_PARTITION_SUB_TYPE;

/*!
 *  @brief PnP Device partition Info
 */
typedef struct tag_pnp_device_partition_info
{
    UBYTE partiton_name[PARTITION_NAME_MAX_LENGTH];
    UBYTE device_mount_pathname[PARTITION_NAME_MAX_LENGTH];
#ifdef ENABLE_USB_PLAYBACK_WITH_WK_JAILING
    UBYTE wk_device_mount_pathname[PARTITION_NAME_MAX_LENGTH];
#endif
    PNP_PARTITION_SUB_TYPE partition_sub_type;
    PNP_PARTITION_TYPE partition_type;
    PNP_DEVICE_INFO_EX *PnPDevInfo;
    USHORT partition_length;
    USHORT partition_number;
    USHORT num_of_partitions;
    BOOLEAN slot_used;
} PNP_PARTITION_INFO;

/* ULive01469993 */
typedef STATUS (*NwFileProducerTuneNewStream)(XC_NWFILE_PRODUCER *pprod, UBYTE xconn_index);

typedef void (*Remove_Multicast_Entries)(XC_NWFILE_PRODUCER *pprod, UBYTE xconn_index);

/***************************************************************
 * FUNCTION PROTOTYPES
 ***************************************************************/


void XCInitResources(void);

PRODUCER_DEV_TYPE XCGetConnectionArray(const XLOCATOR *src_cfg, const XLOCATOR *dest_cfg,
    BOOLEAN (**connection_array)[XC_MAX_NUM_PRODUCERS][XC_MAX_NUM_DEMUXES][XC_MAX_NUM_CONSUMERS],
    DEVICE_NO *number_of_producers, DEVICE_NO *number_of_demuxes);

RES_AVAILABILITY XCGetProducerAvailability(const XLOCATOR *src_cfg, DEVICE_NO device, PRODUCER_DEV_TYPE dev_type);
RES_AVAILABILITY XCGetDemuxAvailability(DEVICE_NO device);

BOOLEAN IsLNBPresent(ULONG dev_sub_type, ULONG rf_indx);
STATUS ConvertApiTunerNoToCoreTunerNo(PRODUCER_DEV_TYPE prod_type, ULONG tuner_in, ULONG *tuner_out);
void ConvertDeviceTypeToSpecficConsType(CORE_DEVICE_CLASS *core_device_class, CONSUMER_DEV_TYPE *cons_dev_type);
void ConvertDeviceStateToResAvailability(CORE_DEVICE_STATE core_device_state, RES_AVAILABILITY *res_avail);
RES_AVAILABILITY XCGetConsumerAvailability(CORE_CONNECTION *pcc, DEVICE_NO *device_no, CONSUMER_DEV_TYPE *cons_dev_type);

ULONG XCGetDemuxCapability(DEVICE_NO device);
void XCResetDecoderMatrix(DEVICE_NO audio_dec_no, DEVICE_NO video_dec_no);


XC_PRODUCER* XCGetProdBySrcTypeAndProdNo(const XLOCATOR *src_cfg,
                                         PRODUCER_DEV_TYPE prod_hdi_type,
                                         DEVICE_NO device_no);
void XCGetProducer(const XLOCATOR *src_cfg, DEVICE_NO device, PRODUCER_DEV_TYPE dev_type, CORE_CONNECTION *pcc,
                   BOOLEAN *configured, CORE_CONNECTION **old_owner);
STATUS XCGetNwProducerSubTypeByXconn(XCONNECTION xconnection, NWF_PLAYBACK_TYPE *nw_prod_sub_type);
STATUS XCGetNwProducerSubType(CORE_CONNECTION *pcc, NWF_PLAYBACK_TYPE *nw_prod_sub_type);
STATUS XCGetIPProducerSubType(CORE_CONNECTION *pcc, NWF_PLAYBACK_TYPE *nw_prod_sub_type);


void XCGetDemux(DEVICE_NO device, CORE_CONNECTION *pcc);
void XCGetConsumer(const XLOCATOR *dest_cfg, DEVICE_NO device, CORE_CONNECTION *pcc,
BOOLEAN *configured, CORE_CONNECTION **old_owner);

void XCLoadXLocatorInProducer(XC_PRODUCER *pprod, const XLOCATOR *src_cfg, XCONNID conn_id);

void XCLoadXLocatorInCoreConn(CORE_CONNECTION *pcc, const XLOCATOR *src_cfg);

STATUS XCGetDeviceTypeFromXLocator (const XLOCATOR *src_cfg, PRODUCER_DEV_TYPE *device_type);

STATUS XCGetDeviceTypeFromXLocatorAndFE(const XLOCATOR *src_cfg, XFRONTEND_TYPE frontend_type, PRODUCER_DEV_TYPE *device_type);

STATUS XCSetAVComponentAPIState(BOOLEAN component_enabled);
MODULE* XCGetVideoModule(unsigned int video_decoder_id);

DEVICE_NO XCGetNumberOfSatFrontends(void);
DEVICE_NO XCGetNumberOfCableFrontends(void);
DEVICE_NO XCGetNumberOfDTTFrontends(void);
DEVICE_NO XCGetNumberOfPlayFiles(void);
DEVICE_NO XCGetNumberOfDecoders(void);
DEVICE_NO XCGetNumberOfRecordFiles(void);
DEVICE_NO XCGetNumberOfFrontendsSetByDriver(PRODUCER_DEV_TYPE  prod_type);
void XCGetNumberOfTuners(PRODUCER_DEV_TYPE  prod_type, UBYTE *num_active_tuners, UBYTE *total_num_tuners );
DEVICE_NO XCGetMaxNumberOfNullConsumerXConnections(void);
STATUS GetRfRange(ULONG front_end_type, ULONG device_no, ULONG *min_frequency, ULONG *max_frequency);
DEVICE_NO XCGetNumberOfConnectedSatFrontends(void);
DEVICE_NO XCGetNumberOfConnectedCableFrontends(void);
DEVICE_NO XCGetNumberOfConnectedDTTFrontends(void);

STATUS CoreGetPnPDeviceInfo(PNP_DEVICE_INFO_EX *pnp_dev_info, USHORT *num_of_device, PNP_BUS_TYPE bus_type, PNP_DEVICE_TYPE_EX device_type);
STATUS CoreGetPnPDeviceInfoByVendorAndProductId(ULONG vendor_id, ULONG product_id,
                                                PNP_DEVICE_INFO_EX *pnp_dev_info);

#ifdef ENABLE_USB_MEDIAPLAYBACK_SUPPORT
STATUS CorePnPNotifyDeviceConnectedIsPVR(UBYTE device_number);
#endif /* ENABLE_USB_MEDIAPLAYBACK_SUPPORT */

#if defined (ENABLE_USB_MEDIAPLAYBACK_SUPPORT) || defined (ENABLE_DEFER_DEVICE_NOTIFICATION_STATUS_TO_XTV)
STATUS CorePnPMountMediaPlaybackDevice(UBYTE device_number);
STATUS CorePnPCheckDevicePartitionType(UBYTE device_number, PNP_PARTITION_TYPE *partition_type);
STATUS CorePnPUnMountDevice(UBYTE device_number);
STATUS ActionSVMHandleMassStorageDeviceAttachNotification(void* payload);
#endif /* ENABLE_USB_MEDIAPLAYBACK_SUPPORT */

STATUS CoreGetPnPDeviceInfoByName(UBYTE *device_name, PNP_DEVICE_INFO_EX *pnp_dev_info);

STATUS GetNumOfDevices (DEVICE_NAME device_name, DEVICE_NO *p_num_devices);
STATUS GetDeviceCapability (DEVICE_NAME device_name, DEVICE_NO device_no, DEVICE_CAPABILITY *p_capability);
STATUS DisplayFrontPanelText (DEVICE_NO device_no, FP_TEXT_INFO *p_fptext);
STATUS ClearFrontPanelText (DEVICE_NO device_no);

/* GET - IP  CQ1134276 */
DEVICE_NO XCGetNumberOfNwfFrontends(void);
DEVICE_NO XCGetNumberOfIPFrontends(void);
void XCInitIPAndMemoryFrontends(void);
void XCInitializeDemuxGroup(void);


/*** CQ855711 ***/
STATUS XCSetCoreNumberofTuners(PRODUCER_DEV_TYPE prod_type, UBYTE num_of_tuners);
STATUS ActionUpdateNumerOfTuners(void *payload);


#ifdef COMMON_XCONNECTION_ENHANCEMENT
void XCGetNullConnArrayByProdType( PRODUCER_DEV_TYPE prod_type,
    BOOLEAN (**conn_array)[XC_MAX_NUM_PRODUCERS][XC_MAX_NUM_DEMUXES][XC_MAX_NUM_CONSUMERS] );
void XCGetConsumerData( const XLOCATOR *dest_cfg, DEVICE_NO *num_of_consumers, UBYTE *consumer_type );
#endif
#if defined(COMMON_XCONNECTION_ENHANCEMENT) || defined(ENABLE_USB_FRONTEND_SUPPORT)
DEVICE_NO XCGetNumberOfDemuxes(void);

#endif
void SetClearingPidRequiredFlagForDemux(DEVICE_NO device_no);
void ResetClearingPidRequiredFlagForDemux(DEVICE_NO device_no);
void XCGetProducerByProdNo(DEVICE_NO device, PRODUCER_DEV_TYPE dev_type, XC_PRODUCER **pprod);
BOOLEAN GetDemuxClearingPidRequiredFlag(DEVICE_NO device_no);

#ifdef CDI
STATUS GetTunerInfoByXconn(XCONNECTION xconn, FRONTEND_TYPE *fe_type, FRONTEND_SUB_TYPE *fe_sub_type);
#endif

STATUS RESGetProducerForGivenConsumer( CORE_DEVICE_STATE prod_dev_state,
                                       PRODUCER_DEV_TYPE prod_dev_type,
                                       CONSUMER_DEV_TYPE cons_dev_type,
                                       CONN_PATH *connection_path);
STATUS RESGetConsumer(  CORE_DEVICE_STATE cons_dev_state,
                        CONSUMER_DEV_TYPE cons_dev_type,
                        CONN_PATH *connection_path);
STATUS RESGetProducerDemux(  CORE_DEVICE_STATE prod_dev_state,
                            PRODUCER_DEV_TYPE prod_dev_type,
                            CONSUMER_DEV_TYPE cons_dev_type,
                            BOOLEAN   dai_live_service,
                            CONN_PATH *connection_path );
STATUS RESGetDemux(  CORE_DEVICE_STATE demux_dev_state,
                    PRODUCER_DEV_TYPE prod_dev_type,
                    CONSUMER_DEV_TYPE cons_dev_type,
                    CONN_PATH *connection_path );
STATUS RESGetProducerClass(CORE_DEVICE_TYPE prod_type, ULONG sub_dev_type, PRODUCER_CLASS **prod_class);
STATUS RESGetConsumerClass(CORE_DEVICE_TYPE cons_type, CONSUMER_CLASS **cons_class);
STATUS RESGetDemuxClass(DEMUX_CLASS **demux_class);
STATUS RESGetSatProdForDld(ULONG *rf_indx);
STATUS RESGetNthDevNoByDevSubType(ULONG front_end_type, ULONG instance, DEVICE_NO *dev_no);
STATUS RESGetProducerDeviceState(DEVICE_NO device_no, PRODUCER_DEV_TYPE device_type , PROD_DEVICE_STATE *prod_dev_state );
STATUS RESGetDeviceTypeAndSubType(PRODUCER_DEV_TYPE device_type , CORE_DEVICE_TYPE *core_dev_type, ULONG *sub_dev_type );
BOOLEAN RESCheckNullConsToBeDestroyedForProd( PRODUCER_DEV_TYPE prod_dev_type,
                                            CONSUMER_DEV_TYPE cons_dev_type,
                                            BOOLEAN null_present,
                                            UBYTE null_frontend_number
                                            );
BOOLEAN RESCheckNullConsToBeDestroyedForDemux( PRODUCER_DEV_TYPE prod_dev_type,
                                            CONSUMER_DEV_TYPE cons_dev_type,
                                            DEVICE_NO null_demux_no,
                                            DEVICE_NO frontend_device_number
                                             );
BOOLEAN RESIsTunerFreeForNULL(PRODUCER_DEV_TYPE prod_dev_type);

void RESGetDemuxList(XC_DEMUX **pdemux, DEVICE_NO *p_num_demuxes);

/* Resoure Manager extensions */
extern STATUS XCAttachDecoderOutputConsumerDevice(CONTEXT_ID context_id, CORE_CONNECTION *pcc, DEVICE_NO decoder_no);
extern XC_DECODER_CONSUMER *XCGetDecoderConsumer(CORE_CONNECTION *pcc);
extern XC_CONSUMER *XCGetContextConsumer(CONTEXT_ID context_id, DEVICE_NO device_no, CORE_CONNECTION *pcc);

#ifdef ENABLE_USB_FRONTEND_SUPPORT
void UpdateDemuxLink(void);
void UpdateRFArray(SVM_PL_EXTERNAL_FRONTEND_UPDATE *info, ULONG sub_dev_type);
#endif

#ifdef ENABLE_SYNC_AND_GO
void XCGetDummyConsumer(CORE_CONNECTION *pcc);
#endif /* ENABLE_SYNC_AND_GO  */

STATUS ConvertCoreFrontEndTypeToApiType(FRONTEND_TYPE *frontend_type, PRODUCER_DEV_TYPE prod_type);

XFRONTEND_TYPE GetXTVTunerTypeFromAPIType(FRONTEND_TYPE api_tuner_type);

void ClearPnPDevices(void);

STATUS XCGetAudioDecoder(CONTEXT_ID context_id, DECODER_CONTEXT *dec_context);

#ifdef WIFI_DEFER_RESET
void WifiResetConfiguration(USHORT device_no);
#endif

STATUS XCAssignAudioDecoder(XCONNECTION xcon, CONTEXT *context_data);
STATUS XCRemoveAudioDecoder(XCONNECTION xcon, CONTEXT *context_data);

#ifdef ENABLE_USBCAM_SUPPORT
BOOLEAN CheckUsbCamPresence (void);
STATUS ActionHandleUsbCamDetection(void * payload);
HDI_STATUS ReleaseAllocatedDemuxDeviceNum(XCONNECTION xconnection, DEVICE_NO dev_no);
#endif/*ENABLE_USBCAM_SUPPORT*/

#endif
