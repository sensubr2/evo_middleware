#include "test_av.h"

int fd_aud[NUM_AUDIODECODER_DEVICES];

#ifdef AUDIO_DECODER_TESTS
int AudioDecoderPrintHelp(void)
{
	printf("\n");
	printf("=========================================\n");
	printf("Audio Decoder Test Options\n");
	printf("-----------------------------------------\n");
	printf("Press 'oN0' : AUD_DEC N: Decoder Start\n");
	printf("Press 'oN1' : AUD_DEC N: Decoder Stop\n");
	printf("Press 'oN2' : AUD_DEC N: Tone Start\n");
	printf("Press 'oN3' : AUD_DEC N: Tone Stop\n");
	printf("Press 'oN4' : AUD_DEC N: Open\n");
	printf("Press 'oN5' : AUD_DEC N: Close\n");
	printf("Press 'oN6' : AUD_DEC N: Get Caps\n");
	printf("Press 'oN7' : AUD_DEC N: Get Clock Sync Connection Ids\n");
	printf("Press 'oN8' : AUD_DEC N: Get Rate Buffer State\n");
	printf("Press 'oN9' : AUD_DEC N: Flush Rate Buffer\n");
	printf("Press 'oNa0': AUD_DEC N: Heavy Compression Mode [OFF]\n");
	printf("Press 'oNa1': AUD_DEC N: Heavy Compression Mode [ON]\n");
	printf("Press 'oNb0': AUD_DEC N: Dynamic Range Control [OFF]\n");
	printf("Press 'oNb1': AUD_DEC N: Dynamic Range Control [ON]\n");
	printf("Press 'oNc0': AUD_DEC N: Dialog Normalization Control [OFF]\n");
	printf("Press 'oNc1': AUD_DEC N: Dialog Normalization Control [ON]\n");
	printf("Press 'oNd' : AUD_DEC N: Dynamic Range Configure\n");
	printf("Press 'oNe' : AUD_DEC N: Get Caps Ex Versions\n");
	printf("Press 'oNf' : AUD_DEC N: Get Caps Ex\n");
	printf("Press 'oNg' : AUD_DEC N: Config for live play\n");
	printf("Press 'oNh' : AUD_DEC N: Config Ex for live play\n");
	printf("Press 'oNi0': AUD_DEC N: Attach Clock Sync 0\n");
	printf("Press 'oNi1': AUD_DEC N: Attach Clock Sync 1\n");
	printf("Press 'oNj0': AUD_DEC N: Subscribe LOW_THRESHOLD_CROSSED\n");
	printf("Press 'oNj1': AUD_DEC N: Subscribe UNRECOVERABLE_ERROR\n");
	printf("Press 'oNj2': AUD_DEC N: Subscribe LOW_THRESHOLD_CROSSED + UNRECOVERABLE_ERROR\n");
	printf("Press 'oNk' : AUD_DEC N: Get Events\n");
	printf("Press 'oNl' : AUD_DEC N: Set Low Threshold\n");
	printf("Press 'oNm' : AUD_DEC N: Poll\n");
	printf("Press 'oNn' : AUD_DEC N: GetConnectionName\n");
	printf("=========================================\n");
	printf("\n");
	printf("\n");
	
	return 0;
}

