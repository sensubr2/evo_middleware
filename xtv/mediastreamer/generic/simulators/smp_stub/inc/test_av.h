#include <stdint.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#ifdef STBS
#include <poll.h>
#else
#include <sys/poll.h>
#endif
#include <time.h>
#include <sys/wait.h>
#include <sys/mman.h>
#include <semaphore.h>
#include <pthread.h>
#include <sys/select.h>
#include <stdlib.h>

#include <errno.h>

#ifndef STBS
#include <signal.h>
#endif

#include <nds_devices.h>

#include <platform_config.h>
#include <audiodecoder.h>
#include <audiomixer.h>
#include <blender.h>
#include <blitter.h>
#include <clock_intf.h>
#include <clocksync.h>
#include <decoderstreamformat.h>
#include <demuxchunkinput.h>
#include <demuxclockfilter.h>
#include <demuxcommon.h>
#include <demuxelementaryfilter.h>
#include <demuxoutput.h>
#include <demuxremux.h>
#include <demuxsectionfilter.h>
#include <demuxtpidfilter.h>
#include <digitiser.h>
#include <dvihdmi.h>
#include <frontendcommon.h>
#include <lnb.h>
#include <remod.h>
#include <screader.h>
#include <spdifformatter.h>
#include <surface.h>
#include <tuner.h>
#include <videodecoder.h>
#include <audiooutput.h>
#include <raspdemuxraspcontrol.h>
#include <raspdemuxrasp.h>
#include <raspdemuxraspindexer.h>
#include <iframedecoder.h>

#include "denc.h"
#include "hddac.h"
#include <scart.h>
#include <digitaloutput.h>
#include "platform_config.h"

#include "hdmi.h"

#define AUDIO_DECODER_TESTS
#define RASP_TEST
#define AUDIO_MIXER_TESTS
#define AUDIO_OUTPUT_TESTS
#define DENC_TESTS


extern int fd_audiooutput[NUM_AUDIO_OUTPUT_DEVICES];

#ifdef AUDIO_DECODER_TESTS

/* TODO: Workaround for missing def from CDI headers. Remove later */
#define AUDIO_DECODER_CAPS_V0 0x01
#define AUDIO_DECODER_CAPS_V1 0x02

int AudioDecoderPrintHelp(void);
int AudioDecoderProcessUserCmd(char *cmd);
int AudioDecoderStart(int decId);
int AudioDecoderStop(int decId);
int AudioDecoderToneStart(int decId);
int AudioDecoderToneStop(int decId);
int AudioDecoderOpen(int decId);
int AudioDecoderClose(int decId);
int AudioDecoderGetCaps(int decId);
int AudioDecoderGetConnectionIds(int decId);
int AudioDecoderGetRateBufferState(int decId);
int AudioDecoderFlushRateBuffer(int decId);
int AudioDecoderHeavyCompressionControl(int decId, bool enable);
int AudioDecoderDynamicRangeControl(int decId, bool enable);
int AudioDecoderDialogNormalizationControl(int decId, bool enable);
int AudioDecoderDynamicRangeConfigureTest(int decId);
int AudioDecoderDynamicRangeConfigure(int decId, uint8_t cutFactor, uint8_t boostFactor);
int AudioDecoderGetCapsExVersions(int decId);
int AudioDecoderGetCapsEx(int decId);
int AudioDecoderConfig_LivePlay(int decId, uint32_t encodedFormat);
int AudioDecoderConfig_Playback(int decId, uint32_t encodedFormat);
int AudioDecoderAttachClockSync(int decId, int clockSyncId);
int AudioDecoderConfigEx_LivePlay(int decId, uint32_t encodedFormat);
int AudioMixerGetCaps(int mixerId);
int AudioMixerGetAudioDecoderConnectionIds(int mixerId);
int AudioDecoderSubscribeEvents(int decId, int eventMask);
int AudioDecoderGetEvents(int decId, int *eventMask);
int AudioDecoderSetLowThreshold(int decId, size_t level);
int AudioDecoderPoll(int decId, int pollEvents, int timeout);
int AudioDecoderGetConnectionName(int decId);
#endif /* AUDIO_DECODER_TESTS */

#ifdef RASP_TEST
int RaspPrintHelp(void);
int RaspProcessUserCmd(char *cmd);
int RaspInit(int demuxId, bool bIndexer);
int RaspShutdown(int demuxId, bool bIndexer);
int RaspEventReadStart(int demuxId, bool bIndexer);
int RaspEventReadStop(int demuxId);
int RaspStart(int demuxId, bool bIndexer); 
int RaspStop(int demuxId, bool bIndexer);
int RaspGetTPAndTime(int demuxId, bool bIndexer);
int RaspConfigure(
		int demuxId,
		bool bIndexer,
		uint32_t raspDataThreshold,
		uint32_t tpidIndependentEvents,
		uint32_t  tpidCount,
		uint32_t *eventMaskList,
		uint32_t *payloadMaskList,
		uint32_t *tpidList);
void *RaspEventReadDummyThread(void *data);
void RaspEventReadThread(int demuxId, bool bIndexer, uint32_t thresholdEventCount);
int RaspReplaceTP(int demuxId, uint32_t tpid, uint32_t tpReplaceID, uint32_t fromByte, uint32_t numBytes, uint8_t *replaceData);

#endif

#ifdef AUDIO_MIXER_TESTS
int AudioMixerPrintHelp(void);
int AudioMixerProcessUserCmd(char *cmd);
int AudioMixerConnectInput(int mixerId, int portId, int decId);
int AudioMixerSetAttenuation(int mixerId, int portId, int attenuation);
int AudioMixerConnectOutput(int mixerId, int outputId);
int AudioMixerOpen(int mixerId);
int AudioMixerClose(int mixerId);
#endif

#ifdef AUDIO_OUTPUT_TESTS
int AudioOutputPrintHelp(void);
int AudioOutputProcessUserCmd(char *cmd);
int AudioOutputOpen(int outputId);
int AudioOutputClose(int outputId);
int AudioOutputGetCaps(int outputId);
int AudioOutputGetConnectionNames(int outputId);
int AudioOutputAttachSource(int outputId, int mixerId);
int AudioOutputSpeakersConfigure(int outputId);
int AudioOutputSetAttenuation(int outputId, uint16_t attenuationDb);
int AudioOutputSetDelay(int outputId, uint16_t delayMilliSec);
int AudioOutputMuteControl(int outputId, bool muteControl);
#endif

#ifdef DENC_TESTS
void DencOpen( void );
void DencClose( void );
void DencSetup( void );
void DencVbiDataTest( void );
#endif

extern char* errno2String(void);
extern int openDevice(char * majordev, int majorinstance, 
                             char * minordev, int minorinstance, int my_access);
extern void GetCurrentAVPCRPid(int demuxId, uint16_t *videoPid, uint16_t *audioPid, uint16_t *pcrPid);

