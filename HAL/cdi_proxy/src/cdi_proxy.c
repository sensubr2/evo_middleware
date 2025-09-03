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
*  Project Name        :    CMA-P
*  Task/Module Name    :    Stream Manager
*  File Name           :    cdi_proxy.c
*  Author              :    Nigel Rudgley
*  Creation Date       :    May 2005
*
*  Description         :    SMP CDI-proxy interface entry point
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
CQ=>879299:Enhancments required to Support Issue 15 drivers -v1.30
CQ=>ULive00981777-compilation compatible for latest CDI includes v1.31
CQ=>ULive01149800 - Support for auto activating the events for specific devices v1.32
CQ=>ULive01146598 - [IL] : In reverse trick mode of RB content Iframe trick mode is observed for SD contents. v1.32
CQ=>ULive01708823 - [OTT] [STRESS] STB hangs after channel change stress CI_0004
CQ=>ULive01506569-Transcoding support in CDI Proxy CI_006
CQ=>ULive01749427 -   Implementation of CDI issue 20 changes CI_008
CQ=>ULive02093322 -   Cdi Issue 21 changes for audio setup CI_009
CQ=>ULive02249862 - Video decoder capabilities v5 support needed CI_0010

*/



/*****************************************************************************
 *  INCLUDES                                                                 *
 *****************************************************************************/
#include "cdi_proxy_priv.h"

#undef  DBG_MSG_ON
#define DBG_ERR_ON
#define DBG_ASSERT_ON
#undef DBG_IOCTL_ON

#include "hdidebug.h"

/*****************************************************************************
 *  TYPEDEFS AND MACROS                                                      *
 *****************************************************************************/

//#define DBG_MSG(x) { printf x; }
//#define DBG_ERR(x) { printf x; }

/*****************************************************************************
 *  GLOBAL VARIABLES                                                         *
 *****************************************************************************/
static int GlobalTtmlFD;
/*****************************************************************************
 *  FILE GLOBAL VARIABLES                                                    *
 *****************************************************************************/
static ULONG TaskCDI_ProxyStack[CDI_PROXY_STACK_SIZE / 4];
static sem_t cdip_sem;
static unsigned long uniqid = 0;

static smp_cdip_device_t cdip_devices[CDIP_MAX_DEVICES];
static sem_t cdip_pollWaitSem;
static int cdi_read_fd=-1;
static int cdi_write_fd=-1;

AudioDecoderCapsEx audioCaps= {0};
VideoDecoderCapsEx videoCaps = {0};
VideoEncoderCapsEx videoenccaps = { 0 };
AudioEncoderCapsEx audioenccaps = { 0 };
MuxerCapsEx       muxercaps = { 0 };
TranscodeOutputCapsEx transoutputcaps = { 0 };
#ifdef FEATURE_USB_CAM
DVBCIControllerCapsEx Dvbcicontrollercaps = {0};
#endif
#if (SHIM_CONFIG_CDI_ISSUE > CDI_ISSUE_6)
ClockSyncCapsEx clocksyncCaps = {0};
#endif
DemuxRemuxCaps dmxrmxcaps = { 0 };


#ifdef CDI_ISSUE_10_SUPPORT
VideoDecoderEncodedFormatCaps videoEncodedFmtCaps[MAX_ENCODING_FORMATS];
#endif

/*****************************************************************************
 *  Funtion Prototypes                                                       *
 *****************************************************************************/
int getDeviceCaps(int devIndex, uint32_t version, int devCapsIoctl, DEVICE_TYPE devType, void** caps);
void iCDIP_SetTtmlFd (int fd);
int iCDIP_GetTtmlFd (void);


/* This is a simple hash key generating function, which generates a hash key
    for every key passed.*/
static unsigned int CDIP_hash(const char *key)
{
    unsigned int idx = 0;
    /* Parse the string which is passed and update index with there decimalvalue of each character. */
    while (*key != '\0')
    {
        idx=(idx<<3)+(*key++ - '0');
    }

    /* This is just to generate a unique value. */
    idx += (idx<<3);
    idx ^= (idx>>11);
    idx += (idx<<15);

    DBG_MSG(("CDIP_hash(): device hash: %08x\n", idx));

    return (idx);/* Return the generated key value. */
}

/* CDI-Proxy is implemented with fifo mechanisum where the poll in the task will be waked-up, when
    ever there are specific request coming to the device. This is just a single byte read right fifo. */
static int CDIP_CreateFifo()
{
    int res = 0;
    int file_id=0;

    char CDIP_file_name[32] = "/fifo/cdi_proxy_fifo";
    /* create fifo */
    while ((res = mkfifo(CDIP_file_name, (mode_t)(S_IWUSR | S_IRUSR | S_IWGRP | S_IRGRP)) < 0)
        && (errno == EEXIST))  /* while it fails because of existing file */
    {
        file_id++;
        /* create new file name */
        sprintf(CDIP_file_name, "%s%d", "/mnt/cdi_proxy", file_id);
    }
    /* Open Fifo in read only mode the returned file descriptor descriptor */
    cdi_read_fd = open(CDIP_file_name, O_RDONLY | O_NONBLOCK);
    /*chek whether fifo opened succesfully if not then return error. */
    if (cdi_read_fd  == -1)
    {
        DBG_ERR(("cdi_proxy open for read failed: %d", errno));
        return -1;
    }
    res = fcntl(cdi_read_fd, F_SETFL, O_RDONLY); /* remove the o_nonblock flag */
    if (res < 0)
    {
        DBG_ERR(("cdi_proxy changing file operration from read to blocking failed: %d", errno));
        return -1;
    }
    /* Open same fifo in write mode. */
    cdi_write_fd = open(CDIP_file_name, O_WRONLY | O_NONBLOCK);
    if (cdi_write_fd == -1)
    {
        DBG_ERR(("cdi_proxy open for write failed: %d", errno));
        return -1;
    }
    res = fcntl(cdi_write_fd, F_SETFL, O_WRONLY); /* remove the o_nonblock flag */
    if (res < 0)
    {
        DBG_ERR(("cdi_proxy changing file operration from read to blocking failed: %d", errno));
        return -1;
    }
    DBG_MSG(("CDIP_CreateFifo: FIFO Created sucessfully in read write mode\n"));
    return 1;/* Return success since fifo created sucessfully. */
}

/* ========================================================================= *
 *                          *** GLOBAL FUNCTIONS ***                         */

/* ------------------------------------------------------------------------- *
 *                         *** Initialise module ***                         */
void CDIP_Init(void)
{
    int i;
    int j;
    UBYTE os_err;

    DBG_MSG(("CDIP_Init: function Enter\n"));
    /* Reset everything before we start */
    memset(cdip_devices,0,sizeof(cdip_devices));

    for (i=0; i<CDIP_MAX_DEVICES; i++)
    {
        cdip_devices[i].fd = -1;
        for (j=0; j<CDIP_MAX_CLIENTS; j++)
        {
            cdip_devices[i].clients[j].used = 0;
            cdip_devices[i].clients[j].event_mask = 0;
            cdip_devices[i].clients[j].getEventRequest = FALSE;
        }
    }
    /* Create fifo to process request which are coming to the CDI-Proxy. */
    if(CDIP_CreateFifo() == -1)
    {
        DBG_ERR(("Create FIFO is failing CDI-Proxy is stopped\n"));
        DBG_ASSERT(0);
    }
    /* Create a new semaphore which will be used in cdi-proxy for handling the
        requests. */
    sem_init(&cdip_sem, 0, CDIP_SEM_INIT);

    /*This semaphore is created to use for synchronisation between POLL and CleanEvent function. */
    sem_init(&cdip_pollWaitSem, 0, CDIP_SEM_INIT);

    /*Tthis is to make the semaphore not available. */
    sem_wait(&cdip_pollWaitSem);

    /* Create a new task for handling the device event state notification to the client. */
    if((os_err = (UBYTE)OSAddTask(CDIProxyTask, 16/* CDI_PROXY_PRIORITY */, TaskCDI_ProxyStack, CDI_PROXY_STACK_SIZE)) != OS_NO_ERR)
    {
        DBG_ERR(("SFE - can't create CDIProxyTask thread errno = %d\n" ,os_err));
    }
    DBG_MSG(("CDIP_Init Function Exit\n"));
}

/*******************************************************************************
 *
 *  Function Name : getDeviceCaps
 *  Description   : This functionm caches the CAPS of the particular device
 *
 *  Parameters    : devIndex : the device whose capabilities needs to be cached
 *                : version    : the version supported by the device
                  : devCapsIoctl : the Device Capability IOCTL
 *                : devType : type of the device of which we need to get caps
 *  Returns       : void*
 ******************************************************************************/
