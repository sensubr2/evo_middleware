/*****************************************************************************
*  Copyright (c) 2004  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : CMA-P
*  Task/Module Name    : SMP
*  File Name           : SMP_types.h
*  Author              : John Pocock
*  Originated          : Dec 09 2004 10:12
*
*  Description         : Defines all the new types required
*                        for the stream manager process
*
******************************************************************************
*
*  Last Modification
*  -------------------------------------------------------
*  $Revision: 1.35 $$Author: edwardsl $$Date: 2005/08/24 10:15:22 $
*
******************************************************************************/
#ifndef SMP_TYPES_H
#define SMP_TYPES_H

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif


#ifndef _in_array_
#define _in_array_
#endif

#ifndef _out_array_
#define _out_array_
#endif

#ifndef _in_out_array_
#define _in_out_array_
#endif

/* Used as default for statically defined IPC message payloads */
#define SMP_DEFAULT_IPC_MAX_PL_BUF                  (490)

/* Size constants local to SMP */
#define SMP_AUDIO_CLIP_TYPE_SIZE        (sizeof(SMP_AUDIO_CLIP_TYPE))
#define SMP_COMPONENT_STATUS_SIZE       (sizeof(SMP_COMPONENT_STATUS))
#define SMP_COMPONENT_TYPE_SIZE         (sizeof(SMP_COMPONENT_TYPE))
#define SMP_HANDLE_SIZE                 (sizeof(SMP_HANDLE))
#define SMP_SERVICE_MONITOR_TYPE_SIZE   (sizeof(SMP_SERVICE_MONITOR_TYPE))
#define SMP_SERVICE_STATUS_SIZE         (sizeof(SMP_SERVICE_STATUS))
#define SMP_STATUS_SIZE                 (sizeof(SMP_STATUS))
#define SMP_STREAM_COMPONENT_SIZE       (sizeof(SMP_STREAM_COMPONENT))
#define SMP_XC_MONITOR_TYPE_SIZE        (sizeof(SMP_XC_MONITOR_TYPE))
#define SMP_XC_POSITION_OFFSET_SIZE     (sizeof(SMP_XC_POSITION_OFFSET))
#define SMP_XC_RESOURCE_TYPE_SIZE       (sizeof(SMP_XC_RESOURCE_TYPE))
#define SMP_XC_STOP_MODE_SIZE           (sizeof(SMP_XC_STOP_MODE))
#define SMP_XC_STREAMING_STATUS_SIZE    (sizeof(SMP_XC_STREAMING_STATUS))
#define SMP_XC_TYPE_SIZE                (sizeof(SMP_XC_TYPE))
#define XNODE_SIZE                      (sizeof(XNODE))
#define ACTIVITY_ID_SIZE                (sizeof(ACTIVITY_ID))

/* Message IDs for CFG interface */
#define SMP_CFG_MSG_OFFSET                          (0x0F100000UL)
#define SMP_CFG_GET_PREFERRED_AUDIO_RECORD_LANGS    (SMP_CFG_MSG_OFFSET + 0x01)
#define SMP_CFG_GET_PREFERRED_SUBTITLE_RECORD_LANGS (SMP_CFG_MSG_OFFSET + 0x02)
#define SMP_CFG_SET_PREFERRED_AUDIO_RECORD_LANGS    (SMP_CFG_MSG_OFFSET + 0x03)
#define SMP_CFG_SET_PREFERRED_SUBTITLE_RECORD_LANGS (SMP_CFG_MSG_OFFSET + 0x04)

/* Message IDs for DEVICE interface */
#define SMP_DEVICE_MSG_OFFSET                       (0x0F200000UL)
#define SMP_DEVICE_REQUEST_OWNERSHIP                (SMP_DEVICE_MSG_OFFSET + 0x01)
#define SMP_DEVICE_RELEASE_OWNERSHIP                (SMP_DEVICE_MSG_OFFSET + 0x02)
#define SMP_DEVICE_RESOLVE_ID                       (SMP_DEVICE_MSG_OFFSET + 0x03)

#define SMP_DEVICE_NOTIFY_MSG_OFFSET                (0x0F210000UL)
#define SMP_DEVICE_NOTIFY_OWNERSHIP_STATUS          (SMP_DEVICE_NOTIFY_MSG_OFFSET + 0x01)

