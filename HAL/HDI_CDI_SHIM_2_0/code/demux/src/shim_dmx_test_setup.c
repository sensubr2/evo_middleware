#define CDI_IOCTL_DEFINITIONS "ioctl_magic.h"

#include <fcntl.h>
#include <poll.h>
#include <semaphore.h>
#include <pthread.h>
#include <stdint.h>
#include <stdbool.h>
#include <sys/types.h>
#include <string.h>
#include <errno.h>
#include <stdarg.h>
#include <math.h>

#include "tuner.h"
#include "demuxcommon.h"
#include "demuxelementaryfilter.h"
#include "demuxdescrambler.h"
#include "demuxtpidfilter.h"
#include "clocksync.h"
#include "demuxclockfilter.h"
#include "decoderstreamformat.h"
#include "videodecoder.h"
#include "surface.h"
#include "viewport.h"
#include "blitter.h"
#include "blender.h"
#include "denc.h"
#include "audiodecoder.h"
#include "audiooutput.h"
#include "audiomixer.h"
#include "audiopostprocessor.h"
#include "dvihdmi.h"
#include "spdifformatter.h"
#include "scart.h"
#include "avmixer.h"
#include "hdmi.h"
#include "userinput.h"

#include "shim_dmx_common.h"

#define TUNER_PATH "/dev/nds/tuner0"
#define LNB_PATH "/dev/nds/lnb0"
#define DEMUX_PATH "/dev/nds/demux0"
#define TPID_PATH "/dev/nds/demux0/tpidfilter0"
#define FILTER_PATH "/dev/nds/demux0/elementaryfilter"
#define TSCHANNEL_PATH "/dev/nds/demux0/tschannel0"
#define CLOCK_SYNC_PATH "/dev/nds/clocksync0"
#define CLOCK_FILTER_PATH "/dev/nds/demux0/clockfilter0"
#define DESCRAMBLER_PATH "/dev/nds/demux0/icam0/descrambler"
#define TPID_PATH1 "/dev/nds/demux0/tpidfilter1"
#define TPID_PATHA "/dev/nds/demux0/tpidfilter2"
#define SURFACE_PATH "/dev/nds/surface1"
#define VIEWPORT_PATH "/dev/nds/viewport2"
#define HD_VIEWPORT_PATH "/dev/nds/viewport0"
#define VIDEO_PATH "/dev/nds/videodecoder0"
#define AUDIO_DECODER_PATH "/dev/nds/audiodecoder0"
#define AUDIO_MIXER_PATH "/dev/nds/audiomixer0"
#define AUDIO_OUTPUT_PATH "/dev/nds/avoutput0/audiooutput0"
#define BLENDER_PATH "/dev/nds/blender1"
#define HD_BLENDER_PATH "/dev/nds/blender0"
#define CVBS_PATH "/dev/nds/avoutput0/cvbscinch0"
#define DENC_PATH "/dev/nds/avoutput0/denc0"
#define AUDIO_PP_PATH "/dev/nds/audiopostprocessor0"
#define STEREO_PATH "/dev/nds/avoutput0/stereoaudiocinch0"
#define HDMI_PATH "/dev/nds/digitaloutput0/hdmi"
#define SPDIF_PATH "/dev/nds/digitaloutput0/spdifformatter0"
#define YUV_PATH "/dev/nds/avoutput0/componentcinch0"
#define SVIDEO_PATH "/dev/nds/avoutput0/ushiden0"
#define SCART_PATH "/dev/nds/avoutput0/scart0"
#define AV_MIXER_PATH "/dev/nds/avoutput0/avmixer0"
#define REMOTE_PATH "/dev/nds/userinputremote0"
#define SPDIFCINCH_PATH "/dev/nds/digitaloutput0/spdifcinch0"


#define STILL_SURFACE  (0) 
#define VIDEO_SURFACE  (1)
#define SURFACE_NUM 1
#define SD_BLENDER 1
#define HD_BLENDER 0

#define VIDEO_VIEWPORT_HD 0
#define HDVIEWPORT_GR 1
#define VIDEO_VIEWPORT_SD 2
#define SDVIEWPORT_GR 3


#if 0
#define VIDEO_PID (532)
#define PCR_PID    (532)
#define AUDIO_PID (632)
#else
#define VIDEO_PID (532)//(538)//(4353)
#define PCR_PID (532)//(4355)
#define AUDIO_PID (632) //(638)//
#endif

static int clocksyncFD;
static int clockfilterFD;
static int tunerFD;
static int lnbFD;
static int demuxFD;
static int DescramblerFD;
static int tpidFD, tpidFD1, tpidA;
static int filterFD;
static int audioFilterFD;
static int tschannelFD;
static int surfaceFD;
static int ViewPortFD, HDViewPortFD;
static int VideoFD;
static int AudioFD;
static int AudioOutFD;
static int blenderFD, HDBlenderFD;
static int DencFD;
static int AudioMixerFD;
static int audioPostProcessorFD;
static int stereoFD;
static int hdmiFD;
static int spdifFD;
static int cvbsFD;
static int yuvFD;
static int svideoFD;
static int scartFD;
static int avmixerFD;
static int RemoteFD;
static int spdifCinchFD;

static void setupTuner(void);
static void setupDemux(void);
static void setupClockSyncDevice(void);
static void setupSurface(void );
static void setupViewPort(void);
static void setupAudiodecoder(void);
static void setupVideodecoder(void);
static void setupBlender(void);
static void setupDenc(void);
static void setupDescrambler(void);
static void setupDigitalDisplay(void);

pthread_t threadIDHigh;
pthread_attr_t attrHigh;
static void* RemotePoll(void *data);


long int getTimeStamp(void)
{
    struct timeval time;
    int rval = 0;
    unsigned long timeStamp = 0;

    rval = gettimeofday(&time, 0);
    if((!time.tv_sec) && (!time.tv_usec))
    {
        DMX_DBG(DMX_ERR, "SCHED: timeval is ZERO\n");
        return -1;
    }
    if(rval)
    {
        DMX_DBG(DMX_ERR, "SCHED: gettimeofday FAILED!!, errno = %d\n", errno);
        return -1;
    }
    timeStamp = (time.tv_sec * 1000 + time.tv_usec/1000);

    return timeStamp;
}

int start_decoders(void){
    if(ioctl(VideoFD, VIDEO_DECODER_FLUSH_RATE_BUFFER) == -1)
    {
       // DMX_DBG(DMX_ERR, "VIDEO_DECODER_FLUSH_RATE_BUFFER ioctl failed, errno = %d\n", errno);
    }
    else
        DMX_DBG(DMX_MSG, "VIDEO_DECODER_FLUSH_RATE_BUFFER ioctl SUCCESS\n");

    if(ioctl(AudioFD, AUDIO_DECODER_FLUSH_RATE_BUFFER) == -1)
    {
       // DMX_DBG(DMX_ERR, "AUDIO_DECODER_FLUSH_RATE_BUFFER ioctl failed, errno = %d\n", errno);
    }
    else
        DMX_DBG(DMX_MSG, "AUDIO_DECODER_FLUSH_RATE_BUFFER ioctl SUCCESS\n");


   if(ioctl(VideoFD, VIDEO_DECODER_START) == -1)
   {
       // DMX_DBG(DMX_ERR, "VIDEO_DECODER_START ioctl failed, errno = %d\n", errno);
   }
   else
        DMX_DBG(DMX_MSG, "VIDEO_DECODER_START ioctl SUCCESS, timestamp = %ld\n", getTimeStamp());

   if(ioctl(AudioFD, AUDIO_DECODER_START) == -1)
   {
      //  DMX_DBG(DMX_ERR, "AUDIO_DECODER_START ioctl failed, errno = %d\n", errno);
   }
   else
        DMX_DBG(DMX_MSG, "AUDIO_DECODER_START ioctl SUCCESS\n");
    
   if(ioctl(VideoFD, VIDEO_DECODER_SUBSCRIBE_EVENTS, VIDEO_DECODER_EVENT_FRAME_DECODED | VIDEO_DECODER_EVENT_FRAME_PRESENTED
                                                            | VIDEO_DECODER_EVENT_NO_FRAME_TO_PRESENT
                                                            |    VIDEO_DECODER_EVENT_PARAMETER_CHANGE
                                                            | VIDEO_DECODER_EVENT_UNRECOVERABLE_ERROR
                                                            ) == -1)
   {
       // DMX_DBG(DMX_ERR, "VIDEO_DECODER_SUBSCRIBE_EVENTS ioctl failed, errno = %d\n", errno);
   }
   else
        DMX_DBG(DMX_MSG, "VIDEO_DECODER_SUBSCRIBE_EVENTS ioctl SUCCESS\n");

  return 0;
}