int AudioDecoderProcessUserCmd(char *cmd)
{
#define AD_ID(cmd) (cmd[1] - 0x30)

	printf("AUDIO User Command is : [%s]\n", cmd);
	if (strcmp(cmd, "o") == 0) {
		AudioDecoderPrintHelp();
	} else if ( (strcmp(cmd, "o00") == 0) || (strcmp(cmd, "o10") == 0) || (strcmp(cmd, "o20") == 0) ) {
		AudioDecoderStart(AD_ID(cmd));
	} else if ( (strcmp(cmd, "o01") == 0) || (strcmp(cmd, "o11") == 0) || (strcmp(cmd, "o21") == 0) ) {
		AudioDecoderStop(AD_ID(cmd));
	} else if ( (strcmp(cmd, "o02") == 0) || (strcmp(cmd, "o12") == 0) || (strcmp(cmd, "o22") == 0) ) {
		AudioDecoderToneStart(AD_ID(cmd));
	} else if ( (strcmp(cmd, "o03") == 0) || (strcmp(cmd, "o13") == 0) || (strcmp(cmd, "o23") == 0) ) {
		AudioDecoderToneStop(AD_ID(cmd));
	} else if ( (strcmp(cmd, "o04") == 0) || (strcmp(cmd, "o14") == 0) || (strcmp(cmd, "o24") == 0) ) {
		AudioDecoderOpen(AD_ID(cmd));
	} else if ( (strcmp(cmd, "o05") == 0) || (strcmp(cmd, "o15") == 0) || (strcmp(cmd, "o25") == 0) ) {
		AudioDecoderClose(AD_ID(cmd));
	} else if ( (strcmp(cmd, "o06") == 0) || (strcmp(cmd, "o16") == 0) || (strcmp(cmd, "o26") == 0) ) {
		AudioDecoderGetCaps(AD_ID(cmd));
	} else if ( (strcmp(cmd, "o07") == 0) || (strcmp(cmd, "o17") == 0) || (strcmp(cmd, "o27") == 0) ) {
		AudioDecoderGetConnectionIds(AD_ID(cmd));
	} else if ( (strcmp(cmd, "o08") == 0) || (strcmp(cmd, "o18") == 0) || (strcmp(cmd, "o28") == 0) ) {
		AudioDecoderGetRateBufferState(AD_ID(cmd));
	} else if ( (strcmp(cmd, "o09") == 0) || (strcmp(cmd, "o19") == 0) || (strcmp(cmd, "o29") == 0) ) {
		AudioDecoderFlushRateBuffer(AD_ID(cmd));
	} else if (
			(strcmp(cmd, "o0a0") == 0) || (strcmp(cmd, "o1a0") == 0) || (strcmp(cmd, "o2a0") == 0) ||
			(strcmp(cmd, "o0a1") == 0) || (strcmp(cmd, "o1a1") == 0) || (strcmp(cmd, "o2a1") == 0) 
		) {
		AudioDecoderHeavyCompressionControl(AD_ID(cmd), cmd[3] - '0');
	} else if (
			(strcmp(cmd, "o0b0") == 0) || (strcmp(cmd, "o1b0") == 0) || (strcmp(cmd, "o2b0") == 0) ||
			(strcmp(cmd, "o0b1") == 0) || (strcmp(cmd, "o1b1") == 0) || (strcmp(cmd, "o2b1") == 0) 
		) {
		AudioDecoderDynamicRangeControl(AD_ID(cmd), cmd[3] - '0');
	} else if (
			(strcmp(cmd, "o0c0") == 0) || (strcmp(cmd, "o1c0") == 0) || (strcmp(cmd, "o2c0") == 0) ||
			(strcmp(cmd, "o0c1") == 0) || (strcmp(cmd, "o1c1") == 0) || (strcmp(cmd, "o2c1") == 0) 
		) {
		AudioDecoderDialogNormalizationControl(AD_ID(cmd), cmd[3] - '0');
	} else if ( (strcmp(cmd, "o0d") == 0) || (strcmp(cmd, "o1d") == 0) || (strcmp(cmd, "o2d") == 0) ) {
		AudioDecoderDynamicRangeConfigureTest(AD_ID(cmd));
	} else if ( (strcmp(cmd, "o0e") == 0) || (strcmp(cmd, "o1e") == 0) || (strcmp(cmd, "o2e") == 0) ) {
		AudioDecoderGetCapsExVersions(AD_ID(cmd));
	} else if ( (strcmp(cmd, "o0f") == 0) || (strcmp(cmd, "o1f") == 0) || (strcmp(cmd, "o2f") == 0) ) {
		AudioDecoderGetCapsEx(AD_ID(cmd));
	} else if ( (strcmp(cmd, "o0g") == 0) || (strcmp(cmd, "o1g") == 0) || (strcmp(cmd, "o2g") == 0) ) {
		AudioDecoderConfig_LivePlay(AD_ID(cmd), 0 /* TODO: */);
	} else if ( (strcmp(cmd, "o0h") == 0) || (strcmp(cmd, "o1h") == 0) || (strcmp(cmd, "o2h") == 0) ) {
		AudioDecoderConfigEx_LivePlay(AD_ID(cmd), 0 /* TODO: */);
	} else if (
			(strcmp(cmd, "o0i0") == 0) || (strcmp(cmd, "o1i0") == 0) || (strcmp(cmd, "o2i0") == 0) ||
			(strcmp(cmd, "o0i1") == 0) || (strcmp(cmd, "o1i1") == 0) || (strcmp(cmd, "o2i1") == 0) 
		) {
		AudioDecoderAttachClockSync(AD_ID(cmd), cmd[3] - '0');
	} else if (
			(strcmp(cmd, "o0j0") == 0) || (strcmp(cmd, "o1j0") == 0) || (strcmp(cmd, "o2j0") == 0) ||
			(strcmp(cmd, "o0j1") == 0) || (strcmp(cmd, "o1j1") == 0) || (strcmp(cmd, "o2j1") == 0) ||
			(strcmp(cmd, "o0j2") == 0) || (strcmp(cmd, "o1j2") == 0) || (strcmp(cmd, "o2j2") == 0) 
		) {
		switch (cmd[3] - '0') {
			case 0: AudioDecoderSubscribeEvents(AD_ID(cmd), AUDIO_DECODER_EVENT_LOW_THRESHOLD_CROSSED); break;
			case 1: AudioDecoderSubscribeEvents(AD_ID(cmd), AUDIO_DECODER_EVENT_UNRECOVERABLE_ERROR); break;
			case 2: AudioDecoderSubscribeEvents(AD_ID(cmd), AUDIO_DECODER_EVENT_LOW_THRESHOLD_CROSSED | AUDIO_DECODER_EVENT_UNRECOVERABLE_ERROR); break;
		}
	} else if ( (strcmp(cmd, "o0k") == 0) || (strcmp(cmd, "o1k") == 0) || (strcmp(cmd, "o2k") == 0) ) {
		AudioDecoderGetEvents(AD_ID(cmd), NULL);
	} else if ( (strcmp(cmd, "o0l") == 0) || (strcmp(cmd, "o1l") == 0) || (strcmp(cmd, "o2l") == 0) ) {
		size_t level;
		int ilevel;

		printf("Enter the Audio decoder threshold: ");
		scanf("%d", &ilevel);
		level = ilevel;
		AudioDecoderSetLowThreshold(AD_ID(cmd), level);
	} else if ( (strcmp(cmd, "o0m") == 0) || (strcmp(cmd, "o1m") == 0) || (strcmp(cmd, "o2m") == 0) ) {
		int i;
		int iTime;
		int iCount;

		printf("Enter the Audio decoder poll timeout: ");
		scanf("%d", &iTime);

		printf("Enter the Number of times to repeat this test: ");
		scanf("%d", &iCount);

		for (i = 0 ; i < iCount ; i++) {
			AudioDecoderPoll(AD_ID(cmd), POLLPRI, iTime);
			AudioDecoderGetEvents(AD_ID(cmd), NULL);
			AudioDecoderGetRateBufferState(AD_ID(cmd));
		}
	} else if ( (strcmp(cmd, "o0n") == 0) || (strcmp(cmd, "o1n") == 0) || (strcmp(cmd, "o2n") == 0) ) {
		AudioDecoderGetConnectionName(AD_ID(cmd));
	} else {
		AudioDecoderPrintHelp();
	}

	return 0;
}

