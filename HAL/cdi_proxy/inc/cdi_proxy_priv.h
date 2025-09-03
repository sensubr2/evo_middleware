#ifndef _CDI_PROXY_PRIVATE_H_
#define _CDI_PROXY_PRIVATE_H_
/*****************************************************************************
*  Copyright (c) 2004  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    
*  Task/Module Name    :    
*  File Name           :    cdi_proxy_priv.h
*  Author              :    Sajith Kumar
*  Creation Date       :    May 2007
*
*  Description         :    CDI-proxy private data structure.
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.0  $$Author:   ravis  $$Date:   Nov 10 2006 13:20:06  $
*
******************************************************************************/
/* 
CQ=>ULive00677406 => CDI Proxy support for notifying a client when other client  performs an interested ioctl operation v1.28 
CQ=>ULive00874945 - Compilation warnings Removal in cdi_proxy component - v1.29 
CQ=>ULive00879299-Enhancments required to Support Issue 15 drivers v1.30
CQ=>ULive00981777-compilation compatible for latest CDI includes v1.31
CQ=>ULive01149800 - Support for auto activating the events for specific devices v1.32
CQ=>ULive01506569-Transcoding support in CDI Proxy CI_006
CQ=>ULive02249862 - Video decoder capabilities v5 support needed CI_0010
*/



/*****************************************************************************
 *  INCLUDES                                                                 *
 *****************************************************************************/

#include <string.h>
#include <stdbool.h>
#include <semaphore.h>
#include <fcntl.h>

#include <sys/select.h> /* for mkfifo */
#include <sys/types.h> /* for mkfifo */
#include <sys/stat.h> /* for mkfifo */
#include <string.h>
#include <errno.h>
#include <unistd.h>

#include "audiodecoder.h"
#include "clocksync.h"
#define PTS   VIDEO_PTS /* CQ-148249 */
#include "videodecoder.h"
#undef PTS
#include "demuxcommon.h"
#include "demuxremux.h"
#include "cdi_proxy.h"
#include "tuner.h"
#include "lnb.h"
#include "ipfrontend.h"
#include "drvcfg.h"
#include "drvinit.h"
#include "videoencoder.h"
#include "audioencoder.h"
#include "muxer.h"
#include "transcodeoutput.h"
#include "ucos.h"
#ifdef FEATURE_USB_CAM
#include "dvbcicontroller.h"
#endif

#define CDI_ISSUE_6        6
#define CDI_ISSUE_15    15

/* Defined the the following parameters temporarily until the Feature diversity modifications are stabilized -CQ 275901 */

#ifndef MAX_NUM_AV_DECODERS
#define MAX_NUM_AV_DECODERS   1
#endif

#ifndef MAX_NUM_CLOCKSYNCS
#define MAX_NUM_CLOCKSYNCS    1
#endif

#ifndef MAX_NUM_REMUXES
#define MAX_NUM_REMUXES          3
#endif

#ifndef MAX_FRONTEND_DEVICES
#define MAX_FRONTEND_DEVICES  3
#endif

#ifndef MAX_LNB_DEVICES
#define MAX_LNB_DEVICES   2
#endif

#ifndef MAX_NUM_AV_ENCODERS
#define  MAX_NUM_AV_ENCODERS  2
#endif

#ifndef MAX_NUM_MUXERS
#define MAX_NUM_MUXERS   2
#endif

#ifndef MAX_NUM_TRANSCODE_OUTPUT_BUFFERS
#define MAX_NUM_TRANSCODE_OUTPUT_BUFFERS  2
#endif

#define CDIP_MAX_DEVICES ((2*MAX_NUM_AV_DECODERS)+MAX_NUM_CLOCKSYNCS+MAX_NUM_REMUXES+MAX_FRONTEND_DEVICES+MAX_LNB_DEVICES\
                                                +(2 *MAX_NUM_AV_ENCODERS) + MAX_NUM_MUXERS + MAX_NUM_TRANSCODE_OUTPUT_BUFFERS)
                                                
#define CDIP_MAX_CLIENTS (16)
#define MAX_IOCTLS_REGISTERED  2 

#define CONSTRUCT_CDIP_HANDLE(x,y) ( (((++uniqid)&0xFFFFF)<<12) | ((x&0xFF)<<4) | (y&0x0F) )
#define DECONSTRUCT_CDIP_HANDLE(i,x,y) { x = ((i&0xFF0)>>4); y = (i&0x0F); }

#define CDI_PROXY_PRIORITY        (184)
#define CDI_PROXY_STACK_SIZE    (2*K)

#define CDI_PROXY_TASK_DELAY            50
#define CDIP_POLL_TIMEOUT                -1 /* this is a blocking call till any interrup */
#define CDIP_SEM_INIT                1

#define MAX_DEVICE_STATES            32 /* This can be increased if there are more state of a device. */
#define DEVICE_IOCTL_LIST_END        -1
#define DEVICE_EVENT_LIST_END        -1
#define DEVICE_RETAIN_STATE        -1

#define MAX_NUMBER_OF_CMD_SUPPORTED 2

#define DEFAULT_PIPE_SIZE (4096*16*2)   /* Pipe default size */

typedef enum video_encoding_types
{
    FORMAT_MPEG1 = 0,
    FORMAT_MPEG2,
    FORMAT_MPEG4_AVC,
    FORMAT_VC1,
    FORMAT_MPEGH_AVC,
    FORMAT_YUV422,
    FORMAT_YUV420,
    MAX_ENCODING_FORMATS    
}VIDEO_FORMAT;

/* This will hold the device state information for the corresponding IOCTL for 
    that device. */
