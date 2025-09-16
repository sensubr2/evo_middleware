/*****************************************************************************
*  Copyright (c) 2004-2005  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : CMA
*  Task/Module Name    : CDI test
*  File Name           : zapper.c
*  Author              : J.Wilson / B.Boru / M.Boudokhane / R.Dugau / MO.Mery
*  Originated          :
*
*  Description         : Simple 'zapper' application.
*
******************************************************************************/

#include <stdbool.h>
#include <stdint.h>
#include <ctype.h>
#include <unistd.h>
#include <fcntl.h>
#ifndef SPINTO_PROBLEMS
#include <stropts.h> /* ioctl */
#else
#include <sys/ioctl.h> /* ioctl */
#endif
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
/* #include <spawn.h> */
#include <poll.h>
#include <time.h>
#include <errno.h>
#include <sys/wait.h>
#include <sys/select.h>
#include <sys/mman.h>
#include <pthread.h>

#include <userinput.h>
#include <clocksync.h>
#include <lnb.h>
#include <tuner.h>
#include <decoderstreamformat.h>
#include <videodecoder.h>
#include <audiodecoder.h>
#include <demuxcommon.h>
#include <demuxcontrol.h>
#include <demuxtschannel.h>
#include <demuxtpidfilter.h>
#include <demuxelementaryfilter.h>
#include <demuxsectionfilter.h>
#include <demuxclockfilter.h>
#include <demuxremux.h>
#include <demuxchunkinput.h>
#include <demuxoutput.h>
#include <surface.h>
#include <blender.h>
#include <viewport.h>
#include <blitter.h>
#include <audiooutput.h>
#include <audiodecoder.h>
#include <audiomixer.h>
#include <audiopostprocessor.h>
#include <hddac.h>
#include <avoutlet.h>
#include <denc.h>
#include <remod.h>
#include <scart.h>
#include <power.h>

#include "cdi_proxy_stub.h"
#include "xtvtypes.h"
#include "xcon.h"
#include "mpeg_dvb.h"


#define UNREFERENCED_PARAMETER(x) (x)=(x)

#define UNUSED_VAL  0x88

#define BREAK_MSG printf("Zapper: -----------\n")


/* uncomment the line to deactivate some functions not yet supported by CLIP*/
/*#define RAF_DISABLE_CLIP*/

/* uncomment the line to activate Picture-In-Picture */
/* #define PIP */

/*********************************************************************************/

#define AUDIO_CLIP_FILENAME "/NDS/lib/sam1.mp2"
#define OSD_WIDTH  600
#define OSD_HEIGHT 400

#define BLENDER0_WIDTH  720
#define BLENDER0_HEIGHT 576

#define BLENDER1_WIDTH  720
#define BLENDER1_HEIGHT 576

typedef enum {
    FILL_SCANLINE,
    FILL_MMAP,
    FILL_BLITTER,
} FillMethod_t;

/*---------------------------------------------------------------------------*/
/* General definitions */

#define DEV_PATH_PREFIX     "/dev/nds"
#define DEV_PATH_PREFIX_LEN sizeof(DEV_PATH_PREFIX)
#define DEV_NAME(dev)       (dev->deviceName.name+DEV_PATH_PREFIX_LEN)

typedef struct
{
    int          fd;
    DeviceName   deviceName;
    uint8_t      id;
} Device_t;

typedef struct
{
    uint8_t      demuxId;
    Device_t    *tschannel;
    uint8_t      tpidfilterId;
} DataStreamer_t;

typedef struct
{
    uint8_t      demuxId;
    Device_t    *tschannel;
    Device_t    *tpidfilter;
    Device_t    *elementaryfilter;
    Device_t    *decoder;
    unsigned int videoPid;
    unsigned int videoType;
    int          bStarted;
} VideoStreamer_t;

typedef struct
{
    uint8_t      demuxId;
    Device_t    *tschannel;
    Device_t    *tpidfilter;
    Device_t    *elementaryfilter;
    Device_t    *decoder;
    unsigned int audioPid;
    unsigned int audioType;
    int          bStarted;
} AudioStreamer_t;

typedef struct
{
    uint8_t      demuxId;
    Device_t    *tschannel;
    Device_t    *tpidfilter;
    Device_t    *clockfilter;
    Device_t    *clocksync;
    unsigned int pcrPid;
    int          bStarted;
} SynchroStreamer_t;

typedef struct
{
    uint8_t      demuxId;
    Device_t    *tschannel;
    Device_t    *remux;
    Device_t    *output;
    unsigned int videoPid, audioPid;
    unsigned int videoType, audioType;
    int          bStarted;
} RecordStreamer_t;

/*----------------------------------------------------------------------------*/
/* Transponder parameters */

#define NB_TUNER_MODES          (sizeof(f_tuner_mode_table)/sizeof(TunerMode_t))
#define TUNER_MODE_ENTRY(tm)    {tm, #tm, 0, 0, 0}

typedef struct
{
    uint32_t     mode;
    const char  *name;
    uint32_t     frequencyMin;      /* obtained from tuner device caps */
    uint32_t     frequencyMax;      /* obtained from tuner device caps */
    uint32_t     carrierOffsetMax;  /* obtained from tuner device scan caps */
}
TunerMode_t;

static TunerMode_t f_tuner_mode_table[] =
{
    TUNER_MODE_ENTRY(TUNER_MODE_SAT_DVB_S),
    TUNER_MODE_ENTRY(TUNER_MODE_SAT_DVB_S2),
    TUNER_MODE_ENTRY(TUNER_MODE_CAB_ANNEX_A),
    TUNER_MODE_ENTRY(TUNER_MODE_CAB_ANNEX_B),
    TUNER_MODE_ENTRY(TUNER_MODE_CAB_ANNEX_C),
    TUNER_MODE_ENTRY(TUNER_MODE_CAB_ANNEX_D),
    TUNER_MODE_ENTRY(TUNER_MODE_TER_DVB_T),
};

typedef struct
{
    LNBConfiguration     lnb;
    TunerTune            tuner;
} Transponder_t;

/*------------------------------------*/
/* DVB-S default transponders */

typedef struct
{
    LNBConfiguration     lnb;
    TunerTuneDVBS        tuner;
} Transponder_dvbs_t;

static Transponder_dvbs_t  f_dvbs_default_transponders[] =
{
/*     { */
/*         {LNB_POLARISATION_VERTICAL, LNB_BAND_LOW}, */
/*         {11610000-9750000, 27500000, TUNER_FEC_3_4, TUNER_INVERSION_AUTO} /\*1250MHz*\/ */
/*     }, */
    {
        {LNB_POLARISATION_VERTICAL, LNB_BAND_LOW},
        {11000000-9750000, 27500000, TUNER_FEC_3_4, TUNER_INVERSION_AUTO} /*1250MHz*/
    },
    {
        {LNB_POLARISATION_VERTICAL, LNB_BAND_LOW},
        {10900000-9750000, 27500000, TUNER_FEC_3_4, TUNER_INVERSION_AUTO} /*1150MHz*/
    },
    {
        {LNB_POLARISATION_VERTICAL, LNB_BAND_HIGH},
        {12000000-10600000, 27500000, TUNER_FEC_3_4, TUNER_INVERSION_AUTO} /*1400MHz*/
    },
#if 0   /* Real Network*/
    {
        {LNB_POLARISATION_LHCP, LNB_BAND_HIGH},
        {12246000-10600000, 27500000, TUNER_FEC_5_6, TUNER_INVERSION_AUTO} /*1646MHz*/
    },
    {
        {LNB_POLARISATION_HORIZONTAL, LNB_BAND_HIGH},
        {12226000-10600000, 27500000, TUNER_FEC_7_8, TUNER_INVERSION_AUTO} /*1626MHz*/
    },
#endif
};

/*------------------------------------*/
/* DVB-S2 default transponders */

typedef struct
{
    LNBConfiguration     lnb;
    TunerTuneDVBS2       tuner;
} Transponder_dvbs2_t;

static Transponder_dvbs2_t  f_dvbs2_default_transponders[] =
{
    {
        {LNB_POLARISATION_VERTICAL, LNB_BAND_HIGH},
        {{0,TUNER_MODULATION_QPSK,0,0}, 12500000-10600000, 27500000, TUNER_FEC_3_4, TUNER_INVERSION_AUTO, TUNER_ROLL_OFF_AUTO} /*1900MHz*/
    },
};

/*------------------------------------*/
/* Cable default transponders */

typedef struct
{
    LNBConfiguration     lnb;
    TunerTuneCable       tuner;
} Transponder_cable_t;

static Transponder_cable_t  f_cable_default_transponders[] =
{
    {
        {LNB_POLARISATION_NONE, LNB_BAND_NONE},
        {{TUNER_MODULATION_64_QAM,0,0,0}, 715000, 5274000, TUNER_INVERSION_OFF}
    },
    {
        {LNB_POLARISATION_NONE, LNB_BAND_NONE},
        {{TUNER_MODULATION_64_QAM,0,0,0}, 750000, 5274000, TUNER_INVERSION_OFF}
    },
    {
        {LNB_POLARISATION_NONE, LNB_BAND_NONE},
        {{TUNER_MODULATION_64_QAM,0,0,0}, 775000, 5274000, TUNER_INVERSION_OFF}
    },
};

/*------------------------------------*/
/* DVB-T default transponders */

typedef struct
{
    LNBConfiguration     lnb;
    TunerTuneDVBT        tuner;
} Transponder_dvbt_t;

static Transponder_dvbt_t  f_dvbt_default_transponders[] =
{
    {
        {LNB_POLARISATION_NONE, LNB_BAND_NONE},
        {{TUNER_MODULATION_64_QAM,0,0,0}, 474166, TUNER_FEC_5_6, TUNER_FEC_5_6, TUNER_BANDWIDTH_8_MHZ, TUNER_HIERARCHY_NONE, TUNER_GUARD_INTERVAL_1_32, TUNER_TRANSMISSION_MODE_8K, TUNER_INVERSION_AUTO}
    },  /* Eiffel tower - channel 21*/
    {
        {LNB_POLARISATION_NONE, LNB_BAND_NONE},
        {{TUNER_MODULATION_64_QAM,0,0,0}, 498166, TUNER_FEC_5_6, TUNER_FEC_5_6, TUNER_BANDWIDTH_8_MHZ, TUNER_HIERARCHY_NONE, TUNER_GUARD_INTERVAL_1_32, TUNER_TRANSMISSION_MODE_8K, TUNER_INVERSION_AUTO}
    },  /* Eiffel tower - channel 24*/
    {
        {LNB_POLARISATION_NONE, LNB_BAND_NONE},
        {{TUNER_MODULATION_64_QAM,0,0,0}, 562166, TUNER_FEC_2_3, TUNER_FEC_2_3, TUNER_BANDWIDTH_8_MHZ, TUNER_HIERARCHY_NONE, TUNER_GUARD_INTERVAL_1_32, TUNER_TRANSMISSION_MODE_8K, TUNER_INVERSION_AUTO}
    },  /* Eiffel tower - channel 32*/
    {
        {LNB_POLARISATION_NONE, LNB_BAND_NONE},
        {{TUNER_MODULATION_64_QAM,0,0,0}, 586000, TUNER_FEC_5_6, TUNER_FEC_5_6, TUNER_BANDWIDTH_8_MHZ, TUNER_HIERARCHY_NONE, TUNER_GUARD_INTERVAL_1_32, TUNER_TRANSMISSION_MODE_8K, TUNER_INVERSION_AUTO}
    },  /* Eiffel tower - channel 35*/
};

/*---------------------------------------------------------------------------*/
/* Local variables */

static uint8_t f_demux_id = 0; /* demux id used in this app */

static Device_t f_lnb = {-1};                           /* lnb device context */
static Device_t f_tuner = {-1};                         /* tuner device context */

static Device_t f_dmx_control = {-1};                   /* demux/control device context */
static Device_t f_dmx_chunkinput = {-1};                /* demux/chunkinput device context */
static Device_t f_dmx_tschannel = {-1};

static DataStreamer_t f_data_streamer = {0};            /* data streamer context */

static VideoStreamer_t f_video_streamer = {0};          /* video streamer context */
static Device_t f_dmx_tpid_video = {-1};                /* demux/tpidfilter device context for main video */
static Device_t f_dmx_elementary_video = {-1};          /* demux/elementaryfilter device context for main video */
static Device_t f_videodecoder = {-1};                  /* videodecoder device context for main video */

static AudioStreamer_t f_audio_streamer = {0};          /* audio streamer context */
static Device_t f_dmx_tpid_audio = {-1};                /* demux/tpidfilter device context for audio */
static Device_t f_dmx_elementary_audio = {-1};          /* demux/elementaryfilter device context for audio */
static Device_t f_audiodecoder = {-1};                  /* audiodecoder device context for audio */

static SynchroStreamer_t f_synchro_streamer = {0};      /* synchronization streamer context */
static Device_t f_dmx_tpid_clock = {-1};                /* demux/tpidfilter device context for clock */
static Device_t f_dmx_clock = {-1};                     /* demux/clockfilter device context */
static Device_t f_clocksync = {-1};                     /* clocksync device context */

static RecordStreamer_t f_record_streamer = {0};        /* recording streamer context */
static Device_t f_dmx_remux = {-1};                     /* demux/remux device context */
static Device_t f_dmx_output = {-1};                    /* demux/output device context */

/* PIP (Picture In Picture) management */
static VideoStreamer_t f_video_streamer_pip = {0};      /* video streamer context for PIP */
static Device_t f_dmx_tpid_video_pip = {-1};            /* demux/tpidfilter device context for PIP video */
static Device_t f_dmx_elementary_video_pip = {-1};      /* demux/elementaryfilter device context for PIP video */
static Device_t f_videodecoder_pip = {-1};              /* videodecoder device context for PIP video */

static int f_pip_service_idx = 1;

/* transponder & service management */
static uint32_t f_tuner_modes = 0;
static Transponder_t *f_transponders = NULL;
static int f_nb_transponders = 0;
static int f_current_transponder = 0;
static int f_nb_services = 0;
static int f_current_service = 0;

static unsigned int f_videodecoder_encoding = VIDEO_DECODER_ENCODED_FORMAT_MPEG2;
static unsigned int f_audiodecoder_encoding = AUDIO_DECODER_ENCODED_MPEG;

/* Graphics */
static Device_t f_blitter = {-1};

static Device_t f_surface_osd = {-1};
static Device_t f_viewport_osd = {-1};

static Device_t f_surface_osd_4444 = {-1};
static Device_t f_viewport_osd_4444 = {-1};

static Device_t f_surface_osd_clut = {-1};
static Device_t f_viewport_osd_clut = {-1};

static Device_t f_surface_video = {-1};
static Device_t f_viewport_video = {-1};

static Device_t f_surface_video_pip = {-1};
static Device_t f_viewport_video_pip = {-1};

static Device_t f_blender0 = {-1};
static Device_t f_blender1 = {-1};

/* Others */
static Device_t f_ata_hdd = {-1};
static Device_t f_denc = {-1};
static Device_t f_avoutput = {-1};
static Device_t f_audio_processor = {-1};
static Device_t f_audio_mixer = {-1};
static Device_t f_hddac = {-1};
static Device_t f_yuvcinch = {-1};
static Device_t f_avmixer = {-1};
static Device_t f_remod = {-1};
static Device_t f_userinput = {-1};
static Device_t f_power = {-1};

static Device_t f_stereoaudiocinch = {-1};
static Device_t f_multichannelaudiocinch = {-1};
static Device_t f_cvbscinch = {-1};
static Device_t f_rgbcinch = {-1};
static Device_t f_ushiden = {-1};
static Device_t f_scart = {-1};

static AudioOutputAttenuation f_audio_att;

ViewportWindows f_video_windows =
{
    {SURFACE_WINDOW_COORDINATE_TYPE_SCALAR,    0,    0, 32767, 32767},  /* full surface*/
    {SURFACE_WINDOW_COORDINATE_TYPE_SCALAR,    0,    0, 32767, 32767}   /* on full screen*/
};

#ifdef PIP
ViewportWindows f_video_windows_pip =
{
    {SURFACE_WINDOW_COORDINATE_TYPE_SCALAR,    0,    0, 32767, 32767},  /* full surface*/
    {SURFACE_WINDOW_COORDINATE_TYPE_SCALAR, 3277, 3277,  6554,  6554}   /* on quarter screen*/
};
#endif

static int f_alpha_max = 255;

/*-------------------------------------------------------------------------------*/
/* Blender definitions */
/* f_zlist_blender0 is for f_blender0 */
/* f_zlist_blender1 is for f_blender1 */

#define ZLIST_SIZE  3

static uint8_t f_zlist_blender0[ZLIST_SIZE];
static uint8_t f_zlist_const_blender0[ZLIST_SIZE] =
{
    BLENDER_ZLIST_ENTRY_NULL,
    1,
    BLENDER_ZLIST_ENTRY_NULL
};

/* static uint8_t f_zlist_const_blender0[ZLIST_SIZE] = { */
/*     1,      /\* Put viewport (osd)    in zlist entry 0*\/ */
/*     1,      /\* Put viewport (video)  in zlist entry 1*\/ */
/*     2,      /\* Put viewport (osd4444) in zlist entry 2*\/ */
/* #ifdef PIP */
/*     4,      /\* Put surface4 (Video 2)   in zlist entry 3*\/ */
/* #else */
/*     BLENDER_ZLIST_ENTRY_NULL, */
/* #endif */

/* }; */

static uint8_t f_zlist_blender1[ZLIST_SIZE];
static uint8_t f_zlist_const_blender1[ZLIST_SIZE] = {1};

/* static const uint8_t f_zlist_const_blender1[ZLIST_SIZE] = { */
/*     2,      /\* Put surface2 (osd)    in zlist entry 0*\/ */
/*     3,      /\* Put surface3 (osdCLUT) in zlist entry 1*\/ */
/*     BLENDER_ZLIST_ENTRY_NULL, */
/*     BLENDER_ZLIST_ENTRY_NULL */
/* }; */

/* Recorder definitions */

#define RECORD_HEADER_SIGNATURE 0xabcdabcd
#define RECORD_HEADER_SIZE      512

typedef struct
{
    unsigned int     signature;
    unsigned int     videoPid, audioPid;
    unsigned int     videoType, audioType;
    unsigned int     recordLen;
    unsigned int     checksum;
    char             filler[512];
} RecordHeader_t;

static unsigned int f_dmx_chunkinput_entries_max = 0;
static size_t f_dmx_chunkinput_buffer_size = 5 * 4096 * 188; /* n * pagesize * packet_size => 3760 ko*/
static size_t f_dmx_output_buffer_size = 4 * 1024 * 1024;
static unsigned int f_dmx_output_use_mmap = 0;

/*---------------------------------------------------------------------------*/
/* Local functions */

char *errnoStr (void);
int   deviceOpen (Device_t *pDevice, char *fullName, int oflag);
int   deviceClose (Device_t *pDevice);
int   deviceRead (Device_t *pDevice, void *buffer, size_t size);
int   deviceWrite (Device_t *pDevice, void *buffer, size_t size);
off_t deviceLseek (Device_t *pDevice, off_t offset, int whence);
void *deviceMmap (size_t len, int prot, int flags, Device_t *pDevice, off_t off);
int   deviceIoctl (Device_t *pDevice, int request, const char *requestName);
int   deviceIoctlInt (Device_t *pDevice, int request, const char *requestName, int param);
int   deviceIoctlPtr (Device_t *pDevice, int request, const char *requestName, void *param);

int deviceDemuxControlGetCaps (Device_t *pDevice, DemuxControlCaps *pCaps);
int deviceVideoDecoderGetCaps (Device_t *pDevice, VideoDecoderCapsEx *pCaps);
int deviceAudioDecoderGetCaps (Device_t *pDevice, AudioDecoderCapsEx *pCaps);
int deviceBlitterGetCaps (Device_t *pDevice, BlitterCaps *pCaps);
int deviceSurfaceGetCaps (Device_t *pDevice, void *pCaps);
int deviceBlenderGetCaps (Device_t *pDevice, BlenderCapsV1 *pCaps);

int deviceVideoDecoderConfigure (Device_t *pDevice, VideoDecoderConfigurationEx *pConfiguration);
int deviceSurfaceConfigure (Device_t *pDevice, SurfaceConfiguration *pConfiguration);
int deviceViewportSetAlpha (Device_t *pDevice, unsigned char alphaPerCent);
int deviceViewportSetWindows (Device_t *pDevice, ViewportWindows *pViewportWindows);

void setupLNB (void);
void setupTuner (void);
void setupDemux (void);
void setupChunkInput (void);
void setupDecoders (void);
void setupOsdSurfaces (void);
void setupVideoSurfacesAndDecoders (void);
void startVideoDecoders(void);
void startAudioDecoder(void);
void setupBlender (Device_t *pBlender, uint8_t id);
void setupBlitter (Device_t *pBlitter);
void setupHddacAndYuvOutlet (void);
void setupDencAndAvMixer (void);
void setupOutlets (void);
void setupAudioOutput (void);
void setupAudioProcessor (void);
void setupAudioMixer (void);

void setupStreamers (void);
void setupOnlyDataStreamer(void);
void setupOnlyVideoAudioStreamers(void);
void setupOnlySynchroStreamer(void);
void setupOnlyRecordStreamer(void);

void setupDataStreamer (DataStreamer_t *pStreamer, uint8_t tpidfilterId);
void setupVideoStreamer (VideoStreamer_t *pStreamer, uint8_t tpidfilterId);
void setupAudioStreamer (AudioStreamer_t *pStreamer, uint8_t tpidfilterId);
void setupSynchroStreamer (SynchroStreamer_t *pStreamer, uint8_t tpidfilterId, uint8_t clockfilterId);
void setupRecordStreamerPreMS (RecordStreamer_t *pStreamer, uint8_t remuxId, uint8_t outputId);
void setupRecordStreamerByMS (RecordStreamer_t *pStreamer, uint8_t remuxId, uint8_t outputId);
void setupRecordStreamerPostMS (RecordStreamer_t *pStreamer, uint8_t remuxId, uint8_t outputId);


void startVideoStreamer (VideoStreamer_t *pStreamer);
void configureVideoDecoder(VideoStreamer_t *pStreamer);
void setupAndStartVideoFilter(VideoStreamer_t *pStreamer);
void stopVideoStreamer (VideoStreamer_t *pStreamer);
void stopVideoDecoders(void);

void startAudioStreamer (AudioStreamer_t *pStreamer);
void configureAudioDecoder(AudioStreamer_t *pStreamer);
void setupAndStartAudioFilter(AudioStreamer_t *pStreamer);
void stopAudioStreamer (AudioStreamer_t *pStreamer);
void stopAudioDecoders(void);

void startSynchroStreamer (SynchroStreamer_t *pStreamer);
void stopSynchroStreamer (SynchroStreamer_t *pStreamer);

void setDefaultTransponders (TunerMode_t *pTunerMode);
void scanNetwork (void);
void scanBand (uint8_t polar, uint8_t band, uint32_t mode, uint32_t freqMin, uint32_t freqMax, uint32_t freqOffset);
void selectFrequency (int transponderNum);
void selectTunerInput (void);
void selectMemoryInput (void);
void tuneToService (int serviceNum);

void stickToService (int serviceNum, int duration);
void recordService (RecordStreamer_t *pStreamer, int duration);
void playbackRecord (void);

void onVideoParametersChanged (void);
int  setClockSyncSourceToDemux (void);
int  setClockSyncSourceToVideoDecoder (void);
void fillSurfaceRect (int method, Device_t *pSurface, unsigned int x, unsigned int y, unsigned int w, unsigned int h, int color, int colorFormat);
void animOutputWindow (Device_t *pSurface, ViewportWindows *pViewportWin, int animTime, int x1, int y1, int w1, int h1, int x2, int y2, int w2, int h2);

void userInputMainLoop (void);
int  handleKeyDown (uint32_t key);


void ZWsetupLive(void);
void ZWstartLive(TEST_PMT_DATA *p_pmt);
void ZWsetupRecordPreMS(void);
void ZWsetupRecordPostMS(TEST_PMT_DATA *p_pmt);
void ZWsetupPlaybackPreMS(void);
void ZWsetupPlaybackPostMS(int video_pid, int video_type,
			   int audio_pid, int audio_type);
void ZWcloseLive(void);
void ZWclosePlayback(void);
void ZWcloseRecord(void);
void ZWcloseFrontEndDevices (void);
void ZWcloseDemuxStreamDecodePresentAndBackendDevices(void);


void ZWtuneToService(int service_idx, unsigned int video_pid, unsigned int  video_type, unsigned int audio_pid, unsigned int  audio_type, unsigned int pcr_pid);
void ZWtuneToPipService(int service_idx, unsigned int video_pid, unsigned int  video_type, unsigned int audio_pid, unsigned int  audio_type, unsigned int pcr_pid);
int zapper_main(void);
void ZWsetupFrontEndDevices (void);
void ZWsetupDemuxStreamDecodePresentAndBackendDevices(void);
void ZWtuneToFreqAquirePat(void);


void closeTuner (void);
void closeLNB (void);
void closeDemux (void);
void ZWcloseDemuxStreamDecodePresentAndBackendDevices(void);
void closeVideoAudioStreamers (void);
void closeAudioStreamer (AudioStreamer_t *pStreamer);
void closeVideoStreamer (VideoStreamer_t *pStreamer);
void closeOnlySynchroStreamer(void);
void closeOnlyRecordStreamer(void);
void closeSynchroStreamer (SynchroStreamer_t *pStreamer);
void closeRecordStreamerPreMS (RecordStreamer_t *pStreamer);
void closeRecordStreamerByMS (RecordStreamer_t *pStreamer);

void closeDecoders(void);
void closeVideoSurfacesAndDecoders(void);
void closeBlenders(void);
void closeBlitter(void);
void closeAudioOutput(void);
void closeAudioProcessor(void);
void closeAudioMixer(void);
void closeHddacAndYuvOutlet(void);
void closeDencAndAvMixer(void);
void closeOutlets(void);

