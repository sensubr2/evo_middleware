/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  SERVICE MONITOR
*  File Name           :  svmevent.h
*  Author              :  John Wood
*  Originated          :  16/01/96 15:36:22
*
*  Description         :  Header file for all the events that enter the
*                      :  Service Module Task from other CORE tasks
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.27  $$Author:   dharmendrap  $$Date:   Jul 03 2007 15:49:44  $
*
******************************************************************************/

#ifndef SVMEVENT_HEADER
#define SVMEVENT_HEADER

#include "xtvtypes.h"

/* Reference base for SVM events */
#define SVM_OFFSET                                      (0x40000000UL)


/* Events from DLD */

#define SVM_EV_ENABLE_DLD_SERVICE                       (SVM_OFFSET + 0x100)

typedef struct
{
    USHORT service_id;
} SVM_PL_ENABLE_DLD_SERVICE;


#define SVM_EV_DISABLE_DLD_SERVICE                      (SVM_OFFSET + 0x101)

typedef struct
{
    USHORT service_id;
} SVM_PL_DISABLE_DLD_SERVICE;


/* Events from DBM */

#define SVM_EV_NEW_NIT                                  (SVM_OFFSET + 0x302)
/* Payload is added to update the NULL TS id and null network id in servmon*/
typedef struct
{
    BOOLEAN valid_nit_signature;
    BOOLEAN update_null_ids;
}SVM_PL_NEW_NIT;

#define SVM_EV_ACTUAL_TRANSPORT_REF                     (SVM_OFFSET + 0x303)

typedef struct
{
    STATUS status;
} SVM_PL_SYNC_RETURN;

typedef struct
{
    TRANSPORT_REF transport;
    XCONNECTION xconnection;
} SVM_PL_ACTUAL_TRANSPORT_REF_XT;

/* Note : this has no associated payload */
#define SVM_EV_NEW_NIT_TIMEOUT                          (SVM_OFFSET + 0x304)

#define SVM_EV_PAT_STATUS                               (SVM_OFFSET + 0x305)

#define SVM_EV_NEW_BAT_TIMEOUT                          (SVM_OFFSET + 0x306)
/* CQ 877839 */
/* Event to  SVM to indicate the SDTA arrival and the pay load carries the Transport stream reference */

#define SVM_EV_NEW_SDTA                                 (SVM_OFFSET + 0x307)

typedef struct
{
    TRANSPORT_REF transport;
    XCONNECTION xconn;
} SVM_PL_NEW_SDTA;

#define SVM_EV_NOTIFY_TVCT_RECEIVED                     (SVM_OFFSET + 0x308)

#define SVM_EV_NEW_PAT                                          (SVM_OFFSET + 0x309)
#define SVM_EV_NEW_PAT_TIMEOUT                          (SVM_OFFSET + 0x30A)

/* Events from HDI */

#define SVM_EV_SIGNAL_LEVEL                             (SVM_OFFSET + 0x401)
/* PAYLOAD DEFINED IN DRIVERS */

#define SVM_EV_NEW_VIDEO_STATUS                         (SVM_OFFSET + 0x402)
/* PAYLOAD DEFINED IN DRIVER CODE */

#define SVM_EV_NEW_AUDIO_STATUS                         (SVM_OFFSET + 0x403)
/* PAYLOAD DEFINED IN DRIVER CODE */

#define SVM_EV_NEW_LSPDATA_STATUS                       (SVM_OFFSET + 0x404)

typedef struct
{
    BOOLEAN running;
    DEVICE_NO demux_no;
} SVM_PL_NEW_LSPDATA_STATUS_XT;

#define SVM_EV_NEW_SUBTITLE_STATUS                      (SVM_OFFSET + 0x405)
/* PAYLOAD DEFINED IN TASK CODE */

/* EVENT for timers on start up of Video Audio Lowspeed Subtitles (VALS)*/
#define SVM_EV_VALS_START_TIMEOUT                       (SVM_OFFSET + 0x406)

/* Called when we do a forced dld */
#define SVM_EV_STOP_REC_XCONN                           (SVM_OFFSET + 0x407)

/* High Definition TV module (executing in SVM context) Timer */
#define SVM_EV_HDTV_EEDID_TIMER                         (SVM_OFFSET + 0x408UL)
#define SVM_EV_HDTV_HDCP_TIMER                          (SVM_OFFSET + 0x409UL)

typedef struct
{
    UBYTE  *block;          /* pointer to APIPseudoMalloc'd memory */
    USHORT block_length;    /* length of EDID block */
}SVM_PL_EEDID_BLOCK;

