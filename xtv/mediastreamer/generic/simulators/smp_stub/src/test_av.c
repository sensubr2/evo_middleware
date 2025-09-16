#include "test_av.h"

#include "../common/errno2string.c"
#include "../common/findsurface.c"
#include "../common/setwindows.c"

uint getInt(    char *s,    // Prompt
		uint def,   // Default
		uint min,   // Minimum
		uint max );  // Maximum

//#define TEST_DVD

#if defined( TEST_DVD )
#warning "TEST_DVD enabled"
#endif

/* HD_720P_OUT is defined in NDS7398c0_be.sh */
#if (HD_720P_OUT == 1)
# warning "HD_720P enabled"
# define GFX_WIDTH   (1280)
# define GFX_HEIGHT  (720)
#else
# define GFX_WIDTH   (720)
# define GFX_HEIGHT  (480)
#endif


#define PVR_BUFFER_SIZE     (256 * 1024) /*Ucentric fullstack application configuration */

#define SECTIONFILTER_BUFFER_SIZE (32 * 1024)

#define OUTPUT_BUFFER_SIZE  (PVR_BUFFER_SIZE * 3)
#define CHUNKINPUT_BUFFER_SIZE  (PVR_BUFFER_SIZE * 3)

#define TPID_VIDEO_INDEX    (0)
#define TPID_AUDIO_INDEX    (1)
#define TPID_PCR_INDEX      (2)

#define TEST_REC_FILENAME "/mnt/local/test_av.rec"


/* Eg. zz = "audiodecoder0" */
#define ERR_MSG(zz)\
	printf("*E* " zz " failed, errno %d(%s)\n", errno, errno2String());

#if 0
#define INFO_MSG(...)  printf("INFO:" __VA_ARGS__);
#else
#define INFO_MSG(...)
#endif

#define TUNER_VSB_TYPE  (0x01)
#define TUNER_SDS_TYPE  (0x00)   

#define CHUNK_SIZE	(1024*1024)


typedef struct
{
	int         fd_outfile;
	int         demuxNum;
	uint32_t    channelIndex;
	sem_t       stopSem;
	sem_t       doneSem;
} RecordTaskParams;

typedef struct
{
	int     fd_infile;
	int     demuxNum;
	sem_t   doneSem;
} PlaybackTaskParams;

typedef struct
{
	int                 demuxNum;
	int                 sectionNum;
	DemuxSectionfilter  params;
	sem_t               stopSem;
	sem_t               doneSem;
} SectionFilterParams;


static int fd_fe[NUM_FRONTEND_DEVICES];
static int fd_lnb[NUM_LNB_DEVICES];
static int fd_clocksync[NUM_CLOCKSYNC_DEVICES];
static int fd_vid[NUM_VIDEODECODER_DEVICES];
static int fd_img;

#undef NUM_DEMUX_DEVICES
#define NUM_DEMUX_DEVICES (3)

static int fd_dmx_ctl[NUM_DEMUX_DEVICES];
static int fd_dmx_tschannel[NUM_DEMUX_DEVICES][1];
static int fd_dmx_tpidfilter[NUM_DEMUX_DEVICES][42];
static int fd_dmx_esfilter[NUM_DEMUX_DEVICES][2];
static int fd_dmx_clockfilter[NUM_DEMUX_DEVICES][2];
static int fd_dmx_remux[NUM_DEMUX_DEVICES][1];
static int fd_dmx_output[NUM_DEMUX_DEVICES][1];
static int fd_dmx_chunkinput[NUM_DEMUX_DEVICES][1];
#define MAX_SECTIONFILTER   (16)
static int fd_dmx_sectionfilter[NUM_DEMUX_DEVICES][MAX_SECTIONFILTER];

static int fd_blender[NUM_BLENDER_DEVICES];
static int fd_blitter[NUM_BLITTER_DEVICES];
static int fd_hdmi[NUM_HDMI_DEVICES];
static int fd_scart[1];
static int fd_surface[NUM_SURFACE_DEVICES];
static int fd_spdif[NUM_SPDIFFORMATTER_DEVICES];
static int fd_screader[NUM_SCREADER_DEVICES];
#if defined(TEST_DVD)
static int fd_avinlet[NUM_AVINLET_DEVICES];
#endif
static int fd_digitiser[NUM_DIGITISER_DEVICES];

static uint32_t frontEndAttachments[NUM_DEMUX_DEVICES] = {-1,-1,-1};
static int currentTuner = TUNER_SDS_TYPE;

static int playbackSpeed = 1000;
static uint16_t vidPidList[NUM_DEMUX_DEVICES];
static uint16_t audPidList[NUM_DEMUX_DEVICES];
static uint16_t pcrPidList[NUM_DEMUX_DEVICES];

#if defined( NDS_UK_SURFACE_LAYOUT )
#warning "NDS UK surfaces & channels configured"
#include "channel_info_uk.h"
#define STILL_SURFACE  (0) //(findStillSurface(0))
#define VIDEO_SURFACE  (1) //(findVideoSurface(0))
#define OSD_SURFACE    (2) //(findOsdSurface(0))
#define OSD_SURFACE2   (3) //(findOsdSurface(1))
// No 2nd video surface !
#if defined( TEST_DVD )
#error "NDS_UK_SURFACE_LAYOUT has no 2nd video surface to TEST_PIP/_DVD\n" 
#define VIDEO_SURFACE_PIP (-1) // avoid more CC errors
#endif
#else
# include "channel_info.h"
#warning "BRCM test surfaces & channels configured"
#define STILL_SURFACE  (0)
#define VIDEO_SURFACE  (1)    //(findVideoSurface(0))
#define VIDEO_SURFACE_PIP (2) //(findVideoSurface(1))
#define OSD_SURFACE    (3)    //(findOsdSurface(0))
#endif

//
int32_t currentChannelIndex = 0;
int32_t currentChannelIndex2 = (0);

static bool videoDecoderConfigured[2] = {false,false};

void getTunerStatus(int tunerNum);
int surfaceSetWindows(int source);
void tuneAndSetPids(int frontEnd, int demuxNum, int decId, int channel);
void getAVBuf(int decId);
void GetVideoParams(int decId);
void testDemuxRemux(int demuxNum);
void testDemuxChunkInput(int demuxId);
void testStep(void);
void record2Play1(void);
static void * recordThread(void* arg);
static void * playbackThread(void* arg);
static void * stepThread(void* arg);
static void * sectionFilterThread(void* arg);
int demuxSetTsChannel(int demuxNum, int channelNum);
static int setupBlenderCanvas(int blender, Dimension *pCanvas);



void segFault_handler(int arg)
{
	printf("segfault!\n");
	exit(-1);
}

/******************************************************************************
 * OPEN AND CLOSE ROUTINES
 * ***************************************************************************/

int openDevice(char * majordev, int majorinstance,
		char * minordev, int minorinstance, 
		int my_access)
{
	static char path[NDS_MAX_DEV_LENGTH];
	int fd;

	if (minordev)
	{
		if (minorinstance >= 0)
		{
			sprintf(path, "/dev/nds/%s%d/%s%d",
					majordev, majorinstance, minordev, minorinstance);
		}
		else
		{
			sprintf(path, "/dev/nds/%s%d/%s", majordev, majorinstance, minordev);
		}
	}
	else
	{
		if (majorinstance >= 0)
		{
			sprintf(path, "/dev/nds/%s%d", majordev, majorinstance);
		}
		else
		{
			sprintf(path, "/dev/nds/%s", majordev );
		}
	}
	fd = open(path, my_access);
	printf("Open %-50s...%3d (%s)\n", path, fd, (fd >= 0) ? "OK" : "FAILED");

	return fd;
}

/******************************************************************************
 */
int openDevices()
{
	int i, j, rv;
	struct pollfd tPoll;

	/* frontend */
	printf("opening frontend tuner devices...\n");
	fd_fe[0] = openDevice("tuner", 0, 0, -1, O_RDWR);
	tPoll.fd = fd_fe[0];
	tPoll.events = POLLPRI;
	rv = poll(&tPoll, 1, 1000);
	if (rv > 0) {
		printf("*W* tuner 0 returns event immediately after open()!!!\n");
	}
	fd_fe[1] = openDevice("tuner", 1, 0, -1, O_RDWR);
	tPoll.fd = fd_fe[1];
	tPoll.events = POLLPRI;
	rv = poll(&tPoll, 1, 1000);
	if (rv > 0) {
		printf("*W* tuner 1 returns event immediately after open()!!!\n");
	}

	fd_lnb[0] = openDevice("lnb", 0, 0, -1, O_RDWR);
	fd_lnb[1] = openDevice("lnb", 1, 0, -1, O_RDWR);

	/* Clock Sync */
	fd_clocksync[0] = openDevice("clocksync", 0, 0, -1, O_RDWR);
	fd_clocksync[1] = openDevice("clocksync", 1, 0, -1, O_RDWR);

	/* Video Driver */
	fd_vid[0] = openDevice("videodecoder", 0, 0, -1, O_RDWR);
	fd_vid[1] = openDevice("videodecoder", 1, 0, -1, O_RDWR);

	/* Image decoder */
	fd_img = openDevice("iframedecoder", 0, 0, -1, O_RDWR);

	/* Demux devices */
	for (i = 0; i < NUM_DEMUX_DEVICES; i++)
	{
		/* control */
		fd_dmx_ctl[i] = openDevice("demux", i, "control", -1, O_RDWR);

		/* tschannel */
		fd_dmx_tschannel[i][0] = openDevice("demux", i, "tschannel", 0, O_RDWR);

		/* TPID filters for video, audio, pcr */
		for (j = 0; j < 3; j++)
		{
			fd_dmx_tpidfilter[i][j] = openDevice("demux", i, "tpidfilter", j, O_RDWR);
		}

		/* esfilter */
		fd_dmx_esfilter[i][0] = openDevice("demux", i, "elementaryfilter", -1, O_RDWR);
		fd_dmx_esfilter[i][1] = openDevice("demux", i, "elementaryfilter", -1, O_RDWR);

		/* clockfilter */
		fd_dmx_clockfilter[i][0] = openDevice("demux", i, "clockfilter", 0, O_RDWR);

		/* remux */
		fd_dmx_remux[i][0] = openDevice("demux", i, "remux", 0, O_RDWR);

		/* output */
		fd_dmx_output[i][0] = openDevice("demux", i, "output", 0, O_RDWR);

		/* input */
		fd_dmx_chunkinput[i][0] = openDevice("demux", i, "chunkinput", 0, O_RDWR);

	}

	fd_blender[0] = openDevice("blender", 0, 0, -1, O_RDWR);

	fd_hdmi[0] = openDevice("digitaloutput", 0, "hdmi", 0, O_RDWR);

	/* Videoout: Denc, HDDAC, AVMixer, ... */
	DencOpen();

	fd_scart[0] = openDevice("avoutput", 0, "scart", 0, O_RDWR);

	fd_surface[STILL_SURFACE] = openDevice("surface", STILL_SURFACE, 0, -1, O_RDWR);
	fd_surface[VIDEO_SURFACE] = openDevice("surface", VIDEO_SURFACE, 0, -1, O_RDWR);


#if 0 /* Move to TestOSD() */
	fd_surface[OSD_SURFACE]   = openDevice("surface", OSD_SURFACE,   0, -1, O_RDWR);
	fd_blitter[0] = openDevice("blitter", -1, 0, -1, O_RDWR);
#endif

	/* Audio Driver */
	AudioDecoderOpen(0);
	AudioDecoderOpen(1);
	AudioDecoderOpen(2);

	/* SPDIF Driver */
	fd_spdif[0] = openDevice("digitaloutput", 0, "spdifformatter", 0, O_RDWR);

	/* smart card readers */
	for(i = 0; i < NUM_SCREADER_DEVICES; i++)
	{
		fd_screader[i] = openDevice("screader", i, 0, -1, O_RDWR);
	}

	/* Audio Mixer */
	AudioMixerOpen(0);
	AudioMixerOpen(1);

	/* Audio Output */
	AudioOutputOpen(0);
	AudioOutputOpen(1);

#if defined(TEST_DVD)
	/* AV Inlet */
	fd_avinlet[0] = openDevice("avinput", 0, "audioI2S", 1, O_RDWR);
	fd_avinlet[1] = openDevice("avinput", 0, "yuvcinch0", 0, O_RDWR);
#endif

	/* Digitiser */
	fd_digitiser[0] = openDevice("digitiser", 0, NULL, -1, O_RDWR);

	return 0;
}

/******************************************************************************
 */
void closeDevices(void)
{
	int i;

	struct timespec sleeptime;

	sleeptime.tv_sec = 0;
	sleeptime.tv_nsec = 20 * 1000000; //20 ms

	printf("Closing the Tuner devices\n");
	close(fd_fe[0]);
	close(fd_fe[1]);
	nanosleep(&sleeptime,0);

	printf("Closing LNB devices\n");
	close(fd_lnb[0]);
	close(fd_lnb[1]);
	nanosleep(&sleeptime, 0);

	printf("Closing the Clock Sync devices\n");
	close(fd_clocksync[0]);
	close(fd_clocksync[1]);
	nanosleep(&sleeptime,0);

	for(i = 0; i < NUM_DEMUX_DEVICES; i++)
	{
		printf("DEMUX %d\n", i);
		printf("\tClosing TsChannel\n");
		close(fd_dmx_tschannel[i][0]);
		nanosleep(&sleeptime,0);

		printf("\tClosing TpidFilter devices\n");
		close(fd_dmx_tpidfilter[i][0]);
		close(fd_dmx_tpidfilter[i][1]);
		close(fd_dmx_tpidfilter[i][2]);
		nanosleep(&sleeptime,0);

		printf("\tClosing EsFilter devices\n");
		close(fd_dmx_esfilter[i][0]);
		close(fd_dmx_esfilter[i][1]);
		nanosleep(&sleeptime,0);

		printf("\tClosing ClockFilter devices\n");
		close(fd_dmx_clockfilter[i][0]);
		nanosleep(&sleeptime,0);

		printf("\tClosing Remux\n");
		close(fd_dmx_remux[i][0]);
		nanosleep(&sleeptime,0);

		printf("\tClosing Output\n");
		close(fd_dmx_output[i][0]);
		nanosleep(&sleeptime,0);

		printf("\tClosing Chunkinput\n");
		close(fd_dmx_chunkinput[i][0]);
		nanosleep(&sleeptime,0);

		printf("\tClosing the demux control device\n");
		close(fd_dmx_ctl[i]);
		nanosleep(&sleeptime,0);
	}

	printf("Closing Video Devices\n");
	close(fd_vid[0]);
	close(fd_vid[1]);
	nanosleep(&sleeptime,0);

	printf("Closing Surface devices\n");
	for(i = 0; i < 4; i++)
	{
		if (fd_surface[i])
		{
			close(fd_surface[i]);
		}
	}
	nanosleep(&sleeptime,0);

	printf("Closing denc & HDDAC devices\n");
	DencClose();
	nanosleep(&sleeptime,0);

	printf("Closing HDMI\n");
	stopHdmiThread();
	close(fd_hdmi[0]);
	nanosleep(&sleeptime,0);

	printf("Closing blender\n");
	close(fd_blender[0]);
	nanosleep(&sleeptime,0);

	if (fd_blitter[0])
	{
		printf("Closing blitter\n");
		close(fd_blitter[0]);
		nanosleep(&sleeptime,0);
	}

	printf("Closing Audio Decoder\n");
	AudioDecoderClose(0);
	AudioDecoderClose(1);
	AudioDecoderClose(2);

	printf("Closing Audio Mixer\n");
	AudioMixerClose(0);
	AudioMixerClose(1);

	printf("Closing Audio Output\n");
	AudioOutputClose(0);
	AudioOutputClose(1);

	printf("Closing SPDIF\n" );
	close(fd_spdif[0] );

	printf("Closing smartcard readers\n");
	for(i = 0; i < NUM_SCREADER_DEVICES; i++)
	{
		close(fd_screader[i]);
	}

	printf("Closing scart\n");
	close(fd_scart[0]);
	nanosleep(&sleeptime,0);

#if defined(TEST_DVD)
	printf("Closing AV Inlet Devices\n");
	close(fd_avinlet[0]);
	close(fd_avinlet[1]);
#endif

	printf("Closing Digitiser\n");
	close(fd_digitiser[0]);
    
    nanosleep(&sleeptime,0);
    printf("all devices closed, exiting\n");
}

/******************************************************************************
 * INITIALIZATION AND FINALIZATION ROUTINES
 *****************************************************************************/

