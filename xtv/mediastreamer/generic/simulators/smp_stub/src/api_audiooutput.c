#include "test_av.h"

int fd_audiooutput[NUM_AUDIO_OUTPUT_DEVICES];
static AudioOutputCaps gaoCaps[NUM_AUDIO_OUTPUT_DEVICES];

#ifdef AUDIO_OUTPUT_TESTS
int AudioOutputPrintHelp(void)
{
	printf("\n");
	printf("=========================================\n");
	printf("Audio Output Test Options\n");
	printf("-----------------------------------------\n");
	printf("Press 'naN'  : AUDIO OUTPUT N: Close\n");
	printf("Press 'nbN'  : AUDIO OUTPUT N: Open\n");
	printf("Press 'ncN'  : AUDIO OUTPUT N: Get caps\n");
	printf("Press 'ndN'  : AUDIO OUTPUT N: Get connection names\n");
	printf("Press 'neN'  : AUDIO OUTPUT N: Speakers Configure\n");
	printf("Press 'nfN'  : AUDIO OUTPUT N: Attach Source\n");
	printf("Press 'ngN'  : AUDIO OUTPUT N: Set Attenuation\n");
	printf("Press 'nhN'  : AUDIO OUTPUT N: Set Delay\n");
	printf("Press 'niN1' : AUDIO OUTPUT N: Mute Control [mute]\n");
	printf("Press 'niN0' : AUDIO OUTPUT N: Mute Control [unmute]\n");
	printf("=========================================\n");
	printf("\n");
	
	return 0;
}

int AudioOutputProcessUserCmd(char *cmd)
{
#define AO_ID(cmd) (cmd[2] - '0')
	if (strcmp(cmd, "r") == 0) {
		AudioOutputPrintHelp();
	} else if (
			(strcmp(cmd, "na0") == 0) ||
			(strcmp(cmd, "na1") == 0)
			) {
		AudioOutputClose(AO_ID(cmd));
	} else if (
			(strcmp(cmd, "nb0") == 0) ||
			(strcmp(cmd, "nb1") == 0)
			) {
		AudioOutputOpen(AO_ID(cmd));
	} else if (
			(strcmp(cmd, "nc0") == 0) ||
			(strcmp(cmd, "nc1") == 0)
			) {
		AudioOutputGetCaps(AO_ID(cmd));
	} else if (
			(strcmp(cmd, "nd0") == 0) ||
			(strcmp(cmd, "nd1") == 0)
			) {
		AudioOutputGetConnectionNames(AO_ID(cmd));
	} else if (
			(strcmp(cmd, "ne0") == 0) ||
			(strcmp(cmd, "ne1") == 0)
			) {
		AudioOutputSpeakersConfigure(AO_ID(cmd));
	} else if (
			(strcmp(cmd, "nf0") == 0) ||
			(strcmp(cmd, "nf1") == 0)
			) {
		/* Connect Mixer N to output N */
		AudioOutputAttachSource(AO_ID(cmd), AO_ID(cmd));
	} else if (
			(strcmp(cmd, "ng0") == 0) ||
			(strcmp(cmd, "ng1") == 0)
			) {
		uint16_t attenuationDb;

		attenuationDb = 0x00;
		printf("Enter the Audio output attenuation in db [0 - %d]: ", gaoCaps[AO_ID(cmd)].attenuationMax);
		scanf("%hu", &attenuationDb);

		AudioOutputSetAttenuation(AO_ID(cmd), attenuationDb);
	} else if (
			(strcmp(cmd, "nh0") == 0) ||
			(strcmp(cmd, "nh1") == 0)
			) {
		uint16_t delayMilliSec;

		delayMilliSec = 0x00;
		printf("Enter the Audio output delay in millisec [0 - %d]: ", gaoCaps[AO_ID(cmd)].delayMax);
		scanf("%hu", &delayMilliSec);

		AudioOutputSetDelay(AO_ID(cmd), delayMilliSec);
	} else if (
			(strcmp(cmd, "ni00") == 0) ||
			(strcmp(cmd, "ni01") == 0) ||
			(strcmp(cmd, "ni10") == 0) ||
			(strcmp(cmd, "ni11") == 0)
			) {
		AudioOutputMuteControl(AO_ID(cmd), cmd[3] - '0');
	} else {
		AudioOutputPrintHelp();
	}

	return 0;
}

