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
 *  File Name           :  shim_clocksync.h
 *  Author               :  
 *  Originated          :  18/11/2008
 *
 *  Description         :  Implementation of Clock Sync module
 *
 ******************************************************************************
 *  Modification History  (Ref. CVS for Modification History)
 *  ---------------------------------------------------------------------------
 *  $Revision:   1.0  $$Author:                             $$Date:           $
 *  $Revision:   1.1  $$Author:   Sridhar Gaddam  $$Date:   Nov 18 2008 19:09:29   $
 *******************************************************************************/
/*
CQ=>ULive00677406 => CDI Proxy support for notifying a client when other client  performs an interested ioctl operation v1.28
CQ=>ULive00691076 - Clock primed event handling based on the configuration v1.36 
CQ=>ULive00854091 - [Customer] No Audio is heard for few BAT radio services like Number one, Show Radya, Radyo 5. v1.75 
CQ=>ULive00879890 - CDI Issue 15 updates in SHIM 2.0 - v1.91 
CQ=>ULive01115741 - SHIM Configuration for selecting the audio/video decoders as source for clock sync in case of invalid/no PCR pid v2.32
CQ=>ULive01150507 - Configuration of PCR Mode to be avoided incase of IP VOD Playback[SCTV VOD solution] v2.76
CQ=>ULive01150354 - Closed caption insertion on VBI v2.76 
CQ=>ULive01137969 - USB tuner support handling v3.06_CI_234
CQ=>ULive01267629 - Implement the PIP feature in SHIM CI_284 
CQ=>ULive01491540-issue 19 changes on clockSync device CI_332
CQ=>ULive01741319 - Initial SHIM transcoding changes CI_373
*/

#ifndef SHIM_CLOCKSYNC_H
#define SHIM_CLOCKSYNC_H

#include "masterclock.h"
#include "shim_decoder.h"
#include "shim_videodecoder.h"

#define CLOCK_SYNC_PCRMODE_INVALID  0xFF		/* invalid clock sync*/

#ifdef SHIM_PIP_MASTER_CLOCK_SYNC_SUPPORT
#define SHIM_CONFIG_NUM_MASTER_CLOCK_DEVICES 	(1)	/* considered only one master clock device is supported */
#define SHIM_CONFIG_NUM_CLOCK_SYNC_DEVICES 		(2) 	/* will be moved to swconfig */	

typedef enum
{
  MASTER_CLOCK_CLOSED,		/* state: CLOSED */
  MASTER_CLOCK_OPENED,		/* state: OPENED */
  MASTER_CLOCK_ATTACHED,	/* state: ATTACHED */
  MASTER_CLOCK_READY,		/* state: READY */
  MASTER_CLOCK_CONFIGURED, 	/* state: CONFIGURED */	
}MASTER_CLOCK_STATE;

typedef struct SHIM_MASTER_CLK
{
//  OS_EVENT                 *pSem;        /*  reserved for Future: Semaphore to manipulate Master Clock device data structure */
  int                             fd;                  /* opened file descriptor of Master Clock device */
  MASTER_CLOCK_STATE state;		/* to identify the state */
  uint32_t  features;				/* about capability feature */
  uint32_t  numClockSyncConnections;	/* number of clocksync devices that can attach to Master clock */
  MasterClockCapsEx    caps;		/* capabilities of Master Clock device */
  DeviceName		clockSyncDeviceName[SHIM_CONFIG_NUM_CLOCK_SYNC_DEVICES];	/* device name of clocksync devices which can be attached to master clock */  
}SHIM_MASTER_CLOCK;

SHIM_MASTER_CLOCK gMasterClock[SHIM_CONFIG_NUM_MASTER_CLOCK_DEVICES];
#endif /* SHIM_PIP_MASTER_CLOCK_SYNC_SUPPORT */

