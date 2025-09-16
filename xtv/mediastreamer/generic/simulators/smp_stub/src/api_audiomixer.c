#include "test_av.h"

static int fd_audio_mixer[NUM_AUDIOMIXER_DEVICES];

#ifdef AUDIO_MIXER_TESTS
int AudioMixerPrintHelp(void)
{
	printf("\n");
	printf("=========================================\n");
	printf("Audio Mixer Test Options\n");
	printf("-----------------------------------------\n");
	printf("Press 'maN00': MIXER N: Connect Port 0 to audiodecoder0\n");
	printf("Press 'maN01': MIXER N: Connect Port 0 to audiodecoder1\n");
	printf("Press 'maN10': MIXER N: Connect Port 1 to audiodecoder0\n");
	printf("Press 'maN11': MIXER N: Connect Port 1 to audiodecoder1\n");
	printf("Press 'mb00' : MIXER 0: Connect to audiooutput0\n");
	printf("Press 'mb11' : MIXER 1: Connect to audiooutput1\n");
	printf("Press 'mcN'  : MIXER N: Open\n");
	printf("Press 'mdN'  : MIXER N: Close\n");
	printf("Press 'meN'  : MIXER N: Get caps\n");
	printf("Press 'mfN'  : MIXER N: Get audio decoder connection Ids\n");
	printf("=========================================\n");
	printf("\n");
	
	return 0;
}

int AudioMixerProcessUserCmd(char *cmd)
{
#define AM_ID(cmd) (cmd[2] - '0')
	if (strcmp(cmd, "r") == 0) {
		AudioMixerPrintHelp();
	} else if (
			(strcmp(cmd, "ma000") == 0) ||
			(strcmp(cmd, "ma001") == 0) ||
			(strcmp(cmd, "ma010") == 0) ||
			(strcmp(cmd, "ma011") == 0) ||
			(strcmp(cmd, "ma100") == 0) ||
			(strcmp(cmd, "ma101") == 0) ||
			(strcmp(cmd, "ma110") == 0) ||
			(strcmp(cmd, "ma111") == 0)
			) {
		AudioMixerConnectInput(AM_ID(cmd), cmd[3] - 0x30, cmd[4] - 0x30);
	} else if (
			(strcmp(cmd, "mb00") == 0) ||
			(strcmp(cmd, "mb01") == 0) ||
			(strcmp(cmd, "mb10") == 0) ||
			(strcmp(cmd, "mb11") == 0)
			) {
		AudioMixerConnectOutput(AM_ID(cmd), cmd[3] - 0x30);
	} else if (
			(strcmp(cmd, "mc0") == 0) ||
			(strcmp(cmd, "mc1") == 0)
			) {
		AudioMixerOpen(AM_ID(cmd));
	} else if (
			(strcmp(cmd, "md0") == 0) ||
			(strcmp(cmd, "md1") == 0)
			) {
		AudioMixerClose(AM_ID(cmd));
	} else if (
			(strcmp(cmd, "me0") == 0) ||
			(strcmp(cmd, "me1") == 0)
			) {
		AudioMixerGetCaps(AM_ID(cmd));
	} else if (
			(strcmp(cmd, "mf0") == 0) ||
			(strcmp(cmd, "mf1") == 0)
			) {
		AudioMixerGetAudioDecoderConnectionIds(AM_ID(cmd));
	} else {
		AudioMixerPrintHelp();
	}

	return 0;
}

int AudioMixerConnectInput(int mixerId, int portId, int decId)
{
	AudioMixerAttachment aAttach;
	int rc;

	aAttach.audioDecoderId = decId;
	aAttach.portIndex      = portId;
	rc = ioctl(fd_audio_mixer[mixerId], AUDIO_MIXER_ATTACH_AUDIO_DECODER, &aAttach);
	if (rc != 0) {
		printf("ERROR: AUDIOMIXER: attach audiodecoder%d to port%d of mixer%d failed %s\n", decId, portId, mixerId, errno2String());
		return -1 ;
	}

	printf("INFO : AUDIOMIXER: audiodecoder%d is attached to port%d of mixer%d\n", decId, portId, mixerId);
	return 0 ;
}

int AudioMixerSetAttenuation(int mixerId, int portId, int attenuation)
{
	AudioMixerPortAttenuation aAtten;
	int rc;

	aAtten.portIndex   = portId;
	aAtten.attenuation = attenuation;
	rc = ioctl(fd_audio_mixer[mixerId], AUDIO_MIXER_SET_PORT_ATTENUATION, &aAtten);
	if (rc != 0) {
		printf("ERROR: AUDIOMIXER: Set Attenuation of port%d of mixer%d to %d failed %s\n", portId, mixerId, attenuation, errno2String());
		return -1 ;
	}

	printf("INFO : AUDIOMIXER: Attenuation of port%d of mixer%d is set to %d\n", portId, mixerId, attenuation);
	return 0 ;
}