int AudioOutputOpen(int outputId)
{
    fd_audiooutput[outputId] = openDevice("avoutput", 0, "audiooutput", outputId, O_RDWR);
	if (fd_audiooutput[outputId] < 0) {
		printf("ERROR: AUDIOOUTPUT%d: open() failed\n", outputId);
		return -1;
	}

	return 0;
}

int AudioOutputClose(int outputId)
{
	int rc;

	rc = close(fd_audiooutput[outputId]);
	if ( rc != 0) {
		printf("ERROR: AUDIOOUTPUT%d: close() errno=%s\n", outputId, errno2String());
		return -1;
	}
	printf("INFO : AUDIOOUTPUT%d: close() ..OK\n", outputId);

	return 0;
}

int AudioOutputGetCaps(int outputId)
{
	int rc;
	AudioOutputCaps aoCaps;

	rc = ioctl(fd_audiooutput[outputId], AUDIO_OUTPUT_GET_CAPS, &aoCaps);
	if (rc != 0) {
		printf("ERROR: AUDIOOUTPUT%d: AUDIO_OUTPUT_GET_CAPS failed %s\n", outputId, errno2String());
		return -1 ;
    }

	printf("INFO : =================== AUDIO OUTPUT %d Caps =====================\n", outputId);
	printf("INFO : AUDIOOUTPUT%d: CAPS: speakerPositions           = 0x%.8X\n" , outputId , aoCaps.speakerPositions);
	printf("INFO : AUDIOOUTPUT%d: CAPS: attenuationControl         = %hhu\n"   , outputId , aoCaps.attenuationControl);
	printf("INFO : AUDIOOUTPUT%d: CAPS: speakerAttenuationControls = 0x%.8X\n" , outputId , aoCaps.speakerAttenuationControls);
	printf("INFO : AUDIOOUTPUT%d: CAPS: speakerDelayControls       = 0x%.8X\n" , outputId , aoCaps.speakerDelayControls);
	printf("INFO : AUDIOOUTPUT%d: CAPS: attenuationMax             = %u\n"     , outputId , aoCaps.attenuationMax);
	printf("INFO : AUDIOOUTPUT%d: CAPS: delayMax                   = %u\n"     , outputId , aoCaps.delayMax);
	printf("INFO : AUDIOOUTPUT%d: CAPS: speakerTypes               = 0x%.8X\n" , outputId , aoCaps.speakerTypes);
	printf("INFO : AUDIOOUTPUT%d: CAPS: numConnections             = %hhu\n"   , outputId , aoCaps.numConnections);
	printf("INFO : --------------------------------------------------------------\n");

	gaoCaps[outputId] = aoCaps;

	return 0;
}

int AudioOutputGetConnectionNames(int outputId)
{
	int rc;
	AudioOutputCaps aoCaps;
    DeviceName dev;
	ConnectionName connName;
    char temp[NDS_MAX_DEV_LENGTH];
	int i;

	rc = ioctl(fd_audiooutput[outputId], AUDIO_OUTPUT_GET_CAPS, &aoCaps);
	if (rc != 0) {
		printf("ERROR: AUDIOOUTPUT%d: AUDIO_OUTPUT_GET_CAPS failed %s\n", outputId, errno2String());
		return -1 ;
    }

	printf("INFO : =================== AUDIO OUTPUT %d Connection Names =====================\n", outputId);
	connName.device = dev;
	for (i = 0 ; i < aoCaps.numConnections ; i++) {
		connName.connectionIndex = i;
		connName.device.length = NDS_MAX_DEV_LENGTH;
		connName.device.name = temp;
		if ( ioctl( fd_audiooutput[outputId], AUDIO_OUTPUT_GET_CONNECTION_NAME, &connName ) < 0 ) {
			printf("ERROR: AUDIOOUTPUT%d: AUDIO_OUTPUT_GET_CONNECTION_NAME failed %s\n", outputId, errno2String());
			return -1 ;
		}

		printf("INFO : AUDIOOUTPUT%d: ConnectioName[%d] : .name = [%s]\n", outputId, connName.connectionIndex, connName.device.name);
		printf("INFO : AUDIOOUTPUT%d: ConnectioName[%d] : .length = [%d]\n", outputId, connName.connectionIndex, connName.device.length);
	}
	printf("INFO : --------------------------------------------------------------\n");


	return 0;
}

