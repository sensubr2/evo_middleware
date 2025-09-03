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
 *  File Name           :  shim_decoder.c
 *  Author               :
 *  Originated          :  18/11/2008
 *
 *  Description         :  Implementation of Video decoder module
 *
 ******************************************************************************
 *  Modification History  (Ref. CVS for Modification History)
 *  ---------------------------------------------------------------------------
 *  $Revision:   1.0  $$Author:                             $$Date:                                    $
 *  $Revision:   1.1  $$Author:   Sridhar Gaddam  $$Date:   Nov 18 2008 19:09:29  $
 *******************************************************************************/
/*
CQ=>ULive00476450 - Shim has to use cdi proxy for polling on audio and video decoders v1.35
CQ=>ULive00751793=>Attenuating the audio decoder output run time at the audio mixer level in order to mix the PCM tone to be generated v1.50
CQ=>ULive00775699 - Trickmodes does not function in Radio Service Playback content.-Clone of ULive00677921. v1.54
CQ=> ULive00795607 - PVR/DVRLite changes on shim 2.0 for ST v1.72
CQ=>ULive00865827-Compiltion warnings seen on DBS platforms v1.78
CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87
CQ=>ULive00998993 - NonTS playback not working v2.34
CQ=>ULive00998993 - Warning Removal - v2.36
CQ=>ULive01127736-provide closed caption data to CORE and insert the CC data on VBI v2.50
CQ=>ULive01267629 - Implement the PIP feature in SHIM CI_284
CQ=> ULive01504469 - Channel  change happening in PiP window CI_315
CQ=>ULive01715865-[PIP] - Audio loss is seen on catch upto live when PIP is in progress CI_344
CQ=>ULive01729315 - CLONE of 1729154: A/v of the downloaded PDL asset is not seen when we accept the remind me pop up while HT - CI_365
CQ=>ULive01741319 - Initial SHIM transcoding changes CI_373
CQ=> ULive01750533-Implement HTTP Smooth Streaming(HSS) feature support CI_387
CQ=>ULive01506568 - Transcoding support in SHIM CI_397
CQ=> ULive01738313 - Watermarking feature support - CI_0427
CQ=>ULive01942233 - Changes to Attach the audio decoder to clocksync while setting the Audio PID - CI_438
CQ=>ULive01942310 -  using this CQ to remove warning CI_440
CQ=>ULive01948364 - Removing the viewport disabling at stop video for transcoding scenario CI_447
CQ=>ULive01936743 - [PIP-DevTesting] Unexpected behaviour is seen when PIP is swapped with main window having unauthorized service CI_450
CQ=>ULive02060612 - Video coming in shrunken window in composite output when coming out of standby after streaming CI_458
CQ=>ULive01502019-Implement the Passive Standby Suspend feature CI_501
*/

#include <stdio.h>
#include <stdarg.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <stropts.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <poll.h>
#include <time.h>

/* CDI Headers */
#include <common.h>
#define PTS   VIDEO_PTS /* CQ-148249 */
#include <videodecoder.h>
#undef PTS
#include <audiodecoder.h>
#include <clocksync.h>
#include <iframedecoder.h>
#include <decoderstreamformat.h>
#include <demuxcommon.h>
#ifdef CDI_ISSUE_10_SUPPORT
#include <pcmplayer.h>
#endif

/* HDI Headers */
#include "ucos.h"
#include "swconfig.h"
#include "type.h"
#include "xtvtypes.h"
#include "hditype.h"
#include "hdivideo.h"
#include "hdistill.h"
#include "hdidemux.h"
#include "hdievent.h"
#include "hx_vcr.h"
#include "hdicore.h"

#include "drvinit.h"
#include "drvaudioout.h"
#include "drvvideoout.h"
#include "cdi_proxy.h"
//#include "h2c_av.h"
#include "ms.h"
#include "shim_ip.h"
#ifdef IP_FRONTEND_SUPPORTED
#include "ipfrontend.h"
#endif
#include "shim_mswrapper.h"
//#include "drvdemux.h"
#include "shim_debug.h"
#include "shim_decoder.h"
#include "hdishim_av.h"
#include "shim_videodecoder.h"
#include "shim_dmx_priv.h"
#include "shim_audiodecoder.h"
#include "shim_surface.h"
#include "shim_viewport.h"
#include "shim_blender.h"
#include "swconfig.h"
#include "shim_denc.h"
#include <viewport.h>

#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif /*ENABLE_LP64_SUPPORT */

#ifdef SHIM_CONFIG_FEATURE_WATERMARKING
#include "shim_watermark.h"
extern WATERMARK_TARGET_DEVICE_TYPE gtargetDeviceType;
#endif /* SHIM_CONFIG_FEATURE_WATERMARKING */

extern SHIM_DENC_t g_SHIM_denc;
/******************************************************************************
 *  Variable declaration
 *******************************************************************************/
static ULONG DecoderTaskStack[DECODER_STACK_SIZE/ 4];

SHIM_DECODER_CONTEXT gSHIMDecoderContext[MAX_NUM_LOGICAL_DECODER];

#ifdef SHIM_TRANSCODING_FEATURE
SHIM_XCONNECTIONS_DB gSHIMXconnection[MAX_NUM_OF_SIMUL_XCONNECTION];
#endif /* SHIM_TRANSCODING_FEATURE */

extern SHIM_DMX_GROUP  shim_vdmx[];
extern SHIM_AUDIO_DECODER gAudioDecoder[];
extern SHIM_VIDEO_DECODER   gVideoDecoder[];
extern SHIM_SURFACE_t g_SHIM_surfaces[];
extern SHIM_BLENDER_t g_SHIM_blenders[];
extern BOOLEAN IsBoxWakupFromPstandbySuspend;
extern BOOLEAN gIsDeviceShared;

/******************************************************************************
 *  Function Prototypes
 *******************************************************************************/
extern HDI_STATUS SHIMInitializeVideoDecoder(void);
extern HDI_STATUS SHIMInitializeClockSync(void);
extern HDI_STATUS SHIMInitializeAudioDecoder(void);
extern HDI_STATUS SHIMInitializePCMPlayer(void);
extern HDI_STATUS SHIMSetupClockSyncDevice(int deviceno);
extern HDI_STATUS SHIMSetupVideoDecoder(int decoder);
extern HDI_STATUS SHIMConfigureVideoDecoder(int decoder);
extern HDI_STATUS SHIMSetupVideoSurface(int decoder);
extern HDI_STATUS SHIMSetupPCMPlayer(int pcmPlayer);
extern HDI_STATUS SHIMSetupAudioDecoder(int decoder);
extern HDI_STATUS SHIMConfigureAudioDecoder(int decoder);
extern HDI_STATUS SHIMAttachAudioDevices(uint8_t decoderNumber);
#ifdef ENABLE_LP64_SUPPORT
HDI_STATUS SHIMAttachVideoDecoderToClocksync(int decoder,intptr_t clocksync);
extern HDI_STATUS SHIMAttachAudioDecoderToClocksync(int decoder,intptr_t clocksync);
#else
extern HDI_STATUS SHIMAttachVideoDecoderToClocksync(int decoder,int clocksync);
extern HDI_STATUS SHIMAttachAudioDecoderToClocksync(int decoder,int clocksync);
#endif /*ENABLE_LP64_SUPPORT*/
extern HDI_STATUS CORESetAVDecodersXt (DEVICE_NO av_decoders);
extern HDI_STATUS CORESetDecoderCapabilitiesXt(DEVICE_NO device_no,DECODER_CAPABILITY *capabilities);
extern HDI_STATUS VOGetDecoderOutputCapabilities(DECODER_OUTPUT_CAPABILITY *pDecOpCaps);
extern  HDI_STATUS CORESetDecoderOutputXt (DEVICE_NO decoder,DECODER_OUTPUT_CAPABILITY *capability);
extern void SHIMVideoDecoderTask(void *pdata);
extern HDI_STATUS PidTypeToDecoderFormat(UBYTE pidType, int tsMode, uint32_t *pEncodedFormat,
                                        uint32_t *pStreamFormat, uint32_t *pStreamType);
extern HDI_STATUS SHIMConfigureVideoFormat(DEVICE_NO decoder,uint32_t encodedFormat,uint32_t streamFormat);
extern HDI_STATUS SHIMConfigureAudioFormat(DEVICE_NO decoder,uint32_t encodedFormat, uint32_t streamFormat);
extern HDI_STATUS SHIMGetVideoDecoderState(DEVICE_NO decoder, VIDEO_STATE *videoDecState);
extern HDI_STATUS SHIMGetAudioDecoderState(DEVICE_NO decoder, AUDIO_STATE *audioDecState);
extern HDI_STATUS SHIMStartVideoXt (DEVICE_NO decoder);
extern HDI_STATUS SHIMStopVideoXt (DEVICE_NO decoder, VIDEO_STOP_MODES video_stop_mode);
extern HDI_STATUS SHIMStartAudioXt(DEVICE_NO decoder);
extern HDI_STATUS SHIMStopAudioXt(DEVICE_NO decoder);

#ifdef SHIM_PIP_MASTER_CLOCK_SYNC_SUPPORT
extern HDI_STATUS SHIMInitialiseMasterClockDevice(void);
extern HDI_STATUS SHIMSetupMasterClockDevice(void);
#endif /* SHIM_PIP_MASTER_CLOCK_SYNC_SUPPORT */

HDI_STATUS SHIMInitializeDeviceDataStructures(void) ;
HDI_STATUS DecodersInit(void);
HDI_STATUS H2CAV_ConfigureDecoder(DEVICE_NO decoder, UBYTE pidType, int tsMode, USHORT esPid);
HDI_STATUS StopDecoders(XCONNECTION xcon);
HDI_STATUS StartDecoders(XCONNECTION xcon);
static HDI_STATUS  attachViewport(DEVICE_NO decoder1, DEVICE_NO decoder2);

bool SHIMAudioMixerGetattachedAudioDecoder(int audiomixerid,char *devname);
HDI_STATUS SHIMDeattachAudioMixer(int audiomixerid,char *devname);
HDI_STATUS SHIMDeattachSPDIFDevice( int iSPDIFindex,int decoderNumber );
HDI_STATUS SHIMAttachAudioMixer(int audiomixer,char *device)    ;
HDI_STATUS SHIMAttachSPDIFDevice(int iSPDIFindex,int decoderNumber);