int getDeviceCaps(int devIndex,
                                 uint32_t version,
                                 int devCapsIoctl,
                                 DEVICE_TYPE devType,
                                 void** caps)
{

    bool ioctlIsssuePossible = TRUE;
    int retVal = CDIP_OK;
#ifdef CDI_ISSUE_10_SUPPORT
    VideoDecoderCapsV3* v3Caps = NULL;
    VideoDecoderCapsV4* v4Caps = NULL;
    VideoDecoderCapsV5* v5Caps = NULL;
#endif

    if( DEVICE_AUDIO_DECODER == devType)
    {
        audioCaps.version = version;
        if(AUDIO_DECODER_CAP_V0 == version)
        {
            audioCaps.capabilitySize = sizeof(AudioDecoderCapsV0);
            audioCaps.capability = malloc(sizeof(AudioDecoderCapsV0));
        }
        else if(AUDIO_DECODER_CAP_V1 == version)
        {
            audioCaps.capabilitySize = sizeof(AudioDecoderCapsV1);
            audioCaps.capability = malloc(sizeof(AudioDecoderCapsV1));
        }
        else if(AUDIO_DECODER_CAP_V2 == version)
        {
            audioCaps.capabilitySize = sizeof(AudioDecoderCapsV2);
            audioCaps.capability = malloc(sizeof(AudioDecoderCapsV2));
        }
#ifdef CDI_ISSUE_10_SUPPORT
        else if(AUDIO_DECODER_CAP_V3 == version)
        {
            audioCaps.capabilitySize = sizeof(AudioDecoderCapsV3);
            audioCaps.capability = malloc(sizeof(AudioDecoderCapsV3));
        }
#endif

        else if(AUDIO_DECODER_CAP_V4 == version)
        {
            audioCaps.capabilitySize = sizeof(AudioDecoderCapsV4);
            audioCaps.capability = malloc(sizeof(AudioDecoderCapsV4));
        }
        else if(AUDIO_DECODER_CAP_V5 == version)
        {
            audioCaps.capabilitySize = sizeof(AudioDecoderCapsV5);
            audioCaps.capability = malloc(sizeof(AudioDecoderCapsV5));
        }

        else
        {
            ioctlIsssuePossible = FALSE;
            DBG_ERR(("Invalid audio version type requested\n"));
            retVal = CDIP_NOT_OK;
        }
        if(TRUE == ioctlIsssuePossible)
        {
            if (iCDIP_ioctl(devIndex, devCapsIoctl, &audioCaps) >= 0)
            {
                *caps = (void *)&audioCaps;
            }
            else
            {
                DBG_ERR(("iCDIP_ioctl failed while reading AUDIO decoder device capabilities\n"));
            }
        }
    }
    else if(DEVICE_VIDEO_DECODER == devType)
    {
        videoCaps.version = version;
#ifdef CDI_ISSUE_10_SUPPORT
        if(VIDEO_DECODER_CAP_V5 == version)
        {
            videoCaps.capabilitySize = sizeof(VideoDecoderCapsV5);
            videoCaps.capability = malloc(sizeof(VideoDecoderCapsV5));
        }
        else if(VIDEO_DECODER_CAP_V4 == version)
        {
            videoCaps.capabilitySize = sizeof(VideoDecoderCapsV4);
            videoCaps.capability = malloc(sizeof(VideoDecoderCapsV4));
        }
        else if(VIDEO_DECODER_CAP_V3== version)
        {
            videoCaps.capabilitySize = sizeof(VideoDecoderCapsV3);
            videoCaps.capability = malloc(sizeof(VideoDecoderCapsV3));
        }
        else

#endif
        {
            if(VIDEO_DECODER_CAP_V0 == version)
            {
                videoCaps.capabilitySize = sizeof(VideoDecoderCapsV0);
                videoCaps.capability = malloc(sizeof(VideoDecoderCapsV0));
            }
            else if(VIDEO_DECODER_CAP_V1 == version)
            {
                videoCaps.capabilitySize = sizeof(VideoDecoderCapsV1);
                videoCaps.capability = malloc(sizeof(VideoDecoderCapsV1));
            }
            else if(VIDEO_DECODER_CAP_V2 == version)
            {
                videoCaps.capabilitySize = sizeof(VideoDecoderCapsV2);
                videoCaps.capability = malloc(sizeof(VideoDecoderCapsV2));
            }
            else
            {
                ioctlIsssuePossible = FALSE;
                DBG_ERR(("Invalid video version type requested\n"));
                retVal = CDIP_NOT_OK;
            }
        }

        if(TRUE == ioctlIsssuePossible)
        {
            iCDIP_ioctl(devIndex, devCapsIoctl, &videoCaps);

#ifdef CDI_ISSUE_10_SUPPORT
            if(version==VIDEO_DECODER_CAP_V5)
            {
                v5Caps = (VideoDecoderCapsV5*)(videoCaps.capability);
                if (v5Caps->encodedFormats & VIDEO_DECODER_ENCODED_FORMAT_MPEG1)
                {
                    videoEncodedFmtCaps[FORMAT_MPEG1].encodedFormat = VIDEO_DECODER_ENCODED_FORMAT_MPEG1;
                    iCDIP_ioctl(devIndex, VIDEO_DECODER_GET_ENCODED_FORMAT_CAPS, &videoEncodedFmtCaps[FORMAT_MPEG1]);
                }

                if (v5Caps->encodedFormats & VIDEO_DECODER_ENCODED_FORMAT_MPEG2)
                {
                    videoEncodedFmtCaps[FORMAT_MPEG2].encodedFormat = VIDEO_DECODER_ENCODED_FORMAT_MPEG2;
                    iCDIP_ioctl(devIndex, VIDEO_DECODER_GET_ENCODED_FORMAT_CAPS, &videoEncodedFmtCaps[FORMAT_MPEG2]);
                }

                if (v5Caps->encodedFormats & VIDEO_DECODER_ENCODED_FORMAT_MPEG4_AVC)
                {
                    videoEncodedFmtCaps[FORMAT_MPEG4_AVC].encodedFormat = VIDEO_DECODER_ENCODED_FORMAT_MPEG4_AVC;
                    iCDIP_ioctl(devIndex, VIDEO_DECODER_GET_ENCODED_FORMAT_CAPS, &videoEncodedFmtCaps[FORMAT_MPEG4_AVC]);
                }

                if (v5Caps->encodedFormats & VIDEO_DECODER_ENCODED_FORMAT_VC1)
                {
                    videoEncodedFmtCaps[FORMAT_VC1].encodedFormat = VIDEO_DECODER_ENCODED_FORMAT_VC1;
                    iCDIP_ioctl(devIndex, VIDEO_DECODER_GET_ENCODED_FORMAT_CAPS, &videoEncodedFmtCaps[FORMAT_VC1]);
                }


                if (v5Caps->encodedFormats & VIDEO_DECODER_ENCODED_FORMAT_YUV422)
                {
                    videoEncodedFmtCaps[FORMAT_YUV422].encodedFormat = VIDEO_DECODER_ENCODED_FORMAT_YUV422;
                    iCDIP_ioctl(devIndex, VIDEO_DECODER_GET_ENCODED_FORMAT_CAPS, &videoEncodedFmtCaps[FORMAT_YUV422]);
                }
                if (v5Caps->encodedFormats & VIDEO_DECODER_ENCODED_FORMAT_YUV420)
                {
                    videoEncodedFmtCaps[FORMAT_YUV420].encodedFormat = VIDEO_DECODER_ENCODED_FORMAT_YUV420;
                    iCDIP_ioctl(devIndex, VIDEO_DECODER_GET_ENCODED_FORMAT_CAPS, &videoEncodedFmtCaps[FORMAT_YUV420]);
                }
                if(v5Caps->encodedFormats & VIDEO_DECODER_ENCODED_FORMAT_MPEGH_HEVC)
                {
                    videoEncodedFmtCaps[FORMAT_MPEGH_AVC].encodedFormat = VIDEO_DECODER_ENCODED_FORMAT_MPEGH_HEVC;
                    iCDIP_ioctl(devIndex, VIDEO_DECODER_GET_ENCODED_FORMAT_CAPS, &videoEncodedFmtCaps[FORMAT_MPEGH_AVC]);
                }
            }
            else if(version==VIDEO_DECODER_CAP_V4)
            {
                v4Caps = (VideoDecoderCapsV4*)(videoCaps.capability);
                if (v4Caps->encodedFormats & VIDEO_DECODER_ENCODED_FORMAT_MPEG1)
                {
                    videoEncodedFmtCaps[FORMAT_MPEG1].encodedFormat = VIDEO_DECODER_ENCODED_FORMAT_MPEG1;
                    iCDIP_ioctl(devIndex, VIDEO_DECODER_GET_ENCODED_FORMAT_CAPS, &videoEncodedFmtCaps[FORMAT_MPEG1]);
                }

                if (v4Caps->encodedFormats & VIDEO_DECODER_ENCODED_FORMAT_MPEG2)
                {
                    videoEncodedFmtCaps[FORMAT_MPEG2].encodedFormat = VIDEO_DECODER_ENCODED_FORMAT_MPEG2;
                    iCDIP_ioctl(devIndex, VIDEO_DECODER_GET_ENCODED_FORMAT_CAPS, &videoEncodedFmtCaps[FORMAT_MPEG2]);
                }

                if (v4Caps->encodedFormats & VIDEO_DECODER_ENCODED_FORMAT_MPEG4_AVC)
                {
                    videoEncodedFmtCaps[FORMAT_MPEG4_AVC].encodedFormat = VIDEO_DECODER_ENCODED_FORMAT_MPEG4_AVC;
                    iCDIP_ioctl(devIndex, VIDEO_DECODER_GET_ENCODED_FORMAT_CAPS, &videoEncodedFmtCaps[FORMAT_MPEG4_AVC]);
                }

                if (v4Caps->encodedFormats & VIDEO_DECODER_ENCODED_FORMAT_VC1)
                {
                    videoEncodedFmtCaps[FORMAT_VC1].encodedFormat = VIDEO_DECODER_ENCODED_FORMAT_VC1;
                    iCDIP_ioctl(devIndex, VIDEO_DECODER_GET_ENCODED_FORMAT_CAPS, &videoEncodedFmtCaps[FORMAT_VC1]);
                }


                if (v4Caps->encodedFormats & VIDEO_DECODER_ENCODED_FORMAT_YUV422)
                {
                    videoEncodedFmtCaps[FORMAT_YUV422].encodedFormat = VIDEO_DECODER_ENCODED_FORMAT_YUV422;
                    iCDIP_ioctl(devIndex, VIDEO_DECODER_GET_ENCODED_FORMAT_CAPS, &videoEncodedFmtCaps[FORMAT_YUV422]);
                }


                if (v4Caps->encodedFormats & VIDEO_DECODER_ENCODED_FORMAT_YUV420)
                {
                    videoEncodedFmtCaps[FORMAT_YUV420].encodedFormat = VIDEO_DECODER_ENCODED_FORMAT_YUV420;
                    iCDIP_ioctl(devIndex, VIDEO_DECODER_GET_ENCODED_FORMAT_CAPS, &videoEncodedFmtCaps[FORMAT_YUV420]);
                }
                if(v4Caps->encodedFormats & VIDEO_DECODER_ENCODED_FORMAT_MPEGH_HEVC)
                {
                    videoEncodedFmtCaps[FORMAT_MPEGH_AVC].encodedFormat = VIDEO_DECODER_ENCODED_FORMAT_MPEGH_HEVC;
                    iCDIP_ioctl(devIndex, VIDEO_DECODER_GET_ENCODED_FORMAT_CAPS, &videoEncodedFmtCaps[FORMAT_MPEGH_AVC]);
                }
            }
            else if(version==VIDEO_DECODER_CAP_V3)
            {

                v3Caps = (VideoDecoderCapsV3*)(videoCaps.capability);
                if (v3Caps->encodedFormats & VIDEO_DECODER_ENCODED_FORMAT_MPEG1)
                {
                    videoEncodedFmtCaps[FORMAT_MPEG1].encodedFormat = VIDEO_DECODER_ENCODED_FORMAT_MPEG1;
                    iCDIP_ioctl(devIndex, VIDEO_DECODER_GET_ENCODED_FORMAT_CAPS, &videoEncodedFmtCaps[FORMAT_MPEG1]);
                }

                if (v3Caps->encodedFormats & VIDEO_DECODER_ENCODED_FORMAT_MPEG2)
                {
                    videoEncodedFmtCaps[FORMAT_MPEG2].encodedFormat = VIDEO_DECODER_ENCODED_FORMAT_MPEG2;
                    iCDIP_ioctl(devIndex, VIDEO_DECODER_GET_ENCODED_FORMAT_CAPS, &videoEncodedFmtCaps[FORMAT_MPEG2]);
                }

                if (v3Caps->encodedFormats & VIDEO_DECODER_ENCODED_FORMAT_MPEG4_AVC)
                {
                    videoEncodedFmtCaps[FORMAT_MPEG4_AVC].encodedFormat = VIDEO_DECODER_ENCODED_FORMAT_MPEG4_AVC;
                    iCDIP_ioctl(devIndex, VIDEO_DECODER_GET_ENCODED_FORMAT_CAPS, &videoEncodedFmtCaps[FORMAT_MPEG4_AVC]);
                }

                if (v3Caps->encodedFormats & VIDEO_DECODER_ENCODED_FORMAT_VC1)
                {
                    videoEncodedFmtCaps[FORMAT_VC1].encodedFormat = VIDEO_DECODER_ENCODED_FORMAT_VC1;
                    iCDIP_ioctl(devIndex, VIDEO_DECODER_GET_ENCODED_FORMAT_CAPS, &videoEncodedFmtCaps[FORMAT_VC1]);
                }


                if (v3Caps->encodedFormats & VIDEO_DECODER_ENCODED_FORMAT_YUV422)
                {
                    videoEncodedFmtCaps[FORMAT_YUV422].encodedFormat = VIDEO_DECODER_ENCODED_FORMAT_YUV422;
                    iCDIP_ioctl(devIndex, VIDEO_DECODER_GET_ENCODED_FORMAT_CAPS, &videoEncodedFmtCaps[FORMAT_YUV422]);
                }


                if (v3Caps->encodedFormats & VIDEO_DECODER_ENCODED_FORMAT_YUV420)
                {
                    videoEncodedFmtCaps[FORMAT_YUV420].encodedFormat = VIDEO_DECODER_ENCODED_FORMAT_YUV420;
                    iCDIP_ioctl(devIndex, VIDEO_DECODER_GET_ENCODED_FORMAT_CAPS, &videoEncodedFmtCaps[FORMAT_YUV420]);
                }
            }



#endif
            *caps = (void *)&videoCaps;
            /* cdip_devices[devIndex].capsInfo = (VideoDecoderCapsEx *)&videoCaps;  */

        }
    }
#if (SHIM_CONFIG_CDI_ISSUE > CDI_ISSUE_6)
    else if ( DEVICE_CLOCK_SYNC == devType )
    {
        clocksyncCaps.version =  version;
        if ( CLOCK_SYNC_CAP_V0 ==  version)
        {
            clocksyncCaps.capability = malloc(sizeof(ClockSyncCapsV0));
            clocksyncCaps.capabilitySize = sizeof(ClockSyncCapsV0);
        }
#if (SHIM_CONFIG_CDI_ISSUE==15)
        else if( CLOCK_SYNC_CAP_V1 == version )
        {
            clocksyncCaps.capability = malloc(sizeof(ClockSyncCapsV1));
            clocksyncCaps.capabilitySize = sizeof(ClockSyncCapsV1);
        }
#endif /* (SHIM_CONFIG_CDI_ISSUE==CDI_ISSUE_15) */
        else
        {
            ioctlIsssuePossible = FALSE;
            DBG_ERR(("Invalid clocksync version type requested\n"));
            retVal = CDIP_NOT_OK;
        }

        if(TRUE == ioctlIsssuePossible)
        {
            if (iCDIP_ioctl(devIndex, devCapsIoctl, &clocksyncCaps) >= 0)
            {
                *caps = (void *)&clocksyncCaps;
            }
            else
            {
                DBG_ERR(("iCDIP_ioctl failed while reading clock sync device capabilities\n"));
            }
        }

    }
#endif /* SHIM_CONFIG_CDI_ISSUE > CDI_ISSUE_6 */
    else if ( DEVICE_DEMUX_REMUX == devType )
    {
        if (iCDIP_ioctl(devIndex, devCapsIoctl, &dmxrmxcaps) >= 0)
        {
            *caps = (void *)&dmxrmxcaps;
        }
        else
        {
            DBG_ERR(("iCDIP_ioctl failed while reading clock sync device capabilities\n"));
        }
    }
    else if ( DEVICE_VIDEO_ENCODER == devType  )
    {

         /*Fill future versions here*/
         if ( VIDEO_ENCODER_CAP_V0 == version )
         {
            videoenccaps .capabilitySize = sizeof(VideoEncoderCapsV0);
         }
         else
         {

            ioctlIsssuePossible = FALSE;
            DBG_ERR(("Invalid video encoder version type requested\n"));
            retVal = CDIP_NOT_OK;
         }

         if ( TRUE == ioctlIsssuePossible )
         {
               videoenccaps .version = version;
               videoenccaps .capability = malloc(videoenccaps .capabilitySize);

              if (iCDIP_ioctl(devIndex, devCapsIoctl, &videoenccaps) >= 0)
              {
                  *caps = (void *)&videoenccaps;
              }
              else
              {
                  DBG_ERR(("iCDIP_ioctl failed while reading video encoding device capabilities\n"));
              }
        }
    }
    else if ( DEVICE_AUDIO_ENCODER == devType  )
    {

         /*Fill future versions here*/
         if ( AUDIO_ENCODER_CAP_V0 == version )
         {
            audioenccaps .capabilitySize = sizeof(AudioEncoderCapsV0);
         }
         else
         {

            ioctlIsssuePossible = FALSE;
            DBG_ERR(("Invalid audio encoder version type requested\n"));
            retVal = CDIP_NOT_OK;
         }

         if ( TRUE == ioctlIsssuePossible )
         {
               audioenccaps .version = version;
               audioenccaps .capability = malloc(audioenccaps .capabilitySize);

              if (iCDIP_ioctl(devIndex, devCapsIoctl, &audioenccaps) >= 0)
              {
                  *caps = (void *)&audioenccaps;
              }
              else
              {
                  DBG_ERR(("iCDIP_ioctl failed while reading audio encoding device capabilities\n"));
              }
        }
    }
    else if ( DEVICE_MUXER == devType  )
    {

         /*Fill future versions here*/
         if ( MUXER_CAP_V0 == version )
         {
            muxercaps.capabilitySize = sizeof(MuxerCapsV0);
         }
         else
         {

            ioctlIsssuePossible = FALSE;
            DBG_ERR(("Invalid muxer version type requested\n"));
            retVal = CDIP_NOT_OK;
         }

         if ( TRUE == ioctlIsssuePossible )
         {
               muxercaps .version = version;
               muxercaps .capability = malloc(muxercaps .capabilitySize);

              if (iCDIP_ioctl(devIndex, devCapsIoctl, &muxercaps) >= 0)
              {
                  *caps = (void *)&muxercaps;
              }
              else
              {
                  DBG_ERR(("iCDIP_ioctl failed while reading muxer device capabilities\n"));
              }
        }
    }
    else if ( DEVICE_TRANSCODE_OUTPUT_BUFFER == devType  )
    {

         /*Fill future versions here*/
         if ( TRANSCODE_OUTPUT_CAP_V0 == version )
         {
            transoutputcaps.capabilitySize = sizeof(TranscodeOutputCapsV0);
         }
         else
         {

            ioctlIsssuePossible = FALSE;
            DBG_ERR(("Invalid transcode output buffer version type requested\n"));
            retVal = CDIP_NOT_OK;
         }

         if ( TRUE == ioctlIsssuePossible )
         {
               transoutputcaps .version = version;
               transoutputcaps .capability = malloc(transoutputcaps .capabilitySize);

              if (iCDIP_ioctl(devIndex, devCapsIoctl, &transoutputcaps) >= 0)
              {
                  *caps = (void *)&transoutputcaps;
              }
              else
              {
                  DBG_ERR(("iCDIP_ioctl failed while reading transcoding output device capabilities\n"));
              }
        }
    }
#ifdef FEATURE_USB_CAM
    else if( DEVICE_DVBCI_CONTROLLER == devType)
    {
         /*Fill future versions here*/
         if (DVBCICONTROLLER_CAP_V1 == version )
         {
            Dvbcicontrollercaps .capabilitySize = sizeof(DVBCIControllerCapsV1);
         }
         else
         {
            ioctlIsssuePossible = FALSE;
            DBG_ERR(("Invalid audio encoder version type requested\n"));
            retVal = CDIP_NOT_OK;
         }

         if ( TRUE == ioctlIsssuePossible )
         {
               Dvbcicontrollercaps .version = version;
               Dvbcicontrollercaps .capability = malloc(Dvbcicontrollercaps.capabilitySize);

              if (iCDIP_ioctl(devIndex, devCapsIoctl, &Dvbcicontrollercaps) >= 0)
              {
                  *caps = (void *)&Dvbcicontrollercaps;
              }
              else
              {
                  DBG_ERR(("iCDIP_ioctl failed while reading audio encoding device capabilities\n"));
              }
        }

    }
#endif
    else
    {
        DBG_ERR(("Invalid dev type:%d for getDeviceCaps\n",devType));
    }


    return retVal;

}


/* ------------------------------------------------------------------------- *
 *                           *** CDIP interface ***                          */



/*******************************************************************************
 *
 *  Function Name : iCDIP_open
 *  Description   : Opens the device and returns an  integer greater than zero
 *                  on success. On failure to open the device zero will be
 *                  returned. Upon success the client can assume the device
 *                  is opened.
 *  Parameters    : pathname : Path to the CDI Device
 *                : flags    : Flags passed onto the open call
 *  Changes       : none
 *  Returns       : int handle, -1 on failure
 ******************************************************************************/
