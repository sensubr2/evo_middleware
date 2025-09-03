/*****************************************************************************
*  Copyright (c) 2008  : NDS Ltd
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
*  File Name           :  shim_demux_priv.h
*  Author              :  Babu Shanmugam
*  Originated          :  25/08/2008
*
*  Description         :  Demux code
*
*******************************************************************************/
/*
CQ=>ULive00680153 - Teletext Stop Start Handling not proper v1.31
CQ=>ULive00652912 - Sometimes Review buffer doesnot split at all , when we pause the Live channel.v1.38
CQ=>ULive00758846 - Audio/ video Loss during continuous fast channel zaps  - v1.44
CQ=>ULive00767817 - Oslo - DVB subtitle are not displayed on selecting it from Language banner if service has DVB and EBU subtitles - v1.53
CQ=>ULive00776707 - CLONE of 776397: During 2 SR if the STB is rebooted, the AV is not available after resolving the live tuner conflict - 1.55
CQ=>ULive00758287 - Removal of warnings from SHIM2.0 - v1.66
CQ=>ULive00795607 - PVR/DVRLite changes on shim 2.0 for ST v1.72
CQ=>ULive00863867 - Compatibility of SHIM code for both Little and big endian v1.75
CQ=>ULive00863867 - Compatibility of SHIM code for both Little and big endian - v1.76
CQ=>ULive00865827-Compiltion warnings seen on DBS platforms v1.78
CQ=>ULive00882638=>Box crashes on continuous channel zap. v1.87
CQ=>ULive00882888-SHIM needs to gracefully handle the zero length sections (clone of 797159) v1.87
CQ=>ULive00998462 - SHIM changes for NSK2.0 support - v2.38
CQ=>ULive01124296 - SHIM2.0 changes to support IP with and without IP FE device - v2.53
CQ=>ULive01274174 - Extending the Section request API so that the section filters could be configured better (HDIRequestSectionAcquisitionXtEx) v2.80.1
CQ=>ULive01268528 - Changes required in SHIM2.0 for supporting Demux Sharing capability - v2.99_CI_227
CQ=>ULive01137969 - USB tuner support handling v3.06_CI_234
CQ=>ULive01715865-[PIP] - Audio loss is seen on catch upto live when PIP is in progress CI_344
CQ=>ULive01738240-Video Decoder Start failure on bootup CI_366
CQ=>ULive01491540 - issue 19 changes on demux PES injection for nonTS phase-2 CI_377
CQ=>ULive02231759 - Storing the number of section filters available in the demux group which can be used later while allocation - CI _ 497
CQ=>ULive02224691 - CDI Issue21 changes for Demux and Surface  CI_506,CI_518
*/

#ifndef __SHIM_DMX_PRIV_H
#define __SHIM_DMX_PRIV_H

#include "swconfig.h"
#include "xtvtypes.h"
#include "shim_dmx_common.h"
#include "hdidemux.h"
#include "common.h"
#include "demuxremux.h"
#include "demuxcontrol.h"
#include "hdisectn.h"
#include "hdishim_demux.h"

#define ECM_PID				(0xAA)
#define INVALID_VDEMUX_ID	(0xFFFF) /* Refers invalid virtual demux id */
#define SHIM_INVALID_REMUX_ID	(0xFFFF) /* Refers invalid Remux id */
#define  SHIM_CHUNKINPUT_MASK   (DMC_MEMORY_FRONTEND_0 | DMC_MEMORY_FRONTEND_1 | DMC_MEMORY_FRONTEND_2 | DMC_MEMORY_FRONTEND_3 )
#define SHIM_MAX_NUM_CHUNK_INPUTS   4 /*Max num of chunkinputs supported*/
#define SHIM_INVALID_SECTION_BANK_ID (0xFF)   /* Refers to invalid Section Bank id */

#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
/* we are configuring audio, video, teletext, subtitle, EMM and ECM pids in remux device */
#define SHIM_MAX_PID_CONFIG_IN_REMUX (10u) /* Max no of pids can be configured in remux device */
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP */

typedef enum _shim_dmx_filter_consumer_type{
   SHIM_DMX_FILTER_CONSUMER_NONE          = 0x00,
   SHIM_DMX_FILTER_CONSUMER_AUDIO_DECODER = 0x01,
   SHIM_DMX_FILTER_CONSUMER_VIDEO_DECODER = 0x02,
   SHIM_DMX_FILTER_CONSUMER_CLOCK         = 0x04,
   SHIM_DMX_FILTER_CONSUMER_MW_CORE       = 0x08,
   SHIM_DMX_FILTER_CONSUMER_MW_SHIM       = 0x10,
   SHIM_DMX_FILTER_CONSUMER_MW_CDI_CLIENT = 0x20 /* Client component is CDI aware so it gets esfilter
                                                    FD from SHIM and reads data from CDI directly.
                                                    SHIM will not poll/read esfilters with this consumer */
}SHIM_DMX_FILTER_CONSUMER_TYPE;