/* Message IDs for PTC interface */
#define SMP_PTC_MSG_OFFSET                          (0x0F300000UL)
#define SMP_PTC_MANUAL_TUNE                         (SMP_PTC_MSG_OFFSET + 0x01)
#define SMP_PTC_TUNE_MONITOR_REQUEST                (SMP_PTC_MSG_OFFSET + 0x02)
#define SMP_PTC_SIGNAL_MONITOR_REQUEST              (SMP_PTC_MSG_OFFSET + 0x03)

#define SMP_PTC_NOTIFY_MSG_OFFSET                   (0x0F310000UL)
#define SMP_PTC_NOTIFY_TUNE_REQUESTED               (SMP_PTC_NOTIFY_MSG_OFFSET + 0x01)
#define SMP_PTC_NOTIFY_TUNE_STATUS                  (SMP_PTC_NOTIFY_MSG_OFFSET + 0x02)
#define SMP_PTC_NOTIFY_SIGNAL_QUALITY               (SMP_PTC_NOTIFY_MSG_OFFSET + 0x03)

/* Message IDs for SERVICE interface */
#define SMP_SERVICE_MSG_OFFSET                      (0x0F400000UL)
#define SMP_SERVICE_MONITOR_REQUEST                 (SMP_SERVICE_MSG_OFFSET + 0x01)

#define SMP_SERVICE_NOTIFY_MSG_OFFSET               (0x0F410000UL)
#define SMP_SERVICE_NOTIFY_STATUS                   (SMP_SERVICE_MSG_OFFSET + 0x01)
#define SMP_SERVICE_NOTIFY_COMPONENT_STATUS         (SMP_SERVICE_MSG_OFFSET + 0x02)

/* Message IDs for XCONN interface */
#define SMP_XCONN_MSG_OFFSET                        (0x0F500000UL)
#define SMP_XCONN_CONFIGURE                         (SMP_XCONN_MSG_OFFSET + 0x01)
#define SMP_XCONN_DISCONNECT                        (SMP_XCONN_MSG_OFFSET + 0x02)
#define SMP_XCONN_RUN                               (SMP_XCONN_MSG_OFFSET + 0x03)
#define SMP_XCONN_STOP                              (SMP_XCONN_MSG_OFFSET + 0x04)
#define SMP_XCONN_COMPONENT_RUNNING                 (SMP_XCONN_MSG_OFFSET + 0x05)
#define SMP_XCONN_SET_POSITION                      (SMP_XCONN_MSG_OFFSET + 0x06)
#define SMP_XCONN_GET_POSITION                      (SMP_XCONN_MSG_OFFSET + 0x07)
#define SMP_XCONN_SET_SPEED                         (SMP_XCONN_MSG_OFFSET + 0x08)
#define SMP_XCONN_GET_XCONN_TYPE                    (SMP_XCONN_MSG_OFFSET + 0x09)
#define SMP_XCONN_IS_TYPE_POSSIBLE                  (SMP_XCONN_MSG_OFFSET + 0x0a)
#define SMP_XCONN_IS_SPEED_SUPPORTED                (SMP_XCONN_MSG_OFFSET + 0x0b)
#define SMP_XCONN_MONITOR_REQUEST                   (SMP_XCONN_MSG_OFFSET + 0x0c)

#define SMP_XCONN_NOTIFY_MSG_OFFSET                 (0x0F510000UL)
#define SMP_XCONN_NOTIFY_STATUS                     (SMP_XCONN_NOTIFY_MSG_OFFSET + 0x01)
#define SMP_XCONN_NOTIFY_STREAMING_STATUS           (SMP_XCONN_NOTIFY_MSG_OFFSET + 0x02)
#define SMP_XCONN_NOTIFY_SPEED                      (SMP_XCONN_NOTIFY_MSG_OFFSET + 0x03)
#define SMP_XCONN_NOTIFY_POSITION                   (SMP_XCONN_NOTIFY_MSG_OFFSET + 0x04)
#define SMP_XCONN_NOTIFY_RECORD_DATA                (SMP_XCONN_NOTIFY_MSG_OFFSET + 0x05)
#define SMP_XCONN_NOTIFY_SET_POSITION               (SMP_XCONN_NOTIFY_MSG_OFFSET + 0x06)
#define SMP_XCONN_NOTIFY_GET_POSITION               (SMP_XCONN_NOTIFY_MSG_OFFSET + 0x07)
#define SMP_XCONN_NOTIFY_SET_SPEED                  (SMP_XCONN_NOTIFY_MSG_OFFSET + 0x08)
#define SMP_XCONN_NOTIFY_EOF                        (SMP_XCONN_NOTIFY_MSG_OFFSET + 0x09)

