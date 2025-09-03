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
*  File Name           :  shim_mswrapper.h
*  Author              :  Srinivas Chandupatla
*  Originated          :  20/09/2008
*
*  Description         :  MS Wrapper Prototypes
*
******************************************************************************
*  Modification History  (Ref. CVS for Modification History)
*  ---------------------------------------------------------------------------
*  $Revision:   1.0  $$Author:   srinivasc  $$Date:   Oct 11 2008 19:09:29  $
*
******************************************************************************/
/*CQ=>ULive00609749 - Clone of 446327 [Handilng runtime errors from MS] Version 1.17*/
/*CQ=>ULive00670965:Video freeze observed while performing RB Playback & playback of recorded content crashes-version 1.29*/
/*CQ=>ULive00794383 - Porting Mediashare changes from SHIM MNT v1.48.3 to SHIM Main v1.67*/
/*CQ=>ULive00796504-Crash happening while normal file playback after the Mediashare changes. v1.69*/
/*CQ=>ULive00877590 - Implementing the NonTS playback related changes v1.89*/
/*CQ=>ULive00954450 - Porting the NonTS playback related changes from dev baseline to MainStream v1.95*/
/*CQ=>ULive00899170 - SHIM2.0 changes needed for IP UDP VOD Support in SCTV Project - v2.10 */
/*CQ=>ULive01124296 - SHIM2.0 changes to support IP with and without IP FE device - v2.53 */
/*CQ=>ULive01137606 - Handling of REMUX RESET request in SHIM for BDL feature v2.59 */
/*CQ=>ULive01256321 - Implementing Getduration SHIM Interface v2.65*/
/*CQ=>ULive01268528 - Changes required in SHIM2.0 for supporting Demux Sharing capability - v2.99_CI_227  */
/*CQ=>ULive01137969 - USB tuner support handling v3.06_CI_234*/
/*CQ=>ULive01461492 - SHIM2.0 changes to provide DRM support for ABR streaming - vCI_262 */
/*CQ=>ULive01278472 - Supporting new encoding formats for nonts playback vCI_291*/
/*CQ=>ULive01297418 - CLONE of 1297406: Box crashes if the HTTP url size is more that 256 vCI_279.2 vCI_298*/
/*CQ=>ULive01295680 - [Stress Test] AV loss is observed in all Channels with <Channel zap - 15 secs, pause - 10 secs, play, channel change> scenario vCI_CI_331*/
/*CQ=>ULive01741319 - Initial SHIM transcoding changes CI_373*/
/*CQ=>ULive01506568 - Transcoding support in SHIM CI_397
CQ=> ULive01916756- Live streaming support for both Gateway server STB and IP Client STB CI_408
Using CQ-ULive01920597 To remove the MACRO dependency  for ip_event_callback
CQ=>ULive02085192 - CLONE of 1954086:[SHIM] API Get Position from position origin CI_467
CQ=>ULive02072477 - Streaming failed when STB is having 2SR+PDL download+play from HDD+tranfer in progress CI_469
ULIVE02379521-CLONE of 2377580: PDL Playback on MGW Box CI_550
CQ=>ULive02381759-CLONE of 2379268: Requirement to add RB streaming support
CQ=>ULive02394698-CLONE of 2394461: Transcoding Support for DRM content CI_587
*/

#include <stdint.h>

#include "hdiipstr.h"
#include "shim_fe_inc.h"
#include "usbtuner.h"
#include "shim_ip.h"
#include "hdishim_common.h"
#include "apitype.h"

#include "abrdiagnostics.h"

#ifndef SHIM_MSWRAPPER_H_INCLUDED
#define SHIM_MSWRAPPER_H_INCLUDED

#define SHIM_MAX_NUM_DECODER_XCONNECTIONS (2) /* XConns using decoder(DISK Playback, IP Live etc.) */
#define SHIM_MAX_NUM_RECORD_XCONNECTIONS (SHIM_CONFIG_MAX_RECORDINGS_SUPPORTED)