int AudioDecoderStart(int decId)
{
	int rc;

	rc = ioctl(fd_aud[decId], AUDIO_DECODER_START);
	if ( rc != 0) {
		printf("ERROR: AUDIODECODER%d: ioctl(AUDIO_DECODER_START) errno=%s\n", decId, errno2String() );
		return -1;
	}

	return 0;
}

int AudioDecoderStop(int decId)
{
	int rc;

	rc = ioctl(fd_aud[decId], AUDIO_DECODER_STOP);
	if ( rc != 0) {
		printf("ERROR: AUDIODECODER%d: ioctl(AUDIO_DECODER_STOP) errno=%s\n", decId, errno2String() );
		return -1;
	}

	return 0;
}

int AudioDecoderToneStart(int decId)
{
	int rc;
	AudioDecoderTone adTone;

	adTone.frequency = 1000;

	rc = ioctl(fd_aud[decId], AUDIO_DECODER_START_TONE, &adTone);
	if ( rc != 0) {
		printf("ERROR: AUDIODECODER%d: ioctl(AUDIO_DECODER_START_TONE) errno=%s\n", decId, errno2String() );
		return -1;
	}

	return 0;
}

int AudioDecoderToneStop(int decId)
{
	int rc;

	rc = ioctl(fd_aud[decId], AUDIO_DECODER_STOP_TONE);
	if ( rc != 0) {
		printf("ERROR: AUDIODECODER%d: ioctl(AUDIO_DECODER_STOP_TONE) errno=%s\n", decId, errno2String() );
		return -1;
	}

	return 0;
}

int AudioDecoderGetRateBufferState(int decId)
{
	int rc;

	AudioDecoderRateBufferState arbState;

	rc = ioctl(fd_aud[decId], AUDIO_DECODER_GET_RATE_BUFFER_STATE, &arbState);
	if ( rc != 0) {
		printf("ERROR: AUDIODECODER%d: ioctl(AUDIO_DECODER_SET_DECODING_MODE) errno=%s\n", decId, errno2String());
		return -1;
	} else {
		printf("INFO : AUDIODECODER%d: Rate Buffer : level = %ld\n", decId, (long)arbState.currentLevel);
		printf("INFO : AUDIODECODER%d: Rate Buffer : size  = %ld\n", decId, (long)arbState.size);
	}

	return 0;
}

int AudioDecoderOpen(int decId)
{
	fd_aud[decId] = openDevice("audiodecoder", decId, 0, -1, O_RDWR);
	if ( fd_aud[decId] < 0) {
		printf("ERROR: AUDIODECODER%d: open() failed\n", decId);
		return -1;
	}

	return 0;
}

int AudioDecoderClose(int decId)
{
	int rc;

	rc = close(fd_aud[decId]);
	if ( rc != 0) {
		printf("ERROR: AUDIODECODER%d: close() errno=%s\n", decId, errno2String() );
		return -1;
	}

	return 0;
}