typedef enum _shim_filter_type {
    SHIM_DMX_FILTER_TYPE_NONE = 0,
    SHIM_DMX_FILTER_TYPE_ES_FILTER=1,
    SHIM_DMX_FILTER_TYPE_SECTION_FILTER=2,
    SHIM_DMX_FILTER_TYPE_CLOCK_FILTER=4,
    SHIM_DMX_FILTER_TYPE_ICAM_FILTER=8
}SHIM_DMX_FILTER_TYPE;

typedef enum _shim_filter_state{
    SHIM_DMX_FILTER_CLOSED=0,
    SHIM_DMX_FILTER_OPENED,
    SHIM_DMX_FILTER_BUFFER_ALLOCATED,
    SHIM_DMX_FILTER_CONFIGURED,
    SHIM_DMX_FILTER_ATTACHED,
    SHIM_DMX_FILTER_STOPPED,
    SHIM_DMX_FILTER_RUNNING,
}SHIM_DMX_FILTER_STATE;

    /* BEGIN_IRIS_DATA_SEC_NEGATIVE_FILTER */
    /* PURPOSE: To support splice negative filter  */
#if defined (SHIM_CONFIG_SOFTWARE_FILTER_SUPPORT) || defined(IRIS_DATA_SEC_NEGATIVE_FILTER)
/** @brief Filtering modes to be applied */
typedef enum _section_filter_mode
{
    SECTION_FILTER_MODE_HARDWARE = 0,   /*!< @brief Negative filtering in hardware filtered bytes only */
    SECTION_FILTER_MODE_SOFTWARE ,      /*!< @brief Negative filtering in non-hardware filtered bytes only */
    SECTION_FILTER_MODE_FULL_SOFTWARE,  /*!< @brief Negative filtering in hardware and non-hardware filtered bytes */
    SECTION_FILTER_MODE_NONE
 } SECTION_FILTER_MODE;
#endif /*SHIM_CONFIG_SOFTWARE_FILTER_SUPPORT || IRIS_DATA_SEC_NEGATIVE_FILTER */
    /* END_IRIS_DATA_SEC_NEGATIVE_FILTER */

/*This enum is for tracking the running status of the consumer interested in the particular es filter */
typedef enum _shim_dmx_filter_consumer_run_status{
	SHIM_DMX_ESFILTER_CONSUMER_NOT_RUNNING  = 0x00, /* If no consumer on this esfilter is running  */
	SHIM_DMX_ESFILTER_CONSUMER_SHIM_RUNNING = 0x01, /* If the consumer running is SHIM enable this value */
	SHIM_DMX_ESFILTER_CONSUMER_CORE_RUNNING = 0x02, /* If the consumer running is CORE enable this value */
	SHIM_DMX_ESFILTER_CONSUMER_MW_RUNNING   = 0x04  /* If the consumer running is MW_CDI_CLIENT, enable this value */
}SHIM_DMX_ESFILTER_CONSUMER_RUN_STATUS;


typedef struct _shim_dmx_filter_pes {
    uint32_t buffer_size;       /* The buffersize set in SET_BUFFER_SIZE ioctl*/
    UBYTE    pes_filter_id;     /* pes_filter_id as given by HDIAllocatePESFilterXt*/
    USHORT   filter_qualifier;  /* The qualifier_id as given by HDIConfigurePESFilterXt*/
    int      demux_no;
    int32_t  remaining_length;
    uint32_t packet_length;
    UBYTE    *buffer_start;
    UBYTE    buf[6];
    int      time;
    PACKET_TRANSFER_PARAMS bufferParams;
    PACKET_TRANSFER_PARAMS temp_bufferParams;
    XCONNECTION xconnection;
}SHIM_DMX_ESFILTER_MW_INFO;

typedef struct _shim_dmx_esfilter {
    int                             fd;               /* the file descriptor of the filter*/
    SHIM_DMX_FILTER_STATE           state;            /* STATE of the device*/
    SHIM_DMX_FILTER_CONSUMER_TYPE	consumer_type;
#ifdef DEMUX_PES_INJECTION_SUPPORT
    uint8_t                 esFilter_id;
    uint8_t                 tschannel_id;   /* The tschannel_id to which this filter is attached*/
#endif
    int                                 filterMode;       /* As per CDI DemuxElementaryfilter */
    int                                     streamType;        /* As per CDI DemuxElementaryfilter */
    SHIM_DMX_ESFILTER_MW_INFO       *mw_info;        /* PES filter's config*/
    SHIM_DMX_ESFILTER_CONSUMER_RUN_STATUS 	Cons_RunStatus;/* For checking the running status of the PES filter */

    /* When DEMUX is shared between multiple xconnections, this tracks the xconnection
     * which has configured and therefore owns this instance of esfilter.
     * Note that esfilter is currently not shared so only one xconnection owns it. */
    XCONNECTION owning_xcon;
}SHIM_DMX_ESFILTER;