typedef struct DEVICE_IOCTL_STATE
{
    int        devIoctlType;/* This will contain the IOCTL type. */
    unsigned long devCurState;/* This will contain the corresponding state of the device. for running that IOCTL. */
    unsigned long nextState;/* Next state of the device after performing this IOCTL. */
}device_ioctl_state;

/* This will hold the device event state information where for each of 
    event the corresponding state will be matained. */
typedef struct DEVICE_EVENT_STATE
{
    unsigned long devEventType;
    unsigned long devNextState;
}device_event_state;


typedef struct DEVICE_STATE_LIST
{
    DEVICE_TYPE devType;
    device_ioctl_state    deviceIoctlState[MAX_DEVICE_STATES];
}device_state_list;

/* This will hold device type to device event and state information. */
typedef struct DEVICE_EVENT_STATE_LIST
{
    DEVICE_TYPE devType;
    device_event_state deviceEventState[MAX_DEVICE_STATES];
}device_event_state_list;

/* This structure will be used by cdi proxy to retrieve the information of the 
    device which is supported by CDI proxy. */
typedef struct PROXY_DEVICE_TABLE
{
    char        *devName; /* This will contain the device name. */
    DEVICE_TYPE devType;/* This reprsent type of the device. */
    int            devSubEvtIoctl;/* This will be set with the device subscribe event ioctl value. */
    int         devGetEvtIoctl;/* This will be set with the device get event ioctl value. */
    int         devVersionIoctl;/*This will be set with  the version ioctl. */
    int         devCapsIoctl;/* This will be set with the device caps ioctl value*/
    BOOLEAN     devStateCheck;/* Perform Device State Check if this flag is set. */
}proxy_device_table;

typedef struct {
    fp_DEVICE_EVENT_HANDLER handler;
    int                     oflag;
    int                     events;
    int                     event_mask; /* This will maintain the event information. */
    bool                    getEventRequest;/* This will be set if there is a event request. */
    int                     used;
    int                     h_device;
    void                    *p_user_data;/* This is used for client data. */
    bool                    auto_activate_events;
} smp_cdip_client_t;

/* the prototype for callback from CDI Proxy */
typedef void (*cdip_notify) (int h_device, unsigned int requested_ioctl );


typedef struct NtyClientIoctlStruct
{
    unsigned long ioctl_reqd[MAX_IOCTLS_REGISTERED];  /* The ioctl which has to be subscribed is stored here */
    cdip_notify     notify_ioctl_request[MAX_IOCTLS_REGISTERED]; /* the call back registered for the ioctl is stored here */
}smp_client_ioctl_t;


typedef struct {
    uint32_t            dev_hash;
    DEVICE_TYPE         type;
    int                 events;
    int                 fd;
    int                 oflag;
    int                 refs; /* counts how many clients are used */
    sem_t               sem;
    unsigned long          subEventIoctl;/* this will be set with the subscribe event ioctl if it exist. */    
    unsigned long        getEventIoctl;/* this will be filled with the get event ioctl if it exist. */
    unsigned long       devVersionIoctl;/*This will be set with  the version ioctl. */
    unsigned long       devCapsIoctl;/* This will be set with the device caps ioctl value*/
    smp_client_ioctl_t    ntyClientIoctls[CDIP_MAX_CLIENTS];
    uint32_t            versionInfo;
    void                *capsInfo;
    unsigned long        dev_State;/* This will set the device state. */
    smp_cdip_client_t   clients[CDIP_MAX_CLIENTS];
} smp_cdip_device_t;

/* An entry should be made in this array if the device is required to be 
    supported by CDI Proxy. if the entry is not there in this then the open for 
    that device will return failure. if there is no supporting subscribe event 
    ioctl and get event ioctl thouse should be set to -1. */
/* If there is no support for GET_CAPS and GET_VERSIONS,then set those fields to -1*/    
proxy_device_table proxyDeviceTable[] = {
    {"tuner",DEVICE_FRONT_END_SAT,TUNER_SUBSCRIBE_EVENTS,TUNER_GET_EVENTS,-1,-1,FALSE},
    {"lnb",DEVICE_LNB,-1,-1,-1,-1,FALSE},
    {"audiodecoder",DEVICE_AUDIO_DECODER,AUDIO_DECODER_SUBSCRIBE_EVENTS,AUDIO_DECODER_GET_EVENTS,AUDIO_DECODER_GET_CAPS_EX_VERSIONS,AUDIO_DECODER_GET_CAPS_EX,FALSE},
    {"videodecoder",DEVICE_VIDEO_DECODER,VIDEO_DECODER_SUBSCRIBE_EVENTS,VIDEO_DECODER_GET_EVENTS,VIDEO_DECODER_GET_CAPS_EX_VERSIONS,VIDEO_DECODER_GET_CAPS_EX,FALSE},
#if (SHIM_CONFIG_CDI_ISSUE == CDI_ISSUE_15)
    {"clocksync",DEVICE_CLOCK_SYNC,CLOCK_SYNC_SUBSCRIBE_EVENTS,CLOCK_SYNC_GET_EVENTS,CLOCK_SYNC_GET_CAPS_EX_VERSIONS,CLOCK_SYNC_GET_CAPS_EX,FALSE},
    {"remux",DEVICE_DEMUX_REMUX,-1,-1,-1,DEMUX_REMUX_GET_CAPS,FALSE},
#else
    {"clocksync",DEVICE_CLOCK_SYNC,CLOCK_SYNC_SUBSCRIBE_EVENTS,CLOCK_SYNC_GET_EVENTS,-1,-1,FALSE},
    {"remux",DEVICE_DEMUX_REMUX,-1,-1,-1,-1,FALSE},
#endif /* (SHIM_CONFIG_CDI_ISSUE == CDI_ISSUE_15) */
    {"ipfrontend",DEVICE_FRONT_END_IP,-1,-1,-1,-1,FALSE},
    {"videoencoder",DEVICE_VIDEO_ENCODER,VIDEO_ENCODER_SUBSCRIBE_EVENTS,VIDEO_ENCODER_GET_EVENTS,VIDEO_ENCODER_GET_CAPS_EX_VERSIONS,VIDEO_ENCODER_GET_CAPS_EX,FALSE},
    {"audioencoder",DEVICE_AUDIO_ENCODER,AUDIO_ENCODER_SUBSCRIBE_EVENTS,AUDIO_ENCODER_GET_EVENTS,AUDIO_ENCODER_GET_CAPS_EX_VERSIONS,AUDIO_ENCODER_GET_CAPS_EX,FALSE},
    {"muxer",DEVICE_MUXER,MUXER_SUBSCRIBE_EVENTS,MUXER_GET_EVENTS,MUXER_GET_CAPS_EX_VERSIONS,MUXER_GET_CAPS_EX,FALSE},
    {"transcodeoutput",DEVICE_TRANSCODE_OUTPUT_BUFFER,TRANSCODE_OUTPUT_SUBSCRIBE_EVENTS,TRANSCODE_OUTPUT_GET_EVENTS,TRANSCODE_OUTPUT_GET_CAPS_EX_VERSIONS,TRANSCODE_OUTPUT_GET_CAPS_EX,FALSE},
    {"contiguousmemory",DEVICE_CMD_BUFFER,-1,-1,-1,-1,FALSE},
#ifdef FEATURE_USB_CAM
    {"dvbcicontroller",DEVICE_DVBCI_CONTROLLER,DVBCICONTROLLER_SUBSCRIBE_EVENTS,DVBCICONTROLLER_GET_EVENTS,DVBCICONTROLLER_GET_CAPS_EX_VERSIONS,DVBCICONTROLLER_GET_CAPS_EX,FALSE},
#endif
    {"pesdatattml",DEVICE_SUBTITLE_FIFO,-1,-1,-1,-1,FALSE}
};