int iCDIP_open (const char *pathname, int flags)
{
    uint32_t hash = 0;
    int d;
    int c;
    int fd;
    bool cont=false;
    int rv=CDIP_NOT_OK;
    int subEvtIoctl = -1;
    int getEvtIoctl = -1;
    int proxyIndex=0;
    int proxyTabSize=0;
    int devVersionIoctl = -1;
    int devCapsIoctl = -1;
    int retVal=CDIP_OK;
    DEVICE_TYPE tempDevtype = DEVICE_UNKNOWN;

    DBG_MSG(("iCDIP_open function called\n"));

    /* Any other request will be blocked till the current request is completed. */
    sem_wait(&cdip_sem);

    /* Get the total number of entries in the table. */
    proxyTabSize = sizeof(proxyDeviceTable)/sizeof(proxy_device_table);

    /* Search through the table to find whether CDI proxy supports for the
        requested device type. */
    for(proxyIndex=0;proxyIndex<proxyTabSize;proxyIndex++)
    {
        /* Check is there any matching entry in the device table.*/
        if(strstr(pathname,proxyDeviceTable[proxyIndex].devName) != NULL)
        {
            DBG_MSG(("There is a matching entry in device proxy tabel for the device = %s \n",proxyDeviceTable[proxyIndex].devName));
            /* Update the subscribe event value which will be used for subscribing for the event. */
            subEvtIoctl = proxyDeviceTable[proxyIndex].devSubEvtIoctl;

            /* Update the get event ioctl value which will be used when ever get event needs to be performed. */
            getEvtIoctl = proxyDeviceTable[proxyIndex].devGetEvtIoctl;
            devVersionIoctl = proxyDeviceTable[proxyIndex].devVersionIoctl;
            devCapsIoctl =  proxyDeviceTable[proxyIndex].devCapsIoctl;
            tempDevtype = proxyDeviceTable[proxyIndex].devType;
            cont = true;
            break;
        }
    }

    /* check whether the matching device is found if not then return with an
    error. i.e. this device is not allowed to open through CDI proxy. */
    if( cont == false )
    {
        DBG_ERR(("ERROR:iCDIP_open: The device is not there in Proxy Device Table Entry:\n\t\t\t Device Name: %s\n",pathname));
        rv= CDIP_NOT_OK;/* return error for this open request. */
    }
    else /* Find already open device if we have one. */
    {
        /* get pathname based id value */
        hash = CDIP_hash(pathname);

        /* try and match from opened devices */
        for (d=0; d<CDIP_MAX_DEVICES; d++)
        {
            /* check whether the requested device type is already opened. if
                it is then don't open the device, just return an handler. */
            if ((cdip_devices[d].fd != -1) &&
            (cdip_devices[d].dev_hash == hash))
            {
                /* If device's name is found i.e. it is already open then just
                    create an handler to the device. */
                for (c=0; c<CDIP_MAX_CLIENTS; c++)
                {
                    if (cdip_devices[d].clients[c].used == 0)
                    {
                        /* ...and found empty slot in client list */
                        cdip_devices[d].clients[c].used = 1;
                        cdip_devices[d].clients[c].events = 0;
                        cdip_devices[d].clients[c].h_device = CONSTRUCT_CDIP_HANDLE(d,c);
                        rv = cdip_devices[d].clients[c].h_device;/* the handler to the device to return back */
                        cdip_devices[d].refs++;
                        DBG_MSG(("iCDIP_open : requested dvice type is already Open:handler value %d client %d\n",d,c));
                        cont = false;
                        d = CDIP_MAX_DEVICES;
                        break;
                    }
                }
                /* If there is no free slot then return with an error response. */
                if (cont == true)
                {
                    /* ...but can't get a free client slot */
                    DBG_ERR(("ERROR:iCDIP_open: no free client slots\n"));
                    rv = CDIP_NOT_OK;
                    cont = false;
                }
                break;
            }
        }
    }

    /* The device is not open, it is a first request to open the device.
        so open a new one. */
    if (cont == true)
    {
        for (d=0; d<CDIP_MAX_DEVICES; d++)
        {
            if (cdip_devices[d].fd == -1)
            {
                break; /* got free device slot */
            }
        }
        /* success? */
        if (d < CDIP_MAX_DEVICES)
        {
            /* open device */
            fd = OPEN(pathname, flags);
            /* success? */
            if (fd != -1)
            {
                /* dev info */
                cdip_devices[d].dev_hash = hash;
                cdip_devices[d].fd = fd;
                cdip_devices[d].oflag = flags;
                cdip_devices[d].refs = 1;
                cdip_devices[d].dev_State = DEVICE_OPEN;/* Set the device state to opened */
                cdip_devices[d].type = tempDevtype;/* Set the Device Type. */
                sem_init(&cdip_devices[d].sem, 0, CDIP_SEM_INIT);
                /* first client */
                cdip_devices[d].clients[0].used = 1;
                c=0;/* Since this is the first Client request. */
                cdip_devices[d].clients[0].h_device = CONSTRUCT_CDIP_HANDLE(d,c);
                cdip_devices[d].subEventIoctl = subEvtIoctl;
                cdip_devices[d].getEventIoctl=getEvtIoctl;
                cdip_devices[d].devCapsIoctl = devCapsIoctl;
                cdip_devices[d].devVersionIoctl = devVersionIoctl;
                rv = cdip_devices[d].clients[0].h_device;
                /* see if the GET Version IOCTL is set ,if yes then get the version info*/
                if(devVersionIoctl != -1)
                {
                    iCDIP_ioctl(d,devVersionIoctl, &cdip_devices[d].versionInfo);
                }
                /* see if the caps Version IOCTL is set,if then get the caps of the device */
                if(devCapsIoctl != -1)
                {
                    retVal = getDeviceCaps(d,
                                         cdip_devices[d].versionInfo,
                                         devCapsIoctl,
                                         cdip_devices[d].type,
                                         &cdip_devices[d].capsInfo);
                    if(CDIP_NOT_OK == retVal)
                    {
                       DBG_ERR(("ERROR:iCDIP_open: failed to get device caps\n"));
                       rv = CDIP_NOT_OK;
                    }
                }

                DBG_MSG(("iCDIP_open: new device %d client %d\n",d,0));
            }
            else
            {
                /* Not able to open the requested device. */
                DBG_ERR(("fERROR:iCDIP_open: failed to open device %s\n", pathname));
                rv = CDIP_NOT_OK;
            }
        }
        else
        {
            /* Current array is full not able to accomodate a new request. */
            DBG_ERR(("ERROR:iCDIP_open: No free device slots\n"));
            rv = CDIP_NOT_OK; /* no */
        }
    }

    if( (DEVICE_SUBTITLE_FIFO==tempDevtype) && (rv == CDIP_NOT_OK) )
    {
	rv = iMDM_DEVICE_OpenTtmlDevice();

	    /* setting fd to a global variable */
	    (void) iCDIP_SetTtmlFd(rv);
    }

    sem_post(&cdip_sem);
    DBG_MSG(("iCDIP_open function returns return value = %d\n",rv));
    return (rv);
}
/*******************************************************************************
 *
 *  Function Name : iCDIP_AddClientIoctCb
 *  Description   : This function allows a client to register a notification function for a specific ioctl
 *                  The registered notification will be invoked whenever other clients invoke the same ioctl.
 *
 *  Parameters    : h_device : handle to CDI device returned by iCDIP_Open()
 *                  requestIoctl :  ioctl that has to be registered
 *                  IoctCb  : Callback for the requested ioctl
 *  Changes       : This will subscribe events with the device.
 *  Returns       : 0 on success, -1 otherwise
 ******************************************************************************/
int iCDIP_AddClientIoctCb(int h_device, int requestIoctl, void * IoctCb )
{
    int           d;
    int           c;
    int idx = 0;

    DBG_MSG(("iCDIP_AddClientIoctCb() : %d\n",requestIoctl));

    /* find device */
    DECONSTRUCT_CDIP_HANDLE(h_device, d, c);

    if ((d>=CDIP_MAX_DEVICES) || (c>=CDIP_MAX_CLIENTS))
    {
        DBG_ERR(("ERROR: iCDIP_AddClientIoctCb() Unnregistered device\n"));
        return CDIP_NOT_OK;
    }
    else
    {
        /* If the handler is freed then the file descriptor will not be in use .*/
        if ( (cdip_devices[d].clients[c].used == 0) || ( cdip_devices[d].fd == -1 ) )
        {
            DBG_ERR(("ERROR: iCDIP_AddClientIoctCb: Invalid Client Request\n"));
            return CDIP_NOT_OK;
        }
        for (idx = 0;idx< MAX_IOCTLS_REGISTERED;idx++)
        {
            if ( ( cdip_devices[d].ntyClientIoctls [c].ioctl_reqd[idx] == 0 ) \
                && ( cdip_devices[d].ntyClientIoctls [c].notify_ioctl_request[idx] == NULL ) )
            {
                /*New Client*/
                DBG_MSG(("iCDIP_AddClientIoctCb : Registering callback for ioctl : %d\n",requestIoctl));
                cdip_devices[d].ntyClientIoctls [c].ioctl_reqd[idx] = requestIoctl;
                cdip_devices[d].ntyClientIoctls [c].notify_ioctl_request[idx]    = IoctCb;
                break;
            }
        }

        if (MAX_IOCTLS_REGISTERED == idx )
        {
            DBG_ERR(("ERROR: iCDIP_AddClientIoctCb: No space left for registering ioctl notification\n"));
            return CDIP_NOT_OK;
        }
    }

    return CDIP_OK;
}
/*******************************************************************************
 *
 *  Function Name : iCDIP_RemoveClientIoctCb
 *  Description   : This function allows a client to de-register the notification function earlier registered
 *  Parameters    : h_device : handle to CDI device returned by iCDIP_Open()
 *                  requestIoctl :  ioctl  that is to be unsubscribed
 *  Changes       : This will un-subscribe events with the device.
 *  Returns       : 0 on success, -1 otherwise
 ******************************************************************************/
int iCDIP_RemoveClientIoctCb (int h_device, int requestIoctl )
{
    int           d;
    int           c;
    int idx =0;

    DBG_MSG(("iCDIP_RemoveClientIoctCb() : %d\n",requestIoctl));

    /* find device */
    DECONSTRUCT_CDIP_HANDLE(h_device, d, c);

    if ((d>=CDIP_MAX_DEVICES) || (c>=CDIP_MAX_CLIENTS))
    {
        DBG_ERR(("ERROR: iCDIP_RemoveClientIoctCb() Event requested for an unregistered device\n"));
        return CDIP_NOT_OK;
    }
    else
    {
        /* If the handler is freed then the file descriptor will not be in use .*/
        if ( (cdip_devices[d].clients[c].used == 0) || ( cdip_devices[d].fd == -1 ) )
        {
            DBG_ERR(("ERROR: iCDIP_RemoveClientIoctCb: Invalid Client Request\n"));
            return CDIP_NOT_OK;
        }
        for (idx = 0;idx< MAX_IOCTLS_REGISTERED;idx++)
        {
            if (  cdip_devices[d].ntyClientIoctls [c].ioctl_reqd[idx] == requestIoctl )
            {
                /*New Client*/
                DBG_MSG(("iCDIP_RemoveClientIoctCb : Un-registering callback for ioctl : %d\n",requestIoctl));
                cdip_devices[d].ntyClientIoctls [c].ioctl_reqd [idx]= 0;
                cdip_devices[d].ntyClientIoctls [c].notify_ioctl_request[idx] = NULL;
                break;
            }
        }
        if (MAX_IOCTLS_REGISTERED == idx )
        {
            DBG_ERR(("ERROR: iCDIP_RemoveClientIoctCb() No matching ioctl registered\n"));
            return CDIP_NOT_OK;
        }

    }
    return CDIP_OK;

}
void iCDIP_SetTtmlFd (int fd)
{
    GlobalTtmlFD = fd;
    DBG_MSG(("iCDIP_SetTtmlFd : fd: %d GlobalTtmlFD %d\n",fd,GlobalTtmlFD));
}
int iCDIP_GetTtmlFd (void)
{
    DBG_MSG(("iCDIP_GetTtmlFd : GlobalTtmlFD %d\n",GlobalTtmlFD));
    return GlobalTtmlFD;
}

/* ------------------------------------------------------------------------- *
 *                      *** Hook on device_monitor.c ***                     */


/*******************************************************************************
 *
 *  Function Name : iCDIP_ResetEvent
 *  Description   : Resets the specific event for a CDIP device.
 *  Parameters    : h_device
                   event_to_reset  : Events that needs to be cleared
 *  Changes       : none
 *  Returns       : CDIP_OK on success, CDIP_NOT_OK otherwise
 *
 ******************************************************************************/
int iCDIP_ResetEvent(int h_device, int event_to_reset)
{
    int           d;
    int           c;

    DBG_MSG(("CDIP_ActivateMonitor()\n"));

    /* find device */
    DECONSTRUCT_CDIP_HANDLE(h_device, d, c);

    DBG_MSG(("h_device 0x%08x d %d c %d\n",h_device,d,c));

    /* Check whether the handle is valid which should be genearted by CDI-Proxy. */
    if ((d>=CDIP_MAX_DEVICES) || (c>=CDIP_MAX_CLIENTS))
    {
        DBG_ERR(("ERROR: CDIP_ActivateMonitor() Event requested for an unregistered device\n"));
        return CDIP_NOT_OK;
    }

    /* If the handler is freed then the file descriptor will not be in use .*/
    if ( (cdip_devices[d].clients[c].used == 0) || ( cdip_devices[d].fd == -1 ) )
    {
        DBG_ERR(("ERROR: iCDIP_ActivateMonitor: Invalid Client Request\n"));
        return CDIP_NOT_OK;
    }

    sem_wait(&cdip_sem);
    /* Reset the event so in the event mask for the specific client */

    cdip_devices[d].clients[c].event_mask = cdip_devices[d].clients[c].event_mask & (~event_to_reset);

    sem_post(&cdip_sem);

    return CDIP_OK; /* return success response. */

}

/*******************************************************************************
 *
 *  Function Name : CDIP_ActivateMonitor
 *  Description   : Handles any events for a CDIP device. if there is an event it will be
 *                notified by calling the registered function.
 *  Parameters    : h_device
 *  Changes       : none
 *  Returns       : CDIP_OK on success, CDIP_NOT_OK otherwise
 *
 ******************************************************************************/
int iCDIP_ActivateMonitor(int h_device)
{
    int           d;
    int           c;

    DBG_MSG(("CDIP_ActivateMonitor()\n"));

    /* find device */
    DECONSTRUCT_CDIP_HANDLE(h_device, d, c);

    DBG_MSG(("h_device 0x%08x d %d c %d\n",h_device,d,c));

    /* Check whether the handle is valid which should be genearted by CDI-Proxy. */
    if ((d>=CDIP_MAX_DEVICES) || (c>=CDIP_MAX_CLIENTS))
    {
        DBG_ERR(("ERROR: CDIP_ActivateMonitor() Event requested for an unregistered device\n"));
        return CDIP_NOT_OK;
    }
    else
    {
        /* If the handler is freed then the file descriptor will not be in use .*/
        if ( (cdip_devices[d].clients[c].used == 0) || ( cdip_devices[d].fd == -1 ) )
        {
            DBG_ERR(("ERROR: iCDIP_ActivateMonitor: Invalid Client Request\n"));
            return CDIP_NOT_OK;
        }

        sem_wait(&cdip_sem);
        /* Check is there any event in the event mask, if so then call the callabck function
            registered with the CDI-Proxy. */
        if(cdip_devices[d].clients[c].event_mask != 0)
        {
            DBG_MSG(("iCDIP_ActivateMonitor: There are some events which needs to be notified to the client\n"));
            /* Got some events notify the client about the Event Information.*/
            if (cdip_devices[d].clients[c].handler != NULL)
            {
                cdip_devices[d].clients[c].handler(cdip_devices[d].clients[c].h_device,cdip_devices[d].clients[c].p_user_data,cdip_devices[d].clients[c].event_mask);
            }
        }
         /*if event mask is zero then set the getEventRequest variable. */
        DBG_MSG(("iCDIP_ActivateMonitor: There are no events Registering the request for events\n"));
        cdip_devices[d].clients[c].getEventRequest = TRUE;
        cdip_devices[d].clients[c].event_mask = 0;/* Reset the evnt list. */

        sem_post(&cdip_sem);

        return CDIP_OK; /* return success response. */
    }

    return CDIP_NOT_OK; /* this is just to avoid warning this should not happen. */
}