#ifdef SHIM_TRANSCODING_FEATURE
HDI_STATUS SHIM_InitXconnection(void);
HDI_STATUS SHIM_SaveXconnections( XCONNECTION xconn  );
HDI_STATUS SHIM_FreeXconnection(XCONNECTION xconn);
HDI_STATUS SHIM_IsDisplayXconnection( XCONNECTION xconn,char *IsDisplay );
XCONNECTION SHIM_GetDisplayXconnection(void );
HDI_STATUS  SHIM_RestorePlaybackConnection(int blender,int alter_videodec);
extern int  SHIM_GetLogicalDecoderFromXconn(XCONNECTION xconn);
extern int  SHIM_AttachBlenderPathToSurface( int decoder,int blender);
#endif /* SHIM_TRANSCODING_FEATURE */

extern SHIM_VIEWPORT_t g_SHIM_viewports[];
extern SHIM_VIDEO_DECODER   gVideoDecoder[];

#ifdef NO_CODE
HDI_STATUS SHIMInitializeDecoderContext(void);
bool isPrimaryVideoDecoder(DEVICE_NO decoder);

HDI_STATUS SHIMInitializeDecoderContext(void)
{
    uint8_t logicalDecoderIndex;
    for(logicalDecoderIndex = 0; logicalDecoderIndex < MAX_NUM_LOGICAL_DECODER; logicalDecoderIndex ++)
    {
        gSHIMDecoderContext[logicalDecoderIndex].sem = OSSemCreate(1);

        if(gSHIMDecoderContext[logicalDecoderIndex].sem ==NULL)
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER, SHIM_LOG_ERROR, "Unable to create semaphore");
            return NOT_OK;
        }
    }

    return OK;
}

bool isPrimaryVideoDecoder(DEVICE_NO decoder)
{
    return gVideoDecoder[decoder].isPrimaryVideo;
}
#endif

/******************************************************************************
 * Function:      SHIMInitializeDeviceDataStructures()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will initialize the decoder components.
 ******************************************************************************/
HDI_STATUS SHIMInitializeDeviceDataStructures(void)
{
    HDI_STATUS retval=OK;

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_ENTRY,"");

    /* Initialize the Video Decoder data structures */
    retval = SHIMInitializeVideoDecoder();

    /* Initialize the Clock Sync data structures */
    retval |= SHIMInitializeClockSync();

#ifdef SHIM_PIP_MASTER_CLOCK_SYNC_SUPPORT
    /* Initialize the Master Clock Device data structures */
    retval |= SHIMInitialiseMasterClockDevice();
#endif

    /* Initialize the Audio Decoder data structures */
    retval |= SHIMInitializeAudioDecoder();

#ifdef PCM_PLAYER
    /* Initialize the PCM Player data structures */
    retval |= SHIMInitializePCMPlayer();
#endif

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_EXIT,"Status : %s",((retval == OK)?"SUCCESS":"ERROR"));
    return retval;
}

/******************************************************************************
 * Function:      AudioDecodersInit
 * Inputs:        None
 * Ouputs:        None
 * Returns:      HDI_STATUS : OK/NOT_OK
 * Description:  Initializes the audio decoder
 ******************************************************************************/
HDI_STATUS AudioDecodersInit(void)
{
    HDI_STATUS result = OK;
    uint8_t i;

    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY," ");

    /*1. PCM player init*/
#if defined(PCM_PLAYER)
    for (i=0;i<MAX_NO_PCM_PLAYER;i++)
    {
        result=SHIMSetupPCMPlayer(i);
        if (result != OK)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMSetupPCMPlayer returned error result=%d",result);
        }
    }
#endif

    /*2. Audio decoder init*/
    for (i=0;i<MAX_NO_AUDIO_DECODER;i++)
    {
        result=SHIMSetupAudioDecoder(i);
        if (result != OK)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMSetupAudioDecoder returned error result=%d",result);
            result=NOT_OK;
            break;
        }

        /*Only audio decoder zero is attached at the bootup,if different decoder is chosen dynamically than this attachments should be made again*/
        if ( 0 == i )
        {
           /*Attach the audio Decoder to the audio devices*/
           result = SHIMAttachAudioDevices(i);
           if (result != OK)
           {
               AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMAttachAudioDevices returned error result=%d",result);
               result = NOT_OK;
               break;
           }
        }
        /* Configure the audio decoder */
        result=SHIMConfigureAudioDecoder(i);
        if (result != OK)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMConfigureAudioDecoder returned result=%d",result);
            result=NOT_OK;
            break;
        }
    }


    /*3. Audio clock sync attach*/
    if (MAX_NO_AUDIO_DECODER <= MAX_NUM_CLOCKSYNCS)
    {
        for (i=0;i<MAX_NO_AUDIO_DECODER; i++)
        {
            result=SHIMAttachAudioDecoderToClocksync(i,i);
            if (result != OK)
            {
                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMAttachVideoDecoderToClocksync returned error result=%d",result);
                result=NOT_OK;
                break;
            }
        }
    }
    else
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_FATAL,
                    "unsupported configuration!MAX_NO_AUDIO_DECODER[%d] is less than MAX_NUM_CLOCKSYNCS[%d]",
                    MAX_NO_AUDIO_DECODER, MAX_NUM_CLOCKSYNCS);
    }

    return result;
}

/******************************************************************************
 * Function:      DecodersInit
 * Inputs:         None.
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function initialises the Audio and Video Decoders.
 ******************************************************************************/
HDI_STATUS DecodersInit(void)
{
    HDI_STATUS result = OK;
    UBYTE os_err;
    uint8_t i;
    DECODER_CAPABILITY decCaps;
    DECODER_OUTPUT_CAPABILITY decOpCaps[MAX_NUM_AV_DECODERS];

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_ENTRY," ");

    if(( !IsBoxWakupFromPstandbySuspend ) && (!(gIsDeviceShared == TRUE)))
    {
        for (i=0;i<MAX_NUM_LOGICAL_DECODER; i++)
        {
            gSHIMDecoderContext[i].ClockSyncDeviceNr = SHIM_DECODER_INVALID;
            gSHIMDecoderContext[i].bIsMasterClock = FALSE;
        }
    }
    do
    {
        if( (!IsBoxWakupFromPstandbySuspend) && (!(gIsDeviceShared == TRUE)))
        {
            /* Initialize the data structures of all the decoder components */
            result=SHIMInitializeDeviceDataStructures();
            if (result !=OK)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"SHIMInitializeDeviceDataStructures returned failed.");
                result = NOT_OK;
                break;
            }
        }

        for (i=0;i<MAX_NUM_CLOCKSYNCS; i++)
        {
            result = SHIMSetupClockSyncDevice(i);
            if (result != OK)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"SHIMSetupClockSyncDevice returned error.");
                result=NOT_OK;
                break;
            }
        }

        /* If there was an error in SHIMSetupClockSyncDevice api, then we have to break here */
        if (result != OK) break;

#ifdef SHIM_PIP_MASTER_CLOCK_SYNC_SUPPORT
     if (MAX_NUM_CLOCKSYNCS > 1) /* if there is more than one ClockSync device MasterClock device shall be used */
       {
        SHIMSetupMasterClockDevice();
       }
#endif /* SHIM_PIP_MASTER_CLOCK_SYNC_SUPPORT */

        for (i=0;i<MAX_NO_VIDEO_DECODER; i++)
        {
            result=SHIMSetupVideoDecoder(i);
            if (result != OK)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"SHIMSetupVideoDecoder returned error");
                result=NOT_OK;
                break;
            }

            result=SHIMConfigureVideoDecoder(i);
            if (result != OK)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"SHIMConfigureVideoDecoder returned error");
                result=NOT_OK;
                break;
            }

            /* This routine will setup and configure the surfaces and will attach the viewport device to that surface */
            result=SHIMSetupVideoSurface(i);
            if (result != OK)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"SHIMSetupVideoSurface returned error");
                result=NOT_OK;
                break;
            }
        }

        /* If there was an error in setting up the video decoder components then we have to break here */
        if (result != OK) break;

#if defined(PCM_PLAYER)
        for (i=0;i<MAX_NO_PCM_PLAYER;i++)
        {
            result=SHIMSetupPCMPlayer(i);
            if (result != OK)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"SHIMSetupPCMPlayer returned error");
            }
        }
#endif

        for (i=0;i<MAX_NO_AUDIO_DECODER;i++)
        {
            result=SHIMSetupAudioDecoder(i);
            if (result != OK)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"SHIMSetupAudioDecoder returned error");
                result=NOT_OK;
                break;
            }

            /*Only audio decoder zero is attached at the bootup,if different decoder is chosen dynamically than this attachments should be made again*/
            if ( 0 == i )
            {
               /*Attach the audio Decoder to the audio devices*/
               result = SHIMAttachAudioDevices(i);
               if (result != OK)
               {
                   VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"SHIMAttachAudioDevices returned error");
                   result = NOT_OK;
                   break;
               }
            }
            /* Configure the audio decoder */
            result=SHIMConfigureAudioDecoder(i);
            if (result != OK)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"SHIMConfigureAudioDecoder returned error");
                result=NOT_OK;
                break;
            }
        }

        /* If there was an error in setting up the audio decoder components then we have to break here */
        if (result != OK) break;
        if (MAX_NO_VIDEO_DECODER == MAX_NUM_CLOCKSYNCS)
        {
                for (i=0;i<MAX_NO_VIDEO_DECODER; i++)
                {
                    result=SHIMAttachVideoDecoderToClocksync(i,i);
                    if (result != OK)
                    {
                        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"SHIMAttachVideoDecoderToClocksync returned error");
                        result=NOT_OK;
                        break;
                    }
                }
        }
        else
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_FATAL,
                        "unsupported configuration!MAX_NO_VIDEO_DECODER[%d] not matched with MAX_NUM_CLOCKSYNCS[%d]",
                        MAX_NO_VIDEO_DECODER, MAX_NUM_CLOCKSYNCS);
#ifdef NO_CODE
            /* Currently we have only one clocksync and video decoder, hence connecting video
               decoder 0 to clock sync 0. This logic has to be revisited if we have more than one device */

                result=SHIMAttachVideoDecoderToClocksync(0,0);
                if (result != OK)
                {
                    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"SHIMAttachVideoDecoderToClocksync returned error");
                    result=NOT_OK;
                    break;
                }