typedef struct _shim_section_filter {
    int                     fd;                 /* The file descriptor of the filter*/
    TAG                     request_tag;        /* The request TAG given by HDIRequestSectionAcquisitionXt*/
    USHORT                  event_qualifier;    /* The event qual given by HDIRequestSectionAcquisitionXt*/
    int                     sub_table_id_mask;  /* This mask is a part of the struct SUB_TABLE_PARAMS*/
    int                     acquisition_mask;   /* This mask is a part of the struct ACQUISITION_PARAMS*/
    USHORT                  version;            /* Obtained from ACQUISITION_PARAMS*/
    SHIM_DMX_FILTER_STATE   state;              /* State of this filter*/
    uint8_t                 section_filter_id; /* indicates section filter index */
    size_t                  buffer_size;        /* Buffer size for this section filter*/
    UBYTE                   table_id;
    int                     xconnection;
    bool                    isversion_applicable;  /* whether version is available for this table id */
    int                     section_offset;           /* Number of bytes that are left unparsed in section buffer */
    uint8_t                 section_buffer[SHIM_MINIMUM_SECTION_LENGTH]; /*  buffer to hold the section header. */
    OS_EVENT                *sem;  /* Semaphore for protecting the section filters */
    uint8_t                 bank_id; /* For storing the number of the bank chosen*/
    uint32_t                control_word; /* Shall have the bitmasks of type DEMUX_SECT_FILTER_CW_* */

    /* BEGIN_IRIS_DATA_SEC_NEGATIVE_FILTER */
    /* PURPOSE: To support splice negative filter  */
#if defined (SHIM_DBG_SECT_FILTER_PARAMS) || defined (SHIM_CONFIG_SOFTWARE_FILTER_SUPPORT) || defined (IRIS_DATA_SEC_NEGATIVE_FILTER)
    UBYTE                   value[DEMUX_SECT_FILTER_CONFIG_LENGTH];     /*  To store array of bytes that the section shall match when qualified with the mask.  */
    UBYTE                   mode [DEMUX_SECT_FILTER_CONFIG_LENGTH];     /*  To store the mode set to the section filter  */
    UBYTE                   mask [DEMUX_SECT_FILTER_CONFIG_LENGTH];     /*  To store the mode for negative filtering on or off   */
    SECTION_FILTER_MODE     filter_mode;
#endif  /* #ifdef SHIM_DBG_SECT_FILTER_PARAMS */
    /* END_IRIS_DATA_SEC_NEGATIVE_FILTER */

}SHIM_DMX_SECTION_FILTER;

typedef struct _shim_section_filter_poll_info {
    struct pollfd           *fds;   /* 0th index represents fifo fd, fds for sf starts from 1st index */
    USHORT                  *req_ids;  /* req_ids for sf starts from 0th index */
    SHIM_DMX_SECTION_FILTER **list; /* list for sf starts from 0th index */
    int                     list_size; /* no of filters to be polled */
    int                     max_list_size; /* max no of filters can be polled */
}SHIM_DMX_SECTION_FILTER_POLL_INFO;

typedef struct _shim_sect_filter_list {
    SHIM_DMX_SECTION_FILTER *sect_filter;
    uint8_t                 list_id; /* A number to identify this structure in the list*/
    struct _shim_sect_filter_list *next, *prev;
}SHIM_DMX_SECTION_FILTER_LIST;

typedef struct _shim_section_filter_bank {

    int num_shim_section_filters; /* Number of section filters used for SHIM usage*/
    int num_verifier_section_filters; /* Number of section filters given to verifier */
    int num_section_filters_inuse; /* Number of section filters currently in use */
    int num_verifier_section_filters_inuse;

} SHIM_DMX_SECTION_FILTER_BANK;

typedef struct _shim_clock_filter {
    int                     fd;     /* The file descriptor of the clock filter*/
    uint8_t                 filter_id;
	int					*pClockSyncConnectionIds;
	uint8_t 			  numClockSyncConnections;
    uint8_t                 clock_sync_id;
    SHIM_DMX_FILTER_STATE   state;  /* The device state of the clock filter*/
    int                     pid;     /*arun: why pid required here..? its there in tpid */
}SHIM_DMX_CLOCK_FILTER;

typedef union {
    SHIM_DMX_ESFILTER               es_filter;
    SHIM_DMX_SECTION_FILTER         sect_filter;
    SHIM_DMX_CLOCK_FILTER           clock_filter;
}UN_FILTER;