int AudioDecoderGetCaps(int decId)
{
	int rc;
	AudioDecoderCaps adCaps;

	rc = ioctl(fd_aud[decId], AUDIO_DECODER_GET_CAPS, &adCaps);
	if ( rc != 0) {
		printf("ERROR: AUDIODECODER%d: ioctl(AUDIO_DECODER_GET_CAPS) errno=%s\n", decId, errno2String() );
		return -1;
	}

	printf("=================== AUDIO DECODER %d Caps =====================\n", decId);
	printf("INFO : AUDIODECODER%d: CAPS: encodedFormats             = 0x%.8X\n" , decId, adCaps.encodedFormats);
	printf("INFO : AUDIODECODER%d: CAPS: streamFormats              = 0x%.8X\n" , decId, adCaps.streamFormats);
	printf("INFO : AUDIODECODER%d: CAPS: toneFlags                  = 0x%.8X\n" , decId, adCaps.toneFlags);
	printf("INFO : AUDIODECODER%d: CAPS: toneFrequencyMin           = %u\n"     , decId, adCaps.toneFrequencyMin);
	printf("INFO : AUDIODECODER%d: CAPS: toneFrequencyMax           = %u\n"     , decId, adCaps.toneFrequencyMax);
	printf("INFO : AUDIODECODER%d: CAPS: toneFrequencyStep          = %u\n"     , decId, adCaps.toneFrequencyStep);
	printf("INFO : AUDIODECODER%d: CAPS: pcmFlags                   = 0x%.8X\n" , decId, adCaps.pcmFlags);
	printf("INFO : AUDIODECODER%d: CAPS: pcmSampleRates             = 0x%.8X\n" , decId, adCaps.pcmSampleRates);
	printf("INFO : AUDIODECODER%d: CAPS: pcmSampleSizes             = 0x%.8X\n" , decId, adCaps.pcmSampleSizes);
	printf("INFO : AUDIODECODER%d: CAPS: playFromMemory             = %hhu\n"   , decId, adCaps.playFromMemory);
	printf("INFO : AUDIODECODER%d: CAPS: dynamicRangeControl        = %hhu\n"   , decId, adCaps.dynamicRangeControl);
	printf("INFO : AUDIODECODER%d: CAPS: dialogNormalizationControl = %hhu\n"   , decId, adCaps.dialogNormalizationControl);
	printf("INFO : AUDIODECODER%d: CAPS: numClockSyncConnections    = %hhu\n"   , decId, adCaps.numClockSyncConnections);
	printf("--------------------------------------------------------------\n");

	return 0;
}

int AudioDecoderGetConnectionIds(int decId)
{
	int rc;
	int i;
	AudioDecoderCaps adCaps;
	int clockSyncIdList[10];

	rc = ioctl(fd_aud[decId], AUDIO_DECODER_GET_CAPS, &adCaps);
	if ( rc != 0) {
		printf("ERROR: AUDIODECODER%d: ioctl(AUDIO_DECODER_GET_CAPS) errno=%s\n", decId, errno2String() );
		return -1;
	}

	rc = ioctl(fd_aud[decId], AUDIO_DECODER_GET_CLOCK_SYNC_CONNECTION_IDS, &clockSyncIdList);
	if ( rc != 0) {
		printf("ERROR: AUDIODECODER%d: ioctl(AUDIO_DECODER_GET_CAPS) errno=%s\n", decId, errno2String() );
		return -1;
	}

	printf("INFO :========== AUDIO DECODER %d ClockSyncConnctionIds =============\n", decId);
	for (i = 0 ; i < adCaps.numClockSyncConnections ; i++) {
		printf("INFO : AUDIODECODER%d: clockSyncConnectionId[%d] = %d\n", decId, i, clockSyncIdList[i]);
	}
	printf("INFO :--------------------------------------------------------------\n");

	return 0;
}

int AudioDecoderFlushRateBuffer(int decId)
{
	int rc;

	rc = ioctl(fd_aud[decId], AUDIO_DECODER_FLUSH_RATE_BUFFER);
	if ( rc != 0) {
		printf("ERROR: AUDIODECODER%d: ioctl(AUDIO_DECODER_FLUSH_RATE_BUFFER) errno=%s\n", decId, errno2String() );
		return -1;
	}

	return 0;
}

int AudioDecoderHeavyCompressionControl(int decId, bool enable)
{
	int rc;

	rc = ioctl(fd_aud[decId], AUDIO_DECODER_HEAVY_COMPRESSION_MODE_CONTROL, enable);
	if ( rc != 0) {
		printf("ERROR: AUDIODECODER%d: ioctl(AUDIO_DECODER_HEAVY_COMPRESSION_MODE_CONTROL) errno=%s\n", decId, errno2String() );
		return -1;
	}

	return 0;
}