#define SVM_EV_HDTV_EEDID_BLOCK_RECEIVED                (SVM_OFFSET + 0x40AUL)

typedef struct
{
    USHORT bouquet_id;
}SVM_PL_NEW_BAT;

#define SVM_EV_NEW_BAT                                  (SVM_OFFSET + 0x40BUL)

typedef struct svm_pl_hdtv_hdcp_status
{
    BOOLEAN is_enable;
} SVM_PL_HDTV_HDCP_STATUS;

#define SVM_EV_HANDLE_HDTV_HDCP_ENABLE_FLAG             (SVM_OFFSET + 0x40CUL)

#define SVM_EV_PLAYER_STOP                              (SVM_OFFSET + 0x702)
#define SVM_EV_PLAYER_SET_SPEED                         (SVM_OFFSET + 0x703)
#define SVM_EV_PLAYER_SET_POSITION                      (SVM_OFFSET + 0x704)

#define SVM_EV_PLAYER_PLAY                              (SVM_OFFSET + 0x705)
#define SVM_EV_PLAYER_DECODER_CONTROL                   (SVM_OFFSET + 0x706)
#define SVM_EV_PLAYER_STREAM_REACHED_EDGE               (SVM_OFFSET + 0x707)
#define SVM_EV_START_PLAY_STATUS                        (SVM_OFFSET + 0x708)
#define SVM_EV_STOP_PLAY_STATUS                         (SVM_OFFSET + 0x709)
#define SVM_EV_CLIENT_PLAY                              (SVM_OFFSET + 0x70A)
#define SVM_EV_STREAM_EDGE_STATUS                       (SVM_OFFSET + 0x70B)
#define SVM_EV_PLAYER_RUN_XCONN                         (SVM_OFFSET + 0x70C)

/* For Network File Playback */

#define SVM_EV_NW_PB_GET_POSITION                       (SVM_OFFSET + 0x70D)
#define SVM_EV_NW_PB_SET_POSITION                       (SVM_OFFSET + 0x70E)
#define SVM_EV_NW_PB_GET_SPEED                          (SVM_OFFSET + 0x70F)
#define SVM_EV_NW_PB_SET_SPEED                          (SVM_OFFSET + 0x710)

#define SVM_EV_NW_PB_BUFFER_STATUS                      (SVM_OFFSET + 0x711)
#define SVM_EV_NW_PB_EVENT_HANDLER_GENERIC              (SVM_OFFSET + 0x712) /* to handle event coming from SHIM */
#define SVM_EV_NW_PB_PLAY_FAILURE                       (SVM_OFFSET + 0x713)

#define SVM_EV_SET_SPEED_STATUS                         (SVM_OFFSET + 0x714)
#define SVM_EV_GET_POSITION_STATUS                      (SVM_OFFSET + 0x715)
#define SVM_EV_SET_POSITION_STATUS                      (SVM_OFFSET + 0x716)
#define SVM_EV_NW_PB_EVENT_HANDLER_ABR                  (SVM_OFFSET + 0x717)
#define SVM_EV_NW_PB_EVENT_HANDLER_IP_MULTICAST         (SVM_OFFSET + 0x718)
#define SVM_EV_NW_PB_EVENT_HANDLER_IP_UNICAST           (SVM_OFFSET + 0x719)
#define SVM_EV_NW_PB_EVENT_HANDLER_ABR_VOD              (SVM_OFFSET + 0X71A)
#define SVM_EV_NW_PB_GET_POSITION_EX                    (SVM_OFFSET + 0x71B)
#define SVM_EV_NW_PB_EVENT_HANDLER_STREAM_FROM_VERTICAL_DEVICE    (SVM_OFFSET + 0X71C)
#define SVM_EV_NW_PB_COMPONENT_STATUS_CHANGED               (SVM_OFFSET + 0x71D)
#define SVM_EV_NW_PB_NETWORK_ERROR                     (SVM_OFFSET + 0x71E)
#define SVM_EV_NW_PB_DISK_ERROR                         (SVM_OFFSET + 0x71F)
#define SVM_EV_NW_PB_VIDEO_PROFILE_CHANGED              (SVM_OFFSET + 0x720)
#define SVM_EV_NW_PB_INDEX_RETRIEVAL_ERROR              (SVM_OFFSET + 0x721)
#define SVM_EV_NW_PB_OBSERVED_BANDWIDTH_CHANGED         (SVM_OFFSET + 0x722)