/*---------------------------------------------------------------------------*/
/* Errno string conversion */

#define ERRNO_ENTRY(c) {c, #c}

typedef struct
{
    int code;
    char *string;
}
Errno_t;

static  Errno_t errno_table [] =
{
    {0, "EOK"},

    ERRNO_ENTRY(E2BIG),
    ERRNO_ENTRY(EACCES),
    ERRNO_ENTRY(EADDRINUSE),
    ERRNO_ENTRY(EADDRNOTAVAIL),
    ERRNO_ENTRY(EAFNOSUPPORT),
    ERRNO_ENTRY(EAGAIN),
    ERRNO_ENTRY(EALREADY),
    ERRNO_ENTRY(EBADF),
    ERRNO_ENTRY(EBUSY),
    ERRNO_ENTRY(ECANCELED),
    ERRNO_ENTRY(ECHILD),
    ERRNO_ENTRY(ECONNABORTED),
    ERRNO_ENTRY(ECONNREFUSED),
    ERRNO_ENTRY(ECONNRESET),
    ERRNO_ENTRY(EDEADLK),
    ERRNO_ENTRY(EDESTADDRREQ),
    ERRNO_ENTRY(EDOM),
    ERRNO_ENTRY(EDQUOT),
    ERRNO_ENTRY(EEXIST),
    ERRNO_ENTRY(EFAULT),
    ERRNO_ENTRY(EFBIG),
    ERRNO_ENTRY(EHOSTUNREACH),
    ERRNO_ENTRY(EIDRM),
    ERRNO_ENTRY(EILSEQ),
    ERRNO_ENTRY(EINPROGRESS),
    ERRNO_ENTRY(EINTR),
    ERRNO_ENTRY(EINVAL),
    ERRNO_ENTRY(EIO),
    ERRNO_ENTRY(EISCONN),
    ERRNO_ENTRY(EISDIR),
    ERRNO_ENTRY(ELOOP),
    ERRNO_ENTRY(EMFILE),
    ERRNO_ENTRY(EMLINK),
    ERRNO_ENTRY(EMSGSIZE),
    ERRNO_ENTRY(ENAMETOOLONG),
    ERRNO_ENTRY(ENETDOWN),
    ERRNO_ENTRY(ENETRESET),
    ERRNO_ENTRY(ENETUNREACH),
    ERRNO_ENTRY(ENFILE),
    ERRNO_ENTRY(ENOBUFS),
    ERRNO_ENTRY(ENODEV),
    ERRNO_ENTRY(ENOENT),
    ERRNO_ENTRY(ENOEXEC),
    ERRNO_ENTRY(ENOLCK),
    ERRNO_ENTRY(ENOMEM),
    ERRNO_ENTRY(ENOMSG),
    ERRNO_ENTRY(ENOPROTOOPT),
    ERRNO_ENTRY(ENOSPC),
    ERRNO_ENTRY(ENOSYS),
    ERRNO_ENTRY(ENOTCONN),
    ERRNO_ENTRY(ENOTDIR),
    ERRNO_ENTRY(ENOTEMPTY),
    ERRNO_ENTRY(ENOTSOCK),
    ERRNO_ENTRY(ENOTSUP),
    ERRNO_ENTRY(ENOTTY),
    ERRNO_ENTRY(ENXIO),
    ERRNO_ENTRY(EOPNOTSUPP),
    ERRNO_ENTRY(EOVERFLOW),
    ERRNO_ENTRY(EPERM),
    ERRNO_ENTRY(EPIPE),
    ERRNO_ENTRY(EPROTONOSUPPORT),
    ERRNO_ENTRY(EPROTOTYPE),
    ERRNO_ENTRY(ERANGE),
    ERRNO_ENTRY(EROFS),
    ERRNO_ENTRY(ESPIPE),
    ERRNO_ENTRY(ESRCH),
    ERRNO_ENTRY(ESTALE),
    ERRNO_ENTRY(ETIMEDOUT),
    ERRNO_ENTRY(ETXTBSY),
    ERRNO_ENTRY(EWOULDBLOCK),
    ERRNO_ENTRY(EXDEV),
    ERRNO_ENTRY(EHOSTDOWN),
    ERRNO_ENTRY(ENOTBLK),
    ERRNO_ENTRY(EPFNOSUPPORT),
    ERRNO_ENTRY(EREMOTE),
    ERRNO_ENTRY(ESHUTDOWN),
    ERRNO_ENTRY(ESOCKTNOSUPPORT),
    ERRNO_ENTRY(ETOOMANYREFS),
    ERRNO_ENTRY(EUSERS),

    {-1, NULL},
};

/*-----------------------------------------------------------------------------
** Return string corresponding to a given errno in the Posix subset
*/
char *errnoStr ()
{
    static char string[32];
    Errno_t *entry = errno_table;
    int code = errno;

    while (entry->string)
    {
        if (code == entry->code)
        {
            return entry->string;
        }
        entry++;
    }

    sprintf(string, "%d", code);
    return string;
}

/*---------------------------------------------------------------------------*/
/* Open a Device_t device using full name. ie "videodecoder2" (without /dev/nds) */
int deviceOpen (Device_t *pDevice, char *fullName, int oflag)
{
    int fd;
    uint8_t id;
    char *fullPath;
    uint32_t fullLength;
    int bDigitFound;
    int pos;

    if (pDevice->fd >= 0)
    {
        printf("Zapper: *W* %s already open\n", pDevice->deviceName.name);
        return pDevice->fd;
    }

    /* warning: this id search algorithm doesn't work if device name ends with a digit, e.g. ieee1394 */
    pos = strlen(fullName)-1;
    bDigitFound = 0;
    while (isdigit(fullName[pos]) && pos != 0)
    {
        pos--;
        bDigitFound = 1;
    }

    if (bDigitFound)
    {
        id = (uint8_t)atoi(fullName+pos+1);
    }
    else
    {
        id = (uint8_t)-1;
    }

    fullPath = malloc(NDS_MAX_DEV_LENGTH*sizeof(char));
    fullLength = sprintf(fullPath, "%s/%s", DEV_PATH_PREFIX, fullName);

    printf("Zapper: device open(%s)...\n", fullName);
    /* if it is not a proxied device, CDI_PROXY_STUB will open it with
       regular open() */
    fd = CDI_PROXY_STUB_Open(fullPath, oflag);
    if (fd < 0)
    {
        printf("Zapper: *E* device open(%s) failed, errno=%s\n", fullName, errnoStr());
        free(fullPath);
        return fd;
    }

    /* Ok, we can fill the context */
    pDevice->fd = fd;
    pDevice->deviceName.name = fullPath;
    pDevice->deviceName.length = fullLength+1;
    pDevice->id = id;

    return pDevice->fd;
}

/*---------------------------------------------------------------------------*/
/* Close a Device_t device */
int deviceClose (Device_t *pDevice)
{
    int rv;

    printf("Zapper: device close(%s)...\n", DEV_NAME(pDevice));
    /* if it is not a proxied device, CDI_PROXY_STUB will close it with
       regular close() */
    rv = CDI_PROXY_STUB_Close(pDevice->fd);
    if (rv < 0)
    {
        printf("Zapper: *E* device close(%s) failed, errno=%s\n", DEV_NAME(pDevice), errnoStr());
    }

    pDevice->fd = -1;
    free(pDevice->deviceName.name);
    pDevice->deviceName.length = 0;
    pDevice->id = (uint8_t)-1;

    return rv;
}

/*---------------------------------------------------------------------------*/

int deviceRead (Device_t *pDevice, void *buffer, size_t size)
{
    int length;

/*  printf("Zapper: device read(%s, %d)...\n", DEV_NAME(pDevice), size);*/
    length = read(pDevice->fd, buffer, size);
    if (length < 0)
    {
        printf("Zapper: *E* device read(%s, %d) failed, errno=%s\n", DEV_NAME(pDevice), size, errnoStr());
    }
    return length;
}

/*---------------------------------------------------------------------------*/

int deviceWrite (Device_t *pDevice, void *buffer, size_t size)
{
    int length;

/*  printf("Zapper: device write(%s, %d)...\n", DEV_NAME(pDevice), size);*/
    length = write(pDevice->fd, buffer, size);
    if (length < (int)size)
    {
        printf("Zapper: *E* device write(%s, %d) failed, ret=%d, errno=%s\n", DEV_NAME(pDevice), size, length, errnoStr());
    }
    return length;
}

/*---------------------------------------------------------------------------*/

off_t deviceLseek(Device_t *pDevice, off_t offset, int whence)
{
    char *strwhence = whence == SEEK_SET ? "SET" : whence == SEEK_CUR ? "CUR" : whence == SEEK_END ? "END" : "???";
    off_t off;

/*  printf("Zapper: device lseek(%s, %d, %s)...\n", DEV_NAME(pDevice), offset, strwhence);*/
    off = lseek(pDevice->fd, offset, whence);
    if (off < 0)
    {
        printf("Zapper: *E* device lseek(%s, %d, %s) failed, errno=%s\n", DEV_NAME(pDevice), offset, strwhence, errnoStr());
    }
    return off;
}

/*---------------------------------------------------------------------------*/

void *deviceMmap (size_t len, int prot, int flags, Device_t *pDevice, off_t off)
{
    void *memory;

/*  printf("Zapper: device mmap(%s, %d)...\n", DEV_NAME(pDevice), len);*/
    memory = mmap(NULL, len, prot, flags, pDevice->fd, off);
    if (memory == MAP_FAILED || memory == NULL)
    {
        printf("Zapper: *E* device mmap(%s, %d) failed, errno=%s\n", DEV_NAME(pDevice), len, errnoStr());
        return NULL;
    }
    return memory;
}

/*---------------------------------------------------------------------------*/

int deviceIoctl (Device_t *pDevice, int request, const char *requestName)
{
    int rv;

/*  printf("Zapper: device ioctl(%s, %s)...\n", DEV_NAME(pDevice), requestName);*/
    rv = ioctl(pDevice->fd, request);
    if (rv < 0)
    {
        printf("Zapper: *E* device ioctl(%s, %s) failed, errno=%s\n", requestName, DEV_NAME(pDevice), errnoStr());
    }
    return rv;
}
#define deviceIoctl(dev,req)            deviceIoctl(dev,req,#req)

/*---------------------------------------------------------------------------*/

int deviceIoctlInt (Device_t *pDevice, int request, const char *requestName, int param)
{
    int rv;

/*  printf("Zapper: device ioctl(%s, %s)...\n", DEV_NAME(pDevice), requestName);*/
    rv = ioctl(pDevice->fd, request, param);
    if (rv < 0)
    {
        printf("Zapper: *E* device ioctl(%s, %s) failed, errno=%s\n", requestName, DEV_NAME(pDevice), errnoStr());
    }
    return rv;
}
#define deviceIoctlInt(dev,req,param)   deviceIoctlInt(dev,req,#req,param)

/*---------------------------------------------------------------------------*/

int   deviceIoctlPtr (Device_t *pDevice, int request, const char *requestName, void *param)
{
    int rv;

/*  printf("Zapper: device ioctl(%s, %s)...\n", DEV_NAME(pDevice), requestName);*/
    rv = ioctl(pDevice->fd, request, param);
    if (rv < 0)
    {
        printf("Zapper: *E* device ioctl(%s, %s) failed, errno=%s\n", requestName, DEV_NAME(pDevice), errnoStr());
	printf("ioctl failed\n");
    }
    return rv;
}
#define deviceIoctlPtr(dev,req,param)   deviceIoctlPtr(dev,req,#req,param)

/*---------------------------------------------------------------------------*/

int deviceDemuxControlGetCaps (Device_t *pDevice, DemuxControlCaps *pCaps)
{
    DemuxControlCaps caps;
    int rv;

    /* allow to call function with NULL or a DemuxControlCaps pointer */
    if (pCaps == NULL)
    {
        pCaps = &caps;
    }

    printf("Zapper: get %s caps...\n", pDevice->deviceName.name);

    rv = deviceIoctlPtr(pDevice, DEMUX_CONTROL_GET_CAPS, pCaps);
    if (rv >= 0)
    {
        printf("Zapper: DemuxControl caps = {%d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d}\n",
            pCaps->bitrateTransportStreamsMax,
            pCaps->functionalityMask,
            pCaps->numTransportStreamsMax,
            pCaps->numExternalTransportStreamsMax,
            pCaps->numInternalTransportStreamsMax,
            pCaps->numTpidfilters,
            pCaps->numSectionfilters,
            pCaps->numElementaryfilters,
            pCaps->elementaryfilterModes,
            pCaps->numClockfilters,
            pCaps->numDescramblers,
            pCaps->numTpidsPerDescramblerMax,
            pCaps->descramblerKeyLength,
            pCaps->numRemuxes,
            pCaps->numRasps);
    }

    return rv;
}

/*---------------------------------------------------------------------------*/

int deviceVideoDecoderGetCaps (Device_t *pDevice, VideoDecoderCapsEx *pCaps)
{
    uint32_t versions;
    VideoDecoderCapsEx caps;
    VideoDecoderCapsV1 theCaps;
    int rv;

    /* first, retrieve the cap versions available in the decoder */
    rv = deviceIoctlPtr(pDevice, VIDEO_DECODER_GET_CAPS_EX_VERSIONS, &versions);
    if (rv >= 0)
    {
        if ((versions & VIDEO_DECODER_CAP_V1) == 0)
        {
            printf("Zapper: *E* videodecoder%d does not support caps V1\n", pDevice->id);
            return -1;
        }

        /* allow to call function with NULL or a VideoDecoderCaps pointer */
        if (pCaps == NULL)
        {
            pCaps = &caps;
            caps.version = VIDEO_DECODER_CAP_V1;
            caps.capability = &theCaps;
            caps.capabilitySize = sizeof(theCaps);
        }

        printf("Zapper: get videodecoder%d caps...\n", pDevice->id);
        rv = deviceIoctlPtr(pDevice, VIDEO_DECODER_GET_CAPS_EX, pCaps);
        if (rv >= 0)
        {
            printf("Zapper: videodecoder caps = {0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x}\n",
                ((VideoDecoderCapsV1 *)pCaps->capability)->encodedFormats,
                ((VideoDecoderCapsV1 *)pCaps->capability)->streamFormats,
                ((VideoDecoderCapsV1 *)pCaps->capability)->decodingModes,
                ((VideoDecoderCapsV1 *)pCaps->capability)->sources,
                ((VideoDecoderCapsV1 *)pCaps->capability)->speedControl,
                ((VideoDecoderCapsV1 *)pCaps->capability)->smoothBackwardTrickMode,
                ((VideoDecoderCapsV1 *)pCaps->capability)->sharedHardwareDecoder,
                ((VideoDecoderCapsV1 *)pCaps->capability)->sharedHardwareDecoderIndex,
                ((VideoDecoderCapsV1 *)pCaps->capability)->numClockSyncConnections,
                ((VideoDecoderCapsV1 *)pCaps->capability)->numSourceConnections);
        }
    }

    return rv;
}

/*---------------------------------------------------------------------------*/

int deviceAudioDecoderGetCaps (Device_t *pDevice, AudioDecoderCapsEx *pCaps)
{
    uint32_t versions;
    AudioDecoderCapsEx caps;
    AudioDecoderCapsV2 theCaps;
    int rv;

    /* first, retrieve the cap versions available in the decoder */
    rv = deviceIoctlPtr(pDevice, AUDIO_DECODER_GET_CAPS_EX_VERSIONS, &versions);
    if (rv >= 0)
    {
        if ((versions & AUDIO_DECODER_CAP_V2) == 0)
        {
            printf("Zapper: *E* audiodecoder%d does not support caps V2\n", pDevice->id);
            return -1;
        }

        /* allow to call function with NULL or a AudioDecoderCaps pointer */
        if (pCaps == NULL)
        {
            pCaps = &caps;
            caps.version = AUDIO_DECODER_CAP_V2;
            caps.capability = &theCaps;
            caps.capabilitySize = sizeof(theCaps);
        }

        printf("Zapper: get audiodecoder%d caps...\n", pDevice->id);
        rv = deviceIoctlPtr(pDevice, AUDIO_DECODER_GET_CAPS_EX, pCaps);
        if (rv >= 0)
        {
            printf("Zapper: audiodecoder caps = {0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x}\n",
                ((AudioDecoderCapsV2 *)pCaps->capability)->encodedFormats,
                ((AudioDecoderCapsV2 *)pCaps->capability)->streamFormats,
                ((AudioDecoderCapsV2 *)pCaps->capability)->toneFlags,
                ((AudioDecoderCapsV2 *)pCaps->capability)->toneFrequencyMin,
                ((AudioDecoderCapsV2 *)pCaps->capability)->toneFrequencyMax,
                ((AudioDecoderCapsV2 *)pCaps->capability)->toneFrequencyStep,
                ((AudioDecoderCapsV2 *)pCaps->capability)->pcmFlags,
                ((AudioDecoderCapsV2 *)pCaps->capability)->pcmSampleRates,
                ((AudioDecoderCapsV2 *)pCaps->capability)->pcmSampleSizes,
                ((AudioDecoderCapsV2 *)pCaps->capability)->sources,
                ((AudioDecoderCapsV2 *)pCaps->capability)->numClockSyncConnections,
                ((AudioDecoderCapsV2 *)pCaps->capability)->numSourceConnections,
                ((AudioDecoderCapsV2 *)pCaps->capability)->syncOffsetMin,
                ((AudioDecoderCapsV2 *)pCaps->capability)->syncOffsetMax,
                ((AudioDecoderCapsV2 *)pCaps->capability)->features);
        }
    }

    return rv;
}

/*---------------------------------------------------------------------------*/

int deviceBlitterGetCaps (Device_t *pDevice, BlitterCaps *pCaps)
{
    BlitterCaps caps;
    int rv;

    /* allow to call function with NULL or a BlitterCaps pointer */
    if (pCaps == NULL)
    {
        pCaps = &caps;
    }

    printf("Zapper: get blitter%d caps...\n", pDevice->id);

    rv = deviceIoctlPtr(pDevice, BLITTER_GET_CAPS, pCaps);
    if (rv >= 0)
    {
        printf("Zapper: blitter caps = {srcFormats=0x%x, operations=0x%x}\n",
            pCaps->srcFormats,
            pCaps->operations);
    }

    return rv;
}

/*---------------------------------------------------------------------------*/

int deviceSurfaceGetCaps (Device_t *pDevice, void *pCaps)
{
    int version = 0;
    SurfaceCapsEx mySurfaceCapsEx;
    SurfaceCapsV1 caps1;
    int rv;

    printf("Zapper: get surface%d caps...\n", pDevice->id);
    rv = deviceIoctlPtr(pDevice, SURFACE_GET_CAPS_EX_VERSIONS, &version);
    if (rv < 0)
    {
        return rv;
    }
    if (version != 2)
    {
        printf("Zapper: *E* surface%d does not support caps V2\n", pDevice->id);
        return -1;
    }

    mySurfaceCapsEx.capability = &caps1;
    mySurfaceCapsEx.capabilitySize = sizeof(caps1);
    mySurfaceCapsEx.version = version;

    rv = deviceIoctlPtr(pDevice, SURFACE_GET_CAPS_EX, &mySurfaceCapsEx);
    if (rv >= 0)
    {
        printf("Zapper: surface caps = {0x%x, 0x%x, 0x%x}\n",
            caps1.pixelFormats,
            caps1.clutFormats,
            caps1.functionalityMask);

        if (pCaps != NULL)
        {
            memcpy(pCaps, (void*)&caps1, sizeof(caps1));
        }
    }

    return rv;
}

/*---------------------------------------------------------------------------*/

int deviceViewportGetCaps (Device_t *pDevice, ViewportCapsV0 *pCaps)
{
    ViewportCapsV0 dummy;
    BlenderCapsEx capsEx;
    int rv;

    /* allow to call function with NULL or a BlenderCaps pointer */
    if (pCaps == NULL)
    {
        pCaps = &dummy;
    }

    printf("Zapper: get blender%d caps...\n", pDevice->id);

    capsEx.version = VIEWPORT_CAP_V0;
    capsEx.capabilitySize = sizeof(dummy);
    capsEx.capability = pCaps;

    rv = deviceIoctlPtr(pDevice, VIEWPORT_GET_CAPS_EX, &capsEx);
    if (rv >= 0)
    {
        printf("Zapper: viewport caps = functionalityMask=0x%x, globalAlphaMax=%d, numSurfaceConnections=%d\n",
            pCaps->functionalityMask,
            pCaps->globalAlphaMax,
            pCaps->numSurfaceConnections);

        /* Incorrect if viewport doesn't have the same alpha blend factor*/
        f_alpha_max = pCaps->globalAlphaMax;
    }

    return rv;
}

/*---------------------------------------------------------------------------*/

int deviceBlenderGetCaps (Device_t *pDevice, BlenderCapsV1 *pCaps)
{
    BlenderCapsV1 dummy;
    BlenderCapsEx capsEx;
    int rv;

    /* allow to call function with NULL or a BlenderCaps pointer*/
    if (pCaps == NULL)
    {
        pCaps = &dummy;
    }

    printf("Zapper: get blender%d caps...\n", pDevice->id);

    capsEx.version = BLENDER_CAP_V1;
    capsEx.capabilitySize = sizeof(dummy);
    capsEx.capability = pCaps;

    rv = deviceIoctlPtr(pDevice, BLENDER_GET_CAPS_EX, &capsEx);
    if (rv >= 0)
    {
        printf("Zapper: blender caps = {canvasDimensionMax=(%dx%d), zlistDepth=%d, backgroundColour=%d, backgroundColourPixelFormats = 0x%08X, numViewports=%d}\n",
            pCaps->canvasDimensionsMax.width,
            pCaps->canvasDimensionsMax.height,
            pCaps->zListDepth,
            pCaps->backgroundColour,
            pCaps->backgroundColourPixelFormats,
            pCaps->numViewports);
    }

    return rv;
}

/*---------------------------------------------------------------------------*/

int deviceVideoDecoderConfigure (Device_t *pDevice, VideoDecoderConfigurationEx *pConfiguration)
{
    printf("Zapper: configure videodecoder%d\n", pDevice->id);
    return deviceIoctlPtr(pDevice, VIDEO_DECODER_CONFIGURE_EX, pConfiguration);
}

/*---------------------------------------------------------------------------*/

int deviceSurfaceConfigure (Device_t *pDevice, SurfaceConfiguration *pConfiguration)
{
    printf("Zapper: configure surface%d\n", pDevice->id);
    return deviceIoctlPtr(pDevice, SURFACE_CONFIGURE, pConfiguration);
}

/*---------------------------------------------------------------------------*/

int deviceViewportSetAlpha (Device_t *pDevice, unsigned char alphaPerCent)
{
    uint8_t alpha = (uint8_t)(alphaPerCent*(f_alpha_max /100.0));

/*  printf("Zapper: set viewport%d alpha to %d\n", pDevice->id, alpha);*/
    return deviceIoctlPtr(pDevice, VIEWPORT_SET_GLOBAL_ALPHA, &alpha);
}

/*---------------------------------------------------------------------------*/

int deviceViewportSetWindows (Device_t *pDevice, ViewportWindows *pViewportWindows)
{
/*  printf("Zapper: set viewport%d windows\n", pDevice->id);*/
    return deviceIoctlPtr(pDevice, VIEWPORT_SET_WINDOWS, pViewportWindows);
}

/*---------------------------------------------------------------------------*/

void setupLNB (void)
{
    if ( deviceOpen(&f_lnb, "lnb0", O_RDWR) >= 0 )
    {
        LNBCaps caps;

        printf("Zapper: get lnb caps...\n");
        if (deviceIoctlPtr(&f_lnb, LNB_GET_CAPS, &caps) >= 0)
        {
            printf("Zapper: lnb caps = {0x%x, 0x%x, 0x%x}\n",
                caps.diSEqC,
                caps.polarisations,
                caps.bands);
        }
    }
}

/*---------------------------------------------------------------------------*/