int stop_decoders(){
   if(ioctl(VideoFD, VIDEO_DECODER_STOP) == -1)
   {
       // DMX_DBG(DMX_ERR, "VIDEO_DECODER_STOP ioctl failed, errno = %d\n", errno);
   }
   else
        DMX_DBG(DMX_MSG, "VIDEO_DECODER_STOP ioctl SUCCESS, timestamp = %ld\n", getTimeStamp());

   if(ioctl(AudioFD, AUDIO_DECODER_STOP) == -1)
   {
      //  DMX_DBG(DMX_ERR, "AUDIO_DECODER_STOP ioctl failed, errno = %d\n", errno);
   }
   else
        DMX_DBG(DMX_MSG, "AUDIO_DECODER_STOP ioctl SUCCESS\n");
   return 0;
}

int configure_video_decoder(){
    stop_decoders();
    VideoDecoderConfigurationEx Config;
    Config.encodedFormat = VIDEO_DECODER_ENCODED_FORMAT_MPEG2;
    Config.source        = VIDEO_DECODER_INPUT_DEMUX;
    Config.streamFormat  = STREAM_FORMAT_MPEG_PES;
    Config.streamId      = VIDEO_DECODER_IGNORE_ID;
   if(ioctl(VideoFD, VIDEO_DECODER_CONFIGURE_EX, &Config) == -1)
   {
     DMX_DBG(DMX_ERR, "VIDEO_DECODER_CONFIGURE_EX ioctl failed, errno = %d\n", errno);
    }
    else
        DMX_DBG(DMX_MSG, "VIDEO_DECODER_CONFIGURE_EX ioctl SUCCESS\n");
   start_decoders();
   return 0;
}

int setup_cdi_devices()
{
    struct sched_param paramHigh = {3};
    uint32_t mode;

    setupTuner();
    VideoFD = open(VIDEO_PATH, O_RDWR);
    if(VideoFD)
    {
        DMX_DBG(DMX_MSG, "VIDEO OPEN SUCCESSFULL\n");
    }
    else
    {
        DMX_DBG(DMX_ERR, "VIDEO OPEN FAILED!!!\n");
    }

    /*setupDescrambler();*/
    setupClockSyncDevice();
    setupVideodecoder();
    setupAudiodecoder();    
    setupSurface();
    setupViewPort();
    setupBlender();
    setupDenc();
    setupDigitalDisplay();
#if 1
    RemoteFD = open(REMOTE_PATH, O_RDWR);
    if(RemoteFD)
    {
      DMX_DBG(DMX_MSG,"REMOTE OPEN SUCCESSFULL");
    }
    else
    {
      DMX_DBG(DMX_ERR,"REMOTE OPEN FAILED!!!, errno = %d\n", errno);
      return;
    }

    mode = USER_INPUT_MODE_COOKED;
    if( ioctl(RemoteFD, USER_INPUT_CONFIGURE, &mode) < 0 ) 
    {
        DMX_DBG(DMX_ERR,"USER_INPUT_CONFIGURE failed: %d\n", errno);
    }
    else
        DMX_DBG(DMX_MSG,"USER_INPUT_CONFIGURE SUCCESS\n");

    pthread_attr_init(&attrHigh);
    pthread_attr_setschedpolicy( &attrHigh, SCHED_RR);
    pthread_attr_setschedparam(&attrHigh, &paramHigh);

    if(pthread_create(&threadIDHigh, &attrHigh, RemotePoll, 0) != 0)
    {
        DMX_DBG(DMX_ERR,"High priority task creation FAILED!! os_err = %d\n", errno);
    }
    else
    {
        DMX_DBG(DMX_MSG,"Thread creation SUCCESS\n");
    }
#endif
    
}

void changeAudio(int i){
    static int16_t audio = 0;
    int maxAttenuation = 0;
    int rv = 0;
    if(i == 1) /*increment*/
        audio-=500;
    else
        audio+=500;

    rv = ioctl(AudioOutFD, AUDIO_OUTPUT_SET_ATTENUATION_EX, &audio);
    if(rv == -1){
        DMX_DBG(DMX_ERR, "AUDIO_OUTPUT_SET_ATTENUATION_EX failed!!, errno = %d\n", errno);
        return;
    }else
        DMX_DBG(DMX_MSG, "AUDIO_OUTPUT_SET_ATTENUATION_EX SUCCESS!!\n");
}

int channel_change_index = 0;
int max_channel_index = 2;

static void* RemotePoll(void *data)
{
     struct pollfd fds[1];
    int rc = 0;
    int readLength = 0;
    uint8_t buf[4];
    int events = 0;
        
    fds[0].fd = RemoteFD;
    fds[0].events = POLLIN;
    fds[0].revents = 0;
    DMX_DBG(DMX_MSG, "Inside RemotePoll\n");
    while(1)
    {
        rc = poll (fds,1,-1/* 2 seconds timeout */);
        if(rc > 0)
        {
            if(fds[0].revents & POLLIN)
            {
                readLength = read(RemoteFD, (void *)buf, 4);
                if(readLength  > 0)
                {
                    DMX_DBG(DMX_MSG, "Got an IR key press\n");
                    /*DMX_DBG(DMX_MSG, "key buff \nbuff[0] = %x\nbuff[1] = %x\nbuff[2] = %d\nbuff[3] = %x\n",
                        buf[0], buf[1], buf[2], buf[3]);*/
                    if((buf[0] == 0x01) && (buf[1] == 0xE3) && (buf[2] == 0x1)) /*KEY_ONE*/
                    {
                        DMX_DBG(DMX_MSG, "\nGOT USER_INPUT_KEY_ONE key press\n");
                        changeAudio(1);
                    }
                    if((buf[0] == 0x02) && (buf[1] == 0xE3) && (buf[2] == 0x1)) /*KEY_ONE*/
                    {
                        DMX_DBG(DMX_MSG, "\nGOT USER_INPUT_KEY_ONE key press\n");
                        changeAudio(0);
                    }
                    if((buf[0] == 0x06) && (buf[1] == 0xE0) && (buf[2] == 0x1)) /*CHANNEL_UP*/
                    {
                        DMX_DBG(DMX_MSG, "\nGOT USER_INPUT_CHANNEL_UP\n");
                        if((channel_change_index + 1) >= max_channel_index)
                            channel_change_index = 0;
                        else
                            channel_change_index++;
                        do_channel_change(0, channel_change_index);
                    }
                    if((buf[0] == 0x07) && (buf[1] == 0xE0) && (buf[2] == 0x1)) /*CHANNEL_DOWN*/
                    {
                        DMX_DBG(DMX_MSG, "\nGOT USER_INPUT_CHANNEL_DOWN\n");
                        if((channel_change_index - 1) < 0)
                            channel_change_index = max_channel_index - 1;
                        else
                            channel_change_index--;
                        do_channel_change(0, channel_change_index);
                    }                        
                }
            }
        }
        usleep(10000);
    }
}