#endif
        }

        if (MAX_NO_AUDIO_DECODER <= MAX_NUM_CLOCKSYNCS)
        {
            for (i=0;i<MAX_NO_AUDIO_DECODER; i++)
            {
                result=SHIMAttachAudioDecoderToClocksync(i,i);
                if (result != OK)
                {
                    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"SHIMAttachVideoDecoderToClocksync returned error");
                    result=NOT_OK;
                    break;
                }
            }
        }
        else
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_FATAL,
                        "unsupported configuration!MAX_NO_AUDIO_DECODER[%d] is less than MAX_NUM_CLOCKSYNCS[%d]",
                        MAX_NO_AUDIO_DECODER, MAX_NUM_CLOCKSYNCS);
        }

        if((!IsBoxWakupFromPstandbySuspend) && (!(gIsDeviceShared == TRUE)))
        {
            for (i=0;i<MAX_NUM_LOGICAL_DECODER; i++)
            {
                gSHIMDecoderContext[i].ClockSyncDeviceNr = i; /* initial assignments */
            }

            /* Core assumes there should be equal number of audio and video decoders.
               Also currently core has support for only 1 decoder. */
            CORESetAVDecodersXt(MAX_NUM_AV_DECODERS);

/* Assumptions:
 * number of AV decoders always considered as equivalent to number of video decoders
 * number of video decoders is always greater than or equal to number of audio decoders
 */
            for (i=0;i<MAX_NUM_AV_DECODERS;i++)
            {
                decCaps.capability = 0;

            if ((MAX_NO_AUDIO_DECODER <  MAX_NUM_AV_DECODERS)
                    && i == (MAX_NUM_AV_DECODERS-1) )
            {
                decCaps.capability = DEC_VIDEO;
            }
            else
            {
                decCaps.capability = DEC_AUDIO;
                decCaps.capability |= DEC_VIDEO;
            }

                /* Inform CORE the capabilities of the decoder */
                CORESetDecoderCapabilitiesXt(i, &decCaps);
            }

            for (i=0;i<MAX_NUM_AV_DECODERS; i++)
            {
                result = VOGetDecoderOutputCapabilities(&decOpCaps[i]);
                if (result != OK)
                {
                    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"VOGetDecoderOutputCapabilities returned error");
                    result=NOT_OK;
                    break;
                }

                result = CORESetDecoderOutputXt(i, &decOpCaps[i]);
                if(result != OK)
                {
                    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"CORESetDecoderOutputXt returned error ");
                    result=NOT_OK;
                    break;
                }
            }

#ifndef MS_POLLING_VIDEO_DECODER
            /* Create a DECODER Task to monitor the events from the video decoder device */
            os_err = (UBYTE)OSAddTask(SHIMVideoDecoderTask, DECODER_PRIORITY, DecoderTaskStack, DECODER_STACK_SIZE);
            if (os_err != OS_NO_ERR)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Could not create SHIMDecoderTask. retval = %d",os_err);
                result=NOT_OK;
                break;
            }
#endif
        }
        else
        {
            SHIM_StartStopVideoDecoderTask(0, FALSE);
        }

#ifdef SHIM_TRANSCODING_FEATURE
       SHIM_InitXconnection();
#endif /* SHIM_TRANSCODING_FEATURE */

#ifdef SHIM_CONFIG_FEATURE_WATERMARKING
    result = SHIM_WatermarkingSetup();
        if(result != OK)
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"SHIM_WatermarkingSetup returned error ");
            result=NOT_OK;
            break;
        }
#endif /* SHIM_CONFIG_FEATURE_WATERMARKING */
    }while (0);

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_EXIT,"Status : %s",((result == OK)?"SUCCESS":"ERROR"));
    return result;
}

/******************************************************************************
 * Function:      H2CAV_ConfigureDecoder
 * Inputs:        decoder - Identifies the decoder.
 *                    pidType - Type of pid
 *                    tsMode - transmission mode
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will configure the audio and video decoders.
 ******************************************************************************/
HDI_STATUS H2CAV_ConfigureDecoder(DEVICE_NO decoder, UBYTE pidType, int tsMode, USHORT esPid)
{
    uint32_t encodedFormat;
    uint32_t streamFormat;
    uint32_t streamType;
    HDI_STATUS status = OK;

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_ENTRY,"logical Decoder  :%d, PidType  :%d, TsMode : %d",decoder,pidType,tsMode);

       /* Get the av parameters based on the type of pid and the transmission mode */
    status = PidTypeToDecoderFormat(pidType, tsMode, &encodedFormat, &streamFormat, &streamType);
    if (status !=OK)
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"***H2CAV_ConfigureDecoder: PidTypeToDecoderFormat returned %u\n", status);
        status=NOT_OK;
    }
    else
    {
    if (!IS_VALID_LOGICAL_DECODER(decoder))
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid logical decoder id passed %d",
                                                                (int)decoder);
        return PARAMETER_ERROR;
    }

        if (streamType == DEC_VIDEO)
        {
            if (SHIM_DECODER_INVALID != gSHIMDecoderContext[decoder].decoderContext.VideoDecoderNr)
            {
                {
                    /* Its a video stream. Configure the video decoder with the new encoding and stream formats  */
                    status = SHIMConfigureVideoFormat(gSHIMDecoderContext[decoder].decoderContext.VideoDecoderNr,
                                                            encodedFormat,
                                                            streamFormat);
                    if (status != OK)
                    {
                        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"SHIMConfigureVideoFormat returned error");
                        status = NOT_OK;
                    }
                }


#ifdef SHIM_CONFIG_FEATURE_WATERMARKING
            if (gtargetDeviceType == WATERMARK_TARGET_DEVICE_VIDEO
                || gtargetDeviceType == WATERMARK_TARGET_DEVICE_AUDIO_VIDEO)
            {
                SHIM_WatermarkingAttachTarget(gSHIMDecoderContext[decoder].decoderContext.VideoDecoderNr,
                                WATERMARK_TARGET_DEVICE_VIDEO,
                                esPid,
                                encodedFormat);
             }
#endif /* SHIM_CONFIG_FEATURE_WATERMARKING */

            }
            else
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"VideoDecoderNr is invalid");
            }
        }
        else /* audio case */
        {
                /* Its a audio stream. Configure the audio decoder with the new encoding and stream formats  */
            if (SHIM_DECODER_INVALID != gSHIMDecoderContext[decoder].decoderContext.AudioDecoderNr)
            {
                {
                    status= SHIMConfigureAudioFormat(gSHIMDecoderContext[decoder].decoderContext.AudioDecoderNr,
                                                                    encodedFormat,
                                                                    streamFormat);
                    if (status != OK)
                    {
                        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"SHIMConfigureAudioFormat returned error");
                        status = NOT_OK;
                    }
                }
#ifdef SHIM_CONFIG_FEATURE_WATERMARKING
            if (gtargetDeviceType == WATERMARK_TARGET_DEVICE_AUDIO
                || gtargetDeviceType == WATERMARK_TARGET_DEVICE_AUDIO_VIDEO)
            {
                SHIM_WatermarkingAttachTarget(gSHIMDecoderContext[decoder].decoderContext.AudioDecoderNr,
                                WATERMARK_TARGET_DEVICE_AUDIO,
                                esPid,
                                encodedFormat);
             }
#endif /* SHIM_CONFIG_FEATURE_WATERMARKING */

            }
            else
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"AudioDecoderNr is invalid");
            }
        }
    }

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_EXIT,"Status : %s",((status == OK)?"SUCCESS":"ERROR"));
    return status;
}

/******************************************************************************
 * Function:      StopDecoders
 * Inputs:        xcon - Identifies the xConnection.
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will stop the audio and video decoding process.
 ******************************************************************************/
HDI_STATUS StopDecoders(XCONNECTION xcon)
{
    HDI_STATUS result = OK;
    DEVICE_NO           x_demux_dev_no;
    PRODUCER_DEV_TYPE   x_prod_type;
    DEVICE_NO           x_prod_dev_no;
    CONSUMER_DEV_TYPE   x_cons_type;
    DEVICE_NO           x_cons_dev_no;
    VIDEO_STATE videoDecState;
    AUDIO_STATE audioDecState;

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_ENTRY,"XConnection  :%d",xcon);

    result = COREResolveXconnectionXt(xcon,&x_demux_dev_no, &x_prod_type, &x_prod_dev_no, &x_cons_type, &x_cons_dev_no);
    if (result != OK)
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"COREResolveXconnectionXt returned error");
        return  NOT_OK;
    }

    /* If Consumer type is other than Decoder then nothing to do just return. */
    if (x_cons_type != CDT_DECODER)
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"Consumer is not the decoder, hence returning.");
        return result;
    }

    if (!IS_VALID_LOGICAL_DECODER(x_cons_dev_no))
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid logical decoder id passed %d",
                                                                (int)x_cons_dev_no);
        return PARAMETER_ERROR;
    }

    /* Get the current state of the decoder if it is running then stop it, otherwise nothing to do. */
    if (SHIM_DECODER_INVALID != gSHIMDecoderContext[x_cons_dev_no].decoderContext.VideoDecoderNr
        && ((SHIMGetVideoDecoderState(gSHIMDecoderContext[x_cons_dev_no].decoderContext.VideoDecoderNr,&videoDecState) == OK )
        && ( videoDecState == VIDEO_RUNNING) ))
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"Video Decoder is currently running, stopping the decoder.");
        result = SHIMStopVideoXt(gSHIMDecoderContext[x_cons_dev_no].decoderContext.VideoDecoderNr, FZ_DEFAULT);
    }

    if (SHIM_DECODER_INVALID != gSHIMDecoderContext[x_cons_dev_no].decoderContext.AudioDecoderNr
        && ((SHIMGetAudioDecoderState(gSHIMDecoderContext[x_cons_dev_no].decoderContext.AudioDecoderNr,&audioDecState) == OK )
        && ( audioDecState == AUDIO_RUNNING) ))
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"Audio Decoder is currently running, stopping the decoder.");
        result |= SHIMStopAudioXt(gSHIMDecoderContext[x_cons_dev_no].decoderContext.AudioDecoderNr);
    }
    else
    {
       VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"AudioDecoderNr is invalid");
    }

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_EXIT,"Status : %s",((result == OK)?"SUCCESS":"ERROR"));
    return result;
}

/******************************************************************************
 * Function:      StartDecoders
 * Inputs:        xcon - Identifies the xConnection.
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will start the audio and video decoding process.
 ******************************************************************************/
