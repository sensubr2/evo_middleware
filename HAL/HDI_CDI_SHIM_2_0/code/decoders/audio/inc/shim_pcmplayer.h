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
*  File Name           :  shim_pcmplayer.h
*  Author               :  
*  Originated          :  1/11/2008
*
*  Description         :  Implementation of PCM Player module
*
******************************************************************************
*  Modification History  (Ref. CVS for Modification History)
*  ---------------------------------------------------------------------------
*  $Revision:   1.0  $$Author:                             $$Date:                                    $
*  $Revision:   1.1  $$Author:   Sridhar Gaddam  $$Date:   Nov 1 2008 19:09:29   $
*******************************************************************************/

/*CQ=>ULive01145331-Karaoke changes on SHIM_2.0_MAIN 2.52*/
/*CQ=>ULive01257209 - Issue fixed for hotunplug and hotplug of the mic device for Karaoke 2.62*/


#ifndef SHIM_PCMPLAYER_H
#define SHIM_PCMPLAYER_H

#ifdef SHIM_ENABLE_PCM_MIXING
#define SAMPLE_RATE_8  8
#define SAMPLE_RATE_11 11
#define SAMPLE_RATE_12 12
#define SAMPLE_RATE_16 16
#define SAMPLE_RATE_22 22
#define SAMPLE_RATE_24 24
#define SAMPLE_RATE_32 32
#define SAMPLE_RATE_44 44
#define SAMPLE_RATE_48 48
#define SAMPLE_RATE_64 64
#define SAMPLE_RATE_88 88
#define SAMPLE_RATE_96 96

#define SAMPLE_SIZE_16 16
#define SAMPLE_SIZE_18 18
#define SAMPLE_SIZE_20 20
#define SAMPLE_SIZE_24 24

#define MONO_CHANNEL   1
#define STEREO_CHANNEL 2

typedef enum
{
    PCM_PLAYER_PLAY_EVENT =0, /* Event to start Playing PCM Data */
    PCM_PLAYER_STOP_EVENT     /* Event to stop playing PCM Data */
}PCMWRITER_EVENT_TYPE;

typedef struct
{
    USHORT channels;         /* Number of channels of audio*/
    USHORT sampleRate;       /* Sample Rate in KHZ of PCM Data*/
    USHORT sampleSize;       /* Sample Size in Bytes of PCM Data*/
    int length;              /* Length of PCM Data */
    DEVICE_NO decoder_no;    /* Decoder number associated with pcm event */
    char  *pcmBuffer;        /* Buffer containing the actual PCM Data*/
}SHIM_PcmPlayerPayload_t;
#endif


#ifdef SHIM_PCM_HELPER_SUPPORT
#include "nds/xpcm.h"
#include <pcmplayer.h>
#include "shim_decoder.h"


#define PCM_BUFFER_SIZE 0x10000         /*pcmplayer buffer size*/
#define NO_OF_PCM_SAMPLES 128           /*number of pcm samples to be received at once from PCM helper device*/
#define PCM_SAMPLES_TIME_DURATION 3000 /*time in millisec*/
#endif /*SHIM_PCM_HELPER_SUPPORT*/

typedef struct _shim_pcm_player {
	int      fd;                             /* the file descriptor of the pcm player*/
	char     devName[NDS_MAX_DEV_LENGTH];    /*Name of the device*/
	OS_EVENT *sem;
	PCMPlayerCapsEx	 capsEx;          /*PCM Player caps*/
	PCMPlayerConfiguration config;    /* PCM player configuration*/
    SHIM_DECODER_STATES  state;   /* STATE of the device*/
    bool isPcmPlayerWeightConfigured;/*flag to check whether pcm player weight is configured by higher layers*/
}SHIM_PCM_PLAYER;

#ifdef SHIM_PCM_HELPER_SUPPORT
typedef enum _shim_pcm_device_state{
   SHIM_PCM_DEVICE_CLOSED,
   SHIM_PCM_DEVICE_OPENED,
   SHIM_PCM_DEVICE_CONFIGURED,
   SHIM_PCM_DEVICE_STOPPED,
   SHIM_PCM_DEVICE_RUNNING,
   SHIM_PCM_DEVICE_ERROR 
}SHIM_PCM_DEVICE_STATE;

typedef struct _shim_pcm_device {
    SHIM_PCM_DEVICE_STATE state;/*state of the PCM helper device*/
    bool isPcmhelperStarted;/*flag to check whether pcm helper device is started*/
}SHIM_PCM_HELPER_DEVICE;

typedef struct _shim_pcm_buffer {
    char buffer[PCM_BUFFER_SIZE]; /*buffer to hold the incoming pcm audio data from PCM helper*/
     int datalength;/*pcm incoming data length*/
    unsigned int pitch; /*pitch information of the incoming pcm data from helper*/
    struct _shim_pcm_buffer *next;/*pointer to next node of the linked list*/
   
}SHIM_PCM_BUFFER;

typedef struct _shim_pcm_data {
xpcm_handle_t *pcmHandler;
UBYTE dev_no;
int pcmplayer_no;
bool used ;
}SHIM_PCM_DATA;
#endif /*SHIM_PCM_HELPER_SUPPORT*/
#endif