void request_tuner_tune(int mode, uint32_t frequency, int fec, int inversion, int symrate){
    TunerTune tune;

    tune.mode = mode;
    tune.u.DVBS.frequency = frequency;
    tune.u.DVBS.fec = fec;
    tune.u.DVBS.inversion = inversion;
    tune.u.DVBS.symbolRate = symrate;
    if(ioctl(tunerFD, TUNER_TUNE, &tune) == -1)
   {
      DMX_DBG(DMX_ERR, "TUNER_TUNE failed with error=%d\n",errno);
   }
   else
   {
      DMX_DBG(DMX_MSG, "TUNER_TUNE  (%d), (%d) SUCCESS\n", tune.u.DVBS.frequency, tune.u.DVBS.symbolRate);
   }

    if(ioctl(tunerFD, TUNER_SUBSCRIBE_EVENTS, TUNER_EVENT_CARRIER_LOCKED|
                                                            TUNER_EVENT_SYNC_LOCKED |
                                                            TUNER_EVENT_DEMOD_LOCKED) == -1)
   {
      DMX_DBG(DMX_ERR, "TUNER_SUBSCRIBE_EVENTS failed with error=%d\n",errno);
   }
   else
   {
      DMX_DBG(DMX_MSG, "TUNER_SUBSCRIBE_EVENTS SUCCESS\n");
   }

   if(1)
   {
         struct pollfd fds[1];
         int rc = 0;
         int event;
         fds[0].fd = tunerFD;
         fds[0].events = POLLPRI;

         rc = poll (fds,1,2000/* 2 seconds timeout */);
         if ((rc == 1) && ((fds[0].revents & POLLPRI) == POLLPRI))
         {
            rc = ioctl (tunerFD, TUNER_GET_EVENTS, &event);
            if ((event & TUNER_EVENT_CARRIER_LOCKED))
            {
               DMX_DBG(DMX_MSG, "-----TUNER_EVENT_CARRIER_LOCKED\n");
            }
            if ((event & TUNER_EVENT_SYNC_LOCKED))
            {
               DMX_DBG(DMX_MSG, "-----TUNER_EVENT_SYNC_LOCKED\n");
            }
            if ((event & TUNER_EVENT_DEMOD_LOCKED))
            {
               DMX_DBG(DMX_MSG, "-----TUNER_EVENT_DEMOD_LOCKED\n");
            }
             
         }
         else
         {
            DMX_DBG(DMX_ERR, "TUNER_POLL timedout or resulted error, errno = %d rc = %d\n", errno, rc);
         }
    }   

}

static void setupTuner(void)
{
    int lnbID = 1;
    TunerTune tune;
    TunerCaps caps;
    
    lnbFD = open(LNB_PATH, O_RDWR);
    if(lnbFD > 0)
    {
      DMX_DBG(DMX_MSG, "LNB OPEN SUCCESSFULL\n");
   }
   else
   {
      DMX_DBG(DMX_ERR, "LNB OPEN FAILED!!!, errno = %d\n", errno);
      return;
   }

    tunerFD = open(TUNER_PATH, O_RDWR);
    if(tunerFD > 0)
    {
      DMX_DBG(DMX_MSG, "TUNER OPEN SUCCESSFULL\n");
   }
   else
   {
      DMX_DBG(DMX_ERR, "TUNER OPEN FAILED!!!, errno = %d\n", errno);
      return;
   }


    if(ioctl(tunerFD, TUNER_ATTACH_LNB, 0) == -1)
   {
      DMX_DBG(DMX_ERR, "TUNER_ATTACH_LNB failed with error=%d\n",errno);
   }
   else
   {
      DMX_DBG(DMX_MSG, "TUNER_ATTACH_LNB SUCCESS\n");
   }

    tune.mode = TUNER_MODE_SAT_DVB_S;
    tune.u.DVBS.frequency = (uint32_t)1166000; /* 1729000;*/
    tune.u.DVBS.fec = TUNER_FEC_3_4;
    tune.u.DVBS.inversion = TUNER_INVERSION_AUTO;
    tune.u.DVBS.symbolRate = 27500000;
    if(ioctl(tunerFD, TUNER_TUNE, &tune) == -1)
   {
      DMX_DBG(DMX_ERR, "TUNER_TUNE failed with error=%d\n",errno);
   }
   else
   {
      DMX_DBG(DMX_MSG, "TUNER_TUNE  (%d), (%d) SUCCESS\n", tune.u.DVBS.frequency, tune.u.DVBS.symbolRate);
   }

    if(ioctl(tunerFD, TUNER_SUBSCRIBE_EVENTS, TUNER_EVENT_CARRIER_LOCKED|
                                                            TUNER_EVENT_SYNC_LOCKED |
                                                            TUNER_EVENT_DEMOD_LOCKED) == -1)
   {
      DMX_DBG(DMX_ERR, "TUNER_SUBSCRIBE_EVENTS failed with error=%d\n",errno);
   }
   else
   {
      DMX_DBG(DMX_MSG, "TUNER_SUBSCRIBE_EVENTS SUCCESS\n");
   }

   if(1)
   {
         struct pollfd fds[1];
         int rc = 0;
         int event;
         fds[0].fd = tunerFD;
         fds[0].events = POLLPRI;

         rc = poll (fds,1,2000/* 2 seconds timeout */);
         if ((rc == 1) && ((fds[0].revents & POLLPRI) == POLLPRI))
         {
            rc = ioctl (tunerFD, TUNER_GET_EVENTS, &event);
            if ((event & TUNER_EVENT_CARRIER_LOCKED))
            {
               DMX_DBG(DMX_MSG, "-----TUNER_EVENT_CARRIER_LOCKED\n");
            }
            if ((event & TUNER_EVENT_SYNC_LOCKED))
            {
               DMX_DBG(DMX_MSG, "-----TUNER_EVENT_SYNC_LOCKED\n");
            }
            if ((event & TUNER_EVENT_DEMOD_LOCKED))
            {
               DMX_DBG(DMX_MSG, "-----TUNER_EVENT_DEMOD_LOCKED\n");
            }
             
         }
         else
         {
            DMX_DBG(DMX_ERR, "TUNER_POLL timedout or resulted error, errno = %d rc = %d\n", errno, rc);
         }
    }   
}


static void setupClockSyncDevice(void)
{
    DeviceName deviceName;
    int clocksyncID = 0;
    int tpidfilterid = 0;
    int tschannelID = 0;
    int pid = PCR_PID; //0x210;
    
    clocksyncFD = open(CLOCK_SYNC_PATH, O_RDWR);
    if(clocksyncFD)
    {
      DMX_DBG(DMX_MSG, "clocksyncFD OPEN SUCCESSFULL\n");
   }
   else
   {
      DMX_DBG(DMX_ERR, "clocksyncFD OPEN FAILED!!!, errno = %d\n", errno);
      return;
   }

}


static void setupVideodecoder(void)
{
    int result;
    int i,rval,j;
    uint32_t version;
    VideoDecoderCaps caps;
    VideoDecoderConfigurationEx Config;
    
    DMX_DBG(DMX_MSG, "Enter SetupIframeDecoder \n");
    /*VideoFD = open(VIDEO_PATH, O_RDWR);
    if(VideoFD)
    {
        DMX_DBG(DMX_MSG, "VIDEO OPEN SUCCESSFULL\n");
    }
    else
    {
        DMX_DBG(DMX_MSG, "VIDEO OPEN FAILED!!!\n");
    }*/

    Config.encodedFormat = VIDEO_DECODER_ENCODED_FORMAT_MPEG2;
    Config.source            = VIDEO_DECODER_INPUT_DEMUX;
    Config.streamFormat  = STREAM_FORMAT_MPEG_PES;
    Config.streamId        = VIDEO_DECODER_IGNORE_ID;
   if(ioctl(VideoFD, VIDEO_DECODER_CONFIGURE_EX, &Config) == -1)
   {
     DMX_DBG(DMX_ERR, "VIDEO_DECODER_CONFIGURE_EX ioctl failed, errno = %d\n", errno);
    }
    else
        DMX_DBG(DMX_MSG, "VIDEO_DECODER_CONFIGURE_EX ioctl SUCCESS\n");

   if(ioctl(VideoFD, VIDEO_DECODER_ATTACH_CLOCK_SYNC, 0) == -1)
   {
     DMX_DBG(DMX_ERR, "VIDEO_DECODER_ATTACH_CLOCK_SYNC ioctl failed, errno = %d\n", errno);
    }
    else
        DMX_DBG(DMX_MSG, "VIDEO_DECODER_ATTACH_CLOCK_SYNC ioctl SUCCESS\n");

}