typedef struct _shim_tpid_filter {
    uint8_t                 _tpid_id;       /* The tpid phys id*/
    int                     fd;             /* file descriptor of the tpid filter*/
    uint32_t                _pid;           /* PID value*/
    SHIM_DMX_FILTER_STATE   state;          /* state of the filter*/
    uint8_t                 tschannel_id;   /* The tschannel_id to which this filter is attached*/
    SHIM_DMX_FILTER_TYPE    filter_type;    /* Filter type*/
    SHIM_DMX_ESFILTER               *es_filter;
    SHIM_DMX_CLOCK_FILTER           *clock_filter;
    SHIM_DMX_SECTION_FILTER_LIST    *sect_filter;
	bool b_is_used; /*To check if the tpid is currently used */
}SHIM_DMX_TPID_FILTER;

typedef struct _shim_tpid_filter_list {
    uint8_t  _tpid_id;
    int _pid;
    SHIM_DMX_FILTER_STATE state;
    struct _shim_tpid_filter_list *next, *prev;
}SHIM_DMX_TPID_FILTER_LIST;


#ifdef DEMUX_PES_INJECTION_SUPPORT
typedef struct _shim_es_filter_list {
    uint8_t  esFilterId;
    USHORT streamId;
    struct _shim_es_filter_list *next, *prev;
}SHIM_DMX_ES_FILTER_LIST;
#endif /* DEMUX_PES_INJECTION_SUPPORT */


#ifdef PVR_SUPPORTED


typedef struct _shim_rmx_tpid_data
{
    uint32_t tpid; /* To store the Pid value for record or corrupt */
    bool corrupt; /* Flag to indicate whether to corrupt or not */
    bool record; /* Flag to indicate whether to record or not */

} SHIM_RMX_TPID_DATA;


typedef struct _shim_rmx_corrupt_params
{
    int value; /* To store the corruption value */
    int startbyte; /* To store the start byte from where the corruption has to happen */
	int num_pids; /* To store the number of pids to corrupt */
    SHIM_RMX_TPID_DATA *tpid_data; /* Data structure having the pid value, corrupt and record flags */
} SHIM_RMX_CORRUPT_PARAMS;


typedef struct _shim_rmx {
    int                                        fd;
    ESDESC                                pid_list[MAX_RECORD_ITEMS];
    int                                        numTpids; /* contains numbe of set TPIDs */
    int                                        user;
    SHIM_DMX_FILTER_STATE   state;
    DemuxRemuxCaps               remuxCaps;
    ConnectionName                  SourceDev;
    uint8_t                                 tpidfilterIds[MAX_RECORD_ITEMS];
    uint8_t                                 phy_remux_id;
    unsigned char                       pidConfigure;
#ifdef REMUX_CORRUPTION_SUPPORTED
    DemuxRemuxCorruptionCaps            remux_corruption_caps;    /* Demux Remux Corruption caps datastructure (CDI) */
#endif
    SHIM_RMX_CORRUPT_PARAMS      remux_corruption_params; /* SHIM Remux corruption params having corruption value, startbyte, num of pids and tpid data */
} SHIM_DMX_REMUX;

typedef struct _shim_rmx_list {
    int phy_remux_id;
    struct _shim_rmx_list *next, *prev;
}SHIM_DMX_REMUX_DEVICE_LIST;

typedef struct _shim_dmx_output_device
{
    int fd;
    int output_device_phys_id;
} SHIM_DMX_OUPUT_DEVICE;

typedef struct _shim_rasp_device
{
    int fd;
    int rasp_phys_id;
} SHIM_RASP_DEVICE;

#endif


typedef struct
{
    BOOLEAN Isused;  /*  Flag to indicate if the chunk input device is in use */
    int chunk_input_hardware_id;
}SHIM_CHUNK_INPUT_DEVICE;
typedef struct
{
    int userCount;
}SHIM_ICAM_GROUP_DEVICE;


typedef struct _shim_tschannel {
    SHIM_DMX_TPID_FILTER_LIST   *tpid_list_es_clock;    /* list of tpids attached to this tschannel and es filters and clock*/
    SHIM_DMX_TPID_FILTER_LIST   *tpid_list_sect;        /* list of tpids attached to this tschannel and section filters*/

#ifdef DEMUX_PES_INJECTION_SUPPORT
    SHIM_DMX_ES_FILTER_LIST	   *es_list;
#endif /* DEMUX_PES_INJECTION_SUPPORT */

    int                         fd;                     /* File descriptor of the tschannel*/
    int                         num_shares;             /* To store the number of shared tschannels */
    uint8_t                     tschannel_phys_id;      /* physical id of the tschannel*/
    uint32_t                    transportStreamModes;   /* ts modes supported*/
    uint8_t                     numSourceConnections;   /* num source connections possible*/
    ConnectionName              source_conn_names;      /* source device name to which it can be connected*/
    PRODUCER_DEV_TYPE           prod_type;              /* the source type given by HDIDemuxRouteXt*/
    DEVICE_NO                   prod_device;            /* device no of source*/
    CONSUMER_DEV_TYPE           cons_type;              /* dest type given by HDIDemuxRouteXt*/
    DEVICE_NO                   cons_device;            /* dest device number*/
    bool                        isRouted;               /* Is the ts channel routed? TRUE: route*/
    uint32_t                    ts_mode;                /* TS mode to which its configured */
    OS_EVENT                    *es_sem;
    OS_EVENT                    *sect_sem;
    ULONG                       hdi_caps_mask;
    XCONNECTION                 xconn;                  /* Xconnection id to which this filter is binded*/
    int                             chunk_input_hw_id; /* To hold the chunk input hardware id */
    int                         icam_device_group_id;
#ifdef PVR_SUPPORTED
    int                         remux_no;
    SHIM_DMX_REMUX_DEVICE_LIST  remux_list;             /* list of remux that can be attached to this TSchannel*/
#endif
} SHIM_DMX_TSCHANNEL;