/* Message IDs for API interface */
#define SMP_API_MSG_OFFSET                          (0x0F600000UL)
#define SMP_API_CURRENTSERVICESTATUS                (SMP_API_MSG_OFFSET + 0x0001)
#define SMP_API_ENABLECLOSEDCAPTIONINGINSERTION     (SMP_API_MSG_OFFSET + 0x0002)
#define SMP_API_GETAUDIOSTREAMDESC                  (SMP_API_MSG_OFFSET + 0x0003)
#define SMP_API_GETMUTESTATUS                       (SMP_API_MSG_OFFSET + 0x0004)
#define SMP_API_GETTUNERBYXCONNECTION               (SMP_API_MSG_OFFSET + 0x0005)
#define SMP_API_GETTUNERSTATUS                      (SMP_API_MSG_OFFSET + 0x0006)
#define SMP_API_GETTUNERACTIVE                      (SMP_API_MSG_OFFSET + 0x0007)
#define SMP_API_GETXCONNECTIONTYPE                  (SMP_API_MSG_OFFSET + 0x0008)
#define SMP_API_MANUALTUNE                          (SMP_API_MSG_OFFSET + 0x0009)
#define SMP_API_SETTUNERACTIVE                      (SMP_API_MSG_OFFSET + 0x000a)
#define SMP_API_GETNUMTUNERS                        (SMP_API_MSG_OFFSET + 0x000b)

#define SMP_API_NOTIFY_MSG_OFFSET                   (0x0F610000UL)

/* Message IDs for XPVR interface */
#define SMP_XPVR_MSG_OFFSET                         (0x0F700000UL)
#define SMP_XPVR_CONFIGLIVEVIEWING                  (SMP_XPVR_MSG_OFFSET + 0x0001)
#define SMP_XPVR_GETCURRENTSTREAM                   (SMP_XPVR_MSG_OFFSET + 0x0002)
#define SMP_XPVR_GETPROGRAMID                       (SMP_XPVR_MSG_OFFSET + 0x0003)
#define SMP_XPVR_GETXCONNCONNID                     (SMP_XPVR_MSG_OFFSET + 0x0004)
#define SMP_XPVR_STOPLIVEVIEWING                    (SMP_XPVR_MSG_OFFSET + 0x0005)
#define SMP_XPVR_GETPOSITION                        (SMP_XPVR_MSG_OFFSET + 0x0006)
#define SMP_XPVR_SETPOSITION                        (SMP_XPVR_MSG_OFFSET + 0x0007)
#define SMP_XPVR_GETSPEED                           (SMP_XPVR_MSG_OFFSET + 0x0008)
#define SMP_XPVR_SETSPEED                           (SMP_XPVR_MSG_OFFSET + 0x0009)
#define SMP_XPVR_STARTPLAY                          (SMP_XPVR_MSG_OFFSET + 0x000a)
#define SMP_XPVR_STOPPLAY                           (SMP_XPVR_MSG_OFFSET + 0x000b)
#define SMP_XPVR_STOPCURRENTRECORDING               (SMP_XPVR_MSG_OFFSET + 0x000c)

#define SMP_XPVR_NOTIFY_MSG_OFFSET                  (0x0F710000UL)

/* Message IDs for XCLIENT interface */
#define SMP_XCLIENT_MSG_OFFSET                      (0x0F800000UL)
#define SMP_XCLIENT_ADD                             (SMP_XCLIENT_MSG_OFFSET + 0x0001)
#define SMP_XCLIENT_OPEN                            (SMP_XCLIENT_MSG_OFFSET + 0x0002)
#define SMP_XCLIENT_SETPROPNUMBER                   (SMP_XCLIENT_MSG_OFFSET + 0x0003)

#define SMP_XCLIENT_NOTIFY_MSG_OFFSET               (0x0F810000UL)
#define SMP_XCLIENT_NOTIFY_CALLBACK                 (SMP_XCLIENT_NOTIFY_MSG_OFFSET + 0x01)