static void setupAudiodecoder(void)
{
    AudioDecoderConfigurationEx2 config;
    DeviceName deviceName;
    AudioMixerAttachment Mixerattach;
    AudioMixerPortAttenuation pAttenuation;
    ConnectionName sourcedev;
    AudioMixerConfiguration config1;
    AudioMixerPortConfiguration portconfig;
    AudioMixerPortAttach portattach;
    
    char device[64];
    uint8_t routeIndex = 0;
    
    AudioFD = open(AUDIO_DECODER_PATH, O_RDWR);
    if(AudioFD>0)
    {
        DMX_DBG(DMX_MSG, "AUDIO OPEN SUCCESSFULL\n");
    }
    else
    {
        DMX_DBG(DMX_ERR, "AUDIO OPEN FAILED!!!\n");
    }

    config.encodedFormat = AUDIO_DECODER_ENCODED_MPEG;
    config.source            = AUDIO_DECODER_INPUT_DEMUX;
    config.streamFormat    = STREAM_FORMAT_MPEG_PES;
    config.streamId        = AUDIO_DECODER_IGNORE_ID;
    if(ioctl(AudioFD, AUDIO_DECODER_CONFIGURE_EX2, &config) == -1)
    {
        DMX_DBG(DMX_ERR, "AUDIO_DECODER_CONFIGURE_EX2 FAILED!!!\n");
    }
    else
        DMX_DBG(DMX_MSG, "AUDIO_DECODER_CONFIGURE_EX2 SUCCESS\n");

    if(ioctl(AudioFD, AUDIO_DECODER_ATTACH_CLOCK_SYNC, 0) == -1)
    {
        DMX_DBG(DMX_ERR, "AUDIO_DECODER_ATTACH_CLOCK_SYNC FAILED!!!\n");
    }
    else
        DMX_DBG(DMX_MSG, "AUDIO_DECODER_ATTACH_CLOCK_SYNC SUCCESS\n");


    AudioMixerFD = open(AUDIO_MIXER_PATH, O_RDWR);
    if(AudioMixerFD>0)
    {
        DMX_DBG(DMX_MSG, "AUDIO_MIXER OPEN SUCCESSFULL\n");
    }
    else
    {
        DMX_DBG(DMX_ERR, "AUDIO_MIXER FAILED %d!!!\n",errno);
    }

    config1.downMixStrategy=AUDIO_MIXER_DOWNMIX_DEFAULT;
    config1.outputFormat=AUDIO_MIXER_OUTPUT_FORMAT_2CH;
    if(ioctl(AudioMixerFD, AUDIO_MIXER_CONFIGURE, &config) == -1)
    {
        DMX_DBG(DMX_ERR, "AUDIO_MIXER_CONFIGURE FAILED!!! %d\n",errno);
    }
    else
        DMX_DBG(DMX_MSG, "AUDIO_MIXER_CONFIGURE SUCCESS\n");


    /*configure the first port*/
    portconfig.portIndex=0;
    portconfig.attenuation=0;
    if(ioctl(AudioMixerFD, AUDIO_MIXER_MIX_CONFIGURE, &portconfig) == -1)
    {
        DMX_DBG(DMX_ERR, "AUDIO_MIXER_MIX_CONFIGURE FAILED %d !!!\n",errno);
    }
    else
        DMX_DBG(DMX_MSG, "AUDIO_MIXER_CONFIGURE SUCCESS\n");

    

    /*attach the audio decoder to the port*/
    strcpy(device,AUDIO_DECODER_PATH);
    portattach.portIndex=0;
    portattach.device.name=device;
    portattach.device.length=strlen(device);
    if(ioctl(AudioMixerFD, AUDIO_MIXER_PORT_ATTACH, &portattach) == -1)
    {
        DMX_DBG(DMX_ERR, "AUDIO_MIXER_PORT_ATTACH FAILED %d !!!\n",errno);
    }
    else
     {   
        DMX_DBG(DMX_MSG, "AUDIO_MIXER_PORT_ATTACH SUCCESS  %d %s\n",portattach.portIndex,portattach.device);
       } 



    /*audio output*/

    AudioOutFD = open(AUDIO_OUTPUT_PATH, O_RDWR);
    if(AudioOutFD>0)
    {
        DMX_DBG(DMX_MSG, "AUDIO_OUT OPEN SUCCESSFULL\n");
    }
    else
    {
        DMX_DBG(DMX_ERR, "AUDIO_OUT OPEN FAILED!!!\n");
    }

    {
        int rv = 0;
        AudioOutputCapsEx capsEx;
        AudioOutputCapsV1 capsV1;

        capsEx.version = AUDIO_OUTPUT_CAP_V1;
        capsEx.capability = &capsV1;
        capsEx.capabilitySize = sizeof(capsV1);
        rv = ioctl(AudioOutFD, AUDIO_OUTPUT_GET_CAPS_EX, &capsEx);
        if(rv == -1){
            DMX_DBG(DMX_ERR, "AUDIO_OUTPUT_GET_CAPS_EX failed!!, errno = %d\n", errno);
            return;
        }

        DMX_DBG(DMX_MSG, "MAX attenuation is  = %d, attenuation step = %d\n", capsV1.attenuationMax, capsV1.attenuationStep);

    }

    sourcedev.device.name=device;
    sourcedev.device.length=64U;
    sourcedev.connectionIndex=0;
    if(ioctl(AudioOutFD,AUDIO_OUTPUT_GET_CONNECTION_NAME,&sourcedev)==-1)
    {
        DMX_DBG(DMX_ERR, "AUDIO_OUTPUT_GET_CONNECTION_NAME FAILED!!!, errno = %d\n", errno);
    }
    else
        DMX_DBG(DMX_MSG, "AUDIO_OUTPUT_GET_CONNECTION_NAME SUCCESS, connection name = %s\n", sourcedev.device.name);

    if(ioctl(AudioOutFD, AUDIO_OUTPUT_ATTACH_SOURCE, &sourcedev.device) == -1)
    {
        DMX_DBG(DMX_ERR, "AUDIO_OUTPUT_ATTACH_SOURCE FAILED!!!, errno = %d\n", errno);
    }
    else
        DMX_DBG(DMX_MSG, "AUDIO_OUTPUT_ATTACH_SOURCE SUCCESS\n");

    stereoFD = open(STEREO_PATH, O_RDWR);
    if(stereoFD>0)
    {
        DMX_DBG(DMX_MSG, "STEREO OPEN SUCCESSFULL\n");
    }
    else
    {
        DMX_DBG(DMX_ERR, "STEREO OPEN FAILED!!!\n");
    }
/*


    spdifFD = open(SPDIF_PATH, O_RDWR);
    if(spdifFD>0)
    {
        DMX_DBG(DMX_MSG, "SPDIF OPEN SUCCESSFULL\n");
    }
    else
    {
        DMX_DBG(DMX_ERR, "SPDIF OPEN FAILED!!!\n");
    }

            spdifCinchFD = open(SPDIFCINCH_PATH, O_RDWR);
    if(spdifCinchFD<0)
    {
         DMX_DBG(DMX_ERR, "SPDIF CINCH OPEN FAILED %d!!!\n",errno);
        
    }
    else
    {
        DMX_DBG(DMX_MSG, "SPDIF CINCH OPEN SUCCESSFULL %d \n",spdifCinchFD);
       
    }

    
    {
        SPDIFAttachmentsEx attachArgs = {
            .audioDecoderId = 0,
            .audioMixerId = 0
        };
        uint8_t audioMode = DIGITAL_AUDIO_MODE_IEC60958;

        #if 0
        uint8_t audioDecIds[4], audioMixIds[4];
        SPDIFAttachmentIds connIds = {
            .audioDecoderIds = audioDecIds,
            .audioMixerIds = audioMixIds
        };
        
        if(ioctl(spdifFD, SPDIF_FORMATTER_GET_CONNECTION_IDS, &connIds) == -1){
            DMX_DBG(DMX_MSG, "SPDIF_FORMATTER_GET_CONNECTION_IDS failed!!\n");
            return;
        }else {
            int i = 0;
            DMX_DBG(DMX_MSG, "SPDIF_FORMATTER_GET_CONNECTION_IDS is SUCCESSFULL!!\n");
            while(i < 4){
                DMX_DBG(DMX_MSG, "%d : audioMixID = %d, audioDecoderID = %d\n", i+1, audioMixIds[i], audioDecIds[0]);
                i++;
            }
        }
        #endif
        
        if(ioctl(spdifFD, SPDIF_FORMATTER_ATTACH_EX, &attachArgs) == -1){
            DMX_DBG(DMX_ERR, "SPDIF_FORMATTER_ATTACH_EX failed!!\n");
            return;
        }else {
            DMX_DBG(DMX_MSG, "SPDIF_FORMATTER_ATTACH_EX is SUCCESSFULL!!\n");
        }

        if(ioctl(spdifFD, SPDIF_FORMATTER_SET_AUDIO_MODE_EX, &audioMode) == -1){
            DMX_DBG(DMX_ERR, "SPDIF_FORMATTER_SET_AUDIO_MODE_EX failed!!\n");
            return;
        }else {
            DMX_DBG(DMX_MSG, "SPDIF_FORMATTER_SET_AUDIO_MODE_EX is SUCCESSFULL!!\n");
        }

        #if 1
         int16_t attenuation=0;
        if(ioctl(spdifFD, SPDIF_FORMATTER_SET_ATTENUATION_EX, &attenuation) == -1){
            DMX_DBG(DMX_ERR, "SPDIF_FORMATTER_SET_ATTENUATION_EX failed!!\n");
            return;
        }else {
            DMX_DBG(DMX_MSG, "SPDIF_FORMATTER_SET_ATTENUATION_EX is SUCCESSFULL!!\n");
        }
        #endif

         if(ioctl(spdifFD, SPDIF_FORMATTER_MUTE_CONTROL,0) == -1){
            DMX_DBG(DMX_ERR, "SPDIF_FORMATTER_MUTE_CONTROL failed!!\n");
            return;
        }else {
            DMX_DBG(DMX_MSG, "SPDIF_FORMATTER_MUTE_CONTROL is SUCCESSFULL!!\n");
        }     
    }    
*/
}