typedef struct _shim_dmx_group_info {
    DemuxControlCapsV3          caps;              /* capabilities of the control device of the group*/
    SHIM_DMX_TSCHANNEL          *ts_channel;       /* list of TS channels*/
    uint8_t                    demux_phys_id;     /* physical id of this demux group*/
    SHIM_DMX_TPID_FILTER        *tpid_data;
    SHIM_DMX_SECTION_FILTER   *sect_filter_data;  /* section filter data which holds array of section filters */
#ifdef PVR_SUPPORTED
    unsigned int                nb_remux_dev;     /* The number of remux devices per demux group */
    SHIM_DMX_REMUX              *remux_data;
    SHIM_RASP_DEVICE            *rasp_device;
    SHIM_DMX_OUPUT_DEVICE       *output_device;
#endif
    SHIM_CHUNK_INPUT_DEVICE      chunk_input_device[SHIM_MAX_NUM_CHUNK_INPUTS]; /* Holds list of chunk input device */
    uint8_t                                         nb_chunk_inputs; /* To hold the number of chunk inputs */
    SHIM_DMX_CLOCK_FILTER       *clock_filter_data;

#ifdef DEMUX_PES_INJECTION_SUPPORT
    SHIM_DMX_ESFILTER       *es_filter_data;
    bool    is_PES_mode_supported;                /* Flag to store the ES filter devices support PES mode or not */
#endif /* DEMUX_PES_INJECTION_SUPPORT */

    OS_EVENT                    *ts_sem;
    OS_EVENT                    *tpid_sem;
    SHIM_ICAM_GROUP_DEVICE      *icam_data;
    SHIM_DMX_SECTION_FILTER_BANK *section_filter_bank; /* list of section filter banks */
    int verifier_bank_id;                        /* Verifier Section filter bank ID i.e bank id which SHIM will be giving to verifier */
    int total_section_filters;  /* To store the total number of section filters */
    int total_section_filters_verifier;  /* To store the total number of section filters to be used by verifier */
    bool    is_section_bank_supported;                /* Flag to store the section filter bank support is present or not */
    uint8_t total_sectionfilter_banks;               /* Total number of section filter banks supported */
    ULONG       MaxelemenfilterBuffPoolsize;/*Max Size of the elementary filter buffer can be used by calling set_buffer*/
    ULONG       AllocatedelemenfilterBuffPoolsize;/*Max Size of the elementary filter buffer can be used by calling set_buffer*/
    ULONG       MaxsectfilterBuffPoolsize;/*Max Size of the elementary filter buffer can be used by calling set_buffer*/
    ULONG       AllocatedsectfilterBuffPoolsize;/*Max Size of the elementary filter buffer can be used by calling set_buffer*/


}SHIM_DMX_GROUP;

#ifdef FEATURE_SWESP
typedef void (*SHIM_NOTIFY_ES_FILTER_UPDATE_CB)(void   *p_user_data,
                                                int    es_filter);
typedef struct {
    void                            *p_data;
    XCONNECTION                     xconnection;
    SHIM_NOTIFY_ES_FILTER_UPDATE_CB es_filter_cb;
} SHIM_UPDATE_ES_FILTER;
#endif /* FEATURE_SWESP */

#ifdef SHIM_ENABLE_DAI_SDK_SWTSP

typedef struct {
    uint32_t chunk_ip_max_queue_size;
    uint32_t chunk_ip_required_alignment;
    uint32_t chunk_ip_max_buffer_size;
} CHUNK_CONFIG_INFO;

typedef struct _SHIM_DAI_SDK_CONFIGURED_PID_INFO{
    int pid;
    HDISHIM_RECORD_TS_CHANNEL_PID_TYPE pid_type;
}SHIM_DAI_SDK_CONFIGURED_PID_INFO;