/******************************************************************************/
/* only set up tsChannel, basic TPIDs, and output functionality. */
int setupDemuxRecord(int demuxNum)
{
	int                     rVal = 0;
	ConnectionName          remuxSink;
	char                    remuxNameString[NDS_MAX_DEV_LENGTH];
	uint8_t                 tschannelId;    
	uint32_t                tsChannelMode;
	uint32_t                bufferFlags = 0;
	size_t                  outputBufferSize;
	DemuxRemuxCaps          remuxCaps;


	/* configure the tschannel mode */
	tsChannelMode = DEMUX_TS_MODE_MPEG;
	rVal = ioctl(fd_dmx_tschannel[demuxNum][0],
			DEMUX_SET_TS_MODE,
			&tsChannelMode);
	if (rVal < 0)
	{
		printf("*E*, failed DEMUX_SET_TS_MODE ioctl call : %s\n", errno2String());
	}

	/* attach the video pid filter to the tschannel */
	tschannelId = 0;
	rVal = ioctl(fd_dmx_tpidfilter[demuxNum][TPID_VIDEO_INDEX], 
			DEMUX_ATTACH_TSCHANNEL,
			&tschannelId);
	if (rVal < 0)
	{
		printf("*E*, failed DEMUX_ATTACH_TSCHANNEL ioctl call : %s\n", errno2String());
	}

	/* attach the audio pid filter to the tschannel */
	tschannelId = 0;
	rVal = ioctl(fd_dmx_tpidfilter[demuxNum][TPID_AUDIO_INDEX], 
			DEMUX_ATTACH_TSCHANNEL,
			&tschannelId);
	if (rVal < 0)
	{
		printf("*E*, failed DEMUX_ATTACH_TSCHANNEL ioctl call : %s\n", errno2String());
	}

	/* attach the pcr pid filter to the tschannel */
	tschannelId = 0;
	rVal = ioctl(fd_dmx_tpidfilter[demuxNum][TPID_PCR_INDEX],
			DEMUX_ATTACH_TSCHANNEL, 
			&tschannelId);
	if (rVal < 0)
	{
		printf("*E*, failed DEMUX_ATTACH_TSCHANNEL ioctl call : %s\n", errno2String());
	}

	/* set up remux */
	rVal = ioctl(fd_dmx_remux[demuxNum][0],
			DEMUX_REMUX_GET_CAPS,
			&remuxCaps);
	if (rVal < 0)
	{
		printf("*E*, failed fd_dmx_remux[0] DEMUX_REMUX_GET_CAPS ioctl "
				"call : %s\n", errno2String());
	}
	else
	{
		printf("SUCCESS: fd_dmx_remux[0] DEMUX_REMUX_GET_CAPS complete\n");
		printf("\tnum sink connections: %d, "
				"functionality mask: 0x%x, "
				"num TPIDs max: %d\n",
				remuxCaps.numSinkConnections,
				remuxCaps.functionalityMask,
				remuxCaps.numTpidsMax);
	}

	/* get the name of the remux sink */
	remuxSink.connectionIndex = 0;
	remuxSink.device.name = remuxNameString;
	rVal = ioctl(fd_dmx_remux[demuxNum][0],
			DEMUX_GET_SINK_CONNECTION_NAME,
			&remuxSink);
	if (rVal < 0) 
	{ 
		printf("*E*, failed DEMUX_GET_SINK_CONNECTION_NAME ioctl call : %s\n", errno2String()); 
	}
	else
	{
		printf("SUCCESS: fd_dmx_remux[0] DEMUX_GET_SINK_CONNECTION_NAME complete\n");
		printf("\tremux sink connection name: %s\n", remuxSink.device.name);
	}

	tschannelId = 0;
	rVal = ioctl(fd_dmx_remux[demuxNum][0], DEMUX_ATTACH_TSCHANNEL, &tschannelId);
	if (rVal < 0)
	{
		printf("*E*, failed fd_dmx_remux[0] DEMUX_ATTACH_TSCHANNEL ioctl call "
				": %s\n", errno2String());
	}
	else
	{
		printf("SUCCESS: fd_dmx_remux[0] DEMUX_ATTACH_TSCHANNEL complete\n");
	}

	bufferFlags =0;
	rVal = ioctl(fd_dmx_output[demuxNum][0], DEMUX_OUTPUT_GET_CAPS, &bufferFlags);
	if (rVal < 0)
	{
		printf("*E*, failed fd_dmx_output[0] DEMUX_OUTPUT_GET_CAPS ioctl call "
				": %s\n", errno2String());
	}
	else
	{
		printf("SUCCESS: fd_dmx_output[0] DEMUX_OUTPUT_GET_CAPS complete\n");
		printf("SUCCESS: bufferFlags = %d\n", bufferFlags);
	}

	outputBufferSize = OUTPUT_BUFFER_SIZE;
	rVal = ioctl(fd_dmx_output[demuxNum][0], DEMUX_SET_BUFFER_SIZE, &outputBufferSize);
	if (rVal < 0)
	{
		printf("*E*, failed fd_dmx_output[0] DEMUX_SET_BUFFER_SIZE ioctl call "
				": %s\n", errno2String());
	}
	else
	{
		printf("SUCCESS: fd_dmx_output[0] DEMUX_SET_BUFFER_SIZE complete\n");
	}

	/* attach the remux to its sink */ 
	rVal = ioctl(fd_dmx_remux[demuxNum][0], DEMUX_ATTACH_SINK, &remuxSink.device);
	if (rVal < 0) 
	{ 
		printf("*E*, failed DEMUX_ATTACH_SINK ioctl call : %s\n", errno2String()); 
	}
	else 
	{
		printf("SUCCESS: fd_dmx_remux[0] DEMUX_ATTACH_SINK complete\n");
	}

	return 0;
}

/* set up demux record, then attach elem/clockfilters to the tpids, and decoders
 * to those filters */
int setupDemuxPlay(int demuxNum, int decId, int cIdx)
{
	int                     rVal = 0;
	uint8_t                 tpidfilterId;
	uint8_t                 clockSyncId;
	DemuxElementaryfilter   demuxElementaryfilter;
	char                    videoOutputNameString[2][NDS_MAX_DEV_LENGTH] = { "videodecoder0", "videodecoder1" };    
	char                    audioOutputNameString[2][NDS_MAX_DEV_LENGTH] = { "audiodecoder0", "audiodecoder1" };
	uint32_t                pcrTpid; 
	int                     i;
	size_t                  inputBufferSize;

	if( (rVal = setupDemuxRecord(demuxNum) ) != 0 )
	{
		return rVal;
	}

	inputBufferSize = CHUNKINPUT_BUFFER_SIZE;
	rVal = ioctl(fd_dmx_chunkinput[demuxNum][0], DEMUX_SET_BUFFER_SIZE, 
			&inputBufferSize);
	if (rVal < 0)
	{
		printf("*E*, failed fd_dmx_chunkinput[0] DEMUX_SET_BUFFER_SIZE ioctl "
				"call : %s\n", errno2String());
	}
	else
	{
		printf("SUCCESS: fd_dmx_chunkinput[0] DEMUX_SET_BUFFER_SIZE complete\n");
	}

	/* set the video pid */
	rVal = ioctl(fd_dmx_tpidfilter[demuxNum][TPID_VIDEO_INDEX], DEMUX_TPIDFILTER_SET_TPID, 
			&channelTuningInfo[cIdx].videoPid);
	if (rVal < 0)
	{
		printf("*E*, failed DEMUX_TPIDFILTER_SET_TPID0 ioctl call : %s\n", errno2String());
	}

	/* audio pid */
	rVal = ioctl(fd_dmx_tpidfilter[demuxNum][TPID_AUDIO_INDEX], DEMUX_TPIDFILTER_SET_TPID, 
			&channelTuningInfo[cIdx].audioPid);
	if (rVal < 0)
	{
		printf("*E*, failed DEMUX_TPIDFILTER_SET_TPID1 ioctl call : %s\n", errno2String());
	}

	pcrTpid = 0;
	if (channelTuningInfo[cIdx].pcrPid != 
			channelTuningInfo[cIdx].videoPid)
	{
		/* pcr pid */
		rVal = ioctl(fd_dmx_tpidfilter[demuxNum][TPID_PCR_INDEX], 
				DEMUX_TPIDFILTER_SET_TPID, &channelTuningInfo[cIdx].pcrPid);
		if (rVal < 0)
		{
			printf("*E*, failed DEMUX_TPIDFILTER_SET_TPID2 ioctl call : %s\n", errno2String());
		}
		pcrTpid = 2;
	}

	/* attach the first elementary stream filter to the video pid filter*/
	tpidfilterId = 0;
	rVal = ioctl(fd_dmx_esfilter[demuxNum][0], DEMUX_ATTACH_TPIDFILTER, &tpidfilterId);
	if (rVal < 0)
	{
		printf("*E*, failed DEMUX_ATTACH_TPIDFILTER ioctl call : %s\n", errno2String());
	}
	else
	{
		printf("SUCCESS: fd_dmx_esfilter DEMUX_ATTACH_TPIDFILTER (video) complete\n");
	}

	/* attach the second elementary stream filter to the audio pid filter */
	tpidfilterId = 1;
	rVal = ioctl(fd_dmx_esfilter[demuxNum][1], DEMUX_ATTACH_TPIDFILTER, &tpidfilterId);
	if (rVal < 0)
	{
		printf("*E*, failed DEMUX_ATTACH_TPIDFILTER ioctl call : %s\n", errno2String());
	}
	else
	{
		printf("SUCCESS: fd_dmx_esfilter DEMUX_ATTACH_TPIDFILTER (audio) complete\n");
	}

	/* set the filter for the first elementary stream filter */
	demuxElementaryfilter.filterMode = DEMUX_ELEMENTARYFILTER_MODE_PES;
	demuxElementaryfilter.streamType = DEMUX_STREAM_TYPE_UNDEFINED;
	demuxElementaryfilter.outputDevice.name = videoOutputNameString[decId];
	demuxElementaryfilter.outputDevice.length = strlen(videoOutputNameString[decId])+1;
	rVal = ioctl(fd_dmx_esfilter[demuxNum][0], DEMUX_ELEMENTARYFILTER_SET_FILTER, 
			&demuxElementaryfilter);
	if (rVal < 0)
	{
		printf("*E*, failed DEMUX_ELEMENTARYFILTER_SET_FILTER ioctl call : %s\n", errno2String());
	}
	else
	{
		printf("SUCCESS: fd_dmx_esfilter DEMUX_ELEMENTARYFILTER_SET_FILTER (video) complete\n");
	}

	/* audio decoder not implemented yet */
	/* set the filter for the second elementary stream filter */
	demuxElementaryfilter.filterMode = DEMUX_ELEMENTARYFILTER_MODE_PES;
	demuxElementaryfilter.streamType = DEMUX_STREAM_TYPE_UNDEFINED;
	demuxElementaryfilter.outputDevice.name = audioOutputNameString[decId];
	demuxElementaryfilter.outputDevice.length = strlen(audioOutputNameString[decId])+1;
	rVal = ioctl(fd_dmx_esfilter[demuxNum][1], DEMUX_ELEMENTARYFILTER_SET_FILTER, 
			&demuxElementaryfilter);
	if (rVal < 0)
	{

		printf("*E*, failed DEMUX_ELEMENTARYFILTER_SET_FILTER ioctl call : %s\n", errno2String());
	}
	else
	{
		printf("SUCCESS: fd_dmx_esfilter DEMUX_ELEMENTARYFILTER_SET_FILTER (audio) complete\n");
	}

	clockSyncId = decId;
	if( ioctl( fd_dmx_clockfilter[demuxNum][0], 
				DEMUX_CLOCKFILTER_ATTACH_CLOCK_SYNC, &clockSyncId ) < 0 )
	{
		ERR_MSG("DEMUX_CLOCKFILTER_ATTACH_CLOCK_SYNC");
	}
	else
	{

	}

	tpidfilterId = pcrTpid;
	rVal = ioctl(fd_dmx_clockfilter[demuxNum][0], DEMUX_ATTACH_TPIDFILTER, 
			&tpidfilterId);
	if (rVal < 0)
	{
		ERR_MSG("DEMUX_ATTACH_TPIDFILTER");
	}
	else
	{
		printf("SUCCESS: fd_dmx_clockfilter[0] DEMUX_ATTACH_TPIDFILTER complete\n");
	}

	/* only nullify sectionfilters here */
	for( i=0; i < MAX_SECTIONFILTER; i++ )
	{
		fd_dmx_sectionfilter[demuxNum][i] = -1;
	}

	return 0;
}

/******************************************************************************
 */
int setupSurfaceAttach(int source)
{
	int rc = 0;
	int surface;
	DeviceName dn;

	switch (source)
	{
		case 0:
			surface = VIDEO_SURFACE;
			dn.name = "/dev/nds/videodecoder0"; 
			break;
		case 2:
			surface = VIDEO_SURFACE;
			dn.name = "/dev/nds/videodecoder2"; 
			break;
		default:
			return -1;
	}

	dn.length = strlen(dn.name) + 1;
	if( ioctl(fd_surface[surface], SURFACE_ATTACH_DECODER, &dn) < 0 ) {
		printf ("*E*, ioctl(SURFACE_ATTACH_DECODER) failed : %s\n", errno2String() );
	}
	printf("SURFACE_ATTACH_DECODER( %d, %s )\n", surface, dn.name );

	return rc;
}

int setupSurfaceVideoConfig(int source)
{
	int surface;
	SurfaceConfiguration cfg =
	{ PIXEL_FORMAT_ARGB32_PACKED, // OK for video ?
		0,        // clutFormat ( Dimension ignored for Video surface)
		{ 720,      // cfg.dimension.width
			480 }     // cfg.dimension.height
	};

	surface = VIDEO_SURFACE ;
	if (source == 2)
		cfg.pixelFormat = PIXEL_FORMAT_YUV422_MB;
	// Configure surface
	if( ioctl(fd_surface[surface], SURFACE_CONFIGURE, &cfg) < 0 ) {
		printf ("*E*, ioctl(SURFACE_CONFIGURE) failed : %s\n", errno2String() );
		return -1 ;
	}
	printf("SURFACE_CONFIGURE( %d )\n", surface );

	/* Set windows */
	//surfaceSetWindows(source);
	return 0;
}

int setupStillSurface(void)
{
	DeviceName dn; 

	SurfaceConfiguration cfg =
	{
		PIXEL_FORMAT_YUV422_MB, /* Required format for I-frame image display */
		0,                      /* clutFormat */
#if (HD_720P_OUT == 1)
		{ 1280, 720 }           /* cfg.dimension.width + .height */
#else
		{ 720, 480 }           /* cfg.dimension.width + .height */
#endif        
	};

	dn.name = "/dev/nds/iframedecoder0";
	dn.length = strlen(dn.name) + 1;

	if( ioctl(fd_surface[STILL_SURFACE], SURFACE_ATTACH_DECODER, &dn) < 0) {
		printf ("*E*, ioctl(SURFACE_ATTACH_DECODER), errno = %d\n", errno);
		return -1 ;
	}

	printf("STILL SURFACE_ATTACH_DECODER \n");


	// Configure surface 0 (video)
	if (ioctl(fd_surface[STILL_SURFACE], SURFACE_CONFIGURE, &cfg) < 0)
	{
		printf ("*E*, ioctl(SURFACE_CONFIGURE) -- %s\n", errno2String());
		return -1;
	}
	printf("STILL SURFACE_CONFIGURE \n");

	return 0;
}

int startImageDecoder( char* fileName )
{
	int events;
	int fd;
	int rv;
	unsigned char *buf = NULL;
	int length = CHUNK_SIZE;
	int offset;
	int rVal;
	struct pollfd tPoll;

	printf("$$$ Open %s\n", fileName);

	if ((fd = open( fileName, O_RDONLY)) < 0)
	{
		printf(".. Sorry, cannot open %s\n", fileName );
		return(-1);
	}

	/* Get a buffer to hold file data */
	if (buf == NULL)
	{
		buf = (unsigned char *)malloc(length);
		if (buf == NULL)
		{
			printf("*E* malloc failed\n");
			return -1;
		}
	}

	printf("$$$ Reading file\n");
	// Read in file & write to imageDriver
	while (true)
	{
		if ((rv = read(fd, buf, length)) != length)
		{
			// Write last piece
			write(fd_img, buf, rv);
			break;	// Done
		}
		else
		{
			offset = 0;

			while (true)
			{
				rv = write(fd_img, buf+offset, length);
				if (rv == 0)
				{
					printf("Write to image driver failed\n");
					break;
				}
				if (rv != 0xffffffff)
				{	/* no space */
					if (rv != length)
					{
						offset = rv;	// Incr
						length -= rv;	// Decr
					}
					else
					{
						break;	// Done
					}
				}
			}
			length = CHUNK_SIZE;
		}
	}
	close(fd);

	printf("$$$ Starting Image Decoder\n");
	if (ioctl(fd_img, IFRAME_DECODER_START) < 0)
	{
		printf("*E*, ioctl(IFRAME_DECODER_START) failed: %s\n", errno2String());
		return -1;
	}

	{	// Wait for completion event
		int maxLoopCnt = 20;
		int loopCnt = 0;

		while (loopCnt++ < maxLoopCnt && !(events & 2))
		{
			tPoll.fd = fd_img;
			tPoll.events = POLLPRI;
			tPoll.revents = 0x00;
			rVal = poll(&tPoll, 1, 1000);

			if (ioctl(fd_img, IFRAME_DECODER_GET_EVENTS, &events) < 0)
			{
				printf("*E*, ioctl(f_imgdecoder, IFRAME_DECODER_GET_EVENTS) failed: %s\n", errno2String());
			}
			printf("Waiting for completion...\n");
		}

		free(buf);
		buf = NULL;
		if (loopCnt >= maxLoopCnt)
		{
			printf("*E*, No completion event!\n");
		}
	}
	return 0;
}

int setupImageDecoder(void)
{
	uint32_t uparam = IFRAME_DECODER_EVENT_IFRAME_DECODED;
	uint32_t rVal;
	IframeDecoderConfiguration imgConfig;


	rVal = ioctl(fd_img, IFRAME_DECODER_SUBSCRIBE_EVENTS, (int)uparam);
	if (rVal < 0) {
		printf("*E*, failed IFRAME_DECODER_SUBSCRIBE_EVENTS ioctl call : %s\n", errno2String());
	}
	else {
		printf("SUCCESS: IFRAME_DECODER_SUBSCRIBE_EVENTS\n");
	}

	imgConfig.streamFormat = 1; /* MPEG_ES */
	rVal = ioctl(fd_img, IFRAME_DECODER_CONFIGURE, &imgConfig);
	if (rVal < 0)
	{
		printf("*E*, failed IMAGE_DECODER_CONFIGURE ioctl call : %s\n", errno2String());
	}
	else
	{
		printf("SUCCESS: Configure complete\n");
	}

	return 0;
}


/* Attach audio decoder N and video decoder N to clocksync N. 
 * Clock sync source is set up as the clockfilter for default mode of live 
 * video.  The clockfilter is attached to clock sync during setup of demux for 
 * play.
 */
int setupClockSync( int devNum )
{
	int rc = 0;
	uint8_t idNum;
	DeviceName ClockSyncSource;
	char devName[NDS_MAX_DEV_LENGTH];

	idNum = devNum;
	/*
	   if( (rc=ioctl( fd_dmx_clockfilter[devNum][0], 
	   DEMUX_CLOCKFILTER_ATTACH_CLOCK_SYNC, &idNum )) < 0 )
	   {
	   ERR_MSG("DEMUX_CLOCKFILTER_ATTACH_CLOCK_SYNC");
	   return rc;
	   }
	 */
	if( (rc=ioctl( fd_vid[devNum], VIDEO_DECODER_ATTACH_CLOCK_SYNC, devNum )) 
			< 0 )
	{
		ERR_MSG("VIDEO_DECODER_ATTACH_CLOCK_SYNC");
		return rc;
	}

	AudioDecoderAttachClockSync(devNum, devNum);

	sprintf(devName, "/dev/nds/demux%d/clockfilter0", devNum );
	ClockSyncSource.name = devName;
	ClockSyncSource.length=strlen(devName) + 1; /* include null character */
	if( (rc=ioctl( fd_clocksync[devNum], CLOCK_SYNC_SET_SOURCE, 
					&ClockSyncSource)) < 0 )
	{
		ERR_MSG("CLOCK_SYNC_SET_SOURCE");
		return rc;
	}
	return 0;
}