HDI_STATUS StartDecoders(XCONNECTION xcon)
{
    HDI_STATUS result = OK;
    DEVICE_NO           x_demux_dev_no;
    PRODUCER_DEV_TYPE   x_prod_type;
    DEVICE_NO           x_prod_dev_no;
    CONSUMER_DEV_TYPE   x_cons_type;
    DEVICE_NO           x_cons_dev_no;
    int                 tschannel_no = 0;
    int                 dmx_group_no = 0;
    SHIM_DMX_TSCHANNEL  *tschannel;
    SHIM_DMX_TPID_FILTER  *tpidfilter;
    int found; /* identifies whether clock filter or a desired filter consumer type is already available in the tschannel */
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
        PRODUCER_DEV_TYPE prod_dev_type;
        PRODUCER_DEV_SUB_TYPE prod_sub_type;
#endif /*  SHIM_IP_HTTP_NONTS_PLAYBACK */

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_ENTRY,"[NONTS_SECURE] XConnection  :%d",xcon);

    result = COREResolveXconnectionXt(xcon,&x_demux_dev_no, &x_prod_type, &x_prod_dev_no, &x_cons_type, &x_cons_dev_no);
    if(result != OK)
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"COREResolveXconnectionXt returned error", result);
        return  NOT_OK;
    }

    if (!IS_VALID_LOGICAL_DECODER(x_cons_dev_no))
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid logical decoder id passed %d",
                                                                (int)x_cons_dev_no);
        return PARAMETER_ERROR;
    }

    /* If Consumer type is other than Decoder then nothing to do, just return. */
    if(x_cons_type != CDT_DECODER)
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"Consumer is not the decoder, hence returning.");
        return result;
    }

    VALIDATE_DMX_TSCHANNEL_NO(x_demux_dev_no);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(x_demux_dev_no, tschannel_no, dmx_group_no);

    result = dmx_tschannel_get_instance(dmx_group_no, tschannel_no, (SHIM_DMX_TSCHANNEL **)&tschannel);
    if(result != OK)
    {
      VIDEODECODER_DBG(FEATURE_VIDEODECODER, SHIM_LOG_ERROR, "dmx_tschannel_get_instance() FAILED");
      return  NOT_OK;
    }

#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
    result =  COREGetProducerDevInfo(
                        xcon,
                        &prod_dev_type,
                        &prod_sub_type);

    if (OK != result )
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR," COREGetProducerDevInfo failed xconnection %d", xcon);
    }
#endif

    tpidfilter = shim_vdmx[dmx_group_no].tpid_data;
    result =  dmx_tschannel_find_consumer_type(
                    tschannel, SHIM_DMX_FILTER_CONSUMER_VIDEO_DECODER, (SHIM_DMX_TPID_FILTER **) &tpidfilter, &found);

    if(result != OK)
    {
      VIDEODECODER_DBG(FEATURE_VIDEODECODER, SHIM_LOG_ERROR, "dmx_tschannel_find_consumer_type(VIDEO DECODER) FAILED");
      return  NOT_OK;
    }

#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
    /* For PRODUCER_DEV_SUB_TYPE_NONTS, TRUE == found check is not applicable since it is memory based. So skiping this check now.
       Revisit this check, if demux based non-ts xconnections are introduced in future. */
    if ( ((TRUE == found)
        || (prod_sub_type ==  PRODUCER_DEV_SUB_TYPE_NONTS)
        || (prod_sub_type ==  PRODUCER_DEV_SUB_TYPE_NONTS_SECURE))
#else
    if ( TRUE == found
#endif
        && SHIM_DECODER_INVALID != gSHIMDecoderContext[x_cons_dev_no].decoderContext.VideoDecoderNr)
    {
        /* Start the video decoder */
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"[NONTS_SECURE] Starting the Video Decoder.");
#ifdef SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY
        result = SHIMStartVideoXt(gSHIMDecoderContext[x_cons_dev_no].decoderContext.VideoDecoderNr);
#else  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY */
        result = SHIMStartVideoXt(x_cons_dev_no);
#endif  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY */

         if (result != OK)
        {
           VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Start Video Decoder Failure");
        }
    }

    result =  dmx_tschannel_find_consumer_type( tschannel, SHIM_DMX_FILTER_CONSUMER_AUDIO_DECODER, (SHIM_DMX_TPID_FILTER **) &tpidfilter, &found);
    if(result != OK)
    {
      DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "dmx_tschannel_find_consumer_type(AUDIO DECODER) FAILED");
      return  NOT_OK;
    }

#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
    /* For PRODUCER_DEV_SUB_TYPE_NONTS, TRUE == found check is not applicable since it is memory based. So skiping this check now.
       Revisit this check, if demux based non-ts xconnections are introduced in future. */
    if ( ((TRUE == found)
        || (prod_sub_type ==  PRODUCER_DEV_SUB_TYPE_NONTS)
        || (prod_sub_type ==  PRODUCER_DEV_SUB_TYPE_NONTS_SECURE))
#else
    if (TRUE == found
#endif
        && SHIM_DECODER_INVALID != gSHIMDecoderContext[x_cons_dev_no].decoderContext.AudioDecoderNr)
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"[NONTS_SECURE] Starting the Audio Decoder.");
              /* Start the audio decoder */

        result = SHIMStartAudioXt(gSHIMDecoderContext[x_cons_dev_no].decoderContext.AudioDecoderNr);
       if (result != OK)
       {
           VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Start Audio Decoder Failure");
       }
    }

    /* Return Success if PID is not success. */
    if (result == NO_PID)
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"PID is not set, returning Success");
        result = OK;
    }

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_EXIT,"Status : %s",((result == OK)?"SUCCESS":"ERROR"));
    return result;
}


HDI_STATUS  HDISwapVideo(DEVICE_NO decoder_a, DEVICE_NO decoder_b)
{
    HDI_STATUS HdiStatus = OK;
    DEVICE_NO decoder1,decoder2;
    int surfaceIndex;

    VIDEOOUT_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERFACE_ENTRY,"For decoder_a[%d] decoder_b[%d]",decoder_a, decoder_b);

    do
    {
        if (!IS_VALID_LOGICAL_DECODER(decoder_a))
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid decoder id passed %d",(int)decoder_a);
            HdiStatus = PARAMETER_ERROR;
            break;
        }

        if (!IS_VALID_LOGICAL_DECODER(decoder_b))
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid decoder id passed %d",(int)decoder_b);
            HdiStatus = PARAMETER_ERROR;
            break;
        }

        decoder1 = gSHIMDecoderContext[decoder_a].decoderContext.VideoDecoderNr;
        decoder2 = gSHIMDecoderContext[decoder_b].decoderContext.VideoDecoderNr;

        HdiStatus = attachViewport(decoder1, decoder2);//primary to pip

        if (HdiStatus == OK)
        {
            HdiStatus = attachViewport(decoder2, decoder1); //pip to primary

            if (HdiStatus == OK)
            {
                for(surfaceIndex = 0; surfaceIndex < MAX_NUM_SURFACES; surfaceIndex++)
                {
                    VoUpdateSwappedViewport(surfaceIndex);
                }
            }
            else
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,
                                    "second attach-Viewport failed decoder_a[%d] decoder_b[%d]",(int)decoder_a,decoder_b);
                HdiStatus = NOT_OK;
                break;
            }
        }
        else
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,
                                "first attach-Viewport failed decoder_a[%d] decoder_b[%d]",(int)decoder_a,decoder_b);
            HdiStatus = NOT_OK;
            break;
        }
    } while(0);

    VIDEOOUT_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERFACE_EXIT,"Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

static HDI_STATUS  attachViewport(DEVICE_NO decoder, DEVICE_NO decoder2)
{
    uint32_t    blender_idx;
    int          viewportId,viewportIndex;
    ViewportAttach viewportAttach;
    int retval = NOT_OK;
	bool enable = TRUE;

   VIDEOOUT_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERFACE_ENTRY,"For decoder1[%d] decoder2[%d]",decoder, decoder2);

   viewportAttach.flipFlag=VIEWPORT_FLIP_NONE;
   viewportAttach.surfaceId=gVideoDecoder[decoder].videoSurfaceNumber;

    for (blender_idx=0; blender_idx < SHIM_VIDEO_BLENDER_MAX; blender_idx++)
    {
        VIDEOOUT_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"For blender_idx[%d]",blender_idx);

        retval=VoGetAttachedViewportIdToSwap(decoder, blender_idx, gVideoDecoder[decoder2].videoSurfaceNumber, &viewportId,&viewportIndex);
        if (retval != OK
                    || viewportId == SHIM_VIEWPORT_LEVEL_INVALID)
        {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"VoGetViewportIdToAttachSurface failed. viewportId = %d, continue to find the viewport for the next blender",viewportId);
                retval = NOT_OK;
                continue;
        }

        VoUpdateViewportToSwap(viewportAttach.surfaceId,viewportId);

#ifdef SHIM_CONFIG_WORKAROUND_VIEWPORT_OPEN_CLOSE
        SHIM_VIEWPORT_Device_Close(viewportId);
        sprintf(g_SHIM_viewports[viewportId].name, "%s%u", VIEWPORT_DEVICE_X, viewportId);
        SHIM_VIEWPORT_Device_Open(viewportId,g_SHIM_viewports[viewportId].name);
#endif /* SHIM_CONFIG_WORKAROUND_VIEWPORT_OPEN_CLOSE */

        retval=VoReAttachViewportToSurface(viewportAttach,viewportId);
        if (retval != OK)
        {
             VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"VoAttachViewportToSurface failed. result = %d",retval);
             retval = NOT_OK;
             continue;
        }

		/*
		 * Enable viewport only when the first frame have been presented.
		 */
		if ((gVideoDecoder[decoder].bIsVideoPlaneEnabledByCore) && (gVideoDecoder[decoder].bIsVideoBlanked == FALSE))
		{
			enable = TRUE;
		}
		else
		{
			enable = FALSE;
		}

		/* Enable/Disable the viewports */
		retval = VoViewPortEnable((uint8_t)viewportId, enable);
		if ( retval != OK)
		{
			VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"VoViewPortEnable returned failure. result = %d Viewport[%d] Flag[%d] ",retval, viewportId, gVideoDecoder[decoder].bIsVideoPlaneEnabledByCore);
			retval = NOT_OK;
			continue;
		}

    }

    VIDEOOUT_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERFACE_ENTRY,"");

    return retval;
}