void setupSurface(void )
{
    int retval;
    int rv;
    int i;
    uint8_t numVideoSurfaces = 0;
    uint8_t numIframeSurfaces = 0;
    uint8_t numOSDSurfaces = 0;
    uint32_t version;
    SurfaceCapsEx caps;
    uint32_t functionalityMask;
    DeviceName deviceName;
    SurfaceConfiguration Config;

    DMX_DBG(DMX_MSG, "Entering SetupSurface");

    surfaceFD = open(SURFACE_PATH,O_RDWR);
    if(surfaceFD > 0)
    {
        DMX_DBG(DMX_MSG, "SURFACE OPEN SUCCESSFULL\n");
    }
    else
    {
        DMX_DBG(DMX_ERR, "SURFACE OPEN FAILED!!!\n");
    }

    if(ioctl(surfaceFD, SURFACE_GET_CAPS_EX_VERSIONS, &version)==-1)
    {
        DMX_DBG(DMX_ERR, "SURFACE GET_CAPS_EX_VER FAILED!!!\n");
    }
    else
        DMX_DBG(DMX_MSG, "SURFACE GET_CAPS_EX_VER SUCCESS\n");

    if(version & SURFACE_CAP_V1)
    {
        caps.version=SURFACE_CAP_V1;
        caps.capabilitySize=sizeof(SurfaceCapsV1);
        caps.capability=malloc(sizeof(SurfaceCapsV1));

        if(ioctl(surfaceFD, SURFACE_GET_CAPS_EX, &caps)==-1)
        {
            DMX_DBG(DMX_ERR, "SURFACE GET_CAPS_EX FAILED!!!\n");
        }
        else
            DMX_DBG(DMX_MSG, "SURFACE GET_CAPS_EX SUCCESS\n");

        functionalityMask=((SurfaceCapsV1 *)(caps.capability))->functionalityMask;
        if(functionalityMask & SURFACE_FEATURE_VIDEO){
            DMX_DBG(DMX_MSG, "THE SURFACE OPENED SUPPORTS VIDEO\n");
        }else
            DMX_DBG(DMX_MSG, "THE SURFACE DOESNT SUPPORT VIDEO\n");
    }

    deviceName.length = strlen("/dev/nds/videodecoder0") + 1;
    deviceName.name   = "/dev/nds/videodecoder0";
    if(ioctl(surfaceFD,SURFACE_ATTACH_DECODER,&deviceName)==-1)    
    {
        DMX_DBG(DMX_ERR, "ioctl SURFACE_ATTACH_DECODER FAILED!! errno = %d\n", errno);
    }
    else
    {
        DMX_DBG(DMX_MSG, "ioctl SURFACE_ATTACH_DECODER SUCCESS\n");
    }

    
    Config.clutFormat = 0;
    Config.pixelFormat = PIXEL_FORMAT_CbY0CrY1_8888;
    Config.dimension.height=1080;
    Config.dimension.width=1920;                     
    rv = ioctl(surfaceFD, SURFACE_CONFIGURE, &Config);
    if(rv < 0)
    {
        DMX_DBG(DMX_ERR, " SURFACE_CONFIGURE ioctl failed, rv = %d, errno = %d\n", rv, errno);
    }
    else
    {
        DMX_DBG(DMX_MSG, "VoSurfaceSetConfig: Set the surface config successfully\n");
    }
}