/******************************************************************************
 */
int shutdownVideoOut(void)
{
	int rc = 0;
	uint8_t zlist[BLENDER_ZLIST_SIZE];
	memset( zlist, (uint8_t)BLENDER_ZLIST_ENTRY_NULL, sizeof(zlist) );

	if ((rc=ioctl(fd_blender[0], BLENDER_SET_ZLIST, &zlist)) < 0)
	{
		printf ("*E*, ioctl(BLENDER_SET_ZLIST), errno = %d\n", errno );
		return rc ;
	}
	else
	{
		printf( "BLENDER_SET_ZLIST zeroed out \n" );
	}
	return 0;
}

// Set Video surface
int surfaceSetWindows(int source)
{
	SurfaceWindows sw = {
		{ .type = SURFACE_WINDOW_COORDINATE_TYPE_SCALAR,
			.position.x = 0,
			.position.y = 0,
			.dimension.width  = 32768, /* 100% = 1280 */
			.dimension.height = 32768  /* 100% = 720 */
		},
		{ .type = SURFACE_WINDOW_COORDINATE_TYPE_SCALAR,
			.position.x = 0,
			.position.y = 0,
			.dimension.width  = 32768, /* 100% = 1280 */
			.dimension.height = 32768  /* 100% = 720 */
		}
	};

	if (ioctl(fd_surface[VIDEO_SURFACE], SURFACE_SET_WINDOWS, &sw) < 0)
	{
		printf ("*E*, ioctl(SURFACE_SET_WINDOWS) : %s\n", errno2String());
		return -1;
	}
	return 0 ;
}

/* Configure OSD surface */
int surfaceSetOsdWindows(void)
{
	SurfaceWindows sw = {
#if (HD_720P_OUT == 1) /* HD */
		{ SURFACE_WINDOW_COORDINATE_TYPE_PIXEL, {0, 0}, {1280, 720} }, /* Input */
		{ SURFACE_WINDOW_COORDINATE_TYPE_PIXEL, {0, 0}, {1280, 720} }  /* Output */
#else /* SD */
		{ SURFACE_WINDOW_COORDINATE_TYPE_PIXEL, {0, 0}, {720, 480} },
			{ SURFACE_WINDOW_COORDINATE_TYPE_PIXEL, {0, 0}, {720, 480} }
#endif    
	};

	if (ioctl(fd_surface[OSD_SURFACE], SURFACE_SET_WINDOWS, &sw) < 0)
	{
		printf ("*E*, ioctl(SURFACE_SET_WINDOWS[OSD]) %s\n", errno2String());
		return -1;
	}
	return 0;
}

/******************************************************************************
 */
int setupSurfaceOsdConfig(void)
{
	SurfaceConfiguration    conf;

	conf.pixelFormat      = PIXEL_FORMAT_ARGB32_PACKED;
	conf.dimension.width  = GFX_WIDTH;
	conf.dimension.height = GFX_HEIGHT;

	if( ioctl(fd_surface[OSD_SURFACE], SURFACE_CONFIGURE, &conf) < 0 ) {
		printf("*E*, ioctl(SURFACE_CONFIGURE) failed %s\n", errno2String());
	}
	return 0 ;
}

/******************************************************************************
 * 13Dec05:
 *   Maintain this Zlist ordering until zorder isue is resolved
 *  (via use of blender_caps.h, surface.c::graphic_update_blender_zlist() fix, etc.
 */
int setupBlender(
		int mode )  /* 0/Video only, 1/Video+OSD[2], ... */
{
	uint8_t zlist[BLENDER_ZLIST_SIZE];

	/* Back to front Z order */
	memset(zlist, (uint8_t)BLENDER_ZLIST_ENTRY_NULL, sizeof(zlist));
	switch( mode ) {
		case STILL_SURFACE:
			//zlist[0] = ;
			zlist[1] = STILL_SURFACE;
			zlist[2] = VIDEO_SURFACE;
			printf( "BLENDER_SET_ZLIST( iFrame, Video )\n" );
			break;
		case VIDEO_SURFACE :
			//zlist[0] = 
			zlist[1] = VIDEO_SURFACE ;
			printf( "BLENDER_SET_ZLIST( Video )\n" );
			break ;
		case OSD_SURFACE :
			zlist[0] = STILL_SURFACE;
			zlist[1] = VIDEO_SURFACE ;
			zlist[2] = OSD_SURFACE ;
			printf( "BLENDER_SET_ZLIST( iFrame, Video, Osd )\n" );
			break ;
		default:
			printf( "BLENDER_SET_ZLIST( -none- )\n" );
			break ;
	}    
	if( ioctl(fd_blender[0], BLENDER_SET_ZLIST, zlist) < 0 ) {
		printf( "*E*, ioctl(BLENDER_SET_ZLIST) failed: %s\n", errno2String() );
		return -1 ;
	}
	return 0 ;
}

/******************************************************************************
 */
int setupVideoDecoder(int decId, int channel)
{
	int rVal = 0;
	int temp1;
	VideoDecoderConfiguration vidConfig;

	vidConfig.source        = 0; /* DEMUX */
	vidConfig.streamFormat  = STREAM_FORMAT_MPEG_PES; /* MPEG PES */
	vidConfig.encodedFormat = channelTuningInfo[channel].vidType;
	vidConfig.streamId      = 255; /* Ignore */  

	rVal = ioctl(fd_vid[decId], VIDEO_DECODER_CONFIGURE, &vidConfig);
	if (rVal < 0)
	{
		printf("*E*, failed VIDEO_DECODER_CONFIGURE ioctl call : %s\n", errno2String());
		return -1;
	}

	temp1 = VIDEO_DECODER_SKIP_AUTO; 

	rVal = ioctl(fd_vid[decId], VIDEO_DECODER_SET_DECODING_MODE, temp1);
	if (rVal < 0)
	{
		printf("*E*, failed VIDEO_DECODER_SET_DECODING_MODE ioctl call : %s\n", errno2String());
	}

	temp1 = 1000; /* Normal Speed */

	rVal = ioctl(fd_vid[decId], VIDEO_DECODER_SET_DISPLAY_SPEED, temp1);
	if (rVal < 0)
	{
		printf("*E*, failed VIDEO_DECODER_SET_DISPLAY_SPEED ioctl call : %s\n", errno2String());
		return -1;
	}

	videoDecoderConfigured[decId] = true;

	printf("Attaching the Video Decoder to the CLOCK SYNC device\n\n");

	temp1 = 0;  

	return rVal;
}

/******************************************************************************
 */
int setupSpdif(void)
{
	{
		SPDIFAttachments att = {0, 0} ;
		if( 0 > ioctl (fd_spdif[0], SPDIF_FORMATTER_ATTACH, &att )) 
		{
			printf ("\n*E* SPDIF_FORMATTER_ATTACH errno %d (%s)\n", errno, errno2String() );
			return -1;
		}   
		printf( "\nSPDIF_FORMATTER_ATTACH OK\n" );
	}
	{   // Attached
		SPDIFAudioConfiguration acf = {
			DIGITAL_AUDIO_MODE_IEC60958, // or 61937
			0                            // decoder
		} ;
		if( 0 > ioctl (fd_spdif[0], SPDIF_FORMATTER_SET_AUDIO_MODE, &acf )) 
		{
			printf ("\n*E* SPDIF_FORMATTER_SET_AUDIO_MODE errno %d (%s)\n", 
					errno, errno2String());
			return -1;
		}   
		printf( "\nSPDIF_FORMATTER_SET_AUDIO_MODE OK\n" );
	}
	{   // Configured
		int unMute = 0 ;
		if( 0 > ioctl (fd_spdif[0], SPDIF_FORMATTER_MUTE_CONTROL, unMute )) 
		{
			printf ("\n*E* SPDIF_FORMATTER_MUTE_CONTROL errno %d (%s)\n", 
					errno, errno2String());
			return -1;
		}   
		printf( "\nSPDIF_FORMATTER_MUTE_CONTROL OK\n" );
	}
	return 0 ;  
}

void setupSmartCardReaders()
{
	int i;
	int rVal;
	int presence;

	for( i=0; i<NUM_SCREADER_DEVICES; i++ )
	{
		rVal = ioctl(fd_screader[i], SCREADER_CONFIGURE , 0 );
		if( rVal != 0 )
		{
			printf ("\n*E* SCREADER_CONFIGURE errno %d (%s)\n", 
					errno, errno2String());
			return;
		}

		rVal = ioctl(fd_screader[i], SCREADER_CHECK_CARD_PRESENCE, &presence );
		if( rVal != 0 )
		{
			printf ("\n*E* SCREADER_CHECK_CARD_PRESENCE errno %d (%s)\n", 
					errno, errno2String());
			return;
		}

		printf("Card %d insertion state: %d\n", i, presence);
	}
	return;
}

/* Specail debug funciton embedded into
 *	unused SCART device
 */
void dumpHeap( void )
{
	printf( "\n" );
	ioctl( fd_scart[0], SCART_GET_EVENTS, NULL );
	printf( "\n" );
}

/******************************************************************************
 * UTILITIES
 *****************************************************************************/
/******************************************************************************
 */
int frontEndTune(int demuxId, int channelIndex)
{

	int rVal = 0;
	uint32_t events;
	uint32_t uparam;
	TunerTune tTune;
	LNBConfiguration lnbConfig;
	struct pollfd tPoll;

	if (channelTuningInfo[channelIndex].modulation == QAM_64_MODULATION)
	{

		if (demuxSetTsChannel(demuxId, TUNER_VSB_TYPE) != 0)
		{
			printf("demux 1 ts channel setup failed\n");
		}
		currentTuner = TUNER_VSB_TYPE;

		/* This is to tune to the qam64 */
		tTune.mode = TUNER_MODE_CAB_ANNEX_B;
		tTune.u.cable.modulation.qam = TUNER_MODULATION_64_QAM;
		tTune.u.cable.frequency = channelTuningInfo[channelIndex].frequency;
		tTune.u.cable.symbolRate = channelTuningInfo[channelIndex].symbolRate;
		tTune.u.cable.inversion = TUNER_INVERSION_AUTO;
	}
	else if (channelTuningInfo[channelIndex].modulation == ATSC_MODULATION)
	{

		if (demuxSetTsChannel(demuxId, TUNER_VSB_TYPE) != 0)
		{
			printf("demux 1 ts channel setup failed\n");
		}
		currentTuner = TUNER_VSB_TYPE;

		/* This is to tune to ATSC offair channel */
		tTune.mode = TUNER_MODE_CAB_ANNEX_D;
		tTune.u.cable.modulation.vsb = TUNER_MODULATION_8VSB;
		tTune.u.cable.frequency  = channelTuningInfo[channelIndex].frequency;
		tTune.u.cable.symbolRate = channelTuningInfo[channelIndex].symbolRate;
		tTune.u.cable.inversion = TUNER_INVERSION_AUTO;
	}
	else if (channelTuningInfo[channelIndex].modulation == QPSK_MODULATION)
	{

		if (demuxSetTsChannel(demuxId, TUNER_SDS_TYPE) != 0)
		{
			printf("demux 1 ts channel setup failed\n");
		}
		currentTuner = TUNER_SDS_TYPE;

		/* This is to tune to DVB EchoStar channel */
		tTune.mode = TUNER_MODE_SAT_DVB_S;
		tTune.u.DVBS.inversion = TUNER_INVERSION_AUTO;
		//        tTune.u.DVBS.rollOff = TUNER_ROLL_OFF_AUTO;
		//        tTune.u.DVBS.modulation.psk = TUNER_MODULATION_QPSK;
		tTune.u.DVBS.frequency = channelTuningInfo[channelIndex].frequency;
		tTune.u.DVBS.symbolRate = channelTuningInfo[channelIndex].symbolRate;
		tTune.u.DVBS.fec = TUNER_FEC_AUTO;


		rVal = ioctl(fd_fe[currentTuner], TUNER_ATTACH_LNB, (uint8_t)TUNER_SDS_TYPE);
		if (rVal < 0)
		{
			printf("*E*, failed TUNER_ATTACH_LNB ioctl call : %s\n", errno2String());
		}

		lnbConfig.polarisation = LNB_POLARISATION_RHCP;
		lnbConfig.band = LNB_BAND_NONE;
		rVal = ioctl(fd_lnb[TUNER_SDS_TYPE], LNB_CONFIGURE, &lnbConfig);
		if (rVal < 0)
		{
			printf("*E*, failed LNB_CONFIGURE ioctl call : %s\n", errno2String());
		}
	}



	rVal = ioctl(fd_fe[currentTuner], TUNER_TUNE, &tTune);
	if (rVal < 0)
	{
		printf("*E*, failed TUNER_TUNE ioctl call : %s\n", errno2String());
	}

#if 1
	printf("Subscribe for Tuner Lock Event\n");
	uparam = (TUNER_EVENT_CARRIER_LOCKED|TUNER_EVENT_DEMOD_LOCKED|TUNER_EVENT_SYNC_LOCKED);
	rVal = ioctl(fd_fe[currentTuner], TUNER_SUBSCRIBE_EVENTS, (int)uparam);
	if (rVal < 0)
	{
		printf("*E*, failed TUNER_SUBSCRIBE_EVENTS ioctl call : %s\n", errno2String());
	}

	printf("Waiting up to 5 seconds for tuner lock\n");
	tPoll.fd = fd_fe[currentTuner];
	tPoll.events = POLLPRI ; // not POLLIN | POLLPRI; // Inkyo
	tPoll.revents = 0x00;

	rVal = poll(&tPoll, 1, 5000);
#endif

	if (rVal == 0)
	{
		printf("*E*, poll timed out\n");
	}
	else
	{
		rVal = ioctl(fd_fe[currentTuner], TUNER_GET_EVENTS, &events);
		if (rVal < 0)
		{
			printf("*E*, failed TUNER_GET_EVENTS ioctl call : %s\n", errno2String());
		}
		else
		{
			printf("SUCCESS: EVENTS = 0x%x\n", events);
		}
	}

	return currentTuner;
}


/******************************************************************************
 */
int startDemux(int demuxNum)
{
	int                     rVal = 0;

	printf("Starting demux...\n");
	/* start the  first elementary stream filter */
	rVal = ioctl(fd_dmx_esfilter[demuxNum][0], DEMUX_START);
	if (rVal < 0)
	{
		printf("*E*, failed DEMUX_START ioctl call : %s\n", errno2String());
	}

	/* audio decoder not implemented yet */
	/* start the second elementary stream filter */
	rVal = ioctl(fd_dmx_esfilter[demuxNum][1], DEMUX_START);
	if (rVal < 0)
	{
		printf("*E*, failed DEMUX_START ioctl call : %s\n", errno2String());
	}

	/* start the  clock filter */
	rVal = ioctl(fd_dmx_clockfilter[demuxNum][0], DEMUX_START);
	if (rVal < 0)
	{
		printf("*E*, failed DEMUX_START Clockfilter ioctl call : %s\n", errno2String());
	}

	return 0;
}

/******************************************************************************
 */
void spdifMute(void)
{   // Configured
	uint unMute = getInt("SPDIF mute", 0, 0, 1 );

	if( 0 > ioctl (fd_spdif[0], SPDIF_FORMATTER_MUTE_CONTROL, unMute )) 
	{
		printf ("\n*E* SPDIF_FORMATTER_MUTE_CONTROL errno %d (%s)\n", 
				errno, errno2String());
		return ;
	}   
	printf( "\nSPDIF_FORMATTER_MUTE_CONTROL OK\n" );
}

/******************************************************************************
 */
int startDecoders(int decId)
{
	if (videoDecoderConfigured[decId]) {
		if( 0 > ioctl(fd_vid[decId], VIDEO_DECODER_START, 0 )) {
			printf("*E*, DECID(%d) ioctl(VIDEO_DECODER_START) errno=%d\n", decId, errno );
			return -1;
		}
	}

	AudioDecoderStart(decId);

	return 0;
}

int startVideoDecoder(int decId)
{
	if (videoDecoderConfigured[decId]) {
		if ( 0 > ioctl(fd_vid[decId], VIDEO_DECODER_START, 0 )) {
			printf("*E*, ioctl(VIDEO_DECODER_START) errno=%d\n", errno );
			return -1;
		}
	}            
	return 0;
}

/******************************************************************************
 */
int stopRemux(int demuxNum) 
{ 
	int rVal;

	rVal = ioctl(fd_dmx_remux[demuxNum][0], DEMUX_STOP, 0 );
	if( rVal < 0 )
	{ 
		printf("*E*, ioctl(DEMUX_STOP) errno=%d\n", errno ); 
		return rVal; 
	}
	rVal = ioctl(fd_dmx_remux[demuxNum][0], DEMUX_REMUX_RESET, 0 );
	if( rVal < 0 )
	{ 
		printf("*E*, ioctl(DEMUX_REMUX_RESET) errno=%d\n", errno ); 
		return rVal; 
	}
	return 0; 
} 

/******************************************************************************
 */
int stopDecoders(int decId)
{
	int rVal = 0;

	if (videoDecoderConfigured[decId])
	{
		rVal = ioctl(fd_vid[decId], VIDEO_DECODER_STOP, 0);
		if (rVal < 0)
		{
			printf("*E*, failed VIDEO_DECODER_STOP ioctl; errno=%d\n", errno);
			return -1;
		}
	}

	AudioDecoderStop(decId);

	return 0;
}


/******************************************************************************
 */
int stopDemux(int demuxNum)
{
	int rVal;

	rVal = ioctl(fd_dmx_esfilter[demuxNum][0], DEMUX_STOP);
	if (rVal < 0)
	{
		printf("*E*, failed DEMUX_STOP ioctl call : %s\n", errno2String());
	}


	/* audio decoder not implemented yet */
	rVal = ioctl(fd_dmx_esfilter[demuxNum][1], DEMUX_STOP);
	if (rVal < 0)
	{
		printf("*E*, failed DEMUX_STOP ioctl call : %s\n", errno2String());
	}
	else
	{
		printf("SUCCESS: DEMUX_STOP complete\n");
	}

	rVal = ioctl(fd_dmx_clockfilter[demuxNum][0], DEMUX_STOP);
	if (rVal < 0)
	{
		printf("*E*, failed DEMUX_STOP Clockfilter ioctl call : %s\n", errno2String());
	}
	else
	{
		printf("SUCCESS: DEMUX_STOP complete\n");
	}

	return 0;
}

