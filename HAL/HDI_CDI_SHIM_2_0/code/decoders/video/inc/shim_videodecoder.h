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
 *  File Name           :  shim_videodecoder.h
 *  Author               :  
 *  Originated          :  18/11/2008
 *
 *  Description         :  Implementation of Video decoder module
 *
 ******************************************************************************
 *  Modification History  (Ref. CVS for Modification History)
 *  ---------------------------------------------------------------------------
 *  $Revision:   1.0  $$Author:                             $$Date:           $
 *  $Revision:   1.1  $$Author:   Sridhar Gaddam  $$Date:   Nov 18 2008 19:09:29   $
 *******************************************************************************/
/*
CQ=>ULive00663270 - When channel is live paused, accessing submenu and exiting to full screen mode displays black screen - v1.23
CQ=>ULive00677406 - CDI Proxy support for notifying a client when other client  performs an interested ioctl operation v1.28
CQ=>ULive00476450 - Shim has to use cdi proxy for polling on audio and video decoders v1.35
CQ=> ULive00691076 - Clock primed event handling based on the configuration v1.36
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72
CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87
CQ=>ULive00970911 - ABR Chunk loss error handling v2.06
CQ=>ULive01127736-provide closed caption data to CORE and insert the CC data on VBI v2.50
CQ=>ULive01150354 - Closed caption insertion on VBI v2.76
CQ=>ULive01272135 - Closed caption data inserted in VBI is corrupted after long run v2.78
CQ=> ULive01269175 - Unable to see output on CVBS & flicker during channel change due to change of viewport configuration in Issue 18 drivers v2.86
CQ=>ULive01267629 - Implement the PIP feature in SHIM CI_284
CQ=>ULive01917302- [OTT DRM]- Video frame flashes for a sec and then AV comes while tuning to IP channels after TECH POP up. CI_411
CQ=>ULive02249913 - HEVC decoding support and Issue 21 Ammendment 1 for videodecoder changes from SHIM CI_515

 */
#ifndef SHIM_VIDEODECODER_H
#define SHIM_VIDEODECODER_H
#include <surface.h>
#define PTS   VIDEO_PTS /* CQ-148249 */
#include <videodecoder.h>
#undef PTS
#include "hdishim_av.h"

#define NUM_FDS       (1)

#define VIDEO_DECODING_STATE_CHANGED    (0x01)
#define VIDEO_HORIZONTAL_SIZE_CHANGED   (0x02)
#define VIDEO_VERTICAL_SIZE_CHANGED     (0x04)
#define VIDEO_ASPECT_RATIO_CHANGED      (0x08)
#define VIDEO_FRAME_RATE_CHANGED        (0x10)
#define VIDEO_LINE_STD_ALLOWED_CHANGED  (0x20)
#define VIDEO_HDR_PARAMS_CHANGED        (0x40)

/* Maximum length of the user data buffer for which memory shall be allocated */
#ifndef SHIM_MAX_PICTURE_USER_DATA_LEN
#define SHIM_MAX_PICTURE_USER_DATA_LEN   (200)
#endif

#define IS_BOOL(x)          ((x == TRUE) || (x == FALSE))

#define SHIM_CC_DATA_CONSUMER_VBI     0x01
#define SHIM_CC_DATA_CONSUMER_CORE    0x02