/*******************************************************************************
 *
 *  Function Name : CDIP_DeActivateMonitor
 *  Description   : This will allow client to unregister for events which was registered through
 *                iCDIP_ActivateMonitor.
 *  Parameters    : h_device
 *  Changes       : This will disable calling of the handler registered when there is event information,
 *  Returns       : CDIP_OK on success, CDIP_NOT_OK otherwise
 *
 ******************************************************************************/
int iCDIP_DeActivateMonitor(int h_device)
{
    int           d;
    int           c;

    DBG_MSG(("CDIP_DeActivateMonitor()\n"));

    /* find device */
    DECONSTRUCT_CDIP_HANDLE(h_device, d, c);

    DBG_MSG(("CDIP_DeActivateMonitor: h_device 0x%08x d %d c %d\n",h_device,d,c));

    /* Check whether the handle is valid which should be genearted by CDI-Proxy. */
    if ((d>=CDIP_MAX_DEVICES) || (c>=CDIP_MAX_CLIENTS))
    {
        DBG_ERR(("ERROR: CDIP_DeActivateMonitor() Event requested for an unregistered device\n"));
        return CDIP_NOT_OK;
    }
    else
    {
        /* If the handler is freed then the file descriptor will not be in use .*/
        if ( (cdip_devices[d].clients[c].used == 0) || ( cdip_devices[d].fd == -1 ) )
        {
            DBG_ERR(("ERROR: CDIP_DeActivateMonitor: Invalid Client Request\n"));
            return CDIP_NOT_OK;
        }

        DBG_MSG(("iCDIP_DeActivateMonitor: Unregistering for event notification\n"));

        sem_wait(&cdip_sem);

        cdip_devices[d].clients[c].getEventRequest = FALSE;

        sem_post(&cdip_sem);

        return CDIP_OK; /* return success response. */
    }

    return CDIP_NOT_OK; /* this is just to avoid warning this should not happen. */
}

/*******************************************************************************
 *
 *  Function Name : iCDIP_CleanEvents
 *  Description   : This will call the get events ioctl and checks whether is there any event, if it present
 *                  then if any client  has requested for event it will be notified, apart from the current calling
 *             client, for the called client it will returned through parameter.
 *  Parameters    : h_device : handle to CDI device returned by iCDIP_Open()
 *                *events : This will be updated with event information.
 *  Changes       : none
 *  Returns       : 0 on success, -1 otherwise
 ******************************************************************************/
int iCDIP_CleanEvents(int h_device,int *events)
{
    int d=0;
    int c=0;
    UBYTE postToFIFO[1];

    /* find device */
    DECONSTRUCT_CDIP_HANDLE(h_device, d, c);

    DBG_MSG((" iCDIP_CleanEvents h_device 0x%08x d %d c %d\n",h_device,d,c));

    /* Check whether the handle is valid */
    if ((d>=CDIP_MAX_DEVICES) || (c>=CDIP_MAX_CLIENTS))
    {
        DBG_ERR(("ERROR: iCDIP_CleanEvents() Event requested for an unregistered device\n"));
        return CDIP_NOT_OK;
    }
    else
    {
        /* If the handler is freed then the file descriptor will not be in use .*/
        if ( (cdip_devices[d].clients[c].used == 0) || ( cdip_devices[d].fd == -1 ) )
        {
            DBG_ERR(("ERROR: iCDIP_CleanEvents() Invalid Client Request  | Device is not in use \n"));
            return CDIP_NOT_OK;
        }

        /* The intension of doing it here is to avoid the device events getting read from the device. */
        /* Post to the fifio that new request has come .*/
        {
            DBG_MSG(("iCDIP_OPEN: POSTING to the message queue\n"));
            /* Post 0x11 to the message queue so that POLL will understand it is
                releasing the semaphore. */
            memset(postToFIFO,0x11,sizeof(postToFIFO));
            /* write data in to FIFO */
            write(cdi_write_fd,postToFIFO,sizeof(postToFIFO));
        }
        /* Lock on semaphore before perfoming any operation on the device. */
        sem_wait(&cdip_sem);

        /* wait for this semaphore. */
        sem_wait(&cdip_pollWaitSem);

        cdip_devices[d].clients[c].getEventRequest = FALSE;
        /* If the particular device supports subscribing for events and
            client has registered for events then perform event checking. */
        if( ( cdip_devices[d].fd != -1 ) &&
            ( cdip_devices[d].subEventIoctl != -1 ) &&
            ( cdip_devices[d].events != 0 ) )
        {
            CDIP_HandleEvent(d);
        }
        /* Clear the event of the current client so that if there is a
            new request this will not be returned. and return the current
            event information */
        *events = cdip_devices[d].clients[c].event_mask;
        cdip_devices[d].clients[c].event_mask = 0;
        sem_post(&cdip_sem);
        /* return success response back to theclient. */
        return CDIP_OK;
    }
    return CDIP_NOT_OK; /* this is just to avoid warning. */
}

/*******************************************************************************
 *
 *  Function Name : iCDIP_Close
 *  Description   : Closes a previously opened device and returns zero on
 *                  success otherwise -1 is returned.
 *  Parameters    : h_device : handle to CDI device returned by iCDIP_Open()
 *  Changes       : none
 *  Returns       : 0 on success, -1 otherwise
 ******************************************************************************/
int iCDIP_close (int h_device)
{
    int rv=CDIP_NOT_OK;
    int d;
    int c;
    UBYTE postToFIFO[1];

    DBG_MSG(("iCDIP_close() Function called\n"));

    DECONSTRUCT_CDIP_HANDLE(h_device, d, c);

    DBG_MSG(("iCDIP_close: h_device 0x%08x d %d c %d\n",h_device,d,c));

    if ((d>=CDIP_MAX_DEVICES) || (c>=CDIP_MAX_CLIENTS))
    {
        DBG_ERR(("ERROR: iCDIP_close() Event requested for an unregistered device\n"));
        rv = CDIP_NOT_OK;
    }
    else if(iCDIP_GetTtmlFd() == h_device)
    {
        DBG_MSG(("iCDIP_close(): For TTML subtitle device will be opened only in bootup time \n"));
        rv = CDIP_OK;
    }
    else
    {
        /* If the handler is freed then the file descriptor will not be in use .*/
        if ( (cdip_devices[d].clients[c].used == 0) || ( cdip_devices[d].fd == -1 ) )
        {
            DBG_ERR(("ERROR: iCDIP_close() Invalid Client Request  | Device is not in use \n"));
            return CDIP_NOT_OK;
        }

        DBG_MSG(("device %d client %d\n",d,c));
        /* remove any device monitoring */
        if (cdip_devices[d].clients[c].events != 0)
        {
            DBG_MSG(("removing device monitoring device %d client %d\n",d,c));
            iCDIP_RemoveDeviceMonitor(h_device);
        }
        sem_wait(&cdip_sem);
        /* zap client */
        cdip_devices[d].clients[c].used = 0;
        cdip_devices[d].clients[c].events = 0;
        cdip_devices[d].clients[c].handler = NULL;
        cdip_devices[d].clients[c].p_user_data = NULL;
        cdip_devices[d].clients[c].h_device = 0;

        /* device bits */
        cdip_devices[d].refs--;
        if (cdip_devices[d].refs != 0)
        {
            DBG_MSG(("iCDIP_close: Still refrence to the device exists Reference = %d\n",cdip_devices[d].refs));
            rv = CDIP_OK;
        }
        else
        {
            DBG_MSG(("iCDIP_close: No More refrence to the device close the device. \n"));
            sem_wait(&cdip_devices[d].sem); /* continious, I feel? */
            /* Post to the fifio that if poll is happening on the device it should be stoped
                before we close the device. */
            {
                DBG_MSG(("iCDIP_OPEN: POSTING to the message queue\n"));
                memset(postToFIFO,0x10,sizeof(postToFIFO));
                write(cdi_write_fd,postToFIFO,sizeof(postToFIFO));
            }
            rv = CLOSE(cdip_devices[d].fd);

            if ( CDIP_OK != CDIProxy_FreeDeviceMem(cdip_devices[d].type, cdip_devices[d].capsInfo) )
            {
                DBG_ERR(("iCDIP_close: CDIProxy_FreeDeviceMem failed dev type:%d\n",cdip_devices[d].type));
            }
            sem_destroy(&cdip_devices[d].sem);
            cdip_devices[d].fd = -1;
        }
        sem_post(&cdip_sem);
    }
    return (rv);
}

/*******************************************************************************
 *
 *  Function Name : CDIProxy_FreeDeviceMem
 *  Description   : Free the already allocated dev caps memory
 *
 *  Parameters    :  int devtype,void *capsInfo
 *  Changes       : none
 *  Returns       : 0 on success, -1 otherwise
 ******************************************************************************/
int  CDIProxy_FreeDeviceMem(  int devtype,void *capsInfo )
{
    AudioDecoderCapsEx *paudioCaps = NULL;
    VideoDecoderCapsEx *pvideoCaps = NULL;
#if (SHIM_CONFIG_CDI_ISSUE > CDI_ISSUE_6)
    ClockSyncCapsEx *pclocksyncCaps = NULL;
#endif /* SHIM_CONFIG_CDI_ISSUE > CDI_ISSUE_6 */
VideoEncoderCapsEx *pvideoenccaps = NULL;
AudioEncoderCapsEx *paudioenccaps = NULL;
MuxerCapsEx       *pmuxercaps = NULL;
TranscodeOutputCapsEx *ptransoutputcaps = NULL;
#ifdef FEATURE_USB_CAM
    DVBCIControllerCapsEx *pDvbciControllerCaps=NULL;
#endif


    int retval = CDIP_OK;

    DBG_MSG(("CDIProxy_FreeDeviceMem() Function called\n"));

    switch ( devtype )
    {
        case DEVICE_AUDIO_DECODER:
        {
            paudioCaps  = capsInfo;
            if ( (paudioCaps != NULL) && (paudioCaps ->capability != NULL) )
            {
                free(paudioCaps ->capability);
                paudioCaps ->capability = NULL;
            }
            else
            {
                retval = CDIP_NOT_OK;
                DBG_ERR(("CDIProxy_FreeDeviceMem: Error Audio decoder dev caps is invalid \n"));
            }
        }
        break;
        case DEVICE_VIDEO_DECODER:
        {
            pvideoCaps = capsInfo;
            if ( (pvideoCaps != NULL) && (pvideoCaps ->capability != NULL) )
            {
                free(pvideoCaps ->capability);
                pvideoCaps ->capability = NULL;
            }
            else
            {
                retval = CDIP_NOT_OK;
                DBG_ERR(("CDIProxy_FreeDeviceMem: Error Video decoder dev caps is invalid \n"));
            }
        }
        break;
#ifdef FEATURE_USB_CAM
        case DEVICE_DVBCI_CONTROLLER:
        {
            pDvbciControllerCaps = capsInfo;
            if ( (pDvbciControllerCaps != NULL) && (pDvbciControllerCaps ->capability != NULL) )
            {
                free(pDvbciControllerCaps ->capability);
                pDvbciControllerCaps ->capability = NULL;
            }
            else
            {
                retval = CDIP_NOT_OK;
                DBG_ERR(("CDIProxy_FreeDeviceMem: Error Dvbci Controller dev caps is invalid \n"));
            }
        }
        break;
#endif
        case DEVICE_CLOCK_SYNC:
        {
#if (SHIM_CONFIG_CDI_ISSUE > CDI_ISSUE_6)
            pclocksyncCaps = capsInfo;
            if ( (pclocksyncCaps != NULL) && (pclocksyncCaps ->capability != NULL) )
            {
                free(pclocksyncCaps ->capability);
                pclocksyncCaps ->capability = NULL;
            }
            else
            {
                retval = CDIP_NOT_OK;
                DBG_ERR(("CDIProxy_FreeDeviceMem: Error clock sync  dev caps is invalid \n"));
            }
#endif /* SHIM_CONFIG_CDI_ISSUE > CDI_ISSUE_6 */
        }
        break;
        case DEVICE_DEMUX_REMUX:
        {
            DBG_MSG(("CDIProxy_FreeDeviceMem: demux device type,no free req\n"));
        }
        break;
        case DEVICE_VIDEO_ENCODER:
        {
            pvideoenccaps = capsInfo;
            if ( (pvideoenccaps != NULL) && (pvideoenccaps ->capability != NULL) )
            {
                free(pvideoenccaps ->capability);
                pvideoenccaps ->capability = NULL;
            }
            else
            {
                retval = CDIP_NOT_OK;
                DBG_ERR(("CDIProxy_FreeDeviceMem: Error Video encoder dev caps is invalid \n"));
            }
        }
        break;
        case DEVICE_AUDIO_ENCODER:
        {
            paudioenccaps = capsInfo;
            if ( (paudioenccaps != NULL) && (paudioenccaps ->capability != NULL) )
            {
                free(paudioenccaps ->capability);
                paudioenccaps ->capability = NULL;
            }
            else
            {
                retval = CDIP_NOT_OK;
                DBG_ERR(("CDIProxy_FreeDeviceMem: Error Audio encoder dev caps is invalid \n"));
            }
        }
        break;
        case DEVICE_MUXER:
        {
            pmuxercaps = capsInfo;
            if ( (pmuxercaps != NULL) && (pmuxercaps ->capability != NULL) )
            {
                free(pmuxercaps ->capability);
                pmuxercaps ->capability = NULL;
            }
            else
            {
                retval = CDIP_NOT_OK;
                DBG_ERR(("CDIProxy_FreeDeviceMem: Error Muxer dev caps is invalid \n"));
            }
        }
        break;
        case DEVICE_TRANSCODE_OUTPUT_BUFFER:
        {
            ptransoutputcaps = capsInfo;
            if ( (ptransoutputcaps != NULL) && (ptransoutputcaps ->capability != NULL) )
            {
                free(ptransoutputcaps ->capability);
                ptransoutputcaps ->capability = NULL;
            }
            else
            {
                retval = CDIP_NOT_OK;
                DBG_ERR(("CDIProxy_FreeDeviceMem: Error Transcode output buffer dev caps is invalid \n"));
            }
        }
        break;
        default:
        {
            retval = CDIP_NOT_OK;
            DBG_ERR(("CDIProxy_FreeDeviceMem: invalid device type\n"));
        }
    }

    DBG_MSG(("CDIProxy_FreeDeviceMem() Function exited retval:%d\n",retval));
    return retval;
}

/*******************************************************************************
 *
 *  Function Name : iCDIP_ioctl_immediate
 *  Description   : Executes the CDI ioctl command on the device specified.
 *                  This call will instruct the CDI proxy to try and immediately
 *                  attempt to execute the ioctl call.
 *                  i.e. this call may fail if there is currently other
 *                  thread/process accessing the same device.
 *  Parameters    : h_device : handle to CDI device returned by iCDIP_Open()
 *                  request  : selects the control function to be performed
 *                  data     : additional information - on pro rata basis
 *  Changes       : none
 *  Returns       : 0 on success, -1 otherwise
 ******************************************************************************/
int iCDIP_ioctl_immediate (int h_device, int request, void *data)
{
    int d;
    int c;
    int rv=CDIP_NOT_OK;
    struct timespec ts;

    DBG_MSG(("iCDIP_ioctlimmediate()\n"));

    DECONSTRUCT_CDIP_HANDLE(h_device, d, c);

    DBG_MSG(("h_device 0x%08x d %d c %d\n",h_device,d,c));

    if ((d>=CDIP_MAX_DEVICES) || (c>=CDIP_MAX_CLIENTS))
    {
        DBG_ERR(("ERROR: iCDIP_ioctl_immediate: valid handle\n"));
        rv = CDIP_NOT_OK;
    }
    else
    {
        /* If the handler is freed then the file descriptor will not be in use .*/
        if ( (cdip_devices[d].clients[c].used == 0) || ( cdip_devices[d].fd == -1 ) )
        {
            DBG_ERR(("ERROR: iCDIP_ioctl_immediate() Invalid Client Request  | Device is not in use \n"));
            return CDIP_NOT_OK;
        }
        ts.tv_sec = 0;
        ts.tv_nsec = 100;
        /* This will wait on the device sempahore for 100 nsec and timeout will
        happen after that. */
        rv = sem_timedwait(&cdip_devices[d].sem, &ts);
        if (rv == 0)
        {
            rv = iCDIP_ioctl(cdip_devices[d].fd, request, data);
            sem_post(&cdip_devices[d].sem);
            DBG_MSG(( "iCDIP_ioctl_immediate() response for Ioctl call %d\n",rv));
        }
        else
        {
            DBG_ERR(("ERROR: iCDIP_ioctl_immediate: sem_trywait() failed errno %d\n",errno));
            rv = CDIP_ERR_DEVICE_IN_USE;
        }
    }
    return (rv);
}