void setupViewPort(void)
{
    int retval;
    int i;
    int numStillViewport=0;
    uint32_t version;
    ViewportCapsEx caps;
    uint32_t functionalityMask;
    ViewportAttach viewport_attach;
    int surfaceIDs[5];

    DMX_DBG(DMX_MSG, "Entering setupViewports\n");

    ViewPortFD = open(VIEWPORT_PATH, O_RDWR);
    if(ViewPortFD)
    {
        DMX_DBG(DMX_MSG, "VIEWPORT OPEN SUCCESSFULL\n");
    }
    else
    {
        DMX_DBG(DMX_ERR, "VIEWPORT OPEN FAILED!!!\n");
    }
#if 0    
    if(ioctl(ViewPortFD, VIEWPORT_GET_CAPS_EX_VERSIONS, &version)==-1)
    {
        DMX_DBG(DMX_MSG,"VIEWPORT GET_CAPS_EX_VER FAILED!!!\n");
    }
    else
        DMX_DBG(DMX_MSG,"VIEWPORT GET_CAPS_EX_VER SUCCESS\n");

    if(version & VIEWPORT_CAP_V0)
    {
        caps.version=VIEWPORT_CAP_V0;
        caps.capabilitySize=sizeof(ViewportCapsEx);
        caps.capability=malloc(sizeof(ViewportCapsEx));

        if(ioctl(ViewPortFD, VIEWPORT_GET_CAPS_EX, &caps)==-1)
        {
           DMX_DBG(DMX_ERR,"VIEWPORT GET_CAPS_EX FAILED!!!\n");
        }
        else
            DMX_DBG(DMX_MSG,"VIEWPORT GET_CAPS_EX SUCCESS\n");

        functionalityMask=((ViewportCapsV0 *)(caps.capability))->functionalityMask;
        if(functionalityMask & VIEWPORT_FEATURE_VIDEO)
            DMX_DBG(DMX_MSG,"THE VIEWPORT OPENED SUPPORTS VIDEO\n");
        else
            DMX_DBG(DMX_MSG,"THE VIEWPORT DOESNT SUPPORT VIDEO\n");
    }

#endif
    viewport_attach.flipFlag = VIEWPORT_FLIP_NONE;
    viewport_attach.surfaceId= 1;
    if(ioctl(ViewPortFD, VIEWPORT_ATTACH_SURFACE, &viewport_attach)==-1)
    {
        DMX_DBG(DMX_ERR, "VIEWPORT VIEWPORT_ATTACH_SURFACE FAILED!!!, errno = %d\n", errno);
    }
    else
        DMX_DBG(DMX_MSG, "VIEWPORT VIEWPORT_ATTACH_SURFACE SUCCESS\n");

   /****************** HD VIEWPORT **************/
    HDViewPortFD = open(HD_VIEWPORT_PATH, O_RDWR);
    if(HDViewPortFD)
    {
        DMX_DBG(DMX_MSG, "HD VIEWPORT OPEN SUCCESSFULL\n");
    }
    else
    {
        DMX_DBG(DMX_ERR, "HD VIEWPORT OPEN FAILED!!!\n");
    }
#if 0

    if(ioctl(HDViewPortFD, VIEWPORT_GET_CAPS_EX_VERSIONS, &version)==-1)
    {
        DMX_DBG(DMX_MSG, "HD VIEWPORT GET_CAPS_EX_VER FAILED!!!\n");
    }
    else
        DMX_DBG(DMX_MSG, "HD VIEWPORT GET_CAPS_EX_VER SUCCESS\n");

    if(version & VIEWPORT_CAP_V0)
    {
        caps.version=VIEWPORT_CAP_V0;
        caps.capabilitySize=sizeof(ViewportCapsEx);
        caps.capability=malloc(sizeof(ViewportCapsEx));

        if(ioctl(HDViewPortFD, VIEWPORT_GET_CAPS_EX, &caps)==-1)
        {
            DMX_DBG(DMX_MSG, "HD VIEWPORT GET_CAPS_EX FAILED!!!\n");
        }
        else
            DMX_DBG(DMX_MSG, "HD VIEWPORT GET_CAPS_EX SUCCESS\n");

        functionalityMask=((ViewportCapsV0 *)(caps.capability))->functionalityMask;
        if(functionalityMask & VIEWPORT_FEATURE_VIDEO)
            DMX_DBG(DMX_MSG, "THE HD VIEWPORT OPENED SUPPORTS VIDEO\n");
        else
            DMX_DBG(DMX_MSG, "THE HD VIEWPORT DOESNT SUPPORT VIDEO\n");
    }

#endif

    viewport_attach.flipFlag = VIEWPORT_FLIP_NONE;
    viewport_attach.surfaceId= 1;
    if(ioctl(HDViewPortFD, VIEWPORT_ATTACH_SURFACE, &viewport_attach)==-1)
    {
        DMX_DBG(DMX_ERR, "HD VIEWPORT VIEWPORT_ATTACH_SURFACE FAILED!!!, errno = %d\n", errno);
    }
    else
        DMX_DBG(DMX_MSG, "HD VIEWPORT VIEWPORT_ATTACH_SURFACE SUCCESS\n");

}


void setupBlender(void)
{
    uint8_t zlist[32];
    Dimension pDimension;
    SPDIFAttachments spdifAttach;
    SPDIFAudioConfiguration spdifAudioMode;
    
    blenderFD = open(BLENDER_PATH, O_RDWR);
    if(blenderFD)
    {
        DMX_DBG(DMX_MSG, "BLENDER OPEN SUCCESSFULL\n");
    }
    else
    {
        DMX_DBG(DMX_ERR, "BLENDER OPEN FAILED!!!, errno = %d\n", errno);
    }

    pDimension.height = 576;
    pDimension.width  = 720;
    if(ioctl(blenderFD,BLENDER_SET_CANVAS_DIMENSIONS,&pDimension)==-1)
    {
        DMX_DBG(DMX_ERR, "VoBlenderSetCanvasDimensions ioctl BLENDER_SET_CANVAS_DIMENSIONS failed err %d",errno);
    }
    else
        DMX_DBG(DMX_MSG, "VoBlenderSetCanvasDimensions ioctl BLENDER_SET_CANVAS_DIMENSIONS SUCCESS\n");

    memset(zlist, (uint8_t)BLENDER_ZLIST_ENTRY_NULL, sizeof(zlist));
    zlist[1] = VIDEO_VIEWPORT_SD;
    DMX_DBG(DMX_MSG,  "BLENDER_SET_ZLIST( Video )\n" );

    if( ioctl(blenderFD, BLENDER_SET_ZLIST_EX, zlist) < 0 ) 
    {
        DMX_DBG(DMX_ERR, " ioctl(BLENDER_SET_ZLIST) failed: %d\n", errno);
    }
    else
        DMX_DBG(DMX_MSG,  " ioctl(BLENDER_SET_ZLIST) SUCCESS\n");

    HDBlenderFD = open(HD_BLENDER_PATH, O_RDWR);
    if(HDBlenderFD)
    {
        DMX_DBG(DMX_MSG, "HD BLENDER OPEN SUCCESSFULL\n");
    }
    else
    {
        DMX_DBG(DMX_ERR, "HD BLENDER OPEN FAILED!!!, errno = %d\n", errno);
        return;
    }

    #if 0

    spdifFD = open(SPDIF_PATH, O_RDWR);
    if(spdifFD)
    {
        DMX_DBG(DMX_MSG, "SPDIF OPEN SUCCESSFULL\n");
    }
    else
    {
        DMX_DBG(DMX_MSG, "SPDIF OPEN FAILED!!!, errno = %d\n", errno);
        return;
    }

    spdifAttach.audioDecoderId = 0;
    spdifAttach.audioMixerId    = 0;
    if( ioctl(spdifFD, SPDIF_FORMATTER_ATTACH, &spdifAttach) < 0 ) 
    {
        DMX_DBG(DMX_MSG,  "SPDIF_FORMATTER_ATTACH failed: %d\n", errno);
    }
    else
        DMX_DBG(DMX_MSG,  "SPDIF_FORMATTER_ATTACH SUCCESS\n");

    spdifAudioMode.audioMode = DIGITAL_AUDIO_MODE_IEC60958;
    spdifAudioMode.sourceDevice = 0;
    if( ioctl(spdifFD, SPDIF_FORMATTER_SET_AUDIO_MODE, &spdifAudioMode) < 0 ) 
    {
        DMX_DBG(DMX_MSG,  "SPDIF_FORMATTER_SET_AUDIO_MODE failed: %d\n", errno);
    }
    else
        DMX_DBG(DMX_MSG,  "SPDIF_FORMATTER_SET_AUDIO_MODE SUCCESS\n");
    #endif

    pDimension.height = 1080;
    pDimension.width  = 1920;
    if(ioctl(HDBlenderFD,BLENDER_SET_CANVAS_DIMENSIONS,&pDimension)==-1)
    {
        DMX_DBG(DMX_ERR, "HD ioctl BLENDER_SET_CANVAS_DIMENSIONS failed err %d",errno);
    }
    else
        DMX_DBG(DMX_MSG, "HD ioctl BLENDER_SET_CANVAS_DIMENSIONS SUCCESS\n");

    memset(zlist, (uint8_t)BLENDER_ZLIST_ENTRY_NULL, sizeof(zlist));
    zlist[1] = VIDEO_VIEWPORT_HD;
    DMX_DBG(DMX_MSG,  "BLENDER_SET_ZLIST( Video )\n" );

    if( ioctl(HDBlenderFD, BLENDER_SET_ZLIST_EX, zlist) < 0 ) 
    {
        DMX_DBG(DMX_ERR,  "HD ioctl(BLENDER_SET_ZLIST) failed: %d\n", errno);
    }
    else
        DMX_DBG(DMX_MSG,  "HD ioctl(BLENDER_SET_ZLIST) SUCCESS\n");
    
}