int AudioDecoderDynamicRangeControl(int decId, bool enable)
{
	int rc;

	rc = ioctl(fd_aud[decId], AUDIO_DECODER_DYNAMIC_RANGE_CONTROL, enable);
	if ( rc != 0) {
		printf("ERROR: AUDIODECODER%d: ioctl(AUDIO_DECODER_DYNAMIC_RANGE_CONTROL) errno=%s\n", decId, errno2String() );
		return -1;
	}

	return 0;
}

int AudioDecoderDialogNormalizationControl(int decId, bool enable)
{
	int rc;

	rc = ioctl(fd_aud[decId], AUDIO_DECODER_DIALOG_NORMALIZATION_CONTROL, enable);
	if ( rc != 0) {
		printf("ERROR: AUDIODECODER%d: ioctl(AUDIO_DECODER_DIALOG_NORMALIZATION_CONTROL) errno=%s\n", decId, errno2String() );
		return -1;
	}

	return 0;
}

int AudioDecoderDynamicRangeConfigureTest(int decId)
{
	int i;
	int j;

	for (i = 0; i < 256 ; i+=5) {
		for (j = 0; j < 256 ; j+=5) {
			printf("INFO : AUDIODECODER%d: Setting cutFactor=%3d boostFactor=%3d\n", decId, i, j);
			AudioDecoderDynamicRangeConfigure(decId, i, j);
		}
	}

	return 0;
}

int AudioDecoderDynamicRangeConfigure(int decId, uint8_t cutFactor, uint8_t boostFactor)
{
	int rc;
	AudioDecoderDynamicRange adDynRange;

	adDynRange.cutFactor = cutFactor;
	adDynRange.boostFactor = boostFactor;

	rc = ioctl(fd_aud[decId], AUDIO_DECODER_DYNAMIC_RANGE_CONFIGURE, &adDynRange);
	if ( rc != 0) {
		printf("ERROR: AUDIODECODER%d: ioctl(AUDIO_DECODER_DYNAMIC_RANGE_CONFIGURE) errno=%s\n", decId, errno2String() );
		return -1;
	}

	return 0;
}

int AudioDecoderGetCapsExVersions(int decId)
{
	int rc;
	uint32_t versions;

	rc = ioctl(fd_aud[decId], AUDIO_DECODER_GET_CAPS_EX_VERSIONS, &versions);
	if ( rc != 0) {
		printf("ERROR: AUDIODECODER%d: ioctl(AUDIO_DECODER_GET_CAPS_EX_VERSIONS) errno=%s\n", decId, errno2String() );
		return -1;
	}

	printf("INFO : AUDIODECODER%d: CAPS_EX_VERSIONS: versions = 0x%.8X\n", decId, versions);

	return 0;
}