/*
  * In case of PIP, SHIM does the attachments [of Viewport->Surface->VideoDecoder] of both primary and secondary
  * during the initialisation time. When HDISetDecoderContext is called SHIM updates only its decoder structure.
  *
  * to swap: finding the decoder's surface and its viewports are handled in HDISwapVideo
  *
  * expected call sequences from CORE.
  * 1) HDISetDecoderContext might be called from single thread.
  * 2) for CH change, CORE should call Stop Video, Stop Audio first and after calling this API CORE should call Start Video & Start Audio
  * 3) for PIP Swap, however CORE should call Stop Audio. Its fine if CORE calls stop video also.
  * if not, if there is any unexpected behaviour due to this sequence CORE should call stop video.
  * 4) SHIM need not revert the updated context information when there is failure from driver during Swap.
  * CORE has to take care the respective action based on the error code which SHIM returns
  */
HDI_STATUS  HDISetDecoderContext(DEVICE_NO decoder, HDI_DECODER_CONTEXT *decoder_context)
{
    HDI_STATUS HdiStatus = OK;
    DEVICE_NO videoDecoderIdx;

    VIDEOOUT_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERFACE_ENTRY,"For decoder =%d",decoder);

    do
    {
        if (!IS_VALID_LOGICAL_DECODER(decoder))
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid decoder id passed %d",
                                                                        (int)decoder);
            HdiStatus = PARAMETER_ERROR;
            break;
        }

        if (!IS_VALID_LOGICAL_DECODER(decoder_context->VideoDecoderNr[0]))
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid Video decoder id passed %d",
                                                                        (int)decoder_context->VideoDecoderNr[0]);
            HdiStatus = PARAMETER_ERROR;
            break;
        }

#if 0
        if ( decoder_context->isPrimary == TRUE
         && (!IS_VALID_LOGICAL_DECODER(decoder_context->AudioDecoderNr[0])))
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid Audio decoder id passed %d",
                                                                        (int)decoder_context->AudioDecoderNr[0]);
            HdiStatus = PARAMETER_ERROR;
            break;
        }
#endif
         gSHIMDecoderContext[decoder].decoderContext.isPrimary = decoder_context->isPrimary;
         gSHIMDecoderContext[decoder].decoderContext.VideoDecoderNr = decoder_context->VideoDecoderNr[0];
         gSHIMDecoderContext[decoder].decoderContext.AudioDecoderNr = decoder_context->AudioDecoderNr[0];
         gSHIMDecoderContext[decoder].decoderContext.no_video_decoders = decoder_context->no_video_decoders;
         gSHIMDecoderContext[decoder].decoderContext.no_audio_decoders = decoder_context->no_audio_decoders;
#ifdef SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY
         gSHIMDecoderContext[decoder].ClockSyncDeviceNr=gSHIMDecoderContext[decoder].decoderContext.VideoDecoderNr;
#endif  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY */
         videoDecoderIdx = gSHIMDecoderContext[decoder].decoderContext.VideoDecoderNr;

         gVideoDecoder[videoDecoderIdx].isPrimaryVideo = gSHIMDecoderContext[decoder].decoderContext.isPrimary;

        /* BEGIN_IRIS_LIVE_FIX_MOSAIC_IAPP_AUDIO_LOSS */
        /* PURPOSE: Assign current xconnection with audio decoder when exit from mosaic */
#if defined(SHIM_ENABLE_DAI_SDK_SWESP) || defined (IRIS_LIVE_FIX)
/* This change is profiled under SHIM_ENABLE_DAI_SDK_SWESP since SWESP is dependent
 * on the valid xconnection being set in the decoder. Will discuss with moderator
 * to understand if this can be applied without profiling */


        /* When exiting from interactive app (mosaic) back to LIVE viewing,
         * EPG/AppEngine/CORE invokes below sequence,
         *
         * 1) XCDecoderConfig() for new XCON invokes HDISetDecoderContext()
         *    with vidDec 0 and audDec -1 (audio disabled by interactive app
         *    but not yet enabled)
         * 2) XCDecoderConfig() invokes HDIEnableDecoderXt(). Since audDec
         *    is -1, HDIEnableDecoderXt does not set
         *    gAudioDecoder[tmpAudioDecoder].xconnection to new XCON
         * 3) AppEngine APIUpdateContext(CONTEXT_TYPE_COMPONENT) enabling
         *    audio which results in HDISetDecoderContext() call with
         *    vidDec 0 and audDec 0
         * 4) SHIMConfigureAudioFormat() called from HDISHIM_SetConsumerPidsXt()
         *    but since gAudioDecoder[dec].xconnection set to
         *    XCONNECTION_INVALID, DEMUX input mode configured instead of MEMORY
         *    input mode. This results in AUDIO LOSS
         *
         * To solve this problem, we are updating gAudioDecoder[dec].xconnection
         * from HDISetDecoderContext() call (3rd step above)
         */

        if (decoder_context->xconnection != XCONNECTION_INVALID)
        {
            DEVICE_NO audioDecoderIdx = gSHIMDecoderContext[decoder].decoderContext.AudioDecoderNr;

            if (decoder_context->xconnection != gAudioDecoder[audioDecoderIdx].xconnection)
            {
                AUDIODECODER_DBG(FEATURE_AUDIODECODER, SHIM_LOG_MILESTONE,
                                "Updating AudioDecoder XCON from %u to %u",
                                gAudioDecoder[audioDecoderIdx].xconnection,
                                decoder_context->xconnection);
                gAudioDecoder[audioDecoderIdx].xconnection = decoder_context->xconnection;
            }
        }
#endif /* SHIM_ENABLE_DAI_SDK_SWESP || IRIS_LIVE_FIX */
        /* END_IRIS_LIVE_FIX_MOSAIC_IAPP_AUDIO_LOSS */


         VIDEOOUT_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"x-conn[%d] isPrimary[%u] VideoDecoderNr[%d] AudioDecoderNr[%d]",
        gVideoDecoder[videoDecoderIdx].xconnection,
        gVideoDecoder[videoDecoderIdx].isPrimaryVideo,
        videoDecoderIdx,
        gSHIMDecoderContext[decoder].decoderContext.AudioDecoderNr);
    } while(0);

    VIDEOOUT_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERFACE_EXIT,"Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function:      HDIEnableDecoderXt
 * Inputs:         xconnection - Identifies the xconnection.
 *                    decoder - Identifies the decoder
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/PARAMETER_ERROR
 * Description:  This function informs the drivers that use of the indicated decoder is now required
 *                    and associate the XCONNECTION with the decoder.
 ******************************************************************************/
HDI_STATUS HDIEnableDecoderXt (XCONNECTION xconnection, DEVICE_NO decoder)
{
    HDI_STATUS result = OK;
    UBYTE error = 0;
    DEVICE_NO tmpVideoDecoder, tmpAudioDecoder;
    DEVICE_NO  device_no;
    PRODUCER_DEV_TYPE   x_prod_type;
    DEVICE_NO           x_prod_dev_no;
    CONSUMER_DEV_TYPE   x_cons_type;
    DEVICE_NO           x_cons_dev_no;
    HDI_STATUS primaryStatus = NOT_OK;
    int blender_idx;
    int attachedViewportId;
    int newViewportId,viewportIndex;

    ViewportAttach viewportAttach;
    int retval = NOT_OK;

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERFACE_ENTRY,"logical Decoder  :%d, xconnection  :%d",decoder,xconnection);

    if (!IS_VALID_LOGICAL_DECODER(decoder))
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid decoder id passed %d",
                                                                        (int)decoder);
        return PARAMETER_ERROR;
    }


      gSHIMDecoderContext[decoder].xconn = xconnection;

    tmpVideoDecoder = gSHIMDecoderContext[decoder].decoderContext.VideoDecoderNr;
    tmpAudioDecoder = gSHIMDecoderContext[decoder].decoderContext.AudioDecoderNr;

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"phy VideoDecoder:%d, AudioDecoder:%d isPrimaryVideo[%d]",tmpVideoDecoder,tmpAudioDecoder,gVideoDecoder[tmpVideoDecoder].isPrimaryVideo);

    if (tmpVideoDecoder != SHIM_DECODER_INVALID)
       {
           int tmp_num_attachedViewport = 0;

            result = COREResolveXconnectionXt(xconnection, &device_no, &x_prod_type, &x_prod_dev_no, &x_cons_type, &x_cons_dev_no);

            if (result == OK)
            {
#ifdef SHIM_TRANSCODING_FEATURE
               if ( OK !=  SHIM_SaveXconnections(xconnection) )
               {
                    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"SHIM_SaveXconnections failed");
                    return NOT_OK;
               }
#endif /* SHIM_TRANSCODING_FEATURE */
               /*For transcoding the attachment of surface to viewport will happen at video encoder configuration*/
               if((x_cons_type != CDT_DECODER_TO_DRM_TO_NETWORK)
                  &&(x_cons_type !=  CDT_DECODER_TO_DRM_TO_FILE))
               {
                    tmp_num_attachedViewport = 0;
                     /*Blender0 and Blender1 are fixed for live*/
                 for (blender_idx=0; blender_idx < SHIM_VIDEO_BLENDER_MAX; blender_idx++)
                    {
                          primaryStatus = NOT_OK;
                          if (g_SHIM_blenders[blender_idx].IsLiveBlender == TRUE)
                         {
                            VIDEOOUT_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"For blender_idx[%d] videoSurfaceNumber[%d]",blender_idx,gVideoDecoder[tmpVideoDecoder].videoSurfaceNumber);

                            result=VoGetAttachedViewportIdToSwap(tmpVideoDecoder,
                                                                    blender_idx,
                                                                    gVideoDecoder[tmpVideoDecoder].videoSurfaceNumber,
                                                                    &attachedViewportId,
                                                                    &viewportIndex); /* reset */

                            if (result != OK
                                || attachedViewportId == SHIM_VIEWPORT_LEVEL_INVALID)
                            {
                                     viewportIndex = -1;
                                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"VoGetViewportIdToAttachSurface failed. viewportId = %d, continue to find the viewport for the next blender",attachedViewportId);
                            }
                                else
                                 {
                                    primaryStatus = VoCheckIfPrimaryStatusOfDecoder(gVideoDecoder[tmpVideoDecoder].isPrimaryVideo, attachedViewportId);
                                    VIDEOOUT_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"For primaryStatus[%d] attachedViewportId[%d]",primaryStatus,attachedViewportId);
                                 }


                            if(primaryStatus != OK) //check currently attached viewport's primary status is differ for the requested video's primary status
                            {
                                /*
                                    at initial level
                                        [surface:X]-viewport:X  --------MAIN
                                        [surface:Y]-viewport:y  --------PIP

                                    after swap
                                        [surface:X]-viewport:y  --------PIP
                                        [surface:Y]-viewport:X  --------MAIN

                                    after canceling PIP
                                        [surface:Y]-viewport:X  --------MAIN

                                    if CORE request X as MAIN and do a CH change
                                    at this stage:
                                        [surface:X]-viewport:y  --------PIP(not active, but viewport is connected to surface)
                                        [surface:Y]-viewport:x  --------MAIN(active)
                                    expected:
                                        [surface:X]-viewport:x  --------MAIN(active)
                                        [surface:Y]-viewport:invalid --------none
                                */

                                VoGetViewportIdWithPrimaryStatus(tmpVideoDecoder,blender_idx, &newViewportId);

                                viewportAttach.flipFlag=VIEWPORT_FLIP_NONE;
                                viewportAttach.surfaceId=gVideoDecoder[tmpVideoDecoder].videoSurfaceNumber;

                                //g_SHIM_viewports[attachedViewportId].is_used = FALSE;
                                //g_SHIM_viewports[attachedViewportId].viewport_state = VIEWPORT_OPENED;

                                VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_DEBUG_LOW,"after reattach: surface id [%d] viewportid[%d] viewportIndex[%d] num_attachedViewport[%d]",
                                 viewportAttach.surfaceId, attachedViewportId,viewportIndex, g_SHIM_surfaces[viewportAttach.surfaceId].num_attachedViewport);

                                retval=VoAttachViewportAndUpdateToSurface(viewportAttach,newViewportId,blender_idx); /* replace with new viewport id */
                                if (retval != OK)
                                {
                                         VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"VoAttachViewportToSurface failed. result = %d",retval);
                                         retval = NOT_OK;
                                    continue;
                                }