int AudioOutputAttachSource(int outputId, int mixerId)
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
		printf("ERROR: AUDIOOUTPUT%d: AUDIO_OUTPUT_ATTACH_SOURCE(audiomixer%d) failed %s\n", outputId, mixerId, errno2String());
		return -1 ;
    }
	printf("INFO : AUDIOOUTPUT%d: AUDIO_OUTPUT_ATTACH_SOURCE(audiomixer%d)\n", outputId, mixerId);
    
	return 0 ;
}

int AudioOutputSpeakersConfigure(int outputId)
{
	int rc;
    AudioSpeakerConfiguration spkr;

    memset(&spkr, 0x00, sizeof(AudioSpeakerConfiguration));
    spkr.frontLeft  = AUDIO_OUTPUT_SPEAKER_TYPE_LARGE;
    spkr.frontRight = AUDIO_OUTPUT_SPEAKER_TYPE_LARGE;

	rc = ioctl(fd_audiooutput[outputId], AUDIO_OUTPUT_SPEAKERS_CONFIGURE, &spkr);
	if (rc != 0) {
		printf("ERROR: AUDIOOUTPUT%d: AUDIO_OUTPUT_SPEAKERS_CONFIGURE failed %s\n", outputId, errno2String());
		return -1 ;
    }

    printf("INFO : AUDIOOUTPUT%d: AUDIO_OUTPUT_SPEAKERS_CONFIGURE\n", outputId);
	return 0;
}