typedef struct _SHIM_DAI_SDK_SWTSP_PARAM
{
    CHUNK_CONFIG_INFO chunk_config_info;
    int      tuner_dmxout_fd;
    int      tuner_dmx_remux_fd;
    int      decoder_dmx_chunkinput_fd;
    SHIM_DAI_SDK_CONFIGURED_PID_INFO configured_pid_info[HDISHIM_RECORD_TS_CHANNEL_PID_TYPE_LAST]; /* configured pids list in remux device */
    int      remux_config_pid_count;            /* remux configured pids count */
    int      configured_emm_pid;                /* emm pid which is configured in remux device */
}SHIM_DAI_SDK_SWTSP_PARAM;
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP */


extern SHIM_DMX_GROUP  shim_vdmx[MAX_NUM_DEMUX_GROUPS];

/* Function prototypes */

SHIM_DMX_STATUS dmx_tpid_filter_events(int                     dmx_group_no,
                                       uint8_t                 tschannel_no,
                                       SHIM_DMX_FILTER_TYPE    filter_type,
                                       int                     tag,
                                       int                     *events,
                                       bool                    subscribe_get /*1 - subscribe, 0 - get*/);

SHIM_DMX_STATUS dmx_tpid_get_open_es_params(int                 dmx_group_no,
                                        uint8_t                 tschannel_no,
                                        SHIM_DMX_ESFILTER       **param, /*An array*/
                                        int                     *no_filters);
SHIM_DMX_STATUS dmx_tpid_get_section_params(int                 dmx_group_no,
                                        uint8_t                 tschannel_no,
                                        SHIM_DMX_SECTION_FILTER **param, /*An array*/
                                         int                     *no_filters);

SHIM_DMX_STATUS dmx_tschannel_open_attach(int           dmx_group_no,
                                          int           tschannel_no,
                                          XCONNECTION   xconn,
                                          uint32_t    tsMode, /* TS or PES */
                                          DeviceName    *source);


SHIM_DMX_STATUS dmx_tschannel_close(  int virtual_dmx_no,XCONNECTION xconn);
HDI_STATUS dmx_tschannel_add_tpid_to_list(SHIM_DMX_TSCHANNEL *tschannel, SHIM_DMX_FILTER_TYPE filter_type, uint8_t tpid_id, int tpid_pid, SHIM_DMX_FILTER_STATE tpid_state);
HDI_STATUS dmx_tschannel_get_instance(int dmx_group_no, int tschannel_no, SHIM_DMX_TSCHANNEL  **tschannel);
HDI_STATUS dmx_tschannel_get_xconn(SHIM_DMX_TSCHANNEL *tschannel, int *xconn);
HDI_STATUS dmx_tschannel_get_ts_mode(SHIM_DMX_TSCHANNEL *tschannel, int *ts_mode);
HDI_STATUS dmx_tschannel_get_sem(SHIM_DMX_TSCHANNEL *tschannel, SHIM_DMX_FILTER_TYPE filter_type, OS_EVENT **filter_sem);
HDI_STATUS dmx_tschannel_remove_tpid(SHIM_DMX_TSCHANNEL *tschannel, uint8_t tpid_id, int filter_type);
HDI_STATUS dmx_tschannel_get_tpid_of_consumer_filter(SHIM_DMX_TSCHANNEL *tschannel, SHIM_DMX_FILTER_CONSUMER_TYPE filter_cons_type, int pes_data_filter_id, SHIM_DMX_TPID_FILTER **tpidfilter);
HDI_STATUS dmx_tschannel_set_cons_type_cons_no(SHIM_DMX_TSCHANNEL *tschannel, CONSUMER_DEV_TYPE cons_type, int cons_dev_no);
HDI_STATUS dmx_tschannel_get_cons_type_cons_no(SHIM_DMX_TSCHANNEL *tschannel, CONSUMER_DEV_TYPE *cons_type, int *cons_dev_no);
HDI_STATUS dmx_tschannel_set_prod_type_prod_no(SHIM_DMX_TSCHANNEL *tschannel, PRODUCER_DEV_TYPE prod_type, int prod_dev_no);
HDI_STATUS dmx_tschannel_get_prod_type_prod_no(SHIM_DMX_TSCHANNEL *tschannel, PRODUCER_DEV_TYPE *prod_type, int *prod_dev_no);
HDI_STATUS dmx_tschannel_find_tpid(SHIM_DMX_TSCHANNEL *tschannel, SHIM_DMX_FILTER_TYPE filter_type, int pid, SHIM_DMX_TPID_FILTER **tpidfilter);
HDI_STATUS dmx_tschannel_set_icam_group_id(SHIM_DMX_TSCHANNEL *tschannel, int icam_group_id);
HDI_STATUS dmx_tschannel_check_capability(SHIM_DMX_TSCHANNEL *tschannel, unsigned int capability);
HDI_STATUS dmx_tschannel_check_filters_availability(SHIM_DMX_TSCHANNEL *tschannel, SHIM_DMX_FILTER_TYPE filter_type, int *status);
HDI_STATUS dmx_tschannel_find_consumer_type(SHIM_DMX_TSCHANNEL *tschannel, SHIM_DMX_FILTER_CONSUMER_TYPE filter_cons_type, SHIM_DMX_TPID_FILTER **tpidfilter,int *found);