typedef enum
{
    SHIM_CLOCKSYNC_SOURCE_INVALID = 0,                /* Invalid clock source */
    SHIM_CLOCKSYNC_SOURCE_CLOCK_FILTER = 1,    /* Clock filter is the source for clock sync */
    SHIM_CLOCKSYNC_SOURCE_VIDEO_DECODER = 2, /* video decoder is the source for clock sync */
    SHIM_CLOCKSYNC_SOURCE_AUDIO_DECODER = 3, /* Audio decoder is the source for clock sync */
}SHIM_CLOCKSYNC_SOURCE;

typedef struct _shim_clocksync_device
{
   OS_EVENT              *sem; /* Semaphore to protect the instance of the device */ 
   int                   fd;   /* File descriptor */
   char                  devName[NDS_MAX_DEV_LENGTH];  /* Clocksync device name */
   int                   SubscribedEvents; /*If subcribing is goin on set this*/
#ifdef SHIM_CONFIG_CLOCK_SYNC_PRIMED_HANDLING
    bool    bIsPrimed; /*Flag to notify Clock Primed*/
#ifdef SHIM_CONFIG_VALID_CLOCK_PRIMED_TIMEOUT
    bool    bIsClockFilterAlarmSet; /* Indicates whether alarm is set or not */
    ULONG   ClockFilterAlarmTag;  /* Has the decoder instance stored */
    DEVICE_NO DemuxId;  /* Associated Demux id */
#endif
#endif /* SHIM_CONFIG_CLOCK_SYNC_PRIMED_HANDLING */
    ClockSyncCapsEx ClockSyncCaps;     /* For holding the clock sync capabilities */
    uint32_t                       	userjitter; /*used to hold the user jitter value,currently used for usb tuner*/
    SHIM_CLOCKSYNC_SOURCE prefered_clocksync_source;
    bool bIsUsed; /* to identify free clock sync device */
#ifdef CLOCK_SYNC_FEATURE_FEEDBACK_CONTROL /* issue19 onwards ..*/
    bool    bIsRePrimingModeControl; /* Flag set to TRUE when CLOCK_SYNC_FEATURE_REPRIMING_MODE_CONTROL feature is available, else set to FALSE */
    bool    bIsDecoderLockControl; /* Flag set to TRUE when CLOCK_SYNC_FEATURE_DECODER_LOCK_CONTROL feature is available, else set to FALSE */
    bool    bIsFeedbackControl; /* Flag set to TRUE when CLOCK_SYNC_FEATURE_FEEDBACK_CONTROL feature is available, else set to FALSE */
    bool    bIsDecoderLockControlEnabled; /* to know the status (enabled/disabled) of CLOCK_SYNC_DECODER_LOCK_CONTROL */
    bool    bEnableDecoderLock; /* to control (enabled/disabled)  CLOCK_SYNC_DECODER_LOCK_CONTROL */
    int   feedbackControlType; /* to identify current type of feedback control */
#endif
} SHIM_CLOCKSYNC_DEVICE;

extern SHIM_CLOCKSYNC_DEVICE gClockSync[];
extern SHIM_DECODER_CONTEXT gSHIMDecoderContext[];
extern SHIM_VIDEO_DECODER   gVideoDecoder[];

#define SHIM_FIND_FREE_CLOCKSYNC_TO_SELECT_MASTER_CLOCK(clockSyncIndex,clockSyncIndexInMasterClock)	 \
{                                                                       							\
    uint8_t clkSyncIndex = 0, count = 0;                                					\
	if (gMasterClock[0].fd  != -1 && gMasterClock[0].state == MASTER_CLOCK_OPENED)   \
	{																\
		while(clkSyncIndex < gMasterClock[0].numClockSyncConnections)	\
		{															\
			for(count = 0; count < MAX_NUM_CLOCKSYNCS; count ++)		\
                	{														\
				if (strcmp(gMasterClock[0].clockSyncDeviceName[clkSyncIndex].name, gClockSync[count].devName) == 0 \
	            			&& gClockSync[count].bIsUsed != TRUE) 			\
	            		{												\
	            			clockSyncIndex = count;  						\
	            			clockSyncIndexInMasterClock = clkSyncIndex;	\
	            			break;\
	            		}\
			}\
			clkSyncIndex++;  \
		}														\
	}															\
    CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "find free clocksync to select master clock, clockSyncIndex[%d] clockSyncIndexInMasterClock[%d]",  \
    			clockSyncIndex, clockSyncIndexInMasterClock);   		\
}


