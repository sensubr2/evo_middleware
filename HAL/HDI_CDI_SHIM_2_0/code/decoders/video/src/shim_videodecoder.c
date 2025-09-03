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
 *  File Name           :  shim_videodecoder.c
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
CQ=>ULive00621527 - SHIM 2.0:: Feature diversity changes to be implemented in main stream
CQ=>ULive00609749 - Clone of 446327 [Handilng runtime errors from MS] Version 1.17
CQ=>ULive00467166 - Add the support for AC3+ decoding in shim - v1.18
CQ=>ULive00663270 - When channel is live paused, accessing submenu and exiting to full screen mode displays black screen - v1.23
CQ=>ULive00677406 - CDI Proxy support for notifying a client when other client  performs an interested ioctl operation v1.28
CQ=>ULive00670965 - Video freeze observed while performing RB Playback & playback of recorded content crashes -v1.29
CQ=>ULive00476450 - Shim has to use cdi proxy for polling on audio and video decoders v1.35
CQ=>ULive00691076 - Clock primed event handling based on the configuration v1.36
CQ=>ULive00695875 - No AV after bootup and standby out v1.38
CQ=>ULive00621482 - Aspect Ratio Refactoring in Evolution - v1.45
CQ=>ULive00764403 - AV loss on Recorded content and on Live Services on playback of recorded events from My Recordings banner--v1.49
CQ=>ULive00767162 - In biss service A/v freezes while transiting from clear to encrypted event when tuned in the same service--v1.56
CQ=>ULive00781517 - Video loss is observed during the playback of the recording of the blocked service (SD FTA service with subtitle) on Dogan HDPVR--v1.59
CQ=> ULive00697719 - STB Boot up Performance Measurement on Evolution v1.60
CQ=>ULive00796699 - clone of ULive00785152:Blank screen is seen when navigated to full screen EPG and navigated back to full screen A/v during live pause--v1.70
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72
CQ=>ULive00854091 - [Customer] No Audio is heard for few BAT radio services like Number one, Show Radya, Radyo 5. v1.75
CQ=>ULive00863867 -Compatibility of SHIM code for both Little and big endian - v1.76
CQ=>ULive00865827-Compiltion warnings seen on DBS platforms v1.78
CQ=>ULive00871324-Mapping of the framerates received from CDI drivers to HDI drivers is done incorrectly v1.79
CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87
CQ=>ULive00877590 - Implementing the NonTS playback related changes v1.89
CQ=>ULive00954450 - Porting the NonTS playback related changes from dev baseline to MainStream v1.95
CQ=>ULive00883284 -Issues observed with HDI APIs during execution of MPEG video driver interface test -v1.97
CQ=>ULive00970911 - ABR Chunk loss error handling -v2.06
CQ=>ULive00899170 - SHIM2.0 changes needed for IP UDP VOD Support in SCTV Project - v2.10
CQ=>ULive01116923 - Video shall be blanked on receiving VIDEO_DECODER_EVENT_NO_FRAME_TO_PRESENT v2.32
CQ=>ULive00998993 - NonTS playback not working v2.34
CQ=>ULive01123684 - Launching ITV in FSV press Pause key, Blank screen observed v2.46
CQ=>ULive01127736-provide closed caption data to CORE and insert the CC data on VBI v2.50
CQ=>ULive01145331-Karaoke changes on SHIM_2.0_MAIN 2.52
CQ=>ULive01124296 - SHIM2.0 changes to support IP with and without IP FE device - v2.53
CQ=>ULive001257275 - Xdebug support for SHIM subcomponents v2.63
Log levels for video decoder user data events are reduced v2.70
CQ=>ULive01150354 - Closed caption insertion on VBI v2.77
CQ=>ULive01261775 - SHIM support for providing SCTE20 captions to CORE v2.76
CQ=>ULive01272135 - Closed caption data inserted in VBI is corrupted after long run v2.78
CQ=>ULive01274982 - Close funtions needs to be implemenated for CDI devices opened by SHIM - v2.82
CQ=> ULive01269175 - Unable to see output on CVBS & flicker during channel change due to change of viewport configuration in Issue 18 drivers v2.86
CQ=>ULive01282085 - Karaoke : timecode is not getting updated when reinitialized second time v2.92,V2.93
CQ=>ULive01263244 - [SCTV_JZ7167E03.002]Video got freeze with no audio during playback of AC3 VOD asset v2.97_CI_225
CQ=>ULive01296519 - Boot up profiling support in SHIM - vCI_244, vCI_247
CQ=>ULive01295699 - Closed captions for few services are not appearing on Samsung PVR Boxes CI_251
CQ=>ULive01296519 - Boot up profiling support in SHIM - vCI_266
ULive01296506 - Stack profiling and bootup profiling support in ucos CI_274
CQ=>ULive01267629 - Implement the PIP feature in SHIM CI_284
CQ=>ULive01488193 - Segmentation fault observed in latest CI - CI_289
CQ=>ULive01278472 - Supporting new encoding formats for nonts playback vCI_291
CQ=>ULive01487465 - removing klocwork warnings CI_300
CQ=>ULive01711422 - Support the PAL_M and the IOCTL (VIDEO_DECODER_SET_STREAM_MODE) for issue18 above drivers vCI_318
CQ=>ULive01295680 - [Stress Test] AV loss is observed in all Channels with <Channel zap - 15 secs, pause - 10 secs, play, channel change> scenario -vCI_326
CQ=>ULive01741319 - Initial SHIM transcoding changes CI_373
CQ=>ULive01491540 - issue 19 changes on demux PES injection for nonTS phase-2 CI_377
CQ=>ULive01746980 - Implementation of CDI issue 20 changes CI_382
CQ=> ULive01750533-Implement HTTP Smooth Streaming(HSS) feature support CI_387
CQ=>ULive01506568 - Transcoding support in SHIM CI_397
CQ=>ULive01911315 - MHDK-STBS:Build error for MS_ITEM_STATE CI_400
CQ=>ULive01917302- [OTT DRM]- Video frame flashes for a sec and then AV comes while tuning to IP channels after TECH POP up.CI_411
CQ=> ULive01916756- Live streaming support for both Gateway server STB and IP Client STB CI_408
CQ=> ULive01926197-Obtain the current original video status information from the video decoder CI_414
CQ=>ULive01926918 - CLONE of 1908116: Transcoding Error Handling Support (for enabling plane without core support )CI_418
CQ=>ULive01926197 - Obtain the current original video status information from the video decoder - CI_420
CQ=>ULive01932317 - Implementation of a new function to return the surfaceId for RCE CI_424, CI_425
CQ=>ULive01948364 - Removing the viewport disabling at stop video for transcoding scenario CI_447
CQ=>ULive01940773 - Last iframe of video played in device is displayed in STB after streaming is stopped.CI_451
CQ=>ULive02219895 - Using this CQ to implement an IOCTL for issue 20 change.
CQ=>ULive01502019-Implement the Passive Standby Suspend feature CI_501
CQ=>ULive02249913 - HEVC decoding support and Issue 21 Ammendment 1 for videodecoder changes from SHIM CI_515
CQ=>ULive02311438 - Video status is not updated properly on getting the parameter change event CI_522
CQ=>ULive02366682 - Miracle 4K BCM7252] Letter box and pan scan and pillar box picture settings for SD/HD TV types are not applied accordingly CI_524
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
#include <pcmplayer.h>
#include <denc.h>
#include <vbi.h>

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
#include "ms.h"
#include "shim_ip.h"
#ifdef IP_FRONTEND_SUPPORTED
#include "ipfrontend.h"
#endif
#include "drvdemux.h"
#include "shim_mswrapper.h"
#include "shim_debug.h"
#include "shim_decoder.h"
#include "hdishim_av.h"
#include "shim_videodecoder.h"
#include "shim_audiodecoder.h"
#include "shim_proc_hndlr.h"
#include "shim_buffer_manager.h"
#include "hdishim_transcoder.h"
#include "shim_surface.h"
#include "shim_vbi.h"
#include "shim_blender.h"
#include "hdi2osd.h"
#include "shim_viewport.h"
#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
#include "xdebug_ng.h"
#endif
#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif  /*ENABLE_LP64_SUPPORT */

#ifdef SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY
#include "shim_clocksync.h"
#endif  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY */

#ifdef FEATURE_HWESP
#include "drvesprocessor.h"
#endif /* FEATURE_HWESP */


#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
XDEBUG_DEFINE_VAR(VDEC_SHIM)
XDEBUG_DEFINE_FILE("shim_videodecoder.c", VDEC_SHIM)
static const char *shim_ver = "VDEC_SHIM 2.0";
SHIM_XDebugLog(video,VDEC_SHIM)
#endif

#define SHIM_USER_DATA_REGISTERED_ITU_T_T35 0x04

/* bitmask  for Process data flag - MPEG_CC_Data() */
#define SHIM_PROCESS_CC_DATA_FLAG  (0x40)

#define SHIM_GET_BYTE(x)        (*(unsigned char *)x)  /* Get the byte at the address mentioned */
#define SHIM_INCR_BYTE(x)       x = (char *)x + 1   /* Increment theaddress */

#define SHIM_GET_UINT32(x)      shim_to_host_byte_order_32(*(unsigned int *)x)
#define SHIM_INCR_UINT32(x)     x= (char *)x + 4  /* Increment the adres by 1 word */

/* SGM: Features to be moved to defines.mk are BISS_SCRAMBLING_SUPPORT */

#ifdef SHIM_WAIT_FOR_VIDEO_PARAMETER_CHANGE
#define VIDEO_PARAMETER_EVENT_RETRY_DELAY 5
#endif /* SHIM_WAIT_FOR_VIDEO_PARAMETER_CHANGE */

typedef struct
{
    unsigned long int timeout;   /* Timeout(in ticks),within which a clock primed event is expected  */
    DEVICE_NO decoder_no;        /* Decoder number associated with clock primed event */
}SHIM_ClockSyncEvent_t;

typedef struct
{
    int events;   /* video decoder events */
    DEVICE_NO decoder_no;    /* Decoder number associated with clock primed event */
}SHIM_VideoDecoderPayload_t;


typedef enum
{
    SHIM_CC_608_708 = 1,
    SHIM_CC_SCTE20 = 2
}SHIM_CLOSED_CAPTION_TYPES;

/* The enumeration is used in identifying the type of start code (NAL or MPEG2 userdata)
*/
typedef enum
{
    SHIM_INVALID_START_CODE = 0,
    SHIM_MPEG2_USER_DATA_START_CODE = 1,
    SHIM_NAL_START_CODE = 2,
}SHIM_USER_DATA_START_CODE_TYPE;

/******************************************************************************
 *  Variable declaration
 *******************************************************************************/
SHIM_VIDEO_DECODER   gVideoDecoder[MAX_NO_VIDEO_DECODER];

BOOLEAN bMonitorChannelChangeTime = FALSE;

uint8_t  g_user_data_buffer[SHIM_MAX_PICTURE_USER_DATA_LEN];

#ifdef SHIM_WAIT_FOR_VIDEO_PARAMETER_CHANGE
static UBYTE gWaitForPictureParameter;
#endif /* SHIM_WAIT_FOR_VIDEO_PARAMETER_CHANGE  */

#ifdef BISS_SCRAMBLING_SUPPORT
#ifdef POLL_CDI_PROXY
#error "When BISS is enabled, SHIM will have to poll for the video decoder events. Please disable POLL_CDI_PROXY support "
#endif
#endif

#ifdef SHIM_TRANSCODING_FEATURE
extern int  SHIM_GetTranscoderNumber(XCONNECTION xconn);
extern HDI_STATUS SHIM_UpdateTrancoderStatus( int Transcoder, TRANSCODING_DEVICES TranscodingDevice,ENCODER_STATES encStates,MUXER_STATES muxerStates );
#endif/*SHIM_TRANSCODING_FEATURE*/

#ifdef SHIM_USBCAM_DEVICE_SUPPORT
extern BOOLEAN SHIM_IsUsbCamPlayback( XCONNECTION xconn );
#endif

extern SHIM_SURFACE_t g_SHIM_surfaces[ ];

int  SHIM_GetLogicalDecoderFromXconn(XCONNECTION xconn);

/******************************************************************************
 *  Function Prototypes
 *******************************************************************************/
#ifdef BOOTUP_PROFILING_ENABLED
    extern void Debug_UpdateBootupTime(UBYTE* boot_up_event, UBYTE* comp_name);
#endif

HDI_STATUS SHIMInitializeVideoDecoder(void);
HDI_STATUS SHIMSetupVideoDecoder(int decoder);
HDI_STATUS SHIMConfigureVideoDecoder(int decoder);
HDI_STATUS SHIMSetupVideoSurface(int decoder);
#ifdef ENABLE_LP64_SUPPORT
HDI_STATUS SHIMAttachVideoDecoderToClocksync(int decoder,intptr_t clocksync);
#else
HDI_STATUS SHIMAttachVideoDecoderToClocksync(int decoder,int clocksync);
#endif /*ENABLE_LP64_SUPPORT*/
HDI_STATUS SHIMConfigureVideoFormat(DEVICE_NO decoder,uint32_t encodedFormat,uint32_t streamFormat);
HDI_STATUS SHIMGetVideoDecoderState(DEVICE_NO decoder, VIDEO_STATE *videoDecState);
bool SHIMGetVideoFirstFramePresentedStatus(DEVICE_NO   cons_dev_no);
HDI_STATUS playBackStopVideoDecoderXt (XCONNECTION xcon);
HDI_STATUS SHIMGetCurrentVideoAspectRatio(DEVICE_NO decoder,ASPECT_RATIOS *pCurrentVideoAspectRatio);
HDI_STATUS GetVideoStatus(DEVICE_NO decoder, VIDEO_STATUS *pVideoStatus,VIDEO_SCAN_MODE *scan_mode, VIDEO_HDR_PARAMS *hdr_params);
HDI_STATUS PidTypeToDecoderFormat(UBYTE pidType, int tsMode, uint32_t *pEncodedFormat,
                                uint32_t *pStreamFormat, uint32_t *pStreamType);
HDI_STATUS SHIMGetDecoderXConnection(DEVICE_NO decoder,XCONNECTION *pXConnection);
void CDI_PROXY_VideoDecoder_EventHandler(int h_device, void * p_user_data, int events);
#if  !defined(ASPECT_RATIO_REFACTORING) && defined(SHIM_CONFIG_WSS_SUPPORT)
void SHIMUpdateWssData(ASPECT_RATIOS aspectRatio);
#endif  /* !(ASPECT_RATIO_REFACTORING)  && (SHIM_CONFIG_WSS_SUPPORT) */
HDI_STATUS SHIMHandleVideoDecoderEvents(DEVICE_NO decoder,int events);
HDI_STATUS SHIMVideoDecoderSubscribeEvents(void);
void SHIMVideoDecoderTask(void *pdata);
void videodecoder_proc_read_handler(char *buf,unsigned int buffer_size, char *arglist);
HDI_STATUS SHIMEnableVideoPlane(DEVICE_NO decoder, BOOLEAN video_enabled);
HDI_STATUS playBackStopVideoDecoderXt (XCONNECTION xcon);
char *decoder_state_to_string(SHIM_DECODER_STATES state);
HDI_STATUS SHIMSubscribeVideoDecoderEvents(int decoder, int video_decoder_events);
HDI_STATUS SHIMStartVideoXt (DEVICE_NO decoder);
HDI_STATUS SHIMStopVideoXt (DEVICE_NO decoder, VIDEO_STOP_MODES video_stop_mode);
HDI_STATUS SHIMCloseVideoDecoderDevice(void);
HDI_STATUS SHIM_GetOrgVideoStatusXt(DEVICE_NO decoder, VIDEO_STATUS *pVideoStatus);
HDI_STATUS SHIM_GetVideoHDRParams(DEVICE_NO decoder, VIDEO_HDR_PARAMS *pHdrParams);

extern HDI_STATUS insertWSSData(AV_PORT port);
extern bool  IsPidSet(DEVICE_NO device_no, UBYTE decoder);
extern HDI_STATUS SHIMHandleAudioDecoderEvents(int decoder,int events);
extern HDI_STATUS SHIM_BlankallViewports(bool blank);
extern int IsDebugEnabled(void);
extern void CoreDebug(const char *msg_str, ...);
#ifndef ASPECT_RATIO_REFACTORING
extern void SHIMHandleSDAspectRatio(DEVICE_NO decoder);
#endif /* ASPECT_RATIO_REFACTORING */

#ifdef IP_FRONTEND_SUPPORTED
extern HDI_STATUS getIPFEConfiguredMode(int dev_no, unsigned long *mode);
#endif
extern HDI_STATUS getPollTimeOut(int *timeout);

static HDI_STATUS SHIMPostDecodingErrorToCore(int decoder);

#ifndef SHIM_HANDLE_USER_DATA_EVENTS
static HDI_STATUS SHIMActivateVideoDecoderEvents(int decoder);
#endif
static bool SHIM_IsUserDataStartCodeAvailable(VideoUserDataEx *user_data, SHIM_USER_DATA_START_CODE_TYPE *userdata_start_code);

static SHIM_USER_DATA_START_CODE_TYPE SHIM_IsAnyUserStartCodeAvailable(VideoUserDataEx *user_data);
static bool SHIM_IsNALUserStartCodeAvailable(VideoUserDataEx *user_data);
static bool SHIM_IsMpeg2UserStartCodeAvailable (VideoUserDataEx *user_data);

#if defined(SHIM_ENABLE_DAI_SDK_SWTSP) || defined(SHIM_ENABLE_DAI_SDK_SWESP)
static bool SHIMIsNewFramePresentedEvent(DEVICE_NO decoder, int events);
#endif /* defined(SHIM_ENABLE_DAI_SDK_SWTSP) || defined(SHIM_ENABLE_DAI_SDK_SWESP) */

#ifdef SHIM_CONFIG_VALID_CLOCK_PRIMED_TIMEOUT
void SHIM_PostToDecoderQueue(DEVICE_NO decoder, unsigned long int timeout);
HDI_STATUS SHIM_ClockPrimedEventNotReceivedHandler (uint8_t audioDecoder, uint8_t videoDecoder, uint8_t clkSyncIndex);
#endif

#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
extern HDI_STATUS COREGetProducerDevInfo(XCONNECTION xconn, PRODUCER_DEV_TYPE *prod_dev_type, PRODUCER_DEV_SUB_TYPE *prod_sub_type);
#endif /*  IP_FRONTEND_SUPPORTED,SHIM_MEMORY_FRONDEND_SUPPORTED*/

static void SHIM_NotifyCCDataToCore (DEVICE_NO decoder,VideoUserDataEx *user_data_start);

#ifdef SHIM_CC_INSERTION_ON_VBI
static int SHIM_ParseCCData(VideoUserDataEx *user_data,shim_cc_data *cc_data);
#endif

#ifdef FEATURE_DAI_SDK
void SHIM_PostClockPrimedToCore(DEVICE_NO decoder);
#endif/* FEATURE_DAI_SDK */


static int SHIM_ParseUserData(VideoUserDataEx *user_data,SHIM_USER_DATA_START_CODE_TYPE userdata_start_code,
                                    uint32_t required_userdata,SHIM_CLOSED_CAPTION_TYPES *cc_types);

/*Latest Arm compilers version >=6, inline specifier allowed on function declarations only.
  inline keywoord is included in definition of PARSER_GEN_ReadChar function, so it is giving linker errors
  For resolving these linker errors added static keyword prefix to inline at function declaration.*/
static inline unsigned int shim_to_host_byte_order_32(unsigned int x);
extern bool SHIM_IsCCInsertionOnVBIEnabled(void);
void *shim_get_cc_buffer_handle(void);
shim_circular_queue *shim_get_cc_queue(void);
void SHIM_HandleUserDataEvents(DEVICE_NO decoder);
/*shim polls thorugh CDI proxy*/
OS_EVENT *SHIM_DECODER_QUEUE;
extern SHIM_DECODER_CONTEXT gSHIMDecoderContext[];
extern SHIM_BLENDER_t g_SHIM_blenders[ ];
extern HDI_STATUS VoGetViewportIdToAttachSurface(int decoder, int blender, int *viewportId);
extern HDI_STATUS VoGetAttachedViewportIdFromSurface(int decoder, int blender, int *viewportId);

static void *shim_decoder_queue[SHIM_DECODER_QUEUE_SIZE];
extern HDI_STATUS CORESetTimeCode(ULONG time_code);
extern bool shim_is_big_endian(void);
static bool shim_user_data_registered_itu_t_t35(VideoUserDataEx *user_data,uint32_t sei_payload_size);
extern HDI_STATUS VoAttachViewportAndUpdateToSurface( ViewportAttach viewport_attach, int viewportid,int attachViewportIndex);

/* Convert the 32 bit integer from host byte order to network byte order and vice versa */
inline unsigned int shim_to_host_byte_order_32(unsigned int x)
{
    if (shim_is_big_endian())
    {
        return x;
    }
    else
    {
        /*Changing to big endian assuming nw byte order is 32bit*/
        return (unsigned int)((x>>24) |
                        ((x&0x00FF0000) >> 8) |
                        ((x&0x0000FF00) << 8) |
                        (x<<24));
    }
}

/******************************************************************************
 * Function:      SHIMInitializeVideoDecoder
 * Inputs:         None
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will initialize/reset the video decoder device
 ******************************************************************************/
HDI_STATUS SHIMInitializeVideoDecoder(void)
{
    HDI_STATUS retval=OK;
    PROC_REGISTRY p = {"videodecoder", videodecoder_proc_read_handler,DEFAULT_PROC_BUFFER};
    int i;

    /* Register with the proc interface an handler to the video decoder device */
    retval = proc_register_hndlr(&p);

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_ENTRY," ");

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"Total number of Video Decoder Devices = %d",MAX_NO_VIDEO_DECODER);

       /* Run through the list of all the video decoders (currently only one) and reset the variables */
    for (i=0;i<MAX_NO_VIDEO_DECODER; ++i)
    {
        gVideoDecoder[i].sem=NULL;
        if (( gVideoDecoder[i].sem=OSSemCreate(1))==NULL)
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Failed to create semaphore for video decoder %d",i);
            retval |= NOT_OK;
            break;
        }
        else
        {
            gVideoDecoder[i].fd=-1;
            gVideoDecoder[i].config.streamFormat = STREAM_FORMAT_MPEG_PES;
            gVideoDecoder[i].config.encodedFormat = VIDEO_DECODER_ENCODED_FORMAT_MPEG2;
            gVideoDecoder[i].config.source = VIDEO_DECODER_INPUT_DEMUX;
            gVideoDecoder[i].config.streamId = VIDEO_DECODER_IGNORE_ID;
            if( (gVideoDecoder[i].capsEx.version & VIDEO_DECODER_CAP_V5 )&&(( VideoDecoderCapsV5 *)(gVideoDecoder[i].capsEx.capability))->features & VIDEO_DECODER_FEATURE_SECURE_PIPELINE )
            {
                gVideoDecoder[i].configEx2.streamFormat = STREAM_FORMAT_MPEG_PES;
                gVideoDecoder[i].configEx2.encodedFormat = VIDEO_DECODER_ENCODED_FORMAT_MPEG2;
                gVideoDecoder[i].configEx2.source = VIDEO_DECODER_INPUT_MEMORY;
                gVideoDecoder[i].configEx2.streamId = VIDEO_DECODER_IGNORE_ID;
                gVideoDecoder[i].configEx2.pipelineMode = VIDEO_DECODER_PIPELINE_MODE_NON_SECURE;
                gVideoDecoder[i].configEx2.destMemoryRegion = VIDEO_DECODER_APPLICATION_USE_NON_SECURE;
            }
            gVideoDecoder[i].bIsSecure = false;
            gVideoDecoder[i].bIsCapableSecurePipeline = false;
            gVideoDecoder[i].stopMode = FZ_BLACK;
            gVideoDecoder[i].state= SHIM_DECODER_CLOSED;
            gVideoDecoder[i].bIsVideoBlanked = TRUE;
        gVideoDecoder[i].bIsVideoPlaneEnabledByCore =FALSE;
            gVideoDecoder[i].bIsVideoFreezed = FALSE;
            gVideoDecoder[i].bPostFirstFramePresentedEvent = FALSE;
#ifdef SHIM_VIDEO_NO_FRAME_PRESENT_EVENT_HANDLING
            gVideoDecoder[i].bPostNoFramePresentedEvent = FALSE;
            gVideoDecoder[i].mw_videostatus                     = VIDEO_STOPPED;
#endif/*SHIM_VIDEO_NO_FRAME_PRESENT_EVENT_HANDLING*/
            gVideoDecoder[i].bFrameTickEnabled = false;
            gVideoDecoder[i].video_user_data= SHIM_VIDEO_USER_DATA_NONE;
            gVideoDecoder[i].xconnection=XCONNECTION_INVALID;
            gVideoDecoder[i].videoStatus.line_std_allowed = TRUE;
            gVideoDecoder[i].videoStatus.horz_size=0;
            gVideoDecoder[i].videoStatus.vert_size=0;
            gVideoDecoder[i].core_started_decoder = FALSE;
            gVideoDecoder[i].subscribed_events = 0x00;
            /* isPrimary is not initialised; it will be updated when SetDecoderContext is called */
            gVideoDecoder[i].bLimitResolution= FALSE;
            gVideoDecoder[i].videoSurfaceNumber = 255;

#if defined(SHIM_ENABLE_DAI_SDK_SWTSP) || defined(SHIM_ENABLE_DAI_SDK_SWESP)
            gVideoDecoder[i].bPostFirstVideoParamsChangedEvent = FALSE;
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP || SHIM_ENABLE_DAI_SDK_SWESP */

            gVideoDecoder[i].hdr_params.VUI_transferChar = 0;
            gVideoDecoder[i].hdr_params.SEI_prefTransferChar = 0;

        }
    }

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_EXIT,"Status : %s",((retval == OK)?"SUCCESS":"ERROR"));
    return retval;
}

/******************************************************************************
 * Function:      SHIMCloseVideoDecoderDevice
 * Inputs:        None
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will close the Video Decoder device.
 ******************************************************************************/
HDI_STATUS SHIMCloseVideoDecoderDevice(void)
{
    HDI_STATUS usRetVal=OK;
    int i;

    for(i = 0; i < MAX_NO_VIDEO_DECODER; ++i)
    {
        if (SHIMSubscribeVideoDecoderEvents(i,0) != OK)
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Unable to subscribe user data events");
        }

#ifdef SHIM_CONFIG_CLOCK_SYNC_PRIMED_HANDLING
        if ((usRetVal = VIDEO_DECODER_UNREG_CALLBACK(gVideoDecoder[i].fd,VIDEO_DECODER_FLUSH_RATE_BUFFER)) == -1)
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"***SetupVideoDecoder: Could not unregister a notification routine for Video decoder errno=%d",errno );
        }
        else
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"Unregister client success");
        }
#endif

        usRetVal = VIDEODECODER_CLOSE(gVideoDecoder[i].fd);
        if(usRetVal != 0)
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Failed to Close Video Decoder Device ");
            usRetVal = NOT_OK;
        }
        else
        {
            gVideoDecoder[i].fd = -1;
            gVideoDecoder[i].bIsVideoBlanked = FALSE;
            gVideoDecoder[i].bIsVideoFreezed = TRUE;
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"CLOSED Video Decoder Device Successfully");
        }
    }
#if defined (SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT) || defined (SHIM_OTT_APPS_DEVICE_SHARING_ENABLED)
    SHIM_StartStopVideoDecoderTask(0, TRUE);
#endif /* SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT || defined (SHIM_OTT_APPS_DEVICE_SHARING_ENABLED) */
    return usRetVal;
}


/******************************************************************************
 * Function:      SHIMSetupVideoDecoder()
 * Inputs:         decoder - Identifies the decoder
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will open the video decoder device and retrieves its capabilities.
 ******************************************************************************/
HDI_STATUS SHIMSetupVideoDecoder(int decoder)
{
    HDI_STATUS result=OK;
    VideoDecoderCapsV3 * temp=NULL;
    VideoDecoderCapsV4 * tempv4=NULL;
    VideoDecoderCapsV5  * tempv5=NULL;
    int rval=-1;
    uint32_t version;
    int flags = O_RDWR;
#if defined(SHIM_OTT_APPS_DEVICE_SHARING_ENABLED) && defined(O_CLOEXEC)
    flags = flags | O_CLOEXEC;
#endif
#ifdef SHIM_CONFIG_CLOCK_SYNC_PRIMED_HANDLING
    extern void SHIM_VideoDecoderNotify(int h_device, unsigned int ioctl_req);
#endif /*SHIM_CONFIG_CLOCK_SYNC_PRIMED_HANDLING*/

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_ENTRY,"Decoder  :%d",decoder);

    do
    {
        /* Open the video decoder device */
        sprintf(gVideoDecoder[decoder].devName, "%s%u", VIDEO_DECODER_DEVICE_X, decoder);
        if((gVideoDecoder[decoder].fd = VIDEODECODER_OPEN(gVideoDecoder[decoder].devName, flags)) == -1)
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Can't open video decoder %s , errno = %d", gVideoDecoder[decoder].devName, errno);
            result=NOT_OK;
            break;
        }
        gVideoDecoder[decoder].state = SHIM_DECODER_OPENED;

#ifdef SHIM_CONFIG_CLOCK_SYNC_PRIMED_HANDLING
        if ((rval = VIDEO_DECODER_REG_CALLBACK(gVideoDecoder[decoder].fd,VIDEO_DECODER_FLUSH_RATE_BUFFER,SHIM_VideoDecoderNotify)) == -1)
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"***SetupVideoDecoder: Could not register a notification routine for Video decoder errno=%d",errno );
            result=NOT_OK;
            break;
        }