int AudioOutputSetAttenuation(int outputId, uint16_t attenuationDb)
{
	int rc;
	AudioOutputAttenuation aoAtten;

    memset(&aoAtten, 0x00, sizeof(aoAtten));

	if (gaoCaps[outputId].attenuationControl) {
		aoAtten.speakerPositions = gaoCaps[outputId].speakerAttenuationControls;
		if (gaoCaps[outputId].speakerAttenuationControls == 0) {
			aoAtten.frontLeft = attenuationDb;
		}
	} else {
		aoAtten.speakerPositions = 0;
		aoAtten.frontLeft = attenuationDb;
	}
	if (aoAtten.speakerPositions & AUDIO_OUTPUT_SPEAKER_POS_FRONT_LEFT) {
		aoAtten.frontLeft = attenuationDb;
	}
	if (aoAtten.speakerPositions & AUDIO_OUTPUT_SPEAKER_POS_FRONT_CENTRE) {
		aoAtten.frontCentre = attenuationDb;
	}
	if (aoAtten.speakerPositions & AUDIO_OUTPUT_SPEAKER_POS_FRONT_RIGHT) {
		aoAtten.frontRight = attenuationDb;
	}
	if (aoAtten.speakerPositions & AUDIO_OUTPUT_SPEAKER_POS_LEFT_SURROUND) {
		aoAtten.leftSurround = attenuationDb;
	}
	if (aoAtten.speakerPositions & AUDIO_OUTPUT_SPEAKER_POS_RIGHT_SURROUND) {
		aoAtten.rightSurround = attenuationDb;
	}
	if (aoAtten.speakerPositions & AUDIO_OUTPUT_SPEAKER_POS_REAR_LEFT_SURROUND) {
		aoAtten.rearLeftSurround = attenuationDb;
	}
	if (aoAtten.speakerPositions & AUDIO_OUTPUT_SPEAKER_POS_REAR_CENTRE) {
		aoAtten.rearCentre = attenuationDb;
	}
	if (aoAtten.speakerPositions & AUDIO_OUTPUT_SPEAKER_POS_REAR_RIGHT_SURROUND) {
		aoAtten.rearRightSurround = attenuationDb;
	}
	if (aoAtten.speakerPositions & AUDIO_OUTPUT_SPEAKER_POS_SUBWOOFER) {
		aoAtten.subwoofer = attenuationDb;
	}

	printf("INFO : =================== AUDIO OUTPUT %d Attenuation =====================\n", outputId);
	printf("INFO : AUDIOOUTPUT%d: ATTEN: speakerPositions   = 0x%.8X\n" , outputId , aoAtten.speakerPositions);
	printf("INFO : AUDIOOUTPUT%d: ATTEN: frontLeft          = %hu db\n" , outputId , aoAtten.frontLeft);
	printf("INFO : AUDIOOUTPUT%d: ATTEN: frontCentre        = %hu db\n" , outputId , aoAtten.frontCentre);
	printf("INFO : AUDIOOUTPUT%d: ATTEN: frontRight         = %hu db\n" , outputId , aoAtten.frontRight);
	printf("INFO : AUDIOOUTPUT%d: ATTEN: leftSurround       = %hu db\n" , outputId , aoAtten.leftSurround);
	printf("INFO : AUDIOOUTPUT%d: ATTEN: rightSurround      = %hu db\n" , outputId , aoAtten.rightSurround);
	printf("INFO : AUDIOOUTPUT%d: ATTEN: rearLeftSurround   = %hu db\n" , outputId , aoAtten.rearLeftSurround);
	printf("INFO : AUDIOOUTPUT%d: ATTEN: rearCentre         = %hu db\n" , outputId , aoAtten.rearCentre);
	printf("INFO : AUDIOOUTPUT%d: ATTEN: rearRightSurround  = %hu db\n" , outputId , aoAtten.rearRightSurround);
	printf("INFO : AUDIOOUTPUT%d: ATTEN: subwoofer          = %hu db\n" , outputId , aoAtten.subwoofer);
	printf("INFO : --------------------------------------------------------------\n");

	rc = ioctl(fd_audiooutput[outputId], AUDIO_OUTPUT_SET_ATTENUATION, &aoAtten);
	if (rc != 0) {
		printf("ERROR: AUDIOOUTPUT%d: AUDIO_OUTPUT_SET_ATTENUATION failed %s\n", outputId, errno2String());
		return -1 ;
    }
	
    printf("INFO : AUDIOOUTPUT%d: AUDIO_OUTPUT_SET_ATTENUATION ..OK\n", outputId);
	return 0;
}