/* Message IDs for PRESENTATION interface */
#define SMP_PRESENTATION_MSG_OFFSET                 (0x0F900000UL)
#define SMP_PRESENTATION_GET_ZLIST                  (SMP_PRESENTATION_MSG_OFFSET + 0x0001)
#define SMP_PRESENTATION_SET_ZLIST                  (SMP_PRESENTATION_MSG_OFFSET + 0x0002)
#define SMP_PRESENTATION_GET_VIDEO_SRC_RESOLUTION   (SMP_PRESENTATION_MSG_OFFSET + 0x0003)
#define SMP_PRESENTATION_SET_VIDEO_INPUT_WINDOW     (SMP_PRESENTATION_MSG_OFFSET + 0x0004)
#define SMP_PRESENTATION_SET_VIDEO_OUTPUT_WINDOW    (SMP_PRESENTATION_MSG_OFFSET + 0x0005)
#define SMP_PRESENTATION_SET_BACKGROUND_COLOUR      (SMP_PRESENTATION_MSG_OFFSET + 0x0006)
#define SMP_PRESENTATION_GET_CANVAS_DIMENSIONS      (SMP_PRESENTATION_MSG_OFFSET + 0x0007)
#define SMP_PRESENTATION_PLAY_SOUND_CLIP            (SMP_PRESENTATION_MSG_OFFSET + 0x0008)
#define SMP_PRESENTATION_STOP_SOUND_CLIP            (SMP_PRESENTATION_MSG_OFFSET + 0x0009)
#define SMP_PRESENTATION_GET_CURRENT_XCONNECTION    (SMP_PRESENTATION_MSG_OFFSET + 0x000a)

/* Message IDs for XHNXPVR interface */
#define SMP_XHNPVR_MSG_OFFSET                      (0x0FA00000UL)
/* Following messages are implemented by server only */
#define SMP_XHNPVR_REQUESTPLAY                      (SMP_XHNPVR_MSG_OFFSET + 0x00000001)
#define SMP_XHNPVR_STARTPLAY                        (SMP_XHNPVR_MSG_OFFSET + 0x00000002)
#define SMP_XHNPVR_STOPPLAY                         (SMP_XHNPVR_MSG_OFFSET + 0x00000003)
#define SMP_XHNPVR_SETSPEED                         (SMP_XHNPVR_MSG_OFFSET + 0x00000004)
#define SMP_XHNPVR_SETPOSITION                      (SMP_XHNPVR_MSG_OFFSET + 0x00000005)
#define SMP_XHNPVR_REQUESTLIVEVIEWING               (SMP_XHNPVR_MSG_OFFSET + 0x00000006)
#define SMP_XHNPVR_STARTLIVEVIEWING                 (SMP_XHNPVR_MSG_OFFSET + 0x00000007)
#define SMP_XHNPVR_CONFIGLIVEVIEWING                (SMP_XHNPVR_MSG_OFFSET + 0x00000008)
#define SMP_XHNPVR_STOPLIVEVIEWING                  (SMP_XHNPVR_MSG_OFFSET + 0x00000009)

#define SMP_XHNPVR_NOTIFY_MSG_OFFSET                (0x0FA10000UL)
#define SMP_XHNPVR_NOTIFYACTIVITY                   (SMP_XHNPVR_NOTIFY_MSG_OFFSET + 0x00000001)
#define SMP_XHNPVR_NOTIFYLIVEACTIVITY               (SMP_XHNPVR_NOTIFY_MSG_OFFSET + 0x00000002)


/* SMP's interface defines */
#define iSMP_XCONN_INTERFACE_NAME                   "iSMP_XCONN"
#define iSMP_CFG_INTERFACE_NAME                     "iSMP_CFG"
#define iSMP_DEVICE_INTERFACE_NAME                  "iSMP_DEVICE"
#define iSMP_SERVICE_INTERFACE_NAME                 "iSMP_SERVICE"
#define iSMP_PTC_INTERFACE_NAME                     "iSMP_PTC"
#define iSMP_API_INTERFACE_NAME                     "iSMP_API"
#define iSMP_XPVR_INTERFACE_NAME                    "iSMP_XPVR"
#define iSMP_XCLIENT_INTERFACE_NAME                 "iSMP_XCLIENT"
#define iSMP_PRESENTATION_INTERFACE_NAME            "iSMP_PRESENTATION"
#define iSMP_XHNPVR_INTERFACE_NAME                  "iSMP_XHNPVR"