/*******************************************************************************
 *
 *  Function Name : iCDIP_ioctl_wait
 *  Description   : Executes the CDI ioctl command on the device specified in
 *                  h_device. This call will instruct the CDI proxy to queue
 *                  the ioctl call with requests from other CDI proxy clients.
 *  Parameters    : h_device : handle to CDI device returned by iCDIP_Open()
 *                  request  : selects the control function to be performed
 *                  data     : additional information - on pro rata basis
 *  Changes       : none
 *  Returns       : 0 on success, -1 otherwise
 ******************************************************************************/
int iCDIP_ioctl_wait (int h_device, int request, void *data)
{
    int d;
    int c;

    int idx =0;
    /*NOTE: When the versions of A/V changes,we too need to change the code accordingly*/

    AudioDecoderCapsEx *audio_caps;
    AudioDecoderCapsEx *tacaps;
#ifdef FEATURE_USB_CAM
    DVBCIControllerCapsEx *pDvbciControllerTempCaps=NULL;
    DVBCIControllerCapsEx *Dvbci_caps;
    DVBCIControllerCapsV0 *DvbciV0Caps;
    DVBCIControllerCapsV0 *TempDvbciV0Caps;
    DVBCIControllerCapsV1 *DvbciV1Caps;
    DVBCIControllerCapsV1 *TempDvbciV1Caps;
#endif
#ifdef CDI_ISSUE_10_SUPPORT

    VideoDecoderCapsEx *video_caps;
    VideoDecoderCapsV3* videov3caps;

    VideoDecoderCapsV5* videov5caps;
    VideoDecoderCapsV5* tempv5caps;

    VideoDecoderCapsV4* videov4caps;
    VideoDecoderCapsV4* tempv4caps;

    VideoDecoderCapsEx *tempvcaps;
    VideoDecoderCapsV3 *tempv3caps;
#else

    VideoDecoderCapsEx *video_caps;
    VideoDecoderCapsV1* videov1caps;
    VideoDecoderCapsEx *tempvcaps;
    VideoDecoderCapsV1 *tempv1caps;
#endif
#if (SHIM_CONFIG_CDI_ISSUE > CDI_ISSUE_6)
    ClockSyncCapsEx  *pclocksynccap;
    ClockSyncCapsEx *ptempclocksynccap;
#endif /* SHIM_CONFIG_CDI_ISSUE > CDI_ISSUE_6 */
    DemuxRemuxCaps *pdmxrmxcaps;
   VideoEncoderCapsEx *video_enccaps = NULL,
                               *tvideoencaps = NULL;
   AudioEncoderCapsEx *audio_enccaps = NULL,
                                    *taudioencaps = NULL;
   MuxerCapsEx       *muxer_caps = NULL,
                              *tmuxer_caps = NULL;
   TranscodeOutputCapsEx *transoutput_caps = NULL,
                                       *temptransoutput_caps = NULL;


    int rv=CDIP_NOT_OK;

    DECONSTRUCT_CDIP_HANDLE(h_device, d, c);

    DBG_MSG(("h_device 0x%08x d %d c %d\n",h_device,d,c));

    if ((d>=CDIP_MAX_DEVICES) || (c>=CDIP_MAX_CLIENTS))
    {
        DBG_ERR(("Invalid handle\n"));
        rv = CDIP_NOT_OK;
    }
    else
    {
        /* If the handler is freed then the file descriptor will not be in use .*/
        if ( (cdip_devices[d].clients[c].used == 0) || ( cdip_devices[d].fd == -1 ) )
        {
            DBG_ERR(("ERROR: iCDIP_ioctl_wait: Invalid Client Request\n"));
            return CDIP_NOT_OK;
        }
#if 0      /* letting the devSubEvtIoctl to be issued*/
        /* Check wether the request is for event subscription. then call iCDIP_AddDeviceMonitor */
        if(cdip_devices[d].subEventIoctl == request)

        {
            DBG_MSG(("iCDIP_ioctl_wait: Request to subscribe for events from the client \n "));
            DBG_MSG(("ERROR: iCDIP_ioctl_wait: This request can't be processed on the device, Since it is not allowed \n"));
            /* The next line should be un-commented if event subscription is allowed through ioctl call,
                instead of calling iCDIP_AddDeviceMonitor function.  */
//            rv = iCDIP_AddDeviceMonitor(h_device, *data, 0, cdip_devices[d].clients[c].handler);
            return CDIP_NOT_OK;
        }
#endif
        if(cdip_devices[d].devVersionIoctl == request)
        {
            memcpy(data,&(cdip_devices[d].versionInfo),sizeof(uint32_t));
            rv = CDIP_OK;
        }
        else if(cdip_devices[d].devCapsIoctl == request)
        {
            if(cdip_devices[d].type == DEVICE_AUDIO_DECODER)
            {
                tacaps= (AudioDecoderCapsEx *)data;
                audio_caps = (AudioDecoderCapsEx *)(cdip_devices[d].capsInfo);
                if((tacaps->version == audio_caps->version) && (tacaps->capabilitySize == audio_caps->capabilitySize))
                {
                    memcpy (tacaps->capability,audio_caps->capability,audio_caps->capabilitySize);
                }
                else  /* Gracefully return error */
                {
                    DBG_ERR(("ERROR: mismatch in audio decoder capability version Expected version : 0x%x Expected Capability Size : 0x%x\n",audio_caps->version,audio_caps->capabilitySize));
                    rv = CDIP_NOT_OK;
                }
            }
            else if(cdip_devices[d].type == DEVICE_VIDEO_DECODER)
            {
                tempvcaps= (VideoDecoderCapsEx *)data;
                video_caps = (VideoDecoderCapsEx *)(cdip_devices[d].capsInfo);
#ifdef CDI_ISSUE_10_SUPPORT
                if(tempvcaps->version==VIDEO_DECODER_CAP_V5)
                {
                    tempv5caps = (VideoDecoderCapsV5 *)(tempvcaps->capability);
                    videov5caps = (VideoDecoderCapsV5*)(video_caps->capability);
                    memcpy(tempv5caps,videov5caps,sizeof(VideoDecoderCapsV5));
                }
                else if(tempvcaps->version==VIDEO_DECODER_CAP_V4)
                {
                    tempv4caps = (VideoDecoderCapsV4 *)(tempvcaps->capability);
                    videov4caps = (VideoDecoderCapsV4*)(video_caps->capability);
                    memcpy(tempv4caps,videov4caps,sizeof(VideoDecoderCapsV4));
                }
                else if(tempvcaps->version==VIDEO_DECODER_CAP_V3)
                {
                    tempv3caps = (VideoDecoderCapsV3 *)(tempvcaps->capability);
                    videov3caps = (VideoDecoderCapsV3*)(video_caps->capability);
                    memcpy(tempv3caps,videov3caps,sizeof(VideoDecoderCapsV3));
                }
#else
                tempv1caps = (VideoDecoderCapsV1*)tempvcaps->capability;
                videov1caps = (VideoDecoderCapsV1*)(video_caps->capability);
                memcpy(tempv1caps,videov1caps,sizeof(VideoDecoderCapsV1));
#endif
            }
#ifdef FEATURE_USB_CAM
            if(cdip_devices[d].type == DEVICE_DVBCI_CONTROLLER)
            {
                pDvbciControllerTempCaps= (DVBCIControllerCapsEx *)data;
                Dvbci_caps = (DVBCIControllerCapsEx *)(cdip_devices[d].capsInfo);
                if(pDvbciControllerTempCaps->version == DVBCICONTROLLER_CAP_V0)
                {
                    TempDvbciV0Caps = (DVBCIControllerCapsV0 *)(pDvbciControllerTempCaps->capability);
                    DvbciV0Caps = (DVBCIControllerCapsV0*)(Dvbci_caps->capability);
                    memcpy (TempDvbciV0Caps,DvbciV0Caps,sizeof(DVBCIControllerCapsV0));
                }
                else if(pDvbciControllerTempCaps->version == DVBCICONTROLLER_CAP_V1)
                {
                    TempDvbciV1Caps = (DVBCIControllerCapsV1 *)(pDvbciControllerTempCaps->capability);
                    DvbciV1Caps = (DVBCIControllerCapsV1*)(Dvbci_caps->capability);
                    memcpy (TempDvbciV1Caps,DvbciV1Caps,sizeof(DVBCIControllerCapsV1));
                }
                else  /* Gracefully return error */
                {
                    DBG_ERR(("ERROR: mismatch in Dvbci Controller capability version Expected version : 0x%x Expected Capability Size : 0x%x\n",pDvbciControllerTempCaps->version,pDvbciControllerTempCaps->capabilitySize));
                    rv = CDIP_NOT_OK;
                }
            }
#endif
#if (SHIM_CONFIG_CDI_ISSUE > CDI_ISSUE_6)
            else if(cdip_devices[d].type == DEVICE_CLOCK_SYNC)
            {
                ptempclocksynccap = (ClockSyncCapsEx *)data;
                pclocksynccap = (ClockSyncCapsEx *)(cdip_devices[d].capsInfo);
                if((ptempclocksynccap->version == pclocksynccap->version) && (ptempclocksynccap->capabilitySize == pclocksynccap->capabilitySize))
                {
                    memcpy(ptempclocksynccap->capability,pclocksynccap->capability,pclocksynccap->capabilitySize);
                }
                else  /* Gracefully return error */
                {
                    DBG_ERR(("ERROR: mismatch in clock sync device capability version Expected version : 0x%x Expected Capability Size : 0x%x\n",pclocksynccap->version,pclocksynccap->capabilitySize));
                    rv = CDIP_NOT_OK;
                }
            }
#endif /* SHIM_CONFIG_CDI_ISSUE > CDI_ISSUE_6 */
            else if(cdip_devices[d].type == DEVICE_DEMUX_REMUX)
            {
                pdmxrmxcaps = (DemuxRemuxCaps *)data;

                memcpy(pdmxrmxcaps,&dmxrmxcaps,sizeof(DemuxRemuxCaps));
                DBG_MSG(( "iCDIP_ioctl_wait: Demux Remux caps retrieved"));
            }
            else if(cdip_devices[d].type == DEVICE_VIDEO_ENCODER)
            {
                tvideoencaps = (VideoEncoderCapsEx *)data;
                video_enccaps = (VideoEncoderCapsEx *)(cdip_devices[d].capsInfo);
                if((tvideoencaps->version == video_enccaps->version) && (tvideoencaps->capabilitySize == video_enccaps->capabilitySize))
                {
                    memcpy (tvideoencaps->capability,video_enccaps->capability,video_enccaps->capabilitySize);
                }
                else  /* Gracefully return error */
                {
                    DBG_ERR(("ERROR: mismatch in video encoder capability version Expected version : 0x%x Expected Capability Size : 0x%x\n",video_enccaps->version,video_enccaps->capabilitySize));
                    rv = CDIP_NOT_OK;
                }
            }
            else if(cdip_devices[d].type == DEVICE_AUDIO_ENCODER)
            {
                taudioencaps = (AudioEncoderCapsEx *)data;
                audio_enccaps = (AudioEncoderCapsEx  *)(cdip_devices[d].capsInfo);
                if((taudioencaps->version == audio_enccaps->version) && (taudioencaps->capabilitySize == audio_enccaps->capabilitySize))
                {
                    memcpy (taudioencaps->capability,audio_enccaps->capability,audio_enccaps->capabilitySize);
                }
                else  /* Gracefully return error */
                {
                    DBG_ERR(("ERROR: mismatch in audio encoder capability version Expected version : 0x%x Expected Capability Size : 0x%x\n",audio_enccaps->version,audio_enccaps->capabilitySize));
                    rv = CDIP_NOT_OK;
                }
            }
            else if(cdip_devices[d].type == DEVICE_MUXER)
            {
                tmuxer_caps = (MuxerCapsEx *)data;
                muxer_caps = (MuxerCapsEx  *)(cdip_devices[d].capsInfo);
                if((tmuxer_caps->version == muxer_caps->version) && (tmuxer_caps->capabilitySize == muxer_caps->capabilitySize))
                {
                    memcpy (tmuxer_caps->capability,muxer_caps->capability,muxer_caps->capabilitySize);
                }
                else  /* Gracefully return error */
                {
                    DBG_ERR(("ERROR: mismatch in muxer capability version Expected version : 0x%x Expected Capability Size : 0x%x\n",muxer_caps->version,muxer_caps->capabilitySize));
                    rv = CDIP_NOT_OK;
                }
            }
            else if(cdip_devices[d].type == DEVICE_TRANSCODE_OUTPUT_BUFFER)
            {
                temptransoutput_caps = (TranscodeOutputCapsEx *)data;
                transoutput_caps = (TranscodeOutputCapsEx  *)(cdip_devices[d].capsInfo);
                if((temptransoutput_caps->version == transoutput_caps->version) && (temptransoutput_caps->capabilitySize == transoutput_caps->capabilitySize))
                {
                    memcpy (temptransoutput_caps->capability,transoutput_caps->capability,transoutput_caps->capabilitySize);
                }
                else  /* Gracefully return error */
                {
                    DBG_ERR(("ERROR: mismatch in transcode output capability version Expected version : 0x%x Expected Capability Size : 0x%x\n",transoutput_caps->version,transoutput_caps->capabilitySize));
                    rv = CDIP_NOT_OK;
                }
            }
            else
            {
                DBG_ERR(( "iCDIP_ioctl_wait: Invalid Device type %d",cdip_devices[d].type));
            }
            rv = CDIP_OK;
        }
#ifdef CDI_ISSUE_10_SUPPORT
        else if (request == VIDEO_DECODER_GET_ENCODED_FORMAT_CAPS)
        {
            VideoDecoderEncodedFormatCaps *vEncFmtCaps;
            vEncFmtCaps = (VideoDecoderEncodedFormatCaps *)data;
            switch (vEncFmtCaps->encodedFormat)
            {
                case VIDEO_DECODER_ENCODED_FORMAT_MPEG1:
                    memcpy(vEncFmtCaps,&videoEncodedFmtCaps[FORMAT_MPEG1],sizeof(VideoDecoderEncodedFormatCaps));
                    break;
                case VIDEO_DECODER_ENCODED_FORMAT_MPEG2:
                    memcpy(vEncFmtCaps,&videoEncodedFmtCaps[FORMAT_MPEG2],sizeof(VideoDecoderEncodedFormatCaps));
                    break;
                case VIDEO_DECODER_ENCODED_FORMAT_MPEG4_AVC:
                    memcpy(vEncFmtCaps,&videoEncodedFmtCaps[FORMAT_MPEG4_AVC],sizeof(VideoDecoderEncodedFormatCaps));
                    break;
                case VIDEO_DECODER_ENCODED_FORMAT_VC1:
                    memcpy(vEncFmtCaps,&videoEncodedFmtCaps[FORMAT_VC1],sizeof(VideoDecoderEncodedFormatCaps));
                    break;
                case VIDEO_DECODER_ENCODED_FORMAT_YUV422:
                    memcpy(vEncFmtCaps,&videoEncodedFmtCaps[FORMAT_YUV422],sizeof(VideoDecoderEncodedFormatCaps));
                    break;
                case VIDEO_DECODER_ENCODED_FORMAT_YUV420:
                    memcpy(vEncFmtCaps,&videoEncodedFmtCaps[FORMAT_YUV420],sizeof(VideoDecoderEncodedFormatCaps));
                    break;
                case VIDEO_DECODER_ENCODED_FORMAT_MPEGH_HEVC:
                    memcpy(vEncFmtCaps,&videoEncodedFmtCaps[FORMAT_MPEGH_AVC],sizeof(VideoDecoderEncodedFormatCaps));
                    break;
                default:
                       DBG_ERR(("ERROR: iCDIP_ioctl_wait: Unsupported encoding format passed %d\n",rv));
                       return CDIP_NOT_OK;
            }
            rv = CDIP_OK;
        }
#endif
        else
        {

            int client = 0;

            /*CDI_PROXY_HACK: CB here the clients about the ioctl occurance*/
            for ( client = 0; client < CDIP_MAX_CLIENTS;  ++client )
            {
                if (c!= client)
                {
                    for (idx=0;idx<MAX_IOCTLS_REGISTERED;idx++)
                    {
                        if ( ( cdip_devices[d].ntyClientIoctls[client].ioctl_reqd[idx] == request)               \
                            && (cdip_devices[d].ntyClientIoctls[client].notify_ioctl_request[idx] != NULL))
                        {
                            DBG_MSG(("iCDIP_ioctl_wait : Notifying client for ioctl : %d\n",request));
                            cdip_devices[d].ntyClientIoctls[client].notify_ioctl_request[idx](cdip_devices[d].clients[client].h_device,request);
                        }
                    }
                }
            }
            /* This will wait for the device till it becomes free, then it will issue the request. */
            rv = sem_wait(&cdip_devices[d].sem);
            if (rv == 0)
            {
                /* Issue the ioctl which is requested by the client.*/
                rv = iCDIP_ioctl(d,request,data);
                sem_post(&cdip_devices[d].sem);
                DBG_MSG(( "iCDIP_ioctl_wait: iIssued the ioctl() response is: %d\n",rv));
            }
            else
            {
                DBG_ERR(("ERROR: iCDIP_ioctl_wait: sem_wait() failed %d\n",rv));
                rv = CDIP_NOT_OK;
            }
        }
    }
    return (rv);
}