#endif /*SHIM_CONFIG_CLOCK_SYNC_PRIMED_HANDLING*/
        if( NULL == gVideoDecoder[decoder].capsEx.capability )
        {
            /* Get the supported versions */
            if((rval=VIDEODECODER_IOCTL(gVideoDecoder[decoder].fd,VIDEO_DECODER_GET_CAPS_EX_VERSIONS,&version))==-1)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"IOCTL VIDEO_DECODER_GET_CAPS_EX_VERSIONS returned error. errno=%d",errno );
                result=NOT_OK;
                break;
            }

            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"Video decoder fd [%#x] supports following versions 0x%x",gVideoDecoder[decoder].fd, version);

            gVideoDecoder[decoder].parameter_version = 0;

            if(version & VIDEO_DECODER_CAP_V5)
            {
                gVideoDecoder[decoder].capsEx.capabilitySize=sizeof(VideoDecoderCapsV5);
                gVideoDecoder[decoder].capsEx.version=VIDEO_DECODER_CAP_V5;
                gVideoDecoder[decoder].capsEx.capability=malloc(sizeof(VideoDecoderCapsV5));
                tempv5=(VideoDecoderCapsV5*)gVideoDecoder[decoder].capsEx.capability;
            }
            else if(version & VIDEO_DECODER_CAP_V4)
            {
                gVideoDecoder[decoder].capsEx.capabilitySize=sizeof(VideoDecoderCapsV4);
                gVideoDecoder[decoder].capsEx.version=VIDEO_DECODER_CAP_V4;
                gVideoDecoder[decoder].capsEx.capability=malloc(sizeof(VideoDecoderCapsV4));
                tempv4=(VideoDecoderCapsV4*)gVideoDecoder[decoder].capsEx.capability;
            }
            else if(version & VIDEO_DECODER_CAP_V3)
            {
                gVideoDecoder[decoder].capsEx.capabilitySize=sizeof(VideoDecoderCapsV3);
                gVideoDecoder[decoder].capsEx.version=VIDEO_DECODER_CAP_V3;
                gVideoDecoder[decoder].capsEx.capability=malloc(sizeof(VideoDecoderCapsV3));
                temp=(VideoDecoderCapsV3*)gVideoDecoder[decoder].capsEx.capability;
            }
            else
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Video decoder does not support V3 or V4 or V5 Caps. Supported versions = 0x%x",version);
                result=NOT_OK;
                break;
            }

            if (gVideoDecoder[decoder].capsEx.capability==NULL)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Could not allocate memory of size (%d) for storing video decoder caps",sizeof(VideoDecoderCapsV3));
                result=NOT_OK;
                break;
            }

            /* Get the video decoder capabilities */
            rval = VIDEODECODER_IOCTL(gVideoDecoder[decoder].fd,VIDEO_DECODER_GET_CAPS_EX,&gVideoDecoder[decoder].capsEx);
            if (rval == -1)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"IOCTL VIDEO_DECODER_GET_CAPS_EX_VERSIONS returned error. errno=%d",errno );
                result=NOT_OK;
                break;
            }

            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"Video Decoder fd [%#x] Features (Capabilities)....................",gVideoDecoder[decoder].fd);

#ifdef NO_CODE /* limit resolution */
            if(temp->features & VIDEO_DECODER_CODEC_FEATURE_RESTRICTED_RESOLUTION)
            {
                gVideoDecoder[decoder].bLimitResolution=TRUE;
                rval = VIDEODECODER_IOCTL(gVideoDecoder[decoder].fd,VIDEO_DECODER_GET_ENCODED_FORMAT_RESOLUTION,&gVideoDecoder[decoder].videoencodeconfig);
                if (rval == -1)
                {
                    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_WARNING,"IOCTL VIDEO_DECODER_GET_ENCODED_FORMAT_RESOLUTION returned error. errno=%d",errno );
                }

                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"VideoDecoder Restricted resolution: resolutionMax = %#x frameRateMax = %#x",
                    gVideoDecoder[decoder].videoencodeconfig.resolutionMax, gVideoDecoder[decoder].videoencodeconfig.frameRateMax);
            }
#endif
            if(version&VIDEO_DECODER_CAP_V5)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"VideoDecoder: Features = 0x%x",tempv5->features);
                if(tempv5->features & VIDEO_DECODER_FEATURE_SECURE_PIPELINE)
                {
                    gVideoDecoder[decoder].bIsCapableSecurePipeline = TRUE;
                }

                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"VideoDecoder: supportedEncodingFormats = 0x%x",tempv5->encodedFormats);
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"VideoDecoder: supportedStreamFormats = 0x%x", tempv5->streamFormats);
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"VideoDecoder: source = 0x%x", tempv5->sources);
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"VideoDecoder: sharedHardwareDecoderIndex = 0x%x",tempv5->sharedHardwareDecoderIndex);
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"VideoDecoder: numClockSyncConnections = %d", tempv5->numClockSyncConnections);
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"VideoDecoder: numSourceConnections = %d", tempv5->numSourceConnections);
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"VideoDecoder: lengthMin = %d", tempv5->lengthMin);
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"VideoDecoder: lengthStep = %d", tempv5->lengthStep);
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"VideoDecoder: Parameter version = %d", tempv5->parametersVersion);
                gVideoDecoder[decoder].parameter_version = tempv5->parametersVersion;
            }
            else if(version&VIDEO_DECODER_CAP_V4)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"VideoDecoder: supportedEncodingFormats = 0x%x",tempv4->encodedFormats);
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"VideoDecoder: supportedStreamFormats = 0x%x", tempv4->streamFormats);
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"VideoDecoder: source = 0x%x", tempv4->sources);
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"VideoDecoder: sharedHardwareDecoderIndex = 0x%x",tempv4->sharedHardwareDecoderIndex);
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"VideoDecoder: numClockSyncConnections = %d", tempv4->numClockSyncConnections);
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"VideoDecoder: numSourceConnections = %d", tempv4->numSourceConnections);
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"VideoDecoder: lengthMin = %d", tempv4->lengthMin);
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"VideoDecoder: lengthStep = %d", tempv4->lengthStep);
            }
            else if(version&VIDEO_DECODER_CAP_V3)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"VideoDecoder: supportedEncodingFormats = 0x%x",temp->encodedFormats);
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"VideoDecoder: supportedStreamFormats = 0x%x", temp->streamFormats);
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"VideoDecoder: source = 0x%x", temp->sources);
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"VideoDecoder: sharedHardwareDecoderIndex = 0x%x",temp->sharedHardwareDecoderIndex);
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"VideoDecoder: numClockSyncConnections = %d", temp->numClockSyncConnections);
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"VideoDecoder: numSourceConnections = %d", temp->numSourceConnections);
            }

        }
    }while (0);

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_EXIT,"Status : %s",((result == OK)?"SUCCESS":"ERROR"));
    return result;
}


/******************************************************************************
 * Function:      SHIMConfigureVideoDecoder
 * Inputs:        decoder - Identifies the decoder.
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function configures the decoder and will set the decoding format.
 ******************************************************************************/
HDI_STATUS SHIMConfigureVideoDecoder(int decoder)
{
    HDI_STATUS retval=OK;
    uint32_t features = 0;
    int rval;
    VideoDecoderCapsV3  *VideoDecCaps = NULL;
    VideoDecoderCapsV5 * VideoDecCapsV5 = NULL;
    VideoDecoderCapsV4 * VideoDecCapsV4 = NULL;

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_ENTRY,"Decoder  :%d",decoder);

    do
    {

        /* Configure the video decoder */
        if(gVideoDecoder[decoder].bIsSecure == true
            && gVideoDecoder[decoder].bIsCapableSecurePipeline == TRUE)
        {
            rval = VIDEODECODER_IOCTL(gVideoDecoder[decoder].fd, VIDEO_DECODER_CONFIGURE_EX2, &gVideoDecoder[decoder].configEx2);
        }
        else
        {
        rval = VIDEODECODER_IOCTL(gVideoDecoder[decoder].fd, VIDEO_DECODER_CONFIGURE_EX, &gVideoDecoder[decoder].config);
        }
        if(rval != 0)
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"IOCTL VIDEO_DECODER_CONFIGURE_EX returned error. errno = %d", errno);
            retval = NOT_OK;
            break;
        }
        if(gVideoDecoder[decoder].capsEx.version & VIDEO_DECODER_CAP_V5)
        {
            VideoDecCapsV5=(VideoDecoderCapsV5*)gVideoDecoder[decoder].capsEx.capability;
            features= VideoDecCapsV5->features;
        }
        else if(gVideoDecoder[decoder].capsEx.version & VIDEO_DECODER_CAP_V4)
        {
            VideoDecCapsV4=(VideoDecoderCapsV4*)gVideoDecoder[decoder].capsEx.capability;
            features =  VideoDecCapsV4->features;
        }
        else if(gVideoDecoder[decoder].capsEx.version & VIDEO_DECODER_CAP_V3)
        {
            VideoDecCaps=(VideoDecoderCapsV3*)gVideoDecoder[decoder].capsEx.capability;
            features = VideoDecCaps->features ;
        }

        if (features & VIDEO_DECODER_FEATURE_SET_STREAM_MODE)
        {
            VideoDecoderMode   DecStreamMode = { 0 };

            DecStreamMode.streamMode =  VIDEO_DECODER_STREAM_MODE_SMOOTH_FORWARD;
            DecStreamMode.u.skipMode  =  VIDEO_DECODER_SKIP_NONE;

            /* Set the default decoding mode (SKIP_NONE) */
            rval=VIDEODECODER_IOCTL(gVideoDecoder[decoder].fd, VIDEO_DECODER_SET_STREAM_MODE, &DecStreamMode);
            if (rval ==-1)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"IOCTL VIDEO_DECODER_SET_STREAM_MODE failed. errno =%d",errno);

                /* BEGIN_IRIS_SDK SHIM_CONFIG_IRIS_IGNORE_SET_STREAM_MODE_FAILURE
                 * PURPOSE: Randomly VIDEO_DECODER_SET_STREAM_MODE ioctl is failing during channel change.
                 * video decoder start is successed evethough VIDEO_DECODER_SET_STREAM_MODE ioctl is failing.
                 * So ignore the ioctl failure to view the live viewing.
                 */
#ifndef SHIM_CONFIG_IRIS_IGNORE_SET_STREAM_MODE_FAILURE
                retval=NOT_OK;
                break;
#endif /* !SHIM_CONFIG_IRIS_IGNORE_SET_STREAM_MODE_FAILURE */
                /* END_IRIS_SDK  SHIM_CONFIG_IRIS_IGNORE_SET_STREAM_MODE_FAILURE */
            }
        }
        else
        {
            /* Set the default decoding mode (SKIP_NONE) */
            rval=VIDEODECODER_IOCTL(gVideoDecoder[decoder].fd, VIDEO_DECODER_SET_DECODING_MODE, (void *)VIDEO_DECODER_SKIP_NONE);
            if (rval ==-1)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"IOCTL VIDEO_DECODER_SET_DECODING_MODE failed (Obsolete as of ISSUE18 drivers no need to bother if drivers > ISSUE18 ). errno =%d",errno);
            }
        }

        /* Set display speed to normal speed (i.e. 1000) */
        rval=VIDEODECODER_IOCTL(gVideoDecoder[decoder].fd, VIDEO_DECODER_SET_DISPLAY_SPEED, (void *)1000);
        if (rval ==-1)
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"IOCTL VIDEO_DECODER_SET_DISPLAY_SPEED returned error. errno =%d",errno);
            retval=NOT_OK;
            break;
        }

        /* BEGIN_IRIS_LIVE_VIDEO_EVENTS */
        /* PURPOSE: To post video params changed event on every tune */
#if defined(SHIM_ENABLE_DAI_SDK_SWTSP) || defined(SHIM_ENABLE_DAI_SDK_SWESP) || defined(IRIS_LIVE) 
        gVideoDecoder[decoder].bIsVideoParameterChanged = FALSE;
#endif /* defined(SHIM_ENABLE_DAI_SDK_SWTSP) || defined(SHIM_ENABLE_DAI_SDK_SWESP) || defined (IRIS_LIVE)*/
        /* END_IRIS_LIVE_VIDEO_EVENTS */

    }while (0);

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_EXIT,"Status : %s",((retval == OK)?"SUCCESS":"ERROR"));
    return retval;
}


/******************************************************************************
 * Function:      SHIMSetupVideoSurface
 * Inputs:        decoder - Identifies the decoder.
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will attach the surface to the video decoder,
 *                    configures the surface and attaches the viewports to the surface.
 ******************************************************************************/
HDI_STATUS SHIMSetupVideoSurface(int decoder)
{
    HDI_STATUS retval=OK;
    DeviceName devName;
    uint32_t pixelFormats;
    uint32_t clutFormats;
    Dimension maxDimension;
    bool readWrite;
    ViewportAttach viewport;
    int viewportid[MAX_NUM_VIEWPORT];
    int numviewports=0;
    uint32_t     blender_idx = 0;
    int          viewportId;
    bool isBlenderRequired = TRUE;

/**
 * The below code has to be added in the profile.cfg if the project wants does not want to attach the blender during the box bootup/video inititalisation
 * #define VIDEODECODER_INIT_DEFS {WITH_BLENDER_ATTACHMENT, WITH_BLENDER_ATTACHMENT, WITHOUT_BLENDER_ATTACHMENT}
 */
#ifdef VIDEODECODER_INIT_DEFS
    int videodecoders[SHIM_VIDEO_SURFACE_MAX] = VIDEODECODER_INIT_DEFS;
#endif /* VIDEODECODER_INIT_DEFS */


    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_ENTRY,"Decoder = %d",decoder);

    do
    {
#ifdef VIDEODECODER_INIT_DEFS
        if(videodecoders[decoder] == WITHOUT_BLENDER_ATTACHMENT)
        {
            isBlenderRequired = FALSE;
        }
#endif /* VIDEODECODER_INIT_DEFS */
        /* Get the surface which can be attached to the video decoder */
        retval = VoSurfaceGetSurfaceNumber(VO_SURFACE_VIDEO,(uint8_t)decoder, &gVideoDecoder[decoder].videoSurfaceNumber);
        if (retval !=OK)
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"VoSurfaceGetSurfaceNumber(VO_SURFACE_VIDEO) returned %d", retval);
            retval= NOT_OK;
            break;
        }

        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"Video surface number = %d",gVideoDecoder[decoder].videoSurfaceNumber);

        devName.name = gVideoDecoder[decoder].devName;
        devName.length = strlen(gVideoDecoder[decoder].devName) +1;

        /* Attach the surface to the decoder */
        retval = VoSurfaceAttachDecoder(gVideoDecoder[decoder].videoSurfaceNumber, &devName);
        if (retval != OK)
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"VoSurfaceAttachDecoder failed, result = %d", retval);
            retval= NOT_OK;
            break;
        }

        /* Get the properties of the surface */
        retval= VoSurfaceGetInfo(gVideoDecoder[decoder].videoSurfaceNumber, &pixelFormats, &clutFormats, &maxDimension, &readWrite);
        if (retval !=OK)
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"VoSurfaceGetInfo failed. result = %d", retval);
            retval= NOT_OK;
            break;
        }

        /* Getting blender dimensions is not required for video or iframe surface configuration
        driver will ignore the dimension parameters of the configuration */
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"VoSurfaceGetInfo: Surfacenumber = %d\n  pixelFormat = 0x%x\n clutFormats = 0x%x\n  width = %d\n height = %d\n readWritie = %d }", gVideoDecoder[decoder].videoSurfaceNumber,pixelFormats, clutFormats,maxDimension.width,maxDimension.height,readWrite);

        if (pixelFormats & PIXEL_FORMAT_ARGB32_PACKED)
        {
            gVideoDecoder[decoder].surfaceConfig.pixelFormat = PIXEL_FORMAT_ARGB32_PACKED;
        }
        else if (pixelFormats & PIXEL_FORMAT_YUV)
        {
            gVideoDecoder[decoder].surfaceConfig.pixelFormat = PIXEL_FORMAT_YUV;
        }
        else if (pixelFormats & PIXEL_FORMAT_CbYCrY)
        {
            gVideoDecoder[decoder].surfaceConfig.pixelFormat = PIXEL_FORMAT_CbYCrY;
        }
        else if (pixelFormats & PIXEL_FORMAT_CLUT8)
        {
            gVideoDecoder[decoder].surfaceConfig.pixelFormat = PIXEL_FORMAT_CLUT8;
        }
        else if (pixelFormats & PIXEL_FORMAT_AYUV)
        {
            gVideoDecoder[decoder].surfaceConfig.pixelFormat = PIXEL_FORMAT_AYUV;
        }
        else if (pixelFormats & PIXEL_FORMAT_AYCbCr)
        {
            gVideoDecoder[decoder].surfaceConfig.pixelFormat = PIXEL_FORMAT_AYCbCr;
        }
        else if (pixelFormats & PIXEL_FORMAT_Y4UV2_PLANAR)
        {
            gVideoDecoder[decoder].surfaceConfig.pixelFormat = PIXEL_FORMAT_Y4UV2_PLANAR;
        }
        else if (pixelFormats & PIXEL_FORMAT_ARGB4444_PACKED)
        {
            gVideoDecoder[decoder].surfaceConfig.pixelFormat = PIXEL_FORMAT_ARGB4444_PACKED;
        }
        else if (pixelFormats & PIXEL_FORMAT_RGB565_PACKED)
        {
            gVideoDecoder[decoder].surfaceConfig.pixelFormat = PIXEL_FORMAT_RGB565_PACKED;
        }
        else if (pixelFormats & PIXEL_FORMAT_RGB)
        {
            gVideoDecoder[decoder].surfaceConfig.pixelFormat = PIXEL_FORMAT_RGB;
        }
        else if (pixelFormats & PIXEL_FORMAT_YCbCr)
        {
            gVideoDecoder[decoder].surfaceConfig.pixelFormat = PIXEL_FORMAT_YCbCr;
        }
        else if (pixelFormats & PIXEL_FORMAT_YUV420_MB)
        {
            gVideoDecoder[decoder].surfaceConfig.pixelFormat = PIXEL_FORMAT_YUV420_MB;
        }
        else if (pixelFormats & PIXEL_FORMAT_YUV422_MB)
        {
            gVideoDecoder[decoder].surfaceConfig.pixelFormat = PIXEL_FORMAT_YUV422_MB;
        }
        else
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"No suitable pixel format found for video surface. PixelFormats returned = 0x%x",pixelFormats);
            retval=NOT_OK;
            break;
        }

        gVideoDecoder[decoder].surfaceConfig.clutFormat = 0;
        gVideoDecoder[decoder].surfaceConfig.dimension.height=DENC_RESOLUTION_HEIGHT;
        gVideoDecoder[decoder].surfaceConfig.dimension.width=DENC_RESOLUTION_WIDTH ;

        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"Setting PixelFormat=0x%x for video surface no %d",gVideoDecoder[decoder].surfaceConfig.pixelFormat,gVideoDecoder[decoder].videoSurfaceNumber);

        /* Configure the surface device */
        retval= VoSurfaceSetConfig(gVideoDecoder[decoder].videoSurfaceNumber, &gVideoDecoder[decoder].surfaceConfig);
        if (retval != OK)
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"VoSurfaceSetConfig failed. result = %d",retval);
            retval = NOT_OK;
            break;
        }

        retval=VoSurfaceGetWindowAlignment(gVideoDecoder[decoder].videoSurfaceNumber);
        if (retval !=OK)
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"VoSurfaceGetWindowAlignment returned failure. result = %d", retval);
            retval = NOT_OK;
            break;
        }

        /* Get the count of viewports which can be attached to the surface */
        retval=VoGetViewPortIds(viewportid,gVideoDecoder[decoder].videoSurfaceNumber,&numviewports);
        if (retval!=OK)
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"VoGetViewPortIds returned failure. result = %d",retval);
            retval = NOT_OK;
            break;
        }

#ifdef SHIM_ENABLE_MULTI_CLIENT_TRANSCODE
            /*We are reserving decoder{1:3} for multi transcoding at this point */
            if ( decoder == 1 ||decoder == 2||decoder == 3 )
            {
                return OK;
            }
#endif /* SHIM_ENABLE_MULTI_CLIENT_TRANSCODE */


#ifdef SHIM_TRANSCODING_FEATURE
      /*This is just a hack for transcoding project alone to avoid unnessary attachment of surface1 with blender0, needs to be properly handled later*/
      if ( decoder == 1 )
      {
         return OK;
      }
#endif /* SHIM_TRANSCODING_FEATURE */

        if(isBlenderRequired == TRUE)
        {
            /* {{{ SHIM_CONFIG_PIP_FEATURE */
            for (blender_idx=0; blender_idx<MAX_NUM_BLENDERS;++blender_idx)
            {
                viewport.flipFlag=VIEWPORT_FLIP_NONE;
                viewport.surfaceId=gVideoDecoder[decoder].videoSurfaceNumber;

                retval=VoGetViewportIdToAttachSurface(decoder, blender_idx, &viewportId);
                if ((retval != OK)   || (viewportId == SHIM_VIEWPORT_LEVEL_INVALID))
                {
                    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"VoGetViewportIdToAttachSurface failed. viewportId = %d, continue to find the viewport for the next blender",viewportId);
                    retval = NOT_OK;
                    continue;
                }

                retval = VoAttachViewportAndUpdateToSurface(viewport,viewportId,blender_idx);
                if (retval != OK)
                {
                    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"VoAttachViewportAndUpdateToSurface failed. result = %d",retval);
                    retval = NOT_OK;
                    continue;
                }
            ++g_SHIM_surfaces[viewport.surfaceId].num_attachedViewport;
                /* Enable the viewports */
#if 0
                retval=VoViewPortEnable((uint8_t)viewportId,true);
                if ( retval != OK)
                {
                    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"VoViewPortEnable returned failure. result = %d",retval);
                    retval = NOT_OK;
                    continue;
                }
#endif
            }
        }

        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_WARNING," isBlenderRequired = %d",isBlenderRequired);

    }while (0);

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_EXIT,"Status : %s",((retval == OK)?"SUCCESS":"ERROR"));
    return retval;
}

/******************************************************************************
 * Function:      SHIMAttachVideoDecoderToClocksync
 * Inputs:         decoder - Identifies the decoder.
 *                    clocksync - Identifies the clock sync device
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will attach the video decoder device to the clocksync device.
 ******************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
HDI_STATUS SHIMAttachVideoDecoderToClocksync(int decoder,intptr_t clocksync)
#else
HDI_STATUS SHIMAttachVideoDecoderToClocksync(int decoder,int clocksync)
#endif

{
    HDI_STATUS retval=OK;
    int rv;

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_ENTRY,"Video Decoder  :%d, Clocksync : %d",decoder,clocksync);
    if((rv=VIDEODECODER_IOCTL(gVideoDecoder[decoder].fd,VIDEO_DECODER_ATTACH_CLOCK_SYNC,(void*)clocksync))==-1)
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"ioctl VIDEO_DECODER_ATTACH_CLOCK_SYNC failed. errno = %d",errno);
        retval=NOT_OK;
    }

    gVideoDecoder[decoder].clockSyncDeviceNr = clocksync;

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_EXIT,"Status : %s",((retval == OK)?"SUCCESS":"ERROR"));
    return retval;
}

/******************************************************************************
 * Function:      H2CAV_EnableUserData
 * Inputs:        decoder - Identifies the decoder.
 *                user_data_field - Indicates if user data has to be processed or not.
*                 cc_consumer - interested customer analogue display or OSD display
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function is called to inform whether user data has to be processed or not.
 ******************************************************************************/
void H2CAV_EnableUserData(DEVICE_NO decoder, uint32_t  user_data_field, uint32_t cc_consumer)
{
    UBYTE err;
    int required_events = 0;

    VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_INTERNAL_ENTRY,"Decoder  :%d, user_data_field : %d",decoder,user_data_field);

    OSSemPend(gVideoDecoder[decoder].sem,0,&err);
    if (err != OS_NO_ERR)
    {
        VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_ERROR,"Failed to acquire the semaphore for video decoder %d",decoder);
        return;
    }

    if (gVideoDecoder[decoder].bPostFirstFramePresentedEvent == FALSE)
    {
        required_events = gVideoDecoder[decoder].subscribed_events | VIDEO_DECODER_EVENT_USER_DATA_AVAILABLE;
        if (SHIMSubscribeVideoDecoderEvents(decoder,required_events) != OK)
        {
            VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_ERROR,"Unable to subscribe user data events");
        }
    }

    if (user_data_field == VIDEO_USER_DATA_3)
    {
        gVideoDecoder[decoder].video_user_data |= SHIM_PARSE_CC_DATA;
        gVideoDecoder[decoder].cc_data_consumer |= cc_consumer;

        VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_DEBUG_HIGH,"Enabled user data for CC");
    }
    else
    {
        VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_DEBUG_HIGH,"Unhandled userdata : %d",user_data_field);
    }

    OSSemPost(gVideoDecoder[decoder].sem);

    VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_INTERNAL_EXIT,"Status : %s","SUCCESS");
    return;
}

/******************************************************************************
 * Function:      H2CAV_DisableUserData
 * Inputs:        decoder - Identifies the decoder.
 *                user_data_field - Indicates which user data has to be processed or not.
*                 cc_consumer - interested customer analogue display or OSD display
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                OK/NOT_OK
 * Description:  This function is called to inform whether user data has to be processed or not.
 ******************************************************************************/

void H2CAV_DisableUserData(DEVICE_NO decoder, uint32_t  user_data_field, uint32_t cc_consumer)
{
    UBYTE err;
    int required_events = 0;

    VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_INTERNAL_ENTRY,"Decoder  :%d, user_data_field : %d",decoder,user_data_field);

    OSSemPend(gVideoDecoder[decoder].sem,0,&err);
    if (err != OS_NO_ERR)
    {
        VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_ERROR,"Failed to acquire the semaphore for video decoder %d",decoder);
        return;
    }


    if (user_data_field == VIDEO_USER_DATA_3)
    {
        gVideoDecoder[decoder].cc_data_consumer &= (~cc_consumer);

        if (gVideoDecoder[decoder].cc_data_consumer == 0)
        {
            /* un-subscribe for user data only if neither analogue nor OSD needs CC data */
            gVideoDecoder[decoder].video_user_data &= (~SHIM_PARSE_CC_DATA);

            required_events = gVideoDecoder[decoder].subscribed_events & (~VIDEO_DECODER_EVENT_USER_DATA_AVAILABLE);

            if (SHIMSubscribeVideoDecoderEvents(decoder,required_events) != OK)
            {
                VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_ERROR,"Unable to subscribe user data events");
            }
        }
        VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_DEBUG_HIGH,"Disabled user data for CC");
    }
    else
    {
        VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_DEBUG_HIGH,"Unhandled userdata : %d",user_data_field);
    }

    OSSemPost(gVideoDecoder[decoder].sem);

    VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_INTERNAL_EXIT,"Status : %s","SUCCESS");
    return;
}


/******************************************************************************
 * Function:      SHIMConfigureVideoFormat
 * Inputs:         decoder - Identifies the decoder.
 *                    encodedFormat - Video Encoding format
 *                    streamFormat - Stream Format
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will configure the audio decoder with the necessary params.
 ******************************************************************************/
HDI_STATUS SHIMConfigureVideoFormat(DEVICE_NO decoder,uint32_t encodedFormat,uint32_t streamFormat)
{
    HDI_STATUS retval = OK;
    bool bconfigure_videoformat = FALSE;
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
    PRODUCER_DEV_TYPE prod_dev_type;
    PRODUCER_DEV_SUB_TYPE prod_sub_type = PRODUCER_DEV_SUB_TYPE_UNAVAILABLE;
#endif/*#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK*/

    /* BEGIN_IRIS_LIVE_SWESP */
    /* PURPOSE: To configure video decoder as memory input mode in swesp */
#if defined (SHIM_IP_HTTP_NONTS_PLAYBACK) || defined(SHIM_ENABLE_DAI_SDK_SWESP) || defined (IRIS_LIVE_SWESP)
    uint32_t source = 0;
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK || defined(SHIM_ENABLE_DAI_SDK_SWESP) || IRIS_LIVE_SWESP */
    /* END_IRIS_LIVE_SWESP */

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_ENTRY,"Decoder  :%d, encodedFormat = 0x%x, streamFormat = 0x%x",decoder,encodedFormat,streamFormat);

    ENTER_PROTECTED_VIDEO_DECODER(decoder);

    /* We cannot configure the decoder if its in the running state */
    if (gVideoDecoder[decoder].state != SHIM_DECODER_RUNNING)
    {
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
        retval =  COREGetProducerDevInfo(
                    gVideoDecoder[decoder].xconnection,
                    &prod_dev_type,
                    &prod_sub_type);

        if (OK != retval )
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR," COREGetProducerDevInfo failed xconnection %d",gVideoDecoder[decoder].xconnection);
        }

    if (prod_sub_type ==  PRODUCER_DEV_SUB_TYPE_NONTS
           || prod_sub_type ==  PRODUCER_DEV_SUB_TYPE_NONTS_SECURE
           || prod_sub_type ==  PRODUCER_DEV_SUB_TYPE_MSS_VOD)
        {
            source = VIDEO_DECODER_INPUT_MEMORY;
        }
        else
        {
#ifdef SHIM_ENABLE_DAI_SDK_SWESP
            if(XCIsLiveSubstitutionAvailable(gVideoDecoder[decoder].xconnection))
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_MILESTONE,"Video decoder input source is Memory");
                source =  VIDEO_DECODER_INPUT_MEMORY;
            }
            else
#endif /* SHIM_ENABLE_DAI_SDK_SWESP */
            {
                source =  VIDEO_DECODER_INPUT_DEMUX;
            }
        }
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH," VIDEO_DECODER_INPUT source = 0x%x  ", source);
#else
#ifdef SHIM_ENABLE_DAI_SDK_SWESP
        if(XCIsLiveSubstitutionAvailable(gVideoDecoder[decoder].xconnection))
        {
           source =  VIDEO_DECODER_INPUT_MEMORY;
        }
        else
        {
           source =  VIDEO_DECODER_INPUT_DEMUX;
        }
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_MILESTONE,"Video decoder input source = 0x%x", source);
        /* BEGIN_IRIS_LIVE_SWESP */
        /* PURPOSE: To configure video decoder as memory input mode in swesp */
#elif defined ( IRIS_LIVE_SWESP )
        source =  VIDEO_DECODER_INPUT_DEMUX;
#endif /* SHIM_ENABLE_DAI_SDK_SWESP */
        /* END_IRIS_LIVE_SWESP */
#endif/*#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK*/

        /* BEGIN_IRIS_LIVE_SWESP */
        /* PURPOSE: To configure video decoder as memory input mode in swesp */
#ifdef IRIS_LIVE_SWESP
        if(XCIsLiveSubstitutionAvailable(gVideoDecoder[decoder].xconnection))
        {
           source =  VIDEO_DECODER_INPUT_MEMORY;
        }
#endif /* IRIS_LIVE_SWESP */
        /* END_IRIS_LIVE_SWESP */

       /* BEGIN_IRIS_LIVE_SWTSP_FORCE_CODEC_CONFIG */
       /* PURPOSE: To force configure codec on iris channel for corrupted video  */
#ifdef IRIS_LIVE_SWTSP_FORCE_CODEC_CONFIG
       /*
        * On Latest driver release, video are seeing corrupted when switched from 1920 X 1020 to 704 X 576 services
        * no av in random service, force video codec configuraion for every DAI serivce has fixed these issues
        * so for time being added this code to force video codec configure on DAI service
        */
        if(XCIsLiveSubstitutionAvailable(gVideoDecoder[decoder].xconnection))
        {
            bconfigure_videoformat = TRUE;
        }