int demuxSetTsChannel( int demuxNum, int channelNum )
{
	DeviceName  tschannelDeviceName;
	int         rVal;
	char nameString[NDS_MAX_DEV_LENGTH];
	static char tschannelNames[3][NDS_MAX_DEV_LENGTH] = 
	{"/dev/nds/tuner0", "/dev/nds/tuner1", "chunkinput0"};
	if( frontEndAttachments[demuxNum] != channelNum )
	{
		printf("Setting up TS CHANNEL Channel Num: %d demux Num: %d\n",
				channelNum, demuxNum);
		if( channelNum == 2 )
		{
			sprintf(nameString, "/dev/nds/demux%d/%s", demuxNum, 
					tschannelNames[2]);
		}
		else
		{
			strcpy(nameString, tschannelNames[channelNum]);
		}
		tschannelDeviceName.name = nameString;
		tschannelDeviceName.length = strlen(nameString)+1;
		rVal = ioctl(fd_dmx_tschannel[demuxNum][0], DEMUX_ATTACH_SOURCE, 
				&tschannelDeviceName);
		if (rVal < 0)
		{
			ERR_MSG("fd_dmx_tschannel DEMUX_ATTACH_SOURCE");
			return rVal;
		}
		frontEndAttachments[demuxNum] = channelNum;
	}
	return 0;
}

/******************************************************************************
 */
void setPids( int demuxNum, int video, int audio, int pcr )
{
	uint8_t  clockfilterPid;
	int rVal;

	/* audio pid */
	rVal = ioctl(fd_dmx_tpidfilter[demuxNum][TPID_AUDIO_INDEX], 
			DEMUX_TPIDFILTER_SET_TPID, &audio);
	if (rVal < 0)
	{
		printf("*E*, failed DEMUX_TPIDFILTER_SET_TPID ioctl call : %s\n", errno2String());
	}

	/* set the video pid */
	rVal = ioctl(fd_dmx_tpidfilter[demuxNum][TPID_VIDEO_INDEX], 
			DEMUX_TPIDFILTER_SET_TPID, &video);
	if (rVal < 0)
	{
		printf("*E*, failed DEMUX_TPIDFILTER_SET_TPID ioctl call : %s\n", errno2String());
	}

	/* pcr < 0 means set up for playback */
	if( pcr < 0 )
	{
		return;
	}
	/* pcr pid */
	if (pcr != video)
	{
		rVal = ioctl(fd_dmx_tpidfilter[demuxNum][TPID_PCR_INDEX], 
				DEMUX_TPIDFILTER_SET_TPID, &pcr);
		if (rVal < 0)
		{
			printf("*E*, failed DEMUX_TPIDFILTER_SET_TPID ioctl call : %s\n", errno2String());
		}
		clockfilterPid = 2;
	}
	else
	{
		clockfilterPid = 0;
	}


	if( fd_dmx_clockfilter[demuxNum][0] > 0 )
	{
		rVal = ioctl(fd_dmx_clockfilter[demuxNum][0], DEMUX_STOP);
		if (rVal < 0)
		{
			printf("*E*, failed fd_dmx_clockfilter[0] DEMUX_STOP  ioctl"
					" call : %s\n", errno2String());
		}

		rVal = ioctl(fd_dmx_clockfilter[demuxNum][0], 
				DEMUX_ATTACH_TPIDFILTER, &clockfilterPid);
		if (rVal < 0)
		{
			printf("*E*, failed fd_dmx_clockfilter[0] DEMUX_ATTACH_TPIDFILTER"
					"  ioctl call : %s\n", errno2String());
		}

		rVal = ioctl(fd_dmx_clockfilter[demuxNum][0], DEMUX_START);
		if (rVal < 0)
		{
			printf("*E*, failed DEMUX_START Clockfilter ioctl call : %s\n", errno2String());
		}
	}

	/* Store the AV, PCR PID set in the demux for later reference */
	vidPidList[demuxNum] = video;
	audPidList[demuxNum] = audio;
	pcrPidList[demuxNum] = pcr;
}

/******************************************************************************
 */
void tuneAndSetPids(int frontEnd, int demuxNum, int decId, int channel)
{

	int frontend;

	frontend  = frontEndTune(demuxNum, channel);


#if 0
	if( demuxSetTsChannel( demuxNum, frontEnd ) != 0 )
	{
		printf("demuxSetTsChannel failed\n");
	}
#endif    

	setPids( demuxNum,  channelTuningInfo[channel].videoPid,
			channelTuningInfo[channel].audioPid,
			channelTuningInfo[channel].pcrPid );
}

/******************************************************************************
 */
static void * recordThread(void * arg)
{
	RecordTaskParams    *pParams;
	struct pollfd       tPoll;
	int                 retval = 0;
	DemuxBufferChunk    bufferChunk;
	size_t              highThreshold;
	uint8_t             *mmapPtr;
	int                 eventMask;
	int                 events;
	size_t              numBytes;

	pParams = arg;

	mmapPtr = (uint8_t*)mmap(0, OUTPUT_BUFFER_SIZE, PROT_READ, MAP_SHARED|MAP_LOCKED, 
			fd_dmx_output[pParams->demuxNum][0], 0);

	highThreshold = OUTPUT_BUFFER_SIZE / 2; 
	ioctl(fd_dmx_output[pParams->demuxNum][0], DEMUX_SET_HIGH_THRESHOLD, 
			&highThreshold);
	eventMask = DEMUX_EVENT_DATA_DISCARDED | DEMUX_EVENT_HIGH_THRESHOLD_CROSSED;
	ioctl(fd_dmx_output[pParams->demuxNum][0], DEMUX_SUBSCRIBE_EVENTS, 
			eventMask);

	write( pParams->fd_outfile, &pParams->channelIndex, sizeof(pParams->channelIndex));

	tPoll.fd = fd_dmx_output[pParams->demuxNum][0];
	tPoll.events = POLLPRI;
	tPoll.revents = 0x00;

	ioctl(fd_dmx_remux[pParams->demuxNum][0], DEMUX_REMUX_CONFIGURE, DEMUX_REMUX_MODE_NORMAL );
	ioctl(fd_dmx_remux[pParams->demuxNum][0], DEMUX_REMUX_ADD_TPID,
			&channelTuningInfo[pParams->channelIndex].videoPid);
	ioctl(fd_dmx_remux[pParams->demuxNum][0], DEMUX_REMUX_ADD_TPID,
			&channelTuningInfo[pParams->channelIndex].audioPid);
	if( channelTuningInfo[pParams->channelIndex].pcrPid != 
			channelTuningInfo[pParams->channelIndex].videoPid )
	{
		ioctl(fd_dmx_remux[pParams->demuxNum][0], DEMUX_REMUX_ADD_TPID,
				&channelTuningInfo[pParams->channelIndex].pcrPid);
	}
	ioctl(fd_dmx_remux[pParams->demuxNum][0], DEMUX_START, 0 );
	do
	{
		poll(&tPoll, 1, 10000);
		ioctl(fd_dmx_output[pParams->demuxNum][0], DEMUX_GET_EVENTS, &events);
		if (events & DEMUX_EVENT_DATA_DISCARDED)
		{
			printf("ch%d: DATA DISCARDED !!!\n", pParams->channelIndex);
		}

		ioctl(fd_dmx_output[pParams->demuxNum][0], DEMUX_OUTPUT_NEXT_CHUNK, 
				&bufferChunk);

		printf("DMX OUTPUT: BUFFERCHUNK: L = %8d LA = %8d THRESH = %8d\n", 
				bufferChunk.length, bufferChunk.lengthAux, highThreshold);

		if (bufferChunk.length + bufferChunk.lengthAux >= highThreshold)
		{
			write(pParams->fd_outfile, mmapPtr + bufferChunk.offset, 
					bufferChunk.length );

			if (bufferChunk.lengthAux != 0)
			{
				write(pParams->fd_outfile, mmapPtr, bufferChunk.lengthAux);
			}

			numBytes = bufferChunk.length + bufferChunk.lengthAux;
			ioctl(fd_dmx_output[pParams->demuxNum][0], DEMUX_OUTPUT_RELEASE_CHUNK, &numBytes);
		}

	} while (sem_trywait(&pParams->stopSem) != 0);
	ioctl(fd_dmx_remux[pParams->demuxNum][0], DEMUX_STOP, 0 );
	ioctl(fd_dmx_remux[pParams->demuxNum][0], DEMUX_REMUX_RESET, 0 );

	munmap(mmapPtr, OUTPUT_BUFFER_SIZE);

	sem_post(&pParams->doneSem);

	pthread_exit(&retval);
}

/******************************************************************************
 */
#define VIDEO_DECODER_MODE_SWITCH
static void * playbackThread( void * arg)
{
	PlaybackTaskParams  *pParams;
	int                 retval = 0;
	uint8_t             *mmapPtr;
	DemuxChunkReady     bufferChunk;
	uint32_t            eventMask;
	uint32_t            events;
	int                 chunkLen;
	uint8_t             *chunkPtr;
	int                 size;
	int                 lastSize;
	int                 chunkIndex;
	struct pollfd       tPoll;
	uint32_t            recordedChannelIndex;
	uint32_t            chunkId;
	int                 temp1;
	VideoDecoderConfiguration   vidConfig;
	char                csConnString[NDS_MAX_DEV_LENGTH];
	DeviceName          csConnName;

	pParams = arg;

	/* read out the index of the channel that was recorded */
	read( pParams->fd_infile, &recordedChannelIndex, sizeof( recordedChannelIndex) ); 
	printf("play back channel %d\n", recordedChannelIndex);

	stopDemux(pParams->demuxNum);

	stopDecoders(0);

	AudioDecoderConfig_Playback(0, channelTuningInfo[recordedChannelIndex].audType);

	/* attach the tschannel to the input0 */
	if( (retval = demuxSetTsChannel( pParams->demuxNum, 2) ) != 0 )
	{
		printf("playback: demux couldn't attach to input0!\n");
		goto exit;
	}

	/* stop the clockfilter */
	/*    if( ( retval = ioctl(fd_dmx_clockfilter[pParams->demuxNum][0], 
		  DEMUX_STOP, &csConnName) ) < 0 )
		  {
		  ERR_MSG("DEMUX_STOP clockfilter");
		  goto exit;
		  }
	 */

	/* set up our PIDs to play back */
	setPids( pParams->demuxNum, channelTuningInfo[recordedChannelIndex].videoPid,
			channelTuningInfo[recordedChannelIndex].audioPid,
			-1 );

	/* set clock sync master to video */
	sprintf(csConnString, "/dev/nds/videodecoder%d", pParams->demuxNum);
	csConnName.name = csConnString;
	csConnName.length = strlen(csConnString) + 1;
	if( ( retval = ioctl(fd_clocksync[pParams->demuxNum], CLOCK_SYNC_SET_SOURCE,
					&csConnName) ) < 0 )
	{
		ERR_MSG("CLOCK_SYNC_SET_SOURCE");
		goto exit;
	}

	/* reconfigure decoders */
	vidConfig.source = 1; /* MEMORY */
	vidConfig.streamFormat = STREAM_FORMAT_MPEG_PES;
	vidConfig.encodedFormat = channelTuningInfo[recordedChannelIndex].vidType;
	vidConfig.streamId = 255; /* Ignore */
	retval = ioctl(fd_vid[0], VIDEO_DECODER_CONFIGURE, &vidConfig);
	if (retval < 0)
	{
		ERR_MSG("VIDEO_DECODER_CONFIGURE");
		goto exit;
	}

	if (playbackSpeed == 1000)
	{
		startDecoders(0);
	}
	else
	{
		startVideoDecoder(0);
	}

	retval = ioctl(fd_vid[0], VIDEO_DECODER_SET_DISPLAY_SPEED, playbackSpeed);
	if (retval < 0)
	{
		ERR_MSG("VIDEO_DECODER_SET_DISPLAY_SPEED");
		goto exit;
	}	

	startDemux(pParams->demuxNum);


	mmapPtr = (uint8_t*)mmap(0, CHUNKINPUT_BUFFER_SIZE, PROT_WRITE, 
			MAP_SHARED|MAP_LOCKED, fd_dmx_chunkinput[pParams->demuxNum][0], 0);

	eventMask = DEMUX_EVENT_CHUNK_QUEUE_EMPTY | DEMUX_EVENT_CHUNK_COMPLETED;
	retval = ioctl(fd_dmx_chunkinput[pParams->demuxNum][0], 
			DEMUX_SUBSCRIBE_EVENTS, eventMask);
	if (retval < 0)
	{
		ERR_MSG("DEMUX_SUBSCRIBE_EVENTS");
		munmap(mmapPtr, CHUNKINPUT_BUFFER_SIZE);
		goto exit;
	}

	/* choose a chunk length such that some chunks might overflow the buffer */
	chunkLen = CHUNKINPUT_BUFFER_SIZE / 4;
	/* a chunk length that sometimes overflows the internal 7411 register */
	//    chunkLen = 0x280000;
	chunkPtr = mmapPtr;
	size = read( pParams->fd_infile, chunkPtr, chunkLen);
	lastSize = size;
	chunkIndex = 0;
	chunkId = 0;
	while(1)
	{
		retval = 0;
		/* push in chunks until we can't push any more or we're out of data */
		//        printf("last event: %d\n", chunkId);
		while ( chunkIndex < chunkId + 3 && lastSize != 0 )
		{
			bufferChunk.ptr = chunkPtr;
			bufferChunk.length = lastSize;
			bufferChunk.chunkID = chunkIndex;
			//            printf("chunk%d: %x/%x\n", chunkIndex, chunkPtr, lastSize);
			retval = ioctl(fd_dmx_chunkinput[pParams->demuxNum][0], 
					DEMUX_CHUNKINPUT_CHUNK_READY, &bufferChunk);
			if( retval == 0 )
			{
				chunkPtr += chunkLen;
				if( chunkPtr + chunkLen > mmapPtr + CHUNKINPUT_BUFFER_SIZE )
				{
					chunkPtr = mmapPtr;
				}
				chunkIndex++;
				if( size > 0 )
				{
					size = read( pParams->fd_infile, chunkPtr, chunkLen);
					if (size < 0 )
					{
						printf("read error!\n");
						break;
					}
					else
					{
						//printf("read %x bytes\n", size);
						lastSize = size;
					}
				}
			}
		};

		if( size < 0 )
		{
			break;
		}

		tPoll.fd = fd_dmx_chunkinput[pParams->demuxNum][0];
		tPoll.events = POLLPRI;
		tPoll.revents = 0x00;
		retval = poll(&tPoll, 1, 5000);

		retval = ioctl(fd_dmx_chunkinput[pParams->demuxNum][0], 
				DEMUX_INPUT_GET_STATUS, &chunkId);

		retval = ioctl(fd_dmx_chunkinput[pParams->demuxNum][0], 
				DEMUX_GET_EVENTS, &events);

		if (lastSize == 0)
		{
			printf("chunk queue is now empty, exiting\n");
			break;
		}
	}
	close(pParams->fd_infile);

	/* wait for the chunk input queue to go empty */
	eventMask = DEMUX_EVENT_CHUNK_QUEUE_EMPTY;
	retval = ioctl(fd_dmx_chunkinput[pParams->demuxNum][0], 
			DEMUX_SUBSCRIBE_EVENTS, eventMask);	
	tPoll.fd = fd_dmx_chunkinput[pParams->demuxNum][0];
	tPoll.events = POLLPRI;
	tPoll.revents = 0x00;
	retval = poll(&tPoll, 1, 5000);	

	retval = munmap(mmapPtr, CHUNKINPUT_BUFFER_SIZE);
	if( retval != 0 )
	{
		printf("*E*, failed unmap chunkinput, errno=%d\n", errno);
	}

	temp1 = 1000; /* 1x Speed */
	retval = ioctl(fd_vid[0], VIDEO_DECODER_SET_DISPLAY_SPEED, temp1);
	if (retval < 0)
	{
		ERR_MSG("VIDEO_DECODER_SET_DISPLAY_SPEED");
		goto exit;
	}
#if defined(VIDEO_DECODER_MODE_SWITCH)
	/* return to live video mode */
	stopDecoders(0);

	vidConfig.source = 0; /* DEMUX */
	vidConfig.streamFormat = STREAM_FORMAT_MPEG_PES;
	vidConfig.encodedFormat = channelTuningInfo[currentChannelIndex].vidType;
	vidConfig.streamId = 255; /* Ignore */  
	retval = ioctl(fd_vid[0], VIDEO_DECODER_CONFIGURE, &vidConfig);
	if (retval < 0)
	{
		ERR_MSG("VIDEO_DECODER_CONFIGURE");
		goto exit;
	}
	AudioDecoderConfig_LivePlay(0, 
			channelTuningInfo[currentChannelIndex].audType);

	/* set clock sync master back to clockfilter */
	sprintf(csConnString, "/dev/nds/demux%d/clockfilter0", pParams->demuxNum);
	csConnName.name = csConnString;
	csConnName.length = strlen(csConnString) + 1;
	if( ( retval = ioctl(fd_clocksync[pParams->demuxNum], CLOCK_SYNC_SET_SOURCE,
					&csConnName) ) < 0 )
	{
		ERR_MSG("CLOCK_SYNC_SET_SOURCE");
		sem_post(&pParams->doneSem);
		pthread_exit(&retval);
	}

	/* restart the clockfilter */
	/*    if( ( retval = ioctl(fd_dmx_clockfilter[pParams->demuxNum][0], 
		  DEMUX_STOP, &csConnName) ) < 0 )
		  {
		  ERR_MSG("DEMUX_STOP clockfilter");
		  goto exit;
		  }
	 */
	startDecoders(0);
#endif
exit: 
	sem_post(&pParams->doneSem);
	pthread_exit(&retval);
}



/******************************************************************************
 */