/*******************************************************************************
 *
 *  Function Name : iCDIP_read
 *  Description   : Executes the CDI ioctl read command on the device specified in
 *                  h_device. This call will instruct the CDI proxy to queue
 *                  the ioctl call with requests from other CDI proxy clients.
 *  Parameters    : h_device : handle to CDI device returned by iCDIP_Open()
 *                  request  : selects the control function to be performed
 *                  data     : additional information - on pro rata basis
 *  Changes       : none
 *  Returns       : 0 on success, -1 otherwise
 ******************************************************************************/
int iCDIP_read (int h_device, void *data, int length)
{
    int retvalue=CDIP_NOT_OK,err_code = -1;
     int d,c;

    DBG_MSG(("iCDIP_ioctl_read function called\n"));

    DECONSTRUCT_CDIP_HANDLE(h_device, d, c);

    DBG_MSG(("h_device 0x%08x d %d c %d\n",h_device,d,c));

    err_code = sem_wait(&cdip_sem);

    if ( 0 == err_code  )
    {
        if ((d>=CDIP_MAX_DEVICES) || (c>=CDIP_MAX_CLIENTS))
        {
            DBG_ERR(("Invalid handle\n"));
            retvalue = CDIP_NOT_OK;
        }
        else
        {
            /* If the handler is freed then the file descriptor will not be in use .*/
            if ( (cdip_devices[d].clients[c].used == 0) || ( cdip_devices[d].fd == -1 ) )
            {
                DBG_ERR(("ERROR: iCDIP_ioctl_read: Invalid Client Request\n"));
                retvalue =  CDIP_NOT_OK;
            }
            else
            {
                retvalue = read(cdip_devices[d].fd,data,length);
                if(retvalue == CDIP_NOT_OK)
                {
                    DBG_ERR(("ERROR: iCDIP_ioctl_read: Error in writing data errno:%d\n",errno));
                }
                else
                {
                    DBG_MSG(("iCDIP_ioctl_read success bytes:%d\n",retvalue));
                }
            }
        }
        err_code = sem_post(&cdip_sem);
        if ( err_code != 0)
        {
            DBG_ERR(("ERROR: iCDIP_ioctl_write: sem_post failed errno:%d\n",errno));
        }
    }
    else
    {
        DBG_ERR(("ERROR: iCDIP_ioctl_read: sem_wait failed errno:%d\n",errno));
    }

   return retvalue;
}


/*******************************************************************************
 *
 *  Function Name : iCDIP_write
 *  Description   : Executes the CDI ioctl write command on the device specified in
 *                  h_device. This call will instruct the CDI proxy to queue
 *                  the ioctl call with requests from other CDI proxy clients.
 *  Parameters    : h_device : handle to CDI device returned by iCDIP_Open()
 *                  request  : selects the control function to be performed
 *                  data     : additional information - on pro rata basis
 *  Changes       : none
 *  Returns       : 0 on success, -1 otherwise
 ******************************************************************************/
int   iCDIP_write (int h_device, void *data,int length )
{
    int retvalue=CDIP_NOT_OK,err_code = -1;
    int d,c;

    DBG_MSG(("iCDIP_ioctl_write function called\n"));

    DECONSTRUCT_CDIP_HANDLE(h_device, d, c);

    DBG_MSG(("h_device 0x%08x d %d c %d\n",h_device,d,c));

    err_code = sem_wait(&cdip_sem);

    if ( 0 == err_code  )
    {
        if ((d>=CDIP_MAX_DEVICES) || (c>=CDIP_MAX_CLIENTS))
        {
            DBG_ERR(("Invalid handle\n"));
            retvalue = CDIP_NOT_OK;
        }
        else
        {
            /* If the handler is freed then the file descriptor will not be in use .*/
            if ( (cdip_devices[d].clients[c].used == 0) || ( cdip_devices[d].fd == -1 ) )
            {
                DBG_ERR(("ERROR: iCDIP_ioctl_write: Invalid Client Request\n"));
                retvalue =  CDIP_NOT_OK;
            }
            else
            {
                retvalue = write(cdip_devices[d].fd,data,length);
                if(retvalue == CDIP_NOT_OK)
                {
                    DBG_ERR(("ERROR: iCDIP_ioctl_write: Error in writing data errno:%d\n",errno));
                }
                else
                {
                    DBG_MSG(("iCDIP_ioctl_write success bytes:%d\n",retvalue));
                }
            }
        }
        err_code = sem_post(&cdip_sem);
        if ( err_code != 0)
        {
            DBG_ERR(("ERROR: iCDIP_ioctl_write: sem_post failed errno:%d\n",errno));
        }
    }
    else
    {
        DBG_ERR(("ERROR: iCDIP_ioctl_write: sem_wait failed errno:%d\n",errno));
    }
   return retvalue;
}

static int iCDIP_ioctl_get_events (int deviceIndex, int request, void *data)
{
    int rv=CDIP_NOT_OK;

    DBG_MSG(("iCDIP_ioctl_get_events()\n"));

    /* This will wait for the device till it becomes free, then it will issue the request. */
    rv = sem_wait(&cdip_devices[deviceIndex].sem);
    if (rv == 0)
    {
        rv = iCDIP_ioctl(deviceIndex,request,data);
        sem_post(&cdip_devices[deviceIndex].sem);
        DBG_MSG(( "iCDIP_ioctl_get_events: iIssued the ioctl() response is: %d\n",rv));
    }
    else
    {
        DBG_ERR(("ERROR: iCDIP_ioctl_wait: sem_wait() failed %d\n",rv));
        rv = CDIP_NOT_OK;
    }
    return (rv);
}

static int iCDIP_ioctl(int deviceIndex, int request, void *data)
{
    unsigned int ioctlIndex=0;
    unsigned int devIndex=0;
    unsigned int ioctlTableSize=0;
    unsigned char operState=0;
    unsigned int nextState=DEVICE_RETAIN_STATE;
    int retVal = CDIP_NOT_OK;

    ioctlTableSize = sizeof(deviceStateList)/sizeof(device_state_list);

    /* Check whether state check operation needs to be performed on the device.*/
    if(proxyDeviceTable[deviceIndex].devStateCheck == FALSE)
    {
        /* Set this global, so that we will issue ioctl on the device. */
        operState = 1;
    }
    else
    {
        /* Check whether the IOCTL operation is allowed on the device. */
        for(devIndex=0;devIndex<ioctlTableSize;devIndex++)
        {
            DBG_MSG(("iCDIP_ioctl: deviceIndex is %d, and Device Type is %d",deviceIndex,cdip_devices[deviceIndex].type ));
            /* Check whether the device type matches with the device state list device type. */
            if(cdip_devices[deviceIndex].type == deviceStateList[devIndex].devType)
            {
                /* If device type is mtched then check for the IOCTL type in the list. */
                for(ioctlIndex=0; ;ioctlIndex++)
                {
                    /* If we have reached the end of the list then there is no matching IOCTL for the device. */
                    if( deviceStateList[devIndex].deviceIoctlState[ioctlIndex].devIoctlType == DEVICE_IOCTL_LIST_END )
                    {
                        operState = 1;/* It's Just an Hack */
                        DBG_MSG(("ERROR: iCDIP_ioctl: requested IOCTL: %d is not present in the list\n",request));
                        DBG_MSG(("ERROR: iCDIP_ioctl: Requested Device Type =%d\n",deviceStateList[devIndex].devType));
                        break;
                    }

                    /* If there is a matching ioctl then check whether ioctl operation is allowed in this state */
                    if( deviceStateList[devIndex].deviceIoctlState[ioctlIndex].devIoctlType == request )
                    {
                        DBG_MSG(("iCDIP_ioctl: Ioctl operation is allowed on the device: IOCTL = %d",deviceStateList[devIndex].deviceIoctlState[ioctlIndex].devIoctlType));
                        if( cdip_devices[deviceIndex].dev_State & deviceStateList[devIndex].deviceIoctlState[ioctlIndex].devCurState )
                        {
                            /* Current IOCTL operation is allowed on the device. */
                            operState = 1;
                            /* Get the next state information. */
                            nextState = deviceStateList[devIndex].deviceIoctlState[ioctlIndex].nextState;
                            DBG_ERR(("IOTCL = %d Can be issued on the device\n",request));
                            break;
                        }
                    }
                }
                break;
            }
        }

        /* If the device type is not matched. then an entry should be made in the
            deviceStateList array. */
        if(devIndex >= ioctlTableSize)
        {
            DBG_ERR(("ERROR: iCDIP_ioctl: Not able to find an entry in deviceStateList array for the device type=%d\n",cdip_devices[deviceIndex].type));
            return retVal;
        }
    }
    /* If the IOCTL is allowed on then device then issue it. */
    if(operState == 1)
    {
        if( (retVal = IOCTL(cdip_devices[deviceIndex].fd, request, data)) != -1)
        {
            /* IOCTL is issued successfully. */
            DBG_MSG(("IOCTL Issue is successfull return value = %d\n",retVal));
            /* If there is a new state then set it. otherwise retain the old state. */
            if(nextState != DEVICE_RETAIN_STATE)
            {
                cdip_devices[deviceIndex].dev_State = nextState;
            }
        }
        else
        {
            DBG_ERR(("ERROR: iCDIP_ioctl: IOCTL = %d Failed error = %d\n",request,errno));
        }
    }
    else
    {
        DBG_ERR(("ERROR: iCDIP_ioctl This IOCTL operation is not allowed on the device.\n"));
    }
    return retVal;
}
/*******************************************************************************
 *
 *  Function Name : iCDIP_AddDeviceMonitor
 *  Description   : Add a CDI device to be monitored. It allows clients to
 *                  use the CDI proxy to poll for Posix devices in
 *                  conjunction with other clients.
 *  Parameters    : device   : file descriptor and event mask of
 *                             device to be monitored
 *                  priority : not used - reserved for future use - set to zero
 *                  handler  : handler called when specified Posix poll()
 *                             detects event signalled in 'pollfd'
 *  Changes       : none
 *  Returns       : 0 on success, error code otherwise
 ******************************************************************************/
int iCDIP_AddDeviceMonitor (int h_device,
                            int events,void *p_user_data,
                            const uint32_t priority,
                            fp_DEVICE_EVENT_HANDLER handler)
{
#ifdef ENABLE_LP64_SUPPORT
	uintptr_t deviceevents;
#else
	int deviceevents;
#endif
    int d;
    int c;
    int i;
    int rv = CDIP_OK;
    UBYTE postToFIFO[1];
    bool postEventToFIFO=false;

    DBG_MSG(("iCDIP_AddDeviceMonitor() function called\n"));

    sem_wait(&cdip_sem);

    DECONSTRUCT_CDIP_HANDLE(h_device, d, c);
    DBG_MSG(("iCDIP_AddDeviceMonitor: h_device 0x%08x d %d c %d\n",h_device,d,c));

    if ((d>=CDIP_MAX_DEVICES) || (c>=CDIP_MAX_CLIENTS))
    {
        DBG_ERR(("ERROR: iCDIP_AddDeviceMonitor: Invalid handle\n"));
        rv = CDIP_NOT_OK;
    }
    else
    {
        /* If the device instance is released for the particular client then
            the operation is nto permitted. */
        if ( (cdip_devices[d].clients[c].used == 0) || ( cdip_devices[d].fd == -1 ) )
        {
            DBG_ERR(("ERROR: iCDIP_AddDeviceMonitor: Handle no longer in use\n"));
            rv = CDIP_NOT_OK;
        }
        else
        {
            /* Check whether is it an unregister request call then call there callback function. */
            if( (handler == NULL) && ( cdip_devices[d].clients[c].h_device != 0) )
            {
//                cdip_devices[d].clients[c].handler(cdip_devices[d].clients[c].h_device,EVENT_HANDLER_REMOVED);
                cdip_devices[d].clients[c].event_mask = 0;
                cdip_devices[d].clients[c].getEventRequest = FALSE;
            }
            cdip_devices[d].clients[c].handler = handler;
            cdip_devices[d].clients[c].p_user_data = p_user_data;
            cdip_devices[d].clients[c].events = events;

            /* bitwise OR all clients event masks together to make new
            device event mask */
            deviceevents = 0;

            /* Get the new updated event list to register with the device. */
            for (i=0; i<CDIP_MAX_CLIENTS; i++)
            {
                if (cdip_devices[d].clients[i].used == 1)
                {
                    deviceevents |= cdip_devices[d].clients[i].events;
                }
            }

            DBG_MSG(("iCDIP_AddDeviceMonitor: event mask 0x%04x\n",deviceevents));

            if(cdip_devices[d].subEventIoctl != -1)/* This device supports event subscription */
            {
                rv = iCDIP_ioctl_wait(h_device,cdip_devices[d].subEventIoctl,
                (void *)(deviceevents));
                if (rv == -1)
                {
                    DBG_ERR(("ERROR: iCDIP_AddDeviceMonitor: iCDIP_ioctl_wait failed\n"));
                    rv = CDIP_NOT_OK;
                }
                else
                {
                    /*
                    * not sure why we are retaining global device event bitfield
                    * other than for debugging purposes - not referenced anywhere else
                    */
                    DBG_MSG(("iCDIP_AddDeviceMonitor: Subscribe for the Events Successfully\n"));
                    if(cdip_devices[d].events == 0)
                    {
                        /*SInce this is the first event subscription wakeup poll to start polling on the device.
                         otherwise poll is not required since poll is happening already on the device. */
                        DBG_MSG(("iCDIP_AddDeviceMonitor: Wakeup poll to start polling on the device fd %d also",cdip_devices[d].fd));
                        postEventToFIFO=true;
                    }
                    cdip_devices[d].events = deviceevents;
                }
            }
            else
            {
                DBG_ERR(("ERROR: iCDIP_AddDeviceMonitor: For this device subscribe event is not supported: %d \n",cdip_devices[d].fd));
                rv = CDIP_NOT_OK;
            }
        }
    }

    /* Post Message to the fifio that new request has come .*/
    if(postEventToFIFO==true)
    {
        DBG_MSG(("iCDIP_AddDeviceMonitor: POSTING to the message queue\n"));
        memset(postToFIFO,0x10,sizeof(postToFIFO));
        write(cdi_write_fd,postToFIFO,sizeof(postToFIFO));
    }
    sem_post(&cdip_sem);

    return (rv);
}