typedef struct _shim_video_decoder
{
   OS_EVENT                     *sem;      /* Semaphore to protect the instance of the decoder */   
   int                          fd;        /* Decoder file descriptor */
   char                         devName[NDS_MAX_DEV_LENGTH];  /* Decoder device name */
   uint8_t                      videoSurfaceNumber;    /* The video surface number */
   SurfaceConfiguration         surfaceConfig;         /* Video surface configuration */
   VideoDecoderCapsEx           capsEx;                /* VideoDecoder capabilities */
   VideoDecoderConfigurationEx  config;                /* VideoDecoder configuration */
   VideoDecoderConfigurationEx2 configEx2;             /* VideoDecoder configuration for SVP */
   bool                         bIsCapableSecurePipeline;       /* True indicates capable of using Secure pipeline */ 
   bool                         bIsSecure;       /* True indicates decoder is configured as SECURE mode, false indicates decoder is configured as Non Secure mode */ 
   VIDEO_STATUS                 videoStatus;           /* Video parameters */
   VIDEO_STOP_MODES             stopMode;              /* Default stop mode configured by the core */
   VIDEO_HDR_PARAMS             hdr_params;            /* HDR parameters in the video */
   bool                         bIsVideoBlanked;       /* Flag indicating if the video surface is blanked or unblanked */ 
   bool                         bIsVideoFreezed;       /* Flag indicating if the video frame is freezed */
   bool                         bPostFirstFramePresentedEvent;       /* Flag indicating if the Frame Presented event has to be posted to CORE or not */ 
   bool                  bIsVideoPlaneEnabledByCore;
   bool                         bFrameTickEnabled;     
#ifdef SHIM_VIDEO_NO_FRAME_PRESENT_EVENT_HANDLING
   bool                         bPostNoFramePresentedEvent; /*Flag indicating No frame presented should be posted to CORE*/ 
#endif /* SHIM_VIDEO_NO_FRAME_PRESENT_EVENT_HANDLING */
   bool                         core_started_decoder;  /* this flag indicates that the video decoder 
                                                          is started by CORE */
   bool                         bIsFirstFramePresentedForCurrentPlaybck;  /*Current playback first video frame presented status */
   int                          video_user_data;   /* Bitmask of all the user data subscribed  by CORE */
   uint32_t                     cc_data_consumer; /* Bitmask (SHIM_CC_DATA_CONSUMER_* ) of the consumers of video user data - SHIM_VBI device and CORE */
   XCONNECTION                  xconnection;           /* XConnection associated with the decoder */ 
   SHIM_DECODER_STATES          state;                 /* Current state of the video decoder */ 

   uint8_t      clockSyncDeviceNr;/* to know which clocksync device is attached to*/
   /* {{{ SHIM_CONFIG_PIP_FEATURE */
   bool         isPrimaryVideo; /* flag TRUE is for Primary and FALSE is for Secondary, also this flag is to assign decoder0 for MAIN and others for PIP */
   bool         bLimitResolution; /* not used; reserved for future use */
   VideoDecoderEncodedFormatResolution videoencodeconfig; /* not used; reserved for future use */
   uint32_t parameter_version;

#ifdef SHIM_VIDEO_NO_FRAME_PRESENT_EVENT_HANDLING
   VIDEO_STATE                  mw_videostatus; /*video status as sent to the CORE*/
#endif /* SHIM_VIDEO_NO_FRAME_PRESENT_EVENT_HANDLING */
    uint32_t                    subscribed_events;  /* Video decoder events subscribed */

    /* BEGIN_IRIS_LIVE_VIDEO_PARAMS_EVENTS */
    /* PURPOSE: To post the video params changed event to MW on every tune */
#if defined(SHIM_ENABLE_DAI_SDK_SWTSP) || defined(SHIM_ENABLE_DAI_SDK_SWESP) || defined ( IRIS_LIVE )
    bool                        bIsVideoParameterChanged;   /* flag indicates video parameter changed for service */

    bool                        bPostFirstVideoParamsChangedEvent;       /* Flag indicating fist video parameter need to be notified before frame present on each tune
                                                                            even if driver doesn't notify when params doesn't change without codec configure */

#endif /* defined(SHIM_ENABLE_DAI_SDK_SWTSP) || defined(SHIM_ENABLE_DAI_SDK_SWESP) || IRIS_LIVE */
    /* END_IRIS_LIVE_VIDEO_PARAMS_EVENTS */

} SHIM_VIDEO_DECODER;

#define ENTER_PROTECTED_VIDEO_DECODER(decoder) \
{ \
       UBYTE err; \
       OSSemPend(gVideoDecoder[decoder].sem,0,&err); \
       if (err != OS_NO_ERR)  \
      {    \
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Failed to acquire the semaphore for video decoder %d",(int)decoder); \
            return NOT_OK;  \
      }  \
}

#define LEAVE_PROTECTED_VIDEO_DECODER(decoder) \
{ \
    OSSemPost(gVideoDecoder[decoder].sem);  \
}

void H2CAV_EnableUserData(DEVICE_NO decoder, uint32_t  user_data_field,uint32_t cc_consumer);
void H2CAV_DisableUserData(DEVICE_NO decoder, uint32_t  user_data_field, uint32_t cc_consumer);


#endif