#define SHIM_FIND_DEVICE_INDEX_FOR_CLOCK_SOURCE_ATTACH(audioDecoderIndex,videoDecoderIndex,clockSyncIndex)	\
{   																		\
	uint8_t decIndex;														\
	for(decIndex = 0; decIndex < MAX_NUM_LOGICAL_DECODER; decIndex ++)	\
	{																	\
		if(gSHIMDecoderContext[decIndex].bIsMasterClock == TRUE)			\
		{																					\
			audioDecoderIndex = gSHIMDecoderContext[decIndex].decoderContext.AudioDecoderNr;    \
			videoDecoderIndex = gSHIMDecoderContext[decIndex].decoderContext.VideoDecoderNr;	\
			clockSyncIndex = gSHIMDecoderContext[decIndex].ClockSyncDeviceNr; 				\
			break;																		\
		}																					\
	}																						\
}

#define SHIM_FIND_CLOCKSYNC_INDEX_BY_VIDEODECODER_FD(videoFd, clockSyncIndex)	\
{   																							\
	uint8_t logicalDecoderIndex;															\
	CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "videoFd [%d] ",   videoFd); \
	for(logicalDecoderIndex = 0; logicalDecoderIndex < MAX_NUM_AV_DECODERS; logicalDecoderIndex ++)	\
	{																						\
		CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "videoFd [%d] ",   \
				gVideoDecoder[gSHIMDecoderContext[logicalDecoderIndex].decoderContext.VideoDecoderNr].fd); \
		if(gVideoDecoder[gSHIMDecoderContext[logicalDecoderIndex].decoderContext.VideoDecoderNr].fd == videoFd)	\
		{																					\
			clockSyncIndex = gSHIMDecoderContext[logicalDecoderIndex].ClockSyncDeviceNr; 		\
			break;\
		}																					\
	}																						\
}

#define SHIM_FIND_CLOCKSYNC_INDEX_BY_CLOCKSYNC_FD(clockSyncFd, clockSyncIndex)	\
{   																							\
	uint8_t count;																			\
	CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "clockSync fd[%d] ",   clockSyncFd); \
	for(count = 0; count < MAX_NUM_CLOCKSYNCS; count ++)   					\
	{																						\
		if(gClockSync[count].fd == clockSyncFd)									\
		{																					\
			clockSyncIndex = count; 													\
			CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "clockSyncIndex[%d] clockSync fd[%d] param fd[%d]", clockSyncIndex,  gClockSync[count].fd, clockSyncFd); \
			break;\
		}																					\
		else																				\
		{																					\
			CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH, "not matched! clockSync fd[%d] param fd[%d]",  gClockSync[count].fd, clockSyncFd); \
		}																					\
	}																						\
}

int H2CAV_AttachClockSource(DEVICE_NO decoder, DeviceName *device_name,SHIM_CLOCKSYNC_SOURCE clock_sync_source, BOOLEAN ConfigurePCRMode,uint32_t JitterMode,BOOLEAN UserJitter );

int SHIM_SetNRTTranscodeMode(int  clocksyncindex);

#if (SHIM_CONFIG_CDI_ISSUE==15)
HDI_STATUS SHIM_ConfigPCRMode( int devno,int pcrmode,BOOLEAN bUserJitter);
#endif /*(SHIM_CONFIG_CDI_ISSUE==15)*/

/* Reads the SHIM config and identifies the prefered clocksync source for the given project */
SHIM_CLOCKSYNC_SOURCE SHIM_GetPreferredClockSyncSource(uint8_t clkSyncIndex);

#endif