#ifdef SHIM_WORKAROUND_PIP_VIEWPORT_SWAP
                                if(g_SHIM_viewports[newViewportId].blender[0] == SD_BLENDER
                                    && g_SHIM_viewports[newViewportId].is_primary == TRUE)
                                    {
                                    retval=VoViewPortEnable((uint8_t)newViewportId,true);
                                    if ( retval != OK)
                                    {
                                        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"VoViewPortEnable returned failure. result = %d",retval);
                                        retval = NOT_OK;
                                        continue;
                                    }
                                }
#endif
                            }
                    ++tmp_num_attachedViewport;
                        }
                    }
            g_SHIM_surfaces[gVideoDecoder[tmpVideoDecoder].videoSurfaceNumber].num_attachedViewport =   tmp_num_attachedViewport;
               }
            ENTER_PROTECTED_VIDEO_DECODER(tmpVideoDecoder);

            /* Store the XConnection associated to the decoder */
            gVideoDecoder[tmpVideoDecoder].xconnection = xconnection;
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"video-xconnection[%d]",xconnection);

            LEAVE_PROTECTED_VIDEO_DECODER(tmpVideoDecoder);

            }
            else
            {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"COREResolveXconnectionXt failed");
            }

       }
    else
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_WARNING,"xconnection is not updated for video, since it is invalid (may not be present)..");
    }



    if (tmpAudioDecoder != SHIM_DECODER_INVALID)
    {
        OSSemPend(gAudioDecoder[tmpAudioDecoder].sem,0,&error);
        if (error!=OS_NO_ERR)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acquire the semaphore for decoder %d",(int)tmpAudioDecoder);
            return NOT_OK;
        }
/*SHIM_CONFIG_DEDICATED_DECODER_EXTERNAL is enabled only for Alexa project as of now
In future use Alexa playback status instead of this macro check as general approach*/
#ifndef SHIM_CONFIG_DEDICATED_DECODER_EXTERNAL
         if((x_cons_type != CDT_DECODER_TO_DRM_TO_NETWORK ) &&
                (x_cons_type != CDT_DECODER_TO_DRM_TO_FILE))

         {
              char devname[NDS_MAX_DEV_LENGTH];

              /*Clear out Audio mixer0 and SPDIFF attachements with previous decoder*/
              SHIMAudioMixerGetattachedAudioDecoder(PRIMARY_AUDIO_MIXER_ID, devname);


              if ( strcmp(devname,gAudioDecoder[tmpAudioDecoder].devName) != 0 )
              {
                  int iSPDIFindex,prevaudiodec;

                  /*Remove the previous decoder from audio mixer0 and  spdiff formatters*/
                  SHIMDeattachAudioMixer(PRIMARY_AUDIO_MIXER_ID,devname);

                  prevaudiodec = (int)(devname[strlen(devname)-1] - '0');
                  for (iSPDIFindex = 0;iSPDIFindex <SHIM_CONFIG_NUM_SPDIF_DEVICES;  ++iSPDIFindex)
                  {
                     SHIMDeattachSPDIFDevice(iSPDIFindex, prevaudiodec);
                  }

                  /*Attach the new decoder to audiomixer0 and spdiff formatters,no need to attach pcm player it is not removed at all*/
                  SHIMAttachAudioMixer(PRIMARY_AUDIO_MIXER_ID, gAudioDecoder[tmpAudioDecoder].devName);

                  for (iSPDIFindex = 0;iSPDIFindex <SHIM_CONFIG_NUM_SPDIF_DEVICES;  ++iSPDIFindex)
                  {
                     SHIMAttachSPDIFDevice(iSPDIFindex, tmpAudioDecoder);
                  }

              }
          }
#endif /* SHIM_CONFIG_DEDICATED_DECODER_EXTERNAL */

        /* Store the XConnection associated to the decoder */
        gAudioDecoder[tmpAudioDecoder].xconnection = xconnection;

        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"audio-xconnection[%d]",xconnection);
        /* Release the semaphore */
        OSSemPost(gAudioDecoder[tmpAudioDecoder].sem);
    }
    else
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"xconnection is not updated for audio, since it is invalid (may not be present)..");
    }

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERFACE_EXIT,"Status : %s",((result == OK)?"SUCCESS":"ERROR"));
    return result;
}


/******************************************************************************
 * Function:      HDIDisableDecoderXt
 * Inputs:         decoder - Identifies the decoder
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/PARAMETER_ERROR
 * Description:  This function informs the drivers that the indicated decoder is no longer in use by
 *                     the xconnection.
 ******************************************************************************/
HDI_STATUS HDIDisableDecoderXt (DEVICE_NO decoder)
{
    HDI_STATUS result = OK;
    UBYTE error = 0;
    DEVICE_NO tmpVideoDecoder = SHIM_DECODER_INVALID, tmpAudioDecoder = SHIM_DECODER_INVALID;
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
    PRODUCER_DEV_TYPE prod_dev_type = PDT_UNSPECIFIED;
    PRODUCER_DEV_SUB_TYPE prod_sub_type = PRODUCER_DEV_SUB_TYPE_UNAVAILABLE;
#endif /*  SHIM_IP_HTTP_NONTS_PLAYBACK */

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERFACE_ENTRY,"[NONTS_SECURE] logical Decoder  :%d",decoder);

    if (!IS_VALID_LOGICAL_DECODER(decoder))
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid logical decoder id passed %d",(int)decoder);
        return PARAMETER_ERROR;
    }

    tmpVideoDecoder = gSHIMDecoderContext[decoder].decoderContext.VideoDecoderNr;
    tmpAudioDecoder = gSHIMDecoderContext[decoder].decoderContext.AudioDecoderNr;

#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
    if (tmpAudioDecoder != SHIM_DECODER_INVALID)
    {
        result =  COREGetProducerDevInfo(
                            gAudioDecoder[tmpAudioDecoder].xconnection,
                            &prod_dev_type,
                            &prod_sub_type);

        if (OK != result )
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR," COREGetProducerDevInfo failed xconnection %d",gAudioDecoder[tmpAudioDecoder].xconnection);
        }
    }
#endif /*  SHIM_IP_HTTP_NONTS_PLAYBACK */
#ifdef SHIM_TRANSCODING_FEATURE
    SHIM_FreeXconnection(gSHIMDecoderContext[decoder].xconn);
#endif /* SHIM_TRANSCODING_FEATURE */
    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"phy VideoDecoder:%d, AudioDecoder:%d",tmpVideoDecoder,tmpAudioDecoder);

    if (tmpVideoDecoder != SHIM_DECODER_INVALID)
    {

#ifdef SHIM_CONFIG_FEATURE_WATERMARKING
        if (gtargetDeviceType == WATERMARK_TARGET_DEVICE_VIDEO
            || gtargetDeviceType == WATERMARK_TARGET_DEVICE_AUDIO_VIDEO)
        {
            SHIM_WatermarkingDetachTarget(tmpVideoDecoder,WATERMARK_TARGET_DEVICE_VIDEO);
        }
#endif /* SHIM_CONFIG_FEATURE_WATERMARKING */

        ENTER_PROTECTED_VIDEO_DECODER(tmpVideoDecoder);

    #ifdef SHIM_IP_HTTP_NONTS_PLAYBACK

        if (prod_sub_type ==  PRODUCER_DEV_SUB_TYPE_NONTS
            || prod_sub_type ==  PRODUCER_DEV_SUB_TYPE_NONTS_SECURE
            || prod_sub_type ==  PRODUCER_DEV_SUB_TYPE_MSS_VOD)
    {
            if (gVideoDecoder[tmpVideoDecoder].config.source != VIDEO_DECODER_INPUT_DEMUX)
            {
                gVideoDecoder[tmpVideoDecoder].config.source = VIDEO_DECODER_INPUT_DEMUX;
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"[NONTS_SECURE] H2CAV_ConfigureDecoder() ConfigureVideoDecoder");

                result = SHIMConfigureVideoDecoder(tmpVideoDecoder);
                if (result != OK)
                {
                    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"[NONTS_SECURE] H2CAV_ConfigureDecoder() ConfigureVideoDecoder failed");
                    result = NOT_OK;
                }
            }
        }
    #endif /*  SHIM_IP_HTTP_NONTS_PLAYBACK */

        /* BEGIN_IRIS_LIVE_SWESP */
        /* PURPOSE: To reset memory mode configuration to demux input at live stop sequence */