void setupTuner (void)
{
    TunerCaps caps;
    int imode;

    if (deviceOpen(&f_tuner, "tuner0", O_RDWR) < 0)
    {
        return;
    }

    printf("Zapper: get tuner modes...\n");
    deviceIoctlPtr(&f_tuner, TUNER_GET_MODES, &f_tuner_modes);

    printf("Zapper: tuner modes=0x%x\n", f_tuner_modes);

    for (imode = 0; imode <= NB_TUNER_MODES; imode++)
    {
        if ( !(f_tuner_mode_table[imode].mode & f_tuner_modes) )
        {
            continue; /* mode not supported */
        }

        printf("Zapper: get tuner caps for %s...\n", f_tuner_mode_table[imode].name);
        caps.mode = f_tuner_mode_table[imode].mode;
        if (deviceIoctlPtr(&f_tuner, TUNER_GET_CAPS, &caps) >= 0)
        {
            switch (f_tuner_mode_table[imode].mode)
            {
            case TUNER_MODE_SAT_DVB_S:
                printf("Zapper: tuner caps = {%d-%d, %d-%d, 0x%x, %d, %d-%d, %d}\n",
                    caps.u.DVBS.frequencyMin, caps.u.DVBS.frequencyMax,
                    caps.u.DVBS.symbolRateMin, caps.u.DVBS.symbolRateMax,
                    caps.u.DVBS.fecs,
                    caps.u.DVBS.carrierLockTimeMax,
                    caps.u.DVBS.signalStrengthMin, caps.u.DVBS.signalStrengthMax,
                    caps.u.DVBS.numLNBConnections);

                f_tuner_mode_table[imode].frequencyMin = caps.u.DVBS.frequencyMin;
                f_tuner_mode_table[imode].frequencyMax = caps.u.DVBS.frequencyMax;
                break;

            case TUNER_MODE_SAT_DVB_S2:
                printf("Zapper: tuner caps = {%d-%d, %d-%d, 0x%x, %d, %d-%d, %d}\n",
                    caps.u.DVBS.frequencyMin, caps.u.DVBS.frequencyMax,
                    caps.u.DVBS.symbolRateMin, caps.u.DVBS.symbolRateMax,
                    caps.u.DVBS.fecs,
                    caps.u.DVBS.carrierLockTimeMax,
                    caps.u.DVBS.signalStrengthMin, caps.u.DVBS.signalStrengthMax,
                    caps.u.DVBS.numLNBConnections);

                f_tuner_mode_table[imode].frequencyMin = caps.u.DVBS2.frequencyMin;
                f_tuner_mode_table[imode].frequencyMax = caps.u.DVBS2.frequencyMax;
                break;

            case TUNER_MODE_CAB_ANNEX_A:
            case TUNER_MODE_CAB_ANNEX_B:
            case TUNER_MODE_CAB_ANNEX_C:
            case TUNER_MODE_CAB_ANNEX_D:
                printf("Zapper: tuner caps = {%d-%d, %d-%d, %d, %d-%d}\n",
                    caps.u.cable.frequencyMin, caps.u.cable.frequencyMax,
                    caps.u.cable.symbolRateMin, caps.u.cable.symbolRateMax,
                    caps.u.cable.carrierLockTimeMax,
                    caps.u.cable.signalStrengthMin, caps.u.cable.signalStrengthMax);

                f_tuner_mode_table[imode].frequencyMin = caps.u.cable.frequencyMin;
                f_tuner_mode_table[imode].frequencyMax = caps.u.cable.frequencyMax;
                break;

            case TUNER_MODE_TER_DVB_T:
                printf("Zapper: tuner caps = {%d-%d, 0x%x, %d, %d-%d, %d}\n",
                    caps.u.DVBT.frequencyMin, caps.u.DVBT.frequencyMax,
                    caps.u.DVBT.codeRates,
                    caps.u.DVBT.carrierLockTimeMax,
                    caps.u.DVBT.signalStrengthMin, caps.u.DVBT.signalStrengthMax);

                f_tuner_mode_table[imode].frequencyMin = caps.u.DVBT.frequencyMin;
                f_tuner_mode_table[imode].frequencyMax = caps.u.DVBT.frequencyMax;
                break;

            default:
                printf("Zapper: *W* this app doesn't support tuner mode 0x%x\n", f_tuner_mode_table[imode].mode);
                break;
            }
        }
    }

    /* in satellite mode, attach the tuner to the lnb */
    if (f_tuner_modes & (TUNER_MODE_SAT_DVB_S | TUNER_MODE_SAT_DVB_S2))
    {
        printf("Zapper: attach tuner%d to lnb%d...\n", f_tuner.id, f_lnb.id);
        deviceIoctlInt(&f_tuner, TUNER_ATTACH_LNB, f_lnb.id);
    }
}

/*---------------------------------------------------------------------------*/

void setupDemux (void)
{
    char devicePath[NDS_MAX_DEV_LENGTH];

    sprintf(devicePath, "demux%d/control", f_demux_id);
    if (deviceOpen(&f_dmx_control, devicePath, O_RDWR) >= 0)
    {
        deviceDemuxControlGetCaps(&f_dmx_control, NULL);
        deviceClose(&f_dmx_control);
    }

    sprintf(devicePath, "demux%d/tschannel%d", f_demux_id, 0);
    if (deviceOpen(&f_dmx_tschannel, devicePath, O_RDWR) >= 0)
    {
        DemuxTschannelCaps caps;
        uint32_t mode = DEMUX_TS_MODE_MPEG;

        printf("Zapper: get %s caps...\n", f_dmx_tschannel.deviceName.name);
        if (deviceIoctlPtr(&f_dmx_tschannel, DEMUX_TSCHANNEL_GET_CAPS, &caps) >= 0)
        {
            printf("Zapper: %s caps = {%d, %d, %d}\n",
                f_dmx_tschannel.deviceName.name,
                caps.numSourceConnections,
                caps.bitrateMax,
                caps.transportStreamModes);
        }

        printf("Zapper: set %s mode (MPEG)...\n", f_dmx_tschannel.deviceName.name);
        deviceIoctlPtr(&f_dmx_tschannel, DEMUX_SET_TS_MODE, &mode);
    }
}

/*---------------------------------------------------------------------------*/
void setupChunkInput (void)
{
    char devicePath[NDS_MAX_DEV_LENGTH];
    DemuxChunkinputCaps caps;

    sprintf(devicePath, "demux%d/chunkinput%d", f_demux_id, 0);
    if (deviceOpen(&f_dmx_chunkinput, devicePath, O_RDWR) >= 0)
    {
        if (deviceIoctlPtr(&f_dmx_chunkinput, DEMUX_CHUNKINPUT_GET_CAPS, &caps) >= 0)
        {
            printf("Zapper: demux/chunkinput caps = {%u, %u, 0x%X}\n",
                caps.chunkStartAlignment,
                caps.numChunkQueueEntriesMax,
                caps.bufferFlags);

            f_dmx_chunkinput_entries_max = caps.numChunkQueueEntriesMax;
        }

        printf("Zapper: configure demux/chunkinput (buffer size=%d kbytes)...\n", f_dmx_chunkinput_buffer_size / 1024);
        deviceIoctlPtr(&f_dmx_chunkinput, DEMUX_SET_BUFFER_SIZE, &f_dmx_chunkinput_buffer_size);
    }
}

/*---------------------------------------------------------------------------*/

void setupDecoders (void)
{
    if (deviceOpen(&f_clocksync, "clocksync0", O_RDWR) >= 0)
    {
        printf("Zapper: attach %s to %s...\n", f_dmx_clock.deviceName.name, f_clocksync.deviceName.name);
        deviceIoctlPtr(&f_dmx_clock, DEMUX_CLOCKFILTER_ATTACH_CLOCK_SYNC, &f_clocksync.id);

        printf("Zapper: attach %s to %s...\n", f_dmx_clock.deviceName.name, f_dmx_tpid_clock.deviceName.name);
        deviceIoctlPtr(&f_dmx_clock, DEMUX_ATTACH_TPIDFILTER, &f_dmx_tpid_clock.id);

        printf("Zapper: set clockssync source to %s...\n", f_dmx_clock.deviceName.name);
        deviceIoctlPtr(&f_clocksync, CLOCK_SYNC_SET_SOURCE, &f_dmx_clock.deviceName);

        if (deviceOpen(&f_videodecoder, "videodecoder0", O_RDWR) >= 0)
        {
            VideoDecoderConfigurationEx vdconfig;

            deviceVideoDecoderGetCaps(&f_videodecoder, NULL);

            printf("Zapper: attach videodecoder%d to clocksync%d...\n", f_videodecoder.id, f_clocksync.id);
            deviceIoctlInt(&f_videodecoder, VIDEO_DECODER_ATTACH_CLOCK_SYNC, f_clocksync.id);

            vdconfig.source = VIDEO_DECODER_INPUT_DEMUX;
            vdconfig.streamFormat = STREAM_FORMAT_MPEG_PES;
            vdconfig.encodedFormat = VIDEO_DECODER_ENCODED_FORMAT_MPEG2;
            vdconfig.streamId = VIDEO_DECODER_IGNORE_ID;

            printf("Zapper: configure videodecoder (streamFormat=MPEG_PES, encodedFormat=MPEG-2, source=DEMUX)...\n");
            deviceVideoDecoderConfigure(&f_videodecoder, &vdconfig);

            printf("Zapper: suscribe to videodecoder events...\n");
            deviceIoctlInt(&f_videodecoder, VIDEO_DECODER_SUBSCRIBE_EVENTS, VIDEO_DECODER_EVENT_PARAMETER_CHANGE);

            /* poll is done in usermainloop function*/

            /* we may start the videodecoder only after being attached to a surface*/
        }

#ifdef PIP
        if (deviceOpen(&f_videodecoder_pip, "videodecoder1", O_RDWR) >= 0)
        {
            VideoDecoderConfigurationEx vdconfig;

            deviceVideoDecoderGetCaps(&f_videodecoder_pip, NULL);

            printf("Zapper: attach videodecoder%d to clocksync%d...\n", f_videodecoder_pip.id, f_clocksync.id);
            deviceIoctlInt(&f_videodecoder_pip, VIDEO_DECODER_ATTACH_CLOCK_SYNC, f_clocksync.id);

            vdconfig.source = VIDEO_DECODER_INPUT_DEMUX;
            vdconfig.streamFormat = STREAM_FORMAT_MPEG_PES;
            vdconfig.encodedFormat = VIDEO_DECODER_ENCODED_FORMAT_MPEG2;
            vdconfig.streamId = VIDEO_DECODER_IGNORE_ID;

            printf("Zapper: configure videodecoder (streamFormat=MPEG_PES, encodedFormat=MPEG-2, source=DEMUX)...\n");
            deviceVideoDecoderConfigure(&f_videodecoder_pip, &vdconfig);

            /* we may start the videodecoder only after being attached to a surface*/
        }
#endif

        if (deviceOpen(&f_audiodecoder, "audiodecoder0", O_RDWR) >= 0)
        {
            AudioDecoderConfigurationEx adconfig;

            deviceAudioDecoderGetCaps(&f_audiodecoder, NULL);

            printf("Zapper: attach %s to clocksync%d...\n", f_audiodecoder.deviceName, f_clocksync.id);
            deviceIoctlInt(&f_audiodecoder, AUDIO_DECODER_ATTACH_CLOCK_SYNC, f_clocksync.id);

            adconfig.source = AUDIO_DECODER_INPUT_DEMUX;
            adconfig.streamFormat = STREAM_FORMAT_MPEG_PES;	    
            adconfig.encodedFormat = /* AUDIO_DECODER_ENCODED_AC3; */ AUDIO_DECODER_ENCODED_MPEG;
            adconfig.streamId = AUDIO_DECODER_IGNORE_ID;
            adconfig.pcmSampleRate = AUDIO_DECODER_PCM_SAMPLE_RATE_44_1;
            adconfig.pcmSampleSize = AUDIO_DECODER_PCM_SAMPLE_SIZE_16;
            adconfig.pcmFlags = AUDIO_DECODER_PCM_FLAG_LE | AUDIO_DECODER_PCM_FLAG_STEREO | AUDIO_DECODER_PCM_FLAG_SIGNED;

            printf("Zapper: configure audiodecoder (streamFormat=MPEG_PES, encodedFormat=MPEG, source=DEMUX)...\n");
            deviceIoctlPtr(&f_audiodecoder, AUDIO_DECODER_CONFIGURE_EX, &adconfig);
        }
    }
}


/*---------------------------------------------------------------------------*/

void startAudioDecoder(void)
{
    printf("Zapper: start audiodecoder...\n");
    deviceIoctl(&f_audiodecoder, AUDIO_DECODER_START);
}

/*---------------------------------------------------------------------------*/

void setupOsdSurfaces (void)
{
    ViewportAttach viewportToSurface;
    SurfaceConfiguration config = {PIXEL_FORMAT_ARGB32_PACKED, UNUSED_VAL, OSD_WIDTH, OSD_HEIGHT};
    SurfaceConfiguration config4444 = {PIXEL_FORMAT_ARGB4444_PACKED, UNUSED_VAL, OSD_WIDTH, OSD_HEIGHT};
    SurfaceConfiguration configCLUT = {PIXEL_FORMAT_CLUT8, PIXEL_FORMAT_ARGB32_PACKED, OSD_WIDTH, OSD_HEIGHT};

    viewportToSurface.flipFlag  = 0;

    printf("Zapper: Use surface2 for OSD (ARGB32)...\n");
    deviceOpen(&f_surface_osd, "surface2", O_RDWR);
    deviceSurfaceGetCaps(&f_surface_osd, NULL);
    deviceOpen(&f_viewport_osd, "viewport0", O_RDWR);
    deviceSurfaceConfigure(&f_surface_osd, &config);
    viewportToSurface.surfaceId = f_surface_osd.id;
    deviceIoctlPtr(&f_viewport_osd, VIEWPORT_ATTACH_SURFACE, &viewportToSurface);

    printf("Zapper: Use surface0 for OSD (ARGB4444)...\n");
    deviceOpen(&f_surface_osd_4444, "surface0", O_RDWR);
    deviceSurfaceGetCaps(&f_surface_osd_4444, NULL);
    deviceOpen(&f_viewport_osd_4444, "viewport2", O_RDWR);
    deviceSurfaceConfigure(&f_surface_osd_4444, &config4444);
    viewportToSurface.surfaceId = f_surface_osd_4444.id;
    deviceIoctlPtr(&f_viewport_osd_4444, VIEWPORT_ATTACH_SURFACE, &viewportToSurface);

    printf("Zapper: Use surface3 for OSD (CLUT8)...\n");
    deviceOpen(&f_surface_osd_clut, "surface3", O_RDWR);
    deviceSurfaceGetCaps(&f_surface_osd_clut, NULL);
    deviceOpen(&f_viewport_osd_clut, "viewport3", O_RDWR);
    deviceSurfaceConfigure(&f_surface_osd_clut, &configCLUT);
    viewportToSurface.surfaceId = f_surface_osd_clut.id;
    deviceIoctlPtr(&f_viewport_osd_clut, VIEWPORT_ATTACH_SURFACE, &viewportToSurface);

    printf("Zapper: test some surface ioctl commands...\n");
    {
        SurfaceScanlineInformation scanlineInfo;
        SurfaceWindowAlignment WindowAlignment;

        WindowAlignment.pixelFormat = PIXEL_FORMAT_ARGB4444_PACKED; /* test purpose*/
        deviceIoctlPtr(&f_surface_osd, SURFACE_GET_WINDOW_ALIGNMENT, &WindowAlignment);

        scanlineInfo.rowIndex = 20;
        deviceIoctlPtr(&f_surface_osd, SURFACE_GET_SCANLINE_INFO, &scanlineInfo);

        deviceViewportSetAlpha(&f_viewport_osd, 75);
        deviceViewportSetAlpha(&f_viewport_osd_4444, 75);
        deviceViewportSetAlpha(&f_viewport_osd_clut, 50);
    }

    {
        /* Input/output Windows*/
        ViewportWindows windowsPart =
        {
            {SURFACE_WINDOW_COORDINATE_TYPE_PIXEL, 10, 10, OSD_WIDTH/2, OSD_HEIGHT/2},
            {SURFACE_WINDOW_COORDINATE_TYPE_SCALAR, 0, 0, 32767, 32767}
        };
        ViewportWindows windowsFull =
        {
            {SURFACE_WINDOW_COORDINATE_TYPE_PIXEL, 0, 0, OSD_WIDTH, OSD_HEIGHT},
            {SURFACE_WINDOW_COORDINATE_TYPE_SCALAR, 0, 0, 32767, 32767}
        };

        deviceViewportSetWindows(&f_viewport_osd, &windowsPart);
        deviceViewportSetWindows(&f_viewport_osd_4444, &windowsFull);
        deviceViewportSetWindows(&f_viewport_osd_clut, &windowsPart);
    }

#ifndef RAF_DISABLE_CLIP
    printf("Zapper: set surface3 CLUT...\n");
    {
        uint32_t clutOne[] =
        {
            0xFF000000,/* Black*/
            0xFFFFFFFF,/* White*/
            0xFFFF0000,/* Red*/
            0xFF00FF00,/* Green*/
            0xFF0000FF,/* Blue*/
            0xFF808080,/* Gray*/
            0x80000000,/* 50% Black*/
            0x80FFFFFF,/* 50% White*/
            0x80FF0000,/* 50% Red*/
            0x8000FF00,/* 50% Green*/
            0x800000FF,/* 50% Blue*/
            0x80808080,/* 50% Gray*/
        };
        SurfaceCLUT surfaceClut;

        surfaceClut.firstIndex = 0;
        surfaceClut.lastIndex = sizeof(clutOne)/sizeof(uint32_t)-1;
        surfaceClut.clut = clutOne;

        deviceIoctlPtr(&f_surface_osd_clut, SURFACE_SET_CLUT, &surfaceClut);
    }
#endif
}

/*---------------------------------------------------------------------------*/

void setupVideoSurfacesAndDecoders (void)
{
    /* this function open Surfaces and attach them to OPENED VideoDecoders */
    ViewportAttach viewportToSurface;
    ViewportCapsV0 caps;

 SurfaceConfiguration config = {PIXEL_FORMAT_YUV420_MB, UNUSED_VAL, 720, 576};
/*  SurfaceConfiguration config = {PIXEL_FORMAT_YUV420_MB, UNUSED_VAL, 100, 100};*/
/*     SurfaceConfiguration config = {PIXEL_FORMAT_YUV420_MB, UNUSED_VAL, 0, 0}; */
    /* should be:        config = {PIXEL_FORMAT_YUV420_MB, UNUSED_VAL, UNUSED_VAL, UNUSED_VAL};*/
    /* but STBS doesn't support it yet*/

    printf("Zapper: Use surface1 for video (or I-frame)...\n");
    deviceOpen(&f_surface_video, "surface1", O_RDWR);
    deviceOpen(&f_viewport_video, "viewport1", O_RDWR);
    deviceViewportGetCaps(&f_viewport_video, &caps);
    deviceSurfaceGetCaps(&f_surface_video, NULL);

    printf("Zapper: attach surface%d to videodecoder%d...\n", f_surface_video.id, f_videodecoder.id);
    deviceIoctlPtr(&f_surface_video, SURFACE_ATTACH_DECODER, &f_videodecoder.deviceName);

    deviceSurfaceConfigure(&f_surface_video,  &config);

    viewportToSurface.flipFlag = 0;
    viewportToSurface.surfaceId = f_surface_video.id;

    deviceIoctlPtr(&f_viewport_video, VIEWPORT_ATTACH_SURFACE, &viewportToSurface);

    deviceViewportSetAlpha(&f_viewport_video, 100);

    deviceViewportSetWindows(&f_viewport_video, &f_video_windows);

#ifdef PIP
    printf("Zapper: Use surface4 for video (or I-frame)...\n");
    deviceOpen(&f_surface_video_pip, "surface4", O_RDWR);
    deviceOpen(&f_viewport_video_pip, "viewport4", O_RDWR);
    deviceViewportGetCaps(&f_viewport_video_pip, &caps);
    deviceSurfaceGetCaps(&f_surface_video_pip, NULL);

    printf("Zapper: attach surface%d to videodecoder%d...\n", f_surface_video_pip.id, f_videodecoder_pip.id);
    deviceIoctlPtr(&f_surface_video_pip, SURFACE_ATTACH_DECODER, &f_videodecoder_pip.deviceName);

    deviceSurfaceConfigure(&f_surface_video_pip,  &config);

    viewportToSurface.surfaceId = f_surface_video_pip.id;

    deviceIoctlPtr(&f_viewport_video_pip, VIEWPORT_ATTACH_SURFACE, &viewportToSurface);

    deviceViewportSetAlpha(&f_viewport_video_pip, 60);

    deviceViewportSetWindows(&f_viewport_video_pip, &f_video_windows_pip);

#endif
}

/*---------------------------------------------------------------------------*/

void startVideoDecoders(void)
{
    printf("Zapper: start videodecoder0...\n");
    deviceIoctl(&f_videodecoder, VIDEO_DECODER_START);
#ifdef PIP
    printf("Zapper: start videodecoder1...\n");
    deviceIoctl(&f_videodecoder_pip, VIDEO_DECODER_START);
#endif    
}

/*---------------------------------------------------------------------------*/

void stopVideoDecoders(void)
{
    printf("Zapper: stop videodecoder0...\n");
    deviceIoctl(&f_videodecoder, VIDEO_DECODER_STOP);
#ifdef PIP
    printf("Zapper: stop videodecoder1...\n");
    deviceIoctl(&f_videodecoder_pip, VIDEO_DECODER_STOP);
#endif    
}

/*---------------------------------------------------------------------------*/

void stopAudioDecoders(void)
{
    printf("Zapper: stop audiodecoder0...\n");
    deviceIoctl(&f_audiodecoder, AUDIO_DECODER_STOP);
}


/*---------------------------------------------------------------------------*/

void setupBlender (Device_t *pBlender, uint8_t id)
{
    char devicePath[NDS_MAX_DEV_LENGTH];
    BlenderCapsV1 caps;
    Dimension canvasDimension;
    BlenderBackgroundColour bkgColour;
    uint8_t *pZlist;
    const uint8_t *pZlistConst;

    sprintf(devicePath, "blender%d", id);
    if (deviceOpen(pBlender, devicePath, O_RDWR) < 0)
    {
        return;
    }

    /* Change some parameters acording to blender instance*/
    switch(pBlender->id)
    {
    default:
    case 0:
        canvasDimension.width = BLENDER0_WIDTH;
        canvasDimension.height = BLENDER0_HEIGHT;
        bkgColour.format = PIXEL_FORMAT_ARGB4444_PACKED;
        bkgColour.colour = 0x0000800A; /* Rem : the transparancy (8) should not be taken in account by the device*/
        pZlist = f_zlist_blender0;
        pZlistConst = f_zlist_const_blender0;
        break;

    case 1:
        canvasDimension.width = BLENDER1_WIDTH;
        canvasDimension.height = BLENDER1_HEIGHT;
        bkgColour.format = PIXEL_FORMAT_ARGB32_PACKED;
        bkgColour.colour = 0/* 0x88B4EBF5 */; /* Rem : the transparancy (88) should not be taken in account by the device*/
        pZlist = f_zlist_blender1;
        pZlistConst = f_zlist_const_blender1;
        break;
    }

    deviceBlenderGetCaps(pBlender, &caps);

    printf("Zapper: set blender Canvas Dimensions...\n");
    deviceIoctlPtr(pBlender, BLENDER_SET_CANVAS_DIMENSIONS, &canvasDimension);

    printf("Zapper: set blender Background ...\n");
    deviceIoctlPtr(pBlender, BLENDER_SET_BACKGROUND_COLOUR, &bkgColour);

    printf("Zapper: get blender ZlistPositions...\n");
    {
        BlenderViewportZlistPositions *pZlistPositions = malloc(caps.numViewports*sizeof(BlenderViewportZlistPositions));
        int idx;

        if (deviceIoctlPtr(pBlender, BLENDER_GET_VIEWPORT_ZLIST_POSITIONS, pZlistPositions) >= 0)
        {
            for (idx=0; idx < caps.numViewports; idx++)
            {
                printf("Zapper: blender zlistPositions[viewport%d] = 0x%X\n",
                    (pZlistPositions+idx)->viewportId,
                    (pZlistPositions+idx)->zlistPositions);
            }

        }
        free(pZlistPositions);
    }

    printf("Zapper: set blender ZList...\n");
    memcpy(pZlist, pZlistConst, ZLIST_SIZE*sizeof(uint8_t));
    deviceIoctlPtr(pBlender, BLENDER_SET_ZLIST_EX, pZlist);
}

/*---------------------------------------------------------------------------*/

void setupBlitter (Device_t *pBlitter)
{
    BlitterCaps caps;

    if (deviceOpen(pBlitter, "blitter", O_RDWR) >= 0)
    {
        deviceBlitterGetCaps(pBlitter, &caps);
    }
}

/*---------------------------------------------------------------------------*/

void setupHddacAndYuvOutlet (void)
{
    /******************    hddac setup part    *********************************/

    if (deviceOpen(&f_hddac, "avoutput0/hddac0", O_RDWR) >= 0)
    {
        uint32_t versions;
        HDDACCapsEx caps;
        HDDACCapsV1 theCaps;
        HDDACConfigurationEx config;

        printf("Zapper: get avoutput/hddac caps...\n");
        if (deviceIoctlPtr(&f_hddac, HDDAC_GET_CAPS_EX_VERSIONS, &versions) >= 0)
        {
            if ((versions & HDDAC_CAP_V1) == 0)
            {
                printf("Zapper: *E* hddac0 does not support caps V1\n");
            }
            else
            {
                caps.version = HDDAC_CAP_V1;
                caps.capability = &theCaps;
                caps.capabilitySize = sizeof(theCaps);
                if (deviceIoctlPtr(&f_hddac, HDDAC_GET_CAPS_EX, &caps) >= 0)
                {
                    /* to do */
                }
            }
        }

        printf("Zapper: configure avoutput/hddac...\n");
        config.standard = HD_STANDARD_720x480_P_60;
        config.outputFormat = HDDAC_OUTPUT_FORMAT_YCbCr;
        config.colourSpace = HDDAC_COLOUR_SPACE_ITU_601;
        config.embeddedSynchro = 1;
        config.teletextStandard = VBI_TTX_STANDARD_A;
        deviceIoctlPtr(&f_hddac, HDDAC_CONFIGURE_EX, &config);
    }

    /******************    yuvcinch  part    ***********************************/

    if (deviceOpen(&f_yuvcinch, "avoutput0/yuvcinch0", O_RDWR) >= 0)
    {
        DeviceName deviceName;
        char buffer[NDS_MAX_DEV_LENGTH];
        deviceName.name = buffer;

        printf("Zapper: get avoutput/yuvcinch caps...\n");
        if (deviceIoctlPtr(&f_yuvcinch, AVOUTLET_GET_CAPS, &deviceName) >= 0)
        {
            printf("Zapper: avoutput/yuvcinch caps = {source=%s}\n",
                deviceName.name);
        }
    }
}

/*---------------------------------------------------------------------------*/