int AudioOutputSetDelay(int outputId, uint16_t delayMilliSec)
{
	int rc;
	AudioOutputDelay aoDelay;

    memset(&aoDelay, 0x00, sizeof(aoDelay));

	aoDelay.speakerPositions = gaoCaps[outputId].speakerDelayControls;

	if (aoDelay.speakerPositions & AUDIO_OUTPUT_SPEAKER_POS_FRONT_LEFT) {
		aoDelay.frontLeft = delayMilliSec;
	}
	if (aoDelay.speakerPositions & AUDIO_OUTPUT_SPEAKER_POS_FRONT_CENTRE) {
		aoDelay.frontCentre = delayMilliSec;
	}
	if (aoDelay.speakerPositions & AUDIO_OUTPUT_SPEAKER_POS_FRONT_RIGHT) {
		aoDelay.frontRight = delayMilliSec;
	}
	if (aoDelay.speakerPositions & AUDIO_OUTPUT_SPEAKER_POS_LEFT_SURROUND) {
		aoDelay.leftSurround = delayMilliSec;
	}
	if (aoDelay.speakerPositions & AUDIO_OUTPUT_SPEAKER_POS_RIGHT_SURROUND) {
		aoDelay.rightSurround = delayMilliSec;
	}
	if (aoDelay.speakerPositions & AUDIO_OUTPUT_SPEAKER_POS_REAR_LEFT_SURROUND) {
		aoDelay.rearLeftSurround = delayMilliSec;
	}
	if (aoDelay.speakerPositions & AUDIO_OUTPUT_SPEAKER_POS_REAR_CENTRE) {
		aoDelay.rearCentre = delayMilliSec;
	}
	if (aoDelay.speakerPositions & AUDIO_OUTPUT_SPEAKER_POS_REAR_RIGHT_SURROUND) {
		aoDelay.rearRightSurround = delayMilliSec;
	}
	if (aoDelay.speakerPositions & AUDIO_OUTPUT_SPEAKER_POS_SUBWOOFER) {
		aoDelay.subwoofer = delayMilliSec;
	}

	printf("INFO : =================== AUDIO OUTPUT %d Delay =====================\n", outputId);
	printf("INFO : AUDIOOUTPUT%d: DELAY: speakerPositions   = 0x%.8X\n" , outputId , aoDelay.speakerPositions);
	printf("INFO : AUDIOOUTPUT%d: DELAY: frontLeft          = %hu db\n" , outputId , aoDelay.frontLeft);
	printf("INFO : AUDIOOUTPUT%d: DELAY: frontCentre        = %hu db\n" , outputId , aoDelay.frontCentre);
	printf("INFO : AUDIOOUTPUT%d: DELAY: frontRight         = %hu db\n" , outputId , aoDelay.frontRight);
	printf("INFO : AUDIOOUTPUT%d: DELAY: leftSurround       = %hu db\n" , outputId , aoDelay.leftSurround);
	printf("INFO : AUDIOOUTPUT%d: DELAY: rightSurround      = %hu db\n" , outputId , aoDelay.rightSurround);
	printf("INFO : AUDIOOUTPUT%d: DELAY: rearLeftSurround   = %hu db\n" , outputId , aoDelay.rearLeftSurround);
	printf("INFO : AUDIOOUTPUT%d: DELAY: rearCentre         = %hu db\n" , outputId , aoDelay.rearCentre);
	printf("INFO : AUDIOOUTPUT%d: DELAY: rearRightSurround  = %hu db\n" , outputId , aoDelay.rearRightSurround);
	printf("INFO : AUDIOOUTPUT%d: DELAY: subwoofer          = %hu db\n" , outputId , aoDelay.subwoofer);
	printf("INFO : --------------------------------------------------------------\n");

	rc = ioctl(fd_audiooutput[outputId], AUDIO_OUTPUT_SET_DELAY, &aoDelay);
	if (rc != 0) {
		printf("ERROR: AUDIOOUTPUT%d: AUDIO_OUTPUT_SET_DELAY failed %s\n", outputId, errno2String());
		return -1 ;
    }

    printf("INFO : AUDIOOUTPUT%d: AUDIO_OUTPUT_SET_DELAY ..OK\n", outputId);
	return 0;
}

int AudioOutputMuteControl(int outputId, bool muteControl)
{
	int rc;

	rc = ioctl(fd_audiooutput[outputId], AUDIO_OUTPUT_MUTE_CONTROL, muteControl);
	if (rc != 0) {
		printf("ERROR: AUDIOOUTPUT%d: AUDIO_OUTPUT_MUTE_CONTROL(%s) failed %s\n", outputId, muteControl ? "mute" : "unmute", errno2String());
		return -1 ;
    }

    printf("INFO : AUDIOOUTPUT%d: AUDIO_OUTPUT_MUTE_CONTROL(%s)\n", outputId, muteControl ? "mute" : "unmute");
	return 0;
}
#endif