#ifdef FEATURE_DAI_SDK
HDI_STATUS dmx_tschannel_find_tpid_by_esfilter_fd(SHIM_DMX_GROUP* p_demux_group,
                                                  SHIM_DMX_TSCHANNEL* p_tschannel,
                                                  int esfilter_posix_fd,
                                                  SHIM_DMX_TPID_FILTER** pp_tpidfilter);
#endif

HDI_STATUS dmx_section_filter_open_buffAlloc(int dmx_group_no, SHIM_DMX_SECTION_FILTER **sect_filter, uint8_t section_bank_id);
HDI_STATUS dmx_section_filter_attach_tpid(SHIM_DMX_SECTION_FILTER *filter, uint8_t  tpid_id);
HDI_STATUS dmx_section_filter_setfilter_start(SHIM_DMX_SECTION_FILTER *filter, SUB_TABLE_PARAMS *sub_table_filter_params_p, ACQUISITION_PARAMS *acquisition_filter_params_p, USHORT event_qualifier, TAG request_tag);
HDI_STATUS dmx_section_filter_setfilter_start_ex(SHIM_DMX_SECTION_FILTER *filter,
                                                SECTION_FILTER_PARAMS *filter_params_p,
                                                USHORT event_qualifier,
                                                TAG request_tag);
HDI_STATUS dmx_section_filter_set_xconnection(SHIM_DMX_SECTION_FILTER *filter, int xconnection);
HDI_STATUS dmx_section_filter_close(SHIM_DMX_SECTION_FILTER *filter);


HDI_STATUS dmx_clock_filter_open_attach_clock(int clockSyncIndex, int   dmx_group_no, SHIM_DMX_CLOCK_FILTER   **clockfilter);
HDI_STATUS dmx_clock_filter_start(SHIM_DMX_CLOCK_FILTER *clockfilter);
HDI_STATUS dmx_clock_filter_stop(SHIM_DMX_CLOCK_FILTER *clockfilter);
HDI_STATUS dmx_clock_filter_attach_tpid(SHIM_DMX_CLOCK_FILTER *filter, uint8_t tpid_id);
HDI_STATUS dmx_clock_filter_close(SHIM_DMX_CLOCK_FILTER *filter);
HDI_STATUS dmx_clock_filter_get_filter_id(SHIM_DMX_CLOCK_FILTER *filter, int *filter_id);

HDI_STATUS dmx_es_filter_open(int dmx_group_no, SHIM_DMX_ESFILTER **es_filter, SHIM_DMX_FILTER_CONSUMER_TYPE cons_type);
HDI_STATUS dmx_es_filter_set_bufSize(SHIM_DMX_ESFILTER *es_filter, size_t bufsize);
HDI_STATUS dmx_es_filter_set_filter(SHIM_DMX_ESFILTER *es_filter, int stream_type, int filter_mode, char *cons_dev_path);
HDI_STATUS dmx_es_filter_start_stop_filter(SHIM_DMX_ESFILTER *es_filter, int mode);
HDI_STATUS  dmx_es_filter_set_filterId_filterQualifier_vdemuxNo(SHIM_DMX_ESFILTER *es_filter, int pes_data_filter_id, int filter_qualifier, int vdemux_no);
HDI_STATUS dmx_es_filter_attach_tpid(SHIM_DMX_ESFILTER *filter, uint8_t  tpid_id);

#ifdef DEMUX_PES_INJECTION_SUPPORT
HDI_STATUS dmx_tschannel_add_esFilter(SHIM_DMX_TSCHANNEL *tschannel, uint8_t esFilterId, USHORT streamId);
HDI_STATUS dmx_tschannel_remove_esFilter(SHIM_DMX_TSCHANNEL *tschannel, uint8_t esFilterId);
HDI_STATUS dmx_tschannel_find_esFilter(SHIM_DMX_TSCHANNEL *tschannel, USHORT streamId, SHIM_DMX_ESFILTER **esFilter);
HDI_STATUS dmx_find_esfilter_and_attach_tsChannel(int dmx_group_no, int tschannel_no, USHORT streamId, SHIM_DMX_ESFILTER *esFilterParam, char *cons_dev_path);
HDI_STATUS dmx_es_filter_attach_tschannel(SHIM_DMX_ESFILTER *filter, int tschannel_no);
HDI_STATUS dmx_es_filter_set_streamId(SHIM_DMX_ESFILTER *filter, USHORT streamId, char *cons_dev_path);

HDI_STATUS dmx_tschannel_get_esFilter_of_consumer_filter(SHIM_DMX_TSCHANNEL *tschannel, SHIM_DMX_FILTER_CONSUMER_TYPE filter_cons_type, int pes_data_filter_id, SHIM_DMX_ESFILTER **esfilter);
#endif /* DEMUX_PES_INJECTION_SUPPORT */