#ifdef SHIM_TRANSCODING_FEATURE
#define SHIM_MAX_NUM_TRANSCODING_XCONNECTIONS (MAX_NUM_OF_TRANSCODERS + MAX_NUM_OF_TRANSFERS)
#else
#define SHIM_MAX_NUM_TRANSCODING_XCONNECTIONS (0)
#endif/*SHIM_TRANSCODING_FEATURE*/

#ifndef SHIM_HDI2MS_SESSIONS_PER_RECORD

#define SHIM_MAX_HDI2MS_XCONNECTIONS (SHIM_MAX_NUM_DECODER_XCONNECTIONS + SHIM_MAX_NUM_RECORD_XCONNECTIONS + SHIM_MAX_NUM_TRANSCODING_XCONNECTIONS)

#else

#define SHIM_MAX_HDI2MS_XCONNECTIONS (SHIM_MAX_NUM_DECODER_XCONNECTIONS + (SHIM_HDI2MS_SESSIONS_PER_RECORD * SHIM_CONFIG_MAX_RECORDINGS_SUPPORTED) + SHIM_MAX_NUM_TRANSCODING_XCONNECTIONS)

#endif


#define SHIM_INVALID_DEVICE_NO   (0xFFFFFFFF)

#define SHIM_MS2HDI_FLAGS_EOF    (0x01) /* Flag when set indicates End Of File */
#define SHIM_MS2HDI_FLAGS_BOF    (0x02) /* Flag when set indicates Beginning Of File */

/*(128) =>Since max url length suggeted from the server is 256 and
since (HDI_SHIM_MAX_URL_LENGTH = 256 + HDI_SHIM_MAX_PARAMS_LENGTH = 256 )*/
#define MAX_MS_REQUEST_STRING_SIZE   (HDI_SHIM_MAX_URL_LENGTH + HDI_SHIM_MAX_PARAMS_LENGTH) /*(512)*/

#define MAX_MS_URL_PREFIX_STRING_SIZE   (16)/*Prefix string size to limit he url length*/


#define MPEG2_TRANSPORT_PACKET_SIZE (188)

#define MS_RESPONSE_TIMEOUT_IN_TICKS (0) /* 100 OS Ticks = 1000 ms */

#ifdef SHIM_CONFIG_NUM_MEMORYFRONTEND_DEVICES
#define SHIM_MAX_MEMORY_FRONT_ENDS (SHIM_CONFIG_NUM_MEMORYFRONTEND_DEVICES)
#else
#define SHIM_MAX_MEMORY_FRONT_ENDS (0)
#endif /* SHIM_CONFIG_NUM_MEMORYFRONTEND_DEVICES */

typedef enum _shim_hdi2ms_src_type
{
    SHIM_HDI2MS_NET_SRC_TYPE_INVALID,
    SHIM_HDI2MS_NET_SRC_TYPE_AV,
    SHIM_HDI2MS_NET_SRC_TYPE_DATA,
}SHIM_HDI2MS_SRC_TYPE;

typedef enum _shim_hdi2ms_protocol
{
    SHIM_HDI2MS_INET,
    SHIM_HDI2MS_INET6
}SHIM_HDI2MS_PROTOCOL;

typedef struct _shim_hdi2ms_ip_net_src
{
    SHIM_HDI2MS_SRC_TYPE type;
    SHIM_HDI2MS_PROTOCOL protocol_type;
    unsigned short  port_num;
    char            ip_address[MAX_IP_ADDR_STRING_LEN + 1];
} SHIM_HDI2MS_IP_NET_SRC;

typedef struct _shim_hdi2ms_net_sources
{
    int no_of_items;
    SHIM_HDI2MS_IP_NET_SRC *list;
}SHIM_HDI2MS_NET_SOURCES;

typedef enum _shim_hdi2ms_content_encryption_type
{
	SHIM_HDI2MS_CONTENT_ENCRYPTION_TYPE_INVALID = 0,
	SHIM_HDI2MS_CONTENT_ENCRYPTION_TYPE_CA,
    SHIM_HDI2MS_CONTENT_ENCRYPTION_TYPE_DRM,
    SHIM_HDI2MS_CONTENT_ENCRYPTION_TYPE_LAST
}SHIM_HDI2MS_CONTENT_ENCRYPTION_TYPE;