void setupDencAndAvMixer (void)
{
    DencCaps caps;
    int blenderIds[16];
    DACConfiguration dacConfigs[32];
    DACsConfiguration dacs;
    DencVBIEncoderCaps vbiCaps;
    DencOutputLevelCaps outputCaps;
    DencAttachment attachment;
    DencStandardParams dencStdParams;
    uint32_t teletext;
    uint8_t confIndex;
    DencVBIControlEx vbictrl;
    DencVBIDataEx vbidata;
    DencOutputLevel outputlvl;
    DencMacrovisionWaveform macrovisionWave;

    /******************************   avmixer setup part ***********************/

    if (deviceOpen(&f_avmixer, "avoutput0/avmixer0", O_RDWR) >= 0)
    {
    }

    /******************************   denc setup part **************************/

    if (deviceOpen(&f_denc, "avoutput0/denc0", O_RDWR) >= 0)
    {
        printf("Zapper: get avoutput/denc caps...\n");
        if (deviceIoctlPtr(&f_denc, DENC_GET_CAPS, &caps) >= 0)
        {
            printf("Zapper: avoutput/denc caps = {numBlendCnxs=%d}\n",
                caps.numBlenderConnections);
        }

        printf("Zapper: get avoutput/denc Connections...\n");
        deviceIoctlPtr(&f_denc, DENC_GET_BLENDER_CONNECTION_IDS, blenderIds);

        printf("Zapper: get avoutput/denc Dacs Configuration...\n");
        dacs.configurationIndex = 0;
        dacs.dacs = dacConfigs;
        deviceIoctlPtr(&f_denc, DENC_GET_DACS_CONFIGURATION, &dacs);

        printf("Zapper: get avoutput/denc VBI caps...\n");
        vbiCaps.encoderIndex = 0;
        deviceIoctlPtr(&f_denc, DENC_GET_VBI_ENCODER_CAPS, &vbiCaps);

        printf("Zapper: get avoutput/denc Output Level caps...\n");
        outputCaps.format = DENC_STANDARD_PAL_N;
        deviceIoctlPtr(&f_denc, DENC_GET_OUTPUT_LEVEL_CAPS, &outputCaps);

        printf("Zapper: attach avoutput0/denc0 to blender0...\n");
        attachment.inputIndex = 0;
        attachment.blenderId = 0;
        deviceIoctlPtr(&f_denc, DENC_ATTACH_BLENDER, &attachment);

        printf("Zapper: set avoutput/denc Standard...\n");
        dencStdParams.standard = 0x01;
        dencStdParams.interlaced = 1;
        dencStdParams.squarePixel = 0;
        dencStdParams.fieldRate60Hz = 1;
        deviceIoctlPtr(&f_denc, DENC_SET_STANDARD, &dencStdParams);

        printf("Zapper: set avoutput/denc Teletext Standard...\n");
        teletext = DENC_VBI_TTX_STANDARD_A;
        deviceIoctlPtr(&f_denc, DENC_SET_TELETEXT_STANDARD, &teletext);

        printf("Zapper: set avoutput/denc Dacs Configuration...\n");
        confIndex = 1;
        deviceIoctlPtr(&f_denc, DENC_SET_DACS_CONFIGURATION, &confIndex);

        printf("Zapper: control avoutput/denc VBI data...\n");
        confIndex = 0;
        vbictrl.encoderIndex = 1;
        vbictrl.vbiControl.type = DENC_VBI_DATA_TYPE_WSS;
        vbictrl.vbiControl.control = 1;
        deviceIoctlPtr(&f_denc, DENC_VBI_CONTROL_EX, &vbictrl);

        printf("Zapper: insert avoutput/denc VBI data...\n");
        confIndex = 1;
        vbidata.encoderIndex = 1;
        vbidata.vbiData.type = DENC_VBI_DATA_TYPE_WSS;
        vbidata.vbiData.line = 23;
        vbidata.vbiData.length = 2;
        vbidata.vbiData.data = 0;
        deviceIoctlPtr(&f_denc, DENC_VBI_INSERT_DATA_EX, &vbidata);

        printf("Zapper: set avoutput/denc Output Level...\n");
        outputlvl.format = DENC_STANDARD_PAL_N;
        outputlvl.level = 700;
        deviceIoctlPtr(&f_denc, DENC_SET_OUTPUT_LEVEL, &outputlvl);

        printf("Zapper: set avoutput/denc Macrovision...\n");
        confIndex = 1;
        macrovisionWave.version = 0;
        macrovisionWave.length = 14;
        deviceIoctlPtr(&f_denc, DENC_SET_MACROVISION, &macrovisionWave);
    }
}

/*---------------------------------------------------------------------------*/

void setupOutlets (void)
{
    /*************************** remod setup part *******************************/

    if (deviceOpen(&f_remod, "avoutput0/remod0", O_RDWR) >= 0)
    {
        RemodCaps caps;
        RemodConfiguration config;

        printf("Zapper: get avoutput/remod caps...\n");
        if (deviceIoctlPtr(&f_remod, REMOD_GET_CAPS, &caps) >= 0)
        {
            printf("Zapper: avoutput/remod caps = {0x%X, %u-%u, %u, %u}\n",
                caps.standards,
                caps.frequencyMin, caps.frequencyMax,
                caps.frequencyStep,
                caps.avMixerId);
        }

        printf("Zapper: configure avoutput/remod...\n");
        config.standard = REMOD_STANDARD_PAL_D;
        config.frequency = 150;
        deviceIoctlPtr(&f_remod, REMOD_CONFIGURE, &config);
    }

    /*************************** stereoaudiocinch setup part ********************/

    if (deviceOpen(&f_stereoaudiocinch, "avoutput0/stereoaudiocinch0", O_RDWR) >= 0)
    {
        DeviceName deviceName;
        char buffer[NDS_MAX_DEV_LENGTH];
        deviceName.name = buffer;

        printf("Zapper: get avoutput/stereoaudiocinch caps...\n");
        if (deviceIoctlPtr(&f_stereoaudiocinch, AVOUTLET_GET_CAPS, &deviceName) >= 0)
        {
            printf("Zapper: avoutput/stereoaudiocinch caps = {source=%s}\n",
                deviceName.name);
        }
    }

    /*************************** multichannelaudiocinch0 setup part *************/

    if (deviceOpen(&f_multichannelaudiocinch, "avoutput0/multichannelaudiocinch0", O_RDWR) >= 0)
    {
        DeviceName deviceName;
        char buffer[NDS_MAX_DEV_LENGTH];
        deviceName.name = buffer;

        printf("Zapper: get avoutput/multichannelaudiocinch caps...\n");
        if (deviceIoctlPtr(&f_multichannelaudiocinch, AVOUTLET_GET_CAPS, &deviceName) >= 0)
        {
            printf("Zapper: avoutput/multichannelaudiocinch caps = {source=%s}\n",
                deviceName.name);
        }
    }

    /*************************** cvbscinch setup part ***************************/

    if (deviceOpen(&f_cvbscinch, "avoutput0/cvbscinch0", O_RDWR) >= 0)
    {
        DeviceName deviceName;
        char buffer[NDS_MAX_DEV_LENGTH];
        deviceName.name = buffer;

        printf("Zapper: get avoutput/cvbscinch caps...\n");
        if (deviceIoctlPtr(&f_cvbscinch, AVOUTLET_GET_CAPS, &deviceName) >= 0)
        {
            printf("Zapper: avoutput/cvbscinch caps = {source=%s}\n",
                deviceName.name);
        }
    }

    /*************************** rgbcinch setup part ****************************/

    if (deviceOpen(&f_rgbcinch, "avoutput0/rgbcinch0", O_RDWR) >= 0)
    {
        DeviceName deviceName;
        char buffer[NDS_MAX_DEV_LENGTH];
        deviceName.name = buffer;

        printf("Zapper: get avoutput/rgbcinch caps...\n");
        if (deviceIoctlPtr(&f_rgbcinch, AVOUTLET_GET_CAPS, &deviceName) >= 0)
        {
            printf("Zapper: avoutput/rgbcinch caps = {source=%s}\n",
                deviceName.name);
        }
    }

    /*************************** ushiden setup part *****************************/

    if (deviceOpen(&f_ushiden, "avoutput0/ushiden0", O_RDWR) >= 0)
    {
        DeviceName deviceName;
        char buffer[NDS_MAX_DEV_LENGTH];
        deviceName.name = buffer;

        printf("Zapper: get avoutput/ushiden caps...\n");
        if (deviceIoctlPtr(&f_ushiden, AVOUTLET_GET_CAPS, &deviceName) >= 0)
        {
            printf("Zapper: avoutput/ushiden caps = {source=%s}\n",
                deviceName.name);
        }
    }

    /*************************** scart setup part *******************************/

    if (deviceOpen(&f_scart, "avoutput0/scart0", O_RDWR) >= 0)
    {
        uint32_t version;
        SCARTCapsEx caps;
        SCARTCapsV1 theCaps;
        uint32_t config;

        printf("Zapper: get avoutput/scart caps...\n");
        if (deviceIoctlPtr(&f_scart, SCART_GET_CAPS_EX_VERSIONS, &version) >= 0)
        {
            if ((version & SCART_CAP_V1) == 0)
            {
                printf("Zapper: *E* scart0 does not support caps V1\n");
            }
            else
            {
                caps.version = SCART_CAP_V1;
                caps.capability = &theCaps;
                caps.capabilitySize = sizeof(theCaps);
                if (deviceIoctlPtr(&f_scart, SCART_GET_CAPS_EX, &caps) >= 0)
                {
                    printf("Zapper: avoutput/scart caps = {0x%X, %u, 0x%X, %d, %d, %d, %d, %d, %d, %d}\n",
                        theCaps.videoFormats,
                        theCaps.avMixerId,
                        theCaps.features,
                        theCaps.audioAttenuationMin,
                        theCaps.audioAttenuationMax,
                        theCaps.audioAttenuationStep,
                        theCaps.videoRGBOutputLevelDefault,
                        theCaps.videoRGBOutputLevelMin,
                        theCaps.videoRGBOutputLevelMax,
                        theCaps.videoRGBOutputLevelStep);
                }
            }
        }

        printf("Zapper: configure avoutput/scart...\n");
        config = SCART_VIDEO_FORMAT_RGB_CVBS;
        deviceIoctlPtr(&f_scart, SCART_CONFIGURE, &config);

        printf("Zapper: set avoutput/scart Slow Switching...\n");
        deviceIoctlInt(&f_scart, SCART_SET_SLOW_SWITCHING,  SCART_SLOW_SWITCHING_16_9);

        deviceIoctlInt(&f_scart, SCART_SUBSCRIBE_EVENTS, SCART_EVENT_SLOW_SWITCHING_RAISED);
    }
}

/*---------------------------------------------------------------------------*/

void setupAudioOutput (void)
{
    if (deviceOpen(&f_avoutput, "avoutput0/audiooutput0", O_RDWR) >= 0)
    {
        AudioOutputCaps caps;
        AudioSpeakerConfiguration config;
        ConnectionName  cnxName;
        char name[NDS_MAX_DEV_LENGTH];

        printf("Zapper: get avoutput/audiooutput caps...\n");
        if (deviceIoctlPtr(&f_avoutput, AUDIO_OUTPUT_GET_CAPS, &caps) >= 0)
        {
            printf("Zapper: avoutput/audiooutput caps = {0x%08x, %d, 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x, %d}\n",
                caps.speakerPositions,
                caps.attenuationControl,
                caps.speakerAttenuationControls,
                caps.speakerDelayControls,
                caps.attenuationMax,
                caps.delayMax,
                caps.speakerTypes,
                caps.numConnections);
        }

        printf("Zapper: configure avoutput/audiooutput Speakers...\n");
        config.frontLeft = 1;
        config.frontCentre = 0;
        config.frontRight = 1;
        config.leftSurround = 0;
        config.rightSurround = 0;
        config.rearLeftSurround = 0;
        config.rearCentre = 0;
        config.rearRightSurround = 0;
        config.subwooferPresent = 0;
        deviceIoctlPtr(&f_avoutput, AUDIO_OUTPUT_SPEAKERS_CONFIGURE, &config);

        printf("Zapper: get avoutput/audiooutput Connection name...\n");
        cnxName.connectionIndex = 0;
        cnxName.device.length = 0;
        cnxName.device.name = name;
        if (deviceIoctlPtr(&f_avoutput, AUDIO_OUTPUT_GET_CONNECTION_NAME, &cnxName) >= 0)
        {
            printf("Zapper: attach avoutput0/audiooutput0 to %s...\n", cnxName.device);
            deviceIoctlPtr(&f_avoutput, AUDIO_OUTPUT_ATTACH_SOURCE, &cnxName.device);
        }

        printf("Zapper: set avoutput/audiooutput Attenuation...\n");
        f_audio_att.speakerPositions = AUDIO_OUTPUT_SPEAKER_POS_FRONT_LEFT | AUDIO_OUTPUT_SPEAKER_POS_FRONT_RIGHT;
        f_audio_att.frontLeft = 0;
        f_audio_att.frontRight = 0;
        deviceIoctlPtr(&f_avoutput, AUDIO_OUTPUT_SET_ATTENUATION, &f_audio_att);
    }
}

/*---------------------------------------------------------------------------*/

void setupAudioProcessor (void)
{
    char name[NDS_MAX_DEV_LENGTH];
    ConnectionName cnxName;

    cnxName.connectionIndex = 0;
    cnxName.device.length = 0;
    cnxName.device.name = name;

    if (deviceOpen(&f_audio_processor, "audiopostprocessor0", O_RDWR) >= 0)
    {
        printf("Zapper: get audiopostprocessor Connection name...\n");
        if (deviceIoctlPtr(&f_audio_processor, AUDIO_POST_PROCESSOR_GET_CONNECTION_NAME, &cnxName) >= 0)
        {
            printf("Zapper: attach audiopostprocessor0 to %s...\n", cnxName.device);
            deviceIoctlPtr(&f_audio_processor, AUDIO_POST_PROCESSOR_ATTACH_SOURCE, &cnxName.device);
        }
    }
}

/*---------------------------------------------------------------------------*/

void setupAudioMixer (void)
{
    if (deviceOpen(&f_audio_mixer, "audiomixer0", O_RDWR) >= 0)
    {
        AudioMixerAttachment attach;
        AudioMixerPortAttenuation attenuation;

        printf("Zapper: attach audiomixer0 to audiodecoder0...\n");
        attach.audioDecoderId = 0;
        attach.portIndex = 0;
        deviceIoctlPtr(&f_audio_mixer, AUDIO_MIXER_ATTACH_AUDIO_DECODER, &attach);

        printf("Zapper: set audiomixer Attenuation...\n");
        attenuation.attenuation = 0; /* 0 DB*/
        attenuation.portIndex = 0;
        deviceIoctlPtr(&f_audio_mixer, AUDIO_MIXER_SET_PORT_ATTENUATION, &attenuation);
    }
}



/*---------------------------------------------------------------------------*/

void setupStreamers (void)
{
    setupOnlyDataStreamer();
    setupOnlyVideoAudioStreamers();
    setupOnlySynchroStreamer();
    setupOnlyRecordStreamer();
}

/*---------------------------------------------------------------------------*/

void setupOnlyDataStreamer(void)
{
    /*//////////////////////////////*/
    printf("Zapper: establishing data streamer...\n");
    f_data_streamer.tschannel =         &f_dmx_tschannel;

    setupDataStreamer(&f_data_streamer, 0); /* tpidfilterId=0 */
}

/*---------------------------------------------------------------------------*/

void setupOnlyVideoAudioStreamers(void)
{
    /*//////////////////////////////*/
    printf("Zapper: establishing video streamer...\n");
    f_video_streamer.demuxId =           f_demux_id;
    f_video_streamer.tschannel =        &f_dmx_tschannel;
    f_video_streamer.tpidfilter =       &f_dmx_tpid_video;
    f_video_streamer.elementaryfilter = &f_dmx_elementary_video;
    f_video_streamer.decoder =          &f_videodecoder;
    f_video_streamer.bStarted =          false;

    setupVideoStreamer(&f_video_streamer, 1); /* tpidfilterId=1 */

    /*//////////////////////////////*/
    BREAK_MSG;
    printf("Zapper: establishing audio streamer...\n");
    f_audio_streamer.demuxId =           f_demux_id;
    f_audio_streamer.tschannel =        &f_dmx_tschannel;
    f_audio_streamer.tpidfilter =       &f_dmx_tpid_audio;
    f_audio_streamer.elementaryfilter = &f_dmx_elementary_audio;
    f_audio_streamer.decoder =          &f_audiodecoder;
    f_audio_streamer.bStarted =          false;

    setupAudioStreamer(&f_audio_streamer, 2); /* tpidfilterId=2 */

    /*//////////////////////////////*/
#ifdef PIP
    BREAK_MSG;
    printf("Zapper: establishing PIP video streamer...\n");
    f_video_streamer_pip.demuxId =       f_demux_id;
    f_video_streamer_pip.tschannel =    &f_dmx_tschannel;
    f_video_streamer_pip.tpidfilter =   &f_dmx_tpid_video_pip;
    f_video_streamer_pip.elementaryfilter = &f_dmx_elementary_video_pip;
    f_video_streamer_pip.decoder =      &f_videodecoder_pip;
    f_video_streamer_pip.bStarted =      false;

    setupVideoStreamer(&f_video_streamer_pip, 4); /* tpidfilterId=4 */
#endif
}

/*---------------------------------------------------------------------------*/

void setupOnlySynchroStreamer(void)
{
    /*//////////////////////////////*/
    BREAK_MSG;
    printf("Zapper: establishing synchro streamer...\n");
    f_synchro_streamer.demuxId =         f_demux_id;
    f_synchro_streamer.tschannel =      &f_dmx_tschannel;
    f_synchro_streamer.tpidfilter =     &f_dmx_tpid_clock;
    f_synchro_streamer.clockfilter =    &f_dmx_clock;
    f_synchro_streamer.clocksync =      &f_clocksync;
    f_synchro_streamer.bStarted =        false;

    setupSynchroStreamer(&f_synchro_streamer, 3, 0); /* tpidfilterId=3, clockfilterId=0 */
}

/*---------------------------------------------------------------------------*/

void setupOnlyRecordStreamer(void)
{


    /*//////////////////////////////*/
    BREAK_MSG;
    printf("Zapper: establishing record streamer...\n");
    f_record_streamer.demuxId =          f_demux_id;
    f_record_streamer.tschannel =       &f_dmx_tschannel;
    f_record_streamer.remux =           &f_dmx_remux;
    f_record_streamer.output =          &f_dmx_output;
    f_record_streamer.bStarted =        false;

    setupRecordStreamerPreMS(&f_record_streamer, 0, 0); /* remuxId=0, outputId=0 */
    setupRecordStreamerByMS(&f_record_streamer, 0, 0); /* remuxId=0, outputId=0 */
    setupRecordStreamerPostMS(&f_record_streamer, 0, 0); /* remuxId=0, outputId=0 */
}

/*---------------------------------------------------------------------------*/

void setupDataStreamer (DataStreamer_t *pStreamer, uint8_t tpidfilterId)
{
    /*//////////////////////////////*/
    /* Store Tpid filter id*/
    pStreamer->tpidfilterId = tpidfilterId;
}

/*---------------------------------------------------------------------------*/

void setupVideoStreamer (VideoStreamer_t *pStreamer, uint8_t tpidfilterId)
{
    char devicePath[NDS_MAX_DEV_LENGTH];

    /*//////////////////////////////*/
    /* Open and configure TpidFilter*/
    sprintf(devicePath, "demux%d/tpidfilter%d", pStreamer->demuxId, tpidfilterId);
    deviceOpen(pStreamer->tpidfilter, devicePath, O_RDWR);

    printf("Zapper: attach %s to %s...\n", pStreamer->tpidfilter->deviceName.name, pStreamer->tschannel->deviceName.name);
    deviceIoctlPtr(pStreamer->tpidfilter, DEMUX_ATTACH_TSCHANNEL, &pStreamer->tschannel->id);

    /*//////////////////////////////*/
    /* Open and configure ElementaryFilter*/
    sprintf(devicePath, "demux%d/elementaryfilter", pStreamer->demuxId);
    deviceOpen(pStreamer->elementaryfilter, devicePath, O_RDWR);

    printf("Zapper: attach %s to %s...\n", pStreamer->elementaryfilter->deviceName.name, pStreamer->tpidfilter->deviceName.name);
    deviceIoctlPtr(pStreamer->elementaryfilter, DEMUX_ATTACH_TPIDFILTER, &pStreamer->tpidfilter->id);
}

/*---------------------------------------------------------------------------*/

void setupAudioStreamer (AudioStreamer_t *pStreamer, uint8_t tpidfilterId)
{
    char devicePath[NDS_MAX_DEV_LENGTH];

    /*//////////////////////////////*/
    /* Open and configure TpidFilter*/
    sprintf(devicePath, "demux%d/tpidfilter%d", pStreamer->demuxId, tpidfilterId);
    deviceOpen(pStreamer->tpidfilter, devicePath, O_RDWR);

    printf("Zapper: attach %s to %s...\n", pStreamer->tpidfilter->deviceName.name, pStreamer->tschannel->deviceName.name);
    deviceIoctlPtr(pStreamer->tpidfilter, DEMUX_ATTACH_TSCHANNEL, &pStreamer->tschannel->id);

    /*//////////////////////////////*/
    /* Open and configure ElementaryFilter*/
    sprintf(devicePath, "demux%d/elementaryfilter", pStreamer->demuxId);
    deviceOpen(pStreamer->elementaryfilter, devicePath, O_RDWR);

    printf("Zapper: attach %s to %s...\n", pStreamer->elementaryfilter->deviceName.name, pStreamer->tpidfilter->deviceName.name);
    deviceIoctlPtr(pStreamer->elementaryfilter, DEMUX_ATTACH_TPIDFILTER, &pStreamer->tpidfilter->id);
}

/*---------------------------------------------------------------------------*/

void setupSynchroStreamer (SynchroStreamer_t *pStreamer, uint8_t tpidfilterId, uint8_t clockfilterId)
{
    char devicePath[NDS_MAX_DEV_LENGTH];

    /*//////////////////////////////*/
    /* Open and configure TpidFilter*/
    sprintf(devicePath, "demux%d/tpidfilter%d", pStreamer->demuxId, tpidfilterId);
    deviceOpen(pStreamer->tpidfilter, devicePath, O_RDWR);

    printf("Zapper: attach %s to %s...\n", pStreamer->tpidfilter->deviceName.name, pStreamer->tschannel->deviceName.name);
    deviceIoctlPtr(pStreamer->tpidfilter, DEMUX_ATTACH_TSCHANNEL, &pStreamer->tschannel->id);

    /*//////////////////////////////*/
    /* Open and configure ClockFilter*/
    sprintf(devicePath, "demux%d/clockfilter%d", pStreamer->demuxId, clockfilterId);
    if (deviceOpen(pStreamer->clockfilter, devicePath, O_RDWR) >= 0)
    {
        uint8_t nbClockSyncConnections;
        int clocksyncIds[16];
        int idx;

        printf("Zapper: get %s caps...\n", pStreamer->clockfilter->deviceName.name);
        if (deviceIoctlPtr(pStreamer->clockfilter, DEMUX_CLOCKFILTER_GET_CAPS, &nbClockSyncConnections) >= 0)
        {
            printf("Zapper: DemuxClockfilter caps = {%d}\n",
                nbClockSyncConnections);
        }

        printf("Zapper: get %s connectable clocksync ids...\n", pStreamer->clockfilter->deviceName.name);
        if (deviceIoctlPtr(pStreamer->clockfilter, DEMUX_CLOCKFILTER_GET_CLOCK_SYNC_CONNECTION_IDS, clocksyncIds) >= 0)
        {
            char message[512];

            strcpy(message, "clockfilter connectable clocksync ids = {");
            for (idx = 0; idx < nbClockSyncConnections; idx++)
            {
                sprintf(message+strlen(message), "%d,", clocksyncIds[idx]);
            }
            strcat(message, "}\n");
            printf("Zapper: %s", message);
        }

        /* we may attach the clockfilter to the pcr tpidfilter*/
        /* only after being attached to a clocksync device*/
    }
}

/*---------------------------------------------------------------------------*/

void setupRecordStreamerPreMS (RecordStreamer_t *pStreamer, uint8_t remuxId, uint8_t outputId)
{
    char devicePath[NDS_MAX_DEV_LENGTH];

    /*//////////////////////////////*/
    /* setup remux device*/
    sprintf(devicePath, "demux%d/remux%d", pStreamer->demuxId, remuxId);
    if (deviceOpen(pStreamer->remux, devicePath, O_RDWR) >= 0)
    {
        DemuxRemuxCaps caps;

        printf("Zapper: get demux/remux caps...\n");
        if (deviceIoctlPtr(pStreamer->remux, DEMUX_REMUX_GET_CAPS, &caps) >= 0)
        {
            printf("Zapper: demux/remux caps = {%d, 0x%x, %d}\n",
                caps.numSinkConnections,
                caps.functionalityMask,
                caps.numTpidsMax);
        }

        printf("Zapper: attach demux%d/remux%d to demux%d/tschannel%d...\n", pStreamer->demuxId, remuxId, pStreamer->demuxId, pStreamer->tschannel->id);
        deviceIoctlPtr(pStreamer->remux, DEMUX_ATTACH_TSCHANNEL, &pStreamer->tschannel->id);
    }
}

/*---------------------------------------------------------------------------*/

void setupRecordStreamerByMS (RecordStreamer_t *pStreamer, uint8_t remuxId, uint8_t outputId)
{
    char devicePath[NDS_MAX_DEV_LENGTH];

    /*//////////////////////////////*/
    /* setup ouptput device*/
    sprintf(devicePath, "demux%d/output%d", pStreamer->demuxId, outputId);
    if (deviceOpen(pStreamer->output, devicePath, O_RDWR) >= 0)
    {
        uint32_t bufferFlags;

        printf("Zapper: get demux/output caps...\n");
        if (deviceIoctlPtr(pStreamer->output, DEMUX_OUTPUT_GET_CAPS, &bufferFlags) >= 0)
        {
            printf("Zapper: DemuxOutput caps = {0x%x}\n",
                bufferFlags);

            f_dmx_output_use_mmap = (bufferFlags & DEMUX_BUFFER_CAP_KERNEL_DATA_TRANSFER_MODE) != 0;
        }

        printf("Zapper: configure demux/output (buffer size=%d kbytes)...\n", f_dmx_output_buffer_size / 1024);
        deviceIoctlPtr(pStreamer->output, DEMUX_SET_BUFFER_SIZE, &f_dmx_output_buffer_size);
    }
}

/*---------------------------------------------------------------------------*/