HDI_STATUS dmx_es_filter_match_filter(SHIM_DMX_ESFILTER *es_filter, SHIM_DMX_FILTER_CONSUMER_TYPE cons_type, int pes_data_filter_id, int *found);
HDI_STATUS dmx_es_filter_get_consumers(SHIM_DMX_ESFILTER *filter, SHIM_DMX_FILTER_CONSUMER_TYPE *cons_types);
HDI_STATUS dmx_es_filter_set_consumers(SHIM_DMX_ESFILTER *filter, SHIM_DMX_FILTER_CONSUMER_TYPE cons_types);
HDI_STATUS dmx_es_filter_close(SHIM_DMX_ESFILTER *filter, int filter_cons_type);
HDI_STATUS dmx_es_filter_get_state(SHIM_DMX_ESFILTER *filter, SHIM_DMX_FILTER_STATE *state);



//HDI_STATUS dmx_tpid_find_free_filter(int dmx_group_no, SHIM_DMX_TPID_FILTER **tpidfilter);
HDI_STATUS dmx_tpid_set_pid(SHIM_DMX_TPID_FILTER *tpidfilter, int pid);
HDI_STATUS dmx_tpid_open_and_attach_tschannel(int dmx_group_no, int tschannel_no, SHIM_DMX_TPID_FILTER *tpidfilter);
HDI_STATUS dmx_tpid_add_to_section_filter_list(SHIM_DMX_SECTION_FILTER *filter, SHIM_DMX_TPID_FILTER *tpidfilter, int *acq_tag);
HDI_STATUS dmx_tpid_attach_filter(SHIM_DMX_TPID_FILTER *tpidfilter, SHIM_DMX_FILTER_TYPE filter_type, void *filter, int *acquisition_tag);
HDI_STATUS dmx_tpid_get_sectionfilter(SHIM_DMX_TPID_FILTER *tpidfilter, int list_id, SHIM_DMX_SECTION_FILTER **section_filter);
HDI_STATUS dmx_tpid_get_clockfilter(SHIM_DMX_TPID_FILTER *tpidfilter, SHIM_DMX_CLOCK_FILTER **clockfilter);
HDI_STATUS dmx_tpid_remove_section_from_list(SHIM_DMX_TPID_FILTER *tpidfilter, int list_id);
HDI_STATUS dmx_tpid_resource_deallocate(int dmx_group_no, int tschannel_no, SHIM_DMX_FILTER_TYPE filter_type, SHIM_DMX_FILTER_CONSUMER_TYPE filter_cons_type, int tag);
HDI_STATUS dmx_tpid_open_to_configure_and_attach_filter(int dmx_group_no, int tschannel_no, int pid, SHIM_DMX_FILTER_TYPE filter_type, void *filter, int *acquisition_tag, XCONNECTION   xconnection);
HDI_STATUS dmx_tpid_match_consumer_filter(SHIM_DMX_TPID_FILTER *tpidfilter, SHIM_DMX_FILTER_CONSUMER_TYPE cons_type, int pes_data_filter_id, int *found);
HDI_STATUS dmx_tpid_get_opened_es_filter(SHIM_DMX_TPID_FILTER *tpidfilter, SHIM_DMX_ESFILTER **es_filter);
HDI_STATUS dmx_tpid_get_pid(SHIM_DMX_TPID_FILTER *tpidfilter, int *tpid_pid);
HDI_STATUS dmx_get_audio_pid(SHIM_DMX_TSCHANNEL *tschannel,int dmx_group_no,int *pid);
HDI_STATUS dmx_tpid_close(SHIM_DMX_TPID_FILTER *tpidfilter);
HDI_STATUS dmx_tpid_open_and_configure_tpidfilter(int dmx_group_no, int tschannel_no, int pid, SHIM_DMX_FILTER_TYPE filter_type);


HDI_STATUS HandleValidPesPackets(SHIM_DMX_ESFILTER   *pes_filter,
                                        UBYTE               *pes_buffer,
                                        uint32_t            read_data_length,
                                        int                 common_es_filter);
HDI_STATUS ProcessPesPacket (UBYTE *data, ULONG data_len);
void HandleValidSection(SHIM_DMX_SECTION_FILTER *psection_filter);

HDI_STATUS HDISHIM_Get_TTML_SUBTITLE_MwInfo(SHIM_DMX_ESFILTER_MW_INFO** ttml_mw_info_ptr);
HDI_STATUS HDISHIM_Clear_TTML_SUBTITLE_MwInfo(void);
bool HDISHIM_TTML_SUBTITLE_Get_Disable_Status(void);

#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
bool SHIM_SwtspGetConfigDescramblerInPlaybackChain (void);
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP */

#endif /* __SHIM_DMX_PRIV_H */