void setupDenc(void)
{
    int retval;
    int rv,i,temp;
    uint8_t dacs_cfg_index,blenderID=0xff;
    DencCaps caps;
    DACsConfiguration DacsConfig;
    DencAttachment attach;
    DencStandardParams standard;
    uint32_t CapsVersion = 0;
    DencCapsEx CapsEx;
    DencCapsV3 V3Caps;
    DencInputConfiguration InputConfig;
    DencInputCaps InputCaps;
    DencInputCaps InputCapsIndex0;
    uint32_t scartVideoFormat = 0;


    //OPENING ALL THE OUTLET DEVICES
     
    //
    
    DencFD = open(DENC_PATH, O_RDWR);
    if(DencFD)
    {
        DMX_DBG(DMX_MSG, "DENC OPEN SUCCESSFULL\n");
    }
    else
    {
        DMX_DBG(DMX_ERR, "DENC OPEN FAILED!!!, errno = %d\n", errno);
        return;
    }

    #if 1
    if(ioctl(DencFD, DENC_GET_CAPS_EX_VERSIONS, &CapsVersion) == -1)
    {
        DMX_DBG(DMX_ERR, "DENC_GET_CAPS_EX_VERSIONS failed with error=%d",errno);
    }
    else
    {
        DMX_DBG(DMX_MSG, "DENC_GET_CAPS_EX_VERSIONS SUCCESS, capsVersion = %d\n", CapsVersion);
    }

    if(CapsVersion & DENC_CAP_V3){
        DMX_DBG(DMX_MSG, "V3 caps SUPORTED\n");
    }
    else
    {
        DMX_DBG(DMX_MSG, "V3 caps not SUPPORTED\n");
        return;
    }
    
    CapsEx.version = DENC_CAP_V3;
    CapsEx.capability = &V3Caps;
    CapsEx.capabilitySize = sizeof(DencCapsV3);
    if(ioctl(DencFD, DENC_GET_CAPS_EX, &CapsEx) == -1)
    {
        DMX_DBG(DMX_ERR, "DENC_GET_CAPS_EX failed with error=%d",errno);
    }
    else
    {
        DMX_DBG(DMX_MSG, "DENC_GET_CAPS_EX SUCCESS\n");
        DMX_DBG(DMX_MSG, "\n******** SUPER DENC *******\n");
        DMX_DBG(DMX_MSG, " Features = %d\n supportedFormats = %d\n numInputs = %d\n",
            V3Caps.features, V3Caps.supportedOutputFormats, V3Caps.numInputs);
        DMX_DBG(DMX_MSG, " NumDACS = %d\n NumDACSConfiguration = %d\n NumBlenderConn = %d\n", 
            V3Caps.numDACs, V3Caps.numDACsConfigurations, V3Caps.numBlenderConnections);
        DMX_DBG(DMX_MSG, "**************************\n");
    }
#endif    

#if 0
    if(caps.numDACsConfigurations>0)
    {
       DacsConfig.dacs=malloc(caps.numDACs * sizeof(DACConfiguration));
        if(DacsConfig.dacs != 0)
        {
            for(i=0;i<caps.numDACsConfigurations;i++)
          {
             DacsConfig.configurationIndex= i;
                rv = ioctl(DencFD, DENC_GET_DACS_CONFIGURATION, &DacsConfig);
                  if(rv < 0)
                  {
                  DMX_DBG(DMX_MSG, " DENC_GET_DACS_CONFIGURATION ioctl failed, rv = %d, errno = %d\n", rv, errno);
                  }
                  else
                  {
                      DMX_DBG(DMX_MSG, " DENC_GET_DACS_CONFIGURATION ioctl SUCCESS\n");

                  }
            }
        }
    }
#endif
    if(V3Caps.numDACsConfigurations > 0)
    {
       DacsConfig.dacs=malloc(V3Caps.numDACs * sizeof(DACConfiguration));
        if(DacsConfig.dacs != 0)
        {
          for(i=0; i < V3Caps.numDACsConfigurations; i++)
          {
                  DacsConfig.configurationIndex= i;
                  rv = ioctl(DencFD, DENC_GET_DACS_CONFIGURATION, &DacsConfig);
                  if(rv < 0)
                  {
                          DMX_DBG(DMX_ERR, " DENC_GET_DACS_CONFIGURATION ioctl failed, rv = %d, errno = %d\n", rv, errno);
                  }
                  else
                  {
                        int j = 0;
                        DMX_DBG(DMX_MSG, " DENC_GET_DACS_CONFIGURATION ioctl SUCCESS\n");
                        DMX_DBG(DMX_MSG, "\n********* %d DAC config *********\n", i);
                        for(j = 0; j< V3Caps.numDACs; j++)
                        {
                    
                        DMX_DBG(DMX_MSG, " %d    -------->      %d\n", 
                        DacsConfig.dacs[j].videoFormat, DacsConfig.dacs[j].inputIndex);
                    
                        }
                        DMX_DBG(DMX_MSG, "***********************************\n");
                  }
            }
        }
    }
    memset(&InputCaps, 0, sizeof(DencInputCaps));
    for(i = 0; i<V3Caps.numInputs; i++ )
    {    
        InputCaps.inputIndex = i;
        rv = ioctl(DencFD, DENC_GET_INPUT_CAPS, &InputCaps);
        if(rv < 0)
        {
            DMX_DBG(DMX_ERR, " DENC_GET_INPUT_CAPS ioctl failed, rv = %d, errno = %d input_index = %d\n", rv, errno,i);
        }
        else
        {
            DMX_DBG(DMX_MSG, " DENC_GET_INPUT_CAPS ioctl SUCCESS\n");
            DMX_DBG(DMX_MSG, "\n********** %d InputIndex ***********\n", i);
            DMX_DBG(DMX_MSG, " Features = 0x%x\n VideoFormats = 0x%x\n cvbsStdrds = 0x%x\n VideoTimings = 0x%x\n colorSpace = 0x%x\n",
                InputCaps.features, InputCaps.videoFormats, InputCaps.cvbsStandards, 
                InputCaps.videoTimings, InputCaps.colourSpaces);
            DMX_DBG(DMX_MSG, "***********************************\n");
        }
        //break;
    }

    attach.blenderId = HD_BLENDER;
    attach.inputIndex = 0;
    rv = ioctl(DencFD, DENC_ATTACH_BLENDER, &attach);
    if(rv < 0)
    {
        DMX_DBG(DMX_ERR, " DENC_ATTACH_BLENDER ioctl failed, rv = %d, errno = %d\n", rv, errno);
    }
    else
    {
        DMX_DBG(DMX_MSG, " DENC_ATTACH_BLENDER ioctl SUCCESS\n");
    }

    attach.blenderId = SD_BLENDER;
    attach.inputIndex =1;
    rv = ioctl(DencFD, DENC_ATTACH_BLENDER, &attach);
    if(rv < 0)
    {
        DMX_DBG(DMX_ERR, " DENC_ATTACH_BLENDER ioctl failed, rv = %d, errno = %d\n", rv, errno);
    }
    else
    {
        DMX_DBG(DMX_MSG, " DENC_ATTACH_BLENDER ioctl SUCCESS\n");
    }


    InputConfig.colourSpace = 0;
    InputConfig.cvbsStandard = DENC_STANDARD_PAL_BDGHI;
    InputConfig.embeddedSynchro = 0;
    InputConfig.inputIndex = 1;
    InputConfig.videoFormat = DENC_VIDEO_FORMAT_SD;
    InputConfig.videoTiming = DENC_VT_720x576_I_50;
    rv = ioctl(DencFD, DENC_CONFIGURE_INPUT, &InputConfig);
    if(rv < 0)
    {
        DMX_DBG(DMX_ERR, " DENC_CONFIGURE_INPUT ioctl failed, rv = %d, errno = %d\n", rv, errno);
    }
    else
    {
        DMX_DBG(DMX_MSG, " DENC_CONFIGURE_INPUT ioctl SUCCESS\n");
    }

    InputConfig.colourSpace = DENC_COLOUR_SPACE_SMPTE_240M;
    InputConfig.cvbsStandard = DENC_STANDARD_PAL_BDGHI;
    InputConfig.embeddedSynchro = 1;
    InputConfig.inputIndex = 0;
    InputConfig.videoFormat = DENC_VIDEO_FORMAT_HD;
    InputConfig.videoTiming = DENC_VT_1920x1080_I_50;
    rv = ioctl(DencFD, DENC_CONFIGURE_INPUT, &InputConfig);
    if(rv < 0)
    {
        DMX_DBG(DMX_ERR, " DENC_CONFIGURE_INPUT ioctl failed, rv = %d, errno = %d\n", rv, errno);
    }
    else
    {
        DMX_DBG(DMX_MSG, " DENC_CONFIGURE_INPUT ioctl SUCCESS\n");
    }
    

    dacs_cfg_index = 0; 
    rv = ioctl(DencFD, DENC_SET_DACS_CONFIGURATION, &dacs_cfg_index);
    if(rv < 0)
    {
        DMX_DBG(DMX_ERR, " DENC_SET_DACS_CONFIGURATION ioctl failed, rv = %d, errno = %d\n", rv, errno);
    }
    else
        DMX_DBG(DMX_MSG, " DENC_SET_DACS_CONFIGURATION ioctl SUCCESS\n");
    

    cvbsFD = open(CVBS_PATH, O_RDWR);
    if(cvbsFD != -1)
    {
        DMX_DBG(DMX_MSG, "CVBS OPEN SUCCESSFULL\n");
    }
    else
    {
        DMX_DBG(DMX_ERR, "CVBS OPEN FAILED!!!, errno = %d\n", errno);
        //return;
    }
#if 0

    yuvFD = open(YUV_PATH, O_RDONLY);
    if(yuvFD != -1)
    {
        DMX_DBG(DMX_MSG, "YUV OPEN SUCCESSFULL\n");
    }
    else
    {
        DMX_DBG(DMX_ERR, "YUV OPEN FAILED!!!, errno = %d\n", errno);
        //return;
    }
    svideoFD = open(SVIDEO_PATH, O_RDWR);
    if(svideoFD != -1)
    {
        DMX_DBG(DMX_MSG, "SVIDEO OPEN SUCCESSFULL\n");
    }
    else
    {
        DMX_DBG(DMX_ERR, "SVIDEO OPEN FAILED!!!, errno = %d\n", errno);
        return;
    }
#endif
    
    scartFD = open(SCART_PATH, O_RDWR);
    if(scartFD != -1)
    {
        DMX_DBG(DMX_MSG, "SCART OPEN SUCCESSFULL\n");
    }
    else
    {
        DMX_DBG(DMX_MSG, "SCART OPEN FAILED!!!, errno = %d\n", errno);
        //return;
    }

    scartVideoFormat = SCART_VIDEO_FORMAT_RGB_CVBS;
    rv = ioctl(scartFD, SCART_CONFIGURE, &scartVideoFormat);
    if(rv < 0)
    {
        DMX_DBG(DMX_MSG, " SCART_CONFIGURE ioctl failed, rv = %d, errno = %d\n", rv, errno);
    }
    else
        DMX_DBG(DMX_MSG, " SCART_CONFIGURE ioctl SUCCESS\n");

}