static void * stepThread( void * arg)
{
	PlaybackTaskParams  *pParams;
	int                 retval = 0;
	uint8_t             *mmapPtr;
	DemuxChunkReady     bufferChunk;
	uint32_t            eventMask;
	int                 chunkLen;
	uint8_t             *chunkPtr;
	int                 size;
	int                 lastSize;
	int                 chunkIndex;
	uint32_t            recordedChannelIndex;
	uint32_t            chunkId;
	int                 temp1;
	VideoDecoderConfiguration   vidConfig;
	char                csConnString[NDS_MAX_DEV_LENGTH];
	DeviceName          csConnName;
	int                 i;
	struct timespec     sleeptime;

	sleeptime.tv_sec = 1;
	sleeptime.tv_nsec = 0; 

	pParams = arg;

	/* read out the index of the channel that was recorded */
	read(pParams->fd_infile, &recordedChannelIndex, sizeof( recordedChannelIndex) ); 
	printf("play back channel %d\n", recordedChannelIndex);

	/* attach the tschannel to the input0 */
	if ((retval = demuxSetTsChannel(pParams->demuxNum, 2) ) != 0 )
	{
		printf("playback: demux couldn't attach to input0!\n");
		goto exit;
	}

	stopDecoders(0);

	/* set up our PIDs to play back */
	setPids(pParams->demuxNum, channelTuningInfo[recordedChannelIndex].videoPid,
			channelTuningInfo[recordedChannelIndex].audioPid, -1);

	/* set clock sync master to video */
	sprintf(csConnString, "/dev/nds/videodecoder%d", pParams->demuxNum);
	csConnName.name = csConnString;
	csConnName.length = strlen(csConnString) + 1;
	if( ( retval = ioctl(fd_clocksync[pParams->demuxNum], CLOCK_SYNC_SET_SOURCE,
					&csConnName) ) < 0 )
	{
		ERR_MSG("CLOCK_SYNC_SET_SOURCE");
		goto exit;
	}               

	/* set video decoder to play back */
	vidConfig.source = 1; /* MEMORY */
	vidConfig.streamFormat = STREAM_FORMAT_MPEG_PES; 
	vidConfig.encodedFormat = channelTuningInfo[recordedChannelIndex].vidType; /* MPEG 2*/
	vidConfig.streamId = 255; /* Ignore */  
	retval = ioctl(fd_vid[0], VIDEO_DECODER_CONFIGURE, &vidConfig);
	if (retval < 0)
	{
		printf("*E*, failed VIDEO_DECODER_CONFIGURE ioctl call rVal=%d\n", retval);
		goto exit;
	}

	mmapPtr = (uint8_t*)mmap(0, CHUNKINPUT_BUFFER_SIZE, PROT_WRITE, 
			MAP_SHARED|MAP_LOCKED, fd_dmx_chunkinput[pParams->demuxNum][0], 0);

	eventMask = DEMUX_EVENT_CHUNK_QUEUE_EMPTY | DEMUX_EVENT_CHUNK_COMPLETED;
	retval = ioctl(fd_dmx_chunkinput[pParams->demuxNum][0], 
			DEMUX_SUBSCRIBE_EVENTS, eventMask);
	if (retval < 0)
	{
		printf("*E*, playThread DEMUX_SUBSCRIBE_EVENTS ioctl call rVal=%d\n", retval);
		munmap(mmapPtr, CHUNKINPUT_BUFFER_SIZE);
		goto exit;
	}

	/* choose a chunk length such that some chunks might overflow the buffer */
	chunkLen = CHUNKINPUT_BUFFER_SIZE / 2;
	chunkPtr = mmapPtr;
	size = read( pParams->fd_infile, chunkPtr, chunkLen);
	lastSize = size;
	chunkIndex = 0;
	chunkId = 0;

	for(i = 0; i < 10; i++)
	{
		retval = 0;

		/* feed a large chunk */

		bufferChunk.ptr = chunkPtr;
		bufferChunk.length = lastSize;
		bufferChunk.chunkID = chunkIndex;
		retval = ioctl(fd_dmx_chunkinput[pParams->demuxNum][0], 
				DEMUX_CHUNKINPUT_CHUNK_READY, &bufferChunk);

		if (retval == 0)
		{
			chunkPtr += chunkLen;
			if (chunkPtr + chunkLen > mmapPtr + CHUNKINPUT_BUFFER_SIZE)
			{
				chunkPtr = mmapPtr;
			}
			chunkIndex++;

			if (size > 0)
			{
				size = read( pParams->fd_infile, chunkPtr, chunkLen);
				if (size < 0)
				{
					printf("read error!\n");
				}
				else
				{
					//printf("read %x bytes\n", size);
					lastSize = size;
				}
			}
		}

		getAVBuf(0);
		printf("VIDEO_DECODER_STEP\n");
		ioctl(fd_vid[0], VIDEO_DECODER_STEP, VIDEO_DECODER_NEXT_I_FRAME);
		sleep(1);
	}

	close(pParams->fd_infile);

	nanosleep(&sleeptime, 0);

	retval = munmap(mmapPtr, CHUNKINPUT_BUFFER_SIZE);
	if( retval != 0 )
	{
		printf("*E*, failed unmap chunkinput, errno=%d\n", errno);
	}

	temp1 = 1000; /* 1x Speed */
	retval = ioctl(fd_vid[0], VIDEO_DECODER_SET_DISPLAY_SPEED, temp1);
	if (retval < 0)
	{
		printf("*E*, failed VIDEO_DECODER_SET_DISPLAY_SPEED ioctl call retval=%d\n", retval);
		goto exit;
	}

	/* return to live video mode */
	vidConfig.source = 0; /* DEMUX */
	vidConfig.streamFormat = STREAM_FORMAT_MPEG_PES; 
	vidConfig.encodedFormat = channelTuningInfo[currentChannelIndex].vidType;
	vidConfig.streamId = 255; /* Ignore */  
	retval = ioctl(fd_vid[0], VIDEO_DECODER_CONFIGURE, &vidConfig);
	if (retval < 0)
	{
		printf("*E*, failed VIDEO_DECODER_CONFIGURE ioctl call rVal=%d\n", retval);
		goto exit;
	}

	/* set clock sync master back to clockfilter */
	sprintf(csConnString, "/dev/nds/demux%d/clockfilter0", pParams->demuxNum);
	csConnName.name = csConnString;
	csConnName.length = strlen(csConnString) + 1;
	if( ( retval = ioctl(fd_clocksync[pParams->demuxNum], CLOCK_SYNC_SET_SOURCE,
					&csConnName) ) < 0 )
	{
		ERR_MSG("CLOCK_SYNC_SET_SOURCE");
		sem_post(&pParams->doneSem);
		pthread_exit(&retval);
	}

	startDecoders(0);
exit: 
	sem_post(&pParams->doneSem);
	pthread_exit(&retval);
}


void * launchSectionFilter( int         demuxNum,
		uint32_t    control, 
		char*       value, 
		char*       mask, 
		char*       mode )
{
	SectionFilterParams     * pFilter;
	int                     i;
	pthread_t               sfThread;
	int                     retval;
	size_t                  secFilterLength;
	uint8_t                 tpidfilterId;

	pFilter = malloc( sizeof(SectionFilterParams) );

	/* find a free space to open */
	pFilter->sectionNum = -1;
	for( i=0; i< MAX_SECTIONFILTER; i++ )
	{
		if( fd_dmx_sectionfilter[demuxNum][i] < 0 )
		{
			fd_dmx_sectionfilter[demuxNum][i] = 
				openDevice("demux", demuxNum, "sectionfilter", -1, 
						O_RDONLY  //| O_NONBLOCK 
						);
			if( fd_dmx_sectionfilter[demuxNum][i] >= 0 )
			{
				pFilter->sectionNum = i;
				break;
			}
		}
	}

	if( pFilter->sectionNum < 0 )
	{
		printf("couldn't open a section filter!\n");
		free(pFilter);
		return 0;
	}

	/* set the buffer */
	secFilterLength = SECTIONFILTER_BUFFER_SIZE;
	retval = ioctl(fd_dmx_sectionfilter[demuxNum][pFilter->sectionNum ],
			DEMUX_SET_BUFFER_SIZE, &secFilterLength );
	if( retval != 0 )
	{
		printf("section filter %d:%d set buffer size -> %d\n", demuxNum,
				pFilter->sectionNum, retval);
		goto secfilter_exit;
	}

	/* attach a tpidfilter */
	tpidfilterId = 0;
	retval = ioctl(fd_dmx_sectionfilter[demuxNum][pFilter->sectionNum ], 
			DEMUX_ATTACH_TPIDFILTER, &tpidfilterId);
	if( retval != 0 )
	{
		printf("section filter %d:%d attach tpid %d -> %d\n", demuxNum,
				pFilter->sectionNum, tpidfilterId, retval);
		goto secfilter_exit;
	}

	/* set the filter */
	memcpy( &pFilter->params.value, value, DEMUX_SECTIONFILTER_LENGTH );
	memcpy( &pFilter->params.mask, mask, DEMUX_SECTIONFILTER_LENGTH );
	memcpy( &pFilter->params.mode, mode, DEMUX_SECTIONFILTER_MODE_LENGTH );
	pFilter->params.control = control;

	retval = ioctl(fd_dmx_sectionfilter[demuxNum][pFilter->sectionNum ], 
			DEMUX_SECTIONFILTER_SET_FILTER, &pFilter->params );
	if( retval != 0 )
	{
		printf("section filter %d:%d setfilter -> %d\n", demuxNum,
				pFilter->sectionNum, retval);
		goto secfilter_exit;
	}    

	/* launch the thread and return */
	pFilter->demuxNum = demuxNum;
	sem_init(&pFilter->stopSem, 0, 0);
	sem_init(&pFilter->doneSem, 0, 0);

	pthread_create(&sfThread, NULL, sectionFilterThread, pFilter );

	printf("section filter %d:%d now running\n", demuxNum, pFilter->sectionNum);
	return pFilter;


secfilter_exit:
	close(fd_dmx_sectionfilter[demuxNum][pFilter->sectionNum]);
	fd_dmx_sectionfilter[demuxNum][pFilter->sectionNum] = -1;
	free(pFilter);

	return 0;
}

void stopSectionFilter( SectionFilterParams * pFilter )
{
	sem_post(&pFilter->stopSem);
	sem_wait(&pFilter->doneSem);
	printf("section filter %d:%d now stopped \n", pFilter->demuxNum, pFilter->sectionNum);
	close(fd_dmx_sectionfilter[pFilter->demuxNum][pFilter->sectionNum]);
	fd_dmx_sectionfilter[pFilter->demuxNum][pFilter->sectionNum] = -1;
	free(pFilter);
}

static void * sectionFilterThread( void * arg)
{
	SectionFilterParams     *pParams;
	int                     retval;
	struct pollfd           tPoll;
	char                    *inbuf;
	int                     bytesRead;
	int                     events;

	pParams = arg;

	printf("thread entry %d:%d\n",pParams->demuxNum, pParams->sectionNum);

	inbuf = malloc(SECTIONFILTER_BUFFER_SIZE);
	if( inbuf == 0 )
	{
		printf("ERROR: couldn't malloc inbuf for section filter %d:%d\n", 
				pParams->demuxNum, pParams->sectionNum );
		sem_post(&pParams->doneSem);
		pthread_exit(&inbuf);        
	}

	events = DEMUX_EVENT_DATA_DISCARDED | DEMUX_EVENT_CRC_FAILED;
	retval = ioctl(fd_dmx_sectionfilter[pParams->demuxNum][pParams->sectionNum],
			DEMUX_SUBSCRIBE_EVENTS, events );
	if( retval != 0 )
	{
		printf("ERROR: section filter %d:%d: subscribe events -> %d\n", 
				pParams->demuxNum, pParams->sectionNum, retval );
		sem_post(&pParams->doneSem);
		free(inbuf);
		pthread_exit(&retval);
	}

	retval = ioctl(fd_dmx_sectionfilter[pParams->demuxNum][pParams->sectionNum],
			DEMUX_START, 0 );
	if( retval != 0 )
	{
		printf("ERROR: section filter %d:%d: start -> %d\n", pParams->demuxNum,
				pParams->sectionNum, retval );
		sem_post(&pParams->doneSem);
		free(inbuf);
		pthread_exit(&retval);
	}

	tPoll.fd = fd_dmx_sectionfilter[pParams->demuxNum][pParams->sectionNum];
	tPoll.events = POLLIN;
	tPoll.revents = 0x00;
	do
	{
		retval = poll(&tPoll, 1, 1000);
		if( retval > 0 )
		{
			retval = ioctl(fd_dmx_sectionfilter[pParams->demuxNum][pParams->sectionNum],
					DEMUX_GET_EVENTS, &events );
			bytesRead = read(fd_dmx_sectionfilter[pParams->demuxNum][pParams->sectionNum],
					inbuf, SECTIONFILTER_BUFFER_SIZE);

			printf("%d:%d read %d bytes, events %x\n", pParams->demuxNum, 
					pParams->sectionNum, bytesRead, events);
		}
	} while( sem_trywait(&pParams->stopSem) != 0 );

	retval = ioctl(fd_dmx_sectionfilter[pParams->demuxNum][pParams->sectionNum],
			DEMUX_STOP, 0 );
	if( retval != 0 )
	{
		printf("ERROR: section filter %d:%d: stop -> %d\n", pParams->demuxNum,
				pParams->sectionNum, retval );        
	}

	sem_post(&pParams->doneSem);
	free(inbuf);
	pthread_exit(&retval);
}

void GetVideoParams(int decId)
{
	int rVal;
	VideoParams vidParams;

	rVal = ioctl(fd_vid[decId], VIDEO_DECODER_GET_VIDEO_PARAMS, &vidParams);
	if (rVal < 0) {
		printf("*E*, failed VIDEO_DECODER_GET_VIDEO_PARAMS ioctl call : %s\n", errno2String());
	} else {
		printf("===== Video Decoder (%d) Params =====\n", decId);
		printf("Aspect Ratio = %d\n", vidParams.aspectRatio);
		printf("Frame Rate   = %d\n", vidParams.frameRate);
		printf("WIDTH        = %d\n", vidParams.videoResolution.width);
		printf("HEIGHT       = %d\n", vidParams.videoResolution.height);
		printf("=====================================\n");
	}
}
/******************************************************************************
 */
void getAVBuf(int decId)
{
	int rVal;
	VideoDecoderRateBufferState vidState;

	rVal = ioctl(fd_vid[decId], VIDEO_DECODER_GET_RATE_BUFFER_STATE, &vidState);
	if (rVal < 0)
	{
		printf("*E*, failed VIDEO_DECODER_GET_RATE_BUFFER_STATE ioctl call : %s\n", errno2String());
	}
	else
	{
		printf("Rate Buffer Video[%d] : %ld/%ld\n", decId, (long)vidState.currentLevel, (long)vidState.size);
	}

	AudioDecoderGetRateBufferState(decId);
}

/******************************************************************************
 * TEST ROUTINES
 * ***************************************************************************/
int test_blitter_fill_area(
		int fd, int surface,
		uint16_t x, uint16_t y,
		uint16_t w, uint16_t h,
		uint32_t color )
{
	int rc;
	BlitterFillArea     fillarea ;

	fillarea.dst.type = BLITTER_BUFFER_TYPE_SURFACE ;
	fillarea.dst.buffer.surface.surfaceId = surface ;   // 2 or 3

	fillarea.area.position.x = x ;
	fillarea.area.position.y = y ;
	fillarea.area.dimension.width = w;
	fillarea.area.dimension.height = h;

	fillarea.solidColourPixel = color;

	rc = ioctl(fd, BLITTER_FILL_AREA, &fillarea);
	if (rc < 0) 
	{
		printf("*E* BLITTER_FILL_AREA failed\n");
		return 0 ;
	}
	return 1 ;
}

/******************************************************************************
 * NB: Magnum fill code has a serious memory leak.
 *  After ~'many' passes it start to display error messages
 *   November 2005 (hj)
 */
int testOSD(void)
{
#define W (80)
#define H (50)
	static int x=W/2, y=H/2, argb = 0xC0FF0000;
	int i = 0;

#if (HD_720P_OUT == 1)
	int max_width = 1270;
	int max_height = 710;
#else
	int max_width = 710;
	int max_height = 470;
#endif    

	dumpHeap();

	if (0 > (fd_surface[OSD_SURFACE] = openDevice("surface", OSD_SURFACE, 0, -1, O_RDWR)))
	{
		printf( "open(OSD_SURFACE) failed: %s\n", errno2String() );
		return -1 ;
	}

#if 0
	surfaceSetOsdWindows();
#endif
	setupSurfaceOsdConfig();

	fd_blitter[0] = openDevice("blitter", -1, 0, -1, O_RDWR);

	/* Add OSD to Zlist */
	setupBlender( OSD_SURFACE );

	/* Blit a few ... */
	while (i < 500)
	{
		i++;

		/* Draw square */
		if (!test_blitter_fill_area(fd_blitter[0], OSD_SURFACE, x, y, W, H, argb))
		{
			goto error_exit;
		}
#if 0
		dumpHeap();
#endif
		/* Move square               */
		/*  Stay within 400x300 area */
		x = W/2 + ((x + 23) % max_width);
		y = H/2 + ((y + 37) % max_height);

		/* Change color */
		argb += 0x123456;

		/* Keep alpha < 0x80 */
		argb |= 0xC0000000 ;

		if (0 == (i % 23))
		{ 
			/* Clear -- fill with black */
			if (!test_blitter_fill_area(fd_blitter[0],
						OSD_SURFACE,
						0, 0,
						max_width, max_height,
						0x0))
			{
				goto error_exit;
			}
#if 0
			dumpHeap();
#endif
		}

		/* Show loop count */
		if (0 == (i % 100))
		{
			printf("--- %d ---\n", i);
		}
	}

error_exit:
	/* Remove OSD from Zlist */
	setupBlender(VIDEO_SURFACE);

	close( fd_surface[OSD_SURFACE] );
	fd_surface[OSD_SURFACE] = 0;
	close( fd_blitter[0] );
	fd_blitter[0] = 0;

	dumpHeap();

	return 0;
}

/******************************************************************************
 */