typedef enum _shim_hdi2ms_component_operation
{
    COMPONENT_ADD = 0,
    COMPONENT_REMOVE,
    COMPONENT_REMOVE_ALL,
    COMPONENT_CHANGE,
    COMPONENT_UPDATE
} SHIM_HDI2MS_COMPONENT_OPERATION;

typedef enum _shim_hdi2ms_component
{
    SHIM_HDI2MS_VIDEO = 0,
    SHIM_HDI2MS_AUDIO,
    SHIM_HDI2MS_SUBTITLE,
    SHIM_HDI2MS_INVALID_COMPONENT
} SHIM_HDI2MS_COMPONENT;

typedef enum _shim_hdi2ms_component_encoding
{
    SHIM_HDI2MS_ENCODING_VIDEO_MPEG1 = 0,
    SHIM_HDI2MS_ENCODING_VIDEO_MPEG2,
    SHIM_HDI2MS_ENCODING_VIDEO_MPEG2_HD,
    SHIM_HDI2MS_ENCODING_VIDEO_MPEG4,
    SHIM_HDI2MS_ENCODING_VIDEO_MPEG4_HD,
    SHIM_HDI2MS_ENCODING_VIDEO_MPEG4_P2,
    SHIM_HDI2MS_ENCODING_VIDEO_VC1,
    SHIM_HDI2MS_ENCODING_VIDEO_SO_SPARK,
    SHIM_HDI2MS_ENCODING_VIDEO_ON2_VP6,
    SHIM_HDI2MS_ENCODING_VIDEO_YUV422,
    SHIM_HDI2MS_ENCODING_VIDEO_YUV420,
    SHIM_HDI2MS_ENCODING_VIDEO_HEVC,
    SHIM_HDI2MS_ENCODING_VIDEO_LAST,
    SHIM_HDI2MS_ENCODING_AUDIO_MPEG_ISO,
    SHIM_HDI2MS_ENCODING_AUDIO_AAC_ADTS,
    SHIM_HDI2MS_ENCODING_AUDIO_AAC_LOAS,
    SHIM_HDI2MS_ENCODING_AUDIO_AC3,
    SHIM_HDI2MS_ENCODING_AUDIO_DTS,
    SHIM_HDI2MS_ENCODING_AUDIO_AC3_PLUS,
    SHIM_HDI2MS_ENCODING_AUDIO_DOLBY_TRUE_HD,
    SHIM_HDI2MS_ENCODING_AUDIO_WMA9,
    SHIM_HDI2MS_ENCODING_AUDIO_WMA_PRO,
    SHIM_HDI2MS_ENCODING_AUDIO_FLAC,
    SHIM_HDI2MS_ENCODING_AUDIO_VORBIS,
    SHIM_HDI2MS_ENCODING_AUDIO_ANY,
    SHIM_HDI2MS_ENCODING_SUBTITLE,
    SHIM_HDI2MS_ENCODING_SUBTITLE_TTML,
    SHIM_HDI2MS_ENCODING_INVALID
} SHIM_HDI2MS_COMPONENT_ENCODING;

typedef struct _shim_local_playback_open_params
{
    char *disk_path;
#ifdef FUSION_PVR_PLAYBACK_SUPPORT
    char *fusion_vfile_locator; /* FUSION_PVR_PLAYBACK_SUPPORT */
#endif
	SHIM_HDI2MS_CONTENT_ENCRYPTION_TYPE content_encryption_type;
}SHIM_LOCAL_PLAYBACK_OPEN_PARAMS;

typedef struct _shim_local_record_open_params
{
    char *disk_path;
    FILE_OPEN_MODE open_mode;
    SHIM_HDI2MS_CONTENT_ENCRYPTION_TYPE content_encryption_type;
}SHIM_LOCAL_RECORD_OPEN_PARAMS;

typedef struct _shim_client_live_open_params
{
    SHIM_HDI2MS_NET_SOURCES client_live_net_sources;
}SHIM_CLIENT_LIVE_OPEN_PARAMS;

typedef struct
{
   BOOLEAN is_secure;
   char *pUrl_path;
   char *pParams;
   unsigned int content_type;
}SHIM_HTTP_PLAYBACK_OPEN_PARAMS;