device_state_list deviceStateList[] = {
        {DEVICE_FRONT_END_SAT,  
          {{TUNER_GET_CAPS,DEVICE_OPEN,DEVICE_RETAIN_STATE},  
          {TUNER_GET_MODES,DEVICE_OPEN,DEVICE_RETAIN_STATE},
          {TUNER_GET_CONNECTION_IDS,DEVICE_OPEN,DEVICE_RETAIN_STATE},
          {TUNER_ATTACH_LNB,DEVICE_OPEN,DEVICE_RETAIN_STATE},
/*          TUNER_GET_SCAN_CAPS,DEVICE_OPEN,DEVICE_RETAIN_STATE, */
          {TUNER_GET_STATUS,DEVICE_OPEN,DEVICE_RETAIN_STATE},
          {TUNER_SUBSCRIBE_EVENTS,DEVICE_OPEN,DEVICE_RETAIN_STATE},
          {TUNER_GET_EVENTS, DEVICE_OPEN,  DEVICE_RETAIN_STATE},
          {TUNER_TUNE,DEVICE_OPEN,DEVICE_RETAIN_STATE},

#if 0          
          (DEVICE_LOCKED | DEVICE_NOT_LOCKED |
            DEVICE_DEMOD_LOCKED| DEVICE_DEMOD_NOT_LOCKED |
            DEVICE_SYNC_LOCKED|DEVICE_SYNC_NOT_LOCKED),
#endif      
          {DEVICE_IOCTL_LIST_END,DEVICE_RETAIN_STATE,DEVICE_RETAIN_STATE}
        
}}
,

    {DEVICE_LNB,
      {{LNB_GET_CAPS,DEVICE_OPEN,DEVICE_RETAIN_STATE},
      {LNB_CONFIGURE,DEVICE_OPEN,DEVICE_RETAIN_STATE},
      {LNB_POWER_CONTROL,DEVICE_OPEN,DEVICE_RETAIN_STATE},
      {LNB_SET_SAT_POSITION,DEVICE_OPEN,DEVICE_RETAIN_STATE},
      {DEVICE_IOCTL_LIST_END,DEVICE_RETAIN_STATE,DEVICE_RETAIN_STATE}}
    },

    /* Device state for the corresponding ioctl of Audio Device. */
    {DEVICE_AUDIO_DECODER, 
    /* IOCTL's which change the state. */
    {{AUDIO_DECODER_CONFIGURE_EX,DEVICE_OPEN,DEVICE_STOPPED},
    {AUDIO_DECODER_CONFIGURE_EX,DEVICE_STOPPED,DEVICE_RETAIN_STATE},
    {AUDIO_DECODER_CONFIGURE_EX3,DEVICE_STOPPED,DEVICE_RETAIN_STATE},
    {AUDIO_DECODER_START,DEVICE_STOPPED,DEVICE_DECODING},
    {AUDIO_DECODER_START,DEVICE_STOPPED_TONE,DEVICE_DECODING_TONE},
    {AUDIO_DECODER_START_TONE,DEVICE_STOPPED,DEVICE_STOPPED_TONE},
    {AUDIO_DECODER_START_TONE,DEVICE_DECODING,DEVICE_DECODING_TONE},
    {AUDIO_DECODER_STOP_TONE,DEVICE_DECODING_TONE,DEVICE_DECODING},
    {AUDIO_DECODER_STOP_TONE,DEVICE_STOPPED_TONE,DEVICE_STOPPED},
    {AUDIO_DECODER_STOP,DEVICE_DECODING,DEVICE_STOPPED},
       {AUDIO_DECODER_STOP,DEVICE_DECODING_TONE,DEVICE_STOPPED_TONE},
       {AUDIO_DECODER_STOP,DEVICE_STOPPED_TONE,DEVICE_RETAIN_STATE},

    {AUDIO_DECODER_SUBSCRIBE_EVENTS,~DEVICE_CLOSED,DEVICE_RETAIN_STATE},
    {AUDIO_DECODER_GET_EVENTS,~DEVICE_CLOSED, DEVICE_RETAIN_STATE},
       

       {AUDIO_DECODER_SUBSCRIBE_EVENTS,~DEVICE_CLOSED,DEVICE_RETAIN_STATE},
    {AUDIO_DECODER_GET_CLOCK_SYNC_CONNECTION_IDS, DEVICE_OPEN, DEVICE_RETAIN_STATE},
    {AUDIO_DECODER_GET_SOURCE_CONNECTION_NAME,DEVICE_OPEN,DEVICE_RETAIN_STATE},
    {AUDIO_DECODER_GET_CAPS_EX_VERSIONS,~DEVICE_CLOSED, DEVICE_RETAIN_STATE},
    {AUDIO_DECODER_GET_CAPS_EX,~DEVICE_CLOSED, DEVICE_RETAIN_STATE},
    {AUDIO_DECODER_CONFIGURE_EX,DEVICE_STOPPED_TONE,DEVICE_RETAIN_STATE},
    {AUDIO_DECODER_CONFIGURE_EX3,DEVICE_STOPPED_TONE,DEVICE_RETAIN_STATE},
    {AUDIO_DECODER_ATTACH_CLOCK_SYNC, (DEVICE_OPEN|DEVICE_STOPPED|DEVICE_STOPPED_TONE), DEVICE_RETAIN_STATE},
    {AUDIO_DECODER_GET_RATE_BUFFER_STATE,(DEVICE_STOPPED|DEVICE_DECODING|DEVICE_DECODING_TONE | DEVICE_STOPPED_TONE),DEVICE_RETAIN_STATE},
    {AUDIO_DECODER_FLUSH_RATE_BUFFER,(DEVICE_STOPPED|DEVICE_STOPPED_TONE),DEVICE_RETAIN_STATE},
    {AUDIO_DECODER_PACKET_LIST_READY,(DEVICE_STOPPED|DEVICE_STOPPED_TONE),DEVICE_RETAIN_STATE},

    {AUDIO_DECODER_SET_LOW_THRESHOLD,(DEVICE_STOPPED|DEVICE_DECODING|DEVICE_STOPPED_TONE | DEVICE_DECODING_TONE ),DEVICE_RETAIN_STATE},
    {AUDIO_DECODER_HEAVY_COMPRESSION_MODE_CONTROL,(DEVICE_STOPPED|DEVICE_DECODING|DEVICE_STOPPED_TONE | DEVICE_DECODING_TONE),DEVICE_RETAIN_STATE},
    {AUDIO_DECODER_DYNAMIC_RANGE_CONTROL,(DEVICE_STOPPED|DEVICE_DECODING|DEVICE_STOPPED_TONE | DEVICE_DECODING_TONE),DEVICE_RETAIN_STATE},
    {AUDIO_DECODER_DYNAMIC_RANGE_CONFIGURE,(DEVICE_STOPPED|DEVICE_DECODING|DEVICE_STOPPED_TONE | DEVICE_DECODING_TONE),DEVICE_RETAIN_STATE},
    {AUDIO_DECODER_DIALOG_NORMALIZATION_CONTROL,(DEVICE_STOPPED|DEVICE_DECODING|DEVICE_STOPPED_TONE | DEVICE_DECODING_TONE),DEVICE_RETAIN_STATE},
/*    AUDIO_DECODER_SET_SYNC_OFFSET,(DEVICE_STOPPED|DEVICE_DECODING|DEVICE_STOPPED_TONE | DEVICE_DECODING_TONE),DEVICE_RETAIN_STATE, Current header file is not supporting. */
       {DEVICE_IOCTL_LIST_END,DEVICE_RETAIN_STATE,DEVICE_RETAIN_STATE}}
    },
    
    /* Device state for the corresponding ioctl of Video Device. */    
    {DEVICE_VIDEO_DECODER,
    {{VIDEO_DECODER_CONFIGURE_EX,DEVICE_OPEN,DEVICE_STOPPED},
    {VIDEO_DECODER_CONFIGURE_EX2,DEVICE_OPEN,DEVICE_STOPPED},
    {VIDEO_DECODER_STEP,DEVICE_STOPPED,DEVICE_STEP_DECODING},
    {VIDEO_DECODER_START,DEVICE_STOPPED,DEVICE_DECODING},
    {VIDEO_DECODER_STOP,(DEVICE_DECODING|DEVICE_STEP_DECODING),DEVICE_STOPPED},
    /* Events which change the state. */
    {VIDEO_DECODER_EVENT_UNRECOVERABLE_ERROR,(DEVICE_DECODING|DEVICE_STEP_DECODING),DEVICE_STOPPED},
    {VIDEO_DECODER_EVENT_FRAME_PRESENTED,DEVICE_STEP_DECODING,DEVICE_STOPPED},

    {VIDEO_DECODER_SUBSCRIBE_EVENTS,~DEVICE_CLOSED, DEVICE_RETAIN_STATE},
    {VIDEO_DECODER_GET_CLOCK_SYNC_CONNECTION_IDS,DEVICE_OPEN,DEVICE_RETAIN_STATE},
    {VIDEO_DECODER_ATTACH_CLOCK_SYNC, DEVICE_OPEN,DEVICE_RETAIN_STATE},
    {VIDEO_DECODER_GET_CAPS_EX_VERSIONS,DEVICE_OPEN,DEVICE_RETAIN_STATE},
    {VIDEO_DECODER_GET_CAPS_EX,DEVICE_OPEN,DEVICE_RETAIN_STATE},
    {VIDEO_DECODER_GET_SOURCE_CONNECTION_NAME,DEVICE_OPEN,DEVICE_RETAIN_STATE},

    {VIDEO_DECODER_SUBSCRIBE_EVENTS,~DEVICE_CLOSED,DEVICE_RETAIN_STATE},
    {VIDEO_DECODER_GET_EVENTS,~DEVICE_CLOSED, DEVICE_RETAIN_STATE},

    {VIDEO_DECODER_GET_RATE_BUFFER_STATE,(DEVICE_STOPPED|DEVICE_DECODING),DEVICE_RETAIN_STATE},
    {VIDEO_DECODER_FLUSH_RATE_BUFFER,DEVICE_STOPPED,DEVICE_RETAIN_STATE},
    {VIDEO_DECODER_SET_LOW_THRESHOLD,(DEVICE_STOPPED|DEVICE_DECODING),DEVICE_RETAIN_STATE},
    {VIDEO_DECODER_SET_DISPLAY_SPEED,(DEVICE_STOPPED|DEVICE_DECODING),DEVICE_RETAIN_STATE},
    {VIDEO_DECODER_SET_DECODING_MODE,(DEVICE_STOPPED|DEVICE_DECODING),DEVICE_RETAIN_STATE},
    {VIDEO_DECODER_GET_TIMECODE,(DEVICE_STOPPED|DEVICE_DECODING|DEVICE_STEP_DECODING),DEVICE_RETAIN_STATE},
    {VIDEO_DECODER_INJECTION_DISCONTINUITY,(DEVICE_STOPPED|DEVICE_DECODING),DEVICE_RETAIN_STATE},
    {VIDEO_DECODER_ATTACH_CLOCK_SYNC,(DEVICE_OPEN|DEVICE_STOPPED),DEVICE_RETAIN_STATE},
    {VIDEO_DECODER_CONFIGURE_EX,DEVICE_STOPPED,DEVICE_RETAIN_STATE},
    {VIDEO_DECODER_CONFIGURE_EX2,DEVICE_STOPPED,DEVICE_RETAIN_STATE},
    {VIDEO_DECODER_PACKET_LIST_READY,(DEVICE_STOPPED|DEVICE_DECODING|DEVICE_STEP_DECODING),DEVICE_RETAIN_STATE},
    {VIDEO_DECODER_GET_USER_DATA,(DEVICE_STOPPED|DEVICE_DECODING|DEVICE_STEP_DECODING),DEVICE_RETAIN_STATE},
    {VIDEO_DECODER_GET_PARAMETERS_EX,(DEVICE_STOPPED|DEVICE_DECODING|DEVICE_STEP_DECODING),DEVICE_RETAIN_STATE},

    {VIDEO_DECODER_GET_PARAMETERS,(DEVICE_STOPPED|DEVICE_DECODING|DEVICE_STEP_DECODING),DEVICE_RETAIN_STATE},
    {VIDEO_DECODER_STOP,DEVICE_STOPPED,DEVICE_RETAIN_STATE},

       {DEVICE_IOCTL_LIST_END,DEVICE_RETAIN_STATE,DEVICE_RETAIN_STATE}}    
    },
#ifdef FEATURE_USB_CAM
    /* Device state for the corresponding ioctl of Dvbci Controller Device. */    
    {DEVICE_DVBCI_CONTROLLER,
    {{DVBCICONTROLLER_GET_CAPS_EX_VERSIONS,DEVICE_OPEN,DEVICE_RETAIN_STATE},
    {DVBCICONTROLLER_GET_CAPS_EX,DEVICE_OPEN,DEVICE_RETAIN_STATE},
    {DVBCICONTROLLER_GET_SOURCE_CONNECTION_NAME,DEVICE_OPEN,DEVICE_RETAIN_STATE},
    {DVBCICONTROLLER_ATTACH_SOURCE,DEVICE_OPEN,DEVICE_SOURCE_ATTACHED},
    {DVBCICONTROLLER_BUFFER_CONFIGURE,DEVICE_SOURCE_ATTACHED,DEVICE_EMPTY},
    {DVBCICONTROLLER_INPUT_CHUNK_LIST_READY,DEVICE_EMPTY,DEVICE_PUSHING},
    {DVBCICONTROLLER_SUBSCRIBE_EVENTS,(DEVICE_EMPTY|DEVICE_PUSHING),DEVICE_RETAIN_STATE},
    {DVBCICONTROLLER_GET_EVENTS,(DEVICE_EMPTY|DEVICE_PUSHING),DEVICE_RETAIN_STATE},
    {DVBCICONTROLLER_INPUT_PROCESS_ABORT,(DEVICE_EMPTY|DEVICE_PUSHING),DEVICE_RETAIN_STATE},
    {DVBCICONTROLLER_GET_INPUT_CHUNK_STATUS,(DEVICE_EMPTY|DEVICE_PUSHING),DEVICE_RETAIN_STATE},
    {DVBCICONTROLLER_GET_OUTPUT_CHUNK_STATUS,(DEVICE_EMPTY|DEVICE_PUSHING),DEVICE_RETAIN_STATE},
    {DVBCICONTROLLER_OUTPUT_CHUNK_LIST_RELEASE,(DEVICE_EMPTY|DEVICE_PUSHING),DEVICE_RETAIN_STATE},
    {DEVICE_IOCTL_LIST_END,DEVICE_RETAIN_STATE,DEVICE_RETAIN_STATE}}
    },
#endif
    /* For Clock Sync Device */
    {DEVICE_CLOCK_SYNC,
    {{CLOCK_SYNC_SET_SOURCE,(DEVICE_OPEN|DEVICE_RUNNING),DEVICE_RUNNING},
    {CLOCK_SYNC_SUBSCRIBE_EVENTS,DEVICE_RUNNING,DEVICE_RETAIN_STATE},
    {CLOCK_SYNC_GET_EVENTS,DEVICE_RUNNING,DEVICE_RETAIN_STATE},
    {CLOCK_SYNC_GET_VALUE,DEVICE_RUNNING,DEVICE_RETAIN_STATE},
    {CLOCK_SYNC_SET_EVENT_VALUE,DEVICE_RUNNING,DEVICE_RETAIN_STATE},
    
       {DEVICE_IOCTL_LIST_END,DEVICE_RETAIN_STATE,DEVICE_RETAIN_STATE}}        
    },
    /* For Demux Remux Device. */
    {DEVICE_DEMUX_REMUX,
    /* State changing IOCTL's. */
    {{DEMUX_ATTACH_TSCHANNEL,DEVICE_OPEN,DEVICE_SOURCE_ATTACHED},
    {DEMUX_ATTACH_SINK,DEVICE_SOURCE_ATTACHED,DEVICE_SINK_ATTACHED},
/*    DEMUX_REMUX_CONFIGURE_EX,DEVICE_SINK_ATTACHED,DEVICE_STOPPED, NOT Supported in the current driver.*/
    {DEMUX_REMUX_CONFIGURE,DEVICE_SINK_ATTACHED,DEVICE_STOPPED},
    {DEMUX_START,DEVICE_STOPPED,DEVICE_RUNNING},
    {DEMUX_STOP,DEVICE_RUNNING,DEVICE_STOPPED},
    {DEMUX_REMUX_RESET,DEVICE_STOPPED,DEVICE_SINK_ATTACHED},

    /* Configuration related IOCTL's. */
    {DEMUX_REMUX_ADD_TPID,(DEVICE_STOPPED|DEVICE_RUNNING),DEVICE_RETAIN_STATE},
    {DEMUX_REMUX_REMOVE_TPID,(DEVICE_STOPPED|DEVICE_RUNNING),DEVICE_RETAIN_STATE},
    
    {DEMUX_REMUX_GET_CAPS,DEVICE_OPEN,DEVICE_RETAIN_STATE},
    {DEMUX_GET_SINK_CONNECTION_NAME,DEVICE_OPEN,DEVICE_RETAIN_STATE},
       {DEVICE_IOCTL_LIST_END,DEVICE_RETAIN_STATE,DEVICE_RETAIN_STATE}}        
    },
    /* This is IP-Front End device which is used by MS and SHIM. */
    {DEVICE_FRONT_END_IP,
    {{IP_FRONT_END_GET_CAPS_EX_VERSIONS,DEVICE_OPEN,DEVICE_RETAIN_STATE},
    {IP_FRONT_END_GET_CAPS_EX,DEVICE_OPEN,DEVICE_RETAIN_STATE},
    {IP_FRONT_END_CONFIGURE,DEVICE_OPEN,DEVICE_STOPPED},
    {IP_FRONT_END_ADD_GROUP,DEVICE_STOPPED,DEVICE_RETAIN_STATE},
    {IP_FRONT_END_REMOVE_GROUP,DEVICE_STOPPED,DEVICE_RETAIN_STATE},
    {IP_FRONT_END_START,DEVICE_STOPPED,DEVICE_RUNNING},
    {IP_FRONT_END_STOP,DEVICE_RUNNING,DEVICE_STOPPED},
    {DEVICE_IOCTL_LIST_END,DEVICE_RETAIN_STATE,DEVICE_RETAIN_STATE}}    
    },
   {DEVICE_VIDEO_ENCODER,
    {{VIDEO_ENCODER_SUBSCRIBE_EVENTS,~DEVICE_CLOSED,DEVICE_RETAIN_STATE},
    {VIDEO_ENCODER_GET_EVENTS,~DEVICE_CLOSED,DEVICE_RETAIN_STATE},
    {VIDEO_ENCODER_GET_CAPS_EX_VERSIONS,DEVICE_OPEN,DEVICE_RETAIN_STATE},
    {VIDEO_ENCODER_GET_CAPS_EX,DEVICE_OPEN,DEVICE_RETAIN_STATE},
    {VIDEO_ENCODER_GET_CONNECTION_NAME,DEVICE_OPEN,DEVICE_RETAIN_STATE},
    {VIDEO_ENCODER_GET_CODEC_CAPS,DEVICE_OPEN,DEVICE_RETAIN_STATE},
    {VIDEO_ENCODER_GET_CODEC_PROFILE_CAPS,DEVICE_OPEN,DEVICE_RETAIN_STATE},
    {VIDEO_ENCODER_GET_CODEC_PROFILE_LEVEL_CAPS,DEVICE_OPEN,DEVICE_RETAIN_STATE},
    {VIDEO_ENCODER_ATTACH_SOURCE,DEVICE_OPEN,DEVICE_SOURCE_ATTACHED},
    {VIDEO_ENCODER_CONFIGURE,DEVICE_SOURCE_ATTACHED,DEVICE_STOPPED},
    {VIDEO_ENCODER_START,DEVICE_STOPPED,DEVICE_ENCODING},
    {VIDEO_ENCODER_STOP,DEVICE_ENCODING,DEVICE_STOPPED},
    {VIDEO_ENCODER_RECONFIGURE,DEVICE_ENCODING,DEVICE_RETAIN_STATE},
    {DEVICE_IOCTL_LIST_END,DEVICE_RETAIN_STATE,DEVICE_RETAIN_STATE}}
    },
    {DEVICE_AUDIO_ENCODER,
       {{AUDIO_ENCODER_SUBSCRIBE_EVENTS,~DEVICE_CLOSED,DEVICE_RETAIN_STATE},
         {AUDIO_ENCODER_GET_EVENTS,~DEVICE_CLOSED,DEVICE_RETAIN_STATE},
         {AUDIO_ENCODER_GET_CAPS_EX_VERSIONS,DEVICE_OPEN,DEVICE_RETAIN_STATE},
         {AUDIO_ENCODER_GET_CAPS_EX,DEVICE_OPEN,DEVICE_RETAIN_STATE},
         {AUDIO_ENCODER_GET_CONNECTION_NAME,DEVICE_OPEN,DEVICE_RETAIN_STATE},
         {AUDIO_ENCODER_GET_CODEC_CAPS,DEVICE_OPEN,DEVICE_RETAIN_STATE},
         {AUDIO_ENCODER_GET_CODEC_PROFILE_CAPS,DEVICE_OPEN,DEVICE_RETAIN_STATE},
         {AUDIO_ENCODER_GET_CODEC_PROFILE_BITRATE_CAPS,DEVICE_OPEN,DEVICE_RETAIN_STATE},
         {AUDIO_ENCODER_ATTACH_SOURCE,DEVICE_OPEN,DEVICE_SOURCE_ATTACHED},
         {AUDIO_ENCODER_CONFIGURE,DEVICE_SOURCE_ATTACHED,DEVICE_STOPPED},
         {AUDIO_ENCODER_START,DEVICE_STOPPED,DEVICE_ENCODING},
         {AUDIO_ENCODER_STOP,DEVICE_ENCODING,DEVICE_STOPPED},
         {AUDIO_ENCODER_RECONFIGURE,DEVICE_ENCODING,DEVICE_RETAIN_STATE},
         {DEVICE_IOCTL_LIST_END,DEVICE_RETAIN_STATE,DEVICE_RETAIN_STATE}
       }
    },
    {DEVICE_MUXER,
        {{MUXER_SUBSCRIBE_EVENTS,~DEVICE_CLOSED,DEVICE_RETAIN_STATE},
          {MUXER_GET_EVENTS,~DEVICE_CLOSED,DEVICE_RETAIN_STATE},
          {MUXER_GET_CAPS_EX_VERSIONS,DEVICE_OPEN,DEVICE_RETAIN_STATE},
          {MUXER_GET_CAPS_EX,DEVICE_OPEN,DEVICE_RETAIN_STATE},
          {MUXER_GET_CONTAINER_TYPE_CAPS,DEVICE_OPEN,DEVICE_RETAIN_STATE},
          {MUXER_GET_PORT_CAPS,DEVICE_OPEN,DEVICE_RETAIN_STATE},
          {MUXER_GET_PORT_CONNECTION_NAME,DEVICE_OPEN,DEVICE_RETAIN_STATE},
          {MUXER_ATTACH_SOURCE,DEVICE_CONFIGURED,DEVICE_SOURCE_ATTACHED},
          {MUXER_DETACH_SOURCE,DEVICE_SOURCE_ATTACHED,DEVICE_CONFIGURED},
          {MUXER_CONFIGURE,DEVICE_OPEN,DEVICE_CONFIGURED},
          {MUXER_START,DEVICE_SOURCE_ATTACHED,DEVICE_MUXING},
          {MUXER_STOP,DEVICE_MUXING,DEVICE_STOPPED},
          {DEVICE_IOCTL_LIST_END,DEVICE_RETAIN_STATE,DEVICE_RETAIN_STATE}
      }      
    },
    {DEVICE_TRANSCODE_OUTPUT_BUFFER,
      {{TRANSCODE_OUTPUT_SUBSCRIBE_EVENTS,~DEVICE_CLOSED,DEVICE_RETAIN_STATE},
         {TRANSCODE_OUTPUT_GET_EVENTS,~DEVICE_CLOSED,DEVICE_RETAIN_STATE},
         {TRANSCODE_OUTPUT_GET_CAPS_EX_VERSIONS,~DEVICE_CLOSED,DEVICE_RETAIN_STATE},
         {TRANSCODE_OUTPUT_GET_CAPS_EX,~DEVICE_CLOSED,DEVICE_RETAIN_STATE},
         {TRANSCODE_OUTPUT_GET_DATA_TYPE_CAPS,~DEVICE_CLOSED,DEVICE_RETAIN_STATE},
         {TRANSCODE_OUTPUT_GET_CONNECTION_NAME,~DEVICE_CLOSED,DEVICE_RETAIN_STATE},
         {TRANSCODE_OUTPUT_ATTACH_SOURCE,DEVICE_OPEN,DEVICE_SOURCE_ATTACHED},
         {TRANSCODE_OUTPUT_SET_BUFFER_SIZE,DEVICE_SOURCE_ATTACHED,DEVICE_CONFIGURED},
         {TRANSCODE_OUTPUT_SET_HIGH_THRESHOLD,DEVICE_RUNNING,DEVICE_RETAIN_STATE},
         {TRANSCODE_OUTPUT_NEXT_CHUNK,DEVICE_RUNNING,DEVICE_RETAIN_STATE},
         {TRANSCODE_OUTPUT_RELEASE_CHUNK,DEVICE_RUNNING,DEVICE_RETAIN_STATE},
         {TRANSCODE_OUTPUT_METADATA_CONFIGURE,DEVICE_RUNNING,DEVICE_RETAIN_STATE},
         {TRANSCODE_OUTPUT_METADATA_READ,DEVICE_RUNNING,DEVICE_RETAIN_STATE},
         {TRANSCODE_OUTPUT_FLUSH,DEVICE_RUNNING,DEVICE_RETAIN_STATE},
         {DEVICE_IOCTL_LIST_END,DEVICE_RETAIN_STATE,DEVICE_RETAIN_STATE}
      }    
    },
    {DEVICE_CMD_BUFFER,
      {
       {-1,-1,-1},
       {DEVICE_IOCTL_LIST_END,DEVICE_RETAIN_STATE,DEVICE_RETAIN_STATE}
      }      
    }
};