#endif /* IRIS_LIVE_SWTSP_FORCE_CODEC_CONFIG */
       /* END_IRIS_LIVE_SWTSP_FORCE_CODEC_CONFIG */


        /* Reconfigure the video decoder only if it is different from the existing format */
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
        if(prod_sub_type ==  PRODUCER_DEV_SUB_TYPE_NONTS_SECURE)
        {
            if (((encodedFormat != gVideoDecoder[decoder].configEx2.encodedFormat) ||
                (streamFormat != gVideoDecoder[decoder].configEx2.streamFormat)||
                (source != gVideoDecoder[decoder].configEx2.source) ) &&
                ((gVideoDecoder[decoder].capsEx.version & VIDEO_DECODER_CAP_V5 )&& 
                (( VideoDecoderCapsV5 *)(gVideoDecoder[decoder].capsEx.capability))->features & VIDEO_DECODER_FEATURE_SECURE_PIPELINE))
            {
                gVideoDecoder[decoder].bIsSecure = true;
                gVideoDecoder[decoder].configEx2.encodedFormat = encodedFormat;
                gVideoDecoder[decoder].configEx2.sourceDevice = gVideoDecoder[decoder].config.sourceDevice;
                gVideoDecoder[decoder].configEx2.source= VIDEO_DECODER_INPUT_MEMORY;
                gVideoDecoder[decoder].configEx2.streamId = gVideoDecoder[decoder].config.streamId;
                gVideoDecoder[decoder].configEx2.pipelineMode = VIDEO_DECODER_PIPELINE_MODE_SECURE;
                gVideoDecoder[decoder].configEx2.destMemoryRegion = VIDEO_DECODER_APPLICATION_USE_SECURE;
                gVideoDecoder[decoder].configEx2.streamFormat = STREAM_FORMAT_MPEG_ES;

                /*
                 * change the config.source to unknown so that video decoder will get reconfigured,
                 * if the decoder source is changed from memory to demux
                 * while switch the video configuration from secure pipeline to non secure
                 */
                gVideoDecoder[decoder].config.source = 0;
                bconfigure_videoformat = TRUE;
            }
        }
        else
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */
        {
            if ((encodedFormat != gVideoDecoder[decoder].config.encodedFormat) ||
                (streamFormat != gVideoDecoder[decoder].config.streamFormat)
                /* BEGIN_IRIS_LIVE_SWESP */
                /* PURPOSE: To configure video decoder as memory input mode in swesp */
#if defined (SHIM_IP_HTTP_NONTS_PLAYBACK) || defined(SHIM_ENABLE_DAI_SDK_SWESP) || defined (IRIS_LIVE_SWESP)
               ||  (source != gVideoDecoder[decoder].config.source)
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK || SHIM_ENABLE_DAI_SDK_SWESP || IRIS_LIVE_SWESP */
                /* END_IRIS_LIVE_SWESP */
                )
            {
                gVideoDecoder[decoder].config.encodedFormat = encodedFormat;
                gVideoDecoder[decoder].config.streamFormat = streamFormat;
                /* BEGIN_IRIS_LIVE_SWESP */
                /* PURPOSE: To configure video decoder as memory input mode in swesp */
#if defined (SHIM_IP_HTTP_NONTS_PLAYBACK) || defined(SHIM_ENABLE_DAI_SDK_SWESP)|| defined (IRIS_LIVE_SWESP)
                gVideoDecoder[decoder].config.source            =   source;
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK || SHIM_ENABLE_DAI_SDK_SWESP || IRIS_LIVE_SWESP */
                /* END_IRIS_LIVE_SWESP */
                bconfigure_videoformat = TRUE;
            }
        }

#ifdef SHIM_FORCE_CODEC_CONFIGURUE
/*
 * On Latest driver release, video are seeing corrupted when switched from 1920 X 1020 to 704 X 576 services
 * no av in random service, force video codec configuraion for every DAI serivce has fixed these issues
 * so for time being added this code to force video codec configure on DAI service
 */
        if(XCIsLiveSubstitutionAvailable(gVideoDecoder[decoder].xconnection))
        {
            bconfigure_videoformat = TRUE;
        }
#endif /* SHIM_FORCE_CODEC_CONFIGURUE  */

        if (bconfigure_videoformat == TRUE)
        {
            retval=SHIMConfigureVideoDecoder(decoder);
            if (retval != OK)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"H2CAV_ConfigureDecoder() ConfigureVideoDecoder failed");
                retval=NOT_OK;
            }
        }
    }

    /* Release the semaphore */
    LEAVE_PROTECTED_VIDEO_DECODER(decoder);

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_EXIT,"Status : %s",((retval == OK)?"SUCCESS":"ERROR"));
    return retval;
}



/******************************************************************************
 * Function:      SHIMGetVideoDecoderState
 * Inputs:         decoder - Identifies the decoder.
 *                    videoDecState - pointer to hold the video decoder state
 * Ouputs:        videoDecState
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:   This function will return the current state of the video decoder.
 ******************************************************************************/
HDI_STATUS SHIMGetVideoDecoderState(DEVICE_NO decoder, VIDEO_STATE *videoDecState)
{
    if(!IS_VALID_VIDEO_DECODER(decoder))
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid Decoder (%d) passed as identifier.",decoder );
        return NOT_OK;
    }
    /* Map the video decoder states used by SHIM to the corresponding HDI States */
    if (gVideoDecoder[decoder].state == SHIM_DECODER_RUNNING)
    {
        *videoDecState = VIDEO_RUNNING;
    }
    else if (gVideoDecoder[decoder].state == SHIM_DECODER_ERROR)
    {
        *videoDecState = VIDEO_ERROR;
    }
    else
    {
        *videoDecState = VIDEO_STOPPED;
    }

    return OK;
}


/******************************************************************************
 * Function:      playBackStopVideoDecoderXt
 * Inputs:         xcon - XConnection.
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function is added to stop the video decoder in case of Playback when EOF is reached.
 *               This function is introduced because ES-Filter will be closed if HDIStopVideoXt is called,
 *               to avoid this the new function is added where ES-Filter will not be closed and if there is a
 *               call for playback again it will happen..
 ******************************************************************************/
HDI_STATUS playBackStopVideoDecoderXt (XCONNECTION xcon)
{
    HDI_STATUS result = OK;
    OS_STATUS osStatus;
    DEVICE_NO           x_demux_dev_no;
    PRODUCER_DEV_TYPE   x_prod_type;
    DEVICE_NO           x_prod_dev_no;
    CONSUMER_DEV_TYPE   x_cons_type;
    DEVICE_NO           x_cons_dev_no;
    HDI_PL_VIDEO_STATUS_CHANGED_XT videoStatusPl;
#if (defined(IP_FRONTEND_SUPPORTED) ||defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
    PRODUCER_DEV_TYPE prod_dev_type;
    PRODUCER_DEV_SUB_TYPE prod_sub_type;
#endif

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_ENTRY,"XConnection  :%d",xcon);

    result = COREResolveXconnectionXt(xcon,&x_demux_dev_no, &x_prod_type, &x_prod_dev_no, &x_cons_type, &x_cons_dev_no);
    if (result != OK)
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"COREResolveXconnectionXt returned error.");
        return NOT_OK;
    }

    if (!IS_VALID_LOGICAL_DECODER(x_cons_dev_no))
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"logical decoder id passed (%d). isPrimary[%d]",
                                         (int)x_cons_dev_no, gSHIMDecoderContext[x_cons_dev_no].decoderContext.isPrimary);
        return PARAMETER_ERROR;
    }

    x_cons_dev_no    = gSHIMDecoderContext[x_cons_dev_no].decoderContext.VideoDecoderNr;

    do
    {
        ENTER_PROTECTED_VIDEO_DECODER(x_cons_dev_no);

        /* If the video decoder is already in the stopped state, simply return */
        if (gVideoDecoder[x_cons_dev_no].state == SHIM_DECODER_STOPPED)
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Video decoder is already in the stopped state");
            result = OK;
            break;
        }

#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
        result =  COREGetProducerDevInfo(
                    xcon,
                    &prod_dev_type,
                    &prod_sub_type);

        if (OK != result )
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR," COREGetProducerDevInfo failed xconnection %d",xcon);
            break;
        }
#endif/*#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_IP_HTTP_TS_PLAYBACK) || defined(SHIM_IP_HTTP_NONTS_PLAYBACK) || defined(SHIM_IP_OTT_PLAYBACK)) || defined(SHIM_IP_UDP_VOD_PLAYBACK)*/


        if ((x_prod_type == PDT_FILE)
#ifdef SHIM_MEMORY_FRONDEND_SUPPORTED
              ||((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type != PRODUCER_DEV_SUB_TYPE_IP_LIVE))
#endif /* SHIM_MEMORY_FRONDEND_SUPPORTED */
          )
        {
             /* Release the semaphore */
             LEAVE_PROTECTED_VIDEO_DECODER(x_cons_dev_no)
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"calling HDI2MSItemControlComponent for xcon:%d SHIM_HDI2MS_VIDEO FALSE ",xcon);
            result = HDI2MSItemControlComponent(gVideoDecoder[x_cons_dev_no].xconnection, SHIM_HDI2MS_VIDEO, FALSE);

            ENTER_PROTECTED_VIDEO_DECODER(x_cons_dev_no);
            if (result != OK)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"HDI2MSItemControlComponent returned error. result = %d",result);
            }
        }

        /* Post an event to Core to say the video status has changed */
        gVideoDecoder[x_cons_dev_no].state = SHIM_DECODER_STOPPED;
                gVideoDecoder[x_cons_dev_no].bIsVideoFreezed = TRUE;
        videoStatusPl.xconnection = gVideoDecoder[x_cons_dev_no].xconnection;
        videoStatusPl.video_state.state = VIDEO_STOPPED;
#ifdef SHIM_VIDEO_NO_FRAME_PRESENT_EVENT_HANDLING
        gVideoDecoder[x_cons_dev_no].mw_videostatus = VIDEO_STOPPED;
#endif/*SHIM_VIDEO_NO_FRAME_PRESENT_EVENT_HANDLING*/
        videoStatusPl.change_mask = VIDEO_DECODING_STATE_CHANGED;

       /* VEDHA - core shall identify the decoder whether it is primary or secondary, so special flag is not required to report PIP or main */

        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"Posting HDI_EV_VIDEO_STATUS_CHANGED_XT (VIDEO_STOPPED) event to Core");

        osStatus = OSQPostToCore(HDI_EV_VIDEO_STATUS_CHANGED_XT,&videoStatusPl, sizeof(videoStatusPl));
        if (osStatus != OS_NO_ERR)
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"OSQPostToCore returned error. retval = %d",osStatus);
            result = NOT_OK;
            break;
        }
    }while (0);

    /* Release the semaphore */
    LEAVE_PROTECTED_VIDEO_DECODER(x_cons_dev_no)

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_EXIT,"Status : %s",((result == OK)?"SUCCESS":"ERROR"));
    return result;
}

/******************************************************************************
 * Function:      SHIMGetCurrentVideoAspectRatio
 * Inputs:         pCurrentVideoAspectRatio - pointer to hold the current video aspect ratio.
 * Ouputs:        pCurrentVideoAspectRatio
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will return the current video aspect ratio
 ******************************************************************************/
HDI_STATUS SHIMGetCurrentVideoAspectRatio(DEVICE_NO decoder,ASPECT_RATIOS *pCurrentVideoAspectRatio)
{
    if (pCurrentVideoAspectRatio == NULL)
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid parameter passed as argument");
        return NOT_OK;
    }

    *pCurrentVideoAspectRatio = gVideoDecoder[decoder].videoStatus.pel_aspect_ratio;
    return OK;
}

/******************************************************************************
 * Function:      SHIMConfigureAudioDecoder
 * Inputs:         decoder - Identifies the decoder.
 *                    pVideoStatus - pointer to hold the video status
 *                    scan_mode - pointer to hold the scan mode
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will return the current video decoder parameters
 ******************************************************************************/
HDI_STATUS GetVideoStatus(DEVICE_NO decoder, VIDEO_STATUS *pVideoStatus,VIDEO_SCAN_MODE *scan_mode, VIDEO_HDR_PARAMS *hdr_params)
{
    HDI_STATUS result = OK;
    int rval;
    void * videoParams = NULL;
    int width,height,sampleAspectRatioWidth, sampleAspectRatioHeight;
    uint8_t aspectRatio,scanType,frameRate;
    VideoParametersContainer vid_param_container;

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_ENTRY,"Decoder  :%d",decoder);
    memset(&vid_param_container, 0, sizeof(VideoParametersContainer) );

    ENTER_PROTECTED_VIDEO_DECODER(decoder);

    if (gVideoDecoder[decoder].capsEx.version >= VIDEO_DECODER_CAP_V5)
    {
        if (gVideoDecoder[decoder].parameter_version == VIDEO_DECODER_PARAMETERS_V1)
        {
            vid_param_container.version = VIDEO_DECODER_PARAMETERS_V1;
            vid_param_container.parameter = malloc(sizeof(VideoParametersV1));
            vid_param_container.parameterSize =  sizeof(VideoParametersV1);

            rval = VIDEODECODER_IOCTL(gVideoDecoder[decoder].fd, VIDEO_DECODER_GET_PARAMETERS_EX3, &vid_param_container);
            if (rval != 0)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"GetVideoStatus: VIDEO_DECODER_GET_PARAMETERS_EX3 ioctl failed, errno = %d\n", errno);
                result = NOT_OK;
            }
        }
        else if (gVideoDecoder[decoder].parameter_version == VIDEO_DECODER_PARAMETERS_V2)
        {
            vid_param_container.version = VIDEO_DECODER_PARAMETERS_V2;
            vid_param_container.parameter = malloc(sizeof(VideoParametersV2));
            vid_param_container.parameterSize =  sizeof(VideoParametersV2);

            rval = VIDEODECODER_IOCTL(gVideoDecoder[decoder].fd, VIDEO_DECODER_GET_PARAMETERS_EX3, &vid_param_container);
            if (rval != 0)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"GetVideoStatus: VIDEO_DECODER_GET_PARAMETERS_EX3 ioctl failed, errno = %d\n", errno);
                result = NOT_OK;
            }
        }
        else
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"GetVideoStatus: video decoder parameter version not supported, version = %d\n", gVideoDecoder[decoder].parameter_version);
        }
    }
    else if(gVideoDecoder[decoder].capsEx.version ==VIDEO_DECODER_CAP_V4)
    {
        videoParams= (VideoParametersEx2 *)malloc(sizeof(VideoParametersEx2));

        rval = VIDEODECODER_IOCTL(gVideoDecoder[decoder].fd, VIDEO_DECODER_GET_PARAMETERS_EX2, videoParams);
        if (rval != 0)
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"GetVideoStatus: VIDEO_DECODER_GET_PARAMETERS_EX2 ioctl failed, errno = %d\n", errno);
            result = NOT_OK;
        }
    }
    else /* if( gVideoDecoder[decoder].capsEx.version <VIDEO_DECODER_CAP_V4)  */
    {
        videoParams= (VideoParametersEx *)malloc(sizeof(VideoParametersEx));

    /* Get the current video parameters */
        rval = VIDEODECODER_IOCTL(gVideoDecoder[decoder].fd, VIDEO_DECODER_GET_PARAMETERS_EX, videoParams);
        if (rval != 0)
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"GetVideoStatus: VIDEO_DECODER_GET_VIDEO_PARAMS ioctl failed, errno = %d\n", errno);
            result = NOT_OK;
        }
    }

    if(result==OK)
    {

        if (gVideoDecoder[decoder].capsEx.version >= VIDEO_DECODER_CAP_V5)
        {
            if(gVideoDecoder[decoder].parameter_version == VIDEO_DECODER_PARAMETERS_V1)
            {
                width =(*(VideoParametersV1 *) (vid_param_container.parameter)).videoResolution.width;
                height =(*(VideoParametersV1 *) (vid_param_container.parameter)).videoResolution.height;
                aspectRatio = (*(VideoParametersV1 *) (vid_param_container.parameter)).aspectRatio;
                scanType = (*(VideoParametersV1 *) (vid_param_container.parameter)).scanType;
                frameRate =(*(VideoParametersV1 *) (vid_param_container.parameter)).frameRate;
				sampleAspectRatioWidth = (*(VideoParametersV1 *) (vid_param_container.parameter)).extendedSampleAspectRatioWidth;
				sampleAspectRatioHeight = (*(VideoParametersV1 *) (vid_param_container.parameter)).extendedSampleAspectRatioHeight;

                if(NULL != vid_param_container.parameter)
                {
                    free(vid_param_container.parameter);
                    vid_param_container.parameter = NULL;
                }

            }
            /* In future if required, we will extract the transferCharacteristics, matrixCoefficients
               and preferredTransferCharacteristics */
            else if(gVideoDecoder[decoder].parameter_version == VIDEO_DECODER_PARAMETERS_V2)
            {
                width =(*(VideoParametersV2 *) (vid_param_container.parameter)).videoResolution.width;
                height =(*(VideoParametersV2 *) (vid_param_container.parameter)).videoResolution.height;
                aspectRatio = (*(VideoParametersV2 *) (vid_param_container.parameter)).aspectRatio;
                scanType = (*(VideoParametersV2 *) (vid_param_container.parameter)).scanType;
                frameRate =(*(VideoParametersV2 *) (vid_param_container.parameter)).frameRate;
				sampleAspectRatioWidth = (*(VideoParametersV2 *) (vid_param_container.parameter)).extendedSampleAspectRatioWidth;
				sampleAspectRatioHeight = (*(VideoParametersV2 *) (vid_param_container.parameter)).extendedSampleAspectRatioHeight;

                hdr_params->SEI_prefTransferChar = 0;
                hdr_params->VUI_transferChar = 0;
                if((*(VideoParametersV2 *) (vid_param_container.parameter)).infoPresent & VIDEO_DECODER_PARAMETER_EX_TRANSFER_CHARACTERISTICS)
                {
                    hdr_params->VUI_transferChar = (*(VideoParametersV2 *) (vid_param_container.parameter)).transferCharacteristics;
                }
                if((*(VideoParametersV2 *) (vid_param_container.parameter)).infoPresent & VIDEO_DECODER_PARAMETER_EX_PREFERRED_TRANSFER_CHARACTERISTICS)
                {
                    hdr_params->SEI_prefTransferChar = (*(VideoParametersV2 *) (vid_param_container.parameter)).preferredTransferCharacteristics;
                }

                if(NULL != vid_param_container.parameter)
                {
                    free(vid_param_container.parameter);
                    vid_param_container.parameter = NULL;
                }

            }
            else
            {
                 VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"GetVideoStatus: video decoder parameter version not supported, version = %d\n", gVideoDecoder[decoder].parameter_version);
            }

        }
        else if( gVideoDecoder[decoder].capsEx.version ==VIDEO_DECODER_CAP_V4)
        {
            width =((VideoParametersEx2 *) (videoParams))->videoResolution.width;
            height =((VideoParametersEx2 *) (videoParams))->videoResolution.height;
            aspectRatio = ((VideoParametersEx2 *) (videoParams))->aspectRatio;
            scanType = ((VideoParametersEx2 *) (videoParams))->scanType;
            frameRate =( (VideoParametersEx2 *) (videoParams))->frameRate;
			sampleAspectRatioWidth = ((VideoParametersEx2 *) (videoParams))->extendedSampleAspectRatioWidth;
			sampleAspectRatioHeight = ((VideoParametersEx2 *) (videoParams))->extendedSampleAspectRatioHeight;

            if(NULL != videoParams)
            {
                free(videoParams);
                videoParams = NULL;
            }

        }
        else /* if( gVideoDecoder[decoder].capsEx.version <VIDEO_DECODER_CAP_V4) */
        {
            width =((VideoParametersEx *) (videoParams))->videoResolution.width;
           height =((VideoParametersEx *) (videoParams))->videoResolution.height;
           aspectRatio = ((VideoParametersEx *) (videoParams))->aspectRatio;
           scanType = ((VideoParametersEx *) (videoParams))->scanType;
           frameRate =( (VideoParametersEx *) (videoParams))->frameRate;
			sampleAspectRatioWidth = ((VideoParametersEx *) (videoParams))->extendedSampleAspectRatioWidth;
			sampleAspectRatioHeight = ((VideoParametersEx *) (videoParams))->extendedSampleAspectRatioHeight;

            if(NULL != videoParams)
            {
                free(videoParams);
                videoParams = NULL;
            }

        }

		/* SAR Other Aspect ratio. */
		if (aspectRatio == DECODER_SAMPLE_ASPECT_RATIO_EXTENDED)
		{
			float sampleAspectRatio;

	    	sampleAspectRatio = (float)(width * sampleAspectRatioWidth) / (float)(height * sampleAspectRatioHeight);
	    	if( sampleAspectRatio > 1.70 )
	    		aspectRatio = DECODER_DISPLAY_ASPECT_RATIO_16_9;
	    	else
	    		aspectRatio = DECODER_DISPLAY_ASPECT_RATIO_4_3;
        }

        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"Video Parameters ........................................................ ");
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"VideoResolution.width = %d, VideoResolution.height = %d\nFrameRate = %d AspectRatio = %d, scanType = %d",
                width, height,frameRate, aspectRatio,scanType);

        /* Update the current video status fields */
        pVideoStatus->horz_size =(USHORT) width;
        pVideoStatus->vert_size = (USHORT) height;

        if (!(pVideoStatus->horz_size ==0 || pVideoStatus->vert_size == 0))
        {
            if(pVideoStatus->vert_size <= 488)
            {
                pVideoStatus->vert_size = 480;
            }
            else if(pVideoStatus->vert_size <= 728 &&  pVideoStatus->vert_size > 576 )
            {
                pVideoStatus->vert_size = 720;
            }
            else  if(pVideoStatus->vert_size <= 1088 && pVideoStatus->vert_size > 720)
            {
                pVideoStatus->vert_size = 1080;
            }
            else  if(pVideoStatus->vert_size <= 2160 && pVideoStatus->vert_size > 1088)
            {
                pVideoStatus->vert_size = 2160;
            }

            switch (aspectRatio)
            {
                case DECODER_DISPLAY_ASPECT_RATIO_16_9:
                    /*This aspect ratio is not being handled by the core so we are treating it as 16:9*/
                case VIDEO_DECODER_ASPECT_RATIO_21_9:
                    pVideoStatus->pel_aspect_ratio = AR16_9;
                    break;
                case DECODER_DISPLAY_ASPECT_RATIO_4_3:
                default:
                    pVideoStatus->pel_aspect_ratio = AR4_3;
                    break;
            }

            if(scanType == DECODER_SCAN_TYPE_INTERLACED)
            {
                *scan_mode=INTERLACED;
                switch(frameRate)
                {
                    case VIDEO_DECODER_FRAME_RATE_29_97:
                        pVideoStatus->frame_rate = FR_29_97HZ;
                        break;
                    case VIDEO_DECODER_FRAME_RATE_30:
                        pVideoStatus->frame_rate = FR_30HZ;
                        break;
                    case VIDEO_DECODER_FRAME_RATE_50:
                        pVideoStatus->frame_rate = FR_50HZ;
                        break;
                    case VIDEO_DECODER_FRAME_RATE_59_94:
                        pVideoStatus->frame_rate = FR_59_94HZ;
                        break;
                    case VIDEO_DECODER_FRAME_RATE_60:
                        pVideoStatus->frame_rate = FR_60HZ;
                        break;
                    case VIDEO_DECODER_FRAME_RATE_25:
                        pVideoStatus->frame_rate = FR_25HZ;
                        break;
                    case VIDEO_DECODER_FRAME_RATE_23_976:
                    case VIDEO_DECODER_FRAME_RATE_24:
                    default:
                        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid video frame rate : %x for invalid scan type",frameRate);
                        pVideoStatus->frame_rate = FR_25HZ;
                        break;
                }
            }
            else
            {
                *scan_mode=PROGRESSIVE;
                switch(frameRate)
                {
                    case VIDEO_DECODER_FRAME_RATE_29_97:
                        pVideoStatus->frame_rate = FR_29_97PHZ;
                        break;
                    case VIDEO_DECODER_FRAME_RATE_30:
                        pVideoStatus->frame_rate = FR_30PHZ;
                        break;
                    case VIDEO_DECODER_FRAME_RATE_50:
                        pVideoStatus->frame_rate = FR_50PHZ;
                        break;
                    case VIDEO_DECODER_FRAME_RATE_59_94:
                        pVideoStatus->frame_rate = FR_59_94PHZ;
                        break;
                    case VIDEO_DECODER_FRAME_RATE_60:
                        pVideoStatus->frame_rate = FR_60PHZ;
                        break;
                    case VIDEO_DECODER_FRAME_RATE_25:
                        pVideoStatus->frame_rate = FR_25PHZ;
                        break;
                    case VIDEO_DECODER_FRAME_RATE_23_976:
                        pVideoStatus->frame_rate = FR_23_976PHZ;
                        break;
                    case VIDEO_DECODER_FRAME_RATE_24:
                        pVideoStatus->frame_rate = FR_24;
                        break;
                    default:
                        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid video frame rate : %x for invalid scan type",frameRate);
                        pVideoStatus->frame_rate = FR_25PHZ;
                        break;
                }
            }
        }
    }

    LEAVE_PROTECTED_VIDEO_DECODER(decoder);

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_EXIT,"Status :%s",((result == OK)?"SUCCESS":"ERROR"));
    return result;
}

/******************************************************************************
 * Function:      SHIMGetVideoFirstFramePresentedStatus
 * Inputs:         cons_dev_no - Identifies the consumer device number.
 * Ouputs:        None
 * Returns:       bool
 *                    TRUE/FALSE
 * Description:  This function will returns First Video frame presented Status.
 ******************************************************************************/
bool SHIMGetVideoFirstFramePresentedStatus(DEVICE_NO   cons_dev_no)
{
    bool bstatus = FALSE;
    DEVICE_NO decoder = 0;

#ifdef SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY
    decoder = gSHIMDecoderContext[cons_dev_no].decoderContext.VideoDecoderNr;
#endif  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY */
    ENTER_PROTECTED_VIDEO_DECODER(decoder);
    bstatus = gVideoDecoder[decoder].bIsFirstFramePresentedForCurrentPlaybck;
    LEAVE_PROTECTED_VIDEO_DECODER(decoder);

    return bstatus;
}
/******************************************************************************
 * Function:      PidTypeToDecoderFormat
 * Inputs:         pidType - Identifies the type of stream.
 *                    tsMode - Identifies the type of transport stream
 *                    pEncodedFormat - Pointer to hold the encoded format
 *                    pStreamFormat - pointer to hold the stream format
 *                    pStreamType - pointer to hold the stream type
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will converts a PID Type to a Decoder encoding format.
 ******************************************************************************/
HDI_STATUS PidTypeToDecoderFormat(UBYTE pidType, int tsMode, uint32_t *pEncodedFormat,
                                uint32_t *pStreamFormat, uint32_t *pStreamType)
{
    /* NPPROBLEM - These selections are continious. May need to re-examine */
    HDI_STATUS result = OK;

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_ENTRY,"pidType = %d, tsMode = %d",pidType,tsMode);

    switch (pidType)
    {
        case ESD_AUDIO:
       {
            *pEncodedFormat = AUDIO_DECODER_ENCODED_MPEG;
            *pStreamType = DEC_AUDIO;
        }
            break;
        case ESD_AUDIO_AC3:
            *pEncodedFormat = AUDIO_DECODER_ENCODED_AC3;
            *pStreamType = DEC_AUDIO;
            break;
        case ESD_AUDIO_DOLBY_PLUS:
            *pEncodedFormat = AUDIO_DECODER_ENCODED_AC3_PLUS;
            *pStreamType = DEC_AUDIO;
            break;
        case ESD_AUDIO_MPEG4_HE_AAC:
        case ESD_AUDIO_MPEG4_HE_AAC_V2:
            *pEncodedFormat = AUDIO_DECODER_ENCODED_AAC_LOAS;
            *pStreamType = DEC_AUDIO;
            break;
        case ESD_AUDIO_MPEG4:
            *pEncodedFormat = AUDIO_DECODER_ENCODED_AAC_LOAS;
            *pStreamType = DEC_AUDIO;
            break;
        case ESD_AUDIO_MPEG2_AAC:
            *pEncodedFormat = AUDIO_DECODER_ENCODED_AAC_ADTS;
            *pStreamType = DEC_AUDIO;
            break;
        case ESD_AUDIO_DOLBY_TRUE_HD:
            *pEncodedFormat = AUDIO_DECODER_ENCODED_DOLBY_TRUE_HD;
            *pStreamType = DEC_AUDIO;
            break;

        case ESD_AUDIO_WMA9:
            *pEncodedFormat = AUDIO_DECODER_ENCODED_WMA9;
            *pStreamType = DEC_AUDIO;
            break;

        case ESD_AUDIO_WMA_PRO:
            *pEncodedFormat = AUDIO_DECODER_ENCODED_WMA_PRO;
            *pStreamType = DEC_AUDIO;
            break;

        case ESD_AUDIO_FLAC:
            *pEncodedFormat = AUDIO_DECODER_ENCODED_FLAC;
            *pStreamType = DEC_AUDIO;
            break;

        case ESD_AUDIO_VORBIS:
            *pEncodedFormat = AUDIO_DECODER_ENCODED_VORBIS;
            *pStreamType = DEC_AUDIO;
            break;

        case ESD_VIDEO_MPEG1:
            *pEncodedFormat = VIDEO_DECODER_ENCODED_FORMAT_MPEG1;
            *pStreamType = DEC_VIDEO;
            break;

        case ESD_VIDEO:
            *pEncodedFormat = VIDEO_DECODER_ENCODED_FORMAT_MPEG2;
            *pStreamType = DEC_VIDEO;
            break;
        case ESD_VIDEO_MPEG4:
            *pEncodedFormat = VIDEO_DECODER_ENCODED_FORMAT_MPEG4_AVC;
            *pStreamType = DEC_VIDEO;
            break;
        case ESD_VIDEO_VC1:
            *pEncodedFormat = VIDEO_DECODER_ENCODED_FORMAT_VC1;
            *pStreamType = DEC_VIDEO;
            break;
        case ESD_VIDEO_MPEG4_P2:
            *pEncodedFormat = VIDEO_DECODER_ENCODED_FORMAT_MPEG4_P2;
            *pStreamType = DEC_VIDEO;
            break;
        case ESD_VIDEO_SO_SPARK:
            *pEncodedFormat = VIDEO_DECODER_ENCODED_FORMAT_SO_SPARK;
            *pStreamType = DEC_VIDEO;
            break;
        case ESD_VIDEO_ON2_VP6:
            *pEncodedFormat = VIDEO_DECODER_ENCODED_FORMAT_ON2_VP6;
            *pStreamType = DEC_VIDEO;
            break;
        case ESD_VIDEO_HEVC:
            *pEncodedFormat = VIDEO_DECODER_ENCODED_FORMAT_MPEGH_HEVC;
            *pStreamType = DEC_VIDEO;
            break;
        case ESD_VIDEO_YUV422:
            *pEncodedFormat = VIDEO_DECODER_ENCODED_FORMAT_YUV422;
            *pStreamType = DEC_VIDEO;
            break;
        case ESD_VIDEO_YUV420:
            *pEncodedFormat = VIDEO_DECODER_ENCODED_FORMAT_YUV420;
            *pStreamType = DEC_VIDEO;
            break;
        default:
            result = PARAMETER_ERROR;
            break;
    }

    switch (tsMode)
    {
        case DEMUX_TS_MODE_MPEG:
#ifdef DEMUX_PES_INJECTION_SUPPORT
        case DEMUX_TS_MODE_MPEG_PES:
#endif /* DEMUX_PES_INJECTION_SUPPORT */
            *pStreamFormat = STREAM_FORMAT_MPEG_PES;
            break;
#ifdef DSS_SUPPORTED
        case DEMUX_TS_MODE_DSS:
            if (pidType == ESD_VIDEO)
            {
                *pStreamFormat = STREAM_FORMAT_DSS_MPEG_ES;
            }
            else
            {
                *pStreamFormat = STREAM_FORMAT_DSS_MPEG_PES;
            }
            break;
#endif
        default:
            result = PARAMETER_ERROR;
            break;
    }

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"EncodedFormat = 0x%x, StreamType = 0x%x, StreamFormat = 0x%x",*pEncodedFormat,*pStreamType,*pStreamType);

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_EXIT,"Status :%s",((result==OK)?"SUCCESS":"ERROR"));
    return result;
}