typedef struct
{
   char *pUrl_path;    /* To store the Address and port no in udp playback */
   char *pParams;      /* This is for future use. To store other params in udp playback. Presently this will NULL */
}SHIM_UDP_PLAYBACK_OPEN_PARAMS;

typedef struct
{
    UBYTE *file_name;     /* udp Src -URL */
     /* The params string contains keywords and the corresponding values. multiple keywords would be seperated using a space. */
    UBYTE * client_address;
    UBYTE * content_url;
	 BOOLEAN	is_rb;
    SHIM_HDI2MS_CONTENT_ENCRYPTION_TYPE content_encryption_type;
}SHIM_DRM_TO_NETWORK_PLAYBACK_OPEN_PARAMS;

typedef struct
{
    ULONG    connection_manager_id;		/* Connection manager Identifier */
    ULONG    http_request_id;				/* HTTP request Identifier */
    UBYTE*	unique_device_name;		/* unique device name */
    UBYTE *file_name;
}SHIM_DRM_TO_NETWORK_PLAYBACK_VERTICAL_OPEN_PARAMS;

typedef struct
{
    UBYTE *file_name;     /* udp Src -URL */
    SHIM_HDI2MS_CONTENT_ENCRYPTION_TYPE content_encryption_type;
/* The params string contains keywords and the corresponding values. multiple keywords would be seperated using a space. */
}SHIM_DRM_TO_FILE_PLAYBACK_OPEN_PARAMS;

typedef struct
{
     UBYTE *file_name;     /* udp Src -URL */
     /* The params string contains keywords and the corresponding values. multiple keywords would be seperated using a space. */
}SHIM_MS_PLAY_TO_NET_EXT_ENCODING_OPEN_PARAMS;

typedef struct
{
     UBYTE *file_name;
	 UBYTE *client_address;
	 UBYTE *content_url;
}SHIM_MS_CONTENT_TRANSFER_OPEN_PARAMS;

typedef struct
{
	ULONG    connection_manager_id;		/* Connection manager Identifier */
	ULONG    http_request_id;				/* HTTP request Identifier */
	UBYTE*	unique_device_name;		/* unique device name */
}SHIM_MS_LIVE_TO_NET_OPEN_PARAMS;

/* Live Streaming to Horizontal Device */
typedef struct
{
    UBYTE *client_address;              /* Horizontal Client address */
    UBYTE *content_url;                 /* Content URL */
}SHIM_MS_LIVE_TO_HORIZONTAL_CLIENT_OPEN_PARAMS;

typedef struct
{
	ULONG    connection_manager_id;	/* Connection manager Identifier */
	ULONG    http_request_id;			/* HTTP request Identifier */
	UBYTE*	gw_service_locator;		/* Gateway Service Locator */
}SHIM_MS_STREAM_FROM_NET_OPEN_PARAMS;


typedef struct _shim_hdi2ms_open_params
{
    MS_XCON_TYPE conn_type;
    union
    {
        SHIM_LOCAL_PLAYBACK_OPEN_PARAMS pb_params;
        SHIM_LOCAL_RECORD_OPEN_PARAMS rec_params;
        SHIM_CLIENT_LIVE_OPEN_PARAMS client_live_params;
        SHIM_HTTP_PLAYBACK_OPEN_PARAMS http_params;    /*Added for http playback  */
        SHIM_UDP_PLAYBACK_OPEN_PARAMS udp_params;    /*Added for IP udp playback  */
        SHIM_DRM_TO_NETWORK_PLAYBACK_OPEN_PARAMS   drm2net_params;
        SHIM_DRM_TO_NETWORK_PLAYBACK_VERTICAL_OPEN_PARAMS   drm2netv_params;
        SHIM_DRM_TO_FILE_PLAYBACK_OPEN_PARAMS   drm2file_params;
        SHIM_MS_PLAY_TO_NET_EXT_ENCODING_OPEN_PARAMS ext_enc_params;
        SHIM_MS_CONTENT_TRANSFER_OPEN_PARAMS cont_trans_params;
	SHIM_MS_LIVE_TO_NET_OPEN_PARAMS live_to_net_params;
        SHIM_MS_LIVE_TO_HORIZONTAL_CLIENT_OPEN_PARAMS live2_horizontal_client_params; /* Open params for Gateway, Live To Network connection to horizontal device */
	SHIM_MS_STREAM_FROM_NET_OPEN_PARAMS stream_from_net_params;
    }open_params;
}SHIM_HDI2MS_OPEN_PARAMS;