static device_event_state_list deviceEventStateList[] = {
    /* Device state for the corresponding event of Audio Device. */
    {DEVICE_FRONT_END_SAT,
      {{TUNER_EVENT_CARRIER_LOCKED,DEVICE_RETAIN_STATE},
      {TUNER_EVENT_CARRIER_UNLOCKED,DEVICE_RETAIN_STATE},
      {TUNER_EVENT_DEMOD_LOCKED,DEVICE_RETAIN_STATE},
      {TUNER_EVENT_DEMOD_UNLOCKED,DEVICE_RETAIN_STATE},
/*      TUNER_EVENT_SCAN_FAILED,DEVICE_RETAIN_STATE,
      TUNER_EVENT_SCAN_LOCKED,DEVICE_RETAIN_STATE, */
      {TUNER_EVENT_SYNC_LOCKED,DEVICE_RETAIN_STATE},
      {TUNER_EVENT_SYNC_UNLOCKED,DEVICE_RETAIN_STATE},
       {DEVICE_EVENT_LIST_END,DEVICE_RETAIN_STATE}}
    },
    {DEVICE_AUDIO_DECODER, 
    {{AUDIO_DECODER_EVENT_LOW_THRESHOLD_CROSSED,DEVICE_RETAIN_STATE},
    {DEVICE_EVENT_LIST_END,DEVICE_RETAIN_STATE}}
    },
    
    {DEVICE_VIDEO_DECODER,
    /* List of events that occurs in the states */
    {{VIDEO_DECODER_EVENT_PARAMETER_CHANGE,DEVICE_RETAIN_STATE},
    {VIDEO_DECODER_EVENT_USER_DATA_AVAILABLE,DEVICE_RETAIN_STATE},
    {VIDEO_DECODER_EVENT_FRAME_PRESENTED,DEVICE_RETAIN_STATE},
    {VIDEO_DECODER_EVENT_LOW_THRESHOLD_CROSSED,DEVICE_RETAIN_STATE},
    {VIDEO_DECODER_EVENT_PARAMETER_CHANGE,DEVICE_RETAIN_STATE},
    {VIDEO_DECODER_EVENT_MAX_SPEED_REACHED,DEVICE_RETAIN_STATE},    
    {DEVICE_EVENT_LIST_END,DEVICE_RETAIN_STATE}}
    },
#ifdef FEATURE_USB_CAM
    {DEVICE_DVBCI_CONTROLLER,
    /* List of events that occurs in the states */
    {{DVBCICONTROLLER_EVENT_INPUT_CHUNK_LIST_COMPLETED,DEVICE_EMPTY},
    {DVBCICONTROLLER_EVENT_INPUT_ABORT_FINISHED,DEVICE_RETAIN_STATE},
    {DVBCICONTROLLER_EVENT_OUTPUT_CHUNK_LIST_READY,DEVICE_EMPTY}}
    },
#endif
    { DEVICE_VIDEO_ENCODER,
      /*List of events that occurs in the encoder states*/
      {{VIDEO_ENCODER_EVENT_UNRECOVERABLE_ERROR,DEVICE_STOPPED},
      {VIDEO_ENCODER_EVENT_DATA_DISCARDED,DEVICE_RETAIN_STATE}
      }      
    },
    { DEVICE_AUDIO_ENCODER,
      /*List of events that occurs in the encoder states*/
      {
      {AUDIO_ENCODER_EVENT_UNRECOVERABLE_ERROR,DEVICE_STOPPED},
      {AUDIO_ENCODER_EVENT_DATA_DISCARDED,DEVICE_RETAIN_STATE}
      }      
    },
   { DEVICE_MUXER,
      /*List of events that occurs in the muxer*/
      {
      {MUXER_EVENT_UNRECOVERABLE_ERROR,DEVICE_STOPPED},
      {MUXER_EVENT_DATA_PROCESSING_COMPLETED,DEVICE_RETAIN_STATE}
      }      
    },    
   { DEVICE_TRANSCODE_OUTPUT_BUFFER,
      /*List of events that occurs in the transcode output buffer*/
      {
      {TRANSCODE_OUTPUT_EVENT_DATA_DISCARDED,DEVICE_RETAIN_STATE},
      {TRANSCODE_OUTPUT_EVENT_HIGH_THRESHOLD_CROSSED,DEVICE_RETAIN_STATE},
      {TRANSCODE_OUTPUT_EVENT_METADATA_THRESHOLD_REACHED,DEVICE_RETAIN_STATE},
      {TRANSCODE_OUTPUT_EVENT_METADATA_OVERFLOW,DEVICE_RETAIN_STATE}      
      }      
    },
    {DEVICE_CMD_BUFFER,
      {
       {-1,-1}
      }      
    }    
};

/*Increase this initialization based on the number of CMD supported,
zeroth index is always used by Graphics so it is marked as occupied always*/
bool ContigmemInstance[MAX_NUMBER_OF_CMD_SUPPORTED] = { TRUE , FALSE };

/*****************************************************************************
 *  FUNCTION PROTOTYPES                                             *
 *****************************************************************************/

static int iCDIP_ioctl(int deviceIndex, int request, void *data);

void* cdip_ipc_reg(void* threadArgs);

static int iCDIP_ioctl_get_events (int deviceIndex, int request, void *data);

static void CDIP_HandleEvent(int cdiProxyIndex);

static void CDIProxyTask(void *pdata);

int iCDIP_read (int h_device, void *data, int length);

int iCDIP_write (int h_device, void *data,int length );

int CDIProxy_FreeDeviceMem(  int devtype,void *capsInfo );

/* Global variables *******************************************/
extern OS_EVENT *driver_sync_sem;

#endif /*_CDI_PROXY_PRIVATE_H_*/