/* used in iSMP_PRESENTATION interface */
/* Value inferred from BlenderSurfaceZlistPositions struct */
#define SMP_MAX_ZLIST_LENGTH                        (32)

/* Stream Manager Process name */
#define SMP_PROCESS_NAME                            "SMP"

/* The IPC Component name used by the iSMP_XPVR interface */
#define SMP_XPVR_IPC_COMP_NAME                      "SMPXPVR"

#define SMP_DEFAULT_OUTPUT_BUFFER_SIZE              (256)

#define SMP_NUM_DEVICE_ALL                          (0x00)

/* Bit mask to be used with XCONNN monitor requests */
#define SMP_XCONN_INVALID_MASK                      (0x0000)
#define SMP_XCONN_LIVE_MASK                         (0x0001)
#define SMP_XCONN_RECORD_MASK                       (0x0002)
#define SMP_XCONN_PLAYBACK_MASK                     (0x0004)
#define SMP_XCONN_NULL_MASK                         (0x0008)

/* Number of handlers in list a */
#define SMP_NUM_HANDLERS(a) ( sizeof( a ) / sizeof( *a ) )
#define CHECK_FOR_BUFFER_OVERFLOW(A, B)

typedef uint32_t SMP_HANDLE;

typedef enum smp_status
{
    SMP_OK,
    SMP_NOT_OK,
    SMP_PARAMETER_ERROR,
    SMP_IPC_ERROR
} SMP_STATUS;

typedef enum smp_xc_monitor_type
{
    SMP_XC_MONITOR_STATUS,
    SMP_XC_MONITOR_STREAMING_STATUS,
    SMP_XC_MONITOR_SPEED,
    SMP_XC_MONITOR_POSITION,
    SMP_XC_MONITOR_RECORD_DATA,
    SMP_XC_MONITOR_DISABLE
} SMP_XC_MONITOR_TYPE;

typedef enum smp_xc_status
{
    SMP_XC_CREATED,
    SMP_XC_DESTROYED
} SMP_XC_STATUS;

typedef enum smp_xc_streaming_status
{
    SMP_XC_CONFIGURED,
    SMP_XC_RUNNING,
    SMP_XC_STOPPED,
    SMP_XC_DISCONNECTED
} SMP_XC_STREAMING_STATUS;

typedef enum smp_device_type
{
    SMP_DEVICE_UNKNOWN, /* Used in DEVICE ownership response if requested device type is invalid */
    SMP_DEVICE_DEMUX,
    SMP_DEVICE_DEMUX_TS_CHANNEL,
    SMP_DEVICE_DEMUX_SECTION_FILTER,
    SMP_DEVICE_DEMUX_FRAME_FILTER,
    SMP_DEVICE_DEMUX_TPID_FILTER,
    SMP_DEVICE_DEMUX_PIP_FILTER,
    SMP_DEVICE_DEMUX_CWP_FILTER,
    SMP_DEVICE_DEMUX_A3_ECM_FILTER,
    SMP_DEVICE_DEMUX_DESCRAMBLER,
    SMP_DEVICE_DEMUX_INPUT,
    SMP_DEVICE_DEMUX_OUTPUT,
    SMP_DEVICE_DEMUX_REMUX,
    SMP_DEVICE_VIDEO_DECODER,
    SMP_DEVICE_AUDIO_DECODER,
    SMP_DEVICE_CLOCK_SYNC
    /* SMP_DEVICE_TBD_ETC */
}SMP_DEVICE_TYPE;

typedef enum smp_device_ownership_status
{
    SMP_DEVICE_OWNERSHIP_RESERVED,
    SMP_DEVICE_OWNERSHIP_GRANTED,
    SMP_DEVICE_OWNERSHIP_DENIED,
    SMP_DEVICE_OWNERSHIP_REVOKED
} SMP_DEVICE_OWNERSHIP_STATUS;

typedef enum smp_service_monitor_type
{
    SMP_SERVICE_MONITOR_STATUS,
    SMP_SERVICE_MONITOR_COMPONENT_STATUS,
    SMP_SERVICE_MONITOR_DISABLE
} SMP_SERVICE_MONITOR_TYPE;

typedef enum smp_service_status
{
    SMP_SERVICE_STARTUP,
    SMP_SERVICE_AWAITING_SIGNAL_LOCK,
    SMP_SERVICE_NO_SIGNAL_LOCK,
    SMP_SERVICE_NO_SERVICE_SELECTED,
    SMP_SERVICE_AWAITING_SERVICE_INFORMATION,
    SMP_SERVICE_UNAVAILABLE,
    SMP_SERVICE_RUNNING
} SMP_SERVICE_STATUS;