void setupRecordStreamerPostMS (RecordStreamer_t *pStreamer, uint8_t remuxId, uint8_t outputId)
{
    char devicePath[NDS_MAX_DEV_LENGTH];
    DeviceName deviceName;
    
    printf("Zapper: attach demux%d/remux%d to demux%d/output%d...\n", pStreamer->demuxId, remuxId, pStreamer->demuxId, outputId);
    deviceName.name = devicePath;
    deviceName.length = sprintf(devicePath, "/dev/nds/demux%d/output%d", pStreamer->demuxId, outputId) + 1;
    deviceIoctlPtr(pStreamer->remux, DEMUX_ATTACH_SINK, &deviceName);
    
    printf("Zapper: configure demux/remux (normal mode)...\n");
    deviceIoctlInt(pStreamer->remux, DEMUX_REMUX_CONFIGURE, DEMUX_REMUX_MODE_NORMAL);

    /* add remux tpids */
    if (pStreamer->videoPid != 0)
    {
        deviceIoctlPtr(pStreamer->remux, DEMUX_REMUX_ADD_TPID, &pStreamer->videoPid);
    }

    if (pStreamer->audioPid != 0)
    {
        deviceIoctlPtr(pStreamer->remux, DEMUX_REMUX_ADD_TPID, &pStreamer->audioPid);
    }

}


/*---------------------------------------------------------------------------*/

void configureVideoDecoder(VideoStreamer_t *pStreamer)
{
    VideoDecoderConfigurationEx vdconfig;
    
    printf("Zapper: configure videodecoder (streamFormat=MPEG_PES, encodedFormat=%s, source=DEMUX)...\n",
	   (pStreamer->videoType == VIDEO_DECODER_ENCODED_FORMAT_MPEG2) ? "MPEG2" : "MPEG4");
    vdconfig.source = VIDEO_DECODER_INPUT_DEMUX;
    vdconfig.streamFormat = STREAM_FORMAT_MPEG_PES;
    vdconfig.encodedFormat = pStreamer->videoType;
    vdconfig.streamId = VIDEO_DECODER_IGNORE_ID;
    deviceIoctlPtr(pStreamer->decoder, VIDEO_DECODER_CONFIGURE_EX, &vdconfig);
}


/*---------------------------------------------------------------------------*/

void setupAndStartVideoFilter(VideoStreamer_t *pStreamer)
{       
    DemuxElementaryfilter filter;

    deviceIoctlPtr(pStreamer->tpidfilter, DEMUX_TPIDFILTER_SET_TPID,
		   &pStreamer->videoPid);
       
    printf("Zapper: set Video elementaryfilter (output=videodecoder%d)...\n", pStreamer->decoder->id);
    filter.streamType = 0x02;    /* MPEG2 video (from 13818-1) */
    filter.filterMode = DEMUX_ELEMENTARYFILTER_MODE_PES;
    filter.outputDevice = pStreamer->decoder->deviceName;
    deviceIoctlPtr(pStreamer->elementaryfilter, DEMUX_ELEMENTARYFILTER_SET_FILTER, &filter);
    
    printf("Zapper: start Video elementaryfilter...\n");
    deviceIoctl(pStreamer->elementaryfilter, DEMUX_START);
}


/*---------------------------------------------------------------------------*/

void startVideoStreamer (VideoStreamer_t *pStreamer)
{
    if (pStreamer && !pStreamer->bStarted && pStreamer->videoPid != 0)
    {
        if (pStreamer->videoType != f_videodecoder_encoding)
        {

            printf("Zapper: change videodecoder configuration...\n");
            deviceIoctl(pStreamer->decoder, VIDEO_DECODER_STOP);

	    /* configure video decoder */
	    configureVideoDecoder(pStreamer);
            
	    deviceIoctl(pStreamer->decoder, VIDEO_DECODER_START);

            f_videodecoder_encoding = pStreamer->videoType;
        }

        printf("Zapper: set Video tpidfilter (pid=%d)...\n", pStreamer->videoPid);
	/* setup and start video elementary filter */
	setupAndStartVideoFilter(pStreamer);

        pStreamer->bStarted = true;
    }
}

/*---------------------------------------------------------------------------*/

void stopVideoStreamer (VideoStreamer_t *pStreamer)
{
    if (pStreamer && pStreamer->bStarted)
    {
        deviceIoctl(pStreamer->elementaryfilter, DEMUX_STOP);

        deviceIoctl(pStreamer->decoder, VIDEO_DECODER_STOP);

        deviceIoctl(pStreamer->decoder, VIDEO_DECODER_FLUSH_RATE_BUFFER);

        deviceIoctl(pStreamer->decoder, VIDEO_DECODER_START);

        pStreamer->bStarted = false;
    }
}

/*---------------------------------------------------------------------------*/

void configureAudioDecoder(AudioStreamer_t *pStreamer)
{
    AudioDecoderConfigurationEx adconfig;
    
    printf("Zapper: configure audiodecoder (streamFormat=MPEG_PES, "
	   "encodedFormat=%s, source=DEMUX)...\n",
	   (pStreamer->audioType ==
	    AUDIO_DECODER_ENCODED_MPEG) ? "MPEG" : "AC3");
        
    adconfig.source = AUDIO_DECODER_INPUT_DEMUX;
    adconfig.streamFormat = STREAM_FORMAT_MPEG_PES;
/*     adconfig.encodedFormat = AUDIO_DECODER_ENCODED_MPEG; */
    adconfig.encodedFormat = pStreamer->audioType; /*  AUDIO_DECODER_ENCODED_AC3;  AUDIO_DECODER_ENCODED_MPEG; */

    adconfig.streamId = AUDIO_DECODER_IGNORE_ID;
    adconfig.pcmSampleRate = AUDIO_DECODER_PCM_SAMPLE_RATE_44_1;
    adconfig.pcmSampleSize = AUDIO_DECODER_PCM_SAMPLE_SIZE_16;
    adconfig.pcmFlags =
	AUDIO_DECODER_PCM_FLAG_LE |
	AUDIO_DECODER_PCM_FLAG_STEREO |
	AUDIO_DECODER_PCM_FLAG_SIGNED;
    
    deviceIoctlPtr(&f_audiodecoder, AUDIO_DECODER_CONFIGURE_EX, &adconfig);
}


/*---------------------------------------------------------------------------*/

void setupAndStartAudioFilter(AudioStreamer_t *pStreamer)
{
    DemuxElementaryfilter filter;
    
    printf("Zapper: set Audio tpidfilter (pid=%d)...\n", pStreamer->audioPid);
    deviceIoctlPtr(pStreamer->tpidfilter, DEMUX_TPIDFILTER_SET_TPID, &pStreamer->audioPid);
    
    printf("Zapper: set Audio elementaryfilter (output=audiodecoder%d)...\n", pStreamer->decoder->id);
    filter.streamType = 0x03;    /* MPEG1 audio (from 13818-1) */
    filter.filterMode = DEMUX_ELEMENTARYFILTER_MODE_PES;
    filter.outputDevice = pStreamer->decoder->deviceName;
    deviceIoctlPtr(pStreamer->elementaryfilter, DEMUX_ELEMENTARYFILTER_SET_FILTER, &filter);
    
    printf("Zapper: start Audio elementaryfilter...\n");
    deviceIoctl(pStreamer->elementaryfilter, DEMUX_START);
}
     
/*---------------------------------------------------------------------------*/

void startAudioStreamer (AudioStreamer_t *pStreamer)
{

    if (pStreamer && !pStreamer->bStarted && pStreamer->audioPid != 0)
    {
        if (pStreamer->audioType != f_audiodecoder_encoding)
        {
            printf("Zapper: change audiodecoder configuration...\n");
            deviceIoctl(pStreamer->decoder, AUDIO_DECODER_STOP);

	    /* configure audio decoder */
	    configureAudioDecoder(pStreamer);
	    
            deviceIoctl(pStreamer->decoder, AUDIO_DECODER_START);

            f_audiodecoder_encoding = pStreamer->audioType;
        }

	/* setup and start the audio filters */
	setupAndStartAudioFilter(pStreamer);
	
	pStreamer->bStarted = true;
    }
}

/*---------------------------------------------------------------------------*/

void stopAudioStreamer (AudioStreamer_t *pStreamer)
{
    if (pStreamer && pStreamer->bStarted)
    {
        deviceIoctl(pStreamer->elementaryfilter, DEMUX_STOP);

        deviceIoctl(pStreamer->decoder, AUDIO_DECODER_STOP);

        deviceIoctl(pStreamer->decoder, AUDIO_DECODER_FLUSH_RATE_BUFFER);

        deviceIoctl(pStreamer->decoder, AUDIO_DECODER_START);

        pStreamer->bStarted = false;
    }
}

/*---------------------------------------------------------------------------*/

void startSynchroStreamer (SynchroStreamer_t *pStreamer)
{
    if (pStreamer && !pStreamer->bStarted && pStreamer->pcrPid != 0 && pStreamer->pcrPid != 0x1fff)
    {
        printf("Zapper: set PCR tpidfilter (pid=%d)...\n", pStreamer->pcrPid);
        deviceIoctlPtr(pStreamer->tpidfilter, DEMUX_TPIDFILTER_SET_TPID, &pStreamer->pcrPid);

        printf("Zapper: start clockfilter %s...\n", pStreamer->clockfilter->deviceName.name);
        deviceIoctl(pStreamer->clockfilter, DEMUX_START);

        pStreamer->bStarted = true;
    }
}

/*---------------------------------------------------------------------------*/

void stopSynchroStreamer (SynchroStreamer_t *pStreamer)
{
    if (pStreamer && pStreamer->bStarted)
    {
        deviceIoctl(pStreamer->clockfilter, DEMUX_STOP);

        pStreamer->bStarted = false;
    }
}

/*---------------------------------------------------------------------------*/

void setDefaultTransponders (TunerMode_t *pTunerMode)
{
    int index;

    /* the scanning has failed, use default hard coded transponders */
    printf("Zapper: keeping default hard coded transponders for %s\n", pTunerMode->name);

    switch (pTunerMode->mode)
    {
    case TUNER_MODE_SAT_DVB_S:
        for (index = 0; index < sizeof(f_dvbs_default_transponders)/sizeof(Transponder_dvbs_t); index++)
        {
            f_nb_transponders ++;
            f_transponders = realloc(f_transponders, f_nb_transponders*sizeof(Transponder_t));

            f_transponders[f_nb_transponders-1].lnb = f_dvbs_default_transponders[index].lnb;
            f_transponders[f_nb_transponders-1].tuner.mode = pTunerMode->mode;
            f_transponders[f_nb_transponders-1].tuner.u.DVBS = f_dvbs_default_transponders[index].tuner;
        }
        break;

    case TUNER_MODE_SAT_DVB_S2:
        for (index = 0; index < sizeof(f_dvbs2_default_transponders)/sizeof(Transponder_dvbs2_t); index++)
        {
            f_nb_transponders ++;
            f_transponders = realloc(f_transponders, f_nb_transponders*sizeof(Transponder_t));

            f_transponders[f_nb_transponders-1].lnb = f_dvbs2_default_transponders[index].lnb;
            f_transponders[f_nb_transponders-1].tuner.mode = pTunerMode->mode;
            f_transponders[f_nb_transponders-1].tuner.u.DVBS2 = f_dvbs2_default_transponders[index].tuner;
        }
        break;

    case TUNER_MODE_CAB_ANNEX_A:
    case TUNER_MODE_CAB_ANNEX_B:
    case TUNER_MODE_CAB_ANNEX_C:
    case TUNER_MODE_CAB_ANNEX_D:
        for (index = 0; index < sizeof(f_cable_default_transponders)/sizeof(Transponder_cable_t); index++)
        {
            f_nb_transponders ++;
            f_transponders = realloc(f_transponders, f_nb_transponders*sizeof(Transponder_t));

            f_transponders[f_nb_transponders-1].lnb = f_cable_default_transponders[index].lnb;
            f_transponders[f_nb_transponders-1].tuner.mode = pTunerMode->mode;
            f_transponders[f_nb_transponders-1].tuner.u.cable = f_cable_default_transponders[index].tuner;
        }
        break;

    case TUNER_MODE_TER_DVB_T:
        for (index = 0; index < sizeof(f_dvbt_default_transponders)/sizeof(Transponder_dvbt_t); index++)
        {
            f_nb_transponders ++;
            f_transponders = realloc(f_transponders, f_nb_transponders*sizeof(Transponder_t));

            f_transponders[f_nb_transponders-1].lnb = f_dvbt_default_transponders[index].lnb;
            f_transponders[f_nb_transponders-1].tuner.mode = pTunerMode->mode;
            f_transponders[f_nb_transponders-1].tuner.u.DVBT = f_dvbt_default_transponders[index].tuner;
        }
        break;

    default:
        printf("Zapper: *W* this app doesn't support tuner mode 0x%x\n", pTunerMode->mode);
        break;
    }
}

/*---------------------------------------------------------------------------*/

void scanNetwork (void)
{
    LNBConfiguration lnbConfigs[] =
    {
        { LNB_POLARISATION_HORIZONTAL, LNB_BAND_LOW  },
        { LNB_POLARISATION_VERTICAL,   LNB_BAND_LOW  },
        { LNB_POLARISATION_HORIZONTAL, LNB_BAND_HIGH },
        { LNB_POLARISATION_VERTICAL,   LNB_BAND_HIGH },
    };
#   define NB_LNB_CONFIGS   (sizeof(lnbConfigs)/sizeof(LNBConfiguration))

    TunerScanCaps caps;
    TunerScanConfigure config;
    int imode, iconfig, index;
    int counter;

    if (f_tuner.fd < 0)
        return;

    for (imode = 0; imode <= NB_TUNER_MODES; imode++)
    {
        if ( !(f_tuner_mode_table[imode].mode & f_tuner_modes) )
        {
            continue; /* the device doesn't support this mode */
        }
        counter = f_nb_transponders; /* used later to know if the scan succeeds */

        printf("Zapper: get tuner scan caps for %s...\n", f_tuner_mode_table[imode].name);
        caps.mode = f_tuner_mode_table[imode].mode;
        if (deviceIoctlPtr(&f_tuner, TUNER_GET_SCAN_CAPS, &caps) < 0)
        {
            setDefaultTransponders(&f_tuner_mode_table[imode]);
            continue;
        }

        printf("Zapper: tuner scan caps = {0x%x, 0x%x, %d}\n",
            caps.mode, caps.scanFeatures, caps.carrierOffsetMax);

        if ((caps.scanFeatures & (TUNER_FEATURE_SCAN_AUTOFEC|TUNER_FEATURE_SCAN_AUTOSYMBOLRATE|TUNER_FEATURE_SCAN_AUTOMODULATION))
            != (TUNER_FEATURE_SCAN_AUTOFEC|TUNER_FEATURE_SCAN_AUTOSYMBOLRATE|TUNER_FEATURE_SCAN_AUTOMODULATION))
        {
            printf("Zapper: *W* tuner does not support full automatic scanning\n");
            setDefaultTransponders(&f_tuner_mode_table[imode]);
            continue;
        }
        f_tuner_mode_table[imode].carrierOffsetMax = caps.carrierOffsetMax,

        /* configure the tuner for scanning
        ** this puts the device in scanning mode, so it can no more be used for tuning (normal mode) */
        printf("Zapper: set tuner scan config, mode=%s, others=AUTO...\n", f_tuner_mode_table[imode].name);
        config.mode = f_tuner_mode_table[imode].mode;
        config.modulations = 0; /* ignored since device supports auto modulation */
        config.fecs = 0; /* ignored since device supports auto fec */
        config.numSymbolRates = 0; /* none needed since device supports auto symbol rate */
        if (deviceIoctlPtr(&f_tuner, TUNER_SCAN_CONFIGURE, &config) < 0)
        {
            setDefaultTransponders(&f_tuner_mode_table[imode]);
            continue;
        }

        switch (f_tuner_mode_table[imode].mode)
        {
        case TUNER_MODE_SAT_DVB_S:
        case TUNER_MODE_SAT_DVB_S2:

            /* in satellite mode, configure the lnb in the 4 possible schemes */
            for (iconfig = 0; iconfig < NB_LNB_CONFIGS; iconfig++)
            {
                printf("Zapper: set lnb config to %s/%s...\n",
                    lnbConfigs[iconfig].polarisation == LNB_POLARISATION_HORIZONTAL ? "Horizontal" : LNB_POLARISATION_VERTICAL ? "Vertical" : LNB_POLARISATION_LHCP ? "LHCP" : LNB_POLARISATION_RHCP ? "RHCP" : "None",
                    lnbConfigs[iconfig].band == LNB_BAND_LOW ? "Low" : LNB_BAND_HIGH ? "High" : "None");
                deviceIoctlPtr(&f_lnb, LNB_CONFIGURE, &lnbConfigs[iconfig]);

                printf("Zapper: scanning band from %d kHz to %d kHz, setps of %d kHz...\n",
                    f_tuner_mode_table[imode].frequencyMin,
                    f_tuner_mode_table[imode].frequencyMax,
                    f_tuner_mode_table[imode].carrierOffsetMax);
                scanBand
                (
                    lnbConfigs[iconfig].polarisation,
                    lnbConfigs[iconfig].band,
                    f_tuner_mode_table[imode].mode,
                    f_tuner_mode_table[imode].frequencyMin,
                    f_tuner_mode_table[imode].frequencyMax,
                    f_tuner_mode_table[imode].carrierOffsetMax
                );
            }

            break;

        case TUNER_MODE_CAB_ANNEX_A:
        case TUNER_MODE_CAB_ANNEX_B:
        case TUNER_MODE_CAB_ANNEX_C:
        case TUNER_MODE_CAB_ANNEX_D:

            printf("Zapper: scanning band from %d kHz to %d kHz, setps of %d kHz...\n",
                f_tuner_mode_table[imode].frequencyMin,
                f_tuner_mode_table[imode].frequencyMax,
                f_tuner_mode_table[imode].carrierOffsetMax);
            scanBand
            (
                LNB_POLARISATION_NONE,
                LNB_BAND_NONE,
                f_tuner_mode_table[imode].mode,
                f_tuner_mode_table[imode].frequencyMin,
                f_tuner_mode_table[imode].frequencyMax,
                f_tuner_mode_table[imode].carrierOffsetMax
            );

            break;

        case TUNER_MODE_TER_DVB_T:

            printf("Zapper: scanning band from %d kHz to %d kHz, setps of %d kHz...\n",
                f_tuner_mode_table[imode].frequencyMin,
                f_tuner_mode_table[imode].frequencyMax,
                f_tuner_mode_table[imode].carrierOffsetMax);
            scanBand
            (
                LNB_POLARISATION_NONE,
                LNB_BAND_NONE,
                f_tuner_mode_table[imode].mode,
                f_tuner_mode_table[imode].frequencyMin,
                f_tuner_mode_table[imode].frequencyMax,
                f_tuner_mode_table[imode].carrierOffsetMax
            );

            break;

        default:
            printf("Zapper: *W* this app doesn't supported tuner mode 0x%x\n", f_tuner_mode_table[imode].mode);
            break;

        }

        /* no new transponders detected for this mode ? */
        if (counter == f_nb_transponders)
        {
            printf("Zapper: *W* no transponder found while scanning\n");
            setDefaultTransponders(&f_tuner_mode_table[imode]);
        }
    }

    /* print the list of frequencies that will be used by this app */
    printf("Zapper: final list of frequencies:\n");
    for (index = 0; index < f_nb_transponders; index++)
    {
        switch (f_transponders[index].tuner.mode)
        {
        case TUNER_MODE_SAT_DVB_S:
            printf("Zapper:   TUNER_MODE_SAT_DVB_S:   freq=%010d, symbolRate=%d, fec=0x%x, inversion=%d, polarisation=%s, band=%s\n",
                f_transponders[index].tuner.u.DVBS.frequency,
                f_transponders[index].tuner.u.DVBS.symbolRate,
                f_transponders[index].tuner.u.DVBS.fec,
                f_transponders[index].tuner.u.DVBS.inversion,
                f_transponders[index].lnb.polarisation == LNB_POLARISATION_HORIZONTAL ? "Horizontal" : LNB_POLARISATION_VERTICAL ? "Vertical" : LNB_POLARISATION_LHCP ? "LHCP" : LNB_POLARISATION_RHCP ? "RHCP" : "None",
                f_transponders[index].lnb.band == LNB_BAND_LOW ? "Low" : LNB_BAND_HIGH ? "High" : "None");
            break;

        case TUNER_MODE_SAT_DVB_S2:
            printf("Zapper:   TUNER_MODE_SAT_DVB_S2:  freq=%010d, psk=0x%x, symbolRate=%d, fec=0x%x, inversion=%d, roloff=0x%x, polarisation=%s, band=%s\n",
                f_transponders[index].tuner.u.DVBS2.frequency,
                f_transponders[index].tuner.u.DVBS2.modulation.psk,
                f_transponders[index].tuner.u.DVBS2.symbolRate,
                f_transponders[index].tuner.u.DVBS2.fec,
                f_transponders[index].tuner.u.DVBS2.inversion,
                f_transponders[index].tuner.u.DVBS2.rollOff,
                f_transponders[index].lnb.polarisation == LNB_POLARISATION_HORIZONTAL ? "Horizontal" : LNB_POLARISATION_VERTICAL ? "Vertical" : LNB_POLARISATION_LHCP ? "LHCP" : LNB_POLARISATION_RHCP ? "RHCP" : "None",
                f_transponders[index].lnb.band == LNB_BAND_LOW ? "Low" : LNB_BAND_HIGH ? "High" : "None");
            break;

        case TUNER_MODE_CAB_ANNEX_A:
        case TUNER_MODE_CAB_ANNEX_B:
        case TUNER_MODE_CAB_ANNEX_C:
        case TUNER_MODE_CAB_ANNEX_D:
            printf("Zapper:   TUNER_MODE_CAB_ANNEX_X: freq=%010d, qam=0x%x, symbolRate=%d, inversion=%d\n",
                f_transponders[index].tuner.u.cable.frequency,
                f_transponders[index].tuner.u.cable.modulation.qam,
                f_transponders[index].tuner.u.cable.symbolRate,
                f_transponders[index].tuner.u.cable.inversion);

        case TUNER_MODE_TER_DVB_T:
            printf("Zapper:   TUNER_MODE_TER_DVB_T:   freq=%010d, qam=0x%x, psk=0x%x, codeRateLP=%d, inversion=%d\n",
                f_transponders[index].tuner.u.DVBT.frequency,
                f_transponders[index].tuner.u.DVBT.modulation.qam,
                f_transponders[index].tuner.u.DVBT.modulation.psk,
                f_transponders[index].tuner.u.DVBT.codeRateLP,
                f_transponders[index].tuner.u.DVBT.inversion);

        default:
            printf("Zapper: *W* this app doesn't support tuner mode 0x%x\n", f_transponders[index].tuner.mode);
            break;
        }
    }

    /* once we have finished the scanning,
    ** we must close and reopen the tuner device so it can be used in normal mode */
    deviceClose(&f_tuner);
    if (deviceOpen(&f_tuner, "tuner0", O_RDWR) >= 0)
    {
        /* in satellite mode, reattach the tuner to the lnb */
        if (f_tuner_modes & (TUNER_MODE_SAT_DVB_S | TUNER_MODE_SAT_DVB_S2))
        {
            printf("Zapper: attach tuner%d to lnb%d...\n", f_tuner.id, f_lnb.id);
            deviceIoctlInt(&f_tuner, TUNER_ATTACH_LNB, f_lnb.id);
        }
    }
}

/*---------------------------------------------------------------------------*/