#ifdef IRIS_LIVE_SWESP
           SHIM_Iris_ResetVideoDecoderToDemuxSource(tmpVideoDecoder);
#endif /* IRIS_LIVE_SWESP */
        /* END_IRIS_LIVE_SWESP */

#if defined(FEATURE_SWESP) || defined(SHIM_ENABLE_DAI_SDK_SWESP)
        if (XCIsLiveSubstitutionAvailable (gVideoDecoder[decoder].xconnection))
        {
            if (gVideoDecoder[tmpVideoDecoder].config.source != VIDEO_DECODER_INPUT_DEMUX)
            {
                gVideoDecoder[tmpVideoDecoder].config.source = VIDEO_DECODER_INPUT_DEMUX;

                result = SHIMConfigureVideoDecoder(tmpVideoDecoder);
                if (result != OK)
                {
                    VIDEODECODER_DBG(FEATURE_VIDEODECODER, SHIM_LOG_ERROR,
                                     "SHIMConfigureVideoDecoder() failed. decoder %d",
                                     (int)tmpVideoDecoder);
                    result = NOT_OK;
                }
            }
        }
#endif /* defined(FEATURE_SWESP) || defined(SHIM_ENABLE_DAI_SDK_SWESP) */

        /* Reset the XConnection used by the decoder */
        gVideoDecoder[tmpVideoDecoder].xconnection = XCONNECTION_INVALID;

        LEAVE_PROTECTED_VIDEO_DECODER(tmpVideoDecoder);
    }
    else
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_WARNING,"xconnection is not updated for video, since it is invalid (may not be present)..");
    }

    if (tmpAudioDecoder != SHIM_DECODER_INVALID)
    {

#ifdef SHIM_CONFIG_FEATURE_WATERMARKING
        if (gtargetDeviceType == WATERMARK_TARGET_DEVICE_AUDIO
            || gtargetDeviceType == WATERMARK_TARGET_DEVICE_AUDIO_VIDEO)
        {
            SHIM_WatermarkingDetachTarget(tmpAudioDecoder,WATERMARK_TARGET_DEVICE_AUDIO);
        }
#endif /* SHIM_CONFIG_FEATURE_WATERMARKING */

        OSSemPend(gAudioDecoder[tmpAudioDecoder].sem,0,&error);
        if (error!=OS_NO_ERR)
        {
         AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acquire the semaphore for decoder %d",(int)tmpAudioDecoder);
            return NOT_OK;
        }

#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
        if (prod_sub_type ==  PRODUCER_DEV_SUB_TYPE_NONTS
            || prod_sub_type ==  PRODUCER_DEV_SUB_TYPE_NONTS_SECURE
            || prod_sub_type ==  PRODUCER_DEV_SUB_TYPE_MSS_VOD)
    {
            if (gAudioDecoder[tmpAudioDecoder].config.source != AUDIO_DECODER_INPUT_DEMUX)
            {
                gAudioDecoder[tmpAudioDecoder].config.source = AUDIO_DECODER_INPUT_DEMUX;

                AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"[NONTS_SECURE] SHIMConfigureAudioDecoder ");

                result = SHIMConfigureAudioDecoder(tmpAudioDecoder);
                if (result !=OK)
                {
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"[NONTS_SECURE] ConfigureAudioDecoder returned failure for decoder %d",(int)tmpAudioDecoder);
                    result = NOT_OK;

                }
            }
        }
#endif /*  SHIM_IP_HTTP_NONTS_PLAYBACK */

            /* BEGIN_IRIS_LIVE_SWESP */
            /* PURPOSE: To reset memory mode configuration to demux input at live stop sequence */
#ifdef IRIS_LIVE_SWESP
           SHIM_Iris_ResetAudioDecoderToDemuxSource(tmpAudioDecoder);
#endif /* IRIS_LIVE_SWESP */
            /* END_IRIS_LIVE_SWESP */

#if defined(FEATURE_SWESP) || defined(SHIM_ENABLE_DAI_SDK_SWESP)
        if (XCIsLiveSubstitutionAvailable (gAudioDecoder[decoder].xconnection))
        {
            if (gAudioDecoder[tmpAudioDecoder].config.source != AUDIO_DECODER_INPUT_DEMUX)
            {
                gAudioDecoder[tmpAudioDecoder].config.source = AUDIO_DECODER_INPUT_DEMUX;

                result = SHIMConfigureAudioDecoder(tmpAudioDecoder);
                if (result !=OK)
                {
                    AUDIODECODER_DBG(ALL_FEATURES, SHIM_LOG_ERROR,
                                     "SHIMConfigureAudioDecoder() failed. decoder %d",
                                     (int)tmpAudioDecoder);
                    result = NOT_OK;
                }
            }
        }
#endif /* defined(FEATURE_SWESP) || defined(SHIM_ENABLE_DAI_SDK_SWESP) */

    /* Store the XConnection associated to the decoder */
        gAudioDecoder[tmpAudioDecoder].xconnection = XCONNECTION_INVALID;

       /* Release the semaphore */
        OSSemPost(gAudioDecoder[tmpAudioDecoder].sem);
    }
    else
    {
        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"xconnection is not updated for audio, since it is invalid (may not be present)..");
    }

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERFACE_EXIT,"Status : %s",((result == OK)?"SUCCESS":"ERROR"));
    return result;
}

/******************************************************************************
 * Function:      SHIM_AudioMixerAndSPDIFDeatach
 * Inputs:         None
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/PARAMETER_ERROR
 * Description:  This function deatached the SPDIF formatter and audio mixer, and
 * also audio mixer and audio decoder
 ******************************************************************************/
void SHIM_AudioMixerAndSPDIFDeatach()
{
    int count;
    int iSPDIFindex,audiodecoder;

    for (count =0; count<MAX_NUM_LOGICAL_DECODER;++count )
     {
          audiodecoder = gSHIMDecoderContext[count].decoderContext.AudioDecoderNr;

           AUDIOENCODER_DBG(ALL_FEATURES,LOG_DEBUG_MSG,"audiodecoder:%d ",audiodecoder);

          if (OK != SHIMDeattachAudioMixer(PRIMARY_AUDIO_MIXER_ID, gAudioDecoder[audiodecoder].devName) )
          {
              AUDIOENCODER_DBG(ALL_FEATURES,LOG_ERROR,"SHIMDeattachAudioMixer failed for audiomixer0 from audiodecoder:%d ",audiodecoder);
          } 

          for (iSPDIFindex = 0;iSPDIFindex <SHIM_CONFIG_NUM_SPDIF_DEVICES;  ++iSPDIFindex)
          {
             SHIMDeattachSPDIFDevice(iSPDIFindex, audiodecoder);
          }
     }
}

/******************************************************************************
 * Function:      HDISHIMGetDecoderDeviceCapability
 * Inputs:        decoder - Identifies the decoder
 * Ouputs:        capability - decoder capabilty like 4k/3d
 * Returns:       HDI_STATUS - OK/NOT_OK/PARAMETER_ERROR
 * Description:   This function gives the capabilty of the decoder like 4k
 ******************************************************************************/
HDI_STATUS HDISHIMGetDecoderDeviceCapability (DEVICE_NO decoder, HDISHIM_DECODER_DEVICE_CAP *capability)
{
    VideoDecoderEncodedFormatCaps encoded_format_caps = {0};
    VideoDecoderCodecProfileCaps codec_profile_caps = {0};
    uint32_t encoded_formats = 0;
    HDI_STATUS retval = OK;
    int rval = -1;

    VIDEODECODER_DBG(FEATURE_VIDEODECODER, SHIM_LOG_INTERNAL_ENTRY, "Decoder  :%d", decoder);

    do
    {
        if ((!IS_VALID_LOGICAL_DECODER(decoder)) || (capability == NULL))
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER, SHIM_LOG_ERROR, "Invalid parameter for decoder id passed %d", (int)decoder);
            retval = PARAMETER_ERROR;
            break;
        }

        if(gVideoDecoder[decoder].capsEx.version & VIDEO_DECODER_CAP_V5)
        {
            encoded_formats =((VideoDecoderCapsV5*)gVideoDecoder[decoder].capsEx.capability)->encodedFormats;
        }
        else if(gVideoDecoder[decoder].capsEx.version & VIDEO_DECODER_CAP_V4)
        {
            encoded_formats =((VideoDecoderCapsV4*)gVideoDecoder[decoder].capsEx.capability)->encodedFormats;
        }
        else if(gVideoDecoder[decoder].capsEx.version & VIDEO_DECODER_CAP_V3)
        {
            encoded_formats =((VideoDecoderCapsV3*)gVideoDecoder[decoder].capsEx.capability)->encodedFormats;
        }
        else
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER, SHIM_LOG_ERROR, "Video decoder does not support V3 or V4 or V5 Caps ");
            retval = NOT_OK;
            break;
        }

        if(encoded_formats & VIDEO_DECODER_ENCODED_FORMAT_MPEGH_HEVC)
        {
            encoded_format_caps.encodedFormat = VIDEO_DECODER_ENCODED_FORMAT_MPEGH_HEVC;
            /* Get the encoded format caps */
            if((rval = VIDEODECODER_IOCTL(gVideoDecoder[decoder].fd, VIDEO_DECODER_GET_ENCODED_FORMAT_CAPS, &encoded_format_caps)) == -1)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"IOCTL VIDEO_DECODER_GET_CAPS_EX_VERSIONS returned error. errno=%d",errno );
                retval = NOT_OK;
                break;
            }

            if(encoded_format_caps.features & VIDEO_DECODER_CODEC_FEATURE_PROFILES_AND_LEVELS)
            {
                codec_profile_caps.encodedFormat = VIDEO_DECODER_ENCODED_FORMAT_MPEGH_HEVC;
                codec_profile_caps.encodedFormatProfile = VIDEO_DECODER_CODEC_PROF_MPEGH_HEVC_MP10;
                /* Get the codec profile caps for HEVC_MP10 */
                if((rval = VIDEODECODER_IOCTL(gVideoDecoder[decoder].fd, VIDEO_DECODER_GET_CODEC_PROFILE_CAPS, &codec_profile_caps)) == -1)
                {
                    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"IOCTL VIDEO_DECODER_GET_CAPS_EX_VERSIONS returned error. errno=%d",errno );
                    retval = NOT_OK;
                    break;
                }
                /* Check for 4k profile levels */
                if((codec_profile_caps.encodedFormatProfileLevels & VIDEO_DECODER_CODEC_PROF_LEVEL_MPEGH_HEVC_L5) ||
                    (codec_profile_caps.encodedFormatProfileLevels & VIDEO_DECODER_CODEC_PROF_LEVEL_MPEGH_HEVC_L5_1) ||
                    (codec_profile_caps.encodedFormatProfileLevels & VIDEO_DECODER_CODEC_PROF_LEVEL_MPEGH_HEVC_L5_2))
                {
                    capability->features |= (ULONG)DECODER_FEATURE_4K;
                    /* No need to check again for VIDEO_DECODER_CODEC_PROF_MPEGH_HEVC_MP profile*/
                    /* if decoder is capable of VIDEO_DECODER_CODEC_PROF_MPEGH_HEVC_MP10 */
                    break;
                }

                codec_profile_caps.encodedFormatProfile = VIDEO_DECODER_CODEC_PROF_MPEGH_HEVC_MP;
                /* Get the codec profile caps for HEVC_MP */
                if((rval = VIDEODECODER_IOCTL(gVideoDecoder[decoder].fd, VIDEO_DECODER_GET_CODEC_PROFILE_CAPS, &codec_profile_caps)) == -1)
                {
                    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"IOCTL VIDEO_DECODER_GET_CAPS_EX_VERSIONS returned error. errno=%d",errno );
                    retval = NOT_OK;
                    break;
                }
                /* Check for 4k profile levels */
                if((codec_profile_caps.encodedFormatProfileLevels & VIDEO_DECODER_CODEC_PROF_LEVEL_MPEGH_HEVC_L5) ||
                    (codec_profile_caps.encodedFormatProfileLevels & VIDEO_DECODER_CODEC_PROF_LEVEL_MPEGH_HEVC_L5_1) ||
                    (codec_profile_caps.encodedFormatProfileLevels & VIDEO_DECODER_CODEC_PROF_LEVEL_MPEGH_HEVC_L5_2))
                {
                    capability->features |= (ULONG)DECODER_FEATURE_4K;
                }
            }
        }
    }while (0);

    VIDEODECODER_DBG(FEATURE_VIDEODECODER, SHIM_LOG_INTERNAL_EXIT, "Status : %s", ((retval == OK)?"SUCCESS":"ERROR"));
    return retval;
}