int AudioDecoderGetCapsEx(int decId)
{
	int rc;
	uint32_t versions;
	AudioDecoderCapsEx adCaps;
	AudioDecoderCapsV1 v1Caps;
	AudioDecoderCapsV0 v0Caps;

	/* Get the cap versions */
	rc = ioctl(fd_aud[decId], AUDIO_DECODER_GET_CAPS_EX_VERSIONS, &versions);
	if ( rc != 0) {
		printf("ERROR: AUDIODECODER%d: ioctl(AUDIO_DECODER_GET_CAPS_EX_VERSIONS) errno=%s\n", decId, errno2String() );
		return -1;
	}
	printf("INFO : AUDIODECODER%d: CAPS_EX_VERSIONS: versions = 0x%.8X\n", decId, versions);

	if (versions & AUDIO_DECODER_CAPS_V0) {
		adCaps.version = AUDIO_DECODER_CAPS_V0;
		adCaps.capability = &v0Caps;
		adCaps.capabilitySize = sizeof(v0Caps);

		rc = ioctl(fd_aud[decId], AUDIO_DECODER_GET_CAPS_EX, &adCaps);
		if ( rc != 0) {
			printf("ERROR: AUDIODECODER%d: ioctl(AUDIO_DECODER_GET_CAPS_EX) errno=%s\n", decId, errno2String() );
			return -1;
		}

		printf("INFO :=================== AUDIO DECODER %d Ex Caps =====================\n", decId);
		printf("INFO : AUDIODECODER%d: EX CAPS V0: encodedFormats             = 0x%.8X\n" , decId, v0Caps.encodedFormats);
		printf("INFO : AUDIODECODER%d: EX CAPS V0: streamFormats              = 0x%.8X\n" , decId, v0Caps.streamFormats);
		printf("INFO : AUDIODECODER%d: EX CAPS V0: toneFlags                  = 0x%.8X\n" , decId, v0Caps.toneFlags);
		printf("INFO : AUDIODECODER%d: EX CAPS V0: toneFrequencyMin           = %u\n"     , decId, v0Caps.toneFrequencyMin);
		printf("INFO : AUDIODECODER%d: EX CAPS V0: toneFrequencyMax           = %u\n"     , decId, v0Caps.toneFrequencyMax);
		printf("INFO : AUDIODECODER%d: EX CAPS V0: toneFrequencyStep          = %u\n"     , decId, v0Caps.toneFrequencyStep);
		printf("INFO : AUDIODECODER%d: EX CAPS V0: pcmFlags                   = 0x%.8X\n" , decId, v0Caps.pcmFlags);
		printf("INFO : AUDIODECODER%d: EX CAPS V0: pcmSampleRates             = 0x%.8X\n" , decId, v0Caps.pcmSampleRates);
		printf("INFO : AUDIODECODER%d: EX CAPS V0: pcmSampleSizes             = 0x%.8X\n" , decId, v0Caps.pcmSampleSizes);
		printf("INFO : AUDIODECODER%d: EX CAPS V0: playFromMemory             = %hhu\n"   , decId, v0Caps.playFromMemory);
		printf("INFO : AUDIODECODER%d: EX CAPS V0: dynamicRangeControl        = %hhu\n"   , decId, v0Caps.dynamicRangeControl);
		printf("INFO : AUDIODECODER%d: EX CAPS V0: dialogNormalizationControl = %hhu\n"   , decId, v0Caps.dialogNormalizationControl);
		printf("INFO : AUDIODECODER%d: EX CAPS V0: numClockSyncConnections    = %hhu\n"   , decId, v0Caps.numClockSyncConnections);
		printf("INFO :--------------------------------------------------------------\n");
	}

	if (versions & AUDIO_DECODER_CAPS_V1) {
		adCaps.version = AUDIO_DECODER_CAPS_V1;
		adCaps.capability = &v1Caps;
		adCaps.capabilitySize = sizeof(v1Caps);

		rc = ioctl(fd_aud[decId], AUDIO_DECODER_GET_CAPS_EX, &adCaps);
		if ( rc != 0) {
			printf("ERROR: AUDIODECODER%d: ioctl(AUDIO_DECODER_GET_CAPS_EX) errno=%s\n", decId, errno2String() );
			return -1;
		}

		printf("INFO :=================== AUDIO DECODER %d Ex Caps =====================\n", decId);
		printf("INFO : AUDIODECODER%d: EX CAPS V1: encodedFormats             = 0x%.8X\n" , decId, v1Caps.encodedFormats);
		printf("INFO : AUDIODECODER%d: EX CAPS V1: streamFormats              = 0x%.8X\n" , decId, v1Caps.streamFormats);
		printf("INFO : AUDIODECODER%d: EX CAPS V1: toneFlags                  = 0x%.8X\n" , decId, v1Caps.toneFlags);
		printf("INFO : AUDIODECODER%d: EX CAPS V1: toneFrequencyMin           = %u\n"     , decId, v1Caps.toneFrequencyMin);
		printf("INFO : AUDIODECODER%d: EX CAPS V1: toneFrequencyMax           = %u\n"     , decId, v1Caps.toneFrequencyMax);
		printf("INFO : AUDIODECODER%d: EX CAPS V1: toneFrequencyStep          = %u\n"     , decId, v1Caps.toneFrequencyStep);
		printf("INFO : AUDIODECODER%d: EX CAPS V1: pcmFlags                   = 0x%.8X\n" , decId, v1Caps.pcmFlags);
		printf("INFO : AUDIODECODER%d: EX CAPS V1: pcmSampleRates             = 0x%.8X\n" , decId, v1Caps.pcmSampleRates);
		printf("INFO : AUDIODECODER%d: EX CAPS V1: pcmSampleSizes             = 0x%.8X\n" , decId, v1Caps.pcmSampleSizes);
		printf("INFO : AUDIODECODER%d: EX CAPS V1: sources                    = 0x%.8X\n" , decId, v1Caps.sources);
		printf("INFO : AUDIODECODER%d: EX CAPS V1: dynamicRangeControl        = %hhu\n"   , decId, v1Caps.dynamicRangeControl);
		printf("INFO : AUDIODECODER%d: EX CAPS V1: dialogNormalizationControl = %hhu\n"   , decId, v1Caps.dialogNormalizationControl);
		printf("INFO : AUDIODECODER%d: EX CAPS V1: numClockSyncConnections    = %hhu\n"   , decId, v1Caps.numClockSyncConnections);
		printf("INFO : AUDIODECODER%d: EX CAPS V1: numSourceConnections       = %u\n"     , decId, v1Caps.numSourceConnections);
		printf("INFO :--------------------------------------------------------------\n");
	}

	return 0;
}