/******************************************************************************
 * Function:      SHIMGetDecoderXConnection
 * Inputs:         decoder - Identifies the decoder.
 *                    pXConnection - pointer to hold the XConnection
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will return the XConnection which is sharing the decoder.
 ******************************************************************************/
HDI_STATUS SHIMGetDecoderXConnection(DEVICE_NO decoder,XCONNECTION *pXConnection)
{
    HDI_STATUS result = OK;

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_ENTRY,"Decoder  :%d",decoder);
    if (decoder < MAX_NUM_AV_DECODERS)
    {
        ENTER_PROTECTED_VIDEO_DECODER(decoder);

        *pXConnection = gVideoDecoder[decoder].xconnection;

        LEAVE_PROTECTED_VIDEO_DECODER(decoder);
    }
    else
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"PARAMETER_ERROR decoder %d is not valid",(int)decoder);
        result = PARAMETER_ERROR;
    }

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_EXIT,"Status :%s",((result==OK)?"SUCCESS":"ERROR"));
    return result;
}



/******************************************************************************
* Function:      SHIMPostDecodingErrorToCore()
* Inputs:         decoder           :   Decoder instance
* Ouputs:         None
* Returns:         OK/NOT_OK
* Description:     This function posts the Audio/Video decoding errors to Core
******************************************************************************/
static HDI_STATUS SHIMPostDecodingErrorToCore(int decoder)
{

    HDI_PL_VIDEO_STATUS_CHANGED_XT videoStatusPl = {0};
    HDI_PL_AUDIO_STATUS_CHANGED_XT audioStatusPl = {0};
    UBYTE osStatus;
    HDI_STATUS status=OK;

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_ENTRY,"Decoder %d",decoder);

    /*we hae events on audio decoder fd*/
    OSSemPend(gVideoDecoder[decoder].sem,0,& osStatus);

    if(osStatus==OS_NO_ERR)
    {
        if(gVideoDecoder[decoder].state == SHIM_DECODER_RUNNING)
        {

            /* poll timedout and  returned zero i.e no frame decoded event from the decoder in 500 ms duration
               then if the decoder is running post to core*/


            gVideoDecoder[decoder].state = SHIM_DECODER_ERROR;
            gVideoDecoder[decoder].bPostFirstFramePresentedEvent=TRUE;
            videoStatusPl.xconnection = gVideoDecoder[decoder].xconnection;
            videoStatusPl.change_mask |= VIDEO_DECODING_STATE_CHANGED;
            videoStatusPl.video_state.state = VIDEO_ERROR;
#ifdef SHIM_VIDEO_NO_FRAME_PRESENT_EVENT_HANDLING
            gVideoDecoder[decoder].mw_videostatus  = VIDEO_ERROR;
#endif/*SHIM_VIDEO_NO_FRAME_PRESENT_EVENT_HANDLING*/
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"Posting HDI_EV_VIDEO_STATUS_CHANGED_XT to Core");
            osStatus = OSQPostToCore(HDI_EV_VIDEO_STATUS_CHANGED_XT,&videoStatusPl, sizeof(videoStatusPl));
            if(osStatus != OS_NO_ERR)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"OSQPostToCore returned %d", osStatus);
                status=NOT_OK;
            }

            audioStatusPl.xconnection = gVideoDecoder[decoder].xconnection;
            audioStatusPl.audio_state.state= AUDIO_ERROR;
            audioStatusPl.change_mask = (AUDIO_STATE_CHANGED | AUDIO_CODING_CHANGED | AUDIO_DECODING_CHANGED);
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"Posting HDI_EV_AUDIO_STATUS_CHANGED_XT to Core");
            osStatus = OSQPostToCore(HDI_EV_AUDIO_STATUS_CHANGED_XT,&audioStatusPl, sizeof(audioStatusPl));
            if(osStatus != OS_NO_ERR)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"OSQPostToCore returned %d", osStatus);
                status=NOT_OK;
            }
        }
        else
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"Video state is not VIDEO_RUNNING, state:%d", gVideoDecoder[decoder].state);
        }

        OSSemPost(gVideoDecoder[decoder].sem);
    }
    else
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"OSSemPend failed returned = %d",osStatus);
        status=NOT_OK;
    }

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_EXIT,"Status : %s",(status==OK)?"SUCCESS":"FAILED");
    return status;
}

#ifdef SHIM_CONFIG_VALID_CLOCK_PRIMED_TIMEOUT
void SHIM_PostToDecoderQueue(DEVICE_NO decoder, unsigned long int timeout)
{
    OSMsg *msg;
    UBYTE err;
    HDI_STATUS status;
    SHIM_ClockSyncEvent_t clock_sync_event;

    clock_sync_event.decoder_no = decoder;
    clock_sync_event.timeout      = timeout;

    CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," timeout :%d", clock_sync_event.timeout);

    msg = OSGetMsgBuffer(sizeof(SHIM_ClockSyncEvent_t), &err);
    if (err == OS_NO_ERR)
    {
        memcpy(msg->msg_pl, &clock_sync_event, sizeof(clock_sync_event));

        status = OSQPost(SHIM_DECODER_QUEUE, msg, OSGetTaskID(), DECODER_PRIORITY, CLOCK_SYNC_EVENT);
        if(status != OS_NO_ERR)
        {
            CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to post to the SHIM_DECODER_QUEUE , error : 0x%x",status);
            OSFreeMsgBuffer(msg);
        }
        else
        {
            CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Posted the event decoder : %d timeout :%d",decoder,timeout);
        }

    }
    else
    {
        CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSGetMsgBuffer failed  returned = %d ",err);
    }
return ;
}
#endif /* SHIM_CONFIG_VALID_CLOCK_PRIMED_TIMEOUT*/
/******************************************************************************
 * Function:      SHIMHandleVideoDecoderEvents
 * Inputs:         events - events posted by the device.
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will parse the events returned by the video decoder and informs the CORE.
 ******************************************************************************/
HDI_STATUS SHIMHandleVideoDecoderEvents(DEVICE_NO decoder,int events)
{
    int retval;
    OS_STATUS osStatus;
    uint32_t cdiTimeCode;
    ULONG hdiTimeCode;
    ULONG FrameNumber, Hours, Minutes, Seconds, DropFlag, timeCodeAvailable;
    VIDEO_SCAN_MODE scan_mode;
    HDI_PL_VIDEO_STATUS_CHANGED_XT videoStatusPl = {0};
    HDI_STATUS status = OK;
    DEVICE_NO           x_demux_dev_no;
    PRODUCER_DEV_TYPE   x_prod_type;
    DEVICE_NO           x_prod_dev_no;
    CONSUMER_DEV_TYPE   x_cons_type;
    DEVICE_NO           x_cons_dev_no;
    int video_decoder_events =0;
    VIDEO_HDR_PARAMS    hdr_params = {0};

    /* BEGIN_IRIS_LIVE_VIDEO_EVENTS */
    /* PURPOSE: To post video params changed event on every tune */
#if defined (FEATURE_DAI_SDK)|| defined(IRIS_LIVE)
    HDI_PL_VIDEO_PARAMS_UPDATES_XT   videoParams = { 0 };
#endif /* FEATURE_DAI_SDK || IRIS_LIVE */
    /* END_IRIS_LIVE_VIDEO_EVENTS */

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_ENTRY,"Events posted by VIDEO DECODER[%d] are 0x%x",decoder, events);

       /* Reset the change_mask variable to zero */
    videoStatusPl.change_mask = 0;

    if( OK !=  COREResolveXconnectionXt(gVideoDecoder[decoder].xconnection,
            &x_demux_dev_no, &x_prod_type, &x_prod_dev_no, &x_cons_type, &x_cons_dev_no) )
      {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"COREResolveXconnectionXt failed 0x%x ",gVideoDecoder[decoder].xconnection);
            return NOT_OK;
      }

       /* If we get a FRAME_PRESENTED EVENT, it implies that video is successfully decoded */

    /* BEGIN_IRIS_LIVE_VIDEO_EVENTS */
    /* PURPOSE: To ignore invalid new frame event to enable video  */
#if defined(SHIM_ENABLE_DAI_SDK_SWTSP) || defined(SHIM_ENABLE_DAI_SDK_SWESP) || defined (IRIS_LIVE)
    /*
     * On decoder operating in memory input source mode, sometime receving invalid frame
     * present event before video paramters changed event in such case enabling video plane
     * will give last watch frame of previous service, so avoding any frame present event before
     * video parameter changed
     */

    /* on SWTSP also we have observed random last watch frame, so for safty purpose we enabled same
     * change, video frame present event which comes before video parameter changed has to ignored
     */

    if(SHIMIsNewFramePresentedEvent(decoder, events) == TRUE)
#else
    if(events & VIDEO_DECODER_EVENT_FRAME_PRESENTED)
#endif /* defined(SHIM_ENABLE_DAI_SDK_SWTSP) || defined(SHIM_ENABLE_DAI_SDK_SWESP) || defined (IRIS_LIVE)*/
    /* END_IRIS_LIVE_VIDEO_EVENTS */
    {
        /* If we are interested in measuring the channel change time, then we have to enable CHAN_CHANGE_ANALYSIS in the */
        /* makefile and also have to set HDI_CHANNEL_CHANGE_DBG macro to 1 in userio.cfg file */
        /* On enabling HDI_CHANNEL_CHANGE_DBG, we will print the timestamp of all the keys the user has pressed (IR and FP) */
        /* By defining CHAN_CHANGE_ANALYSIS macro, we will print the timestamp of the first frame presented event */
        /* The difference between the First Frame Presented event and the last key press will give the channel change time */
        if (bMonitorChannelChangeTime)
        {
            if(IsDebugEnabled())
            {
                printf("CCA  SHIM FIRST Frame Presented Event Received , Time (in ticks) : ^%lu!\n",OSTimeGet());
            }

#ifdef ENABLE_PERFORMANCE_ANALYSIS
            PA_FirstVideoFrameDecoded((ULONG)gVideoDecoder[decoder].xconnection);
#endif
            CoreDebug("CHAN_CHANGE_ANALYSIS DecoderTask_Frame_Presented %lu ", OSTimeGet());
#ifdef BOOTUP_PROFILING_ENABLED
             Debug_UpdateBootupTime("Frame_Presented","SHIM");
             BOOTUP_DBG((UCOS_FILE_LINE, "SHIMHandleVideoDecoderEvents","FIRST Frame Presented Event Received for XCONN:%ld\n",gVideoDecoder[decoder].xconnection));
#endif

#ifdef CHANNEL_CHANGE_ANALYSIS_LEVEL1
            printf("SHIM > CCA:Time (in ticks) %lu > FIRST Frame Presented Event Received\n", OSTimeGet());
#endif
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"CHAN_CHANGE_ANALYSIS VIDEO_DECODER_EVENT_FRAME_PRESENTED event received. ticks %d",OSTimeGet());
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_MILESTONE,"@@PMON@@,mark,hw,first-frame,%u",gVideoDecoder[decoder].xconnection);
            bMonitorChannelChangeTime = FALSE;
        }

        ENTER_PROTECTED_VIDEO_DECODER(decoder); /* SGM: Revisit this part of code for semaphore */
        /* We normally receive the frame presented event from the driver for every frame which is decoded. But we have to
        inform the core that video state has changed (VIDEO_RUNNING) only once. For this sake we check if bPostFirstFramePresentedEvent
        is true or not. In HDIStartVideoXt, bPostFirstFramePresentedEvent is set to TRUE. After receiving the FRAME PRESENTED event we see
        the state of this variable and if its TRUE, we inform the core and reset the variable to FALSE */
        if (gVideoDecoder[decoder].state == SHIM_DECODER_RUNNING||gVideoDecoder[decoder].state == SHIM_DECODER_ERROR)
        {
            if (gVideoDecoder[decoder].bPostFirstFramePresentedEvent == TRUE)
            {
                videoStatusPl.change_mask |= VIDEO_DECODING_STATE_CHANGED;
                videoStatusPl.video_state.state = VIDEO_RUNNING;
#ifdef SHIM_VIDEO_NO_FRAME_PRESENT_EVENT_HANDLING
                gVideoDecoder[decoder].mw_videostatus = VIDEO_RUNNING;
                gVideoDecoder[decoder].bPostNoFramePresentedEvent = TRUE;
#endif/*SHIM_VIDEO_NO_FRAME_PRESENT_EVENT_HANDLING*/
                gVideoDecoder[decoder].bPostFirstFramePresentedEvent = FALSE;
                gVideoDecoder[decoder].state =SHIM_DECODER_RUNNING;
                gVideoDecoder[decoder].bIsFirstFramePresentedForCurrentPlaybck = TRUE;

#if defined(BISS_SCRAMBLING_SUPPORT)
                if ((gVideoDecoder[decoder].video_user_data != 0) &&
                ((gVideoDecoder[decoder].subscribed_events & VIDEO_DECODER_EVENT_USER_DATA_AVAILABLE) == 0))
                {
                    video_decoder_events = gVideoDecoder[decoder].subscribed_events | VIDEO_DECODER_EVENT_USER_DATA_AVAILABLE;
                    if (SHIMSubscribeVideoDecoderEvents(decoder,video_decoder_events) != OK)
                    {
                        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Unable to subscribe user data events");
                    }
                }
#endif

                /* BEGIN_IRIS_LIVE_VIDEO_EVENTS */
                /* PURPOSE: To post video params changed event on every tune */
#if defined (FEATURE_DAI_SDK ) || defined (IRIS_LIVE)
                /* Driver won't notify video parameter change event without codec configure
                 * and if video paramters same as previous job. But DAI expect live video information
                 * on each channel. So notifying new event to CORE before new frame event with last
                 * catched video informations
                 */
                if(gVideoDecoder[decoder].bPostFirstVideoParamsChangedEvent == TRUE)
                {
                    gVideoDecoder[decoder].bPostFirstVideoParamsChangedEvent = FALSE;
                    videoParams.xconnection = gVideoDecoder[decoder].xconnection;
                    videoParams.video_state = gVideoDecoder[decoder].videoStatus;
                    osStatus = OSQPostToCore(HDI_EV_VIDEO_PARAMS_UPDATES_XT,&videoParams, sizeof(videoParams));
                    if(osStatus != OS_NO_ERR)
                    {
                        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"OSQPostToCore returned error %d", osStatus);
                        status = NOT_OK;
                    }
                }
#endif /* FEATURE_DAI_SDK || IRIS_LIVE */
                /* END_IRIS_LIVE_VIDEO_EVENTS */

            }


            if (gVideoDecoder[decoder].bIsVideoBlanked)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"Enabling the Video plane & unsubscribe for FIRST FRAME EVENT");
                 /* Since we are enabling the video viewports, change the state of bIsVideoBlanked to FALSE. */

          if((gVideoDecoder[decoder].bIsVideoPlaneEnabledByCore!=FALSE)
                      && (x_cons_type != CDT_DECODER_TO_DRM_TO_NETWORK)
                      && (x_cons_type != CDT_DECODER_TO_DRM_TO_FILE))
          {
                retval=SHIMEnableVideoPlane(decoder, true);
                if (retval != OK)
                {
                    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"HDIEnableVideoXt returned failure %d",retval);
                    status = NOT_OK;
                }

          }
                    gVideoDecoder[decoder].bIsVideoBlanked = FALSE;   /* SGM: Revisit this part of code for semaphore */

            }

            if (gVideoDecoder[decoder].bFrameTickEnabled == TRUE && (x_cons_type == CDT_DECODER))
            {
                if((retval=VIDEODECODER_IOCTL(gVideoDecoder[decoder].fd,VIDEO_DECODER_GET_TIMECODE,&cdiTimeCode))==-1)
                {
                    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"IOCTL VIDEO_DECODER_GET_TIMECODE returned error. errno=%d",errno );
                    status=NOT_OK;
                }
                else
                {
                    hdiTimeCode = FrameNumber = Hours = Minutes = Seconds = DropFlag = timeCodeAvailable = 0;

                    /*
                         CDI interface:
                                FrameNumber: (0-7) => (timeCode & 0xFF)
                                Seconds: (8-13) => ((timeCode >> 8) & 0x3F)
                                Minutes: (14-19) => ((timeCode >> 14) & 0x3F)
                                Hours: (20-24) => ((timeCode >> 20) & 0x1F)
                                Drop Frame Flag: (25) => ((timeCode >> 25) & 0x1)
                                Time Code Available (31) => ((timeCode >> 31) & 0x1)
                    */
                    FrameNumber = (cdiTimeCode & 0xFF);
                    Hours = ((cdiTimeCode >> 20) & 0x1F);
                    Minutes = ((cdiTimeCode >> 14) & 0x3F);
                    Seconds = ((cdiTimeCode >> 8) & 0x3F);
                    DropFlag = ((cdiTimeCode >> 25) & 0x1);
                    timeCodeAvailable = ((cdiTimeCode >> 31) & 0x1);

                    /* HDI interface:
                            FrameNumber: (0-5) => timeCode & 0x3F
                            Seconds: (6-11) => (timeCode >> 6) & 0x3F
                            0 or 1: (12) => (timeCode >> 12) & 0x1
                            Minutes: (13-18) => (timeCode >> 13) & 0x3F
                            Hours: (19-23) => (timeCode >> 19) & 0x1F
                            Drop Frame Flag: (24) => (timeCode >> 24) & 0x1
                    */

                    hdiTimeCode =  (DropFlag << 24) |
                                          (Hours << 19) |
                                          (Minutes << 13)  |
                                          (timeCodeAvailable << 12)  |
                                          (Seconds << 6)  |
                                          (FrameNumber & 0x3F);

                    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,
                        "cdiTimeCode: FrameNumber[%#x] HH[%02d]:MM[%02d]:SS[%02d] DropFrameFlag[%d] timeCodeAvailable[%d]",
                                FrameNumber, Hours,Minutes,Seconds,DropFlag, timeCodeAvailable);

                    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"hdiTimeCode is %d",hdiTimeCode);
                    CORESetTimeCode(hdiTimeCode);
                }
            }

            /*in case if we are using CDI_proxy to poll unsubscribe VIDEO_DECODER_EVENT_FRAME_PRESENTED*/

#if !defined(BISS_SCRAMBLING_SUPPORT)
            video_decoder_events= (VIDEO_DECODER_EVENT_UNRECOVERABLE_ERROR |
                                    VIDEO_DECODER_EVENT_PARAMETER_CHANGE);
            if (gVideoDecoder[decoder].bFrameTickEnabled == TRUE)
            {
                video_decoder_events |=VIDEO_DECODER_EVENT_FRAME_PRESENTED;
            }

            if (gVideoDecoder[decoder].video_user_data != 0)
            {
                video_decoder_events |=VIDEO_DECODER_EVENT_USER_DATA_AVAILABLE;
            }

#if (defined SHIM_VIDEO_NO_FRAME_PRESENT_EVENT_HANDLING) || (defined SHIM_CONFIG_BLANK_VIDEO_ON_NO_FRAME_PRESENTED)
            video_decoder_events |= VIDEO_DECODER_EVENT_NO_FRAME_TO_PRESENT;
#endif /*SHIM_VIDEO_NO_FRAME_PRESENT_EVENT_HANDLING*/
            /*subscribe REQUIRED events from video decoder */
            retval=SHIMSubscribeVideoDecoderEvents(decoder, video_decoder_events );
            if(retval!=OK)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"SHIMSubscribeVideoDecoderEvents failed returned = %d",retval);
                status = NOT_OK;
            }
#else
#if (defined SHIM_VIDEO_NO_FRAME_PRESENT_EVENT_HANDLING) || (defined SHIM_CONFIG_BLANK_VIDEO_ON_NO_FRAME_PRESENTED)
        /*In case of BISS Scrambling Support is enabled enable always both frame presented and no frame presented*/
            video_decoder_events= VIDEO_DECODER_EVENT_UNRECOVERABLE_ERROR |
                                        VIDEO_DECODER_EVENT_PARAMETER_CHANGE |
                                        VIDEO_DECODER_EVENT_FRAME_PRESENTED |
                                        VIDEO_DECODER_EVENT_NO_FRAME_TO_PRESENT;
            if (gVideoDecoder[decoder].video_user_data != 0)
            {
                video_decoder_events |=VIDEO_DECODER_EVENT_USER_DATA_AVAILABLE;
            }
            retval=SHIMSubscribeVideoDecoderEvents(decoder,video_decoder_events);
            if(retval!=OK)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"SHIMSubscribeVideoDecoderEvents failed returned = %d",retval);
                status = NOT_OK;
            }
#endif/*SHIM_VIDEO_NO_FRAME_PRESENT_EVENT_HANDLING*/
#endif
        }
        else
        {
           VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"Decoder %u is not running and state :%d",decoder,gVideoDecoder[decoder].state);
        }

        LEAVE_PROTECTED_VIDEO_DECODER(decoder);
    }

#if (defined SHIM_VIDEO_NO_FRAME_PRESENT_EVENT_HANDLING) || (defined SHIM_CONFIG_BLANK_VIDEO_ON_NO_FRAME_PRESENTED)
    /*Whenever the event no frame to present is recieved again subscribe for frame presented*/
    if ( events & VIDEO_DECODER_EVENT_NO_FRAME_TO_PRESENT )
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"VIDEO_DECODER_EVENT_NO_FRAME_TO_PRESENT event received. ticks %d",OSTimeGet());
#ifdef SHIM_VIDEO_NO_FRAME_PRESENT_EVENT_HANDLING
        if (gVideoDecoder[decoder].bPostNoFramePresentedEvent == TRUE)
        {
            videoStatusPl.change_mask |= VIDEO_DECODING_STATE_CHANGED;
            /*Note: SHIM decoder status is still running only*/
            gVideoDecoder[decoder].mw_videostatus = videoStatusPl.video_state.state = VIDEO_STOPPED;
            gVideoDecoder[decoder].bPostNoFramePresentedEvent = FALSE;
            gVideoDecoder[decoder].bPostFirstFramePresentedEvent = TRUE;
        }
#else
        gVideoDecoder[decoder].bPostFirstFramePresentedEvent = TRUE;


           if (gVideoDecoder[decoder].stopMode == FZ_BLACK)
           {
               VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"Disabling the Video plane & subscribe for FIRST FRAME EVENT");

               retval=SHIMEnableVideoPlane(decoder, false);
               if (retval != OK)
               {
                   VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"SHIMEnableVideoPlane returned failure %d for decoder : %u",retval,decoder);
                   status = NOT_OK;
               }
               else
               {
                   gVideoDecoder[decoder].bIsVideoBlanked = TRUE;   /* SGM: Revisit this part of code for semaphore */
               }
           }

#endif

        video_decoder_events= VIDEO_DECODER_EVENT_UNRECOVERABLE_ERROR |
                                        VIDEO_DECODER_EVENT_PARAMETER_CHANGE |
                                    VIDEO_DECODER_EVENT_FRAME_PRESENTED;
        if (gVideoDecoder[decoder].video_user_data != 0)
        {
            video_decoder_events |=VIDEO_DECODER_EVENT_USER_DATA_AVAILABLE;
        }

        SHIMSubscribeVideoDecoderEvents(decoder,video_decoder_events);
    }
#endif/*SHIM_VIDEO_NO_FRAME_PRESENT_EVENT_HANDLING*/
       /* We normally do not receive this event, but we have to inform the CORE if this event is posted by the driver */
    if (events & VIDEO_DECODER_EVENT_UNRECOVERABLE_ERROR)
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"Got an VIDEO_DECODER_EVENT_UNRECOVERABLE_ERROR event");
        /*Driver will move to stop state when this event will occur so flush the buffer and restart the opeartion */
        videoStatusPl.change_mask |= VIDEO_DECODING_STATE_CHANGED;

        ENTER_PROTECTED_VIDEO_DECODER(decoder);

        gVideoDecoder[decoder].state = SHIM_DECODER_ERROR;
        gVideoDecoder[decoder].bPostFirstFramePresentedEvent=TRUE;
        videoStatusPl.video_state.state = VIDEO_ERROR;
#ifdef SHIM_VIDEO_NO_FRAME_PRESENT_EVENT_HANDLING
        gVideoDecoder[decoder].mw_videostatus = VIDEO_ERROR;
#endif/*SHIM_VIDEO_NO_FRAME_PRESENT_EVENT_HANDLING*/

        LEAVE_PROTECTED_VIDEO_DECODER(decoder);
    }

       /* This event is posted by the driver whenever there is any change in the video parameters */
    if (events & VIDEO_DECODER_EVENT_PARAMETER_CHANGE)
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"Got an VIDEO_DECODER_EVENT_PARAMETER_CHANGE event");

        /* BEGIN_IRIS_LIVE_VIDEO_EVENTS */
        /* PURPOSE: To post video params changed event on every tune  */
#if defined(SHIM_ENABLE_DAI_SDK_SWTSP) || defined(SHIM_ENABLE_DAI_SDK_SWESP) || defined(IRIS_LIVE)
        gVideoDecoder[decoder].bIsVideoParameterChanged = TRUE;
#endif /* defined(SHIM_ENABLE_DAI_SDK_SWTSP) || defined(SHIM_ENABLE_DAI_SDK_SWESP) || defined (IRIS_LIVE) */
        /* END_IRIS_LIVE_VIDEO_EVENTS */

          /* Get the current video parameters from the video decoder */
        GetVideoStatus(decoder, &(videoStatusPl.video_state),&scan_mode, &hdr_params);

        /* Driver is sending two parameter change in which 1st one is invalid */
        /* Avoid sending posting the event if resolution is zero*/
        if (!(videoStatusPl.video_state.horz_size == 0 || videoStatusPl.video_state.vert_size == 0))
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"Change In Parameters horz_size = %d Vert_Size=%d",videoStatusPl.video_state.horz_size,videoStatusPl.video_state.vert_size);

            if (videoStatusPl.video_state.horz_size != gVideoDecoder[decoder].videoStatus.horz_size)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"Change In horz_size = %d",videoStatusPl.video_state.horz_size);
                videoStatusPl.change_mask |= VIDEO_HORIZONTAL_SIZE_CHANGED;
                gVideoDecoder[decoder].videoStatus.horz_size=videoStatusPl.video_state.horz_size;
            }

            if (videoStatusPl.video_state.vert_size!= gVideoDecoder[decoder].videoStatus.vert_size)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"Change In vert_size = %d",videoStatusPl.video_state.vert_size);
                videoStatusPl.change_mask |= VIDEO_VERTICAL_SIZE_CHANGED;
                gVideoDecoder[decoder].videoStatus.vert_size=videoStatusPl.video_state.vert_size;
            }

            if (videoStatusPl.video_state.pel_aspect_ratio!= gVideoDecoder[decoder].videoStatus.pel_aspect_ratio)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"Change In aspect Ratio = %d",videoStatusPl.video_state.pel_aspect_ratio);
                videoStatusPl.change_mask |= VIDEO_ASPECT_RATIO_CHANGED;
                gVideoDecoder[decoder].videoStatus.pel_aspect_ratio=videoStatusPl.video_state.pel_aspect_ratio;

#ifndef ASPECT_RATIO_REFACTORING
                SHIMHandleSDAspectRatio(decoder);

#if defined(SHIM_CONFIG_WSS_SUPPORT)
                SHIMUpdateWssData(videoStatusPl.video_state.pel_aspect_ratio);
#endif /* SHIM_CONFIG_WSS_SUPPORT */

#endif /* ASPECT_RATIO_REFACTORING */
            }

            if (videoStatusPl.video_state.frame_rate != gVideoDecoder[decoder].videoStatus.frame_rate)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"Change In Frame rate = %d",videoStatusPl.video_state.frame_rate);
                videoStatusPl.change_mask |= VIDEO_FRAME_RATE_CHANGED;
                gVideoDecoder[decoder].videoStatus.frame_rate=videoStatusPl.video_state.frame_rate;
            }

            if ((hdr_params.SEI_prefTransferChar != gVideoDecoder[decoder].hdr_params.SEI_prefTransferChar) ||
            (hdr_params.VUI_transferChar != gVideoDecoder[decoder].hdr_params.VUI_transferChar))
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"Change In Transfer Characteristics SEI_prefTransferChar = %d VUI_transferChar = %d",hdr_params.SEI_prefTransferChar, hdr_params.VUI_transferChar);
                videoStatusPl.change_mask |= VIDEO_HDR_PARAMS_CHANGED;
                gVideoDecoder[decoder].hdr_params.SEI_prefTransferChar = hdr_params.SEI_prefTransferChar;
                gVideoDecoder[decoder].hdr_params.VUI_transferChar = hdr_params.VUI_transferChar;
            }

            videoStatusPl.video_state.line_std_allowed = gVideoDecoder[decoder].videoStatus.line_std_allowed;

            ENTER_PROTECTED_VIDEO_DECODER(decoder);
            SHIMGetVideoDecoderState(decoder,&videoStatusPl.video_state.state);
            LEAVE_PROTECTED_VIDEO_DECODER(decoder);

            /* BEGIN_IRIS_LIVE_VIDEO_EVENTS */
            /* PURPOSE: To post video params changed event on every tune */
