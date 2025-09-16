/**** HDMI.C ***********/

#include "hdmi.h"

int startHdmi( uint32_t hfd ) {
    unsigned int hdFormat;
    int rv ;
    DVIHDMIAudioConfiguration ac = {
        DIGITAL_AUDIO_MODE_IEC60958, // 1
//      DIGITAL_AUDIO_MODE_IEC61937, // 2
        0                            // 0/Decoder
    };      
#if (HD_720P_OUT == 1)
    hdFormat = HD_STANDARD_1280x720_P_60;
#else
    hdFormat = HD_STANDARD_NONE;
#endif
    // goto READY
    if (0 > (rv = ioctl (hfd, DVIHDMI_CONFIGURE, hdFormat))) {
        printf ("\n*E* DVIHDMI_CONFIGURE error %s", errno2String());
        return -1;
    }   
    printf("\nDVIHDMI_CONFIGURE OK");
    
    // goto CONFIGURED via Set audio mode
    if (0 > ioctl (hfd, DVIHDMI_SET_AUDIO_MODE, &ac)) {
        printf ("\n*E* DVIHDMI_SET_AUDIO_MODE error %s", errno2String());
        return -1 ;
    }   
    printf( "\nDVIHDMI_SET_AUDIO_MODE OK\n" );

    // goto AVRunning
    if (0 > ioctl (hfd, DVIHDMI_START_AV))
    {
        printf ("\n*E* DVIHDMI_START_AV error %s", errno2String());
        return -1;
    }   
    printf( "\nDVIHDMI_START_AV OK\n" );
    return 0 ;
}

static char runHdmi = 0 ;
void stopHdmiThread(void)
{
	runHdmi = 0 ;
}

static void* hdmiThread( void * hfd )
{
    struct pollfd hPoll;

    printf( "hdmiThread() running\n" );

    hPoll.fd = (uint32_t) hfd ;
    hPoll.events = POLLPRI ; //was: POLLIN;
    hPoll.revents = 0x00;

    while(runHdmi) {
        int events ;

        poll( &hPoll, 1, 100 );

        if( 0 > ioctl( (uint32_t) hfd, DVIHDMI_GET_EVENTS, &events )) {
            printf( "\n*E* DVIHDMI_GET_EVENTS -- %s", errno2String());
            break ;
        }
        if( events & DVIHDMI_EVENT_HOTPLUGGED ) {
            printf( "HDMI plugged\n" );
            startHdmi( (uint32_t) hfd );
        }
        else if( events & DVIHDMI_EVENT_HOTUNPLUGGED ) {
            printf( "HDMI unplugged\n" );
            /* stopHdmi() not needed,
             *  bc driver sets state to Attached
             */
        }
        sleep(1); 
    }
    return 0;
}

/******************************************************************************
 */
int setupHdmi( uint32_t hfd )	// hfd = File descriptor
{
    int present ;
    uint8_t blender[8], decoder[8], mixer[8];
    DVIHDMIAttachmentIds attachmentIds;
    DVIHDMIAttachments attachments;
    
    attachmentIds.blenderIds = blender;
    attachmentIds.audioDecoderIds = decoder;
    attachmentIds.audioMixerIds = mixer;
    
#if 0
{
    DVIHDMICaps caps ;
    if( ioctl (hfd, DVIHDMI_GET_CAPS, &caps )) {
        printf ("\n*E* DVIHDMI_GET_CAPS -- errno %d (%s)", errno, errno2String());
        return -1;
    }
    printf( "\nDVIHDMI_GET_CAPS 0x%x/%d/%d/%d/%d",
        caps.standards, caps.hdcp, caps.numBlenderConnections,
        caps.numAudioDecoderConnections, caps.numAudioMixerConnections );
}
#endif

    if( 0 > ioctl(hfd, DVIHDMI_GET_CONNECTION_IDS, &attachmentIds )) {
        printf ("\n*E* DVIHDMI_GET_CONNECTION_IDS -- %s", errno2String());
        return -1;
    }
    
    printf("\nDVIHDMI_GET_CONNECTION_IDS %d/%d/%d", *blender, *decoder, *mixer);
    
    attachments.blenderId      = blender[0];
    attachments.audioDecoderId = decoder[0];
    attachments.audioMixerId   = mixer[0];
    
    if( 0 > ioctl(hfd, DVIHDMI_ATTACH_SOURCE, &attachments )) {
        printf("\n*E*, DVIHDMI_ATTACH_SOURCE -- %s (%d)", errno2String(), errno);
        return -1;
    }
    
    printf("\nDVIHDMI_ATTACH_SOURCE OK");
    
    // ATTACHED
    if( 0 > ioctl (hfd, DVIHDMI_IS_DISPLAY_ATTACHED, &present )) {
        printf("\n*E* DVIHDMI_IS_DISPLAY_ATTACHED -- %s", errno2String());
        return -1;
    }
    if (!present) {
        printf("\nNo HDMI display\n");
    }
    else {
        startHdmi( hfd );
    }    
{       /* Subscribe to hotplug events */
    int events = DVIHDMI_EVENT_HOTPLUGGED | DVIHDMI_EVENT_HOTUNPLUGGED ;
    if( 0 > ioctl ( hfd, DVIHDMI_SUBSCRIBE_EVENTS, events )) {
        printf("\n*E* DVIHDMI_SUBSCRIBE_EVENTS -- %s", errno2String());
        return -1;
    }
}
{
        /* Handle Hot(Un)plug events */
    static pthread_t hThread ;
	runHdmi = 1 ;
    pthread_create( &hThread, NULL, hdmiThread, (void*)hfd );
}
    return 0 ;
}