/* Play from Memory task events */
#define SVM_EV_PFM_START                                (SVM_OFFSET + 0x800)
#define SVM_EV_PFM_STOP                                 (SVM_OFFSET + 0x801)
#define SVM_EV_PFM_PAUSE                                (SVM_OFFSET + 0x802)
#define SVM_EV_PFM_RESUME                               (SVM_OFFSET + 0x803)
#define SVM_EV_PFM_PLAY                                 (SVM_OFFSET + 0x804)
#define SVM_EV_PFM_READ                                 (SVM_OFFSET + 0x805)
#define SVM_EV_PFM_XCONN_RESOURCES_ALLOCATED            (SVM_OFFSET + 0x906)
#define SVM_EV_PFM_XCONN_CREATED                        (SVM_OFFSET + 0x907)

/*FN prototypes*/

#define VOD_XCONN_CONFIG_FAILED  2
#define VOD_XCONN_RUN_FAILED     3

/* A new localisation file notification which will be posted from DBMAN to SERVMON. */
#define SVM_EV_NEW_CONFIG_DOC_ACQ                       (SVM_OFFSET + 0x908)
#define SVM_EV_IPSTATUS_NOTIFICATION                    (SVM_OFFSET + 0x909)

#define SVM_EV_AIT_START_APPLN                          (SVM_OFFSET + 0x90A)
#define SVM_EV_NEW_BAT_FINISH                           (SVM_OFFSET + 0x90B)

#define SVM_EV_CMDC_NEW_CONFIG_DOC_ACQ                           (SVM_OFFSET + 0x90C)


/* Event to  SVM to indicate the SDT arrival and the pay load carries the Transport stream reference */
#define SVM_EV_NEW_SDT                                 (SVM_OFFSET + 0x90D)

#define SVM_EV_CLEAR_TTML_DEVICE                       (SVM_OFFSET + 0x90E)


typedef SVM_PL_NEW_SDTA SVM_PL_NEW_SDT;


typedef struct svm_pl_pfm_event
{
    XCONNECTION xconnection;
    void *player_object;
    void *session_object;
}SVM_PL_PFM_EVENT;

typedef SVM_PL_PFM_EVENT SVM_PL_PLAYER_PLAY;

typedef struct svm_pl_pfm_start /* XTV_VOD_PORTING_FROM_XTEND */
{
    void *player_object;
    void *session_object;
    SERVICE_REF serv_ref;
}SVM_PL_PFM_START;

typedef struct svm_pl_player_started
{
    XCONNECTION xconnection;
    void *player_object;
    void *session_object;
}SVM_PL_PLAYER_STARTED;

typedef struct svm_pl_player_stop
{
    XCONNECTION xconnection;
    BOOLEAN xconn_stop;
    void *player_object;
    void *session_object;
}SVM_PL_PLAYER_STOP;

typedef struct svm_pl_network_pb_get_position
{
    XCONNECTION xconnection;
    ULONG       *position_in_milliseconds;
}SVM_PL_NW_PB_GET_POSITION;

typedef struct svm_pl_network_pb_get_position_ex
{
    XCONNECTION xconnection;
    XPOSITION_OFFSET offset;
    LONG *position_in_milliseconds;
}SVM_PL_NW_PB_GET_POSITION_EX;

typedef struct svm_pl_network_pb_set_position
{
    XCONNECTION         xconnection;
    XPOSITION_OFFSET    offset;
    LONG               position_in_milliseconds;
    ULONG               request_tag;
}SVM_PL_NW_PB_SET_POSITION;

typedef struct svm_pl_network_pb_get_speed
{
    XCONNECTION xconnection;
    LONG        *speed_num;
    USHORT      *speed_den;
}SVM_PL_NW_PB_GET_SPEED;

typedef struct svm_pl_network_pb_set_speed
{
    XCONNECTION xconnection;
    BOOLEAN jump;
    ULONG position;
    LONG requested_speed_num;
    LONG current_speed_num;
    LONG prev_speed_num;
    USHORT requested_speed_den;
    ULONG request_tag;
}SVM_PL_NW_PB_SET_SPEED;


typedef struct svm_pl_player_set_speed
{
    XCONNECTION xconnection;
    void *player_object;
    void *session_object;
    BOOLEAN jump;
    ULONG position;
    SHORT requested_speed_num;
    SHORT current_speed_num;
    SHORT prev_speed_num;
    USHORT requested_speed_den;
}SVM_PL_PLAYER_SET_SPEED;