void getTunerStatus(int tunerNum)
{
	int             rVal;
	TunerStatus     tStat;

	/* TODO: This is not the correct way. fix it later */
	if (tunerNum == TUNER_SDS_TYPE) {
		tStat.mode = TUNER_MODE_SAT_DVB_S2;
	} else {
		tStat.mode = TUNER_MODE_CAB_ANNEX_B;
	}

	printf("\n*** Tuner %d ***\n", tunerNum);

	rVal = ioctl(fd_fe[tunerNum], TUNER_GET_STATUS, &tStat);
	if (rVal < 0)
	{
		printf("*E*, failed TUNER_GET_STATUS ioctl call : %s\n", errno2String());
	}
	else
	{
		if (tStat.mode == TUNER_MODE_TER_ATSC)
		{
			printf("ATSC -------\n");
			printf("Modulations QAM     :0x%x\n", tStat.u.ATSC.modulation.qam);
			printf("Modulations PSK     :0x%x\n", tStat.u.ATSC.modulation.psk);
			printf("Modulations ALG     :0x%x\n", tStat.u.ATSC.modulation.analogue);
			printf("Modulations VSB     :0x%x\n", tStat.u.ATSC.modulation.vsb);
			printf("Frequency           :%d\n", tStat.u.ATSC.frequency);
			printf("Symbol Rate         :%d\n", tStat.u.ATSC.symbolRate);
			printf("Fec                 :0x%x\n", tStat.u.ATSC.fec);
			printf("BER Window          :%d\n", tStat.u.ATSC.berWindow);
			printf("BER Count           :%d\n", tStat.u.ATSC.berCount);
			printf("Signal Strength     :%d\n", tStat.u.ATSC.signalStrength);
			printf("Inversion           :%d\n", tStat.u.ATSC.inversion);
			printf("Signal Status       :%d\n", tStat.u.ATSC.signalStatus);

		}
		else if (tStat.mode == TUNER_MODE_CAB_ANNEX_A)
		{
			printf("CABLE -------\n");
			printf("Modulations QAM     :0x%x\n", tStat.u.cable.modulation.qam);
			printf("Modulations PSK     :0x%x\n", tStat.u.cable.modulation.psk);
			printf("Modulations ALG     :0x%x\n", tStat.u.cable.modulation.analogue);
			printf("Modulations VSB     :0x%x\n", tStat.u.cable.modulation.vsb);
			printf("Frequency           :%d\n", tStat.u.cable.frequency);
			printf("Symbol Rate         :%d\n", tStat.u.cable.symbolRate);
			printf("BER Window          :%d\n", tStat.u.cable.berWindow);
			printf("BER Count           :%d\n", tStat.u.cable.berCount);
			printf("Signal Strength     :%d\n", tStat.u.cable.signalStrength);
			printf("Inversion           :%d\n", tStat.u.cable.inversion);
			printf("Signal Status       :%d\n", tStat.u.cable.signalStatus);
		}
		else if (tStat.mode == TUNER_MODE_SAT_DVB_S2)
		{
			printf("DVBS2 -------\n");
			printf("Modulations QAM     :0x%x\n", tStat.u.DVBS2.modulation.qam);
			printf("Modulations PSK     :0x%x\n", tStat.u.DVBS2.modulation.psk);
			printf("Modulations ALG     :0x%x\n", tStat.u.DVBS2.modulation.analogue);
			printf("Modulations VSB     :0x%x\n", tStat.u.DVBS2.modulation.vsb);
			printf("Frequency           :%d\n", tStat.u.DVBS2.frequency);
			printf("Symbol Rate         :%d\n", tStat.u.DVBS2.symbolRate);
			printf("Fec                 :0x%x\n", tStat.u.DVBS2.fec);
			printf("BER Window          :%d\n", tStat.u.DVBS2.berWindow);
			printf("BER Count           :%d\n", tStat.u.DVBS2.berCount);
			printf("Signal Strength     :%d\n", tStat.u.DVBS2.signalStrength);
			printf("Inversion           :%d\n", tStat.u.DVBS2.inversion);
			printf("Signal Status       :%d\n", tStat.u.DVBS2.signalStatus);
		}
	}
}

/******************************************************************************
 */
void testDemuxChunkInput(int demuxId)
{
	PlaybackTaskParams  pbParams;
	pthread_t           ptPlayback;
	int                 playbackTime = 0;
	struct timespec     sleeptime;
	int                 oldFrontEnd = frontEndAttachments[0];

	pbParams.fd_infile = open(TEST_REC_FILENAME, O_RDONLY);
	if( pbParams.fd_infile == -1 )
	{
		printf("Couldn't open input file for reading!\n");
	}

	sem_init( &pbParams.doneSem, 0, 0 );
	pbParams.demuxNum = demuxId;

	printf("playing back segment...\n");    
	pthread_create(&ptPlayback, NULL, playbackThread, &pbParams );

	sleeptime.tv_sec = 1;
	sleeptime.tv_nsec = 0;
	do
	{
		printf("%3d\n", playbackTime++);
		getAVBuf(demuxId);
		nanosleep(&sleeptime, 0);
	} while ( sem_trywait(&pbParams.doneSem) != 0 );

	close(pbParams.fd_infile);

	/* attach the tschannel back to the tuner */
	tuneAndSetPids(oldFrontEnd, 0, 0, currentChannelIndex);
}


void testStep(void)
{
	PlaybackTaskParams  pbParams;
	pthread_t           ptPlayback;
	int                 playbackTime = 0;
	struct timespec     sleeptime;
	int                 oldFrontEnd = frontEndAttachments[0];

	pbParams.fd_infile = open(TEST_REC_FILENAME, O_RDONLY);
	if( pbParams.fd_infile == -1 )
	{
		printf("Couldn't open input file for reading!\n");
	}

	sem_init( &pbParams.doneSem, 0, 0 );
	pbParams.demuxNum = 0;

	printf("playing back segment...\n");    
	pthread_create(&ptPlayback, NULL, stepThread, &pbParams );

	sleeptime.tv_sec = 1;
	sleeptime.tv_nsec = 0;
	do
	{
		printf("%3d\n", playbackTime++);
		nanosleep(&sleeptime, 0);
	} while ( sem_trywait(&pbParams.doneSem) != 0 );

	close(pbParams.fd_infile);

	/* attach the tschannel back to the tuner */
	tuneAndSetPids(oldFrontEnd, 0, 0, currentChannelIndex);
}
/******************************************************************************
 */
void testDemuxRemux(int demuxNum)
{
	RecordTaskParams    recParams;
	struct timespec     sleeptime;
	pthread_t           ptRecord;
	int                 recordTime = 60;
	int frontEnd;

	frontEnd = frontEndTune(demuxNum, currentChannelIndex);

	recParams.fd_outfile = open( TEST_REC_FILENAME, O_CREAT | O_WRONLY, 0777);
	if( recParams.fd_outfile == -1 )
	{
		printf("Couldn't open output file for writing!\n");
	}

	sem_init( &recParams.stopSem, 0, 0 );
	sem_init( &recParams.doneSem, 0, 0 );
	recParams.demuxNum = demuxNum;
	recParams.channelIndex = currentChannelIndex;

	if( demuxSetTsChannel( demuxNum, frontEnd ) != 0 )
	{
		printf("testDemuxRemux: couldn't attach ts channel!\n");
		return;
	}

	printf("recording segment to play back...\n");    
	pthread_create(&ptRecord, NULL, recordThread, &recParams );

	sleeptime.tv_sec = 1;
	sleeptime.tv_nsec = 0;
	printf("\n");
	do
	{
		printf("%3d\n", recordTime--);
		nanosleep(&sleeptime, 0);
	} while ( recordTime >= 0 );

	printf("stopping record...\n");
	sem_post(&recParams.stopSem);
	sem_wait(&recParams.doneSem);

	close(recParams.fd_outfile);
	return;
}

#define RECORD_2 1
/******************************************************************************
 */
void testRecord2Play1(void )
{
	int             playbackChannelIndex = 1;
	int             rec1ChannelIndex = 0;
	int             rec2ChannelIndex = 1;
	int             segmentTime = 10; /* seconds */
	int             rVal;
	int frontend;

	const char *    pbFile = "/mnt/local/playback.rec";
	const char *    rec1File = "/mnt/local/rec1.rec";
	const char *    rec2File = "/mnt/local/rec2.rec";

	RecordTaskParams    recPb, recRec1, recRec2;
	PlaybackTaskParams  pbPb;

	pthread_t       ptPlayback, ptRec1, ptRec2;

	struct timespec sleeptime;

	printf("tuning to the the Channel to be played back...\n");

	stopDecoders(0);
	AudioDecoderConfigEx_LivePlay(0, channelTuningInfo[playbackChannelIndex].audType);
	tuneAndSetPids(0, 0, 0, playbackChannelIndex);
	startDecoders(0);
	startDecoders(1);

	printf("initializing playback segment...\n");

	recPb.fd_outfile = open( pbFile, O_RDWR | O_CREAT );
	sem_init( &recPb.stopSem, 0, 0 );
	sem_init( &recPb.doneSem, 0, 0 );
	recPb.demuxNum = 0;
	recPb.channelIndex = playbackChannelIndex;

	printf("recording segment to play back...\n");    
	pthread_create(&ptPlayback, NULL, recordThread, &recPb );

	sleeptime.tv_sec = 1;
	sleeptime.tv_nsec = 0;
	printf("\n");
	do
	{
		printf("%3d\n", segmentTime--);
		nanosleep(&sleeptime, 0);
	} while ( segmentTime >= 0 );

	sem_post(&recPb.stopSem);
	sem_wait(&recPb.doneSem);

	close(recPb.fd_outfile);

	sleeptime.tv_sec = 0;
	sleeptime.tv_nsec = 100 * 1000000;    

	printf("done recording.  Tuning to the first channel to record...\n");
	frontend  = frontEndTune(0, rec1ChannelIndex);

	if (demuxSetTsChannel(1, frontend) != 0)
	{
		printf("demux 1 ts channel setup failed\n");
	}

	rVal = ioctl(fd_dmx_tpidfilter[1][TPID_VIDEO_INDEX], DEMUX_TPIDFILTER_SET_TPID, 
			&channelTuningInfo[rec1ChannelIndex].videoPid);
	rVal = ioctl(fd_dmx_tpidfilter[1][TPID_AUDIO_INDEX], DEMUX_TPIDFILTER_SET_TPID, 
			&channelTuningInfo[rec1ChannelIndex].audioPid);
	if (    channelTuningInfo[rec1ChannelIndex].pcrPid != 
			channelTuningInfo[rec1ChannelIndex].videoPid)
	{
		rVal = ioctl(fd_dmx_tpidfilter[1][TPID_PCR_INDEX], 
				DEMUX_TPIDFILTER_SET_TPID, &channelTuningInfo[rec1ChannelIndex].pcrPid);
	}

	printf("setting up remux 1 for record...\n");
	recRec1.fd_outfile = open( rec1File, O_RDWR | O_CREAT );
	sem_init( &recRec1.stopSem, 0, 0 );
	sem_init( &recRec1.doneSem, 0, 0 );
	recRec1.demuxNum = 1;
	recRec1.channelIndex = rec1ChannelIndex;

#ifdef RECORD_2
	/* second record stream records off of second tuner.  Set up second tuner
	 * for this */
	printf("setting up second tuner for record...\n");
	frontend = frontEndTune(0, rec2ChannelIndex);

	if (demuxSetTsChannel(2, frontend) != 0)
	{
		printf("demux 1 ts channel setup failed\n");
	}

	rVal = ioctl(fd_dmx_tpidfilter[2][TPID_VIDEO_INDEX], DEMUX_TPIDFILTER_SET_TPID, 
			&channelTuningInfo[rec2ChannelIndex].videoPid);
	rVal = ioctl(fd_dmx_tpidfilter[2][TPID_AUDIO_INDEX], DEMUX_TPIDFILTER_SET_TPID, 
			&channelTuningInfo[rec2ChannelIndex].audioPid);
	if (    channelTuningInfo[rec2ChannelIndex].pcrPid != 
			channelTuningInfo[rec2ChannelIndex].videoPid)
	{
		rVal = ioctl(fd_dmx_tpidfilter[2][TPID_PCR_INDEX], DEMUX_TPIDFILTER_SET_TPID, 
				&channelTuningInfo[rec2ChannelIndex].pcrPid);
	}

	printf("setting up remux 2 for record...\n");
	recRec2.fd_outfile = open( rec2File, O_RDWR | O_CREAT );
	sem_init( &recRec2.stopSem, 0, 0 );
	sem_init( &recRec2.doneSem, 0, 0 );
	recRec2.demuxNum = 2;
	recRec2.channelIndex = rec2ChannelIndex;
#endif
	printf("setting up file for playback...\n");
	pbPb.fd_infile = open( pbFile, O_RDWR );
	sem_init( &pbPb.doneSem, 0, 0 );
	pbPb.demuxNum = 0;

	printf("launching playback/record/record threads...\n");
	pthread_create(&ptRec1, NULL, recordThread, &recRec1 );
#ifdef RECORD_2
	pthread_create(&ptRec2, NULL, recordThread, &recRec2 );
#endif
	pthread_create(&ptPlayback, NULL, playbackThread, &pbPb );

	printf("waiting for playback to finish...\n");
	segmentTime = 0;
	sleeptime.tv_sec = 1;
	sleeptime.tv_nsec = 0;
	do
	{
		printf("%3d\n", segmentTime++);
		nanosleep(&sleeptime, 0);
	} while ( sem_trywait(&pbPb.doneSem) != 0 );

	printf("closing record threads and files...\n");
	sem_post(&recRec1.stopSem);
	sem_wait(&recRec1.doneSem);
#ifdef RECORD_2
	sem_post(&recRec2.stopSem);
	sem_wait(&recRec2.doneSem);
#endif
	close(pbPb.fd_infile);
	close(recRec1.fd_outfile);
#ifdef RECORD_2
	close(recRec2.fd_outfile);
#endif
	printf("check record quality on remux 1...\n");
	pbPb.fd_infile = open( rec1File, O_RDWR );
	pthread_create(&ptPlayback, NULL, playbackThread, &pbPb );
	segmentTime = 0;
	do
	{
		printf("%3d\n", segmentTime++);
		nanosleep(&sleeptime, 0);
	} while ( sem_trywait(&pbPb.doneSem) != 0 );    
	close(pbPb.fd_infile);
#ifdef RECORD_2
	printf("check record quality on remux 2...\n");
	pbPb.fd_infile = open( rec2File, O_RDWR );
	pthread_create(&ptPlayback, NULL, playbackThread, &pbPb );
	segmentTime = 0;
	do
	{
		printf("%3d\n", segmentTime++);
		nanosleep(&sleeptime, 0);
	} while ( sem_trywait(&pbPb.doneSem) != 0 );    
	close(pbPb.fd_infile);
#endif

	printf("setting back to original channel...\n");

	stopDecoders(0);
	AudioDecoderConfigEx_LivePlay(0, channelTuningInfo[playbackChannelIndex].audType);
	tuneAndSetPids(0, 0, 0, playbackChannelIndex);
	startDecoders(0);
	startDecoders(1);

	printf("DONE!\n");

}

/******************************************************************************
 */