void scanBand (uint8_t polar, uint8_t band, uint32_t mode, uint32_t freqMin, uint32_t freqMax, uint32_t freqOffset)
{
    TunerStatus status;
    uint32_t frequency;
    struct pollfd evfd;
    bool locked = false;
    int events;
    int rv;

    if (f_tuner.fd < 0)
        return;

    /* need to suscribe events on tuner */
    deviceIoctlInt(&f_tuner, TUNER_SUBSCRIBE_EVENTS, TUNER_EVENT_SCAN_LOCKED | TUNER_EVENT_SCAN_FAILED);

    /* scan the band from frequency min to max */
    frequency = freqMin;
    while (frequency < freqMax)
    {
        /* scan tune on the frequency */
/*      printf("Zapper: scan tune to frequency %d...\n", frequency);*/
        deviceIoctlPtr(&f_tuner, TUNER_SCAN_TUNE, &frequency);

        /* need to poll the tuner and wait */
        evfd.fd = f_tuner.fd;
        evfd.events = POLLPRI;
        evfd.revents = 0;

        /* wait for the next event to happen */
        if ((rv = poll(&evfd, 1, 800)) <= 0)
        {
            if (rv < 0) /* error*/
            {
                printf("Zapper: *E* tuner poll() failed, errno=%s\n", errnoStr());
            }
            else /* timeout*/
            {
                printf("Zapper: *E* tuner poll() timeout\n");
            }
        }

        /* event raised on tuner: get it */
        events = 0;
        deviceIoctlPtr(&f_tuner, TUNER_GET_EVENTS, &events);

        /* check if the event is the expected one */
        if ((events & TUNER_EVENT_SCAN_LOCKED) == 0)
        {
            /* next scanning step */
            frequency += freqOffset;
            continue;
        }

        /* tuner carrier lock event raised it's ok, get status */
        memset(&status, 0, sizeof(status));
        deviceIoctlPtr(&f_tuner, TUNER_GET_STATUS, &status);

        switch (mode)
        {
        case TUNER_MODE_SAT_DVB_S:

            if (status.u.DVBS.signalStatus & TUNER_SCAN_LOCKED)
            {
                printf("Zapper: GOT sync lock in TUNER_MODE_SAT_DVB_S. Parameters are:\n");
                printf("Zapper:     frequency = %d\n",          status.u.DVBS.frequency);
                printf("Zapper:     symbolRate = %d\n",         status.u.DVBS.symbolRate);
                printf("Zapper:     fec = 0x%x\n",              status.u.DVBS.fec);
                printf("Zapper:     berWindow = %d\n",          status.u.DVBS.berWindow);
                printf("Zapper:     berCount = %d\n",           status.u.DVBS.berCount);
                printf("Zapper:     signalStrength = %d\n",     status.u.DVBS.signalStrength);
                printf("Zapper:     inversion = %d\n",          status.u.DVBS.inversion);
                printf("Zapper:     signalStatus = 0x%x\n",     status.u.DVBS.signalStatus);

                f_nb_transponders ++;
                f_transponders = realloc(f_transponders, f_nb_transponders*sizeof(Transponder_t));

                f_transponders[f_nb_transponders-1].lnb.polarisation = polar;
                f_transponders[f_nb_transponders-1].lnb.band = band;
                f_transponders[f_nb_transponders-1].tuner.mode = mode;
                f_transponders[f_nb_transponders-1].tuner.u.DVBS.frequency = status.u.DVBS.frequency;
                f_transponders[f_nb_transponders-1].tuner.u.DVBS.symbolRate = status.u.DVBS.symbolRate;
                f_transponders[f_nb_transponders-1].tuner.u.DVBS.fec = status.u.DVBS.fec;
                f_transponders[f_nb_transponders-1].tuner.u.DVBS.inversion = status.u.DVBS.inversion;
                locked = true;
            }
            break;

        case TUNER_MODE_SAT_DVB_S2:

            if (status.u.DVBS2.signalStatus & TUNER_SCAN_LOCKED)
            {
                printf("Zapper: GOT sync lock in TUNER_MODE_SAT_DVB_S2. Parameters are:\n");
                printf("Zapper:     frequency = %d\n",          status.u.DVBS2.frequency);
                printf("Zapper:     modulation.psk = 0x%x\n",   status.u.DVBS2.modulation.psk);
                printf("Zapper:     symbolRate = %d\n",         status.u.DVBS2.symbolRate);
                printf("Zapper:     fec = 0x%x\n",              status.u.DVBS2.fec);
                printf("Zapper:     berWindow = %d\n",          status.u.DVBS2.berWindow);
                printf("Zapper:     berCount = %d\n",           status.u.DVBS2.berCount);
                printf("Zapper:     signalStrength = %d\n",     status.u.DVBS2.signalStrength);
                printf("Zapper:     inversion = %d\n",          status.u.DVBS2.inversion);
                printf("Zapper:     signalStatus = 0x%x\n",     status.u.DVBS2.signalStatus);
                printf("Zapper:     rollOff = 0x%x\n",          status.u.DVBS2.rollOff);

                f_nb_transponders ++;
                f_transponders = realloc(f_transponders, f_nb_transponders*sizeof(Transponder_t));

                f_transponders[f_nb_transponders-1].lnb.polarisation = polar;
                f_transponders[f_nb_transponders-1].lnb.band = band;
                f_transponders[f_nb_transponders-1].tuner.mode = mode;
                f_transponders[f_nb_transponders-1].tuner.u.DVBS2.modulation = status.u.DVBS2.modulation;
                f_transponders[f_nb_transponders-1].tuner.u.DVBS2.frequency = status.u.DVBS2.frequency;
                f_transponders[f_nb_transponders-1].tuner.u.DVBS2.symbolRate = status.u.DVBS2.symbolRate;
                f_transponders[f_nb_transponders-1].tuner.u.DVBS2.fec = status.u.DVBS2.fec;
                f_transponders[f_nb_transponders-1].tuner.u.DVBS2.inversion = status.u.DVBS2.inversion;
                f_transponders[f_nb_transponders-1].tuner.u.DVBS2.rollOff = status.u.DVBS2.rollOff;
                locked = true;
            }
            break;

        case TUNER_MODE_CAB_ANNEX_A:
        case TUNER_MODE_CAB_ANNEX_B:
        case TUNER_MODE_CAB_ANNEX_C:
        case TUNER_MODE_CAB_ANNEX_D:

            if (status.u.cable.signalStatus & TUNER_SCAN_LOCKED)
            {
                printf("Zapper: GOT sync lock in TUNER_MODE_CAB_ANNEX_X. Parameters are:\n");
                printf("Zapper:     frequency = %d\n",          status.u.cable.frequency);
                printf("Zapper:     modulation.qam = 0x%x\n",   status.u.cable.modulation.qam);
                printf("Zapper:     symbolRate = %d\n",         status.u.cable.symbolRate);
                printf("Zapper:     berWindow = %d\n",          status.u.cable.berWindow);
                printf("Zapper:     berCount = %d\n",           status.u.cable.berCount);
                printf("Zapper:     signalStrength = %d\n",     status.u.cable.signalStrength);
                printf("Zapper:     inversion = %d\n",          status.u.cable.inversion);

                f_nb_transponders ++;
                f_transponders = realloc(f_transponders, f_nb_transponders*sizeof(Transponder_t));

                f_transponders[f_nb_transponders-1].lnb.polarisation = polar;
                f_transponders[f_nb_transponders-1].lnb.band = band;
                f_transponders[f_nb_transponders-1].tuner.mode = mode;
                f_transponders[f_nb_transponders-1].tuner.u.cable.modulation = status.u.cable.modulation;
                f_transponders[f_nb_transponders-1].tuner.u.cable.frequency = status.u.cable.frequency;
                f_transponders[f_nb_transponders-1].tuner.u.cable.symbolRate = status.u.cable.symbolRate;
                f_transponders[f_nb_transponders-1].tuner.u.cable.inversion = status.u.cable.inversion;
                locked = true;
            }
            break;

        case TUNER_MODE_TER_DVB_T:

            if (status.u.DVBT.signalStatus & TUNER_SCAN_LOCKED)
            {
                printf("Zapper: GOT sync lock in TUNER_MODE_TER_DVB_T. Parameters are:\n");
                printf("Zapper:     frequency = %d\n",          status.u.DVBT.frequency);
                printf("Zapper:     modulation.qam = 0x%x\n",   status.u.DVBT.modulation.qam);
                printf("Zapper:     modulation.psk = 0x%x\n",   status.u.DVBT.modulation.psk);
                printf("Zapper:     code rate hp = 0x%x\n",     status.u.DVBT.codeRateHP);
                printf("Zapper:     code rate lp = 0x%x\n",     status.u.DVBT.codeRateLP);
                printf("Zapper:     berWindow = %d\n",          status.u.DVBT.berWindow);
                printf("Zapper:     berCount = %d\n",           status.u.DVBT.berCount);
                printf("Zapper:     signalStrength = %d\n",     status.u.DVBT.signalStrength);
                printf("Zapper:     inversion = %d\n",          status.u.DVBT.inversion);
                printf("Zapper:     signalStatus = 0x%x\n",     status.u.DVBT.signalStatus);

                f_nb_transponders ++;
                f_transponders = realloc(f_transponders, f_nb_transponders*sizeof(Transponder_t));

                f_transponders[f_nb_transponders-1].lnb.polarisation = polar;
                f_transponders[f_nb_transponders-1].lnb.band = band;
                f_transponders[f_nb_transponders-1].tuner.mode = mode;
                f_transponders[f_nb_transponders-1].tuner.u.DVBT.modulation = status.u.DVBT.modulation;
                f_transponders[f_nb_transponders-1].tuner.u.DVBT.frequency = status.u.DVBT.frequency;
                f_transponders[f_nb_transponders-1].tuner.u.DVBT.codeRateLP = status.u.DVBT.codeRateLP;
                f_transponders[f_nb_transponders-1].tuner.u.DVBT.codeRateHP = status.u.DVBT.codeRateHP;
                f_transponders[f_nb_transponders-1].tuner.u.DVBT.bandwidth = TUNER_BANDWIDTH_AUTO;
                f_transponders[f_nb_transponders-1].tuner.u.DVBT.hierarchy = TUNER_HIERARCHY_AUTO;
                f_transponders[f_nb_transponders-1].tuner.u.DVBT.guardInterval = TUNER_GUARD_INTERVAL_AUTO;
                f_transponders[f_nb_transponders-1].tuner.u.DVBT.transmissionMode = TUNER_TRANSMISSION_MODE_AUTO;
                f_transponders[f_nb_transponders-1].tuner.u.DVBT.inversion = status.u.DVBT.inversion;
                locked = true;
            }
            break;

        default:
            printf("Zapper: *W* this app doesn't support tuner mode 0x%x\n", mode);
            break;
        }

        if (!locked)
        {
            printf("Zapper: FAILED to get sync lock\n");

            /* next scanning step */
            frequency += freqOffset;
        }
        else
        {
            /* get out from the current carrier bandwith
            ** this is not the right formula but it generally works with STBS */
            frequency += 3*freqOffset;
        }
    }
}

/*---------------------------------------------------------------------------*/

void selectFrequency (int transponderNum)
{
    TunerStatus status;
    struct pollfd evfd;
    uint32_t frequency;
    bool locked = false;
    int events;
    int rv;

    if (f_tuner.fd < 0)
        return;

    f_current_transponder = transponderNum;

    if (f_transponders[transponderNum].lnb.polarisation != LNB_POLARISATION_NONE
    ||  f_transponders[transponderNum].lnb.band != LNB_BAND_NONE)
    {
        printf("Zapper: set lnb config...\n");
        deviceIoctlPtr(&f_lnb, LNB_CONFIGURE, &f_transponders[transponderNum].lnb);
    }

    switch (f_transponders[transponderNum].tuner.mode)
    {
    case TUNER_MODE_SAT_DVB_S:      frequency = f_transponders[transponderNum].tuner.u.DVBS.frequency; break;
    case TUNER_MODE_SAT_DVB_S2:     frequency = f_transponders[transponderNum].tuner.u.DVBS2.frequency; break;
    case TUNER_MODE_CAB_ANNEX_A:
    case TUNER_MODE_CAB_ANNEX_B:
    case TUNER_MODE_CAB_ANNEX_C:
    case TUNER_MODE_CAB_ANNEX_D:    frequency = f_transponders[transponderNum].tuner.u.cable.frequency; break;
    case TUNER_MODE_TER_DVB_T:      frequency = f_transponders[transponderNum].tuner.u.DVBT.frequency; break;
    default:                        frequency = 0; break; /* this app doesn't support this tuner mode */
    }

    /* need to suscribe events on tuner */
    deviceIoctlInt(&f_tuner, TUNER_SUBSCRIBE_EVENTS, TUNER_EVENT_CARRIER_LOCKED);

    /* tune on the frequency */
    printf("Zapper: tune to frequency %d...\n", frequency);
    deviceIoctlPtr(&f_tuner, TUNER_TUNE, &f_transponders[transponderNum].tuner);

    /* need to poll the tuner and wait */
    evfd.fd = f_tuner.fd;
    evfd.events = POLLPRI;
    evfd.revents = 0;

    /* wait for the next event to happen */
    if ((rv = poll(&evfd, 1, 500)) <= 0)
    {
        if (rv < 0) /* error*/
        {
            printf("Zapper: *E* tuner poll() failed, errno=%s\n", errnoStr());
        }
        else /* timeout*/
        {
            printf("Zapper: *E* tuner poll() timeout\n");
        }
    }

    /* event raised on tuner: get it */
    events = 0;
    deviceIoctlPtr(&f_tuner, TUNER_GET_EVENTS, &events);

    /* check if the event is the expected one */
    if ((events & TUNER_EVENT_CARRIER_LOCKED) == 0)
    {
        printf("Zapper: *E* event TUNER_EVENT_CARRIER_LOCKED not received\n");
        return;
    }

    /* tuner carrier lock event raised, get status to confirm */
    memset(&status, 0, sizeof(status));
    deviceIoctlPtr(&f_tuner, TUNER_GET_STATUS, &status);

    /* this indentation is intentional */
    {
        switch (f_transponders[transponderNum].tuner.mode)
        {
        case TUNER_MODE_SAT_DVB_S:

            if (status.u.DVBS.signalStatus & TUNER_SCAN_LOCKED)
            {
                printf("Zapper: GOT sync lock in TUNER_MODE_SAT_DVB_S. Parameters are:\n");
                printf("Zapper:     frequency = %d\n",          status.u.DVBS.frequency);
                printf("Zapper:     symbolRate = %d\n",         status.u.DVBS.symbolRate);
                printf("Zapper:     fec = 0x%x\n",              status.u.DVBS.fec);
                printf("Zapper:     berWindow = %d\n",          status.u.DVBS.berWindow);
                printf("Zapper:     berCount = %d\n",           status.u.DVBS.berCount);
                printf("Zapper:     signalStrength = %d\n",     status.u.DVBS.signalStrength);
                printf("Zapper:     inversion = %d\n",          status.u.DVBS.inversion);
                printf("Zapper:     signalStatus = 0x%x\n",     status.u.DVBS.signalStatus);
                locked = true;
            }
            break;

        case TUNER_MODE_SAT_DVB_S2:

            if (status.u.DVBS2.signalStatus & TUNER_SCAN_LOCKED)
            {
                printf("Zapper: GOT sync lock in TUNER_MODE_SAT_DVB_S2. Parameters are:\n");
                printf("Zapper:     frequency = %d\n",          status.u.DVBS2.frequency);
                printf("Zapper:     modulation.psk = 0x%x\n",   status.u.DVBS2.modulation.psk);
                printf("Zapper:     symbolRate = %d\n",         status.u.DVBS2.symbolRate);
                printf("Zapper:     fec = 0x%x\n",              status.u.DVBS2.fec);
                printf("Zapper:     berWindow = %d\n",          status.u.DVBS2.berWindow);
                printf("Zapper:     berCount = %d\n",           status.u.DVBS2.berCount);
                printf("Zapper:     signalStrength = %d\n",     status.u.DVBS2.signalStrength);
                printf("Zapper:     inversion = %d\n",          status.u.DVBS2.inversion);
                printf("Zapper:     signalStatus = 0x%x\n",     status.u.DVBS2.signalStatus);
                printf("Zapper:     rollOff = 0x%x\n",          status.u.DVBS2.rollOff);
                locked = true;
            }
            break;

        case TUNER_MODE_CAB_ANNEX_A:
        case TUNER_MODE_CAB_ANNEX_B:
        case TUNER_MODE_CAB_ANNEX_C:
        case TUNER_MODE_CAB_ANNEX_D:

            if (status.u.cable.signalStatus & TUNER_SIGNAL_SYNC)
            {
                printf("Zapper: GOT sync lock in TUNER_MODE_CAB_ANNEX_X. Parameters are:\n");
                printf("Zapper:     frequency = %d\n",          status.u.cable.frequency);
                printf("Zapper:     modulation.qam = 0x%x\n",   status.u.DVBS2.modulation.qam);
                printf("Zapper:     symbolRate = %d\n",         status.u.cable.symbolRate);
                printf("Zapper:     berWindow = %d\n",          status.u.cable.berWindow);
                printf("Zapper:     berCount = %d\n",           status.u.cable.berCount);
                printf("Zapper:     signalStrength = %d\n",     status.u.cable.signalStrength);
                printf("Zapper:     inversion = %d\n",          status.u.cable.inversion);
                locked = true;
            }
            break;

        case TUNER_MODE_TER_DVB_T:

            if (status.u.DVBT.signalStatus & TUNER_SIGNAL_SYNC)
            {
                printf("Zapper: GOT sync lock in TUNER_MODE_TER_DVB_T. Parameters are:\n");
                printf("Zapper:     frequency = %d\n",          status.u.DVBT.frequency);
                printf("Zapper:     modulation.qam = 0x%x\n",   status.u.DVBT.modulation.qam);
                printf("Zapper:     modulation.psk = 0x%x\n",   status.u.DVBT.modulation.psk);
                printf("Zapper:     code rate hp = 0x%x\n",     status.u.DVBT.codeRateHP);
                printf("Zapper:     code rate lp = 0x%x\n",     status.u.DVBT.codeRateLP);
                printf("Zapper:     berWindow = %d\n",          status.u.DVBT.berWindow);
                printf("Zapper:     berCount = %d\n",           status.u.DVBT.berCount);
                printf("Zapper:     signalStrength = %d\n",     status.u.DVBT.signalStrength);
                printf("Zapper:     inversion = %d\n",          status.u.DVBT.inversion);
                printf("Zapper:     signalStatus = 0x%x\n",     status.u.DVBT.signalStatus);
                locked = true;
            }
            break;

        default:
            printf("Zapper: *W* this app doesn't support tuner mode 0x%x\n", f_transponders[transponderNum].tuner.mode);
            break;
        }
    }

    if (!locked)
    {
        printf("Zapper: FAILED to get sync lock\n");
    }
}

/*---------------------------------------------------------------------------*/

void selectTunerInput (void)
{
    printf("Zapper: attach %s to %s...\n", f_dmx_tschannel.deviceName.name, f_tuner.deviceName.name);
    deviceIoctlPtr(&f_dmx_tschannel, DEMUX_ATTACH_SOURCE, &f_tuner.deviceName);
}

/*---------------------------------------------------------------------------*/

void selectMemoryInput (void)
{
    printf("Zapper: attach %s to %s...\n", f_dmx_tschannel.deviceName.name, f_dmx_chunkinput.deviceName.name);
    deviceIoctlPtr(&f_dmx_tschannel, DEMUX_ATTACH_SOURCE, &f_dmx_chunkinput.deviceName);
}

/*---------------------------------------------------------------------------*/

void tuneToService (int serviceNum)
{
    unsigned int videoPid, audioPid, pcrPid, videoType, audioType;

    BREAK_MSG;
    printf("Zapper: Tune to service #%d\n", serviceNum);
    
    if (DVB_getServicePIDs(serviceNum, &videoPid, &videoType, &audioPid,
			   &audioType, &pcrPid) == 0)
    {
	ZWtuneToService(serviceNum, videoPid, videoType, audioPid, audioType,
			pcrPid);
    }
    
#ifdef PIP
    if (DVB_getServicePIDs(f_pip_service_idx, &videoPid, &videoType,
			   &audioPid, &audioType, &pcrPid) == 0)
    {
	ZWtuneToPipService(serviceNum, videoPid, videoType, audioPid, audioType,
			   pcrPid);
    }
#endif
}

/*---------------------------------------------------------------------------*/
void ZWtuneToService(int serviceNum, unsigned int videoPid,
		     unsigned int  videoType, unsigned int audioPid,
		     unsigned int  audioType, unsigned int pcrPid)
{
    printf("Zapper: select service %d: %s (VPID=%d, APID=%d, "
	   "PPID=%d)...\n", serviceNum,
	   DVB_getServiceName(serviceNum),
	   videoPid, audioPid, pcrPid);
    
    if (((videoPid != 0) || (audioPid != 0)) && (pcrPid != 0x1fff))
    {
	/* stop playing the current service */
	stopAudioStreamer(&f_audio_streamer);
	stopVideoStreamer(&f_video_streamer);
	stopSynchroStreamer(&f_synchro_streamer);
	
	/* start synchro for the new service */
	f_synchro_streamer.pcrPid = pcrPid;
	startSynchroStreamer(&f_synchro_streamer);
	
	/* start video for the new service */
	f_video_streamer.videoPid = videoPid;
	f_video_streamer.videoType = videoType;
	startVideoStreamer(&f_video_streamer);
	
	/* start audio for the new service */
	f_audio_streamer.audioPid = audioPid;
	f_audio_streamer.audioType = audioType;
	startAudioStreamer(&f_audio_streamer);
    }    
    else
    {
        printf("Zapper: *E* failed to find DVB service pids\n");
    }
}


/*---------------------------------------------------------------------------*/
void ZWtuneToPipService(int serviceNum, unsigned int videoPid,
			unsigned int  videoType, unsigned int audioPid,
			unsigned int  audioType, unsigned int pcrPid)
{
    printf("Zapper: select PIP service %d: %s (VPID=%d, APID=%d, PPID=%d)...\n", f_pip_service_idx, DVB_getServiceName(f_pip_service_idx), videoPid, audioPid, pcrPid);
    
    if (videoPid != 0)
    {
	/* stop video for the current PIP service */
	stopVideoStreamer(&f_video_streamer_pip);
	
	/* start video for the new PIP service */
	f_video_streamer_pip.videoPid = videoPid;
	f_video_streamer_pip.videoType = videoType;
	startVideoStreamer(&f_video_streamer_pip);
    }
    else
    {
        printf("Zapper: *E* failed to find DVB service pids for PIP\n");
    }
}


/*---------------------------------------------------------------------------*/

void stickToService (int serviceNum, int duration)
{
    unsigned int videoPid, audioPid, pcrPid, videoType, audioType;

    if (DVB_getServicePIDs(serviceNum, &videoPid, &videoType, &audioPid, &audioType, &pcrPid) == 0)
    {
        printf("Zapper: select service %d: %s (VPID=%d,APID=%d,PPID=%d)...\n", serviceNum, DVB_getServiceName(serviceNum), videoPid, audioPid, pcrPid);

        if ((videoPid != 0) || (audioPid != 0))
        {
            f_record_streamer.videoPid = videoPid;
            f_record_streamer.videoType = videoType;
            f_record_streamer.audioPid = audioPid;
            f_record_streamer.audioType = audioType;

            recordService(&f_record_streamer, duration);
        }
    }
    else
    {
        printf("Zapper: *E* failed to find DVB service pids\n");
    }
}

/*---------------------------------------------------------------------------*/

void recordService (RecordStreamer_t *pStreamer, int duration)
{
    RecordHeader_t header;
    unsigned int recordLen;
    unsigned char *dmxOutputMemory = NULL;
    DemuxBufferChunk chunk;
    int remainingTime;
    struct timespec startTime, currTime;
    int dataLen;
    int bufferSize = 64*1024;
    char *buffer = NULL;
    int rv;

    if ((pStreamer->videoPid == 0) && (pStreamer->audioPid == 0))
        return;
    if ((pStreamer->remux->fd < 0) || (pStreamer->output->fd < 0))
        return;

    /* open the hard disk device */
    if (deviceOpen(&f_ata_hdd, "ata0/hdd0", O_WRONLY) < 0)
    {
        return;
    }

    /* let some room for the record header to write later */
    if (deviceLseek(&f_ata_hdd, RECORD_HEADER_SIZE, SEEK_SET) < 0)
    {
        deviceClose(&f_ata_hdd);
        return;
    }

    /* map the demux/output device buffer, or use a local one */
    if (f_dmx_output_use_mmap)
    {
        dmxOutputMemory = deviceMmap(f_dmx_output_buffer_size, PROT_READ|PROT_WRITE, MAP_SHARED, pStreamer->output, 0);
        if (dmxOutputMemory == NULL)
        {
            deviceClose(&f_ata_hdd);
            return;
        }
    }
    else
    {
        buffer = malloc(bufferSize);
    }

    /* program the demux/remux so it filters video and audio pids */
    printf("Zapper: record service (VPID=%d,APID=%d)...\n", pStreamer->videoPid, pStreamer->audioPid);

    if (pStreamer->videoPid != 0)
    {
        deviceIoctlPtr(pStreamer->remux, DEMUX_REMUX_ADD_TPID, &pStreamer->videoPid);
    }

    if (pStreamer->audioPid != 0)
    {
        deviceIoctlPtr(pStreamer->remux, DEMUX_REMUX_ADD_TPID, &pStreamer->audioPid);
    }

    /* start the demux/remux */
    deviceIoctl(pStreamer->remux, DEMUX_START);

    /* start recording the service */
    clock_gettime(CLOCK_REALTIME, &startTime);
    remainingTime = duration;
    recordLen = 0;
    for (;;)
    {
        struct pollfd fd[1];

        if (remainingTime > 0)
        {
            clock_gettime(CLOCK_REALTIME, &currTime);
            remainingTime = duration - (currTime.tv_sec - startTime.tv_sec);

            if (remainingTime > 0)
            {
                /* poll demux/output for available data */
                fd[0].fd = pStreamer->output->fd;
                fd[0].events = POLLIN | POLLPRI;
                fd[0].revents = 0;

                rv = poll(fd, 1, remainingTime * 1000);
                if (rv < 0)
                {
                    printf("Zapper: *E* demux/output poll() failed, errno=%s\n", errnoStr());
                    break;
                }
            }
            else
            {
                /* timeout: stop demux/remux, stop polling demux/output, but
                ** continue reading chunks until demux/output buffer is empty */
                deviceIoctl(pStreamer->remux, DEMUX_STOP);
            }
        }

        /* get next chunk to record from the demux/output device */
        if (deviceIoctlPtr(pStreamer->output, DEMUX_OUTPUT_NEXT_CHUNK, &chunk) < 0)
        {
            break;
        }

        dataLen = chunk.length + chunk.lengthAux;
        if (recordLen + dataLen < recordLen)
        {
            break; /* unsigned int overflow*/
        }
        if (dataLen <= 0)
        {
            break; /* no more data in the device buffer (we have stopped the remux)*/
        }

        /* record the data got from demux/output */
        if (f_dmx_output_use_mmap)
        {
            /* write data from the demux/output mapped buffer */
            if (deviceWrite(&f_ata_hdd, dmxOutputMemory + chunk.offset, chunk.length) < (int)chunk.length)
            {
                break;
            }

            if (chunk.lengthAux != 0)
            {
                if (deviceWrite(&f_ata_hdd, dmxOutputMemory, chunk.lengthAux) < (int)chunk.lengthAux)
                {
                    break;
                }
            }

            /* we are done withe the chunk, release it */
            if (deviceIoctlPtr(pStreamer->output, DEMUX_OUTPUT_RELEASE_CHUNK, &dataLen) < 0)
            {
                break;
            }
        }
        else /* the device does not support memory mapping*/
        {
            if (dataLen > bufferSize)
            {
                dataLen = bufferSize;
            }

            /* read data from the demux/output device into our local buffer */
            dataLen = deviceRead(pStreamer->output, buffer, dataLen);
            if (dataLen > 0)
            {
                /* write data from our local buffer */
                if (deviceWrite(&f_ata_hdd, buffer, dataLen) < dataLen)
                {
                    break;
                }
            }
        }

        recordLen += dataLen;
    }

    /* unmap demux/output buffer or free our local buffer */
    if (f_dmx_output_use_mmap)
    {
        munmap(dmxOutputMemory, f_dmx_output_buffer_size);
    }
    else
    {
        free(buffer);
    }

    /* move to beginning of volume and write record header */
    deviceLseek(&f_ata_hdd, 0, SEEK_SET);

    header.signature = RECORD_HEADER_SIGNATURE;
    header.videoPid = pStreamer->videoPid;
    header.videoType = pStreamer->videoType;
    header.audioPid = pStreamer->audioPid;
    header.audioType = pStreamer->audioType;
    header.recordLen = recordLen;
    header.checksum = header.signature + header.videoPid + header.videoType + header.audioPid + header.audioType + header.recordLen;

    deviceWrite(&f_ata_hdd, &header, RECORD_HEADER_SIZE);

    /* close hard disk device */
    deviceClose(&f_ata_hdd);

    printf("Zapper: record finished: VPID=%d, APID=%d, recordLength=%d bytes\n",
        pStreamer->videoPid, pStreamer->audioPid, recordLen);
}