/*******************************************************************************
 *
 *  Function Name : iCDIP_AddDeviceMonitorEx
 *  Description   : Add a CDI device to be monitored. It allows clients to
 *                  use the CDI proxy to poll for Posix devices in
 *                  conjunction with other clients.
 *  Parameters    : device   : file descriptor and event mask of
 *                             device to be monitored
 *                  priority : not used - reserved for future use - set to zero
 *                  auto_activate_events - Activate the events automatically
 *                  handler  : handler called when specified Posix poll()
 *                             detects event signalled in 'pollfd'
 *  Changes       : none
 *  Returns       : 0 on success, error code otherwise
 ******************************************************************************/
int iCDIP_AddDeviceMonitorEx (int h_device,
                            int events,void *p_user_data,
                            const uint32_t priority,
                            int auto_activate_events,
                            fp_DEVICE_EVENT_HANDLER handler)
{
#ifdef ENABLE_LP64_SUPPORT
     	uintptr_t deviceevents;
#else
	int deviceevents;
#endif
    int d;
    int c;
    int i;
    int rv = CDIP_OK;
    UBYTE postToFIFO[1];
    bool postEventToFIFO=false;

    DBG_MSG(("iCDIP_AddDeviceMonitor() function called\n"));

    sem_wait(&cdip_sem);

    DECONSTRUCT_CDIP_HANDLE(h_device, d, c);
    DBG_MSG(("iCDIP_AddDeviceMonitor: h_device 0x%08x d %d c %d\n",h_device,d,c));

    if ((d>=CDIP_MAX_DEVICES) || (c>=CDIP_MAX_CLIENTS))
    {
        DBG_ERR(("ERROR: iCDIP_AddDeviceMonitor: Invalid handle\n"));
        rv = CDIP_NOT_OK;
    }
    else
    {
        /* If the device instance is released for the particular client then
            the operation is nto permitted. */
        if ( (cdip_devices[d].clients[c].used == 0) || ( cdip_devices[d].fd == -1 ) )
        {
            DBG_ERR(("ERROR: iCDIP_AddDeviceMonitor: Handle no longer in use\n"));
            rv = CDIP_NOT_OK;
        }
        else
        {
                cdip_devices[d].clients[c].auto_activate_events = auto_activate_events;

            /* Check whether is it an unregister request call then call there callback function. */
            if( (handler == NULL) && ( cdip_devices[d].clients[c].h_device != 0) )
            {
//              cdip_devices[d].clients[c].handler(cdip_devices[d].clients[c].h_device,EVENT_HANDLER_REMOVED);
                cdip_devices[d].clients[c].event_mask = 0;
                cdip_devices[d].clients[c].getEventRequest = FALSE;
            }
            else
            {
                /* If events needs to auto activated, set the getEventRequest flag */
                cdip_devices[d].clients[c].getEventRequest = auto_activate_events;
            }
            cdip_devices[d].clients[c].handler = handler;
            cdip_devices[d].clients[c].p_user_data = p_user_data;
            cdip_devices[d].clients[c].events = events;

            /* bitwise OR all clients event masks together to make new
            device event mask */
            deviceevents = 0;

            /* Get the new updated event list to register with the device. */
            for (i=0; i<CDIP_MAX_CLIENTS; i++)
            {
                if (cdip_devices[d].clients[i].used == 1)
                {
                    deviceevents |= cdip_devices[d].clients[i].events;
                }
            }

            DBG_MSG(("iCDIP_AddDeviceMonitor: event mask 0x%04x\n",deviceevents));

            if(cdip_devices[d].subEventIoctl != -1)/* This device supports event subscription */
            {
                rv = iCDIP_ioctl_wait(h_device,cdip_devices[d].subEventIoctl,
                (void *)(deviceevents));
                if (rv == -1)
                {
                    DBG_ERR(("ERROR: iCDIP_AddDeviceMonitor: iCDIP_ioctl_wait failed\n"));
                    rv = CDIP_NOT_OK;
                }
                else
                {
                    /*
                    * not sure why we are retaining global device event bitfield
                    * other than for debugging purposes - not referenced anywhere else
                    */
                    DBG_MSG(("iCDIP_AddDeviceMonitor: Subscribe for the Events Successfully\n"));
                    if(cdip_devices[d].events == 0)
                    {
                        /*SInce this is the first event subscription wakeup poll to start polling on the device.
                         otherwise poll is not required since poll is happening already on the device. */
                        DBG_MSG(("iCDIP_AddDeviceMonitor: Wakeup poll to start polling on the device fd %d also",cdip_devices[d].fd));
                        postEventToFIFO=true;
                    }
                    cdip_devices[d].events = deviceevents;
                }
            }
            else
            {
                DBG_ERR(("ERROR: iCDIP_AddDeviceMonitor: For this device subscribe event is not supported: %d \n",cdip_devices[d].fd));
                rv = CDIP_NOT_OK;
            }
        }
    }

    /* Post Message to the fifio that new request has come .*/
    if(postEventToFIFO==true)
    {
        DBG_MSG(("iCDIP_AddDeviceMonitor: POSTING to the message queue\n"));
        memset(postToFIFO,0x10,sizeof(postToFIFO));
        write(cdi_write_fd,postToFIFO,sizeof(postToFIFO));
    }
    sem_post(&cdip_sem);

    return (rv);
}

/*******************************************************************************
 *
 *  Function Name : iCDIP_RemoveDeviceMonitor
 *  Description   : Removes a CDI device currently being  monitored. It allows
 *                  clients to use the CDI proxy to stop polling for Posix
 *                  devices in conjunction with other clients
 *  Parameters    : h_device : handle to CDI device returned by iCDIP_Open()
 *  Changes       : none
 *  Returns       : 0 on success, error code otherwise
 ******************************************************************************/
int iCDIP_RemoveDeviceMonitor (int  h_device)
#if 1
{
    return iCDIP_AddDeviceMonitor(h_device, 0, NULL, 0, NULL);
}
#else
{
    int d;
    int c;
    int i;
    int rv;

    DBG_MSG(("iCDIP_RemoveDeviceMonitor()\n"));

    sem_wait(&cdip_sem);

    DECONSTRUCT_CDIP_HANDLE(h_device, d, c);
    DBG_MSG(("h_device 0x%08x d %d c %d\n",h_device,d,c));

    rv = 0;

    if ((d>=CDIP_MAX_DEVICES) || (c>=CDIP_MAX_CLIENTS))
    {
        DBG_ERR(("Invalid handle\n"));
        rv = -1;
    }
    else
    {
        if (cdip_devices[d].clients[c].used == 0)
        {
            DBG_ERR(("Handle no longer in use\n"));
            rv = -1;
        }
        else
        {
            cdip_devices[d].clients[c].handler = NULL;
            cdip_devices[d].clients[c].events = 0;
            /* re-evaluate global device event list from individual clients */
            cdip_devices[d].events = 0;
            for (i=0; i<CDIP_MAX_CLIENTS; i++)
            {
                if (cdip_devices[d].clients[i].used == 1)
                {
                    cdip_devices[d].events |= cdip_devices[d].clients[i].events;
                }
            }

            /* ioctl with new event mask */
            switch (cdip_devices[d].type)
            {
                case DEVICE_MONITOR_AUDIO_DECODER:
                    rv = iCDIP_ioctl_wait(h_device, AUDIO_DECODER_SUBSCRIBE_EVENTS,
                                     (void *)(cdip_devices[d].events));
                    break;
                case DEVICE_MONITOR_VIDEO_DECODER:
                    rv = iCDIP_ioctl_wait(h_device, VIDEO_DECODER_SUBSCRIBE_EVENTS,
                                     (void *)(cdip_devices[d].events));
                    break;
                case DEVICE_MONITOR_CLOCK_SYNC:
                    rv = iCDIP_ioctl_wait(h_device, CLOCK_SYNC_SUBSCRIBE_EVENTS,
                                     (void *)(cdip_devices[d].events));
                    break;
                case DEVICE_MONITOR_DEMUX_REMUX:
                    DBG_ERR(("Unable to subscribe/unsubscribe for events raised by remux device"));
                    rv = -1;
                    break;
                default:
                    DBG_ERR(("Unknown device type\n"));
                    rv = -1;
                    break;
            }

            if (rv  == -1)
            {
                DBG_ERR(("iCDIP_ioctl_wait failed rv=%d",rv));
            }
        }
    }

    sem_post(&cdip_sem);

    return (rv);
}
#endif

/*******************************************************************************
 *
 *  Function Name : iCDIP_GetFD
 *  Description   : Gets the 'real' File Descriptor for a device
 *  Parameters    : h_device : handle to CDI device returned by iCDIP_Open()
 *  Changes       : none
 *  Returns       : 0 on success, error code otherwise
 ******************************************************************************/
int iCDIP_GetFD (int  h_device, int *device_fd)
{
    int d;
    int c;

    DBG_MSG(("iCDIP_GetFD() function called \n"));

    DECONSTRUCT_CDIP_HANDLE(h_device, d, c);
    DBG_MSG(("iCDIP_GetFD: h_device 0x%08x d %d c %d\n",h_device,d,c));

    *device_fd = -1;/* An invalid file descriptor type just intialised. */

    /* This will check whether the key h_device is valid or not */
    if ((d>=CDIP_MAX_DEVICES) || (c>=CDIP_MAX_CLIENTS))
    {
        DBG_ERR(("ERROR: iCDIP_GetFD(): Invalid handle\n"));
        return CDIP_NOT_OK;
    }
    else
    {
        /* If the device instance is released for the particular client then
            the operation is nto permitted. */
        if ( (cdip_devices[d].clients[c].used == 0) || ( cdip_devices[d].fd == -1 ) )
        {
            DBG_ERR(("ERROR: iCDIP_GetFD Handle no longer in use\n"));
            return CDIP_NOT_OK;
        }
        else
        {
            /* return the current file descriptor. */
            *device_fd = cdip_devices[d].fd;
            DBG_MSG(("iCDIP_GetFD: Returning the file descriptor %d\n",*device_fd));
            return CDIP_OK;
        }
    }
    DBG_MSG(("iCDIP_GetFD: function exit\n"));
    return CDIP_NOT_OK;
}

/* This function will update the current state of the device to the given value
    this should be called by the function which changes the device state by
    performing any operation on the device. */
int iCDIP_SetDeviceState(int h_device,int state)
{
    int d;
    int c;
    int rv = CDIP_NOT_OK;

    DBG_MSG(("iCDIP_SetDeviceState() function called\n"));

    DECONSTRUCT_CDIP_HANDLE(h_device, d, c);
    DBG_MSG(("iCDIP_SetDeviceState: h_device 0x%08x d %d c %d\n",h_device,d,c));
    /* This will check whether the key h_device is valid or not */
    if ((d>=CDIP_MAX_DEVICES) || (c>=CDIP_MAX_CLIENTS))
    {
        DBG_ERR(("ERROR: iCDIP_SetDeviceState: Invalid handle\n"));
    }
    else
    {
        /* If the device instance is released for the particular client then
            the operation is nto permitted. */
        if ( (cdip_devices[d].clients[c].used == 0) || ( cdip_devices[d].fd == -1 ) )
        {
            DBG_ERR(("ERROR: iCDIP_SetDeviceState Handle no longer in use\n"));
            return CDIP_NOT_OK;
        }
        else
        {
            /* Wait till we get the semaphore to make sure that the device is not in use */
            rv = sem_wait(&cdip_devices[d].sem);
            if (rv == 0)
            {
                /* If the device entry is free then that id is not allowed to perform updation of
                    device state.*/
                if (cdip_devices[d].clients[c].used == 0)
                {
                    DBG_ERR(("ERROR: iCDIP_SetDeviceState: Handle no longer in use\n"));
                    rv = CDIP_NOT_OK;
                }
                else
                {
                    /* Update the device state with the current given state. */
                    DBG_MSG(("iCDIP_SetDeviceState: Device File Descriptor: %d state is set to %d",cdip_devices[d].fd,state));
                    cdip_devices[d].dev_State = state;
                    rv = CDIP_OK;
                }
                sem_post(&cdip_devices[d].sem);
            }
        }
    }
    return rv;
}

/* This function will return the current device state.*/
int iCDIP_GetDeviceState(int h_device)
{
    int d;
    int c;
    int rv = CDIP_NOT_OK;

    DBG_MSG(("iCDIP_GetDeviceState()\n"));

    DECONSTRUCT_CDIP_HANDLE(h_device, d, c);
    DBG_MSG(("h_device 0x%08x d %d c %d\n",h_device,d,c));
    /* This will check whether the key h_device is valid or not */
    if ((d>=CDIP_MAX_DEVICES) || (c>=CDIP_MAX_CLIENTS))
    {
        DBG_ERR(("ERROR: iCDIP_GetDeviceState: Invalid handle\n"));
    }
    else
    {
        /* If the device instance is released for the particular client then
            the operation is nto permitted. */
        if ( (cdip_devices[d].clients[c].used == 0) || ( cdip_devices[d].fd == -1 ) )
        {
            DBG_ERR(("ERROR: iCDIP_SetDeviceState Handle no longer in use\n"));
            return CDIP_NOT_OK;
        }
        else
        {
            /* Wait till we get the semaphore to make sure that the device is not in use */
            rv = sem_wait(&cdip_devices[d].sem);
            if (rv == 0)
            {
                /* If the device entry is free then that id is not allowed to perform updation of
                    device state.*/
                if (cdip_devices[d].clients[c].used == 0)
                {
                    DBG_ERR(("ERROR: iCDIP_GetDeviceState: Handle no longer in use\n"));
                    rv = CDIP_NOT_OK;
                }
                else
                {
                    DBG_MSG(("Returning the device state : %d\n",cdip_devices[d].dev_State));
                    /* Return the device state. */
                    rv  = cdip_devices[d].dev_State;
                }
                /* Release the semaphore so that any other pending request will be processed. */
                sem_post(&cdip_devices[d].sem);
            }
        }
    }
    return rv;
}