typedef enum _shim_hdi2ms_close_params
{
    CLOSE_MS_AND_XCONN_INFO = 0,
    CLOSE_MS,
    CLOSE_XCONN_INFO
} SHIM_HDI2MS_CLOSE_PARAMS;

/* Device Information */
typedef struct _shim_hdi2ms_xconn_device_info
{
    DEVICE_NO demux;         /* All info obtained by COREResolveXConnectionXt() */
#ifdef SHIM_USBCAM_DEVICE_SUPPORT
    DEVICE_NO demux_usbcamplayback;
#endif
    DEVICE_NO producer;
    DEVICE_NO consumer;
    PRODUCER_DEV_TYPE prod_dev_type;
    CONSUMER_DEV_TYPE cons_dev_type;
    int     prepareItemCount;/*will be used only for the ABR as of now*/
}SHIM_HDI2MS_XCONN_DEVICE_INFO;

typedef enum _shim_hdi2ms_state
{
   SHIM_HDI2MS_COMPONENT_STATE_INVALID = 0,
   SHIM_HDI2MS_COMPONENT_STATE_DISABLE, /*Disabled State*/
   SHIM_HDI2MS_COMPONENT_STATE_ENABLED /*Enabled State*/

}SHIM_HDI2MS_STATE;

typedef struct _shim_hdi2ms_component_transition_state
{
   SHIM_HDI2MS_COMPONENT    Comptype;
   SHIM_HDI2MS_STATE             CurrState;
   SHIM_HDI2MS_STATE             TransState;

}SHIM_HDI2MS_COMPONENT_STATE_INFO;

#define SHIM_MS_ITEM_OPEN                    0x00000001
#define SHIM_MS_ITEM_CONFIG_ADD_AUDIO        0x00000002
#define SHIM_MS_ITEM_CONFIG_ADD_VIDEO        0x00000004
#define SHIM_MS_ITEM_CONFIG_ADD_SUBTITLE     0x00000008
#define SHIM_MS_ITEM_CONTROL_ENABLE_AUDIO    0x00000010
#define SHIM_MS_ITEM_CONTROL_ENABLE_VIDEO    0x00000020
#define SHIM_MS_ITEM_CONTROL_ENABLE_SUBTITLE 0x00000040
#define SHIM_MS_ITEM_RUN_CALLED              0x00000080