int AudioDecoderConfig_LivePlay(int decId, uint32_t encodedFormat)
{
	int rc;
	AudioDecoderConfiguration adc;

	if (decId == 2)
	{
		adc.source        = AUDIO_DECODER_INPUT_DEVICE;
		adc.streamFormat  = STREAM_FORMAT_RAW;
		adc.encodedFormat = AUDIO_DECODER_ENCODED_PCM;
		adc.streamId      = AUDIO_DECODER_IGNORE_ID;
		adc.pcmFlags      = AUDIO_DECODER_PCM_FLAG_BE | AUDIO_DECODER_PCM_FLAG_STEREO | AUDIO_DECODER_PCM_FLAG_SIGNED;
		adc.pcmSampleRate = AUDIO_DECODER_PCM_SAMPLE_RATE_48;
		adc.pcmSampleSize = AUDIO_DECODER_PCM_SAMPLE_SIZE_16;

	}
	else
	{
		adc.source        = AUDIO_DECODER_SOURCE_DEMUX;
		adc.streamFormat  = STREAM_FORMAT_MPEG_PES;
		adc.encodedFormat = encodedFormat;
		adc.streamId      = AUDIO_DECODER_IGNORE_ID;
		adc.pcmFlags      = 0;
		adc.pcmSampleRate = 0;
		adc.pcmSampleSize = 0;
	}

	rc = ioctl(fd_aud[decId], AUDIO_DECODER_CONFIGURE, &adc);
	if (rc != 0) {
		printf("ERROR: AUDIODECODER%d: ioctl(AUDIO_DECODER_CONFIGURE) errno=%s\n", decId, errno2String());
		return -1;
	}
	printf("INFO : AUDIODECODER%d: AUDIO_DECODER_CONFIGURE\n", decId);

	return 0;
}

int AudioDecoderConfig_Playback(int decId, uint32_t encodedFormat)
{
    int rc;
    AudioDecoderConfiguration adc;

#ifndef STBS
    adc.source        = AUDIO_DECODER_SOURCE_MEMORY;
    adc.streamFormat  = STREAM_FORMAT_MPEG1_PACKET;
#else
    adc.source        = 0;
    adc.streamFormat  = STREAM_FORMAT_MPEG_PES; 
#endif
    adc.encodedFormat = encodedFormat;
    adc.streamId      = AUDIO_DECODER_IGNORE_ID;
    adc.pcmFlags      = 0;
    adc.pcmSampleRate = 0;
    adc.pcmSampleSize = 0;

    rc = ioctl(fd_aud[decId], AUDIO_DECODER_CONFIGURE, &adc);
    if (rc != 0) {
        printf("ERROR: AUDIODECODER%d: ioctl(AUDIO_DECODER_CONFIGURE) errno=%s\n", decId, errno2String());
        return -1;
    }
    printf("INFO : AUDIODECODER%d: AUDIO_DECODER_CONFIGURE\n", decId);

    return 0;
}

int AudioDecoderAttachClockSync(int decId, int clockSyncId)
{
	int rc;

	rc = ioctl(fd_aud[decId], AUDIO_DECODER_ATTACH_CLOCK_SYNC, clockSyncId);
	if ( rc != 0) {
		printf("ERROR: AUDIODECODER%d: ioctl(AUDIO_DECODER_ATTACH_CLOCK_SYNC) errno=%s\n", decId, errno2String() );
		return -1;
	}

	printf("INFO : AUDIODECODER%d: ATTACH_CLOCK_SYNC: clockSyncId = %d\n", decId, clockSyncId);

	return 0;
}

int AudioDecoderConfigEx_LivePlay(int decId, uint32_t encodedFormat)
{
	int rc;
	AudioDecoderConfigurationEx adc;

	/* Check for virtual audio decoder */
	if (decId == 2)
	{
		char *name = "/dev/nds/digitiser0";

		adc.source        = AUDIO_DECODER_INPUT_DEVICE;
		adc.streamFormat  = STREAM_FORMAT_RAW;
		adc.encodedFormat = AUDIO_DECODER_ENCODED_PCM;
		adc.pcmFlags      = AUDIO_DECODER_PCM_FLAG_BE | AUDIO_DECODER_PCM_FLAG_STEREO | AUDIO_DECODER_PCM_FLAG_SIGNED;
		adc.pcmSampleRate = AUDIO_DECODER_PCM_SAMPLE_RATE_48;
		adc.pcmSampleSize = AUDIO_DECODER_PCM_SAMPLE_SIZE_16; 

		adc.sourceDevice.name   = name;
		adc.sourceDevice.length = strlen(name) + 1;
	}
	else
	{
		adc.source        = AUDIO_DECODER_INPUT_DEMUX;
		adc.streamFormat  = STREAM_FORMAT_MPEG_PES;
		adc.encodedFormat = encodedFormat;
		adc.streamId      = AUDIO_DECODER_IGNORE_ID;
		adc.pcmFlags      = 0;
		adc.pcmSampleRate = 0;
		adc.pcmSampleSize = 0;
		/* NOTE: sourceDevice is required only for AUDIO_DECODER_INPUT_DEVICE */
		adc.sourceDevice.name = NULL;
		adc.sourceDevice.length = 0;
	}

	rc = ioctl(fd_aud[decId], AUDIO_DECODER_CONFIGURE_EX, &adc);
	if (rc != 0) {
		printf("ERROR: AUDIODECODER%d: ioctl(AUDIO_DECODER_CONFIGURE_EX) errno=%s\n", decId, errno2String());
		return -1;
	}
	printf("INFO : AUDIODECODER%d: AUDIO_DECODER_CONFIGURE_EX\n", decId);

	return 0;
}