#if defined (FEATURE_DAI_SDK) || defined(IRIS_LIVE)
            videoParams.xconnection = gVideoDecoder[decoder].xconnection;
            videoParams.video_state = videoStatusPl.video_state;

            gVideoDecoder[decoder].bPostFirstVideoParamsChangedEvent = FALSE;
            osStatus = OSQPostToCore(HDI_EV_VIDEO_PARAMS_UPDATES_XT,&videoParams, sizeof(videoParams));
            if(osStatus != OS_NO_ERR)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"OSQPostToCore returned error %d", osStatus);
                status = NOT_OK;
            }
#endif /* FEATURE_DAI_SDK || IRIS_LIVE */
            /* END_IRIS_LIVE_VIDEO_EVENTS */

        }
    }

    /* If there is something changed, post an event to the CORE */
    if (videoStatusPl.change_mask != 0)
    {
        /* change_mask would be updated based on the events from the decoder */
        videoStatusPl.xconnection = gVideoDecoder[decoder].xconnection;
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"Posting HDI_EV_VIDEO_STATUS_CHANGED_XT to Core");
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"xConnection = %d Change_mask = 0x%x, videoState = %d",videoStatusPl.xconnection,videoStatusPl.change_mask,videoStatusPl.video_state.state);

              /* Posting the event to the CORE */
        osStatus = OSQPostToCore(HDI_EV_VIDEO_STATUS_CHANGED_XT,&videoStatusPl, sizeof(videoStatusPl));
        if(osStatus != OS_NO_ERR)
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"OSQPostToCore returned error %d", osStatus);
            status = NOT_OK;
        }
    }
    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_EXIT,"Status : %s",(status == OK)?"SUCCESS":"FAILURE");
    return OK;
}

static bool SHIM_IsUserDataStartCodeAvailable(VideoUserDataEx *user_data, SHIM_USER_DATA_START_CODE_TYPE *userdata_start_code)
{
    bool user_data_available = FALSE;
    if (SHIM_INVALID_START_CODE == *userdata_start_code)
    {
        *userdata_start_code = SHIM_IsAnyUserStartCodeAvailable (user_data);

        if (*userdata_start_code != SHIM_INVALID_START_CODE)
        {
            user_data_available = TRUE;
        }
    }
    else if (SHIM_MPEG2_USER_DATA_START_CODE == *userdata_start_code)
    {
        user_data_available = SHIM_IsMpeg2UserStartCodeAvailable (user_data);
    }
    else if (SHIM_NAL_START_CODE == *userdata_start_code)
    {
        user_data_available = SHIM_IsNALUserStartCodeAvailable (user_data);
    }

    if (user_data_available == FALSE)
    {
        *userdata_start_code = SHIM_INVALID_START_CODE;
    }


    return user_data_available;
}

static SHIM_USER_DATA_START_CODE_TYPE SHIM_IsAnyUserStartCodeAvailable(VideoUserDataEx *user_data)
{
    while (user_data->dataLength > 3)
    {
        /* Check if ATSC user data is available */
        if ((user_data->data[3]== 0xB2 )&& (user_data->data[2] == 0x01 ) &&
            (user_data->data[1] ==0x00) &&  (user_data->data[0]== 0x00)) /* User data start code - 0x000001B2*/
        {
            VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_DEBUG_LOW,"Mpeg 2 user data available");
            return SHIM_MPEG2_USER_DATA_START_CODE;
        }
        /* Check if NAL Header is present */
        else if  ( (user_data->data[2] == 0x01) &&
            (user_data->data[1] == 0x00) && (user_data->data[0]  == 0x00) )
        {
            VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_DEBUG_LOW,"NAL header seen");
            return SHIM_NAL_START_CODE;
        }
        else
        {
            user_data->data++;
            user_data->dataLength--;
        }
    }

    return SHIM_INVALID_START_CODE;
}


static bool SHIM_IsNALUserStartCodeAvailable(VideoUserDataEx *user_data)
{
    while (user_data->dataLength > 4)
    {
        if  ( (user_data->data[2] == 0x01) &&
            (user_data->data[1] == 0x00) && (user_data->data[0]  == 0x00) )
        {
            VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_DEBUG_LOW,"NAL header seen");
            return TRUE;
        }
        else
        {
            user_data->data++;
            user_data->dataLength--;
        }
    }

    return FALSE;
}

static bool SHIM_IsMpeg2UserStartCodeAvailable (VideoUserDataEx *user_data)
{
    while (user_data->dataLength > 4)
    {
        if ((user_data->data[3]== 0xB2 )&& (user_data->data[2] == 0x01 ) &&
            (user_data->data[1] ==0x00) &&  (user_data->data[0]== 0x00)) /* User data start code - 0x000001B2*/
        {
            VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_DEBUG_LOW,"Mpeg 2 user data available");
            return TRUE;
        }
        else
        {
            user_data->data++;
            user_data->dataLength--;
        }
    }
    return FALSE;
}



void SHIM_HandleUserDataEvents(DEVICE_NO decoder)
{
    VideoUserDataEx user_data;
    VIDEO_USER_DATA available_user_data;
    VideoUserDataEx user_data_start;
    int rval = -1;
    HDI_STATUS status = OK;
    SHIM_CLOSED_CAPTION_TYPES  cc_types;
    SHIM_USER_DATA_START_CODE_TYPE userdata_start_code = SHIM_INVALID_START_CODE;

    bool notify_core = false;

    /* This part of code is currently not used */
    VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_DEBUG_LOW,"Got an VIDEO_DECODER_EVENT_USER_DATA_AVAILABLE event");

    if (gVideoDecoder[decoder].video_user_data)
    {
        memset(g_user_data_buffer,0,SHIM_MAX_PICTURE_USER_DATA_LEN);
        user_data.dataLength = sizeof (g_user_data_buffer);
        user_data.data = g_user_data_buffer;
        /* Ioctl is available since CAPS_V2, So checking shall not be done */
        rval = CLOSED_CAPTION_IOCTL(gVideoDecoder[decoder].fd, VIDEO_DECODER_GET_USER_DATA_EX, &user_data);
        if(rval != OK)
        {
            VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_ERROR,"ioctl VIDEO_DECODER_GET_USER_DATA_EX returned error. errno = %d", errno);
            status = NOT_OK;
            return;
        }

        user_data_start = user_data;

        while (SHIM_IsUserDataStartCodeAvailable(&user_data,&userdata_start_code))
        {
            available_user_data = SHIM_ParseUserData(&user_data,userdata_start_code,
                                    gVideoDecoder[decoder].video_user_data,
                                    &cc_types);

            /* Is Closed caption available */
            if (available_user_data == VIDEO_USER_DATA_3)
            {
                notify_core = true;

#ifdef SHIM_CC_INSERTION_ON_VBI
                if ((SHIM_IsCCInsertionOnVBIEnabled() == TRUE) &&
                    (cc_types == SHIM_CC_608_708))
                {

                    /* 1. Request CC data Buffer
                     2. Parse CC data
                     3. If CC unavailable , free it up, else add it to queue */

                    shim_cc_data *cc_buffer = NULL;
                    cc_buffer = shim_get_buffer(shim_get_cc_buffer_handle());

                    if (cc_buffer == NULL)
                    {
                        VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_ERROR,"No more memory available for CC");
                    }
                    else
                    {
                        cc_buffer->pts.high = user_data.pts.high;
                        cc_buffer->pts.low = user_data.pts.low;
                        if (SHIM_ParseCCData(&user_data,cc_buffer) == 0)
                        {
                            /* CC Unavailable */
                            VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_ERROR,"Its not 608 Data");
                            shim_free_buffer(shim_get_cc_buffer_handle(),cc_buffer);
                        }
                        else
                        {
                            shim_add_data_to_queue(shim_get_cc_queue(),cc_buffer);
                            /* CC is available */
                        } /* if (SHIM_ParseCCData(&user_data,cc_buffer) == 0) */
                    } /* if (cc_buffer == NULL) */
                } /* if ((SHIM_IsCCInsertionOnVBIEnabled() == TRUE) .... */
                else
                {
                    VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_DEBUG_LOW,"CC Insertion on VBI is not enabled by CORE or Mismatch in CC type, cc_types : %d",cc_types);
                }
#endif /* #ifdef SHIM_CC_INSERTION_ON_VBI  */

            } /* if (available_user_data == VIDEO_USER_DATA_3) */
            else
            {
                VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_DEBUG_HIGH,"Available user data is not CC data , :%#x",available_user_data);
            }
        } /* while (SHIM_IsUserDataStartCodeAvailable(&user_data)) */

        /* Send the CC data to CORE if core has enabled CC data */
        if ((notify_core == true) && (gVideoDecoder[decoder].cc_data_consumer & SHIM_CC_DATA_CONSUMER_CORE))
        {
            SHIM_NotifyCCDataToCore(decoder, &user_data_start);
        }
    }
    else
    {
        VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_DEBUG_LOW,"Discarded userdata as its not enabled");
    }
}

static bool shim_user_data_registered_itu_t_t35(VideoUserDataEx *user_data,uint32_t sei_payload_size)
{
    uint8_t itu_t_t35_country_code = 0;
    uint8_t itu_t_t35_country_code_extension = 0;
    uint8_t idx = 0;
    uint16_t itu_t_t35_manufacturer_code = 0;

    itu_t_t35_country_code = user_data->data[idx];
    idx++;

    if (itu_t_t35_country_code == 0xFF)
    {
        itu_t_t35_country_code_extension = user_data->data[idx];
        idx++;
    }

    /* Parse itu-t-t35 Payload byte */
    itu_t_t35_manufacturer_code = (user_data->data[idx] << 8)| (user_data->data[idx +1]);

    idx+=2;

    user_data->data+= idx;
    user_data->dataLength -=idx;

    return (user_data->dataLength && TRUE);  /* return true if data length is non zero */
}

static int SHIM_ParseUserData(VideoUserDataEx *user_data,SHIM_USER_DATA_START_CODE_TYPE userdata_start_code,
                                    uint32_t required_userdata,SHIM_CLOSED_CAPTION_TYPES *cc_types)
{
    int rval = -1;
    UBYTE nal_unit_type = 0x00;
    uint32_t sei_payload_type = 0;
    uint32_t sei_payload_size = 0;

    VideoUserDataEx sei_payload = *user_data;

    do
    {

        if (userdata_start_code ==  SHIM_NAL_START_CODE)
        {
            user_data->data+= 3;
            user_data->dataLength -=3;  /* Skip the NAL header code already parsed */

            nal_unit_type = user_data->data[0] & 0x1F;
            user_data->data++;
            user_data->dataLength --;

            while (*user_data->data == 0xFF )
            {
                sei_payload_type += 255; /* sei_payload_type shall be 0x04 for user_data_registered_itu_t_t35 */
                user_data->data++;
                user_data->dataLength --;
            }
            sei_payload_type += *user_data->data;
            user_data->data++;
            user_data->dataLength --;

            while (*user_data->data == 0xFF )
            {
                sei_payload_size += 255;
                user_data->data++;
                user_data->dataLength --;
            }
            sei_payload_size += *user_data->data;
            user_data->data++;
            user_data->dataLength --;

            if ((required_userdata & SHIM_PARSE_CC_DATA) &&
                (sei_payload_type == SHIM_USER_DATA_REGISTERED_ITU_T_T35))
            {
                if (shim_user_data_registered_itu_t_t35 (user_data,sei_payload_size) == FALSE)
                {
                    break; /* rval is initialised to -1, so return user data unavailable */
                }
            }
        }
        else if (userdata_start_code == SHIM_MPEG2_USER_DATA_START_CODE)
        {
            user_data->data+= 4;
            user_data->dataLength -= 4;  /* Skip the user start code already parsed */
        }

        if (required_userdata & SHIM_PARSE_CC_DATA)
        {
            if ((user_data->data[3]== 0x34 )&& (user_data->data[2] == 0x39 ) &&
            (user_data->data[1] == 0x41) &&  (user_data->data[0]== 0x47))  /* ATSC_user_data() - 0x47413934*/
            {
                user_data->data+=4;
                user_data->dataLength -= 4;

                if (SHIM_GET_BYTE(user_data->data) == 0x03) /* MPEG_cc_data() */
                {
                    user_data->data++;
                    user_data->dataLength--;
                    rval = VIDEO_USER_DATA_3;
                    *cc_types = SHIM_CC_608_708;
                    VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_DEBUG_LOW,"CC Data Available");
                }
                else
                {
                    VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_DEBUG_LOW," Mismatch in MPEG_cc_data: %#x ",SHIM_GET_BYTE(user_data->data));
                }
            }
            /* SCTE20 */
            else if (SHIM_GET_BYTE(user_data->data) == 0x03) /* MPEG_cc_data() */
            {
                user_data->data++;
                user_data->dataLength--;

                rval = VIDEO_USER_DATA_3;
                *cc_types = SHIM_CC_SCTE20;

                VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_DEBUG_LOW,"SCTE20 Data Available");
            }
            else if (sei_payload_type == SHIM_USER_DATA_REGISTERED_ITU_T_T35)
            {
                VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_DEBUG_LOW," Mismatch in ATSC_user_data, for NAL: %#x ",SHIM_GET_UINT32(user_data->data));
                /* In case of absence of CC data, for NAL type we shall  jump by sei_payload_size + 1 trailing rbsp byte */
                user_data->data = sei_payload.data + sei_payload_size - 1;
                user_data->dataLength = sei_payload.dataLength - sei_payload_size - 1;
            }
            else
            {
                VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_DEBUG_LOW," Mismatch in ATSC_user_data: %#x ",SHIM_GET_UINT32(user_data->data));
            }
        }
        else
        {
            VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_DEBUG_LOW," Mismatch in required_userdata : %#x ",required_userdata);
        }
    }while(0);

    if (rval == -1)
    {
        VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_DEBUG_MED,"CC is not available in User Data");
    }
    return rval;
} /* int SHIM_ParseUserData(VideoUserDataEx *user_data,SHIM_CLOSED_CAPTION_TYPES *cc_types) */

/*
cc_data() {
reserved 1 ’1’
process_cc_data_flag 1 bslbf
additional_data_flag 1 bslbf
cc_count 5 uimsbf
reserved 8 ‘1111 1111’
for ( i=0 ; i < cc_count ; i++ ) {
marker_bits 5 ‘1111 1’
cc_valid 1 bslbf
cc_type 2 bslbf
cc_data_1 8 bslbf
cc_data_2 8 bslbf
}
marker_bits 8 ‘1111 1111’
if (additional_data_flag) {
while (nextbits() != ‘0000 0000 0000 0000 0000 0001’ ) {
additional_cc_data
}
}
}

*/
#ifdef SHIM_CC_INSERTION_ON_VBI
static int SHIM_ParseCCData(VideoUserDataEx *user_data,shim_cc_data *cc_data)
{
    int32_t i;
    uint8_t cc_byte;

#ifdef SHIM_DUMP_CC_DATA_FILE
    static FILE *f_dump1 = NULL, *f_dump2 = NULL;
    char buff[200];
    if (f_dump1 == NULL)
    {
        f_dump1 = fopen ("cc_dump1.txt","wb");
        f_dump2 = fopen ("cc_dump2.txt","wb");
    }
#endif

    VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_INTERNAL_ENTRY," ");
    do
    {
        cc_byte = SHIM_GET_BYTE(user_data->data);
        user_data->data++;
        user_data->dataLength --;

        if ((cc_byte & SHIM_PROCESS_CC_DATA_FLAG) == 0)
        {
            cc_data->cc_count = 0; /* Corrupted data or Stuffing data */
            VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_DEBUG_LOW,"cc_byte : %#2x, incorrect or stuffing CC bytes. So discarding it ",cc_byte);
            break;
        }

        cc_data->cc_count = cc_byte & 0x1F; /* LSB 5 bits */

        cc_byte = SHIM_GET_BYTE(user_data->data);
        user_data->data++;
        user_data->dataLength --;
        if (cc_byte != 0xFF)
        {
            cc_data->cc_count = 0; /* Invalid reserved bytes */
            VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_DEBUG_LOW,"cc_byte : %#2x, incorrect reserved bytes. So discarding it ",cc_byte);
            break;
        }
        for ( i = 0 ; i < cc_data->cc_count ;  )
        {
            cc_byte = SHIM_GET_BYTE(user_data->data);
            user_data->data++;
            user_data->dataLength --;

            if (((cc_byte >> 3) == 0x1F) && (cc_byte & 0x04) && ((cc_byte & 0x02) == 0)) /* marker_bits - 5, Valid bit, cc_type is 608 */
            {
                cc_data->cc_type[i] = cc_byte&0x03; /* cc_type */
                cc_data->cc_data1[i] = SHIM_GET_BYTE(user_data->data);
                user_data->data++;
                cc_data->cc_data2[i] = SHIM_GET_BYTE(user_data->data);
                user_data->data++;
                user_data->dataLength -=2;
                i++;
            }
            else
            {
                /* VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_DEBUG_LOW,"CC Valid bits : %#x",cc_byte); */
                cc_data->cc_count--;
                user_data->data+= 2;
                user_data->dataLength -=2;
            }
        }
    }while (0);

#ifdef SHIM_DUMP_CC_DATA_FILE
    for (i=0;i<cc_data->cc_count;i++)
    {
        if (cc_data->cc_type[i] == 0x00)
        {
            sprintf(buff,"%02x %02x\n",cc_data->cc_data1[i],cc_data->cc_data2[i]);
            fwrite(buff,strlen(buff),1,f_dump1);
        }
        else if (cc_data->cc_type[i] == 0x01)
        {
            sprintf(buff,"%02x %02x\n",cc_data->cc_data1[i],cc_data->cc_data2[i]);
            fwrite(buff,strlen(buff),1,f_dump2);
        }
    }

    fflush(f_dump1);
#endif

    VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_INTERNAL_EXIT,"");
    return cc_data->cc_count;
}
#endif

static void SHIM_NotifyCCDataToCore (DEVICE_NO decoder,VideoUserDataEx *user_data_start)
{
    VIDEO_USER_DATA_BUFFER userDataBuffer;
    USHORT user_data_length = 0;
    int32_t retval;


    VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_INTERNAL_ENTRY,"CC Data received, Length : %d, data : %#x  %#x  %#x %#x" ,user_data_start->dataLength,
        user_data_start->data[0],user_data_start->data[1],user_data_start->data[2],user_data_start->data[3]);

    user_data_length = user_data_start->dataLength;

    retval = CORERequestVideoUserDataTransferXt(decoder, VIDEO_USER_DATA_3, 0, user_data_length, &userDataBuffer);
    if (retval == OK)
    {
        if (userDataBuffer.user_data.main_transfer_size < user_data_length)
        {
            /* Copy to the end of the buffer */
            memcpy(userDataBuffer.user_data.write_p, user_data_start->data,
                    userDataBuffer.user_data.main_transfer_size);
            /* Copy the rest of the data into the start of the buffer */
            memcpy(userDataBuffer.user_data.buffer_start_p,
                    user_data_start->data + userDataBuffer.user_data.main_transfer_size,
                    user_data_length - userDataBuffer.user_data.main_transfer_size);
            userDataBuffer.user_data.write_p = userDataBuffer.user_data.buffer_start_p +
                (user_data_length - userDataBuffer.user_data.main_transfer_size);
        }
        else
        {
            /* Copy the whole lot */
            memcpy(userDataBuffer.user_data.write_p, user_data_start->data, user_data_length);
            userDataBuffer.user_data.write_p+=user_data_length;
        }
        retval = COREVideoUserDataTransferredXt(decoder, VIDEO_USER_DATA_3);
        if (retval != OK)
        {
            VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_ERROR,"COREVideoUserDataTransferredXt failed - status = %d", retval);
        }
    }
    else
    {
        VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_ERROR,"CORERequestVideoUserDataTransferXt failed - status = %d", retval);
    }
    VIDEODECODER_DBG(FEATURE_CLOSED_CAPTION,SHIM_LOG_INTERNAL_EXIT,"retval = %s",(retval == OK)?"SUCCESS":"FAILED");
}
/******************************************************************************
 * Function:      SHIM_StartStopVideoDecoderTask
 * Inputs:         Decoder index
 *                    Mode  ( TRUE-Start  FALSE-Stop)
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This routine will start/stop the video decoder event handler task
 ******************************************************************************/
void SHIM_StartStopVideoDecoderTask(DEVICE_NO decoder, int mode )
{
    OSMsg *msg;
    UBYTE err;
    OS_STATUS status;
    SHIM_VideoDecoderPayload_t payload;

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_ENTRY,"");

    /* do parameter checking here */
    if( !IS_BOOL(mode))
    {
      VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"PARAMETER_ERROR");
    }
    else
    {
        msg = OSGetMsgBuffer(sizeof(payload), &err);
        if (err == OS_NO_ERR)
        {
            msg->msg_ev          = START_STOP_DECODER_TASK;
            payload.events         = mode;
            payload.decoder_no = decoder;

            memcpy(msg->msg_pl, &payload, sizeof(payload));

            status = OSQPost(SHIM_DECODER_QUEUE, msg, OSGetTaskID(), DECODER_PRIORITY, START_STOP_DECODER_TASK);

            if(status != OS_NO_ERR)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Failed to post to the SHIM_DECODER_QUEUE , error : 0x%x",status);
                OSFreeMsgBuffer(msg);
            }
            else
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH," : decoder[%d] event[%d]",decoder,mode);
            }
        }
        else
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"OSGetMsgBuffer failed  returned = %d ",err);
        }
    }

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_EXIT,"");
    return;
}

/******************************************************************************
 * Function:      CDI_PROXY_VideoDecoder_EventHandler
 * Inputs:         h_device - device handle.
 *                    p_user_data - any user data which was passed during registration
 *                    events - events returned by the device
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This is a registered call back function which is called by the cdi-proxy if there are
 *                    any events from the device.
 ******************************************************************************/
void CDI_PROXY_VideoDecoder_EventHandler(int h_device, void * p_user_data, int events)
{
    OSMsg *msg;
    UBYTE err;
    HDI_STATUS status;
    int device_num;
    BOOLEAN isFound = FALSE;
    SHIM_VideoDecoderPayload_t payload;

    payload.events = 0;
    payload.decoder_no = 0xFF;

    /*we got some events.. post them to decoder queue*/
    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"Posted the event : 0x%x, fd[%#x]",events, h_device);

          /* Currently we are not interested in this event. This code is retained here for future use */
    for(device_num = 0; device_num < MAX_NO_VIDEO_DECODER; device_num++)
    {
        if (gVideoDecoder[device_num].fd  == h_device)
            {
                isFound = TRUE;
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"device_num[%#x]",device_num);
                break;
            }
    }

    if (FALSE == isFound)
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"video Fd [%d] not found",h_device);
        return;
    }

    if(events & VIDEO_DECODER_EVENT_USER_DATA_AVAILABLE)
    {
        SHIM_HandleUserDataEvents(device_num);
        events &= (~VIDEO_DECODER_EVENT_USER_DATA_AVAILABLE);
    }

    if (events == 0)
    {
        return;
    }

    msg = OSGetMsgBuffer(sizeof(payload), &err);
    if (err == OS_NO_ERR)
    {
        payload.events = events;
        payload.decoder_no = device_num;

        memcpy(msg->msg_pl, &payload, sizeof(payload));

        status = OSQPost(SHIM_DECODER_QUEUE, msg, OSGetTaskID(), DECODER_PRIORITY, VIDEO_DECODER_EVENT);
        if(status != OS_NO_ERR)
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Failed to post to the SHIM_DECODER_QUEUE , error : 0x%x",status);
            OSFreeMsgBuffer(msg);
        }
        else
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"Posted the event : 0x%x, device_num[%d] fd[%#x]",events, device_num,h_device);
        }
    }
    else
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"OSGetMsgBuffer failed  returned = %d ",err);
    }
    return;
}

/******************************************************************************
* Function:      SHIMSubscribeVideoDecoderEvents()
* Inputs:         decoder               :   Decoder instance
*                 video_decoder_events  :   Decoder events for which subscription is made
* Ouputs:         None
* Returns:         HDI_STATUS  OK/NOT_OK
* Description:     This function subscribes for video decoder events
******************************************************************************/
HDI_STATUS SHIMSubscribeVideoDecoderEvents(int decoder, int video_decoder_events)
{
    HDI_STATUS retval=OK;

    // MSRAM: If there are no interested events then unsubscribe events/ deactivate monitor

    int proxy_return = CDIP_NOT_OK;
    fp_DEVICE_EVENT_HANDLER decoderEventsHd = CDI_PROXY_VideoDecoder_EventHandler;

    if(!IS_VALID_VIDEO_DECODER(decoder))
      {
           VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid decoder %d ",decoder);
           return NOT_OK;
      }

    /* CDI_PROXY will be polling the video decoder device and SHIM will register a callback with CDI_PROXY for events from video decoder */
#ifdef SHIM_HANDLE_USER_DATA_EVENTS
    proxy_return = iCDIP_AddDeviceMonitorEx (gVideoDecoder[decoder].fd,
                                            video_decoder_events,
                                            NULL,0,TRUE,decoderEventsHd);
#else
    proxy_return = iCDIP_AddDeviceMonitor (gVideoDecoder[decoder].fd,
                                            video_decoder_events,
                                            NULL,0,decoderEventsHd);
#endif

    if (CDIP_NOT_OK  == proxy_return)
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"iCDIP_AddDeviceMonitor failed  returned = %d ",proxy_return);
        retval= NOT_OK;
    }
    else
    {
        gVideoDecoder[decoder].subscribed_events = video_decoder_events;
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"Video decoder events %#x are registered",video_decoder_events);
    }
    return retval;
}

#ifndef SHIM_HANDLE_USER_DATA_EVENTS
/******************************************************************************
* Function:      SHIMActivateVideoDecoderEvents()
* Inputs:         decoder               :   Decoder instance
* Ouputs:         None
* Returns:         HDI_STATUS OK/NOT_OK
* Description:     This function Activates the subscribed video decoder events
******************************************************************************/
static HDI_STATUS SHIMActivateVideoDecoderEvents(int decoder)
{
    HDI_STATUS retval=OK;
    int proxy_return = CDIP_NOT_OK;

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"Video decoder[%d] fd[%d]", decoder,gVideoDecoder[decoder].fd);
    proxy_return= iCDIP_ActivateMonitor(gVideoDecoder[decoder].fd);
    if (CDIP_NOT_OK  == proxy_return)
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"iCDIP_ActivateMonitor failed  returned = %d",proxy_return);
        retval= NOT_OK;
    }
    else
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"Video decoder[%d] events are succesfully activated", decoder);
    }
    return retval;
}
#endif

#if NO_CODE
/******************************************************************************
 * Function:      SHIMVideoDecoderSubscribeEvents
 * Inputs:         None
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will subscribe to events with the video decoder device.
 ******************************************************************************/

HDI_STATUS SHIMVideoDecoderSubscribeEvents(void)
{
    int device_num;

#ifdef POLL_CDI_PROXY
    int proxy_return = CDIP_NOT_OK;
    fp_DEVICE_EVENT_HANDLER *decoderEventsHd = CDI_PROXY_VideoDecoder_EventHandler;

   for(device_num = 0; device_num < MAX_NO_VIDEO_DECODER; device_num++)
    {
    /* CDI_PROXY will be polling the video decoder device and SHIM will register a callback with CDI_PROXY for events from video decoder */
        proxy_return = iCDIP_AddDeviceMonitor (gVideoDecoder[device_num].fd,
            ( VIDEO_DECODER_EVENT_UNRECOVERABLE_ERROR |
              VIDEO_DECODER_EVENT_PARAMETER_CHANGE |
              VIDEO_DECODER_EVENT_FRAME_PRESENTED |
              VIDEO_DECODER_EVENT_USER_DATA_AVAILABLE
            ),NULL,0,decoderEventsHd);

    if (CDIP_NOT_OK  == proxy_return)
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Could not subscribe to video decoder events using CDI_PROXY.");
        return NOT_OK;
    }
    }
#else
    int rval=-1;
    /* SHIM will be polling the video decoder device */

   for(device_num = 0; device_num < MAX_NO_VIDEO_DECODER; device_num++)
   {
        rval = VIDEODECODER_IOCTL(gVideoDecoder[device_num].fd, VIDEO_DECODER_SUBSCRIBE_EVENTS,(void *)
            (VIDEO_DECODER_EVENT_UNRECOVERABLE_ERROR |
             VIDEO_DECODER_EVENT_PARAMETER_CHANGE |
             VIDEO_DECODER_EVENT_FRAME_PRESENTED |
             VIDEO_DECODER_EVENT_USER_DATA_AVAILABLE));

    if (rval < 0)
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"ioctl VIDEO_DECODER_SUBSCRIBE_EVENTS returned error.");
        return NOT_OK;
    }
   }
#endif
    return OK;
}
#endif

/******************************************************************************
 * Function:      SHIMVideoDecoderTask
 * Inputs:         pdata
 * Ouputs:        None
 * Returns:       void
 * Description:  This is the video decoder task which monitors for events from the decoder.
 ******************************************************************************/