typedef struct _shim_hdi2ms_session_info
{
    XCONNECTION   xconnection;        /* XConnection */
    MS_XCON_TYPE  xconn_type;         /* MS xConn Type */
    MS_STATUS     ms_status;          /* Last status value from MS */
    MS_ITEM_STATE ms_item_state;      /* Current Item State */
    MS_ITEM_STATE prev_ms_item_state;      /* Previous Item State */
    ULONG         shim_ms_item_flags; /*item flags*/
    char          *ms_request_string; /* Request string to mediastreamer */
    SHIM_HDI2MS_XCONN_DEVICE_INFO device_info;
    size_t        buffer_size;
    XI64          pmt_packet_number;
    signed long   packet_size;        /* Packet Size notified by MS */
    XULONG        play_position;      /* Current play position - offset */
    XULONG        play_duration;      /* Current play duration */
    XLONG         play_speed;         /* Curret play speed */
    XLONG         position;           /*Signed play position from which positoin can be negative. Used for restart event*/
    ULONG         flags;              /* Flag using which EOF or BOF can be determined */
    unsigned char EOF_BOF_NotifiedToCore; /* this will be used to check whether EOF or BOF is notified to core. */
    OS_EVENT      *sync_sem;          /* Synchrnoisation semaphore */
    int                    sync_sem_count; /*Note: currently used only for control Count of the sync sem*/
    OS_EVENT      *sync_sem_Speed;  /* This semaphore is used for speed call and notifiction handling. */
    OS_EVENT      *sync_sem_Posit;  /* This semaphore is used for position call and notifiction handling. */
    OS_EVENT      *sync_sem_dash;  /* This semaphore is used for position call and notifiction handling. */
    OS_EVENT      *sync_sem_diag;  /* This semaphore is used for ms diag call and notifiction handling. */
    OS_EVENT      *MS_Session_Lock;  /* This semaphore is used for updating the Xconnection data structure */
    BOOLEAN bIsSHIMStoppedDecoders;   /*This flag is used to know whether or not decoders are stopped by SHIM if SHIM has started them*/
#ifdef IP_FRONTEND_SUPPORTED
    SHIM_IPFE_DEVICE_CONFIG ip_configuration; /*Configuration info for IPFE device*/
    SHIM_IP_NET_SOCKET_LIST  *socket_list;      /*Socket information for IPFE device*/
    XULONG          idle_timeout;                      /*IP streaming idle timeout*/
#ifdef IP_VOD_SUPPORTED
    XULONG           ssrc;                                    /*SSRC in case of VOD*/
    BOOLEAN         streaming_ended;               /*flag used to specify the end of streaming from server*/
#endif
#endif


    IP_EVENTNFYCLBK ip_event_callback;           /*callback function registered by core for ip_events*/

    MS_USBTUNER_DATA_READY_CALLBACK  	usbdataReadyCallback; /* Call back api registered by MS for getting usb tuner data*/
    SHIM_HDI2MS_COMPONENT_ENCODING video_enc_type; /* This is to store the video encoding type for that xcon */
    uint32_t audio_pid; /* The corresponding audio pid for the xconnection */ /* SGM */
    uint32_t video_pid; /* The corresponding video pid for the xconnection */
    uint32_t subtitle_pid; /* The corresponding subtitle pid for the xconnection */
    BOOLEAN        bIsdurationreq;      /* Current play duration */
    char *drm_license_identifier;   /* String to hold the drm license identifier to be passed to MS */
    SHIM_HDI2MS_COMPONENT_STATE_INFO         compinfo[SHIM_HDI2MS_INVALID_COMPONENT];  /*Video,Audio etc components state either enabled or enabling*/
#ifdef FUSION_PVR_PLAYBACK_SUPPORT
    BOOLEAN bIsFusionRecording;
#endif
    MS_DASH_SEGMENT_TIMELINE    dash_seg_timeline;
    MS_DIAGNOSTICS_INFO         ms_diag_info;
} SHIM_HDI2MS_SESSION_INFO;
typedef struct memory_front_end_device
{
    BOOLEAN    in_use;   /* Flag to indicate if the FE is in use or not */
    XCONNECTION         xconnection[MAX_TUNER_XCONNECTIONS];
    /* no of xconnections currently sharing tuner */
	XCONNECTION         dummy_xconnection;      /* To store the dummy xconnection of the Memory FE devie */
    int                         num_shares;   /* To store the number of shared xconnections */

} MemoryFrontEndDevice;

#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
HDI_STATUS dashAudioPidChangeSuspendPlayback(int cons_dev_no, XCONNECTION xconnection);
HDI_STATUS dashAudioPidChangeResumePlayback(int cons_dev_no,XCONNECTION xconnection);
#endif

/* Interface set exposed by HDI2MS */
HDI_STATUS HDI2MSInit(void);

HDI_STATUS HDI2MSOpenItem(XCONNECTION xconnection, SHIM_HDI2MS_OPEN_PARAMS open_params, SHIM_HDI2MS_XCONN_DEVICE_INFO *xconn_devices_info);

HDI_STATUS HDI2MSPrepareItem(XCONNECTION xconnection, SHIM_HDI2MS_XCONN_DEVICE_INFO xconn_devices_info);

HDI_STATUS HDI2MSRunItem(XCONNECTION xconnection);

HDI_STATUS HDI2MSSetBoundary (XCONNECTION xconnection, ULONG start_pos_in_ms, ULONG end_pos_in_ms);

HDI_STATUS HDI2MSSetSpeed(XCONNECTION xconnection, LONG speed);