void testSectionFilters( int demuxNum )
{
	uint32_t control1 = 0;
	uint32_t control2 = 0;
	uint32_t control3 = 0;
	uint32_t control4 = DEMUX_SECTIONFILTER_CONTROL_ONE_SHOT |
		DEMUX_SECTIONFILTER_CONTROL_CHECK_CRC;

	uint8_t value1[DEMUX_SECTIONFILTER_LENGTH] = 
	{ 0xA0, 0xFF, 0x00, 0x00, 0x00, 0x00, 
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
	uint8_t value2[DEMUX_SECTIONFILTER_LENGTH] = 
	{ 0xA0, 0xFF, 0x00, 0x00, 0x00, 0x00, 
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
	uint8_t value3[DEMUX_SECTIONFILTER_LENGTH] = 
	{ 0xA0, 0xFF, 0x00, 0x00, 0x00, 0x00, 
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
	uint8_t value4[DEMUX_SECTIONFILTER_LENGTH] = 
	{ 0xA0, 0xFF, 0x00, 0x00, 0x00, 0x00, 
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

	uint8_t mask1[DEMUX_SECTIONFILTER_LENGTH] = 
	{ 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00, 
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
	uint8_t mask2[DEMUX_SECTIONFILTER_LENGTH] = 
	{ 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00, 
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
	uint8_t mask3[DEMUX_SECTIONFILTER_LENGTH] = 
	{ 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00, 
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
	uint8_t mask4[DEMUX_SECTIONFILTER_LENGTH] = 
	{ 0xA0, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

	uint8_t mode1[DEMUX_SECTIONFILTER_MODE_LENGTH] = 
	{ 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
	uint8_t mode2[DEMUX_SECTIONFILTER_MODE_LENGTH] = 
	{ 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00 };
	uint8_t mode3[DEMUX_SECTIONFILTER_MODE_LENGTH] = 
	{ 0xAF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
	uint8_t mode4[DEMUX_SECTIONFILTER_MODE_LENGTH] = 
	{ 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00 };

	void *  sectionHandle1;
	void *  sectionHandle2;
	void *  sectionHandle3;
	void *  sectionHandle4;

	struct timespec sleeptime;
	int             timeout = 30;

	sectionHandle1 = launchSectionFilter( demuxNum, control1, value1, mask1, mode1 );
	if( sectionHandle1 == 0 )
	{
		printf("couldn't launch section filter 1!");
		return;
	}

	sectionHandle2 = launchSectionFilter( demuxNum, control2, value2, mask2, mode2 );
	if( sectionHandle2 == 0 )
	{
		printf("couldn't launch section filter 2!");
		stopSectionFilter(sectionHandle1);
		return;
	}

	sectionHandle3 = launchSectionFilter( demuxNum, control3, value3, mask3, mode3 );
	if( sectionHandle3 == 0 )
	{
		printf("couldn't launch section filter 3!");
		stopSectionFilter(sectionHandle1);
		stopSectionFilter(sectionHandle2);
		return;
	}

	sectionHandle4 = launchSectionFilter( demuxNum, control4, value4, mask4, mode4 );
	if( sectionHandle4 == 0 )
	{
		printf("couldn't launch section filter 4!");
		stopSectionFilter(sectionHandle1);
		stopSectionFilter(sectionHandle2);
		stopSectionFilter(sectionHandle3);
		return;
	}

	printf("All section filters launched.  Waiting %d sec...\n", timeout);
	sleeptime.tv_sec = 1;
	sleeptime.tv_nsec = 0;
	do
	{
		nanosleep(&sleeptime, 0);
		timeout--;
		printf("%d\n", timeout);
	} while(timeout);

	stopSectionFilter(sectionHandle1);
	stopSectionFilter(sectionHandle2);
	stopSectionFilter(sectionHandle3);
	stopSectionFilter(sectionHandle4);

	printf("Exiting test\n");
}

/******************************************************************************
 */
int testSectionPAT( int demuxNum )
{
	DemuxSectionfilter s;
	size_t  sectBufferLen;
	uint8_t tpidFilterId;
	uint32_t    tpid;
	uint8_t tsChannelId;
	uint8_t buf[0x3000];
	nfds_t ss = 1;
	struct pollfd fds;
	int rv;
	int i, j;
	int fd_sec_pat = -1;
	int fd_tpid = -1;

	sectBufferLen = 0x3000;

	/* section filter is all-pass, no flags */
	memset(&s, 0, sizeof(s));

	/* set up tpid filter first, using tpidfilter 3 for tpid 0 on channel 0 */
	tpidFilterId = 3;
	tpid = 0;
	tsChannelId = 0;

	fd_tpid = openDevice("demux", demuxNum, "tpidfilter", tpidFilterId, O_RDWR);
	if( fd_tpid < 0 )
	{
		return -1;
	}
	rv = ioctl(fd_tpid, DEMUX_ATTACH_TSCHANNEL, &tsChannelId );
	if(rv < 0)
	{
		printf ("*E*, DEMUX_ATTACH_TSCHANNEL error! rv = %d, errno = %d\n", 
				rv, errno);
		close(fd_tpid);
		return -1;
	}

	rv = ioctl(fd_tpid, DEMUX_TPIDFILTER_SET_TPID, &tpid );
	if(rv < 0)
	{
		printf ("*E*, DEMUX_TPIDFILTER_SET_TPID error! rv = %d, errno = %d\n", 
				rv, errno);
		close(fd_tpid);
		return -1;
	}

	/* set up the section filter */
	fd_sec_pat = openDevice("demux", demuxNum, "sectionfilter", -1, O_RDWR);
	if(fd_sec_pat < 0)
	{
		close(fd_tpid);
		return -1;
	}

	rv = ioctl(fd_sec_pat, DEMUX_SET_BUFFER_SIZE, &sectBufferLen );
	if(rv < 0)
	{
		printf ("*E*, ECM DEMUX_SET_BUFFER_SIZE error! rv = %d, errno = %d\n", 
				rv, errno);
		goto exit;
	}

	rv = ioctl(fd_sec_pat, DEMUX_ATTACH_TPIDFILTER, &tpidFilterId );
	if(rv < 0)
	{
		printf ("*E*, ECM DEMUX_ATTACH_TPIDFILTER error! rv = %d, errno = %d\n", 
				rv, errno);
		goto exit;
	}

	rv = ioctl(fd_sec_pat, DEMUX_SECTIONFILTER_SET_FILTER, &s);
	if(rv < 0)
	{
		printf ("*E*, ECM DEMUX_SECTIONFILTER_SET_FILTER error! rv = %d, "
				"errno = %d\n", rv,errno);
		goto exit;
	}

	rv = ioctl(fd_sec_pat, DEMUX_START, 0);
	if(rv < 0)
	{
		printf ("*E*, PAT START_FILTER error! rv = %d, errno = %d\n", rv,errno);
		goto exit;
	}

	fds.fd = fd_sec_pat;
	fds.events = POLLIN;
	fds.revents = 0;
	rv = poll(&fds, ss, 1000); /* 1000ms*/
	rv = ioctl(fd_sec_pat, DEMUX_STOP, 0);
	if(fds.revents > 0)
	{
		rv = read(fd_sec_pat, buf, /*2*/0xffff);
		printf("read PAT: bytes_read=%d\n", rv);
		if(rv>0)
		{
			int len = rv;
			int bytes_read = rv;
			int prog_num[32];
			uint32_t prog_pid[32];
			int syntax_ind = buf[1] >>7;
			int sec_length = ((buf[1]&0xf) <<8) | buf[2];
			int xpt_id = (buf[3]<<8) | buf[4];
			int prog_N = (sec_length - 9) / 4;

			printf("PAT data: length=%d, actual bytes_read=%d\n", len, bytes_read);
			printf("[PAT]: Section_syntax_indicator = %d\n", syntax_ind);
			printf("[PAT]: Section_length = %d\n", sec_length);
			printf("[PAT]: Transport_stream_id = 0x%x\n", xpt_id);
			printf("[PAT]: Number of programs = 0x%x\n", prog_N);
			for(j=0; j<prog_N; j++)
			{
				prog_num[j] = ((buf[8+j*4]&0x1f)<<8) |buf[9+j*4];
				printf("[PAT]: Program[%d] number = %d\n", j, prog_num[j]);
				prog_pid[j] = ((buf[10+j*4]&0x1f)<<8) |buf[11+j*4];
				printf("[PAT]: Program[%d] PID = %d\n", j, prog_pid[j]);
			}
			printf("\n");

			s.value[0] = 2;
			s.mask[0] = 0xff;
			rv = ioctl(fd_sec_pat, DEMUX_SECTIONFILTER_SET_FILTER, &s);
			if(rv < 0)
			{
				printf ("*E*, ECM DEMUX_SECTIONFILTER_SET_FILTER error! rv = %d, "
						"errno = %d\n", rv,errno);
				goto exit;
			}

			/* Try to get all program info */
			for(j=0; j<prog_N; j++) 
			{
				rv = ioctl(fd_tpid, DEMUX_TPIDFILTER_SET_TPID, &prog_pid[j] );
				rv = ioctl(fd_sec_pat, DEMUX_START, 0);
				if(rv < 0)
				{
					printf ("*E*, PAT DEMUX_START error! rv = %d, errno = %d\n", rv,errno);
					goto exit;
				}

				rv = poll(&fds, ss, 1000); /* 1000ms*/
				rv = ioctl(fd_sec_pat, DEMUX_STOP, 0);
				if(fds.revents > 0)
				{
					rv = read(fd_sec_pat, buf, 0xffff);
					if(rv>0)
					{
						len = rv;

						printf("Program[%d] data: length=%d, program number: 0x%.4x, listed number: 0x%.2x%.2x\n", 
								j, len, prog_num[j], buf[3], buf[4]);
						for(i=0; i<len; i++)
						{
							printf("%02x ", buf[i]);
						}
						printf("\n\n\n");
					}
				} 
				else
				{
					printf("No program data on PID %d :(\n", prog_pid[j]);
				}
			}
		}
	}

	/*    rv = ioctl(fd_sec_pat, DEMUX_STOP);
		  if(rv < 0)
		  {
		  printf ("*E*, PAT STOP_FILTER error! rv = %d, errno = %d\n", rv,errno);
		  return -1;
		  }
	 */
exit:
	close(fd_sec_pat);
	close(fd_tpid);
	return rv;
}

/******************************************************************************
 */
int testSectionECM( int demuxNum )
{
	DemuxSectionfilter s;
	size_t  sectBufferLen;
	uint8_t tpidFilterId;
	uint32_t    tpid;
	uint8_t tsChannelId;
	uint8_t buf[0x3000];
	nfds_t ss = 1;
	struct pollfd fds;
	int rv;
	int i;
	int fd_sec_ecm = -1;
	int fd_tpid;
	char cmd[16];

	printf("Enter TPID: ");
	(void) fgets(cmd, sizeof(cmd), stdin);
	sscanf(cmd, "%x", (int*)&tpid);

	printf("\nTPID=0x%x\n", tpid);

	sectBufferLen = 0x3000;
	/* section filter is all-pass, no flags */
	memset(&s, 0, sizeof(s));

	/* set up tpid filter first, using tpidfilter 3 for tpid 0 on channel 0 */
	tpidFilterId = 3;
	tsChannelId = 0;

	fd_tpid = openDevice("demux", demuxNum, "tpidfilter", tpidFilterId, O_RDWR);
	if( fd_tpid < 0 )
	{
		return -1;
	}
	rv = ioctl(fd_tpid, DEMUX_ATTACH_TSCHANNEL, &tsChannelId );
	if(rv < 0)
	{
		printf ("*E*, DEMUX_ATTACH_TSCHANNEL error! rv = %d, errno = %d\n", 
				rv, errno);
		close(fd_tpid);
		return -1;
	}

	rv = ioctl(fd_tpid, DEMUX_TPIDFILTER_SET_TPID, &tpid );
	if(rv < 0)
	{
		printf ("*E*, DEMUX_TPIDFILTER_SET_TPID error! rv = %d, errno = %d\n", 
				rv, errno);
		close(fd_tpid);
		return -1;
	}

	/* set up the section filter */
	fd_sec_ecm = openDevice("demux", demuxNum, "sectionfilter", -1, O_RDWR);
	if(fd_sec_ecm < 0)
	{
		close(fd_tpid);
		return -1;
	}

	rv = ioctl(fd_sec_ecm, DEMUX_SET_BUFFER_SIZE, &sectBufferLen );
	if(rv < 0)
	{
		printf ("*E*, ECM DEMUX_SET_BUFFER_SIZE error! rv = %d, errno = %d\n", 
				rv, errno);
		goto exit;
	}

	rv = ioctl(fd_sec_ecm, DEMUX_ATTACH_TPIDFILTER, &tpidFilterId );
	if(rv < 0)
	{
		printf ("*E*, ECM DEMUX_ATTACH_TPIDFILTER error! rv = %d, errno = %d\n", 
				rv, errno);
		goto exit;
	}

	rv = ioctl(fd_sec_ecm, DEMUX_SECTIONFILTER_SET_FILTER, &s);
	if(rv < 0)
	{
		printf ("*E*, ECM DEMUX_SECTIONFILTER_SET_FILTER error! rv = %d, "
				"errno = %d\n", rv,errno);
		goto exit;
	}

	rv = ioctl(fd_sec_ecm, DEMUX_START, 0);
	if(rv < 0)
	{
		printf ("*E*, PAT START_FILTER error! rv = %d, errno = %d\n", rv,errno);
		goto exit;
	}

	fds.fd = fd_sec_ecm;
	fds.events = POLLIN;
	fds.revents = 0;
	rv = poll(&fds, ss, 10000); /* 10 * 1000ms*/
	printf("fds.revents=%d\n", fds.revents);
	if(fds.revents > 0)
	{
		int len = read(fd_sec_ecm, buf, 0xffff);
		printf("read ECM: bytes_read=%d\n", len);
		for(i=0; i<len; i++)
		{
			printf("%02x ", buf[i]);
		}
		printf("\n");
	}
	rv = ioctl(fd_sec_ecm, DEMUX_STOP, 0);
	if(rv < 0)
	{
		printf ("*E*, ECM STOP_FILTER error! rv = %d, errno = %d\n", rv,errno);
		return -1;
	}

exit:
	close(fd_sec_ecm);
	close(fd_tpid);

	return 0;
}

void testClockSyncTimer( int CSNum )
{
    int rVal;
    ClockValue clk;
    int waitTime;
    int waitSec = 5;
    int i;
    int events;
    struct pollfd poll_ary[1];
    
    rVal = ioctl(fd_clocksync[CSNum], CLOCK_SYNC_GET_VALUE, &clk );
    if( rVal < 0 )
    {
        ERR_MSG("CLOCK_SYNC_GET_VALUE");
        return;
    }
    
    printf("read cs value %01x/%08x\n", clk.high, clk.low);
    
    /* 90kHz STC clock */
    waitTime = waitSec * 90000;
    clk.low += waitTime;
    /* check rollover */
    if( clk.low < waitTime )
    {
        clk.high = !clk.high;
    }
    printf("setting clock for %d seconds (%01x/%08x)\n", waitSec, 
            clk.high, clk.low);
    
    rVal = ioctl( fd_clocksync[CSNum], CLOCK_SYNC_SUBSCRIBE_EVENTS, 
            CLOCK_SYNC_EVENT_VALUE_REACHED);
    if( rVal < 0) 
    {
        ERR_MSG("CLOCK_SYNC_SUBSCRIBE_EVENTS");
        return;
    }

    rVal = ioctl(fd_clocksync[CSNum], CLOCK_SYNC_SET_EVENT_VALUE, &clk );
    if( rVal < 0 )
    {
        ERR_MSG("CLOCK_SYNC_GET_VALUE");
        return;
    }

    poll_ary[0].fd = fd_clocksync[CSNum];
    poll_ary[0].events = POLLPRI;
    poll_ary[0].revents = 0;
    
    for( i=0; i<(waitSec * 2); i++ )
    {
        rVal = poll(poll_ary, 1, 1000);
        if( rVal < 0 )
        {
            ERR_MSG("poll");
            return;
        }
        if( poll_ary[0].revents != 0 )
        {
            rVal = ioctl( fd_clocksync[CSNum], CLOCK_SYNC_GET_EVENTS, &events );
            if( rVal < 0 )
            {
                ERR_MSG("CLOCK_SYNC_GET_EVENTS");
                return;
            }
            printf("clocksync events: 0x%x\n", events);
            return;
        }
        rVal = ioctl(fd_clocksync[CSNum], CLOCK_SYNC_GET_VALUE, &clk );
        if( rVal < 0 )
        {
            ERR_MSG("CLOCK_SYNC_GET_VALUE");
            return;
        }
        printf("%d (STC: %01x/%08x)\n", i, clk.high, clk.low);
    }
    
    printf("clock sync event timeout!\n");
    
}

void testSmartCardEvents(void)
{
	struct pollfd poll_ary[NUM_SCREADER_DEVICES];
	int i;
	int rVal;
	int events;

	events = SCREADER_EVENT_CARD_INSERTED | SCREADER_EVENT_CARD_REMOVED;
	for( i=0; i<NUM_SCREADER_DEVICES; i++ )
	{
		poll_ary[i].fd = fd_screader[i];
		poll_ary[i].events = POLLPRI;
		poll_ary[i].revents = 0;
		rVal = ioctl( fd_screader[i], SCREADER_SUBSCRIBE_EVENTS, events );
		if( rVal < 0 )
		{
			ERR_MSG("SCREADER_SUBSCRIBE_EVENTS");
			return;
		}
	}

	printf("test_av will continue to listen for test smart card events until 5 "
			"seconds have elapsed without an event\n");
	for(;;)
	{
		rVal = poll(poll_ary, NUM_SCREADER_DEVICES, 5000);
		if( rVal < 0 )
		{
			ERR_MSG("poll");
			return;
		}
		if( rVal == 0 )
		{
			printf( "poll timed out, exiting test\n");
			return;
		}
		for( i=0; i<NUM_SCREADER_DEVICES; i++ )
		{
			if( poll_ary[i].revents != 0 )
			{
				poll_ary[i].revents = 0;

				rVal = ioctl( fd_screader[i], SCREADER_GET_EVENTS, &events );
				if( rVal < 0 )
				{
					ERR_MSG("SCREADER_GET_EVENTS");
					return;
				}
				printf("screader%d events: 0x%x\n", i, events);
			}
		}
	}
}

void testRemod(void)
{
	static int fd_remod = -1;
	int standardSelection;
	RemodConfiguration cfg;
	RemodCaps caps;

	if( fd_remod >= 0 )
	{
		printf("Closing remod...\n");
		if( close(fd_remod) != 0 )
        {
            ERR_MSG("close(fd_remod)");
            return;
        }
		fd_remod = -1;
		return;
	}

	fd_remod = openDevice("avoutput", 0, "remod", 0, O_RDWR);
	if( fd_remod < 0 )
	{
		return;
	}

	if( ioctl( fd_remod, REMOD_GET_CAPS, &caps ) != 0 )
	{
		ERR_MSG("REMOD_GET_CAPS");
		close(fd_remod);
		fd_remod = -1;
		return;
	}
	printf("remod %d: fMin: %d fMax: %d fStep: %d, standards: 0x%x\n",
			caps.avMixerId, caps.frequencyMin, caps.frequencyMax,
			caps.frequencyStep, caps.standards );   

	cfg.frequency = getInt("remod channel frequency\n", caps.frequencyMin,
			caps.frequencyMin, caps.frequencyMax );

	standardSelection = getInt("Enter 0 for NTSC or 1 for PAL\n", 0, 0, 1 );

	cfg.standard = (standardSelection == 0)?REMOD_STANDARD_NTSC_M:
		REMOD_STANDARD_PAL_I;

	if( ioctl(fd_remod, REMOD_CONFIGURE, &cfg ) != 0 )
	{
		ERR_MSG("REMOD_CONFIGURE");
		close(fd_remod);
		fd_remod = -1;
		return;
	}
	printf("Remod configured\n");
	return;
}


#if defined(TEST_DVD)
static int dvdPlaybackStart()
{
	int rc;
	DeviceName dn;

#if 0  /* testing the get connection ioctl */
	{
		ConnectionName cn;
		char name[NDS_MAX_DEV_LENGTH];

		cn.connectionIndex = 0;
		cn.device.name = name;
		rc = ioctl(fd_digitiser[0], DIGITISER_GET_CONNECTION_NAME, &cn);
		if (rc == 0)
		{
			printf("DIGITISER CONNECTION NAME: %s\n", cn.device.name);
		}
	}
#endif

	dn.name = "/dev/nds/avinput0/yuvcinch0";
	dn.length = strlen(dn.name) + 1;

	rc = ioctl(fd_digitiser[0], DIGITISER_ATTACH_SOURCE, &dn);
	if (rc < 0)
	{
		printf ("*E*, ioctl(DIGITISER_ATTACH_SOURCE) : %s\n", errno2String());
		return rc;
	}

	printf("DIGITISER ATTACH SOURCE\n");

	rc = ioctl(fd_digitiser[0], DIGITISER_START, NULL);
	if (rc < 0)
	{
		printf ("*E*, ioctl(DIGITISER_START) : %s\n", errno2String());
		return rc;
	}

	printf("DIGITISER START\n");

	return 0;
}

static int dvdPlaybackStop()
{
	int rc;

	rc = ioctl(fd_digitiser[0], DIGITISER_STOP, NULL);
	if (rc < 0)
	{
		printf ("*E*, ioctl(DIGITISER_STOP) : %s\n", errno2String());
		return rc;
	}

	printf("DIGITISER STOP\n");
}
#endif /* TEST_DVD */


/******************************************************************************
 * MAIN AND ITS SUPPORT ROUTINES
 * ***************************************************************************/

void showCmds(void)
{
	printf("\n");
	printf("~: Show the channel list\n");
	printf("g: Goto Channel. Append by N to goto Nth channel\n");
	printf("0: channel up.   Append by N to up N channels\n");
	printf("1: channel down. Append by N to down N channels\n");
#if 0
	printf("2: select frontend\n");
#endif
    printf("3: Start demux\n");
    printf("4: Stop demux\n");
    printf("5: Start decoders\n");
    printf("6: Stop decoders\n");
    printf("7: Test osd\n");
    printf("8: Display audio/video buffer level\n");
    printf("9: Display tuner status\n");
    printf("a: Test demux 0 record. Append by N to test Demux N\n"); 
    printf("B: Test PIP\n");
    printf("C: Clock sync timer test\n");
    printf("f: Test demux input. Append by N to test Demux N\n");
    printf("h: Test section filters. Append by N to test Demux N\n");
    printf("i: Set playback speed\n");
    printf("j: Section filter PAT test. Append by N to test Demux N\n");
    printf("k: Section filter ECM test. Append by N to test Demux N\n");
    printf("l: Smartcard insert/remove events\n");
#ifdef AUDIO_MIXER_TESTS
	printf("m: Audio Mixer Tests. Press 'm' to get suboptions\n");
#endif
#ifdef AUDIO_OUTPUT_TESTS
	printf("n: Audio Output Tests. Press 'n' to get suboptions\n");
#endif
#ifdef AUDIO_DECODER_TESTS
	printf("o: Audio Decoder Tests. Press 'o' to get suboptions\n");
#endif
#ifdef RASP_TEST
	printf("r: RASP/Indexer Tests. Press 'r' to get suboptions\n");
#endif
	printf("s: test step \n");

#if defined(TEST_DVD)
	printf("v: start DVD playback\n");
	printf("V: stop DVD playback\n");
#endif
	printf("z: Test multistream record/playback\n");

	printf( "R: Toggle remodulator\n");
	printf( "S: video surface position & size\n" );
	printf( "T: blender background color\n" );
	printf( "V: VBI data test\n");

	printf("q: quit \n");
	printf("?: show commands\n");
	printf("\n");
}

/******************************************************************************
 */
int main(int argc, char **argv)
{
	char        cmd[8];
	char        flag = 1;
	char        demuxRunning[2] = {0, 0};
	char        decodersRunning[2] = {0, 0};
	uint32_t    temp;
	uint8_t     command[20];
	struct      timespec sleeptime;
	int         tempIntVal;
	int         id;
	Dimension canvas;


	sleeptime.tv_sec = 0;
	sleeptime.tv_nsec = 50 * 1000000; //50 ms

	signal(SIGSEGV, segFault_handler);

	/* open all devices; if any fails, will just quit */
	if (openDevices() < 0)
	{
		return -1;
	}
	dumpHeap();

	printf("Harmonizer-like sequence\n" );
	setupDemuxPlay(0, 0, currentChannelIndex);      nanosleep(&sleeptime, 0);

	setupDemuxPlay(1, 1, currentChannelIndex2);      nanosleep(&sleeptime, 0); 

	setupDemuxRecord(2);    nanosleep(&sleeptime, 0);

	startDemux(0);          nanosleep(&sleeptime, 0);
	setupClockSync(0);      nanosleep(&sleeptime, 0);
	setupVideoDecoder(0, currentChannelIndex);    nanosleep(&sleeptime, 0);

	startDemux(1);          nanosleep(&sleeptime, 0);
	setupClockSync(1);      nanosleep(&sleeptime, 0);
	setupVideoDecoder(1, currentChannelIndex2);   nanosleep(&sleeptime, 0);

	/*
	 * Setup the Analog audio path: audiodecoder->audiomixer->audiooutput
	 */
	AudioDecoderGetCapsEx(0);
	AudioDecoderGetCapsEx(1);
	AudioDecoderGetCapsEx(2);
	AudioDecoderConfigEx_LivePlay(0 , channelTuningInfo[currentChannelIndex].audType); nanosleep(&sleeptime, 0);
	AudioDecoderConfigEx_LivePlay(1 , channelTuningInfo[currentChannelIndex2].audType); nanosleep(&sleeptime, 0);

	AudioMixerGetCaps(0);
	AudioMixerGetAudioDecoderConnectionIds(0);
	AudioMixerConnectInput(0, 0, 0);

	AudioMixerGetCaps(1);
	AudioMixerGetAudioDecoderConnectionIds(1);
	AudioMixerConnectInput(1, 0, 1); nanosleep(&sleeptime, 0);

	for (id = 0 ; id < NUM_AUDIO_OUTPUT_DEVICES ; id++) {
		AudioOutputGetCaps(id);
		AudioOutputGetConnectionNames(id);
		AudioOutputAttachSource(id /* outputId */, id /* mixerId */);
	}


#if 0 // starting decoders here will show B0147
	startDecoders(0);        nanosleep(&sleeptime, 0);
	startDecoders(1);        nanosleep(&sleeptime, 0);
#endif

#if !defined(TEST_DVD)
	setupSurfaceAttach(0);   nanosleep(&sleeptime, 0);
#endif
#if defined(TEST_DVD)
	setupSurfaceAttach(2);  nanosleep(&sleeptime, 0);
#endif

#if !defined(TEST_DVD)
	setupSurfaceVideoConfig(0);  nanosleep(&sleeptime, 0);
#endif

#if defined(TEST_DVD)
	setupSurfaceVideoConfig(2);  nanosleep(&sleeptime, 0);
#endif
	DencSetup();                nanosleep(&sleeptime, 0);

	canvas.height = 480;
	canvas.width = 720;
	setupBlenderCanvas(0, &canvas);

	setupBlender(VIDEO_SURFACE); nanosleep(&sleeptime, 0);


	// These NOT in H'r
	setupHdmi( fd_hdmi[0] );    nanosleep(&sleeptime, 0);
	setupSpdif();               nanosleep(&sleeptime, 0);
	setupSmartCardReaders();    nanosleep(&sleeptime, 0);

	/* Show RAM situation */
	dumpHeap();	nanosleep(&sleeptime, 0);

#if !defined(TEST_DVD)
	//stopDecoders(0);        nanosleep(&sleeptime, 0);

	printf( "\nChannel %d \'%s\'\n",
			currentChannelIndex, channelTuningInfo[currentChannelIndex].name );
	tuneAndSetPids(0, 0, 0, currentChannelIndex);
	demuxRunning[0] = 1;
	decodersRunning[0] = 1;

	//startDecoders(0);        nanosleep(&sleeptime, 0);	
	tuneAndSetPids(1, 1, 1, currentChannelIndex2);
	demuxRunning[1] = 1;
	decodersRunning[1] = 1;
#endif  /* TEST_DVD */	  

#if 1 // starting decoders is a workaround for B0147
	startDecoders(0);        nanosleep(&sleeptime, 0);
	startDecoders(1);        nanosleep(&sleeptime, 0);
#endif

	/* Set main video to full-screen */
	setWindows( fd_surface[VIDEO_SURFACE], (void*)1 );

	ShowChannelList();
	showCmds();

	while (flag)
	{
		printf("\nEnter command ('?' for help): ");
		(void) fgets(cmd, sizeof(cmd), stdin);
		/* Get parameters following the single-character command
		 *  Eg. > g14 => tune to Ch 14
		 */
		cmd[strlen(cmd) - 1] = '\0';
		tempIntVal = 0x00;
		sscanf(&cmd[1], "%d", &tempIntVal);
		printf("\n");

		switch (cmd[0])
		{
			case '-':
				{
					static SPDIFAttachments sa = {0, 0};
					sa.audioMixerId ^= 1;
					if (ioctl (fd_spdif[0], SPDIF_FORMATTER_ATTACH, &sa) < 0) 
					{
						printf ("\n*E* SPDIF_FORMATTER_ATTACH errno %d (%s)\n", errno, errno2String() );
					}   

					printf("changing S/PDIF to decoder %d\n", sa.audioMixerId);
				}
				break;

			case '`':
			case '~':
				ShowChannelList();
				break;

			case 'G':
				currentChannelIndex2 = tempIntVal % NUMBER_OF_CHANNELS;
				goto change_channel2;

			case ')':
				{
					if (cmd[1] != '\0') {
						currentChannelIndex2 += tempIntVal;
					} else {
						currentChannelIndex2++;
					}
					currentChannelIndex2 = currentChannelIndex2 % NUMBER_OF_CHANNELS;
change_channel2:
					printf( "Channel %d \'%s\'\n",
							currentChannelIndex2, channelTuningInfo[currentChannelIndex2].name );
					stopDecoders(1);
					AudioDecoderConfigEx_LivePlay(1, channelTuningInfo[currentChannelIndex2].audType);
					tuneAndSetPids(1, 1, 1, currentChannelIndex2);
					setupVideoDecoder(1, currentChannelIndex2);
					startDecoders(1);
					break;
				}

			case '!':
				currentChannelIndex2--;
				if( currentChannelIndex2 < 0 )
				{
					currentChannelIndex2 = NUMBER_OF_CHANNELS - 1;
				}
				goto change_channel2 ;

			case '0':
				{
					if (cmd[1] != '\0') {
						currentChannelIndex += tempIntVal;
					} else {
						currentChannelIndex++;
					}
					currentChannelIndex = currentChannelIndex % NUMBER_OF_CHANNELS;
change_channel:
					printf( "Channel %d \'%s\'\n",
							currentChannelIndex, channelTuningInfo[currentChannelIndex].name );
					stopDecoders(0);
					AudioDecoderConfigEx_LivePlay(0, channelTuningInfo[currentChannelIndex].audType);
					tuneAndSetPids(0, 0, 0, currentChannelIndex);
					setupVideoDecoder(0, currentChannelIndex);
					startDecoders(0);
					break;
				}

			case '1':
				if (cmd[1] != '\0') {
					tempIntVal %= NUMBER_OF_CHANNELS;
					currentChannelIndex += (NUMBER_OF_CHANNELS - tempIntVal);
				} else {
					currentChannelIndex += NUMBER_OF_CHANNELS - 1;
				}
				currentChannelIndex %= NUMBER_OF_CHANNELS;
				goto change_channel ;

			case 'g':
				currentChannelIndex = tempIntVal % NUMBER_OF_CHANNELS;
				goto change_channel ;

			case '2':
				printf("Enter Frontend Number:  ");
				(void) fgets(command, sizeof(command), stdin);
				sscanf(command, "%d", (int*)&temp);
				if (temp > 1)
				{
					printf ("*E*, Frontend %d is not a valid device\n", temp);
					break;
				}
				if (demuxSetTsChannel(0, temp) != 0)
				{
					printf("demux 1 ts channel setup failed\n");
				}
				break;

			case '3':
				startDemux(0);
				demuxRunning[0] = 1;
				break;

			case '#':
				startDemux(1);
				demuxRunning[1] = 1;
				break;

			case '4':
				stopDemux(0);
				demuxRunning[0] = 0;
				break;

			case '$':
				stopDemux(1);
				demuxRunning[1] = 0;
				break;

			case '5':
				startDecoders(0);
				decodersRunning[0] = 1;
				break;

			case '%':
				startDecoders(1);
				decodersRunning[1] = 1;
				break;

			case '6':
				stopDecoders(0);
				decodersRunning[0] = 0;
				break;

			case '^':
				stopDecoders(1);
				decodersRunning[1] = 0;
				break;

			case '7':
				testOSD();
				break;

			case '8':
				getAVBuf(0);
				break;

			case '*':
				getAVBuf(1);
				break;

			case '9':
				getTunerStatus(0);
				break;  
            
        case 'C':
            if (tempIntVal < NUM_DEMUX_DEVICES) {
                printf("Testing ClockSync%d...\n", tempIntVal);
                testClockSyncTimer(tempIntVal);
            }
            break;

			case '(':
				getTunerStatus(1);
				break;  

			case 'a':
				if (tempIntVal < NUM_DEMUX_DEVICES) {
					printf("Testing Demux%d Remux...\n", tempIntVal);
					testDemuxRemux(tempIntVal);
				}
				break;

			case 'f':
				if (tempIntVal < NUM_DEMUX_DEVICES) {
					printf("Testing Demux%d Chunk Input...\n", tempIntVal);
					testDemuxChunkInput(tempIntVal);
				}
				break;

			case 'z':
				testRecord2Play1();
				break;

			case 'h':
				if (tempIntVal < NUM_DEMUX_DEVICES) {
					printf("Testing Demux%d Section Filters...\n", tempIntVal);
					testSectionFilters(tempIntVal);
				}
				break;

			case 'i':
				printf("Enter playback speed:  ");
				(void) fgets(command, sizeof(command), stdin);
				sscanf(command, "%d", (int*)&playbackSpeed);
				break;

			case 'j':
				if (tempIntVal < NUM_DEMUX_DEVICES) {
					printf("Testing Demux%d Section PAT...\n", tempIntVal);
					testSectionPAT(tempIntVal);
				}
				break;

			case 'k':
				if (tempIntVal < NUM_DEMUX_DEVICES) {
					printf("Testing Demux%d Section ECM...\n", tempIntVal);
					testSectionECM(tempIntVal);
				}
				break;

			case 'l':
				testSmartCardEvents();
				break;

#ifdef AUDIO_MIXER_TESTS
			case 'm':
				AudioMixerProcessUserCmd(cmd);
				break;
#endif
#ifdef AUDIO_OUTPUT_TESTS
			case 'n':
				AudioOutputProcessUserCmd(cmd);
				break;
#endif
#ifdef AUDIO_DECODER_TESTS
			case 'o':
				AudioDecoderProcessUserCmd(cmd);
				break;
#endif
#ifdef RASP_TEST
			case 'r':
				RaspProcessUserCmd(cmd);
				break;
#endif

			case 'q':
				flag = 0;
				break;

			case 's':
				testStep();
				break;

#if defined(TEST_DVD)
			case 'v':
				dvdPlaybackStart();
				break;

			case 'V':
				dvdPlaybackStop();
				break;
#endif

			case 'y':
				spdifMute();
				break ;            

			case '?':
				showCmds();
				break;

			default:
				break;

			case 'A':
				GetVideoParams(0);
				break;

			case 'R':
				testRemod();
				break;

			case 'S':
				setWindows( fd_surface[VIDEO_SURFACE], NULL );
				break;

			case 'T':
				{
					uint32_t a, r, g, b ;
					BlenderBackgroundColour bbc ;

					bbc.format = PIXEL_FORMAT_ARGB32_PACKED ;

					a = getInt( "A", 255,0,255);
					r = getInt( "R", 128,0,255);
					g = getInt( "G", 128,0,255);
					b = getInt( "B", 128,0,255);
					bbc.colour = (a << 24) + (r << 16) + (g << 8) + b ;

					if( ioctl( fd_blender[0], BLENDER_SET_BACKGROUND_COLOUR, &bbc ) < 0 ) {
						printf( "ioctl() failed - %s\n", errno2String() );
					}
				} break ;

			case 'V':
				DencVbiDataTest();
				break;

			case 'Z' : {
						   int m = getInt( "Zmode", 0, 0,4 );
						   setupBlender( m );
						   break ;
					   }
		} // switch
	}  // while

	if( decodersRunning[0] != 0 )
	{
		stopDecoders(0);
	}

	if( decodersRunning[1] != 0 )
	{
		stopDecoders(1);
	}

	if( demuxRunning[0] != 0 )
	{
		stopDemux(0);
	}
	if( demuxRunning[1] != 0 )
	{
		stopDemux(1);
	}

	shutdownVideoOut();
	closeDevices();

	return 0;
}

#if defined( SPINTO_TUNER_DEBUG_CODE )
static void* tunerPollThread( void * arg )
{
	struct pollfd tPoll;
	int rc ;
	int uparam = (TUNER_EVENT_CARRIER_LOCKED|TUNER_EVENT_DEMOD_LOCKED|TUNER_EVENT_SYNC_LOCKED);

	printf("TUNER_SUBSCRIBE_EVENTS\n");

	if( ioctl( fd_fe[0], TUNER_SUBSCRIBE_EVENTS, uparam ) < 0 ) {
		printf("*E*, ioctl(TUNER_SUBSCRIBE_EVENTS) failed -- %s\n", errno2String() );
		return (void*)0 ;
	}
	tPoll.fd = fd_fe[0];
	tPoll.events = POLLIN;
	tPoll.revents = 0x00;

	while( *(int*)arg == 0 ) {
		int events ;
		/* 0.5 second interval */
		rc = poll( &tPoll, 1, 500 );
		if( rc == 0 )
			printf("*E*, poll timed out\n");
		else {
			if( ioctl( fd_fe[0], TUNER_GET_EVENTS, &events ) < 0 ) {
				printf("*E*, ioctl(TUNER_GET_EVENTS) failed -- %s\n", errno2String() );
			}
			else {
				printf(".. EVENTS = 0x%x\n", events);
			}
		}
	}
	return 0;
}
#endif
	
uint getInt(    char *s,    // Prompt
		uint def,   // Default
		uint min,   // Minimum
		uint max )  // Maximum
{
	unsigned char in[10];
	while (1)
	{
		printf( "%s [%d]:", s, def );
		(void) fgets(in, sizeof(in), stdin);
		if( 0 == strlen(in) )   // Just Return
		{
			return def;
		}
		sscanf( in, "%d", &def );
		if( def >= min && def <= max )
		{
			break;
		}
	}
	return def ;
}

void GetCurrentAVPCRPid(int demuxId, uint16_t *videoPid, uint16_t *audioPid, uint16_t *pcrPid)
{
	if (videoPid) {
		*videoPid = vidPidList[demuxId];
	}

	if (audioPid) {
		*audioPid = audPidList[demuxId];
	}

	if (pcrPid) {
		*pcrPid = pcrPidList[demuxId];
	}
}

static int setupBlenderCanvas(int blender, Dimension *pCanvas)
{
	printf("BLENDER_SET_CANVAS_DIMENSIONS BEFORE \n");
	if (ioctl(fd_blender[blender], BLENDER_SET_CANVAS_DIMENSIONS, pCanvas) < 0)
	{
		printf ("*E*, ioctl(BLENDER_SET_CANVAS_DIMENSIONS) -- %s\n", errno2String());
		return -1;
	}
	printf("BLENDER_SET_CANVAS_DIMENSIONS AFTER\n");

	return 0;
}