void SHIMVideoDecoderTask(void *pdata)
{
    HDI_STATUS status;
    OSMsg * msg;
    int   audio_decoder_events;
    unsigned long int time_elapsed;
    SHIM_VideoDecoderPayload_t payload = {0,0};
    SHIM_ClockSyncEvent_t clock_sync_events;
    int idx = 0;
    BOOLEAN IsStopVidDecTask = FALSE;

    unsigned int default_timeout[MAX_NB_EVENT_TYPES] = {
#ifdef BISS_SCRAMBLING_SUPPORT
    DEC_QUEUE_TIMEOUT,
#else
    SHIM_INFINITE_TIMEOUT,
#endif
    SHIM_INFINITE_TIMEOUT,
    SHIM_INFINITE_TIMEOUT,
    SHIM_INFINITE_TIMEOUT};

    unsigned long int timeout[MAX_NB_EVENT_TYPES]; /* Sign is required */
    unsigned long int start_time[MAX_NB_EVENT_TYPES];
    unsigned long int current_time;
    unsigned long int queue_timeout; /* Sign is required */
    bool bIsInterestedEvent[MAX_NB_EVENT_TYPES]= {FALSE};
    UBYTE os_err;
#ifdef SHIM_WAIT_FOR_VIDEO_PARAMETER_CHANGE
    HDI_PL_VIDEO_STATUS_CHANGED_XT videoStatusPl = {0};
    VIDEO_SCAN_MODE scan_mode;
    VIDEO_HDR_PARAMS    hdr_params = {0};
#endif /* SHIM_WAIT_FOR_VIDEO_PARAMETER_CHANGE */

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_ENTRY,"DecoderTask: Entering... ");

    OSSemPend(driver_sync_sem, OS_NO_TIMEOUT, &os_err);
    OSSemPost(driver_sync_sem);



    SHIM_DECODER_QUEUE = OSQCreate(shim_decoder_queue, SHIM_DECODER_QUEUE_SIZE);
    if(SHIM_DECODER_QUEUE == NULL)
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"OSQCreate fails during the creation of SHIM_DECODER_QUEUE");
        return;
    }

    /*NOTE : subscribe to audio decoder only when needed in HDIPlaySoundFileXt()
      to avoid cdi proxy task to unnecessalry wakeup*/

    current_time = OSTimeGet();
    for (idx=0;idx<MAX_NB_EVENT_TYPES;idx++)
    {
        start_time[idx] = current_time;
        timeout[idx] = default_timeout[idx];
    }
    while(1)
    {
           if( IsStopVidDecTask )
           {
                  VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"QUEUE INFINITE TIMEOUT");
               queue_timeout = SHIM_INFINITE_TIMEOUT;
           }
           else
       {
        queue_timeout = SHIM_INFINITE_TIMEOUT;
        for (idx=0;idx<MAX_NB_EVENT_TYPES;idx++)
        {
            bIsInterestedEvent[idx] = FALSE;
            if (timeout[idx] != SHIM_INFINITE_TIMEOUT && ((unsigned long int)timeout[idx]  < (unsigned long int)queue_timeout))
            {
                queue_timeout = timeout[idx];
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"timeout :%d for Index :%d", queue_timeout, idx);
            }
            }
        }
        msg = OSQPend(SHIM_DECODER_QUEUE, queue_timeout, &os_err);
        current_time = OSTimeGet();
        if(OS_NO_ERR == os_err)
        {
            if(msg)
            {
                  payload.events = 0;
                  payload.decoder_no = 0;

                switch(msg->msg_ev)
                {
                    case VIDEO_DECODER_EVENT:
                        /*handle the video decoder events*/
                        payload=(*(SHIM_VideoDecoderPayload_t *)(msg->msg_pl));
#ifdef SHIM_WAIT_FOR_VIDEO_PARAMETER_CHANGE
                        if ( payload.events & VIDEO_DECODER_EVENT_PARAMETER_CHANGE )
                        {
                           GetVideoStatus(payload.decoder_no,
                                          &(videoStatusPl.video_state),
                                          &scan_mode,
                                          &hdr_params);
                           if( videoStatusPl.video_state.horz_size == 0 || \
                               videoStatusPl.video_state.vert_size == 0 )
                            {
                                gWaitForPictureParameter = TRUE;
                                /*Since video parameters are still invalid, setting up the thread
                                 *timeout value to 50ms. After this timeout,video parameter values
                                 *is again queried in driver, if its valid then post parameter
                                 *change event again*/
                                timeout[VIDEO_DECODER_EVENT] = \
                                            VIDEO_PARAMETER_EVENT_RETRY_DELAY;
                            }
                        }
#endif /* SHIM_WAIT_FOR_VIDEO_PARAMETER_CHANGE */

                        /* BEGIN_IRIS_LIVE_FIX_VIDEO_PARAMS */
                        /* PURPOSE: To avoid sending invalid video picture params event to MW on Mstar K1P */
#ifdef IRIS_LIVE_FIX_VIDEO_PARAMS
                        if ( payload.events & VIDEO_DECODER_EVENT_PARAMETER_CHANGE )
                        {
                            SHIM_Iris_CheckVideoParamsValid(payload.decoder_no, &timeout[VIDEO_DECODER_EVENT]);
                        }
#endif /* IRIS_LIVE_FIX_VIDEO_PARAMS */
                        /* END_IRIS_LIVE_FIX_VIDEO_PARAMS */

                        status=SHIMHandleVideoDecoderEvents(payload.decoder_no,payload.events);

                        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"video decoder_no:%d events:%#x", payload.decoder_no, payload.events);
                        if(OK != status)
                        {
                            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"SHIMHandleVideoDecoderEvents failed returned %d",status);
                        }

                        if (default_timeout [VIDEO_DECODER_EVENT] != SHIM_INFINITE_TIMEOUT)
                        {
                            timeout[VIDEO_DECODER_EVENT] = default_timeout [VIDEO_DECODER_EVENT];
                            start_time[VIDEO_DECODER_EVENT] = current_time;
                        }

                        bIsInterestedEvent[VIDEO_DECODER_EVENT] = TRUE;

#ifndef SHIM_HANDLE_USER_DATA_EVENTS
                        /*activate the monitor for next events*/
                        status= SHIMActivateVideoDecoderEvents(payload.decoder_no);
                        if(status != OK)
                        {
                            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR," SHIMActivateVideoDecoderEvents failed for decoder_no[%d] returned %d",payload.decoder_no,status);
                        }
#endif /* #ifdef SHIM_HANDLE_USER_DATA_EVENTS */
                        break;

                    case AUDIO_DECODER_EVENT:
                        /*handle the audio decoder events*/
                        audio_decoder_events=(*(int *)(msg->msg_pl));
                        status=SHIMHandleAudioDecoderEvents(DEC_0, audio_decoder_events);
                        if(OK != status)
                        {
                            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMHandleAudioDecoderEvents failed returned %d",status);
                        }

                        break;
                    case CLOCK_SYNC_EVENT:
                        clock_sync_events = (*(SHIM_ClockSyncEvent_t *)(msg->msg_pl));
                        timeout[CLOCK_SYNC_EVENT] = clock_sync_events.timeout;
                        start_time[CLOCK_SYNC_EVENT] = current_time;
                        bIsInterestedEvent[CLOCK_SYNC_EVENT] = TRUE;
                        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"timeout :%d", clock_sync_events.timeout);
                        break;
                case  START_STOP_DECODER_TASK:
                        payload=(*(SHIM_VideoDecoderPayload_t *)(msg->msg_pl));
                        IsStopVidDecTask = payload.events;
#ifdef ENABLE_DRIVER_SYNC
                        OSSemPend(driver_sync_sem, OS_NO_TIMEOUT, &os_err);
                        OSSemPost(driver_sync_sem);
#endif /* #ifdef ENABLE_DRIVER_SYNC */
                        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"START_STOP_DECODER_TASK[%s]", (( TRUE == IsStopVidDecTask) ? "STOP" : "START"));
                        break;
                    default:
                        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid Decoder event :%d ",msg->msg_ev);
                        break;

                }

                OSFreeMsgBuffer(msg);
            }
            else
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Msg Buffer is NULL");
            }
        }
        /* BEGIN_IRIS_LIVE_FIX_VIDEO_PARAMS */
        /* PURPOSE: To avoid sending invalid video picture params event to MW */
#if defined(SHIM_WAIT_FOR_VIDEO_PARAMETER_CHANGE) || defined(IRIS_LIVE_FIX_VIDEO_PARAMS)
        else
        {
#ifdef SHIM_WAIT_FOR_VIDEO_PARAMETER_CHANGE
            if(OS_TIMEOUT == os_err)
            {
              if( gWaitForPictureParameter == TRUE )
              {
                   GetVideoStatus(payload.decoder_no,
                                  &(videoStatusPl.video_state),
                                  &scan_mode,
                                  &hdr_params);
                   if( (videoStatusPl.video_state.horz_size != 0) && \
                       (videoStatusPl.video_state.vert_size != 0) )
                    {
                        payload.decoder_no = 0;
                        payload.events = VIDEO_DECODER_EVENT_PARAMETER_CHANGE;
                        status=SHIMHandleVideoDecoderEvents(payload.decoder_no,payload.events);
                        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,
                                         "video decoder_no:%d events:%#x",
                                         payload.decoder_no,
                                         payload.events);
                        if(OK != status)
                        {
                            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,
                                         "SHIMHandleVideoDecoderEvents failed returned %d",
                                         status);
                        }
                        gWaitForPictureParameter = FALSE;
                        timeout[VIDEO_DECODER_EVENT] = SHIM_INFINITE_TIMEOUT;
                    }
                }
            }
#endif /* SHIM_WAIT_FOR_VIDEO_PARAMETER_CHANGE */

#ifdef IRIS_LIVE_FIX_VIDEO_PARAMS
            if(OS_TIMEOUT == os_err)
            {
                SHIM_Iris_CheckVideoParamsValid(payload.decoder_no, &timeout[VIDEO_DECODER_EVENT] );
            }
#endif  /* IRIS_LIVE_FIX_VIDEO_PARAMS */
        }
#endif /* SHIM_WAIT_FOR_VIDEO_PARAMETER_CHANGE || IRIS_LIVE_FIX_VIDEO_PARAMS */
        /* END_IRIS_LIVE_FIX_VIDEO_PARAMS */

        for (idx=0;idx<MAX_NB_EVENT_TYPES;idx++)
        {
            if ((timeout[idx] != SHIM_INFINITE_TIMEOUT) && (!bIsInterestedEvent[idx] ))
            {
                current_time = OSTimeGet();
                time_elapsed = current_time - start_time[idx];

                if (current_time < start_time[idx])
                {
                    /* Wrap around */
                    time_elapsed =  ((unsigned long int)(-1) - start_time[idx] ) + current_time;
                }

                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"Timeout calculation:  event_index : %d time_elapsed: %lu timeout: %lu current_time : %lu start_time : %lu ",
                                idx, time_elapsed, timeout[idx],current_time,start_time[idx]);

                start_time[idx] = current_time;

                if (time_elapsed >= timeout[idx])
                {
#ifdef SHIM_WAIT_FOR_VIDEO_PARAMETER_CHANGE
                    if( ( idx == VIDEO_DECODER_EVENT ) && ( gWaitForPictureParameter == TRUE ))
                    {
                        /*shoudn't update timeout of video event when the picture parameter is in
                          waiting state*/
                    }
                    else
                    /* BEGIN_IRIS_LIVE_FIX_VIDEO_PARAMS */
                    /* PURPOSE: To avoid sending invalid video picture params event to MW  */
#elif defined (IRIS_LIVE_FIX_VIDEO_PARAMS)
                    if( ( idx == VIDEO_DECODER_EVENT ) && ( SHIM_Iris_IsWaitForValidPictureParamEvent()))
                    {
                        /*shoudn't update timeout of video event when the picture parameter is in
                          waiting state*/
                    }
                    else
#endif /* SHIM_WAIT_FOR_VIDEO_PARAMETER_CHANGE || IRIS_LIVE_FIX_VIDEO_PARAMS */
                    /* END_IRIS_LIVE_FIX_VIDEO_PARAMS */
                    {
                        timeout[idx] = default_timeout [idx];
                    }

                    switch (idx)
                    {
                        case VIDEO_DECODER_EVENT:
                            /*if the decoder task timed out with events from video decoder post decoding error to core
                            used in BISS*/
                            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"calling SHIMPostDecodingErrorToCore decoder_no:%d",payload.decoder_no);
                            status=SHIMPostDecodingErrorToCore(payload.decoder_no);
                            if(OK != status)
                            {
                                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"SHIMPostDecodingErrorToCore failed returned %d, decoder_no:%d",status,payload.decoder_no);
                            }
                            break;

                        case CLOCK_SYNC_EVENT:
                        {
#ifdef SHIM_CONFIG_VALID_CLOCK_PRIMED_TIMEOUT
                uint8_t  audioDecoderIndex = 0xFF, videoDecoderIndex = 0xFF, clkSyncIndex = 0xFF;

                      /* VEDHA- clock primed event handling is only for the master clock */
#ifdef SHIM_PIP_MASTER_CLOCK_SYNC_SUPPORT
                  SHIM_FIND_DEVICE_INDEX_FOR_CLOCK_SOURCE_ATTACH(audioDecoderIndex, videoDecoderIndex, clkSyncIndex);
                  if ( clkSyncIndex == 0xFF
                              || videoDecoderIndex == 0xFF
                              || audioDecoderIndex == 0xFF )
                      {
                                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_WARNING,
                                         "SHIM_FIND_DEVICE_INDEX_FOR_CLOCK_SOURCE_ATTACH failed audioDecoderIndex: %#x videoDecoderIndex:%#x clkSyncIndex: %#x",
                                         audioDecoderIndex, videoDecoderIndex, clkSyncIndex);

                                /* break; */
                      }
#else
#ifdef SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY
                clkSyncIndex = payload.decoder_no;
                videoDecoderIndex = payload.decoder_no;
                audioDecoderIndex = DEC_0;
#else  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY */
                clkSyncIndex = DEC_0;
                videoDecoderIndex = payload.decoder_no; //DEC_0
                audioDecoderIndex = DEC_0;
#endif  /* SHIM_CONFIG_ENABLE_DECODER_HANDLING_DYNAMICALLY */

                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"clkSyncIndex : 0x%x  ",clkSyncIndex);
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"videoDecoderIndex : 0x%x  ",videoDecoderIndex);
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"audioDecoderIndex : 0x%x  ",audioDecoderIndex);

#endif

                            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"calling SHIM_ClockPrimedEventNotReceivedHandler audioDecoderIndex[%d], videoDecoderIndex[%d], clkSyncIndex[%d]", audioDecoderIndex, videoDecoderIndex, clkSyncIndex);
                            status =  SHIM_ClockPrimedEventNotReceivedHandler(audioDecoderIndex, videoDecoderIndex, clkSyncIndex);
                            if(OK != status)
                            {
                                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"SHIMHandleVideoDecoderEvents failed returned %d",status);
                            }
#endif
            }
                            break;
                   case  START_STOP_DECODER_TASK:
                            break;
                        default:
                            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR," Unexpected event = %d  received ", idx);
                            break;
                    }
                }
                else
                {
                    timeout[idx] -= time_elapsed;

                    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH," Remaining timeout for  event %d  is = %lu ", idx, timeout[idx]);
                }
            }
        }
    }
    return;
}
#if NO_CODE
void SHIMVideoDecoderTask(void *pdata)
{
    HDI_STATUS retval;
    int rval=-1;
    int videoDecoderFD;
    int events;
    struct pollfd pollfds[NUM_FDS];
    UBYTE os_err;
    int timeOut=-1;
#ifdef BISS_SCRAMBLING_SUPPORT
    OS_STATUS osStatus;
    HDI_PL_VIDEO_STATUS_CHANGED_XT videoStatusPl = {0};
    HDI_PL_AUDIO_STATUS_CHANGED_XT audioStatusPl;
#endif

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_ENTRY,"DecoderTask: Entering... ");

    OSSemPend(driver_sync_sem, OS_NO_TIMEOUT, &os_err);
    OSSemPost(driver_sync_sem);

       /* Subscribe for events with the video decoder device */
    retval = SHIMVideoDecoderSubscribeEvents();
    if (retval != OK)
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"SHIMVideoDecoderSubscribeEvents returned error");
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"VIDEO DECODER TASK IS NOT CREATED.");
        return;
    }

    /* Polltime depends on the project configuration (based on BISS support) */
    getPollTimeOut(&timeOut);

    /* Get the real fd from cdi proxy */
    iCDIP_GetFD(gVideoDecoder[DEC_0].fd,&videoDecoderFD);

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"Polling video decoder with timeout value set to %d  ",timeOut);

    while (1)
    {
           /* We have to poll the video decoder only if there is any XConnection associated to the decoder */
        if (gVideoDecoder[DEC_0].xconnection != XCONNECTION_INVALID)
        {
#ifdef POLL_CDI_PROXY
            int proxy_return = CDIP_NOT_OK;

            /* Check with CDI_PROXY to see if there is any event from the video decoder.
            If so, CDI_PROXY will call the registered callback function. We process the events
            in the registered call back function called by CDI_PROXY */
            proxy_return = iCDIP_ActivateMonitor(gVideoDecoder[DEC_0].fd);
            if (CDIP_NOT_OK == proxy_return)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"iCDIP_ActivateMonitor returned error.");
                OSTimeDly(10);
                continue;
            }
#else
            pollfds[DEC_0].fd = videoDecoderFD;
            pollfds[DEC_0].events = POLLPRI;
            pollfds[DEC_0].revents = 0;

            /* Poll the video decoder for the events we are interested in */
            rval = poll(pollfds, NUM_FDS, timeOut);
            if (rval < 0)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"poll returned error.");
                OSTimeDly(10);
                continue;
            }

            /* There are some events posted by the video decoder */
            if ((rval > 0) && ((pollfds[DEC_0].revents & POLLPRI) != 0))
            {
                rval = VIDEODECODER_IOCTL(gVideoDecoder[DEC_0].fd, VIDEO_DECODER_GET_EVENTS, &events);
                if(rval == -1)
                {
                    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"ioctl VIDEO_DECODER_GET_EVENTS returned error. errno = %d", errno);
                    continue;
                }

                /* Parse the events and inform the CORE accordingly */
                SHIMHandleVideoDecoderEvents(events);
            }
            else     /* POLL TIMED OUT */
            {
#ifdef BISS_SCRAMBLING_SUPPORT
                /* When BISS is enabled we have some set of keys using which the av is scrambled and descrambled. In such
                situations, CORE depends on the FRAME_PRESENTED event from the decoder to see if the key which
                it has selected is the correct key. If a wrong key is chosen, then we will not be getting the FRAME_PRESENTED event
                from the driver and poll will return time out. When poll times out, we will have to inform CORE that video is still not
                running, CORE can then choose a different key for descrambling */

                ENTER_PROTECTED_VIDEO_DECODER(DEC_0);

                if (gVideoDecoder[DEC_0].state == SHIM_DECODER_RUNNING)
                {
                    /* When video decoder is running and poll timedout (i.e no frame decoded event from the decoder in 500 ms duration)
                    then we have to post an event to the CORE. */
                    videoStatusPl.xconnection = gVideoDecoder[DEC_0].xconnection;
                    videoStatusPl.video_state.state = VIDEO_ERROR; /* We should pass the decoder state as error */
#ifdef SHIM_VIDEO_NO_FRAME_PRESENT_EVENT_HANDLING
                    gVideoDecoder[DEC_0].mw_videostatus = VIDEO_ERROR;
#endif/*SHIM_VIDEO_NO_FRAME_PRESENT_EVENT_HANDLING*/
                    videoStatusPl.change_mask |= VIDEO_DECODING_STATE_CHANGED;

                    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"Posting HDI_EV_VIDEO_STATUS_CHANGED_XT to Core");
                    osStatus = OSQPostToCore(HDI_EV_VIDEO_STATUS_CHANGED_XT,&videoStatusPl, sizeof(videoStatusPl));
                    if (osStatus != OS_NO_ERR)
                    {
                        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"DecoderTask: OSQPostToCore returned error %d", osStatus);
                    }

                    audioStatusPl.xconnection = gVideoDecoder[DEC_0].xconnection;
                    audioStatusPl.audio_state.state= AUDIO_ERROR;
                    audioStatusPl.change_mask = (AUDIO_STATE_CHANGED | AUDIO_CODING_CHANGED | AUDIO_DECODING_CHANGED);
                    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"Posting HDI_EV_AUDIO_STATUS_CHANGED_XT to Core");
                    osStatus = OSQPostToCore(HDI_EV_AUDIO_STATUS_CHANGED_XT,&audioStatusPl, sizeof(audioStatusPl));
                    if (osStatus != OS_NO_ERR)
                    {
                        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"OSQPostToCore returned error %d", osStatus);
                    }
                }

                LEAVE_PROTECTED_VIDEO_DECODER(DEC_0);
#endif     /* BISS_SCRAMBLING_SUPPORT */
            }
#endif     /* POLL_CDI_PROXY */
        }
        else
        {
            OSTimeDly(10);
        }
    }

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_EXIT,"");
}
#endif



/******************************************************************************
 * Function:      HDIEnableVideoXt
 * Inputs:         decoder - Identifies the decoder.
 *                    video_enabled - state of the video
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/FEATURE_NOT_SUPPORTED/PARAMETER_ERROR/NO_XCONNECTION
 * Description:  This function allows to unblank or blank the video output of a video decoder
 *                    without stopping the decoding process.
 ******************************************************************************/
HDI_STATUS HDIEnableVideoXt(DEVICE_NO decoder, BOOLEAN video_enabled)
{
    HDI_STATUS result = OK;

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERFACE_ENTRY,"Decoder :%d, VideoStatus : %s",decoder,(video_enabled==TRUE)?"ENABLED":"DISABLED");

    /* Validate input parameters */
    if (!IS_BOOL(video_enabled))
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid parameter video_enabled = %d",video_enabled);
        result = PARAMETER_ERROR;
    }
    else
    {
        result=SHIM_BlankallViewports(!video_enabled);
        if(result !=OK)
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"***HDIEnableVideoXt blankallViewports failed \n");
        }
    }

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERFACE_EXIT,"Status : %s",((result == OK)?"SUCCESS":"ERROR"));
    return result;
}


/******************************************************************************
 * Function:      SHIMEnableVideoPlane
 * Inputs:         decoder - Identifies the decoder.
 *                    video_enabled - state of the video
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/FEATURE_NOT_SUPPORTED/PARAMETER_ERROR/NO_XCONNECTION
 * Description:  This function allows to unblank or blank the video output of a video decoder
 *                    without stopping the decoding process.
 ******************************************************************************/
HDI_STATUS SHIMEnableVideoPlane(DEVICE_NO decoder, BOOLEAN video_enabled)
{
    HDI_STATUS result = OK;
    int  viewport[MAX_NUM_VIEWPORT]={0xff,0xff};
    int surfaceNumber;
    int numviewports=0;
    bool enable;

    uint32_t     blender_idx = 0;
    int          viewportId;

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_ENTRY,"Decoder :%d, VideoStatus : %s",decoder,(video_enabled==TRUE)?"ENABLED":"DISABLED");

    /* Validate input parameters */
    if (!IS_BOOL(video_enabled))
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid parameter video_enabled = %d",video_enabled);
        return PARAMETER_ERROR;
    }

    /*being in live pause, going to full screen EPG will disable the video plane and SHIM video decoder state will be error state(for DOGAN,since we are polling for video decoder events only for 500ms),
    after coming back to full screen AV,higher layers shall call to enable video plane, thus enabling video plane even if SHIM decoder state is error */
    if (video_enabled==TRUE
        && (gVideoDecoder[decoder].state == SHIM_DECODER_RUNNING
            || gVideoDecoder[decoder].state == SHIM_DECODER_ERROR
            || gVideoDecoder[decoder].bIsVideoFreezed == TRUE))
    {
        enable=1;
    }
    else
    {
        enable=0;
    }

    /* Get the surface attached to the video decoder */
    surfaceNumber=gVideoDecoder[decoder].videoSurfaceNumber;

    /* Get the viewports attached to the video surface */
    result=VoGetViewPortIds(viewport,surfaceNumber,&numviewports);
    if (result != OK)
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"VoGetViewPortIds returned error");
        result=NOT_OK;
    }
    else
    {
        /* For all the viewports attached to the surface, we have to enable/disable them based on the configuration */
#if 0
        for (blender_idx=0;blender_idx<numviewports;blender_idx++)
        {
            /* Either enable/disable the viewports */
            result = VoViewPortEnable((uint8_t)viewport[blender_idx], enable);
            if (result != OK)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"VoViewPortEnable returned error");
                result=NOT_OK;
                break;
            }
        }
#else
        for (blender_idx=0; blender_idx<SHIM_VIDEO_BLENDER_MAX;++blender_idx)
        {

              result=VoGetAttachedViewportIdFromSurface(decoder, blender_idx, &viewportId);
            if ((result != OK) ||( viewportId == SHIM_VIEWPORT_LEVEL_INVALID))
              {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"VoGetAttachedViewportIdFromSurface failed. viewportId = %d, continue to find the viewport for the next blender",viewportId);
                result = OK;
                continue;
              }

            /* Enable the viewports */
            result=VoViewPortEnable((uint8_t)viewportId,enable);
            if ( result != OK)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"VoViewPortEnable returned failure. result = %d",result);
                result = NOT_OK;
                continue;
            }
        }
#endif

        /*At bootup,before any surface to viewport attachment is made if disable is called, treat it as already in required state and return sucsess*/
        if ( (viewportId == SHIM_VIEWPORT_LEVEL_INVALID) && (video_enabled == FALSE))
        {
          result = OK;
        }
    }

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_EXIT,"Status : %s",((result == OK)?"SUCCESS":"ERROR"));
    return result;
}


/******************************************************************************
 * Function:      HDIStartVideoXt
 * Inputs:        decoder - Identifies the decoder.
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/NO_PID
 * Description:  This function will start the video decoding process.
 ******************************************************************************/
HDI_STATUS HDIStartVideoXt (DEVICE_NO decoder)
{
    HDI_STATUS          result = OK;
#ifdef SHIM_TRANSCODING_FEATURE
    int log_dec;
    DEVICE_NO           x_demux_dev_no;
    PRODUCER_DEV_TYPE   x_prod_type;
    DEVICE_NO           x_prod_dev_no;
    CONSUMER_DEV_TYPE   x_cons_type;
    DEVICE_NO           x_cons_dev_no;
#endif /* SHIM_TRANSCODING_FEATURE */


    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERFACE_ENTRY,"Decoder  :%d",decoder);

#if defined (CHANNEL_CHANGE_ANALYSIS_LEVEL1 )
    printf("SHIM > CCA:Time (in ticks) %lu > HDIStartVideoXT Called\n", OSTimeGet());
#endif

#ifdef BOOTUP_PROFILING_ENABLED
         BOOTUP_DBG((UCOS_FILE_LINE, "HDIStartVideoXt","HDIStartVideoXt Called\n"));
#endif

    if (!IS_VALID_LOGICAL_DECODER(decoder))
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid logical decoder id passed %d",
                                                                 (int)decoder);
        return PARAMETER_ERROR;
    }

#ifdef SHIM_TRANSCODING_FEATURE
   log_dec = decoder;
#endif /* SHIM_TRANSCODING_FEATURE */
    decoder    = gSHIMDecoderContext[decoder].decoderContext.VideoDecoderNr;

    ENTER_PROTECTED_VIDEO_DECODER(decoder);
    gVideoDecoder[decoder].core_started_decoder=TRUE;

    /* Release the semaphore */
    LEAVE_PROTECTED_VIDEO_DECODER(decoder);

    result = SHIMStartVideoXt(decoder);
    if(result != OK)
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"SHIM_StartVideoXt failed");
    }
#ifdef SHIM_TRANSCODING_FEATURE
    else
    {
      int transcoder;
      ENCODER_STATES encStates;
      MUXER_STATES muxerStates;

       result = COREResolveXconnectionXt(gSHIMDecoderContext[log_dec].xconn,
               &x_demux_dev_no, &x_prod_type, &x_prod_dev_no, &x_cons_type, &x_cons_dev_no);

       if(result != OK)
       {
           VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"COREResolveXconnectionXt returned %d", result);
           return NOT_OK;
       }

      if ((x_cons_type ==  CDT_DECODER_TO_DRM_TO_NETWORK)
           || (x_cons_type ==  CDT_DECODER_TO_DRM_TO_FILE ))
      {
         transcoder = SHIM_GetTranscoderNumber(gSHIMDecoderContext[log_dec].xconn);

         encStates  = ENCODER_ENCODING;
         muxerStates = MUXER_MUXING;
         SHIM_UpdateTrancoderStatus(transcoder, (MUXER | VIDEO_ENCODER) , encStates, muxerStates);
      }
    }
#endif /* SHIM_TRANSCODING_FEATURE */

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERFACE_EXIT,"Status : %s",((result == OK)?"SUCCESS":"ERROR"));
    return result;
}

/******************************************************************************
 * Function:      SHIM_StartVideoXt
 * Inputs:        decoder - Identifies the decoder.
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/NO_PID
 * Description:  This function will start the video decoding process.
 * CALLER     :  CORE/MS Context
 ******************************************************************************/
HDI_STATUS SHIMStartVideoXt (DEVICE_NO decoder)
{
    HDI_STATUS          result = OK;
    int                         rval;
    DEVICE_NO           x_demux_dev_no;
    PRODUCER_DEV_TYPE   x_prod_type;
    DEVICE_NO           x_prod_dev_no;
    CONSUMER_DEV_TYPE   x_cons_type;
    DEVICE_NO           x_cons_dev_no;
    MS_ITEM_STATE item_state ;
#ifdef IP_FRONTEND_SUPPORTED
    unsigned long IP_FE_mode=0;
#endif /* IP_FRONTEND_SUPPORTED */
   unsigned long video_events = 0;
#ifdef SHIM_USBCAM_DEVICE_SUPPORT
    bool bIsUsbCamPlay;
#endif

    video_events = VIDEO_DECODER_EVENT_UNRECOVERABLE_ERROR |
                                         VIDEO_DECODER_EVENT_PARAMETER_CHANGE |
                                         VIDEO_DECODER_EVENT_FRAME_PRESENTED;
    item_state = MS_ITEM_STATE_INVALID;


#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
    PRODUCER_DEV_TYPE prod_dev_type;
    PRODUCER_DEV_SUB_TYPE prod_sub_type;
#endif

#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
    BOOLEAN SkipPidCheck = FALSE;
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_ENTRY,"Decoder  :%d",decoder);

    if(!IS_VALID_VIDEO_DECODER(decoder))
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid Decoder (%d) passed as identifier.",decoder );
        return NOT_OK;
    }

#ifdef SHIM_ENABLE_DAI_SDK_SWESP
    if(XCIsLiveSubstitutionAvailable(gVideoDecoder[decoder].xconnection))
    {
        /* Start the demux associated to the video decoder before decoder configure for swesp*/
        result=Demux_StartStopVideoElementryFilter(gVideoDecoder[decoder].xconnection,TRUE);
        if (result != OK)
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Demux_StartStopVideoElementryFilter returned error");
           return NOT_OK;
        }
    }
#endif /* SHIM_ENABLE_DAI_SDK_SWESP */


    result = COREResolveXconnectionXt(gVideoDecoder[decoder].xconnection,
            &x_demux_dev_no, &x_prod_type, &x_prod_dev_no, &x_cons_type, &x_cons_dev_no);

    if(result != OK)
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"COREResolveXconnectionXt returned %d", result);
        return NOT_OK;
    }

#ifdef SHIM_USBCAM_DEVICE_SUPPORT
    bIsUsbCamPlay = SHIM_IsUsbCamPlayback(gVideoDecoder[decoder].xconnection);
    if (bIsUsbCamPlay == TRUE)
    {
        result = CoreResolveDemuxUsbCam(gVideoDecoder[decoder].xconnection, &x_demux_dev_no);
        if(result != OK)
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"CoreResolveDemuxUsbCam returned %d", result);
            return NOT_OK;
        }
    }
#endif

    do
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"XConn = %d, Demux no = %d, Prod type = %d, Prod num = %d, Cons type = %d, Cons num = %d",gVideoDecoder[decoder].xconnection,x_demux_dev_no,x_prod_type,x_prod_dev_no,x_cons_type,x_cons_dev_no);