HDI_STATUS HDI2MSSetPosition(XCONNECTION xcon, MS_POSITION position , BOOLEAN bstartDecoders);

HDI_STATUS HDI2MSGetPosition(XCONNECTION xconnection, ULONG *position);

HDI_STATUS HDI2MSGetSignedPlayPositonFromOffset(XCONNECTION xconnection, MS_REF_POINT ref_point, LONG *position);

HDI_STATUS HDI2MSGetItemFlags(XCONNECTION xconnection, ULONG        *shim_ms_item_flags);

HDI_STATUS HDI2MSGetItemState(XCONNECTION xconnection, MS_ITEM_STATE *item_state);

HDI_STATUS HDI2MSGetItemType(XCONNECTION xconnection, MS_XCON_TYPE *item_type);

HDI_STATUS HDI2MSGetRecentStatus(XCONNECTION xconnection, MS_STATUS *ms_status);

HDI_STATUS HDI2MSItemControlComponent(XCONNECTION xconnection,
                                      SHIM_HDI2MS_COMPONENT hdi2ms_component,
                                      ULONG enabled);

HDI_STATUS HDI2MSItemConfigComponent(XCONNECTION xconnection,
                                     SHIM_HDI2MS_COMPONENT type,
                                     SHIM_HDI2MS_COMPONENT_ENCODING encoding,
                                     SHIM_HDI2MS_COMPONENT_OPERATION operation);

HDI_STATUS  HDI2MSUpdateMulticastAddress(XCONNECTION xconnection, ACTION_TYPE action, IP_ADDRESS_FILTER_LIST* addr_filter_list_p);

HDI_STATUS HDI2MSGetDuration(XCONNECTION xconnection);

HDI_STATUS HDI2MSGetDashSegTime(XCONNECTION xconnection, TTML_Segment_Timeline *seg_timeline);

HDI_STATUS HDI2MSReadDiagnosticsCallback(ABR_DIAGNOSTICS_REPORT *diag_report, XCONNECTION *xconnection);

HDI_STATUS HDI2MSStopItem(XCONNECTION xconnection);


#ifdef ENABLE_BDL_SUPPORT
HDI_STATUS HDI2MSFreeItem(XCONNECTION xconnection);
HDI_STATUS SHIM_FreeRecordItem(XCONNECTION xconnection, SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information);
#endif

HDI_STATUS HDI2MSCloseItem(XCONNECTION xconnection);

HDI_STATUS HDI2MSTriggerRefreshStream(XCONNECTION xconnection, MS_COMPONENT_TYPE comp_type);

SHIM_HDI2MS_COMPONENT_ENCODING  SHIM_ConvertEncTypeESDTypetoSHIM( UBYTE ESDType );

#ifdef SHIM_MEMORY_FRONDEND_SUPPORTED
/* Through this function Core will reghister a callback,
    which will be called based on EOF, BOF/Timeout notifcation. */
HDI_STATUS Shim2MS_RegisterIPEventCallback(XCONNECTION xconnection, IP_EVENTNFYCLBK callback);
#endif/*defined (SHIM_IP_HTTP_TS_PLAYBACK) || defined (IP_FRONTEND_SUPPORTED) || defined (SHIM_IP_OTT_PLAYBACK) || defined (SHIM_IP_HTTP_NONTS_PLAYBACK) || defined(SHIM_IP_UDP_VOD_PLAYBACK)*/

#ifdef IP_FRONTEND_SUPPORTED
HDI_STATUS Shim2MS_RegisterEventCallback(XCONNECTION xconnection, IP_EVENTNFYCLBK callback);
HDI_STATUS Shim2MS_IPSetParams(XCONNECTION xconnection, SHIM_IP_PARAM_TYPE type, SHIM_IP_PARAM *data);
#ifdef IP_VOD_SUPPORTED
HDI_STATUS Shim2MS_NotifyIPStreamingEvent(XCONNECTION xconnection, IP_STREAMING_EVENT_TYPE event);
#endif

#endif

#ifdef FUSION_PVR_PLAYBACK_SUPPORT
BOOLEAN IsFusionRecording(XCONNECTION xcon);
#endif


#endif