/* to handle event coming from SHIM through HttpServmonCallback*/
typedef struct svm_pl_player_event_handler
{
    XCONNECTION xconnection;
    ULONG event;
    TAG pl_tag;
}SVM_PL_PLAYER_EVENT_HANDLER;

/* Possible values for decoding_state */
#define START_AV_DECODING 1
#define STOP_AV_DECODING  2
#define RESET_AV_DECODING 3

typedef struct svm_pl_player_decoder_control
{
    void *player_object;
    void *session_object;
    SHORT speed_num;
    USHORT speed_denom;
    BOOLEAN jump;
    UBYTE decoding_state;
    XCONNECTION xconnection;
}SVM_PL_PLAYER_DECODER_CONTROL;

typedef struct svm_pl_player_stream_status_change
{
    void *player_object;
    void *session_object;
    USHORT stream_status;
} SVM_PL_PLAYER_STREAM_STATUS_CHANGE;

/*FN prototypes*/

#define PAT_ACQUIRED    (1)
#define PAT_TIMED_OUT   (2)

typedef struct svm_pl_pat_status
{
    USHORT pat_status;
    XCONNECTION xconnection;
    ULONG vod_barker_ts_id;
}SVM_PL_PAT_STATUS;

#ifdef ENABLE_SARFT_SUPPORT
typedef struct svm_pl_ait_start_appln
{
    XCONNECTION xconnection;
    UBYTE component_tag;
}SVM_PL_AIT_START_APPLICATION;
#endif /* ENABLE_SARFT_SUPPORT */

/*Set NVRAM startup mode (for boot after dld purposes)*/
STATUS SetNvStartupOperatingMode(OPERATING_MODES operating_mode);
STATUS GetNvStartupOperatingMode(OPERATING_MODES *operating_mode);

/* Service Monitor events for closed captions */

#define SVM_EV_SET_SUBTITLING_SYSTEM                    (SVM_OFFSET + 0x600)

#define SVM_EV_CC_PRESENT                               (SVM_OFFSET + 0x604)

#define SVM_EV_CC_NOT_PRESENT                           (SVM_OFFSET + 0x605)

#define SVM_EV_CC_ERROR                                 (SVM_OFFSET + 0x606)

#define SVM_EV_CC_SERVICES_FOUND                        (SVM_OFFSET + 0x60C)

#define SVM_EV_EITSC_SCAN_START                         (SVM_OFFSET + 0x60D)

typedef struct svm_pl_scancode
{
    EITSC_SCAN_ERROR_CODE eitsc_scan_code;
} SVM_PL_EITSC_SCANCODE;
#define SVM_EV_EITSC_SCAN_STOP                          (SVM_OFFSET + 0x60E)

#define SVM_EV_EITSC_SCAN_TUNE_TS                       (SVM_OFFSET + 0x60F)

#ifdef ENABLE_MHSI_SUPPORT
typedef enum SVM_MHSI_ACTION
{
    SVM_MHSI_ACTION_START                               = 0x00,
    SVM_MHSI_ACTION_START_MHSI                          = 0x01,
    SVM_MHSI_ACTION_SUSPEND_MHSI                        = 0x02,
    SVM_MHSI_ACTION_ASSIGN_CONNECTION                   = 0x03,
    SVM_MHSI_ACTION_RESUME_MHSI                         = 0x04,
    SVM_MHSI_ACTION_STOP_MHSI                           = 0x05,
    SVM_MHSI_ACTION_END                                 = 0xFF
}SVM_MHSI_ACTION;

typedef struct svm_mhsi_action_pl
{
    SVM_MHSI_ACTION action;
}SVM_MHSI_ACTION_PL;

#define SVM_EV_START_MHSI                               (SVM_OFFSET + 0x610)

#define SVM_EV_STOP_MHSI                                (SVM_OFFSET + 0x611)

#endif

#ifdef ENABLE_MHC_SDLM_CLIENT

typedef enum SVM_SDLM_ACTION
{
    SVM_SDLM_ACTION_START                               = 0x00,
    SVM_SDLM_ACTION_START_SDLM                          = 0x01,
    SVM_SDLM_ACTION_SUSPEND_SDLM                        = 0x02,
    SVM_SDLM_ACTION_ASSIGN_CONNECTION                   = 0x03,
    SVM_SDLM_ACTION_RESUME_SDLM                         = 0x04,
    SVM_SDLM_ACTION_STOP_SDLM                           = 0x05,
    SVM_SDLM_ACTION_END                                 = 0xFF

}SVM_SDLM_ACTION;