/*******************************************************************************
 *
 *  Function Name : CDIP_HandleEvent
 *  Description   : Handles any events for a CDIP device with file descriptor fd
 *  Parameters    : fd
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static void CDIP_HandleEvent(int cdiProxyIndex)
{
    int           rv=CDIP_NOT_OK;
    int           clientIndex=0;
    int           events=0;
    int           cevents;
    int         eventTableSize=0;
    int         devIndex=0;
    int         eventlIndex=0;

    DBG_MSG(("CDIP_HandleEvent() function called\n"));

    rv = iCDIP_ioctl_get_events(cdiProxyIndex, cdip_devices[cdiProxyIndex].getEventIoctl,
    (void *)(&events));
    /* If the get event Ioctl returns success then call back the function which
        has registered for the event. */
    if (rv == -1)
    {
        DBG_ERR(( "CDIP_HandleEvent: iCDIP_ioctl_wait(...GET_EVENTS...) failed = %d\n", rv));
    }
    else
    {
        /* Check is there any events that has occured on the device. */
        if(events != 0)
        {
            /* check whether device event state hadling needs to be performed on device or not. */
            if( proxyDeviceTable[cdiProxyIndex].devStateCheck == TRUE )
            {
                eventTableSize = sizeof(deviceEventStateList)/sizeof(device_event_state_list);

                /* Check for the device type before performing operation on the device. */
                for(devIndex=0;devIndex<eventTableSize;devIndex++)
                {
                    if(cdip_devices[cdiProxyIndex].type == deviceEventStateList[devIndex].devType)
                    {
                        /* Check for the event type in the list. */
                        for(eventlIndex=0; ;eventlIndex++)
                        {
                            /* If we have reached the end of the list then there is no matching IOCTL for the device. */
                            if( deviceEventStateList[devIndex].deviceEventState[eventlIndex].devEventType == DEVICE_EVENT_LIST_END )
                            {
                                DBG_ERR(("CDIP_HandleEvent: Reached the end of the deviceEventStateList list\n"));
                                break;
                            }
                            /* If there is a matching event, is there from the list. */
                            if( deviceEventStateList[devIndex].deviceEventState[eventlIndex].devEventType & events )
                            {
                                if(deviceEventStateList[devIndex].deviceEventState[eventlIndex].devNextState != DEVICE_RETAIN_STATE)
                                {
                                    cdip_devices[cdiProxyIndex].dev_State =  deviceEventStateList[devIndex].deviceEventState[eventlIndex].devNextState;
                                    DBG_MSG(("CDIP_HandleEvent: Supported Event type has occured state is changed to %d\n",cdip_devices[cdiProxyIndex].dev_State));
                                }
                            }
                        }
                        break;
                    }
                }
            }
            /* See which clients are all interested in the event that has raised on the device. */
            for (clientIndex=0; clientIndex<CDIP_MAX_CLIENTS; clientIndex++)
            {
                /* If the instance of the client is used, then check whether client has registered for the event. */
                if(cdip_devices[cdiProxyIndex].clients[clientIndex].used != 0)
                {
                    cevents = cdip_devices[cdiProxyIndex].clients[clientIndex].events & events;
                    if ( cevents != 0)
                    {
                        /* Update the event mask information in the client information list. */
                        cdip_devices[cdiProxyIndex].clients[clientIndex].event_mask = cevents;

                        if(cdip_devices[cdiProxyIndex].clients[clientIndex].getEventRequest == TRUE)
                        {
                            DBG_MSG(("CDIP_HandleEvent: client with fd %d has requested for events calling the handler\n",cdip_devices[cdiProxyIndex].clients[clientIndex].h_device));
                            /* If the Event request is already there then call there callback function.
                                and clear the event request and event mask.*/
                            if (cdip_devices[cdiProxyIndex].clients[clientIndex].auto_activate_events == FALSE)
                            {
                                cdip_devices[cdiProxyIndex].clients[clientIndex].getEventRequest = FALSE;
                            }
                            cdip_devices[cdiProxyIndex].clients[clientIndex].event_mask = 0;

                            /* Client has registered for the events. then report those event to the client. */
                            if (cdip_devices[cdiProxyIndex].clients[clientIndex].handler != NULL)
                            {
                                cdip_devices[cdiProxyIndex].clients[clientIndex].handler(cdip_devices[cdiProxyIndex].clients[clientIndex].h_device,
                                    cdip_devices[cdiProxyIndex].clients[clientIndex].p_user_data,cevents);
                            }
                        }
                        else
                        {
                            DBG_MSG(("CDIP_HandleEvent: client with fd %d has not requested for events, Just cashing the events\n",cdip_devices[cdiProxyIndex].clients[clientIndex].h_device));
                        }
                    }
                    else
                    {
                        DBG_MSG(("CDIP_HandleEvent: There are no matching events for the client with fd %d",cdip_devices[cdiProxyIndex].clients[clientIndex].h_device));
                    }
                }
            }
        }
    }
    DBG_MSG(("CDIP_HandleEvent() function exit\n"));
}

/*******************************************************************************
 *
 *  Function Name : iCDIP_UnSubscribeEvent
 *  Description   : This function will allow client to un-subscribe for events from the device.it will clear
 *                          the evnt information in the CDI-Proxy data structur also.
 *
 *  Parameters    : h_device : handle to CDI device returned by iCDIP_Open()
 *  Changes       : This will un-subscribe events with the device.
 *  Returns       : 0 on success, -1 otherwise
 ******************************************************************************/
int iCDIP_SubscribeEvent(int h_device,int events)
{
#ifdef ENABLE_LP64_SUPPORT
    	uintptr_t deviceevents;
#else
	int deviceevents;
#endif
    int d;
    int c;
    int i;
    int rv = CDIP_OK;
    UBYTE postToFIFO[1];
    bool postEventToFIFO=false;

    DBG_MSG(("iCDIP_UnSubscribeEvent() function enter\n"));

    sem_wait(&cdip_sem);

    DECONSTRUCT_CDIP_HANDLE(h_device, d, c);
    DBG_MSG(("iCDIP_UnSubscribeEvent: h_device 0x%08x d %d c %d\n",h_device,d,c));

    if ((d>=CDIP_MAX_DEVICES) || (c>=CDIP_MAX_CLIENTS))
    {
        DBG_ERR(("ERROR: iCDIP_UnSubscribeEvent: Invalid handle\n"));
        rv = CDIP_NOT_OK;
    }
    else
    {
        /* If the device instance is released for the particular client then
            the operation is not permitted. */
        if ( (cdip_devices[d].clients[c].used == 0) || ( cdip_devices[d].fd == -1 ) )
        {
            DBG_ERR(("ERROR: iCDIP_UnSubscribeEvent: Handle no longer in use\n"));
            rv = CDIP_NOT_OK;
        }
        else
        {
            /* Clear the event information list of the client. */
            cdip_devices[d].clients[c].events=events;

            /* bitwise OR all clients event masks together to make new
            device event mask */
            deviceevents = 0;

            /* Get the new updated event list to register with the device. */
            for (i=0; i<CDIP_MAX_CLIENTS; i++)
            {
                if (cdip_devices[d].clients[i].used == 1)
                {
                    deviceevents |= cdip_devices[d].clients[i].events;
                }
            }
            DBG_MSG(("iCDIP_UnSubscribeEvent: event mask 0x%04x\n",deviceevents));

            if(cdip_devices[d].subEventIoctl != -1)/* This device supports event subscription */
            {
                rv = iCDIP_ioctl_wait(h_device,cdip_devices[d].subEventIoctl,
                (void *)(deviceevents));
                if (rv == -1)
                {
                    DBG_ERR(("ERROR: iCDIP_UnSubscribeEvent: iCDIP_ioctl_wait failed\n"));
                    rv = CDIP_NOT_OK;
                }
                else
                {
                    /*
                    * not sure why we are retaining global device event bitfield
                    * other than for debugging purposes - not referenced anywhere else
                    */
                    DBG_MSG(("iCDIP_UnSubscribeEvent: Subscribe for the Events Successfully\n"));
                    cdip_devices[d].events = deviceevents;
                    /* If events maskis null no point in polling on that device just wakeup the poll. */
                    if(cdip_devices[d].events == 0)
                    {
                        DBG_MSG(("iCDIP_UnSubscribeEvent: Wake-Up the poll since no events is subscribed on the device\n"));
                        postEventToFIFO=true;
                    }
                }
            }
            else
            {
                DBG_ERR(("iCDIP_UnSubscribeEvent: For this device subscribe event is not supported: %d \n",cdip_devices[d].fd));
                rv = CDIP_NOT_OK;
            }
        }
    }

    /* Post to the fifio that new request has come .*/
    if(postEventToFIFO==true)
    {
        DBG_MSG(("iCDIP_UnSubscribeEvent: POSTING to the message queue\n"));
        memset(postToFIFO,0x10,sizeof(postToFIFO));
        write(cdi_write_fd,postToFIFO,sizeof(postToFIFO));
    }
    sem_post(&cdip_sem);

    DBG_MSG(("iCDIP_UnSubscribeEvent() function exit\n"));

    return (rv);
}

/* CDIProxyTask this task will check whether the client has registered for any
    event on the device and performs get event ioctl to find if there is nay
    event in the device */
static void CDIProxyTask(void *pdata)
{
    UBYTE os_err;
    int cdiProxyIndex=0;
    int pollIndex=0;
    bool dataUpdated=true;/* First by default it will be set to true. */
    int retval=0;
    int retPollIndex=0;
    UBYTE dummyBuff[1];

    /* one for the fifo and other fo all the devices. */
    struct pollfd pollfds[CDIP_MAX_DEVICES+1];

    OSSemPend(driver_sync_sem, OS_NO_TIMEOUT, &os_err);
    OSSemPost(driver_sync_sem);

    DBG_MSG(("CDIProxyTask: Starting\n"));

    for(;;)
    {
        /* Check is there any data update, if it is then update polling parameters to poll */
        if(dataUpdated == true)
        {
            /* Update the fd to perform polling. */
            sem_wait(&cdip_sem);

            DBG_MSG(("CDIProxyTask: Adding fifo device descriptor to the Poll List at 0th index\n"));
            dataUpdated = false;/* this should be set when there is update in the data structure. */
            pollIndex=0;
            /* 0th index is always used for fifo read descriptor. this should not be ower wrritten by any other
                device descriptor.*/
            pollfds[pollIndex].fd = cdi_read_fd;
            pollfds[pollIndex].events = POLLIN; /* we are only interested in read operation on this fifo. */
            pollfds[pollIndex].revents = 0;
            pollIndex++;

            for (cdiProxyIndex=0; cdiProxyIndex<CDIP_MAX_DEVICES; cdiProxyIndex++)
            {
                /* If the particular device supports subscribing for events and
                    client has registered for events then perform event checking. */
                if( ( cdip_devices[cdiProxyIndex].fd != -1 ) &&
                    ( cdip_devices[cdiProxyIndex].subEventIoctl != -1 ) &&
                    ( cdip_devices[cdiProxyIndex].events != 0 ) )
                {
                    DBG_MSG(("CDIProxyTask: Adding device descriptor %d to the Poll List at %d\n",cdip_devices[cdiProxyIndex].fd,cdiProxyIndex));
                    pollfds[pollIndex].fd = cdip_devices[cdiProxyIndex].fd;
                    pollfds[pollIndex].events = POLLPRI;
                    pollfds[pollIndex].revents = 0;
                    pollIndex++;
                }
            }
            sem_post(&cdip_sem);
        }

        /* Perform polling now. */
        retval=poll(pollfds,pollIndex,CDIP_POLL_TIMEOUT);

        /* check is there any request coming into the device. */
        if(retval>0)
        {
            /* check is there any new request coming to CDI-Proxy then update the poll parameter. */
            if(pollfds[0].revents & POLLIN )
            {
                DBG_MSG(("CDIProxyTask: IPC Interrupr has come to CDI Proxy from some Client\n"));
                /* Just do a dumy reading from the fifo using the read pointer. */
                read(cdi_read_fd,dummyBuff,sizeof(dummyBuff));
                dataUpdated = true;
                /* This is the cleanEvent function call request then release the semaphore. */
                if(dummyBuff[0] == 0x11)
                {
                    DBG_MSG(("This will release the semaphore to make CleanEvent function non blocking\n"));
                    sem_post(&cdip_pollWaitSem);
                }
            }

            sem_wait(&cdip_sem);

            /* Check is there any read request coming for CDI devices. */
            for(retPollIndex = 1;retPollIndex<pollIndex;retPollIndex++)
            {
                /* There is some event which needs to be read from the device. */
                if(pollfds[retPollIndex].revents & POLLPRI )
                {
                    DBG_MSG(("CDIProxyTask: New event read request has come for the device descriptor %d",pollfds[retPollIndex].fd ));
                    /* This is for reading the events from the device */
                    for (cdiProxyIndex=0; cdiProxyIndex<CDIP_MAX_DEVICES; cdiProxyIndex++)
                    {
                        /* If for the particular device if there is any notification for events
                            then call the event reader function. */
                        if(pollfds[retPollIndex].fd == cdip_devices[cdiProxyIndex].fd)
                        {
                            CDIP_HandleEvent(cdiProxyIndex);
                            break;
                        }
                    }
                /* Since events are processed reset the read events. */
                pollfds[retPollIndex].revents = 0;
                }
            }
            sem_post(&cdip_sem);
        }
        /* If you want to increase the timeout then change the macro do enter directly. */
         /* OSTimeDly(CDI_PROXY_TASK_DELAY);  */
    }
}

/*iCDIP_ManageDeviceInstance is used to allocate or free a device instance for a particular device. Currently it is supported only for Contiguous memory device */
int iCDIP_ManageDeviceInstance( DEVICE_TYPE devtype, char* devname,unsigned char bCreate )
{
   int retval = CDIP_NOT_OK,count,devinstance;

  if ( NULL != devname )
  {
      switch ( devtype )
      {
         case DEVICE_CMD_BUFFER:
         {
               if (TRUE == bCreate)
               {
                  for ( count = 0; count < MAX_NUMBER_OF_CMD_SUPPORTED; ++count)
                  {
                     /*Only contiguousmemory1 will be used for MS as of now*/
                     if ( FALSE == ContigmemInstance[count] )
                     {
                        sprintf(devname ,"%s%d", CONTIGUOUS_MEM_DEVICE_X,count);
                        ContigmemInstance[count] = TRUE;
                     }
                  }
               }
               else
               {
                   count = strlen(devname);
                   devinstance = devname[count-1];
                   devinstance = devinstance - '0';
                   ContigmemInstance[devinstance] = FALSE;
               }

               retval = CDIP_OK;
         }
            break;
         default:
         {
             DBG_ERR(("iCDIP_ManageDeviceInstance device type(%d) passed is not supported ", devtype));
         }
      }
   }
   else
   {
             DBG_ERR(("iCDIP_ManageDeviceInstance devname passed is NULL"));
   }

   return retval;
}

/*iCDIP_GetPipeSize is used to get the Pipe's total capacity. */
int iCDIP_GetPipeSize(int  h_device)
{
    DBG_MSG(("iCDIP_GetPipeSize: "));
#ifdef F_GETPIPE_SZ
    return fcntl(h_device, F_GETPIPE_SZ);
#else
    return DEFAULT_PIPE_SIZE;
#endif
}

/*iCDIP_GetPipeCurrentLevel is used to get the current used size of the Pipe. */
int iCDIP_GetPipeCurrentLevel(int  h_device)
{
    int status,buffer_current_level=0;
    status = ioctl(h_device, FIONREAD, &buffer_current_level);
    DBG_MSG(("iCDIP_GetPipeCurrentLevel: %d ",buffer_current_level));
    return buffer_current_level;
}

/*******************************************************************************
 *
 *  Function Name : iCDIP_GetFDFromDevName
 *  Description   : It is used to get the proxy fd from device name.
 *  Parameters    : device_name(in) : device name to get the fd
                  : p_dev_fd(out) : proxy fd of device name.
 *  Changes       : none
 *  Returns       : CDIP_OK on success, CDIP_NOT_OK otherwise
 *
 ******************************************************************************/
int iCDIP_GetFDFromDevName (char *device_name, int *p_dev_fd)
{
    uint32_t hash = 0;
    int d;
    int rv = CDIP_OK;

    DBG_MSG(("iCDIP_GetFDFromDevName function called\n"));

    *p_dev_fd = -1;

    /* get pathname based id value */
    hash = CDIP_hash(device_name);

    for (d = 0; d < CDIP_MAX_DEVICES; d++)
    {
        /* retrieve the proxy fd of first client. */
        if (cdip_devices[d].dev_hash == hash)
        {
            *p_dev_fd = cdip_devices[d].clients[0].h_device;
            break;
        }
    }

    if (d == CDIP_MAX_DEVICES)
    {
        rv = CDIP_NOT_OK;
        DBG_ERR(("Max device reached. Fd not found"));
    }

    return rv;
}