typedef enum smp_component_status
{
    SMP_COMPONENT_NOT_RUNNING,
    SMP_COMPONENT_AWAITING_CW_VALID,
    SMP_COMPONENT_NOT_RUNNING_CA_WARN,
    SMP_COMPONENT_NOT_RUNNING_DEVICE_ERROR,
    SMP_COMPONENT_RUNNING
} SMP_COMPONENT_STATUS;

typedef enum smp_ptc_tune_monitor_type
{
    SMP_PTC_TUNE_MONITOR_REQUESTED,
    SMP_PTC_TUNE_MONITOR_STATUS,
    SMP_PTC_TUNE_MONITOR_DISABLE
} SMP_PTC_TUNE_MONITOR_TYPE;

typedef enum smp_ptc_signal_monitor_type
{
    SMP_PTC_SIGNAL_MONITOR_QUALITY,
    SMP_PTC_SIGNAL_MONITOR_DISABLE
} SMP_PTC_SIGNAL_MONITOR_TYPE;

typedef enum smp_ptc_tune_status
{
    SMP_PTC_TUNE_OK,
    SMP_PTC_TUNE_ERROR
} SMP_PTC_TUNE_STATUS;

typedef enum smp_xc_resource_type
{
    SMP_XC_RESOURCE_TYPE_UNSPECIFIED,
    SMP_XC_RESOURCE_TYPE_TUNER,
    SMP_XC_RESOURCE_RESERVED_XCONNECTION
} SMP_XC_RESOURCE_TYPE;

typedef enum smp_xc_type
{
    SMP_XC_LIVE_VIEWING,
    SMP_XC_RECORD,
    SMP_XC_PLAYBACK,
    SMP_XC_NULL_CONSUMER,
    SMP_XC_PLAYBACK_TO_NETWORK,
    SMP_XC_LIVE_TO_NETWORK,
    SMP_XC_NETWORK_VIEWING
} SMP_XC_TYPE;

typedef enum smp_xc_stop_mode
{
    SMP_XC_STOP_MODE_DEFAULT,
    SMP_XC_STOP_MODE_FREEZE,
    SMP_XC_STOP_MODE_BLACK
} SMP_XC_STOP_MODE;

typedef enum smp_component_type
{
    SMP_COMPONENT_VIDEO,
    SMP_COMPONENT_AUDIO,
    SMP_COMPONENT_SUBTITLE,
    SMP_COMPONENT_TELETEXT,
    SMP_COMPONENT_PCR,
    SMP_COMPONENT_DATA,
    SMP_COMPONENT_DSMCC,
    SMP_COMPONENT_PRIVATE_TRIGGER,
    SMP_COMPONENT_PRIMARY
} SMP_COMPONENT_TYPE;

/* TBD - multiple audio? */
typedef uint32_t SMP_COMPONENT_SUB_TYPE;

typedef struct smp_stream_component
{
    SMP_COMPONENT_TYPE      component_type;
    SMP_COMPONENT_SUB_TYPE  component_subtype;
}SMP_STREAM_COMPONENT;

typedef enum smp_xconn_config_status
{
    SMP_XC_CONFIG_STATUS_OKAY = 0,
    SMP_XC_CONFIG_STATUS_ERROR_DEVICES_UNAVAILABLE,
    SMP_XC_CONFIG_STATUS_ERROR_FILE_FAILED,
    SMP_XC_CONFIG_STATUS_ERROR_UNKNOWN,
    SMP_XC_CONFIG_STATUS_ERROR_NO_DISK_SPACE,
    SMP_XC_CONFIG_STATUS_ERROR_CA,
    SMP_XC_CONFIG_STATUS_WARNING = 80,
    SMP_XC_CONFIG_STATUS_WARN_PENDING,
    SMP_XC_CONFIG_STATUS_WARN_TUNE_FAILED,
    SMP_XC_CONFIG_STATUS_WARN_SERVICE_NON_AVAILABLE,
    SMP_XC_CONFIG_STATUS_WARN_SERVICE_FAILED,
    SMP_XC_CONFIG_STATUS_WARN_PROGRAM_FAILED,
    SMP_XC_CONFIG_STATUS_WARN_STREAM_FAILED,
    SMP_XC_CONFIG_STATUS_WARN_CA,
    SMP_XC_CONFIG_STATUS_WARN_SYSTEM_SIGNAL_LOSS,
    SMP_XC_CONFIG_STATUS_WARN_SVL_FAILURE,
    SMP_XC_CONFIG_STATUS_WARN_SVL_INDEX_FAILURE,
    SMP_XC_CONFIG_STATUS_WARN_REALIZE_FAILURE
} SMP_XC_CONFIG_STATUS;