typedef struct svm_sdlmi_action_pl
{
    SVM_SDLM_ACTION action;
}SVM_SDLM_ACTION_PL;

#define SVM_EV_START_SDLM                               (SVM_OFFSET + 0x61D)

#define SVM_EV_STOP_SDLM                                (SVM_OFFSET + 0x61E)

#endif /* ENABLE_MHC_SDLM_CLIENT */



#if defined (STORE_EITPF_DURING_RECORD) || defined (ENABLE_MEDIA_GATEWAY)
typedef struct _SVM_PL_NEW_EITPF_
{
    XCONNECTION xconnection;
    SERVICE_REF service_ref;

} SVM_PL_NEW_EITPF;

#define SVM_EV_NEW_EITPF                                (SVM_OFFSET + 0x613)
#endif

/*CQ968212*/
typedef struct _SVM_PL_SET_DISEQC_MODE_
{
    DISEQC_SWITCH_MODE diseqc_mode;
} SVM_PL_SET_DISEQC_MODE;

#define SVM_EV_SET_DISEQC_MODE                          (SVM_OFFSET + 0x614)
#define SVM_EV_DESTROY_NULL_CONSUMER                    (SVM_OFFSET + 0x615)

/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
#define SVM_EV_CLOSE_SOCKETS                            (SVM_OFFSET + 0x616)

#define SVM_EV_CASM_SET_MAX_ECM_COMPONENTS              (SVM_OFFSET + 0x617)

#ifdef ENABLE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
#define SVM_EV_XTVSIZE              (SVM_OFFSET + 0x618)
typedef struct _SVM_PL_XTVSize_
{
   ULONG size;
} SVM_PL_XTVSize;
#endif

/*ULive02254764 Proximity is failing when box is connected via PLC and the router is rebooted*/
/* Following events will be used to check the heartbeat of the IP connectivity with the Gateway router */
#define SVM_EV_BG_PING_POLL_TIMER_EXPIRED               (SVM_OFFSET + 0x619)
#define SVM_EV_PING_RESPONSE_STATUS                     (SVM_OFFSET + 0x61A)


typedef struct
{
    DEVICE_NO frontend;
} SVM_PL_RESTORE_LNB_CONFIG;

/* ULive02384878: [STB-904]STB Hang observed on doing 8x rewind in RB. AV freezes and can't do any action further */
typedef struct
{
    XCONNECTION xconnection;
    XPOSITION_OFFSET from_where;
    XLONG position_milli;
    XULONG request_tag;
} SVM_PL_SET_PLAY_POSITION;

#define SVM_EV_SET_PLAY_POSITION                        (SVM_OFFSET + 0x61B)

typedef struct
{
    XCONNECTION xconnection;
    XULONG request_tag;
} SVM_PL_SET_PLAY_SPEED;

#define SVM_EV_SET_PLAY_SPEED                           (SVM_OFFSET + 0x61C)

#if defined(ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT) && defined(COMMON_XCONNECTION_ENHANCEMENT)
#define SVM_EV_ENABLE_IPC_DLD                           (SVM_OFFSET + 0x61D)
#define SVM_EV_DISABLE_IPC_DLD                          (SVM_OFFSET + 0x61E)
#endif

typedef struct _SVM_EV_PLBK_BANDWIDTH_CHANGE_INFO
{
    ULONG observed_bitrate;     /*! \brief  observed bitrate in Bps */
}SVM_EV_PLBK_BANDWIDTH_CHANGE_INFO;

typedef struct _SVM_PL_PLAYER_PAYLOAD_INFO
{
    ULONG event_type;                                                   /* Represent generic event type i.e. bandwidth_change etc. */
    union {
        SVM_EV_PLBK_BANDWIDTH_CHANGE_INFO  plbk_bandwidth_chng_info;    /* Payload metadata for bandwidth_change event */
    } svm_event_payload;
}SVM_PL_PLAYER_PAYLOAD_INFO;

/* CQ960162 : Common macros used b/w HTTP Player and SVM for NwFilePlayback */
#define DRIVER_RESUME_SPEED (1000)
#define NW_PB_RESUME_SPEED  (1)
#define NW_PB_PAUSE_SPEED   (0)

/* GET - IP  CQ1134276 */
#ifdef CDI
#define SVM_IP_DISCONNECTED     SHIM_IP_EVENT_TYPE_DISCONNECTED
#endif

STATUS ActionSetMaxEcmComponents(void *payload);
#ifdef ENABLE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
STATUS ActionXtvSize(void *payload);
#endif


#endif /* #ifndef SVMEVENT_HEADER */