#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
        result =  COREGetProducerDevInfo(
                           gVideoDecoder[decoder].xconnection,
                           &prod_dev_type,
                           &prod_sub_type);

        if (OK != result )
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR," COREGetProducerDevInfo failed xconnection %d",gVideoDecoder[decoder].xconnection);
        }
#endif/*#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_IP_HTTP_TS_PLAYBACK) || defined(SHIM_IP_HTTP_NONTS_PLAYBACK) || defined(SHIM_IP_OTT_PLAYBACK))*/


#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
        if ((prod_dev_type == PDT_MEMORYFRONTEND )
            && (PRODUCER_DEV_SUB_TYPE_NONTS == prod_sub_type
                || PRODUCER_DEV_SUB_TYPE_NONTS_SECURE == prod_sub_type
                || PRODUCER_DEV_SUB_TYPE_MSS_VOD == prod_sub_type))
        {
            SkipPidCheck = TRUE;
        }
#endif /* (IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED) */
        if ( FALSE == SkipPidCheck )
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */
        {
            if (IsPidSet(x_demux_dev_no,VIDEO_DECODER) != TRUE)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Pids not set for the XConnection %d",gVideoDecoder[decoder].xconnection);
                return NO_PID;
            }
        }

        ENTER_PROTECTED_VIDEO_DECODER(decoder);

        /* Start the decoder only if it is not already running */
        if (gVideoDecoder[decoder].state == SHIM_DECODER_RUNNING)
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"Video Decoder is already in the running state.");
            LEAVE_PROTECTED_VIDEO_DECODER(decoder);
            break;
        }
        LEAVE_PROTECTED_VIDEO_DECODER(decoder);

#ifdef IP_FRONTEND_SUPPORTED
        /* If the front end is IP then get the configured mode. */
        if (x_prod_type == PDT_IPFRONTEND)
        {
            if(getIPFEConfiguredMode(x_prod_dev_no,&IP_FE_mode) != OK)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"getIPFEConfiguredMode returned error for xconnection %d",gVideoDecoder[decoder].xconnection);
            }
        }
#endif /* IP_FRONTEND_SUPPORTED */

        bMonitorChannelChangeTime = TRUE;

    if ((x_cons_type == CDT_DECODER_TO_DRM_TO_NETWORK ) || (x_cons_type == CDT_DECODER_TO_DRM_TO_FILE))
    {
       video_events = VIDEO_DECODER_EVENT_FRAME_PRESENTED;
    }

        /*subscribe to necessary video decoder events*/
        result=SHIMSubscribeVideoDecoderEvents(decoder, video_events);
        if(result!=OK)
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"SHIMSubscribeVideoDecoderEvents failed returned = %d \n",result);
            break;
        }
#ifndef SHIM_HANDLE_USER_DATA_EVENTS
        else
        {
            result = SHIMActivateVideoDecoderEvents(decoder);
        }

        if (result != OK)
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"SHIMActivateVideoDecoderEvents failed error : %d",result);
            break;
        }
        else
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"SHIMActivateVideoDecoderEvents success");
        }
#endif /* #ifdef SHIM_HANDLE_USER_DATA_EVENTS */

        if((x_prod_type == PDT_FILE)
#ifdef SHIM_MEMORY_FRONDEND_SUPPORTED
              ||((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type != PRODUCER_DEV_SUB_TYPE_IP_LIVE))
#endif/* SHIM_MEMORY_FRONDEND_SUPPORTED */
#ifdef SHIM_PLAY_FROM_NETWORK_STREAMING
#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
            ||((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type == PRODUCER_DEV_SUB_TYPE_STREAM_FROM_NET))
#endif /* (IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED) */
#endif /* SHIM_PLAY_FROM_NETWORK_STREAMING */
#if defined (METRO_IP_TUNING) || defined(IP_VOD_SUPPORTED)
        || ( ( x_prod_type==PDT_IPFRONTEND) && (IP_FE_mode & IP_FRONT_END_MODE_BUFFERED) )
#endif
          )
        {
            /* This is a playback xConnection, so we have to inform the Media Streamer about the video component in the stream */
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"calling HDI2MSItemControlComponent for xcon:%d SHIM_HDI2MS_VIDEO TRUE ",gVideoDecoder[decoder].xconnection);
            result = HDI2MSItemControlComponent(gVideoDecoder[decoder].xconnection, SHIM_HDI2MS_VIDEO, TRUE);
            if (result != OK)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"HDI2MSItemControlComponent returned failure. result = %d",result);
                result=NOT_OK;
                break;
            }

            /* Get the current state of the xconnection. If it is not in running state then perform running of it */
            result = HDI2MSGetItemState(gVideoDecoder[decoder].xconnection, &item_state);
            if ((result == OK) && (item_state != MS_ITEM_RUNNING)
#ifdef SHIM_IP_HTTP_NONTS_PLAYBACK
#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
              && prod_sub_type != PRODUCER_DEV_SUB_TYPE_NONTS
              && prod_sub_type != PRODUCER_DEV_SUB_TYPE_NONTS_SECURE
        && prod_sub_type != PRODUCER_DEV_SUB_TYPE_MSS_VOD
#endif /* (IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED) */
#endif /* SHIM_IP_HTTP_NONTS_PLAYBACK */
                )
            {
                result = HDI2MSRunItem(gVideoDecoder[decoder].xconnection);
                if (result != OK)
                {
                    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"HDI2MSRunItem returned error - result = %d", result);

                  /* If RunItem fails we stop the video component */
                  VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"calling HDI2MSItemControlComponent for xcon:%d SHIM_HDI2MS_VIDEO FALSE ",gVideoDecoder[decoder].xconnection);
                  result = HDI2MSItemControlComponent(gVideoDecoder[decoder].xconnection, SHIM_HDI2MS_VIDEO, FALSE);
                  if (result != OK)
                  {
                      VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"HDI2MSItemControlComponent returned failure. result = %d",result);
                  }
                    result = NOT_OK;
                    break;
                }
            }
        }
        else
        {
            /* Flush the video decoders rate buffer */
            rval = VIDEODECODER_IOCTL(gVideoDecoder[decoder].fd, VIDEO_DECODER_FLUSH_RATE_BUFFER, NULL);
            if(rval != 0)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"ioctl VIDEO_DECODER_FLUSH_RATE_BUFFER returned error. errno = %d", errno);
                result = NOT_OK;
                break;
            }

#ifdef SHIM_ENABLE_DAI_SDK_SWESP
            if(!XCIsLiveSubstitutionAvailable(gVideoDecoder[decoder].xconnection))
#endif /* SHIM_ENABLE_DAI_SDK_SWESP */
            {
                 /* Start the demux associated to the video decoder */
                rval=Demux_StartStopVideoElementryFilter(gVideoDecoder[decoder].xconnection,TRUE);
                if (rval != OK)
                {
                    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Demux_StartStopVideoElementryFilter returned error");
                    result = NOT_OK;
                    break;
                }
            }
#ifdef FEATURE_HWESP
            result=SHIM_ESProcessor_SelectSource (gVideoDecoder[decoder].xconnection,SHIM_ESPROCESSOR_PES_TYPE_VIDEO);
            if (result != OK)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"SHIM_ESProcessor_SelectSource for Video returned failure.");
                result = NOT_OK;
                break;
            }
#endif /* FEATURE_HWESP */

            /* BEGIN_IRIS_LIVE_SWTSP_CLOCK_SOURCE */
            /* PURPOSE: Video decoder is controlled from iris in case of LIVE operating with baseline mode  */
#if defined(SHIM_ENABLE_DAI_SDK_SWTSP)||defined(IRIS_LIVE_SWTSP)
            if ((FALSE == SHIM_SWTSP_IsBaselineSwitchEnabled()) ||
               (FALSE == XCIsLiveSubstitutionAvailable(gVideoDecoder[decoder].xconnection)))
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP || IRIS_LIVE_SWTSP */
            /* END_IRIS_LIVE_SWTSP_DEC_BASELINE */
            {
                /* Start the video decoder */
                rval = VIDEODECODER_IOCTL(gVideoDecoder[decoder].fd, VIDEO_DECODER_START, NULL);
                if(rval != 0)
                {
                    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"ioctl VIDEO_DECODER_START returned error. errno = %d", errno);
                    result=NOT_OK;
                    break;
                }
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_MILESTONE,
                                 "@@PMON@@,mark,hw,start-video-decoder,%u,v-decoder_id=,%d",
                                 gVideoDecoder[decoder].xconnection,decoder);
            }
        }

        ENTER_PROTECTED_VIDEO_DECODER(decoder);

#if defined(SHIM_ENABLE_DAI_SDK_SWTSP) || defined(SHIM_ENABLE_DAI_SDK_SWESP)
        gVideoDecoder[decoder].bPostFirstVideoParamsChangedEvent = TRUE;
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP || SHIM_ENABLE_DAI_SDK_SWESP */

        /* Change the state of the video decoder to RUNNING */
        gVideoDecoder[decoder].state = SHIM_DECODER_RUNNING;
        gVideoDecoder[decoder].bIsFirstFramePresentedForCurrentPlaybck = FALSE;
        gVideoDecoder[decoder].bIsVideoFreezed = FALSE;
        /* After the video decoder is started, we have to inform the CORE after we receive the
        first frame presented event. For this, we use the variable bPostFirstFramePresentedEvent variable */
        gVideoDecoder[decoder].bPostFirstFramePresentedEvent = TRUE;

#ifdef SHIM_WAIT_FOR_VIDEO_PARAMETER_CHANGE
        gWaitForPictureParameter = FALSE;
#endif /* SHIM_WAIT_FOR_VIDEO_PARAMETER_CHANGE  */

        /* BEGIN_IRIS_LIVE */
        /* PURPOSE: To notify first video params on every tune */
#ifdef IRIS_LIVE
        SHIM_Iris_NotifyVideoDecoderStarted(decoder);
#endif /* IRIS_LIVE */
        /* END_IRIS_LIVE */

        /* Release the semaphore */
        LEAVE_PROTECTED_VIDEO_DECODER(decoder);

    }while (0);

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_EXIT,"Status : %s",((result == OK)?"SUCCESS":"ERROR"));
    return result;
}


/******************************************************************************
 * Function:      HDIStopVideoXt
 * Inputs:        decoder - Identifies the decoder.
 *                    video_stop_mode - video stop mode
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/PARAMETER_ERROR
 * Description:  This function will stop the video decoder device.
 ******************************************************************************/
HDI_STATUS HDIStopVideoXt (DEVICE_NO decoder, VIDEO_STOP_MODES video_stop_mode)
{
    HDI_STATUS result = OK;

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERFACE_ENTRY,"Decoder  :%d, VideoStopMode: %d",decoder,video_stop_mode);

    if (!IS_VALID_LOGICAL_DECODER(decoder))
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid logical decoder id passed %d",
                                                                 (int)decoder);
        return PARAMETER_ERROR;
    }


    decoder    = gSHIMDecoderContext[decoder].decoderContext.VideoDecoderNr;

    /* When Video Decoder is stopped, then video should be blanked in two cases.
       1. If HDIStopVideoXt is called with FZ_BLACK
       2. If HDIStopVideoXt is called with FZ_DEFAULT and the stop mode is set to FZ_BLACK in a call to HDISetDefaultStopModeXt */
    ENTER_PROTECTED_VIDEO_DECODER(decoder);

    gVideoDecoder[decoder].core_started_decoder=FALSE;

    /* Release the semaphore */
    LEAVE_PROTECTED_VIDEO_DECODER(decoder);

    result = SHIMStopVideoXt(decoder,video_stop_mode);
    if(result != OK)
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"SHIM_StopVideoXt returned error");
        return NOT_OK;
    }


    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERFACE_EXIT,"Status : %s",((result == OK)?"SUCCESS":"ERROR"));
    return result;
}
HDI_STATUS SHIMStopVideoXt (DEVICE_NO decoder, VIDEO_STOP_MODES video_stop_mode)
{
    HDI_STATUS result = OK;
    int rval;

    bool bVideoHasBeenBlanked = FALSE;
    HDI_PL_VIDEO_STATUS_CHANGED_XT videoStatusPl;
    OS_STATUS osStatus;
    DEVICE_NO           x_demux_dev_no;
    PRODUCER_DEV_TYPE   x_prod_type;
    DEVICE_NO           x_prod_dev_no;
    CONSUMER_DEV_TYPE   x_cons_type;
    DEVICE_NO           x_cons_dev_no;
     #ifdef IP_FRONTEND_SUPPORTED
    unsigned long IP_FE_mode=0;
    #endif /* IP_FRONTEND_SUPPORTED */
#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
    PRODUCER_DEV_TYPE prod_dev_type;
    PRODUCER_DEV_SUB_TYPE prod_sub_type;
#endif

    if( (gVideoDecoder[decoder].capsEx.version & VIDEO_DECODER_CAP_V5 )&& (( VideoDecoderCapsV5 *)(gVideoDecoder[decoder].capsEx.capability))->features & VIDEO_DECODER_FEATURE_SECURE_PIPELINE)
    {
        gVideoDecoder[decoder].bIsSecure = false;
    }

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_ENTRY,"Decoder  :%d, VideoStopMode: %d",decoder,video_stop_mode);

    if ((video_stop_mode != FZ_FRAME) && (video_stop_mode != FZ_BLACK) && (video_stop_mode != FZ_DEFAULT))
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid video_stop_mode (%d) passed as parameter",video_stop_mode);
        return PARAMETER_ERROR;
    }

    result = COREResolveXconnectionXt(gVideoDecoder[decoder].xconnection,
            &x_demux_dev_no, &x_prod_type, &x_prod_dev_no, &x_cons_type, &x_cons_dev_no);
    if(result != OK)
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"COREResolveXconnectionXt returned error. result = %d", result);
        return NOT_OK;
    }

    do
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"XConn = %d, Demux no = %d, Prod type = %d, Prod num = %d, Cons type = %d, Cons num = %d",gVideoDecoder[decoder].xconnection,x_demux_dev_no,x_prod_type,x_prod_dev_no,x_cons_type,x_cons_dev_no);


        /* When Video Decoder is stopped, then video should be blanked in two cases.
           1. If HDIStopVideoXt is called with FZ_BLACK
           2. If HDIStopVideoXt is called with FZ_DEFAULT and the stop mode is set to FZ_BLACK in a call to HDISetDefaultStopModeXt */
        ENTER_PROTECTED_VIDEO_DECODER(decoder);

           if ((video_stop_mode == FZ_BLACK) ||
                   ((video_stop_mode == FZ_DEFAULT) && (gVideoDecoder[decoder].stopMode == FZ_BLACK)))
           {
               if ((x_cons_type != CDT_DECODER_TO_DRM_TO_NETWORK)
                      && (x_cons_type != CDT_DECODER_TO_DRM_TO_FILE))
              {
                  /* Unblank the video viewports */
                  result = SHIMEnableVideoPlane(decoder, false);
                  if (result != OK)
                  {
                      VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Blanking of video surface failed.");
                      result = NOT_OK;
                      break;
                  }
               }
               bVideoHasBeenBlanked = TRUE;

           }
           else
           {
               gVideoDecoder[decoder].bIsVideoFreezed = TRUE;
               VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"Video freezed video_stop_mode:%d",video_stop_mode);
           }

              /* If the decoder is already in the stopped state, simply return */
        if (gVideoDecoder[decoder].state == SHIM_DECODER_STOPPED)
        {
            if (bVideoHasBeenBlanked == TRUE)
            {
                /* Since we have disabled the video viewports, change the state of bIsVideoBlanked to TRUE */
                gVideoDecoder[decoder].bIsVideoBlanked = TRUE;
            }

            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"Video Decoder is already in the stopped state");
            result = OK;
            break;
        }

#ifdef IP_FRONTEND_SUPPORTED
        if (x_prod_type==PDT_IPFRONTEND)       /* If the front end is IP then get the configured mode. */
        {
            if(getIPFEConfiguredMode(x_prod_dev_no,&IP_FE_mode) != OK)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"getIPFEConfiguredMode returned error for xconnection %d",gVideoDecoder[decoder].xconnection);
            }
        }
#endif

#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
        result =  COREGetProducerDevInfo(
                           gVideoDecoder[decoder].xconnection,
                           &prod_dev_type,
                           &prod_sub_type);

        if (OK != result )
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR," COREGetProducerDevInfo failed xconnection %d",gVideoDecoder[decoder].xconnection);
            break;
        }
#endif/*#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_IP_HTTP_TS_PLAYBACK) || defined(SHIM_IP_HTTP_NONTS_PLAYBACK) || defined(SHIM_IP_OTT_PLAYBACK))*/

        if ((x_prod_type == PDT_FILE)
#ifdef SHIM_MEMORY_FRONDEND_SUPPORTED
              ||((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type != PRODUCER_DEV_SUB_TYPE_IP_LIVE))
#endif/*SHIM_MEMORY_FRONDEND_SUPPORTED */
#if (defined(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED))
#ifdef SHIM_PLAY_FROM_NETWORK_STREAMING
            ||((prod_dev_type == PDT_MEMORYFRONTEND ) && (prod_sub_type == PRODUCER_DEV_SUB_TYPE_STREAM_FROM_NET))
#endif /* SHIM_PLAY_FROM_NETWORK_STREAMING */
#endif /*(IP_FRONTEND_SUPPORTED) || defined(SHIM_MEMORY_FRONDEND_SUPPORTED) */
#if defined(METRO_IP_TUNING) || defined(IP_VOD_SUPPORTED)
                ||( ( x_prod_type==PDT_IPFRONTEND) && (IP_FE_mode & IP_FRONT_END_MODE_BUFFERED) )
#endif
           )
        {
            LEAVE_PROTECTED_VIDEO_DECODER(decoder);

            /* It is a PLAYBACK XConnection, inform Media Streamer that video component is no longer in the stream */
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"calling HDI2MSItemControlComponent for xcon:%d SHIM_HDI2MS_VIDEO FALSE ",gVideoDecoder[decoder].xconnection);
            result = HDI2MSItemControlComponent(gVideoDecoder[decoder].xconnection, SHIM_HDI2MS_VIDEO, FALSE);

             ENTER_PROTECTED_VIDEO_DECODER(decoder);

            if (result != OK)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"HDI2MSItemControlComponent returned error. result = %d",result);
                result=NOT_OK;
                break;
            }

        }
        else
        {
            /* Its a LIVE XConnection,  */
            rval=Demux_StartStopVideoElementryFilter(gVideoDecoder[decoder].xconnection,FALSE);
            if (rval != OK)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Demux_StartStopVideoElementryFilter returned error");
                rval=NOT_OK;
                break;
            }
#ifdef FEATURE_HWESP
            result=SHIM_ESProcessor_ResetSource (gVideoDecoder[decoder].xconnection,SHIM_ESPROCESSOR_PES_TYPE_VIDEO,TRUE);
            if (result != OK)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"SHIM_ESProcessor_ResetSource for Video returned failure.");
                result = NOT_OK;
                break;
            }
#endif /* FEATURE_HWESP */


            /* Stop the video decoder now */
            rval = VIDEODECODER_IOCTL(gVideoDecoder[decoder].fd, VIDEO_DECODER_STOP, NULL);
            if(rval != 0)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"ioctl VIDEO_DECODER_STOP returned error. errno = %d", errno);
                result = NOT_OK;
                break;
            }

#if defined(FEATURE_SWESP) || defined(SHIM_ENABLE_DAI_SDK_SWESP)
            /* Flush rate buffer will be done for live at start of decoder in shim. For playback it will be handled in MSM */
            if(!XCIsLiveSubstitutionAvailable(gVideoDecoder[decoder].xconnection))
            {
                /* Flush the video decoder rate buffer */
                rval = VIDEODECODER_IOCTL(gVideoDecoder[decoder].fd, VIDEO_DECODER_FLUSH_RATE_BUFFER, NULL);
                if(rval != 0)
                {
                    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"ioctl VIDEO_DECODER_FLUSH_RATE_BUFFER returned error. errno = %d",errno);
                    result = NOT_OK;
                    break;
                }
            }
#endif/* defined(FEATURE_SWESP) || defined(SHIM_ENABLE_DAI_SDK_SWESP */

            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_MILESTONE,
                             "@@PMON@@,mark,hw,stop-video-decoder,%u,v-decoder_id=,%d",
                             gVideoDecoder[decoder].xconnection,decoder);
        }

        /* Change the video decoder state */
        gVideoDecoder[decoder].state = SHIM_DECODER_STOPPED;
        if (bVideoHasBeenBlanked == TRUE)
        {
            /* Since we have disabled the video viewports, change the state of bIsVideoBlanked to TRUE */
            gVideoDecoder[decoder].bIsVideoBlanked = TRUE;
        }


        videoStatusPl.xconnection = gVideoDecoder[decoder].xconnection;
        videoStatusPl.video_state.state = VIDEO_STOPPED;
#ifdef SHIM_VIDEO_NO_FRAME_PRESENT_EVENT_HANDLING
        gVideoDecoder[decoder].mw_videostatus = VIDEO_STOPPED;
#endif /*SHIM_VIDEO_NO_FRAME_PRESENT_EVENT_HANDLING*/
        videoStatusPl.change_mask = VIDEO_DECODING_STATE_CHANGED;

        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"Posting HDI_EV_VIDEO_STATUS_CHANGED_XT (VIDEO_STOPPED) event to Core");

        osStatus = OSQPostToCore(HDI_EV_VIDEO_STATUS_CHANGED_XT,&videoStatusPl, sizeof(videoStatusPl));
        if (osStatus != OS_NO_ERR)
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"OSQPostToCore returned error. retval = %d",osStatus);
            result = NOT_OK;
            break;
        }
    }while (0);

    /* Release the semaphore */
    LEAVE_PROTECTED_VIDEO_DECODER(decoder);

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERNAL_EXIT,"Status : %s",((result == OK)?"SUCCESS":"ERROR"));
    return result;
}

/******************************************************************************
 * Function:      HDISetDefaultStopModeXt
 * Inputs:        default_stop_mode - Video stop mode to be used when video decoder is stopped.
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/PARAMETER_ERROR
 * Description:  This API will configure the default stop mode for all video decoders for a non core induced
 *                     halt in the video decoding process.
 ******************************************************************************/
HDI_STATUS HDISetDefaultStopModeXt(VIDEO_STOP_MODES default_stop_mode)
{
    HDI_STATUS result = OK;
    int i;

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERFACE_ENTRY,"VideoStopMode  :%d",default_stop_mode);

    /* Validate the input parameters */
    if ((default_stop_mode != FZ_FRAME) && (default_stop_mode != FZ_BLACK))
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid parameter (stop mode = %d) passed as argument ",default_stop_mode);
        result =  PARAMETER_ERROR;
    }
    else
    {
        for (i=0; i< MAX_NUM_AV_DECODERS; i++)
        {
            ENTER_PROTECTED_VIDEO_DECODER(i);

            gVideoDecoder[i].stopMode = default_stop_mode;

            /* Release the semaphore */
            LEAVE_PROTECTED_VIDEO_DECODER(i);
        }
    }

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERFACE_EXIT,"Status : %s",((result == OK)?"SUCCESS":"ERROR"));
    return result;
}


/******************************************************************************
 * Function:      HDIGetVideoStatusXt
 * Inputs:        decoder - Identifies the decoder.
 *                    v_status_p - pointer to hold the video status
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/PARAMETER_ERROR
 * Description:  This function allows to obtain information about the current status of the video decoder.
 ******************************************************************************/
HDI_STATUS HDIGetVideoStatusXt (DEVICE_NO decoder, VIDEO_STATUS *v_status_p)
{
    HDI_STATUS result = OK;

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERFACE_ENTRY,"logical Decoder:%d",decoder);

    /* Validate input parameters */
    if (v_status_p == NULL)
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Null parameter passed as input. ");
        return PARAMETER_ERROR;
    }

    if (!IS_VALID_LOGICAL_DECODER(decoder))
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid logical decoder id passed %d",
                                                                 (int)decoder);
        return PARAMETER_ERROR;
    }

    decoder    = gSHIMDecoderContext[decoder].decoderContext.VideoDecoderNr;

    /* Copy the current video status into the supplied structure */
    ENTER_PROTECTED_VIDEO_DECODER(decoder);

       /* Get the current video decoder state */
#ifdef SHIM_VIDEO_NO_FRAME_PRESENT_EVENT_HANDLING
    v_status_p->state = gVideoDecoder[decoder].mw_videostatus;
#else
    SHIMGetVideoDecoderState(decoder,&v_status_p->state);
#endif /*SHIM_VIDEO_NO_FRAME_PRESENT_EVENT_HANDLING*/
    v_status_p->pel_aspect_ratio = gVideoDecoder[decoder].videoStatus.pel_aspect_ratio;
    v_status_p->frame_rate = gVideoDecoder[decoder].videoStatus.frame_rate;
    v_status_p->line_std_allowed = gVideoDecoder[decoder].videoStatus.line_std_allowed;
    v_status_p->horz_size = gVideoDecoder[decoder].videoStatus.horz_size;
    v_status_p->vert_size = gVideoDecoder[decoder].videoStatus.vert_size;

    /* Release the semaphore */
    LEAVE_PROTECTED_VIDEO_DECODER(decoder);

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERFACE_EXIT,"Status : %s",((result == OK)?"SUCCESS":"ERROR"));
    return result;
}

/******************************************************************************
 * Function:      HDISHIM_GetOrgVideoStatusXt
 * Inputs:        decoder - Identifies the decoder.
 *                    v_status_p - pointer to hold the video status
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/PARAMETER_ERROR
 * Description:  This function allows to obtain information about the current status of the video decoder.
 ******************************************************************************/
HDI_STATUS HDISHIM_GetOrgVideoStatusXt (DEVICE_NO decoder, VIDEO_STATUS *v_status_p)
{
    HDI_STATUS result = NOT_OK;

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERFACE_ENTRY,"logical Decoder:%d",decoder);

    /* Validate input parameters */
    if (v_status_p == NULL)
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Null parameter passed as input. ");
        return PARAMETER_ERROR;
    }

    if (!IS_VALID_LOGICAL_DECODER(decoder))
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid logical decoder id passed %d",
                                                                 (int)decoder);
        return PARAMETER_ERROR;
    }

    decoder = gSHIMDecoderContext[decoder].decoderContext.VideoDecoderNr;

    /* Copy the current video status into the supplied structure */
    ENTER_PROTECTED_VIDEO_DECODER(decoder);

    result = SHIM_GetOrgVideoStatusXt(decoder, v_status_p);

    /* Release the semaphore */
    LEAVE_PROTECTED_VIDEO_DECODER(decoder);

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERFACE_EXIT,"Status : %s",((result == OK)?"SUCCESS":"ERROR"));
    return result;
}

HDI_STATUS SHIM_GetOrgVideoStatusXt(DEVICE_NO decoder, VIDEO_STATUS *pVideoStatus)
{
    HDI_STATUS result = OK;
    int ret;
    void * videoParams;
    int width,height,sampleAspectRatioWidth, sampleAspectRatioHeight;
    uint8_t aspectRatio,scanType,frameRate;
    VideoParametersContainer vid_param_container;

    if (gVideoDecoder[decoder].capsEx.version >= VIDEO_DECODER_CAP_V5)
    {
        if (gVideoDecoder[decoder].parameter_version == VIDEO_DECODER_PARAMETERS_V1)
        {
            vid_param_container.version = VIDEO_DECODER_PARAMETERS_V1;
            vid_param_container.parameter = malloc(sizeof(VideoParametersV1));
            vid_param_container.parameterSize =  sizeof(VideoParametersV1);

            ret = VIDEODECODER_IOCTL(gVideoDecoder[decoder].fd, VIDEO_DECODER_GET_PARAMETERS_EX3, &vid_param_container);
            if (ret != 0)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"GetVideoStatus: VIDEO_DECODER_GET_PARAMETERS_EX3 ioctl failed, errno = %d\n", errno);
                result = NOT_OK;
            }
        }
    }
    else  if(gVideoDecoder[decoder].capsEx.version ==VIDEO_DECODER_CAP_V4)
    {
       videoParams = (VideoParametersEx2*)malloc(sizeof(VideoParametersEx2));

       ret = VIDEODECODER_IOCTL(gVideoDecoder[decoder].fd, VIDEO_DECODER_GET_PARAMETERS_EX2, videoParams);
       if (ret != 0)
       {
           VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"GetVideoStatus: VIDEO_DECODER_GET_PARAMETERS_EX2 ioctl failed, errno = %d\n", errno);
           result = NOT_OK;
       }
    }
    /* Get the current video parameters */
    else  /* if( gVideoDecoder[decoder].capsEx.version <VIDEO_DECODER_CAP_V4) */
    {
       videoParams = (VideoParametersEx *)malloc(sizeof(VideoParametersEx));
       ret = VIDEODECODER_IOCTL(gVideoDecoder[decoder].fd, VIDEO_DECODER_GET_PARAMETERS_EX, videoParams);
        if (ret != 0)
        {
                   VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"GetVideoStatus: VIDEO_DECODER_GET_VIDEO_PARAMS ioctl failed, errno = %d\n", errno);
            result = NOT_OK;
        }
    }

    if(result==OK)
    {
        if (gVideoDecoder[decoder].capsEx.version >= VIDEO_DECODER_CAP_V5)
        {
            if(gVideoDecoder[decoder].parameter_version == VIDEO_DECODER_PARAMETERS_V1)
            {
                width =(*(VideoParametersV1 *) (vid_param_container.parameter)).videoResolution.width;
                height =(*(VideoParametersV1 *) (vid_param_container.parameter)).videoResolution.height;
                aspectRatio = (*(VideoParametersV1 *) (vid_param_container.parameter)).aspectRatio;
                scanType = (*(VideoParametersV1 *) (vid_param_container.parameter)).scanType;
                frameRate =(*(VideoParametersV1 *) (vid_param_container.parameter)).frameRate;
				sampleAspectRatioWidth = (*(VideoParametersV1 *) (vid_param_container.parameter)).extendedSampleAspectRatioWidth;
				sampleAspectRatioHeight = (*(VideoParametersV1 *) (vid_param_container.parameter)).extendedSampleAspectRatioHeight;
            }
        }
        else if( gVideoDecoder[decoder].capsEx.version ==VIDEO_DECODER_CAP_V4)
        {
            width =((VideoParametersEx2 *) (videoParams))->videoResolution.width;
            height =((VideoParametersEx2 *) (videoParams))->videoResolution.height;
            aspectRatio = ((VideoParametersEx2 *) (videoParams))->aspectRatio;
            scanType = ((VideoParametersEx2 *) (videoParams))->scanType;
            frameRate =( (VideoParametersEx2 *) (videoParams))->frameRate;
			sampleAspectRatioWidth = ((VideoParametersEx2 *) (videoParams))->extendedSampleAspectRatioWidth;
			sampleAspectRatioHeight = ((VideoParametersEx2 *) (videoParams))->extendedSampleAspectRatioHeight;
        }
        else /* if( gVideoDecoder[decoder].capsEx.version <VIDEO_DECODER_CAP_V4) */
        {
            width =((VideoParametersEx *) (videoParams))->videoResolution.width;
            height =((VideoParametersEx *) (videoParams))->videoResolution.height;
            aspectRatio = ((VideoParametersEx *) (videoParams))->aspectRatio;
            scanType = ((VideoParametersEx *) (videoParams))->scanType;
            frameRate =( (VideoParametersEx *) (videoParams))->frameRate;
			sampleAspectRatioWidth = ((VideoParametersEx *) (videoParams))->extendedSampleAspectRatioWidth;
			sampleAspectRatioHeight = ((VideoParametersEx *) (videoParams))->extendedSampleAspectRatioHeight;
        }

		/* SAR Other Aspect ratio. */
		if (aspectRatio == DECODER_SAMPLE_ASPECT_RATIO_EXTENDED)
		{
			float sampleAspectRatio;

	    	sampleAspectRatio = (float)(width * sampleAspectRatioWidth) / (float)(height * sampleAspectRatioHeight);
	    	if( sampleAspectRatio > 1.70 )
	    		aspectRatio = DECODER_DISPLAY_ASPECT_RATIO_16_9;
	    	else
	    		aspectRatio = DECODER_DISPLAY_ASPECT_RATIO_4_3;
        }

        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"Video Parameters ........................................................ ");
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_DEBUG_HIGH,"VideoResolution.width = %d, VideoResolution.height = %d\nFrameRate = %d AspectRatio = %d, scanType = %d",
               width, height,frameRate, aspectRatio,scanType);

        /* Update the current video status fields */
        pVideoStatus->horz_size = (USHORT)width;
        pVideoStatus->vert_size = (USHORT)height;
        pVideoStatus ->line_std_allowed =   gVideoDecoder[decoder].videoStatus.line_std_allowed;

       /* Get the current video decoder state */