/*---------------------------------------------------------------------------*/

void playbackRecord (void)
{
    RecordHeader_t header;

    unsigned int videoPid, audioPid;
    unsigned int videoType, audioType;
    unsigned int recordLen, playLen = 0;

    unsigned char *dmxChunkinputMemory = NULL;
    DemuxChunkReady chunkReady;
    char *data;

    size_t video_buffer_level;
    int audioIsPlaying;
    int videoIsPlaying;
    int dataLen;

    uint32_t lastProcessedChunkId = 0; /* first chunk id is set to 0*/
    uint32_t nbChunksToFill = 4;         /* there initially 4 availables blocks */
    size_t dataSize = f_dmx_chunkinput_buffer_size / 4; /* need to be multiple of packet size */
                                                      /* split chunkinput buffer in 4 parts */
    int bNeedToStop = 0;
    int rv;

    if (f_dmx_chunkinput.fd < 0)
        return;

    /* check device caps */
    if (nbChunksToFill > f_dmx_chunkinput_entries_max)
    {
        printf("Zapper: internal error: chunk number is greater than device caps\n");
        return;
    }

    /* ensure that chunk size is multiple of MPEG packet size */
    if ((dataSize % 188) != 0)
    {
        printf("Zapper: internal error: chunk size is incorrect\n");
        return;
    }

    /* open the hard disk device */
    if (deviceOpen(&f_ata_hdd, "ata0/hdd0", O_RDWR) < 0)
    {
        return;
    }

    data = malloc(dataSize);

    chunkReady.ptr = 0;
    chunkReady.chunkID = 0;
    chunkReady.length = 0;

    /* read the record header (see recordService function) and check it */
    dataLen = deviceRead(&f_ata_hdd, &header, RECORD_HEADER_SIZE);
    if (dataLen < RECORD_HEADER_SIZE)
    {
        printf("Zapper: *E* playback failed, the record is too short\n");
        deviceClose(&f_ata_hdd);
        return;
    }
    if (header.signature != RECORD_HEADER_SIGNATURE
    ||  header.videoPid == 0
    ||  header.audioPid == 0
    ||  header.recordLen == 0
    ||  header.checksum != header.signature + header.videoPid + header.videoType + header.audioPid + header.audioType + header.recordLen)
    {
        printf("Zapper: *E* playback failed, the record is corrupted\n");
        deviceClose(&f_ata_hdd);
        free(data);
        return;
    }

    videoPid = header.videoPid;
    videoType = header.videoType;
    audioPid = header.audioPid;
    audioType = header.audioType;
    recordLen = header.recordLen;

    printf("Zapper: play back service (VPID=%d,APID=%d), recordLength=%d bytes...\n", videoPid, audioPid, recordLen);

    /* set video as synchro clock master */
    rv = setClockSyncSourceToVideoDecoder();
    if (rv < 0)
    {
        deviceClose(&f_ata_hdd);
        free(data);
        return;
    }

    /* map demux/chunkinput buffer to our memory space */
    dmxChunkinputMemory = deviceMmap(f_dmx_chunkinput_buffer_size, PROT_READ|PROT_WRITE, MAP_SHARED, &f_dmx_chunkinput, 0);
    if (dmxChunkinputMemory == NULL)
    {
        setClockSyncSourceToDemux();
        deviceClose(&f_ata_hdd);
        free(data);
        return;
    }
    chunkReady.ptr = dmxChunkinputMemory;

    /* subscribe to demux/chunkinput events */
    if (deviceIoctlInt(&f_dmx_chunkinput, DEMUX_SUBSCRIBE_EVENTS, DEMUX_EVENT_CHUNK_QUEUE_EMPTY | DEMUX_EVENT_CHUNK_COMPLETED) < 0)
    {
        munmap(dmxChunkinputMemory, f_dmx_chunkinput_buffer_size);
        setClockSyncSourceToDemux();
        deviceClose(&f_ata_hdd);
        free(data);
        return;
    }

    /* program video decoder */
    printf("Zapper: set low threshold of video decoder and suscribe for events to handle playback ...\n");
    video_buffer_level = 1;
    deviceIoctlPtr(&f_videodecoder, VIDEO_DECODER_SET_LOW_THRESHOLD, &video_buffer_level);

    printf("Zapper: suscribe to video decoder events to handle playback ...\n");
    deviceIoctlInt(&f_videodecoder, VIDEO_DECODER_SUBSCRIBE_EVENTS, VIDEO_DECODER_EVENT_PARAMETER_CHANGE | VIDEO_DECODER_EVENT_LOW_THRESHOLD_CROSSED);

    /* stop playing the current service */
    stopAudioStreamer(&f_audio_streamer);
    stopVideoStreamer(&f_video_streamer);
    stopSynchroStreamer(&f_synchro_streamer);

    /* select memory input (chunkinput device) for the demux */
    selectMemoryInput();

    /* start video for the recorded service */
    f_video_streamer.videoPid = videoPid;
    f_video_streamer.videoType = videoType;
    startVideoStreamer(&f_video_streamer);

    /* start audio for the recorded service */
    f_audio_streamer.audioPid = audioPid;
    f_audio_streamer.audioType = audioType;
    startAudioStreamer(&f_audio_streamer);

    audioIsPlaying = 1;
    videoIsPlaying = 1;

    for (;;)
    {
        struct pollfd fd[3];

        fd[0].fd = f_dmx_chunkinput.fd;
        fd[0].events = POLLPRI;
        fd[0].revents = 0;

        fd[1].fd = f_videodecoder.fd;
        fd[1].events = POLLPRI;
        fd[1].revents = 0;

        fd[2].fd = f_userinput.fd;
        fd[2].events = POLLIN;
        fd[2].revents = 0;

        while (nbChunksToFill) /* fill all availables memory blocks */
        {
            dataLen = dataSize;

            if (dataLen > (int)(recordLen - playLen))
            {
                dataLen = (int)(recordLen - playLen);
            }
            if (dataLen <= 0)
            {
                bNeedToStop = 1;
                nbChunksToFill = 0;
                break; /* no more data to insert, exit loop */
            }

            dataLen = deviceRead(&f_ata_hdd, data, dataLen);
            if (dataLen < 0)
            {
                break;
            }

            chunkReady.length = dataLen;

            chunkReady.ptr = dmxChunkinputMemory + (chunkReady.chunkID % 4) * dataSize;

            memcpy(chunkReady.ptr, data, chunkReady.length);

            deviceIoctlPtr(&f_dmx_chunkinput, DEMUX_CHUNKINPUT_CHUNK_READY, &chunkReady);

            chunkReady.chunkID ++;

            playLen += dataLen;
            nbChunksToFill --;
        }

        rv = poll(fd, 3, -1);
        if (rv < 0)
        {
            printf("Zapper: *E* (demux/chunkinput,videodecoder,userintputremote) poll() failed, errno=%s\n", errnoStr());
            break;
        }

        if (fd[0].revents & POLLPRI)
        {
            int events = 0;

            deviceIoctlPtr(&f_dmx_chunkinput, DEMUX_GET_EVENTS, &events);

            if (events & DEMUX_EVENT_CHUNK_COMPLETED)
            {
                if (deviceIoctlPtr(&f_dmx_chunkinput, DEMUX_CHUNKINPUT_GET_STATUS, &lastProcessedChunkId) >= 0)
                {
                    if (bNeedToStop)
                    {
                        if (lastProcessedChunkId == (chunkReady.chunkID - 1))
                        {
                            printf("Zapper: DEMUX_EVENT_CHUNK_COMPLETED for last chunk %u\n", lastProcessedChunkId);
                            break; /* quit loop, all chunk are processed */
                        }
                        else
                            printf("Zapper: DEMUX_EVENT_CHUNK_COMPLETED for chunk %u\n", lastProcessedChunkId);
                    }
                    else
                    {
                        /* calculate the number of chunk to fill */
                        nbChunksToFill = 5 - (chunkReady.chunkID  - lastProcessedChunkId);

                        printf("Zapper: DEMUX_EVENT_CHUNK_COMPLETED for chunk %u, number of chunk to fill = %u, chunk_id = %u...\n",
                            lastProcessedChunkId, nbChunksToFill,chunkReady.chunkID);
                    }
                }
            }

            if (events & DEMUX_EVENT_CHUNK_QUEUE_EMPTY)
            {
                printf("Zapper: DEMUX_EVENT_CHUNK_QUEUE_EMPTY ...\n");
            }
        }

        /* check if video params have changed */
        if (fd[1].revents & POLLPRI)
        {
            int events = 0;

            deviceIoctlPtr(&f_videodecoder, VIDEO_DECODER_GET_EVENTS, &events);

            if (events & VIDEO_DECODER_EVENT_PARAMETER_CHANGE)
            {
                printf("Zapper: video params change detected ...\n");
                onVideoParametersChanged(); /* call corresponding function */
            }
        }

        /* check if something on userinput */
        if (fd[2].revents & POLLIN)
        {
            unsigned char buf[4];
            unsigned long key;

            /* data is available on userinput */
            deviceRead(&f_userinput, &buf, 4);
            key = *(unsigned long *)buf;

            if (key & 0x00010000)
            {
                key = key & 0xFFFF;
                switch(key)
                {
                case USER_INPUT_KEY_PAUSE:
                    if (audioIsPlaying)
                    {
                        /* stop the audio */
                        deviceIoctl(&f_audiodecoder, AUDIO_DECODER_STOP);
                        audioIsPlaying = 0;
                    }
                    if (videoIsPlaying)
                    {
                        /* stop the video */
                        deviceIoctl(&f_videodecoder, VIDEO_DECODER_STOP);
                        videoIsPlaying = 0;
                    }
                    break;

                case USER_INPUT_KEY_PLAY: /* leave the 'pause' mode, or the image/image mode, or the double speed mode */
                    /* set back the video speed to 'normal' */
                    deviceIoctlInt(&f_videodecoder, VIDEO_DECODER_SET_DISPLAY_SPEED, 1000);

                    if (!videoIsPlaying)
                    {
                        /* restart the video */
                        deviceIoctl(&f_videodecoder, VIDEO_DECODER_START);
                        videoIsPlaying = 1;
                    }
                    if (!audioIsPlaying)
                    {
                        /* restart the audio */
                        deviceIoctl(&f_audiodecoder, AUDIO_DECODER_START);
                        audioIsPlaying = 1;
                    }
                    break;

                case USER_INPUT_KEY_STOP: /* stop playing */
                    goto exit;

                case USER_INPUT_KEY_FAST_FORWARD:
                    if (audioIsPlaying)
                    {
                        /* stop the audio */
                        deviceIoctl(&f_audiodecoder, AUDIO_DECODER_STOP);
                        audioIsPlaying = 0;
                    }

                    /* set double speed for video */
                    deviceIoctlInt(&f_videodecoder, VIDEO_DECODER_SET_DISPLAY_SPEED, 2000);
                    break;

                case USER_INPUT_KEY_STEP_FORWARD:
                    if (audioIsPlaying)
                    {
                        /* stop the audio */
                        deviceIoctl(&f_audiodecoder, AUDIO_DECODER_STOP);
                        audioIsPlaying = 0;
                    }
                    if (videoIsPlaying)
                    {
                        /* stop the video */
                        deviceIoctl(&f_videodecoder, VIDEO_DECODER_STOP);
                        videoIsPlaying = 0;
                    }

                    /* advance one image, with no audio */
                    deviceIoctlInt(&f_videodecoder, VIDEO_DECODER_STEP, VIDEO_DECODER_NEXT_FRAME);
                    break;
                }
            }
        }
    }

exit:
    /* restart the audio if required */
    if (!audioIsPlaying)
    {
        deviceIoctl(&f_audiodecoder, AUDIO_DECODER_START);
        audioIsPlaying = 1;
    }

    /* restart the video if required */
    if (!videoIsPlaying)
    {
        deviceIoctl(&f_videodecoder, VIDEO_DECODER_START);
        videoIsPlaying = 1;
    }

    /* wait end of video display */
    {
        struct pollfd fd[1];
        VideoDecoderRateBufferState rateBufferState;

        fd[0].fd = f_videodecoder.fd;
        fd[0].events = POLLPRI;
        fd[0].revents = 0;

        printf("Zapper: wait for end of video display  ...\n");
        if (deviceIoctlPtr(&f_videodecoder, VIDEO_DECODER_GET_RATE_BUFFER_STATE, &rateBufferState) >= 0)
        {
            /* if there is any video data in video decoder wait end of video */
            if (rateBufferState.size > 0 && rateBufferState.currentLevel > 1)
            {
                rv = poll(fd, 1, -1);
                if (rv < 0)
                {
                    printf("Zapper: *E* poll() failed, errno=%s\n", errnoStr());
                }
                else
                {
                    if (fd[1].revents & POLLPRI)
                    {
                        int events = 0;
                        deviceIoctlPtr(&f_videodecoder, VIDEO_DECODER_GET_EVENTS, &events);
                    }
                }
            }
        }
    }

    /* put back video to normal speed */
    deviceIoctlInt(&f_videodecoder, VIDEO_DECODER_SET_DISPLAY_SPEED, 1000);

    /* restore video decoder event subscription for live play */
    printf("Zapper: suscribe to video decoder events for live handling...\n");
    deviceIoctlInt(&f_videodecoder, VIDEO_DECODER_SUBSCRIBE_EVENTS, VIDEO_DECODER_EVENT_PARAMETER_CHANGE);

    /* flush all chunk input list entrie */
    deviceIoctl(&f_dmx_chunkinput, DEMUX_CHUNKINPUT_FLUSH_QUEUE);

    munmap(dmxChunkinputMemory, f_dmx_chunkinput_buffer_size);

    free(data);
    deviceClose(&f_ata_hdd);

    setClockSyncSourceToDemux();

    stopVideoStreamer(&f_video_streamer);
    stopAudioStreamer(&f_audio_streamer);

    printf("Zapper: play finished: VPID=%d, APID=%d, length=%d bytes\n", videoPid, audioPid, playLen);
    printf("Zapper: return back to live...\n");

    selectTunerInput();
    tuneToService(f_current_service);
}

/*---------------------------------------------------------------------------*/

void onVideoParametersChanged (void)
{
    /* function called in userInputMainLoop and playbackRecord*/
    /* when video paramaters have changed*/
    VideoParameters videoParam;

    /* need to retreive new video parameters*/
    if (deviceIoctlPtr(&f_videodecoder, VIDEO_DECODER_GET_PARAMETERS, &videoParam) >= 0)
    {
        char sFrameRate[16];
        char sAspectRatio[16];
        char sScanType[16];

        switch(videoParam.frameRate)
        {
        case VIDEO_DECODER_FRAME_RATE_23_976:   strcpy(sFrameRate, "23.976"); break;
        case VIDEO_DECODER_FRAME_RATE_24:       strcpy(sFrameRate, "24"); break;
        case VIDEO_DECODER_FRAME_RATE_25:       strcpy(sFrameRate, "25"); break;
        case VIDEO_DECODER_FRAME_RATE_29_97:    strcpy(sFrameRate, "29.97"); break;
        case VIDEO_DECODER_FRAME_RATE_30:       strcpy(sFrameRate, "30"); break;
        case VIDEO_DECODER_FRAME_RATE_50:       strcpy(sFrameRate, "50"); break;
        case VIDEO_DECODER_FRAME_RATE_59_94:    strcpy(sFrameRate, "59.94"); break;
        case VIDEO_DECODER_FRAME_RATE_60:       strcpy(sFrameRate, "60"); break;
        default:                                strcpy(sFrameRate, "Unknown"); break;
        }
        switch(videoParam.aspectRatio)
        {
        case VIDEO_DECODER_ASPECT_RATIO_1_1:    strcpy(sAspectRatio, "1:1"); break;
        case VIDEO_DECODER_ASPECT_RATIO_4_3:    strcpy(sAspectRatio, "4:3"); break;
        case VIDEO_DECODER_ASPECT_RATIO_16_9:   strcpy(sAspectRatio, "16:9"); break;
        case VIDEO_DECODER_ASPECT_RATIO_21_9:   strcpy(sAspectRatio, "21:9"); break;
        default:                                strcpy(sAspectRatio, "Unknown"); break;
        }
        switch(videoParam.scanType)
        {
        case VIDEO_DECODER_SCAN_TYPE_PROGRESSIVE:   strcpy(sScanType, "progressive"); break;
        case VIDEO_DECODER_SCAN_TYPE_INTERLACED:    strcpy(sScanType, "interlaced"); break;
        default:                                    strcpy(sScanType, "Unknown"); break;
        }

        printf("Zapper: video params detected: w=%d, h=%d, frame rate=%s, aspect ratio=%s, scan type=%s\n",
                videoParam.videoResolution.width, videoParam.videoResolution.height,
                sFrameRate, sAspectRatio, sScanType);
    }
}

/*---------------------------------------------------------------------------*/

int setClockSyncSourceToDemux (void)
{
    printf("Zapper: set clockssync source back to %s...\n", f_dmx_clock.deviceName.name);
    return deviceIoctlPtr(&f_clocksync, CLOCK_SYNC_SET_SOURCE, &f_dmx_clock.deviceName);
}

/*---------------------------------------------------------------------------*/

int setClockSyncSourceToVideoDecoder (void)
{
    DeviceName  deviceName;
    char devicePath[NDS_MAX_DEV_LENGTH];

    printf("Zapper: set clocksync source to videodecoder...\n", f_videodecoder.id);
    deviceName.name = devicePath;
    deviceName.length = sprintf(devicePath, "/dev/nds/videodecoder%d", f_videodecoder.id)+1;
    return deviceIoctlPtr(&f_clocksync, CLOCK_SYNC_SET_SOURCE, &deviceName);
}

/*---------------------------------------------------------------------------*/

void fillSurfaceRect (int method, Device_t *pSurface, unsigned int x, unsigned int y, unsigned int w, unsigned int h, int color, int colorFormat)
{
    int bytesPerPixel;
    unsigned char *segmentByteBuffer = NULL;
    size_t segmentByteLength;
    SurfaceScanlineInformation scanlineInfo;
    int rv;

    if (pSurface->fd < 0)
    {
        return;
    }

    /*//////////////////////////////*/
    /* Set bytesPerPixel*/
    switch (colorFormat)
    {
    case PIXEL_FORMAT_ARGB32_PACKED:    bytesPerPixel = 4;  break;
    case PIXEL_FORMAT_ARGB4444_PACKED:  bytesPerPixel = 2;  break;
    case PIXEL_FORMAT_CLUT8:            bytesPerPixel = 1;  break;
    default:
        printf("Zapper: *E* fillSurfaceRect: unsupported format\n");
        return;
    }

    /*//////////////////////////////*/
    /* Create a segment buffer*/
    {
        segmentByteLength = w*bytesPerPixel;
        segmentByteBuffer = malloc(segmentByteLength);
        if (segmentByteBuffer == NULL)
        {
            printf("Zapper: *E* unable to alloc memory for a pixel segment\n");
            goto end;
        }
        else
        {
            unsigned int wVar;

            /* create the segment buffer*/
            switch (bytesPerPixel)
            {
            case 4:
                {
                    unsigned int *SegmentPixBuff = (unsigned int *)segmentByteBuffer;
                    unsigned int PixColor = color;

                    for (wVar = 0; wVar < w; wVar++)
                    {
                        *(SegmentPixBuff+wVar) = PixColor;
                    }
                }
                break;

            case 2:
                {
                    unsigned short *SegmentPixBuff = (unsigned short *)segmentByteBuffer;
                    unsigned short PixColor = (unsigned short)color;

                    for (wVar=0; wVar<w; wVar++)
                    {
                        *(SegmentPixBuff+wVar) = PixColor;
                    }
                }
                break;

            case 1:
                memset(segmentByteBuffer, color, w);
                break;

            default:
                printf("Zapper: *E* fillSurfaceRect: can't be there !\n");
                goto end;
            }
        }
    }/* end create segment*/

    /*//////////////////////////////*/
    /* draw rectangle*/
    switch(method)
    {
    case FILL_SCANLINE:
        {
            /* fill rect*/
            for (scanlineInfo.rowIndex=y; scanlineInfo.rowIndex<y+h; scanlineInfo.rowIndex++) /* line number*/
            {
                if (deviceIoctlPtr(pSurface, SURFACE_GET_SCANLINE_INFO, &scanlineInfo) < 0)
                {
                    continue;
                }
                if (deviceLseek(pSurface, scanlineInfo.offsets[0]+x*bytesPerPixel, SEEK_SET) < 0)
                {
                    continue;
                }
                if (deviceWrite(pSurface, segmentByteBuffer, segmentByteLength) < (int)segmentByteLength)
                {
                    continue;
                }
            }
        }
        break; /* end of FILL_SCANLINE method*/

    case FILL_MMAP:
        {
            void *pixmapAdr;
            int size;

            size = deviceLseek(pSurface, 0, SEEK_END);
            pixmapAdr = deviceMmap(size, PROT_READ|PROT_WRITE, MAP_SHARED, pSurface, 0);
            if (pixmapAdr == NULL)
            {
                break;
            }

            scanlineInfo.rowIndex = 0;
            if (deviceIoctlPtr(pSurface, SURFACE_GET_SCANLINE_INFO, &scanlineInfo) >= 0)
            {
                unsigned int yVar;

                for (yVar=y; yVar<y+h; yVar++)
                {
                    memcpy((char*)pixmapAdr + yVar*scanlineInfo.pitch[0] + x*bytesPerPixel, segmentByteBuffer, segmentByteLength);
                }
            }

            rv = msync(pixmapAdr, size, MS_SYNC);
            if (rv == -1)
            {
                printf("Zapper: *E* surface msync() failed, errno=%s\n", errnoStr());
            }

            rv = munmap(pixmapAdr, size);
            if (rv == -1)
            {
                printf("Zapper: *E* surface munmap() failed, errno=%s\n", errnoStr());
            }
        }
        break; /* end of FILL_MMAP method*/

    case FILL_BLITTER:
        {
            printf("Zapper: *E* fillSurfaceRect: FILL_BLITTER method not yet supported\n");
        }
        break; /* end of FILL_BLITTER method*/

    default:
        printf("Zapper: *E* fillSurfaceRect: Unsupported method\n");
        break;
    }

end:
    if (segmentByteBuffer) free(segmentByteBuffer);
}

/*---------------------------------------------------------------------------*/

void animOutputWindow (Device_t *pViewport, ViewportWindows *pViewportWin, int animTime/*ms*/, int x1, int y1, int w1, int h1, int x2, int y2, int w2, int h2)
{
    int sleepTime = 60;

    int i, nbTimes = animTime/sleepTime;

    printf("Zapper: animOutputWindow: animTime=%ims, (x,y,w,h)=(%i%%,%i%%,%i%%,%i%%)->(%i%%,%i%%,%i%%,%i%%)\n",
        animTime,x1,y1,w1,h1,x2,y2,w2,h2);

    for (i=1; i<=nbTimes; i++)
    {
        int x = (x1*32767+ (x2-x1)*i*32767/nbTimes)/100;
        int y = (y1*32767+ (y2-y1)*i*32767/nbTimes)/100;
        int w = (w1*32767+ (w2-w1)*i*32767/nbTimes)/100;
        int h = (h1*32767+ (h2-h1)*i*32767/nbTimes)/100;

        pViewportWin->output.type = SURFACE_WINDOW_COORDINATE_TYPE_SCALAR;
        pViewportWin->output.position.x        = x;
        pViewportWin->output.position.y        = y;
        pViewportWin->output.dimension.width   = w;
        pViewportWin->output.dimension.height  = h;

        deviceViewportSetWindows(pViewport, pViewportWin);

        usleep(sleepTime*1000);
    }
}

/*---------------------------------------------------------------------------*/

void userInputMainLoop (void)
{
#ifdef _WINDOWS
#define FD_NB   3
#else
#define FD_NB   2
#endif
    struct pollfd fd[FD_NB];
    uint8_t buf[4];
    uint32_t key;
    uint32_t mode;

    /* open power device */
    deviceOpen(&f_power, "power", O_RDONLY);

    /* open remote control device */
    deviceOpen(&f_userinput, "userinputremote0", O_RDONLY);

    printf("Zapper: configure userinputremote...\n");
    mode = USER_INPUT_MODE_COOKED;
    deviceIoctlPtr(&f_userinput, USER_INPUT_CONFIGURE, &mode);

    /* check if data is available on userinput */
    fd[0].fd = f_userinput.fd;
    fd[0].events = POLLIN;
    fd[0].revents = 0;

    /* check if video params have changed */
    fd[1].fd = f_videodecoder.fd;
    fd[1].events = POLLPRI;
    fd[1].revents = 0;

#ifdef _WINDOWS
    /* check if we are required to stop, on the stop fifo */
    fd[2].fd = STOP_FIFO_FILENO;
    fd[2].events = POLLIN;
    fd[2].revents = 0;
#endif

    for (;;)
    {
        /* wait for the next event to happen */
        if (poll(fd, FD_NB, -1))
        {
            if (fd[0].revents & POLLIN)
            {
                /* data is available on userinput */
                deviceRead(&f_userinput, &buf, 4);
                key = *(unsigned long *)buf;

                if (key & 0x00010000)
                {
                    key = key & 0xFFFF;
                    if (handleKeyDown(key) == -1)
                        break;
                }
            }

            if (fd[1].revents & POLLPRI)
            {
                int events = 0;

                deviceIoctlPtr(&f_videodecoder, VIDEO_DECODER_GET_EVENTS, &events);

                if (events & VIDEO_DECODER_EVENT_PARAMETER_CHANGE)
                {
                    printf("Zapper: video params change detected ...\n");

                    /* call corresponding function*/
                    onVideoParametersChanged();
                }

            }

            if (fd[2].revents & POLLIN)
            {
                /* the current process is asked to stop */
                break;
            }
        }
    }
}