int AudioDecoderSubscribeEvents(int decId, int eventMask)
{
	int rc;

	rc = ioctl(fd_aud[decId], AUDIO_DECODER_SUBSCRIBE_EVENTS, eventMask);
	if ( rc != 0) {
		printf("ERROR: AUDIODECODER%d: ioctl(AUDIO_DECODER_SUBSCRIBE_EVENTS) errno=%s\n", decId, errno2String() );
		return -1;
	}

	printf("INFO : AUDIODECODER%d: AUDIO_DECODER_SUBSCRIBE_EVENTS: events = 0x%.8X\n", decId, eventMask);

	return 0;
}

int AudioDecoderGetEvents(int decId, int *eventMask)
{
	int rc;
	int localEventMask;

	rc = ioctl(fd_aud[decId], AUDIO_DECODER_GET_EVENTS, &localEventMask);
	if ( rc != 0) {
		printf("ERROR: AUDIODECODER%d: ioctl(AUDIO_DECODER_GET_EVENTS) errno=%s\n", decId, errno2String() );
		return -1;
	}

	printf("INFO : AUDIODECODER%d: AUDIO_DECODER_GET_EVENTS: events = 0x%.8X\n", decId, localEventMask);

	if (eventMask) {
		*eventMask = localEventMask;
	}

	return 0;
}

int AudioDecoderSetLowThreshold(int decId, size_t level)
{
	int rc;

	rc = ioctl(fd_aud[decId], AUDIO_DECODER_SET_LOW_THRESHOLD, &level);
	if ( rc != 0) {
		printf("ERROR: AUDIODECODER%d: ioctl(AUDIO_DECODER_SET_LOW_THRESHOLD) errno=%s\n", decId, errno2String() );
		return -1;
	}

	printf("INFO : AUDIODECODER%d: AUDIO_DECODER_SET_LOW_THRESHOLD: level = %ld\n", decId, (long)level);

	return 0;
}

int AudioDecoderPoll(int decId, int pollEvents, int timeout)
{
	int rc;
	struct pollfd tPoll;

	tPoll.fd = fd_aud[decId];
	tPoll.events = pollEvents;
	tPoll.revents = 0x00;

	printf("INFO : AUDIODECODER%d: poll for %d msecs\n", decId, timeout);
	rc = poll(&tPoll, 1, timeout);
	if ( rc <= 0) {
		printf("ERROR: AUDIODECODER%d: poll(timeout=%d) rc=%d errno=%s\n", decId, timeout, rc, errno2String() );
		return rc;
	}

	printf("INFO : AUDIODECODER%d: poll success\n", decId);
	return rc;
}

int AudioDecoderGetConnectionName(int decId)
{
	int rc;
	int i;
	AudioDecoderCapsEx adCaps;
	AudioDecoderCapsV1 v1Caps;
	DeviceName dev;
	ConnectionName connName;
	char temp[NDS_MAX_DEV_LENGTH];

	adCaps.version = AUDIO_DECODER_CAPS_V1;
	adCaps.capability = &v1Caps;
	adCaps.capabilitySize = sizeof(v1Caps);

	rc = ioctl(fd_aud[decId], AUDIO_DECODER_GET_CAPS_EX, &adCaps);
	if ( rc != 0) {
		printf("ERROR: AUDIODECODER%d: ioctl(AUDIO_DECODER_GET_CAPS_EX) errno=%s\n", decId, errno2String() );
		return -1;
	}

	printf("INFO : =================== AUDIO DECODER %d Connection Names =====================\n", decId);
	connName.device = dev;
	for (i = 0 ; i < v1Caps.numSourceConnections ; i++) {
		connName.connectionIndex = i;
		connName.device.length = NDS_MAX_DEV_LENGTH;
		connName.device.name = temp;
		if ( ioctl( fd_aud[decId], AUDIO_DECODER_GET_SOURCE_CONNECTION_NAME, &connName ) < 0 ) {
			printf("ERROR: AUDIODECODER%d: AUDIO_DECODER_GET_SOURCE_CONNECTION_NAME failed %s\n", decId, errno2String());
			return -1 ;
		}

		printf("INFO : AUDIODECODER%d: ConnectioName[%d] : .name = [%s]\n", decId, connName.connectionIndex, connName.device.name);
		printf("INFO : AUDIODECODER%d: ConnectioName[%d] : .length = [%d]\n", decId, connName.connectionIndex, connName.device.length);
	}
	printf("INFO : --------------------------------------------------------------\n");


	return 0;
}

#endif /* AUDIO_DECODER_TESTS */