int AudioMixerConnectOutput(int mixerId, int outputId)
{
    DeviceName dev;
	int rc;
    
    if (mixerId == 0) {
        dev.name = "/dev/nds/audiomixer0";
	} else {
        dev.name = "/dev/nds/audiomixer1";
	}
    dev.length = strlen(dev.name) + 1;

	rc = ioctl(fd_audiooutput[outputId], AUDIO_OUTPUT_ATTACH_SOURCE, &dev);
	if (rc != 0) {
		printf("ERROR: AUDIOMIXER: Attach audiomixer%d to audiooutput%d failed %s\n", mixerId, outputId, errno2String());
		return -1 ;
    }
	printf("INFO : AUDIOMIXER: Attached audiomixer%d to audiooutput%d\n", mixerId, outputId);
    
	return 0 ;
}

int AudioMixerOpen(int mixerId)
{
    fd_audio_mixer[mixerId] = openDevice("audiomixer", mixerId, 0, -1, O_RDWR);
	if (fd_audio_mixer[mixerId] < 0) {
		printf("ERROR: AUDIOMIXER%d: open() failed\n", mixerId);
		return -1;
	}

	return 0;
}

int AudioMixerClose(int mixerId)
{
	int rc;

	rc = close(fd_audio_mixer[mixerId]);
	if ( rc != 0) {
		printf("ERROR: AUDIOMIXER%d: close() errno=%s\n", mixerId, errno2String());
		return -1;
	}

	return 0;
}

int AudioMixerGetCaps(int mixerId)
{
	int rc;
	AudioMixerCaps amCaps;

	rc = ioctl(fd_audio_mixer[mixerId], AUDIO_MIXER_GET_CAPS, &amCaps);
	if (rc != 0) {
		printf("ERROR: AUDIOMIXER%d: AUDIO_MIXER_GET_CAPS failed %s\n", mixerId, errno2String());
		return -1 ;
    }

	printf("INFO : =================== AUDIO MIXER %d Caps =====================\n", mixerId);
	printf("INFO : AUDIOMIXER%d: CAPS: attenuationControl         = %hhu\n" , mixerId, amCaps.attenuationControl);
	printf("INFO : AUDIOMIXER%d: CAPS: numPorts                   = %hhu\n" , mixerId, amCaps.numPorts);
	printf("INFO : AUDIOMIXER%d: CAPS: attenuationMax             = %u\n"   , mixerId, amCaps.attenuationMax);
	printf("INFO : AUDIOMIXER%d: CAPS: attenuationStep            = %u\n"   , mixerId, amCaps.attenuationStep);
	printf("INFO : AUDIOMIXER%d: CAPS: numAudioDecoderConnections = %hhu\n" , mixerId, amCaps.numAudioDecoderConnections);
	printf("INFO : --------------------------------------------------------------\n");

	return 0;
}

int AudioMixerGetAudioDecoderConnectionIds(int mixerId)
{
	int rc;
	AudioMixerCaps amCaps;
	int audioDecoderIdList[10];
	int i;

	rc = ioctl(fd_audio_mixer[mixerId], AUDIO_MIXER_GET_CAPS, &amCaps);
	if (rc != 0) {
		printf("ERROR: AUDIOMIXER%d: AUDIO_MIXER_GET_CAPS failed %s\n", mixerId, errno2String());
		return -1 ;
    }

	rc = ioctl(fd_audio_mixer[mixerId], AUDIO_MIXER_GET_AUDIO_DECODER_CONNECTION_IDS, audioDecoderIdList);
	if (rc != 0) {
		printf("ERROR: AUDIOMIXER%d: AUDIO_MIXER_GET_AUDIO_DECODER_CONNECTION_IDS failed %s\n", mixerId, errno2String());
		return -1 ;
    }

	printf("INFO : =================== AUDIO MIXER %d Connection Ids =====================\n", mixerId);
	for (i = 0 ; i < amCaps.numAudioDecoderConnections ; i++) {
		printf("INFO : AUDIOMIXER%d: ID[%d] = %d\n"   , mixerId, i, audioDecoderIdList[i]);
	}
	printf("INFO : --------------------------------------------------------------\n");

	return 0;
}
#endif