typedef enum smp_xc_run_status
{
    SMP_XC_RUN_STATUS_OKAY = 0,
    SMP_XC_RUN_STATUS_ERROR_UNKNOWN,
    SMP_XC_RUN_STATUS_ERROR_NO_DISK_SPACE,
    SMP_XC_RUN_STATUS_ERROR_PROGRAM_FAILED,
    SMP_XC_RUN_STATUS_ERROR_STREAM_FAILED,
    SMP_XC_RUN_STATUS_ERROR_CA,
    SMP_XC_RUN_STATUS_ERROR_FILE_FAILED,
    SMP_XC_RUN_STATUS_WARNING = 80,
    SMP_XC_RUN_STATUS_WARN_CA
} SMP_XC_RUN_STATUS;

typedef enum smp_xc_stop_status
{
    SMP_XC_STOP_STATUS_OKAY = 0,
    SMP_XC_STOP_STATUS_ERROR_UNABLE_TO_STOP,
    SMP_XC_STOP_STATUS_ERROR_UNKNOWN,
    SMP_XC_STOP_STATUS_ERROR_FILE_FAILED,
    SMP_XC_STOP_STATUS_ERROR_NO_DISK_SPACE,
    SMP_XC_STOP_STATUS_ERROR_CA,
    SMP_XC_STOP_STATUS_WARNING = 80,
    SMP_XC_STOP_STATUS_WARN_TUNE_FAILED,
    SMP_XC_STOP_STATUS_WARN_SERVICE_FAILED,
    SMP_XC_STOP_STATUS_WARN_SERVICE_NON_AVAILABLE,
    SMP_XC_STOP_STATUS_WARN_PROGRAM_FAILED,
    SMP_XC_STOP_STATUS_WARN_STREAM_FAILED,
    SMP_XC_STOP_STATUS_WARN_UNKNOWN,
    SMP_XC_STOP_STATUS_WARN_CA,
    SMP_XC_STOP_STATUS_WARN_SYSTEM_SIGNAL_LOSS
} SMP_XC_STOP_STATUS;

typedef enum smp_xc_disconnect_status
{
    SMP_XC_DISCONNECT_STATUS_OKAY = 0,
    SMP_XC_DISCONNECT_STATUS_WARN_UNKNOWN,
    SMP_XC_DISCONNECT_STATUS_ERROR_UNKNOWN
} SMP_XC_DISCONNECT_STATUS;

typedef enum smp_xc_eof
{
    SMP_XC_EOF_BEGINNING,
    SMP_XC_EOF_END
} SMP_XC_EOF;

typedef enum smp_xc_position_offset
{
    SMP_XC_POSITION_OFFSET_START,
    SMP_XC_POSITION_OFFSET_END,
    SMP_XC_POSITION_OFFSET_CURRENT
} SMP_XC_POSITION_OFFSET;

typedef enum smp_audio_clip_type
{
    /* Not all platforms support all these values. */
    SMP_AUDIO_CLIP_TYPE_MPEG1_PES = 0,
    SMP_AUDIO_CLIP_TYPE_MPEG2_PES = 1,
    SMP_AUDIO_CLIP_TYPE_LPCM_PES  = 2,
    SMP_AUDIO_CLIP_TYPE_PCM_RAW_48KHZ_STEREO_16BIT_SIMSBF = 3
} SMP_AUDIO_CLIP_TYPE;

/* XNODE and ACTIVITY_ID definitions - used in XHNPVR interface */
#define XNODE_MAX_LENGTH            (32)
typedef struct xnode
{
    char node_str[XNODE_MAX_LENGTH];
}XNODE;

#define ACTIVITY_ID_INVALID     ((ACTIVITY_ID) 0)
typedef  uint32_t ACTIVITY_ID;

#endif /* SMP_TYPES_H */