#ifdef SHIM_TRANSCODING_FEATURE

HDI_STATUS SHIM_InitXconnection(void)
{
  VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_ENTRY,"");

   memset(gSHIMXconnection,0x0,sizeof(gSHIMXconnection));

  VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_EXIT,"Status : OK");

  return OK;
}


HDI_STATUS SHIM_SaveXconnections( XCONNECTION xconn  )
{
   HDI_STATUS retval = OK;
   int count;

  VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_ENTRY,"");


   for ( count = 0;(count < MAX_NUM_OF_SIMUL_XCONNECTION) && (gSHIMXconnection[count].IsUsed == TRUE);++count );

   if (count < MAX_NUM_OF_SIMUL_XCONNECTION )
   {
      VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"count:%d is chosen as xconnection storage index",count);
      gSHIMXconnection[count].IsUsed = TRUE;
      gSHIMXconnection[count].xconnection = xconn;
   }
   else
   {
      VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"All the xconnection storage are used count:%d",count);
      retval = NOT_OK;
   }


  VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_EXIT,"Status : %d",retval);
   return retval;
}

HDI_STATUS SHIM_FreeXconnection(XCONNECTION xconn)
{
   HDI_STATUS retval = OK;
   int count;

  VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_ENTRY,"");

   for ( count = 0;count < MAX_NUM_OF_SIMUL_XCONNECTION;++count )
   {
       if((gSHIMXconnection[count].IsUsed == TRUE) && (xconn == gSHIMXconnection[count].xconnection))
   {
      gSHIMXconnection[count].IsUsed = FALSE;
      gSHIMXconnection[count].xconnection = 0;

      VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"count:%d",count);
      break;
   }
      }

  VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_EXIT,"Status : %d count:%d",retval,count);
   return retval;
}





HDI_STATUS SHIM_IsDisplayXconnection( XCONNECTION xconn,char *IsDisplay )
{
      HDI_STATUS retval = OK;
    DEVICE_NO  x_demux_dev_no;
    PRODUCER_DEV_TYPE   x_prod_type;
    DEVICE_NO           x_prod_dev_no;
    CONSUMER_DEV_TYPE   x_cons_type;
    DEVICE_NO           x_cons_dev_no;

      VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_ENTRY,"");

       retval = COREResolveXconnectionXt(xconn,&x_demux_dev_no, &x_prod_type, &x_prod_dev_no, &x_cons_type, &x_cons_dev_no);
       if (retval != OK)
       {
           VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"COREResolveXconnectionXt returned error");
           VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_EXIT,"Status : NOT_OK");
           return  NOT_OK;
       }

       if ( x_cons_type ==  CDT_DECODER)
       {
         *IsDisplay = TRUE;
       }

      VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_EXIT,"Status : %d IsDisplay:%d",retval,*IsDisplay);

      return retval;
}


XCONNECTION SHIM_GetDisplayXconnection(void )
{
      HDI_STATUS retval = OK;
    DEVICE_NO  x_demux_dev_no;
    PRODUCER_DEV_TYPE   x_prod_type;
    DEVICE_NO           x_prod_dev_no;
    CONSUMER_DEV_TYPE   x_cons_type;
    DEVICE_NO           x_cons_dev_no;
    int count;
    XCONNECTION xconn = 0;

      VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_ENTRY,"");

      for ( count = 0;(count < MAX_NUM_OF_SIMUL_XCONNECTION) && (gSHIMXconnection[count].IsUsed == TRUE);++count )
      {
          VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"count:%d xconnection:%lu",count,gSHIMXconnection[count].xconnection);
          retval = COREResolveXconnectionXt(gSHIMXconnection[count].xconnection,&x_demux_dev_no, &x_prod_type, &x_prod_dev_no, &x_cons_type, &x_cons_dev_no);
          if (retval != OK)
          {
              VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"COREResolveXconnectionXt returned error");
              VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_EXIT,"Status : NOT_OK");
              return  NOT_OK;
          }
          else
          {
            /*Asumming there is no PIP when transcoding happens, if it does this code needs to be changed in future*/
              if ( x_cons_type ==  CDT_DECODER)
              {

                  xconn = gSHIMXconnection[count].xconnection;
                  VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"live/playback xconnection found count:%d xconnection:%lu vid_decoder:%d",count,gSHIMXconnection[count].xconnection);
                  break;
              }
          }
      }


      VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_EXIT,"Status : %d ",retval );

      return xconn;
}


HDI_STATUS  SHIM_RestorePlaybackConnection(int blender,int alter_videodec)
{
      HDI_STATUS retval = OK;
    DEVICE_NO  x_demux_dev_no;
    PRODUCER_DEV_TYPE   x_prod_type;
    DEVICE_NO           x_prod_dev_no;
    CONSUMER_DEV_TYPE   x_cons_type;
    DEVICE_NO           x_cons_dev_no;
    int attachedViewportId = -1;
    int status;
    ViewportWindowsEx ConfigWindows;
    int count,log_decoder,vid_decoder = SHIM_DECODER_INVALID;

      VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_ENTRY,"");

      for ( count = 0;(count < MAX_NUM_OF_SIMUL_XCONNECTION) && (gSHIMXconnection[count].IsUsed == TRUE);++count )
      {
          VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"count:%d xconnection:%lu",count,gSHIMXconnection[count].xconnection);
          retval = COREResolveXconnectionXt(gSHIMXconnection[count].xconnection,&x_demux_dev_no, &x_prod_type, &x_prod_dev_no, &x_cons_type, &x_cons_dev_no);
          if (retval != OK)
          {
              VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"COREResolveXconnectionXt returned error");
              VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_EXIT,"Status : NOT_OK");
              return  NOT_OK;
          }
          else
          {
            /*Asumming there is no PIP when transcoding happens, if it does this code needs to be changed in future*/
              if ( x_cons_type ==  CDT_DECODER)
              {
                  log_decoder = SHIM_GetLogicalDecoderFromXconn(gSHIMXconnection[count].xconnection);
                  vid_decoder =  gSHIMDecoderContext[log_decoder].decoderContext.VideoDecoderNr;

                  VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"live/playback xconnection found count:%d xconnection:%lu vid_decoder:%d",count,gSHIMXconnection[count].xconnection,vid_decoder);
                  break;
              }
          }
      }

      if ( vid_decoder != SHIM_DECODER_INVALID)
      {
         if ( count < MAX_NUM_OF_SIMUL_XCONNECTION )
         {
            attachedViewportId = SHIM_AttachBlenderPathToSurface(vid_decoder,blender);
         }
         else
         {
                 VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"warn:could not find any playback/live xconnection to restore");
                 retval = NOT_OK;
         }
      }
      else
      {
         /*There is no active live/playback connection, so just putting back viewport windows setting */
         attachedViewportId = SHIM_AttachBlenderPathToSurface(alter_videodec,blender);
      }

      if ( OK != SHIMSetDencStandard(g_SHIM_denc.sd_inputConfig.cvbsStandard) )
      {
            VIDEOENCODER_DBG(FEATURE_VIDEOENCODER,SHIM_LOG_ERROR,"SHIMSetDencStandard failed");
      }



   if (attachedViewportId != -1)
   {
       ConfigWindows = g_SHIM_viewports[attachedViewportId].CurrentWindows;
       ConfigWindows.id = 0x3;
       status = VIDEOOUT_VIEWPORT_IOCTL (g_SHIM_viewports[attachedViewportId].fd, VIEWPORT_SET_WINDOWS_EX, &ConfigWindows);
       if(status < 0)
       {
           VIDEOOUT_DBG(FEATURE_VIDEOOUT_VIEWPORT,SHIM_LOG_ERROR,"VIEWPORT_SET_WINDOWS ioctl failed, rv = %d, :Error message :%s (error no = %d)", status, strerror(errno),errno);
           retval = NOT_OK;
       }
       if((gVideoDecoder[vid_decoder].bIsVideoPlaneEnabledByCore == TRUE) && (gVideoDecoder[vid_decoder].bIsVideoBlanked == FALSE))
       {
           VoViewPortEnable(attachedViewportId,TRUE);
       }
    }


    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_EXIT,"Status : %d ",retval );

    return retval;
}
#endif /* SHIM_TRANSCODING_FEATURE */