static void setupDigitalDisplay(void)
{
    uint8_t zlist[32];
    Dimension pDimension;
    //DVIHDMIAttachments hdmiattach;
    HDMIAttachSource hdmiattach;
    uint8_t blenderId = 0;
    uint32_t configure = HD_STANDARD_1920x1080_I_50;
    HDMIConnectionStatus presence;
    HDMIColorimetry colorimetry;
    uint8_t pixelFormat = 1;
    int i = 0;
    

    hdmiFD = open(HDMI_PATH, O_RDWR);
    if(hdmiFD != -1)
    {
        DMX_DBG(DMX_MSG, "HDMI OPEN SUCCESSFULL\n");
    }
    else
    {
        DMX_DBG(DMX_ERR, "HDMI OPEN FAILED!!!, errno = %d\n", errno);
        return;
    }

#if 1
    hdmiattach.blenderId= blenderId;
    hdmiattach.spdifFormatterId = 0;
    if( ioctl(hdmiFD, HDMI_ATTACH_SOURCE, &hdmiattach) < 0 ) 
    {
        DMX_DBG(DMX_ERR,  "HDMI_ATTACH_SOURCE failed: %d\n", errno);
    }
    else
        DMX_DBG(DMX_MSG,  "HDMI_ATTACH_SOURCE SUCCESS\n");
    
    if( ioctl(hdmiFD, HDMI_GET_CONNECTION_STATUS, &presence) < 0 ) 
    {
        DMX_DBG(DMX_ERR,  "HDMI_GET_CONNECTION_STATUS failed: %d\n", errno);
    }
    else
        DMX_DBG(DMX_MSG,  "HDMI_GET_CONNECTION_STATUS SUCCESS, powered = %d\n", presence.powered);

    if(!presence.powered || !presence.attached){
        return;
    }
    pixelFormat = HDMI_PIXEL_FORMAT_YCbCr422;
    if( ioctl(hdmiFD, HDMI_SET_PIXEL_FORMAT, &pixelFormat) < 0 ) 
    {
        DMX_DBG(DMX_ERR,  "HDMI_SET_PIXEL_FORMAT failed: %d\n", errno);
    }
    else
        DMX_DBG(DMX_MSG,  "HDMI_SET_PIXEL_FORMAT SUCCESS\n");

    colorimetry.colorimetry = HDMI_COLORIMETRY_ITU_709;
    //colorimetry.extendedColorimetry = 0;
    if( ioctl(hdmiFD, HDMI_SET_COLORIMETRY, &colorimetry) < 0 ) 
    {
        DMX_DBG(DMX_ERR,  "HDMI_SET_COLORIMETRY failed: %d\n", errno);
    }
    else
        DMX_DBG(DMX_MSG,  "HDMI_SET_COLORIMETRY SUCCESS\n");

    i = 20; /*576 i, 50HZ*/
    if( ioctl(hdmiFD, HDMI_SET_VIDEO_CODE, &i) < 0 ) 
    {
        DMX_DBG(DMX_ERR,  "HDMI_SET_VIDEO_CODE failed: %d\n", errno);
    }
    else
        DMX_DBG(DMX_MSG,  "HDMI_SET_VIDEO_CODE SUCCESS\n");

    if( ioctl(hdmiFD, HDMI_START, HDMI_PROTOCOL_HDMI) < 0 ) 
    {
        DMX_DBG(DMX_ERR,  "HDMI_START failed: %d\n", errno);
    }
    else
        DMX_DBG(DMX_MSG,  "HDMI_START SUCCESS\n");

    if( ioctl(hdmiFD, HDMI_SUBSCRIBE_EVENTS, HDMI_EVENT_HOTPLUGGED) < 0 ) 
    {
        DMX_DBG(DMX_ERR,  "HDMI_SUBSCRIBE_EVENTS failed: %d\n", errno);
    }
    else
        DMX_DBG(DMX_MSG,  "HDMI_SUBSCRIBE_EVENTS SUCCESS\n");    

#endif
}

