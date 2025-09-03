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
CQ=>ULive00677406 - CDI Proxy support for notifying a client when other client  performs an interested ioctl operation v1.28
CQ=>ULive00476450 - Shim has to use cdi proxy for polling on audio and video decoders v1.35 
CQ=>ULive00767162 - In biss service A/v freezes while transiting from clear to encrypted event when tuned in the same service--v1.56
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72 
CQ=>ULive00854091 - [Customer] No Audio is heard for few BAT radio services like Number one, Show Radya, Radyo 5. v1.75 
CQ=>ULive01150354 - Closed caption insertion on VBI v2.76 
CQ=>ULive01269175 - Unable to see output on CVBS & flicker during channel change due to change of viewport configuration in Issue 18 drivers v2.86
CQ=>ULive01267629 - Implement the PIP feature in SHIM CI_284
CQ=>ULive01741319 - Initial SHIM transcoding changes CI_373
CQ=>ULive01506568 - Transcoding support in SHIM CI_394
CQ=>ULive01502019-Implement the Passive Standby Suspend feature CI_501
*/

 #ifndef SHIM_DECODER_H
 #define SHIM_DECODER_H

#include <stdbool.h>
#include "ucos.h"
#include "type.h"
#include "hditype.h"
#include "swconfig.h"
#ifdef SHIM_TRANSCODING_FEATURE
#include "hdishim_transcoder.h"
#endif /* SHIM_TRANSCODING_FEATURE */
#include "xtvtypes.h"

#define VIDEO_DECODER_REG_CALLBACK    iCDIP_AddClientIoctCb
#define VIDEO_DECODER_UNREG_CALLBACK  iCDIP_RemoveClientIoctCb

#ifndef SHIM_VIDEO_SURFACE_MAX
#define SHIM_VIDEO_SURFACE_MAX (1) /* configured for non-PIP in case SHIM_VIDEO_SURFACE_MAX is not enabled in swconfig_xx file */
#endif 

#ifndef SHIM_VIDEO_VIEWPORT_MAX
#define SHIM_VIDEO_VIEWPORT_MAX (2) /* configured for non-PIP in case SHIM_VIDEO_VIEWPORT_MAX is not enabled in swconfig_xx file */
#endif 

#ifndef SHIM_VIDEO_BLENDER_MAX
#define SHIM_VIDEO_BLENDER_MAX (MAX_NUM_BLENDERS)
#endif 


#define IS_VALID_VIDEO_DECODER(x) (x < MAX_NO_VIDEO_DECODER) /* Macro to find out the decoder is valid or not */
#define IS_VALID_AUDO_DECODER(x) (x < MAX_NO_AUDIO_DECODER) /* Macro to find out the decoder is valid or not */
#define IS_VALID_LOGICAL_DECODER(x) (x < MAX_NUM_LOGICAL_DECODER) /* Macro to find out the decoder is valid or not */

#ifdef SHIM_TRANSCODING_FEATURE
#define MAX_NUM_OF_SIMUL_XCONNECTION   ( MAX_PALYBACK + MAX_NUM_REMUXES + MAX_NUM_OF_TRANSCODERS + 1) /*Maximum number of simultaneous xconnection that can be used*/
#endif/*SHIM_TRANSCODING_FEATURE*/

enum {
	SHIM_VIEWPORT_LEVEL_NON_DGRADED,
	SHIM_VIEWPORT_LEVEL_NON_DGRADED_SHARED,        
	SHIM_VIEWPORT_LEVEL_DEGRADED,
	SHIM_VIEWPORT_LEVEL_DEGRADED_SHARED,    
	SHIM_VIEWPORT_LEVEL_INVALID = 0xFF,    	
    };

typedef enum _shim_decoder_state{
   SHIM_DECODER_CLOSED,
   SHIM_DECODER_OPENED,
   SHIM_DECODER_CONFIGURED,
   SHIM_DECODER_ATTACHED,
   SHIM_DECODER_STOPPED,
   SHIM_DECODER_RUNNING,
   SHIM_DECODER_ERROR 
}SHIM_DECODER_STATES;


/* Enumerator to distinguish the AUDIO and VIDEO decoder events */
typedef enum 
{
    VIDEO_DECODER_EVENT =0, /* Video decoder events */
    AUDIO_DECODER_EVENT,     /* Audio Decoder Events */
    CLOCK_SYNC_EVENT,
    START_STOP_DECODER_TASK,
    MAX_NB_EVENT_TYPES
}DECODER_EVENT_TYPE;

/* CORE/HDI changes - PIP */
#define MAX_NUM_LOGICAL_DECODER     (MAX_NUM_AV_DECODERS) /* 2 for PIP */
#define SHIM_DECODER_INVALID		  (-1U)

typedef  struct _decoder_context
{
    UBYTE       isPrimary; 
    UBYTE       no_video_decoders;
    DEVICE_NO   VideoDecoderNr;
    UBYTE       no_audio_decoders;
    DEVICE_NO   AudioDecoderNr;
    UBYTE       reserved[64];
} DEC_CONTEXT;

typedef  struct shim_decoder_context_tag
{
	OS_EVENT        *sem; /* Semaphore to protect updating context information */ 	
	DEC_CONTEXT decoderContext; /* Decoder context information from HDI */
	DEVICE_NO   ClockSyncDeviceNr; /* to identify the clocksync device which is needed to connect with audio/video decoder */
     XCONNECTION  xconn; /*xconnection for this logical decoder*/	
     
	bool     bIsMasterClock; /* to specify whether this clocksync device is selected as Master clock by MasterClock device */
} SHIM_DECODER_CONTEXT;

#define SHIM_INFINITE_TIMEOUT       (-1)
#define MILLISEC_PER_TICK           10   /* Number of milliseconds per Tick */
#define SHIM_DECODER_QUEUE_SIZE     100   /* Number of messages that can be stored in the Decoder Queue */
#define DEC_QUEUE_TIMEOUT           50  /* No. of ticks the Decoder task waits for an event if BISS scrambling is used,
                                           based on the video frame rate we expect the frame to be presented in 30ms-50ms,
                                           here we are waiting for approximately 10 times the frame rate, if no events are received during this time then decoder error is posted to CORE*/ 
#define DECODER_POLL_TIME_OUT       50  /* Same as DEC_QUEUE_TIMEOUT */

#define DEC_0                        (0)

typedef struct shim_xconnection_tag
{
   XCONNECTION    xconnection;
   char                    IsUsed;
}SHIM_XCONNECTIONS_DB;

typedef enum _shim_decoder_init_configuration{
   WITH_BLENDER_ATTACHMENT,
   WITHOUT_BLENDER_ATTACHMENT
}SHIM_DECODER_INIT_CFG;


void SHIM_StartStopVideoDecoderTask(DEVICE_NO decoder, int mode);

void SHIM_AudioMixerAndSPDIFDeatach();

BOOLEAN HDISHIM_IsPassThroughAudioOnHDMI(void);

#endif /* SHIM_DECODER_H */