/*---------------------------------------------------------------------------*/

int handleKeyDown (uint32_t key)
{
    int rv = 0;

    printf("Zapper: =================================\n");
    printf("Zapper: key 0x%X pressed\n", key);

    switch(key)
    {
    case USER_INPUT_KEY_CHANNEL_UP:
        {
            printf("Zapper: USER_INPUT_KEY_CHANNEL_UP: select next service...\n");

            f_current_service++;
            if (f_current_service == f_nb_services)
            {
                f_current_service = 0;
                f_current_transponder++;
                if (f_current_transponder == f_nb_transponders)
                {
                    f_current_transponder = 0;
                }

                selectFrequency(f_current_transponder);
                selectTunerInput();
                if (DVB_newTransportStream() == 0)
                {
                    f_nb_services = DVB_getNumServices();
                }
            }

            if (f_current_service >= f_nb_services)
            {
                f_current_service = (f_nb_services-1);
            }

            selectTunerInput();
            tuneToService(f_current_service);
        }
        break;

    case USER_INPUT_KEY_CHANNEL_DOWN:
        {
            printf("Zapper: USER_INPUT_KEY_CHANNEL_DOWN: select previous service...\n");

            if (f_current_service == 0)
            {
                if (f_current_transponder == 0)
                {
                    f_current_transponder = f_nb_transponders;
                }
                f_current_transponder--;

                selectFrequency(f_current_transponder);
                selectTunerInput();
                if (DVB_newTransportStream() == 0)
                {
                    f_nb_services = DVB_getNumServices();
                    f_current_service = f_nb_services;
                }
            }
            f_current_service--;

            selectTunerInput();
            tuneToService(f_current_service);
        }
        break;

    case USER_INPUT_KEY_RECORD:
        {
            int duration = 15;

            printf("Zapper: USER_INPUT_KEY_RECORD: record current service for %d seconds...\n", duration);
            printf("Zapper: please, do not press remote control keys meanwhile!!!\n");

            stickToService(f_current_service, duration);
        }
        break;

    case USER_INPUT_KEY_PLAY:
        {
            printf("Zapper: USER_INPUT_KEY_PLAY: play recorded service ...\n");
            printf("Zapper: please, do not press remote control keys meanwhile!!!\n");

            playbackRecord();
        }
        break;

    case USER_INPUT_KEY_NUMERIC_FIVE:
        {
            printf("Zapper: USER_INPUT_KEY_NUMERIC_FIVE: draw blue rectangle in osd surface...\n");

            fillSurfaceRect(FILL_MMAP, &f_surface_osd_clut,  50,   0, 100,  50,          2,                 PIXEL_FORMAT_CLUT8);
            fillSurfaceRect(FILL_MMAP, &f_surface_osd,      200, 150, 200, 100, 0xFF00FF00/*green opaque*/, PIXEL_FORMAT_ARGB32_PACKED);
            fillSurfaceRect(FILL_MMAP, &f_surface_osd_4444,   0,  50,  50, 100, 0x0000F0FF/*cyan opaque*/,  PIXEL_FORMAT_ARGB4444_PACKED);
        }
        break;

    case USER_INPUT_KEY_RED:
        {
            printf("Zapper: USER_INPUT_KEY_NUMERIC_FOUR: test closes/re-open ...\n");

            /* we close*/
            deviceClose(&f_blender1);
            deviceClose(&f_blender0);

            /* avoid bugs ...*/
            sleep(4);/* seconds*/

            /* on re-ouvre*/
            setupBlender(&f_blender0, 0);
            setupBlender(&f_blender1, 1);
        }
        break;

    case USER_INPUT_KEY_NUMERIC_SIX:
        {
            SurfaceConfiguration newConfig = {PIXEL_FORMAT_ARGB4444_PACKED, UNUSED_VAL, OSD_WIDTH/2, OSD_HEIGHT/2};

            printf("Zapper: USER_INPUT_KEY_NUMERIC_SIX: change osd surface configuration...\n");

            deviceIoctlPtr(&f_surface_osd_4444, SURFACE_CONFIGURE, &newConfig);
        }
        break;

    case USER_INPUT_KEY_MOSAIC:
        {
            static int toggle = 0;

            printf("Zapper: USER_INPUT_KEY_MOSAIC: toggle video surface output window...\n");

            if (toggle)
            {
#ifdef PIP
                char oldValue;
                animOutputWindow(&f_viewport_video_pip, &f_video_windows_pip, 1000, 0,0,100,100, 10,10,20,20);

                deviceViewportSetAlpha(&f_viewport_video, 100);
                deviceViewportSetAlpha(&f_viewport_video_pip, 60);

                oldValue = f_zlist_const_blender0[1];
                f_zlist_const_blender0[1] = f_zlist_const_blender0[3];
                f_zlist_const_blender0[3] = oldValue;
                deviceIoctlPtr(&f_blender0, BLENDER_SET_ZLIST_EX, &f_zlist_const_blender0);
#endif
                /* Set the viewport order of the blender*/

                /* Display it from the top right corner to full screen*/
                animOutputWindow(&f_viewport_video, &f_video_windows,    1000, 60,10,30,30, 0,0,100,100);
            }
            else
            {
#ifdef PIP
                char oldValue;
#endif
                /* Display it from full screen to the top right corner*/
                animOutputWindow(&f_viewport_video, &f_video_windows,    1000, 0,0,100,100, 60,10,30,30);
#ifdef PIP
                oldValue = f_zlist_const_blender0[1];
                f_zlist_const_blender0[1] = f_zlist_const_blender0[3];
                f_zlist_const_blender0[3] = oldValue;

                deviceIoctlPtr(&f_blender0, BLENDER_SET_ZLIST_EX, &f_zlist_const_blender0);

                deviceViewportSetAlpha(&f_viewport_video_pip, 100);
                deviceViewportSetAlpha(&f_viewport_video, 60);
                animOutputWindow(&f_viewport_video_pip, &f_video_windows_pip, 1000, 10,10,20,20, 0,0,100,100);
#endif
            }
            toggle = !toggle;
        }
        break;

    case USER_INPUT_KEY_TV:
        {
            static int displayFormat = VIEWPORT_DISPLAY_FORMAT_NO_REFORMAT;

            printf("Zapper: USER_INPUT_KEY_TV: change video surface display format...\n");

            displayFormat = (displayFormat+1)%(VIEWPORT_DISPLAY_FORMAT_CENTRE_CUT_OUT+1);
            deviceIoctlInt(&f_viewport_video, VIEWPORT_SET_DISPLAY_FORMAT, displayFormat);
        }
        break;

    case USER_INPUT_KEY_NUMERIC_ONE:
    case USER_INPUT_KEY_NUMERIC_TWO:
    case USER_INPUT_KEY_NUMERIC_THREE:
    case USER_INPUT_KEY_NUMERIC_FOUR:
        {
            int idx = key - USER_INPUT_KEY_NUMERIC_ONE;

            printf("Zapper: USER_INPUT_KEY_NUMERIC_ONE/TWO/THREE/FOUR: toggle zlist[%d] visibility...\n", idx);

            if (f_zlist_blender0[idx] == BLENDER_ZLIST_ENTRY_NULL)
            {
                f_zlist_blender0[idx] = f_zlist_const_blender0[idx];
            }
            else
            {
                f_zlist_blender0[idx] = BLENDER_ZLIST_ENTRY_NULL;
            }

            deviceIoctlPtr(&f_blender0, BLENDER_SET_ZLIST_EX, &f_zlist_blender0);
        }
        break;

    case USER_INPUT_KEY_VOLUME_UP:

        if (f_audio_att.frontLeft > 0)
        {
            f_audio_att.frontLeft --;
            f_audio_att.frontRight --;
            f_audio_att.speakerPositions = AUDIO_OUTPUT_SPEAKER_POS_FRONT_LEFT | AUDIO_OUTPUT_SPEAKER_POS_FRONT_RIGHT;

            /* Set the attenuation of audio output */
            deviceIoctlPtr(&f_avoutput, AUDIO_OUTPUT_SET_ATTENUATION, &f_audio_att);
        }
        break;

    case USER_INPUT_KEY_VOLUME_DOWN:
        {
            if (f_audio_att.frontLeft < 100)
            {
                f_audio_att.frontLeft ++;
                f_audio_att.frontRight ++;
                f_audio_att.speakerPositions = AUDIO_OUTPUT_SPEAKER_POS_FRONT_LEFT| AUDIO_OUTPUT_SPEAKER_POS_FRONT_RIGHT;

                /* Set the attenuation of audio output */
                deviceIoctlPtr(&f_avoutput, AUDIO_OUTPUT_SET_ATTENUATION, &f_audio_att);
            }
        }
        break;

    case USER_INPUT_KEY_MUTE:
        {
            static int f_AudioMuteOn = true;

            deviceIoctlInt(&f_avoutput, AUDIO_OUTPUT_MUTE_CONTROL, f_AudioMuteOn);
            f_AudioMuteOn = !f_AudioMuteOn;
        }
        break;

    case USER_INPUT_KEY_BACK:
        {
            printf("Zapper: USER_INPUT_KEY_BACK: quit main loop...\n");
            rv = -1;
        }
        break;

    case USER_INPUT_KEY_STANDBY:
        {
            printf("Zapper: USER_INPUT_KEY_STANDBY: shutdown STB...\n");
            deviceIoctlInt(&f_power, POWER_SET_STANDBY_MODE, POWER_STANDBY_LEVEL_PASSIVE);
        }
        break;

    case USER_INPUT_KEY_STOP:
        {
        }
        break;
    }

    return rv;
}

/*---------------------------------------------------------------------------*/

int zapper_main(void)
{
    printf("Zapper: I am Zapper and I bring you FUSION. Compile date: %s %s\n",__DATE__,__TIME__);
    printf("Zapper: Usable keys: channel_up, channel_down, record, play, numeric_five, red, numeric_six, mosaic, tv, numeric_one, numeric_two, numeric_three, numeric_four, volume_up, volume_down, mute, standby, back\n");

#ifndef RAF_DISABLE_CLIP
    BREAK_MSG;
    setupLNB();
    BREAK_MSG;
    setupTuner();
    BREAK_MSG;
    scanNetwork();

    BREAK_MSG;
    setupDemux();
    setupChunkInput();

    BREAK_MSG;
    setupStreamers();
    BREAK_MSG;
    setupDecoders();
    BREAK_MSG;
    startAudioDecoder();
    BREAK_MSG;
#endif

    setupOsdSurfaces();
    BREAK_MSG;
    setupVideoSurfacesAndDecoders();
    BREAK_MSG;
    startVideoDecoders();
    BREAK_MSG;
#ifndef RAF_DISABLE_CLIP
    setupBlender(&f_blender0, 0);
    BREAK_MSG;
    setupBlender(&f_blender1, 1);
    BREAK_MSG;
    setupBlitter(&f_blitter);
    BREAK_MSG;

    /* call order is important don't change it*/
    setupAudioOutput();
    BREAK_MSG;
    setupAudioProcessor();
    BREAK_MSG;
    setupAudioMixer();
    BREAK_MSG;
    setupHddacAndYuvOutlet();
    BREAK_MSG;
    setupDencAndAvMixer();
    BREAK_MSG;
    setupOutlets();
    BREAK_MSG;

    fillSurfaceRect(FILL_SCANLINE, &f_surface_osd_clut,  10, 20, 100,  50,          9,               PIXEL_FORMAT_CLUT8);
#endif
    fillSurfaceRect(FILL_SCANLINE, &f_surface_osd,       50, 50, 500, 300, 0x80FF0000/*red 50%*/,    PIXEL_FORMAT_ARGB32_PACKED);
    fillSurfaceRect(FILL_SCANLINE, &f_surface_osd_4444, 280, 10,  50, 100, 0x00008FF0/*yellow 50%*/, PIXEL_FORMAT_ARGB4444_PACKED);

    DVB_initialise(f_data_streamer.demuxId, f_data_streamer.tschannel->id, f_data_streamer.tpidfilterId);
    BREAK_MSG;

    selectFrequency(0);
    BREAK_MSG;
    selectTunerInput();
    BREAK_MSG;
    if (DVB_newTransportStream() == 0)
    {
        f_nb_services = DVB_getNumServices();
    }

    f_current_service = 0;
    selectTunerInput();
    BREAK_MSG;
    tuneToService(f_current_service);
    BREAK_MSG;

    userInputMainLoop();

/*TODO : cleanup and close all devices*/

    return 0;
}



/* ***************** zapper_wrapper functions */

int InitDevices(void)
{
    if (CDI_PROXY_STUB_Init() != X_OK)
    {
	printf("cdiproxy init failed\n");
	return -1;
    }
    return 0;
}


int TermDevices(void)
{
    CDI_PROXY_STUB_Term();
    return 0;
}


void ZWsetupFrontEndDevices (void)
{
    BREAK_MSG;
    setupLNB();
    BREAK_MSG;
    setupTuner();
    BREAK_MSG;
    scanNetwork();
    BREAK_MSG;
}

/* need to setup demux between the two functions */

void ZWsetupDemuxStreamDecodePresentAndBackendDevices(void)
{
    setupDecoders();
    BREAK_MSG;
/*     setupOsdSurfaces(); */
/*     BREAK_MSG; */
    setupVideoSurfacesAndDecoders();
    BREAK_MSG;
    setupBlender(&f_blender0, 0);
    BREAK_MSG;
/*     setupBlender(&f_blender1, 1); */
/*     BREAK_MSG; */
    setupBlitter(&f_blitter);
    BREAK_MSG;

    /* call order is important don't change it*/
    setupAudioOutput();
    BREAK_MSG;
    setupAudioProcessor();
    BREAK_MSG;
    setupAudioMixer();
    BREAK_MSG;
    setupHddacAndYuvOutlet();
    BREAK_MSG;
    setupDencAndAvMixer();
    BREAK_MSG;
/*     setupOutlets(); */
/*     BREAK_MSG; */

/*     fillSurfaceRect(FILL_SCANLINE, &f_surface_osd_clut,  10, 20, 100,  50,          9,               PIXEL_FORMAT_CLUT8); */
/*     fillSurfaceRect(FILL_SCANLINE, &f_surface_osd,       50, 50, 500, 300, 0x80FF0000/\*red 50%*\/,    PIXEL_FORMAT_ARGB32_PACKED); */
/*     fillSurfaceRect(FILL_SCANLINE, &f_surface_osd_4444, 280, 10,  50, 100, 0x00008FF0/\*yellow 50%*\/, PIXEL_FORMAT_ARGB4444_PACKED); */
}

void ZWtuneToFreqAquirePat(void)
{
    DVB_initialise(f_data_streamer.demuxId, f_data_streamer.tschannel->id,
		   f_data_streamer.tpidfilterId);
    BREAK_MSG;
    selectFrequency(0);
    BREAK_MSG;
    selectTunerInput();
    BREAK_MSG;
    if (DVB_newTransportStream() == 0)
    {
        f_nb_services = DVB_getNumServices();
    }
    BREAK_MSG;
/*     f_current_service = 0; */
/*     selectTunerInput(); */
/*     BREAK_MSG; */
}

void ZWsetupLive(void)
{
    setupDemux();
    setupOnlyDataStreamer();
    setupOnlyVideoAudioStreamers();
    setupOnlySynchroStreamer();
    setupOnlyRecordStreamer();
    BREAK_MSG;
    ZWsetupDemuxStreamDecodePresentAndBackendDevices();
    startVideoDecoders();
    startAudioDecoder();
    ZWtuneToFreqAquirePat();
}

void ZWstartLive(TEST_PMT_DATA *p_pmt)
{
    ZWtuneToService(0, p_pmt->v_tpid, p_pmt->video_type, p_pmt->a_tpid,
		    p_pmt->audio_type, p_pmt->p_tpid);
}

void ZWsetupRecordPreMS(void)
{    
    setupDemux();
    setupOnlyDataStreamer();
    ZWtuneToFreqAquirePat();
    
    f_record_streamer.demuxId =          f_demux_id;
    f_record_streamer.tschannel =       &f_dmx_tschannel;
    f_record_streamer.remux =           &f_dmx_remux;
    f_record_streamer.output =          &f_dmx_output;
    f_record_streamer.bStarted =        false;
    setupRecordStreamerPreMS(&f_record_streamer, 0, 0); /* remuxId=0, outputId=0 */
}

void ZWsetupRecordPostMS(TEST_PMT_DATA *p_pmt)
{
    if ((p_pmt->v_tpid != 0) || (p_pmt->a_tpid != 0))
    {
	f_record_streamer.videoPid  = p_pmt->v_tpid;
	f_record_streamer.videoType = p_pmt->video_type;
	f_record_streamer.audioPid  = p_pmt->a_tpid;
	f_record_streamer.audioType = p_pmt->audio_type;
    }
    else
    {
	printf("ZWsetupRecordPreMS: No pids were set!!!\n");
    }
    
    setupRecordStreamerPostMS(&f_record_streamer, 0, 0); /* remuxId=0, outputId=0 */
}

void ZWsetupPlaybackPreMS(void)
{    
    int rv;

    setupDemux();
    setupOnlyDataStreamer();
    setupOnlySynchroStreamer();
    setupOnlyVideoAudioStreamers();

    BREAK_MSG;
    ZWsetupDemuxStreamDecodePresentAndBackendDevices();

    /* set video as synchro clock master */
    rv = setClockSyncSourceToVideoDecoder();
    if (rv < 0)
    {
        printf("*** failed to set clocksync source ***\n");
	return;
    }
}

void ZWsetupPlaybackPostMS(int video_pid, int video_type,
			   int audio_pid, int audio_type)
{
    char devicePath[NDS_MAX_DEV_LENGTH];
    DeviceName deviceName;
    
    deviceName.name = devicePath;
    deviceName.length = sprintf(devicePath, "/dev/nds/demux%d/chunkinput%d",
				f_demux_id, 0) + 1;

    /* select memory input (chunkinput device) for the demux */
    printf("Zapper: attach %s to %s...\n",
	   f_dmx_tschannel.deviceName.name,  deviceName.name);
    deviceIoctlPtr(&f_dmx_tschannel, DEMUX_ATTACH_SOURCE, &deviceName);

    /* configure video params for the new service */
    f_video_streamer.videoPid = video_pid;
    f_video_streamer.videoType = video_type;
    
    /* configure video decoder */
    configureVideoDecoder(&f_video_streamer);
    /* start video filters */
    setupAndStartVideoFilter(&f_video_streamer);

    /* configure audio params for the new service */
    f_audio_streamer.audioPid = audio_pid;
    f_audio_streamer.audioType = audio_type;

    /* configure audio decoder */
    configureAudioDecoder(&f_audio_streamer);
    /* start video filters */
    setupAndStartAudioFilter(&f_audio_streamer);
}


/* -----------------  cleaning up functions ------------------------------- */
void ZWcloseLive(void)
{
    /* stop playing the current service */
    stopAudioStreamer(&f_audio_streamer);
    stopVideoStreamer(&f_video_streamer);
    stopSynchroStreamer(&f_synchro_streamer);
    /* stop the decoders */
    stopVideoDecoders();
    stopAudioDecoders();
    /* close streaming and backend devices */
    ZWcloseDemuxStreamDecodePresentAndBackendDevices();
    closeOnlyRecordStreamer();
    closeOnlySynchroStreamer();
    closeVideoAudioStreamers();
    /* close demux */
    closeDemux();
}

void ZWclosePlayback(void)
{
    /* close streaming and backend devices */
    ZWcloseDemuxStreamDecodePresentAndBackendDevices();
    closeOnlySynchroStreamer();
    closeVideoAudioStreamers();
    /* close demux */
    closeDemux();
}

void ZWcloseRecord(void)
{
    /* close streaming and backend devices */
    closeRecordStreamerPreMS(&f_record_streamer);
    /* close demux */
    closeDemux();
}


void ZWcloseFrontEndDevices (void)
{
    closeTuner();
    closeLNB();
}

void closeTuner (void)
{
    deviceClose(&f_tuner);
}

void closeLNB (void)
{
    deviceClose(&f_lnb);
}

void closeDemux (void)
{
    deviceClose(&f_dmx_tschannel);
}

void ZWcloseDemuxStreamDecodePresentAndBackendDevices(void)
{
/*     closeOutlets(); */
    closeDencAndAvMixer();
    closeHddacAndYuvOutlet();
    closeAudioMixer();
    closeAudioProcessor();
    closeAudioOutput();
    closeBlitter();    
    deviceClose(&f_blender0);
/*     closeBlenders(); */
    closeVideoSurfacesAndDecoders();
    closeDecoders();
}

void closeVideoAudioStreamers (void)
{
#ifdef PIP
    closeVideoStreamer(&f_video_streamer_pip);
#endif
    closeAudioStreamer(&f_audio_streamer);
    closeVideoStreamer(&f_video_streamer);
}

void closeOnlyRecordStreamer(void)
{
    closeRecordStreamerPreMS(&f_record_streamer);
    closeRecordStreamerByMS(&f_record_streamer);
}

void closeOnlySynchroStreamer(void)
{
    closeSynchroStreamer(&f_synchro_streamer);
}

void closeSynchroStreamer (SynchroStreamer_t *pStreamer)
{
    deviceClose(pStreamer->clockfilter);
    deviceClose(pStreamer->tpidfilter);
}

void closeRecordStreamerPreMS (RecordStreamer_t *pStreamer)
{
    deviceClose(pStreamer->remux);
}

void closeRecordStreamerByMS (RecordStreamer_t *pStreamer)
{
    deviceClose(pStreamer->output);
}

void closeAudioStreamer (AudioStreamer_t *pStreamer)
{
    deviceClose(pStreamer->elementaryfilter);
    deviceClose(pStreamer->tpidfilter);
}

void closeVideoStreamer (VideoStreamer_t *pStreamer)
{
    deviceClose(pStreamer->elementaryfilter);
    deviceClose(pStreamer->tpidfilter);
}

void closeDecoders(void)
{
    deviceClose(&f_audiodecoder);
#ifdef PIP
    deviceClose(&f_videodecoder_pip);
#endif
    deviceClose(&f_videodecoder);
    deviceClose(&f_clocksync);
}

void closeVideoSurfacesAndDecoders(void)
{
#ifdef PIP
    PIPdeviceClose(&f_viewport_video_pip);
    deviceClose(&f_surface_video_pip);
#endif
    deviceClose(&f_viewport_video);
    deviceClose(&f_surface_video);    
}

void closeBlenders(void)
{
    
    deviceClose(&f_blender0);
    deviceClose(&f_blender1);
}

void closeBlitter(void)
{
    
    deviceClose(&f_blitter);
}

void closeAudioOutput(void)
{
    deviceClose(&f_avoutput);
}

void closeAudioProcessor(void)
{
    deviceClose(&f_audio_processor);
}

void closeAudioMixer(void)
{
    deviceClose(&f_audio_mixer);
}

void closeHddacAndYuvOutlet(void)
{
    deviceClose(&f_yuvcinch);
    deviceClose(&f_hddac);
}


void closeDencAndAvMixer(void)
{
    deviceClose(&f_denc);
    deviceClose(&f_avmixer);
}

void closeOutlets(void)
{
    deviceClose(&f_scart);
    deviceClose(&f_ushiden);
    deviceClose(&f_rgbcinch);
    deviceClose(&f_cvbscinch);
    deviceClose(&f_multichannelaudiocinch);
    deviceClose(&f_stereoaudiocinch);
    deviceClose(&f_remod);
}


/* ------------------ functions called by the test_chain --------------------- */

/* live */
int openAndConfigureTuningDevices(XCONNECTION xcon)
{
    ZWsetupFrontEndDevices();
    return 0;
}


int openLiveDevices(XCONNECTION xcon)
{
    ZWsetupLive();
    return 0;
}


int attachConfigureAndStartLiveDevices(XCONNECTION xcon)
{
    const TEST_PMT_DATA *p_pmt = XCON_GetPmt(xcon);
    ZWstartLive(p_pmt);
    return 0;
}
 

int closeLiveDevices(XCONNECTION xcon)
{
    ZWcloseLive();
    return 0;
}

int closeTuningDevices(XCONNECTION xcon)
{
    ZWcloseFrontEndDevices();
    return 0;
}


/* playback */
int openDisplayDevices(XCONNECTION xcon)
{
    ZWsetupPlaybackPreMS();
    return 0;
}

int attachAndConfigurePlaybackDevices(XCONNECTION xcon)
{      
    const TEST_PMT_DATA *p_pmt = XCON_GetPmt(xcon);
    
    ZWsetupPlaybackPostMS(p_pmt->v_tpid, p_pmt->video_type,
			  p_pmt->a_tpid, p_pmt->audio_type);
    return 0;
}


int closeDisplayDevices(XCONNECTION xcon)
{
    ZWclosePlayback();
    return 0;
}



/* record */
int openRecordDevices(XCONNECTION xcon)
{
    ZWsetupRecordPreMS();
    return 0;
}


int attachAndConfigureRecordDevices(XCONNECTION xcon)
{
    const TEST_PMT_DATA *p_pmt = XCON_GetPmt(xcon);
    ZWsetupRecordPostMS(p_pmt);
    return 0;
}

int closeRecordDevices(XCONNECTION xcon)
{
    ZWcloseRecord();
    return 0;
}

uint8_t live_channel_dev_id = 0;
uint8_t record_channel_dev_id = 0;


   