#ifdef SHIM_VIDEO_NO_FRAME_PRESENT_EVENT_HANDLING
       pVideoStatus ->state = gVideoDecoder[decoder].mw_videostatus;
#else
       SHIMGetVideoDecoderState(decoder,&pVideoStatus->state);
#endif /*SHIM_VIDEO_NO_FRAME_PRESENT_EVENT_HANDLING*/


        if (!(pVideoStatus->horz_size ==0 || pVideoStatus->vert_size == 0))
        {
            switch (aspectRatio)
            {
                case DECODER_DISPLAY_ASPECT_RATIO_16_9:
                    /*This aspect ratio is not being handled by the core so we are treating it as 16:9*/
                case VIDEO_DECODER_ASPECT_RATIO_21_9:
                    pVideoStatus->pel_aspect_ratio = AR16_9;
                    break;
                case DECODER_DISPLAY_ASPECT_RATIO_4_3:
                default:
                    pVideoStatus->pel_aspect_ratio = AR4_3;
                    break;
            }

            if(scanType == DECODER_SCAN_TYPE_INTERLACED)
            {
                switch(frameRate)
                {
                    case VIDEO_DECODER_FRAME_RATE_29_97:
                        pVideoStatus->frame_rate = FR_29_97HZ;
                        break;
                    case VIDEO_DECODER_FRAME_RATE_30:
                        pVideoStatus->frame_rate = FR_30HZ;
                        break;
                    case VIDEO_DECODER_FRAME_RATE_50:
                        pVideoStatus->frame_rate = FR_50HZ;
                        break;
                    case VIDEO_DECODER_FRAME_RATE_59_94:
                        pVideoStatus->frame_rate = FR_59_94HZ;
                        break;
                    case VIDEO_DECODER_FRAME_RATE_60:
                        pVideoStatus->frame_rate = FR_60HZ;
                        break;
                    case VIDEO_DECODER_FRAME_RATE_25:
                        pVideoStatus->frame_rate = FR_25HZ;
                        break;
                    case VIDEO_DECODER_FRAME_RATE_23_976:
                    case VIDEO_DECODER_FRAME_RATE_24:
                    default:
                        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid video frame rate : %x for invalid scan type",frameRate);
                        pVideoStatus->frame_rate = FR_25HZ;
                        break;
                }
            }
            else
            {
                switch(frameRate)
                {
                    case VIDEO_DECODER_FRAME_RATE_29_97:
                        pVideoStatus->frame_rate = FR_29_97PHZ;
                        break;
                    case VIDEO_DECODER_FRAME_RATE_30:
                        pVideoStatus->frame_rate = FR_30PHZ;
                        break;
                    case VIDEO_DECODER_FRAME_RATE_50:
                        pVideoStatus->frame_rate = FR_50PHZ;
                        break;
                    case VIDEO_DECODER_FRAME_RATE_59_94:
                        pVideoStatus->frame_rate = FR_59_94PHZ;
                        break;
                    case VIDEO_DECODER_FRAME_RATE_60:
                        pVideoStatus->frame_rate = FR_60PHZ;
                        break;
                    case VIDEO_DECODER_FRAME_RATE_25:
                        pVideoStatus->frame_rate = FR_25PHZ;
                        break;
                    case VIDEO_DECODER_FRAME_RATE_23_976:
                        pVideoStatus->frame_rate = FR_23_976PHZ;
                        break;
                    case VIDEO_DECODER_FRAME_RATE_24:
                        pVideoStatus->frame_rate = FR_24;
                        break;
                    default:
                        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid video frame rate : %x for invalid scan type",frameRate);
                        pVideoStatus->frame_rate = FR_25PHZ;
                        break;
                }
            }
        }
    }

   return result;
}

/******************************************************************************
 * Function:      HDISHIM_GetVideoHDRParams
 * Inputs:        decoder - Identifies the decoder.
 *                    v_hdr_params_p - pointer to hold the video hdr parameters
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/PARAMETER_ERROR
 * Description:  .
 ******************************************************************************/
HDI_STATUS HDISHIM_GetVideoHDRParams (DEVICE_NO decoder, VIDEO_HDR_PARAMS *v_hdr_params_p)
{
    HDI_STATUS result = NOT_OK;

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERFACE_ENTRY,"logical Decoder:%d",decoder);

    /* Validate input parameters */
    if (v_hdr_params_p == NULL)
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Null parameter passed as input. ");
        return PARAMETER_ERROR;
    }

    if (!IS_VALID_LOGICAL_DECODER(decoder))
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid logical decoder id passed %d",
                                                                 (int)decoder);
        return PARAMETER_ERROR;
    }

    decoder = gSHIMDecoderContext[decoder].decoderContext.VideoDecoderNr;

    /* Copy the current video status into the supplied structure */
    ENTER_PROTECTED_VIDEO_DECODER(decoder);

    result = SHIM_GetVideoHDRParams(decoder, v_hdr_params_p);

    /* Release the semaphore */
    LEAVE_PROTECTED_VIDEO_DECODER(decoder);

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERFACE_EXIT,"Status : %s",((result == OK)?"SUCCESS":"ERROR"));
    return result;
}

HDI_STATUS SHIM_GetVideoHDRParams(DEVICE_NO decoder, VIDEO_HDR_PARAMS *pHdrParams)
{
    HDI_STATUS status = NOT_OK;

    if(gVideoDecoder[decoder].xconnection != XCONNECTION_INVALID)
    {
        pHdrParams->xconn = gVideoDecoder[decoder].xconnection;
        pHdrParams->VUI_transferChar = gVideoDecoder[decoder].hdr_params.VUI_transferChar;
        pHdrParams->SEI_prefTransferChar = gVideoDecoder[decoder].hdr_params.SEI_prefTransferChar;
        status = OK;
    }
    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERFACE_EXIT,"xconn %d, VUI_transferChar 0x%x, SEI_prefTransferChar 0x%x",pHdrParams->xconn, pHdrParams->VUI_transferChar, pHdrParams->SEI_prefTransferChar);

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERFACE_EXIT,"Status : %s",((status == OK)?"SUCCESS":"ERROR"));

    return(status);
}
/******************************************************************************
 * Function:      HDIEnableVideoPlaneXt
 * Inputs:         decoder - Identifies the decoder.
 *                    video_plane_enabled - indicates whether or not the video plane should be visible
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/FEATURE_NOT_SUPPORTED/PARAMETER_ERROR
 * Description:  This function allows to control whether or not the video plane of a particular
 *                    decoder is visible to the STB user.
 ******************************************************************************/
HDI_STATUS HDIEnableVideoPlaneXt(DEVICE_NO decoder, BOOLEAN video_plane_enabled)
{
    HDI_STATUS result = OK;
    bool enable;

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERFACE_ENTRY,"Decoder  :%d, VideoPlaneEnabled : %d",decoder,video_plane_enabled);

    /* Validate input parameters */
    if ((video_plane_enabled != TRUE) && (video_plane_enabled != FALSE))
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid parameter passed as input");
        return PARAMETER_ERROR;
    }

    if (!IS_VALID_LOGICAL_DECODER(decoder))
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid logical decoder id passed %d",
                                                                 (int)decoder);
        return PARAMETER_ERROR;
    }

    decoder    = gSHIMDecoderContext[decoder].decoderContext.VideoDecoderNr;

    ENTER_PROTECTED_VIDEO_DECODER(decoder);

    do
    {
        /* Get the surface id which is attached to the video decoder */

        if ( (video_plane_enabled) && (gVideoDecoder[decoder].bIsVideoBlanked == FALSE) )
        {
            enable=1;
        }
        else
        {
            enable=0;
        }
    gVideoDecoder[decoder].bIsVideoPlaneEnabledByCore = video_plane_enabled;
        result = SHIMEnableVideoPlane(decoder, enable);
        if (result != OK)
        {
            VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Blanking of video surface failed.");
            result = NOT_OK;
            break;
        }

    }while(0);

       /* Release the semaphore */
    LEAVE_PROTECTED_VIDEO_DECODER(decoder);

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERFACE_EXIT,"Status : %s",((result == OK)?"SUCCESS":"ERROR"));
    return result;
}


/******************************************************************************
 * Function:      HDIEnableFrameTick
 * Inputs:        frame_tick_enabled - Indicates whether or not frame tick should be enabled or not.
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/PARAMETER_ERROR
 * Description:  This function allows to switch the frame tick on and off
 ******************************************************************************/
HDI_STATUS HDIEnableFrameTick(BOOLEAN frame_tick_enabled)
{
    int i, retval;

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERFACE_ENTRY,"frame_tick_enabled  = %d",frame_tick_enabled);

    /* Validate input parameters */
    if ((frame_tick_enabled != TRUE) && (frame_tick_enabled != FALSE))
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid parameter passed (frame_tick_enabled = %d)",frame_tick_enabled);
        return PARAMETER_ERROR;
    }

    for (i=0;i<MAX_NUM_AV_DECODERS;i++)
    {
        ENTER_PROTECTED_VIDEO_DECODER(i);

        if (frame_tick_enabled == TRUE)
        {
            gVideoDecoder[i].bFrameTickEnabled = TRUE;
            gVideoDecoder[i].subscribed_events |= VIDEO_DECODER_EVENT_FRAME_PRESENTED;

            retval=SHIMSubscribeVideoDecoderEvents(i, gVideoDecoder[i].subscribed_events );
            if(retval!=OK)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"SHIMSubscribeVideoDecoderEvents failed returned = %d",retval);
            }

#ifndef SHIM_HANDLE_USER_DATA_EVENTS
            /*activate the monitor for next events*/
            retval= SHIMActivateVideoDecoderEvents(i);
            if(retval != OK)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"SHIMActivateVideoDecoderEvents failed returned %d",retval);
            }
#endif /* #ifdef SHIM_HANDLE_USER_DATA_EVENTS */
        }
        else
        {
            gVideoDecoder[i].bFrameTickEnabled = FALSE;
        }

        LEAVE_PROTECTED_VIDEO_DECODER(i);
    } /* for (i=0;i<MAX_NUM_AV_DECODERS;i++)*/

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERFACE_EXIT,"Status : SUCCESS");
    return OK;
}


/******************************************************************************
 * Function:      HDIEnableSyncs
 * Inputs:        syncs_enabled - Indicates whether or not video syns have to be enabled.
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/FEATURE_NOT_SUPPORTED/PARAMETER_ERROR
 * Description:  This function allows to control sync generation.
 ******************************************************************************/
HDI_STATUS HDIEnableSyncs(BOOLEAN syncs_enabled)
{
    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERFACE_ENTRY,"SyncEnabled  :%d",syncs_enabled);

    /* Do parameter checking here */
    if((syncs_enabled != TRUE) && (syncs_enabled != FALSE))
    {
        return PARAMETER_ERROR;
    }

    /* Insert CDI stuff here */
    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERFACE_EXIT,"Status : FEATURE_NOT_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
}

/******************************************************************************
 * Function:      decoder_state_to_string
 * Inputs:         state of the video decoder device
 * Ouputs:        None
 * Returns:       None
 * Description:  This function will return the string representation of the state
 ******************************************************************************/
char *decoder_state_to_string(SHIM_DECODER_STATES state)
{
    switch (state)
    {
        case SHIM_DECODER_CLOSED:
            return "Closed";
        case SHIM_DECODER_OPENED:
            return "Opened";
        case SHIM_DECODER_CONFIGURED:
            return "Configured";
        case SHIM_DECODER_ATTACHED:
            return "Attached";
        case SHIM_DECODER_STOPPED:
            return "Stopped";
        case SHIM_DECODER_RUNNING:
            return "Running";
        case SHIM_DECODER_ERROR:
            return "(Invalid State)-Error";
        default:
            return "Invalid";
    }
}

/******************************************************************************
 * Function:      videodecoder_proc_read_handler
 * Inputs:         buffer into which the video decoder details have to be copied
 * Ouputs:        None
 * Returns:       None
 * Description:  This is the registered handler with the proc interface provided in SHIM for video decoder device.
 *                    This would be invoked when the user is interested in the state of the video decoder device.
 ******************************************************************************/
void videodecoder_proc_read_handler(char *buf,unsigned int buffer_size, char *arglist)
{
    int i=0,buf_len=0;
    VideoDecoderCapsV3 *temp=NULL;
    VideoDecoderCapsV4 *tempV4=NULL;
    VideoDecoderCapsV5 *tempV5=NULL;
    char stopMode[20]="";
    UBYTE err;


    if (arglist)
    {
        if (!strcmp(arglist,"help"))
        {
            buf_len += sprintf(buf+buf_len,"\t If arguments are not passed, this will return all the details regarding the videodecoder\n");
            buf_len += sprintf(buf+buf_len,"\t Following arguments are valid. [help/state/capabilities/videoblankedstatus].\n");
            buf_len += sprintf(buf+buf_len,"\t [state] - Displays the state of the video decoder \n ");
            buf_len += sprintf(buf+buf_len,"\t [capabilities] - Displays the capabilities along with the xconnection, configured params and video parameters \n ");
            buf_len += sprintf(buf+buf_len,"\t [videoblankedstatus] - Displays the video status blanked [blanked = 1] \n ");
        }
        else if (!strcmp(arglist,"state"))
        {
            for (i=0;i<MAX_NO_VIDEO_DECODER;i++)
            {
                OSSemPend(gVideoDecoder[i].sem,0,&err);
                if (err != OS_NO_ERR)
                {
                    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Failed to acquire the semaphore for video decoder %d",i);
                    return;
                }

                buf_len += sprintf(buf+buf_len,"Video Decoder: %d \r\n",i);
                buf_len += sprintf(buf+buf_len,"\t State: %s \r\n",decoder_state_to_string(gVideoDecoder[i].state));
                buf_len += sprintf(buf+buf_len,"\t XConnection: %lu \r\n",gVideoDecoder[i].xconnection);
                OSSemPost(gVideoDecoder[i].sem);
            }
        }
        else if (!strcmp(arglist,"capabilities"))
        {
            for (i=0;i<MAX_NO_VIDEO_DECODER;i++)
            {
                OSSemPend(gVideoDecoder[i].sem,0,&err);
                if (err != OS_NO_ERR)
                {
                    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Failed to acquire the semaphore for video decoder %d",i);
                    return;
                }
                switch (gVideoDecoder[i].stopMode)
                {
                    case FZ_FRAME:
                        strcpy(stopMode,"FZ_FRAME");
                        break;
                    case FZ_BLACK:
                        strcpy(stopMode,"FZ_BLACK");
                        break;
                    case FZ_DEFAULT:
                        strcpy(stopMode,"FZ_DEFAULT");
                        break;
                }
                if(gVideoDecoder[i].capsEx.version &VIDEO_DECODER_CAP_V5)
                {
                    tempV5=(VideoDecoderCapsV5*)gVideoDecoder[i].capsEx.capability;
                }
                else  if(gVideoDecoder[i].capsEx.version &VIDEO_DECODER_CAP_V4)
                {
                    tempV4=(VideoDecoderCapsV4*)gVideoDecoder[i].capsEx.capability;
                }
                else if(gVideoDecoder[i].capsEx.version &VIDEO_DECODER_CAP_V3)
                {
                    temp=(VideoDecoderCapsV3*)gVideoDecoder[i].capsEx.capability;
                }



                buf_len += sprintf(buf+buf_len,"Video Decoder: %d \r\n",i);
                buf_len += sprintf(buf+buf_len,"\t XConnection: %lu \r\n",gVideoDecoder[i].xconnection);
                buf_len += sprintf(buf+buf_len,"\t Capabilities: StreamFormats 0x%x, EncodedFormats 0x%x \r\n",temp->streamFormats,temp->encodedFormats);
                buf_len += sprintf(buf+buf_len,"\t Configured Params: Source 0x%x, StreamFormat 0x%x, EncodedFormat 0x%x  \r\n",gVideoDecoder[i].config.source,gVideoDecoder[i].config.streamFormat,gVideoDecoder[i].config.encodedFormat);
                if( (gVideoDecoder[i].capsEx.version & VIDEO_DECODER_CAP_V5 )&& (( VideoDecoderCapsV5 *)(gVideoDecoder[i].capsEx.capability))->features & VIDEO_DECODER_FEATURE_SECURE_PIPELINE )
                {
                    buf_len += sprintf(buf+buf_len,"\t Configured Params: isSecure:0x%x, pipelineMode 0x%x, destMemoryRegion 0x%x \r\n",gVideoDecoder[i].bIsSecure,gVideoDecoder[i].configEx2.pipelineMode,gVideoDecoder[i].configEx2.destMemoryRegion);
                }
                buf_len += sprintf(buf+buf_len,"\t Video Parameters: AspectRatio %s, Default Stop Mode = %s \r\n",((gVideoDecoder[i].videoStatus.pel_aspect_ratio == AR16_9)?"16:9":"4:3"),stopMode);
                OSSemPost(gVideoDecoder[i].sem);
            }
        }
        else if (!strcmp(arglist,"videoblankedstatus"))
        {
            for (i=0;i<MAX_NO_VIDEO_DECODER;i++)
            {
                OSSemPend(gVideoDecoder[i].sem,0,&err);
                if (err != OS_NO_ERR)
                {
                    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Failed to acquire the semaphore for video decoder %d",i);
                    return;
                }

                buf_len += sprintf(buf+buf_len,"Video Decoder: %d \r\n",i);
                buf_len += sprintf(buf+buf_len,"\t VideoBlankStatus: %s \r\n",(gVideoDecoder[i].bIsVideoBlanked == TRUE)?"BLANKED":"UN_BLANKED");
                buf_len += sprintf(buf+buf_len,"\t XConnection: %lu \r\n",gVideoDecoder[i].xconnection);
                OSSemPost(gVideoDecoder[i].sem);
            }
        }
        else
        {
            buf_len += sprintf(buf+buf_len,"\t Invalid arguments passed to the component. (%s)\n",arglist);
            buf_len += sprintf(buf+buf_len,"\t Valid arguments: [help/state/capabililties/videoblankedstatus]. \n");
        }
    }

    else
    {
        for (i=0;i<MAX_NO_VIDEO_DECODER;i++)
        {
            OSSemPend(gVideoDecoder[i].sem,0,&err);
            if (err != OS_NO_ERR)
            {
                VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Failed to acquire the semaphore for video decoder %d",i);
                return;
            }
            switch (gVideoDecoder[i].stopMode)
            {
                case FZ_FRAME:
                    strcpy(stopMode,"FZ_FRAME");
                    break;
                case FZ_BLACK:
                    strcpy(stopMode,"FZ_BLACK");
                    break;
                case FZ_DEFAULT:
                    strcpy(stopMode,"FZ_DEFAULT");
                    break;
            }

            buf_len += sprintf(buf+buf_len,"Video Decoder: %d \r\n",i);
            buf_len += sprintf(buf+buf_len,"\t State: %s \r\n",decoder_state_to_string(gVideoDecoder[i].state));
            buf_len += sprintf(buf+buf_len,"\t XConnection: %lu \r\n",gVideoDecoder[i].xconnection);

            if(gVideoDecoder[i].capsEx.version &VIDEO_DECODER_CAP_V5)
            {
                tempV5=(VideoDecoderCapsV5*)gVideoDecoder[i].capsEx.capability;
            }
            else  if(gVideoDecoder[i].capsEx.version &VIDEO_DECODER_CAP_V4)
            {
                tempV4=(VideoDecoderCapsV4*)gVideoDecoder[i].capsEx.capability;
            }
            else if(gVideoDecoder[i].capsEx.version &VIDEO_DECODER_CAP_V3)
            {
                temp=(VideoDecoderCapsV3*)gVideoDecoder[i].capsEx.capability;
            }

            if(gVideoDecoder[i].capsEx.version &VIDEO_DECODER_CAP_V5)
            {
                buf_len += sprintf(buf+buf_len,"\t Capabilities: StreamFormats 0x%x, EncodedFormats 0x%x \r\n",tempV5->streamFormats,tempV5->encodedFormats);
            }
            if(gVideoDecoder[i].capsEx.version &VIDEO_DECODER_CAP_V4)
            {
                buf_len += sprintf(buf+buf_len,"\t Capabilities: StreamFormats 0x%x, EncodedFormats 0x%x \r\n",tempV4->streamFormats,tempV4->encodedFormats);
            }
            if(gVideoDecoder[i].capsEx.version &VIDEO_DECODER_CAP_V3)
            {
                buf_len += sprintf(buf+buf_len,"\t Capabilities: StreamFormats 0x%x, EncodedFormats 0x%x \r\n",temp->streamFormats,temp->encodedFormats);
            }

            buf_len += sprintf(buf+buf_len,"\t Configured Params: Source 0x%x, StreamFormat 0x%x, EncodedFormat 0x%x  \r\n",
                            gVideoDecoder[i].config.source,gVideoDecoder[i].config.streamFormat,gVideoDecoder[i].config.encodedFormat);
            if( (gVideoDecoder[i].capsEx.version & VIDEO_DECODER_CAP_V5 )&& (( VideoDecoderCapsV5 *)(gVideoDecoder[i].capsEx.capability))->features & VIDEO_DECODER_FEATURE_SECURE_PIPELINE )
            {
                buf_len += sprintf(buf+buf_len,"\t Configured Params: IsSecure 0x%x, pipelineMode 0x%x, destMemoryRegion 0x%x\r\n",
                            gVideoDecoder[i].bIsSecure,gVideoDecoder[i].configEx2.pipelineMode,gVideoDecoder[i].configEx2.destMemoryRegion);
            }
            buf_len += sprintf(buf+buf_len,"\t Video Parameters: AspectRatio %s, Default Stop Mode = %s \r\n",
                ((gVideoDecoder[i].videoStatus.pel_aspect_ratio == AR16_9)?"16:9":"4:3"),stopMode);
            buf_len += sprintf(buf+buf_len,"\t VideoBlankStatus: %s \r\n",(gVideoDecoder[i].bIsVideoBlanked == TRUE)?"BLANKED":"UN_BLANKED");

            OSSemPost(gVideoDecoder[i].sem);
        }
    }
    return;
}

/******************************************************************************
 * Function:      SHIM_GetLogicalDecoderFromXconn
 * Inputs:         XCONNECTION xconn
 * Ouputs:        None
 * Returns:       Int Logical Decoder
 * Description:  This api gives the logical decoder of the corresponding xconnection
 *
 ******************************************************************************/
int  SHIM_GetLogicalDecoderFromXconn(XCONNECTION xconn)
{
  int count,logicaldecoder = -1;

  for (count=0;count<MAX_NUM_LOGICAL_DECODER;++count)
   {
         if ( xconn == gSHIMDecoderContext[count].xconn)
         {
            logicaldecoder = count;
            break;
        }
   }

  VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"xconn:  %u, logicaldecoder: %d",xconn,logicaldecoder);

  return logicaldecoder;
}


HDI_STATUS  SHIM_GetVideoSurfaceID(DEVICE_NO decoder, UBYTE *surface_id)
{
    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERFACE_ENTRY,"DECODER  :%d",decoder);
    if ((!IS_VALID_LOGICAL_DECODER(decoder))||(surface_id==NULL))
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"Invalid Parameter");
        return PARAMETER_ERROR;
    }
    else if( gVideoDecoder[decoder].videoSurfaceNumber == 255)
    {
        VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_ERROR,"videoSurfaceNumber is %u",gVideoDecoder[decoder].videoSurfaceNumber);
        return NOT_OK;
    }
    else
    {
        *surface_id = gVideoDecoder[decoder].videoSurfaceNumber;
    }
    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERFACE_EXIT,"surface_id  :%d",*surface_id);
    return OK;
}

void  HDI2OSDGetVideoStatus(int32_t dec,VideoBlitParams *disp_params, int *status, uint32_t port_nb)
{

    uint8_t ViewportId,BlenderId ;
    uint8_t err;
    extern SHIM_VIEWPORT_t g_SHIM_viewports[];


    if (port_nb == 0)
    {
        SHIM_BLENDER_GetHDBlenderID(&BlenderId);
        SHIM_VIEWPORT_GetHDViewportID(dec,  &ViewportId);
    }
    else
    {
        SHIM_BLENDER_GetSDBlenderID(&BlenderId);
        SHIM_VIEWPORT_GetSDViewportID(dec,  &ViewportId);
    }


    if (g_SHIM_blenders[BlenderId].pcur_zlist[0] != 255)
    {
        *status = 1;

        if (disp_params !=NULL)
        {

            disp_params->surface_id = gVideoDecoder[dec].videoSurfaceNumber;

            OSSemPend(g_SHIM_viewports[ViewportId].viewport_sem,OS_NO_TIMEOUT,&err);//g_SHIM_blenders[blender].blender_sem ??

            disp_params->in_x = (g_SHIM_viewports[ViewportId].CurrentWindows.input.position.x *  gVideoDecoder[dec].videoStatus.horz_size) /32767;
            disp_params->in_y = (g_SHIM_viewports[ViewportId].CurrentWindows.input.position.y *  gVideoDecoder[dec].videoStatus.vert_size) /32767;

            disp_params->in_width = (g_SHIM_viewports[ViewportId].CurrentWindows.input.dimension.width*  gVideoDecoder[dec].videoStatus.horz_size) /32767;
            disp_params->in_height = (g_SHIM_viewports[ViewportId].CurrentWindows.input.dimension.height *  gVideoDecoder[dec].videoStatus.vert_size) /32767;

            disp_params->out_x =   (g_SHIM_viewports[ViewportId].CurrentWindows.output.position.x *  32767 ) / g_SHIM_blenders[BlenderId].dimension.width;
            disp_params->out_y =   (g_SHIM_viewports[ViewportId].CurrentWindows.output.position.y *  32767 ) / g_SHIM_blenders[BlenderId].dimension.height;


            disp_params->out_width = (g_SHIM_viewports[ViewportId].CurrentWindows.output.dimension.width*  32767) / g_SHIM_blenders[BlenderId].dimension.width;
            disp_params->out_height = (g_SHIM_viewports[ViewportId].CurrentWindows.output.dimension.height * 32767) / g_SHIM_blenders[BlenderId].dimension.height;

            OSSemPost(g_SHIM_viewports[ViewportId].viewport_sem);
        }

    }
    else
    {
        *status = 0;
    }

    VIDEODECODER_DBG(FEATURE_VIDEODECODER,SHIM_LOG_INTERFACE_EXIT,"Video running status : %d",*status);
}

#if defined(SHIM_ENABLE_DAI_SDK_SWTSP) || defined(SHIM_ENABLE_DAI_SDK_SWESP)
static bool SHIMIsNewFramePresentedEvent(DEVICE_NO decoder, int events)
{
    bool isframepresentedevent = FALSE;

    /* In DMT6 platforms, PARAMETER_CHANGE not received when going from good
     * service to unauthorised service and back to good service resulting in
     * blank (FRAME_PRESENTED dropped by this logic). So this logic is disabled
     * in these platforms by enabling below define.
     */
#if !defined(SHIM_CONFIG_ALLOW_FRAME_PRESENT_BEFORE_PARAMS_UPDATE)
    if(XCIsLiveSubstitutionAvailable(gVideoDecoder[decoder].xconnection))
    {
        if(((events & VIDEO_DECODER_EVENT_FRAME_PRESENTED) && ((gVideoDecoder[decoder].bIsVideoParameterChanged)
            || (events & VIDEO_DECODER_EVENT_PARAMETER_CHANGE))))
        {
            isframepresentedevent = TRUE;
        }
    }
    else
#endif /* !defined(SHIM_CONFIG_ALLOW_FRAME_PRESENT_BEFORE_PARAMS_UPDATE) */
    {
        if(events & VIDEO_DECODER_EVENT_FRAME_PRESENTED)
        {
            isframepresentedevent = TRUE;
        }
    }

    return isframepresentedevent;
}
#endif /* defined(SHIM_ENABLE_DAI_SDK_SWTSP) || defined(SHIM_ENABLE_DAI_SDK_SWESP) */

#ifdef FEATURE_DAI_SDK
/******************************************************************************
 * Function:       SHIM_PostClockPrimedToCore
 * Inputs:         DEVICE_NO .
 * Ouputs:         None
 * Returns:        None
 * Description:    This function will post Clock Primednotification to core
 ******************************************************************************/
void SHIM_PostClockPrimedToCore(DEVICE_NO decoder)
{
    OS_STATUS                 osStatus      = OS_NO_ERR;
    HDI_PL_CLOCK_PRIMED_XT    ClockPrimedPl = {0};

    ClockPrimedPl.xconnection = gVideoDecoder[decoder].xconnection;

    osStatus = OSQPostToCore(HDI_EV_CLOCK_PRIMED_XT,&ClockPrimedPl, sizeof(ClockPrimedPl));

    if (osStatus != OS_NO_ERR)
    {
        CLOCKSYNC_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"OSQPostToCore returned error. retval = %d",osStatus);
    }
}
#endif/*FEATURE_DAI_SDK */

